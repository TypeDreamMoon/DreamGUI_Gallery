#Requires -Version 7.2
# Build the whole target. -Package produces a self-contained Win64 Development folder.
[CmdletBinding()]
param(
    [string]$Engine = $env:DREAMGUI_ENGINE,
    [ValidateRange(1,64)][int]$Jobs = 6,
    [switch]$Package,
    [switch]$IndependentBuild
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
if (!$Engine) { throw 'Pass -Engine <UE 5.8 installation> or set DREAMGUI_ENGINE.' }
$root = Split-Path -Parent $PSScriptRoot
$project = Join-Path $root 'DreamGUI_Gallery.uproject'
$build = Join-Path $Engine 'Engine\Build\BatchFiles\Build.bat'
$uat = Join-Path $Engine 'Engine\Build\BatchFiles\RunUAT.bat'
foreach ($item in $build,$project,(Join-Path $root 'Plugins\DreamGUI\DreamGUI.uplugin'),(Join-Path $root 'Content\Gallery\Maps\L_01_10000Buttons.umap'),
        (Join-Path $root 'Content\Gallery\Maps\L_09_SpatialDesigner.umap')) {
    if (!(Test-Path -LiteralPath $item -PathType Leaf)) { throw "Missing file $item" }
}
$running = Get-CimInstance Win32_Process -Filter "Name='UnrealEditor.exe' OR Name='UnrealEditor-Cmd.exe' OR Name='DreamGUI_Gallery.exe'" |
    Where-Object { $_.CommandLine -and $_.CommandLine.Replace('/','\').IndexOf($root, [StringComparison]::OrdinalIgnoreCase) -ge 0 }
if ($running) { throw 'Close the gallery editor or game before building it.' }
$stamp = (Get-Date -Format 'yyyyMMdd-HHmmss') + '-' + [guid]::NewGuid().ToString('N').Substring(0,6)
$temp = Join-Path $root ".tmp\build-$stamp"
[void](New-Item -ItemType Directory -Path $temp)
$oldTemp,$oldTmp,$oldLog = $env:TEMP,$env:TMP,$env:uebp_LogFolder
try {
    $env:TEMP = $temp
    $env:TMP = $temp
    $env:uebp_LogFolder = Join-Path $temp 'UAT'
    $mutex = if ($IndependentBuild) { '-NoMutex' } else { '-WaitMutex' }
    $targets = @('DreamGUI_GalleryEditor')
    if ($Package) { $targets += 'DreamGUI_Gallery' }
    foreach ($target in $targets) {
        & $build $target Win64 Development "-Project=$project" $mutex -NoEngineChanges -NoHotReloadFromIDE -DisableAdaptiveUnity -ForceUnity "-MaxParallelActions=$Jobs" "-Log=$temp\$target.log"
        $code = $LASTEXITCODE
        if ($code -ne 0) { throw "$target build failed ($code). Logs in $temp" }
    }
    if ($Package) {
        $stage = Join-Path $root "Artifacts\Build-$stamp"
        if (Test-Path -LiteralPath $stage) { throw "Stage already exists. Refusing to replace $stage." }
        & $uat BuildCookRun "-project=$project" -platform=Win64 -target=DreamGUI_Gallery -clientconfig=Development '-map=/Game/Gallery/Maps/L_01_10000Buttons+/Game/Gallery/Maps/L_09_SpatialDesigner' -skipbuildeditor -skipbuild -cook -stage -pak -package "-stagingdirectory=$stage" -nop4 -unattended -utf8output -nocompile -nocompileuat -nodebuginfo '-additionalcookeroptions=-NoHMD -NoSound -unattended -NoSplash'
        $code = $LASTEXITCODE
        if ($code -ne 0) { throw "Package failed ($code). Logs in $temp" }
        $game = Get-Item -LiteralPath (Join-Path $stage 'Windows\DreamGUI_Gallery.exe')
        Write-Host "Gallery ready at $($game.FullName)"
    }
} finally {
    $env:TEMP,$env:TMP,$env:uebp_LogFolder = $oldTemp,$oldTmp,$oldLog
}
