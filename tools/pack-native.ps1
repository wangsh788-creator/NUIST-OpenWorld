#requires -Version 7.0
# Back up the verified Windows game only. Player files are deliberately out of scope.
[CmdletBinding()]
param(
  [switch]$CheckOnly,
  [switch]$UseStagedHashes,
  [string]$Directory='artifacts/Windows',
  [ValidatePattern('^[A-Za-z0-9_-]{1,40}$')][string]$Tag
)
Set-StrictMode -Version Latest
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$location=if([IO.Path]::IsPathRooted($Directory)){$Directory}else{Join-Path $root $Directory}
$folder=(Resolve-Path -LiteralPath $location).Path
if(!$folder.StartsWith((Join-Path $root 'artifacts\'),[StringComparison]::OrdinalIgnoreCase) -or
   (Split-Path -Leaf $folder) -ne 'Windows'){throw 'Supply a Windows build directory under artifacts.'}
if(!$UseStagedHashes -and $folder -ne (Join-Path $root 'artifacts\Windows')){throw 'A candidate requires -UseStagedHashes.'}
$parent=$folder
while($parent -ne $root){
  if((Get-Item -LiteralPath $parent -Force).Attributes -band [IO.FileAttributes]::ReparsePoint){throw "Unexpected link $parent"}
  $parent=Split-Path -Parent $parent
}
$name='宁六路219号'
$suffix=if($Tag){"-$Tag"}else{''}
$target=Join-Path $root "artifacts\$name-Win64$suffix.zip"
$hashfile=$target+'.sha256'
$encoding=[Text.UTF8Encoding]::new($false)
$files=[ordered]@{}
$total=[long]0
if($UseStagedHashes -and !$Tag){throw 'A staged build needs its own -Tag. Keep the previous archive available.'}
$manifest=if($UseStagedHashes){'.work\Windows.stage.sha256'}else{'docs\Win64.sha256'}
foreach($line in [IO.File]::ReadAllLines((Join-Path $root $manifest),$encoding)){
  if($line -cnotmatch '^([a-f0-9]{64})  artifacts/Windows/(.+)$'){continue}
  $expected=$Matches[1]
  $key=$Matches[2]
  if($key -notmatch '^(Engine/|Ningliu/(Binaries/Win64|Content/(Campus|Paks))/|Ningliu\.exe$|(?:README|Assets|NOTICES|THREE-LICENSE|Manifest_(?:NonUFS|UFS)Files_Win64)\.txt$)' -or
      $key -match '(^|/)(\.{1,2}|Saved|TemporarySaves|SaveGames|Photos|Logs|Crashes|ConfigBackup|\.git)(/|$)|[\\:*?"<>|]|//|(\.log|\.tmp|\.sav)$'){
    throw "Unexpected distribution path $key"
  }
  $file=$folder
  foreach($part in $key.Split('/')){
    $file=Join-Path $file $part
    if(([IO.File]::GetAttributes($file) -band [IO.FileAttributes]::ReparsePoint) -ne 0){throw "Unexpected link $file"}
  }
  if($files.Contains($key)){throw "Repeated entry $key"}
  if((Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -ne $expected){throw "Changed input $key"}
  $length=(Get-Item -LiteralPath $file).Length
  $total+=$length
  $files.Add($key,@{Source=$file;Hash=$expected;Length=$length})
}
foreach($key in 'Ningliu.exe','Ningliu/Binaries/Win64/Ningliu.exe','Ningliu/Content/Campus/assets/routes.dat','Ningliu/Content/Paks/Ningliu-Windows.ucas','README.txt','Assets.txt','NOTICES.txt'){
  if(!$files.Contains($key)){throw "Required file missing $key"}
}
if($files.Count -ne 175){throw "Recheck distribution scope before packing. Count $($files.Count)"}
if(!$CheckOnly){
  if([IO.File]::Exists($target) -or [IO.File]::Exists($hashfile)){throw 'This backup already exists. Use -CheckOnly to verify or -Tag to make a new one.'}
  $stream=[IO.File]::Open($target,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
  try{
    $z=[IO.Compression.ZipArchive]::new($stream,[IO.Compression.ZipArchiveMode]::Create,$true,$encoding)
    try{
      foreach($key in $files.Keys){
        [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($z,$files[$key].Source,"$name/$key",[IO.Compression.CompressionLevel]::Optimal)
      }
    }finally{$z.Dispose()}
  }finally{$stream.Dispose()}
}
$zip=[IO.Compression.ZipFile]::OpenRead($target)
$seen=[Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
try{
  if($zip.Entries.Count -ne $files.Count){throw 'Unexpected archive entry count'}
  foreach($entry in $zip.Entries){
    if(!$entry.FullName.StartsWith("$name/",[StringComparison]::Ordinal)){throw "Invalid parent $($entry.FullName)"}
    $key=$entry.FullName.Substring($name.Length+1)
    if(!$files.Contains($key) -or !$seen.Add($key) -or $entry.Length -ne $files[$key].Length){throw "Unexpected entry $key"}
    $s=$entry.Open()
    try{
      $actual=(Get-FileHash -InputStream $s -Algorithm SHA256).Hash
      if($actual -ne $files[$key].Hash){throw "Corrupt file $key"}
    }finally{$s.Dispose()}
  }
}finally{$zip.Dispose()}
$hash=(Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash.ToLowerInvariant()
$record=$hash+'  '+[IO.Path]::GetFileName($target)
if($CheckOnly){
  if([IO.File]::ReadAllText($hashfile,$encoding).Trim() -cne $record){throw 'Archive checksum changed'}
}else{[IO.File]::WriteAllText($hashfile,$record+[Environment]::NewLine,$encoding)}
Write-Output "Verified $($seen.Count) files. $total bytes uncompressed. $((Get-Item -LiteralPath $target).Length) bytes in ZIP."
Write-Output $record
