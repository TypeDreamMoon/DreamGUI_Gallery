#Requires -Version 7.2
# Consume one app session only. Offline logs alone cannot prove device identity.
[CmdletBinding(DefaultParameterSetName='File')]
param(
    [Parameter(Mandatory)][ValidateSet('Gallery','Quest','QuestWall')][string]$Profile,
    [Parameter(Mandatory,ParameterSetName='File')][string]$Log,
    [Parameter(Mandatory,ParameterSetName='Memory')][string[]]$Lines,
    [ValidateSet('Screen','World','Both')][string]$Space = 'Both',
    [ValidateSet('Mesh','Instanced','Gpu')][string]$Renderer,
    [ValidateSet('Immediate','Batched')][string]$Rows = 'Batched',
    [int]$Frames,
    [int]$Warmup,
    [ValidateRange(3,1800)][Alias('Windows')][int]$RequestedWindows,
    [switch]$ReportOnly
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
if ($PSCmdlet.ParameterSetName -eq 'File') { $Lines = @(Get-Content -LiteralPath $Log -Encoding utf8) }
$errorsFound = [Collections.Generic.List[string]]::new()
$report = [ordered]@{ Profile=$Profile }
if ($RequestedWindows -and $Profile -eq 'Gallery') { throw 'Window counts apply to headset captures only.' }
if ($Profile -ne 'Quest') {
    $report.RequestedRenderer = $Renderer
    $report.Clock = @(($Lines -match 'GALLERY CLOCK ') -replace '^.*?GALLERY CLOCK ', 'GALLERY CLOCK ')
    $report.Rect = @(($Lines -match 'GALLERY RECT ') -replace '^.*?GALLERY RECT ', 'GALLERY RECT ')
}
foreach ($issue in $Lines -match '^CAPTURE FAIL ') { $errorsFound.Add($issue) }
$crashes = @($Lines -match 'Fatal error:|Fatal signal \d+|FATAL EXCEPTION|Assertion failed:|Ensure condition failed:|GALLERY FAIL|XRSmoke failed|Log(?:ButtonField|DreamXRSmoke|DreamGUIRenderer|VulkanRHI): Error:')
if ($crashes.Count) { $errorsFound.Add("Failure markers detected ($($crashes.Count)).") }
if ($Profile -in 'Quest','QuestWall') {
    $ready = if ($Profile -eq 'QuestWall') { ,@($Lines -match 'GALLERY XR ready wall=10000 preview=0') }
        else { ,@($Lines -match 'XRSmoke ready worldPanel=1 controllers=2 gaze=1') }
    if ($ready.Count -ne 1) { $errorsFound.Add('Expected one headset scene startup.') }
    $report.MetaMobile = [bool]($Lines -match 'Meta Mobile OpenXR')
    $report.VulkanMultiview = [bool]($Lines -match 'VULKAN_ES3_1_ANDROID, bIsMobileMultiViewEnabled=1')
    if (!$report.MetaMobile -or !$report.VulkanMultiview) { $errorsFound.Add('Meta Mobile OpenXR or Vulkan multi-view evidence missing.') }
    # Preserve event order and the exact boundary between the two initial
    # reporting windows and the later sample. An ensure and its XR result may
    # appear on separate lines or on the same one.
    $completed = 0
    $events = [Collections.Generic.List[object]]::new()
    foreach ($line in $Lines) {
        if ($line -match 'XRSmoke stereo=|GALLERY XR stereo=') { $completed++; continue }
        $phase = if ($completed -lt 2) { 'Startup' } else { 'Later' }
        if ($line -match 'Ensure condition failed:') {
            $events.Add([pscustomobject]@{ Phase=$phase; AfterWindows=$completed; Code='Ensure'; Call=$null })
        }
        if ($line -match 'XR_ERROR_\w+' -or $line -cmatch '\bxr[A-Z]\w+.*(?:failed|Error code)') {
            $call = [regex]::Match($line, '\bxr[A-Z]\w+').Value
            $name = [regex]::Match($line, 'XR_ERROR_\w+').Value
            if (!$name) { $name = 'XR call failed' }
            $events.Add([pscustomobject]@{ Phase=$phase; AfterWindows=$completed; Code=$name; Call=$call })
        }
    }
    $report.XrEvents = $events.ToArray()
    $report.XrErrors = @($events | Where-Object Code -ne 'Ensure' | ForEach-Object { $_.Code })
    $report.Ensures = $events.Where({ $_.Code -eq 'Ensure' }).Count
    if ($report.XrErrors.Count) { $errorsFound.Add('OpenXR errors recorded, even if tracking later recovered.') }
    if ($Profile -eq 'Quest') {
        $clicks = [ordered]@{}
        foreach ($source in 'LEFT','GAZE','RIGHT') {
            $clicks[$source] = @($Lines -match "XRSmoke click source=$source tile=(LEFT|GAZE|RIGHT) count=[1-9]\d*").Count
            if (!$clicks[$source]) { $errorsFound.Add("Missing $source click.") }
        }
        $report.Clicks = $clicks
        # A real input event remains observable even if the app is closed before the timer expires.
        $report.AllInputSourcesObserved = [bool]($clicks.LEFT -and $clicks.RIGHT -and $clicks.GAZE)
    } else {
        $readyRenderer = $null
        if ($ready.Count -eq 1 -and $ready[0] -match '\brenderer=(\w+)') { $readyRenderer = $Matches[1] }
        $report.ReadyRenderer = $readyRenderer
        if ($Renderer -and $Renderer -ne $readyRenderer) { $errorsFound.Add('The wall did not start with the requested renderer.') }
        $sources = [ordered]@{ LEFT=0; RIGHT=0; GAZE=0; OTHER=0 }
        $report.ClickEvents = @(foreach ($line in $Lines -match 'GALLERY XR click ') {
            if ($line -notmatch 'GALLERY XR click source=(LEFT|RIGHT|GAZE|OTHER) index=(\d+) count=(\d+)\b' -or [int]$Matches[2] -ge 10000) {
                $errorsFound.Add('Malformed wall click event.')
                continue
            }
            $sources[$Matches[1]]++
            [pscustomobject]@{ Source=$Matches[1]; Index=[int]$Matches[2]; Count=[int]$Matches[3] }
        })
        $report.ClickSources = $sources
        $report.AllInputSourcesObserved = [bool]($sources.LEFT -and $sources.RIGHT -and $sources.GAZE)
    }
    $windows = @(foreach ($line in $Lines) {
        if ($Profile -eq 'QuestWall' -and $line -match 'GALLERY XR stereo=') {
            if ($line -notmatch 'GALLERY XR stereo=([01]) tracked=([01]) preview=([01]) faces=(\d+) frames=(\d+) mean=(\d+(?:\.\d+)?) clicks=(\d+) motion=(\w+)(.*)$') {
                $errorsFound.Add('Malformed wall telemetry window.')
                continue
            }
            $wall = [ordered]@{ Tracked=($Matches[1] -eq '1' -and $Matches[2] -eq '1'); Preview=($Matches[3] -ne '0')
                Faces=[int]$Matches[4]; Frames=[int]$Matches[5]; AverageMs=[double]$Matches[6]; Clicks=[int]$Matches[7]; Motion=$Matches[8]
                Paused=$null; Renderer=$readyRenderer; Gpu=$null; Cpu=$null; Animated=$null; Uploads=$null
                P95Ms=$null; MaxMs=$null; PaintMs=$null; ManagerMs=$null }
            $extra = $Matches[9].Trim()
            # A legacy window ends at motion. Missing counters are unknown, never zero.
            if ($extra) {
                if ($extra -notmatch '^paused=([01]) renderer=(\w+) gpu=(\d+) cpu=(\d+) animated=(\d+(?:\.\d+)?) uploads=(\d+(?:\.\d+)?)(.*)$') {
                    $errorsFound.Add('Malformed or incomplete wall renderer counters.')
                    continue
                }
                $wall.Paused = $Matches[1] -eq '1'
                $wall.Renderer = $Matches[2]
                $wall.Gpu = [int]$Matches[3]
                $wall.Cpu = [int]$Matches[4]
                $wall.Animated = [double]$Matches[5]
                $wall.Uploads = [double]$Matches[6]
                $timing = $Matches[7].Trim()
                if ($timing) {
                    if ($timing -notmatch '^p95=(\d+(?:\.\d+)?) max=(\d+(?:\.\d+)?) paint=(\d+(?:\.\d+)?) manager=(\d+(?:\.\d+)?)$') {
                        $errorsFound.Add('Malformed or incomplete wall timing fields.')
                        continue
                    }
                    # Percentiles describe this window only. No cross-window P95
                    # can be reconstructed from per-window summaries.
                    $wall.P95Ms = [double]$Matches[1]
                    $wall.MaxMs = [double]$Matches[2]
                    $wall.PaintMs = [double]$Matches[3]
                    $wall.ManagerMs = [double]$Matches[4]
                }
            }
            [pscustomobject]$wall
        } elseif ($Profile -eq 'Quest' -and $line -match 'XRSmoke stereo=(\d) hmdTracked=(\d) preview=(\d).*?frames=(\d+) avgFrameMs=([\d.]+)') {
            [pscustomobject]@{ Tracked=($Matches[1] -eq '1' -and $Matches[2] -eq '1'); Preview=($Matches[3] -ne '0')
                Frames=[int]$Matches[4]; AverageMs=[double]$Matches[5] }
        }
    })
    $report.WindowCount = $windows.Count
    if ($RequestedWindows) {
        $report.RequestedWindows = $RequestedWindows
        if ($windows.Count -ne $RequestedWindows) { $errorsFound.Add('Window count did not match the requested capture length.') }
    }
    $report.Startup = @($windows | Select-Object -First 2)
    $later = @($windows | Select-Object -Skip 2)
    $report.LaterWindows = $later.Count
    if ($windows.Where({ $_.Preview -or $_.Frames -lt 1 -or $_.AverageMs -le 0 }).Count) { $errorsFound.Add('Invalid or desktop preview window.') }
    if (!$later.Count -or $later.Where({ !$_.Tracked }).Count) { $errorsFound.Add('Missing sustained stereo/head tracking after startup.') }
    if ($later.Count) {
        if ($Profile -eq 'QuestWall') {
            $report.Clicks = $later[-1].Clicks
            # A click may arrive in the partial window just before collection ends.
            if ($report.ClickEvents.Count) {
                $report.Clicks = [math]::Max($report.Clicks, $report.ClickEvents[-1].Count)
            }
            $report.LaterSamples = $later
            if ($Renderer -and $later.Where({ $_.Renderer -ne $Renderer }).Count) {
                $errorsFound.Add('Renderer changed during a fixed-path wall capture.')
            }
            if ($Renderer -eq 'Gpu' -and $later.Where({ $_.Gpu -ne 10000 -or $_.Cpu -ne 0 -or $_.Animated -le 0 }).Count) {
                $errorsFound.Add('The requested GPU wall needs 10,000 bindings and animated draw evidence in every measured window.')
            }
            # A window records the state at report time. Keep the ordered samples
            # for transitions, and weight per-frame averages by their frame count.
            $report.ByMotion = @($later | Group-Object Motion,Paused,Renderer | ForEach-Object {
                $group = $_.Group
                $n = ($group | Measure-Object Frames -Sum).Sum
                $summary = [ordered]@{ Motion=$group[0].Motion; Paused=$group[0].Paused; Renderer=$group[0].Renderer
                    Windows=$group.Count; Frames=$n; MeanMs=$null; Gpu=$null; Cpu=$null; Animated=$null; Uploads=$null }
                foreach ($key in 'MeanMs','Gpu','Cpu','Animated','Uploads') {
                    $property = if ($key -eq 'MeanMs') { 'AverageMs' } else { $key }
                    if (!$n -or $null -eq $group[0].$property) { continue }
                    $total = 0.0
                    foreach ($sample in $group) { $total += $sample.Frames * [double]$sample.$property }
                    $summary[$key] = $total / $n
                }
                [pscustomobject]$summary
            })
            if ($later.Where({ $_.Faces -ne 10000 }).Count) { $errorsFound.Add('Incomplete wall geometry.') }
            if (!$report.Clicks) { $errorsFound.Add('No recorded wall interaction.') }
        }
        $report.LaterFrames = ($later | Measure-Object Frames -Sum).Sum
        $sorted = @($later.AverageMs | Sort-Object)
        $report.MedianWindowMs = ($sorted[[math]::Floor(($sorted.Count-1)/2)] + $sorted[[math]::Floor($sorted.Count/2)])/2
        $report.SlowestWindowMs = $sorted[-1]
    }
} else {
    $layouts = @(if ($Space -ne 'World') { 'ScreenSpace' }; if ($Space -ne 'Screen') { 'WorldSpace' })
    $count = $layouts.Count * 5
    $begin = @($Lines -match 'GALLERY BEGIN ')
    $end = @($Lines -match 'GALLERY PASS ')
    if ($begin.Count -ne 1 -or $begin[0] -notmatch "GALLERY BEGIN size=([1-9]\d*x[1-9]\d*) cases=$count warmup=(\d+) frames=(\d+) batchRows=(\d)\b") {
        $errorsFound.Add('Expected one run with the requested layout count.')
    } else {
        $report.Size = $Matches[1]
        $report.Warmup = [int]$Matches[2]
        $report.Frames = [int]$Matches[3]
        $report.BatchRows = [int]$Matches[4]
        if ($report.BatchRows -ne [int]($Rows -eq 'Batched') -or $report.Warmup -lt 5 -or $report.Frames -lt 10 -or
            ($Warmup -and $Warmup -ne $report.Warmup) -or ($Frames -and $Frames -ne $report.Frames)) {
            $errorsFound.Add('Warmup, frame count or upload mode mismatch.')
        }
        if ($end.Count -ne 1 -or $end[0] -notmatch "GALLERY PASS cases=$count\b" -or [array]::IndexOf($Lines,$end[0]) -le [array]::IndexOf($Lines,$begin[0])) {
            $errorsFound.Add('No matching terminal PASS.')
        } else {
            $session = $Lines[([array]::IndexOf($Lines,$begin[0]))..([array]::IndexOf($Lines,$end[0]))]
            $results = @($session -match 'GALLERY RESULT ')
            if ($results.Count -ne $count) { $errorsFound.Add('Wrong number of results.') }
            if ($Renderer -eq 'Mesh' -and $report.Rect.Count) { $errorsFound.Add('Unexpected instancing counters in a Mesh run.') }
            if ($Renderer -eq 'Gpu') {
                $bindings = @($session -match 'GALLERY CLOCK ')
                if ($bindings.Count -ne $layouts.Count -or @($bindings -notmatch 'GALLERY CLOCK bound=10000 cpu=0\b').Count) {
                    $errorsFound.Add('Missing 10,000 hardware bindings for a measured layout.')
                }
            }
            if ($Renderer -in 'Instanced','Gpu') {
                $sequence = @($session -match 'GALLERY (RESULT|RECT) ')
                if ($sequence.Count -ne 2 * $count) {
                    $errorsFound.Add('Missing result or RECT counters for the requested renderer.')
                } else {
                    for ($i = 0; $i -lt $count; ++$i) {
                        $pattern = "GALLERY RECT path=$Renderer instances=(\d+(?:\.\d+)?) draws=(\d+(?:\.\d+)?) .+?animated=(\d+(?:\.\d+)?)\s*$"
                        if ($sequence[2 * $i] -notmatch 'GALLERY RESULT ' -or $sequence[2 * $i + 1] -notmatch $pattern -or
                            [double]$Matches[1] -lt 10000 -or [double]$Matches[2] -le 0 -or
                            ($Renderer -eq 'Gpu' -and [double]$Matches[3] -lt 10000) -or
                            ($Renderer -eq 'Instanced' -and [double]$Matches[3] -ne 0)) {
                            $errorsFound.Add("Result $($i + 1) did not submit the requested rectangle workload.")
                        }
                    }
                }
            }
            foreach ($layout in $layouts) {
                if (@($session -match "GALLERY HITCHECK space=$layout hits=5/5\b").Count -ne 1 -or
                    @($session -match "Field space=$layout buttons=10000 canvases=1\b").Count -ne 1) {
                    $errorsFound.Add("Missing button field or incomplete probes for $layout.")
                }
                foreach ($case in 'Still sweep=0','Color sweep=0','Wave sweep=0','Spin sweep=0','Wave sweep=1') {
                    $row = @($results -match "GALLERY RESULT round=1 space=$layout motion=$case ")
                    $hits = if ($case.EndsWith('=1')) { $report.Frames } else { 0 }
                    if ($row.Count -ne 1 -or $row[0] -notmatch "fps=([\d.]+) mean=([\d.]+) p95=([\d.]+) .*?vertices=(\d+) hits=$hits/$($report.Frames)\b" -or
                        [double]$Matches[1] -le 0 -or [double]$Matches[2] -le 0 -or [double]$Matches[3] -le 0 -or [int]$Matches[4] -lt 40000) {
                        $errorsFound.Add("Missing/invalid timing, geometry or hit count for $layout $case.")
                    }
                }
            }
            $report.Results = @($results -replace '^.*?GALLERY RESULT ', '')
        }
    }
}
$report.Passed = !$errorsFound.Count
$report.Issues = $errorsFound.ToArray()
[pscustomobject]$report
if (!$report.Passed -and !$ReportOnly) { throw ($errorsFound -join ' ') }
