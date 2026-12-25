#Requires -Version 7.2
<#
.SYNOPSIS
    Run Map 01 offscreen, check its raw samples and produce a Markdown comparison.
.EXAMPLE
    ./Tools/RunBenchmark.ps1 -Engine 'D:\UE_5.8' -Space Both -Rows Both
.EXAMPLE
    ./Tools/RunBenchmark.ps1 -Executable 'D:\Gallery\Windows\DreamGUI_Gallery.exe' -Space All -Frames 120
#>
[CmdletBinding()]
param(
    [string]$Engine = $env:DREAMGUI_ENGINE,
    [string]$Executable,
    [ValidateSet('Screen','World','Both','Split','All')][string]$Space = 'Both',
    [ValidateSet('Batched','Immediate','Both')][string]$Rows = 'Batched',
    [ValidateRange(10,6000)][int]$Frames = 180,
    [ValidateRange(5,1200)][int]$Warmup = 45,
    [ValidateRange(1,10)][int]$Rounds = 1,
    [ValidateRange(640,8192)][int]$Width = 1920,
    [ValidateRange(480,8192)][int]$Height = 1080,
    [ValidateRange(1,180)][int]$TimeoutMinutes = 45,
    [switch]$NoHUD,
    [switch]$NoLayers,
    [switch]$NoCanvasRayIndex,
    [ValidateSet('Mesh','Instanced','Gpu')][string]$Renderer = 'Mesh',
    [switch]$Shots,
    [switch]$Trace,
    [switch]$DryRun
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$root = Split-Path -Parent $PSScriptRoot
$project = Join-Path $root 'DreamGUI_Gallery.uproject'
$fromEditor = !$Executable
if ($fromEditor) {
    if (!$Engine) { throw 'Pass -Engine <UE 5.8 installation> or -Executable <packaged game.exe>.' }
    $Executable = Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
}
$exe = (Get-Item -LiteralPath $Executable).FullName
if (!$fromEditor -and [IO.Path]::GetFileName($exe) -notmatch '^DreamGUI_Gallery(-Win64-Development)?\.exe$') {
    throw 'Expected the Win64 Development gallery executable.'
}
$cwd = if ($fromEditor) { $root } else { Split-Path -Parent $exe }
$stamp = (Get-Date -Format 'yyyyMMdd-HHmmss') + '-' + [guid]::NewGuid().ToString('N').Substring(0,8)
$folder = Join-Path $root "Saved\Comparisons\$stamp"
$spaces = @(switch ($Space) {
    'Screen' { 'ScreenSpace' }
    'World'  { 'WorldSpace' }
    'Both'   { 'ScreenSpace'; 'WorldSpace' }
    'Split'  { 'WorldSplit' }
    'All'    { 'ScreenSpace'; 'WorldSpace'; 'WorldSplit' }
})
$variants = if ($Rows -eq 'Both') { 'Immediate','Batched' } else { @($Rows) }
$summary = [Collections.Generic.List[string]]::new()
$summary.Add('# DreamGUI Gallery / 01 / 10,000 Buttons')
$summary.Add('')
$summary.Add("$Width x $Height. Warm-up $Warmup frames, sample $Frames frames per case, $Rounds round(s). Wall time in ms. The fastest frames are not discarded.")
$summary.Add('')
$inventory = [Collections.Generic.List[object]]::new()

function Confirm-GalleryRun {
    param([string]$Source, [string]$Variant)
    $report = Get-Content -LiteralPath (Join-Path $Source 'report.json') -Raw -Encoding utf8 | ConvertFrom-Json
    if (!$report.complete -or $report.error -or $report.buttons -ne 10000 -or
        $report.columns * $report.rows -ne 10000 -or $report.warmupFrames -ne $Warmup -or
        $report.sampleFrames -ne $Frames -or $report.width -ne $Width -or $report.height -ne $Height -or
        $report.rowBatching -ne ($Variant -eq 'Batched') -or $report.hud -ne (!$NoHUD) -or
        $report.autoLayers -ne (!$NoLayers) -or $report.editorBinary -ne $fromEditor) {
        throw "Unexpected benchmark settings in $Source."
    }
    if ($report.rhi -match 'Null' -or $report.'r.VSync' -ne 0 -or $report.'t.MaxFPS' -ne 0) {
        throw 'The benchmark requires a real RHI with VSync and the frame cap disabled.'
    }
    if ($NoCanvasRayIndex -and $report.'r.DreamUI.CanvasRayIndexMinVisuals' -ne 0) { throw 'Canvas ray index switch was not applied.' }
    if ($Renderer -ne 'Mesh' -and $report.renderer -ne $Renderer) { throw 'Wrong render path.' }
    $expected = $spaces.Count * $Rounds * 5
    $raw = @(Import-Csv -LiteralPath (Join-Path $Source 'frames.csv') -Encoding utf8)
    $compact = @(Import-Csv -LiteralPath (Join-Path $Source 'summary.csv') -Encoding utf8)
    if ($report.results.Count -ne $expected -or $compact.Count -ne $expected -or $raw.Count -ne $expected * $Frames) {
        throw 'The case count, raw frame count or summary count is incomplete.'
    }
    $seen = @{}
    $offset = 0
    $peak = 0.0
    foreach ($case in $report.results) {
        $key = "$($case.round)/$($case.space)/$($case.motion)/$($case.sweep)"
        if ($seen.ContainsKey($key) -or $case.round -lt 1 -or $case.round -gt $Rounds -or
            $case.space -notin $spaces -or $case.motion -notin 'Still','Wave','Color','Spin' -or
            ($case.sweep -and $case.motion -ne 'Wave')) { throw "Duplicate or unexpected case $key." }
        $seen[$key] = $true
        $canvasCount = if ($case.space -eq 'WorldSplit') { 10000 } else { 1 }
        if ($case.frames -ne $Frames -or $case.canvases -ne $canvasCount -or $case.probeClicks -ne 5 -or
            $case.vertices -lt 40000 -or $case.batches -lt 1 -or
            ($Renderer -eq 'Mesh' -and $case.batches -lt $canvasCount) -or
            ($Renderer -eq 'Gpu' -and $case.gpuAnimated -lt 10000) -or
            ($Renderer -ne 'Mesh' -and ($case.instances -lt 10000 -or $case.instanceSections -lt $canvasCount -or $case.instanceDraws -lt 1)) -or
            $case.sweepHits -ne ([int]$case.sweep * $Frames) -or
            $case.rowBatchFlushes -ne ([int]$report.rowBatching * $Frames)) { throw "Incomplete workload $key." }
        if ($case.PSObject.Properties['processMiB']) {
            $line = $compact[$seen.Count - 1]
            if ($case.processMiB -le 0 -or $case.peakProcessMiB -lt $case.processMiB -or
                $case.peakProcessMiB -lt $peak -or
                [Math]::Abs([double]$line.process_mib - $case.processMiB) -gt .0051 -or
                [Math]::Abs([double]$line.peak_process_mib - $case.peakProcessMiB) -gt .0051) {
                throw "Invalid process memory sample in $key."
            }
            $peak = $case.peakProcessMiB
        }
        $samples = [double[]]::new($Frames)
        $sum = 0.0
        for ($i = 0; $i -lt $Frames; $i++) {
            $frame = $raw[$offset++]
            if ([int]$frame.frame -ne $i -or [int]$frame.round -ne $case.round -or
                $frame.space -ne $case.space -or $frame.motion -ne $case.motion -or
                [int]$frame.sweep -ne [int]$case.sweep) { throw "Mismatched frame in $key." }
            $samples[$i] = [double]::Parse($frame.wall_ms, [cultureinfo]::InvariantCulture)
            if ($samples[$i] -le 0 -or ![double]::IsFinite($samples[$i])) { throw "Invalid duration in $key." }
            $sum += $samples[$i]
        }
        [array]::Sort($samples)
        foreach ($p in 50,95,99) {
            if ([Math]::Abs($case."p$($p)Ms" - $samples[[int][Math]::Ceiling($p*$Frames/100.0)-1]) -gt .00001) {
                throw "Invalid percentile $p in $key."
            }
        }
        if ([Math]::Abs($case.meanMs - $sum/$Frames) -gt .00001 -or
            [Math]::Abs($case.fps * $sum / $Frames - 1000) -gt .01) { throw "Invalid average in $key." }
    }
    if ($Shots -and @(Get-ChildItem -LiteralPath $Source -Filter '*.png' -File).Count -ne $expected) {
        throw 'One or more requested captures are missing.'
    }
    return $report
}

foreach ($variant in $variants) {
    $dest = Join-Path $folder $variant
    $log = Join-Path $dest 'run.log'
    $launch = @()
    if ($fromEditor) { $launch += @('"' + $project + '"', '-game') }
    $launch += @('-RenderOffScreen','-Windowed','-ForceRes',"-ResX=$Width","-ResY=$Height",'-NoVSync',
        '-NoHMD','-unattended','-NoSplash','-NoSound','-NoLiveCoding','-NoP4','-NoSteam',
        '-GalleryRun','-GalleryExit',"-GalleryMode=$Space","-GalleryFrames=$Frames","-GalleryWarmup=$Warmup",
        "-GalleryRounds=$Rounds",('-abslog="{0}"' -f $log))
    $launch += if ($variant -eq 'Immediate') { '-GalleryImmediate' } else { '-GalleryBatchRows' }
    if ($NoHUD) { $launch += '-GalleryNoHUD' }
    if ($NoLayers) { $launch += '-GalleryNoLayers' }
    if ($NoCanvasRayIndex) { $launch += '-GalleryNoCanvasRayIndex' }
    if ($Renderer -ne 'Mesh') { $launch += "-GalleryRenderer=$Renderer" }
    if ($Shots) { $launch += '-GalleryShots' }
    if ($Trace) { $launch += @('-trace=cpu,frame,region,bookmark,DreamUIDetail',('-tracefile="{0}\gallery.utrace"' -f $dest)) }
    if ($DryRun) { Write-Output ('"{0}" {1}' -f $exe, ($launch -join ' ')); continue }
    [void](New-Item -ItemType Directory -Path $dest)
    $started = [DateTime]::UtcNow
    Write-Host "Running $variant / $Space. Log $log"
    $process = Start-Process -FilePath $exe -WorkingDirectory $cwd -ArgumentList $launch -WindowStyle Hidden -PassThru
    try {
        if (!$process.WaitForExit($TimeoutMinutes * 60000)) {
            if (!$process.HasExited) { $process.Kill($true); $process.WaitForExit() }
            throw "Timed out waiting for the gallery. See $log"
        }
        if ($process.ExitCode -ne 0) { throw "Gallery exited with code $($process.ExitCode). See $log" }
    } finally { $process.Dispose() }
    $lines = Get-Content -LiteralPath $log -Encoding utf8
    if ($lines -match 'GALLERY FAIL|Fatal error:|Assertion failed:|Ensure condition failed:|Unhandled Exception:') {
        throw "Gallery reported a failure. See $log"
    }
    $matchesFound = @($lines | Where-Object { $_ -match 'GALLERY PASS cases=\d+ .* dir=' })
    if ($matchesFound.Count -ne 1) { throw "Expected one completion marker. See $log" }
    $sourceDir = ($matchesFound[0] -split ' dir=', 2)[1].Trim()
    if ($sourceDir -notmatch '[/\\]Saved[/\\]Benchmarks[/\\]\d{8}-\d{6}-[a-fA-F0-9]{8}$') { throw 'Unexpected run directory.' }
    $json = Get-Item -LiteralPath (Join-Path $sourceDir 'report.json')
    if ($json.LastWriteTimeUtc -lt $started) { throw "Stale report in $sourceDir" }
    $data = Confirm-GalleryRun -Source $sourceDir -Variant $variant
    if ($data.results[0].PSObject.Properties['processMiB']) {
        $reused = @($lines | Where-Object { $_ -match 'GALLERY REUSE round=' })
        if ($reused.Count -ne ($Rounds - 1)) { throw 'Expected the last layout to be reused on each change of round.' }
    }
    foreach ($file in 'summary.csv','report.json','frames.csv') {
        Copy-Item -LiteralPath (Join-Path $sourceDir $file) -Destination (Join-Path $dest $file)
    }
    $inventory.Add([ordered]@{ mode=$variant; folder=$variant; original=$sourceDir; shots=[bool]$Shots })
    $summary.Add("## $variant / $Renderer")
    $summary.Add('')
    $summary.Add("$($data.engine) / $($data.configuration) / $($data.rhi) / $($data.gpu) / $($data.cpu)")
    $summary.Add('')
    $summary.Add('| Round | Space | Workload | FPS | Mean | P50 | P95 | P99 | GPU | UI batches |')
    $summary.Add('| ---: | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |')
    foreach ($case in $data.results) {
        $work = $case.motion + $(if ($case.sweep) { ' + pointer' } else { '' })
        $gpuMs = if ($case.gpuSamples) { '{0:F2}' -f $case.gpuMs } else { 'N/A' }
        $line = '| {0} | {1} | {2} | {3:F1} | {4:F2} | {5:F2} | {6:F2} | {7:F2} | {8} | {9:F1} |' -f
            $case.round,$case.space,$work,$case.fps,$case.meanMs,$case.p50Ms,$case.p95Ms,$case.p99Ms,$gpuMs,$case.batches
        Write-Host $line
        $summary.Add($line)
    }
    $summary.Add('')
    Set-Content -LiteralPath (Join-Path $folder 'comparison.md') -Value $summary -Encoding utf8
    ConvertTo-Json -InputObject $inventory -Depth 3 | Set-Content -LiteralPath (Join-Path $folder 'runs.json') -Encoding utf8
}
if (!$DryRun) {
    & (Join-Path $PSScriptRoot 'NewGalleryReport.ps1') -Directory $folder
    # With the meter hidden the two processes should render the same deterministic frames.
    # Keep the full evidence even if a mismatch makes the visual regression check fail.
    if ($Shots -and $NoHUD -and $Rows -eq 'Both') {
        $pairs = @(foreach ($shot in (Get-ChildItem -LiteralPath $inventory[0].original -Filter '*.png' -File | Sort-Object Name)) {
            $other = Join-Path $inventory[1].original $shot.Name
            $first = (Get-FileHash -LiteralPath $shot.FullName -Algorithm SHA256).Hash
            $second = (Get-FileHash -LiteralPath $other -Algorithm SHA256).Hash
            [pscustomobject]@{ capture = $shot.Name; immediate = $first; batched = $second; identical = $first -eq $second }
        })
        $pairs | Export-Csv -LiteralPath (Join-Path $folder 'captures.csv') -Encoding utf8
        $failed = @($pairs | Where-Object { !$_.identical })
        if ($pairs.Count -ne $spaces.Count * $Rounds * 5 -or $failed.Count) {
            throw "The upload paths rendered different captures. See $folder\captures.csv."
        }
        Write-Host "Verified $($pairs.Count) identical PNG pairs (SHA-256)."
    }
    Write-Host "Verified $folder"
}
