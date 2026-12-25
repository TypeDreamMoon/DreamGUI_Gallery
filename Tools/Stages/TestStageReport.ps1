#Requires -Version 7.2
# Exercise the report against a completed Immediate + Batched capture without modifying the sources.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Batch)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$runner = Join-Path $PSScriptRoot 'NewStageReport.ps1'
$root = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..\.tmp\stage-report-check'))
$scratch = Join-Path $root ([guid]::NewGuid().ToString('N'))
$manifest = Join-Path $scratch 'manifest.json'
$output = Join-Path $scratch 'test.html'
$argsReport = @{Manifest=$manifest; Output=$output; Comparisons=$scratch}
function Assert-Rejected([string]$Message) {
    try { & $runner @argsReport }
    catch {
        if ($_.Exception.Message -notmatch $Message) { throw }
        return
    }
    throw "Expected failure: $Message"
}

[void][IO.Directory]::CreateDirectory($scratch)
try {
    foreach ($variant in 'Immediate','Batched','Native') {
        $original = if ($variant -eq 'Native') { 'Batched' } else { $variant }
        $folder = Join-Path $scratch "capture\$variant"
        [void][IO.Directory]::CreateDirectory($folder)
        foreach ($file in 'frames.csv','summary.csv','report.json') {
            Copy-Item -LiteralPath (Join-Path $Batch "$original\$file") -Destination $folder
        }
    }
    $entries = @(
        @{stage=0; name='Immediate'; source='capture/Immediate'; shots=$false}
        @{stage=0; name='Batched'; source='capture/Batched'; shots=$false}
        @{stage=1; name='Test <demo>'; source='capture/Native'; shots=$false; workload='test'}
    )
    $config = @{runs=$entries}
    $config | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath $manifest -Encoding utf8
    $reportFile = Join-Path $folder 'report.json'
    $frameFile = Join-Path $folder 'frames.csv'
    $summaryFile = Join-Path $folder 'summary.csv'
    $originalReport = Get-Content -LiteralPath $reportFile -Raw -Encoding utf8 | ConvertFrom-Json -AsHashtable
    $frames = @(Import-Csv -LiteralPath $frameFile -Encoding utf8)
    $summary = @(Import-Csv -LiteralPath $summaryFile -Encoding utf8)
    $key = "$($frames[0].space)/$($frames[0].motion)"
    $durations = [double[]]@($frames | Where-Object {
        $_.motion -eq $frames[0].motion -and $_.space -eq $frames[0].space -and $_.sweep -eq '0'
    } | ForEach-Object { $_.wall_ms })
    [array]::Sort($durations)
    $expected = 1000.0/($durations | Measure-Object -Average).Average
    foreach ($item in $originalReport.results) {
        $item.gpuSamples = 0
        $item.gpuMs = $null
        $item.rayQueries = 1.25
    }
    foreach ($item in $frames) { $item.gpu_ms = '' }
    foreach ($item in $summary) { $item.gpu_ms = '' }
    $originalReport.privateField = 'should-not-appear'
    $originalReport | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath $reportFile -Encoding utf8
    $frames | Export-Csv -LiteralPath $frameFile -Encoding utf8
    $summary | Export-Csv -LiteralPath $summaryFile -Encoding utf8
    & $runner @argsReport
    $html = Get-Content -LiteralPath $output -Encoding utf8 -Raw
    if ($html -match 'should-not-appear|<demo>|[A-Za-z]:[\\/]|__STAGE_DATA__' -or
        $html -notmatch '(?s)<script id="data" type="application/json">(.*?)</script>') { throw 'Unsafe or missing payload.' }
    $runs = @($Matches[1] | ConvertFrom-Json -AsHashtable)
    $row = $runs[2].rows[$key]
    if ($runs.Count -ne 3 -or $runs[2].workload -ne 'test' -or $row.frames -ne $durations.Count -or
        $row.details.Count -ne $runs[2].meta.rounds -or $null -ne $row.gpuMs -or $row.gpuSamples -ne 0 -or
        $row.rayQueries -ne 1.25 -or [math]::Abs($row.fps-$expected) -gt 1e-8 -or
        $row.p95Ms -ne $durations[[math]::Ceiling(.95*$durations.Length)-1]) { throw 'Unexpected aggregate.' }
    foreach ($hz in 60,90,120) {
        if ($row.within["$hz"] -ne @($durations | Where-Object { $_ -le 1000.0/$hz }).Count) { throw 'Wrong budget.' }
    }
    Assert-Rejected 'new output'
    $argsReport.Output = Join-Path $scratch 'unexpected.html'
    $config.runs = @($entries[2])
    $entries[2].stage = 0
    $config | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath $manifest -Encoding utf8
    $frames[0].wall_ms = 'NaN'
    $frames | Export-Csv -LiteralPath $frameFile -Encoding utf8
    Assert-Rejected 'Invalid number'
    Copy-Item -LiteralPath (Join-Path $Batch 'Batched\frames.csv') -Destination $folder
    Copy-Item -LiteralPath (Join-Path $Batch 'Batched\report.json') -Destination $folder
    $summary = @(Import-Csv -LiteralPath (Join-Path $Batch 'Batched\summary.csv') -Encoding utf8)
    $summary[0].mean_ms = '1000000'
    $summary | Export-Csv -LiteralPath $summaryFile -Encoding utf8
    Assert-Rejected 'Summary mismatch'
    $entries[2].source = '../Native'
    $config | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath $manifest -Encoding utf8
    Assert-Rejected 'unique batch/variant paths'
    Write-Host 'Stage report checks passed.'
} finally {
    $actual = (Get-Item -LiteralPath $scratch).FullName
    if ((Split-Path -Parent $actual) -ne $root -or (Split-Path -Leaf $actual) -notmatch '^[a-f0-9]{32}$') {
        throw 'Unexpected scratch directory.'
    }
    Remove-Item -LiteralPath $actual -Recurse -Force
}
