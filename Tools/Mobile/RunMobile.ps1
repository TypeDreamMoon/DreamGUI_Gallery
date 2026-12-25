#Requires -Version 7.2
# Launch one already-installed Development package. Never installs, force-stops, clears logcat or changes device settings.
[CmdletBinding()]
param(
    [ValidateSet('Gallery','Quest','QuestWall')][string]$Profile = 'Gallery',
    [ValidateSet('Screen','World','Both')][string]$Space = 'Both',
    [ValidateSet('Still','Wave','Spin','Color')][string]$Motion = 'Still',
    [ValidateSet('Mesh','Instanced','Gpu')][string]$Renderer,
    [ValidateSet('Batched','Immediate')][string]$Rows = 'Batched',
    [ValidateRange(10,6000)][int]$Frames = 30,
    [ValidateRange(5,1200)][int]$Warmup = 10,
    [ValidateRange(10,3600)][int]$Seconds = 120,
    [ValidateRange(3,1800)][int]$Windows,
    [ValidatePattern('^[a-zA-Z_][\w.]*$')][string]$Activity,
    [string]$Adb = 'adb.exe',
    [switch]$Shots,
    [switch]$Run,
    [switch]$DryRun
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
if ($Run -and $DryRun) { throw 'Choose -Run or -DryRun.' }
if ($Windows -and $Profile -eq 'Gallery') { throw 'Window counts apply to headset captures only.' }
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
if ($Shots) {
    if ($Profile -ne 'Gallery') { throw 'Map capture is available on the phone benchmark only.' }
    $cmdline += ' -GalleryShots'
}
if ($Renderer) {
    if ($Profile -eq 'Quest') { throw 'The smoke panel has no Gallery renderer selection.' }
    $cmdline += " -GalleryRenderer=$Renderer"
}
# UE's native crash helper can have the same name as the game. Never infer the
# game from pidof ordering. Reconcile the exact package against both snapshots.
function Select-GalleryMainProcess([string]$Package, [string[]]$ProcessIds, [string[]]$ProcessRows) {
    $numbers = ($ProcessIds -join ' ').Trim()
    if ($numbers -notmatch '^[1-9]\d*(?:\s+[1-9]\d*)*$') { throw 'Invalid application PID list.' }
    $ids = [int[]]($numbers -split '\s+')
    $parents = @{}
    foreach ($row in $ProcessRows) {
        if ($row -notmatch '^\s*(\d+)\s+(\d+)\s+(\S+)\s*$' -or $Matches[3] -cne $Package) { continue }
        $processId = [int]$Matches[1]
        $parentId = [int]$Matches[2]
        if ($parents.ContainsKey($processId) -or $parentId -lt 1 -or $processId -eq $parentId) {
            throw 'Invalid application process table.'
        }
        $parents[$processId] = $parentId
    }
    if ($parents.Count -ne $ids.Count -or $parents.Keys.Where({ $_ -notin $ids }).Count) {
        throw 'Application processes changed or names did not match. Refusing an ambiguous capture.'
    }
    $main = @($parents.Keys | Where-Object { $parents[$_] -gt 1 })
    if ($main.Count -ne 1) { throw 'Expected exactly one application process with a non-init parent.' }
    return $main[0]
}

function Add-GalleryLogEntry([string]$Line, [Collections.Generic.List[string]]$LogLines, [bool]$Headset) {
    # An ensure can carry an XR error on the same line. Preserve both without
    # copying the assertion body, file names or other unfiltered diagnostics.
    $stop = $false
    if ($Line -match 'Fatal error:|Fatal signal \d+|FATAL EXCEPTION|Assertion failed:') {
        $LogLines.Add($Matches[0])
        $stop = $true
    }
    if ($Line -match 'Ensure condition failed:') {
        $LogLines.Add($Matches[0])
        if (!$Headset) { $stop = $true }
    }
    if ($Line -match 'Log(?:ButtonField|DreamXRSmoke|DreamGUIRenderer|VulkanRHI): Error:') {
        $LogLines.Add($Matches[0])
        if (!$Headset) { $stop = $true }
    }
    if ($Line -match 'XR_ERROR_\w+' -or $Line -cmatch '\bxr[A-Z]\w+.*(?:failed|Error code)') {
        $call = [regex]::Match($Line, '\bxr[A-Z]\w+').Value
        $codeName = [regex]::Match($Line, 'XR_ERROR_\w+').Value
        if (!$call) { $call = 'xrCall' }
        $LogLines.Add("$call failed $codeName".TrimEnd())
    } elseif ($Line -match 'Meta Mobile OpenXR|VULKAN_ES3_1_ANDROID, bIsMobileMultiViewEnabled=\d|XRSmoke (?:ready|stereo=|click |failed).*|GALLERY (?:BEGIN|HITCHECK|RESULT|PASS|FAIL|XR |CLOCK |RECT ).*|Field space=.*') {
        $LogLines.Add(($Matches[0] -replace ' dir=.*$', ''))
    }
    return $stop -or $Line -match 'GALLERY (?:PASS|FAIL)|XRSmoke failed'
}

if (!$Run) {
    [pscustomobject]@{ Package=$app; Activity=$Activity; Cmdline=$cmdline; Seconds=$Seconds; Windows=$Windows }
    return
}
# Use adb's ANDROID_SERIAL selection. Never print the device identifier or raw adb diagnostics.
if (!$env:ANDROID_SERIAL) { throw 'Set ANDROID_SERIAL in this process to select the intended device.' }
$adbPath = (Get-Command -Name $Adb -CommandType Application -ErrorAction Stop).Source
function Get-AppProcess([int]$Retries = 0) {
    for ($attempt = 0; $attempt -le $Retries; ++$attempt) {
        $response = & $adbPath shell pidof $app 2>&1
        $code = $LASTEXITCODE
        if ($code -eq 1 -and !$response) { return $null }
        if ($code -ne 0) { throw "Could not query the application PID ($code)." }
        $table = & $adbPath shell ps -A -o 'PID,PPID,NAME' 2>&1
        $code = $LASTEXITCODE
        if ($code -ne 0) { throw "Could not verify the application process table ($code)." }
        try { return Select-GalleryMainProcess $app $response $table }
        catch {
            # The helper may have started between pidof and ps. Re-read both.
            if ($attempt -eq $Retries) { throw }
            Start-Sleep -Milliseconds 150
        }
    }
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
    $appProcess = Get-AppProcess -Retries 2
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
$headset = $Profile -ne 'Gallery'
$streamStarted = $false
$lastWindow = 0
$completedWindows = 0
$windowPattern = if ($Profile -eq 'Quest') { 'XRSmoke stereo=' } else { 'GALLERY XR stereo=' }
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
        if (Add-GalleryLogEntry $line $captured $headset) { break }
        if ($headset -and $line -match $windowPattern) {
            $lastWindow = $timer.Elapsed.TotalSeconds
            $completedWindows++
            if ($Windows -and $completedWindows -ge $Windows) { break }
        }
    }
    if (!$seen) { throw 'No matching per-launch marker. The capture is unverified.' }
    if ($headset) {
        if ($Windows -and $completedWindows -ne $Windows) { $captured.Add("CAPTURE FAIL expected $Windows windows, received $completedWindows") }
        try {
            if ((Get-AppProcess) -ne $appProcess) { $captured.Add('CAPTURE FAIL application exited or restarted') }
        } catch {
            $captured.Add('CAPTURE FAIL ambiguous final application process')
        }
        if (!$lastWindow -or ($timer.Elapsed.TotalSeconds - $lastWindow) -gt 8) { $captured.Add('CAPTURE FAIL missing recent telemetry') }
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
$selection = @{}
if ($Renderer) { $selection.Renderer = $Renderer }
if ($Windows) { $selection.Windows = $Windows }
$result = & (Join-Path $PSScriptRoot 'TestMobileLog.ps1') -Profile $Profile -Log $log -Frames $Frames -Warmup $Warmup -Space $Space -Rows $Rows @selection -ReportOnly
if ($Profile -eq 'Gallery') { $result | Add-Member -NotePropertyName RequestedShots -NotePropertyValue ([bool]$Shots) }
$result | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $dest 'summary.json') -Encoding utf8
$result
if (!$result.Passed) { throw ($result.Issues -join ' ') }
