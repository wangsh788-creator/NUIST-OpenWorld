[CmdletBinding()]
param(
    [ValidateSet(
        'Smoke', 'Full', 'Access', 'Posts', 'Academy', 'Library', 'Handbook', 'Traversal', 'Survey', 'Landmarks',
        'Commons', 'Story', 'Soccer', 'Weather', 'Skies', 'Contacts', 'Postures', 'Carry',
        'Circulator', 'Feng', 'Mingde', 'Lessons', 'Response', 'Oval', 'Roam', 'Architecture',
        'Passages', 'Activities', 'Impacts', 'Breaks', 'Arcade', 'Semester', 'Wayfinding', 'Journal', 'Frames', 'Driving', 'Film'
    )]
    [string]$Suite = 'Smoke',
    [ValidatePattern('^[A-Za-z0-9_-]+$')]
    [string]$Take = ('qa-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff')),
    [string]$Directory = 'artifacts/Windows',
    [switch]$Inspect
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $root
$folder = (Resolve-Path -LiteralPath $Directory).Path
if (!$folder.StartsWith((Join-Path $root 'artifacts\'), [StringComparison]::OrdinalIgnoreCase)) {
    throw 'Use a packaged build under artifacts.'
}
$exe = Join-Path $folder 'Ningliu.exe'
if (!(Test-Path -LiteralPath $exe -PathType Leaf)) {
    throw "No Windows bootstrap at $exe"
}

$log = Join-Path $root ".work/ue-logs/native-$Take.log"
$out = Join-Path $root "Review/Native-$Take"
$shots = Import-PowerShellDataFile -LiteralPath (Join-Path $PSScriptRoot 'review-shots.psd1')
[string[]]$names = $shots[$Suite]
if (!$names -or ($names -notmatch '^[a-zA-Z0-9_-]+$')) {
    throw "Missing or invalid shot names for $Suite"
}

$width, $height = 1600, 900
$timeout = 240000
$extra = '-NingVerify -NingHold=24'
switch ($Suite) {
    'Smoke'  { $width, $height = 1280, 720 }
    'Posts'  { $width = 1440 }
    'Frames' { $width, $height = 1920, 1080 }
    'Survey' { $width, $height = 1920, 1080 }
    'Landmarks' { $width, $height = 1920, 1080 }
    'Film' {
        $width, $height = 1920, 1080
        $timeout = 1200000
        $extra = '-NingFilm -NoVSync'
        $out = Join-Path $root ".work/frames-$Take"
    }
}

# NingDir keeps test saves and photographs out of the player's save slots.
$options = @(
    '-unattended -RenderOffscreen -NoSplash -NoLoadingScreen -NoCrashDialog'
    '-NoAnalytics -NoSendReports -NoSound'
    "-ResX=$width -ResY=$height -windowed -ForceRes -NoScreenMessages"
    "-NingTest -NingShots=$($names -join ',')"
    ('-NingDir="' + $out + '"')
    ('-abslog="' + $log + '"')
    $extra
) -join ' '

if (!$Inspect) {
    if ((Test-Path -LiteralPath $out) -or (Test-Path -LiteralPath $log)) {
        throw 'Take name in use. Select a new take name.'
    }
    [void](New-Item -ItemType Directory -Path $out)
    [void](New-Item -ItemType Directory -Path (Split-Path -Parent $log) -Force)
    $process = Start-Process -FilePath $exe -ArgumentList $options -WorkingDirectory $folder -PassThru -WindowStyle Hidden
    Write-Output "Test $Take, $Suite, pid $($process.Id)"
    if (!$process.WaitForExit($timeout)) { throw "Test is still running, inspect $log" }
    if ($process.ExitCode -ne 0) { throw "Test exit $($process.ExitCode), inspect $log" }
}

if (!(Test-Path -LiteralPath $log)) { throw 'No player log was created.' }
$content = [IO.File]::ReadAllText($log)
# UE looks for these optional profilers even on machines where they aren't installed.
$diagnostics = $content -replace "(?m)^LogWindows: Failed to load '(aqProf|VtuneApi|VtuneApi32e|WinPixGpuCapturer)\.dll' \(GetLastError=126\)\r?$", ""
if ($diagnostics -match 'N219 VERIFY BAD|Fatal error|: Error:|Ensure condition failed|Failed to load|N219 missing') {
    throw "Review the errors in $log"
}
$captures = @(Get-ChildItem -LiteralPath $out -File -Filter '*.png')
if ($Suite -eq 'Film') {
    $contact = & (Join-Path $PSScriptRoot 'film-contact.ps1') -LogText $content
    # 2233 is the current approach. The original 150 s reel hit the tree at 2241.
    if ($contact -notin 2233, 2241) { throw "Unexpected tree impact frame $contact" }
    foreach ($cue in 'N219 FILM ramp end', 'N219 CUE spar', 'swish=1') {
        if (!$content.Contains($cue)) { throw "Missing gameplay cue $cue" }
    }
    if ($captures.Count -ne 4500 -or !$content.Contains('N219 FILM COMPLETE 4500 frames at 30 fps')) {
        throw 'Missing film frames.'
    }
    Write-Output "To encode use tools/film-encode.ps1 -Take $Take"
    Write-Output "Verified $($captures.Count) images. $out"
    return
}

foreach ($name in $names) {
    $file = Get-Item -LiteralPath (Join-Path $out "$name.png")
    if ($file.Length -lt 8000) { throw "Missing capture $name" }
}
if ($captures.Count -ne $names.Length -or !$content.Contains("N219 REVIEW COMPLETE $($names.Length) captures")) {
    throw 'Missing captures.'
}
if ($content -notmatch 'N219 VERIFY DONE (\d+) checks 0 errors (\d+) simulation frames') {
    throw 'No verification summary.'
}
if ([int]$Matches[1] -lt 3600 -or [int]$Matches[2] -lt 156500) {
    throw 'Some tests have not run.'
}

foreach ($hz in 30, 60, 90, 144) {
    foreach ($boost in 0, 1) {
        if ($content -notmatch "N219 CHASE hz=$hz boost=$boost [^\r\n]* jumps=0 ") {
            throw "Missing smooth chase at $hz Hz, boost $boost"
        }
    }
}
if ($Suite -eq 'Semester') {
    foreach ($shot in $names) {
        if ($shot.StartsWith('term') -and !$content.Contains("N219 TERM $shot ")) {
            throw "Missing semester view $shot"
        }
    }
    if (!$content.Contains('N219 VERIFY semester: schedule, exams, shifts, delivery, clubs and migration')) {
        throw 'Missing semester round-trip checks'
    }
}
if ($Suite -eq 'Arcade') {
    foreach ($step in 'kitpistol gear=1','kittarget gear=2 shots=1','kitcollapse gear=3 shots=4 impacts=4 targets=0 breaks=4',
                      'kitrestore gear=3 shots=4 impacts=4 targets=0 breaks=0','kittankfire gear=4 shots=1','kithelifire gear=5 shots=1') {
        if (!$content.Contains("N219 PLAY $step")) { throw "Missing gameplay event $step" }
    }
}
if ($Suite -eq 'Driving') {
    foreach ($phase in 'launch', 'peak', 'down', 'up', 'brush', 'rider') {
        if (!$content.Contains("N219 CROSSING crossing$phase elapsed=")) {
            throw "Missing person contact: $phase"
        }
    }
}
foreach ($mark in @(
    'S8 manual view 30-240 fps, V, F5, disk, legacy, skip, photo zoom'
    'rail landing 30 fps'
    'rail landing 60 fps'
    'rail landing 120 fps'
    'issue photo legacy and moved file'
)) {
    if (!$content.Contains("N219 VERIFY $mark")) { throw "Missing camera regression test $mark" }
}
if ($content -notmatch 'N219 VERIFY sports=football\+sprint observations=6 errors=0') {
    throw 'Soccer, sprint or weather checks failed.'
}
Write-Output $Matches[0]
if ($Suite -eq 'Contacts' -and (!$content.Contains('N219 VERIFY companions reopened separately from quest') -or
    !$content.Contains('N219 VERIFY roommate walk west east west 144 fps'))) {
    throw 'Missing companion or court traversal tests.'
}

# Each log marker corresponds to a completed game-side check in Verification/.
$required = [ordered]@{
    'N219 VERIFY Fengyun courts=8 rims=16' = 'Missing outdoor basketball tests.'
    'N219 VERIFY breaks eight approaches, restore, repair, parked car and F5' = 'Missing damage and repair tests.'
    'N219 VERIFY physical contacts=20' = 'Missing contact tests.'
    'N219 VERIFY pursuit dispatch=15 escape=100 contact save resume' = 'Missing police pursuit checks.'
    'N219 VERIFY activities=2 records=2 isolated=1' = 'Missing activity checks.'
    'N219 VERIFY turn and bank 12 combinations' = 'Missing steering checks.'
    'N219 VERIFY audio=34 storage=isolated' = 'Missing sound or storage check.'
    'N219 VERIFY issue paths=2 commons=55' = 'Incomplete story or commons checks.'
    'N219 VERIFY classroom floors=33 rooms=262 seated=6' = 'Missing classroom checks.'
    'N219 VERIFY Ou Fang west steps, 2F, 201 optics, free practice, 1F save' = 'Missing west steps and optics checks.'
    'N219 VERIFY Changwang 2F, 202, plot, cursor, independent grade, save and return' = 'Missing data lab, cursor and grade checks.'
    'N219 PARKING posts=18 bays=36 shared=50 private=2' = 'Missing gate parking.'
    'N219 ACCESS 266 fence spans 18 posts 12 fare lanes' = 'Missing station or campus fixtures.'
}
if ($Suite -eq 'Story') {
    $required['N219 VERIFY printed actual group photograph and reopened newspaper'] = 'Missing newspaper photograph.'
}
foreach ($test in $required.GetEnumerator()) {
    if (!$content.Contains($test.Key)) { throw $test.Value }
}
if ($content -notmatch 'N219 VERIFY gallery reopened 1 screenshots and 49 aerials') {
    throw 'Gallery check failed.'
}
Write-Output "Verified $($captures.Count) images. $out"
