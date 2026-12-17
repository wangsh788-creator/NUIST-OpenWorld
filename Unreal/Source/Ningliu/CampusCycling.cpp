#include "NingliuMode.h"

void ANingliuMode::ParkDriving() {
    if (!Sim)
        return;
    const int old = Sim->driving;
    if (old >= 0) {
        if (Flight.flying)
            Sim->restoreVehicle();
        auto& v = Sim->cars[old];
        v.vel = {};
        v.speed = v.slide = v.steerYaw = v.roll = v.steer = 0.0;
        v.braking = true;
        Sim->driving = -1;
        if (Bikes.valid(old)) {
            Bikes.departed(*Sim, old);
            BikeNotice();
        }
    }
    Bikes.pending = Bikes.scanned = -1;
}

void ANingliuMode::BikeNotice() {
    const int code = Bikes.event;
    Bikes.event = 0;
    if (code <= 0 || code > 18)
        return;
    if (code == 8)
        RecordVisit(nl::Footprint::BikeRecovered);
    const TCHAR* text[] = {TEXT(""),
                           TEXT("附近一辆共享电动车被骑走了。"),
                           TEXT("附近有人归还了共享电动车。"),
                           TEXT("车快没电了，按 K 可以换车。"),
                           TEXT("电量已耗尽。停车后按 F 下车，再按 K 换车。"),
                           TEXT("偷渡回校  ·  保安把你的车拖到校外了，按 M 查看取车点。"),
                           TEXT("沿橙线推到门口，等保安转身按 X。也可以按 J 找围墙。"),
                           TEXT("已回到校内。把车骑到标记处停好。"),
                           TEXT("偷渡回校  ·  车停好了！"),
                           TEXT("这里没有电动车位。把自有车留在这里可能会被拖走。"),
                           TEXT("自有电动车已停好。"),
                           TEXT("强行通过门岗  ·  本次未登记，不获得通行证。"),
                           TEXT("已通过门岗  ·  本次登记结束，校内可骑行。"),
                           TEXT("已结束校门挑战，车辆回到原位。"),
                           TEXT("保安  ·  同学，这辆车没有通行证，先退回来。"),
                           TEXT("溜进来了！电机已恢复，把车停到标记处。"),
                           TEXT("蓄力不足，按住 G 到满格再松开。"),
                           TEXT("落点被占了。换一段围墙再试。"),
                           TEXT("车已落地。步行绕过校门，再按 F 取车。")};
    if (code > 2 || ((Page == ENLPage::Bikes || Page == ENLPage::Scan) && ToastTime < 0.1)) {
        if (code == 6 && bSandbox)
            Note(TEXT("保安转身时按 Shift + X。也可按 X 闯卡，或按 J 找围墙。"), 4.8);
        else if (code == 18 && bSandbox && !Bikes.onQuest())
            Note(TEXT("车已落地，步行绕过去按 F 取车，或按 Z 飞过去。"), 3.8);
        else if (code == 11)
            Note(FString::Printf(TEXT("闯卡成功  × %d  ·  未获通行证"), Sim->breaches), 4.1);
        else
            Note(text[code], code == 14 ? 1.5 : code == 16 ? 2.25 : code >= 5 ? 4.35 : 3.0);
        if (code >= 3)
            Scene.Sound(TEXT("message"), 0.35 * SoundVolume);
    }
    if (code == 18) {
        ViewYaw = Sim->player.ang;
        ViewPitch = -0.14;
        ViewIdle = 0.0;
        bViewSet = false;
        Scene.Sound(TEXT("latch"), SoundVolume * 0.38, 0.77);
    }
    if ((code >= 5 && code <= 8) || code == 15 || code == 18) {
        bReturnLater = false;
        RouteMode = -1;
        if (!bSandbox)
            Save(false);
    }
}

void ANingliuMode::MarkBike(int Id) {
    if (!Bikes.valid(Id)) {
        Note(TEXT("附近暂时没有可用车辆。"));
        return;
    }
    if (Bikes.onQuest()) {
        if (Id == nl::BikeFleet::own) {
            if (bReturnLater)
                TrackRecovery(true);
            Open(ENLPage::Map);
            MapCenter = Bikes.goal(*Sim);
            MapSize = 530;
            return;
        }
        if (!bSandbox && TrackingRecovery()) {
            if (!CanPauseRecovery()) {
                Note(TEXT("先停稳自有车，按 F 下车后可以换车。"));
                return;
            }
            TrackRecovery(false);
        }
    }
    ClearPin();
    const auto& p = Sim->cars[Id].pose;
    Pin = {p.p, Id == nl::BikeFleet::own ? TEXT("自有电动车") : TEXT("共享电动车"), p.h, true};
    TrackedBike = Id;
    RouteMode = -1;
    Open(ENLPage::Map);
    const auto from = bRide ? Train->car().p : Sim->focus().p;
    MapCenter = (from + p.p) * 0.5;
    MapSize = nl::clamp((from - p.p).len() * 2.25, 230.0, 3900.0);
    Note(TEXT("位置已标记，走近后按 F。"), 2.9);
}

void ANingliuMode::BikeResult(const char* Result) {
    const FString value(UTF8_TO_TCHAR(Result));
    if (value == TEXT("enter")) {
        if (TrackedBike >= 0)
            ClearPin();
        if (Sim->driving == nl::BikeFleet::own)
            bReturnLater = false;
        else if (!bSandbox && Bikes.onQuest())
            bReturnLater = true;
        TrackedBike = -1;
        bAutoExit = false;
        StationPath = -1;
        ViewYaw = Sim->focus().ang;
        ViewPitch = -0.174;
        ViewIdle = 3;
        Zoom = 1;
        bFirst = false;
        Open(ENLPage::Play);
        Scene.Sound(Bikes.pushing(*Sim) ? TEXT("latch") : TEXT("start"), 0.43 * SoundVolume);
        Note(Sim->returnBike >= 0 ? TEXT("门外交接点  ·  W 骑行    E 查验    X 闯卡    F 下车")
                                  : TEXT("W 前进     S 减速或倒车     空格 刹车     F 下车"),
             3.8);
        if (!bSandbox)
            Save(false);
    } else if (value == TEXT("needScan")) {
        ScanId = Bikes.pending;
        BikeSelect = 1;
        ScanEnd = 0;
        ToastTime = 0;
        Open(ENLPage::Scan);
    } else if (value == TEXT("scanned") || value == TEXT("emptyBike")) {
        ScanId = Bikes.scanned;
        ScanEnd = 0;
        BikeSelect = 1;
        if (Page != ENLPage::Scan)
            Open(ENLPage::Scan);
        Scene.Sound(TEXT("message"), 0.32 * SoundVolume);
    } else if (value == TEXT("campusOnly")) {
        if (!bRide && Sim->driving < 0)
            MarkBike(BikeSelect == 1 ? SharedChoice() : nl::BikeFleet::own);
        Note(TEXT("电动车只在校内使用。已标出车位，请步行进校取车。"), 4.0);
    } else if (value == TEXT("locate")) {
        MarkBike(BikeSelect == 1 ? SharedChoice() : nl::BikeFleet::own);
    } else if (value == TEXT("inUse")) {
        Note(TEXT("有人先一步骑走了，换一辆吧。"), 3.5);
    } else if (value == TEXT("towed")) {
        Open(ENLPage::Play);
        if (!Bikes.event)
            Note(TEXT("自有车现在无法调到身边，按 M 查看取车路线。"), 3.7);
    } else if (value == TEXT("blocked")) {
        Note(Sim->driving >= 0 ? TEXT("请先停稳，按 F 下车。") : TEXT("这里没有足够的空间，去开阔处试试。"));
    } else
        Note(TEXT("暂时找不到空闲的共享车。"));
    BikeNotice();
}

void ANingliuMode::BikeAction(int Id) {
    if (Line.state.aboard) {
        Note(TEXT("下车后可使用电动车。"), 1.7);
        return;
    }
    if (Sports.active() && !bSandbox &&
        (Id == nl::ui::RideBike || Id == nl::ui::ScanBike || Id == nl::ui::UnlockBike ||
         Id == nl::ui::AnotherBike)) {
        Note(TEXT("先回到场地按 H 结束运动，再使用电动车。"), 2.4);
        return;
    }
    if (!Sim)
        return;
    if (Id == nl::ui::ToggleRecovery && !bSandbox) {
        if (CanPauseRecovery()) {
            TrackRecovery(bReturnLater);
            Open(ENLPage::Play);
            Note(bReturnLater ? TEXT("稍后取车  ·  K 选自有车，按 R 继续")
                              : TEXT("已恢复取车路线，按 M 查看地图。"),
                 4.0);
        } else if (Bikes.onQuest())
            Note(TEXT("先按 F 放下车，再切换取车路线。"));
        return;
    }
    if (School.active() && (Id == nl::ui::RideBike || Id == nl::ui::ScanBike || Id == nl::ui::UnlockBike ||
                            Id == nl::ui::AnotherBike || Id == nl::ui::ToggleRecovery)) {
        if (bSandbox) {
            if (Id == nl::ui::ToggleRecovery)
                LeaveSchool();
            else {
                NewCar(Id == nl::ui::AnotherBike || BikeSelect ? 3 : 2);
                return;
            }
        } else {
            MarkBike(BikeSelect ? SharedChoice() : nl::BikeFleet::own);
            Note(TEXT("已在校园地图中标出车辆，按 R 出楼取车。"));
            return;
        }
    }
    const auto selected = [&]() {
        return BikeSelect == 0 ? nl::BikeFleet::own : SharedChoice();
    };
    switch (Id) {
        case nl::ui::Bikes:
            Open(ENLPage::Bikes);
            ScanEnd = 0;
            ToastTime = 0;
            return;
        case nl::ui::OwnBike:
        case nl::ui::SharedBike:
            BikeSelect = Id - nl::ui::OwnBike;
            return;
        case nl::ui::RideBike:
        case nl::ui::AnotherBike:
            if (Id == nl::ui::AnotherBike)
                BikeSelect = 1;
            if (bSandbox && (!Bikes.onQuest() || BikeSelect != 0)) {
                NewCar(2 + BikeSelect);
                return;
            }
            if (bRide || Sim->metro.inside() ||
                (!BikeSelect && Bikes.onQuest() && Sim->driving < 0 &&
                 (Sim->focus().p - Bikes.goal(*Sim)).len() > 2.38)) {
                MarkBike(selected());
                return;
            }
            if (Id == nl::ui::AnotherBike) {
                int alternative = Bikes.nearest(*Sim, ScanId);
                if (alternative < 0) {
                    Note(TEXT("附近暂时没有别的共享车。"));
                    return;
                }
                const char* result = Bikes.choose(*Sim, 3, bSandbox, ViewYaw, alternative);
                if (FCStringAnsi::Strcmp(result, "locate") == 0)
                    MarkBike(alternative);
                else
                    BikeResult(result);
            } else
                BikeResult(Bikes.choose(*Sim, BikeSelect, bSandbox, ViewYaw, selected()));
            return;
        case nl::ui::LocateBike:
            MarkBike(selected());
            return;
        case nl::ui::ScanBike:
            if (ScanEnd > 0 || !Bikes.valid(ScanId) || Sim->driving >= 0 || bRide)
                return;
            if (Bikes.rented(ScanId)) {
                Note(TEXT("这辆车正在使用中。"));
                return;
            }
            ScanEnd = Seconds + 0.73;
            return;
        case nl::ui::UnlockBike:
            if (ScanEnd > 0 || bRide)
                return;
            BikeResult(Bikes.scan(*Sim, ScanId, true));
            return;
        case nl::ui::ToggleRecovery:
            if (bSandbox) {
                if (Bikes.onQuest()) {
                    ResetChallenge();
                    Open(ENLPage::Play);
                    Note(TEXT("已结束取车体验，恢复自由骑行。"));
                    return;
                }
                if (bRide || Sim->driving >= 0 || Flight.flying || Sim->metro.inside())
                    FreeWarp(bRide ? Train->car() : Sim->focus(), -1);
                BikeResult(Bikes.choose(*Sim, 2, true, ViewYaw));
                if (Bikes.stage == 1) {
                    const auto& p = Sim->cars[nl::BikeFleet::own].pose;
                    SendTo(p.p - nl::front(p.ang) * 1.54, p.ang, p.h);
                    Note(TEXT("取车体验  ·  按 F 取回橙色车，再选门岗或围墙。"), 3.7);
                }
            }
            return;
        case nl::ui::BackToBikes:
            Open(ENLPage::Bikes);
            BikeSelect = 1;
            ScanEnd = 0;
            return;
        case nl::ui::Dismount:
            if (Sim->driving >= 0) {
                Open(ENLPage::Play);
                Interact();
            }
            return;
        case nl::ui::RecoveryMap:
            if (bReturnLater)
                TrackRecovery(true);
            Open(ENLPage::Map);
            MapCenter = Bikes.goal(*Sim);
            MapSize = 445.0;
            return;
        default:
            return;
    }
}

void ANingliuMode::ClearPin() {
    TrackedBike = -1;
    bFoundBike = false;
    Pin = {};
    AfterParking = {};
    Transfer.reset();
    RouteMode = -1;
    Route.clear();
    RouteLength = 0;
}

void ANingliuMode::ResumeWalk() {
    const bool manual = Pin.IsSet && Pin.ParkingPost >= 0;
    if (!manual && !HasTransfer())
        return;
    if (manual) {
        Pin = AfterParking;
        AfterParking = {};
    }
    Transfer.reset();
    RouteMode = -1;
    Route.clear();
    if (Pin.IsSet)
        Note(TEXT("步行前往") + Pin.Label + TEXT("  ·  M 查看路线"), 3.6);
}

void ANingliuMode::TrackRecovery(bool Active) {
    if (!CanPauseRecovery())
        return;
    bReturnLater = !Active;
    if (Active && TrackedBike >= 0)
        ClearPin();
    if (Pin.ParkingPost >= 0)
        ResumeWalk();
    Transfer.reset();
    RouteMode = -1;
    UpdateMission();
    if (!bTest || !VerificationSlots.IsEmpty())
        Save(false);
}

bool ANingliuMode::AtStop() const {
    if (!Goal.IsSet || Goal.ParkingPost < 0 || Goal.ParkingPost >= int(City.guards.size()) || !Sim ||
        Sim->driving < 0)
        return false;
    const auto on = Sim->focus();
    if (std::abs(on.h - Goal.Height) > 0.45)
        return false;
    if (Bikes.valid(Sim->driving))
        return City.guards[Goal.ParkingPost].inBay(on.p);
    return HasTransfer() && Sim->cars[Sim->driving].type == nl::Type::Shuttle &&
           (Goal.Location - on.p).len() < 5.7;
}

void ANingliuMode::RouteUpdate() {
    if (!Sim || !Navigator || bRide || Line.state.aboard || School.active() || Flight.flying || !Goal.IsSet ||
        bFoundBike) {
        Route.clear();
        RouteMode = -1;
        RouteLength = 0.0;
        Transfer.reset();
        return;
    }
    const nl::Pose from = Sim->focus();
    const bool drive = Sim->driving >= 0 && !Bikes.crossing(*Sim);
    const bool bus = drive && !bSandbox && Sim->cars[Sim->driving].type == nl::Type::Shuttle;
    const bool scooter = drive && !bSandbox && Bikes.valid(Sim->driving);
    const int mode = bus ? 2 : scooter ? 3 : drive ? 1 : 0;
    // Cache against the final destination, not the intermediate stop displayed
    // on the HUD. Changing floors, seats or waypoints invalidates both legs.
    const bool change = mode != RouteMode || (RouteGoal - Goal.Location).size2() > 0.15 ||
                        std::abs(RouteHeight - Goal.Height) > 0.15;
    if (change || (Seconds - RouteTime > 0.32 && ((from.p - RouteStart).size2() > (drive ? 44.0 : 11.0) ||
                                                  std::abs(from.h - RouteStartH) > 0.59))) {
        if (change)
            Transfer.reset();
        RouteMode = mode;
        RouteTime = Seconds;
        RouteStart = from.p;
        RouteStartH = from.h;
        RouteGoal = Goal.Location;
        RouteHeight = Goal.Height;
        const nl::Pose dest = {RouteGoal, RouteHeight, 0};
        if ((bus || scooter) && Goal.ParkingPost < 0 && City.inCampusAt(from.p, from.h) &&
            !City.inCampusAt(dest.p, City.ground(dest.p, dest.h, 0.43).h) &&
            Transfer.plan(City, *Navigator, from, dest, bus)) {
            Route = Transfer.ride;
        } else {
            Transfer.reset();
            Route = drive ? Navigator->path(from.p, Goal.Location, true, from.h, Goal.Height, bus, scooter)
                          : nl::ParkRide::walking(City, *Navigator, from, dest);
        }
    }
    if (Transfer.post >= 0) {
        Goal = {Transfer.stop.p, bus ? TEXT("校车换乘点") : TEXT("门内停车位"), Transfer.stop.h, true,
                Transfer.post};
        QuestLine = TEXT("停车后步行至") + (Pin.IsSet ? Pin.Label : FString(TEXT("目的地")));
    }
    if (Route.size() > 1) {
        Route.front() = from.p;
        RouteLength = nl::Pathfinder::length(Route);
    } else
        RouteLength = (Goal.Location - from.p).len();
    // Never mark a destination behind a barrier or on another floor as reached
    // just because the map coordinates overlap. An authored entrance is valid.
    const double radius = drive ? 6.5 : 3.2;
    if (Pin.IsSet && Pin.ParkingPost < 0 && !TrackingRecovery() && TrackedBike < 0 && Page == ENLPage::Play &&
        (Pin.Location - Goal.Location).size2() < 0.002 && RouteLength < radius &&
        std::abs(from.h - Goal.Height) < 1.15 &&
        ((Route.size() > 1 && (Route.back() - from.p).len() < radius) ||
         (from.p - Goal.Location).len() < 0.55)) {
        ClearPin();
        Goal = {};
        Note(TEXT("已到达标记附近。"), 2.5);
    }
}

void ANingliuMode::ExitAssist(double Dt, nl::Commands& C) {
    if (!bAutoExit)
        return;
    if (bRide || StationPath < 0 || StationPath >= 4 || Sim->driving >= 0 || C.jump || C.throttle != 0 ||
        C.steer != 0) {
        bAutoExit = false;
        return;
    }
    const auto& points = City.paths[StationPath];
    if (OnRoute < 1 || OnRoute >= int(points.size())) {
        bAutoExit = false;
        return;
    }
    const int bank = StationPath / 2 * 2;
    const auto& pass = Sim->metro;
    if (!bSandbox && OnRoute >= 9 && pass.inside() &&
        City.gateAt(Sim->focus(), nl::TicketBank::holdDistance) == bank &&
        !(pass.phase == nl::MetroPass::Open && pass.bank == bank && pass.dir > 0)) {
        Sim->walking = {};
        AutoProgress = 0.0;
        AutoLastIndex = -1;
        if (ViewIdle > 0.68)
            ViewYaw = City.gates[bank].out.yaw();
        return;
    }
    auto delta = points[OnRoute].p - Sim->focus().p;
    auto d = delta.len();
    if (AutoLastIndex != OnRoute || d < AutoLastD - 0.04) {
        AutoLastD = d;
        AutoLastIndex = OnRoute;
        AutoProgress = 0.0;
    } else if ((AutoProgress += Dt) > 3.4) {
        bAutoExit = false;
        Note(TEXT("前方暂时无法通过。按 R 返回上一个路标。"));
        return;
    }
    C.view = delta.yaw();
    C.throttle = nl::clamp(d / 0.83, 0.11, 1.0);
    C.sprint = true;
    if (ViewIdle > 0.68) {
        ViewYaw = nl::turn(ViewYaw + nl::turn(C.view - ViewYaw) * (1.0 - std::exp(-Dt * 7.6)));
        ViewPitch = nl::mix(ViewPitch, points[OnRoute].h < Sim->focus().h - 0.25 ? -0.32 : -0.155,
                            1.0 - std::exp(-Dt * 3.5));
    }
}
