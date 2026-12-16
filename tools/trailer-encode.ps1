#requires -Version 7.0
# Post-production for the 32-shot release trailer. Inputs stay read-only.
[CmdletBinding()]
param(
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag = 'first',
    [string]$Score,
    [string]$Output,
    [string]$FFmpeg = 'ffmpeg',
    [ValidateRange(1,64)][int]$Threads = 10
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$take = Join-Path $root ".work\trailer-$Tag"
$work = Join-Path $root ('.work\post-' + $Tag + '-' + [guid]::NewGuid().ToString('N').Substring(0,8))
$plates = Join-Path $work 'cards'
$program = Join-Path $work 'titles.exe'
$master = Join-Path $work 'mix.wav'
$csc = Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
$ff = (Get-Command -Name $FFmpeg -CommandType Application -ErrorAction Stop | Select-Object -First 1).Source
if (!$Score) { $Score = Join-Path $root 'Music\Cloudbreak\mix\Cloudbreak-Main.wav' }
if (!$Output) { $Output = Join-Path $root ".work\Ningliu219-$Tag.mp4" }
$Score = (Resolve-Path -LiteralPath $Score).Path
$Output = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Output)
if (![IO.File]::Exists($csc)) { throw 'Install the .NET Framework 4 C# compiler.' }
if ((Test-Path -LiteralPath $Output) -or [IO.Path]::GetExtension($Output) -ne '.mp4') { throw 'Choose a new MP4 path.' }
if (![IO.Directory]::Exists([IO.Path]::GetDirectoryName($Output))) { throw 'Output folder does not exist.' }
if ($take.Contains('%') -or $plates.Contains('%')) { throw 'FFmpeg image sequences need a folder without a percent sign.' }
[IO.Directory]::CreateDirectory($work) | Out-Null
Write-Output "Working directory: $work"
function Invoke-NingliuMediaCheck {
    param([string]$Tool,[string[]]$Options)
    & python -B (Join-Path $PSScriptRoot $Tool) @Options
    if ($LASTEXITCODE) { throw "$Tool returned $LASTEXITCODE." }
}
Invoke-NingliuMediaCheck 'check_trailer.py' @($take)
Invoke-NingliuMediaCheck 'check_frames.py' @($take,'--mode','full','--strict','--workers','4')
Invoke-NingliuMediaCheck 'jumps.py' @($take,'--full','--strict','--workers','4')
Invoke-NingliuMediaCheck 'trailer_mix.py' @((Join-Path $take 'mix.wav'),$Score,$master,'--ffmpeg',$ff)
& $csc /nologo /codepage:65001 /target:exe /r:System.Drawing.dll "/out:$program" (Join-Path $PSScriptRoot 'TrailerCards.cs')
if ($LASTEXITCODE) { throw 'Title compiler failed.' }
& $program $plates
if ($LASTEXITCODE -or @(Get-ChildItem -LiteralPath $plates -File -Filter 'plate_*.png').Count -ne 2700) { throw 'Incomplete title sequence.' }
$graph = '[0:v]format=rgb24[foot];[foot][1:v]overlay=format=rgb:alpha=straight:shortest=1,fade=t=in:s=0:n=9,fade=t=out:s=2682:n=17,' +
         'scale=1920:1080:flags=lanczos+accurate_rnd:in_range=full:out_range=tv:out_color_matrix=bt709,format=yuv420p[v]'
$settings = @(
    '-nostdin','-hide_banner','-loglevel','warning','-stats_period','10','-stats','-n',
    '-framerate','30','-i',(Join-Path $take 'frame_%05d.png'),
    '-framerate','30','-i',(Join-Path $plates 'plate_%05d.png'),
    '-i',$master,'-i',(Join-Path $PSScriptRoot 'trailer.zh.srt'),
    '-filter_complex',$graph,'-map','[v]','-map','2:a:0','-map','3:s:0',
    '-c:s','mov_text','-metadata:s:s:0','language=zho','-metadata:s:s:0','handler_name=简体中文','-disposition:s:0','0',
    '-c:v','libx264','-preset','slow','-crf','16','-threads',"$Threads",
    '-profile:v','high','-refs:v','4','-level:v','4.1','-maxrate','25M','-bufsize','48M','-g','60','-pix_fmt','yuv420p',
    '-color_range','tv','-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709',
    '-c:a','aac','-b:a','256k','-ar','48000','-movflags','+faststart',
    '-metadata','title=宁六路 219 号 · 给明天的风','-metadata','artist=wangsh788-creator',
    '-metadata','comment=《云隙初见》 · © OpenStreetMap contributors (ODbL) https://www.openstreetmap.org/copyright · https://github.com/wangsh788-creator/NUIST-OpenWorld',
    $Output
)
& $ff @settings
if ($LASTEXITCODE) { throw 'Movie encoding failed.' }
Invoke-NingliuMediaCheck 'check_delivery.py' @($take,$Output,'--music',$Score,'--strict','--require-captions','--ffmpeg',$ff)
Get-FileHash -Algorithm SHA256 -LiteralPath $Output | Format-List Hash,Path
