# Local build helpers. Redirect heavy caches for this process only.
param(
 [ValidateSet('env','build','materials','cook','package','run','smoke','audio','breakfilm','trailer','editor')][string]$Task='build',
 [string]$EngineDir=$env:NINGLIU_UE_DIR, [string]$Extra="", [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Tag="dev",
 [switch]$SeparateArchive
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $root
function Find-NingliuEngine {
 $version='5.9'
 $locations=@(
  foreach($key in "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$version","HKLM:\SOFTWARE\WOW6432Node\EpicGames\Unreal Engine\$version"){
   Get-ItemPropertyValue -LiteralPath $key -Name InstalledDirectory -ErrorAction SilentlyContinue
  }
  Get-ItemPropertyValue -LiteralPath 'HKCU:\SOFTWARE\Epic Games\Unreal Engine\Builds' -Name $version -ErrorAction SilentlyContinue
  "$env:ProgramFiles\Epic Games\UE_$version"
  foreach($drive in [IO.DriveInfo]::GetDrives()){
   if($drive.DriveType -eq 'Fixed' -and $drive.IsReady){
    foreach($folder in 'Epic Games','Epic',''){
     [IO.Path]::Combine($drive.RootDirectory.FullName,$folder,"UE_$version")
    }
   }
  }
 )
 foreach($candidate in $locations){
  if($candidate -and (Test-Path -LiteralPath "$candidate\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -PathType Leaf)){
   $entry=Get-Item -LiteralPath $candidate
   if($entry.LinkType -eq 'Junction'){
    $target=@($entry.Target)[0]
    if($target -and (Test-Path -LiteralPath "$target\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -PathType Leaf)){ return $target }
   }
   return $candidate
  }
 }
 throw "UE $version not found. Supply -EngineDir or set NINGLIU_UE_DIR to the folder containing Engine."
}
if([string]::IsNullOrWhiteSpace($EngineDir)){ $EngineDir=Find-NingliuEngine }
$ue=Join-Path $EngineDir "Engine"
$proj=Join-Path $root "Unreal\Ningliu.uproject"
$work=Join-Path $root '.work'
$artifacts=Join-Path $root 'artifacts'
if($Task -eq 'package'){
 $current=Join-Path $artifacts 'Windows'
 $saved=Join-Path $current 'Ningliu\Saved'
 $playing=Get-Process -Name Ningliu -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path.StartsWith($current+'\',[StringComparison]::OrdinalIgnoreCase) }
 # Archive away from a running game or a player's local progress.
 if($SeparateArchive -or $playing -or (Test-Path -LiteralPath "$saved\SaveGames") -or (Test-Path -LiteralPath "$saved\Photos")){
  $artifacts=Join-Path $artifacts ('rebuilds\'+$Tag+'-'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
 }
 Write-Output "N219 ARCHIVE $artifacts"
}
$logs=Join-Path $work 'ue-logs'
$editor=Join-Path $ue 'Binaries\Win64\UnrealEditor-Cmd.exe'
[Environment]::SetEnvironmentVariable('UE-LocalDataCachePath',"$work\DDC",'Process')
[Environment]::SetEnvironmentVariable('UE-ZenDataPath',"$work\Zen",'Process')
[Environment]::SetEnvironmentVariable('UE-SharedDataCachePath','None','Process')
$env:TEMP=Join-Path $work 'tmp'
$env:TMP=$env:TEMP
$env:DOTNET_CLI_HOME=Join-Path $work 'dotnet'
if(Test-Path -LiteralPath "$work\SDK\HostWin64\Win64\VS2026"){
 $env:UE_SDKS_ROOT=Join-Path $work 'SDK'
}
$env:DOTNET_NOLOGO='1'
$env:DOTNET_CLI_TELEMETRY_OPTOUT='1'
$env:NUGET_PACKAGES=Join-Path $work 'nuget'
foreach($p in $env:TEMP,$logs,"$work\DDC","$work\Zen",$artifacts,$env:DOTNET_CLI_HOME,$env:NUGET_PACKAGES){if(!(Test-Path -LiteralPath $p)){New-Item -ItemType Directory -Path $p | Out-Null}}
if(!(Test-Path -LiteralPath $editor)){throw "Unreal Editor not present under $ue"}
function Invoke-NingliuEditorTask {
 param([string]$AssetFile, [string]$Arguments, [string]$Label)
 $log=Join-Path $logs "$Label-$Tag.log"
 $stdout=Join-Path $logs "$Label-$Tag-console.log"
 $stderr=Join-Path $logs "$Label-$Tag-stderr.log"
 $argsText='"'+$AssetFile+'" '+$Arguments+' -unattended -NoSplash -NoCrashDialog -NoSound -NoLoadingScreen -NoLiveCoding -NoP4 -NoAnalytics -NoSendReports -stdout -FullStdOutLogOutput -abslog="'+$log+'" '+$Extra
 if($Label -in @('audio','breakfilm','trailer')){$argsText=$argsText.Replace(' -NoSound ',' -DeterministicAudio ')}
 $proc=Start-Process -FilePath $editor -ArgumentList $argsText -WorkingDirectory $root -WindowStyle Hidden -RedirectStandardOutput $stdout -RedirectStandardError $stderr -PassThru
 Write-Output "Launched $Label PID $($proc.Id)  $log"
 $proc.WaitForExit()
 if(Test-Path -LiteralPath $log){ Get-Content -LiteralPath $log -Tail 12 }
 if($proc.ExitCode -ne 0){throw "Editor process failed ($($proc.ExitCode)), see $log"}
}
switch($Task){
 'env'{Write-Output "$editor $proj $logs"}
 'build'{
   & "$ue\Build\BatchFiles\Build.bat" NingliuEditor Win64 Development "-Project=$proj" -WaitMutex -NoHotReloadFromIDE -NoLiveCoding -NoUBA -MaxParallelActions=5 "-Log=$logs\build-$Tag.log"
   if($LASTEXITCODE -ne 0){throw "UBT failed ($LASTEXITCODE)"}
 }
 'materials'{Invoke-NingliuEditorTask $proj ('-run=pythonscript -script="'+$root+'\tools\ue_materials.py" -nullrhi') 'materials'}
 'trailer'{Invoke-NingliuEditorTask $proj ('-game -RenderOffscreen -ResX=1920 -ResY=1080 -windowed -NingTest -NingFilm -NingTrailer -UseFixedTimeStep -FPS=30 -NoVSync -NoScreenMessages -ForceRes -NingDir="'+$work+'\trailer-'+$Tag+'"') 'trailer'}
 'breakfilm'{Invoke-NingliuEditorTask $proj ('-game -RenderOffscreen -ResX=1920 -ResY=1080 -windowed -NingTest -NingFilm -NingBreakFilm -UseFixedTimeStep -FPS=30 -NoVSync -NoScreenMessages -ForceRes -NingDir="'+$work+'\breakfilm-'+$Tag+'"') 'breakfilm'}
 'audio'{Invoke-NingliuEditorTask $proj ('-game -RenderOffscreen -ResX=896 -ResY=504 -windowed -NingTest -NingAudioCheck -UseFixedTimeStep -FPS=30 -NoScreenMessages -ForceRes -NingDir="'+$work+'\audio-'+$Tag+'"') 'audio'}
 'smoke'{Invoke-NingliuEditorTask $proj '-game -RenderOffscreen -ResX=1440 -ResY=900 -windowed -NingTest -NoScreenMessages -ForceRes' 'smoke'}
 'run'{
   $app=Join-Path $ue 'Binaries\Win64\UnrealEditor.exe'
   Start-Process -FilePath $app -WorkingDirectory $root -ArgumentList ('"'+$proj+'" -game -nosplash -windowed -ResX=1600 -ResY=900 -NoScreenMessages '+$Extra)
 }
 'editor'{Start-Process -FilePath (Join-Path $ue 'Binaries\Win64\UnrealEditor.exe') -ArgumentList ('"'+$proj+'" '+$Extra) -WorkingDirectory $root}
 {$_ -in 'cook','package'}{
   & (Join-Path $PSScriptRoot 'prepare-source.ps1') -CheckOnly
   $extraUat=@()
   if ($Task -eq 'package'){$extraUat+=@('-stage','-pak','-iostore','-package','-archive',"-archivedirectory=$artifacts")}
   & "$ue\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$proj" -noP4 -unattended -utf8output -build -cook -targetplatform=Win64 -clientconfig=Development -NoCompileEditor -NoDebugInfo -NoXGE '-UbtArgs=-NoUBA -MaxParallelActions=5' '-AdditionalCookerOptions=-SkipZenStore -DDC=CampusLocal -NoAnalytics -NoSound' @extraUat
   if($LASTEXITCODE -ne 0){throw "BuildCookRun failed ($LASTEXITCODE)"}
   if($Task -eq 'package'){
     $output=Join-Path $artifacts 'Windows'
     Copy-Item -LiteralPath 'docs/Native.txt' -Destination (Join-Path $output 'README.txt')
     foreach($note in @('Assets.txt','THREE-LICENSE.txt')){
       Copy-Item -LiteralPath (Join-Path $root "docs/$note") -Destination (Join-Path $output $note)
     }
   }
 }
}
