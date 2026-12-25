#Requires -Version 7.2
# Exercise the actual input path and rendering, without moving the system cursor.
[CmdletBinding(DefaultParameterSetName='Package')]
param(
    [Parameter(ParameterSetName='Package',Mandatory)][string]$Executable,
    [Parameter(ParameterSetName='Editor',Mandatory)][string]$Engine,
    [ValidateSet('zh','en')][string]$Language = 'zh',
    [ValidateRange(640,7680)][int]$Width = 1920,
    [ValidateRange(480,4320)][int]$Height = 1080,
    [switch]$Movie,
    [switch]$DryRun
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$root = Split-Path -Parent $PSScriptRoot
$launch = @()
if ($PSCmdlet.ParameterSetName -eq 'Editor') {
    $exe = Get-Item -LiteralPath (Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe')
    $cwd = $root
    $launch += @(('"{0}"' -f (Join-Path $root 'DreamGUI_Gallery.uproject')), '-game')
} else {
    $exe = Get-Item -LiteralPath $Executable
    $cwd = $exe.DirectoryName
    if ($exe.Name -ne 'DreamGUI_Gallery.exe' -or !(Test-Path -LiteralPath (Join-Path $cwd 'DreamGUI_Gallery\Content\Paks'))) {
        throw 'Use the root executable of a packaged Windows Gallery.'
    }
}
$batch = (Get-Date -Format 'yyyyMMdd-HHmmss') + '-' + [guid]::NewGuid().ToString('N').Substring(0,8)
$out = Join-Path $root "Saved\ExhibitChecks\$batch"
$log = Join-Path $out 'run.log'
$launch += @('-GalleryExhibitTest','-GalleryExit',"-GalleryLanguage=$Language",
    '-NoHMD','-NoLiveCoding','-NoSound','-NoP4','-NoSplash','-unattended','-RenderOffScreen',
    '-Windowed','-ForceRes',"-ResX=$Width","-ResY=$Height",'-NoVSync',('-abslog="{0}"' -f $log))
if ($Movie) {
    if ($Width % 2 -or $Height % 2) { throw 'The video dimensions need to be even.' }
    $ffmpeg = (Get-Command -Name ffmpeg -CommandType Application -ErrorAction Stop).Source
    $launch += '-GalleryExhibitMovie'
}
if ($DryRun) { Write-Output ('"{0}" {1}' -f $exe.FullName,($launch -join ' ')); return }

[void][IO.Directory]::CreateDirectory($out)
Write-Host "Checking interactive exhibits in $out"
$start = [datetime]::UtcNow
$game = Start-Process -FilePath $exe.FullName -ArgumentList $launch -WorkingDirectory $cwd -WindowStyle Hidden -PassThru
try {
    if (!$game.WaitForExit(600000)) {
        if (!$game.HasExited) { $game.Kill($true); $game.WaitForExit() }
        throw "Exhibit tour timeout. See $log"
    }
    if ($game.ExitCode -ne 0) { throw "Exhibit tour exited with $($game.ExitCode). See $log" }
} finally { $game.Dispose() }

$lines = Get-Content -LiteralPath $log -Encoding utf8
$pass = @($lines -match 'EXHIBIT TOUR PASS ')
$begin = @($lines -match 'EXHIBIT TOUR BEGIN ')
if (($lines -match 'GALLERY FAIL|Assertion failed:|Ensure condition failed:|Fatal error:|Unhandled Exception:') -or
    $begin.Count -ne 1 -or $begin[0] -notmatch "size=$($Width)x$Height lang=$Language " -or
    $pass.Count -ne 1 -or $pass[0] -notmatch 'EXHIBIT TOUR PASS assertions=(\d+) shots=11 dir=(.+)$') {
    throw "Missing or invalid tour result. See $log"
}
$steps = [int]$Matches[1]
$source = [IO.Path]::GetFullPath($Matches[2].Trim())
$expectedParent = Join-Path $cwd 'Saved\ExhibitTour'
if ($PSCmdlet.ParameterSetName -eq 'Package') { $expectedParent = Join-Path $cwd 'DreamGUI_Gallery\Saved\ExhibitTour' }
if ($steps -lt 54 -or (Split-Path $source -Leaf) -notmatch '^\d{8}-\d{6}-[A-Fa-f0-9]{8}$' -or
    (Split-Path $source -Parent) -ne [IO.Path]::GetFullPath($expectedParent)) { throw 'Unexpected test coverage or image path.' }
foreach ($name in '00-Gallery','00-Guide','00-Alternate','01-Buttons','02-Flight','03-Motion','04-Signals','05-Type','05-Poster','06-Cargo','07-Inspector') {
    $png = Get-Item -LiteralPath (Join-Path $source "$name.png")
    if ($png.LastWriteTimeUtc -lt $start -or $png.Length -lt 1024) { throw "Missing fresh $name image." }
    $bytes = [IO.File]::ReadAllBytes($png.FullName)
    $actualW = [Net.IPAddress]::NetworkToHostOrder([BitConverter]::ToInt32($bytes, 16))
    $actualH = [Net.IPAddress]::NetworkToHostOrder([BitConverter]::ToInt32($bytes, 20))
    if ($name -eq '05-Poster') {
        $scale = [math]::Min($Width/1920., $Height/1080.)
        if ([math]::Abs($actualW - 1196*$scale) -gt 1 -or [math]::Abs($actualH - 744*$scale) -gt 1) {
            throw "Poster includes pixels outside the artboard or was clipped: $actualW x $actualH"
        }
    } elseif ($actualW -ne $Width -or $actualH -ne $Height) { throw "Unexpected resolution for $name." }
    Copy-Item -LiteralPath $png.FullName -Destination (Join-Path $out $png.Name)
}
if ($Movie) {
    if (@($lines -match 'EXHIBIT REEL frames=600 rate=30').Count -ne 1) { throw 'Invalid recording length.' }
    $frames = @(Get-ChildItem -LiteralPath $source -File -Filter 'Scene-*.png')
    if ($frames.Count -ne 600 -or @($frames | Where-Object { $_.Length -lt 1024 -or $_.LastWriteTimeUtc -lt $start }).Count) {
        throw "Missing rendered frames in $source."
    }
    $video = Join-Path $out 'Exhibits.mp4'
    & $ffmpeg -hide_banner -loglevel error -n -framerate 30 -start_number 0 -i (Join-Path $source 'Scene-%04d.png') -frames:v 600 -an -vcodec libx264 -pix_fmt yuv420p -threads 6 -crf 16 -preset medium -movflags +faststart $video
    $code = $LASTEXITCODE
    if ($code -ne 0 -or !(Test-Path -LiteralPath $video)) { throw "Failed to encode the exhibit reel ($code)." }
}
Write-Host "Verified $steps assertions and eleven rendered images. Files in $out"
