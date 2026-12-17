#include "NingliuMode.h"
#include "CampusReadings.h"
#include "PeopleSweep.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraActor.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"

FString ANingliuMode::Clock() const {
    int m = int(CurrentTime()) % 1440;
    return FString::Printf(TEXT("%02d:%02d"), m / 60, m % 60);
}

FString ANingliuMode::CollegeName() const {
    static const TCHAR* Names[] = {TEXT("暂不选择"),           TEXT("大气科学学院"), TEXT("应用气象学院"),
                                   TEXT("电子与信息工程学院"), TEXT("计算机学院"),   TEXT("自动化学院"),
                                   TEXT("人工智能学院"),       TEXT("商学院"),       TEXT("雷丁学院"),
                                   TEXT("数学与统计学院")};
    return Names[FMath::Clamp(Person.College, 0, 9)];
}

FString ANingliuMode::AreaName() const {
    if (!Sim)
        return TEXT("南京 · 江北新区");
    if (School.social())
        return SchoolName();
    if (School.active())
        return FString::Printf(TEXT("%s  /  %d 楼"), *SchoolName(), School.shownLevel());
    if (Line.state.aboard)
        return TEXT("E1  /  东苑环线");
    if (bRide)
        return Train->target == 1 ? TEXT("S8 线  /  卸甲甸") : TEXT("S8 线  /  信息工程大学");
    auto pos = Sim->focus();
    auto a = pos.p;
    const auto localOval = nl::TrackTrial::local(a);
    if (nl::TrackTrial::locate(a).radius <= 49.0 ||
        (localOval.x >= -57.0 && localOval.x <= -47.0 && std::abs(localOval.z) < 71.0))
        return localOval.x < -48.4 ? TEXT("主田径场 · 西看台") : TEXT("中苑主田径场");
    if (const int id = nl::feng::index(pos); id >= 0)
        return FString::Printf(TEXT("风云赛场 · %02d 号场"), id + 1);
    if ((a - nl::feng::entrance().p).len() < 11.0)
        return TEXT("风云赛场 · 南侧台阶");
    const auto fy = nl::feng::local(a);
    if (std::abs(fy.x) < 54.0 && fy.z >= -102.0 && fy.z < 58.0 && pos.h > 2.8)
        return TEXT("风云赛场");
    const int hall = nl::hall::section(pos);
    if (hall >= 0) {
        static const TCHAR* Names[] = {TEXT("东苑体育馆 · 主馆"), TEXT("东苑体育馆 · 看台"),
                                       TEXT("东苑体育馆 · 门厅"), TEXT("东苑体育馆 · 连廊"),
                                       TEXT("东苑体育馆 · 训练馆")};
        return Names[hall];
    }
    if (pos.h > 3.5 && (a - City.stations[0].p).len() < 83)
        return TEXT("信息工程大学站");
    if ((a - City.stations[1].p).len() < 127)
        return TEXT("卸甲甸站");
    auto ground = City.ground(a, pos.h);
    if (ground.tunnel >= 0) {
        const auto& passage = City.cuts[ground.tunnel];
        if (passage.stairs())
            return TEXT("文畅人行通道");
        if (passage.bent())
            return TEXT("文畅隧道");
        return ground.tunnel == 0 ? TEXT("文达地下通道") : TEXT("东中苑北通道");
    }
    if (ground.road >= 0) {
        const auto& n = City.roads[ground.road].name;
        if (!n.empty())
            return FString(UTF8_TO_TCHAR(n.c_str()));
    }
    double best = 62;
    FString Near;
    for (const auto& q : City.labels) {
        double len = (q.p - a).len();
        if (len < best) {
            best = len;
            Near = FString(UTF8_TO_TCHAR(q.name.c_str()));
        }
    }
    if (!Near.IsEmpty())
        return Near;
    if (a.x > -1040 || a.z < -148 || a.z > 1070 || a.x < -3200)
        return TEXT("南京 · 江北新区");
    if (a.x > -1800 + (a.z - 210) * 0.38)
        return a.z > 420 ? TEXT("龙山北路") : TEXT("东苑");
    return a.x < -2700 ? TEXT("西苑") : TEXT("中苑");
}

FString ANingliuMode::RouteHint() const {
    if (!Train)
        return FString();
    if (Train->target == 1 && Train->phase == nl::S8::Waiting)
        return TEXT("卸甲甸  ·  可出站或换乘反向列车");
    if (Train->phase == nl::S8::Departing || Train->phase == nl::S8::Closing)
        return Train->direction == 1 ? TEXT("下一站   卸甲甸") : TEXT("下一站   信息工程大学");
    if (Train->phase == nl::S8::Waiting)
        return TEXT("信息工程大学  ·  右侧车门已打开");
    if (Train->phase == nl::S8::DoorsOpening)
        return TEXT("列车到站  ·  请先下后上");
    return Train->target == 1 ? TEXT("即将到达   卸甲甸") : TEXT("即将到达   信息工程大学");
}

FString ANingliuMode::Hint() const {
    if (!Sim || !Train)
        return FString();
    if (Sim->traversal.active())
        return Sim->traversal.kind == nl::TraversalKind::Climb ? TEXT("攀爬中    ·    正在寻找落脚点")
                                                               : TEXT("翻越中");
    if (Sim->traversal.notice > 0.0) {
        using T = nl::TraversalFailure;
        switch (Sim->traversal.failure) {
            case T::Headroom:
                return TEXT("上方空间不足");
            case T::Landing:
                return TEXT("另一侧没有稳固的落脚点");
            case T::TooHigh:
                return TEXT("边缘太高，够不到");
            case T::TooFar:
                return TEXT("离边缘太远，再靠近一点");
            case T::Busy:
                return TEXT("等当前动作结束后再试");
            case T::Blocked:
                return TEXT("去路被挡住，换个位置试试");
            default:
                break;
        }
    }
    if (Sim->posture.active()) {
        if (Sim->posture.mode() == 2)
            return TEXT("WASD   匍匐      V   贴地视角      P   人像");
        if (Sim->posture.mode() == 1)
            return TEXT("WASD   蹲走      V   切换视角      P   人像");
        return TEXT("P   人像拍照       WASD   结束动作");
    }
    if (Action.drill.active())
        return Action.drill.over() ? TEXT("Enter   再练一次       U   结束")
                                   : TEXT("左键  出拳      右键  防守      右键 + 空格  闪避      U  结束");
    if (Action.posing() && bSandbox)
        return TEXT("左键  连击      右键  防守      按住右键 + 空格  闪避");
    if (!bRide && !Flight.flying && Sim->driving < 0 && !School.active() && nl::feng::floor(Sim->player))
        return TEXT("H   投篮练习       面向另一侧可换篮筐       V   切换视角");
    if (!bRide && !Flight.flying && Sim->driving < 0 && !School.active() && nl::hall::floor(Sim->player))
        return bSandbox ? TEXT("H   投篮练习       U   徒手陪练       Q   漫游面板")
                        : TEXT("H   投篮练习       V   切换视角");
    if (School.active())
        return SchoolHint();
    if (Bikes.toss.active())
        return Bikes.toss.released ? TEXT("落地后步行进校，再按 F 取车")
                                   : TEXT("按住 G 蓄力      松开抛车      右键取消");
    if (Sim->slipping)
        return TEXT("正在过门      A / D  转向      空格  刹车");
    if (!Flight.flying && !bRide && Bikes.mayToss(*Sim)) {
        const auto id = Sim->driving < 0 ? nl::BikeFleet::own : Sim->driving;
        if (City.nearFence(Sim->cars[id].pose.p, 3.15, Sim->cars[id].pose.h))
            return TEXT("按住 G 抬车，蓄满松开      F  上下车");
    }
    if (Bikes.returning(*Sim) && Sim->escort < 0 && !Flight.flying) {
        if (Bikes.timingPost(*Sim) >= 0)
            return bSandbox ? TEXT("Shift + X  抓时机      X  直接闯卡      E  查验")
                            : TEXT("X  趁机过门      E  查验      J  改走围墙");
        return Bikes.wallRoute ? TEXT("WASD  推行      按住 G 抛车      J  改走校门")
                               : TEXT("WASD  推行      J  找围墙      F  放下车");
    }
    const int door = SchoolDoor();
    if (door >= 0)
        return FString(TEXT("F   进入")) + SchoolName(door) + TEXT("        Y   室内导览");
    if (Flight.flying)
        return TEXT("空格 / Ctrl    升降      Shift    加速      滚轮    调速      Z    落地");
    if (bRide) {
        if (Train->canExit())
            return Train->target == 0 ? TEXT("F   下车        G   继续乘坐        V   换视角")
                                      : TEXT("F   下车        R   换乘返回");
        if (Train->phase == nl::S8::Closing || Train->phase == nl::S8::DoorsOpening)
            return TEXT("车门开关中");
        return TEXT("鼠标   环顾车厢        V   换视角        空格   快进到站");
    }
    if (Sim->driving >= 0) {
        if (Sim->inWater)
            return TEXT("F   游上岸         R   恢复载具");
        if (HasTransfer() && Sim->cars[Sim->driving].type == nl::Type::Shuttle)
            return AtStop() ? TEXT("已到换乘点   ·   停稳后按 F 步行")
                            : TEXT("沿路线驶向换乘点     M   查看步行段");
        if (Bikes.valid(Sim->driving) && !Bikes.crossing(*Sim) && !TrackingRecovery()) {
            const auto& pos = Sim->focus();
            if (std::abs(pos.h - 0.055) < 0.28)
                for (const auto& g : City.guards)
                    if (g.inBay(pos.p))
                        return std::abs(Sim->cars[Sim->driving].speed) > 1.25
                                   ? TEXT("已到停车位   ·   空格   刹车")
                               : Bikes.hasPermit(Sim->driving) ? TEXT("P   校内停车位      F   还车步行")
                                                               : TEXT("P   校内停车位      F   停好自有车");
            if ((Pin.IsSet && Pin.ParkingPost >= 0) || HasTransfer())
                return TEXT("沿路线到蓝色 P 区停车      S   倒车      M   地图");
        }
        if (GuardHere() >= 0 && Bikes.valid(Sim->driving)) {
            if (Sim->forcing)
                return TEXT("正在闯卡       A / D   转向       空格   刹车");
            if (Sim->escort >= 0)
                return TEXT("已登记    W   推行通过       F   放下车");
            if (Bikes.canRush(*Sim, GuardHere(), bSandbox))
                return TEXT("E   查验       X   闯卡       F   下车");
            return TEXT("E   门岗查验       F   停车下车       S   倒车");
        }
        if (Bikes.pushing(*Sim))
            return TEXT("WASD   推行       F   放下车       M   返校路线");
        if (Bikes.valid(Sim->driving))
            return TEXT("F   停车下车      空格   刹车      K   电动车");
        return TEXT("F   下车       空格   手刹       V   换视角       H   鸣笛");
    }
    const auto& pass = Sim->metro;
    if (City.gateAt(Sim->player) >= 0) {
        if (bSandbox)
            return TEXT("自动开闸  ·  双向免票       F   体验刷码       C   交通卡");
        const auto& g = City.gates[City.gateAt(Sim->player)];
        if (!pass.live() && !g.allowed(g.nearest(g.across(Sim->player.p)), pass.inside() ? 1 : -1))
            return TEXT("通行方向相反，请走中间宽通道");
        if (!pass.live() && !pass.funded())
            return TEXT("C   打开交通卡       R   在卡内充值");
        if (pass.live())
            return pass.crossed ? TEXT("请继续前行，闸门将自动关闭")
                   : pass.phase == nl::MetroPass::Open
                       ? bAutoExit ? TEXT("闸门已开，自动出站继续") : TEXT("闸门已开    W   向前通过")
                       : TEXT("请稍候，留意闸机指示灯");
        if (bAutoExit && pass.inside())
            return TEXT("自动出站已暂停      F   刷码继续      C   交通卡");
        return pass.inside() ? TEXT("F   刷乘车码出站       C   交通卡")
                             : TEXT("F   刷乘车码进站       C   交通卡");
    }
    if (pass.inside() && StationPath < 0 && !IsAtStation())
        return TEXT("沿楼梯上站台      R   返回站厅");
    if (GuardHere() >= 0)
        return TEXT("E   咨询门岗保安      步行可直接通行");
    const int cycle = Bikes.interactionTarget(*Sim, TrackedBike);
    if (CanMeetFriends() && StoryLive() && Edition.beat == nl::story::Beat::Reunion)
        return TEXT("F   送出四份创刊号        B   翻看校样");
    if (CanMeetFriends() && (QuestStep < 3 || cycle < 0))
        return QuestStep < 3 ? TEXT("F   和室友合影       K   电动车")
                             : TEXT("F   重拍室友合影       K   电动车");
    if (Bikes.valid(cycle)) {
        if (cycle == nl::BikeFleet::own)
            return Bikes.stage == 1 ? TEXT("F   取回自有电动车") : TEXT("F   使用自有车        K   电动车");
        if (Bikes.rented(cycle))
            return TEXT("有人正在骑这辆车       K   找其他车辆");
        if (bSandbox)
            return TEXT("F   骑共享电动车      Z   飞行      Q   漫游面板");
        if (cycle == Bikes.scanned)
            return Bikes.charge(cycle) > 0 ? TEXT("F   解锁骑行       K   电动车")
                                           : TEXT("已扫码   电量 0%        K   换车");
        return TEXT("F   手机扫码       K   选择电动车");
    }
    if (StationPath >= 0)
        return bAutoExit ? TEXT("自动出站中       J / WASD   停止")
                         : TEXT("J   自动出站        R   返回路标或换站台");
    if (IsAtStation() && StationPath < 0)
        return TEXT("F   乘车       R   切换站台");
    const int id = cycle;
    if (id >= 0) {
        auto t = Sim->cars[id].type;
        return t == nl::Type::Sedan     ? TEXT("F   驾驶轿车")
               : t == nl::Type::Shuttle ? TEXT("F   驾驶校园小公交")
                                        : TEXT("F   骑电动车");
    }
    if (Sim->inWater)
        return TEXT("WASD   游动       空格   蹬水");
    if (const auto* stop = nl::readings::nearPoint(Sim->player))
        return FString(TEXT("F   ")) + UTF8_TO_TCHAR(stop->prompt) + TEXT("       V   切换视角");
    if (bSandbox)
        return TEXT("Q   漫游面板       Z   飞行       K   电动车       M   传送");
    return TEXT("Shift   跑步       空格   跳跃       K   电动车       M   地图");
}

void ANingliuMode::UpdateMission() {
    if (!Sim)
        return;
    Goal = {};
    auto go = [&](nl::V pos, const TCHAR* Title, double h = 0.09) {
        Goal = {pos, FString(Title), h, true};
    };
    if (School.active()) {
        QuestLine = RoomLabel(School.here());
        return;
    }
    if (bRide) {
        QuestLine = RouteHint();
        return;
    }
    if (Line.state.aboard) {
        const int stop = Line.state.requested ? Line.state.exitStop : Line.nextStop();
        QuestLine = FString(Line.state.requested ? TEXT("预约下车  ·  ") : TEXT("下一站  ·  ")) +
                    UTF8_TO_TCHAR(Line.stops[stop].name);
        return;
    }
    auto f = Sim->focus();
    auto p = f.p;
    if (!Bikes.onQuest() || Sim->driving == nl::BikeFleet::own)
        bReturnLater = false;
    if (Pin.IsSet && Pin.ParkingPost >= 0 && (!Bikes.valid(Sim->driving) || TrackingRecovery()))
        ResumeWalk();
    if (TrackedBike >= 0 && Pin.IsSet) {
        if (!Bikes.selectable(*Sim, TrackedBike)) {
            const bool flat = Bikes.knownEmpty(TrackedBike);
            ClearPin();
            if (Page != ENLPage::Scan)
                Note(flat ? TEXT("这辆车没电了，按 K 换一辆。") : TEXT("标记的车暂时不可用，按 K 换一辆。"),
                     3.5);
        } else {
            const auto& bike = Sim->cars[TrackedBike].pose;
            Pin.Location = bike.p;
            Pin.Height = bike.h;
            const bool found = Sim->driving < 0 && Bikes.canInteract(*Sim, TrackedBike);
            if (found && !bFoundBike && Page == ENLPage::Play && !CanMeetFriends())
                Note(TEXT("已找到标记的电动车，按 F 使用。"));
            bFoundBike = found;
        }
    }
    const auto& pass = Sim->metro;
    if (bSandbox && (Flight.flying || (StationPath < 0 && Sim->returnBike < 0 && !Bikes.onQuest()))) {
        QuestLine = Pin.IsSet                   ? Pin.Label
                    : Flight.flying             ? TEXT("自由飞行  ·  Q 漫游面板")
                    : Sim->forcing              ? TEXT("正在冲过门岗")
                    : GuardHere() >= 0          ? TEXT("双向通行  ·  可自愿查验")
                    : City.gateAt(f, 4.75) >= 0 ? TEXT("闸机自动开放  ·  全线免票")
                                                : TEXT("Q 漫游面板  ·  Z 自由飞行");
        Goal = Pin;
        return;
    }
    if (!pass.inside() && StationPath < 0 && Sim->driving < 0 && City.gateAt(f, 4.75) >= 0) {
        QuestLine = pass.crossed ? TEXT("行程已结束，沿通道前往出口") : TEXT("乘坐 S8 请在闸机前刷码进站");
        return;
    }
    if (pass.inside() && StationPath < 0 && pass.site >= 0 && pass.site < 2) {
        const auto& platform = City.paths[pass.site ? 3 : 0];
        QuestLine = IsAtStation() ? TEXT("按 F 上车，按 R 切换站台")
                    : pass.site   ? TEXT("前往信息工程大学方向站台")
                                  : TEXT("前往卸甲甸方向站台");
        const auto& q = platform[f.h < 7.6 ? 6 : 0];
        go(q.p, pass.site ? TEXT("信息工程大学方向") : TEXT("卸甲甸方向"), q.h);
        return;
    }
    if (Sim->returnBike >= 0 && Sim->returnPost >= 0) {
        const auto& g = City.guards[Sim->returnPost];
        const auto& bike = Sim->cars[Sim->returnBike];
        const double lane = g.across(bike.home.p);
        go(g.center + g.out.cw() * lane - g.out * 2.75, TEXT("校门内侧"));
        QuestLine = Sim->forcing       ? TEXT("强行进校  ·  通过当前门岗")
                    : Sim->escort >= 0 ? TEXT("已查验  ·  沿通道推行入校")
                                       : TEXT("校门挑战  ·  可直接骑入或按 X 冲刺");
        return;
    }
    if (Bikes.toss.active()) {
        QuestLine = Bikes.toss.released ? TEXT("车过墙，人走门") : TEXT("松开 G 把车抛过围墙");
        return;
    }
    if (TrackingRecovery() && StationPath < 0) {
        const bool beside = Sim->driving == nl::BikeFleet::own;
        const auto target = Bikes.goal(*Sim);
        if (!beside) {
            go(target, Bikes.stage == 1 ? TEXT("校外取车点") : TEXT("自有电动车"),
               Sim->cars[nl::BikeFleet::own].pose.h);
            QuestLine = Bikes.stage == 1 ? TEXT("去校外取回被拖走的电动车")
                        : Bikes.stage == 3 && !City.inCampusAt(p, Sim->focus().h)
                            ? TEXT("绕到校门步行进校，再去取车")
                            : TEXT("回到橙色电动车旁按 F");
        } else if (Bikes.stage == 2) {
            if (Sim->escort >= 0) {
                const auto& g = City.guards[Sim->escort];
                go(g.center - g.out * 2.4, TEXT("门岗内侧"));
                QuestLine = Sim->slipping  ? TEXT("正在进校，推过门岗")
                            : Sim->forcing ? TEXT("强行进校  ·  通过当前门岗")
                                           : TEXT("已登记，推过当前门岗");
            } else {
                const int post = Bikes.timingPost(*Sim);
                if (Bikes.wallRoute) {
                    go(target, TEXT("围墙外侧"), Bikes.wallGoal.h);
                    QuestLine = TEXT("推到围墙边，按住 G 蓄力");
                } else if (post >= 0) {
                    const auto& g = City.guards[post];
                    go(g.center - g.out * 1.55, TEXT("门岗内侧"));
                    QuestLine = TEXT("观察保安，等他转身");
                } else {
                    go(target, TEXT("东苑南门"));
                    QuestLine = TEXT("推到门岗等时机，或按 J 找围墙");
                }
            }
        } else {
            go(target, TEXT("指定停车位"));
            QuestLine = (target - p).len() <= 5.0 ? TEXT("到车位了，停稳后按 F 下车")
                                                  : TEXT("骑到指定停车位，停好后按 F");
        }
        return;
    }
    if (bSandbox && StationPath < 0) {
        QuestLine = TEXT("自由漫游  ·  主线进度已保留");
        Goal = Pin;
        return;
    }
    if (StationPath >= 0) {
        auto& Path = City.paths[StationPath];
        if (OnRoute == 0)
            OnRoute = 1;
        if (!bAutoExit && f.h < 0.8 && (p - Path.back().p).len() < 4.8)
            StationPath = -1;
        else {
            for (int j = OnRoute; j < (int)Path.size(); j++) {
                if ((p - Path[j].p).len() < (bAutoExit ? 0.55 : 1.47) && std::abs(f.h - Path[j].h) < 1.28)
                    OnRoute = j + 1;
            }
            if (OnRoute >= (int)Path.size() || ((p - Path[0].p).len() > 103 && f.h < 0.8))
                StationPath = -1;
            else {
                const auto& q = Path[OnRoute];
                if (bSandbox) {
                    QuestLine = bAutoExit ? TEXT("自动出站  ·  全线免票")
                                          : TEXT("J 自动出站  ·  Z 起飞  ·  Q 漫游面板");
                    go(q.p, StationPath < 2 ? TEXT("2 号口") : TEXT("卸甲甸站出口"), q.h);
                } else if (pass.inside() && OnRoute >= 8) {
                    const auto& g = City.gates[StationPath / 2 * 2];
                    QuestLine = pass.live() ? TEXT("指示灯转绿后通过闸机") : TEXT("走到闸机前，按 F 刷码出站");
                    go(g.at(0.0, -1.2), TEXT("出站闸机"), g.level);
                    return;
                } else if (StationPath >= 2) {
                    QuestLine = pass.inside() ? TEXT("坐过站了  ·  按 R 可换到返程站台")
                                              : TEXT("已验票，沿通道下楼到街面");
                    go(q.p, TEXT("卸甲甸站出口"), q.h);
                } else {
                    QuestLine = f.h > 8.0 ? TEXT("沿站台指示前往站厅") : TEXT("从 2 号口出站，前往东苑");
                    go(q.p, OnRoute < 6 ? TEXT("站厅") : TEXT("2 号口"), q.h);
                }
            }
        }
    }
    if (StationPath < 0) {
        if (Page == ENLPage::Inspection)
            return;
        if (bAutoExit) {
            bAutoExit = false;
            AutoLastIndex = -1;
            Note(TEXT("已到达街面，可以自由行动了。"));
        }
        if (bSandbox) {
            QuestLine = TEXT("自由漫游  ·  主线进度已保留");
            Goal = Pin;
            return;
        }
        const bool east = p.x > -1790 && p.z > -140 && p.z < 439 && City.inCampusAt(p, f.h);
        const bool northRoute = p.x > -1240 && p.z < 312;
        if (!PassedGate && east) {
            PassedGate = northRoute ? 2 : 1;
            if (bTest)
                UE_LOG(LogTemp, Display, TEXT("N219 VERIFY crossed=%d x=%.2f z=%.2f"), PassedGate, p.x, p.z);
            if (QuestStep < 3) {
                QuestStep = 2;
                Note(TEXT("室友群  ·  我们在气象楼南边广场，抬头就能看到雷达球。"), 5.0);
                Scene.Sound(TEXT("message"), SoundVolume * 0.42);
            }
        }
        if (QuestStep >= 3) {
            QuestLine = StoryTask();
            Goal = StoryGoal();
        } else if ((p - City.stations[1].p).len() < 340) {
            QuestLine = TEXT("回到卸甲甸站，换乘反向列车");
            go(City.paths[3].back().p, TEXT("卸甲甸站"));
        } else if (!PassedGate && !east && p.x > -1450) {
            if (northRoute || (p.x > -1170 && p.z < 401)) {
                QuestLine = TEXT("沿六合大道北行，从九柱校门进校");
                if (p.z > 186)
                    go({-1083.2, 165.8}, TEXT("东苑大门"));
                else
                    go({-1126.62, 138.98}, TEXT("九柱校门"));
            } else {
                QuestLine = TEXT("沿龙山北路向西，进入东苑南门");
                if (p.x > -1303)
                    go({-1344.17, 453.2}, TEXT("龙山北路"));
                else
                    go({-1351.76, 402.05}, TEXT("东苑南门"));
            }
        } else {
            QuestLine = LateForPhoto() ? TEXT("室友还在气象楼南广场等你") : TEXT("17:30 前到气象楼南广场合影");
            if (p.x < -1753 && p.x > -2250 && p.z > 330 && p.z < 560 && City.cuts.size() >= 4 &&
                City.cuts[2].stairs()) {
                const auto& c = City.cuts[Sim->driving >= 0 ? 3 : 2];
                go(c.at(c.end() + 0.83), c.stairs() ? TEXT("经文畅楼梯往东苑") : TEXT("沿文畅隧道往东苑"));
            } else if (p.x < -1780 && p.z < 620 && p.z > -75)
                go({-1796.78, 208.8}, TEXT("文达地下通道"), -4.4);
            else if (p.x > -1454 && p.z < 214)
                go({-1462.6, 163.8}, TEXT("沿主路过桥"));
            else if (p.x > -1440 && p.z > 270)
                go({-1514.58, 396.58}, TEXT("转向气象楼"));
            else if (p.z > 312 && p.x > -1610)
                go({-1529.78, 315.46}, TEXT("气象楼环岛"));
            else
                go({-1527.34, 253.46}, TEXT("室友合影"));
            if (NearStory()) {
                QuestStep = 2;
                QuestLine = Sim->driving >= 0 ? TEXT("室友到了，先停车下车") : TEXT("室友都到了，按 F 合影");
            }
        }
    }
    if (Pin.IsSet && StationPath < 0 && !pass.inside()) {
        Goal = Pin;
        if (TrackedBike >= 0)
            QuestLine = bFoundBike ? TEXT("车就在旁边，按 F 使用") : TEXT("找车  ·  ") + Pin.Label;
        else if (Pin.ParkingPost < 0)
            QuestLine = TEXT("前往") + Pin.Label;
    }
}

void ANingliuMode::UpdateAudio(double Dt) {
    if ((bTest && !bAudioCheck && !bBreakFilm && !bTrailer) || Scene.bSilent)
        return;
    double v = SoundVolume;
    const bool music =
        Page == ENLPage::Home || Page == ENLPage::Profile || (!bGameStarted && Page == ENLPage::Help);
    const bool running = Page == ENLPage::Play;
    const bool aboard = bRide && bGameStarted && !music && v > 0.001;
    const int id = Train->announcement;
    if (Page != ENLPage::Help)
        Train->announcement = 0;
    Scene.SyncRail(aboard, running);
    if (!aboard)
        AnnouncementTime = 0.0;
    else if (running) {
        AnnouncementTime = std::max(0.0, AnnouncementTime - Dt);
        if (id >= 1 && id <= 7) {
            const TCHAR* Names[] = {TEXT(""),    TEXT("next"),   TEXT("arrive"), TEXT("pass"),
                                    TEXT("xie"), TEXT("return"), TEXT("door"),   TEXT("close")};
            double duration = Scene.Sound(Names[id], v * (id >= 6 ? 0.45 : 0.81));
            if (id <= 5)
                AnnouncementTime = duration;
        }
    }
    if (!music && !running && Page != ENLPage::Photo)
        v *= 0.24;
    const double duck = AnnouncementTime > 0 ? 0.4 : 1.0;
    Scene.Loop(TEXT("music"), bMusic ? v * (music ? 0.67 : bRide ? 0.19 : 0.055) * duck : 0);
    const bool sheltered = Record.inside() || School.active() || City.covered(Sim->focus());
    Scene.Loop(TEXT("campus"), music ? 0
                                     : v *
                                           (bRide               ? 0.055
                                            : Line.state.aboard ? 0.185
                                            : sheltered         ? 0.139
                                            : Sim->driving >= 0 ? 0.29
                                                                : 0.61) *
                                           (1.0 - Weather * 0.5));
    Scene.Loop(TEXT("rain"), music ? 0
                                   : v * 0.59 * Weather *
                                         (bRide               ? 0.27
                                          : Line.state.aboard ? 0.39
                                          : sheltered         ? 0.29
                                                              : 1.0));
    Scene.Loop(TEXT("train"), running && bRide ? v * (0.15 + Train->speed * 0.021) * duck : 0,
               0.68 + Train->speed * 0.026);
    const int drive = Sim->driving;
    const bool walkingBike = drive >= 0 && Bikes.pushing(*Sim);
    for (int j = 0; j < 3; j++) {
        if (j == 1 && Line.state.aboard) {
            Scene.Loop(TEXT("bus"), running ? v * (0.137 + std::min(0.211, Line.speed() * 0.026)) : 0.0,
                       0.7 + Line.speed() * 0.049);
            continue;
        }
        const bool active =
            drive >= 0 && int(Sim->cars[drive].type) == j && !Sim->inWater && running && !walkingBike;
        const double rate =
            active
                ? nl::clamp((j == 0 ? 0.66 : 0.7) + std::abs(Sim->cars[drive].speed) * (j == 2 ? 0.074 : 0.049),
                            0.64, j == 0 ? 2.1 : 1.82)
                : 1;
        Scene.Loop(j == 0 ? TEXT("car") : j == 1 ? TEXT("bus") : TEXT("bike"), active ? v * 0.53 : 0.0, rate);
    }
    if (!running) {
        Foot.reset();
        return;
    }
    using Step = nl::StepClock::Mode;
    Step kind = Step::Rest;
    double phase = Sim->cadence;
    if (Record.inside()) {
        if (Record.speed > 0.3) {
            phase = Record.gait;
            kind = Step::Office;
        }
    } else if (!bRide && !Line.state.aboard && !Flight.flying) {
        if (walkingBike && std::abs(Sim->cars[drive].speed) > 0.26) {
            phase = Sim->cars[drive].spin * 0.245 * nl::tau / 1.55;
            kind = Step::Push;
        } else if (drive < 0 && Sim->motion > 0.33) {
            if (Sim->inWater)
                kind = Step::Wade;
            else if (Sim->posture.mode() == 2)
                kind = Step::Crawl;
            else if (Sim->posture.mode() == 1)
                kind = Step::Crouch;
            else if (Sim->onFloor)
                kind = School.active() ? Step::Indoor : Step::Walk;
        }
    }
    if (Foot.contact(kind, phase)) {
        const auto floor = City.ground(Sim->focus().p, Sim->focus().h);
        const bool turf = (kind == Step::Walk || kind == Step::Push) && floor.road < 0 && !floor.track &&
                          !floor.platform && !nl::CourtPlay::available(Sim->focus()) && floor.h < 0.15;
        const TCHAR* cue = kind == Step::Wade ? TEXT("splash")
                           : (turf || kind == Step::Crawl)
                               ? TEXT("grass")
                               : ((SampleCount++) % 2 ? TEXT("step") : TEXT("step_alt"));
        const double gain = kind == Step::Crawl                            ? 0.088
                            : kind == Step::Crouch                         ? 0.142
                            : (kind == Step::Wade || kind == Step::Office) ? 0.18
                                                                           : 0.31;
        const double rate = kind == Step::Crawl ? 0.826 : kind == Step::Crouch ? 0.944 : 1.0;
        Scene.Sound(cue, v * gain, bAudioCheck ? 1.0 : rate * (0.96 + 0.082 * FMath::FRand()));
        if (bAudioCheck)
            UE_LOG(LogTemp, Display, TEXT("AUDIO SYNC %d %s phase %.5f"), TestFrame, cue, phase);
    }
    if (Record.inside())
        return;
    if (Sim->enteredWater) {
        Sim->enteredWater = false;
        Scene.Sound(TEXT("splash"), 0.72 * v);
    }
    int h = int(Sim->skytime / 60);
    if (!bSandbox && h != LastHour && h > 6 && h <= 21 && !bRide)
        Scene.Sound(TEXT("bell"), 0.27 * v);
    LastHour = h;
}

void ANingliuMode::AdvanceGameplay(double delta, nl::Commands cmd) {
    if (Page == ENLPage::Photo && !bPhotoDelay && Sim && Sim->posture.active())
        Sim->posture.advance(delta);
    if (Page == ENLPage::Play) {
        AdvanceResponse(delta);
        if (Track.active() && Record.pending())
            Track.cancel();
        if (Sports.active() && Record.pending())
            Sports.stop();
        if (Record.pending()) {
            Bump.reset();
            const bool meeting = Record.inside();
            if (!meeting) {
                Action.swingCue = Action.impactCue = Action.guardCue = false;
                Action.after(*Sim, School, Record, delta);
            }
            const auto* call = Response.last();
            if (meeting || !call || call->age >= call->duration + 0.52)
                Record.step(delta, cmd);
            if (!meeting && Record.inside()) {
                Response.clear();
                Action.stop();
                bViewSet = false;
                Scene.Sound(TEXT("message"), 0.36 * SoundVolume);
                Save(false);
            }
            return;
        }
        WorldTime += delta;
        Train->tick(delta, bRide);
        const bool wasPassenger = Line.state.aboard;
        if (wasPassenger || Line.state.waiting >= 0) {
            if (!wasPassenger && (nl::busui::context(*this).stop < 0 || Action.posing())) {
                Line.cancel();
                Line.tick(delta, false, Sim.Get());
                BusEventResult(nl::CampusBus::Event::LeftQueue);
            } else {
                const auto prev = Line.pose();
                const auto event = Line.advance(delta, Sim->player, false, Sim.Get());
                if (wasPassenger && Line.state.aboard)
                    ViewYaw = nl::turn(ViewYaw + nl::turn(Line.pose().ang - prev.ang));
                BusEventResult(event);
            }
        } else
            Line.tick(delta, false, Sim.Get());
        const auto relief = BusRelief.tick(Line, *Sim, delta);
        if (relief.site >= 0) {
            BusEventResult(relief.event);
            if (Line.state.aboard) {
                ViewYaw = Line.pose().ang;
                bViewSet = false;
            }
            if (relief.skipped) {
                Note(Line.state.aboard ? TEXT("预约站被占用，按 F 在本站下车或按 M 重选。")
                                       : TEXT("站点被占用，本次候车已取消。按 M 可查看其他站点。"),
                     4.0);
            } else if (wasPassenger) {
                Note(FString(TEXT("前方受阻，已调度至  ·  ")) + UTF8_TO_TCHAR(Line.stops[relief.site].name) +
                         (Line.state.aboard ? TEXT("  ·  F 下车") : TEXT("  ·  已下车")),
                     3.5);
            }
        }
        if (Court.active())
            CourtTick(delta, cmd);
        if (Sports.active())
            FieldBefore(cmd);
        const bool acting = ActionsAllowed() || (!Sports.active() && !Court.active() && !Flight.flying &&
                                                 !bRide && Sim->driving < 0 && Action.posing());
        if (acting) {
            Gesture.look = ViewYaw;
            Action.before(*Sim, School, delta, Gesture, cmd);
            if (Action.drill.active() && ViewIdle > 0.39) {
                double correct = nl::turn((Action.drill.npc.p - Sim->player.p).yaw() - ViewYaw);
                ViewYaw = nl::turn(ViewYaw + correct * (1.0 - std::exp(-delta * 6.7)));
            }
            if (Action.lock && (Action.arming || Action.striking()) &&
                nl::Role(Action.lock >> 32) == nl::Role::Student)
                Life->pauseActor(uint32(Action.lock), 0.22);
        } else if (Action.posing() || !Action.responses.empty())
            Action.stop();
        cmd.traversalBus = Line.ready() ? &Line.vehicle() : nullptr;
        cmd.allowTraversal = cmd.allowTraversal && !bRide && !Line.state.aboard && Line.state.waiting < 0 &&
                             !Flight.flying && Sim->driving < 0 && !Sim->posture.active() && !Sim->inWater &&
                             !Bikes.toss.active() && !Track.active() && !Court.active() && !Sports.active() &&
                             !Action.posing() && !Record.pending();
        if (cmd.allowTraversal && cmd.jump && (std::abs(cmd.throttle) + std::abs(cmd.steer) > 0.01))
            bAutoExit = false;
        double weather =
            bSandbox ? (WeatherMode == 1   ? 0
                        : WeatherMode == 2 ? 0.39
                        : WeatherMode == 3 ? 1.0
                                           : 0.04)
                     : 0.12 + 0.67 * nl::ease((WorldTime - 113) / 46) * nl::ease((352 - WorldTime) / 104);
        TargetWeather = weather;
        Weather = nl::mix(Weather, TargetWeather, 1.0 - std::exp(-(bSandbox ? 0.8 : 0.142) * delta));
        if (bRide || Line.state.aboard || wasPassenger)
            Sim->skytime = std::fmod(Sim->skytime + delta * Sim->clockRate, 1440.0);
        else if (School.active())
            SchoolUpdate(delta, cmd);
        else if (Flight.flying)
            Flight.tick(*Sim, delta, cmd, ViewPitch);
        else {
            ExitAssist(delta, cmd);
            Bikes.before(*Sim, cmd);
            const auto beforeTick = Sim->focus();
            // A restored car can cover a meeting spot even after the player
            // has stepped out. Resolve occupied home positions on foot too.
            Roadside.resize(3 + City.guards.size());
            for (int i = 0; i < 3; ++i) {
                const auto place = ContactActor(i, CanMeetFriends());
                const nl::V p{place.x, place.z};
                nl::people::stand(*Sim, Roadside[i], {p, place.h, (beforeTick.p - p).yaw()}, 0x610000u + i,
                                  delta);
            }
            for (int i = 0; i < int(City.guards.size()); ++i) {
                auto& npc = Roadside[3 + i];
                const auto p = City.guards[i].stand;
                if (npc.id && !Displaced(3 + i) && (beforeTick.p - p).size2() > 625.0)
                    continue;
                nl::people::stand(*Sim, npc, {p, City.ground(p).h + 0.026, (beforeTick.p - p).yaw()},
                                  0x620000u + i, delta);
            }
            if (Sim->driving >= 0) {
                cmd.stationary = Roadside;
                if (Life)
                    cmd.people = Life->actors;
            }
            Sim->tick(delta, cmd, Weather);
            cmd.people = {};
            cmd.stationary = {};
            Interior.Drive.update(*Sim, beforeTick, cmd);
            if (Sim->driving < 0 && Sim->onFloor) {
                BusLook.Resolve(Sim->player);
                if (Line.ready() && (Line.pose().p - Sim->player.p).size2() < 24.0)
                    Line.vehicle().overlaps(Sim->player.p, Sim->player.h, 0.34);
            }
            Journal.travel(City, beforeTick, Sim->focus(), Sim->driving >= 0, CurrentTime(), JournalLive());
            UpdateAccess();
            if (Sim->stairBoundary && (ToastTime <= 0 || !Toast.Contains(TEXT("楼梯"))))
                Note(TEXT("这里是行人楼梯，请下车步行。车辆请走南侧的文畅隧道。"), 3.7);
            else if (Sim->busBoundary && (ToastTime <= 0 || !Toast.Contains(TEXT("校内"))))
                Note(TEXT("小公交仅在校内通行。按 F 下车可步行出校。"), 4.0);
        }
        DamageStep(delta);
        if (Sim->traversal.active() || Sim->traversal.armed)
            Bump.reset();
        else
            Bump.step(*this, delta);
        if (acting)
            AfterContact(delta);
        if (Sports.active())
            FieldAfter(delta);
        const bool stride = !bRide && !Line.state.aboard && !Flight.flying && Sim->driving < 0 &&
                            !School.active() && !Bikes.toss.active() && !Record.pending() &&
                            !Action.drill.active() && !Sim->inWater && !Court.active() && !Sports.active();
        const auto lap = Track.tick(Sim->player, delta, false, stride);
        using Lap = nl::TrackTrial::Event;
        if (lap == Lap::Split)
            Scene.Sound(TEXT("message"), 0.35 * SoundVolume, 1.0 + 0.08 * Track.completed);
        if (lap == Lap::Finish) {
            Scene.Sound(TEXT("stamp"), 0.62 * SoundVolume);
            if (!bSandbox && Track.record)
                Save(false);
        }
        Bikes.tick(*Sim, delta, bRide || Line.state.aboard);
        BikeNotice();
        if (Seconds - LastSave > 34 && !bSandbox)
            Save(false);
    } else if ((Page == ENLPage::Bikes || Page == ENLPage::Scan) && Sim->driving < 0 && !bRide) {
        Bikes.tick(*Sim, delta, false);
        BikeNotice();
        if (Page == ENLPage::Scan && ScanEnd > 0 && Seconds >= ScanEnd) {
            ScanEnd = 0;
            BikeResult(Bikes.scan(*Sim, ScanId, false));
        }
    }
}

void ANingliuMode::Tick(float DeltaSeconds) {
    Super::Tick(DeltaSeconds);
    if (!bReady)
        return;
    const double delta = bFilm ? 1.0 / FilmRate : nl::clamp(DeltaSeconds, 0.00001, 0.1);
    DeltaFrame = nl::mix(DeltaFrame, double(DeltaSeconds), 0.043);
    const bool readingManual = Page == ENLPage::Help;
    if (!readingManual) {
        Seconds += delta;
        ToastTime -= delta;
    }
    PhaseSeconds += delta;
    KeyDelay -= delta;
    if (bPhotoDelay) {
        auto* photoInput = bTest ? nullptr : PC();
        const bool cancelPhoto = photoInput && photoInput->WasInputKeyJustPressed(EKeys::Escape);
        FinishPhoto(cancelPhoto ? EPhotoFinish::Cancel : EPhotoFinish::Poll);
        // Do not reuse a shutter, skip or cancel key on the newly visible page.
        if (!bPhotoDelay)
            KeyDelay = std::max(KeyDelay, 0.06);
    }
    if (bAudioCheck)
        AudioProbe();
    else if (bTest)
        AutomatedTest();
    nl::Commands cmd;
    if (!bPhotoDelay)
        ReadInput(delta, cmd);
    // Skip both the opening and closing frame. No scan timer, queued shot,
    // lesson, route or on-foot action may advance under the manual.
    if (readingManual || Page == ENLPage::Help) {
        UpdateAudio(delta);
        return;
    }
    if (!bTest)
        AdvanceGameplay(delta, cmd);
    JournalStep();
    StoryTick();
    UpdateMission();
    ContactRoute();
    FieldRoute();
    RouteUpdate();
    UpdateVisuals(delta);
    DrawCourt();
    SportView.Draw(*this);
    UpdateCamera(delta);
    Interior.Tick(*this);
    UpdateAudio(delta);
    if (PC() && PC()->GetViewTarget() != Scene.Camera)
        PC()->SetViewTarget(Scene.Camera);
}
