#Requires -Version 7.2
# Collect a single, untracked desktop camera preview. Never classify this as a hardware run.
[CmdletBinding(DefaultParameterSetName='Package')]
param(
    [Parameter(Mandatory,ParameterSetName='Package')][string]$Executable,
    [Parameter(Mandatory,ParameterSetName='Editor')][string]$Engine,
    [Parameter(ParameterSetName='Editor')][switch]$MobilePreview,
    [ValidateSet('Mesh','Instanced','Gpu')][string]$Renderer='Gpu',
    [ValidateSet('Wave','Still','Spin','Color')][string]$Motion='Wave',
    [ValidateRange(30,1800)][int]$TimeoutSeconds=900,
    [switch]$CheckStreams,
    [switch]$Workshop,
    [ValidateSet('en','zh')][string]$Language='zh',
    [switch]$DryRun
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$root = Split-Path -Parent $PSScriptRoot
$id = (Get-Date -Format 'yyyyMMdd-HHmmss') + '-' + [guid]::NewGuid().ToString('N').Substring(0,6)
$folder = Join-Path $root "Saved\Spatial\$id"
$log = Join-Path $folder 'run.log'
$launch = @()
if ($PSCmdlet.ParameterSetName -eq 'Editor') {
    $exe = Get-Item -LiteralPath (Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe')
    $cwd = $root
    $launch += @(('"{0}"' -f (Join-Path $root 'DreamGUI_Gallery.uproject')), '-game')
    if ($MobilePreview) { $launch += @('-d3d11','-FeatureLevelES31') }
    $pictures = Join-Path $root 'Saved\Screenshots'
} else {
    $exe = Get-Item -LiteralPath $Executable
    if ($exe.Name -ne 'DreamGUI_Gallery.exe' -or !(Test-Path -LiteralPath (Join-Path $exe.DirectoryName 'DreamGUI_Gallery\Content\Paks'))) {
        throw 'Provide the root executable of the packaged Win64 Gallery.'
    }
    $cwd = $exe.DirectoryName
    $pictures = Join-Path $cwd 'DreamGUI_Gallery\Saved\Screenshots'
}
if ($CheckStreams -and ($Renderer -ne 'Gpu' -or $MobilePreview)) { throw 'Use a desktop GPU renderer for the stream-reuse check.' }
$stopMode = if ($CheckStreams) { '-Seconds=18' } else { '-GalleryExit' }
if ($Workshop -and $CheckStreams) { throw 'The upload check needs the button wall.' }
$mode = if ($Workshop) { '-GalleryWorkshopXRPreview' } else { '-GalleryXRPreview' }
$launch += @($mode,$stopMode,"-GalleryLanguage=$Language","-GalleryRenderer=$Renderer","-GalleryMotion=$Motion",
    '-NoHMD','-NoSplash','-unattended','-NoP4','-NoSound','-NoLiveCoding','-NoVSync','-Windowed','-RenderOffScreen',
    '-ForceRes','-ResX=1600','-ResY=900',('-abslog="{0}"' -f $log))
if ($DryRun) { Write-Output ('"{0}" {1}' -f $exe.FullName, ($launch -join ' ')); return }
[void][IO.Directory]::CreateDirectory($folder)
$start = [datetime]::UtcNow
$game = Start-Process -FilePath $exe.FullName -ArgumentList $launch -WorkingDirectory $cwd -WindowStyle Hidden -PassThru
try {
    if (!$game.WaitForExit($TimeoutSeconds * 1000)) {
        if (!$game.HasExited) { $game.Kill($true); $game.WaitForExit() }
        throw "Preview timeout. See $log"
    }
    if ($game.ExitCode -ne 0) { throw "Preview exited with $($game.ExitCode). See $log" }
} finally { $game.Dispose() }
$lines = Get-Content -LiteralPath $log -Encoding utf8
if ($MobilePreview -and !($lines -match 'Feature Level ES3_1 is supported and will be used')) {
    throw "ES3.1 was requested but not confirmed. See $log"
}
if ($Workshop) {
    $pass = @($lines -match 'WORKSHOP XR PASS ')
    if (($lines -match 'GALLERY FAIL|Assertion failed:|Ensure condition failed:|Fatal error:|Unhandled Exception:|has no glyph|Failed to compile Material|Missing cached shader map for material .*will use default') -or
        @($lines -match 'WORKSHOP XR ready hands=2 preview=1').Count -ne 1 -or
        $pass.Count -ne 1 -or $pass[0] -notmatch 'WORKSHOP XR PASS hands=2 labels=4 mesh=1 simultaneous=1 dir=(.+)$') {
        throw "Incomplete dual-controller preview. See $log"
    }
    $source = [IO.Path]::GetFullPath($Matches[1].Trim())
    if ((Split-Path $source -Leaf) -notmatch '^[A-Fa-f0-9]{32}$' -or
        (Split-Path $source -Parent) -ne [IO.Path]::GetFullPath((Join-Path (Split-Path $pictures -Parent) 'WorkshopXR'))) {
        throw 'Unexpected XR workshop capture folder.'
    }
    Add-Type -AssemblyName System.Drawing
    foreach ($name in 'Workbench','Exploded','Picked','Recording','Hands') {
        $image = Get-Item -LiteralPath (Join-Path $source "$name.png")
        if ($image.LastWriteTimeUtc -lt $start -or $image.Length -lt 8192) { throw "Missing fresh $name preview." }
        $bitmap = [Drawing.Bitmap]::new($image.FullName)
        try {
            if ($bitmap.Width -ne 1600 -or $bitmap.Height -ne 900) { throw "Incorrect $name size." }
            $lit = 0
            for ($y=270; $y -lt 655; $y+=9) {
                for ($x=257; $x -lt 1045; $x+=9) {
                    if ($bitmap.GetPixel($x,$y).G -gt 124) { $lit++ }
                }
            }
            if ($lit -lt 120) { throw "Insufficient model pixels on $name ($lit)." }
        } finally { $bitmap.Dispose() }
        Copy-Item -LiteralPath $image.FullName -Destination (Join-Path $folder $image.Name)
    }
    Write-Host "Verified two simulated hands, four zones, mesh picking and recording. Files in $folder"
    return
}
if (($lines -match 'GALLERY FAIL|Assertion failed:|Ensure condition failed:|Fatal error:') -or
    @($lines -match "GALLERY XR ready wall=10000 preview=1 renderer=$Renderer\b").Count -ne 1 -or
    !($lines -match "GALLERY XR stereo=0 tracked=0 preview=1 faces=10000 .*motion=$Motion\b") -or
    (!$CheckStreams -and @($lines -match 'GALLERY XR PREVIEW PASS faces=10000 clicks=[1-9]\d*').Count -ne 1)) {
    throw "Incomplete desktop gaze or geometry evidence. See $log"
}
if ($Renderer -eq 'Gpu') {
    $clock = if ($MobilePreview) { 'bound=0 cpu=10000' } else { 'bound=10000 cpu=0' }
    if (!($lines -match "GALLERY CLOCK $clock\b")) { throw "Unexpected animation binding. See $log" }
}
if ($CheckStreams) {
    # Keep the wave running while the status label changes several times.
    $ticks = @($lines -match 'GALLERY XR stereo=')
    $stable = @($ticks | Select-Object -Skip 2)
    if (@($lines -match 'GALLERY XR click source=GAZE index=5062 count=1\b').Count -ne 1 -or
        !($lines -match 'GALLERY XR ready wall=10000 preview=1 renderer=Gpu bands=10\b') -or $stable.Count -lt 2) {
        throw "Missing staged wall, central gaze or sustained counters. See $log"
    }
    $steps = @($lines -match 'GALLERY XR loading buttons=' | ForEach-Object {
        if ($_ -match 'loading buttons=(\d+) elapsedMs=') { [int]$Matches[1] }
    })
    if (($steps -join ',') -ne '2500,5000,7500') { throw "Unexpected wall startup sequence. See $log" }
    foreach ($line in $stable) {
        if ($line -notmatch "GALLERY XR stereo=0 tracked=0 preview=1 faces=10000 frames=([1-9]\d*) .*motion=$Motion paused=0 renderer=Gpu gpu=10000 cpu=0 animated=([\d.]+) uploads=0(?:\.0+)?\b" -or
            [double]$Matches[2] -le 0) { throw "An animated window re-uploaded instances or lost its draw. See $log" }
    }
    Write-Host "Verified $($stable.Count) stable windows with no instance stream uploads. Files in $folder"
    return
}
$images = @(Get-ChildItem -LiteralPath $pictures -File -Recurse -Filter 'GallerySpatialPreview*.png' |
    Where-Object { $_.LastWriteTimeUtc -ge $start -and $_.Length -gt 0 })
if ($images.Count -ne 1) { throw "Expected one new preview image, found $($images.Count)." }
Copy-Item -LiteralPath $images[0].FullName -Destination (Join-Path $folder 'preview.png')
Write-Host "Verified desktop preview. Files in $folder"
