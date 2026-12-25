#Requires -Version 7.2
# Drive the packaged game's real pointer route and capture the gallery without moving the desktop cursor.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Executable,
    [int]$Width = 1920,
    [int]$Height = 1080,
    [ValidateSet('Mesh','Instanced','Gpu')][string]$Renderer = 'Mesh',
    [switch]$Movie
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$exe = Get-Item -LiteralPath $Executable
if ($exe.Name -notmatch '^DreamGUI_Gallery(-Win64-Development)?\.exe$') { throw 'Expected the packaged Gallery game.' }
if ($Movie) { $encoder = (Get-Command ffmpeg -ErrorAction Stop).Source }
$root = Split-Path -Parent $PSScriptRoot
$id = (Get-Date -Format 'yyyyMMdd-HHmmss') + '-' + [guid]::NewGuid().ToString('N').Substring(0,6)
$out = Join-Path $root "Saved\Tours\$id"
[void](New-Item -ItemType Directory -Path $out)
$log = Join-Path $out 'run.log'
$launch = @('-GalleryTour','-GalleryExit','-unattended','-Windowed','-RenderOffScreen','-ForceRes',"-ResX=$Width","-ResY=$Height",'-NoVSync',
    '-NoSound','-NoSplash','-NoHMD',('-abslog="{0}"' -f $log))
if ($Movie) { $launch += '-GalleryMovie' }
if ($Renderer -ne 'Mesh') { $launch += "-GalleryRenderer=$Renderer" }
$game = Start-Process -FilePath $exe.FullName -ArgumentList $launch -WindowStyle Hidden -WorkingDirectory $exe.DirectoryName -PassThru
Write-Host "Testing controls. Log $log"
try {
    if (!$game.WaitForExit(600000)) {
        if (!$game.HasExited) { $game.Kill($true); $game.WaitForExit() }
        throw "Timed out. See $log"
    }
    if ($game.ExitCode -ne 0) { throw "Gallery failed ($($game.ExitCode)). See $log" }
} finally { $game.Dispose() }
$lines = Get-Content -LiteralPath $log -Encoding utf8
if ($lines -match 'GALLERY FAIL|Assertion failed:|Fatal error:|Ensure condition failed:|Unhandled Exception:') {
    throw "Gallery failed a runtime check. See $log"
}
$pass = @($lines | Where-Object { $_ -match 'GALLERY TOUR PASS shots=3 movie=\d+ dir=' })
if ($pass.Count -ne 1 -or !($lines -match 'GALLERY PASS cases=10 ')) { throw "Missing comparison or interaction results in $log" }
if ($Renderer -ne 'Mesh') {
    $rectChecks = @($lines | Where-Object { $_ -match "GALLERY RECT path=$Renderer instances=([\d.]+)" -and [double]$Matches[1] -ge 10000 })
    if ($Renderer -eq 'Gpu') {
        $drawn = @($rectChecks | Where-Object { $_ -match 'animated=([\d.]+)' -and [double]$Matches[1] -ge 10000 })
        if ($drawn.Count -ne 10) { throw "Only $($drawn.Count) cases drew the full GPU animation. See $log" }
    }
    if ($rectChecks.Count -ne 10) { throw "Expected ten hardware draws of the complete wall. See $log" }
}
$source = ($pass[0] -split ' dir=',2)[1].Trim()
if ($source -notmatch '[/\\]Saved[/\\]GalleryTour[/\\]\d{8}-\d{6}-[A-Fa-f0-9]{8}$') { throw 'Unexpected capture location.' }
foreach ($file in 'Screen.png','World.png','Results.png') {
    Copy-Item -LiteralPath (Join-Path $source $file) -Destination (Join-Path $out $file)
}
if ($Movie) {
    $frames = @(Get-ChildItem -LiteralPath $source -File -Filter 'Field-*.png')
    if ($frames.Count -ne 240) { throw "Expected 240 frames. Got $($frames.Count)" }
    & $encoder -hide_banner -loglevel error -n -framerate 30 -start_number 0 -i (Join-Path $source 'Field-%04d.png') -frames:v 240 -an -vcodec libx264 -pix_fmt yuv420p -threads 6 -crf 15 -preset medium -movflags +faststart (Join-Path $out 'Gallery.mp4')
    $code = $LASTEXITCODE
    if ($code -ne 0) { throw "FFmpeg failed with exit code $code" }
}
Write-Host "Verified the interactive viewer at $out"
