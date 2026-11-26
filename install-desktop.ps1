# install-desktop.ps1 - put "BO1 Zombies.exe" on your desktop (once the game is built and setup.ps1 has run).
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File install-desktop.ps1 [-GameDir "D:\somewhere\build\Release"]
#
# Copies the launcher the build made (build\Release\BO1 Zombies.exe, source: tools\launcher) to the desktop and
# remembers where the game is (HKCU\Software\BO1Zombies, GameDir), so the copy on the desktop finds it. Run it again
# if you move the project folder. Nothing else is changed; to undo it, delete the exe from the desktop.
param(
    [string]$GameDir = (Join-Path $PSScriptRoot 'build\Release')
)
$ErrorActionPreference = 'Stop'
if (-not (Test-Path (Join-Path $GameDir 'BO1Zombies.exe'))) {
    throw "The game is not built yet: no BO1Zombies.exe in '$GameDir'. Build the project first (README.md)."
}
$launcher = Join-Path $GameDir 'BO1 Zombies.exe'
if (-not (Test-Path $launcher)) {
    throw "No 'BO1 Zombies.exe' in '$GameDir'. Build the project again: the launcher is the target BO1ZombiesLauncher."
}
$GameDir = (Resolve-Path $GameDir).Path
$desktop = [Environment]::GetFolderPath('Desktop')
Copy-Item $launcher $desktop -Force
New-Item -Path 'HKCU:\Software\BO1Zombies' -Force | Out-Null
Set-ItemProperty -Path 'HKCU:\Software\BO1Zombies' -Name 'GameDir' -Value $GameDir
if (-not (Test-Path (Join-Path $GameDir 'zone'))) {
    "Note: the original game's files are not in $GameDir yet. Run setup.ps1 once before you play."
}
"'BO1 Zombies.exe' is on your desktop ($desktop). It starts the game in $GameDir."
