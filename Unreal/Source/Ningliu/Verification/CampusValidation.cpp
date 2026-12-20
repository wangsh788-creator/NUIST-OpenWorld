#include "NingliuMode.h"
#include "CampusReadings.h"
#include "Input/FrameInput.h"
#include "Save/JourneyLearning.inl"
#include "Save/JourneyContacts.inl"
#include "Save/JourneyField.inl"
#include "VehicleLens.h"
#include "PeopleSweep.h"
#include "Save/JourneyBag.inl"
#include "Dom/JsonObject.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Containers/StringConv.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/Guid.h"
#include "Sound/SoundWave.h"
#include "ProceduralMeshComponent.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

// Invoked only by the isolated -NingTest -NingVerify session. Its test slots
// are disposable. No desktop input or access to a player's saved journey.
void ANingliuMode::ValidateGameplay() {
    if (!bTest || !bReady || !Sim || !Train || !Navigator)
        return;
    int Tests = 0, Errors = 0, Frames = 0;
    auto expectResult = [&](bool OK, const TCHAR* What) {
        ++Tests;
        if (!OK) {
            ++Errors;
            const auto f = Sim->focus();
            UE_LOG(
                LogTemp, Error,
                TEXT(
                    "N219 VERIFY BAD %s x=%.3f z=%.3f h=%.3f car=%d station=%d step=%d gate=%d quest=%d bike=%d page=%d"),
                What, f.p.x, f.p.z, f.h, Sim->driving, StationPath, OnRoute, PassedGate, QuestStep, Bikes.stage,
                int(Page));
        }
        return OK;
    };
    auto frame = [&](double dt, nl::Commands c = nl::Commands{}) {
        ++Frames;
        Seconds += dt;
        PhaseSeconds += dt;
        ToastTime -= dt;
        ViewIdle += dt;
        AdvanceGameplay(dt, c);
        UpdateMission();
    };
    const auto original = Person;
    const double seconds = Seconds;
    // A costume change while the other avatar remains hidden used to make
    // a floating backpack visible at the last swimming position.
    for (int gender : {0, 1}) {
        SetTestShot(gender ? TEXT("swimfront") : TEXT("swimside"));
        Person.Gender = gender;
        Person.Glasses = true;
        Person.Bag = 0;
        ApplyLook();
        UpdateVisuals(1.0 / 60);
        FNLRig& who = People[gender];
        auto* bag = who.Bones.FindRef(TEXT("bag"));
        auto* glasses = who.Bones.FindRef(TEXT("glasses"));
        expectResult(who.Root && who.Root->IsVisible() && bag && !bag->IsVisible() && glasses &&
                         glasses->IsVisible(),
                     TEXT("swimming hides bag"));
        bFirst = true;
        UpdateVisuals(1.0 / 60);
        ApplyLook();
        UpdateVisuals(1.0 / 60);
        bool hidden = true;
        for (auto& rig : People) {
            TArray<USceneComponent*> parts;
            rig.Root->GetChildrenComponents(true, parts);
            for (auto* part : parts)
                if (part && part->IsVisible())
                    hidden = false;
        }
        expectResult(hidden, TEXT("first-person swim no stale accessory meshes"));
        bFirst = false;
        SendTo({-1359.0, 365.0}, 0.3, 0.07);
        UpdateVisuals(1.0 / 60);
        expectResult(bag && bag->IsVisible() && glasses && glasses->IsVisible(),
                     TEXT("land restores chosen accessories"));
    }
    Person = original;
    auto station = [&](int index, double dt) {
        Start(true);
        Train->begin(true, index / 2, index % 2 ? -1 : 1);
        for (int i = 0; i < 4.0 / dt && !Train->canExit(); ++i)
            frame(dt);
        expectResult(Train->canExit(), TEXT("arrival / doors"));
        Interact();
        UpdateMission();
        const auto& list = City.paths[index];
        if (!expectResult(!bRide && StationPath == index && list.size() > 1, TEXT("correct platform")))
            return false;
        bAutoExit = true;
        AutoLastIndex = -1;
        AutoProgress = 0;
        double elapsed = 0.0, held = 0.0;
        int taps = 0;
        while (bAutoExit && StationPath >= 0 && elapsed < 70.0) {
            const auto prev = Sim->player;
            frame(dt);
            elapsed += dt;
            const auto& pass = Sim->metro;
            if (!taps && pass.inside() && !pass.live() && OnRoute >= 9 &&
                City.gateAt(Sim->player, nl::TicketBank::holdDistance) == index / 2 * 2) {
                if ((prev.p - Sim->player.p).size2() < 1.0e-9)
                    held += dt;
                if (held > 4.0) {
                    expectResult(pass.journeys == 0 && bAutoExit && Sim->walking.size2() < 1.0e-9,
                                 TEXT("J waits for passenger tap"));
                    Interact();
                    ++taps;
                }
            }
        }
        expectResult(taps == 1 && !Sim->metro.inside() && Sim->metro.journeys == 1 &&
                         Sim->metro.lastExit == index / 2,
                     TEXT("one validated exit"));
        const auto pos = Sim->focus();
        double remaining = (pos.p - list.back().p).len();
        const bool success = StationPath < 0 && pos.h < 0.8 && remaining < 1.22;
        if (!success || FMath::Abs(60.0 * dt - 1.0) < 0.01)
            UE_LOG(LogTemp, Display,
                   TEXT("N219 VERIFY station=%d fps=%.0f time=%.2f distance=%.2f endError=%.3f"), index,
                   1.0 / dt, elapsed, Sim->metres, remaining);
        return expectResult(success, TEXT("J to street"));
    };
    for (double dt : {0.1, 1.0 / 30, 1.0 / 60, 1.0 / 144})
        for (int index = 0; index < 4; ++index)
            station(index, dt);
    // Walk each access route in reverse, from street to platform. No placement
    // calls or floor overrides between leaving street level and boarding.
    const auto returnTrip = [&](int site, double dt) {
        const int index = site ? 3 : 0;
        if (!station(index, dt))
            return;
        const auto& list = City.paths[index];
        const auto& g = City.gates[2 * site];
        const auto walkTo = [&](const nl::V& goal) {
            auto d = goal - Sim->focus().p;
            double limit = 2.2 + d.len() / 2.9;
            for (int n = 0; n * dt < limit && d.len() > 0.245; ++n) {
                nl::Commands input;
                input.view = d.yaw();
                input.throttle = nl::clamp(d.len() / 1.7, 0.1, 1.0);
                input.sprint = d.len() > 2.1;
                frame(dt, input);
                d = goal - Sim->focus().p;
            }
            return d.len() < 0.28;
        };
        bool arrived = true;
        for (int k = int(list.size()) - 2; k >= 9 && arrived; --k)
            arrived = walkTo(list[k].p);
        if (!expectResult(arrived && walkTo(g.at(0.0, 1.33)) && City.gateAt(Sim->player) == 2 * site &&
                              !Sim->metro.inside(),
                          TEXT("street to fare gates")))
            return;
        Interact();
        if (!expectResult(Sim->metro.live(), TEXT("return fare tap")))
            return;
        for (int k = 8; k >= 0 && arrived; --k)
            arrived = walkTo(list[k].p);
        if (!expectResult(arrived && Sim->metro.origin == site && IsAtStation(),
                          TEXT("enter and climb to the right platform")))
            return;
        Interact();
        if (!expectResult(bRide && Sim->metro.origin == site && Sim->metro.balance == 18,
                          TEXT("board after re-entry")))
            return;
        for (int n = 0; n * dt < 118.0 && (!Train->canExit() || Train->target == site); ++n)
            frame(dt);
        if (!expectResult(Train->canExit() && Train->target != site, TEXT("return train arrives")))
            return;
        Interact();
        bAutoExit = true;
        AutoLastIndex = -1;
        AutoProgress = 0;
        int taps = 0;
        for (int n = 0; n * dt < 68.0 && bAutoExit; ++n) {
            frame(dt);
            if (!taps && Sim->metro.inside() && OnRoute >= 9 &&
                City.gateAt(Sim->player, nl::TicketBank::holdDistance) == 2 * (1 - site)) {
                ++taps;
                Interact();
            }
        }
        const auto& f = Sim->metro;
        expectResult(taps == 1 && f.lastOrigin == site && f.lastExit == 1 - site && f.balance == 16 &&
                         f.journeys == 2 && !f.inside() && Sim->player.h < 0.42,
                     TEXT("second exit, correct fare and stations"));
    };
    for (double dt : {0.1, 1.0 / 60, 1.0 / 144})
        for (int site : {0, 1})
            returnTrip(site, dt);
    Start(false);
    for (int i = 0; i < 60 * 90 && !Train->canExit(); ++i)
        frame(1.0 / 60);
    expectResult(Train->canExit() && Train->target == 0, TEXT("real time first stop"));
    Train->leave();
    for (int i = 0; i < 60 * 95 && (Train->target != 1 || !Train->canExit()); ++i)
        frame(1.0 / 60);
    expectResult(Train->target == 1 && Train->canExit(), TEXT("continue to Xiejiadian"));
    Board(1, -1);
    for (int i = 0; i < 60 * 95 && (Train->target != 0 || !Train->canExit()); ++i)
        frame(1.0 / 60);
    expectResult(Train->target == 0 && Train->direction == -1 && Train->canExit(), TEXT("ride back"));
    Interact();
    expectResult(StationPath == 1 && !bRide, TEXT("return platform"));
    bAutoExit = true;
    nl::Commands manual;
    manual.throttle = 1;
    manual.view = ViewYaw;
    frame(0.02, manual);
    expectResult(!bAutoExit, TEXT("manual exit override"));

    auto follow = [&](nl::V target) {
        const auto from = Sim->focus();
        const auto points = Navigator->path(from.p, target, false, from.h, 0.07, false);
        if (!expectResult(points.size() >= 2, TEXT("pedestrian path")))
            return false;
        for (size_t j = 1; j < points.size(); ++j) {
            auto d = points[j] - Sim->focus().p;
            double limit = 2.8 + d.len() / 3.0;
            for (int n = 0; n < 60 * limit && d.len() > 0.46; ++n) {
                nl::Commands c;
                c.view = d.yaw();
                c.throttle = nl::clamp(d.len() / 1.13, 0.13, 1.0);
                c.sprint = true;
                frame(1.0 / 60, c);
                d = points[j] - Sim->focus().p;
            }
            if (d.len() > 0.53) {
                UE_LOG(LogTemp, Display,
                       TEXT("N219 VERIFY blocked %.2f %.2f -> %.2f %.2f final %.2f %.2f distance %.2f"),
                       points[j - 1].x, points[j - 1].z, points[j].x, points[j].z, target.x, target.z, d.len());
                return expectResult(false, TEXT("walk route"));
            }
        }
        return expectResult((Sim->focus().p - target).len() < 3.25, TEXT("arrived on foot"));
    };
    for (int gate = 1; gate <= 2; ++gate) {
        if (!station(0, 1.0 / 60))
            continue;
        auto run = [&](std::initializer_list<nl::V> goals) {
            for (const auto& g : goals)
                if (!follow(g))
                    return false;
            return true;
        };
        const bool arrived =
            gate == 1 ? run({{-1344.17, 453.2}, {-1351.07, 405.98}, {-1359.0, 365.0}, {-1527.34, 253.46}})
                      : run({{-1083.2, 165.8},
                             {-1122.72, 139.88},
                             nl::V{-1122.72, 139.88} - nl::right(0.22649) * 15.0,
                             {-1527.34, 253.46}});
        if (!arrived)
            continue;
        expectResult(PassedGate == gate && NearStory() && QuestStep == 2 && Sim->skytime < 1050,
                     TEXT("arrive via selected gate"));
        // Park a vehicle beside the player, as when dismounting in the plaza.
        Sim->cars[nl::BikeFleet::own].pose = {Sim->player.p + nl::right(0.2) * 1.33, Sim->player.h, 0.2};
        expectResult(Sim->closestCar() == nl::BikeFleet::own, TEXT("bike next to group"));
        Interact();
        expectResult(Page == ENLPage::Photo && bPausedStory, TEXT("photo has priority on foot"));
        UE_LOG(LogTemp, Display, TEXT("N219 VERIFY entrance=%d walked=%.2fm time=%.1f clock=%.2f"), PassedGate,
               Sim->metres, WorldTime, Sim->skytime);
    }
    // A detour can run over the promised time. Keep the photo available
    // and do not ask for a deadline that has already passed.
    Start(true);
    SendTo({-1359.0, 365.0}, -0.13, 0.055);
    PassedGate = 1;
    QuestStep = 2;
    Sim->skytime = 1049.0;
    WorldTime = 570.0;
    UpdateMission();
    expectResult(QuestLine.Contains(TEXT("17:30")) && !LateForPhoto(), TEXT("photo appointment before 17:30"));
    Sim->skytime = 1051.0;
    WorldTime = 590.0;
    UpdateMission();
    expectResult(QuestLine.Contains(TEXT("还在")) && LateForPhoto(), TEXT("late arrival hint"));
    Sim->skytime = 2.0;
    WorldTime = 4500.0;
    UpdateMission();
    expectResult(QuestLine.Contains(TEXT("还在")) && LateForPhoto(), TEXT("appointment survives midnight"));
    SendTo({-1527.34, 253.46}, -0.14, 0.055);
    UpdateMission();
    Interact();
    expectResult(Page == ENLPage::Photo && bPausedStory, TEXT("late arrival still allows group photo"));
    Start(true);
    Person.Name = TEXT("小南");
    Person.Glasses = true;
    Person.College = 4;
    Person.Hair = 2;
    const auto oldPlayer = Sim->player;
    const auto oldTrain = Train->position;
    Sandbox();
    Teleport(0);
    NewCar(1);
    expectResult(!bRide && Sim->metro.express && Sim->driving >= 0,
                 TEXT("sandbox leaves paid area and boards bus"));
    SendTo({-1171.5, 464.6}, -1.42);
    NewCar(1);
    expectResult(bSandbox && Sim->driving >= 0 && !City.inCampusAt(Sim->focus().p, Sim->focus().h),
                 TEXT("shuttle available outside campus"));
    Teleport(2);
    NewCar(1);
    expectResult(Sim->driving >= 0 && Sim->cars[Sim->driving].type == nl::Type::Shuttle &&
                     City.inCampusAt(Sim->focus().p, Sim->focus().h),
                 TEXT("call shuttle at plaza"));
    Teleport(12);
    NewCar(0);
    expectResult(Sim->driving >= 0 && Sim->cars[Sim->driving].type == nl::Type::Sedan && Sim->focus().h < 0.55,
                 TEXT("car in office garage"));
    Sandbox();
    expectResult(!bSandbox && bRide && Sim->driving == -1 && (Sim->player.p - oldPlayer.p).len() < 0.001 &&
                     std::abs(Train->position - oldTrain) < 0.001 && Person.Name == TEXT("小南") &&
                     Person.Glasses && Person.College == 4 && Person.Hair == 2,
                 TEXT("F5 restore student and rail journey"));
    const FString slot = SaveText();
    expectResult(!LoadText(TEXT("{\"version\":3}")) && SaveText() == slot,
                 TEXT("bad slot leaves world unchanged"));
    // 这里已坐上 S8。候选坏档即使通过了碰撞和车辆检查，也不能把当前行程换掉。
    {
        const auto* liveRun = Sim.Get();
        const auto* liveDamage = City.damage;
        const auto unchanged = [&]() {
            return Sim.Get() == liveRun && City.damage == liveDamage && SaveText() == slot;
        };
        expectResult(LoadText(slot, true) && unchanged(), TEXT("valid preview keeps the live journey"));
        const auto badNumber = [&](const TCHAR* key, double value) {
            TSharedPtr<FJsonObject> bad;
            if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(slot), bad) || !bad)
                return false;
            bad->SetNumberField(key, value);
            FString json;
            FJsonSerializer::Serialize(bad.ToSharedRef(), TJsonWriterFactory<>::Create(&json));
            return !LoadText(json, true) && unchanged() && !LoadText(json) && unchanged();
        };
        expectResult(badNumber(TEXT("ride"), 0.5), TEXT("reject fractional rail occupancy"));
        expectResult(badNumber(TEXT("libraryNorth"), 1), TEXT("reject library floor while aboard"));
        expectResult(badNumber(TEXT("conduct"), 1.25), TEXT("reject malformed conduct after cabin checks"));
    }
    TSharedPtr<FJsonObject> obj;
    if (FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(slot), obj) && obj.IsValid()) {
        auto cars = obj->GetArrayField(TEXT("vehicles"));
        cars.SetNum(10);
        obj->SetNumberField(TEXT("version"), 2);
        obj->RemoveField(TEXT("bikeFleet"));
        obj->SetArrayField(TEXT("vehicles"), cars);
        FString legacy;
        FJsonSerializer::Serialize(obj.ToSharedRef(), TJsonWriterFactory<>::Create(&legacy));
        expectResult(LoadText(legacy) && Sim->cars.size() == 58 && Person.College == 4 && bRide,
                     TEXT("v2 to v3 migration"));
    } else
        expectResult(false, TEXT("valid json slot"));
    Start(true);
    const auto e = Sim->cars[11].pose;
    SendTo(e.p + nl::front(e.ang) * 1.42, nl::turn(e.ang + nl::halfTurn), e.h);
    Interact();
    expectResult(Page == ENLPage::Scan && ScanId == 11 && Bikes.pending == 11 && Bikes.scanned == -1,
                 TEXT("no charge before scan"));
    auto scan = [&](int bike) {
        BikeAction(nl::ui::ScanBike);
        for (int i = 0; i < 20; ++i)
            frame(1.0 / 60);
        expectResult(ScanEnd > 0 && Bikes.scanned < 0 && Sim->driving == -1, TEXT("private while scanning"));
        for (int i = 0; i < 33; ++i)
            frame(1.0 / 60);
        expectResult(Bikes.scanned == bike && Sim->driving == -1 && ScanEnd == 0, TEXT("finished local scan"));
    };
    scan(11);
    BikeAction(nl::ui::UnlockBike);
    expectResult(Sim->driving == -1 && Bikes.charge(11) == 0, TEXT("empty scooter refused"));
    BikeAction(nl::ui::AnotherBike);
    expectResult(Bikes.pending == 12 && ScanId == 12 && Bikes.scanned == -1, TEXT("replacement is unscanned"));
    scan(12);
    BikeAction(nl::ui::UnlockBike);
    expectResult(Sim->driving == 12 && Page == ENLPage::Play && Bikes.charge(12) > 0,
                 TEXT("ride second scooter"));
    auto driving = SaveText();
    const double charge = Bikes.charge(12);
    Interact();
    expectResult(Sim->driving == -1 && Bikes.scanned == -1, TEXT("return clears previous scan"));
    expectResult(LoadText(driving) && Sim->driving == 12 && Bikes.scanned == 12 &&
                     std::abs(Bikes.charge(12) - charge) < 0.001,
                 TEXT("save while riding"));
    Sandbox();
    Teleport(2);
    BikeAction(nl::ui::Bikes);
    BikeAction(nl::ui::ToggleRecovery);
    UpdateMission();
    RouteUpdate();
    expectResult(Bikes.stage == 1 && Goal.IsSet && !City.inCampusAt(Goal.Location, Goal.Height) &&
                     !Route.empty(),
                 TEXT("recover private bike outside campus"));
    const auto own = Sim->cars[1].pose;
    SendTo(own.p - nl::front(own.ang) * 1.54, own.ang, own.h);
    Interact();
    UpdateMission();
    expectResult(Bikes.pushing(*Sim) && Goal.IsSet, TEXT("collect and push"));
    double top = 0.0;
    int registrations = 0;
    for (int i = 0; i < 60 * 50 && Bikes.stage == 2; ++i) {
        const auto a = Sim->focus();
        nl::Commands c;
        c.throttle = 1;
        c.steer = nl::clamp(nl::turn((nl::BikeFleet::gate - a.p).yaw() - a.ang) * 2.25, -1.0, 1.0);
        frame(1.0 / 60, c);
        top = std::max(top, (Sim->focus().p - a.p).len() * 60);
        if (GuardHere() >= 0 && Bikes.canRegister(*Sim, GuardHere()) && registrations == 0) {
            const int post = GuardHere();
            expectResult(!Bikes.hasPermit(1) && Bikes.canRegister(*Sim, post),
                         TEXT("optional guard inspection"));
            Inspect(false);
            expectResult(Page == ENLPage::Inspection, TEXT("open inspection"));
            Act(nl::ui::ConfirmInspection);
            ++registrations;
            expectResult(Sim->escort == post && Page == ENLPage::Play, TEXT("one time escort"));
        }
    }
    expectResult(registrations == 1 && Sim->escort < 0 && !Bikes.hasPermit(1), TEXT("walk pass consumed"));
    expectResult(Bikes.stage == 3 && top < 1.851 && top > 1.72 && Sim->driving == 1,
                 TEXT("walk into campus before ride"));
    for (int i = 0; i < 60 * 30 && Bikes.stage == 3; ++i) {
        const auto a = Sim->focus();
        auto d = nl::BikeFleet::rack - a.p;
        if (d.len() < 4.33 && std::abs(Sim->cars[1].speed) < 3.7)
            break;
        nl::Commands c;
        c.throttle = Sim->cars[1].speed < 3.4 ? 0.88 : 0.12;
        c.brake = d.len() < 4.0;
        c.steer = nl::clamp(nl::turn(d.yaw() - a.ang) * 2.1, -1.0, 1.0);
        frame(1.0 / 60, c);
    }
    Interact();
    UpdateMission();
    expectResult(Bikes.stage == 4 && Sim->driving < 0 && Bikes.legal(*Sim), TEXT("park at marked rack"));
    Sandbox();
    expectResult(!bSandbox && Sim->driving == 12 && Bikes.stage == 0 && Bikes.scanned == 12,
                 TEXT("sandbox cannot change story bike"));
    // Gate checks in the actual gameplay loop, including switching modes
    // and suspending an opening animation between input and the crossing.
    for (int i = 0; i < int(City.gates.size()); ++i) {
        Start(true);
        const auto& g = City.gates[i];
        SendTo(g.at(0.0, 1.41), (g.out * -1.0).yaw(), g.level);
        nl::Commands walkIn;
        walkIn.view = ViewYaw;
        walkIn.throttle = 1;
        walkIn.sprint = true;
        for (int n = 0; n < 80; ++n)
            frame(1.0 / 60, walkIn);
        expectResult(!Sim->metro.inside() && Sim->metro.blocked && g.depth(Sim->player.p) > 0.34,
                     TEXT("paid barrier stops walker"));
        NewCar(0);
        expectResult(Sim->driving < 0 && !Sim->metro.inside(), TEXT("no vehicle on concourse in story"));
        Sandbox();
        NewCar(0);
        expectResult(Sim->driving >= 0 && !Sim->metro.inside() && Sim->focus().h < 1.0,
                     TEXT("free transfer from concourse to street vehicle"));
        Sandbox();
        Sim->metro.balance = 0;
        Interact();
        expectResult(Page == ENLPage::TransitCard && !Sim->metro.live(),
                     TEXT("zero balance cannot arm turnstile"));
        Act(nl::ui::TopUp);
        Act(nl::ui::TapFare);
        expectResult(Page == ENLPage::Play && Sim->metro.balance == 20 && Sim->metro.live(),
                     TEXT("local card refill and gate tap"));
        for (int n = 0; n < 34; ++n)
            frame(1.0 / 60);
        const auto half = SaveText();
        const double slide = Sim->metro.slide;
        expectResult(LoadText(half) && slide > 0.015 && slide < 1.0 &&
                         Sim->metro.phase == nl::MetroPass::Opening &&
                         std::abs(slide - Sim->metro.slide) < 1.0e-5,
                     TEXT("load in-flight gate"));
        for (int n = 0; n < 38; ++n)
            frame(1.0 / 60, walkIn);
        expectResult(Sim->metro.inside() && Sim->metro.site == g.station && Sim->metro.origin == g.station &&
                         g.depth(Sim->player.p) < -0.4,
                     TEXT("entered from street"));
        ResetOnFoot();
        expectResult(City.paidSite(Sim->player) == g.station, TEXT("reset stays paid"));
        Sim->place(g.at(0.0, -1.47), g.out.yaw(), g.level);
        Interact();
        walkIn.view = g.out.yaw();
        for (int n = 0; n < 70; ++n)
            frame(1.0 / 60, walkIn);
        expectResult(!Sim->metro.inside() && Sim->metro.journeys == 1 && Sim->metro.lastOrigin == g.station,
                     TEXT("paired fare taps"));
        expectResult(Journal.entry(nl::Footprint::MetroExit).visits == 1,
                     TEXT("only a completed exit stamps S8"));
        const auto exitSave = SaveText();
        expectResult(LoadText(exitSave) && Sim->metro.balance == 18 && !Sim->metro.inside() &&
                         Sim->metro.journeys == 1,
                     TEXT("one fare across save and restore"));
        ResetOnFoot();
        expectResult(City.paidSite(Sim->player) < 0, TEXT("reset stays outside"));
    }
    for (int shared : {0, 1}) {
        Start(true);
        SendTo({-1171.5, 464.6}, -1.42);
        BikeAction(nl::ui::Bikes);
        BikeAction(nl::ui::OwnBike + shared);
        Act(nl::ui::GateChallenge);
        expectResult(Sim->returnBike < 0 && Sim->driving == -1, TEXT("no challenges outside sandbox"));
        Sandbox();
        BikeAction(nl::ui::Bikes);
        BikeAction(nl::ui::OwnBike + shared);
        Act(nl::ui::GateChallenge);
        if (shared) {
            expectResult(Page == ENLPage::Play && Bikes.hasPermit(Sim->driving),
                         TEXT("sandbox immediately rides a shared bicycle"));
        }
        expectResult(Sim->driving >= 0 && Sim->driving == Sim->returnBike && !Bikes.pushing(*Sim),
                     TEXT("gate challenge started"));
        Inspect(false);
        Act(nl::ui::RushGate);
        expectResult(Page == ENLPage::Play && Sim->forcing, TEXT("choose rush"));
        for (int n = 0; n < 180; ++n)
            frame(1.0 / 60);
        expectResult(Sim->breaches == 1 && !Sim->forcing && Sim->returnBike == -1 &&
                         City.inCampusAt(Sim->focus().p, Sim->focus().h) && !Bikes.hasPermit(1),
                     TEXT("force entry without permit change"));
        Sandbox();
        expectResult(!bSandbox && !Sim->breaches && Sim->returnBike == -1 && Sim->driving < 0,
                     TEXT("sandbox drill isolated"));
    }
    // Migrate a save created before fares and campus boundaries existed.
    auto oldArchive = [&]() {
        TSharedPtr<FJsonObject> fields;
        FString json = SaveText();
        if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(json), fields) || !fields.IsValid())
            return false;
        for (const TCHAR* name :
             {TEXT("fareOrigin"), TEXT("fareBalance"), TEXT("fareBank"), TEXT("fareSite"), TEXT("farePhase"),
              TEXT("fareTime"), TEXT("fareSlide"), TEXT("fareLane"), TEXT("fareDir"), TEXT("fareCrossed"),
              TEXT("escort"), TEXT("escortSide"), TEXT("lastOrigin"), TEXT("lastExit"), TEXT("journeys")})
            fields->RemoveField(name);
        FString legacy;
        FJsonSerializer::Serialize(fields.ToSharedRef(), TJsonWriterFactory<>::Create(&legacy));
        return LoadText(legacy);
    };
    SetTestShot(TEXT("platform"));
    expectResult(oldArchive() && IsAtStation() && Sim->metro.origin == 2 && Sim->metro.balance == 20,
                 TEXT("legacy passenger starts within paid zone"));
    for (int id : {1, 12}) {
        Start(true);
        const nl::V outside{-1171.5, 464.6};
        SendTo(outside, -1.42);
        auto& bike = Sim->cars[id];
        bike.home = bike.pose = Sim->player;
        Sim->driving = id;
        Bikes.scanned = id == 1 ? -1 : id;
        expectResult(oldArchive() && Sim->driving < 0 && !Sim->metro.inside() && Bikes.scanned == -1 &&
                         (Sim->player.p - outside).len() < 0.5 &&
                         City.inCampusAt(Sim->cars[id].pose.p, Sim->cars[id].pose.h) &&
                         City.inCampusAt(Sim->cars[id].home.p, Sim->cars[id].home.h),
                     TEXT("old off-campus bike returned, passenger remains on street"));
    }
    {
        Start(true);
        const auto out = nl::right(-0.129).cw();
        const auto arch = nl::City::oldArch;
        SendTo(arch - out * 5.0, out.yaw(), 0.055);
        Sim->cars[1].pose = Sim->player;
        Sim->driving = 1;
        Bikes.previous = 1;
        Inspect(false);
        expectResult(GuardHere() < 0 && Page == ENLPage::Play && City.guards.size() == 18,
                     TEXT("unattended historic arch, no inspection"));
        nl::Commands ride;
        ride.throttle = 1.0;
        for (int n = 0; n < 225 && (Sim->focus().p - arch).dot(out) < 5.0; ++n)
            frame(1.0 / 60, ride);
        expectResult(Sim->guardStop < 0 && Sim->escort < 0 && Sim->breaches == 0 &&
                         (Sim->focus().p - arch).dot(out) > 4.0 && GuardHere() < 0 && !Bikes.hasPermit(1),
                     TEXT("unrestricted ride through historic arch without a permit"));
        const auto& valley = City.guards[nl::City::valleyPost];
        expectResult(nl::City::currentPost(17.0) < 0 && nl::City::currentPost(18.0) == nl::City::valleyPost &&
                         nl::City::savedPost(nl::City::valleyPost) == 18 && valley.gate == 16 &&
                         City.checkpoint({valley.center, 0.055, 0.0}) == nl::City::valleyPost,
                     TEXT("old inspections retired, independent perimeter preserved"));
    }
    for (int shared : {0, 1}) {
        Start(true);
        SendTo({-1171.5, 464.6}, -1.42);
        Sandbox();
        const auto prior = Sim->cars;
        BikeAction(nl::ui::Bikes);
        BikeAction(nl::ui::OwnBike + shared);
        Act(nl::ui::GateChallenge);
        const int id = Sim->returnBike;
        if (!expectResult(Bikes.valid(id), TEXT("cancel test setup")))
            continue;
        const auto delivery = Sim->cars[id].pose;
        Inspect(false);
        Act(nl::ui::ConfirmInspection);
        expectResult(Sim->escort >= 0 && !Bikes.canRush(*Sim, Sim->escort, true),
                     TEXT("push and rush are exclusive"));
        Interact();
        expectResult(Sim->returnBike == -1 && Sim->escort == -1 && Sim->driving < 0 && Sim->breaches == 0 &&
                         Bikes.scanned == -1 && (delivery.p - Sim->cars[id].pose.p).len() < 0.001 &&
                         prior.size() == Sim->cars.size(),
                     TEXT("can park delivery outside in free roam"));
        Sandbox();
        expectResult((prior[id].pose.p - Sim->cars[id].pose.p).len() < 0.001,
                     TEXT("delivery restored exactly once when returning to story"));
    }
    // Route from both kinds of bike at every outbound stop to legal parking.
    for (int i = 0; i < int(City.guards.size()); ++i)
        for (int vehicle : {1, 4}) {
            const auto& g = City.guards[i];
            if (g.internal())
                continue;
            Start(true);
            const auto side = g.out.cw();
            const auto from = g.center +
                              side * (i == 9           ? 2.24
                                      : g.markedRoad() ? g.cycleLane
                                                       : 0.0) -
                              g.out * 3.13;
            SendTo(from, g.out.yaw(), 0.055);
            Sim->cars[vehicle].pose = {from, 0.055, g.out.yaw()};
            Sim->driving = vehicle;
            if (vehicle != 1)
                Bikes.scanned = vehicle;
            Inspect(false);
            expectResult(Page == ENLPage::Inspection && CanMarkBay(i) && GuardHere() == i,
                         TEXT("gate parking choice"));
            Act(nl::ui::ParkByGate);
            expectResult(Page == ENLPage::Play && Pin.ParkingPost == i && Route.size() >= 2 &&
                             (Route.back() - g.bay).len() < 0.1 && RouteLength < 79.0,
                         TEXT("reachable parking on same side"));
            if (i == 2) {
                const auto parkingSave = SaveText();
                expectResult(LoadText(parkingSave) && Pin.ParkingPost == i && Sim->driving == vehicle,
                             TEXT("restore bay guidance"));
            }
            Sim->cars[vehicle].pose = {g.bay + side * (vehicle == 1 ? -0.71 : 0.71), 0.055, g.out.yaw()};
            frame(1.0 / 60);
            expectResult(Pin.ParkingPost == i && Hint().Contains(TEXT("停车位")) &&
                             (vehicle != 1 || Bikes.legal(*Sim)),
                         TEXT("paint matches parking logic"));
            Interact();
            frame(1.0 / 60);
            expectResult(!Pin.IsSet && Sim->driving == -1 && Bikes.scanned == -1 &&
                             (vehicle != 1 || Bikes.legal(*Sim)),
                         TEXT("marked bay dismount and release"));
        }
#include "SchoolValidation.inl"
#include "OufangValidation.inl"
#include "ChangwangValidation.inl"
#include "MingdeValidation.inl"
#include "LibraryValidation.inl"
    nl::study_save::Verify(expectResult);
    nl::contact_save::Verify(expectResult);
    nl::contact_save::VerifyWorld(*this, expectResult);
    nl::field_save::Verify(expectResult);
    nl::field_save::VerifyWorld(*this, expectResult);
#include "RiderValidation.inl"
#include "ReturnValidation.inl"
#include "ActionValidation.inl"
    {
        Start(true);
        EnableFreedom();
        for (int field = 0; field < nl::outdoor::count; ++field)
            for (int side : {-1, 1}) {
                const auto loc = nl::outdoor::position(field);
                const double facing = nl::turn((side > 0 ? 0.0 : nl::halfTurn) - loc.angle);
                SendTo(nl::outdoor::court(field, 0.0, side * 6.0), facing, loc.deck);
                ToggleCourt();
                expectResult(Court.active() && Court.courtId == field && Court.aligned && Court.end == side &&
                                 Court.playable(),
                             TEXT("outdoor basket recognises player height and heading"));
                const auto aim = Court.world(Court.hoop(side));
                expectResult((aim.p - nl::outdoor::court(field, 0.0, side * nl::feng::goalY)).len() < 0.001 &&
                                 std::abs(aim.h - loc.deck - (nl::feng::goalH - nl::feng::deck)) < 0.001,
                             TEXT("outdoor basket height and net position"));
                for (int n = 0; n < 130; ++n) {
                    bCourtHeld = n >= 10 && n < 32;
                    bCourtTap = n == 10;
                    frame(1.0 / 30.0);
                    if (n == 20 || n == 65 || n == 90) {
                        DrawCourt();
                        UpdateCamera(1.0 / 30.0);
                    }
                }
                expectResult(Court.ready() && Court.made == 1 && Court.points == 2 && Court.attempts == 1,
                             TEXT("outdoor shot score and rebound"));
                ToggleCourt();
            }
        UE_LOG(LogTemp, Display, TEXT("N219 VERIFY Fengyun courts=8 rims=16"));
    }
#include "ImpactValidation.inl"
#include "DriveValidation.inl"
#include "PhotoValidation.inl"
#include "TravelValidation.inl"
#include "JournalValidation.inl"
#include "FieldValidation.inl"
#include "HandbookValidation.inl"
#include "TravelValidation06.inl"
#include "BreakArchiveValidation.inl"
#include "BreakValidation.inl"
#include "PostureValidation.inl"
#include "TraversalValidation.inl"
#include "StoryValidation.inl"
#include "ContactValidation.inl"
#include "InputValidation.inl"
#include "SemesterValidation.inl"
    // Exercise the on-disk path with a unique QA directory only.
    VerificationSlots = TestDir / TEXT("TemporarySaves") / FGuid::NewGuid().ToString(EGuidFormats::Digits);
    bHasSave = false;
    expectResult(!HasSavedJourney(), TEXT("clean verification slot"));
    Act(nl::ui::NewProfile);
    Person.Name = TEXT("小南");
    Act(nl::ui::BeginJourney);
    expectResult(bRide && bHasSave && HasSavedJourney() && Page == ENLPage::Play, TEXT("initial save"));
    SendTo({-1359.0, 365.0}, 0.3, 0.07);
    nl::Commands leap;
    leap.jump = true;
    leap.throttle = 1;
    leap.view = 0.34;
    frame(1.0 / 60, leap);
    leap.jump = false;
    const double firstAir = Sim->player.h;
    const FString firstJump = SaveText();
    expectResult(LoadText(firstJump) && !Sim->onFloor && std::abs(Sim->player.h - firstAir) < 1.0e-5,
                 TEXT("first airborne frame preserved"));
    frame(1.0 / 12, leap);
    const auto snapshot = Sim->player;
    const double vertical = Sim->lift;
    const auto walk = Sim->walking;
    const auto retained = SaveText();
    Sandbox();
    Teleport(1);
    expectResult(bSandbox && !Save(false), TEXT("sandbox cannot overwrite"));
    FString content;
    auto fileMatches = [&](const FString& name, const FString& expected) {
        return FFileHelper::LoadFileToString(content, *(VerificationSlots / name)) && content == expected;
    };
    expectResult(fileMatches(TEXT("BeforeSandbox.json"), retained) &&
                     fileMatches(TEXT("Arrival.json"), retained),
                 TEXT("F5 backs up current frame"));
    StoryBackup.Empty();
    Sandbox();
    expectResult(!bSandbox && !bRide && std::abs(Sim->lift - vertical) < 0.0001 &&
                     (walk - Sim->walking).len() < 0.0001 && (snapshot.p - Sim->player.p).len() < 0.0001 &&
                     std::abs(snapshot.h - Sim->player.h) < 0.001,
                 TEXT("resume during jump from disk"));
    // Synthetic indoor frames in the same disposable -NingTest slots.
    {
        School.enter(0);
        School.pos = {-22.8021, -1.9656};
        School.smoothHeight = School.ground(School.pos);
        School.sync(*Sim);
        nl::Commands towardWall;
        towardWall.throttle = 1.0;
        towardWall.sprint = true;
        towardWall.view = 1.283558424;
        School.walk(*Sim, 0.08, towardWall);
        expectResult(School.canStand(School.pos) && LoadText(SaveText(), true),
                     TEXT("wall contact can round trip"));
        School.pos = {-22.43335074, -1.9194};
        School.sync(*Sim);
        const FString oldCorner = SaveText();
        expectResult(!School.canStand(School.pos) && LoadText(oldCorner) && School.site == 0 &&
                         School.here() == 0 && School.canStand(School.pos) && LoadText(SaveText(), true),
                     TEXT("repair pre-fix furniture contact in the same classroom"));
        School.pos = {999.0, 999.0};
        School.sync(*Sim);
        const auto untouchedBackup = StoryBackup;
        expectResult(!Save(false) && !bSandbox, TEXT("invalid snapshot rejected by normal save"));
        Sandbox();
        expectResult(!bSandbox && StoryBackup == untouchedBackup && School.site == 0 && School.pos.x == 999.0,
                     TEXT("F5 rejects unplayable snapshot before switching or replacing memory"));
        expectResult(fileMatches(TEXT("Arrival.json"), retained) &&
                         fileMatches(TEXT("LastGood.json"), retained) &&
                         fileMatches(TEXT("BeforeSandbox.json"), retained),
                     TEXT("invalid snapshot preserves all three good slots"));
        expectResult(LoadText(retained) && !School.active() && !bRide, TEXT("valid frame remains resumable"));
    }
    Act(nl::ui::SaveAndGoHome);
    const FString beforeNew = SaveText();
    Act(nl::ui::NewProfile);
    Act(nl::ui::BeginJourney);
    expectResult(bConfirmJourney && Page == ENLPage::Profile && PageChoice == nl::ui::CancelRestart,
                 TEXT("default protect previous journey"));
    Act(nl::ui::CancelRestart);
    expectResult(!bConfirmJourney && fileMatches(TEXT("Arrival.json"), beforeNew),
                 TEXT("cancel keeps exact bytes"));
    Person.Name = TEXT("小北");
    Act(nl::ui::BeginJourney);
    Act(nl::ui::ConfirmRestart);
    expectResult(!bConfirmJourney && bRide && bGameStarted &&
                     fileMatches(TEXT("PreviousJourney.json"), beforeNew),
                 TEXT("new journey protected"));
    Act(nl::ui::SaveAndGoHome);
    Act(nl::ui::StartRoaming);
    Teleport(12);
    Sandbox();
    expectResult(!bSandbox && bRide && Person.Name == TEXT("小北"), TEXT("quick roam back to existing slot"));
    // A deliberately malformed copy in this throwaway directory must not damage its backup.
    if (!VerificationSlots.IsEmpty() && VerificationSlots.StartsWith(TestDir)) {
        bool wrote = FFileHelper::SaveStringToFile(TEXT("{"), *(VerificationSlots / TEXT("Arrival.json")));
        expectResult(wrote && Resume() && Person.Name == TEXT("小北") && bRide,
                     TEXT("recover most recent story from mirrored frame"));
        wrote = FFileHelper::SaveStringToFile(TEXT("{}"), *(VerificationSlots / TEXT("LastGood.json")));
        expectResult(wrote && Resume() && Person.Name == TEXT("小南") && !bRide,
                     TEXT("recover truncated test slots from sandbox backup"));
        wrote = FFileHelper::SaveStringToFile(TEXT("{"), *(VerificationSlots / TEXT("BeforeSandbox.json")));
        expectResult(wrote && Resume() && Person.Name == TEXT("小南") && !bRide,
                     TEXT("recover previous journey independently of sandbox backup"));
        Save(false);

        // All fixtures originate in this test world. In particular, never use
        // a local player's journey to exercise a legacy save format.
        const auto encodeFixture = [](const TSharedPtr<FJsonObject>& fields) {
            FString json;
            FJsonSerializer::Serialize(fields.ToSharedRef(), TJsonWriterFactory<>::Create(&json));
            return json;
        };
        const auto writeFixture = [&](const TCHAR* name, const FString& json) {
            return !json.IsEmpty() &&
                   FFileHelper::SaveStringToFile(json, *(VerificationSlots / name),
                                                 FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        };
        const auto sameBytes = [&](const TCHAR* name, const FString& json) {
            TArray<uint8> bytes;
            FTCHARToUTF8 utf8(*json);
            return !json.IsEmpty() && FFileHelper::LoadFileToArray(bytes, *(VerificationSlots / name)) &&
                   bytes.Num() == utf8.Length() &&
                   FMemory::Memcmp(bytes.GetData(), utf8.Get(), bytes.Num()) == 0;
        };
        Act(nl::ui::NewProfile);
        Person.Name = TEXT("迁移样例");
        Start(true);
        const FString trainSeed = SaveText();
        const auto parkedBike = Sim->cars[4].pose;
        SendTo(parkedBike.p + nl::front(parkedBike.ang) * 1.5, parkedBike.ang, parkedBike.h);
        Sim->driving = Bikes.previous = Bikes.scanned = 4;
        Bikes.slots[4].battery = 37.0;
        QuestStep = 2;
        PassedGate = 1;
        Sim->metro.balance = 16;
        Sim->skytime = 1017.0;
        const FString bikeSeed = SaveText();
        FString legacyV3;
        for (int version : {2, 3}) {
            TSharedPtr<FJsonObject> fields;
            if (!expectResult(FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(bikeSeed), fields) &&
                                  fields,
                              TEXT("parse synthetic bike journey")))
                continue;
            // This outdoor sample has never entered a classroom or received a notice.
            for (const TCHAR* key : {TEXT("watchClock"), TEXT("watchAlert"), TEXT("watchCooldown"),
                                     TEXT("quietTime"), TEXT("wallGoal"), TEXT("roomControls")})
                fields->RemoveField(key);
            fields->SetNumberField(TEXT("version"), version);
            fields->SetNumberField(TEXT("photoCount"), 10 + version);
            if (version == 2) {
                auto vehicles = fields->GetArrayField(TEXT("vehicles"));
                if (!expectResult(vehicles.Num() == 58, TEXT("v3 fleet before projecting v2")))
                    continue;
                vehicles.SetNum(10);
                for (const auto& value : vehicles)
                    for (const TCHAR* key :
                         {TEXT("home"), TEXT("speed"), TEXT("slide"), TEXT("spin"), TEXT("vert"), TEXT("pitch"),
                          TEXT("roll"), TEXT("steer"), TEXT("steerYaw"), TEXT("brake"), TEXT("air")})
                        value->AsObject()->RemoveField(key);
                fields->SetArrayField(TEXT("vehicles"), vehicles);
                fields->RemoveField(TEXT("bikeFleet"));
                for (const TCHAR* key :
                     {TEXT("fareOrigin"), TEXT("fareBalance"), TEXT("fareBank"), TEXT("fareSite"),
                      TEXT("farePhase"), TEXT("fareTime"), TEXT("fareSlide"), TEXT("fareLane"), TEXT("fareDir"),
                      TEXT("fareCrossed"), TEXT("escort"), TEXT("escortSide"), TEXT("lastOrigin"),
                      TEXT("lastExit"), TEXT("journeys")})
                    fields->RemoveField(key);
            }
            const FString archive = encodeFixture(fields);
            if (version == 3)
                legacyV3 = archive;
            Act(nl::ui::SaveAndGoHome);
            if (!expectResult(writeFixture(TEXT("Arrival.json"), archive) &&
                                  writeFixture(TEXT("LastGood.json"), archive) &&
                                  writeFixture(TEXT("BeforeSandbox.json"), archive),
                              TEXT("seed legacy test slots")))
                continue;
            // A title-screen excursion must leave even the old schema untouched.
            Act(nl::ui::StartRoaming);
            Act(nl::ui::ToggleFlight);
            Act(nl::ui::RoamBus);
            Act(nl::ui::LastWeather);
            Act(nl::ui::SaveJourney);
            Seconds += 35.0;
            frame(1.0 / 60);
            expectResult(bSandbox && Flight.flying && Sim->unrestricted && Sim->metro.express &&
                             Sim->driving == 2 && WeatherMode == 3 && !Save(false),
                         TEXT("title roam rejects manual save after autosave interval"));
            Act(nl::ui::SaveAndGoHome);
            expectResult(sameBytes(TEXT("Arrival.json"), archive) &&
                             sameBytes(TEXT("LastGood.json"), archive) &&
                             sameBytes(TEXT("BeforeSandbox.json"), archive),
                         TEXT("title roam preserves original legacy bytes"));
            Act(nl::ui::ContinueJourney);
            const auto restoredBike = [&]() {
                return bGameStarted && !bSandbox && !Sim->unrestricted && !Sim->metro.express &&
                       !Flight.flying && !bRide && !School.active() && !Record.count() &&
                       Sim->cars.size() == 58 && Sim->driving == 4 && Bikes.scanned == 4 &&
                       (Sim->focus().p - parkedBike.p).len() < 0.001 && Person.Name == TEXT("迁移样例") &&
                       QuestStep == 2 && PassedGate == 1 && PhotoCount == 10 + version &&
                       Sim->skytime == 1017.0 && WeatherMode == 0 &&
                       Sim->metro.balance == (version == 2 ? nl::MetroPass::credit : 16) &&
                       (version == 2 || Bikes.charge(4) == 37.0);
            };
            if (!expectResult(restoredBike(), version == 2 ? TEXT("resume pre-fare v2 bike from disk")
                                                           : TEXT("resume pre-interior v3 bike from disk")))
                continue;
            const FString migrated = SaveText();
            Act(nl::ui::ToggleSandbox);
            Act(nl::ui::ToggleFlight);
            Act(nl::ui::RoamOwnBike);
            Act(nl::ui::LastTime);
            Act(nl::ui::LastWeather);
            Act(nl::ui::SaveJourney);
            Seconds += 35.0;
            frame(1.0 / 60);
            expectResult(bSandbox && Flight.flying && Sim->driving == nl::BikeFleet::own && WeatherMode == 3 &&
                             sameBytes(TEXT("Arrival.json"), migrated) &&
                             sameBytes(TEXT("LastGood.json"), migrated) &&
                             sameBytes(TEXT("BeforeSandbox.json"), migrated),
                         TEXT("no flight or weather in any story slot"));
            StoryBackup.Empty();
            Act(nl::ui::ToggleSandbox);
            expectResult(restoredBike(), TEXT("F5 restores migrated journey without in-memory snapshot"));
        }
        TSharedPtr<FJsonObject> railFields;
        if (expectResult(FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(trainSeed), railFields) &&
                             railFields,
                         TEXT("parse synthetic train journey"))) {
            const FString untouched = SaveText();
            expectResult(LoadText(trainSeed, true) && SaveText() == untouched,
                         TEXT("validating a passenger does not replace the rider"));
            railFields->SetNumberField(TEXT("railDoor"), 0.0);
            for (auto phase : {nl::S8::Gone, nl::S8::Waiting}) {
                const FString beforeReject = SaveText();
                railFields->SetNumberField(TEXT("phase"), int(phase));
                const FString stranded = encodeFixture(railFields);
                expectResult(!LoadText(stranded, true) && !LoadText(stranded) && SaveText() == beforeReject,
                             phase == nl::S8::Gone ? TEXT("reject passenger without train")
                                                   : TEXT("reject permanent closed-door wait"));
                expectResult(writeFixture(TEXT("Arrival.json"), stranded) &&
                                 writeFixture(TEXT("LastGood.json"), legacyV3) && Resume() && !bRide &&
                                 Sim->driving == 4 && PhotoCount == 13,
                             TEXT("stranded passenger falls back to v3 copy"));
            }
        }
        TSharedPtr<FJsonObject> bayFields;
        if (expectResult(!legacyV3.IsEmpty() &&
                             FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(legacyV3), bayFields) &&
                             bayFields && City.guards.size() > 9,
                         TEXT("old bay fixture and current guard posts"))) {
            // v0.1.0 bay centres, derived from the previous entrance geometry.
            const nl::V oldBays[] = {{-1706.993868, 389.575602}, {-1766.569205, 398.252824}};
            for (int post : {8, 9}) {
                const auto oldBay = oldBays[post - 8], newBay = City.guards[post].bay;
                auto marker = MakeShared<FJsonObject>();
                marker->SetNumberField(TEXT("x"), oldBay.x);
                marker->SetNumberField(TEXT("z"), oldBay.z);
                marker->SetNumberField(TEXT("height"), 0.055);
                marker->SetNumberField(TEXT("bearing"), 0.0);
                bayFields->SetObjectField(TEXT("pin"), marker);
                bayFields->SetStringField(TEXT("pinName"), TEXT("门内停车位"));
                bayFields->SetNumberField(TEXT("parkingPost"), post);
                expectResult(LoadText(encodeFixture(bayFields)) && Pin.IsSet && Pin.ParkingPost == post &&
                                 (Pin.Location - newBay).len() < 0.001 &&
                                 std::abs(Pin.Height - City.ground(newBay).h) < 0.001,
                             post == 8 ? TEXT("migrate parking post 8") : TEXT("migrate parking post 9"));
                bayFields->RemoveField(TEXT("parkingPost"));
                expectResult(LoadText(encodeFixture(bayFields)) && Pin.IsSet && Pin.ParkingPost < 0 &&
                                 (Pin.Location - oldBay).len() < 0.001,
                             TEXT("ordinary pin stays at old coordinates"));
            }
            // Still well-formed JSON with both player and vehicles. Only a full
            // check of the fleet can distinguish it from a usable backup.
            bayFields->SetStringField(TEXT("bikeFleet"), TEXT("1 58"));
            const FString incomplete = encodeFixture(bayFields);
            Act(nl::ui::SaveAndGoHome);
            if (expectResult(!LoadText(incomplete, true) && writeFixture(TEXT("Arrival.json"), incomplete) &&
                                 writeFixture(TEXT("LastGood.json"), legacyV3),
                             TEXT("damaged primary beside usable mirror"))) {
                Act(nl::ui::NewProfile);
                Person.Name = TEXT("新旅程");
                Act(nl::ui::BeginJourney);
                Act(nl::ui::ConfirmRestart);
                expectResult(bRide && Person.Name == TEXT("新旅程") &&
                                 sameBytes(TEXT("PreviousJourney.json"), legacyV3) && Resume() && bRide &&
                                 Person.Name == TEXT("新旅程"),
                             TEXT("replace preserves playable mirror and new profile"));
            }
        }
        // Keep a UTF-8 BOM and a distinct payload per slot to catch text re-encoding.
        Act(nl::ui::SaveAndGoHome);
        const TCHAR* damagedNames[] = {TEXT("Arrival.json"), TEXT("LastGood.json"), TEXT("BeforeSandbox.json"),
                                       TEXT("PreviousJourney.json")};
        TArray<uint8> damagedBytes[4];
        bool prepared = true;
        for (int i = 0; i < 4; ++i) {
            damagedBytes[i] = {0xef, 0xbb, 0xbf, '{', '"', 'v', '"', ':', uint8('0' + i), '}'};
            if (!FFileHelper::SaveArrayToFile(damagedBytes[i], *(VerificationSlots / damagedNames[i])))
                prepared = false;
        }
        if (expectResult(prepared && !Resume(), TEXT("four unreadable slots cannot resume"))) {
            bHasSave = true;
            Act(nl::ui::StartRoaming);
            Sandbox();
            expectResult(!bSandbox && !bGameStarted && Page == ENLPage::Home && Toast.Contains(TEXT("读取")),
                         TEXT("damaged slots cannot trap title-screen free roam"));
            Act(nl::ui::NewProfile);
            Person.Name = TEXT("重新报到");
            Act(nl::ui::BeginJourney);
            Act(nl::ui::ConfirmRestart);
            TArray<FString> folders;
            IFileManager::Get().FindFiles(folders, *(VerificationSlots / TEXT("Unrecognized-*")), false, true);
            bool preserved = folders.Num() == 1;
            for (int i = 0; preserved && i < 4; ++i) {
                TArray<uint8> copy;
                preserved =
                    FFileHelper::LoadFileToArray(copy, *(VerificationSlots / folders[0] / damagedNames[i])) &&
                    copy == damagedBytes[i];
            }
            expectResult(preserved && Resume() && bRide && Person.Name == TEXT("重新报到"),
                         TEXT("unrecognized journeys archived byte for byte before a fresh start"));
        }
    }
    VerificationSlots.Reset();
    bHasSave = false;
    KeyDelay = 0;
    expectResult(!HasSavedJourney() && !Save(false), TEXT("test mode isolated"));
    // Check that the cooked package actually contains the authored sounds without playing them.
    int sounds = 0;
    for (const TCHAR* clip :
         {TEXT("music"), TEXT("train"),   TEXT("campus"), TEXT("rain"),     TEXT("bus"),     TEXT("car"),
          TEXT("bike"),  TEXT("arrive"),  TEXT("next"),   TEXT("xie"),      TEXT("pass"),    TEXT("return"),
          TEXT("door"),  TEXT("close"),   TEXT("step"),   TEXT("step_alt"), TEXT("message"), TEXT("bell"),
          TEXT("latch"), TEXT("shutter"), TEXT("horn"),   TEXT("start"),    TEXT("splash"),  TEXT("grass"),
          TEXT("swing"), TEXT("touch"),   TEXT("guard"),  TEXT("stamp"),    TEXT("bounce"),  TEXT("swish"),
          TEXT("scuff"), TEXT("timber"),  TEXT("panel"),  TEXT("masonry")}) {
        USoundWave* wave = Scene.Wave(clip, sounds < 7);
        if (expectResult(wave && wave->GetDuration() > 0.025, clip))
            ++sounds;
    }
    UE_LOG(LogTemp, Display, TEXT("N219 VERIFY audio=%d storage=isolated"), sounds);
    UE_LOG(LogTemp, Display, TEXT("N219 VERIFY DONE %d checks %d errors %d simulation frames"), Tests, Errors,
           Frames);
    Person = original;
    Seconds = seconds;
    bGameStarted = false;
    Start(true);
    bGameStarted = false;
    ToastTime = AnnouncementTime = 0;
    Open(ENLPage::Home);
}
