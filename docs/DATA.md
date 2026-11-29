# Game data

The content of the game lives in `data/`, as plain JSON loaded once at start
by `GameData`. This page describes the fields that are not obvious.

## units.json

The kinds of squads.

| Field | Meaning |
|---|---|
| `race`, `type`, `tier` | a stronghold recruits the unit of its race, type and tier. Bandits are the neutral monsters of the maps |
| `count` | soldiers in a squad |
| `damage` | minimum and maximum per hit |
| `attackSpeed` | tenths of a second between two hits |
| `range` | 0 for melee squads. `meleePenalty` is the damage lost in melee |
| `upkeep` | supply used |
| `abilities` | name and optional value, see `game/sim/abilities/Abilities.cpp` |
| `animation` | frames and scale of the battle clips (none for the older art set), attack animation speed, where missiles start and appear, walk animation speed, missile flight time in tenths of a second |
| `sounds` | only the ones that differ from the defaults of the type. Attack sword, shoot bow (siege for Siege), hit arrow (siege), death man (horse for Cavalry, siege), send soldiers (horses, siege, crowd for Magic), cry soldiers (none for Siege) |
| `giant` | large body, longer melee reach |
| `edicts` | edicts that only change this unit, as `cost` (percent of the cost), `extraUnits` (soldiers) and `regeneration` |

## spells.json

The spells. Their order sets their icon frames.

| Field | Meaning |
|---|---|
| `slot` | position in the spell bar, 4 for the ultimate power |
| `cost` | mana. `power` and `time` depend on the spell, time in seconds |
| `unlockedBy` | the edict value that makes the spell available |
| `powerEdict` | edict value that raises the power, in percent |
| `durationEdict` | edict value added to the time |
| `effect` | what casting does, see `game/sim/level/LevelSpells.cpp`. `banner` and `summon` take their clips or unit from the fields of the same name |
| `aiTarget` | where the computer casts it, see `game/sim/level/LevelAi.cpp` |
| `clips` | effects rendered before the battle starts |
| `announcement` | clip shown before an ultimate power strikes |

## edicts.json

The edict trees of the playable races. Each row opens once the campaign has
spent `requires` points, and every point of an edict gives its next level. A
level sets an edict value, see `game/sim/battle/Edicts.h` for the names.

## campaigns.json

The campaigns and their missions.

| Field | Meaning |
|---|---|
| `map` | the level clip of the asset pack, `Level<map>Class` |
| `xp` | experience earned by the first victory |
| `enemies` | the computer players, with the edicts they get on top of their race's starting ones (edict id and level) |
| `startGold` | replaces `start.gold` for this mission |

## badges.json

The achievements shown in the badges room, in this order.

| Field | Meaning |
|---|---|
| `metric` | what the game measures, see `game/progress/Badges.h` |
| `threshold` | the badge unlocks once the metric reaches it |
| `icon` | frame of the badge icon |

## game.json

Title, version, window options, links, and `game.fonts`, the TrueType files
that draw a SWF font in every language (Arial, which the SWF does not embed).

## lang/*.json

One file per language, named by its code (`fr.json`).

* `texts` maps each English text of the game to its translation. A text
  missing, or left empty, shows in English. Numbers become `{n}`, and `\n`
  separates the lines of a text drawn in the art.
* `fonts` names a TrueType file of `data/fonts` to draw a SWF font with,
  when the SWF font lacks letters of the language.

`fr.json` holds every text of the game, so a new language starts as a copy
of it. To list the texts still to translate, play with
`takeover --lang xx --texts texts.json` and copy its entries into the
language file. A text in capitals takes the translation of its lowercase form
when it has none of its own.
