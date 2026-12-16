#include "NingliuMode.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
namespace {
constexpr auto Current=TEXT("Arrival.json");
constexpr auto Backup=TEXT("BeforeSandbox.json");
constexpr auto LastGood=TEXT("LastGood.json");
constexpr auto PreviousJourney=TEXT("PreviousJourney.json");
bool SafeWrite(const FString& Path,const FString& Value){
    if(Path.IsEmpty()||Value.IsEmpty())return false;
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true);
    FString Tmp=Path+TEXT(".tmp");
    if(!FFileHelper::SaveStringToFile(Value,*Tmp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))return false;
    return IFileManager::Get().Move(*Path,*Tmp,true,false,false,true);
}
bool CommitJourney(const FString& Dir,const FString& Data){
    if(Dir.IsEmpty()||!SafeWrite(Dir/Current,Data))return false;
    // Keep the same successful frame independently of sandbox and new-game
    // snapshots, which can refer to an older journey. A failed secondary
    // write leaves the committed primary slot readable.
    if(!SafeWrite(Dir/LastGood,Data))UE_LOG(LogTemp,Warning,TEXT("N219 could not update the recovery copy"));
    return true;
}
TSharedPtr<FJsonObject> WritePose(nl::Pose P){
    auto Obj=MakeShared<FJsonObject>();
    Obj->SetNumberField(TEXT("x"),P.p.x);Obj->SetNumberField(TEXT("z"),P.p.z);
    Obj->SetNumberField(TEXT("height"),P.h);Obj->SetNumberField(TEXT("bearing"),P.ang);
    return Obj;
}
nl::Pose ReadPose(const FJsonObject& Obj){
    return {{nl::clamp(Obj.GetNumberField(TEXT("x")),-6200,2600),
         nl::clamp(Obj.GetNumberField(TEXT("z")),-3800,4800)},nl::clamp(Obj.GetNumberField(TEXT("height")),-9,90),
         nl::turn(Obj.GetNumberField(TEXT("bearing")))};
}
}
FString ANingliuMode::SaveText() const{
    auto Root=MakeShared<FJsonObject>();
    auto Num=[&](const TCHAR* Key,double Value){Root->SetNumberField(Key,Value);};
    Num(TEXT("version"),3);Root->SetStringField(TEXT("name"),Person.Name);
    Root->SetStringField(TEXT("bikeFleet"),FString(UTF8_TO_TCHAR(Bikes.encode().c_str())));
    Num(TEXT("weather"),Weather);Num(TEXT("weatherMode"),WeatherMode);
    Num(TEXT("zoom"),Zoom);Num(TEXT("camera"),CameraStyle);Num(TEXT("lights"),bLights?1:0);
    Num(TEXT("railPan"),RailPan);Num(TEXT("railPitch"),RailPitch);Num(TEXT("rideElapsed"),Seconds-LookStart);
    Num(TEXT("trackedBike"),TrackedBike);
    if(Pin.IsSet){
        if(Pin.ParkingPost>=0)Root->SetNumberField(TEXT("parkingPost"),Pin.ParkingPost);
        Root->SetStringField(TEXT("pinName"),Pin.Label);Root->SetObjectField(TEXT("pin"),WritePose({Pin.Location,Pin.Height,0}));
    }
    Num(TEXT("gender"),Person.Gender);Num(TEXT("jacket"),Person.Jacket);Num(TEXT("pants"),Person.Pants);
    Num(TEXT("bag"),Person.Bag);Num(TEXT("hair"),Person.Hair);Num(TEXT("glasses"),Person.Glasses?1:0);
    Num(TEXT("college"),Person.College);Num(TEXT("time"),Sim->skytime);
    Num(TEXT("quest"),QuestStep);Num(TEXT("gate"),PassedGate);Num(TEXT("photoCount"),PhotoCount);
    Num(TEXT("angle"),ViewYaw);Num(TEXT("pitch"),ViewPitch);Num(TEXT("first"),bFirst?1:0);
    Num(TEXT("step"),OnRoute);Num(TEXT("stationPath"),StationPath);Num(TEXT("driving"),Sim->driving);
    const auto& pass=Sim->metro;
    Num(TEXT("fareBalance"),pass.balance);
    Num(TEXT("fareOrigin"),pass.origin);Num(TEXT("fareSite"),pass.site);
    Num(TEXT("journeys"),pass.journeys);Num(TEXT("lastOrigin"),pass.lastOrigin);Num(TEXT("lastExit"),pass.lastExit);
    Num(TEXT("fareBank"),pass.bank);Num(TEXT("fareLane"),pass.lane);Num(TEXT("fareDir"),pass.dir);
    Num(TEXT("farePhase"),int(pass.phase));Num(TEXT("fareTime"),pass.time);
    Num(TEXT("fareSlide"),pass.slide);Num(TEXT("fareCrossed"),pass.crossed?1:0);
    Num(TEXT("escort"),Sim->escort);Num(TEXT("escortSide"),Sim->escortSide);
    Num(TEXT("walked"),Sim->metres);Num(TEXT("driven"),Sim->driven);
    Num(TEXT("walkX"),Sim->walking.x);Num(TEXT("walkZ"),Sim->walking.z);
    Num(TEXT("lift"),Sim->lift);Num(TEXT("stride"),Sim->cadence);Num(TEXT("motion"),Sim->motion);
    Num(TEXT("grounded"),Sim->onFloor?1:0);
    Num(TEXT("guide"),bGuide?1:0);Num(TEXT("volume"),SoundVolume);Num(TEXT("music"),bMusic?1:0);Num(TEXT("quality"),Quality);
    Num(TEXT("worldTime"),WorldTime);Num(TEXT("ride"),bRide?1:0);
    Num(TEXT("stop"),Train->target);Num(TEXT("direction"),Train->direction);
    Num(TEXT("phase"),int(Train->phase));Num(TEXT("railTime"),Train->time);Num(TEXT("railDur"),Train->duration);
    Num(TEXT("railPosition"),Train->position);Num(TEXT("railDoor"),Train->door);Num(TEXT("railSpeed"),Train->speed);
    Num(TEXT("railStart"),Train->start);Num(TEXT("railEnd"),Train->end);
    Root->SetObjectField(TEXT("player"),WritePose(Sim->player));
    TArray<TSharedPtr<FJsonValue>> Vehicles;
    for(const auto& Car:Sim->cars){
        auto Obj=WritePose(Car.pose);
        Obj->SetObjectField(TEXT("home"),WritePose(Car.home));
        Obj->SetNumberField(TEXT("speed"),Car.speed);Obj->SetNumberField(TEXT("slide"),Car.slide);Obj->SetNumberField(TEXT("spin"),Car.spin);
        Obj->SetNumberField(TEXT("vert"),Car.vert);Obj->SetNumberField(TEXT("pitch"),Car.pitch);Obj->SetNumberField(TEXT("roll"),Car.roll);
        Obj->SetNumberField(TEXT("steer"),Car.steer);Obj->SetNumberField(TEXT("steerYaw"),Car.steerYaw);
        Obj->SetBoolField(TEXT("brake"),Car.braking);
        Obj->SetBoolField(TEXT("air"),Car.air);
        Vehicles.Add(MakeShared<FJsonValueObject>(Obj));
    }
    Root->SetArrayField(TEXT("vehicles"),Vehicles);
    FString Text;FJsonSerializer::Serialize(Root,TJsonWriterFactory<>::Create(&Text));return Text;
}
bool ANingliuMode::LoadText(const FString& Text){
    TSharedPtr<FJsonObject> Root;
    if(!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Root)||!Root.IsValid())return false;
    auto Num=[&](const TCHAR* Key,double Def=0.){double V=0.;return Root->TryGetNumberField(Key,V)&&FMath::IsFinite(V)?V:Def;};
    auto Id=[&](const TCHAR* Key,int Max,int Min=0){return int(nl::clamp(Num(Key),Min,Max));};
    const TSharedPtr<FJsonObject>* P=nullptr;const TArray<TSharedPtr<FJsonValue>>* Vehicles=nullptr;
    const double Version=Num(TEXT("version"));
    if((Version!=2&&Version!=3)||!Root->TryGetObjectField(TEXT("player"),P)||!P||!P->IsValid()||!Root->TryGetArrayField(TEXT("vehicles"),Vehicles)||!Vehicles)return false;
    auto Restored=MakeUnique<nl::Run>(City);nl::BikeFleet Fleet;Fleet.init(*Restored);
    if(Vehicles->Num()!=(Version==2?10:int(Restored->cars.size())))return false;
    Restored->driving=Id(TEXT("driving"),Vehicles->Num()-1,-1);
    if(Version==3){
        FString Data;
        if(!Root->TryGetStringField(TEXT("bikeFleet"),Data)||!Fleet.decode(TCHAR_TO_UTF8(*Data),*Restored))return false;
    }else if(Fleet.valid(Restored->driving)&&Restored->driving!=nl::BikeFleet::own)Fleet.scanned=Restored->driving;
    const auto ValidPose=[](const TSharedPtr<FJsonObject>& Obj){
        if(!Obj)return false;
        for(const TCHAR* Key:{TEXT("x"),TEXT("z"),TEXT("height"),TEXT("bearing")}){
            double V=0;
            if(!Obj->TryGetNumberField(Key,V)||!FMath::IsFinite(V))return false;
        }
        return true;
    };
    if(!ValidPose(*P))return false;
    for(const auto& Value:*Vehicles){
        if(!Value||Value->Type!=EJson::Object||!ValidPose(Value->AsObject()))return false;
    }
    FString SavedName;
    if(!Root->TryGetStringField(TEXT("name"),SavedName)||SavedName.TrimStartAndEnd().IsEmpty())return false;
    if(Num(TEXT("ride"))>0&&Restored->driving>=0)return false;
    Person.Name=SavedName.Left(12);
    Person.Gender=Id(TEXT("gender"),1);Person.Hair=Id(TEXT("hair"),3);Person.Jacket=Id(TEXT("jacket"),7);Person.Bag=Id(TEXT("bag"),5);
    Person.Pants=Id(TEXT("pants"),3);Person.Glasses=Id(TEXT("glasses"),1)!=0;Person.College=Id(TEXT("college"),9);
    QuestStep=Id(TEXT("quest"),3);PassedGate=Id(TEXT("gate"),2);PhotoCount=Id(TEXT("photoCount"),99999);
    Sim=MoveTemp(Restored);Bikes=std::move(Fleet);Train=MakeUnique<nl::S8>(City);
    auto Player=ReadPose(**P);Sim->place(Player.p,Player.ang,Player.h);
    for(int j=0;j<Vehicles->Num()&&j<(int)Sim->cars.size();j++){
        const auto& Value=(*Vehicles)[j];if(Value->Type!=EJson::Object)continue;
        auto& Car=Sim->cars[j];Car.pose=ReadPose(*Value->AsObject());
        Car.sunk=City.ground(Car.pose.p,Car.pose.h).wet&&Car.pose.h<-.79;
        if(Version==3){
            const auto& Obj=Value->AsObject();
            const TSharedPtr<FJsonObject>* Base=nullptr;
            if(Obj->TryGetObjectField(TEXT("home"),Base)&&Base&&ValidPose(*Base))Car.home=ReadPose(**Base);
            auto Field=[&](const TCHAR* Key,double limit){
                double V=0;
                return Obj->TryGetNumberField(Key,V)&&FMath::IsFinite(V)?nl::clamp(V,-limit,limit):0.;
            };
            Car.speed=Field(TEXT("speed"),75);Car.slide=Field(TEXT("slide"),45);Car.spin=Field(TEXT("spin"),nl::tau);
            Car.vert=Field(TEXT("vert"),170);Car.pitch=Field(TEXT("pitch"),.85);Car.roll=Field(TEXT("roll"),.8);
            Car.steer=Field(TEXT("steer"),2.);Car.steerYaw=Field(TEXT("steerYaw"),20.);
            Obj->TryGetBoolField(TEXT("brake"),Car.braking);
            Obj->TryGetBoolField(TEXT("air"),Car.air);
            Car.vel=nl::front(Car.pose.ang)*Car.speed+nl::right(Car.pose.ang)*Car.slide;
        }
    }
    Sim->driving=Id(TEXT("driving"),int(Sim->cars.size())-1,-1);
    if(Sim->driving<0){
        Sim->walking={nl::clamp(Num(TEXT("walkX")),-9,9),nl::clamp(Num(TEXT("walkZ")),-9,9)};
        Sim->lift=nl::clamp(Num(TEXT("lift")),-80,6);
        Sim->cadence=nl::turn(Num(TEXT("stride")));Sim->motion=nl::clamp(Num(TEXT("motion")),0,9);
        Sim->onFloor=Num(TEXT("grounded"),Sim->onFloor?1:0)>.5;
        // place() snaps a newly teleported player to a nearby floor. Preserve
        // the exact first or last airborne frame when reading a journey.
        if(!Sim->onFloor&&Player.h>Sim->player.h)Sim->player.h=Player.h;
    }
    bool movedBus=Sim->normalizeShuttles();
    const int movedBikes=Bikes.normalizeCampus(*Sim);
    const int escort=int(nl::clamp(Num(TEXT("escort"),-1.),-1.,double(City.guards.size())-1.));
    const int side=Id(TEXT("escortSide"),1,-1);
    if(escort>=0&&side&&Sim->driving==nl::BikeFleet::own){
        const auto& g=City.guards[escort];
        if(g.nearby(Sim->focus().p,8.2)&&((g.internal()&&Bikes.stage!=2&&g.depth(Sim->focus().p)*side>=-2.95)||
           (!g.internal()&&Bikes.stage==2&&side==1))){
            Sim->escort=escort;Sim->escortSide=side;
        }
    }
    if(Sim->driving>=0)Sim->inWater=Sim->cars[Sim->driving].sunk;
    Sim->skytime=nl::clamp(Num(TEXT("time"),992),0.,1439.999);
    Sim->metres=Num(TEXT("walked"));Sim->driven=Num(TEXT("driven"));
    WorldTime=Num(TEXT("worldTime"));bFirst=Id(TEXT("first"),1)!=0;
    bRide=Id(TEXT("ride"),1)!=0;Train->target=Id(TEXT("stop"),1);Train->direction=Num(TEXT("direction"))<0?-1:1;
    Train->phase=nl::S8::Phase(Id(TEXT("phase"),5));Train->position=Num(TEXT("railPosition"));
    Train->time=Num(TEXT("railTime"));Train->duration=std::max(.05,Num(TEXT("railDur"),24));
    Train->speed=Num(TEXT("railSpeed"));Train->door=Num(TEXT("railDoor"));Train->start=Num(TEXT("railStart"));Train->end=Num(TEXT("railEnd"));
    StationPath=Id(TEXT("stationPath"),3,-1);OnRoute=Id(TEXT("step"),64);
    // An old save may predate tap-in. Reconstruct its side of the gates
    // from the avatar's elevation and position, never from the next waypoint.
    auto& pass=Sim->metro;
    const int zone=bRide||Sim->driving>=0?-1:City.paidSite(Sim->player);
    const bool active=bRide||zone>=0;
    const int from=active?int(nl::clamp(Num(TEXT("fareOrigin"),2.),0.,2.)):-1;
    pass.board(from);pass.site=zone;
    pass.balance=int(nl::clamp(Num(TEXT("fareBalance"),nl::MetroPass::credit),0.,nl::MetroPass::ceiling));
    if(Root->HasField(TEXT("fareOrigin"))){
        pass.journeys=Id(TEXT("journeys"),999999);
        pass.lastOrigin=Id(TEXT("lastOrigin"),2,-1);pass.lastExit=Id(TEXT("lastExit"),1,-1);
        if(!bRide&&Sim->driving<0){
            pass.bank=Id(TEXT("fareBank"),int(City.gates.size())-1,-1);
            pass.lane=Id(TEXT("fareLane"),1,-1);pass.dir=Id(TEXT("fareDir"),1,-1);
            pass.phase=nl::MetroPass::State(Id(TEXT("farePhase"),int(nl::MetroPass::Closing)));
            pass.time=Num(TEXT("fareTime"));pass.slide=Num(TEXT("fareSlide"));pass.crossed=Id(TEXT("fareCrossed"),1)>0;
            if(!pass.validFor(City,Sim->player))pass.shut();
        }
    }
    bGuide=Num(TEXT("guide"),1.)>.5;
    SoundVolume=nl::clamp(Num(TEXT("volume"),.73),0.,1.);bMusic=Id(TEXT("music"),1)!=0;Quality=Id(TEXT("quality"),2);
    ViewYaw=Num(TEXT("angle"));ViewPitch=Num(TEXT("pitch"));ViewIdle=0;Pin={};Goal={};WeatherMode=0;
    bAutoExit=false;AutoLastIndex=RouteMode=TrackedBike=ScanId=-1;ScanEnd=0;Route.clear();bPhotoDelay=false;
    Zoom=nl::clamp(Num(TEXT("zoom"),1),.61,2.3);CameraStyle=Id(TEXT("camera"),2);
    Weather=TargetWeather=nl::clamp(Num(TEXT("weather")),0,1);WeatherMode=Id(TEXT("weatherMode"),3);
    bLights=Id(TEXT("lights"),1)!=0;RailPan=nl::turn(Num(TEXT("railPan")));RailPitch=nl::clamp(Num(TEXT("railPitch"),.04),-1.22,1.21);
    LookStart=Seconds-Num(TEXT("rideElapsed"),Train->time);
    FString Label;const TSharedPtr<FJsonObject>* Mark=nullptr;
    if(Root->TryGetStringField(TEXT("pinName"),Label)&&Root->TryGetObjectField(TEXT("pin"),Mark)&&Mark&&ValidPose(*Mark)){
        auto pose=ReadPose(**Mark);Pin={pose.p,Label.Left(32),pose.h,true};
        const int post=Id(TEXT("parkingPost"),int(City.guards.size())-1,-1);
        if(post>=0&&!City.guards[post].internal()&&(pose.p-City.guards[post].bay).size2()<.01)Pin.ParkingPost=post;
        TrackedBike=Id(TEXT("trackedBike"),int(Sim->cars.size())-1,-1);
    }
    Scene.Quality(Quality);ApplyLook();Life->reset();
    bSandbox=false;bGameStarted=true;bPausedStory=false;LastSave=Seconds;
    Open(ENLPage::Play);
    if(movedBikes>0)Note(TEXT("原存档中停在校外的电动车已移回校内，按 K 查看位置。"),5.);
    else if(movedBus)Note(TEXT("原存档的小公交已返回校内停靠点。"),5.);
    return true;
}
FString ANingliuMode::SaveDirectory()const{
    // A verification run may only use the newly generated test directory.
    if(bTest)return VerificationSlots;
    return FPaths::ProjectSavedDir()/TEXT("SaveGames");
}
bool ANingliuMode::HasSavedJourney()const{
    const FString dir=SaveDirectory();
    if(dir.IsEmpty())return false;
    return FPaths::FileExists(dir/Current)||FPaths::FileExists(dir/LastGood)||FPaths::FileExists(dir/Backup)||FPaths::FileExists(dir/PreviousJourney);
}
void ANingliuMode::BeginJourney(bool bReplace){
    if(Page!=ENLPage::Profile||!Sim)return;
    const FString dir=SaveDirectory();
    if(bHasSave&&!bReplace){
        bConfirmJourney=true;PageChoice=52;Clicks.Reset();KeyDelay=.25;
        ConfirmMessage.Reset();return;
    }
    if(bReplace&&!dir.IsEmpty()){
        // Start a new file only after the last journey has been preserved.
        FString data;
        FString prior;
        for(const TCHAR* name:{Current,LastGood,Backup}){
            const FString candidate=dir/name;
            if(!FPaths::FileExists(candidate))continue;
            if(prior.IsEmpty())prior=candidate;
            FString probe;
            TSharedPtr<FJsonObject> root;
            if(FFileHelper::LoadFileToString(probe,*candidate)&&
               FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(probe),root)&&root&&
               root->HasField(TEXT("player"))&&root->HasField(TEXT("vehicles"))){prior=candidate;break;}
        }
        if(!prior.IsEmpty()&&
           (!FFileHelper::LoadFileToString(data,*prior)||!SafeWrite(dir/PreviousJourney,data))){
            ConfirmMessage=TEXT("备份未成功，请检查磁盘空间。原存档已保留。");
            return;
        }
    }
    bGameStarted=false;Start(false);
    if(!Save(false)&&!bTest)Note(TEXT("旅程暂时无法保存。请检查本机目录和磁盘空间。"),6.);
}
bool ANingliuMode::Save(bool bFeedback){
    const FString dir=SaveDirectory();
    if(dir.IsEmpty()||!bReady||!bGameStarted||!Sim)return false;
    if(bSandbox){if(bFeedback)Note(TEXT("自由漫游不会写入主线存档。"));return false;}
    const bool ok=CommitJourney(dir,SaveText());
    bHasSave|=ok;LastSave=Seconds;
    if(bFeedback)Note(ok?TEXT("旅程已保存。"):TEXT("存档写入失败，请检查磁盘空间。"));
    return ok;
}
bool ANingliuMode::Resume(){
    const FString dir=SaveDirectory();
    if(dir.IsEmpty())return false;
    FString Data;
    if(FFileHelper::LoadFileToString(Data,*(dir/Current))&&LoadText(Data)){
        if(!Toast.Contains(TEXT("返回校内"))&&!Toast.Contains(TEXT("移回校内")))Note(TEXT("欢迎回来，")+Person.Name+TEXT("。"));
        return true;
    }
    if(FFileHelper::LoadFileToString(Data,*(dir/LastGood))&&LoadText(Data)){Note(TEXT("已从最近一次保存的副本恢复进度。"));return true;}
    if(FFileHelper::LoadFileToString(Data,*(dir/Backup))&&LoadText(Data)){Note(TEXT("已读取进入自由漫游之前的备份。"));return true;}
    if(FFileHelper::LoadFileToString(Data,*(dir/PreviousJourney))&&LoadText(Data)){Note(TEXT("已从上一段旅程的备份恢复。"));return true;}
    Note(TEXT("没有可读取的存档。"));return false;
}
void ANingliuMode::Sandbox(){
    if(!bGameStarted||!Sim)return;
    if(!bSandbox){
        StoryBackup=SaveText();
        const FString dir=SaveDirectory();
        bool saved=dir.IsEmpty();
        if(!dir.IsEmpty()){
            const bool copy=SafeWrite(dir/Backup,StoryBackup);
            const bool active=CommitJourney(dir,StoryBackup);
            bHasSave|=copy||active;saved=copy&&active;
            LastSave=Seconds;
        }
        bSandbox=true;bAutoExit=false;TrackedBike=-1;Pin={};RouteMode=-1;
        Note(saved?TEXT("自由漫游  ·  1 / 2 / 3 叫车，T 调时间，B 切天气。F5 返回原进度。"):TEXT("已在内存保留当前旅程，磁盘备份未完整写入。"),6.1);
    }else{
        if(!StoryBackup.IsEmpty()&&LoadText(StoryBackup)){Note(TEXT("已恢复进入自由漫游前的旅程。"));return;}
        if(StoryBackup.IsEmpty()&&!bHasSave){
            bSandbox=false;bGameStarted=false;Open(ENLPage::Profile);return;
        }
        if(!Resume()){bSandbox=true;Note(TEXT("读取原进度失败，主线文件没有被改动。"));}
    }
}

