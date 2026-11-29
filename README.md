
![logo](/static/icons/logo.png)

# Takeover Reborn

Recompilation of the Flash strategy game *`Takeover`* (Published by IriySoft, 2011, v1.1.5). 

The goal of this project is to originally have a functionning and stable version with identical behaviour to the original.

Then the code will be reorganized, more adapted to today standards, and add more content to it: better screen support, QoLs. 

Also *new* content could be added easily: new factions, units, buildings, and levels.

The original game, logo, assets, texts and graphics were made and published by [IriySoft](https://iriysoft.com), sponsored as work for hire by [ArmorGames](https://armorgames.com). I am *NOT* affiliated with them. None of what is listed here will be distributed on this repo !

You will need a copy of the game (`.swf`) in order to extract assets and play.

> Status: **playable**. Tested only first campaign until level 4 for now.
> Online services of the Flash release (Mochi ads, Playtomic statistics,
> Newgrounds medals and cloud saves) are left out.
> [docs/PORT_ARCHITECTURE.md](docs/PORT_ARCHITECTURE.md).

## Description

Takeover is a real-time strategy game where you command squads of units to protect your strongholds from enemies and seize their buildings to win. For centuries the Rivadis Empire ruled the continent in its shine and glory. But now it fell into necromancers’ hands and dying. Time for Takeover has come! 

For centuries the Rivadis Empire ruled the continent in its shine and glory. But now it fell into necromancers’ hands and dying. Time for Takeover has come!

Lead one of 3 nations in the battle for Rivadis. Each nation has 5 types of squads, 3 types of strongholds and magic spells. In addition, you can build gold mines, farms to hire more squads, and obelisks to get more mana. (Description from IriySoft)

## How was it made possible ?

Flash games were published as a `.swf` executable, which was runnable by most browsers in the 2010s. It is now deprecated since Flash end of support in 2020. 

I used [JPEXS decompiler](https://github.com/jindrapetrik/jpexs-decompiler) to decompile a `.swf` copy of the game, extract the assets and ActionScript original code.

To make the game working, I also had to rewrite the old game engine: event handling, inputs, vectors, movie clip timelines, screen rendering... It became [Kiln](https://github.com/doruo/kiln), a separate engine for porting Flash games, included here as a git submodule (`kiln/`).

## Quick start (Linux)

```bash
git clone --recursive https://github.com/doruo/takeover-reborn.git
cd takeover-reborn

./install-deps.sh # Execute it once only

./run.sh # Execute it everytime
```

`install-deps.sh` also fetches Kiln and its libraries, so a clone without
`--recursive` works too.

`run.sh` configures and builds the project the first time (a few minutes), converts the original `takeover.swf` into the asset pack (a few seconds), then starts the game. 

Later runs only rebuild what changed.

```bash
./run.sh --fullscreen      # F11 or Alt+Enter toggles it in game
./run.sh --scale 2         # a 1600x1200 window
./run.sh --cheat           # the original developer mode (see below)
```

Saves go to `~/.local/share/takeover/` (`TAKEOVER_SAVE_DIR` overrides it).

If `libsdl3-dev` isn't available (older distributions), CMake downloads and
builds `SDL 3.2.10` automatically (needs network once).

## A release archive to copy elsewhere

```bash
tools/package.sh           # -> dist/takeover-1.1.5-linux-x86_64.tar.gz
```

The archive contains the game, the asset pack and `takeover.sh`: unpack it
anywhere and run `./takeover.sh`. The target machine needs OpenGL 3.3 and
the cairo and zlib libraries (preinstalled on desktop distributions). SDL3
is bundled when the build had to compile it. `cmake --install build
--prefix ~/.local` installs the same files.

## Screenshots

![level_4](/static/screenshots/level_4.png)

![level_2](/static/screenshots/level_2.png)

## Documentation

| Document | What it covers |
|---|---|
| [docs/PORT_ARCHITECTURE.md](docs/PORT_ARCHITECTURE.md) | How the port is organised: asset pipeline, engine, game, what was left out, how it is tested |
| [docs/archive/](docs/archive/README.md) | The original game as decompiled, how it was built and the obfuscated names of its code |
| [docs/CPP_NOTES.md](docs/CPP_NOTES.md) | The C++ techniques used here and why |

## Build

```bash
./build.sh
```

Options: `-DTAKEOVER_BUILD_GAME=OFF` builds only the tools (no SDL needed),
`-DKILN_BUILD_TOOLS=OFF` only the game.

`run.sh` also execute `build.sh` at start. 

Build can be a bit long the first time, then it only update modifications. 

## Tools

```bash
# Play any clip of the game in a window (Space: pause, Right: step, Esc: quit)
./build/kiln/tools/clipview/clipview assets IriySoftIntro

# Render one frame to PNG, cropped to the clip or on the 800x600 stage
./build/kiln/tools/clipview/clipview assets CastleRedClass castle.png --scale 2
./build/kiln/tools/clipview/clipview assets ArmorGamesIntro ag.png --stage --advance 120

# Inspect the SWF: summary, linkage classes, frame-by-frame display lists
./build/kiln/tools/swfdump/swfdump assets/library.swf
./build/kiln/tools/swfdump/swfdump assets/library.swf --classes
./build/kiln/tools/swfdump/swfdump assets/library.swf --class Level1GraphMarkersClass
```

### Automated playtest

The game runs test scripts that click, drag, press keys and take
screenshots, without a visible window:

```bash
SDL_VIDEO_DRIVER=offscreen ./build/game/takeover --assets assets --script test.txt --fast
```

```
# test.txt: one command per line
wait 600                 # let 600 frames run (20 s of game time)
click 400 540            # move the mouse there, press and release
press 450 275            # drag: press here...
move 320 240
release 300 240          # ...release there
key 27                   # a key, by Flash key code (27: Escape)
pick 140 365             # print which object the mouse would hit there
shot screen.png          # screenshot of the 800x600 stage
quit
```

`--fast` runs the frames as fast as possible. This is how the port was
checked, screen by screen and battle by battle.

## Repository layout

```
kiln/               the engine (git submodule)
  swf/              SWF parser: container, timelines, shapes -> draw lists
  vector/           draw list rasterizer (cairo)
  engine/           Flash-like runtime: assets, display list, text, OpenGL renderer, audio, window
  tools/            assetpack, clipview, swfdump, shaperender
  third_party/      fetched single-header libraries (stb, miniaudio, json)
game/               the port of the game: simulation, screens, level display
data/               game content in JSON: units, spells, edicts, campaigns, languages, fonts
tools/              replay.sh, package.sh, fetch_third_parties.sh
packaging/          launcher and readme of the release archive
docs/               design notes, and the decompiled original in docs/archive
run.sh              build and play
```

## Tools and third-parties used

- [Kiln](https://github.com/doruo/kiln) - the engine, under the LGPLv3

- `miniaudio` - for sounds and music

- `nlohmann::json` - for storing and handling data in JSON format for C++.

- `stb` - for handling PNGs and TrueType fonts

- Fonts under the SIL Open Font License, in `data/fonts` - for the letters the original fonts lack

## License

The code of Takeover Reborn is free software under the GNU General Public
License version 3 (see `LICENCE`). The original game, its assets and texts
belong to IriySoft and are not part of it.
