#include "NingliuMode.h"
#include "CampusReadings.h"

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
    if (const int id = nl::outdoor::index(pos); id >= 0) {
        const auto spot = nl::outdoor::position(id);
        return FString::Printf(TEXT("%s · %02d 号场"),
                               id < nl::feng::count ? TEXT("风云赛场") : UTF8_TO_TCHAR(spot.name), spot.number);
    }
    const auto footballSite = nl::sports::Field::here(pos);
    if (footballSite == nl::sports::Site::East || footballSite == nl::sports::Site::West)
        return FString(UTF8_TO_TCHAR(nl::sports::Field::name(footballSite)));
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
    if (!bRide && !Flight.flying && Sim->driving < 0 && !School.active() && nl::outdoor::index(Sim->player) >= 0)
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
