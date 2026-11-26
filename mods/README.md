# Mods

Every folder here is a mod: `mods/<name>/`. The build copies this folder next to the game (`build\Release\mods\`).
Nothing in it is read unless a mod is turned on, so with no mods the game is the original.

## Turning mods on

In the game's main menu press **M** (the `MODS` entry at the bottom left). Tick the mods you want, set their
options, and choose **Apply and restart the game**. The game closes and starts again with them. They stay on, for
every map you start from the Zombies menu, until you untick them in the same screen.

Keys: mouse wheel or arrows to move, Enter or left click to tick, Left / Right to change a value (PgUp / PgDn change
a number by 10 steps, Home / End jump to its lowest / highest), Esc or right click to go back.

Your selection is saved in `players\bo1_mods.cfg` next to the game. Delete that file to go back to no mods.

A mod that only works on some maps says so in the list ("Five and Kino der Toten"). On any other map it simply does
nothing; the other mods you ticked still run.

## Adding a mod to the menu: `mod.cfg`

A mod shows up in the menu when its folder has a `mod.cfg`. The folder name is the mod's name: letters, digits and
`_`, not starting with `_`. One setting per line; `//` starts a comment; text with spaces goes in "quotes".

```
name "Horde"
description "One or two sentences shown under the list."
order 20
gamedir 1
maps "Five and Kino der Toten" zombie_pentagon zombie_theater
conflicts mapkit
stack zinfo
set horde_hud 0
set_off zinfo 0
nostack
option horde_max_zombies int 128 24 1024 8 "Max zombies at once" "A hint shown when the row is selected." always capacity
option horde_spawn_all bool 0 "Spawn from every window"
option nightmare_level choice 1 "Difficulty"
choice 1 "Nightmare"
choice 2 "Hell"
zones zombie_pentagon zombie_temple zombie_coast if horde_enemy_napalm horde_enemy_sonic unless bo1_mod_mapkit
```

| line | meaning |
| --- | --- |
| `name "<text>"` | The title in the list. Default: the folder name. |
| `description "<text>"` | Shown under the list while the mod's row is selected. |
| `order <n>` | Place in the list and in `fs_mods` (lower first; default 50). A mod that builds the map goes first (mapkit 10), rule changes after it (horde 20, nightmare 30), small add-ons last (zinfo 80, noperks 90). |
| `gamedir <n>` | The mod may be `fs_game`: logs and saves go to `mods/<name>/`. Among the ticked mods the lowest number wins. Leave it out for small add-ons. |
| `maps "<label>" <map> ...` | The mod only works on these maps. The label is shown in the list. On other maps the game leaves the mod's hooks and zones out. Without this line: every map. |
| `conflicts <mod>` | Cannot be on together with that mod: ticking one unticks the other. |
| `stack <mod>` | Whenever this mod is on, that mod's folder is put on the search path too, even if it is not ticked. |
| `set <dvar> <value>` | `+set <dvar> <value>` whenever the mod is on. |
| `set_off <dvar> <value>` | `+set` when the mod is only there because another mod's `stack` named it. |
| `nostack` | The mod has no files of its own, it only sets dvars (an engine option such as the FPS counter): it is not put in `fs_mods`. |
| `option <dvar> bool <default> "<label>" ["<hint>"] [always]` | An On / Off row. |
| `option <dvar> int <default> <min> <max> <step> "<label>" ["<hint>"] [always] [capacity]` | A number row. |
| `option <dvar> choice <default value> "<label>" ["<hint>"] [always]` | A row with a list of values; the `choice <value> "<text>"` lines under it are the values. |
| `zones <map> <zone> ... [if <dvar> ...] [unless <dvar> ...]` | Extra zones (other maps' fastfiles, `bo1_mod_zones`) to load on that map (`*` = every map). `if`: only when one of the dvars is on (set and not 0). `unless`: not when one of them is on. |

An option's dvar is put on the command line only when its value differs from the default, unless the line says
`always`. `capacity` on a number means "this many zombies alive at once": the game then also raises the engine's own
limits for that number (actors, renderer buffers, network entities; the numbers are `tools/horde_flags.js`'s).

Values and dvar names are single words (letters, digits, `_ . - /`).

Up to 24 mods, 12 options per mod, 12 choices per option. A `mod.cfg` with a mistake is left out of the menu and the
game's console says which line is wrong (`mods menu: mods\<name>\mod.cfg: line 7: ...`).

## How a mod runs

The menu turns the ticked mods into the game's start-up commands, the same ones `tools\mod-launcher.hta` builds:
`+set fs_mods "<names>"` puts `mods/<name>` folders on the search path in `order`, on top of `mods/_stack`, and the
options become `+set <dvar> <value>`. Script files in a mod folder win over the game's own. To run code at a map's
start a mod ships `maps/<name>/_hooks.gsc` with a `register()` function (see `mods/_stack/maps/_modstack.gsc` and
any mod here for an example).

`tools/modtest` checks the manifests in this folder against the old launcher's command lines; run it after changing
a `mod.cfg` here (`tools/modtest/README.md`).
