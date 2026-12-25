#Requires -Version 7.2
# Development only. No configuration edits, checkout changes, installs or device access.
[CmdletBinding()]
param(
    [ValidateSet('Gallery','Quest','QuestWall')][string]$Profile = 'Gallery',
    [string]$Engine = $env:DREAMGUI_ENGINE,
    [string]$TestHost,
    [string]$Sdk = $env:ANDROID_HOME,
    [string]$Ndk = $env:NDKROOT,
    [string]$JavaHome = $env:JAVA_HOME,
    [ValidateRange(1,64)][int]$Jobs = 6,
    [switch]$Build,
    [switch]$DryRun
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
if ($DryRun -and $Build) { throw 'Choose -Build or -DryRun.' }
$gallery = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$quest = $Profile -in 'Quest','QuestWall'
if ($Profile -eq 'Quest') {
    if (!$TestHost) { $TestHost = Join-Path (Split-Path -Parent $gallery) 'DreamGUITestHost' }
    $root = (Get-Item -LiteralPath $TestHost).FullName
    $target = 'DreamGUITestHost'
    $app = 'com.typedreammoon.dreamguixr.gallerycheck'
    $flavor = 'ASTC'
    $map = '/Engine/Maps/Entry'
} else {
    $root = $gallery
    $target = 'DreamGUI_Gallery'
    $app = if ($quest) { 'com.typedreammoon.dreamguixr.gallerycheck' } else { 'com.typedreammoon.dreamgui.gallery' }
    $flavor = if ($quest) { 'ASTC' } else { 'ETC2' }
    $map = '/Game/Gallery/Maps/L_01_10000Buttons'
}
$project = Join-Path $root "$target.uproject"
$descriptor = Get-Content -LiteralPath $project -Raw -Encoding utf8 | ConvertFrom-Json
$ini = Get-Content -LiteralPath (Join-Path $root 'Config\DefaultEngine.ini') -Encoding utf8
$section = ''
$android = @{}
foreach ($line in $ini) {
    if ($line -match '^\s*\[([^\]]+)\]') { $section = $Matches[1] }
    if ($section -eq '/Script/AndroidRuntimeSettings.AndroidRuntimeSettings' -and $line -match '^\s*(\w+)\s*=\s*(.+?)\s*$') {
        $android[$Matches[1]] = $Matches[2]
    }
}
function Test-GallerySdkProbeConflict([int]$ExitCode, [string]$ProbeLog, [datetime]$LaunchUtc) {
    # The cooker's SDK probe uses a separate UBT process, without the build's -WaitMutex.
    if ($ExitCode -ne 25 -or !(Test-Path -LiteralPath $ProbeLog -PathType Leaf)) { return $false }
    if ((Get-Item -LiteralPath $ProbeLog).LastWriteTimeUtc -lt $LaunchUtc) { return $false }
    return [bool](Get-Content -LiteralPath $ProbeLog -Encoding utf8 -Tail 30 |
        Where-Object { $_ -match 'Result: Failed \(ConflictingInstance\)\s*$' })
}
$issues = [Collections.Generic.List[string]]::new()
if ($android['PackageName'] -cne $app) { $issues.Add("Set PackageName=$app") }
if ($android['bPackageDataInsideApk'] -ne 'True') { $issues.Add('Set bPackageDataInsideApk=True') }
if (($android['bPackageForMetaQuest'] -eq 'True') -ne $quest) { $issues.Add("Set bPackageForMetaQuest=$quest") }
if ($quest -and !($descriptor.Plugins | Where-Object { $_.Name -eq 'OpenXR' -and $_.Enabled })) {
    $issues.Add('Enable OpenXR on the test host')
}
$scratch = Join-Path $gallery ('.tmp\android-' + [guid]::NewGuid().ToString('N').Substring(0,8))
$editorArgs = @("$($target)Editor",'Win64','Development',"-Project=$project",'-WaitMutex','-NoEngineChanges','-NoHotReloadFromIDE',"-MaxParallelActions=$Jobs")
$gameArgs = @($target,'Android','Development',"-Project=$project",'-architecture=arm64','-WaitMutex','-NoEngineChanges','-NoHotReloadFromIDE',"-MaxParallelActions=$Jobs")
$editorArgs += @('-DisableAdaptiveUnity','-ForceUnity',"-Log=$scratch\Editor.log")
$gameArgs += @('-DisableAdaptiveUnity','-ForceUnity',"-Log=$scratch\Game.log")
$archive = Join-Path $gallery "Artifacts\Mobile-$Profile-$([guid]::NewGuid().ToString('N'))"
# UEDeployAndroid reads the OBB from Saved/StagedBuilds/Android_<flavor>.obb.
# A custom stage can produce a signed APK containing only the launcher and native library.
$uatArgs = @('BuildCookRun',"-project=$project",'-platform=Android',"-target=$target",'-clientconfig=Development',"-cookflavor=$flavor","-map=$map",
    '-skipbuildeditor','-skipbuild','-cook','-stage','-pak','-package','-archive',"-archivedirectory=$archive",'-nop4','-unattended','-utf8output',
    '-nocompile','-nocompileuat','-nodebuginfo','-additionalcookeroptions=-NoHMD -NoSound -unattended -NoSplash')
if (!$Build) {
    [pscustomobject]@{ Project=$target; Package=$app; Issues=$issues.ToArray(); Editor=$editorArgs; Game=$gameArgs; PackageArgs=$uatArgs }
    return
}
if ($issues.Count) { throw ($issues -join '. ') }
if (!$Engine -or !$Sdk -or !$Ndk -or !$JavaHome) { throw 'Specify -Engine, -Sdk, -Ndk and -JavaHome.' }
$buildTool = Join-Path $Engine 'Engine\Build\BatchFiles\Build.bat'
$uat = Join-Path $Engine 'Engine\Build\BatchFiles\RunUAT.bat'
$java = Join-Path $JavaHome 'bin\java.exe'
$tools = Get-ChildItem -LiteralPath (Join-Path $Sdk 'build-tools') -Directory |
    Where-Object { $_.Name -match '^\d+\.\d+\.\d+$' -and (Test-Path -LiteralPath (Join-Path $_.FullName 'aapt.exe')) } |
    Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1
if (!$tools) { throw 'Android SDK build-tools missing.' }
foreach ($file in $buildTool,$uat,$java,(Join-Path $Ndk 'source.properties'),(Join-Path $root 'Plugins\DreamGUI\DreamGUI.uplugin')) {
    if (!(Test-Path -LiteralPath $file -PathType Leaf)) { throw "Missing $file" }
}
$running = Get-CimInstance Win32_Process -Filter "Name='UnrealEditor.exe' OR Name='UnrealEditor-Cmd.exe' OR Name='$target.exe'" |
    Where-Object { $_.CommandLine -and $_.CommandLine.Replace('/','\').Contains($root, [StringComparison]::OrdinalIgnoreCase) }
if ($running) { throw "Close the $target editor or game before building." }

[void][IO.Directory]::CreateDirectory($scratch)
Write-Host "Temporary Android build files in $scratch"
$originalTemp = $env:TEMP,$env:TMP,$env:uebp_LogFolder
$before = $env:ANDROID_HOME,$env:ANDROID_SDK_ROOT,$env:NDK_ROOT,$env:NDKROOT,$env:JAVA_HOME
try {
    $env:TEMP = $env:TMP = $scratch
    $env:uebp_LogFolder = Join-Path $scratch 'UAT'
    $env:ANDROID_HOME = $env:ANDROID_SDK_ROOT = $Sdk
    $env:NDK_ROOT = $env:NDKROOT = $Ndk
    $env:JAVA_HOME = $JavaHome
    & $buildTool @editorArgs
    $code = $LASTEXITCODE
    if ($code -ne 0) { throw "Editor build failed ($code)." }
    & $buildTool @gameArgs
    $code = $LASTEXITCODE
    if ($code -ne 0) { throw "Android build failed ($code)." }
    $cookLaunch = [datetime]::UtcNow
    & $uat @uatArgs
    $code = $LASTEXITCODE
    $probeLog = Join-Path $root 'Saved\Logs\AutoSDKInfo.txt'
    if (Test-GallerySdkProbeConflict $code $probeLog $cookLaunch) {
        Write-Host 'SDK detection overlapped a different build. Waiting for UBT and retrying the cook once.'
        & $buildTool '-Mode=ValidatePlatforms' '-Platforms=Android' '-OutputSDKs' "-Project=$project" '-WaitMutex' "-Log=$scratch\ValidateAndroid.log"
        $code = $LASTEXITCODE
        if ($code -ne 0) { throw "Android SDK validation failed ($code)." }
        & $uat @uatArgs
        $code = $LASTEXITCODE
    }
    if ($code -ne 0) { throw "Android packaging failed ($code)." }

    $apk = Get-Item -LiteralPath (Join-Path $archive "Android_$flavor\$target-arm64.apk")
    if ($quest) {
        & (Join-Path $root 'Plugins\DreamGUI\Tools\Tests\Test-DreamGUIQuestPackage.ps1') -Apk $apk.FullName -Package $app -Sdk $Sdk -JavaHome $JavaHome
        return
    }
    & $java -jar (Join-Path $tools.FullName 'lib\apksigner.jar') verify $apk.FullName
    $code = $LASTEXITCODE
    if ($code -ne 0) { throw "Invalid APK signature ($code)." }
    $info = & (Join-Path $tools.FullName 'aapt.exe') dump badging $apk.FullName
    $code = $LASTEXITCODE
    if ($code -ne 0) { throw "Invalid Android manifest ($code)." }
    $id = [regex]::Match(($info -join ' '), "package: name='([^']+)'").Groups[1].Value
    $activity = [regex]::Match(($info -join ' '), "launchable-activity: name='([^']+)'").Groups[1].Value
    if ($id -cne $app -or !$activity) { throw 'Unexpected Gallery package or missing launcher activity.' }
    $zip = [IO.Compression.ZipFile]::OpenRead($apk.FullName)
    try {
        $lib = $zip.GetEntry('lib/arm64-v8a/libUnreal.so')
        if (!$lib -or !$lib.Length) { throw 'No arm64 libUnreal.so.' }
        if (!($zip.Entries | Where-Object { $_.FullName -match '^assets/.+\.(obb(\.png)?|pak|ucas)$' -and $_.Length -gt 0 })) {
            throw 'APK has no embedded game data.'
        }
    } finally { $zip.Dispose() }
    [pscustomobject]@{ Package=$app; Activity=$activity; SHA256=(Get-FileHash -LiteralPath $apk.FullName -Algorithm SHA256).Hash; Path=$apk.FullName }
} finally {
    $env:ANDROID_HOME,$env:ANDROID_SDK_ROOT,$env:NDK_ROOT,$env:NDKROOT,$env:JAVA_HOME = $before
    $env:TEMP,$env:TMP,$env:uebp_LogFolder = $originalTemp
}
