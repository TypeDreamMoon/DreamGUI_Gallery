#Requires -Version 7.2
# Drive the real DreamGUI input subsystem and inspect the rendered viewport.
[CmdletBinding(DefaultParameterSetName='Package')]
param(
    [Parameter(ParameterSetName='Package', Mandatory)][string]$Executable,
    [Parameter(ParameterSetName='Editor', Mandatory)][string]$Engine,
    [ValidateSet('Studio','Harbor','Lab','Workshop','Designer')][string]$Scene='Studio',
    [ValidateSet('zh','en')][string]$Language='zh',
    [ValidateRange(640,7680)][int]$Width=1920,
    [ValidateRange(480,4320)][int]$Height=1080,
    [switch]$Movie,
    [switch]$DryRun
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$root = Split-Path -Parent $PSScriptRoot
$launch = @()
$Scene = if ($Scene -eq 'Studio') { 'Studio' } elseif ($Scene -eq 'Lab') { 'Lab' } elseif ($Scene -eq 'Workshop') { 'Workshop' } elseif ($Scene -eq 'Designer') { 'Designer' } else { 'Harbor' }
if ($PSCmdlet.ParameterSetName -eq 'Editor') {
    $exe = Get-Item -LiteralPath (Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe')
    $cwd = $root
    $saved = Join-Path $root 'Saved'
    $launch += @(('"{0}"' -f (Join-Path $root 'DreamGUI_Gallery.uproject')), '-game')
} else {
    $exe = Get-Item -LiteralPath $Executable
    $cwd = $exe.DirectoryName
    $saved = Join-Path $cwd 'DreamGUI_Gallery\Saved'
    if ($exe.Name -ne 'DreamGUI_Gallery.exe' -or !(Test-Path -LiteralPath (Join-Path $cwd 'DreamGUI_Gallery\Content\Paks'))) {
        throw 'Use the root executable of a packaged Windows Gallery.'
    }
}
$batch = (Get-Date -Format 'yyyyMMdd-HHmmss') + '-' + [guid]::NewGuid().ToString('N').Substring(0,8)
$out = Join-Path $root "Saved\SceneChecks\$Scene-$batch"
$log = Join-Path $out 'run.log'
if ($Scene -eq 'Designer') {
    $launch += '/Game/Gallery/Maps/L_09_SpatialDesigner'
}
$launch += @("-Gallery$($Scene)Test",'-GalleryExit',"-GalleryLanguage=$Language",
    '-NoHMD','-NoLiveCoding','-NoSound','-NoP4','-NoSplash','-unattended','-RenderOffScreen',
    '-Windowed','-ForceRes',"-ResX=$Width","-ResY=$Height",'-NoVSync',('-abslog="{0}"' -f $log))
if ($Movie) {
    if ($Scene -in 'Harbor','Designer') { throw 'Choose Workshop, Studio or Lab to record a reel.' }
    if ($Width % 2 -or $Height % 2) { throw 'The video dimensions must be even.' }
    $ffmpeg = (Get-Command -Name ffmpeg -CommandType Application -ErrorAction Stop).Source
    $launch += "-Gallery$($Scene)Movie"
}
if ($DryRun) { Write-Output ('"{0}" {1}' -f $exe.FullName,($launch -join ' ')); return }

[void][IO.Directory]::CreateDirectory($out)
Write-Host "Checking $Scene in $out"
$start = [datetime]::UtcNow
$game = Start-Process -FilePath $exe.FullName -ArgumentList $launch -WorkingDirectory $cwd -WindowStyle Hidden -PassThru
try {
    if (!$game.WaitForExit(600000)) {
        if (!$game.HasExited) { $game.Kill($true); $game.WaitForExit() }
        throw "Scene tour timed out. See $log"
    }
    if ($game.ExitCode -ne 0) { throw "Scene tour exited with $($game.ExitCode). See $log" }
} finally { $game.Dispose() }
$lines = Get-Content -LiteralPath $log -Encoding utf8
if ($Scene -eq 'Designer') {
    $verified = @($lines -match 'DESIGNER BENCH PASS ')
    if (($lines -match 'BENCH FAIL|Unhandled Exception:|Assertion failed:|Ensure condition failed:|Fatal error:|Failed to compile Material|has no glyph') -or
        $verified.Count -ne 1 -or $verified[0] -notmatch 'DESIGNER BENCH PASS actions=4 dir=(.+)$') {
        throw "The editable level did not respond to all four world buttons. See $log"
    }
    $source = [IO.Path]::GetFullPath($Matches[1].Trim())
    if ((Split-Path $source -Leaf) -notmatch '^[A-Fa-f0-9]{32}$' -or
        (Split-Path $source -Parent) -ne [IO.Path]::GetFullPath((Join-Path $saved 'DesignerTour'))) {
        throw 'Unexpected designer preview folder.'
    }
    $names = 'Moonstone','Verdigris','Solar','Iris'
    $colors = @{}
    Add-Type -AssemblyName System.Drawing
    foreach ($name in $names) {
        $file = Get-Item -LiteralPath (Join-Path $source "Bench-$name.png")
        if ($file.LastWriteTimeUtc -lt $start -or $file.Length -lt 8192) { throw "Missing $name render." }
        $image = [Drawing.Bitmap]::new($file.FullName)
        try {
            if ($image.Width -ne $Width -or $image.Height -ne $Height) { throw 'Unexpected bench size.' }
            $colors[$name] = @(for ($i=-37; $i -le 37; $i++) {
                for ($j=-7; $j -le 5; $j++) {
                    $image.GetPixel([int]($Width*(.5+$i*.007)),[int]($Height*.5+$Width*$j*.008))
                }
            })
        } finally { $image.Dispose() }
        Copy-Item -LiteralPath $file.FullName -Destination (Join-Path $out $file.Name)
    }
    $changed = 0
    for ($i=0; $i -lt $colors.Moonstone.Count; $i++) {
        $a,$b,$c,$d = $colors.Moonstone[$i],$colors.Verdigris[$i],$colors.Solar[$i],$colors.Iris[$i]
        if ($a.R -gt 135 -and $b.G-$b.R -gt 45 -and $c.R-$c.G -gt 45 -and $d.B-$d.G -gt 37) { $changed++ }
    }
    if ($changed -lt 90) { throw "Could not verify four finishes on the same surface ($changed samples)." }
    [ordered]@{ scene=$Scene; checks=4; width=$Width; height=$Height; changedSamples=$changed; samples=$colors.Moonstone.Count } |
        ConvertTo-Json | Set-Content -LiteralPath (Join-Path $out 'checks.json') -Encoding utf8
    Write-Host "Verified the editable example, four finishes and $changed shared surface samples in $out"
    return
}
$begin = @($lines -match "$Scene TOUR BEGIN ")
$pass = @($lines -match "$Scene TOUR PASS ")
if (($lines -match 'GALLERY FAIL|Assertion failed:|Ensure condition failed:|Fatal error:|Unhandled Exception:|has no glyph|Failed to compile Material|Missing cached shader map for material .*will use default') -or
    $begin.Count -ne 1 -or $begin[0] -notmatch "size=$($Width)x$Height lang=$Language " -or
    $pass.Count -ne 1 -or $pass[0] -notmatch "$Scene TOUR PASS assertions=(\d+) dir=(.+)$") {
    throw "Invalid scene tour, glyphs or shader fallback. See $log"
}
$steps = [int]$Matches[1]
$source = [IO.Path]::GetFullPath($Matches[2].Trim())
if ((Split-Path $source -Leaf) -notmatch '^\d{8}-\d{6}-[A-Fa-f0-9]{8}$' -or
    (Split-Path $source -Parent) -ne [IO.Path]::GetFullPath((Join-Path $saved "$($Scene)Tour")) -or
    $source -ne [IO.Path]::GetFullPath(($begin[0] -split ' dir=')[1].Trim())) {
    throw 'Unexpected image directory.'
}

if ($Scene -eq 'Studio') {
    $names = 'Home','Orange','Blue','Satin','Doors','Front','Side','Rear','Custom','Photo','Inspect'
    if ($steps -lt 28 -or @($lines -match 'STUDIO PHOTO saved=1').Count -ne 1) { throw 'Missing showroom coverage.' }
} elseif ($Scene -eq 'Lab') {
    $names = 'Home','Lab','Reveal','Wheel','Closing','FrontWave','FrontSpread','Blue','Rear','RearWheel','RearWave','Jade','Doors','Separating','Exploded','Showroom','Photo'
    if ($steps -lt 41 -or @($lines -match 'STUDIO PHOTO saved=1').Count -ne 1 -or
        @($lines -match 'LAB PAINT item=').Count -ne 3 -or
        @($lines -match 'LAB PAINT item=2 point=X=-1[45-7]\d').Count -ne 1 -or
        @($lines -match 'LAB PAINT item=3 point=X=2[012]\d').Count -ne 1 -or
        @($lines -match 'LAB PAINT item=4 point=X=-1').Count -ne 1) { throw 'Missing a paint origin or a controller pick.' }
} elseif ($Scene -eq 'Workshop') {
    $names = 'Home','Workbench','Restyled','Pinned','Exploded','Context','Profile','Photo'
    $exports = @($lines -match 'WORKSHOP EXPORT ')
    if ($steps -lt 45 -or @($lines -match 'WORKSHOP PHOTO saved=1').Count -ne 1 -or
        @($lines -match 'WORKSHOP GEOMETRY parts=5 triangles=[1-9]\d{4,}').Count -lt 1 -or
        $exports.Count -ne 1 -or $exports[0] -notmatch 'WORKSHOP EXPORT frames=(\d+) file=(.+)$') {
        throw 'Incomplete workshop, photo or recorder coverage.'
    }
    $count = [int]$Matches[1]
    $capture = [IO.Path]::GetFullPath($Matches[2].Trim())
    if ($count -lt 32 -or (Split-Path $capture -Parent) -ne [IO.Path]::GetFullPath((Join-Path $saved 'DreamGUI\Profiler')) -or
        (Split-Path $capture -Leaf) -notmatch '^\d{8}-\d{6}-[A-Fa-f0-9]{32}\.json$' -or
        (Get-Item -LiteralPath $capture).LastWriteTimeUtc -lt $start) {
        throw 'Unexpected profiler export.'
    }
    $json = [System.Text.Json.JsonDocument]::Parse([IO.File]::ReadAllText($capture,[Text.Encoding]::UTF8))
    try {
        $frames = $json.RootElement.GetProperty('frames')
        if ($json.RootElement.GetProperty('schemaVersion').GetInt32() -ne 1 -or $frames.GetArrayLength() -ne $count) {
            throw 'Recorder frame count or schema changed.'
        }
        $active = 0
        $hitRecords = 0
        foreach ($frame in $frames.EnumerateArray()) {
            $hitRecords += $frame.GetProperty('hits').GetArrayLength()
            if ($frame.GetProperty('canvases').GetArrayLength() -ge 5 -and
                $frame.GetProperty('widgets').GetArrayLength() -ge 60 -and
                $frame.GetProperty('batches').GetArrayLength() -gt 0 -and
                $frame.GetProperty('captureMs').GetDouble() -gt 0 -and
                $frame.GetProperty('storageBytes').GetInt64() -gt 0 -and
                $frame.GetProperty('process').ValueKind -eq 'Object') { $active++ }
        }
        if ($active -lt 25 -or !$hitRecords) { throw "Incomplete samples ($active frames and $hitRecords hit records)." }
    } finally { $json.Dispose() }
    Copy-Item -LiteralPath $capture -Destination (Join-Path $out 'WorkshopProfile.json')
    Write-Host "Confirmed $active populated multi-canvas frames and $hitRecords hit records."
} else {
    $names = 'Home','Day','Night','Scenic','Reverse'
    if ($steps -lt 10 -or @($lines -match 'HARBOR PIN show=1 .* reg=1 draws=[1-9]').Count -ne 3) { throw 'Missing world-space tags.' }
}
Add-Type -AssemblyName System.Drawing
$scale = [math]::Min($Width/1920.,$Height/1080.)
# Compare colours at a common set of positions inside the actual scene. This catches
# black frames, a stuck time-of-day switch and paint changes confined to a UI chip.
$colors = @{}
foreach ($name in $names) {
    $file = Get-Item -LiteralPath (Join-Path $source "$name.png")
    if ($file.LastWriteTimeUtc -lt $start -or $file.Length -lt 8192) { throw "Missing fresh $name render." }
    $image = [System.Drawing.Bitmap]::new($file.FullName)
    try {
        if ($image.Width -ne $Width -or $image.Height -ne $Height) { throw "Incorrect $name resolution." }
        $colors[$name] = @(for ($y=360; $y -lt 785; $y+=10) {
            for ($x=229; $x -lt 1345; $x+=10) {
                $image.GetPixel([int]($Width*.5+($x-960)*$scale), [int]($Height*.5+($y-540)*$scale))
            }
        })
    } finally { $image.Dispose() }
    Copy-Item -LiteralPath $file.FullName -Destination (Join-Path $out $file.Name)
}
$changed = 0
$surface = 0
$front = $rear = $firstX = $lastX = $rearTotal = 0
if ($Scene -eq 'Studio') {
    for ($i=0; $i -lt $colors.Orange.Count; $i++) {
        $a,$b,$c = $colors.Orange[$i],$colors.Blue[$i],$colors.Satin[$i]
        if ($a.R-$a.B -gt 40 -and $b.B-$b.R -gt 40) { $changed++ }
        if ([math]::Abs([int]$b.R-$c.R)+[math]::Abs([int]$b.G-$c.G)+[math]::Abs([int]$b.B-$c.B) -gt 17) { $surface++ }
    }
    if ($changed -lt 300 -or $surface -lt 110) { throw "Paint coverage $changed and clear coat $surface are below expected." }
} elseif ($Scene -eq 'Lab') {
    # Count only samples that actually changed from one fully applied paint to the other.
    # On these views the bonnet is on the left and the boot is on the right.
    for ($i=0; $i -lt $colors.Lab.Count; $i++) {
        $a,$b,$wave = $colors.Lab[$i],$colors.Blue[$i],$colors.FrontWave[$i]
        $p,$q,$back = $colors.Rear[$i],$colors.Jade[$i],$colors.RearWave[$i]
        if ($a.R-$a.B -gt 32 -and $b.B-$b.R -gt 32) {
            $changed++
            if ($wave.B-$wave.R -gt 32) { $front++; $firstX += $i%112 }
        }
        if ($p.B-$p.G -gt 18 -and $q.G-$q.R -gt 32 -and $q.G -gt $q.B) {
            $rearTotal++
            if ($back.G-$back.R -gt 32 -and $back.G -gt $back.B) { $rear++; $lastX += $i%112 }
        }
    }
    if ($changed -lt 250 -or $rearTotal -lt 200 -or $front -lt 60 -or $rear -lt 60 -or
        $front -gt .92*$changed -or $rear -gt .92*$rearTotal -or ($lastX/$rear) -le ($firstX/$front)+18) {
        throw "The two frames do not show opposing paint waves ($front/$changed and $rear/$rearTotal)."
    }
    Write-Host "Two partial waves verified on paint pixels. Front $front/$changed and rear $rear/$rearTotal."
} elseif ($Scene -eq 'Workshop') {
    # In the model area, count white to teal changes that revert when pinned,
    # then verify the silhouette opens up in the exploded view.
    for ($i=0; $i -lt $colors.Workbench.Count; $i++) {
        $a,$b,$c,$d = $colors.Workbench[$i],$colors.Restyled[$i],$colors.Exploded[$i],$colors.Pinned[$i]
        if ($a.R -gt 135 -and $b.G-$b.R -gt 60 -and $b.G -gt 120 -and $d.R -gt 135) { $changed++ }
        if ($b.G -gt 120 -and $b.G-$c.G -gt 65) { $surface++ }
    }
    if ($changed -lt 220 -or $surface -lt 320) { throw "Missing finish, pin or explosion in the rendered model ($changed and $surface)." }
} else {
    for ($i=0; $i -lt $colors.Day.Count; $i++) {
        if ($colors.Day[$i].G-$colors.Night[$i].G -gt 25) { $changed++ }
    }
    if ($changed -lt 800) { throw "Could not verify day/night on the island ($changed changed samples)." }
}

if ($Movie) {
    if (@($lines -match "$Scene REEL frames=600 rate=30").Count -ne 1) { throw 'Invalid scene reel length.' }
    $prefix = if ($Scene -eq 'Studio') { 'Car' } else { $Scene }
    $frames = @(Get-ChildItem -LiteralPath $source -File -Filter "$prefix-*.png")
    if ($frames.Count -ne 600 -or @($frames | Where-Object { $_.Length -lt 8192 -or $_.LastWriteTimeUtc -lt $start }).Count) {
        throw 'A recorded frame is missing, empty or not from this run.'
    }
    $video = Join-Path $out "$Scene.mp4"
    & $ffmpeg -v error -n -framerate 30 -start_number 0 -i (Join-Path $source "$prefix-%04d.png") -frames:v 600 -an -vcodec libx264 -pix_fmt yuv420p -threads 6 -crf 15 -preset medium -movflags +faststart $video
    $code = $LASTEXITCODE
    if ($code -ne 0 -or !(Test-Path -LiteralPath $video)) { throw "Failed to encode scene reel ($code)." }
}
[ordered]@{
    scene = $Scene
    checks = $steps
    language = $Language
    width = $Width
    height = $Height
    images = $names
    changedSamples = $changed
    clearCoatSamples = if ($Scene -eq 'Studio') { $surface } else { 0 }
    explodedSamples = if ($Scene -eq 'Workshop') { $surface } else { 0 }
    frontWaveBlue = $front
    rearWaveJade = $rear
    rearChanged = $rearTotal
    samples = $colors[$names[1]].Count
    frames = if ($Movie) { 600 } else { 0 }
} | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $out 'checks.json') -Encoding utf8
Write-Host "Verified $steps assertions, $($names.Count) images, $changed changed samples and $surface secondary samples in $out"
