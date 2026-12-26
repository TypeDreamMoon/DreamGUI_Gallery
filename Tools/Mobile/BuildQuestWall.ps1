#Requires -Version 7.2
# Package Map 01 and the standalone XR input smoke test in one Quest APK.
[CmdletBinding()]
param(
    [string]$Engine = $env:DREAMGUI_ENGINE,
    [string]$Sdk = $env:ANDROID_HOME,
    [string]$Ndk = $env:NDKROOT,
    [string]$JavaHome = $env:JAVA_HOME,
    [ValidateRange(1,64)][int]$Jobs = 6,
    [switch]$Inspection,
    [switch]$Workshop,
    [switch]$Build
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$project = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$stash = Join-Path $project ('.tmp\quest-settings-' + [guid]::NewGuid().ToString('N'))
$recipe = [ordered]@{
    'Config/DefaultEngine.ini' = @(
        @('PackageName=com.typedreammoon.dreamgui.gallery','PackageName=com.typedreammoon.dreamguixr.gallerycheck'),
        @('bPackageForMetaQuest=False', @'
bPackageForMetaQuest=True
ExtraApplicationSettings=<meta-data android:name="com.oculus.supportedDevices" android:value="quest2|questpro|quest3|quest3s" />

[DreamGUI.Gallery]
StartInXR=True
'@),
        @('[/Script/Engine.RendererSettings]', @'
[/Script/Engine.RendererSettings]
r.MobileHDR=False
vr.MobileMultiView=True
r.Mobile.UseHWsRGBEncoding=True
'@)
    )
    'Config/DefaultGame.ini' = ,@('[/Script/EngineSettings.GeneralProjectSettings]', @'
[/Script/EngineSettings.GeneralProjectSettings]
bStartInVR=True
'@)
    'DreamGUI_Gallery.uproject' = ,@('{ "Name": "DreamGUI", "Enabled": true },', @'
{ "Name": "DreamGUI", "Enabled": true },
		{ "Name": "OpenXR", "Enabled": true },
		{ "Name": "OpenXRHandTracking", "Enabled": true },
'@)
}
if ($Inspection -and $Workshop) { throw 'Choose one Quest startup exhibit.' }
if ($Inspection -or $Workshop) {
    # One project and one Quest package identity for all three startup modes.
    $mode = $recipe['Config/DefaultEngine.ini'][1]
    $key = if ($Workshop) { 'StartInWorkshopXR' } else { 'StartInInspectionXR' }
    $mode[1] = $mode[1].Replace('StartInXR=True', "StartInXR=True`n$key=True")
}
$changes = @()
foreach ($file in $recipe.Keys) {
    $path = (Get-Item -LiteralPath (Join-Path $project $file)).FullName
    $bytes = [IO.File]::ReadAllBytes($path)
    $utf = [Text.UTF8Encoding]::new($false,$true)
    $text = $utf.GetString($bytes)
    $eol = if ($text.Contains("`r`n")) { "`r`n" } else { "`n" }
    if ($text -match '(?im)^\s*(?:bStartInVR|r.MobileHDR|vr.MobileMultiView|r.Mobile.UseHWsRGBEncoding|ExtraApplicationSettings|StartInXR|StartInInspectionXR|StartInWorkshopXR)\s*=|"OpenXR(HandTracking)?"') {
        throw "Existing XR configuration in $file. Use BuildMobile.ps1 -Profile QuestWall with your own settings."
    }
    foreach ($edit in $recipe[$file]) {
        $from = $edit[0]
        if (!$text.Contains($from) -or $text.IndexOf($from) -ne $text.LastIndexOf($from)) { throw "Unrecognized configuration in $file." }
        $text = $text.Replace($from, ($edit[1] -replace '\r?\n',$eol))
    }
    $changes += [pscustomobject]@{
        Path=$path; Bytes=$bytes; Patched=$utf.GetBytes($text)
        OriginalHash=[Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($bytes))
        Saved=Join-Path $stash (Split-Path -Leaf $path)
    }
}
if (!$Build) {
    $scene = if ($Inspection) { 'the car inspection' } elseif ($Workshop) { 'the spatial workshop' } else { 'the button wall' }
    Write-Output "Validated $($changes.Count) temporary settings edits for $scene. Run with -Build for QuestWall ASTC."
    return
}
$running = Get-CimInstance Win32_Process -Filter "Name='UnrealEditor.exe' OR Name='UnrealEditor-Cmd.exe' OR Name='DreamGUI_Gallery.exe'" |
    Where-Object { $_.CommandLine -and $_.CommandLine.Replace('/','\').Contains($project, [StringComparison]::OrdinalIgnoreCase) }
if ($running) { throw 'Close this Gallery project before packaging.' }
[void][IO.Directory]::CreateDirectory($stash)
$applied = @()
try {
    foreach ($item in $changes) {
        if ((Get-FileHash -LiteralPath $item.Path).Hash -ne $item.OriginalHash) { throw 'Concurrent settings change detected.' }
        [IO.File]::WriteAllBytes($item.Saved,$item.Bytes)
        [IO.File]::WriteAllBytes($item.Path,$item.Patched)
        $applied += $item
    }
    & (Join-Path $PSScriptRoot 'BuildMobile.ps1') -Profile QuestWall -Engine $Engine -Ndk $Ndk -Sdk $Sdk -JavaHome $JavaHome -Jobs $Jobs -Build
} finally {
    $conflicts = @()
    foreach ($item in $applied) {
        $expected = [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($item.Patched))
        if (!(Test-Path -LiteralPath $item.Path) -or (Get-FileHash -LiteralPath $item.Path).Hash -ne $expected) {
            $conflicts += $item.Path
            continue
        }
        [IO.File]::WriteAllBytes($item.Path,$item.Bytes)
        if ((Get-FileHash -LiteralPath $item.Path).Hash -ne $item.OriginalHash) { $conflicts += $item.Path }
    }
    if ($conflicts.Count) { throw "Settings changed while packaging. Preserved newer files. Originals in $stash." }
    Write-Host 'Restored the Gallery settings byte-for-byte.'
}
