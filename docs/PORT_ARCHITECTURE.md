# Architecture of Takeover Reborn

## Goals, in priority order

1. **The gameplay of the original.** Same rules, timings (30 fps fixed step),
   layouts, animations and sounds. Exact fidelity is not required, Takeover
   Reborn may change details as a remake would.
2. **Code one person can maintain.** Plain C++20 and CMake, few lines, little
   duplication, clear names. The code no longer follows the original's
   classes, only its behaviour.
3. **Easy to extend.** Units, spells, edicts, campaigns, badges, texts and
   languages are data files, a new one needs no code when it reuses existing
   behaviour.
4. **A reusable engine.** Everything that is not Takeover lives in Kiln, a
   separate repository, to port other Flash games.
5. **Fast on modest hardware.** The reference machine is a ThinkPad X220
   (Intel HD 3000, OpenGL 3.3, no Vulkan).

## The big picture

```
            offline, once                                at every launch
 ┌──────────────┐   ┌─────────────────┐            ┌──────────────────────────────┐
 │ takeover.swf │──>│ kiln assetpack  │──assets/──>│ game/  simulation, screens   │
 └──────────────┘   └─────────────────┘            │ data/  content in JSON       │
                                                   │   on top of                  │
                                                   │ kiln/  Flash-like runtime    │
                                                   │   SDL3 · OpenGL 3.3 · cairo  │
                                                   │   miniaudio                  │
                                                   └──────────────────────────────┘
```

The original relied on the Flash Player for the display list (nested
MovieClips, filters, text), the vector rasterizer and the AVM2 language
runtime. Takeover Reborn splits them this way.

* **Vector art stays vector.** The asset converter turns every SWF shape into
  a *draw list* (closed fill paths, stroke paths and paints). At runtime a
  shape is rasterized with cairo the first time it shows at a given scale, and
  cached as a GPU texture. All 3796 shapes of the game rasterize in under 3
  seconds on one core, so a screen costs a few milliseconds, the pack stays
  small and the art is sharp at any window size.
* **The display list is reimplemented** in Kiln with the vocabulary of Flash
  (`Sprite`, `MovieClip`, `gotoAndStop`, `getChildByName`, `TextField`,
  `SimpleButton`), so the screens drawn in the SWF are driven as they were.
* **The language runtime is replaced by C++.** Garbage collection becomes
  explicit ownership (see `CPP_NOTES.md`).

## Source tree

```
takeover-reborn/
├─ CMakeLists.txt        top-level build, CPack release archive
├─ install-deps.sh       system packages, the Kiln submodule, its libraries
├─ build.sh  run.sh      build when needed, extract the assets, play
├─ kiln/                 the engine (git submodule, LGPLv3)
│  ├─ swf/               SWF parser, dictionary, timelines, shapes to draw lists
│  ├─ vector/            draw list rasterizer (cairo)
│  ├─ engine/            the runtime (namespace kiln)
│  ├─ tools/             assetpack, swfdump, shaperender, clipview
│  └─ third_party/       stb, miniaudio, nlohmann/json, fetched by a script
├─ game/                 Takeover itself (namespace takeover)
│  ├─ sim/               the simulation, it knows nothing about the display
│  ├─ level/             the battle on screen, player input, effects
│  ├─ units/  squads/    soldiers and squads on screen
│  ├─ hud/               battle panel, building windows
│  ├─ gui/               every screen, buttons, hints
│  ├─ data/              JSON loading, languages
│  ├─ progress/          profiles, campaign progress, badges
│  ├─ media/  resources/ sounds, music, the battle's clips
│  ├─ GameBattle.*       a battle in progress (input chain, tutorials)
│  ├─ Main.*             the screen flow
│  └─ Launcher.cpp       command line, data, language, window
├─ data/                 game content in JSON, fonts, languages
├─ tools/                replay.sh and its scripts in replays/, package.sh
├─ packaging/            launcher and readme of the release archive
├─ docs/                 these notes, and the decompiled original in archive/
└─ assets/               made by assetpack from takeover.swf, not committed
```

## Kiln, the engine

Kiln knows nothing about Takeover. It builds on its own, or inside a game
with `add_subdirectory(kiln)` and `kiln::engine`.

**Asset pack.** `assetpack` turns a game SWF into a folder the engine loads.

| File | Content |
|---|---|
| `library.swf` | Every symbol, with its timelines, shapes as draw lists, buttons, text fields, static texts, fonts and linkage class names. A valid SWF stripped of code, bitmaps and sounds, so swfdump and JPEXS can still open it. |
| `manifest.json` | Stage size, frame rate, linkage class to id, bitmap and sound tables |
| `bitmaps/*.png` | Decoded bitmaps |
| `sounds/*.mp3` | Sounds and music, as stored in the SWF |

**Layers of the engine**, from the bottom.

* `platform` opens the window (SDL3) and the OpenGL 3.3 context, runs the
  fixed 30 Hz loop, turns SDL events into Flash-like events, letterboxes the
  stage and plays test scripts.
* `render` draws textured quads in batches, each with a matrix and a Flash
  color transform. Filters and blend modes render into an offscreen texture
  first, like Flash. Masks use the stencil buffer.
* `display` is the Flash runtime proper. `DisplayObject`, `MovieClip`
  timelines, `Shape`, `Bitmap`, `SimpleButton`, `Graphics`, `BitmapData`,
  mouse picking and event dispatch in `Stage`.
* `display/TextField` lays out text like Flash (gutter, leading, alignment,
  word wrap, the HTML subset of the game) with the glyph outlines of the
  embedded fonts.
* `assets/Library` loads the asset pack and answers the display list. It also
  holds the two hooks for languages. `Library::translate` turns every text
  shown into the player's language, static texts drawn in the SWF included,
  and `Library::replaceFont` draws a SWF font with a TrueType file instead,
  for letters the SWF lacks.
* `audio` wraps miniaudio (`Sound`, `SoundChannel`, `SoundManager`).
* `raster` renders animations once into bitmap frames and draws a sorted
  battlefield layer from them, as the original did.
* `core` holds the small tools every game needs. `Signal`, `Tween`,
  disposal (`Trash` releases memory at the start of the next frame), and the
  AS3 number rules (`as3::round`, `as3::random`).

## The game

### Simulation and display

The simulation (`game/sim`) holds every rule of a battle. Soldiers (`Unit`),
squads, strongholds (`KeyNode`), build places, chests, abilities, spells,
incomes, captures, path finding, the computer players. It never reads the
display, so a battle plays the same with or without a screen.

The display observes it. Each simulation object has an `Observer` interface,
and the matching view owns the object and listens to it.

| Simulation | Observer | View |
|---|---|---|
| `Unit` | `Unit::Observer` | `UnitView` |
| `Squad` | `SquadBase::Observer` | `SquadView` |
| `KeyNode`, build place, `Chest` | `NodeContent::Observer` | `StrongholdView`, `BuildPlaceView`, `ChestView` |
| `LevelLogic` | `LevelObserver` | `Level` |

A battle is layered like this.

```
LevelLogic   rules, incomes, captures, roads, splash damage, timers, victory
  LevelAi    the computer players, and the spells (LevelSpells.cpp)
Level        display and the player's hands, selection, drag and drop orders, spells
GameBattle   owns the Level and the HUD, chains the input, scripts the tutorials
BattleScreen hosts the battle, the tutorial panel and the pause menu
```

The simulation uses `as3::random` and the display `cosmeticRandom`, so
visual and sound choices never change the course of a battle.

### Content as data

Everything that can be described is in `data/`, loaded once by `GameData`.
`DATA.md` describes the fields.

| File | Content |
|---|---|
| `game.json` | title, version, window options, links, fonts used in every language |
| `campaigns.json` | campaigns, levels, enemies, medal times, starting mana |
| `units.json` | every unit, its stats, sounds and animation clips |
| `spells.json` | every spell, its effect, banner, sound and edicts |
| `edicts.json` | the edict trees of each race |
| `badges.json` | badges and their conditions |
| `lang/*.json` | translations and the fonts each language needs |
| `fonts/` | TrueType fonts under the SIL Open Font License |

### Languages

English is the language of the code, and each English text is its own key.
Every text shown goes through the translation, whatever its source, the SWF
(fields and static texts), the data files or the code. A language file maps
English texts to translated ones.

* Numbers become `{n}`, so "+15% infantry HP" and "+30% infantry HP" share
  the key "+{n}% infantry HP".
* HTML is translated run by run, the text between two tags.
* A text in capitals without a translation of its own takes the translation
  of its lowercase form, in capitals. "Guards" also translates "GUARDS".
* `\n` separates the lines of a text drawn in the SWF.
* A text without translation shows in English.

`data/lang/fr.json` holds every text of the game, so a new language starts as
a copy of it. `takeover --lang xx --texts texts.json` plays in that language
and writes every text still missing into `texts.json`, the texts of the SWF
included even when the game doesn't show them.

The titles drawn as vector art ("CHOOSE CAMPAIGN", "EDICTS") are pictures,
not texts, and stay in English.

### Saves

Profiles are saved as JSON in `~/.local/share/takeover/profiles.json`
(`TAKEOVER_SAVE_DIR` changes the folder).

## Conventions

* Expert, simple C++. Short functions, the fewest lines that stay clear,
  English everywhere.
* `dispose()` cleans up, the memory is released at the start of the next
  frame (`Trash`), so an object disposed while it runs stays valid until it
  returns.
* Classes built by a timeline call `initScreen()` or `init()` after their
  constructor, since a C++ constructor can't call virtual methods.

## Verification

* **Replays.** `tools/replay.sh record` plays six battles from a fixed seed,
  the computer playing both sides, and the scripts of `tools/replays`, which
  click and drag through the menus and the tutorials like a player. It keeps
  their screenshots.
  `tools/replay.sh check` plays them again after a change and lists the
  screenshots that differ, byte for byte. A refactor must give "No change".
  When only the look changes, the HUD strip of each screenshot shows the
  simulation stayed the same.
* **Options for tests.** `--seed N` fixes every random number, `--level C-L`
  starts a battle directly, `--autoplay` lets the computer play for the
  player, `--script FILE` clicks, drags and takes screenshots without a window.
* **Rendering.** `kiln/tools/clipview` renders any clip at any frame to PNG.
* **Memory.** An AddressSanitizer build
  (`-DCMAKE_CXX_FLAGS="-fsanitize=address,undefined"`) runs the same scripts.

## Third-party libraries

| Library | Role | Why this one |
|---|---|---|
| SDL3 | window, GL context, input, audio device | the standard portable layer |
| OpenGL 3.3 core | rendering | the highest the X220 supports |
| miniaudio | MP3 decoding and mixing | a single file, decodes the SWF sounds as they are |
| cairo | rasterizing shapes and glyphs | exact anti-aliasing, every SWF paint feature |
| stb | PNG reading and writing, TrueType fonts | single headers |
| zlib | SWF decompression | everywhere |
| nlohmann/json | data, saves, languages | the usual choice |

## What was left out

* The online services of the Flash release (Mochi ads, Playtomic statistics,
  Newgrounds medals, cloud saves).
* The library code the game never called, shipped with the original's
  in-house framework.

## What comes next

* Rendering above 30 fps, with the simulation kept at its fixed step.
* The Empire as a playable race, with its own campaign.
* New content, troops, buildings, factions, monsters and spells.
* Multiplayer, in lockstep since the simulation is deterministic.
* Windows that react to the game, like a building turning green when
  affordable.
* More languages.
* Windows support.
