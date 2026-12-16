#include "NingliuMode.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraActor.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"

FString ANingliuMode::Clock()const{
    int m=int(CurrentTime())%1440;return FString::Printf(TEXT("%02d:%02d"),m/60,m%60);
}
FString ANingliuMode::CollegeName()const{
    static const TCHAR* Names[]={TEXT("暂不选择"),TEXT("大气科学学院"),TEXT("应用气象学院"),TEXT("电子与信息工程学院"),TEXT("计算机学院"),TEXT("自动化学院"),TEXT("人工智能学院"),TEXT("商学院"),TEXT("雷丁学院"),TEXT("数学与统计学院")};
    return Names[FMath::Clamp(Person.College,0,9)];
}
FString ANingliuMode::AreaName()const{
    if(!Sim)return TEXT("南京 · 江北新区");
    if(bRide)return Train->target==1?TEXT("S8 线  /  卸甲甸"):TEXT("S8 线  /  信息工程大学");
    auto pos=Sim->focus();auto a=pos.p;
    if(pos.h>3.5&&(a-City.stations[0].p).len()<83)return TEXT("信息工程大学站");
    if((a-City.stations[1].p).len()<127)return TEXT("卸甲甸站");
    auto ground=City.ground(a,pos.h);
    if(ground.tunnel>=0)return TEXT("东中苑通道");
    if(ground.road>=0){
        const auto& n=City.roads[ground.road].name;
        if(!n.empty())return FString(UTF8_TO_TCHAR(n.c_str()));
    }
    double best=62;FString Near;
    for(const auto& q:City.labels){
        double len=(q.p-a).len();
        if(len<best){best=len;Near=FString(UTF8_TO_TCHAR(q.name.c_str()));}
    }
    if(!Near.IsEmpty())return Near;
    if(a.x>-1040||a.z<-148||a.z>1070||a.x<-3200)return TEXT("南京 · 江北新区");
    if(a.x>-1800+(a.z-210)*.38)return a.z>420?TEXT("龙山北路"):TEXT("东苑");
    return a.x<-2700?TEXT("西苑"):TEXT("中苑");
}
FString ANingliuMode::RouteHint()const{
    if(!Train)return FString();
    if(Train->target==1&&Train->phase==nl::S8::Waiting)return TEXT("卸甲甸  ·  可出站或换乘反向列车");
    if(Train->phase==nl::S8::Departing||Train->phase==nl::S8::Closing)return Train->direction==1?TEXT("下一站   卸甲甸"):TEXT("下一站   信息工程大学");
    if(Train->phase==nl::S8::Waiting)return TEXT("信息工程大学  ·  右侧车门已打开");
    if(Train->phase==nl::S8::DoorsOpening)return TEXT("列车到站  ·  请先下后上");
    return Train->target==1?TEXT("即将到达   卸甲甸"):TEXT("即将到达   信息工程大学");
}
FString ANingliuMode::Hint()const{
    if(!Sim||!Train)return FString();
    if(bRide){
        if(Train->canExit())return Train->target==0?TEXT("F   下车        G   继续乘坐        V   换视角"):TEXT("F   下车        R   换乘返回");
        if(Train->phase==nl::S8::Closing||Train->phase==nl::S8::DoorsOpening)return TEXT("车门开关中");
        return TEXT("鼠标   环顾车厢        V   换视角        空格   快进到站");
    }
    if(Sim->driving>=0){
        if(Sim->inWater)return TEXT("F   游上岸         R   恢复载具");
        if(Bikes.valid(Sim->driving)&&!Bikes.crossing(*Sim)&&!Bikes.onQuest()){
            const auto& pos=Sim->focus();
            if(std::abs(pos.h-.055)<.28)
                for(const auto& g:City.guards)if(g.inBay(pos.p))
                    return std::abs(Sim->cars[Sim->driving].speed)>1.25?TEXT("已到停车位   ·   空格   刹车"):
                        Bikes.hasPermit(Sim->driving)?TEXT("P   校内停车位      F   还车步行"):TEXT("P   校内停车位      F   停好自有车");
            if(Pin.IsSet&&Pin.ParkingPost>=0)return TEXT("沿路线到蓝色 P 区停车      S   倒车      M   地图");
        }
        if(GuardHere()>=0&&Bikes.valid(Sim->driving)){
            if(Sim->forcing)return TEXT("正在闯卡       A / D   转向       空格   刹车");
            if(Sim->escort>=0)return TEXT("已登记    W   推行通过       F   放下车");
            if(Bikes.canRush(*Sim,GuardHere(),bSandbox))return TEXT("E   查验       X   闯卡       F   下车");
            return TEXT("E   门岗查验       F   停车下车       S   倒车");
        }
        if(Bikes.pushing(*Sim))return TEXT("WASD   推行       F   放下车       M   返校路线");
        if(Bikes.valid(Sim->driving))return TEXT("F   停车下车      空格   刹车      K   电动车");
        return TEXT("F   下车       空格   手刹       V   换视角       H   鸣笛");
    }
    const auto& pass=Sim->metro;
    if(City.gateAt(Sim->player)>=0){
        const auto& g=City.gates[City.gateAt(Sim->player)];
        if(!pass.live()&&!g.allowed(g.nearest(g.across(Sim->player.p)),pass.inside()?1:-1))return TEXT("通行方向相反，请走中间宽通道");
        if(!pass.live()&&!pass.funded())return TEXT("C   打开交通卡       R   在卡内充值");
        if(pass.live())return pass.crossed?TEXT("请继续前行，闸门将自动关闭"):pass.phase==nl::MetroPass::Open?
            bAutoExit?TEXT("闸门已开，自动出站继续"):TEXT("闸门已开    W   向前通过"):TEXT("请稍候，留意闸机指示灯");
        if(bAutoExit&&pass.inside())return TEXT("自动出站已暂停      F   刷码继续      C   交通卡");
        return pass.inside()?TEXT("F   刷乘车码出站       C   交通卡"):TEXT("F   刷乘车码进站       C   交通卡");
    }
    if(pass.inside()&&StationPath<0&&!IsAtStation())return TEXT("沿楼梯上站台      R   返回站厅");
    if(GuardHere()>=0)return TEXT("E   咨询门岗保安      步行可直接通行");
    if(NearStory()&&QuestStep<3&&!bSandbox&&!Bikes.onQuest())return TEXT("F   和室友合影       K   电动车");
    const int cycle=Sim->closestCar();
    if(Bikes.valid(cycle)){
        if(cycle==nl::BikeFleet::own)return Bikes.stage==1?TEXT("F   取回自有电动车"):TEXT("F   使用自有车        K   电动车");
        if(Bikes.rented(cycle))return TEXT("有人正在骑这辆车       K   找其他车辆");
        if(cycle==Bikes.scanned)return Bikes.charge(cycle)>0?TEXT("F   解锁骑行       K   电动车"):TEXT("已扫码   电量 0%        K   换车");
        return TEXT("F   手机扫码       K   选择电动车");
    }
    if(StationPath>=0)return bAutoExit?TEXT("自动出站中       J / WASD   停止"):TEXT("J   自动出站        R   返回路标或换站台");
    if(IsAtStation()&&StationPath<0)return TEXT("F   乘车       R   切换站台");
    int id=Sim->closestCar();
    if(id>=0){
        auto t=Sim->cars[id].type;
        return t==nl::Type::Sedan?TEXT("F   驾驶轿车"):t==nl::Type::Shuttle?TEXT("F   驾驶校园小公交"):TEXT("F   骑电动车");
    }
    if(Sim->inWater)return TEXT("WASD   游动       空格   蹬水");
    return TEXT("Shift   跑步       空格   跳跃       K   电动车       M   地图");
}
void ANingliuMode::UpdateMission(){
    if(!Sim)return;
    Goal={};
    auto go=[&](nl::V pos,const TCHAR* Title,double h=.09){Goal={pos,FString(Title),h,true};};
    if(bRide){QuestLine=RouteHint();return;}
    auto f=Sim->focus();auto p=f.p;
    if(Pin.IsSet&&Pin.ParkingPost>=0&&(!Bikes.valid(Sim->driving)||Bikes.onQuest())){Pin={};RouteMode=-1;}
    if(TrackedBike>=0&&Pin.IsSet){
        if(!Bikes.valid(TrackedBike)||Bikes.rented(TrackedBike)){
            TrackedBike=-1;Pin={};Note(TEXT("刚才标记的车被别人骑走了，按 K 换一辆。"),4.);
        }else {
            Pin.Location=Sim->cars[TrackedBike].pose.p;
            if((Pin.Location-p).len()<1.9&&std::abs(f.h-Pin.Height)<1.5){Pin={};TrackedBike=-1;Note(TEXT("已找到电动车，按 F 使用。"));}
        }
    }
    const auto& pass=Sim->metro;
    if(!pass.inside()&&StationPath<0&&Sim->driving<0&&City.gateAt(f,4.75)>=0){
        QuestLine=pass.crossed?TEXT("行程已结束，沿通道前往出口"):TEXT("乘坐 S8 请在闸机前刷码进站");
        return;
    }
    if(pass.inside()&&StationPath<0&&pass.site>=0&&pass.site<2){
        const auto& platform=City.paths[pass.site?3:0];
        QuestLine=IsAtStation()?TEXT("按 F 上车，按 R 切换站台"):pass.site?TEXT("前往信息工程大学方向站台"):TEXT("前往卸甲甸方向站台");
        const auto& q=platform[f.h<7.6?6:0];
        go(q.p,pass.site?TEXT("信息工程大学方向"):TEXT("卸甲甸方向"),q.h);
        return;
    }
    if(Sim->returnBike>=0&&Sim->returnPost>=0){
        const auto& g=City.guards[Sim->returnPost];
        const auto& bike=Sim->cars[Sim->returnBike];
        const double lane=g.across(bike.home.p);
        go(g.center+g.out.cw()*lane-g.out*2.75,TEXT("校门内侧"));
        QuestLine=Sim->forcing?TEXT("强行进校  ·  通过当前门岗"):Sim->escort>=0?TEXT("已查验  ·  沿通道推行入校"):TEXT("校门挑战  ·  查验或强行进校");
        return;
    }
    if(Bikes.onQuest()&&StationPath<0){
        const bool beside=Sim->driving==nl::BikeFleet::own;
        const auto target=Bikes.goal(*Sim);
        if(!beside){
            go(target,Bikes.stage==1?TEXT("校外取车点"):TEXT("自有电动车"),Sim->cars[nl::BikeFleet::own].pose.h);
            QuestLine=Bikes.stage==1?TEXT("去校外取回被拖走的电动车"):TEXT("回到橙色电动车旁按 F");
        }else if(Bikes.stage==2){
            if(Sim->escort>=0){
                const auto& g=City.guards[Sim->escort];
                go(g.center-g.out*2.4,TEXT("门岗内侧"));QuestLine=Sim->forcing?TEXT("强行进校  ·  通过当前门岗"):TEXT("已登记，推过当前门岗");
            }else{
                go(target,TEXT("东苑南门"));QuestLine=TEXT("推到校门前，停稳后按 E 登记");
            }
        }else{
            go(target,TEXT("指定停车位"));
            QuestLine=(target-p).len()<=5.?TEXT("到车位了，停稳后按 F 下车"):TEXT("骑到指定停车位，停好后按 F");
        }
        return;
    }
    if(bSandbox&&StationPath<0){QuestLine=TEXT("自由漫游  ·  主线进度已保留");Goal=Pin;return;}
    if(StationPath>=0){
        auto& Path=City.paths[StationPath];
        if(OnRoute==0)OnRoute=1;
        if(!bAutoExit&&f.h<.8&&(p-Path.back().p).len()<4.8)StationPath=-1;
        else{
            for(int j=OnRoute;j<(int)Path.size();j++){
                if((p-Path[j].p).len()<(bAutoExit?.55:1.47)&&std::abs(f.h-Path[j].h)<1.28)OnRoute=j+1;
            }
            if(OnRoute>=(int)Path.size()||((p-Path[0].p).len()>103&&f.h<.8))StationPath=-1;
            else{
                const auto& q=Path[OnRoute];
                if(pass.inside()&&OnRoute>=8){
                    const auto& g=City.gates[StationPath/2*2];
                    QuestLine=pass.live()?TEXT("指示灯转绿后通过闸机"):TEXT("走到闸机前，按 F 刷码出站");
                    go(g.at(0.,-1.2),TEXT("出站闸机"),g.level);return;
                }else if(StationPath>=2){
                    QuestLine=pass.inside()?TEXT("坐过站了  ·  按 R 可换到返程站台"):TEXT("已验票，沿通道下楼到街面");
                    go(q.p,TEXT("卸甲甸站出口"),q.h);
                }else {
                    QuestLine=f.h>8.?TEXT("沿站台指示前往站厅"):TEXT("从 2 号口出站，前往东苑");
                    go(q.p,OnRoute<6?TEXT("站厅"):TEXT("2 号口"),q.h);
                }
            }
        }
    }
    if(StationPath<0){
        if(Page==ENLPage::Inspection)return;
        if(bAutoExit){bAutoExit=false;AutoLastIndex=-1;Note(TEXT("已到达街面，可以自由行动了。"));}
        if(bSandbox){QuestLine=TEXT("自由漫游  ·  主线进度已保留");Goal=Pin;return;}
        const bool east=p.x>-1790&&p.z>-140&&p.z<439&&City.inCampusAt(p,f.h);
        const bool northRoute=p.x>-1240&&p.z<312;
        if(!PassedGate&&east){
            PassedGate=northRoute?2:1;
            if(bTest)UE_LOG(LogTemp,Display,TEXT("N219 VERIFY crossed=%d x=%.2f z=%.2f"),PassedGate,p.x,p.z);
            if(QuestStep<3){QuestStep=2;Note(TEXT("室友群  ·  我们在气象楼南边广场，抬头就能看到雷达球。"),5.);Scene.Sound(TEXT("message"),SoundVolume*.42);}
        }
        if(QuestStep>=3){QuestLine=TEXT("第一天合影已完成  ·  随处逛逛吧");}
        else if((p-City.stations[1].p).len()<340){
            QuestLine=TEXT("回到卸甲甸站，换乘反向列车");
            go(City.paths[3].back().p,TEXT("卸甲甸站"));
        }else if(!PassedGate&&!east&&p.x>-1450){
            if(northRoute||(p.x>-1170&&p.z<401)){
                QuestLine=TEXT("沿六合大道北行，从九柱校门进校");
                if(p.z>186)go({-1083.2,165.8},TEXT("东苑大门"));
                else go({-1126.62,138.98},TEXT("九柱校门"));
            }else{
                QuestLine=TEXT("沿龙山北路向西，进入东苑南门");
                if(p.x>-1303)go({-1344.17,453.2},TEXT("龙山北路"));
                else go({-1351.76,402.05},TEXT("东苑南门"));
            }
        }else{
            QuestLine=LateForPhoto()?TEXT("室友还在气象楼南广场等你"):TEXT("17:30 前到气象楼南广场合影");
            if(p.x<-1780&&p.z<620&&p.z>-75)go({-1796.78,208.8},TEXT("东中苑通道"),-4.4);
            else if(p.x>-1454&&p.z<214)go({-1462.6,163.8},TEXT("沿主路过桥"));
            else if(p.x>-1440&&p.z>270)go({-1514.58,396.58},TEXT("转向气象楼"));
            else if(p.z>312&&p.x>-1610)go({-1529.78,315.46},TEXT("气象楼环岛"));
            else go({-1527.34,253.46},TEXT("室友合影"));
            if(NearStory()){QuestStep=2;QuestLine=Sim->driving>=0?TEXT("室友到了，先停车下车"):TEXT("室友都到了，按 F 合影");}
        }
    }
    if(Pin.IsSet&&StationPath<0&&!pass.inside()){
        Goal=Pin;
    }
}
void ANingliuMode::UpdateAudio(double Dt){
    if(bTest||Scene.bSilent)return;
    double v=SoundVolume;
    bool music=Page==ENLPage::Home||Page==ENLPage::Profile||(!bGameStarted&&Page==ENLPage::Help);
    bool live=Page==ENLPage::Play||Page==ENLPage::Photo;
    if(!music&&!live)v*=.24;
    double duck=AnnouncementTime>0?.4:1.;
    Scene.Loop(TEXT("music"),bMusic?v*(music?.67:bRide?.19:.055)*duck:0);
    Scene.Loop(TEXT("campus"),music?0:v*(bRide?.055:Sim->driving>=0?.29:.61)*(1.-Weather*.5));
    Scene.Loop(TEXT("rain"),music?0:v*.59*Weather*(bRide?.27:1.));
    Scene.Loop(TEXT("train"),!music&&bRide?v*(.15+Train->speed*.021)*duck:0,.68+Train->speed*.026);
    const int drive=Sim->driving;
    for(int j=0;j<3;j++){
        bool active=drive>=0&&int(Sim->cars[drive].type)==j&&!Sim->inWater&&!music&&!Bikes.pushing(*Sim);
        double rate=active?nl::clamp((j==0?.66:.7)+std::abs(Sim->cars[drive].speed)*(j==2?.074:.049),.64,j==0?2.1:1.82):1;
        Scene.Loop(j==0?TEXT("car"):j==1?TEXT("bus"):TEXT("bike"),active?v*.53:0.,rate);
    }
    if(!live)return;
    if(bRide&&Train->announcement){
        int id=Train->announcement;
        const TCHAR* Names[]={TEXT(""),TEXT("next"),TEXT("arrive"),TEXT("pass"),TEXT("xie"),TEXT("return"),TEXT("door"),TEXT("close")};
        Scene.Sound(Names[FMath::Clamp(id,1,7)],SoundVolume*(id>=6?.45:.81));
        if(id<=5)AnnouncementTime=id==2?6.89:id==1?6.2:3.72;
    }
    if(!bRide&&drive<0&&Sim->onFloor&&Sim->motion>.55){
        FootClock+=Dt*Sim->motion;
        if(FootClock>(Sim->motion>4?1.58:1.04)){
            FootClock=0;auto g=City.ground(Sim->player.p,Sim->player.h);
            Scene.Sound(Sim->inWater?TEXT("splash"):g.road<0&&!g.track&&!g.platform?TEXT("grass"):((SampleCount++)%2?TEXT("step"):TEXT("step_alt")),
                v*(Sim->inWater?.18:.31),.96+.082*FMath::FRand());
        }
    }
    if(Sim->enteredWater)Scene.Sound(TEXT("splash"),.72*v);
    if(Sim->impact>3.8&&ImpactDelay<=0){ImpactDelay=.62;Scene.Sound(TEXT("latch"),.55*v,.69);}
    int h=int(Sim->skytime/60);
    if(!bSandbox&&h!=LastHour&&h>6&&h<=21&&!bRide)Scene.Sound(TEXT("bell"),.27*v);
    LastHour=h;
}
void ANingliuMode::AdvanceGameplay(double delta,nl::Commands cmd){
    if(Page==ENLPage::Play){
        WorldTime+=delta;Train->tick(delta,bRide);
        double weather=bSandbox?(WeatherMode==1?0:WeatherMode==2?.39:WeatherMode==3?1.:.04):
            .12+.67*nl::ease((WorldTime-113)/46)*nl::ease((352-WorldTime)/104);
        TargetWeather=weather;
        Weather=nl::mix(Weather,TargetWeather,1.-std::exp(-(bSandbox?.8:.142)*delta));
        if(bRide)Sim->skytime=std::fmod(Sim->skytime+delta*Sim->clockRate,1440.);
        else {
            ExitAssist(delta,cmd);Bikes.before(*Sim,cmd);Sim->tick(delta,cmd,Weather);
            UpdateAccess();
            if(Sim->busBoundary&&(ToastTime<=0||!Toast.Contains(TEXT("校内"))))Note(TEXT("小公交仅在校内通行。按 F 下车可步行出校。"),4.);
        }
        Bikes.tick(*Sim,delta,bRide);BikeNotice();
        if(Seconds-LastSave>34&&!bSandbox)Save(false);
    }else if((Page==ENLPage::Bikes||Page==ENLPage::Scan)&&Sim->driving<0&&!bRide){
        Bikes.tick(*Sim,delta,false);BikeNotice();
        if(Page==ENLPage::Scan&&ScanEnd>0&&Seconds>=ScanEnd){
            ScanEnd=0;BikeResult(Bikes.scan(*Sim,ScanId,false));
        }
    }
}
void ANingliuMode::Tick(float DeltaSeconds){
    Super::Tick(DeltaSeconds);
    if(!bReady)return;
    const double delta=bFilm?1./FilmRate:nl::clamp(DeltaSeconds,.00001,.1);
    DeltaFrame=nl::mix(DeltaFrame,double(DeltaSeconds),.043);
    Seconds+=delta;PhaseSeconds+=delta;KeyDelay-=delta;ToastTime-=delta;AnnouncementTime-=delta;ImpactDelay-=delta;
    if(bPhotoDelay)FinishPhoto();
    if(bTest)AutomatedTest();
    nl::Commands cmd;if(!bPhotoDelay)ReadInput(delta,cmd);
    if(!bTest)AdvanceGameplay(delta,cmd);
    UpdateMission();RouteUpdate();
    UpdateVisuals(delta);UpdateCamera(delta);Interior.Tick(*this);UpdateAudio(delta);
    if(PC()&&PC()->GetViewTarget()!=Scene.Camera)PC()->SetViewTarget(Scene.Camera);
}

