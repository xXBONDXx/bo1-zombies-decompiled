# package.ps1 - the game folder the installer installs, from a Release build (the GitHub build runs this):
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\package.ps1 [-Out dist\BO1Zombies]
#
# One flat folder: the game (BO1Zombies.exe), the launcher ("BO1 Zombies.exe", which copies the original game's files
# from the player's Black Ops install on its first start), mods\, main\ (the base data), the engine's own DLLs and the
# Visual C++ runtime. No files of Call of Duty: Black Ops itself. installer\BO1Zombies.iss turns it into
# BO1Zombies-Setup.exe.
param(
    [string]$Out = (Join-Path $PSScriptRoot '..\dist\BO1Zombies')
)
$ErrorActionPreference = 'Stop'
$root = Resolve-Path (Join-Path $PSScriptRoot '..')
$rel = Join-Path $root 'build\Release'
foreach ($f in 'BO1Zombies.exe', 'BO1 Zombies.exe') {
    if (-not (Test-Path (Join-Path $rel $f))) { throw "no build: $rel\$f (build the Release configuration first)" }
}
if (Test-Path $Out) { Remove-Item $Out -Recurse -Force }
New-Item -ItemType Directory -Force $Out | Out-Null
Copy-Item (Join-Path $rel 'BO1Zombies.exe'), (Join-Path $rel 'BO1 Zombies.exe') $Out
Copy-Item (Join-Path $root 'mods') (Join-Path $Out 'mods') -Recurse
Copy-Item (Join-Path $root 'data\main') (Join-Path $Out 'main') -Recurse
# the engine's own DLLs (the launcher never replaces them with the install's older ones)
Copy-Item (Join-Path $root 'src\binklib\binkw32.dll') $Out
Copy-Item (Join-Path $root 'src\steam\redistributable_bin\*.dll') $Out
# the Visual C++ runtime (x86), so nothing has to be installed
$crt = Get-ChildItem 'C:\Program Files*\Microsoft Visual Studio\*\*\VC\Redist\MSVC\*\x86\Microsoft.VC14*.CRT' -Directory -ErrorAction SilentlyContinue |
    Sort-Object FullName | Select-Object -Last 1
if ($crt) { Copy-Item (Join-Path $crt.FullName '*.dll') $Out } else { Write-Warning 'Visual C++ runtime not found: not packaged' }
Copy-Item (Join-Path $root 'README.md') $Out
# the free gun pack: compiled on the player's PC with the Black Ops Mod Tools (mods\freeguns\build_weapons.ps1)
Copy-Item (Join-Path $root 'Build free guns.bat') $Out
if (-not (Test-Path (Join-Path $Out 'mods\freeguns\modtools\mod.csv'))) { Write-Warning 'mods\freeguns\modtools is missing: run tools\weaponkit\weaponkit.py first' }
"packaged: $Out"
Get-ChildItem $Out | Select-Object Name, Length | Format-Table -AutoSize
