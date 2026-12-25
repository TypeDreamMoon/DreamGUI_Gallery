#Requires -Version 7.2
# Consume one app session only. Offline logs alone cannot prove device identity.
[CmdletBinding(DefaultParameterSetName='File')]
param(
    [Parameter(Mandatory)][ValidateSet('Gallery','Quest','QuestWall')][string]$Profile,
    [Parameter(Mandatory,ParameterSetName='File')][string]$Log,
    [Parameter(Mandatory,ParameterSetName='Memory')][string[]]$Lines,
    [ValidateSet('Screen','World','Both')][string]$Space = 'Both',
    [ValidateSet('Immediate','Batched')][string]$Rows = 'Batched',
    [int]$Frames,
    [int]$Warmup,
    [switch]$ReportOnly
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
if ($PSCmdlet.ParameterSetName -eq 'File') { $Lines = @(Get-Content -LiteralPath $Log -Encoding utf8) }
$errorsFound = [Collections.Generic.List[string]]::new()
$report = [ordered]@{ Profile=$Profile }
$crashes = @($Lines -match 'Fatal error:|Fatal signal \d+|FATAL EXCEPTION|Assertion failed:|Ensure condition failed:|GALLERY FAIL|XRSmoke failed|Log(?:ButtonField|DreamXRSmoke|DreamGUIRenderer|VulkanRHI): Error:')
if ($crashes.Count) { $errorsFound.Add("Failure markers detected ($($crashes.Count)).") }
if ($Profile -in 'Quest','QuestWall') {
    $ready = if ($Profile -eq 'QuestWall') { ,@($Lines -match 'GALLERY XR ready wall=10000 preview=0') }
        else { ,@($Lines -match 'XRSmoke ready worldPanel=1 controllers=2 gaze=1') }
    if ($ready.Count -ne 1) { $errorsFound.Add('Expected one headset scene startup.') }
    $report.MetaMobile = [bool]($Lines -match 'Meta Mobile OpenXR')
    $report.VulkanMultiview = [bool]($Lines -match 'VULKAN_ES3_1_ANDROID, bIsMobileMultiViewEnabled=1')
    if (!$report.MetaMobile -or !$report.VulkanMultiview) { $errorsFound.Add('Meta Mobile OpenXR or Vulkan multi-view evidence missing.') }
    $report.XrErrors = @($Lines -match 'XR_ERROR_\w+|xr\w+.*(?:failed|Error code)' | ForEach-Object {
        if ($_ -match 'XR_ERROR_\w+') { $Matches[0] } else { 'XR call failed' }
    })
    if ($report.XrErrors.Count) { $errorsFound.Add('OpenXR errors recorded, even if tracking later recovered.') }
    if ($Profile -eq 'Quest') {
        $clicks = [ordered]@{}
        foreach ($source in 'LEFT','GAZE','RIGHT') {
            $clicks[$source] = @($Lines -match "XRSmoke click source=$source tile=(LEFT|GAZE|RIGHT) count=[1-9]\d*").Count
            if (!$clicks[$source]) { $errorsFound.Add("Missing $source click.") }
        }
        $report.Clicks = $clicks
    }
    $windows = @(foreach ($line in $Lines) {
        if ($Profile -eq 'QuestWall' -and $line -match 'GALLERY XR stereo=(\d) tracked=(\d) preview=(\d) faces=(\d+) frames=(\d+) mean=([\d.]+) clicks=(\d+) motion=(\w+)') {
            [pscustomobject]@{ Tracked=($Matches[1] -eq '1' -and $Matches[2] -eq '1'); Preview=($Matches[3] -ne '0')
                Faces=[int]$Matches[4]; Frames=[int]$Matches[5]; AverageMs=[double]$Matches[6]; Clicks=[int]$Matches[7]; Motion=$Matches[8] }
        } elseif ($Profile -eq 'Quest' -and $line -match 'XRSmoke stereo=(\d) hmdTracked=(\d) preview=(\d).*?frames=(\d+) avgFrameMs=([\d.]+)') {
            [pscustomobject]@{ Tracked=($Matches[1] -eq '1' -and $Matches[2] -eq '1'); Preview=($Matches[3] -ne '0')
                Frames=[int]$Matches[4]; AverageMs=[double]$Matches[5] }
        }
    })
    $report.WindowCount = $windows.Count
    $report.Startup = @($windows | Select-Object -First 2)
    $later = @($windows | Select-Object -Skip 2)
    $report.LaterWindows = $later.Count
    if ($windows.Where({ $_.Preview -or $_.Frames -lt 1 -or $_.AverageMs -le 0 }).Count) { $errorsFound.Add('Invalid or desktop preview window.') }
    if (!$later.Count -or $later.Where({ !$_.Tracked }).Count) { $errorsFound.Add('Missing sustained stereo/head tracking after startup.') }
    if ($later.Count) {
        if ($Profile -eq 'QuestWall') {
            $report.Clicks = $later[-1].Clicks
            $report.ByMotion = @($later | Group-Object Motion | ForEach-Object {
                $group = $_.Group
                $n = ($group | Measure-Object Frames -Sum).Sum
                $ms = ($group | ForEach-Object { $_.Frames * $_.AverageMs } | Measure-Object -Sum).Sum
                [pscustomobject]@{ Motion=$_.Name; Windows=$group.Count; Frames=$n; MeanMs=$(if ($n) { $ms / $n }) }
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
