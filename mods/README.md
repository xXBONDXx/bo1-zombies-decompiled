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
| `needs <zone> "<pack>"` | The mod cannot run without that map's zone (a DLC map pack). The menu will not tick it when the file is missing and names the pack. |
| `requires <mod>` | Needs that mod: ticking this one ticks it too, unticking it unticks this one. The menu says so under the description. |
| `conflicts <mod>` | Cannot be on together with that mod: ticking one unticks the other. |
| `stack <mod>` | Whenever this mod is on, that mod's folder is put on the search path too, even if it is not ticked. |
| `set <dvar> <value>` | `+set <dvar> <value>` whenever the mod is on. |
| `set_off <dvar> <value>` | `+set` when the mod is only there because another mod's `stack` named it. |
| `nostack` | The mod has no files of its own, it only sets dvars (an engine option such as the FPS counter): it is not put in `fs_mods`. |
| `option <dvar> bool <default> "<label>" ["<hint>"] [always]` | An On / Off row. |
| `option <dvar> int <default> <min> <max> <step> "<label>" ["<hint>"] [always] [capacity]` | A number row. |
| `option <dvar> choice <default value> "<label>" ["<hint>"] [always]` | A row with a list of values; the `choice <value> "<text>"` lines under it are the values. |
| `zones <map> <zone> ... [if <dvar> ...] [unless <dvar> ...]` | Extra zones (other maps' fastfiles, `bo1_mod_zones`) to load on that map (`*` = every map; the map's own zone is skipped). `if`: only when one of the dvars is on (not 0; a dvar that is not set counts with its option's default). `unless`: not when one of them is on. The game loads at most 10 other maps at once: the menu refuses a selection that needs more, and says when it is above 6 (what has been measured). Maps that are not installed do not count. |

An option's dvar is put on the command line only when its value differs from the default, unless the line says
`always`. `capacity` on a number means "this many zombies alive at once": the game then also raises the engine's own
limits for that number (actors, renderer buffers, network entities; the numbers are `tools/horde_flags.js`'s).

Values and dvar names are single words (letters, digits, `_ . - /`).

Up to 24 mods, 12 options per mod, 12 choices per option. A `mod.cfg` with a mistake is left out of the menu and the
game's console says which line is wrong (`mods menu: mods\<name>\mod.cfg: line 7: ...`).

## The weapon mods

Multipliers, More weapons, Wall weapons, Mystery Box contents, the Wonder Weapons Pack and Pack-a-Box share one
weapon list, `mods/_stack/maps/_modweapons.gsc`: every gun Black Ops zombies ships on any of its maps, with its
Pack-a-Punched name, a display name and a wall price. A weapon only exists in a game when its map's assets are loaded:
this map's, the common zombie assets (Ray Gun, Monkey Bombs and the BO1 guns most maps share), or another map's that a
mod asks for (`zones` lines). The scripts ask the engine (`modweaponloaded`) and skip what is not there, so a weapon
from a map that is not loaded is left out rather than breaking the game.

| mod | what it does |
| --- | --- |
| Multipliers | Percentages for prices (wall guns and ammo, doors, debris, the box), points per hit and kill, starting points, zombies per round, zombie health, the speed ramp, power-up drops. |
| More weapons | Every loaded gun goes in the box; World at War's guns come from Der Riese (and Shi No Numa / Verruckt). |
| Wall weapons | Edit mode: melee at a wall buy to change what it sells (aim + melee: back one, crouch + melee: the original). Saved per map in your config (`wallguns_<map>`), used from the next game. Or a random weapon on every wall. |
| Mystery Box contents | The box picks from the map's list or every loaded weapon, by kind; the box can stay put. Console: `boxcontrol_only "ray_gun_zm thundergun_zm"` for an exact list. The box always offers at least 6 weapons (it leaves out what you already hold, and an empty choice would break it): with fewer picked, the map's own box weapons fill in. Grenades and equipment never come from the box. |
| Wonder Weapons Pack | Thundergun (Kino der Toten), Winter's Howl (Five), Wave Gun, QED, Gersch (Moon), Scavenger, V-R11 (Call of the Dead), 31-79 JGb215 (Shangri-La), Wunderwaffe DG-2 (Der Riese), Matryoshka (Ascension, off by default), on every map. |
| Jet Gun | A wonder weapon made by the engine (`src/bgame/bg_mod_weapons.cpp`): a copy of the Death Machine with no bullets, unlimited ammo and the engine's overheating, named `jetgun_zm` (`jetgun_upgraded_zm` Pack-a-Punched). The script pulls the zombies in a cone in front of you and shreds the ones that reach you. A heat bar shows at the bottom right. It looks like the Death Machine: the Black Ops 6 model is not in this game. |
| Pack-a-Box | A spare box location starts broken. Repair it and every spin gives a Pack-a-Punched wonder weapon you don't have. Needs the Wonder Weapons Pack. |

**DLC map packs.** Black Ops on Steam comes with Kino der Toten and Five. The other zombie maps are DLC: First Strike
(Ascension), Escalation (Call of the Dead), Annihilation (Shangri-La), Rezurrection (Moon, and the four World at War
maps: Nacht der Untoten, Verruckt, Shi No Numa, Der Riese). A mod that borrows from a map you don't have still works,
without that map's weapons: the game skips a map that is not installed (`mod: extra zone ... is not installed` in the
console). Nightmare is the exception: its enemies come from Shangri-La, Call of the Dead and Moon, so the Mods menu
only lets you tick it with those three packs installed (`needs` lines in its `mod.cfg`).

**Free gun pack** (`mods/freeguns`): 15 guns with free models, each a copy of a Black Ops gun with the new model (the
base gun's animations, sounds, damage and reloads): Zap Pistol (Ray Gun), Pulse SMG (MP5K), Ion Rifle (Commando), Plasma
LMG (HK21), Rail Sniper (L96A1), Nova Cannon (China Lake) from Kenney's *Blaster Kit*; Service Pistol (CZ75), Magnum
(Python), Compact SMG (MPL), AK Rifle (Galil), M4 Carbine (M16), Pump Shotgun (Stakeout), Sawed-Off (Olympia), Bolt
Sniper (L96A1), Bullpup (FAMAS) from Quaternius' *Ultimate Gun Pack*. Both are CC0 (free for any use); thanks to
[Kenney](https://kenney.nl) and [Quaternius](https://quaternius.com).

- `tools/weaponkit/weaponkit.py` turns the OBJ models (`tools/weaponkit/sources`, the guns in `pack.json`) into Black
  Ops' model format, textures, the asset list and `mod.csv` (`mods/freeguns/modtools`), and writes the engine's list
  `mods/freeguns/weaponclones.txt` and the script's `_list.gsc`.
- The models must be compiled into `mods\freeguns\mod.ff` with the official **Black Ops Mod Tools** (free on Steam
  with the game: Library, show Tools). Run **Build free guns** in the game folder once: it finds the Mod Tools, copies
  the models into them, runs their converter and linker and installs `mod.ff`. Its log is
  `mods\freeguns\build_weapons.log`.
- In the game the engine makes each gun from `weaponclones.txt` (`src/bgame/bg_mod_weapons.cpp`); without `mod.ff` it
  makes none and the menu entry does nothing (a message says so).
- Where the hands hold each gun is a guess until it is seen in the game: `anchor` in `pack.json` moves it.

Not possible from a mod script, so not done:

- **Weapons from other Call of Duty games** (World at War's own maps aside, Black Ops II, III and later). Their models
  and animations are not in Black Ops, and a script cannot add assets; they would have to be converted into Black Ops
  fastfiles with mod tools first. Every wonder weapon Black Ops zombies has is in the pack.
- **Perk machine and Pack-a-Punch prices.** The original game keeps them inside the machines' own code, so
  Multipliers leaves them as they are.

Known limits, since none of this could be run before it shipped:

- **Loading time and memory.** Each extra map adds loading time and memory (128 MB reserved per map at start-up); the
  full Wonder Weapons Pack loads five or six, with More weapons and Matryoshka up to nine. Six at once has been measured;
  above that the engine's limits were raised for it but it has not been played. If a map fails to load ("Exceeded limit",
  "increase XASSET_ENTRY_POOL_SIZE") or the game runs out of memory, turn some groups off and send the console lines.
- **Visual effects.** Weapons whose scripts come from another map (V-R11, Scavenger, 31-79, Wave Gun, QED, Gersch,
  Matryoshka) are set up the way their home map does it. Their client-side effects use numbers the host map may also
  use, so some effects (a zombie glowing, shrinking or swelling) can be missing or wrong. The weapons should still
  fire and kill.
- **QED off Moon.** Some of its random effects are set up by Moon's doors, perks and power-ups; on another map it
  picks among the rest.
- **The first zombie of a round** can spawn in the same server frame as the round starts, before Multipliers scales
  its health and the round's zombie count.
- **31-79 JGb215 off Shangri-La.** It shrinks zombies into Shangri-La's small zombie models, which other maps may not
  have. If it misbehaves, turn off its group.

The scripts write what they do to `games_mp.log` (`modweapons:`, `multiplier:`, `wallguns:`, `boxcontrol:`,
`wonderweapons:`, `packabox:` lines).

## How a mod runs

The menu turns the ticked mods into the game's start-up commands, the same ones `tools\mod-launcher.hta` builds:
`+set fs_mods "<names>"` puts `mods/<name>` folders on the search path in `order`, on top of `mods/_stack`, and the
options become `+set <dvar> <value>`. Script files in a mod folder win over the game's own. To run code at a map's
start a mod ships `maps/<name>/_hooks.gsc` with a `register()` function (see `mods/_stack/maps/_modstack.gsc` and
any mod here for an example).

`tools/modtest` checks the manifests in this folder against the old launcher's command lines; run it after changing
a `mod.cfg` here (`tools/modtest/README.md`).
