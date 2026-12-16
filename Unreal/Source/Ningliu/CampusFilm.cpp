// A deterministic local gameplay capture for inspecting moving joints, platform
// transitions, route guidance and opening hours without reading the user's input.
// It is reached only by -NingTest -NingFilm. Each cut begins with a review setup,
// then goes through the normal command integrator, HUD, camera and animation code.
#include "NingliuMode.h"
#include "Misc/Paths.h"
#include "HAL/PlatformMisc.h"
#include "UnrealClient.h"

namespace {
struct FFilmSetup { const TCHAR* Scene; double End; bool Clean; };
constexpr FFilmSetup Cuts[]={
    {TEXT("title"),3.,false},          {TEXT("student"),5.5,false},
    {TEXT("intro"),8.5,false},         {TEXT("cabin"),12.,false},
    {TEXT("front"),14.5,true},         {TEXT("doors"),18.5,false},
    {TEXT("platform"),25.5,false},
    {TEXT("metromark"),28.,true},      {TEXT("rack"),30.,true},
    {TEXT("scan"),38.,false},
    {TEXT("gate"),41.,false},          {TEXT("pushside"),44.,false},
    {TEXT("bus"),46.5,false},          {TEXT("garage"),49.5,true},
    {TEXT("bloom"),51.5,true},         {TEXT("oldgate"),54.,true},
    {TEXT("shangwide"),56.5,true},     {TEXT("librarywide"),59.,true},
    {TEXT("swimside"),63.,true},       {TEXT("qixwide"),65.5,true},
    {TEXT("photo"),68.5,false},        {TEXT("sunset"),72.,true}
};
}
void ANingliuMode::FilmTest(){
    if(!bTest||!bFilm)return;
    if(TestIndex>=int(UE_ARRAY_COUNT(Cuts))){
        if(++TestFrame==8){
            UE_LOG(LogTemp,Display,TEXT("N219 FILM COMPLETE %d frames at %d fps"),FilmFrame,FilmRate);
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    const FFilmSetup& cut=Cuts[TestIndex];
    const double dt=1./FilmRate;
    const int settle=TestIndex==0?70:13;
    const int first=TestIndex==0?0:FMath::RoundToInt(Cuts[TestIndex-1].End*FilmRate);
    const int last=FMath::RoundToInt(cut.End*FilmRate);
    if(!TestFrame){
        SetTestShot(FString(cut.Scene));
        bFilmHide=cut.Clean;
        if(Scenario==TEXT("intro")||Scenario==TEXT("doors")){
            double elapsed=Scenario==TEXT("intro")?.7:22.14;
            Train->begin(false);Train->tick(elapsed,true);
            LookStart=Seconds-elapsed;WorldTime=elapsed;
        }
        if(Scenario==TEXT("platform")){
            bAutoExit=true;ViewIdle=1.;
        }
        if(Scenario==TEXT("pushside")){Zoom=.92;ViewIdle=0.;}
        if(Scenario==TEXT("bus")){
            SendTo({-1510.2,307.5},.403,.06);NewCar(1);ToastTime=0.;
        }
        if(Scenario==TEXT("garage")){
            NewCar(0);bFirst=true;ViewPitch=-.032;ToastTime=0.;
        }
        if(Scenario==TEXT("swimside")){Zoom=.96;ViewPitch=-.16;}
        if(Scenario==TEXT("oldgate")){bFirst=true;ViewPitch=.145;}
        if(Scenario==TEXT("photo")){Sim->skytime=1039.;}
        UE_LOG(LogTemp,Display,TEXT("N219 FILM %s frames %d - %d"),cut.Scene,first,last-1);
    }
    ++TestFrame;
    if(TestFrame<=settle){LookStart+=dt;return;}
    const int local=FilmFrame-first;
    const double t=local*dt;
    const double alpha=double(local)/FMath::Max(1,last-first-1);
    const double eased=nl::ease(alpha);
    nl::Commands cmd;
    cmd.view=ViewYaw;
    if(Scenario==TEXT("scan")){
        if(local==19)BikeAction(45);
        if(local==83)BikeAction(47);
        if(local==101)BikeAction(45);
        if(local==160){BikeAction(46);ToastTime=0.;}
        if(local>160){
            cmd.throttle=.89;cmd.steer=local<=224?1.:.11;
        }
    }
    if(Scenario==TEXT("metromark")){ViewYaw=1.25+.26*eased;ViewPitch=.396+.075*eased;}
    if(Scenario==TEXT("rack")){ViewYaw=nl::turn(Sim->player.ang-.19+.32*eased);ViewPitch=-.205;}
    if(Scenario==TEXT("platform")&&local>=105)bFilmHide=true;
    if(Scenario==TEXT("gate")){
        cmd.throttle=.84;cmd.view=-1.331;ViewYaw=-1.31-.12*eased;ViewPitch=-.095+.12*eased;
    }
    if(Scenario==TEXT("pushside")){
        cmd.throttle=1;ViewIdle=0.;
        ViewYaw=nl::turn(Sim->focus().ang+1.34-.38*eased);ViewPitch=-.125;
    }
    if(Scenario==TEXT("bus")){
        cmd.throttle=.93;cmd.steer=t>.92?-.18:0.;ViewIdle=2.;
    }
    if(Scenario==TEXT("garage")){
        cmd.throttle=t<2.15?.83:.12;ViewYaw=-.1654;ViewPitch=-.054;
    }
    if(Scenario==TEXT("bloom")){ViewYaw=-1.14-.42*eased;ViewPitch=.29-.24*eased;}
    if(Scenario==TEXT("oldgate")){ViewYaw=.275+.215*eased;ViewPitch=.16-.044*eased;}
    if(Scenario==TEXT("shangwide")){ViewYaw=.216+.153*eased;ViewPitch=.202+.147*eased;}
    if(Scenario==TEXT("librarywide")){ViewYaw=-.216+.14*eased;ViewPitch=.191+.093*eased;}
    if(Scenario==TEXT("swimside")){
        cmd.throttle=1;cmd.view=1.;cmd.sprint=true;ViewYaw=2.35-.91*eased;
        ViewPitch=-.145-.127*eased;cmd.jump=local==57;
    }
    if(Scenario==TEXT("qixwide")){ViewYaw=-.214+.1*eased;ViewPitch=.15+.27*eased;}
    if(Scenario==TEXT("photo")){
        PhotoFov=64.-5.*nl::ease(alpha*1.45);
        if(local>=52)bFilmHide=true;
    }
    if(Scenario==TEXT("sunset")){
        Sim->skytime=1094.+96.*nl::ease(alpha*1.28);
        ViewYaw=-2.66+.162*eased;ViewPitch=.364+.142*eased;
    }
    AdvanceGameplay(dt,cmd);
    DeltaFrame=dt;
    if(!bFilmProof||local==0||local%15==7||FilmFrame==last-1){
        const FString dest=TestDir/FString::Printf(TEXT("frame_%05d.png"),FilmFrame);
        FScreenshotRequest::RequestScreenshot(dest,false,false);
    }
    if(++FilmFrame>=last){
        const auto f=bRide?Train->car():Sim->focus();
        UE_LOG(LogTemp,Display,TEXT("N219 FILM END %s position %.2f %.2f %.2f, mode %d, drive %d, water %d, walked %.2f, drove %.2f, scan %d"),
            cut.Scene,f.p.x,f.p.z,f.h,int(Page),Sim->driving,int(Sim->inWater),Sim->metres,Sim->driven,ScanId);
        ++TestIndex;TestFrame=0;
    }
}
