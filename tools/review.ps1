[CmdletBinding()]
param(
 [ValidateSet('Smoke','Full','Access','Posts','Academy','Library','Handbook','Traversal','Commons','Story','Soccer','Weather','Skies','Contacts','Postures','Carry','Circulator','Feng','Mingde','Lessons','Response','Oval','Roam','Architecture','Passages','Activities','Impacts','Breaks','Wayfinding','Journal','Frames','Driving','Film')][string]$Suite='Smoke',
 [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Take=('qa-'+(Get-Date -Format 'yyyyMMdd-HHmmss-fff')),
 [string]$Directory='artifacts/Windows',
 [switch]$Inspect
)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $root
$folder=(Resolve-Path -LiteralPath $Directory).Path
if(!$folder.StartsWith((Join-Path $root 'artifacts\'),[StringComparison]::OrdinalIgnoreCase)){
 throw 'Use a packaged build under artifacts.'
}
$exe=Join-Path $folder 'Ningliu.exe'
if(!(Test-Path -LiteralPath $exe -PathType Leaf)){throw "No Windows bootstrap at $exe"}
$log=Join-Path $root ".work/ue-logs/native-$Take.log"
$shots='title,student,cabin,doors,platform,exit,gate,garage-clean,swimview,photo,shutter,memories'
$out=Join-Path $root "Review/Native-$Take"
$x=1280;$y=720;$limit=240000
$extra='-NingVerify -NingHold=24'
if($Suite -eq 'Driving'){
 $x=1600;$y=900
 $shots='crossinglaunch-clean,crossingpeak-clean,crossingdown-clean,crossingup-clean,crossingbrush-clean,crossingrider-clean,car,driver,bike,tunnel,shutter,memories'
}
if($Suite -eq 'Frames'){
 $x=1920;$y=1080
 $views=(1..12 | ForEach-Object {"frame11$_-clean"}) -join ','
 $newViews=(1..12 | ForEach-Object {"frame12$_-clean"}) -join ','
 $central=(1..12 | ForEach-Object {"frame13$_-clean"}) -join ','
 $interiors='study0room-clean,study1room-clean,study2room-clean,study3room-clean,study4room-clean,study5room-clean,lib05aislefp-clean,oufanghall-clean,studyguide,oufang201-clean,oufang205-clean,oufang305-clean,oufang705-clean,oufangprism-clean,oufangpendulum-clean,oufangwalk-clean,oufangmap,oufanghall,oufang305map,lesson60,lesson61right,lesson62right,lesson62summaryperfect'
 $lab='changwanghall-clean,changwanghalltower-clean,changwanghalldoor-clean,changwang202rack-clean,changwang201-clean,changwang202-clean,changwang203-clean,changwang204-clean,changwang206-clean,changwang202seat,changwang202avgdim-clean,changwangmap,lesson70,lesson71,lesson71right,lesson72,lesson72right,lesson72rightshift,lesson72summaryperfect'
 $walk=(1..24 | ForEach-Object {"walk12$_-clean"}) -join ','
 $shots="frame11roam,frame11menu,$views,frame12menu,$newViews,frame13menu,$central,$interiors,$lab,$walk,walk1221map,walk1221quiet-clean,walk1219door,frame117quiet-clean,frame138,frame138quiet-clean,frame136quiet-clean,frame113map,frame114map,frame116map,frame118map,frame1112map,frame121map,frame125map,frame127map,frame129map,frame117,shutter,memories"
}
if($Suite -eq 'Full'){
 $x=1600;$y=900
 $shots='title,student,profile,intro,cabin,front,s8,doors,platform,stairs,lobby,exit,metromark-clean,metronight-clean,xie,gate,garage-clean,bloom-clean,shangwide-clean,librarywide-clean,oldgate-clean,north-clean,sunset-clean,qixwide-clean,bus,car,bike,rack,bikes,shared,scan,empty,unlock,low,lost,rental,pushside,towmap,maproute,roammap,swim,swimside-clean,swimfront-clean,swimidle,photo,shutter,memories,album,story,help,phone,pause,roam,rain,dusk,night,weather,continue,confirm,driver,swimview,flowers,admin,tunnel,lake,west,library,swimcycle00,swimcycle02,swimcycle04,swimcycle06,swimcycle08,swimcycle10,swimcycle12,swimcycle14,swimview-clean,swimcycle01,swimcycle03,swimcycle05,swimcycle07,swimcycle09,swimcycle11,swimcycle13,swimcycle15'
}
if($Suite -eq 'Access'){
 $x=1600;$y=900
 $shots='turnwide,turnauto,turntap,turnopen,turnleave,turnentry,turnwrong,turneast,fence,fencedusk,guard,guardold,archbike,guardnine,guardback,checkpoint,checkbike,noleave,permit,handoff,pushpass,rush,rushdone,challengemenu,card,topup,map,roammap,shutter,memories,stopline,lanes,laneview,lanenight,findparking,parkedbike,parkedshared'
}
if($Suite -eq 'Posts'){
 $x=1440;$y=900
 $shots='inspect0,inspect1,inspect2,inspect3,inspect4,inspect5,inspect6,inspect7,inspect8,inspect9,inspect10,inspect11,inspect12,inspect13,inspect14,inspect15,inspect16,inspect17,outpost0,outpost1,outpost2,outpost3,outpost4,outpost5,outpost6,outpost7,outpost8,outpost9,outpost10,outpost11,outpost12,outpost13,outpost14,outpost15,outpost16,outpost17,bay0,bay1,bay2,bay3,bay4,bay5,bay6,bay7,bay8,bay9,bay10,bay11,bay12,bay13,bay14,bay15,bay16,bay17,shutter,memories'
}
if($Suite -eq 'Oval'){
 $x=1600;$y=900
 $shots='trackview,trackair,trackgoal,trackstand,trackbleachers,trackdusk,trackentry,trackmap,trackstart,tracklap,trackfinish,trackresult,trackview-clean,trackdusk-clean,trackgoal-clean,trackstand-clean,trackentry-clean,shutter,memories'
}
if($Suite -eq 'Response'){
 $x=1600;$y=900
 $shots='holdwarn,stopped,stoppedapproach,pursuit,pursuitescape,stoppedarrive,policearrive,strikearrive,teacherdesk,policedesk,conduct,shutter,memories'
}
if($Suite -eq 'Lessons'){
 $x=1600;$y=900
 $shots='lesson00,lesson01hover,lesson12review,lesson20right,lesson31wrong,lesson31resume,lesson40roam,lesson41summary,lesson51retry,lesson52summaryperfect,lesson52summaryzero,lesson52summarynotice,lesson00closed,shutter,memories'
}
if($Suite -eq 'Mingde'){
 $x=1600;$y=900
 $shots='md05door,md05northdoor,md05northdoorfarfp,md05northdoorfp,md05startfp,md05start,md05fp,md05link,md05linkfp,md05northfp,md05hallfp,md05courtfp,md05arcfp,md05backfp,md05back,md05linknight,md05room,md05roomseat,md05roomseatfp,md05plan,md05plantop,md05linkfp-clean,md05arcfp-clean,shutter,memories'
}
if($Suite -eq 'Feng'){
 $x=1600;$y=900
 $shots='fengwide-clean,fengair-clean,fengwall-clean,fengstairs-clean,fengupper-clean,fengidle,fengfirstgirl1,fengsouth2,feng3,fenglastsouth4,feng5,fenglastnight5,fengmap,trackmap,shutter,memories'
}
if($Suite -eq 'Circulator'){
 $x=1600;$y=900
 $shots='line06stop,line06queue,line06door,line06map,line06fit,line06inside,line06outside,line06select,line06outnight-clean,line06fpnight-clean,line06stop1-clean,line06stop2-clean,line06stop3-clean,line06stop4-clean,line06stop5-clean,shutter,memories'
}
if($Suite -eq 'Carry'){
 $x=1600;$y=900
 $shots='bag06,bag06assign,bag06slots,bag06use,bag06wear1-clean,bag06wear2girl-clean,bag06wear3-clean,bag06wear4girl-clean,bag06wear5-clean,bag06wear6girl-clean,bag06wear7-clean,bag06wear8girl-clean,bag06wear4back-clean,bag06wear1back-clean,bag06wear8back-clean,bag06wear1fp-clean,bag06wear2fpgirl-clean,bag06wear3fp-clean,bag06wear4fpgirl-clean,bag06wear5fp-clean,bag06wear6fpgirl-clean,bag06wear7fp-clean,bag06wear8fpgirl-clean,shutter,memories'
}
if($Suite -eq 'Postures'){
 $x=1600;$y=900
 $shots='pose06menu1,pose06menu2,pose06menu6,pose06phone,pose061,pose061girl-clean,pose062,pose062girl-clean,pose063-clean,pose064girl-clean,pose065-clean,pose066girl-clean,pose067-clean,pose061walk-clean,pose062walk-clean,pose062fpgirl-clean,pose061fp-clean,pose06school1-clean,pose06school2girl-clean,pose06school2fp-clean,pose06school6pic-clean,pose063pic,pose066picgirl-clean,pose06itempic-clean,pose06group3-clean,pose06group6girl-clean,pose06group6,pose062pic-clean,pose063piczoom-clean,pose06help,pose06helpmore,pose062walkfp-clean,pose06school2walkfp-clean,shutter,memories'
}
if($Suite -eq 'Contacts'){
 $x=1600;$y=900
 $shots='delay07,delay07out,delay07resume,group071,group072girl-zoom-clean,group073night-clean,group074,group074girl-vee-clean,group074girl-crouch-clean,group074court-still-clean,group074track-wave-clean,group074orbit-clean,group073locked,group074locked,group071night-vee-clean,meet07phone,meet070chat,meet071chat,meet072chatrain,meet071lock,meet070active,meet071cancel,meet072map,meet070here,meet071here,meet072here,meet070face,meet071face,meet072face,meet070outsecond,meet071out,meet072out,meet070done,meet071done,meet072donesecond,meet070gift,meet070giftsecond,meet071gift,meet071giftsecond,meet072gift,meet072giftsecond,meet070letter,meet071letter,meet072letter,shutter,memories,group074track-wave-snap'
}
if($Suite -eq 'Skies'){
 $x=1600;$y=900
 $shots='sky03600qixwide-clean,sky05400qixwide-clean,sky09100qixwide-clean,sky10000qixwide-clean,sky10880qixwide-clean,sky11040qixwide-clean,sky11200qixwide-clean,sky12000qixwide-clean,sky12002qixwide-clean,sky08901qixwide-clean,sky08502qixwide-clean,sky11602librarywide-clean,sky07400librarywide-clean,sky10860valleyroof-clean,sky12002valleyavenue-clean,sky12002gymwide-clean,sky11602driver-clean,sky08902car-clean,sky11602car-clean,sky11202breakthin-clean,sky11902breakthinair-clean,sky11902breakthinclear-clean,sky11502breakwallair-clean,sky11902valleyold-clean,sky11902pitchgoal-clean,sky11110gymwide-clean,sky11110valleyair-clean,sky08301valleyair-clean,sky11890valleyair-clean,shutter,memories'
}
if($Suite -eq 'Weather'){
 $x=1600;$y=900
 $shots='observehint,observeovalhint,observeroute,observewind,observetemp,observerain,observeassist,observedone,observenotes,observemap,shutter,memories'
}
if($Suite -eq 'Soccer'){
 $x=1600;$y=900
 $shots='pitchinvite,pitchdashinvite,pitchmaininvite,pitchmaingoal,pitchgoal,pitchmainsouthsave,pitchweave,pitchdashfinish,pitchdashstart,pitchdash,pitchfirstgirlflight,pitchcurve,pitchfree,pitchgirlgoal,pitchmaingirlnightflight,pitchgirlflight-clean,pitchgoal-clean,pitchdash-clean,pitchfree-clean,pitchmaingoal-clean,pitchdashgirlnight,pitchmaincurve,pitchmainsouthgoal,pitchsouthgoal,pitchfirstgirlflight-clean,pitchsave,pitchfreeflight,shutter,memories'
}
if($Suite -eq 'Story'){
 $x=1600;$y=900
 $shots='issuephone,issuemap,issueletter,issuekeysfirst,issuekeysplan,issuekeysoffer,issueframe,issuedishplan,issuedish,issuetable,issuetableplan,issuetablesit,issuelightsdimfirst,issuelightsplan,issuelightsconfirm,issuereport,issuereportrain,issuecopy,issueproof,issueproofrainwrong,issuetitle,issuereunion,issuefinal,issuefinalnear,issuefinalwide,issuecover,issuecoverrain,issueprintfirst-clean,issuearchive,shutter,memories,issuepost'
}
if($Suite -eq 'Commons'){
 $x=1600;$y=900
 $shots='commonsmap,commonsmapwest,room219outside,noodleoutside,room219,room219first-clean,room219sidefirst-clean,room219firstnight-clean,room219plan,noodle,noodlefirst-clean,noodlewindowfirst-clean,noodlemeal,noodlemealsidefirst-clean,noodleside-clean,noodlenight-clean,noodleplan,parlour,parlourfirst-clean,parloursidefirst-clean,shutter,memories'
}
if($Suite -eq 'Traversal'){
 $x=1600;$y=900
 $shots='vaultgate,vaultfirst,vaultfirstgirl,vaultgatefirstreach,vaultgateland,vaultgirl,vaultclimb,vaultclimbgirlreach,vaultclimbgirl,vaultclimbfirst,vaultclimbfirstreach,vaultclimbland,vaultdeskgirl,vaultdeskfirst,vaultdeskfirstreach,vaultdeskland,vaultwater,vaultwatergirlland,vaultwaterfirst,shutter,memories'
}
if($Suite -eq 'Handbook'){
 $x=1600;$y=900
 $shots='manualhome,manual1,manual2,manual3,manual4,manual5,manualphoto,manualclass,manualbus,manualletter,manualdorm,manualtable,manualmeal,manualstudy,manualplan,manualreport,manualproof,manualfinal,manualvault,manualclimb,manualdue,shutter,memories'
}
if($Suite -eq 'Library'){
 $x=1600;$y=900
 $shots='lib05doorfar,lib05door,lib05doorfp,lib05northdoor,lib05northdoorfar,lib05hall,lib05hallfp,lib05counterfp,lib05shelffp,lib05aislefp,lib05deskfptop,lib05northfptop,lib05liftfp,lib05liftmenu,lib05stairfp,lib05seat,lib05seatfp,lib05seatfpgirl,lib05seatnightdim,lib05seattopnight,lib05plan,lib05catalog,lib05reader,lib05seatbook,lib05hallfp-clean,lib05deskfptop-clean,lib05northfptop-clean,shutter,memories'
}
if($Suite -eq 'Academy'){
 $x=1600;$y=900
 $shots='study0room,study3room,study2room,study1room,study4room,study5room,study0,study0hallfp,study0hall,study0lift,study0stairfp,study0stairsturnfp,study0highwindow,study0board,study0seat,study0seatfpslide,study3seat,study0slidesdimnight,studyguide,study0menu,study4menu,study0liftmenu,study3menu,study0doorfar,study0door,study1doorfar,study1door,study1,study2doorfar,study2door,study2,study3doorfar,study3door,study3,study4doorfar,study4door,study4,study5doorfar,study5door,study5,study5seat,study5seatfp,study1roomrear,study2roomrear,study0roomnight,study0roomnightdark,study0roomnightdimslide,study3roomslide,study1seatfp,study0hallfp-clean,study1roomrear-clean,study2roomrear-clean,study3roomslide-clean,study4room-clean,study5room-clean,study0seatfpslide-clean,study0stairsturnfp-clean,study0highwindow-clean,shutter,memories'
}
if($Suite -eq 'Roam'){
 $x=1600;$y=900
 $shots='roam,roammap,freegate,takeoff,fly,nightfly,beyond,leanstraight,leanright,leanleft,leanrightcoast,leanrightside,leanleftfront,leanrightfp,leanleftsharedgirl,leanrightsharedgirl,leanrightsharedgirlfp,leanrightsharedgirlfront,leanright-clean,leanleftsharedgirl-clean,leanrightfront-clean,slipwait,slipready,slipcaught,slipdeny,slipgogirl,throwroute,throwedge,throwcharge,throwgirl,throwair,throwairgirl,throwland,throwout,throwair-clean,shutter,memories'
}
if($Suite -eq 'Architecture'){
 $x=1600;$y=900
 $shots='valley,valleyold,valleycross,valleyair,valleyroof,valleydusk,valleyavenue,valleywalk,valleyhall,centraldrive,centralroof,centralshops,centralmarket,gym,gymwide,gymroof,gymdoors,gyminside,gymcourt,gymbleachers,gym7,gymannex,gymrear,gymnight,gymbleachersnight,valley-clean,valleyroof-clean,valleywalk-clean,gym-clean,gymroof-clean,gymwide-clean,gymbleachers-clean,gyminside-clean,gymannex-clean,centraldrive-clean,centralmarket-clean,shutter,memories'
}
if($Suite -eq 'Passages'){
 $x=1600;$y=900
 $shots='wcstairs,wcstep,wcwalk,wcexit,wcair,wcabove,wcstreets,wceast,wcroad,wccurve,wcunder,wcportal,wcclimb,wcreverse,wccar,wcshuttlechase,wcdrivechase,wcbikechase,wcmap,wcstairs-clean,wcair-clean,wcwalk-clean,wcstep-clean,wccurve-clean,wcportal-clean,wcunder-clean,wcclimb-clean,wcshuttlechase-clean,wcbikechase-clean,shutter,memories'
}
if($Suite -eq 'Activities'){
 $x=1600;$y=900
 $shots='teacherdesk,teachernote,teachernotesigned,policedesk,policenote,conduct,holdwarn,stopped,strike,strikestumble,spar,sparhit,sparguard,sparfirst,sparwin,sparlose,spargirldodge,basket0,basket1,basketgirl2,basket3,basket4,basketnight5,basketnorth5,basketlate0,scoreidle-clean,scorelive-clean,scorenight-clean,scorereset-clean,help,aerial48,basketgirl1-clean,basket2-clean,basket4-clean,sparhit-clean,teacherdesk-clean,policenote-clean,aerial00,aerial27,shutter,memories'
}
if($Suite -eq 'Journal'){
 $x=1600;$y=900
 $shots='journalempty,journalcover,journalstamp,journalnext,journalmap,journalall,journalphoto,journalphone,journalroam,lookpause,lookpausefast,waylongmap,scoreidle-clean,scorelive-clean,scorenight-clean,scorereset-clean,shutter,memories'
}
if($Suite -eq 'Wayfinding'){
 $x=1600;$y=900
 $shots='waymap,waylongmap,waypark,waywalkmap,waypause,waylater,waypair,wayphoto,wayphotofail,study0doorfar,study0door,study0doorfirst,study1doorfar,study1door,study1doorfirst,study2doorfar,study2door,study2doorfirst,study3doorfar,study3door,study3doorfirst,study4doorfar,study4door,study4doorfirst,study5doorfar,study5door,study5doorfirst,findparking,parkedshared,parkedbike,slipwait,throwroute,shared,empty,unlock,scan,shutter,memories'
}
if($Suite -eq 'Breaks'){
 $x=1600;$y=900
 $shots='breaktreeearly-clean,breaktreeair-clean,breaktreeairflip-clean,breaktreebounce-clean,breaktree-clean,breaktree1-clean,breaktree2-clean,breaktree3-clean,breaktreeclear-clean,breaktreedriverearly,breakbustreedriver,breaktreepause,breaktreerepair,breakwallair-clean,breakwallairflip-clean,breakwall-clean,breakwallclose-clean,breakwallclear-clean,breakwallfirstdriver,breakwall1-clean,breakwall2-clean,breakwall3-clean,breakbuswall-clean,breakshopair-clean,breakshopdriver,breakshop1-clean,breakshop2-clean,breakshop3-clean,breakstorywallrepair,breakfenceair-clean,breakfencebounce-clean,breakfence-clean,breakfencerepair,breakthinair-clean,breakthinairflip-clean,breakthin-clean,breakthinclose-clean,breakthin1-clean,breakthinrainair-clean,breakthinnightair-clean,breakthinclear-clean,breakthinsummary,breakthinsummarypin,breakwallrepair,breakwallrepairtow,shutter,memories'
}
if($Suite -eq 'Impacts'){
 $x=1600;$y=900
 $shots='impacttree0,impacttree1,impacttree2,impacttree3,impacttreegirlother2,impacttreegirlslow1,impacttreelate2,impacttreefirst0,impactpoledusk1,impactpole2,impactpolecar1,impactwalktree1,impactwalkblock0,impactwalkwall2,impactcarblock0,impactcarwall1,impactwall0,impactwallgirl2,impactwallbus1,impacttreerain3,impactrail0,impactblockslide0,impactblockcarrainslide0,impactwalkblock1,impactwalkblock2,impactwalkblock3,impactwalkblockother0,impactblockbus1,impactblockcar2,impactblockgirl3,impacttree0-clean,impacttreegirlother2-clean,impactwalktree1-clean,impactwall0-clean,impactcarblock0-clean,impactblockslide0-clean,shutter,memories'
}
if($Suite -eq 'Film'){
 $x=1920;$y=1080;$shots='title';$limit=1200000
 $extra='-NingFilm -NoVSync'
 $out=Join-Path $root ".work/frames-$Take"
}
if(!$Inspect){
if((Test-Path -LiteralPath $out) -or (Test-Path -LiteralPath $log)){throw 'Take name in use. Select a new take name.'}
[void](New-Item -ItemType Directory -Path $out)
[void](New-Item -ItemType Directory -Path (Split-Path -Parent $log) -Force)
$opts="-unattended -RenderOffscreen -NoSplash -NoLoadingScreen -NoCrashDialog -NoAnalytics -NoSendReports -NoSound -ResX=$x -ResY=$y -windowed -ForceRes -NoScreenMessages -NingTest -NingShots=$shots "+'-NingDir="'+$out+'" -abslog="'+$log+'" '+$extra
$proc=Start-Process -FilePath $exe -ArgumentList $opts -WorkingDirectory $folder -PassThru -WindowStyle Hidden
Write-Output "Test $Take, $Suite, pid $($proc.Id)"
if(!$proc.WaitForExit($limit)){throw "Test is still running, inspect $log"}
if($proc.ExitCode -ne 0){throw "Test exit $($proc.ExitCode), inspect $log"}
}
if(!(Test-Path -LiteralPath $log)){throw 'No player log was created.'}
$content=[IO.File]::ReadAllText($log)
# UE probes for optional developer profiler DLLs on startup. Keep all other
# loader diagnostics visible, including any missing game resources.
$diagnostics=$content -replace "(?m)^LogWindows: Failed to load '(aqProf|VtuneApi|VtuneApi32e|WinPixGpuCapturer)\.dll' \(GetLastError=126\)\r?$",""
if($diagnostics -match 'N219 VERIFY BAD|Fatal error|: Error:|Ensure condition failed|Failed to load|N219 missing'){
 throw "Review the errors in $log"
}
$captures=@(Get-ChildItem -LiteralPath $out -File -Filter '*.png')
if($Suite -eq 'Film'){
 foreach($required in @("N219 FILM ramp end","N219 CUE contact 2241 kind=1","N219 CUE spar","swish=1")){
   if(!$content.Contains($required)){throw "Missing gameplay cue $required"}
 }
 if($captures.Count -ne 4500 -or !$content.Contains('N219 FILM COMPLETE 4500 frames at 30 fps')){throw 'Missing film frames.'}
 Write-Output "To encode use tools/film-encode.ps1 -Take $Take"
}else{
 $names=$shots.Split(',')
 foreach($name in $names){
   $file=Get-Item -LiteralPath (Join-Path $out "$name.png")
   if($file.Length -lt 8000){throw "Missing capture $name"}
 }
 if($captures.Count -ne $names.Length -or !$content.Contains("N219 REVIEW COMPLETE $($names.Length) captures")){throw 'Missing captures.'}
 if($content -notmatch 'N219 VERIFY DONE (\d+) checks 0 errors (\d+) simulation frames'){throw 'No verification summary.'}
 if([int]$Matches[1] -lt 3600 -or [int]$Matches[2] -lt 156500){throw 'Some tests have not run.'}
 foreach($hz in 30,60,90,144){
   foreach($boost in 0,1){
     if($content -notmatch "N219 CHASE hz=$hz boost=$boost [^\r\n]* jumps=0 "){throw "Missing smooth chase at $hz Hz, boost $boost"}
   }
 }
 if($Suite -eq 'Driving'){
   foreach($phase in 'launch','peak','down','up','brush','rider'){
     if(!$content.Contains("N219 CROSSING crossing$phase elapsed=")){throw "Missing person contact: $phase"}
   }
 }
 foreach($mark in @('S8 manual view 30-240 fps, V, F5, disk, legacy, skip, photo zoom','rail landing 30 fps','rail landing 60 fps','rail landing 120 fps','issue photo legacy and moved file')){
   if(!$content.Contains("N219 VERIFY $mark")){throw "Missing camera regression test $mark"}
 }
 if($content -notmatch 'N219 VERIFY sports=football\+sprint observations=6 errors=0'){throw 'Soccer, sprint or weather checks failed.'}
 Write-Output $Matches[0]
 if($Suite -eq 'Contacts' -and (!$content.Contains('N219 VERIFY companions reopened separately from quest') -or !$content.Contains('N219 VERIFY roommate walk west east west 144 fps'))){throw 'Missing companion or court traversal tests.'}
 if(!$content.Contains('N219 VERIFY Fengyun courts=8 rims=16')){throw 'Missing outdoor basketball tests.'}
 if(!$content.Contains('N219 VERIFY breaks eight approaches, restore, repair, parked car and F5')){throw 'Missing damage and repair tests.'}
 if(!$content.Contains('N219 VERIFY physical contacts=20')){throw 'Missing contact tests.'}
 if(!$content.Contains('N219 VERIFY pursuit dispatch=15 escape=100 contact save resume')){throw 'Missing police pursuit checks.'}
 if(!$content.Contains('N219 VERIFY activities=2 records=2 isolated=1')){throw 'Missing activity checks.'}
 if(!$content.Contains('N219 VERIFY turn and bank 12 combinations')){throw 'Missing steering checks.'}
 if(!$content.Contains('N219 VERIFY audio=34 storage=isolated')){throw 'Missing sound or storage check.'}
 if(!$content.Contains('N219 VERIFY issue paths=2 commons=55')){throw 'Incomplete story or commons checks.'}
 if($Suite -eq 'Story' -and !$content.Contains('N219 VERIFY printed actual group photograph and reopened newspaper')){throw 'Missing newspaper photograph.'}
 if(!$content.Contains('N219 VERIFY classroom floors=33 rooms=262 seated=6')){throw 'Missing classroom checks.'}
 if(!$content.Contains('N219 VERIFY Ou Fang west steps, 2F, 201 optics, free practice, 1F save')){throw 'Missing west steps and optics checks.'}
 if(!$content.Contains('N219 VERIFY Changwang 2F, 202, plot, cursor, independent grade, save and return')){throw 'Missing data lab, cursor and grade checks.'}
 if(!$content.Contains('N219 PARKING posts=18 bays=36 shared=50 private=2')){throw 'Missing gate parking.'}
 if(!$content.Contains('N219 ACCESS 266 fence spans 18 posts 12 fare lanes')){throw 'Missing station or campus fixtures.'}
 if($content -notmatch 'N219 VERIFY gallery reopened 1 screenshots and 49 aerials'){throw 'Gallery check failed.'}
}
Write-Output "Verified $($captures.Count) images. $out"
