#Requires -Version 7.2
# Offline fixtures only. Dot-source the dry run to test the same process and line filters used on device.
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$runner = Join-Path $PSScriptRoot 'RunMobile.ps1'
$parser = Join-Path $PSScriptRoot 'TestMobileLog.ps1'
$plan = . $runner -Profile QuestWall -DryRun
$normal = & $runner -Profile Gallery -DryRun
$record = & $runner -Profile Gallery -Renderer Gpu -Shots -DryRun
if ($normal.Cmdline -match 'GalleryShots' -or $record.Cmdline -notmatch '-GalleryShots\b') {
    throw 'Screenshots must be opt-in on the phone benchmark.'
}
foreach ($xr in 'QuestWall','Quest') {
    $blocked = $false
    try { $null = & $runner -Profile $xr -Shots -DryRun } catch { $blocked = $true }
    if (!$blocked) { throw 'A phone screenshot command must not run in the headset.' }
}
if ($plan.Cmdline -match 'GalleryRenderer=') { throw 'The default renderer must be selected by the APK.' }
foreach ($kind in 'Gallery','QuestWall') {
    foreach ($path in 'Mesh','Instanced','Gpu') {
        $launch = & $runner -Profile $kind -Renderer $path -DryRun
        if ($launch.Cmdline -notmatch "-GalleryRenderer=$path\b") { throw "Missing renderer flag for $kind." }
    }
}

$package = 'example.fixture'
$processTable = @(' PID PPID NAME', ' 102 1 example.fixture',' 103 56 example.fixture', '104 57 example.fixture:other')
foreach ($ids in '103 102','102 103') {
    if ((Select-GalleryMainProcess $package $ids $processTable) -ne 103) { throw 'Incorrect process selection.' }
}
if ((Select-GalleryMainProcess $package '103' @($processTable[2])) -ne 103) { throw 'Single process selection failed.' }
foreach ($invalid in @(
    @{ Ids='102'; Table=@($processTable[1]) }
    @{ Ids='103'; Table=$processTable }
    @{ Ids='102 103'; Table=$processTable -replace '102 1 ', '102 61 ' }
    @{ Ids='102 103'; Table=$processTable -replace '103 56 ', '103 1 ' }
    @{ Ids='102 103'; Table=$processTable -replace '103 56 example.fixture$', '103 56 another.package' }
    @{ Ids='103 103'; Table=$processTable }
)) {
    $rejected = $false
    try { $null = Select-GalleryMainProcess $package $invalid.Ids $invalid.Table } catch { $rejected = $true }
    if (!$rejected) { throw 'Accepted inconsistent or ambiguous process snapshots.' }
}

$headers = @('Meta Mobile OpenXR','VULKAN_ES3_1_ANDROID, bIsMobileMultiViewEnabled=1',
    'GALLERY XR ready wall=10000 preview=0 renderer=Gpu')
$prefix = 'GALLERY XR stereo=1 tracked=1 preview=0 faces=10000 frames='
$first = $prefix + '100 mean=20.0 clicks=1 motion=Wave'
$second = $prefix + '200 mean=10.0 clicks=2 motion=Wave'
$legacy = & $parser -Profile QuestWall -Lines ($headers + $first + $second + $first) -ReportOnly
if (!$legacy.Passed -or $null -ne $legacy.ByMotion[0].Paused -or $null -ne $legacy.ByMotion[0].Animated) {
    throw 'Legacy metrics must remain unknown.'
}

$running = ' paused=0 renderer=Gpu gpu=10000 cpu=0 animated=20000.5 uploads=0.5 p95=24.231 max=47.351 paint=1.186 manager=3.245'
$busy = ' paused=0 renderer=Gpu gpu=10000 cpu=0 animated=19999 uploads=2'
$paused = ' paused=1 renderer=Gpu gpu=10000 cpu=0 animated=0 uploads=0'
$logData = $headers + @(
    ($first + $running), ($first + $running), ($first + $running), ($second + $busy), ($first + $paused),
    (($first -replace 'motion=Wave','motion=Spin') + $running),
    ($first + ' paused=0 renderer=Mesh gpu=0 cpu=10000 animated=0 uploads=0'),
    'GALLERY XR click source=GAZE index=9999 count=1', 'GALLERY XR click source=OTHER index=0 count=2'
)
$wallReport = & $parser -Profile QuestWall -Lines $logData -ReportOnly
$fixedData = $headers + @(($first + $running), ($first + $busy), ($second + $running))
$requested = & $runner -Profile QuestWall -Windows 3 -Renderer Gpu -DryRun
if ($requested.Windows -ne 3 -or !(& $parser -Profile QuestWall -Lines $fixedData -Renderer Gpu -Windows 3 -ReportOnly).Passed) {
    throw 'A full three-window GPU capture must pass.'
}
if ((& $parser -Profile QuestWall -Lines $fixedData -Windows 4 -ReportOnly).Passed -or
    (& $parser -Profile QuestWall -Lines $logData -Renderer Gpu -ReportOnly).Passed -or
    (& $parser -Profile QuestWall -Lines ($fixedData -replace 'animated=\S+', 'animated=0') -Renderer Gpu -ReportOnly).Passed -or
    (& $parser -Profile QuestWall -Lines ($fixedData -replace 'gpu=10000 cpu=0', 'gpu=0 cpu=10000') -Renderer Gpu -ReportOnly).Passed) {
    throw 'Short, mixed or unconfirmed GPU run incorrectly passed.'
}
$wave = @($wallReport.ByMotion | Where-Object { $_.Motion -eq 'Wave' -and !$_.Paused -and $_.Renderer -eq 'Gpu' })
if (!$wallReport.Passed -or $wallReport.ByMotion.Count -ne 4 -or $wave.Count -ne 1 -or $wave[0].Frames -ne 300 -or
    $wave[0].Gpu -ne 10000 -or $wave[0].Animated -ne 19999.5 -or $wave[0].Uploads -ne 1.5 -or
    [math]::Abs($wave[0].MeanMs - 4000/300) -gt 1e-6) { throw 'Motion, pause, renderer or frame-weighted mean mismatch.' }
$sample = $wallReport.LaterSamples[0]
if ($sample.P95Ms -ne 24.231 -or $sample.MaxMs -ne 47.351 -or $sample.PaintMs -ne 1.186 -or $sample.ManagerMs -ne 3.245 -or
    $wave[0].PSObject.Properties['P95Ms'] -or $wallReport.ClickSources.GAZE -ne 1 -or $wallReport.ClickEvents[1].Source -ne 'OTHER') {
    throw 'Invalid per-window timing or click evidence.'
}
foreach ($bad in @('CAPTURE FAIL application exited or restarted', 'Ensure condition failed:', ($first + ' paused=0 renderer=Gpu'),
    ($first + $busy + ' p95=13'), 'GALLERY XR click source=RIGHT index=10000 count=2')) {
    if ((& $parser -Profile QuestWall -Lines ($logData + $bad) -ReportOnly).Passed) { throw 'Invalid capture passed.' }
}

$collected = [Collections.Generic.List[string]]::new()
foreach ($line in $headers + @('Ensure condition failed: xrWaitFrame failed XR_ERROR_RUNTIME_FAILURE',
    $first, $second, 'Unexpected error on xrBeginFrame. Error code was XR_ERROR_CALL_ORDER_INVALID', $first)) {
    if (Add-GalleryLogEntry $line $collected $true) { throw 'A nonfatal XR event stopped log collection.' }
}
$badRun = & $parser -Profile QuestWall -Lines $collected.ToArray() -ReportOnly
if ($badRun.Passed -or $badRun.Ensures -ne 1 -or $badRun.WindowCount -ne 3 -or
    $badRun.XrEvents[1].Call -ne 'xrWaitFrame' -or $badRun.XrEvents[1].Phase -ne 'Startup' -or
    $badRun.XrEvents[2].AfterWindows -ne 2 -or $badRun.XrEvents[2].Phase -ne 'Later' -or
    $badRun.XrErrors[1] -ne 'XR_ERROR_CALL_ORDER_INVALID') { throw 'Missing or incorrectly classified XR evidence.' }
if (!(Add-GalleryLogEntry 'Fatal signal 11' $collected $true)) { throw 'Fatal signal did not stop collection.' }

$panel = @($headers[0], $headers[1], 'XRSmoke ready worldPanel=1 controllers=2 gaze=1')
$panel += @('XRSmoke stereo=1 hmdTracked=1 preview=0 aimL=1 aimR=1 gaze=1 frames=143 avgFrameMs=13.99') * 3
$panel += @('XRSmoke click source=RIGHT tile=LEFT count=1', 'XRSmoke click source=GAZE tile=RIGHT count=1',
    'XRSmoke click source=LEFT tile=LEFT count=2')
$closed = & $parser -Profile Quest -Lines ($panel + 'CAPTURE FAIL application exited or restarted') -ReportOnly
if (!$closed.AllInputSourcesObserved -or $closed.Passed -or
    (& $parser -Profile Quest -Lines ($panel -notmatch 'source=LEFT') -ReportOnly).AllInputSourcesObserved) {
    throw 'Observed input must be independent of full-session validation.'
}
$mobileLines = [Collections.Generic.List[string]]::new()
$clockLine = 'GALLERY CLOCK bound=10000 cpu=0'
$rectLine = 'GALLERY RECT path=Gpu instances=10000.0 draws=2.0 sections=1.0 fallbacks=0.0 uploadKiB=0.0 animated=10000.0'
foreach ($line in $clockLine,$rectLine) { $null = Add-GalleryLogEntry "LogTemp: Display: $line" $mobileLines $false }
$phone = & $parser -Profile Gallery -Lines $mobileLines.ToArray() -ReportOnly
if ($phone.Passed -or $phone.Clock[0] -cne $clockLine -or $phone.Rect[0] -cne $rectLine) { throw 'Raw mobile counters lost.' }
$phoneData = @('GALLERY BEGIN size=1920x1080 cases=5 warmup=10 frames=30 batchRows=1', $clockLine,
    'Field space=WorldSpace buttons=10000 canvases=1', 'GALLERY HITCHECK space=WorldSpace hits=5/5')
foreach ($case in 'Still sweep=0','Color sweep=0','Wave sweep=0','Spin sweep=0','Wave sweep=1') {
    $hits = if ($case.EndsWith('=1')) { 30 } else { 0 }
    $phoneData += "GALLERY RESULT round=1 space=WorldSpace motion=$case fps=60 mean=16.667 p95=17 gpu=0 batches=2 vertices=40000 hits=$hits/30"
    $phoneData += $rectLine
}
$phoneData += 'GALLERY PASS cases=5'
$phoneGpu = & $parser -Profile Gallery -Lines $phoneData -Space World -Renderer Gpu -ReportOnly
$wrongPath = & $parser -Profile Gallery -Lines $phoneData -Space World -Renderer Instanced -ReportOnly
if (!$phoneGpu.Passed -or $phoneGpu.Rect.Count -ne 5 -or $wrongPath.Passed) { throw 'Phone renderer evidence mismatch.' }
foreach ($badCounter in 'animated=0', 'instances=9999.9', 'draws=0', 'bound=0') {
    $field = $badCounter.Split('=')[0]
    $changed = $phoneData -replace "$field=\S+", $badCounter
    if ((& $parser -Profile Gallery -Lines $changed -Space World -Renderer Gpu -ReportOnly).Passed) {
        throw "Incorrect GPU work was accepted ($badCounter)."
    }
}
Write-Output 'PASS mobile plans, process snapshots, capture filters, legacy logs, XR events and renderer metrics.'
