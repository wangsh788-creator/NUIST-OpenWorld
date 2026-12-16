#include "NingliuMode.h"

void ANingliuMode::ParkDriving(){
    if(!Sim)return;
    const int old=Sim->driving;
    if(old>=0){
        auto& v=Sim->cars[old];
        v.vel={};v.speed=v.slide=v.steerYaw=0.;v.braking=true;
        Sim->driving=-1;
        if(Bikes.valid(old)){Bikes.departed(*Sim,old);BikeNotice();}
    }
    Bikes.pending=Bikes.scanned=-1;
}
void ANingliuMode::BikeNotice(){
    const int code=Bikes.event;
    Bikes.event=0;
    if(code<=0||code>13)return;
    const TCHAR* text[]={
        TEXT(""),TEXT("附近一辆共享电动车被骑走了。"),TEXT("附近有人归还了共享电动车。"),
        TEXT("车快没电了，按 K 可以换车。"),TEXT("电量已耗尽。停车后按 F 下车，再按 K 换车。"),
        TEXT("偷渡回校  ·  保安把你的车拖到校外了，按 M 查看取车点。"),
        TEXT("车取回来了。推到门岗前按 E 登记。"),
        TEXT("已回到校内。把车骑到标记处停好。"),
        TEXT("偷渡回校  ·  车停好了！"),
        TEXT("这里没有电动车位。把自有车留在这里可能会被拖走。"),
        TEXT("自有电动车已停好。"),
        TEXT("强行通过门岗  ·  本次未登记，不获得通行证。"),
        TEXT("已通过门岗  ·  本次登记结束，校内可骑行。"),
        TEXT("已结束校门挑战，车辆回到原位。")
    };
    if(code>2||((Page==ENLPage::Bikes||Page==ENLPage::Scan)&&ToastTime<.1)){
        if(code==11)Note(FString::Printf(TEXT("闯卡成功  × %d  ·  未获通行证"),Sim->breaches),4.1);
        else Note(text[code],code>=5?5.:3.);
        if(code>=3)Scene.Sound(TEXT("message"),.35*SoundVolume);
    }
    if(code>=5&&code<=8){
        RouteMode=-1;
        if(!bSandbox)Save(false);
    }
}
void ANingliuMode::MarkBike(int Id){
    if(!Bikes.valid(Id)){Note(TEXT("附近暂时没有可用车辆。"));return;}
    if(Bikes.onQuest()){Open(ENLPage::Map);MapCenter=Bikes.goal(*Sim);MapSize=530;return;}
    const auto& p=Sim->cars[Id].pose;
    Pin={p.p,Id==nl::BikeFleet::own?TEXT("自有电动车"):TEXT("共享电动车"),p.h,true};
    TrackedBike=Id;RouteMode=-1;
    Open(ENLPage::Map);
    const auto from=bRide?Train->car().p:Sim->focus().p;
    MapCenter=(from+p.p)*.5;
    MapSize=nl::clamp((from-p.p).len()*2.25,230.,3900.);
    Note(TEXT("位置已标记，走近后按 F。"),2.9);
}
void ANingliuMode::BikeResult(const char* Result){
    const FString value(UTF8_TO_TCHAR(Result));
    if(value==TEXT("enter")){
        if(TrackedBike>=0)Pin={};
        TrackedBike=-1;bAutoExit=false;StationPath=-1;
        ViewYaw=Sim->focus().ang;ViewPitch=-.174;ViewIdle=3;Zoom=1;bFirst=false;
        Open(ENLPage::Play);
        Scene.Sound(Bikes.pushing(*Sim)?TEXT("latch"):TEXT("start"),.43*SoundVolume);
        Note(Sim->returnBike>=0?TEXT("门外交接点  ·  E 按规定进校    X 闯卡    F 放弃"):TEXT("W 前进     S 减速或倒车     空格 刹车     F 下车"),3.8);
        if(!bSandbox)Save(false);
    }else if(value==TEXT("needScan")){
        ScanId=Bikes.pending;BikeSelect=1;ScanEnd=0;ToastTime=0;
        Open(ENLPage::Scan);
    }else if(value==TEXT("scanned")||value==TEXT("emptyBike")){
        ScanId=Bikes.scanned;ScanEnd=0;BikeSelect=1;
        if(Page!=ENLPage::Scan)Open(ENLPage::Scan);
        Scene.Sound(TEXT("message"),.32*SoundVolume);
    }else if(value==TEXT("campusOnly")){
        if(!bRide&&Sim->driving<0)MarkBike(BikeSelect==1?Bikes.nearest(*Sim):nl::BikeFleet::own);
        Note(TEXT("电动车只在校内使用。已标出车位，请步行进校取车。"),4.);
    }else if(value==TEXT("locate")){
        MarkBike(BikeSelect==1?Bikes.nearest(*Sim):nl::BikeFleet::own);
    }else if(value==TEXT("inUse")){
        Note(TEXT("有人先一步骑走了，换一辆吧。"),3.5);
    }else if(value==TEXT("towed")){
        Open(ENLPage::Play);
        if(!Bikes.event)Note(TEXT("自有车现在无法调到身边，按 M 查看取车路线。"),3.7);
    }else if(value==TEXT("blocked")){
        Note(Sim->driving>=0?TEXT("请先停稳，按 F 下车。"):TEXT("这里没有足够的空间，去开阔处试试。"));
    }else Note(TEXT("暂时找不到空闲的共享车。"));
    BikeNotice();
}
void ANingliuMode::BikeAction(int Id){
    if(!Sim)return;
    const auto selected=[&](){return BikeSelect==0?nl::BikeFleet::own:Bikes.nearest(*Sim);};
    switch(Id){
    case 40: Open(ENLPage::Bikes);ScanEnd=0;ToastTime=0;return;
    case 41: case 42: BikeSelect=Id-41;return;
    case 43: case 47:
        if(Id==47)BikeSelect=1;
        if(bRide||Sim->metro.inside()||(!BikeSelect&&Bikes.onQuest()&&Sim->driving<0&&(Sim->focus().p-Bikes.goal(*Sim)).len()>2.38)){MarkBike(selected());return;}
        if(Id==47){
            int alternative=Bikes.nearest(*Sim,ScanId);
            if(alternative<0){Note(TEXT("附近暂时没有别的共享车。"));return;}
            const char* result=Bikes.choose(*Sim,3,bSandbox,ViewYaw);
            if(FCStringAnsi::Strcmp(result,"locate")==0)MarkBike(alternative);
            else BikeResult(result);
        }else BikeResult(Bikes.choose(*Sim,BikeSelect,bSandbox,ViewYaw));return;
    case 44: MarkBike(selected());return;
    case 45:
        if(ScanEnd>0||!Bikes.valid(ScanId)||Sim->driving>=0||bRide)return;
        if(Bikes.rented(ScanId)){Note(TEXT("这辆车正在使用中。"));return;}
        ScanEnd=Seconds+.73;return;
    case 46:
        if(ScanEnd>0||bRide)return;
        BikeResult(Bikes.scan(*Sim,ScanId,true));return;
    case 48:
        if(bSandbox&&!bRide&&!NeedsExit())BikeResult(Bikes.choose(*Sim,2,true,ViewYaw));return;
    case 49: Open(ENLPage::Bikes);BikeSelect=1;ScanEnd=0;return;
    case 50: if(Sim->driving>=0){Open(ENLPage::Play);Interact();}return;
    case 51: Open(ENLPage::Map);MapCenter=Bikes.goal(*Sim);MapSize=445.;return;
    default:return;
    }
}
void ANingliuMode::RouteUpdate(){
    if(!Sim||!Navigator||bRide||!Goal.IsSet){
        Route.clear();RouteMode=-1;RouteLength=0.;return;
    }
    const nl::Pose from=Sim->focus();
    const bool drive=Sim->driving>=0&&!Bikes.crossing(*Sim);
    const bool bus=drive&&Sim->cars[Sim->driving].type==nl::Type::Shuttle;
    const bool scooter=drive&&Bikes.valid(Sim->driving);
    const int mode=bus?2:scooter?3:drive?1:0;
    if(mode!=RouteMode||(RouteGoal-Goal.Location).size2()>.15||std::abs(RouteHeight-Goal.Height)>.15||
       (Seconds-RouteTime>.32&&((from.p-RouteStart).size2()>(drive?44.:11.)||std::abs(from.h-RouteStartH)>.59))){
        RouteMode=mode;RouteTime=Seconds;RouteStart=from.p;RouteStartH=from.h;
        RouteGoal=Goal.Location;RouteHeight=Goal.Height;
        Route=Navigator->path(from.p,Goal.Location,drive,from.h,Goal.Height,bus,scooter);
    }
    if(Route.size()>1){
        Route.front()=from.p;RouteLength=nl::Pathfinder::length(Route);
    }else RouteLength=(Goal.Location-from.p).len();
    // A pin may be in the middle of a closed building. A usable entrance is
    // a better stopping point than sending the player through a solid wall.
    if(Pin.IsSet&&Pin.ParkingPost<0&&!Bikes.onQuest()&&TrackedBike<0&&Page==ENLPage::Play&&
       (Pin.Location-Goal.Location).size2()<.002&&RouteLength<(drive?6.5:3.2)&&
       (Route.empty()||(Route.back()-from.p).len()<(drive?6.5:3.2))){
        Pin={};Goal={};RouteMode=-1;Route.clear();Note(TEXT("已到达标记附近。"),2.5);
    }
}
void ANingliuMode::ExitAssist(double Dt,nl::Commands& C){
    if(!bAutoExit)return;
    if(bRide||StationPath<0||StationPath>=4||Sim->driving>=0||C.jump||C.throttle!=0||C.steer!=0){
        bAutoExit=false;return;
    }
    const auto& points=City.paths[StationPath];
    if(OnRoute<1||OnRoute>=int(points.size())){bAutoExit=false;return;}
    const int bank=StationPath/2*2;
    const auto& pass=Sim->metro;
    if(OnRoute>=9&&pass.inside()&&City.gateAt(Sim->focus(),nl::TicketBank::holdDistance)==bank&&
       !(pass.phase==nl::MetroPass::Open&&pass.bank==bank&&pass.dir>0)){
        Sim->walking={};AutoProgress=0.;AutoLastIndex=-1;
        if(ViewIdle>.68)ViewYaw=City.gates[bank].out.yaw();
        return;
    }
    auto delta=points[OnRoute].p-Sim->focus().p;
    auto d=delta.len();
    if(AutoLastIndex!=OnRoute||d<AutoLastD-.04){
        AutoLastD=d;AutoLastIndex=OnRoute;AutoProgress=0.;
    }else if((AutoProgress+=Dt)>3.4){
        bAutoExit=false;Note(TEXT("前方暂时无法通过。按 R 返回上一个路标。"));return;
    }
    C.view=delta.yaw();C.throttle=nl::clamp(d/.83,.11,1.);C.sprint=true;
    if(ViewIdle>.68){
        ViewYaw=nl::turn(ViewYaw+nl::turn(C.view-ViewYaw)*(1.-std::exp(-Dt*7.6)));
        ViewPitch=nl::mix(ViewPitch,points[OnRoute].h<Sim->focus().h-.25?-.32:-.155,1.-std::exp(-Dt*3.5));
    }
}
