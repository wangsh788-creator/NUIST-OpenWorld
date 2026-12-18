#include "NingliuMode.h"
#include "CampusFrames.h"

void ANingliuMode::EnableFreedom() {
    if (Sim->traversal.active() || Sim->traversal.armed) {
        const auto safe = Sim->traversal.safePose();
        Sim->traversal.reset();
        Sim->player = safe;
        Sim->walking = {};
        Sim->lift = Sim->motion = 0.0;
        Sim->onFloor = true;
        if (School.active()) {
            School.pos = School.building().local(safe.p);
            School.facing = safe.ang;
            School.speed = 0.0;
            School.smoothHeight = safe.h;
            School.sync(*Sim);
        }
    }
    ResetContactUI();
    Desk = {};
    AcademicMinute = -1;
    FieldUI.reset();
    if (Sim->posture.active()) {
        if (!School.active())
            Sim->player = Sim->getSafeSavePose();
        Sim->posture.reset();
        Sim->walking = {};
        Sim->motion = 0.0;
    }
    BagUI.reset();
    BusUI = {};
    BusRelief.reset();
    Bump.reset();
    Court.stop();
    bCourtTap = bCourtHeld = false;
    Action.stop();
    Gesture = {};
    Record = {};
    Response.clear();
    Track = {};
    Sports = {};
    SportKeys = {};
    Kit = {};
    Damage.allowFence = true;
    RepairIndex = 0;
    bSandbox = true;
    Sim->enableRoam();
    Flight = {};
    bCarry = true;
    const FNLGoal destination = Pin.ParkingPost >= 0 ? AfterParking : TrackedBike < 0 ? Pin : FNLGoal{};
    ClearPin();
    Pin = destination;
    bReturnLater = false;
    ScanId = -1;
    ScanEnd = 0;
    Goal = {};
    bAutoExit = false;
    ResetChallenge();
    if (Bikes.valid(Sim->driving))
        Bikes.slots[Sim->driving].battery = 100.0;
    if (Page != ENLPage::Play)
        Open(ENLPage::Play);
}

void ANingliuMode::ResetChallenge() {
    if (!bSandbox)
        return;
    Bikes.toss = {};
    Bikes.wallRoute = false;
    Bikes.risk = 0.0;
    Bikes.stage = Bikes.event = 0;
    Sim->returnBike = Sim->returnPost = -1;
    Sim->clearEscort();
}

void ANingliuMode::FreeWarp(nl::Pose Target, int Vehicle, bool Air) {
    if (!bSandbox || !Sim || Vehicle >= int(Sim->cars.size()))
        return;
    StoreKit();
    CancelBus();
    LeaveSchool(false);
    Sports.stop();
    SportKeys = {};
    if (Track.active())
        Track.tick({}, 0.0, false, true, true);
    Bump.reset();
    Court.stop();
    Action.stop();
    Gesture = {};
    const bool wasAir = Flight.flying;
    nl::Pose destination = Target;
    // ParkDriving restores any airborne mount before the next one is placed.
    if (!Air && !nl::FreeTravel::spot(*Sim, Target, Vehicle, destination)) {
        Air = true;
        destination.h = std::max(6.0, Target.h);
    }
    ResetChallenge();
    ParkDriving();
    Flight.reset();
    bRide = bAutoExit = false;
    Train->phase = nl::S8::Gone;
    AnnouncementTime = 0.0;
    StationPath = TrackedBike = RouteMode = -1;
    ScanId = -1;
    ScanEnd = 0.0;
    Route.clear();
    Sim->metro.board(-1);
    Sim->place(destination.p, destination.ang, destination.h);
    if (Vehicle >= 0) {
        auto& v = Sim->cars[Vehicle];
        if (!Air)
            v.home = destination;
        v.pose = destination;
        v.vel = {};
        v.speed = v.slide = v.steer = v.vert = v.steerYaw = v.roll = v.pitch = 0.0;
        v.sunk = v.air = false;
        v.braking = false;
        Sim->driving = Vehicle;
        if (Bikes.valid(Vehicle)) {
            Bikes.previous = Vehicle;
            Bikes.slots[Vehicle].battery = 100.0;
            Bikes.slots[Vehicle].ride = 0.0;
            if (Vehicle != nl::BikeFleet::own)
                Bikes.scanned = Vehicle;
        }
    }
    if (Air) {
        Flight.launch(*Sim);
        auto& p = Vehicle >= 0 ? Sim->cars[Vehicle].pose : Sim->player;
        p = destination;
        Sim->inWater = false;
    } else if (Vehicle < 0) {
        Sim->metro.observe(City, Sim->player);
        Sim->metro.event = nl::MetroPass::None;
    }
    Life->reset();
    Roadside.clear();
    bViewSet = false;
    ViewIdle = 0.0;
    ViewYaw = destination.ang;
    if (!wasAir)
        ViewPitch = Air ? -0.26 : -0.16;
    if (Page != ENLPage::Play)
        Open(ENLPage::Play);
}

void ANingliuMode::NewCar(int Type) {
    if (!bSandbox || Type < 0 || Type > 3)
        return;
    int id = -1;
    if (Type == 2)
        id = nl::BikeFleet::own;
    else if (Type == 3)
        id = SharedChoice();
    else
        for (int j = 0; j < int(Sim->cars.size()); ++j)
            if (int(Sim->cars[j].type) == Type) {
                id = j;
                break;
            }
    if (id < 0) {
        Note(TEXT("这一辆正在使用中，请换一辆。"));
        return;
    }
    auto p = bRide ? Train->car() : Sim->focus();
    if (School.active())
        p = School.building().outside(2.0);
    p.ang = bRide ? p.ang : ViewYaw;
    if (bRide)
        p.h = 0.06;
    FreeWarp(p, id, Flight.flying);
    ViewIdle = 2.0;
    Zoom = 1.0;
    bFirst = false;
    const TCHAR* names[] = {TEXT("轿车"), TEXT("校园小公交"), TEXT("自有电动车"), TEXT("共享电动车")};
    Scene.Sound(TEXT("start"), 0.43 * SoundVolume);
    Note(FString(names[Type]) +
             (Flight.flying ? TEXT("  ·  Z 落地    F 离开载具") : TEXT("  ·  Shift 加速    Z 起飞    F 下车")),
         2.6);
}

void ANingliuMode::ToggleFlight() {
    if (!bSandbox)
        return;
    auto p = bRide ? Train->car() : Sim->focus();
    if (Flight.flying) {
        p.ang = ViewYaw;
        FreeWarp(p, Sim->driving);
        if (Flight.flying)
            Note(TEXT("正下方没有落脚点，飞到开阔处按 Z。"), 2.8);
        else {
            ViewPitch = -0.14;
            Note(Sim->inWater ? TEXT("已入水  ·  空格蹬水") : TEXT("已落地  ·  Z 再次起飞"), 1.9);
        }
        return;
    }
    if (School.active())
        p.h = School.building().base + School.building().levels * School.building().rise + 3.0;
    p.h = std::max(2.35, p.h + (bRide ? 5.6 : 1.88));
    if (!bRide)
        p.ang = ViewYaw;
    FreeWarp(p, Sim->driving, true);
    ViewPitch = -0.24;
    Note(TEXT("自由飞行  ·  空格上升    Ctrl 下降    滚轮调速    Z 落地"), 4.4);
}

void ANingliuMode::FreeAction(int Code) {
    if (!bSandbox)
        return;
    static_assert(nl::ui::FirstKit > nl::ui::LastFlightSpeed);
    static_assert(nl::ui::FirstKit + int(nl::kits.size()) <= nl::ui::UniversityStation);
    if (Code >= nl::ui::FirstKit && Code < nl::ui::FirstKit + int(nl::kits.size()))
        return Equip(nl::Gear(Code - nl::ui::FirstKit));
    if (Code == nl::ui::Roam) {
        bFramePicker = false;
        Open(ENLPage::Roam);
        ToastTime = 0.0;
        return;
    }
    if (Code == nl::ui::Viewfinder && Page == ENLPage::Roam) {
        bFramePicker = !bFramePicker;
        Hover = -1;
        Clicks.Reset();
        return;
    }
    if (Page == ENLPage::Roam && bFramePicker && Code >= nl::frames::tab &&
        Code < nl::frames::tab + nl::frames::pages) {
        FramePage = Code - nl::frames::tab;
        Hover = -1;
        Clicks.Reset();
        return;
    }
    if (Page == ENLPage::Roam && bFramePicker && nl::frames::valid(Code - nl::frames::first)) {
        FramePage = (Code - nl::frames::first) / nl::frames::perPage;
        const auto& frame = nl::frames::views[Code - nl::frames::first];
        const double eye = Person.Gender == 1 ? 1.535 : 1.65;
        const double base = frame.elevated() ? frame.eye - eye : City.ground(frame.from, frame.eye - 1.65).h;
        bFramePicker = false;
        FreeWarp({frame.from, base, frame.yaw()}, -1, frame.elevated());
        ViewYaw = frame.yaw();
        ViewPitch = frame.pitch();
        ViewIdle = 2.0;
        Sim->skytime = frame.minute;
        WeatherMode = frame.cloudy ? 2 : 1;
        Weather = TargetWeather = frame.cloudy ? 0.39 : 0.0;
        Scene.Climate.Movement.last = -1.0;
        bFirst = true;
        bPausedStory = false;
        PhotoFov = frame.lens;
        ToastTime = 0.0;
        PhotoProblem.Reset();
        Open(ENLPage::Photo);
        BeginPortrait(false);
        return;
    }
    if (Code == nl::ui::ToggleFlight) {
        ToggleFlight();
        return;
    }
    if (Code == nl::ui::CarryVehicle) {
        bCarry = !bCarry;
        return;
    }
    if (Code == nl::ui::ReturnOnFoot) {
        auto p = bRide ? Train->car() : Sim->focus();
        if (School.active())
            p = School.building().outside();
        if (bRide)
            p.h = 0.06;
        FreeWarp(p, -1);
        return;
    }
    if (Code >= nl::ui::RoamCar && Code <= nl::ui::RoamSharedBike) {
        NewCar(Code - nl::ui::RoamCar);
        return;
    }
    if (Code == nl::ui::Sparring || Code == nl::ui::Basketball) {
        const bool game = Code == nl::ui::Basketball;
        const double angle = game ? nl::turn(nl::halfTurn - nl::hall::angle) : -nl::hall::angle;
        FreeWarp({nl::hall::court(0.0, game ? -6.0 : -1.48), 0.062, angle}, -1);
        if (Flight.flying || Sim->driving >= 0)
            return;
        bFirst = false;
        ViewPitch = -0.12;
        ViewYaw = angle;
        bViewSet = false;
        Zoom = 1.0;
        if (game)
            ToggleCourt();
        else
            Practice(true);
        return;
    }
    if (Code == nl::ui::RideMetro) {
        StoreKit();
        CancelBus();
        Sim->posture.reset();
        Bump.reset();
        Gesture = {};
        bViewSet = false;
        if (Track.active())
            Track.cancel();
        Action.stop();
        Court.stop();
        Sports.stop();
        SportKeys = {};
        LeaveSchool(false);
        ParkDriving();
        Flight.reset();
        ResetChallenge();
        Sim->metro.board();
        bAutoExit = false;
        Train->begin();
        bRide = true;
        RailPan = 0;
        RailPitch = 0.04;
        RailStartWorld = WorldTime;
        bRailManual = false;
        CameraStyle = 0;
        StationPath = TrackedBike = -1;
        Open(ENLPage::Play);
        Scene.SyncRail(false, false);
        Train->announcement = 0;
        AnnouncementTime = Scene.Sound(TEXT("next"), 0.65 * SoundVolume);
        return;
    }
    if (Code >= nl::ui::FirstTime && Code < 426) {
        const double times[] = {350.0, 486.0, 735.0, 1000.0, 1102.0, 1290.0};
        Sim->skytime = times[Code - nl::ui::FirstTime];
        return;
    }
    if (Code >= nl::ui::FirstWeather && Code < nl::ui::QuarterEarlier) {
        WeatherMode = Code - nl::ui::FirstWeather;
        return;
    }
    if (Code == nl::ui::QuarterEarlier || Code == nl::ui::QuarterLater) {
        Sim->skytime =
            std::fmod(Sim->skytime + 1440.0 + (Code == nl::ui::QuarterEarlier ? -15.0 : 15.0), 1440.0);
        return;
    }
    if (Code == nl::ui::NextClockRate) {
        Sim->clockRate = Sim->clockRate < 0.001 ? 0.1
                         : Sim->clockRate < 0.5 ? 2.0
                         : Sim->clockRate < 4.0 ? 12.0
                                                : 0.0;
        return;
    }
    if (Code >= nl::ui::FirstFlightSpeed && Code <= nl::ui::LastFlightSpeed) {
        const double speed[] = {4.0, 14.0, 42.0};
        Flight.speed = speed[Code - nl::ui::FirstFlightSpeed];
        return;
    }
    if (Code >= nl::ui::UniversityStation && Code <= nl::ui::XiejiadianStation) {
        const int stop = Code - nl::ui::UniversityStation;
        const auto& g = City.gates[stop * 2];
        FreeWarp({g.at(0.0, 2.47), g.level, (g.out * -1.0).yaw()}, -1);
        Note(TEXT("走近自动开闸  ·  F 可体验刷码    全线免票"), 3.0);
        return;
    }
}
