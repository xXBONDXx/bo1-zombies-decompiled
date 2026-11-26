# BO1 Zombies

Decompiled engine code for Black Ops 1 Zombies, so mods can change the engine itself, not just scripts and maps.

## Play

1. Download **[BO1Zombies-Setup.exe](https://github.com/xXBONDXx/bo1-zombies-decompiled/releases/latest/download/BO1Zombies-Setup.exe)**
   (the latest build, on this repository's Releases page).
2. Run it. It installs the game, puts **BO1 Zombies** on your desktop and starts it.
3. The first start makes the game's own copy of the Call of Duty: Black Ops files it needs, once, about 11 GB. It finds
   Black Ops in your Steam libraries, or asks where it is (any copy of Black Ops works). After that BO1 Zombies is a
   separate game in its own folder: it does not need Steam running, nor the Black Ops install, which is only read.

The game opens at its own main menu: Zombies, Solo, pick a map. Uninstall it from Windows' Apps list.

Windows may warn that the installer is from an unknown publisher (it is not signed): choose "More info", then
"Run anyway".

### Build it yourself

The download is made by `.github/workflows/build.yml` on every push. To build on your own PC instead: Visual Studio
2022 with the C++ desktop workload, and the June 2010 DirectX SDK.

```bash
cmake -B build -A Win32
```

```bash
cmake --build build --config Release
```

Then start `build\Release\BO1 Zombies.exe`: its first start copies the Black Ops files next to the game, as above.
`Install on Desktop.bat` copies it to your desktop.

## Mods

In the main menu press **M** (the `MODS` entry at the bottom left). Tick the mods you want, set their options, and
choose **Apply and restart the game**. They stay on until you untick them; with nothing ticked the game is the
original.

| mod | what it does | maps |
| --- | --- | --- |
| Custom map | Replaces Five with a map built with the map kit (`mods/mapkit`) | Five |
| Horde | The next round starts when the last zombie has spawned; up to 1024 zombies alive at once | every map |
| Nightmare | Every special enemy from the first round, two difficulties (needs the Annihilation, Escalation and Rezurrection packs) | Five, Kino der Toten |
| Sandbox | Five as a test area with pads for every perk, power-up and weapon | Five |
| Zombie counter | Hold Tab: zombies alive and left this round | every map |
| No perk machines | Removes every perk machine | every map |
| FPS counter | A small FPS number at the top left | every map |
| Quick restart | After game over, R restarts the map | every map |
| Multipliers | Prices, points, zombies per round, health, speed, power-up drops as percentages | every map |
| More weapons | Every loaded gun in the box, plus World at War's classics | every map |
| Wall weapons | Change what each wall buy sells (in-game edit mode, saved per map) | every map |
| Mystery Box contents | Choose what the box gives, by kind or by name; box can stay put | every map |
| Wonder Weapons Pack | Every Black Ops wonder weapon on every map (each from its home map: DLC maps need their pack) | every map |
| Free gun pack | 15 new guns with free CC0 models (Kenney's blasters, Quaternius' guns); build once with "Build free guns" (needs the Black Ops Mod Tools) | every map |
| Jet Gun | A new wonder weapon: hold fire to pull zombies into its intake and shred them; overheats (heat bar). Built by the engine from the Death Machine | every map |
| Pack-a-Box | Repair a broken box; it only gives Pack-a-Punched wonder weapons (needs the pack) | maps with 2+ box spots |

A mod is a folder in `mods/` with a `mod.cfg` that describes it to the menu. To add your own, see
[mods/README.md](mods/README.md), which also covers the weapon mods' limits.

These mods ship before anyone has played them: the engine changes are type-checked and the menu logic is tested,
but the game scripts have only been checked by reading them. `games_mp.log` in the mod's folder says what each one
did.

![](images/1.webp)

![](images/2.webp)
