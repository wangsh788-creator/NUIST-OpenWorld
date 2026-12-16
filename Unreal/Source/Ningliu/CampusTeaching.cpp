#include "NingliuMode.h"
#include "Components/SceneComponent.h"

FString ANingliuMode::SchoolName(int id)const{
    if(id<0)id=School.site;
    if(id<0||id>=nl::teachingCount)return TEXT("教学楼");
    return FString(UTF8_TO_TCHAR(nl::teachingSite(id).name));
}
FString ANingliuMode::RoomLabel(int id,bool compact)const{
    if(!School.active()||id<0||id>=int(School.rooms.size()))return TEXT("公共走廊");
    const auto& r=School.rooms[id];
    const TCHAR* full[]={TEXT("多媒体教室"),TEXT("计算机房"),TEXT("气象实验室"),TEXT("研讨教室"),TEXT("自习阅览室"),TEXT("阶梯教室"),TEXT("休息区")};
    const TCHAR* brief[]={TEXT("教室"),TEXT("机房"),TEXT("气象"),TEXT("研讨"),TEXT("自习"),TEXT("阶梯"),TEXT("休息")};
    if(compact)return brief[int(r.kind)];
    if(r.kind==nl::RoomUse::Lounge)return TEXT("休息区");
    return FString::Printf(TEXT("%d%02d  ·  %s"),School.shownLevel(),r.id,full[int(r.kind)]);
}
int ANingliuMode::SchoolDoor()const{
    if(!Sim||bRide||Sim->driving>=0||Flight.flying||School.active()||Sim->inWater||Sim->metro.inside())return -1;
    return nl::schoolEntrance(Sim->player);
}
void ANingliuMode::EnterSchool(int id){
    if(!Sim||id<0||id>=nl::teachingCount||(!bSandbox&&SchoolDoor()!=id))return;
    if(bSandbox){
        ParkDriving();Flight.reset();ResetChallenge();
        bRide=false;Train->phase=nl::S8::Gone;Sim->metro.board(-1);
    }
    GuidedRoom=-1;bElevator=bTightCamera=false;
    RouteMode=TrackedBike=StationPath=-1;Route.clear();bAutoExit=false;
    ScanId=-1;ScanEnd=0.;AnnouncementTime=0.;bPausedStory=false;
    if(bSandbox||Pin.Label==SchoolName(id))ClearPin();
    School.enter(id);School.sync(*Sim);Lessons.Dirty=true;
    bFirst=false;Zoom=1.;ViewYaw=School.facing;ViewPitch=-.107;ViewIdle=0.;bViewSet=false;
    Life->reset();Open(ENLPage::Play);Scene.Sound(TEXT("latch"),.242*SoundVolume);
    Note(School.building().auditorium()?TEXT("南阶教室  ·  走近空座按 F 坐下，按 G 打开投影"):SchoolName()+TEXT("  ·  Y 楼层导览    V 切换视角    R 出楼"),3.3);
    if(!bSandbox)Save(false);
}
void ANingliuMode::LeaveSchool(bool street){
    if(!School.active())return;
    auto door=School.building().outside();
    const FString name=SchoolName();
    School.leave();bElevator=bTightCamera=false;GuidedRoom=-1;
    bViewSet=false;Lessons.Dirty=true;Zoom=1.;
    if(!street)return;
    // The campus model has raised porches and stairs. Leave at the same
    // elevation and on the same side from which the door is reachable.
    door.ang=nl::turn(door.ang+nl::halfTurn);
    nl::Pose at=door;
    nl::FreeTravel::spot(*Sim,door,-1,at,3.);
    Sim->place(at.p,at.ang,at.h);
    ViewYaw=at.ang;ViewPitch=-.143;ViewIdle=0.;
    Life->reset();Open(ENLPage::Play);Scene.Sound(TEXT("latch"),.236*SoundVolume);
    Note(FString(TEXT("已走出"))+name,1.7);
    if(!bSandbox)Save(false);
}
FString ANingliuMode::SchoolHint()const{
    if(!School.active())return {};
    const int room=School.here();
    if(School.seat>=0)return School.rooms[room].hasScreen()?TEXT("F   起身      G   切换投影      L   灯光      V   视角"):TEXT("F   起身      L   灯光      V   视角");
    if(School.byDoor())return TEXT("F   离开教学楼        Y   楼层导览        V   视角");
    if(School.byLift())return TEXT("F   呼叫电梯        Y   楼层导览        R   出楼");
    if(School.between>=0)return TEXT("沿扶手走到平台，再折返另一侧        Y   导览");
    if(room>=0){
        const auto& r=School.rooms[room];
        const bool has=r.hasScreen();
        if(School.byDesk())return TEXT("F   操作讲台        G   切换课件        L   灯光");
        if(School.closestSeat()>=0)return has?TEXT("F   入座        G   投影        L   灯光        Y   导览"):TEXT("F   入座        L   灯光        Y   导览");
        return has?TEXT("G   切换投影        L   灯光        Y   楼层导览"):TEXT("L   灯光        Y   楼层导览        R   出楼");
    }
    return TEXT("Y   楼层导览        V   视角        R   出楼");
}
void ANingliuMode::SchoolAction(int code){
    if(code>=500&&code<500+nl::teachingCount){EnterSchool(code-500);return;}
    if(code==510){
        bElevator=false;Open(ENLPage::Directory);ToastTime=0.;return;
    }
    if(code>=560&&code<560+nl::teachingCount){
        const int id=code-560;const auto at=nl::teachingSite(id).outside();
        if(TrackingRecovery()&&CanPauseRecovery())TrackRecovery(false);
        ClearPin();
        Pin={at.p,SchoolName(id),at.h,true};Open(ENLPage::Play);
        Note(Pin.Label+TEXT("  ·  已标记入口，步行到门前按 F"),3.2);return;
    }
    if(!School.active())return;
    int room=School.here();const auto& b=School.building();
    if(code==511){LeaveSchool();return;}
    if(code==512){
        if(School.seat>=0){
            School.stand();School.sync(*Sim);bViewSet=false;
            Scene.Sound(TEXT("step_alt"),.117*SoundVolume);return;
        }
        if(School.byDoor()){LeaveSchool();return;}
        if(School.byLift()){bElevator=true;Open(ENLPage::Directory);ToastTime=0.;return;}
        if(School.byDesk())code=513;
        else if(School.sit(School.closestSeat())){
            Journal.attend(School.site,CurrentTime(),JournalLive());
            School.sync(*Sim);SchoolSeatTime=Seconds;
            ViewYaw=School.facing;ViewPitch=School.rooms[room].laboratory()?-.243:.017;
            bViewSet=false;ToastTime=0.;Scene.Sound(TEXT("step_alt"),.138*SoundVolume);return;
        }else{
            Note(room>=0?TEXT("走近空座或讲台。按 Y 查看本层布局。"):TEXT("按 Y 查看教室和电梯的位置。"),2.3);return;
        }
    }
    if(code==515||code==516){
        if(School.changeSeat(code==515?-1:1)){
            School.sync(*Sim);SchoolSeatTime=Seconds;
            ViewYaw=School.facing;ViewIdle=0.;bViewSet=false;ToastTime=0.;
            Scene.Sound(TEXT("step_alt"),.104*SoundVolume);
        }else if(School.seat>=0)Note(TEXT("这间教室没有其他空座。"),1.6);
        return;
    }
    if(code==513||code==514){
        if(room<0||School.between>=0){Note(TEXT("进入教室后可以使用。"),1.65);return;}
        auto& s=School.state(room);
        if(code==513){
            if(!School.rooms[room].hasScreen()){Note(TEXT("这里没有投影仪。"),1.6);return;}
            const TCHAR* topics[]={TEXT("气压场的判读"),TEXT("二叉树与查找"),TEXT("谐波与波形"),TEXT("雷达回波图")};
            s.slide=s.slide>=3?-1:s.slide+1;
            Note(s.slide<0?TEXT("投影幕已收起"):FString::Printf(TEXT("第 %d / 4 页    %s"),s.slide+1,topics[s.slide]),1.69);
        }else{
            s.dim=!s.dim;Note(s.dim?TEXT("教室已关灯"):TEXT("教室已开灯"),1.3);
        }
        Scene.Sound(TEXT("message"),.093*SoundVolume);Lessons.Dirty=true;return;
    }
    if(code>=520&&code<528){
        const int floor=code-520;
        if(floor>=b.levels||(!bSandbox&&!School.byLift())){Note(TEXT("请到走廊西端的电梯前选层。"));return;}
        School.changeLevel(floor);School.sync(*Sim);GuidedRoom=-1;Lessons.Dirty=true;
        ViewYaw=School.facing;ViewPitch=-.098;bViewSet=false;Open(ENLPage::Play);
        Scene.Sound(TEXT("message"),.327*SoundVolume);
        Note(FString::Printf(TEXT("%s    %d 楼"),*SchoolName(),School.shownLevel()),2.17);
        if(!bSandbox)Save(false);return;
    }
    if(code>=530&&code<530+int(School.rooms.size())){
        const int id=code-530;const auto& r=School.rooms[id];
        if(!bSandbox){
            GuidedRoom=id;Open(ENLPage::Play);
            Note(RoomLabel(id)+TEXT("  ·  已在楼层图中标出"),2.);return;
        }
        // Stand just inside the door with a view down the room. Prefer the
        // aisle at the rear if it is clear, so the board is in front of us.
        const double x=r.b-(r.kind==nl::RoomUse::Reading?.956:r.laboratory()?1.023:.729);
        const nl::V choices[]={{x,r.center()+r.side()*r.depth()*.357},{x,r.center()},{x,r.center()-r.side()*r.depth()*.34},
            {r.door,r.side()*(School.hall+.659)},{(r.a+r.b)*.5,r.center()},{r.door,0.}};
        School.stand();School.between=-1;GuidedRoom=-1;
        for(auto pt:choices)if(School.canStand(pt)){School.pos=pt;break;}
        double goalY=r.center();
        if(r.kind==nl::RoomUse::Reading||r.kind==nl::RoomUse::Seminar)goalY-=r.side()*r.depth()*.124;
        School.facing=nl::turn(b.yaw+(nl::V{r.a+.410,goalY}-School.pos).yaw());
        School.smoothHeight=School.ground(School.pos);School.speed=0.;School.sync(*Sim);
        bFirst=true;ViewYaw=School.facing;ViewPitch=r.kind==nl::RoomUse::Forum?-.116:-.065;
        bViewSet=false;Open(ENLPage::Play);ToastTime=0;Scene.Sound(TEXT("step_alt"),.133*SoundVolume);return;
    }
}
void ANingliuMode::SchoolUpdate(double dt,nl::Commands cmd){
    const int old=School.level;
    School.walk(*Sim,dt,cmd);
    if(old!=School.level){
        GuidedRoom=-1;Lessons.Dirty=true;
        Note(FString::Printf(TEXT("%s    %d 楼"),*SchoolName(),School.shownLevel()),1.482);
    }
    if(GuidedRoom>=0&&School.here()==GuidedRoom){
        Note(FString(TEXT("已到达  ·  "))+RoomLabel(GuidedRoom),1.89);GuidedRoom=-1;
    }
}
void ANingliuMode::SchoolCamera(double dt){
    const bool sitting=School.seat>=0;
    const auto& b=School.building();
    const double a=ViewYaw-b.yaw;
    const auto front=nl::front(a),right=nl::right(a);
    const double h=School.smoothHeight;
    const auto* room=sitting?&School.rooms[School.chairs[School.seat].room]:nullptr;
    const double aimY=h+(!sitting?1.386:room->laboratory()?1.391:room->kind==nl::RoomUse::Seminar?1.238:1.184);
    const double distance=nl::clamp(Zoom*(sitting?1.79:2.334),1.01,3.78);
    const auto offset=right*(sitting?.287:.37)-front*(std::cos(ViewPitch)*distance);
    double endY=aimY-std::sin(ViewPitch)*distance+(sitting?.406:.118);
    double available=School.sight(School.pos,School.pos+offset,aimY,endY);
    bool tight=available*distance<(bTightCamera?1.294:1.102);
    bool first=bFirst||Page==ENLPage::Photo||tight;
    bTightCamera=tight;
    const auto forward=FVector(std::cos(ViewYaw)*std::cos(ViewPitch),std::sin(ViewYaw)*std::cos(ViewPitch),std::sin(ViewPitch));
    FVector eye,look;
    if(first){
        const double bounce=.013*std::sin(2.*Sim->cadence)*nl::clamp(School.speed/3.,0.,1.);
        double level=sitting?(Person.Gender?1.212:1.276):(Person.Gender?1.536:1.652);
        eye=FNLScene::World(b.world(School.pos+front*(sitting?.096:.027)),h+level+bounce);
        look=eye+forward*900.;
        if(!Action.posing()||Page==ENLPage::Photo)People[Person.Gender].Show(false);
    }else{
        auto target=FNLScene::World(b.world(School.pos+offset*available),nl::mix(aimY,endY,available));
        eye=target;
        if(bViewSet&&available>.995&&FVector::DistSquared(eye,SmoothEye)<150.*150.)
            eye=FMath::Lerp(SmoothEye,eye,1.-std::exp(-dt*26.));
        look=FNLScene::World(b.world(School.pos+right*(sitting?.284:.355)),aimY);
    }
    Scene.View(eye,look,Page==ENLPage::Photo?PhotoFov:first?(sitting?72.:84.):76.);
    SmoothEye=eye;bViewSet=true;
}
