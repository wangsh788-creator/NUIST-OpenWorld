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
        if(k>=9)Sim->metro.board(-1);
        ViewYaw=(Path[k+1].p-Path[k].p).yaw();Sim->place(Path[k].p,ViewYaw,Path[k].h);ViewPitch=-.31;
        return;
    }
    if(Shot==TEXT("card")||Shot==TEXT("topup")){
        if(Shot==TEXT("topup")){
            const auto& g=City.gates[0];
            SendTo(g.at(0.,1.76),(g.out*-1.).yaw(),g.level);
            Sim->metro.balance=0;Sim->metro.journeys=10;Sim->metro.lastOrigin=2;Sim->metro.lastExit=0;
        }
        Act(57);return;
    }
    if(Shot.StartsWith(TEXT("turn"))){
        const bool outside=Shot==TEXT("turnentry")||Shot==TEXT("turnwrong");
        const bool far=Shot==TEXT("turnwide")||Shot==TEXT("turneast");
        const int bank=Shot==TEXT("turneast")?3:outside?1:0;
        const auto& g=City.gates[bank];
        const double x=Shot==TEXT("turnwrong")?2.386:0.;
        const double d=far?-5.25:outside?1.62:-1.39;
        ViewYaw=(g.out*(outside?-1.:1.)).yaw();
        Sim->place(g.at(x,d),ViewYaw,g.level);
        ViewPitch=far?-.037:-.276;
        bFirst=Shot!=TEXT("turnauto");
        if(!outside){
            Sim->metro.site=g.station;StationPath=2*g.station;OnRoute=9;
            bAutoExit=Shot==TEXT("turnauto");
        }else {Sim->metro.board(-1);StationPath=-1;}
        if(Shot==TEXT("turntap")||Shot==TEXT("turnopen")||Shot==TEXT("turnleave")){
            Interact();const int ticks=Shot==TEXT("turntap")?16:Shot==TEXT("turnopen")?59:83;
            for(int n=0;n<ticks;++n){
                nl::Commands c;c.view=ViewYaw;c.throttle=Shot==TEXT("turnleave")?1.:0.;
                AdvanceGameplay(1./60,c);
            }
        }
        return;
    }
    // Street shots start a separate public-side scene after the platform shots.
    Sim->metro.board(-1);
    if(Shot==TEXT("stopline")||Shot==TEXT("lanes")||Shot==TEXT("laneview")||Shot==TEXT("lanenight")){
        const auto& g=City.guards[2];
        const auto p=g.center+g.out.cw()*g.cycleLane-g.out*10.2;
        SendTo(p,g.out.yaw(),.055);
        if(Shot==TEXT("stopline")){
            auto& v=Sim->cars[1];v.pose={p,.055,g.out.yaw()};Sim->driving=1;
            ViewPitch=-.234;
        }else{
            bFirst=true;ViewPitch=Shot==TEXT("lanes")?-.295:-.145;
            if(Shot==TEXT("laneview"))ViewYaw+=.325;
            if(Shot==TEXT("lanenight"))Sim->skytime=1117;
        }
        ToastTime=0.;return;
    }
    if(Shot.StartsWith(TEXT("bay"))||Shot==TEXT("findparking")||Shot==TEXT("parkedbike")||Shot==TEXT("parkedshared")){
        const int id=Shot.StartsWith(TEXT("bay"))?FCString::Atoi(*Shot.Mid(3)):2;
        if(id<0||id>=int(City.guards.size())||City.guards[id].internal())return;
        const auto& g=City.guards[id];
        const auto dir=g.out,side=g.out.cw();
        if(Shot.StartsWith(TEXT("bay"))){
            // The east service bay faces a wall, and two west-side rows
            // have a tree immediately behind them. Survey from clear ground.
            const auto view=g.bay+dir*(id==8?4.26:-4.26)+side*(id==11||id==16?.81:-.81);
            SendTo(view,(g.bay-view).yaw(),.055);
            bFirst=true;ViewPitch=-.306;
            if(g.besideCanal()){
                const auto see=g.landing()-dir*4.34-side*2.78;
                SendTo(see,(g.landing()-see).yaw(),.055);bFirst=true;ViewPitch=-.311;
            }
        }else{
            SendTo(g.bay-dir*4.26-side*.81,(dir+side*.19).yaw(),.055);
            const int bike=Shot==TEXT("parkedshared")?4:nl::BikeFleet::own;
            auto& v=Sim->cars[bike];v.pose={g.center+side*g.cycleLane-dir*3.13,.055,dir.yaw()};
            Sim->driving=bike;if(bike!=nl::BikeFleet::own)Bikes.scanned=bike;
            Inspect(false);Act(60);
            if(Shot!=TEXT("findparking"))v.pose.p=g.bay+side*.706;
            ViewYaw=Shot==TEXT("findparking")?(g.bay-v.pose.p).yaw():dir.yaw()+.606;
            ViewPitch=-.345;ViewIdle=6.;
        }
        ToastTime=0.;return;
    }
    if(Shot.StartsWith(TEXT("inspect"))||Shot.StartsWith(TEXT("outpost"))){
        const int id=FCString::Atoi(*Shot.Mid(7));
        if(id<0||id>=int(City.guards.size()))return;
        const auto& post=City.guards[id];
        bSandbox=true;
        const bool inbound=Shot.StartsWith(TEXT("inspect"));
        SendTo(post.center+post.out*6.12,(post.out*-1.).yaw(),.055);
        if(inbound&&!post.internal()){
            const int bike=Bikes.startEntry(*Sim,id,false,true);
            if(bike==nl::BikeFleet::own)BikeResult(Bikes.interact(*Sim,bike));
        }else{
            auto& v=Sim->cars[nl::BikeFleet::own];
            const nl::V road=post.center+(id==9?post.out.cw()*2.24:nl::V{});
            const nl::V dir=post.out*(inbound?-1.:1.);
            v.pose={road-dir*3.13,.055,dir.yaw()};
            Sim->driving=nl::BikeFleet::own;Sim->guardStop=id;
        }
        ViewYaw=Sim->focus().ang;
        Inspect(false);
        ToastTime=0.;return;
    }
    if(Shot==TEXT("guard")||Shot==TEXT("guardold")||Shot==TEXT("guardnine")||Shot==TEXT("guardback")||
       Shot==TEXT("fence")||Shot==TEXT("fencedusk")||Shot==TEXT("checkpoint")||Shot==TEXT("checkbike")||
       Shot==TEXT("permit")||Shot==TEXT("pushpass")||Shot==TEXT("rush")||Shot==TEXT("rushdone")||
       Shot==TEXT("noleave")||Shot==TEXT("challengemenu")||Shot==TEXT("handoff")){
        const int id=Shot==TEXT("guardold")?int(City.guards.size())-1:Shot==TEXT("guardnine")?1:2;
        const auto& post=City.guards[id];
        const auto side=post.out.cw();
        if(Shot.StartsWith(TEXT("guard"))){
            const auto depth=post.depth(post.stand)<0?-1.:1.;
            const auto p=post.stand+post.out*(depth*(Shot==TEXT("guardback")?1.58:3.78))+side*(Shot==TEXT("guardback")?-3.16:id==2?-.99:-1.27);
            SendTo(p,(post.stand-p).yaw(),.055);ViewPitch=-.121;bFirst=true;
            if(Shot==TEXT("guardback"))Sim->skytime=1096;
        }else if(Shot.StartsWith(TEXT("fence"))){
            const auto p=post.center+post.out*4.45-side*14.;
            SendTo(p,(side*-1.-post.out*.51).yaw(),.055);
            bFirst=true;ViewPitch=-.054;if(Shot==TEXT("fencedusk"))Sim->skytime=1101;
        }else{
            bSandbox=true;SendTo(post.center+post.out*6.9,(post.out*-1.).yaw(),.055);
            if(Shot==TEXT("noleave")||Shot==TEXT("checkbike")){
                bSandbox=false;
                auto& v=Sim->cars[1];v.pose={post.center+side*post.cycleLane-post.out*3.13,.055,post.out.yaw()};
                Sim->driving=1;ViewYaw=v.pose.ang;Sim->guardStop=id;
                if(Shot==TEXT("noleave"))Inspect(false);
            }else{
                BikeAction(40);const bool shared=Shot==TEXT("permit")||Shot==TEXT("handoff");
                BikeAction(shared?42:41);
                if(Shot!=TEXT("challengemenu")){
                    GateChallenge();
                    if(shared){BikeResult(Bikes.scan(*Sim,ScanId,false));BikeAction(46);}
                    if(Shot==TEXT("permit")||Shot==TEXT("checkpoint"))Inspect(false);
                    if(Shot==TEXT("pushpass")){Inspect(false);Act(54);ViewYaw+=1.34;ViewPitch=-.17;}
                    if(Shot.StartsWith(TEXT("rush"))){
                        RushGate();
                        for(int j=0;j<(Shot==TEXT("rush")?77:143);++j)AdvanceGameplay(1./60,{});
                        if(Shot==TEXT("rushdone"))return;
                    }
                }
            }
        }
        ToastTime=0;return;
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
            else SendTo({-1361.,368.},-.14,.055);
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
