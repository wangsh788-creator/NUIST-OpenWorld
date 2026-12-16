[CmdletBinding()]
param([ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Take='campus1')
$ErrorActionPreference='Stop'
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
$ff=Get-Command -Name 'ffmpeg.exe' -CommandType Application -ErrorAction SilentlyContinue |
    Select-Object -First 1 -ExpandProperty Source
if(!$ff){
    $localBin=Join-Path $PWD.Path '.work/py/imageio_ffmpeg/binaries'
    if(Test-Path -LiteralPath $localBin -PathType Container){
        $ff=Get-ChildItem -LiteralPath $localBin -Filter 'ffmpeg*.exe' -File |
            Select-Object -First 1 -ExpandProperty FullName
    }
}
if(!$ff){throw 'Install FFmpeg with libx264 and AAC support and add ffmpeg.exe to PATH.'}
$dir=".work/frames-$Take"
$frames=@(Get-ChildItem -LiteralPath $dir -Filter 'frame_*.png' -File | Sort-Object Name)
if($frames.Count -ne 4500){throw "Need exactly 4500 frames. Found $($frames.Count)."}
for($i=0;$i -lt $frames.Count;$i++){
    if($frames[$i].Name -ne ('frame_{0:D5}.png' -f $i) -or $frames[$i].Length -lt 32000){
        throw "Check frame $i"
    }
}
node .\tools\film-audio.cjs
if($LASTEXITCODE -ne 0){throw 'Audio master failed.'}
$file=".work/reel-$Take.mp4"
$log=".work/encode-$Take.txt"
$probe=".work/verify-$Take.txt"
$md5=".work/reel-$Take.md5"
Write-Output "Encoding $Take, 4500 frames"
& $ff -hide_banner -nostdin -y -v error -xerror -framerate 30 -start_number 0 -i "$dir/frame_%05d.png" -i .work/reel.wav -f ffmetadata -i .work/reel.ffmeta -map 0:v:0 -map 1:a:0 -map_metadata 2 -map_chapters 2 -c:v libx264 -threads 7 -preset medium -crf 16 -g 90 -force_key_frames 'chapters' -vf 'scale=in_range=full:out_range=tv:out_color_matrix=bt709,format=yuv420p,setparams=range=limited:color_primaries=bt709:color_trc=bt709:colorspace=bt709' -colorspace bt709 -color_primaries bt709 -color_trc bt709 -c:a aac -b:a 192k -ar 48000 -movflags +faststart -t 150 $file 2> $log
if($LASTEXITCODE -ne 0){throw "Encoding failed, see $log"}
$ErrorActionPreference='Continue'
& $ff -hide_banner -nostdin -xerror -y -i $file -map 0:v:0 -f framemd5 $md5 -map 0:a:0 -af volumedetect -f null - 2>&1 | ForEach-Object { "$_" } | Set-Content -Path $probe -Encoding UTF8
$rc=$LASTEXITCODE
$ErrorActionPreference='Stop'
if($rc -ne 0){throw "Decode failed, see $probe"}
$report=[IO.File]::ReadAllText((Resolve-Path -LiteralPath $probe))
$hashes=@(Get-Content -LiteralPath $md5 | Where-Object {$_ -match '^0,'} | ForEach-Object {($_ -split ',')[-1].Trim()})
$distinct=@($hashes | Sort-Object -Unique).Count
if($hashes.Count -ne 4500 -or $distinct -lt 3630){throw "Check the $distinct distinct frames among $($hashes.Count)."}
$inputBlock=($report -split 'Stream mapping:',2)[0]
if(([regex]::Matches($inputBlock,'Chapter #0:')).Count -ne 20 -or $report -notmatch 'Duration: 00:02:30.00' -or $report -notmatch '1920x1080' -or $report -notmatch '30 fps' -or $report -notmatch '48000 Hz, stereo' -or $report -notmatch 'mean_volume: -[0-9]' -or $report -notmatch 'n_samples: 14400000'){throw "Check $probe for metadata and signal errors."}
$dst='Review/Ningliu219.mp4'
Copy-Item -LiteralPath $file -Destination $dst -Force
if((Get-FileHash -LiteralPath $file).Hash -ne (Get-FileHash -LiteralPath $dst).Hash){throw 'Copy mismatch.'}
Write-Output "Decoded $($hashes.Count) frames, $distinct distinct, 20 chapters"
Get-Content -LiteralPath $probe | Select-String 'Duration:|Stream #0:[01].*Video:|Stream #0:[01].*Audio:|_volume:'
Get-Item -LiteralPath $dst | Select-Object FullName,Length
