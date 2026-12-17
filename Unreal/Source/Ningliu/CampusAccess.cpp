#include "NingliuMode.h"

// The game pass has no account or payment connection. Entry opens a journey
// and exit closes it. Staying in the paid area keeps the same journey.
FString ANingliuMode::TripStation(int Id) const {
    if (Id >= 0 && Id < int(City.stations.size()))
        return FString(UTF8_TO_TCHAR(City.stations[Id].name.c_str()));
    return Id == 2 ? TEXT("高新开发区") : TEXT("未进站");
}

bool ANingliuMode::NeedsExit() {
    if (bSandbox || (!Sim->metro.inside() && !bRide))
        return false;
    Note(bRide ? TEXT("到站下车后，请先刷码出站。") : TEXT("本次行程还没结束，请在站厅按 F 刷码出站。"), 3.4);
    return true;
}

bool ANingliuMode::TapFare() {
    using Pass = nl::MetroPass;
    auto& pass = Sim->metro;
    const auto result = pass.tap(City, Sim->player);
    if (result == Pass::Away) {
        if (!bSandbox && pass.inside() && !IsAtStation()) {
            Note(TEXT("走近站厅闸机，再按 F 刷乘车码。"), 2.6);
            return true;
        }
        return false;
    }
    if (result == Pass::Accepted) {
        ToastTime = 0.0;
        if (bSandbox)
            Note(TEXT("乘车码已识别  ·  漫游免票，可直接通行。"), 2.0);
        Scene.Sound(TEXT("message"), 0.29 * SoundVolume, 1.32);
    } else if (result == Pass::Insufficient) {
        Act(nl::ui::TransitCard);
        Note(TEXT("余额不足，按 R 模拟充值后，再按 F 刷码。"), 4.0);
    } else if (result == Pass::Busy) {
        Note(pass.phase == Pass::Open ? TEXT("闸门已打开，请向前通过。") : TEXT("请稍候，闸机正在运行。"),
             1.35);
    } else {
        if (result == Pass::WrongLane)
            Note(TEXT("这条通道方向相反，请走中间的双向通道。"), 3.0);
        else if (result == Pass::Align)
            Note(TEXT("站到通道中间，落地后再刷码。"), 2.35);
        else
            Note(TEXT("乘车记录与所在区域不符，按 R 返回。"), 2.6);
        Scene.Sound(TEXT("message"), 0.23 * SoundVolume, 0.62);
    }
    return true;
}

void ANingliuMode::ResetOnFoot() {
    const auto put = [&](nl::Pose p, double heading) {
        Sim->metro.shut();
        Sim->place(p.p, heading, p.h);
        ViewYaw = heading;
        ViewPitch = -0.16;
        bViewSet = false;
        AutoLastIndex = -1;
        AutoProgress = 0.0;
    };
    if (Sim->metro.inside()) {
        const int site = FMath::Clamp(Sim->metro.site, 0, 1);
        if (IsAtStation()) {
            const int id = site ? 3 : 0;
            const auto& path = City.paths[id];
            bAutoExit = false;
            StationPath = id;
            OnRoute = 1;
            put(path[0], City.stations[site].angle);
            Note(TEXT("已换站台  ·  F 上车"));
            return;
        }
        const int id = StationPath >= 0 && StationPath / 2 == site ? StationPath : (site ? 3 : 0);
        const auto& path = City.paths[id];
        const int j = StationPath >= 0 ? FMath::Clamp(OnRoute - 1, 0, 8) : 7;
        put(path[j], (path[j + 1].p - path[j].p).yaw());
        Note(TEXT("已回到站厅，可从这里前往站台或出站。"));
        return;
    }
    if (StationPath >= 0 && StationPath < 4 && OnRoute > 0 && OnRoute < int(City.paths[StationPath].size())) {
        if (OnRoute <= 9) {
            const auto& g = City.gates[(StationPath / 2) * 2];
            put({g.at(0.0, 1.85), g.level}, g.out.yaw());
            OnRoute = 9;
        } else {
            const auto& path = City.paths[StationPath];
            put(path[OnRoute - 1], (path[OnRoute].p - path[OnRoute - 1].p).yaw());
        }
    } else {
        SendTo({-1171.44, 464.81}, -1.41);
        Note(TEXT("回到信息工程大学站 2 号口。"));
    }
}

int ANingliuMode::GuardHere() const {
    if (!Sim || bRide || Flight.flying || Sim->inWater || (Sim->driving >= 0 && !Bikes.valid(Sim->driving)))
        return -1;
    return City.checkpoint(Sim->focus());
}

FString ANingliuMode::GateName(int Index) const {
    if (Index < 0 || Index >= int(City.guards.size()))
        return TEXT("校园门岗");
    switch (City.guards[Index].gate) {
        case 0:
            return TEXT("东苑南门");
        case 1:
            return TEXT("九柱校门");
        case 16:
            return TEXT("中国气象谷北口");
        default:
            return FString::Printf(TEXT("校园侧门  %02d"), City.guards[Index].gate - 1);
    }
}

void ANingliuMode::Inspect(bool Confirm) {
    const int post = GuardHere();
    if (!Confirm) {
        if (post < 0 || Sim->forcing)
            return;
        if (Sim->slipping)
            return;
        if (Sim->escort >= 0) {
            Note(TEXT("本次查验已完成，请直接推行通过。"));
            return;
        }
        if (!bSandbox && Sim->driving >= 0 && std::abs(Sim->cars[Sim->driving].speed) > 1.25) {
            Note(TEXT("请在门岗前刹停，再按 E 查验。"), 2.35);
            return;
        }
        ToastTime = 0.0;
        Open(ENLPage::Inspection);
        Scene.Sound(TEXT("message"), 0.17 * SoundVolume, 0.93);
        return;
    }
    if (Page != ENLPage::Inspection)
        return;
    const bool registered = Bikes.registerWalk(*Sim, post);
    Open(ENLPage::Play);
    if (registered) {
        Scene.Sound(TEXT("message"), 0.37 * SoundVolume, 1.18);
        Note(TEXT("本次推行已登记  ·  按 W 推过当前门岗，下车或离开即失效。"), 4.3);
        if (!bSandbox)
            Save(false);
    }
}

void ANingliuMode::UpdateAccess() {
    if (Sim->traversal.active())
        return;
    if (const auto crossing = Sim->traversal.takeCrossing(); crossing.valid()) {
        bAutoExit = false;
        RouteMode = -1;
        if (crossing.dir < 0 || crossing.bank % 2 || StationPath / 2 != crossing.station)
            StationPath = -1;
        else if (StationPath >= 0)
            OnRoute = std::max(9, OnRoute);
        if (!bSandbox) {
            auto& card = Sim->metro;
            const bool exit = crossing.dir > 0;
            const int paid = card.reconcile(exit);
            Sim->skytime = std::fmod(Sim->skytime + 3.0, 1440.0);
            if (exit)
                RecordVisit(nl::Footprint::MetroExit);
            Scene.Sound(TEXT("message"), 0.29 * SoundVolume);
            if (card.arrears > 0)
                Note(
                    FString::Printf(TEXT("补票登记  ·  待补 %d 元，按 C 打开交通卡，R 充值抵扣"), card.arrears),
                    5.0);
            else if (exit)
                Note(FString::Printf(TEXT("站务补票  ·  已付 %d 元，用时 3 分钟    余额 %d 元"), paid,
                                     card.balance),
                     4.6);
            else
                Note(TEXT("站务登记  ·  补录进站，用时 3 分钟。出站时结算本次车费。"), 4.6);
            Save(false);
        }
    }

    using Pass = nl::MetroPass;
    auto& pass = Sim->metro;
    const int event = pass.event;
    pass.event = Pass::None;
    if (bSandbox) {
        if (event == Pass::Ready)
            Scene.Sound(TEXT("latch"), 0.24 * SoundVolume, 1.39);
        if (event == Pass::Entered && !bAutoExit)
            StationPath = -1;
        return;
    }
    if (event == Pass::Ready) {
        Scene.Sound(TEXT("latch"), 0.24 * SoundVolume, 1.39);
    } else if (event == Pass::Entered) {
        StationPath = -1;
        bAutoExit = false;
        RouteMode = -1;
        Note(TripStation(pass.site) + TEXT("  ·  进站成功，沿楼梯前往站台。"), 3.2);
        if (!bSandbox)
            Save(false);
    } else if (event == Pass::Exited) {
        RecordVisit(nl::Footprint::MetroExit);
        if (pass.bank < 0 || pass.bank % 2 || StationPath / 2 != pass.lastExit) {
            StationPath = -1;
            bAutoExit = false;
        } else if (StationPath >= 0)
            OnRoute = std::max(9, OnRoute);
        Note(FString::Printf(TEXT("已出站  ·  %s  →  %s     扣费 %d 元     余额 %d 元"),
                             *TripStation(pass.lastOrigin), *TripStation(pass.lastExit), Pass::fare,
                             pass.balance),
             4.0);
        if (!bSandbox)
            Save(false);
    } else if (event == Pass::Expired)
        Note(TEXT("本次开门已取消，靠近后可重新刷码。"), 2.5);
    // Recover falls and side jumps on the same side of the paid boundary.
    // This also protects connecting trains when a rider resets mid-journey.
    if (Sim->driving < 0) {
        const int zone = City.paidSite(Sim->player);
        if (pass.inside() && zone != pass.site) {
            if (pass.site < 0 || pass.site > 1)
                pass.site = FMath::Clamp(Train->target, 0, 1);
            const auto& g = City.gates[pass.site * 2];
            Sim->place(g.at(0.0, -2.34), g.out.yaw(), g.level);
            pass.shut();
            OnRoute = 9;
            ViewYaw = g.out.yaw();
            bViewSet = false;
            Note(TEXT("已回到站厅，按 F 刷码出站。"), 2.8);
        } else if (!pass.inside() && zone >= 0) {
            int id = zone * 2;
            if (City.gates[id + 1].depth(Sim->player.p) > City.gates[id].depth(Sim->player.p))
                ++id;
            const auto& g = City.gates[id];
            Sim->place(g.at(0.0, 1.84), nl::turn(g.out.yaw() + nl::halfTurn), g.level);
            pass.shut();
            ViewYaw = Sim->player.ang;
            bViewSet = false;
            Note(TEXT("请先在闸机前按 F 刷码进站。"), 2.8);
        }
        return;
    }
    if (Sim->bikeBoundary && ToastTime <= 0.0) {
        const int post = GuardHere();
        if (Bikes.returning(*Sim))
            Note(post < 0   ? TEXT("靠近围墙按住 G，把车抛进校内。")
                 : bSandbox ? TEXT("保安转身时按 Shift + X。按 X 可直接闯卡。")
                            : TEXT("推到门岗前，等保安转身时按 X。"),
                 2.35);
        else if (post < 0)
            Note(TEXT("电动车只能在校内骑行，按 F 停车步行。"), 2.8);
        else if (Bikes.hasPermit(Sim->driving) && Bikes.canRegister(*Sim, post))
            Note(TEXT("保安  ·  共享车请在门岗按 E 核验还校。"), 3.4);
        else if (Bikes.canRegister(*Sim, post))
            Note(TEXT("保安  ·  这辆车没有通行证，按 E 登记后推行。"), 3.4);
        else if (!Bikes.hasPermit(Sim->driving))
            Note(TEXT("保安  ·  自有车没有通行证，请在校内停车，步行出校。"), 3.5);
        else
            Note(TEXT("保安  ·  共享车仅限校内使用，请还车后步行出校。"), 3.4);
    }
}

bool ANingliuMode::CanMarkBay(int Post) const {
    return Sim && Post >= 0 && Post < int(City.guards.size()) && !City.guards[Post].internal() &&
           Bikes.valid(Sim->driving) && !Bikes.crossing(*Sim) && !TrackingRecovery() &&
           City.scooterFits(Sim->focus().p, Sim->focus().ang, Sim->focus().h);
}

void ANingliuMode::ParkByGate() {
    const int post = GuardHere();
    if (Page != ENLPage::Inspection || !CanMarkBay(post))
        return;
    const auto& g = City.guards[post];
    const auto pos = g.bay;
    if (Pin.ParkingPost < 0)
        AfterParking = TrackedBike < 0 ? Pin : FNLGoal{};
    Transfer.reset();
    bFoundBike = false;
    TrackedBike = StationPath = RouteMode = -1;
    Pin = {pos, TEXT("门内停车位"), City.ground(pos).h, true, post};
    Goal = Pin;
    Open(ENLPage::Play);
    RouteUpdate();
    Scene.Sound(TEXT("message"), 0.21 * SoundVolume, 1.17);
    Note(FString::Printf(TEXT("已标记门内车位  ·  %.0f 米，沿路线到蓝色 P 区停车。"), RouteLength), 4.3);
}

void ANingliuMode::RushGate() {
    if (!bSandbox)
        return;
    const int post = GuardHere();
    if (post < 0 || !Bikes.valid(Sim->driving))
        return;
    if (Bikes.forceEntry(*Sim, post, bSandbox)) {
        Open(ENLPage::Play);
        ViewYaw = Sim->focus().ang;
        ViewIdle = 3.0;
        Scene.Sound(TEXT("horn"), 0.32 * SoundVolume, 1.23);
        Note(TEXT("保安  ·  同学，停车！请先接受查验！"), 2.45);
    } else
        Note(TEXT("车头朝向门洞后按 X 冲刺，也可以直接骑过。"), 2.6);
}

void ANingliuMode::GateChallenge() {
    if (!bSandbox)
        return;
    Sports.stop();
    SportKeys = {};
    if (School.active())
        LeaveSchool();
    const auto source = bRide ? Train->car() : Sim->focus();
    if (bRide || Sim->driving >= 0 || Flight.flying || Sim->metro.inside())
        FreeWarp(source, -1);
    ResetChallenge();
    const int here = GuardHere();
    const auto p = Sim->player.p;
    std::vector<int> indices;
    if (here >= 0 && !City.guards[here].internal())
        indices.push_back(here);
    for (int i = 0; i < int(City.guards.size()); ++i)
        if (City.guards[i].gate < 2)
            indices.push_back(i);
    std::stable_sort(indices.begin(), indices.end(), [&](int a, int b) {
        return (City.guards[a].center - p).size2() < (City.guards[b].center - p).size2();
    });
    for (const int index : indices) {
        const int id = Bikes.startEntry(*Sim, index, BikeSelect == 1, bSandbox);
        if (id < 0)
            continue;
        ClearPin();
        Goal = {};
        bAutoExit = false;
        StationPath = TrackedBike = RouteMode = -1;
        ViewYaw = Sim->player.ang;
        ViewPitch = -0.13;
        ViewIdle = 2.0;
        bFirst = false;
        bViewSet = false;
        Life->reset();
        Train->phase = nl::S8::Gone;
        BikeResult(Bikes.interact(*Sim, id));
        Note(GateName(index) + TEXT("  ·  W 直接骑行    E 查验    X 闯卡"), 4.0);
        return;
    }
    Note(TEXT("门外的交接点暂时被占用，稍后再试。"));
}

void ANingliuMode::SlipGate() {
    switch (Bikes.trySlip(*Sim)) {
        case nl::BikeFleet::Slip::Moving:
            ToastTime = 0.0;
            ViewYaw = Sim->focus().ang;
            ViewIdle = 1.6;
            Scene.Sound(TEXT("latch"), 0.22 * SoundVolume, 1.51);
            break;
        case nl::BikeFleet::Slip::Caught:
            BikeNotice();
            break;
        case nl::BikeFleet::Slip::Align:
            Note(TEXT("推到通道中间，车头朝校内。"), 1.9);
            break;
        default:
            Note(TEXT("靠近外门后，观察保安。"), 2.25);
            break;
    }
}

void ANingliuMode::FenceRoute() {
    if (Bikes.routeToFence(*Sim)) {
        RouteMode = -1;
        Note(Bikes.wallRoute ? TEXT("沿橙线推到围墙边，按住 G 蓄力。")
             : bSandbox      ? TEXT("改走校门。保安转身时按 Shift + X，或按 X 闯卡。")
                             : TEXT("改走校门。等保安转身时按 X。"),
             2.7);
    } else
        Note(TEXT("附近没有合适的围墙，换个方向试试。"), 2.5);
}

void ANingliuMode::LiftBike(bool Release) {
    if (Release) {
        if (Bikes.releaseToss(*Sim))
            Scene.Sound(TEXT("grass"), SoundVolume * 0.55, 1.7);
        else
            BikeNotice();
        return;
    }
    if (Bikes.beginToss(*Sim)) {
        bFirst = false;
        bViewSet = false;
        ToastTime = 0.0;
        ViewYaw = Bikes.toss.feet.ang;
        ViewPitch = -0.2;
        ViewIdle = 0.0;
        Scene.Sound(TEXT("latch"), SoundVolume * 0.25, 0.79);
    } else if (Bikes.returning(*Sim) && !Bikes.wallRoute)
        FenceRoute();
    else
        Note(TEXT("在围墙边停稳，找一处两边都有空地的位置。"), 2.3);
}
