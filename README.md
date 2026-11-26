# BO1 Zombies

Decompiled engine code for Black Ops 1 Zombies, so mods can change the engine itself, not just scripts and maps.

## Play

1. Build the project (Visual Studio with the C++ desktop workload, CMake, and the June 2010 DirectX SDK):

   ```bash
   cmake -B build
   ```

   ```bash
   cmake --build build --config Release
   ```

2. Copy the original game's files next to the build, once (reads your Call of Duty: Black Ops install, about 11 GB):

   ```bash
   powershell -NoProfile -ExecutionPolicy Bypass -File setup.ps1
   ```

3. Put the game on your desktop: double-click `Install on Desktop.bat`. It copies `BO1 Zombies.exe` (built in step 1
   from `tools/launcher`) to the desktop. Double-click that to play. `Play.bat` in this folder starts the game the same way.

The game opens at its own main menu: Zombies, Solo, pick a map.

## Mods

In the main menu press **M** (the `MODS` entry at the bottom left). Tick the mods you want, set their options, and
choose **Apply and restart the game**. They stay on until you untick them; with nothing ticked the game is the
original.

| mod | what it does | maps |
| --- | --- | --- |
| Custom map | Replaces Five with a map built with the map kit (`mods/mapkit`) | Five |
| Horde | The next round starts when the last zombie has spawned; up to 1024 zombies alive at once | every map |
| Nightmare | Every special enemy from the first round, two difficulties | Five, Kino der Toten |
| Sandbox | Five as a test area with pads for every perk, power-up and weapon | Five |
| Zombie counter | Hold Tab: zombies alive and left this round | every map |
| No perk machines | Removes every perk machine | every map |
| FPS counter | A small FPS number at the top left | every map |
| Quick restart | After game over, R restarts the map | every map |
| Multipliers | Prices, points, zombies per round, health, speed, power-up drops as percentages | every map |
| More weapons | Every loaded gun in the box, plus World at War's classics | every map |
| Wall weapons | Change what each wall buy sells (in-game edit mode, saved per map) | every map |
| Mystery Box contents | Choose what the box gives, by kind or by name; box can stay put | every map |
| Wonder Weapons Pack | Every Black Ops wonder weapon on every map | every map |
| Pack-a-Box | Repair a broken box; it only gives Pack-a-Punched wonder weapons (needs the pack) | maps with 2+ box spots |

A mod is a folder in `mods/` with a `mod.cfg` that describes it to the menu. To add your own, see
[mods/README.md](mods/README.md), which also covers the weapon mods' limits.

These mods ship before anyone has played them: the engine changes are type-checked and the menu logic is tested,
but the game scripts have only been checked by reading them. `games_mp.log` in the mod's folder says what each one
did.

![](images/1.webp)

![](images/2.webp)
