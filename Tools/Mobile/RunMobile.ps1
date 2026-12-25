#Requires -Version 7.2
# Launch one already-installed Development package. Never installs, force-stops, clears logcat or changes device settings.
[CmdletBinding()]
param(
    [ValidateSet('Gallery','Quest','QuestWall')][string]$Profile = 'Gallery',
    [ValidateSet('Screen','World','Both')][string]$Space = 'Both',
    [ValidateSet('Still','Wave','Spin','Color')][string]$Motion = 'Still',
    [ValidateSet('Batched','Immediate')][string]$Rows = 'Batched',
    [ValidateRange(10,6000)][int]$Frames = 30,
    [ValidateRange(5,1200)][int]$Warmup = 10,
    [ValidateRange(10,3600)][int]$Seconds = 120,
    [ValidatePattern('^[a-zA-Z_][\w.]*$')][string]$Activity,
    [string]$Adb = 'adb.exe',
    [switch]$Run,
    [switch]$DryRun
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
if ($Run -and $DryRun) { throw 'Choose -Run or -DryRun.' }
if (!$Activity) {
    $Activity = if ($Profile -eq 'Gallery') { 'com.epicgames.unreal.SplashActivity' } else { 'com.epicgames.unreal.GameActivity' }
}
$id = [guid]::NewGuid().ToString('N')
$marker = "-GalleryCaptureId=$id"
if ($Profile -in 'Quest','QuestWall') {
    $app = 'com.typedreammoon.dreamguixr.gallerycheck'
    $cmdline = if ($Profile -eq 'QuestWall') { "$marker -GalleryXRWall -GalleryMotion=$Motion" } else { "$marker -DreamXRSmoke" }
} else {
    $app = 'com.typedreammoon.dreamgui.gallery'
    $upload = if ($Rows -eq 'Batched') { '-GalleryBatchRows' } else { '-GalleryImmediate' }
    $cmdline = "$marker -GalleryRun -GalleryExit -GalleryNoHUD -GalleryMode=$Space -GalleryFrames=$Frames -GalleryWarmup=$Warmup -GalleryRounds=1 $upload"
}
if (!$Run) {
    [pscustomobject]@{ Package=$app; Activity=$Activity; Cmdline=$cmdline; Seconds=$Seconds }
    return
}
# Use adb's ANDROID_SERIAL selection. Never print the device identifier or raw adb diagnostics.
if (!$env:ANDROID_SERIAL) { throw 'Set ANDROID_SERIAL in this process to select the intended device.' }
$adbPath = (Get-Command -Name $Adb -CommandType Application -ErrorAction Stop).Source
function Get-AppProcess {
    $response = & $adbPath shell pidof $app 2>&1
    $code = $LASTEXITCODE
    if ($code -eq 1 -and !$response) { return $null }
    if ($code -ne 0 -or ($response -join '') -notmatch '^\d+$') { throw "Could not identify a single application PID ($code)." }
    return [int]$response
}
if (Get-AppProcess) { throw 'The test app is already running. Close it before launching a fresh session.' }
$gallery = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$dest = Join-Path $gallery "Saved\Mobile\$id"
[void](New-Item -ItemType Directory -Path $dest)
$log = Join-Path $dest 'session.log'
$started = & $adbPath shell am start -n "$app/$Activity" --es cmdline "'$cmdline'" 2>&1
$code = $LASTEXITCODE
if ($code -ne 0 -or $started -match 'Error|Exception|Warning: Activity not started') { throw "Launch failed ($code). Check the installed package and activity." }
$timer = [Diagnostics.Stopwatch]::StartNew()
do {
    $appProcess = Get-AppProcess
    if (!$appProcess) { Start-Sleep -Milliseconds 200 }
} until ($appProcess -or $timer.Elapsed.TotalSeconds -ge 10)
if (!$appProcess) { throw 'No application PID within 10 seconds.' }

# Stream the ring buffer, then follow the same PID. Never accept a prior PID's old lines.
$reader = [Diagnostics.Process]::new()
$reader.StartInfo.FileName = $adbPath
$reader.StartInfo.UseShellExecute = $false
$reader.StartInfo.CreateNoWindow = $true
$reader.StartInfo.RedirectStandardOutput = $true
$reader.StartInfo.RedirectStandardError = $true
foreach ($arg in 'logcat', "--pid=$appProcess", '-v', 'raw') { $reader.StartInfo.ArgumentList.Add($arg) }
$seen = $false
$captured = [Collections.Generic.List[string]]::new()
$failed = $false
$streamStarted = $false
$lastWindow = 0
try {
    $streamStarted = $reader.Start()
    if (!$streamStarted) { throw 'Cannot start logcat.' }
    $drain = $reader.StandardError.ReadToEndAsync()
    $pending = $reader.StandardOutput.ReadLineAsync()
    while ($timer.Elapsed.TotalSeconds -lt $Seconds) {
        if (!$pending.Wait(250)) { continue }
        $line = $pending.Result
        if ($null -eq $line) { throw 'logcat ended before the capture completed.' }
        $pending = $reader.StandardOutput.ReadLineAsync()
        if (!$seen) {
            if (!$line.Contains($marker)) { continue }
            $seen = $true
            $captured.Add($marker)
            continue
        }
        if ($line -match 'Fatal error:|Fatal signal \d+|FATAL EXCEPTION|Assertion failed:|Ensure condition failed:|Log(?:ButtonField|DreamXRSmoke|DreamGUIRenderer|VulkanRHI): Error:') {
            $captured.Add($Matches[0])
            $failed = $true
        } elseif ($line -match 'XR_ERROR_\w+|xr\w+.*(?:failed|Error code)') {
            if ($line -match 'XR_ERROR_\w+') { $captured.Add($Matches[0]) } else { $captured.Add('xrCall failed') }
        } elseif ($line -match 'Meta Mobile OpenXR|VULKAN_ES3_1_ANDROID, bIsMobileMultiViewEnabled=\d|XRSmoke (?:ready|stereo=|click |failed).*|GALLERY (?:BEGIN|HITCHECK|RESULT|PASS|FAIL|XR ).*|Field space=.*') {
            $captured.Add(($Matches[0] -replace ' dir=.*$', ''))
        }
        if ($line -match 'XRSmoke stereo=|GALLERY XR stereo=') { $lastWindow = $timer.Elapsed.TotalSeconds }
        if ($failed -or $line -match 'GALLERY (?:PASS|FAIL)|XRSmoke failed') { break }
    }
    if (!$seen) { throw 'No matching per-launch marker. The capture is unverified.' }
    if ($Profile -ne 'Gallery' -and ((Get-AppProcess) -ne $appProcess -or ($timer.Elapsed.TotalSeconds - $lastWindow) -gt 8)) {
        throw 'Quest app exited, restarted or stopped reporting during capture.'
    }
} finally {
    try {
        if ($streamStarted -and !$reader.HasExited) { $reader.Kill(); $reader.WaitForExit() }
    } finally {
        $reader.Dispose()
        Set-Content -LiteralPath $log -Value $captured.ToArray() -Encoding utf8
        Write-Host "Session log: $log"
    }
}
$result = & (Join-Path $PSScriptRoot 'TestMobileLog.ps1') -Profile $Profile -Log $log -Frames $Frames -Warmup $Warmup -Space $Space -Rows $Rows -ReportOnly
$result | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $dest 'summary.json') -Encoding utf8
$result
if (!$result.Passed) { throw ($result.Issues -join ' ') }
