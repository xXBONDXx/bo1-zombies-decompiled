# modtest

A check for the Mods menu's manifest code that runs without the game, on any OS.

`src/qcommon/mod_manifest.cpp` turns `mods/<name>/mod.cfg` and the player's selection into the game's start-up
commands. It includes nothing from the engine, so it builds natively:

```bash
g++ -std=c++17 -O2 -o modtest tools/modtest/modtest.cpp src/qcommon/mod_manifest.cpp
```

```bash
node tools/modtest/check.mjs ./modtest
```

`check.mjs` goes through 4672 selections (every zombie limit the menu can set, every on / off combination of horde's
options, nightmare and Hell, the counter, no-perks, the map-kit maps, on several maps) and compares the dvars the menu
would set with the ones `tools/horde_flags.js` and `tools/nightmare_flags.js` set, which are the command lines the
mods were tested with. It also checks that the command line names as many extra zones as the launcher's (the engine
sizes its memory from that). The few differences that change nothing in the game are listed in the script.

It then checks the features the weapon mods rely on: `requires` (Pack-a-Box ticks the Wonder Weapons Pack), zone
rules that fall back to an option's default, other mods' defaults not counting, the six-map limit, and that every
weapon mod together still fits the command line.

It ends with `0 differ from the launcher`. Run it after changing `mod_manifest.cpp` or a `mod.cfg` of horde,
nightmare, zinfo, noperks or mapkit.

`modtest` by hand:

```bash
./modtest mods list
```

```bash
./modtest mods args players_bo1_mods.cfg
```

```bash
./modtest mods zones zombie_theater players_bo1_mods.cfg
```
