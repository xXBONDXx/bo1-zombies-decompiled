@echo off
rem Black Ops 1 Zombies. Opens at its own main menu: Zombies, Solo, pick a map.
rem Mods: the main menu's MODS entry (key M). What you tick there stays on until you untick it; nothing ticked is the
rem original game. The same start as "BO1 Zombies.exe" on the desktop (install-desktop.ps1). See README.md.
set "GAME=%~dp0build\Release"
if not exist "%GAME%\BO1Zombies.exe" (echo Game not found in %GAME% & pause & exit /b 1)
cd /d "%GAME%"
start "" "%GAME%\BO1Zombies.exe" +set bo1_zombies 1 +set fs_b "%GAME%" +set fs_h "%GAME%" +set logfile 2 +set net_ip 127.0.0.1 +set r_fullscreen 0 +set r_borderless 1 +set vid_xpos 0 +set vid_ypos 0
