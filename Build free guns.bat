@echo off
rem Compiles the free gun pack (mods\freeguns) with the Black Ops Mod Tools: once, and after an update. See mods\README.md.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0mods\freeguns\build_weapons.ps1"
pause
