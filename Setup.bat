@echo off
rem One-time setup of the built game: copies the game files from your Call of Duty: Black Ops install (found in your
rem Steam libraries, or you pick the folder) and puts "BO1 Zombies" on your desktop. See README.md.
cd /d "%~dp0"
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0setup.ps1"
if errorlevel 1 goto failed
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0install-desktop.ps1"
if errorlevel 1 goto failed
echo.
echo Done. Start "BO1 Zombies" on your desktop. In the main menu press M for the Mods screen.
pause
exit /b 0
:failed
echo.
echo Setup did not finish (see the message above).
pause
exit /b 1
