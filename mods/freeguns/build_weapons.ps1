# build_weapons.ps1 - compiles the free gun pack's models into mods\freeguns\mod.ff with the Black Ops Mod Tools.
#
#   "Build free guns.bat" in the game folder runs this. Needs "Call of Duty: Black Ops - Mod Tools" (free on Steam with the
#   game: Library, show Tools). Writes only into the Mod Tools' own folders (model_export\freeguns, texture_assets\freeguns,
#   source_data\freeguns.gdt, mods\freeguns) and this game's mods\freeguns\mod.ff. Everything it does goes to
#   mods\freeguns\build_weapons.log: send that file if it fails.
param(
    [string]$BlackOps = ''
)
$ErrorActionPreference = 'Stop'
$here = $PSScriptRoot                                   # <game>\mods\freeguns
$log = Join-Path $here 'build_weapons.log'
"BO1 Zombies free gun pack build, $(Get-Date)" | Set-Content $log
function Say([string]$text) { $text | Tee-Object -FilePath $log -Append }

function Test-ModTools([string]$dir) { return $dir -and (Test-Path (Join-Path $dir 'bin\linker_pc.exe')) -and (Test-Path (Join-Path $dir 'bin\converter.exe')) }

function Find-BlackOps {
    $roots = @()
    foreach ($key in 'HKCU:\Software\Valve\Steam', 'HKLM:\SOFTWARE\WOW6432Node\Valve\Steam', 'HKLM:\SOFTWARE\Valve\Steam') {
        $p = Get-ItemProperty -Path $key -ErrorAction SilentlyContinue
        if ($p.SteamPath) { $roots += $p.SteamPath }
        if ($p.InstallPath) { $roots += $p.InstallPath }
    }
    $roots += 'C:\Program Files (x86)\Steam', 'C:\Program Files\Steam'
    $libs = @()
    foreach ($r in ($roots | Select-Object -Unique)) {
        $libs += $r
        $vdf = Join-Path $r 'steamapps\libraryfolders.vdf'
        if (Test-Path $vdf) { foreach ($m in [regex]::Matches((Get-Content $vdf -Raw), '"path"\s+"([^"]+)"')) { $libs += $m.Groups[1].Value -replace '\\\\', '\' } }
    }
    foreach ($l in ($libs | Select-Object -Unique)) {
        $d = Join-Path $l 'steamapps\common\Call of Duty Black Ops'
        if (Test-ModTools $d) { return $d }
    }
    return $null
}

try {
    if (-not $BlackOps) { $BlackOps = Find-BlackOps }
    if (-not (Test-ModTools $BlackOps)) {
        Add-Type -AssemblyName System.Windows.Forms
        [System.Windows.Forms.MessageBox]::Show("The Black Ops Mod Tools were not found.`n`nIn Steam: Library, tick Tools in the filter, install 'Call of Duty: Black Ops - Mod Tools', then run this again.`n`nIf they are installed somewhere unusual, pick the Black Ops folder (the one with bin\linker_pc.exe) next.", 'Build free guns') | Out-Null
        $dialog = New-Object System.Windows.Forms.FolderBrowserDialog
        $dialog.Description = 'The Call of Duty Black Ops folder with the Mod Tools (bin\linker_pc.exe)'
        if ($dialog.ShowDialog() -ne [System.Windows.Forms.DialogResult]::OK -or -not (Test-ModTools $dialog.SelectedPath)) { throw 'No Black Ops Mod Tools: nothing was built.' }
        $BlackOps = $dialog.SelectedPath
    }
    Say "Mod Tools: $BlackOps"
    $src = Join-Path $here 'modtools'
    if (-not (Test-Path (Join-Path $src 'mod.csv'))) { throw "The pack's sources are missing ($src). Reinstall BO1 Zombies." }

    # the models, textures and asset list into the Mod Tools' folders
    foreach ($pair in @(@('model_export\freeguns', 'model_export\freeguns'), @('texture_assets\freeguns', 'texture_assets\freeguns'))) {
        $to = Join-Path $BlackOps $pair[1]
        New-Item -ItemType Directory -Force $to | Out-Null
        Copy-Item (Join-Path $src "$($pair[0])\*") $to -Force
    }
    Copy-Item (Join-Path $src 'source_data\freeguns.gdt') (Join-Path $BlackOps 'source_data\freeguns.gdt') -Force
    $modDir = Join-Path $BlackOps 'mods\freeguns'
    New-Item -ItemType Directory -Force $modDir | Out-Null
    Copy-Item (Join-Path $src 'mod.csv') (Join-Path $modDir 'mod.csv') -Force
    Say "copied the models, textures, source_data\freeguns.gdt and mods\freeguns\mod.csv"

    $bin = Join-Path $BlackOps 'bin'
    Push-Location $bin
    try {
        # the converter: the models and materials (the first run of the Mod Tools can take a long time)
        Say "converter (this can take several minutes the first time)..."
        & (Join-Path $bin 'converter.exe') -nopause -n -nospam 2>&1 | Tee-Object -FilePath $log -Append | Select-Object -Last 15
        Say "converter exit code $LASTEXITCODE"
        # the linker: mod.ff of mods\freeguns\mod.csv
        Say "linker..."
        & (Join-Path $bin 'linker_pc.exe') -nopause -language english -moddir freeguns mod 2>&1 | Tee-Object -FilePath $log -Append | Select-Object -Last 15
        Say "linker exit code $LASTEXITCODE"
    } finally { Pop-Location }

    $built = @((Join-Path $modDir 'mod.ff'), (Join-Path $BlackOps 'zone_out\freeguns\mod.ff'), (Join-Path $BlackOps 'zone_out\mod.ff')) | Where-Object { Test-Path $_ } | Select-Object -First 1
    if (-not $built) { throw "The linker made no mod.ff (see $log)." }
    Copy-Item $built (Join-Path $here 'mod.ff') -Force
    Say "built: $built -> $(Join-Path $here 'mod.ff')"
    Say "Done. Start BO1 Zombies, press M and tick 'Free gun pack'."
    exit 0
} catch {
    Say "FAILED: $($_.Exception.Message)"
    exit 1
}
