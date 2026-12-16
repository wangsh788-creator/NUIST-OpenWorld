#include "NingliuMode.h"
#include "Dom/JsonObject.h"
#include "Components/SceneComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/Guid.h"
#include "Sound/SoundWave.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

// Invoked only by the isolated -NingTest -NingVerify session. Its test slots
// are disposable. No desktop input or access to a player's saved journey.
void ANingliuMode::ValidateGameplay(){
    if(!bTest||!bReady||!Sim||!Train||!Navigator)return;
    int Tests=0,Errors=0,Frames=0;
    auto expectResult=[&](bool OK,const TCHAR* What){
        ++Tests;
        if(!OK){
            ++Errors;
            const auto f=Sim->focus();
            UE_LOG(LogTemp,Error,TEXT("N219 VERIFY BAD %s x=%.3f z=%.3f h=%.3f car=%d station=%d step=%d gate=%d quest=%d bike=%d page=%d"),
                What,f.p.x,f.p.z,f.h,Sim->driving,StationPath,OnRoute,PassedGate,QuestStep,Bikes.stage,int(Page));
        }
        return OK;
    };
    auto frame=[&](double dt,nl::Commands c=nl::Commands{}){
        ++Frames;Seconds+=dt;PhaseSeconds+=dt;ToastTime-=dt;ViewIdle+=dt;
        AdvanceGameplay(dt,c);UpdateMission();
    };
    const auto original=Person;
    const double seconds=Seconds;
    // A costume change while the other avatar remains hidden used to make
    // a floating backpack visible at the last swimming position.
    for(int gender:{0,1}){
        SetTestShot(gender?TEXT("swimfront"):TEXT("swimside"));
        Person.Gender=gender;Person.Glasses=true;Person.Bag=0;ApplyLook();
        UpdateVisuals(1./60);
        FNLRig& who=People[gender];
        auto* bag=who.Bones.FindRef(TEXT("bag"));auto* glasses=who.Bones.FindRef(TEXT("glasses"));
        expectResult(who.Root&&who.Root->IsVisible()&&bag&&!bag->IsVisible()&&glasses&&glasses->IsVisible(),TEXT("swimming hides bag"));
        bFirst=true;UpdateVisuals(1./60);ApplyLook();UpdateVisuals(1./60);
        bool hidden=true;
        for(auto& rig:People){
            TArray<USceneComponent*> parts;
            rig.Root->GetChildrenComponents(true,parts);
            for(auto* part:parts)if(part&&part->IsVisible())hidden=false;
        }
        expectResult(hidden,TEXT("first-person swim no stale accessory meshes"));
        bFirst=false;SendTo({-1359.,365.},.3,.07);UpdateVisuals(1./60);
        expectResult(bag&&bag->IsVisible()&&glasses&&glasses->IsVisible(),TEXT("land restores chosen accessories"));
    }
    Person=original;
    auto station=[&](int index,double dt){
        Start(true);
        Train->begin(true,index/2,index%2?-1:1);
        for(int i=0;i<4./dt&&!Train->canExit();++i)frame(dt);
        expectResult(Train->canExit(),TEXT("arrival / doors"));
        Interact();UpdateMission();
        const auto& list=City.paths[index];
        if(!expectResult(!bRide&&StationPath==index&&list.size()>1,TEXT("correct platform")))return false;
        bAutoExit=true;AutoLastIndex=-1;AutoProgress=0;
        double elapsed=0;
        while(bAutoExit&&StationPath>=0&&elapsed<70.){frame(dt);elapsed+=dt;}
        const auto pos=Sim->focus();
        double remaining=(pos.p-list.back().p).len();
        const bool success=StationPath<0&&pos.h<.8&&remaining<1.22;
        if(!success||FMath::Abs(60.*dt-1.)<.01)
            UE_LOG(LogTemp,Display,TEXT("N219 VERIFY station=%d fps=%.0f time=%.2f distance=%.2f endError=%.3f"),index,1./dt,elapsed,Sim->metres,remaining);
        return expectResult(success,TEXT("J to street"));
    };
    for(double dt:{.1,1./30,1./60,1./144})
        for(int index=0;index<4;++index)station(index,dt);
    Start(false);
    for(int i=0;i<60*90&&!Train->canExit();++i)frame(1./60);
    expectResult(Train->canExit()&&Train->target==0,TEXT("real time first stop"));
    Train->leave();
    for(int i=0;i<60*95&&(Train->target!=1||!Train->canExit());++i)frame(1./60);
    expectResult(Train->target==1&&Train->canExit(),TEXT("continue to Xiejiadian"));
    Board(1,-1);
    for(int i=0;i<60*95&&(Train->target!=0||!Train->canExit());++i)frame(1./60);
    expectResult(Train->target==0&&Train->direction==-1&&Train->canExit(),TEXT("ride back"));
    Interact();
    expectResult(StationPath==1&&!bRide,TEXT("return platform"));
    bAutoExit=true;
    nl::Commands manual;manual.throttle=1;manual.view=ViewYaw;frame(.02,manual);
    expectResult(!bAutoExit,TEXT("manual exit override"));

    auto follow=[&](nl::V target){
        const auto from=Sim->focus();
        const auto points=Navigator->path(from.p,target,false,from.h,.07,false);
        if(!expectResult(points.size()>=2,TEXT("pedestrian path")))return false;
        for(size_t j=1;j<points.size();++j){
            auto d=points[j]-Sim->focus().p;
            double limit=2.8+d.len()/3.;
            for(int n=0;n<60*limit&&d.len()>.46;++n){
                nl::Commands c;c.view=d.yaw();c.throttle=nl::clamp(d.len()/1.13,.13,1.);c.sprint=true;
                frame(1./60,c);d=points[j]-Sim->focus().p;
            }
            if(d.len()>.53){
                UE_LOG(LogTemp,Display,TEXT("N219 VERIFY blocked %.2f %.2f -> %.2f %.2f final %.2f %.2f distance %.2f"),
                    points[j-1].x,points[j-1].z,points[j].x,points[j].z,target.x,target.z,d.len());
                return expectResult(false,TEXT("walk route"));
            }
        }
        return expectResult((Sim->focus().p-target).len()<3.25,TEXT("arrived on foot"));
    };
    for(int gate=1;gate<=2;++gate){
        if(!station(0,1./60))continue;
        auto run=[&](std::initializer_list<nl::V> goals){
            for(const auto& g:goals)if(!follow(g))return false;
            return true;
        };
        const bool arrived=gate==1?
            run({{-1344.17,453.2},{-1351.07,405.98},{-1359.,365.},{-1527.34,253.46}}):
            run({{-1083.2,165.8},{-1122.72,139.88},nl::V{-1122.72,139.88}-nl::right(.22649)*15.,{-1527.34,253.46}});
        if(!arrived)continue;
        expectResult(PassedGate==gate&&NearStory()&&QuestStep==2&&Sim->skytime<1050,TEXT("arrive via selected gate"));
        // Park a vehicle beside the player, as when dismounting in the plaza.
        Sim->cars[nl::BikeFleet::own].pose={Sim->player.p+nl::right(.2)*1.33,Sim->player.h,.2};
        expectResult(Sim->closestCar()==nl::BikeFleet::own,TEXT("bike next to group"));
        Interact();
        expectResult(Page==ENLPage::Photo&&bPausedStory,TEXT("photo has priority on foot"));
        UE_LOG(LogTemp,Display,TEXT("N219 VERIFY entrance=%d walked=%.2fm time=%.1f clock=%.2f"),PassedGate,Sim->metres,WorldTime,Sim->skytime);
    }
    // A detour can run over the promised time. Keep the photo available
    // and do not ask for a deadline that has already passed.
    Start(true);SendTo({-1359.,365.},-.13,.055);PassedGate=1;QuestStep=2;
    Sim->skytime=1049.;WorldTime=570.;UpdateMission();
    expectResult(QuestLine.Contains(TEXT("17:30"))&&!LateForPhoto(),TEXT("photo appointment before 17:30"));
    Sim->skytime=1051.;WorldTime=590.;UpdateMission();
    expectResult(QuestLine.Contains(TEXT("还在"))&&LateForPhoto(),TEXT("late arrival hint"));
    Sim->skytime=2.;WorldTime=4500.;UpdateMission();
    expectResult(QuestLine.Contains(TEXT("还在"))&&LateForPhoto(),TEXT("appointment survives midnight"));
    SendTo({-1527.34,253.46},-.14,.055);UpdateMission();Interact();
    expectResult(Page==ENLPage::Photo&&bPausedStory,TEXT("late arrival still allows group photo"));
    Start(true);
    Person.Name=TEXT("小南");Person.Glasses=true;Person.College=4;Person.Hair=2;
    const auto oldPlayer=Sim->player;
    const auto oldTrain=Train->position;
    Sandbox();Teleport(0);NewCar(1);
    expectResult(bSandbox&&Sim->driving==-1,TEXT("shuttle denied at station"));
    Teleport(2);NewCar(1);
    expectResult(Sim->driving>=0&&Sim->cars[Sim->driving].type==nl::Type::Shuttle&&City.inCampusAt(Sim->focus().p,Sim->focus().h),TEXT("call shuttle at plaza"));
    Teleport(12);NewCar(0);
    expectResult(Sim->driving>=0&&Sim->cars[Sim->driving].type==nl::Type::Sedan&&Sim->focus().h<.55,TEXT("car in office garage"));
    Sandbox();
    expectResult(!bSandbox&&bRide&&Sim->driving==-1&&(Sim->player.p-oldPlayer.p).len()<.001&&std::abs(Train->position-oldTrain)<.001&&
           Person.Name==TEXT("小南")&&Person.Glasses&&Person.College==4&&Person.Hair==2,TEXT("F5 restore student and rail journey"));
    const FString slot=SaveText();
    expectResult(!LoadText(TEXT("{\"version\":3}"))&&SaveText()==slot,TEXT("bad slot leaves world unchanged"));
    TSharedPtr<FJsonObject> obj;
    if(FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(slot),obj)&&obj.IsValid()){
        auto cars=obj->GetArrayField(TEXT("vehicles"));
        cars.SetNum(10);
        obj->SetNumberField(TEXT("version"),2);
        obj->RemoveField(TEXT("bikeFleet"));obj->SetArrayField(TEXT("vehicles"),cars);
        FString legacy;
        FJsonSerializer::Serialize(obj.ToSharedRef(),TJsonWriterFactory<>::Create(&legacy));
        expectResult(LoadText(legacy)&&Sim->cars.size()==58&&Person.College==4&&bRide,TEXT("v2 to v3 migration"));
    }else expectResult(false,TEXT("valid json slot"));
    Start(true);
    const auto e=Sim->cars[11].pose;
    SendTo(e.p+nl::front(e.ang)*1.42,nl::turn(e.ang+nl::halfTurn),e.h);
    Interact();
    expectResult(Page==ENLPage::Scan&&ScanId==11&&Bikes.pending==11&&Bikes.scanned==-1,TEXT("no charge before scan"));
    auto scan=[&](int bike){
        BikeAction(45);
        for(int i=0;i<20;++i)frame(1./60);
        expectResult(ScanEnd>0&&Bikes.scanned<0&&Sim->driving==-1,TEXT("private while scanning"));
        for(int i=0;i<33;++i)frame(1./60);
        expectResult(Bikes.scanned==bike&&Sim->driving==-1&&ScanEnd==0,TEXT("finished local scan"));
    };
    scan(11);BikeAction(46);
    expectResult(Sim->driving==-1&&Bikes.charge(11)==0,TEXT("empty scooter refused"));
    BikeAction(47);
    expectResult(Bikes.pending==12&&ScanId==12&&Bikes.scanned==-1,TEXT("replacement is unscanned"));
    scan(12);BikeAction(46);
    expectResult(Sim->driving==12&&Page==ENLPage::Play&&Bikes.charge(12)>0,TEXT("ride second scooter"));
    auto driving=SaveText();
    const double charge=Bikes.charge(12);
    Interact();
    expectResult(Sim->driving==-1&&Bikes.scanned==-1,TEXT("return clears previous scan"));
    expectResult(LoadText(driving)&&Sim->driving==12&&Bikes.scanned==12&&std::abs(Bikes.charge(12)-charge)<.001,TEXT("save while riding"));
    Sandbox();Teleport(2);BikeAction(40);BikeAction(48);UpdateMission();RouteUpdate();
    expectResult(Bikes.stage==1&&Goal.IsSet&&!City.inCampusAt(Goal.Location,Goal.Height)&&!Route.empty(),TEXT("recover private bike outside campus"));
    const auto own=Sim->cars[1].pose;
    SendTo(own.p-nl::front(own.ang)*1.54,own.ang,own.h);Interact();UpdateMission();
    expectResult(Bikes.pushing(*Sim)&&Goal.IsSet,TEXT("collect and push"));
    double top=0.;
    for(int i=0;i<60*50&&Bikes.stage==2;++i){
        const auto a=Sim->focus();
        nl::Commands c;c.throttle=1;c.steer=nl::clamp(nl::turn((nl::BikeFleet::gate-a.p).yaw()-a.ang)*2.25,-1.,1.);
        frame(1./60,c);top=std::max(top,(Sim->focus().p-a.p).len()*60);
    }
    expectResult(Bikes.stage==3&&top<1.851&&top>1.72&&Sim->driving==1,TEXT("walk into campus before ride"));
    for(int i=0;i<60*30&&Bikes.stage==3;++i){
        const auto a=Sim->focus();auto d=nl::BikeFleet::rack-a.p;
        if(d.len()<4.33&&std::abs(Sim->cars[1].speed)<3.7)break;
        nl::Commands c;c.throttle=Sim->cars[1].speed<3.4?.88:.12;c.brake=d.len()<4.;
        c.steer=nl::clamp(nl::turn(d.yaw()-a.ang)*2.1,-1.,1.);frame(1./60,c);
    }
    Interact();UpdateMission();
    expectResult(Bikes.stage==4&&Sim->driving<0&&Bikes.legal(*Sim),TEXT("park at marked rack"));
    Sandbox();
    expectResult(!bSandbox&&Sim->driving==12&&Bikes.stage==0&&Bikes.scanned==12,TEXT("sandbox cannot change story bike"));
    // Exercise the on-disk path with a unique QA directory only.
    VerificationSlots=TestDir/TEXT("TemporarySaves")/FGuid::NewGuid().ToString(EGuidFormats::Digits);
    bHasSave=false;
    expectResult(!HasSavedJourney(),TEXT("clean verification slot"));
    Act(0);Person.Name=TEXT("小南");Act(8);
    expectResult(bRide&&bHasSave&&HasSavedJourney()&&Page==ENLPage::Play,TEXT("initial save"));
    SendTo({-1359.,365.},.3,.07);
    nl::Commands leap;leap.jump=true;leap.throttle=1;leap.view=.34;
    frame(1./60,leap);leap.jump=false;
    const double firstAir=Sim->player.h;
    const FString firstJump=SaveText();
    expectResult(LoadText(firstJump)&&!Sim->onFloor&&std::abs(Sim->player.h-firstAir)<1.e-5,TEXT("first airborne frame preserved"));
    frame(1./12,leap);
    const auto snapshot=Sim->player;
    const double vertical=Sim->lift;
    const auto walk=Sim->walking;
    const auto retained=SaveText();
    Sandbox();Teleport(1);
    expectResult(bSandbox&&!Save(false),TEXT("sandbox cannot overwrite"));
    FString content;
    auto fileMatches=[&](const FString& name,const FString& expected){
        return FFileHelper::LoadFileToString(content,*(VerificationSlots/name))&&content==expected;
    };
    expectResult(fileMatches(TEXT("BeforeSandbox.json"),retained)&&fileMatches(TEXT("Arrival.json"),retained),TEXT("F5 backs up current frame"));
    StoryBackup.Empty();Sandbox();
    expectResult(!bSandbox&&!bRide&&std::abs(Sim->lift-vertical)<.0001&&(walk-Sim->walking).len()<.0001&&
            (snapshot.p-Sim->player.p).len()<.0001&&std::abs(snapshot.h-Sim->player.h)<.001,TEXT("resume during jump from disk"));
    Act(7);const FString beforeNew=SaveText();
    Act(0);Act(8);
    expectResult(bConfirmJourney&&Page==ENLPage::Profile&&PageChoice==52,TEXT("default protect previous journey"));
    Act(52);expectResult(!bConfirmJourney&&fileMatches(TEXT("Arrival.json"),beforeNew),TEXT("cancel keeps exact bytes"));
    Person.Name=TEXT("小北");Act(8);Act(53);
    expectResult(!bConfirmJourney&&bRide&&bGameStarted&&fileMatches(TEXT("PreviousJourney.json"),beforeNew),TEXT("new journey protected"));
    Act(7);Act(29);Teleport(12);Sandbox();
    expectResult(!bSandbox&&bRide&&Person.Name==TEXT("小北"),TEXT("quick roam back to existing slot"));
    // A deliberately malformed copy in this throwaway directory must not damage its backup.
    if(!VerificationSlots.IsEmpty()&&VerificationSlots.StartsWith(TestDir)){
        bool wrote=FFileHelper::SaveStringToFile(TEXT("{"),*(VerificationSlots/TEXT("Arrival.json")));
        expectResult(wrote&&Resume()&&Person.Name==TEXT("小北")&&bRide,TEXT("recover most recent story from mirrored frame"));
        wrote=FFileHelper::SaveStringToFile(TEXT("{}"),*(VerificationSlots/TEXT("LastGood.json")));
        expectResult(wrote&&Resume()&&Person.Name==TEXT("小南")&&!bRide,TEXT("recover truncated test slots from sandbox backup"));
        wrote=FFileHelper::SaveStringToFile(TEXT("{"),*(VerificationSlots/TEXT("BeforeSandbox.json")));
        expectResult(wrote&&Resume()&&Person.Name==TEXT("小南")&&!bRide,TEXT("recover previous journey independently of sandbox backup"));
        Save(false);
    }
    VerificationSlots.Reset();bHasSave=false;KeyDelay=0;
    expectResult(!HasSavedJourney()&&!Save(false),TEXT("test mode isolated"));
    // Check that the cooked package actually contains the authored sounds without playing them.
    int sounds=0;
    for(const TCHAR* clip:{TEXT("music"),TEXT("train"),TEXT("campus"),TEXT("rain"),TEXT("bus"),TEXT("car"),TEXT("bike"),
        TEXT("arrive"),TEXT("next"),TEXT("xie"),TEXT("pass"),TEXT("return"),TEXT("door"),TEXT("close"),TEXT("step"),
        TEXT("step_alt"),TEXT("message"),TEXT("bell"),TEXT("latch"),TEXT("shutter"),TEXT("horn"),TEXT("start"),TEXT("splash"),TEXT("grass")}){
        USoundWave* wave=Scene.Wave(clip,sounds<7);
        if(expectResult(wave&&wave->GetDuration()>.025,clip))++sounds;
    }
    UE_LOG(LogTemp,Display,TEXT("N219 VERIFY audio=%d storage=isolated"),sounds);
    UE_LOG(LogTemp,Display,TEXT("N219 VERIFY DONE %d checks %d errors %d simulation frames"),Tests,Errors,Frames);
    Person=original;Seconds=seconds;bGameStarted=false;
    Start(true);bGameStarted=false;ToastTime=AnnouncementTime=0;Open(ENLPage::Home);
}
