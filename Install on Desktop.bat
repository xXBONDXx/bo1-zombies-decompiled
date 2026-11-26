@echo off
rem Puts "BO1 Zombies.exe" on your desktop (see install-desktop.ps1). Build the game first.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0install-desktop.ps1"
pause
