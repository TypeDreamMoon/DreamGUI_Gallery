#Requires -Version 7.2
# Rebuild a standalone stage comparison from the original Gallery files.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Manifest,
    [Parameter(Mandatory)][string]$Output,
    [string]$Comparisons = (Join-Path $PSScriptRoot '..\..\Saved\Comparisons')
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

function Read-JsonMap([string]$Path) {
    Get-Content -LiteralPath $Path -Raw -Encoding utf8 | ConvertFrom-Json -AsHashtable
}

function Get-PublicLabel([string]$Text) {
    if ($Text.Length -gt 240 -or $Text -match '[\x00-\x1f\\]|[A-Za-z]:/|://|(^|\s)/\S|@\S+\.[a-z]+') {
        throw 'Use short public labels without paths, addresses or URLs.'
    }
    $Text
}

function Read-Number($Value, [string]$Key) {
    $number = 0.0
    if (![double]::TryParse([string]$Value, [Globalization.NumberStyles]::Float,
            [cultureinfo]::InvariantCulture, [ref]$number) -or ![double]::IsFinite($number) -or $number -lt 0) {
        throw "Invalid number in $Key."
    }
    $number
}

# Each case contributes one equal-sized round. Pool timings before calculating FPS and ranks.
function Get-Distribution([double[]]$Wall) {
    [array]::Sort($Wall)
    $count = $Wall.Length
    $sum = 0.0
    $within = [ordered]@{'60'=0; '90'=0; '120'=0}
    foreach ($ms in $Wall) {
        $sum += $ms
        foreach ($hz in 60,90,120) {
            if ($ms -le 1000.0 / $hz) { ++$within[[string]$hz] }
        }
    }
    [ordered]@{
        frames=$count; meanMs=$sum/$count; fps=1000.0*$count/$sum; within=$within
        p50Ms=$Wall[[math]::Ceiling(.50*$count)-1]; p95Ms=$Wall[[math]::Ceiling(.95*$count)-1]
        p99Ms=$Wall[[math]::Ceiling(.99*$count)-1]; worstMs=$Wall[-1]
    }
}

$timing = @{gameMs='game_ms'; renderMs='render_ms'; animationMs='animation_ms'; gpuMs='gpu_ms'}
$summaryFields = $timing + @{
    meanMs='mean_ms'; fps='fps'; p50Ms='p50_ms'; p95Ms='p95_ms'; p99Ms='p99_ms'; worstMs='worst_ms'
    canvases='canvases'; probeClicks='probe_clicks'; sweepHits='sweep_hits'; rowBatchFlushes='row_batch_flushes'
    batches='batches'; vertices='vertices'; uploadKiB='upload_kib'; dataTextureUpdates='texture_updates'
    sectionPatches='section_patches'; buildMs='build_ms'; managerMs='manager_ms'; submitMs='submit_ms'; recordMs='record_ms'
}
# ConvertTo-Json preserves insertion order. Use the same order in freshly generated and archived reports.
$orderedFields = @($summaryFields.Keys | Sort-Object -CaseSensitive)
$optional = 'processMiB','peakProcessMiB','rayQueries','rayVisuals','rayTested','rayGatherMs','rayBuilds',
    'rayReuses','rayRefits','rayCandidates','rayFallbacks','instances','instanceDraws','instanceSections','instanceFallbacks',
    'instanceKiB','gpuAnimated','textureRegions','textureCommands','textureRegionKiB','geometryCopies','rebuilds','refreshes'
$settings = 'engine','configuration','cpu','gpu','rhi','editorBinary','width','height','buttons','columns','rows',
    'hud','autoLayers','warmupFrames','sampleFrames','r.VSync','t.MaxFPS','r.ScreenPercentage',
    'r.DreamUI.WorldRayIndex','r.DreamUI.RenderLayers'

function Read-Run($Entry, [string]$Directory) {
    $report = Read-JsonMap (Join-Path $Directory 'report.json')
    $raw = @(Import-Csv -LiteralPath (Join-Path $Directory 'frames.csv') -Encoding utf8)
    $summary = @(Import-Csv -LiteralPath (Join-Path $Directory 'summary.csv') -Encoding utf8)
    $n = [int]$report.sampleFrames
    if ($report.complete -isnot [bool] -or !$report.complete -or $report.error -or $report.buttons -ne 10000 -or
        $report.editorBinary -isnot [bool] -or $report.hud -isnot [bool] -or $report.autoLayers -isnot [bool] -or
        $report.width -le 0 -or $report.height -le 0 -or $report.warmupFrames -lt 1 -or
        $report.columns*$report.rows -ne 10000 -or $report.rowBatching -isnot [bool] -or
        $report.rhi -match 'Null|Unavailable' -or $report.'r.VSync' -ne 0 -or $report.'t.MaxFPS' -ne 0 -or
        $n -le 0 -or !$summary.Count -or $summary.Count -ne $report.results.Count -or $raw.Count -ne $n*$summary.Count) {
        throw 'Incomplete report, capped benchmark or invalid sample count.'
    }
    $meta = [ordered]@{}
    foreach ($key in $settings) {
        if ($null -eq $report[$key] -or [string]::IsNullOrWhiteSpace($report[$key])) { throw "Missing setting $key." }
        $meta[$key] = Get-PublicLabel $report[$key]
    }
    $variant = Split-Path -Leaf $Directory
    if ($variant -in 'Immediate','Batched' -and $report.rowBatching -ne ($variant -eq 'Batched')) {
        throw 'Mismatched upload mode.'
    }
    $index = Join-Path (Split-Path -Parent $Directory) 'runs.json'
    $shots = $Entry['shots']
    if (Test-Path -LiteralPath $index) {
        $run = @(Read-JsonMap $index | Where-Object { $_['folder'] -eq $variant })
        if ($run.Count -gt 1) { throw 'Ambiguous capture metadata.' }
        if ($run.Count -and $null -ne $run[0]['shots']) {
            if ($null -ne $shots -and $shots -ne $run[0].shots) { throw 'Conflicting capture metadata.' }
            $shots = $run[0].shots
        }
    }
    $trace = Test-Path -LiteralPath (Join-Path $Directory 'gallery.utrace')
    if ($null -ne $Entry['trace']) {
        if ($trace -and !$Entry.trace) { throw 'Conflicting trace metadata.' }
        $trace = $Entry.trace
    }
    if (($null -ne $shots -and $shots -isnot [bool]) -or $trace -isnot [bool]) { throw 'Expected boolean shots and trace.' }
    $meta.shots = $shots
    $meta.trace = $trace
    $groups = [ordered]@{}
    $seen = @{}
    $order = [Collections.Generic.List[string]]::new()
    $offset = 0
    $peak = 0.0
    $rounds = 0
    foreach ($case in $report.results) {
        $line = $summary[$order.Count]
        $round = [int]$case.round
        $rounds = [math]::Max($rounds,$round)
        $motion = if ($case.sweep) { 'Input' } else { $case.motion }
        $group = "$($case.space)/$motion"
        $key = "$round/$group"
        if ($round -lt 1 -or $round -ne $case.round -or $seen[$key] -or $case.frames -ne $n -or
            $case.space -cnotin 'ScreenSpace','WorldSpace','WorldSplit' -or $case.motion -cnotin 'Still','Color','Wave','Spin' -or
            $case.sweep -isnot [bool] -or ($case.sweep -and $case.motion -ne 'Wave') -or
            $line.round -ne "$round" -or $line.space -cne $case.space -or $line.motion -cne $case.motion -or
            $line.sweep -ne [string][int]$case.sweep) { throw 'Unexpected, repeated or mismatched case.' }
        $order.Add($key)
        $seen[$key] = $true
        if (!$groups.Contains($group)) {
            $groups[$group] = @{ wall=[Collections.Generic.List[double]]::new(); details=[Collections.Generic.List[object]]::new() }
        }
        $bucket = $groups[$group]
        $times = [double[]]::new($n)
        $sums = [ordered]@{gameMs=0.0; renderMs=0.0; animationMs=0.0; gpuMs=0.0}
        $validGPU = 0
        for ($i=0; $i -lt $n; ++$i) {
            $frame = $raw[$offset++]
            if ($frame.frame -ne "$i" -or $frame.round -ne "$round" -or $frame.space -cne $case.space -or
                $frame.motion -cne $case.motion -or $frame.sweep -ne $line.sweep) { throw "Mismatched frame in $key." }
            $times[$i] = Read-Number $frame.wall_ms $key
            if ($times[$i] -le 0) { throw "Non-positive duration in $key." }
            foreach ($field in $timing.Keys) {
                $value = $frame.($timing[$field])
                if ($field -eq 'gpuMs' -and $value -eq '') { continue }
                $ms = Read-Number $value $key
                if ($field -eq 'gpuMs' -and $ms -gt 0) { ++$validGPU }
                $sums[$field] += $ms
            }
        }
        $bucket.wall.AddRange($times)
        $detail = Get-Distribution $times
        $detail.round = $round
        $detail.gpuSamples = $validGPU
        if ($validGPU -ne $case.gpuSamples) { throw "GPU sample count mismatch in $key." }
        foreach ($field in $sums.Keys) {
            $divisor = if ($field -eq 'gpuMs') { $validGPU } else { $n }
            $detail[$field] = if ($divisor) { $sums[$field]/$divisor } else { $null }
        }
        foreach ($field in $orderedFields) {
            $csv = $line.($summaryFields[$field])
            if ($field -eq 'gpuMs' -and !$validGPU) {
                if ($csv -ne '' -or $null -ne $case.gpuMs) { throw "Missing GPU samples in $key." }
                continue
            }
            $value = Read-Number $case[$field] "$key/$field"
            # summary.csv uses 2 to 5 decimals. Wall intervals are stored to 6 decimals.
            $tolerance = switch ($field) {
                { $_ -in 'batches','vertices','uploadKiB' } { .00501 }
                { $_ -in 'buildMs','dataTextureUpdates','sectionPatches' } { .000501 }
                'fps' { .000051 }
                default { .0000051 }
            }
            if ([math]::Abs((Read-Number $csv $key)-$value) -gt $tolerance) { throw "Summary mismatch in $key/$field." }
            if (!$detail.Contains($field)) { $detail[$field] = $value }
            $errorMs = if ($field -eq 'fps') { [math]::Abs(1000.0/$value - $detail.meanMs) } else { [math]::Abs($detail[$field]-$value) }
            if ($errorMs -gt .0000006) { throw "Frame statistics mismatch in $key/$field." }
        }
        foreach ($field in $optional) {
            if ($null -eq $case[$field]) { continue }
            $detail[$field] = Read-Number $case[$field] "$key/$field"
            $column = ($field -creplace '([A-Z])','_$1').ToLowerInvariant().Replace('mi_b','mib').Replace('ki_b','kib')
            if ($line.PSObject.Properties[$column] -and
                [math]::Abs((Read-Number $line.$column $key)-$detail[$field]) -gt .00501) { throw "Summary mismatch in $key/$field." }
        }
        if ($detail.Contains('processMiB')) {
            if ($detail.processMiB -le 0 -or $detail['peakProcessMiB'] -lt $detail.processMiB -or
                $detail.peakProcessMiB -lt $peak) { throw "Invalid memory sample in $key." }
            $peak = $detail.peakProcessMiB
        }
        $expected = if ($case.space -eq 'WorldSplit') { 10000 } else { 1 }
        if ($case.probeClicks -ne 5 -or $case.sweepHits -ne [int]$case.sweep*$n -or
            $case.rowBatchFlushes -ne [int]$report.rowBatching*$n -or $case.canvases -ne $expected -or
            $case.batches -le 0 -or $case.vertices -lt 40000) {
            throw "Workload checks failed in $key."
        }
        $bucket.details.Add($detail)
    }
    $rows = [ordered]@{}
    foreach ($group in $groups.Keys) {
        $bucket = $groups[$group]
        if ($bucket.details.Count -ne $rounds) { throw "Missing rounds for $group." }
        $row = Get-Distribution $bucket.wall.ToArray()
        $row.details = $bucket.details
        $gpuTotal = 0.0
        $row.gpuSamples = 0
        foreach ($item in $row.details) {
            if ($item.gpuSamples) {
                $row.gpuSamples += $item.gpuSamples
                $gpuTotal += $item.gpuSamples*$item.gpuMs
            }
        }
        $row.gpuMs = if ($row.gpuSamples) { $gpuTotal/$row.gpuSamples } else { $null }
        foreach ($field in ($orderedFields + $optional)) {
            if ($row.Contains($field)) { continue }
            $values = @(foreach ($item in $row.details) { if ($item.Contains($field)) { $item[$field] } })
            if ($values.Count -ne $rounds) { continue }
            $stats = $values | Measure-Object -Average -Sum -Maximum
            $row[$field] = if ($field -in 'probeClicks','sweepHits','rowBatchFlushes') { $stats.Sum }
                elseif ($field -eq 'peakProcessMiB') { $stats.Maximum }
                else { $stats.Average }
        }
        $rows[$group] = $row
    }
    $options = [ordered]@{}
    foreach ($key in 'r.DreamUI.RectTintOnly','r.DreamUI.CompactCanvasTextures','r.DreamUI.RefreshWorldRootMoves',
        'r.DreamUI.DeferRefreshCombine','r.DreamUI.ParallelGeometryRefreshMin','r.DreamUI.RecycleGeometrySnapshots',
        'r.DreamUI.CanvasRayIndexMinVisuals') {
        if ($null -ne $report[$key]) { $options[$key] = Read-Number $report[$key] $key }
    }
    $meta.rounds = $rounds
    $meta.order = $order -join ','
    $spaces = @($report.results | ForEach-Object { $_.space } | Sort-Object -Unique)
    if ($spaces.Count*5 -ne $rows.Count) { throw 'Missing workload.' }
    [ordered]@{
        stage=[int]$Entry.stage; name=(Get-PublicLabel $Entry.name); source=$Entry.source
        revision=(Get-PublicLabel $Entry['revision']); note=(Get-PublicLabel $Entry['note'])
        workload=$(if ($Entry['workload']) { Get-PublicLabel $Entry.workload } else { 'full' })
        batching=$report.rowBatching; renderer=(Get-PublicLabel ($report['renderer'] ?? 'Mesh')); options=$options
        meta=$meta; rows=$rows; frames=$raw.Count
    }
}

if (Test-Path -LiteralPath $Output) { throw 'Choose a new output filename.' }
$entries = (Read-JsonMap $Manifest).runs
$lastStage = 0
$sources = @{}
$runs = @(foreach ($entry in $entries) {
    if (($entry.stage -isnot [long] -and $entry.stage -isnot [int]) -or $entry.stage -lt $lastStage -or
        (!$sources.Count -and $entry.stage -ne 0) -or [string]::IsNullOrWhiteSpace($entry.name) -or
        $entry.source -isnot [string] -or $entry.source -cnotmatch '\A[A-Za-z0-9][A-Za-z0-9_-]*/[A-Za-z0-9][A-Za-z0-9_-]*\z' -or $sources[$entry.source]) {
        throw 'Expected ascending stages starting at 0, public names and unique batch/variant paths.'
    }
    $lastStage = $entry.stage
    $sources[$entry.source] = $true
    Read-Run $entry (Join-Path $Comparisons $entry.source)
})
if (!$runs.Count) { throw 'No runs supplied.' }
$template = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'StageReport.html') -Raw -Encoding utf8
$data = ConvertTo-Json -InputObject $runs -Depth 10 -Compress -EscapeHandling EscapeHtml
$html = $template.Replace('__STAGE_DATA__',$data)
Set-Content -LiteralPath $Output -Encoding utf8 -NoNewline -Value $html
$total = ($runs.frames | Measure-Object -Sum).Sum
Write-Host "Verified $($runs.Count) runs, $total frames."
