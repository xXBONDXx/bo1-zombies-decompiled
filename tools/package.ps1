# package.ps1 - the ready-to-play folder from a Release build (the GitHub build runs this; it works on a PC too):
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\package.ps1 [-Out dist\BO1Zombies]
#
# Layout: Setup.bat, setup.ps1, install-desktop.ps1, Play.bat, README.md at the top, and build\Release with the game,
# the desktop launcher, mods\, main\ (the base data), the engine's own DLLs and the Visual C++ runtime. No game files
# from Call of Duty: Black Ops: Setup.bat copies those from the player's own install.
param(
    [string]$Out = (Join-Path $PSScriptRoot '..\dist\BO1Zombies')
)
$ErrorActionPreference = 'Stop'
$root = Resolve-Path (Join-Path $PSScriptRoot '..')
$rel = Join-Path $root 'build\Release'
if (-not (Test-Path (Join-Path $rel 'BO1Zombies.exe'))) { throw "no build: $rel\BO1Zombies.exe (build the Release configuration first)" }
if (Test-Path $Out) { Remove-Item $Out -Recurse -Force }
$dst = Join-Path $Out 'build\Release'
New-Item -ItemType Directory -Force $dst | Out-Null
Copy-Item (Join-Path $rel 'BO1Zombies.exe'), (Join-Path $rel 'BO1 Zombies.exe') $dst
if (Test-Path (Join-Path $rel 'BO1Zombies.pdb')) { Copy-Item (Join-Path $rel 'BO1Zombies.pdb') $dst }
# mods\ and main\ are copied next to the exe by the build (copy_mods, copy_base_data); take them from the source
Copy-Item (Join-Path $root 'mods') (Join-Path $dst 'mods') -Recurse
Copy-Item (Join-Path $root 'data\main') (Join-Path $dst 'main') -Recurse
# the engine's own DLLs (they replace the install's older ones: setup.ps1 copies the game first, then these again)
Copy-Item (Join-Path $root 'src\binklib\binkw32.dll') $dst
Copy-Item (Join-Path $root 'src\steam\redistributable_bin\*.dll') $dst
# the Visual C++ runtime (x86) from this machine's Visual Studio, so nothing has to be installed
$crt = Get-ChildItem 'C:\Program Files*\Microsoft Visual Studio\*\*\VC\Redist\MSVC\*\x86\Microsoft.VC14*.CRT' -Directory -ErrorAction SilentlyContinue |
    Sort-Object FullName | Select-Object -Last 1
if ($crt) { Copy-Item (Join-Path $crt.FullName '*.dll') $dst }
foreach ($f in 'Setup.bat', 'setup.ps1', 'install-desktop.ps1', 'Play.bat', 'README.md') { Copy-Item (Join-Path $root $f) $Out }
"packaged: $Out"
Get-ChildItem $dst | Select-Object Name, Length | Format-Table -AutoSize
