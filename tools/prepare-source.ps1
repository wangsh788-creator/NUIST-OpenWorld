#requires -Version 5.1
# Prepare a source checkout without starting UE or loading a player profile.
[CmdletBinding()]
param(
    [switch]$CheckOnly,
    [switch]$MapSources
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$play = Join-Path $root 'Play'
$campus = Join-Path $root 'Unreal\Content\Campus'
$runtime = Join-Path $root 'Unreal\Content\Runtime'

# The packager stages the entire Campus directory. Keep an explicit list so a
# local photo, an editor backup or a test recording cannot slip into a build.
$sounds = @(
    'arrive','bell','bike','bounce','bus','campus','car','close','door','grass',
    'guard','horn','latch','message','music','next','pass','rain','return','shutter',
    'scuff','timber','panel','masonry',
    'splash','stamp','start','step','step_alt','swing','swish','touch','train','xie'
)
$files = @(
    foreach ($name in 'terrain','transit','boards','bike','car','bus','male','female','metro') { "assets\$name.bin" }
    'assets\routes.dat','assets\campus.json','assets\transit.json'
    foreach ($name in 'day','sunset','cloudy','asphalt','tarmac','paving','slabs','cement','grass','meadow','dorm','city','college','office','streetscape','viewfinder','zhongyuan','changwang','wenyuan','qinyuan','bark','landmark') { "art\$name.jpg" }
    foreach ($name in 'plane','branch','signboard','metrohall','interior','academy','court_led','library_print','mingde_link','commons','study_print','oufang','changwang_rooms','map') { "art\$name.png" }
    foreach ($index in 0..48) { 'art\LocalPhotos\{0:D2}.jpg' -f $index }
    foreach ($name in $sounds) { "sound\$name.wav" }
)
$packages = @(
    foreach ($name in 'foliage','glass','ripple','sky','soft','solid','water') { "M_$name.uasset" }
    foreach ($name in $sounds) { "Audio\$name.uasset" }
)

function Assert-NingliuFile([string]$Path) {
    if (!(Test-Path -LiteralPath $Path -PathType Leaf)) { throw "Missing source file: $Path" }
    $item = Get-Item -LiteralPath $Path -Force
    if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw "Unexpected link: $Path" }
    if ($item.Length -lt 32) { throw "Truncated source file: $Path" }
    # Catch missing binary blobs and Git LFS pointer files before copying.
    $magic = @{
        '.bin' = '4E-32-31-39'; '.dat' = '4E-4C-31-33'; '.jpg' = 'FF-D8-FF'
        '.png' = '89-50-4E-47'; '.wav' = '52-49-46-46'; '.uasset' = 'C1-83-2A-9E'
        '.json' = '7B'; '.osm' = '3C'; '.gz' = '1F-8B-08'
    }
    $stream = [IO.File]::OpenRead($Path)
    try {
        $header = New-Object byte[] 4
        [void]$stream.Read($header,0,4)
        if (![BitConverter]::ToString($header).StartsWith($magic[$item.Extension])) {
            throw "Invalid file header: $Path"
        }
    } finally { $stream.Dispose() }
}

function Assert-NingliuDirectory([string]$Path) {
    if (Test-Path -LiteralPath $Path) {
        $entry = Get-Item -LiteralPath $Path -Force
        if (!$entry.PSIsContainer -or ($entry.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
            throw "Expected a regular directory: $Path"
        }
    }
}

foreach ($dir in 'Play','Play\art','Play\art\LocalPhotos','Play\assets','Play\sound',
                 'Unreal','Unreal\Content','Unreal\Content\Runtime','Unreal\Content\Runtime\Audio') {
    Assert-NingliuDirectory (Join-Path $root $dir)
}
foreach ($file in $packages) { Assert-NingliuFile (Join-Path $runtime $file) }
$folders = @('','art','art\LocalPhotos','assets','sound')
foreach ($folder in $folders) {
    $dir = [IO.Path]::Combine($campus,$folder)
    Assert-NingliuDirectory $dir
    if (!(Test-Path -LiteralPath $dir)) { continue }
    foreach ($entry in Get-ChildItem -LiteralPath $dir -Force) {
        $key = [IO.Path]::Combine($folder,$entry.Name)
        if ($entry.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw "Unexpected link in Campus: $key" }
        if ($entry.PSIsContainer -and $key -in $folders) { continue }
        if (!$entry.PSIsContainer -and $key -in $files) { continue }
        throw "Unexpected item in Campus: $key. Move it outside Campus before packaging."
    }
}

# The source distribution stores the full terrain with lossless compression.
# Always check the committed archive, even if the raw runtime file is cached.
function Expand-NingliuTerrain {
    $dir = Join-Path $play 'assets'
    Assert-NingliuDirectory $dir
    $raw = Join-Path $dir 'terrain.bin'
    $packed = $raw + '.gz'
    $details = Join-Path $dir 'terrain.source.json'
    Assert-NingliuFile $packed
    Assert-NingliuFile $details
    $record = [IO.File]::ReadAllText($details) | ConvertFrom-Json
    if ($record.sha256 -notmatch '^[a-f0-9]{64}$' -or [long]$record.size -lt 32 -or
        [long]$record.size -gt 1GB -or (Get-FileHash -LiteralPath $packed).Hash -ne $record.packedSHA256) {
        throw 'Invalid terrain source. Check terrain.bin.gz and terrain.source.json.'
    }
    if (Test-Path -LiteralPath $raw) {
        Assert-NingliuFile $raw
        if ((Get-FileHash -LiteralPath $raw).Hash -eq $record.sha256) { return }
    }
    if ($CheckOnly) { throw 'Run prepare-source.ps1 to expand the new terrain first.' }
    $temp = Join-Path $dir ([IO.Path]::GetRandomFileName())
    $source = [IO.File]::OpenRead($packed)
    try {
        $stream = [IO.Compression.GZipStream]::new($source,[IO.Compression.CompressionMode]::Decompress)
        try {
            $out = [IO.File]::Open($temp,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write)
            try {
                $buffer = New-Object byte[] 1048576
                while (($length = $stream.Read($buffer,0,$buffer.Length)) -gt 0) {
                    if ($out.Position + $length -gt [long]$record.size) { throw 'Oversized terrain.' }
                    $out.Write($buffer,0,$length)
                }
                if ($out.Position -ne [long]$record.size) { throw 'Truncated terrain.' }
            } finally { $out.Dispose() }
        } finally { $stream.Dispose() }
        if ((Get-FileHash -LiteralPath $temp).Hash -ne $record.sha256) { throw 'Terrain SHA-256 mismatch.' }
        if ([IO.File]::Exists($raw)) { [IO.File]::Copy($temp,$raw,$true) }
        else { [IO.File]::Move($temp,$raw) }
    } finally {
        $source.Dispose()
        if ([IO.File]::Exists($temp)) { Remove-Item -LiteralPath $temp }
    }
    Assert-NingliuFile $raw
    Write-Output "Terrain OK: $($record.size) bytes, SHA-256 $($record.sha256)"
}
Expand-NingliuTerrain

$pairs = @(
    foreach ($file in $files) {
        [pscustomobject]@{ Source = Join-Path $play $file; Target = Join-Path $campus $file; Map = $false }
    }
    if ($MapSources) {
        foreach ($dir in 'data','data\osm','.work','.work\refs') { Assert-NingliuDirectory (Join-Path $root $dir) }
        foreach ($name in 'campus.osm','outline.osm','metro.osm') {
            [pscustomobject]@{ Source = Join-Path $root "data\osm\$name"; Target = Join-Path $root ".work\refs\$name"; Map = $true }
        }
    }
)

# Finish the full preflight before writing. Never replace a developer's own
# OSM extract. Re-running with identical bytes leaves timestamps untouched.
$pending = @(
    foreach ($pair in $pairs) {
        Assert-NingliuFile $pair.Source
        $hash = (Get-FileHash -LiteralPath $pair.Source -Algorithm SHA256).Hash
        if (Test-Path -LiteralPath $pair.Target) {
            $item = Get-Item -LiteralPath $pair.Target -Force
            if ($item.PSIsContainer -or ($item.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
                throw "Expected a regular file: $($pair.Target)"
            }
            if ((Get-FileHash -LiteralPath $pair.Target -Algorithm SHA256).Hash -eq $hash) { continue }
            if ($pair.Map) { throw "Keeping a different local OSM extract: $($pair.Target). Back it up and move it first." }
        }
        if ($CheckOnly) { throw "Missing or different staged file: $($pair.Target). Run prepare-source.ps1 without -CheckOnly." }
        [pscustomobject]@{ Source = $pair.Source; Target = $pair.Target; Hash = $hash }
    }
)
foreach ($pair in $pending) {
    [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($pair.Target))
    [IO.File]::Copy($pair.Source,$pair.Target,$true)
    if ((Get-FileHash -LiteralPath $pair.Target -Algorithm SHA256).Hash -ne $pair.Hash) {
        throw "SHA-256 mismatch after copy: $($pair.Target)"
    }
}
Write-Output "Campus OK: $($files.Count) files (49 aerials, $($sounds.Count) WAV). Runtime OK: $($packages.Count) packages."
if ($MapSources) { Write-Output 'OSM OK: 3 extracts in .work\refs.' }
Write-Output "SHA-256 matched $($pairs.Count) staged files. Copied $($pending.Count)."
