#include "NingliuMode.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Camera/CameraActor.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"

// Offscreen QA uses the same player, vehicle and train transitions. It never writes a story slot.
void ANingliuMode::SetTestShot(const FString& Shot){
    Scenario=Shot;Person=FNLStudent{};bHasSave=false;bGuide=true;
    bPausedStory=false;Zoom=1;RailPan=0;RailPitch=.044;Weather=0;WeatherMode=0;
    Start(false);
    if(Shot==TEXT("title")||Shot==TEXT("continue")){bHasSave=Shot==TEXT("continue");bGameStarted=false;Open(ENLPage::Home);return;}
    if(Shot==TEXT("confirm")){bHasSave=true;bGameStarted=false;Open(ENLPage::Profile);Act(8);return;}
    if(Shot==TEXT("student")||Shot==TEXT("profile")){
        if(Shot==TEXT("profile")){Person.Gender=1;Person.Glasses=true;Person.Jacket=3;Person.Bag=4;Person.College=3;}
        bGameStarted=false;
        Open(ENLPage::Profile);return;
    }
    if(Shot==TEXT("intro")||Shot==TEXT("cabin")||Shot==TEXT("front")||Shot==TEXT("s8")){
        double t=Shot==TEXT("intro")?1.3:Shot==TEXT("front")?6.1:8.65;
        Train->tick(t,true);LookStart=Seconds-t;WorldTime=t;
        CameraStyle=Shot==TEXT("front")?2:Shot==TEXT("s8")?1:0;
        return;
    }
    Train->begin(true,Shot==TEXT("xie")?1:0,1);
    Train->tick(.1,true);Train->tick(1.8,true);LookStart=Seconds-25.;WorldTime=25;
    if(Shot==TEXT("doors")||Shot==TEXT("xie"))return;
    Interact();ToastTime=0;
    if(Shot==TEXT("platform"))return;
    if(Shot==TEXT("stairs")||Shot==TEXT("lobby")){
        const auto& Path=City.paths[0];
        int k=FMath::Min(Shot==TEXT("stairs")?3:int(Path.size())-4,int(Path.size())-2);
        k=FMath::Max(0,k);OnRoute=k+1;
        ViewYaw=(Path[k+1].p-Path[k].p).yaw();Sim->place(Path[k].p,ViewYaw,Path[k].h);ViewPitch=-.31;
        return;
    }
    if(Shot.StartsWith(TEXT("swim"))){
        SendTo({-2393,223},1.,-1.31);Sim->inWater=true;Sim->motion=Shot==TEXT("swimidle")?0:2.26;
        ViewYaw=Shot==TEXT("swimfront")?3.94:Shot==TEXT("swimside")?2.1:1.12;
        Sim->cadence=nl::tau*(Shot==TEXT("swimside")?.09:Shot==TEXT("swimfront")?.47:.27);
        ViewPitch=Shot==TEXT("swimside")?-.08:-.33;Zoom=.73;WorldTime=1.32;
        if(Shot==TEXT("swimview")){bFirst=true;ViewYaw=1.;ViewPitch=.09;}
        if(Shot==TEXT("swim")){Zoom=1.;ViewPitch=-.19;}
        if(Shot.StartsWith(TEXT("swimcycle"))){
            int phase=FCString::Atoi(*Shot.Right(2));
            Sim->cadence=nl::tau*phase/16.;WorldTime=11.+phase*.065;
            Zoom=.88;ViewYaw=1.81;ViewPitch=-.29;bHUD=false;
        }
        Person.Gender=Shot==TEXT("swimfront")?1:0;ApplyLook();
    }
    else if(Shot==TEXT("oldgate")||Shot==TEXT("shangxian")||Shot==TEXT("garage")||Shot==TEXT("flowers")){
        int n=Shot==TEXT("oldgate")?10:Shot==TEXT("shangxian")?11:Shot==TEXT("garage")?12:13;
        Teleport(n);bSandbox=true;
        if(Shot==TEXT("flowers"))ViewPitch=.065;
    }
    else if(Shot==TEXT("admin")){SendTo({-1372.91,302.394},-.165806,.06);ViewPitch=.097;bFirst=true;}
    else if(Shot==TEXT("bloom")){SendTo({-1381,297},-1.43966,.06);ViewPitch=.124;bFirst=true;}
    else if(Shot==TEXT("north")||Shot==TEXT("northday")||Shot==TEXT("sunset")){
        SendTo({-1482.,129.},-2.566,.06);bFirst=true;ViewPitch=.455;
        Sim->skytime=Shot==TEXT("north")?1180:Shot==TEXT("sunset")?1100:880;
    }
    else if(Shot==TEXT("metronight")||Shot==TEXT("metromark")){
        SendTo({-1153.,468.},1.38,.055);bFirst=true;ViewPitch=.445;
        if(Shot==TEXT("metronight"))Sim->skytime=1175;
    }
    else if(Shot==TEXT("rack")||Shot==TEXT("bikes")||Shot==TEXT("shared")||Shot==TEXT("scan")||
        Shot==TEXT("empty")||Shot==TEXT("unlock")||Shot==TEXT("rental")||Shot==TEXT("low")||Shot==TEXT("lost")){
        bSandbox=true;
        int id=(Shot==TEXT("low"))?14:(Shot==TEXT("unlock")||Shot==TEXT("rental")||Shot==TEXT("lost"))?12:11;
        const auto p=Sim->cars[id].pose;
        const bool menu=Shot==TEXT("bikes")||Shot==TEXT("shared");
        SendTo(p.p+nl::front(p.ang)*(Shot==TEXT("rack")?4.3:1.42),nl::turn(p.ang+nl::halfTurn),p.h);
        if(Shot==TEXT("rack")){bFirst=true;ViewPitch=-.22;}
        else if(menu){BikeAction(40);if(Shot==TEXT("shared"))BikeAction(42);}
        else{
            BikeResult(Bikes.interact(*Sim,id));
            if(Shot==TEXT("lost")){Bikes.slots[id].borrowed=9.2;Bikes.pending=-1;}
            else if(Shot!=TEXT("scan")){
                BikeResult(Bikes.scan(*Sim,id,false));
                if(Shot==TEXT("rental"))BikeAction(46);
            }
        }
    }
    else if(Shot==TEXT("tow")||Shot==TEXT("push")||Shot==TEXT("pushside")||Shot==TEXT("towmap")){
        bSandbox=true;SendTo({-1360.,386.4},2.88,.08);
        BikeAction(48);
        if(Shot==TEXT("towmap"))BikeAction(51);
        if(Shot.StartsWith(TEXT("push"))){
            auto p=Sim->cars[nl::BikeFleet::own].pose;
            SendTo(p.p-nl::front(p.ang)*1.6,p.ang,p.h);
            BikeResult(Bikes.interact(*Sim,nl::BikeFleet::own));
            Sim->cars[nl::BikeFleet::own].speed=1.72;
            if(Shot==TEXT("pushside")){ViewYaw+=1.18;ViewPitch=-.123;ViewIdle=0;}
            WorldTime=1.24;Zoom=.84;
        }
    }
    else if(Shot==TEXT("maproute")||Shot==TEXT("roammap")){
        bSandbox=Shot==TEXT("roammap");
        Teleport(0);Pin={{-1527.34,253.46},TEXT("气象楼广场"),.079,true};Open(ENLPage::Map);
        MapCenter={-1357,355};MapSize=610;
    }
    else if(Shot==TEXT("librarywide")){SendTo({-2372.,481.5},-.13,.06);bFirst=true;ViewPitch=.24;}
    else if(Shot==TEXT("shangwide")){SendTo({-1934,322},.309,.06);bFirst=true;ViewPitch=.312;}
    else if(Shot==TEXT("qixwide")){SendTo({-1522.,304.},-.161,.06);bFirst=true;ViewPitch=.33;}
    else if(Shot==TEXT("gate"))Teleport(1);
    else if(Shot==TEXT("library"))Teleport(3);
    else if(Shot==TEXT("tunnel"))Teleport(6);
    else if(Shot==TEXT("lake"))Teleport(4);
    else if(Shot==TEXT("west"))Teleport(5);
    else if(Shot==TEXT("exit"))Teleport(0);
    else if(Shot==TEXT("car")||Shot==TEXT("driver")||Shot==TEXT("bus")||Shot==TEXT("bike")){
        Teleport(0);bSandbox=true;
        if(Shot==TEXT("car")||Shot==TEXT("driver")){
            Sim->driving=0;ViewYaw=Sim->focus().ang;Sim->cars[0].speed=9.3;
            if(Shot==TEXT("driver")){bFirst=true;ViewPitch=-.063;}
        }else {
            if(Shot==TEXT("bus"))SendTo({-1510.2,307.5},-.068,.06);
            NewCar(Shot==TEXT("bus")?1:2);
        }
    }else if(Shot==TEXT("story")||Shot==TEXT("photo")||Shot==TEXT("shutter")){
        SendTo({-1525.18,258.84},-.42,.068);QuestStep=2;PassedGate=1;
        if(Shot!=TEXT("story"))Interact();
    }else{
        Teleport(2);ViewYaw=-.137;ViewPitch=.154;
        if(Shot==TEXT("night"))Sim->skytime=1218;
        if(Shot==TEXT("dusk"))Sim->skytime=1088;
        if(Shot==TEXT("rain"))Weather=1.;
        if(Shot==TEXT("map")){Open(ENLPage::Map);MapCenter={-1940,330};MapSize=2460.;}
        if(Shot==TEXT("help"))Open(ENLPage::Help);
        if(Shot==TEXT("pause"))Open(ENLPage::Pause);
        if(Shot==TEXT("phone"))Open(ENLPage::Phone);
        if(Shot==TEXT("album")){Open(ENLPage::Album);SelectPhoto(AlbumFiles.Num()+3);}
        if(Shot==TEXT("memories")){
            Open(ENLPage::Phone);Act(19);
            if(AlbumFiles.IsEmpty()||!PersonalPhoto){
                UE_LOG(LogTemp,Error,TEXT("N219 VERIFY BAD gallery import"));
            }else {
                Act(26);const bool last=AlbumIndex==AlbumTotal()-1&&!PersonalPhoto;
                Act(27);
                if(!last||AlbumIndex!=0||!PersonalPhoto){UE_LOG(LogTemp,Error,TEXT("N219 VERIFY BAD gallery wrap"));}
                else {UE_LOG(LogTemp,Display,TEXT("N219 VERIFY gallery reopened %d screenshots and 13 aerials"),AlbumFiles.Num());}
            }
        }
        if(Shot==TEXT("roam")){Sandbox();Open(ENLPage::Phone);}
    }
    if(Shot.StartsWith(TEXT("spot"))&&Shot.Len()==5)Teleport(FCString::Atoi(*Shot.Right(1)));
    ToastTime=0;
}
void ANingliuMode::AutomatedTest(){
    if(!bTest||!bReady||!GEngine||!GEngine->GameViewport)return;
    if(FScreenshotRequest::IsScreenshotRequested())return;
    if(bFilm){FilmTest();return;}
    if(TestIndex>=TestShots.Num()){
        if(++TestFrame==8){
            UE_LOG(LogTemp,Display,TEXT("N219 REVIEW COMPLETE %d captures"),TestIndex);
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if(!TestFrame){
        FString Which=TestShots[TestIndex].ToLower();
        bool Clean=Which.RemoveFromEnd(TEXT("-clean"));
        SetTestShot(Which);
        if(Clean)bHUD=false;
        DeltaFrame=.0167;
    }
    ++TestFrame;
    if(Scenario==TEXT("shutter")){
        if(TestFrame==12){Capture();return;}
        if(TestFrame<14||bPhotoDelay)return;
        if(PhotoCount!=1||QuestStep!=3||Page!=ENLPage::Play)
            UE_LOG(LogTemp,Error,TEXT("N219 VERIFY BAD shutter photos=%d quest=%d"),PhotoCount,QuestStep);
    }
    int32 Hold=23;
    FParse::Value(FCommandLine::Get(),TEXT("NingHold="),Hold);
    const int32 settle=TestIndex==0?FMath::Max(Hold,68):FMath::Max(Hold,8);
    if(TestFrame>=settle){
        FString ShotName=FPaths::MakeValidFileName(TestShots[TestIndex]);
        FString Path=TestDir/(ShotName+TEXT(".png"));
        auto eye=Scene.Camera->GetActorLocation();
        auto focus=bRide?Train->car():Sim->focus();
        UE_LOG(LogTemp,Display,TEXT("N219 REVIEW %s focus=%.2f %.2f %.2f eye=%.2f %.2f %.2f meanMs=%.2f world=%d clicks=%d"),
           *ShotName,focus.p.x,focus.p.z,focus.h,eye.Y*.01,-eye.X*.01,eye.Z*.01,DeltaFrame*1000,int(Page),Clicks.Num());
        FScreenshotRequest::RequestScreenshot(Path,false,false);
        TestFrame=0;++TestIndex;
    }
}
