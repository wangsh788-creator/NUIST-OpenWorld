#requires -Version 7.0
# Render straight from the isolated Win64 test session, including the game's
# stereo mix. Select one or several reels to repeat an interrupted take.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$GameDir,
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag = 'tour01',
    [ValidateRange(1, 7)][int[]]$Reel = (1..7)
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$game = (Resolve-Path -LiteralPath $GameDir).Path
$exe = Join-Path $game 'Ningliu.exe'
if (!(Test-Path -LiteralPath $exe -PathType Leaf)) { throw 'Pass the folder containing Ningliu.exe.' }
$logs = Join-Path $root '.work\ue-logs'
[void][IO.Directory]::CreateDirectory($logs)
foreach ($n in $Reel) {
    $prefix = "tour-$Tag-$n"
    $frames = Join-Path $root ".work\$prefix"
    $log = Join-Path $logs "$prefix.log"
    if ((Test-Path -LiteralPath $frames) -or (Test-Path -LiteralPath $log)) { throw "Choose a new take. Already recorded $prefix" }
    $options = "-NingTest -NingFilm -NingTour=$n -RenderOffscreen -DeterministicAudio -UseFixedTimeStep -FPS=30" +
        ' -NoScreenMessages -ForceRes -NoVSync -NingDir="' + $frames + '" -unattended -NoSplash -NoCrashDialog' +
        ' -NoLoadingScreen -NoP4 -NoAnalytics -NoSendReports -ResX=1920 -ResY=1080 -windowed -abslog="' + $log + '"'
    Write-Output "Recording $prefix"
    $p = Start-Process -FilePath $exe -WorkingDirectory $game -ArgumentList $options -WindowStyle Hidden -PassThru -Wait
    if ($p.ExitCode -ne 0) { throw "Game returned $($p.ExitCode). See $log" }
    $bad = Select-String -LiteralPath $log -Pattern 'Fatal error|: Error:|Ensure condition failed'
    $count = @(Get-ChildItem -LiteralPath $frames -File -Filter 'frame_*.png').Count
    $total = Select-String -LiteralPath $log -Pattern "N219 TOUR COMPLETE $n frames=(\d+)"
    if (!$total -or $count -le 0 -or $count -ne [int]$total.Matches[0].Groups[1].Value) {
        throw "Missing frames or completion marker, see $log"
    }
    $audio = Join-Path $frames 'mix.wav'
    if ($bad -or !(Test-Path -LiteralPath $audio) -or [Math]::Abs((Get-Item -LiteralPath $audio).Length - 44 - 6400 * $count) -gt 6400) {
        throw "Missing audio, gameplay outcome or engine error. See $log"
    }
    Write-Output "$prefix completed with $count frames."
}
