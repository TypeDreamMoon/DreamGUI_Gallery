#Requires -Version 7.2
# Recompute the pooled distribution from all rounds instead of averaging frame rates or percentiles.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Directory)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$folder = (Get-Item -LiteralPath $Directory).FullName
$runs = @(Get-Content -LiteralPath (Join-Path $folder 'runs.json') -Raw -Encoding utf8 | ConvertFrom-Json)
$template = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'Report.html') -Raw -Encoding utf8
$rows = [Collections.Generic.List[object]]::new()
$metadata = $null
$total = 0
$variants = @{}
foreach ($run in $runs) {
    if ($run.folder -notin 'Batched','Immediate' -or $variants.ContainsKey($run.folder)) { throw 'Unknown or repeated variant.' }
    $variants[$run.folder] = $true
    $path = Join-Path $folder $run.folder
    $report = Get-Content -LiteralPath (Join-Path $path 'report.json') -Raw -Encoding utf8 | ConvertFrom-Json
    if (!$report.complete -or $report.buttons -ne 10000 -or !$report.results.Count -or
        $report.rowBatching -ne ($run.folder -eq 'Batched')) { throw 'Incomplete or mismatched result.' }
    $raw = @(Import-Csv -LiteralPath (Join-Path $path 'frames.csv') -Encoding utf8)
    $total += $raw.Count
    $rounds = [int]($report.results.round | Measure-Object -Maximum).Maximum
    $trace = Test-Path -LiteralPath (Join-Path $path 'gallery.utrace')
    $spec = [ordered]@{
        gpu=$report.gpu; cpu=$report.cpu; rhi=$report.rhi; engine=$report.engine
        resolution="$($report.width) × $($report.height)"; configuration=$report.configuration
        binary=$(if($report.editorBinary){'Editor -game'}else{'Win64'}); layers=$report.autoLayers
        hud=$report.hud; warmup=$report.warmupFrames; frames=$report.sampleFrames; rounds=$rounds
        renderer=$(if ($report.PSObject.Properties['renderer']) { $report.renderer } else { 'Mesh' })
        rayThreshold=$(if ($report.PSObject.Properties['r.DreamUI.CanvasRayIndexMinVisuals']) { $report.'r.DreamUI.CanvasRayIndexMinVisuals' } else { $null })
        trace=$trace; shots=$run.shots; recorded=(Split-Path -Leaf $folder).Substring(0,[Math]::Min(15,(Split-Path -Leaf $folder).Length))
    }
    if (!$metadata) { $metadata=$spec }
    if (($metadata | ConvertTo-Json -Compress) -ne ($spec | ConvertTo-Json -Compress)) { throw 'The variants have different test settings.' }
    foreach ($layout in 'ScreenSpace','WorldSpace','WorldSplit') {
        $cases = @($report.results | Where-Object space -eq $layout)
        if (!$cases.Count) { continue }
        foreach ($motion in 'Still','Color','Wave','Spin','Input') {
            $sweep = $motion -eq 'Input'
            $mode = if ($sweep) { 'Wave' } else { $motion }
            $selected = @($cases | Where-Object { $_.motion -eq $mode -and $_.sweep -eq $sweep })
            if ($selected.Count -ne $rounds) { throw "Missing rounds for $layout / $motion." }
            $samples = @($raw | Where-Object { $_.space -eq $layout -and $_.motion -eq $mode -and [int]$_.sweep -eq [int]$sweep })
            if ($samples.Count -ne $rounds*$report.sampleFrames) { throw "Unexpected number of samples for $layout / $motion." }
            $times = [double[]]@($samples | ForEach-Object { [double]::Parse($_.wall_ms, [cultureinfo]::InvariantCulture) })
            [array]::Sort($times)
            $avg = ($times | Measure-Object -Average).Average
            if ($times[0] -le 0 -or ![double]::IsFinite($avg)) { throw 'Invalid frame timing.' }
            $validGPU = @($samples | Where-Object { $_.gpu_ms -ne '' } | ForEach-Object { [double]::Parse($_.gpu_ms, [cultureinfo]::InvariantCulture) })
            # Count intervals directly to avoid rounding the 60/90/120 Hz deadlines.
            $within = [ordered]@{}
            foreach ($hz in 60,90,120) {
                $limit = 1000.0 / $hz
                $onTime = 0
                foreach ($ms in $times) {
                    if ($ms -gt $limit) { break }
                    ++$onTime
                }
                $within["$hz"] = $onTime
            }
            $entry = [ordered]@{
                path=$run.folder; space=$layout; canvases=$selected[0].canvases; motion=$motion; samples=$samples.Count
                ms=$avg; fps=1000.0/$avg; p50=$times[[int][Math]::Ceiling(.5*$times.Count)-1]
                p95=$times[[int][Math]::Ceiling(.95*$times.Count)-1]; p99=$times[[int][Math]::Ceiling(.99*$times.Count)-1]
                hits=($selected.sweepHits | Measure-Object -Sum).Sum
                within=$within; worst=$times[-1]
                build=($selected.buildMs | Measure-Object -Average).Average
                changes=($selected.dataTextureUpdates | Measure-Object -Average).Average
                byRound=@($selected | ForEach-Object {
                    $detail = [ordered]@{ round=$_.round; fps=$_.fps; p95=$_.p95Ms }
                    if ($_.PSObject.Properties['processMiB'] -and $_.PSObject.Properties['peakProcessMiB']) {
                        $detail.gib = $_.processMiB / 1024.0
                        $detail.peak = $_.peakProcessMiB / 1024.0
                    }
                    $detail
                })
                gt=($selected.gameMs | Measure-Object -Average).Average
                rt=($selected.renderMs | Measure-Object -Average).Average
                gpu=$(if ($validGPU.Count) { ($validGPU | Measure-Object -Average).Average } else { $null })
                animation=($selected.animationMs | Measure-Object -Average).Average
                batches=($selected.batches | Measure-Object -Average).Average
                upload=($selected.uploadKiB | Measure-Object -Average).Average
                manager=($selected.managerMs | Measure-Object -Average).Average
                submit=($selected.submitMs | Measure-Object -Average).Average
            }
            foreach ($field in 'rayTested','rayGatherMs','instances','instanceDraws','instanceKiB','gpuAnimated','textureRegionKiB','rebuilds') {
                if ($selected[0].PSObject.Properties[$field]) {
                    $entry[$field] = ($selected | Measure-Object -Property $field -Average).Average
                }
            }
            $rows.Add($entry)
        }
    }
}
if (!$rows.Count -or ($rows.samples | Measure-Object -Sum).Sum -ne $total) { throw 'Unaccounted frame samples.' }
foreach ($layout in 'ScreenSpace','WorldSpace','WorldSplit') {
    $n = @($rows | Where-Object { $_.space -eq $layout }).Count
    if ($n -ne 0 -and $n -ne 5*$runs.Count) { throw 'The compared layouts do not match.' }
}
$model = [ordered]@{ meta=$metadata; total=$total; rows=$rows }
$payload = ConvertTo-Json -InputObject $model -Compress -Depth 6
$payload = $payload.Replace('<','\u003C').Replace('>','\u003E').Replace('&','\u0026')
$html = $template.Replace('__GALLERY_DATA__', $payload)
$dest = Join-Path $folder 'index.html'
if (Test-Path -LiteralPath $dest) { throw "Refusing to overwrite $dest" }
Set-Content -LiteralPath $dest -Encoding utf8 -Value $html -NoNewline
Write-Host "Wrote $dest ($total frames)"
