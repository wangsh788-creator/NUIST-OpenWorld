[CmdletBinding()]
param([ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Take='campus1',[switch]$Impact)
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
$soundFilter='anull'
$count=4500;$minimum=3630;$chapters=20;$duration=150;$expected='00:02:30.00'
$audio='.work/reel.wav';$metadata='.work/reel.ffmeta';$dst='Review/Ningliu219.mp4'
if($Impact){
    $dir=".work/breakfilm-$Take";$audio="$dir/mix.wav";$metadata="$dir/impacts.ffmeta";$dst='Review/Impacts.mp4'
    # Keep relative levels and the sample positions from the offline mixer.
    $soundFilter='volume=11.5dB,afade=t=in:d=0.12,afade=t=out:st=15.48:d=0.52'
    $count=480;$minimum=402;$chapters=5;$duration=16;$expected='00:00:16.00'
    $check=Get-Content -LiteralPath ".work/ue-logs/breakfilm-$Take.log" -Raw
    if($check -match ': Error:|Fatal error' -or $check -notmatch 'N219 BREAK FILM COMPLETE 480' -or
        ([regex]::Matches($check,'N219 BREAK FILM hit')).Count -lt 4 -or $check -notmatch 'kind=3 glass=1'){throw 'Check the in-game impact sequence.'}
    $meta=";FFMETADATA1`ntitle=宁六路 219 号 · 撞击与修复`n"
    $points=0,78,144,276,365,480
    $titles='倒树','墙体坍塌','围栏与连续碰撞','玻璃碎裂','校园报修'
    for($i=0;$i -lt $titles.Count;$i++){
        $meta+="[CHAPTER]`nTIMEBASE=1/30`nSTART=$($points[$i])`nEND=$($points[$i+1])`ntitle=$($titles[$i])`n"
    }
    [IO.File]::WriteAllText((Join-Path $PWD.Path $metadata),$meta,[Text.UTF8Encoding]::new($false))
}
$frames=@(Get-ChildItem -LiteralPath $dir -Filter 'frame_*.png' -File | Sort-Object Name)
if($frames.Count -ne $count){throw "Need exactly $count frames. Found $($frames.Count)."}
for($i=0;$i -lt $frames.Count;$i++){
    if($frames[$i].Name -ne ('frame_{0:D5}.png' -f $i) -or $frames[$i].Length -lt 32000){
        throw "Check frame $i"
    }
}
if (!$Impact) {
    $takeLog = Join-Path $PWD.Path ".work/ue-logs/native-$Take.log"
    $mixArgs = @()
    if (Test-Path -LiteralPath $takeLog -PathType Leaf) {
        $contact = & (Join-Path $PSScriptRoot 'film-contact.ps1') -LogText ([IO.File]::ReadAllText($takeLog))
        $mixArgs = @("--tree-contact=$contact")
        Write-Output "Tree impact at frame $contact"
    } else {
        Write-Warning 'No matching take log. Using the original tree impact at frame 2241.'
    }
    node .\tools\film-audio.cjs @mixArgs
    if ($LASTEXITCODE -ne 0) { throw 'Audio master failed.' }
}
$file=".work/reel-$Take.mp4"
$log=".work/encode-$Take.txt"
$probe=".work/verify-$Take.txt"
$md5=".work/reel-$Take.md5"
Write-Output "Encoding $Take, $count frames"
& $ff -hide_banner -nostdin -y -v error -xerror -framerate 30 -start_number 0 -i "$dir/frame_%05d.png" -i $audio -f ffmetadata -i $metadata -map 0:v:0 -map 1:a:0 -map_metadata 2 -map_chapters 2 -c:v libx264 -threads 7 -preset medium -crf 16 -g 90 -force_key_frames 'chapters' -vf 'scale=in_range=full:out_range=tv:out_color_matrix=bt709,format=yuv420p,setparams=range=limited:color_primaries=bt709:color_trc=bt709:colorspace=bt709' -colorspace bt709 -color_primaries bt709 -color_trc bt709 -af $soundFilter -c:a aac -b:a 192k -ar 48000 -movflags +faststart -t $duration $file 2> $log
if($LASTEXITCODE -ne 0){throw "Encoding failed, see $log"}
$ErrorActionPreference='Continue'
& $ff -hide_banner -nostdin -xerror -y -i $file -map 0:v:0 -f framemd5 $md5 -map 0:a:0 -af volumedetect -f null - 2>&1 | ForEach-Object { "$_" } | Set-Content -Path $probe -Encoding UTF8
$rc=$LASTEXITCODE
$ErrorActionPreference='Stop'
if($rc -ne 0){throw "Decode failed, see $probe"}
$report=[IO.File]::ReadAllText((Resolve-Path -LiteralPath $probe))
$hashes=@(Get-Content -LiteralPath $md5 | Where-Object {$_ -match '^0,'} | ForEach-Object {($_ -split ',')[-1].Trim()})
$distinct=@($hashes | Sort-Object -Unique).Count
if($hashes.Count -ne $count -or $distinct -lt $minimum){throw "Check the $distinct distinct frames among $($hashes.Count)."}
$inputBlock=($report -split 'Stream mapping:',2)[0]
if(([regex]::Matches($inputBlock,'Chapter #0:')).Count -ne $chapters -or !$report.Contains("Duration: $expected") -or $report -notmatch '1920x1080' -or $report -notmatch '30 fps' -or $report -notmatch '48000 Hz, stereo' -or $report -notmatch 'mean_volume: -[0-9]' -or $report -notmatch "n_samples: $($duration*96000)"){throw "Check $probe for metadata and signal errors."}
Copy-Item -LiteralPath $file -Destination $dst -Force
if((Get-FileHash -LiteralPath $file).Hash -ne (Get-FileHash -LiteralPath $dst).Hash){throw 'Copy mismatch.'}
Write-Output "Decoded $($hashes.Count) frames, $distinct distinct, $chapters chapters"
Get-Content -LiteralPath $probe | Select-String 'Duration:|Stream #0:[01].*Video:|Stream #0:[01].*Audio:|_volume:'
Get-Item -LiteralPath $dst | Select-Object FullName,Length
