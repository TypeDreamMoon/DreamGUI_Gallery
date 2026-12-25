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
$launch += @('-GalleryXRPreview',$stopMode,"-GalleryRenderer=$Renderer","-GalleryMotion=$Motion",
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
if (($lines -match 'GALLERY FAIL|Assertion failed:|Ensure condition failed:|Fatal error:') -or
    @($lines -match "GALLERY XR ready wall=10000 preview=1 renderer=$Renderer\b").Count -ne 1 -or
    !($lines -match "GALLERY XR stereo=0 tracked=0 preview=1 faces=10000 .*motion=$Motion\b") -or
    (!$CheckStreams -and @($lines -match 'GALLERY XR PREVIEW PASS faces=10000 clicks=[1-9]\d*').Count -ne 1)) {
    throw "Incomplete desktop gaze or geometry evidence. See $log"
}
if ($MobilePreview -and !($lines -match 'Feature Level ES3_1 is supported and will be used')) {
    throw "ES3.1 was requested but not confirmed. See $log"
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
