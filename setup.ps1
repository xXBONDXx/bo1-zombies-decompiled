# setup.ps1 - copy your Call of Duty: Black Ops install next to the built game (one time, about 11 GB).
#
#   powershell -NoProfile -ExecutionPolicy Bypass -File setup.ps1 [-GameDir "D:\Games\Call of Duty Black Ops"]
#
# Setup.bat runs this and then install-desktop.ps1. Without -GameDir it looks in every Steam library (Steam's
# libraryfolders.vdf), then asks for the folder. The game runs from build\Release and reads the original game's files
# (zone\, main\*.iwd, videos, DLLs) from there. Your Steam install is only read, never changed. BlackOps.exe and
# BlackOpsMP.exe are not copied.
param(
    [string]$GameDir = ''
)
$ErrorActionPreference = 'Stop'

function Test-GameDir([string]$dir) { return $dir -and (Test-Path (Join-Path $dir 'zone')) -and (Test-Path (Join-Path $dir 'main')) }

function Find-GameDir {
    $steamRoots = @()
    foreach ($key in 'HKCU:\Software\Valve\Steam', 'HKLM:\SOFTWARE\WOW6432Node\Valve\Steam', 'HKLM:\SOFTWARE\Valve\Steam') {
        $p = (Get-ItemProperty -Path $key -ErrorAction SilentlyContinue)
        if ($p.SteamPath) { $steamRoots += $p.SteamPath }
        if ($p.InstallPath) { $steamRoots += $p.InstallPath }
    }
    $steamRoots += 'C:\Program Files (x86)\Steam', 'C:\Program Files\Steam'
    $libraries = @()
    foreach ($root in ($steamRoots | Select-Object -Unique)) {
        $libraries += $root
        $vdf = Join-Path $root 'steamapps\libraryfolders.vdf'
        if (Test-Path $vdf) {
            foreach ($m in [regex]::Matches((Get-Content $vdf -Raw), '"path"\s+"([^"]+)"')) { $libraries += $m.Groups[1].Value -replace '\\\\', '\' }
        }
    }
    foreach ($lib in ($libraries | Select-Object -Unique)) {
        $dir = Join-Path $lib 'steamapps\common\Call of Duty Black Ops'
        if (Test-GameDir $dir) { return $dir }
    }
    return $null
}

if (-not $GameDir) { $GameDir = Find-GameDir }
if (-not (Test-GameDir $GameDir)) {
    Add-Type -AssemblyName System.Windows.Forms
    $dialog = New-Object System.Windows.Forms.FolderBrowserDialog
    $dialog.Description = 'Where is Call of Duty: Black Ops installed? Pick the folder that holds BlackOps.exe.'
    while ($true) {
        if ($dialog.ShowDialog() -ne [System.Windows.Forms.DialogResult]::OK) { throw 'No Black Ops folder picked: nothing was copied.' }
        if (Test-GameDir $dialog.SelectedPath) { $GameDir = $dialog.SelectedPath; break }
        [System.Windows.Forms.MessageBox]::Show('That folder has no zone and main folders. Pick the folder that holds BlackOps.exe.', 'BO1 Zombies') | Out-Null
    }
}
"Black Ops found in $GameDir"
$dst = Join-Path $PSScriptRoot 'build\Release'
if (-not (Test-Path (Join-Path $dst 'BO1Zombies.exe'))) {
    throw "The game is not built: no BO1Zombies.exe in $dst. Download the built game (README.md) or build it first."
}
"copying the game files to $dst (about 11 GB, this takes a few minutes)..."
# players\ (your own profile and settings) is left out: the game makes a fresh one. The built game's own files are
# kept: the exe names and the engine's two DLLs are excluded.
robocopy $GameDir $dst *.* /S /E /XF BlackOps.exe BlackOpsMP.exe binkw32.dll steam_api.dll /XD (Join-Path $GameDir 'players') /NDL /NFL /NP /R:1 /W:1
if ($LASTEXITCODE -ge 8) { throw "robocopy failed ($LASTEXITCODE)" }
# the engine's own DLLs replace the install's older ones (the exe is built against this Steam SDK and Bink); a packaged
# download has them in build\Release already
foreach ($dll in (Join-Path $PSScriptRoot 'src\binklib\binkw32.dll'), (Join-Path $PSScriptRoot 'src\steam\redistributable_bin\*.dll')) {
    if (Test-Path $dll) { Copy-Item $dll $dst -Force }
}
# runtimes the exe needs that a fresh Windows lacks, put next to the exe so nothing has to be installed:
# DirectX 9 (d3dx9_43, xinput1_3) out of the game's own Redist\DirectX, Visual C++ 2015-2022 (x86) out of Visual Studio
$dx = Join-Path $dst 'Redist\DirectX'
expand.exe (Join-Path $dx 'Jun2010_d3dx9_43_x86.cab') "-F:d3dx9_43.dll" $dst | Out-Null
expand.exe (Join-Path $dx 'APR2007_xinput_x86.cab') "-F:xinput1_3.dll" $dst | Out-Null
foreach ($f in 'd3dx9_43.dll', 'xinput1_3.dll') { if (-not (Test-Path (Join-Path $dst $f))) { throw "could not extract $f from $dx" } }
if (-not (Test-Path (Join-Path $dst 'vcruntime140.dll'))) {
    $crt = Get-ChildItem 'C:\Program Files*\Microsoft Visual Studio\*\*\VC\Redist\MSVC\*\x86\Microsoft.VC14*.CRT' -Directory -ErrorAction SilentlyContinue |
        Sort-Object FullName | Select-Object -Last 1
    if ($crt) { Copy-Item (Join-Path $crt.FullName 'msvcp140.dll'), (Join-Path $crt.FullName 'vcruntime140.dll') $dst -Force }
    else { 'Visual C++ runtime not found: if the game does not start, install the "Visual C++ Redistributable 2015-2022 (x86)"' }
}
"game files ready in $dst"
