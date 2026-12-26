#Requires -Version 7.2
# Compare a real cold start with its settled text. Never use a tour's glyph waits here.
[CmdletBinding(DefaultParameterSetName='Package')]
param(
    [Parameter(ParameterSetName='Package', Mandatory)][string]$Executable,
    [Parameter(ParameterSetName='Editor', Mandatory)][string]$Engine,
    [ValidateSet('home','workshop')][string]$Scene='workshop',
    [ValidateSet('zh','en')][string]$Language='zh',
    [Parameter(ParameterSetName='Editor')][switch]$MobilePreview,
    [switch]$DryRun
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$root = Split-Path -Parent $PSScriptRoot
$launch = @()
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
function Measure-GalleryInk([string]$FirstFile,[string]$FinalFile,[string]$Scene) {
    # 1280x720 design crops exclude animated artwork. The selected label and
    # compare chip draw dark ink on mint. Read all other captions as light ink.
    $boxes = if ($Scene -eq 'home') {
        @(
            @('brand',89,22,207,56),
            @('featured-1',202,104,381,162),
            @('featured-2',603,104,783,162),
            @('featured-3',1000,104,1183,162),
            @('buttons',64,348,366,407),
            @('flight',465,348,766,407),
            @('motion',864,348,1165,407),
            @('signals',64,580,366,637),
            @('type',465,580,766,637),
            @('cargo',864,580,1165,637),
            @('legend',850,677,1228,704)
        )
    } else {
        @(
            @('title',39,99,167,142),
            @('name',905,167,1120,200),
            @('variant-1',948,219,1103,249),
            @('variant-2',948,270,1103,300),
            @('variant-3',948,321,1103,351),
            @('rating',902,418,963,501),
            @('auto',52,595,153,625),
            @('compare',690,595,853,625,'dark'),
            @('world-1',500,208,604,233,'dark'),
            @('world-2',730,204,838,228),
            @('world-3',86,346,189,369),
            @('world-4',173,522,274,544),
            @('tips',38,677,415,705)
        )
    }
    $first = [System.Drawing.Bitmap]::new($FirstFile)
    try {
        $last = [System.Drawing.Bitmap]::new($FinalFile)
        try {
            if ($first.Width -ne 1280 -or $first.Height -ne 720 -or $last.Width -ne 1280 -or $last.Height -ne 720) {
                throw 'Expected 1280x720 frames.'
            }
            foreach ($box in $boxes) {
                $dark = $box.Count -eq 6
                # The four world panels bob with the model. Fit only that small vertical
                # shift so a moving caption is compared with its own settled pixels.
                $travel = if ($box[0] -like 'world-*') { 9 } else { 0 }
                $early = $late = $common = 0
                $best = -1.0
                $offset = 0
                for ($dy=-$travel; $dy -le $travel; ++$dy) {
                    $hits = $pixels = 0
                    for ($y=$box[2]; $y -lt $box[4]; ++$y) {
                        for ($x=$box[1]; $x -lt $box[3]; ++$x) {
                            $p = $first.GetPixel($x,$y+$dy).G
                            $q = $last.GetPixel($x,$y).G
                            if ($dark) { $p=255-$p; $q=255-$q }
                            if ($p -gt 128) { ++$pixels }
                            if ($q -gt 128) {
                                if ($dy -eq -$travel) { ++$late }
                                if ($p -gt 128) { ++$hits }
                            }
                        }
                    }
                    $score = $hits/[math]::Max(1,$pixels+$late)
                    if ($score -gt $best) { $best=$score; $common=$hits; $early=$pixels; $offset=$dy }
                }
                $ratio = $early/[math]::Max(1,$late)
                $shared = $common/[math]::Max(1,$late)
                [pscustomobject]@{
                    label=$box[0]; offsetY=$offset; first=$early; settled=$late; ratio=[math]::Round($ratio,3); overlap=[math]::Round($shared,3)
                    ok=($late -gt 20 -and $ratio -ge .80 -and $ratio -le 1.24 -and $shared -ge .73)
                }
            }
        } finally { $last.Dispose() }
    } finally { $first.Dispose() }
}

$Scene = $Scene.ToLowerInvariant()
$Language = $Language.ToLowerInvariant()
$batch = [guid]::NewGuid().ToString('N')
$base = 'FirstText_' + $batch
$out = Join-Path $root "Saved\TextChecks\$Scene-$Language-$batch"
$log = Join-Path $out 'run.log'
$commands = @('t.MaxFPS 60')
# Each DEFER postpones a command by one frame. The first one lets the map create
# the showcase. There is no prewarm, artificial input or polling for visible text.
foreach ($step in 1,8,30,180) {
    $commands += ('DEFER '*$step) + ('Shot filename={0}_{1:000}.png -nosuffix' -f $base,$step)
}
$commands += ('DEFER '*186) + 'quit'
$launch += @("-GalleryExhibit=$Scene","-GalleryLanguage=$Language",
    '-NoHMD','-NoLiveCoding','-NoSound','-NoP4','-NoSplash','-unattended','-RenderOffScreen',
    '-Windowed','-ForceRes','-ResX=1280','-ResY=720','-NoVSync','-Seconds=45',
    ('-ExecCmds="{0}"' -f ($commands -join ',')),('-abslog="{0}"' -f $log))
if ($MobilePreview) { $launch += @('-d3d11','-FeatureLevelES31') }
if ($DryRun) { Write-Output ('"{0}" {1}' -f $exe.FullName,($launch -join ' ')); return }

[void][IO.Directory]::CreateDirectory($out)
Write-Host "Cold text $Scene / $Language in $out"
$start = [datetime]::UtcNow
$game = Start-Process -FilePath $exe.FullName -ArgumentList $launch -WorkingDirectory $cwd -WindowStyle Hidden -PassThru
try {
    if (!$game.WaitForExit(240000)) {
        if (!$game.HasExited) { $game.Kill($true); $game.WaitForExit() }
        throw "Cold start timed out. See $log"
    }
    if ($game.ExitCode -ne 0) { throw "Cold start exited with $($game.ExitCode). See $log" }
} finally { $game.Dispose() }

$lines = Get-Content -LiteralPath $log -Encoding utf8
$page = if ($Scene -eq 'home') { 0 } else { 9 }
if (@($lines -match "EXHIBIT OPEN page=$page lang=$Language ").Count -ne 1 -or
    $lines -match 'GALLERY FAIL|Assertion failed:|Ensure condition failed:|Fatal error:|Unhandled Exception:|has no glyph|Failed to compile Material') {
    throw "Invalid cold start. See $log"
}
if ($MobilePreview -and !($lines -match 'Feature Level ES3_1 is supported and will be used')) {
    throw 'The mobile preview did not use ES 3.1.'
}
$found = @(Get-ChildItem -LiteralPath (Join-Path $saved 'Screenshots') -Recurse -File -Filter "$($base)_*.png")
if ($found.Count -ne 4) { throw "Missing one of the four screenshots. See $log" }
foreach ($file in $found) {
    if ($file.LastWriteTimeUtc -lt $start -or $file.Name -notmatch "_(001|008|030|180)\.png$" -or $file.Length -lt 4096) {
        throw "Invalid screenshot $file"
    }
    Copy-Item -LiteralPath $file.FullName -Destination (Join-Path $out "Frame$($Matches[1]).png")
}
Add-Type -AssemblyName System.Drawing
$checks = @(foreach ($step in '001','008','030') {
    $boxes = Measure-GalleryInk "$out\Frame$step.png" "$out\Frame180.png" $Scene
    foreach ($box in $boxes) {
        $box | Add-Member -NotePropertyName frame -NotePropertyValue ([int]$step) -PassThru
    }
})
[ordered]@{
    scene=$Scene; language=$Language; mobilePreview=[bool]$MobilePreview
    width=1280; height=720; referenceFrame=180; samples=$checks
} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $out 'checks.json') -Encoding utf8
$failed = @($checks | Where-Object { !$_.ok })
if ($failed.Count) {
    $failed | Format-Table
    throw "Incomplete or displaced cold text in $($failed.Count) region(s). See $out"
}
Write-Host "Verified $($checks.Count) text samples across frames 1, 8 and 30 in $out"
