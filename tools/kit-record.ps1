#requires -Version 7.0
# Render from the actual Win64 release without capturing a desktop or microphone.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$GameDir,
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag = 'first'
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$game = (Resolve-Path -LiteralPath $GameDir).Path
$exe = Join-Path $game 'Ningliu.exe'
$frames = Join-Path $root ".work\kitfilm-$Tag"
$log = Join-Path $root ".work\ue-logs\kitfilm-$Tag.log"
if (!(Test-Path -LiteralPath $exe -PathType Leaf)) { throw 'Pass the folder containing the release launcher Ningliu.exe.' }
if ((Test-Path -LiteralPath $frames) -or (Test-Path -LiteralPath $log)) { throw 'Use a new take tag.' }
[IO.Directory]::CreateDirectory((Split-Path -Parent $log)) | Out-Null
$options = '-NingTest -NingFilm -NingKitReel -RenderOffscreen -DeterministicAudio -UseFixedTimeStep -FPS=30 -NoScreenMessages -ForceRes -NoVSync -NingDir="' + $frames +
    '" -unattended -NoSplash -NoCrashDialog -NoLoadingScreen -NoP4 -NoAnalytics -NoSendReports -ResX=1920 -ResY=1080 -windowed -abslog="' + $log + '"'
$p = Start-Process -FilePath $exe -WorkingDirectory $game -ArgumentList $options -WindowStyle Hidden -PassThru -Wait
if ($p.ExitCode -ne 0) { throw "Game returned $($p.ExitCode). See $log" }
$bad = Select-String -LiteralPath $log -Pattern 'Fatal error|: Error:|Ensure condition failed'
$count = @(Get-ChildItem -LiteralPath $frames -File -Filter 'frame_*.png').Count
if (!(Select-String -LiteralPath $log -SimpleMatch 'N219 KIT FILM COMPLETE 2160')) { throw 'Missing gameplay completion marker.' }
if ($bad -or $count -ne 2160 -or !(Test-Path -LiteralPath (Join-Path $frames 'mix.wav'))) { throw "Incomplete render or engine error. See $log" }
& python -B (Join-Path $PSScriptRoot 'check_kit_reel.py') $frames --log $log
if ($LASTEXITCODE) { throw 'Check the UE audio take.' }
Write-Output "$count frames in $frames"
