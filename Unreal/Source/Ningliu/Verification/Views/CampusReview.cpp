#include "NingliuMode.h"
#include "Term/Finals.h"
#include "CampusFrames.h"
#include "Input/FrameInput.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Camera/CameraActor.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"

#include "ImpactReview.inl"
#include "BreakReview.inl"

// Offscreen QA uses the same player, vehicle and train transitions. It never writes a story slot.
void ANingliuMode::SetTestShot(const FString& Shot, bool bStageOverlay) {
    Scenario = Shot;
    Person = FNLStudent{};
    bHasSave = false;
    bGuide = true;
    bPausedStory = false;
    Zoom = 1;
    RailPan = 0;
    RailPitch = 0.044;
    Weather = 0;
    WeatherMode = 0;
    Start(false);
#include "SemesterShots.inl"
#include "KitShots.inl"
#include "CrossingShots.inl"
#include "GardenShots.inl"
    if (Shot.StartsWith(TEXT("frame1")) && Shot.Len() > 7 && Shot[6] >= '1' &&
        Shot[6] < '1' + nl::frames::pages) {
        const int sheet = int(Shot[6] - '1');
        EnableFreedom();
        FreeAction(nl::ui::Roam);
        if (Shot == TEXT("frame11roam"))
            return;
        FreeAction(nl::ui::Viewfinder);
        FreeAction(nl::frames::tab + sheet);
        if (!bFramePicker || FramePage != sheet)
            UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD camera page %d"), sheet);
        if (Shot.EndsWith(TEXT("menu")))
            return;
        const int number = FCString::Atoi(*Shot.Mid(7));
        const int index = nl::frames::slot(sheet, number - 1);
        if (number < 1 || number > nl::frames::perPage || !nl::frames::valid(index)) {
            UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD campus viewpoint %s"), *Shot);
            return;
        }
        FreeAction(nl::frames::first + index);
        const auto& view = nl::frames::views[index];
        if (Page != ENLPage::Photo || !bSandbox || bRide || Sim->driving >= 0 ||
            Flight.flying != view.elevated() || (Sim->focus().p - view.from).len() > 0.55 ||
            std::abs(PhotoFov - view.lens) > 0.01 ||
            (view.onStand && std::abs(Sim->focus().h + 1.65 - view.eye) > 0.08)) {
            UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD frame %d at %.2f %.2f"), index, Sim->focus().p.x,
                   Sim->focus().p.z);
        }
        if (Shot.Contains(TEXT("quiet")))
            TogglePhotoStreet();
        if (Shot.EndsWith(TEXT("map"))) {
            FinishPhoto(EPhotoFinish::Cancel);
            Open(ENLPage::Map);
            MapCenter = Sim->focus().p;
            MapSize = index == 3 ? 365.0 : 540.0;
        }
        return;
    }
    // QA-only time and weather override for the same viewpoint across a full day.
    if (Shot.StartsWith(TEXT("sky")) && Shot.Len() > 8) {
        const int minute = FCString::Atoi(*Shot.Mid(3, 4));
        const int state = FCString::Atoi(*Shot.Mid(7, 1));
        const FString target = Shot.Mid(8);
        if (!target.StartsWith(TEXT("sky")))
            SetTestShot(target);
        Sim->skytime = nl::clamp(double(minute), 0.0, 1439.0);
        Weather = TargetWeather = state == 2 ? 1.0 : state == 1 ? 0.39 : 0.0;
        WeatherMode = 1 + state;
        Scene.Climate.Movement.last = -1.0;
        Scenario = Shot;
        ToastTime = 0.0;
        return;
    }
    if (Shot.StartsWith(TEXT("break"))) {
        BreakShot(Shot);
        return;
    }
#include "CompanionShots.inl"
#include "ContactShots.inl"
#include "ObservationShots.inl"
#include "HandbookShots.inl"
#include "PostureShots.inl"
#include "TraversalShots.inl"
#include "CommonsShots.inl"
    if (Shot == TEXT("issuepost")) {
        SetTestShot(TEXT("shutter"));
        Scenario = Shot;
        return;
    }
    if (Shot == TEXT("commonsmap") || Shot == TEXT("commonsmapwest")) {
        const int central = Shot == TEXT("commonsmap") ? nl::interiorCount + 1 : nl::commonsEnd - 1;
        const auto anchor = nl::teachingSite(central).outside();
        SendTo(anchor.p, anchor.ang, anchor.h);
        Open(ENLPage::Map);
        MapCenter = anchor.p;
        MapSize = 530.0;
        ToastTime = 0.0;
        return;
    }
    if (Shot.StartsWith(TEXT("radarview"))) {
        const bool nearShot = Shot.Contains(TEXT("near"));
        const nl::V eye = nearShot ? nl::V{-1600.145, 103.402} : nl::V{-1640.526, 81.783};
        const nl::V aim = nearShot ? nl::V{-1538.372, 205.838} : nl::V{-1539.938, 209.086};
        EnableFreedom();
        FreeWarp({eye, nearShot ? 20.0 : 7.0, (aim - eye).yaw()}, -1, true);
        bFirst = true;
        Sim->skytime = Shot.Contains(TEXT("dusk")) ? 1096.0 : Shot.Contains(TEXT("day")) ? 778.0 : 1167.0;
        WeatherMode = 2;
        Weather = TargetWeather = 0.39;
        bBreakFraming = true;
        CaptureFov = nearShot ? 47.0 : 35.0;
        BreakEye = FNLScene::World(eye, nearShot ? 20.0 : 7.0);
        BreakAim = FNLScene::World(aim, nearShot ? 53.0 : 56.0);
        ToastTime = 0.0;
        return;
    }
#include "StoryShots.inl"
#include "TravelShots06.inl"
#include "MingdeShots.inl"
#include "LibraryShots.inl"
#include "OufangShots.inl"
#include "ChangwangShots.inl"
#include "LessonShots.inl"
#include "ActionShots.inl"
#include "FieldShots.inl"
    if (Shot.StartsWith(TEXT("journal")) || Shot.StartsWith(TEXT("lookpause"))) {
        SendTo({-1527.34, 253.46}, -0.14, 0.055);
        ToastTime = 0.0;
        PassedGate = 1;
        QuestStep = 2;
        if (Shot.StartsWith(TEXT("lookpause"))) {
            Open(ENLPage::Pause);
            LookPercent = Shot.EndsWith(TEXT("fast")) ? 300 : 100;
            return;
        }
        const int n = Shot == TEXT("journalempty") ? 0 : Shot == TEXT("journalall") ? 16 : 6;
        for (int i = 0; i < n; ++i)
            Journal.record(nl::Footprint(i), 958.0 + i * 4.0, true);
        if (Shot == TEXT("journalstamp")) {
            JournalStep();
            return;
        }
        if (Shot == TEXT("journalphone")) {
            Open(ENLPage::Phone);
            return;
        }
        if (Shot == TEXT("journalroam"))
            bSandbox = true;
        JournalAction(nl::ui::Journal);
        if (Shot == TEXT("journalall"))
            JournalAction(nl::ui::FirstStamp + 15);
        else if (Shot == TEXT("journalcover") || Shot == TEXT("journalphoto"))
            JournalAction(nl::ui::FirstStamp + 1);
        else if (Shot != TEXT("journalempty"))
            JournalAction(nl::ui::FirstStamp + 12);
        if (Shot == TEXT("journalphoto"))
            JournalAction(nl::ui::JournalPhoto);
        if (Shot == TEXT("journalmap"))
            JournalAction(nl::ui::TrackJournal);
        return;
    }
    if (Shot.StartsWith(TEXT("impact"))) {
        ImpactShot(Shot);
        return;
    }
    // Each still starts from the real walkable ground or the same flight
    // controls used by the player. Eye angles follow the local street axes.
    if (Shot.StartsWith(TEXT("atlas")) || Shot.StartsWith(TEXT("survey")) || Shot.StartsWith(TEXT("feng")) ||
        Shot.StartsWith(TEXT("track")) || Shot.StartsWith(TEXT("valley")) ||
        Shot.StartsWith(TEXT("central")) || Shot.StartsWith(TEXT("gym")) || Shot.StartsWith(TEXT("wc"))) {
        LocationShot(Shot);
        return;
    }
    if (Shot.StartsWith(TEXT("slip")) || Shot.StartsWith(TEXT("throw"))) {
        SendTo({-1364.0, 391.0}, 0.0);
        Bikes.choose(*Sim, 2, true, ViewYaw);
        auto& car = Sim->cars[1];
        const auto p = car.pose;
        SendTo(p.p - nl::front(p.ang) * 1.52, p.ang, p.h);
        BikeResult(Bikes.interact(*Sim, 1));
        if (Shot.Contains(TEXT("girl")))
            Person.Gender = 1;
        if (Shot.StartsWith(TEXT("throw"))) {
            FenceRoute();
            if (!Shot.Contains(TEXT("route"))) {
                car.pose = Bikes.wallGoal;
                if (!Shot.Contains(TEXT("edge"))) {
                    LiftBike(false);
                    for (int i = 0; i < (Shot.Contains(TEXT("charge")) ? 32 : 61); ++i)
                        AdvanceGameplay(1.0 / 60, {});
                    if (Shot.Contains(TEXT("air")) || Shot.Contains(TEXT("land")) ||
                        Shot.Contains(TEXT("out"))) {
                        LiftBike(true);
                        for (int i = 0; i < (Shot.Contains(TEXT("air"))    ? 50
                                             : Shot.Contains(TEXT("land")) ? 102
                                                                           : 135);
                             ++i)
                            AdvanceGameplay(1.0 / 60, {});
                    }
                }
            }
        } else {
            const auto& g = City.guards[2];
            car.pose = {g.center + g.out * 3.59 - g.out.cw() * g.cycleLane, 0.055, (g.out * -1.0).yaw()};
            Sim->duty = Shot.Contains(TEXT("ready")) || Shot.Contains(TEXT("go")) ? 0.05 : 5.0;
            for (int i = 0; i <= 120 && !Shot.Contains(TEXT("wait")) && !Shot.Contains(TEXT("caught")) &&
                            !Sim->watch(2).gap();
                 ++i)
                Sim->duty += 0.09;
            if (Shot.Contains(TEXT("ready")) || Shot.Contains(TEXT("go")))
                Sim->duty += 0.16;
            if (Shot.Contains(TEXT("caught")) || Shot.Contains(TEXT("go")))
                SlipGate();
            if (Shot.Contains(TEXT("go")))
                for (int i = 0; i < 72; ++i)
                    AdvanceGameplay(1.0 / 60, {});
            if (Shot.Contains(TEXT("deny")))
                Inspect(false);
        }
        if (!Shot.Contains(TEXT("caught")) && !Shot.Contains(TEXT("out")))
            ToastTime = 0.0;
        ViewYaw = Sim->focus().ang;
        ViewPitch = -0.141;
        ViewIdle = 1.18;
        Zoom = 0.87;
        bViewSet = false;
        return;
    }
    if (Shot.StartsWith(TEXT("lean"))) {
        const bool Shared = Shot.Contains(TEXT("shared"));
        const int id = Shared ? 4 : 1;
        const double dir = Shot.Contains(TEXT("left")) ? -1.0 : Shot.Contains(TEXT("straight")) ? 0.0 : 1.0;
        EnableFreedom();
        Person.Gender = Shot.Contains(TEXT("girl")) ? 1 : 0;
        FreeWarp({nl::hall::world(0, -99.0), 0.055, -nl::hall::angle}, id, false);
        auto& cycle = Sim->cars[id];
        cycle.speed = 7.0;
        cycle.vel = nl::front(cycle.pose.ang) * 7.0;
        nl::Commands keys;
        keys.throttle = 1.0;
        keys.steer = dir;
        for (int step = 0; step < 34; ++step)
            Sim->tick(1.0 / 60.0, keys);
        if (Shot.Contains(TEXT("coast")))
            for (int step = 0; step < 96; ++step)
                Sim->tick(1.0 / 60.0, {});
        ViewIdle = 0.0;
        ViewYaw = cycle.pose.ang;
        ViewPitch = -0.137;
        Zoom = 0.685;
        bFirst = false;
        if (Shot.Contains(TEXT("side"))) {
            ViewYaw += 1.27;
            ViewPitch = -0.079;
            Zoom = 0.595;
        }
        if (Shot.Contains(TEXT("front"))) {
            ViewYaw += nl::halfTurn - 0.38;
            ViewPitch = -0.067;
            Zoom = 0.548;
        }
        if (Shot.Contains(TEXT("fp"))) {
            bFirst = true;
            ViewPitch = -0.713;
        }
        ToastTime = 0.0;
        bViewSet = false;
        return;
    }
    if (Shot.StartsWith(TEXT("way"))) {
        if (Shot.Contains(TEXT("photo"))) {
            SendTo({-1525.18, 258.84}, -0.42, 0.068);
            QuestStep = 3;
            PassedGate = 1;
            Act(nl::ui::Camera);
            if (Shot.Contains(TEXT("fail")))
                PhotoProblem = TEXT("未能保存图片，请检查剩余空间后重试。");
        } else if (Shot.Contains(TEXT("pause")) || Shot.Contains(TEXT("later"))) {
            SendTo({-1359.0, 365.0}, -0.13, 0.055);
            PassedGate = 1;
            QuestStep = 2;
            Bikes.choose(*Sim, 2, true, ViewYaw);
            BikeNotice();
            if (Shot.Contains(TEXT("later")))
                TrackRecovery(false);
            UpdateMission();
            BikeAction(nl::ui::Bikes);
            BikeAction(nl::ui::OwnBike);
        } else if (Shot.Contains(TEXT("pair"))) {
            const auto first = Sim->cars[12].pose;
            SendTo(first.p + nl::front(first.ang) * 1.42, nl::turn(first.ang + nl::halfTurn), first.h);
            MarkBike(12);
            Open(ENLPage::Play);
            UpdateMission();
            Interact();
        } else {
            // The goal is on the public side of the campus fence. Keep the
            // second leg visible even while the map is following the vehicle.
            const auto& gate = City.guards[2];
            const auto at = gate.center + gate.out.cw() * gate.cycleLane - gate.out * 3.13;
            SendTo(at, gate.out.yaw(), 0.055);
            PassedGate = 1;
            QuestStep = 2;
            const int chosen = 4;
            auto& bike = Sim->cars[chosen];
            bike.pose = {at, 0.055, gate.out.yaw()};
            Sim->driving = chosen;
            Bikes.scanned = chosen;
            Pin = {gate.center + gate.out * 27.0, TEXT("校门外"), 0.055, true};
            if (Shot.Contains(TEXT("long")))
                Pin = {{-1876.50, 457.70}, TEXT("中国气象谷"), 0.055, true};
            UpdateMission();
            RouteUpdate();
            if (Shot.Contains(TEXT("park")) || Shot.Contains(TEXT("walk"))) {
                bike.pose = {gate.bay + gate.out.cw() * 0.71, 0.055, gate.out.yaw()};
                Seconds += 0.48;
                UpdateMission();
                RouteUpdate();
                if (Shot.Contains(TEXT("walk"))) {
                    Interact();
                    UpdateMission();
                    RouteUpdate();
                }
            }
            ViewYaw = gate.out.yaw() + 0.58;
            ViewPitch = -0.32;
            if (Shot.Contains(TEXT("map"))) {
                Open(ENLPage::Map);
                MapCenter = (Pin.Location + Sim->focus().p) * 0.5;
                MapSize = Shot.Contains(TEXT("long")) ? 1450.0 : 186.0;
            }
        }
        ToastTime = 0;
        return;
    }
    if (Shot.StartsWith(TEXT("study"))) {
        Lessons.LastRoom = -2;
        Lessons.MovingRoom = -1;
        const FString which = Shot.Mid(5);
        int id = which.Len() > 0 && FChar::IsDigit(which[0]) ? FMath::Clamp(int(which[0] - '0'), 0, 5) : 0;
        EnableFreedom();
        Sim->skytime = which.Contains(TEXT("night")) ? 1230.0 : which.Contains(TEXT("dusk")) ? 1074.0 : 878.0;
        if (which.StartsWith(TEXT("guide"))) {
            Teleport(2);
            SchoolAction(nl::ui::Directory);
            return;
        }
        if (which.Contains(TEXT("door"))) {
            auto q = nl::teachingSite(id).outside(which.Contains(TEXT("far")) ? 7.3 : 0.0);
            SendTo(q.p, q.ang, q.h);
            bFirst = which.Contains(TEXT("far")) || which.Contains(TEXT("first"));
            ViewPitch = which.Contains(TEXT("first")) ? -0.085 : bFirst ? 0.131 : 0.019;
            ToastTime = 0;
            return;
        }
        SchoolAction(nl::ui::FirstBuilding + id);
        const auto& b = School.building();
        ToastTime = 0;
        auto put = [&](nl::V local, double yaw, double pitch, bool fp) {
            School.pos = local;
            School.smoothHeight = School.ground(local);
            School.facing = nl::turn(b.yaw + yaw);
            ViewYaw = School.facing;
            ViewPitch = pitch;
            School.sync(*Sim);
            bFirst = fp;
            bViewSet = false;
        };
        if (which.Contains(TEXT("lift"))) {
            School.changeLevel(0);
            if (which.Contains(TEXT("menu"))) {
                put({School.divider(), -0.01}, 0.0, 0.012, true);
                Interact();
            } else
                put({School.divider() + 0.245, 0.642}, -0.20, -0.06, true);
            return;
        }
        if (which.Contains(TEXT("hall"))) {
            put({School.stairEnd() + 0.474, 0.27}, nl::tau * 0.25, -0.063, which.Contains(TEXT("fp")));
            return;
        }
        if (which.Contains(TEXT("stair"))) {
            School.changeLevel(2);
            School.between = 2;
            put({School.divider() - 1.1, which.Contains(TEXT("turn")) ? School.landing() + 0.843 : 2.18},
                which.Contains(TEXT("turn")) ? 1.15 : 3.07, which.Contains(TEXT("turn")) ? -0.12 : 0.132,
                which.Contains(TEXT("fp")));
            return;
        }
        if (which.Contains(TEXT("menu"))) {
            SchoolAction(nl::ui::Directory);
            return;
        }
        if (which.Contains(TEXT("high")))
            SchoolAction(nl::ui::FirstFloor + b.levels - 1);
        if (which.Contains(TEXT("room")) || which.Contains(TEXT("seat")) || which.Contains(TEXT("slide")) ||
            which.Contains(TEXT("board"))) {
            SchoolAction(nl::ui::FirstRoom);
            const auto& r = School.rooms[0];
            if (which.Contains(TEXT("seat"))) {
                int best = -1;
                double d = 999.0;
                for (int i = 0; i < int(School.chairs.size()); ++i) {
                    const auto& c = School.chairs[i];
                    if (c.room || c.person >= 0)
                        continue;
                    const double rank =
                        std::abs(c.p.x - (r.a + r.width() * 0.577)) + std::abs(c.p.z - r.center());
                    if (rank < d) {
                        best = i;
                        d = rank;
                    }
                }
                if (best >= 0) {
                    School.aisleFor(best, School.pos);
                    if (!School.sit(best))
                        UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD seat %s"), *Shot);
                    School.sync(*Sim);
                    ViewYaw = School.facing;
                    ViewPitch = r.laboratory() ? -0.243 : -0.067;
                    bFirst = which.Contains(TEXT("fp"));
                }
            }
            if (which.Contains(TEXT("rear")))
                put({r.b - 3.31, r.center()}, nl::tau * 0.25, -0.086, true);
            if (which.Contains(TEXT("board")))
                put({r.a + 4.097, r.center()}, -nl::tau * 0.25, -0.041, true);
            if (which.Contains(TEXT("slide"))) {
                SchoolAction(nl::ui::RoomActivity);
                if (which.Contains(TEXT("dim")))
                    SchoolAction(nl::ui::ToggleRoomLight);
                if (which.Contains(TEXT("pc")))
                    SchoolAction(nl::ui::RoomActivity);
                ToastTime = 0.0;
            }
            if (which.Contains(TEXT("dark"))) {
                SchoolAction(nl::ui::ToggleRoomLight);
                ToastTime = 0.0;
            }
            if (which.Contains(TEXT("third"))) {
                bFirst = false;
                ViewYaw += 0.33;
                ViewPitch = -0.219;
            }
        }
        if (which.Contains(TEXT("window"))) {
            auto& r = School.rooms[0];
            put({r.b - 2.91, r.n + 0.833}, 0.418, -0.143, true);
        }
        ToastTime = 0;
        return;
    }
    if (Shot == TEXT("roam") || Shot == TEXT("freegate") || Shot == TEXT("fly") || Shot == TEXT("takeoff") ||
        Shot == TEXT("nightfly") || Shot == TEXT("beyond")) {
        EnableFreedom();
        if (Shot == TEXT("freegate")) {
            FreeAction(nl::ui::UniversityStation);
            ViewPitch = -0.073;
            return;
        }
        if (Shot == TEXT("roam")) {
            Teleport(2);
            FreeAction(nl::ui::Roam);
            return;
        }
        if (Shot == TEXT("beyond")) {
            const auto& g = City.guards[0];
            FreeWarp({g.center + g.out * 3.32, 0.055, g.out.yaw()}, 11);
            ViewYaw = nl::turn(g.out.yaw() + nl::halfTurn - 0.35);
            ViewPitch = -0.123;
            return;
        }
        Sim->skytime = Shot == TEXT("nightfly") ? 1190.0 : Shot == TEXT("takeoff") ? 1083.0 : 847.0;
        FreeWarp({{-1516.8, 352.4}, 68.0, -0.18}, Shot == TEXT("takeoff") ? 1 : -1, true);
        ViewPitch = -0.291;
        bFirst = Shot != TEXT("takeoff");
        return;
    }
    if (Shot == TEXT("title") || Shot == TEXT("continue")) {
        bHasSave = Shot == TEXT("continue");
        bGameStarted = false;
        Open(ENLPage::Home);
        return;
    }
    if (Shot == TEXT("confirm")) {
        bHasSave = true;
        bGameStarted = false;
        Open(ENLPage::Profile);
        Act(nl::ui::BeginJourney);
        return;
    }
    if (Shot == TEXT("student") || Shot == TEXT("profile")) {
        if (Shot == TEXT("profile")) {
            Person.Gender = 1;
            Person.Glasses = true;
            Person.Jacket = 3;
            Person.Bag = 4;
            Person.College = 3;
        }
        bGameStarted = false;
        Open(ENLPage::Profile);
        return;
    }
    if (Shot == TEXT("intro") || Shot == TEXT("cabin") || Shot == TEXT("front") || Shot == TEXT("s8")) {
        double t = Shot == TEXT("intro") ? 1.3 : Shot == TEXT("front") ? 6.1 : 8.65;
        Train->tick(t, true);
        RailStartWorld = 0.0;
        WorldTime = t;
        CameraStyle = Shot == TEXT("front") ? 2 : Shot == TEXT("s8") ? 1 : 0;
        return;
    }
    Train->begin(true, Shot == TEXT("xie") ? 1 : 0, 1);
    Train->tick(0.1, true);
    Train->tick(1.8, true);
    RailStartWorld = 0.0;
    WorldTime = 25;
    bRailManual = true;
    if (Shot == TEXT("doors") || Shot == TEXT("xie"))
        return;
    Interact();
    ToastTime = 0;
    if (Shot == TEXT("platform"))
        return;
    if (Shot == TEXT("stairs") || Shot == TEXT("lobby")) {
        const auto& Path = City.paths[0];
        int k = FMath::Min(Shot == TEXT("stairs") ? 3 : int(Path.size()) - 4, int(Path.size()) - 2);
        k = FMath::Max(0, k);
        OnRoute = k + 1;
        if (k >= 9)
            Sim->metro.board(-1);
        ViewYaw = (Path[k + 1].p - Path[k].p).yaw();
        Sim->place(Path[k].p, ViewYaw, Path[k].h);
        ViewPitch = -0.31;
        return;
    }
    if (Shot == TEXT("card") || Shot == TEXT("topup")) {
        if (Shot == TEXT("topup")) {
            const auto& g = City.gates[0];
            SendTo(g.at(0.0, 1.76), (g.out * -1.0).yaw(), g.level);
            Sim->metro.balance = 0;
            Sim->metro.journeys = 10;
            Sim->metro.lastOrigin = 2;
            Sim->metro.lastExit = 0;
        }
        Act(nl::ui::TransitCard);
        return;
    }
    if (Shot.StartsWith(TEXT("turn"))) {
        const bool outside = Shot == TEXT("turnentry") || Shot == TEXT("turnwrong");
        const bool far = Shot == TEXT("turnwide") || Shot == TEXT("turneast");
        const int bank = Shot == TEXT("turneast") ? 3 : outside ? 1 : 0;
        const auto& g = City.gates[bank];
        const double x = Shot == TEXT("turnwrong") ? 2.386 : 0.0;
        const double d = far ? -5.25 : outside ? 1.62 : -1.39;
        ViewYaw = (g.out * (outside ? -1.0 : 1.0)).yaw();
        Sim->place(g.at(x, d), ViewYaw, g.level);
        ViewPitch = far ? -0.037 : -0.276;
        bFirst = Shot != TEXT("turnauto");
        if (!outside) {
            Sim->metro.site = g.station;
            StationPath = 2 * g.station;
            OnRoute = 9;
            bAutoExit = Shot == TEXT("turnauto");
        } else {
            Sim->metro.board(-1);
            StationPath = -1;
        }
        if (Shot == TEXT("turntap") || Shot == TEXT("turnopen") || Shot == TEXT("turnleave")) {
            Interact();
            const int ticks = Shot == TEXT("turntap") ? 16 : Shot == TEXT("turnopen") ? 59 : 83;
            for (int n = 0; n < ticks; ++n) {
                nl::Commands c;
                c.view = ViewYaw;
                c.throttle = Shot == TEXT("turnleave") ? 1.0 : 0.0;
                AdvanceGameplay(1.0 / 60, c);
            }
        }
        return;
    }
    // Street shots start a separate public-side scene after the platform shots.
    Sim->metro.board(-1);
    if (Shot == TEXT("stopline") || Shot == TEXT("lanes") || Shot == TEXT("laneview") ||
        Shot == TEXT("lanenight")) {
        const auto& g = City.guards[2];
        const auto p = g.center + g.out.cw() * g.cycleLane - g.out * 10.2;
        SendTo(p, g.out.yaw(), 0.055);
        if (Shot == TEXT("stopline")) {
            auto& v = Sim->cars[1];
            v.pose = {p, 0.055, g.out.yaw()};
            Sim->driving = 1;
            ViewPitch = -0.234;
        } else {
            bFirst = true;
            ViewPitch = Shot == TEXT("lanes") ? -0.295 : -0.145;
            if (Shot == TEXT("laneview"))
                ViewYaw += 0.325;
            if (Shot == TEXT("lanenight"))
                Sim->skytime = 1117;
        }
        ToastTime = 0.0;
        return;
    }
    if (Shot.StartsWith(TEXT("bay")) || Shot == TEXT("findparking") || Shot == TEXT("parkedbike") ||
        Shot == TEXT("parkedshared")) {
        const int id = Shot.StartsWith(TEXT("bay")) ? FCString::Atoi(*Shot.Mid(3)) : 2;
        if (id < 0 || id >= int(City.guards.size()) || City.guards[id].internal())
            return;
        const auto& g = City.guards[id];
        const auto dir = g.out, side = g.out.cw();
        if (Shot.StartsWith(TEXT("bay"))) {
            // The east service bay faces a wall, and two west-side rows
            // have a tree immediately behind them. Survey from clear ground.
            const auto view =
                g.bay + dir * (id == 8 ? 4.26 : -4.26) + side * (id == 11 || id == 16 ? 0.81 : -0.81);
            SendTo(view, (g.bay - view).yaw(), 0.055);
            bFirst = true;
            ViewPitch = -0.306;
            if (g.besideCanal()) {
                const auto see = g.landing() - dir * 4.34 - side * 2.78;
                SendTo(see, (g.landing() - see).yaw(), 0.055);
                bFirst = true;
                ViewPitch = -0.311;
            }
        } else {
            SendTo(g.bay - dir * 4.26 - side * 0.81, (dir + side * 0.19).yaw(), 0.055);
            const int bike = Shot == TEXT("parkedshared") ? 4 : nl::BikeFleet::own;
            auto& v = Sim->cars[bike];
            v.pose = {g.center + side * g.cycleLane - dir * 3.13, 0.055, dir.yaw()};
            Sim->driving = bike;
            if (bike != nl::BikeFleet::own)
                Bikes.scanned = bike;
            Inspect(false);
            Act(nl::ui::ParkByGate);
            if (Shot != TEXT("findparking"))
                v.pose.p = g.bay + side * 0.706;
            ViewYaw = Shot == TEXT("findparking") ? (g.bay - v.pose.p).yaw() : dir.yaw() + 0.606;
            ViewPitch = -0.345;
            ViewIdle = 6.0;
        }
        ToastTime = 0.0;
        return;
    }
    if (Shot.StartsWith(TEXT("inspect")) || Shot.StartsWith(TEXT("outpost"))) {
        const int id = FCString::Atoi(*Shot.Mid(7));
        if (id < 0 || id >= int(City.guards.size()))
            return;
        const auto& post = City.guards[id];
        EnableFreedom();
        const bool inbound = Shot.StartsWith(TEXT("inspect"));
        SendTo(post.center + post.out * 6.12, (post.out * -1.0).yaw(), 0.055);
        if (inbound && !post.internal()) {
            const int bike = Bikes.startEntry(*Sim, id, false, true);
            if (bike == nl::BikeFleet::own)
                BikeResult(Bikes.interact(*Sim, bike));
        } else {
            auto& v = Sim->cars[nl::BikeFleet::own];
            const nl::V road = post.center + (id == 9 ? post.out.cw() * 2.24 : nl::V{});
            const nl::V dir = post.out * (inbound ? -1.0 : 1.0);
            v.pose = {road - dir * 3.13, 0.055, dir.yaw()};
            Sim->driving = nl::BikeFleet::own;
            Sim->guardStop = id;
        }
        ViewYaw = Sim->focus().ang;
        Inspect(false);
        ToastTime = 0.0;
        return;
    }
    if (Shot == TEXT("guardold") || Shot == TEXT("archbike")) {
        const auto out = nl::right(-0.129).cw();
        SendTo(nl::City::oldArch - out * 9.5, out.yaw(), 0.055);
        bFirst = true;
        ViewPitch = 0.092;
        ToastTime = 0.0;
        if (Shot == TEXT("archbike")) {
            bFirst = false;
            ViewPitch = -0.128;
            Sim->cars[1].pose = Sim->player;
            Sim->driving = 1;
            Bikes.previous = 1;
        }
        return;
    }
    if (Shot == TEXT("guard") || Shot == TEXT("guardnine") || Shot == TEXT("guardback") ||
        Shot == TEXT("fence") || Shot == TEXT("fencedusk") || Shot == TEXT("checkpoint") ||
        Shot == TEXT("checkbike") || Shot == TEXT("permit") || Shot == TEXT("pushpass") ||
        Shot == TEXT("rush") || Shot == TEXT("rushdone") || Shot == TEXT("noleave") ||
        Shot == TEXT("challengemenu") || Shot == TEXT("handoff")) {
        const int id = Shot == TEXT("guardnine") ? 1 : 2;
        const auto& post = City.guards[id];
        const auto side = post.out.cw();
        if (Shot.StartsWith(TEXT("guard"))) {
            const auto depth = post.depth(post.stand) < 0 ? -1.0 : 1.0;
            const auto p = post.stand + post.out * (depth * (Shot == TEXT("guardback") ? 1.58 : 3.78)) +
                           side * (Shot == TEXT("guardback") ? -3.16
                                   : id == 2                 ? -0.99
                                                             : -1.27);
            SendTo(p, (post.stand - p).yaw(), 0.055);
            ViewPitch = -0.121;
            bFirst = true;
            if (Shot == TEXT("guardback"))
                Sim->skytime = 1096;
        } else if (Shot.StartsWith(TEXT("fence"))) {
            const auto p = post.center + post.out * 4.45 - side * 14.0;
            SendTo(p, (side * -1.0 - post.out * 0.51).yaw(), 0.055);
            bFirst = true;
            ViewPitch = -0.054;
            if (Shot == TEXT("fencedusk"))
                Sim->skytime = 1101;
        } else {
            SendTo(post.center + post.out * 6.9, (post.out * -1.0).yaw(), 0.055);
            if (Shot == TEXT("noleave") || Shot == TEXT("checkbike")) {
                bSandbox = false;
                auto& v = Sim->cars[1];
                v.pose = {post.center + side * post.cycleLane - post.out * 3.13, 0.055, post.out.yaw()};
                Sim->driving = 1;
                ViewYaw = v.pose.ang;
                Sim->guardStop = id;
                if (Shot == TEXT("noleave"))
                    Inspect(false);
            } else {
                EnableFreedom();
                BikeAction(nl::ui::Bikes);
                const bool shared = Shot == TEXT("permit") || Shot == TEXT("handoff");
                BikeAction(shared ? 42 : 41);
                if (Shot != TEXT("challengemenu")) {
                    GateChallenge();
                    if (shared && ScanId >= 0) {
                        BikeResult(Bikes.scan(*Sim, ScanId, false));
                        BikeAction(nl::ui::UnlockBike);
                    }
                    if (Shot == TEXT("permit") || Shot == TEXT("checkpoint"))
                        Inspect(false);
                    if (Shot == TEXT("pushpass")) {
                        Inspect(false);
                        Act(nl::ui::ConfirmInspection);
                        ViewYaw += 1.34;
                        ViewPitch = -0.17;
                    }
                    if (Shot.StartsWith(TEXT("rush"))) {
                        RushGate();
                        for (int j = 0; j < (Shot == TEXT("rush") ? 77 : 143); ++j)
                            AdvanceGameplay(1.0 / 60, {});
                        if (Shot == TEXT("rushdone"))
                            return;
                    }
                }
            }
        }
        ToastTime = 0;
        return;
    }
    if (Shot.StartsWith(TEXT("swim"))) {
        SendTo({-2393, 223}, 1.0, -1.31);
        Sim->inWater = true;
        Sim->motion = Shot == TEXT("swimidle") ? 0 : 2.26;
        ViewYaw = Shot == TEXT("swimfront") ? 3.94 : Shot == TEXT("swimside") ? 2.1 : 1.12;
        Sim->cadence = nl::tau * (Shot == TEXT("swimside") ? 0.09 : Shot == TEXT("swimfront") ? 0.47 : 0.27);
        ViewPitch = Shot == TEXT("swimside") ? -0.08 : -0.33;
        Zoom = 0.73;
        WorldTime = 1.32;
        if (Shot == TEXT("swimview")) {
            bFirst = true;
            ViewYaw = 1.0;
            ViewPitch = 0.09;
        }
        if (Shot == TEXT("swim")) {
            Zoom = 1.0;
            ViewPitch = -0.19;
        }
        if (Shot.StartsWith(TEXT("swimcycle"))) {
            int phase = FCString::Atoi(*Shot.Right(2));
            Sim->cadence = nl::tau * phase / 16.0;
            WorldTime = 11.0 + phase * 0.065;
            Zoom = 0.88;
            ViewYaw = 1.81;
            ViewPitch = -0.29;
            bHUD = false;
        }
        Person.Gender = Shot == TEXT("swimfront") ? 1 : 0;
        ApplyLook();
    } else if (Shot == TEXT("oldgate") || Shot == TEXT("shangxian") || Shot == TEXT("garage") ||
               Shot == TEXT("flowers")) {
        int n = Shot == TEXT("oldgate")     ? 10
                : Shot == TEXT("shangxian") ? 11
                : Shot == TEXT("garage")    ? 12
                                            : 13;
        Teleport(n);
        EnableFreedom();
        if (Shot == TEXT("flowers"))
            ViewPitch = 0.065;
    } else if (Shot == TEXT("admin")) {
        SendTo({-1372.91, 302.394}, -0.165806, 0.06);
        ViewPitch = 0.097;
        bFirst = true;
    } else if (Shot == TEXT("bloom")) {
        SendTo({-2329.683, 469.419}, 1.4263, 0.06);
        ViewPitch = 0.086;
        bFirst = true;
    } else if (Shot == TEXT("north") || Shot == TEXT("northday") || Shot == TEXT("sunset")) {
        SendTo({-1482.0, 129.0}, -2.566, 0.06);
        bFirst = true;
        ViewPitch = 0.455;
        Sim->skytime = Shot == TEXT("north") ? 1180 : Shot == TEXT("sunset") ? 1100 : 880;
    } else if (Shot == TEXT("metronight") || Shot == TEXT("metromark")) {
        SendTo({-1153.0, 468.0}, 1.38, 0.055);
        bFirst = true;
        ViewPitch = 0.445;
        if (Shot == TEXT("metronight"))
            Sim->skytime = 1175;
    } else if (Shot == TEXT("rack") || Shot == TEXT("bikes") || Shot == TEXT("shared") ||
               Shot == TEXT("scan") || Shot == TEXT("empty") || Shot == TEXT("unlock") ||
               Shot == TEXT("rental") || Shot == TEXT("low") || Shot == TEXT("lost")) {
        int id = (Shot == TEXT("low"))                                                        ? 14
                 : (Shot == TEXT("unlock") || Shot == TEXT("rental") || Shot == TEXT("lost")) ? 12
                                                                                              : 11;
        const auto p = Sim->cars[id].pose;
        const bool menu = Shot == TEXT("bikes") || Shot == TEXT("shared");
        SendTo(p.p + nl::front(p.ang) * (Shot == TEXT("rack") ? 4.3 : 1.42), nl::turn(p.ang + nl::halfTurn),
               p.h);
        if (Shot == TEXT("rack")) {
            bFirst = true;
            ViewPitch = -0.22;
        } else if (menu) {
            BikeAction(nl::ui::Bikes);
            if (Shot == TEXT("shared"))
                BikeAction(nl::ui::SharedBike);
        } else {
            BikeResult(Bikes.interact(*Sim, id));
            if (Shot == TEXT("lost")) {
                Bikes.slots[id].borrowed = 9.2;
                Bikes.pending = -1;
            } else if (Shot != TEXT("scan")) {
                BikeResult(Bikes.scan(*Sim, id, false));
                if (Shot == TEXT("rental"))
                    BikeAction(nl::ui::UnlockBike);
            }
        }
    } else if (Shot == TEXT("tow") || Shot == TEXT("push") || Shot == TEXT("pushside") ||
               Shot == TEXT("towmap")) {
        EnableFreedom();
        SendTo({-1360.0, 386.4}, 2.88, 0.08);
        BikeAction(nl::ui::ToggleRecovery);
        if (Shot == TEXT("towmap"))
            BikeAction(nl::ui::RecoveryMap);
        if (Shot.StartsWith(TEXT("push"))) {
            auto p = Sim->cars[nl::BikeFleet::own].pose;
            SendTo(p.p - nl::front(p.ang) * 1.6, p.ang, p.h);
            BikeResult(Bikes.interact(*Sim, nl::BikeFleet::own));
            Sim->cars[nl::BikeFleet::own].speed = 1.72;
            if (Shot == TEXT("pushside")) {
                ViewYaw += 1.18;
                ViewPitch = -0.123;
                ViewIdle = 0;
            }
            WorldTime = 1.24;
            Zoom = 0.84;
        }
    } else if (Shot == TEXT("maproute") || Shot == TEXT("roammap")) {
        if (Shot == TEXT("roammap"))
            EnableFreedom();
        Teleport(0);
        Pin = {{-1527.34, 253.46}, TEXT("气象楼广场"), 0.079, true};
        Open(ENLPage::Map);
        MapCenter = {-1357, 355};
        MapSize = 610;
    } else if (Shot == TEXT("librarywide")) {
        SendTo({-2372.0, 481.5}, -0.13, 0.06);
        bFirst = true;
        ViewPitch = 0.24;
    } else if (Shot == TEXT("shangwide")) {
        SendTo({-1934, 322}, 0.309, 0.06);
        bFirst = true;
        ViewPitch = 0.312;
    } else if (Shot == TEXT("qixwide")) {
        SendTo({-1522.0, 304.0}, -0.161, 0.06);
        bFirst = true;
        ViewPitch = 0.33;
    } else if (Shot == TEXT("gate"))
        Teleport(1);
    else if (Shot == TEXT("library"))
        Teleport(3);
    else if (Shot == TEXT("tunnel"))
        Teleport(6);
    else if (Shot == TEXT("lake"))
        Teleport(4);
    else if (Shot == TEXT("west"))
        Teleport(5);
    else if (Shot == TEXT("exit"))
        Teleport(0);
    else if (Shot == TEXT("car") || Shot == TEXT("driver") || Shot == TEXT("bus") || Shot == TEXT("bike")) {
        Teleport(0);
        EnableFreedom();
        if (Shot == TEXT("car") || Shot == TEXT("driver")) {
            Sim->driving = 0;
            ViewYaw = Sim->focus().ang;
            Sim->cars[0].speed = 9.3;
            if (Shot == TEXT("driver")) {
                bFirst = true;
                ViewPitch = -0.063;
            }
        } else {
            if (Shot == TEXT("bus"))
                SendTo({-1510.2, 307.5}, -0.068, 0.06);
            else
                SendTo({-1361.0, 368.0}, -0.14, 0.055);
            NewCar(Shot == TEXT("bus") ? 1 : 2);
        }
    } else if (Shot == TEXT("story") || Shot == TEXT("photo") || Shot == TEXT("shutter")) {
        SendTo({-1525.18, 258.84}, -0.42, 0.068);
        QuestStep = 2;
        PassedGate = 1;
        if (Shot != TEXT("story"))
            Interact();
    } else {
        Teleport(2);
        ViewYaw = -0.137;
        ViewPitch = 0.154;
        if (Shot == TEXT("night"))
            Sim->skytime = 1218;
        if (Shot == TEXT("dusk"))
            Sim->skytime = 1088;
        if (Shot == TEXT("rain"))
            Weather = 1.0;
        if (Shot == TEXT("map")) {
            Open(ENLPage::Map);
            MapCenter = {-1940, 330};
            MapSize = 2460.0;
        }
        if (Shot == TEXT("help") && !bStageOverlay)
            Act(nl::ui::Handbook);
        if (Shot == TEXT("pause"))
            Open(ENLPage::Pause);
        if (Shot == TEXT("phone"))
            Open(ENLPage::Phone);
        if (Shot == TEXT("album")) {
            Open(ENLPage::Album);
            SelectPhoto(AlbumFiles.Num() + 3);
        }
        if (Shot == TEXT("memories")) {
            Open(ENLPage::Phone);
            Act(nl::ui::Album);
            if (AlbumFiles.IsEmpty() || !PersonalPhoto) {
                UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD gallery import"));
            } else {
                Act(nl::ui::PreviousPhoto);
                const bool last = AlbumIndex == AlbumTotal() - 1 && !PersonalPhoto && AerialPhoto;
                Act(nl::ui::NextPhoto);
                if (!last || AlbumIndex != 0 || !PersonalPhoto) {
                    UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD gallery wrap"));
                } else {
                    UE_LOG(LogTemp, Display, TEXT("N219 VERIFY gallery reopened %d screenshots and 49 aerials"),
                           AlbumFiles.Num());
                }
            }
        }
    }
    if (Shot.StartsWith(TEXT("spot")) && Shot.Len() == 5)
        Teleport(FCString::Atoi(*Shot.Right(1)));
    ToastTime = 0;
}

void ANingliuMode::AutomatedTest() {
    if (!bTest || !bReady || !GEngine || !GEngine->GameViewport)
        return;
    if (FScreenshotRequest::IsScreenshotRequested())
        return;
    if (bFilm) {
        FilmTest();
        return;
    }
    if (TestIndex >= TestShots.Num()) {
        if (++TestFrame == 8) {
            UE_LOG(LogTemp, Display, TEXT("N219 REVIEW COMPLETE %d captures"), TestIndex);
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    if (!TestFrame) {
        FString Which = TestShots[TestIndex].ToLower();
        bool Clean = Which.RemoveFromEnd(TEXT("-clean"));
        VerificationSlots.Reset();
        if (Which == TEXT("shutter") || Which == TEXT("issuepost"))
            VerificationSlots =
                TestDir / TEXT("TemporarySaves") / FGuid::NewGuid().ToString(EGuidFormats::Digits);
        SetTestShot(Which, true);
        // A review cut can cross the entire campus in one frame. Finish the
        // previous sky job and paint this scene before counting capture frames.
        if (Which.StartsWith(TEXT("atlas")) || Which.StartsWith(TEXT("basket")) ||
            Which.StartsWith(TEXT("pitch")) || Which.StartsWith(TEXT("feng")))
            Scene.Climate.SnapNext = true;
        if (Clean)
            bHUD = false;
        DeltaFrame = 0.0167;
    }
    ++TestFrame;
    if (Scenario == TEXT("group074track-wave-snap")) {
        if (TestFrame == 12) {
            Capture();
            return;
        }
        if (TestFrame < 14 || bPhotoDelay)
            return;
        if (TestFrame == 14 || Page != ENLPage::Album) {
            if (PhotoCount != 1 || Page != ENLPage::Play || PortraitFriends.choice ||
                Journal.entry(nl::Footprint::GroupPhoto).visits != 0) {
                UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD companions captured as main quest"));
                return;
            }
            Open(ENLPage::Phone);
            Act(nl::ui::Album);
            if (!PersonalPhoto || AlbumFiles.IsEmpty() || !AlbumFiles[0].EndsWith(TEXT("-friends.png"))) {
                UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD companions album reopen"));
                return;
            }
            UE_LOG(LogTemp, Display, TEXT("N219 VERIFY companions reopened separately from quest"));
        }
        if (TestFrame < 22)
            return;
    }
    if (Scenario == TEXT("issuepost")) {
        if (TestFrame == 12) {
            Capture();
            return;
        }
        if (TestFrame < 14 || bPhotoDelay)
            return;
        if (Page == ENLPage::Play) {
            if (PhotoCount != 1 || QuestStep != 3 || IssuePhoto.IsEmpty()) {
                UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD missing print photograph"));
                return;
            }
            Edition.choose(0);
            Edition.choose(2);
            Edition.choose(1);
            Edition.choose(1);
            Edition.wake(0);
            Edition.gather({true, 8, {540, 5, 34, 239, 0, 4}, {639, 0, 22, 224, 972, 7}});
            Edition.choose(Edition.correct());
            Edition.choose(Edition.correct());
            Edition.choose(2);
            Edition.handOut(1023);
            if (!LoadText(SaveText()) || !Edition.done()) {
                UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD missing first edition"));
                return;
            }
            StoryAction(nl::ui::Letters);
            TestFrame = 14;
            return;
        }
        if (ViewingIssue() && PhotoCount == 1) {
            if (TestFrame < 26)
                return;
            if (!PrintPhoto)
                UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD photo not decoded on press"));
            StoryAction(nl::ui::SaveIssue);
            return;
        }
        if (ViewingIssue()) {
            if (PhotoCount != 2 || !PhotoProblem.IsEmpty() || !PhotoFile.EndsWith(TEXT("-issue.png"))) {
                UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD failed to save edition"));
                return;
            }
            Open(ENLPage::Album);
            if (!PersonalPhoto || AlbumFiles.IsEmpty() || !AlbumFiles[0].EndsWith(TEXT("-issue.png"))) {
                UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD failed to read edition"));
            } else {
                UE_LOG(LogTemp, Display,
                       TEXT("N219 VERIFY printed actual group photograph and reopened newspaper"));
            }
            TestFrame = 17;
            return;
        }
    }
    if (Scenario == TEXT("shutter")) {
        if (TestFrame == 12) {
            Capture();
            return;
        }
        if (TestFrame < 14 || bPhotoDelay)
            return;
        if (!HasSavedJourney() || PhotoCount != 1 || QuestStep != 3 || Page != ENLPage::Play ||
            Journal.entry(nl::Footprint::GroupPhoto).visits != 1)
            UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD shutter photos=%d quest=%d"), PhotoCount, QuestStep);
    }
    int32 Hold = 23;
    FParse::Value(FCommandLine::Get(), TEXT("NingHold="), Hold);
    const int32 settle = TestIndex == 0 ? FMath::Max(Hold, 68) : FMath::Max(Hold, 8);
    if (TestFrame >= settle) {
        const bool settled = Scene.Climate.Settled(Seconds);
        if (!settled && TestFrame < 240)
            return;
        if (!settled)
            UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD weather did not settle for %s"), *Scenario);
        const bool showGuide = Scenario.StartsWith(TEXT("manual")) || Scenario == TEXT("help") ||
                               Scenario == TEXT("pose06help") || Scenario == TEXT("pose06helpmore");
        if (showGuide && Page != ENLPage::Help) {
            Act(nl::ui::Handbook);
            if (Scenario == TEXT("manualaway"))
                Act(nl::ui::FirstChapter + 3);
            if (Scenario == TEXT("pose06helpmore"))
                Act(nl::ui::FirstChapter + 1);
            if (Page == ENLPage::Help)
                return; // Draw the overlay before capturing.
            UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD F1 did not open for %s"), *Scenario);
        }
        if (Scenario.StartsWith(TEXT("sky"))) {
            auto& air = Scene.Climate;
            UE_LOG(
                LogTemp, Display,
                TEXT(
                    "N219 SKY SHOT %s clock %.2f req %.2f sec %.2f transition %.2f duration %.2f mix %.2f wet %.2f live=%d working=%d ready=%d"),
                *Scenario, WorldTime, air.RequestedTime, Seconds, air.Transition, air.Duration,
                air.PreviousBlend, air.Movement.wetness, int(air.Live()), int(air.Work.IsValid()),
                int(air.Work.IsReady()));
        }
        FString ShotName = FPaths::MakeValidFileName(TestShots[TestIndex]);
        FString Path = TestDir / (ShotName + TEXT(".png"));
        auto eye = Scene.Camera->GetActorLocation();
        auto focus = bRide ? Train->car() : Sim->focus();
        UE_LOG(LogTemp, Display,
               TEXT("N219 REVIEW %s focus=%.2f %.2f %.2f eye=%.2f %.2f %.2f meanMs=%.2f world=%d clicks=%d"),
               *ShotName, focus.p.x, focus.p.z, focus.h, eye.Y * 0.01, -eye.X * 0.01, eye.Z * 0.01,
               DeltaFrame * 1000, int(Page), Clicks.Num());
        FScreenshotRequest::RequestScreenshot(Path, false, false);
        TestFrame = 0;
        ++TestIndex;
    }
}

void ANingliuMode::LocationShot(const FString& Shot) {
    EnableFreedom();
    Sim->skytime = Shot.Contains(TEXT("night")) ? 1194.0 : Shot.Contains(TEXT("dusk")) ? 1084.0 : 852.0;
    const auto look = [&](nl::V p, nl::V target, double pitch, double altitude = 0.0) {
        const double ang = (target - p).yaw();
        if (altitude > 0.0)
            FreeWarp({p, altitude, ang}, -1, true);
        else
            SendTo(p, ang, City.ground(p).h);
        bFirst = true;
        ViewPitch = pitch;
        ToastTime = 0;
    };
    if (Shot.StartsWith(TEXT("atlasmap"))) {
        Act(nl::ui::Garden);
        bHUD = true;
        Open(ENLPage::Map);
        const bool sport = Shot.Contains(TEXT("sport"));
        Act(sport ? nl::ui::MapSports : nl::ui::MapCampus);
        if (!sport) {
            MapCenter = {-2524.0, 625.0};
            MapSize = 572.0;
        }
        ToastTime = 0;
        return;
    }
    if (Shot.StartsWith(TEXT("atlas"))) {
        // Repeatable survey images from the normal walk/fly camera. The
        // command line encodes eye and aim in decimetres, pitch in mrad.
        TArray<FString> fields;
        Shot.ParseIntoArray(fields, TEXT("_"), true);
        if (fields.Num() != 7) {
            UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD survey parameters %s"), *Shot);
            return;
        }
        const auto scaled = [&](int n) { return FCString::Atoi(*fields[n]) / 10.0; };
        look({scaled(1), scaled(2)}, {scaled(3), scaled(4)}, scaled(5) * 0.01, scaled(6));
        bHUD = false;
        return;
    }
    if (Shot.StartsWith(TEXT("survey"))) {
        // Street-level pairs from the four building surveys, also used on the previous terrain.
        struct FacadeView {
            const TCHAR* name;
            nl::V eye, aim;
            double pitch, height;
        };
        static const FacadeView views[] = {
            {TEXT("surveyunionfront"), {-1860.793, 352.411}, {-1844.138, 350.194}, 0.216, 0.00},
            {TEXT("surveyunionstairs"), {-1843.296, 355.620}, {-1841.271, 343.665}, 0.246, 0.00},
            {TEXT("surveyunionyard"), {-1823.451, 353.447}, {-1804.325, 357.354}, 0.127, 0.00},
            {TEXT("surveyunionside"), {-1844.131, 385.563}, {-1832.421, 379.426}, 0.294, 0.00},
            {TEXT("surveyunionhigh"), {-1873.802, 400.053}, {-1816.959, 345.998}, -0.627, 70.00},
            {TEXT("surveytheatreface"), {-1980.403, 389.916}, {-2002.654, 393.872}, 0.165, 0.00},
            {TEXT("surveytheatreside"), {-1986.701, 369.672}, {-2009.687, 388.727}, 0.162, 0.00},
            {TEXT("surveytheatredusk"), {-1981.090, 406.023}, {-2003.659, 394.388}, 0.176, 0.00},
            {TEXT("surveytheatreair"), {-1975.817, 351.851}, {-2022.663, 392.283}, -0.590, 53.50},
            {TEXT("surveyyuegate"), {-2914.737, 776.037}, {-2936.938, 770.848}, 0.309, 0.00},
            {TEXT("surveyyueyard"), {-2935.697, 807.362}, {-2951.458, 812.442}, 0.335, 0.00},
            {TEXT("surveyyuewest"), {-2965.104, 851.202}, {-2970.983, 810.965}, 0.267, 0.00},
            {TEXT("surveyyuehigh"), {-2959.077, 867.091}, {-2943.909, 806.397}, -0.677, 73.00},
            {TEXT("surveylaneast"), {-2849.655, 885.043}, {-2867.266, 894.329}, 0.364, 0.00},
            {TEXT("surveylanstreet"), {-2848.219, 901.863}, {-2869.545, 889.314}, 0.247, 0.00},
            {TEXT("surveylannorth"), {-2894.500, 824.413}, {-2907.480, 858.450}, 0.210, 0.00},
            {TEXT("surveylanpatio"), {-2904.771, 896.770}, {-2898.125, 882.052}, 0.402, 0.00},
            {TEXT("surveylanwest"), {-2978.836, 879.785}, {-2909.481, 891.716}, -0.146, 29.80},
            {TEXT("surveywestbars"), {-2935.868, 1007.456}, {-2914.860, 863.024}, -0.552, 109.87},
            {TEXT("surveylanblue"), {-2864.912, 866.982}, {-2891.605, 855.018}, 0.286, 0.00},
            {TEXT("surveyunionnight"), {-1861.362, 350.474}, {-1844.794, 351.231}, 0.210, 0.00},
            {TEXT("surveylanstreetnight"), {-2848.219, 901.863}, {-2869.545, 889.314}, 0.247, 0.00},
            {TEXT("surveyyuegatenight"), {-2915.219, 776.139}, {-2936.857, 770.687}, 0.305, 0.00},
            {TEXT("surveyunionglass"), {-1856.546, 352.896}, {-1845.022, 351.123}, 0.260, 0.00},
            {TEXT("surveyyueplaza"), {-2925.622, 761.498}, {-2935.882, 770.420}, 0.360, 0.00},
            {TEXT("surveyyuecollege"), {-2935.227, 811.202}, {-2946.047, 819.200}, 0.147, 0.00},
            {TEXT("surveylanfoyer"), {-2869.595, 896.429}, {-2889.978, 905.805}, -0.027, 0.00},
            {TEXT("surveylanquad"), {-2877.032, 915.523}, {-2876.653, 934.500}, 0.289, 0.00},
            {TEXT("surveytheatreclose"), {-1991.696, 379.228}, {-2005.063, 383.373}, 0.256, 0.00},
        };
        for (const auto& view : views) {
            if (Shot == view.name || Shot == FString(view.name) + TEXT("-clean")) {
                look(view.eye, view.aim, view.pitch, view.height);
                return;
            }
        }
        // Fixed pairs for checking the new roofs against the previous terrain and aerials.
        if (Shot.StartsWith(TEXT("surveytowers")))
            look({-2204.2, 190.4}, {-2130.2, 115.8}, -0.359, 52.0);
        else if (Shot.StartsWith(TEXT("surveybrick")))
            look({-2136.55, 117.6}, {-2160.28, 110.10}, -0.185, 15.6);
        else if (Shot.StartsWith(TEXT("surveyground")))
            look({-2163.45, 131.8}, {-2160.28, 110.10}, 0.38);
        else if (Shot.StartsWith(TEXT("surveyjijia")))
            look({-1948.40, 251.52}, {-1983.4, 204.3}, -0.527, 43.0);
        else if (Shot.StartsWith(TEXT("surveydoor")))
            look({-1984.6, 241.3}, {-1978.9, 218.4}, 0.172);
        else if (Shot.StartsWith(TEXT("surveyqiming")))
            look({-2086.18, 121.64}, {-2116.5, 77.0}, -0.403, 31.0);
        else if (Shot.StartsWith(TEXT("surveyhall")))
            look({-1875.45, 230.63}, {-1827.5, 290.0}, -0.489, 43.0);
        else if (Shot.StartsWith(TEXT("surveyunion")))
            look({-1911.44, 354.82}, {-1822.0, 316.4}, -0.716, 101.0);
        else if (Shot.StartsWith(TEXT("surveysolar")))
            look({-1525.61, 132.87}, {-1562.67, 95.82}, -0.448, 45.0);
        else if (Shot.StartsWith(TEXT("surveyeast")))
            look({-1475.6, 131.3}, {-1565.8, 53.5}, -0.489, 79.0);
        else if (Shot.StartsWith(TEXT("surveywest")))
            look({-2979.1, 526.9}, {-2940.4, 395.3}, -0.555, 97.0);
        else if (Shot.StartsWith(TEXT("surveystair")))
            look({-2890.2, 463.2}, {-2852.3, 431.1}, -0.363, 34.0);
        else
            UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD survey shot %s"), *Shot);
        return;
    }
    if (Shot.StartsWith(TEXT("feng"))) {
        using namespace nl::feng;
        const auto entrancePoint = entrance();
        if (Shot == TEXT("fengwide"))
            look(world(32.0, -164.0), world(6.0, -9.0), -0.43, 66.0);
        else if (Shot == TEXT("fengair"))
            look(world(98.0, -71.0), world(7.0, -19.0), -0.911, 164.0);
        else if (Shot == TEXT("fengwall"))
            look(world(71.0, -48.0), world(65.8, -72.0), 0.026);
        else if (Shot == TEXT("fengstairs"))
            look(world(-10.0, -114.0), world(-5.0, -99.0), 0.178);
        else if (Shot == TEXT("fengupper"))
            look(world(-4.0, -100.0), world(10.0, -55.0), -0.071, deck + 2.9);
        else if (Shot == TEXT("fengmap")) {
            SendTo(entrancePoint.p, entrancePoint.ang, entrancePoint.h);
            Pin = {spawn().p, TEXT("风云赛场篮球场"), deck, true};
            Open(ENLPage::Map);
            MapCenter = MapCursor = world(3.0, -20.0);
            MapSize = 303.0;
        } else {
            int id = Shot.Contains(TEXT("last")) ? 7 : Shot.Contains(TEXT("first")) ? 0 : 2;
            const bool north = !Shot.Contains(TEXT("south"));
            const double facing = nl::turn((north ? 0.0 : nl::halfTurn) - angle(id));
            SendTo(court(id, 0.0, north ? 6.0 : -6.0), facing, deck);
            Person.Gender = Shot.Contains(TEXT("girl")) ? 1 : 0;
            ApplyLook();
            if (!Shot.Contains(TEXT("idle")))
                Court.review(Sim->player, ViewYaw, Person.Gender == 1, FCString::Atoi(*Shot.Right(1)));
            ViewPitch = 0.0;
            bViewSet = false;
            ToastTime = 0.0;
        }
        return;
    }
    if (Shot.StartsWith(TEXT("track"))) {
        using T = nl::TrackTrial;
        auto pt = [](double u, double v) {
            return T::world({u, v});
        };
        if (Shot == TEXT("trackview"))
            look(pt(65.0, 133.0), pt(-4.0, -5.0), -0.503, 74.5);
        else if (Shot == TEXT("trackair"))
            look(pt(117.0, -9.0), pt(-3.0, 0.0), -0.919, 157.0);
        else if (Shot == TEXT("trackdusk"))
            look(pt(41.0, 83.0), pt(-24.0, 4.0), -0.254, 24.0);
        else if (Shot == TEXT("trackgoal"))
            look(pt(7.0, -38.0), pt(-2.0, -56.0), -0.078);
        else if (Shot == TEXT("trackstand"))
            look(pt(-26.0, 9.0), pt(-52.0, 1.0), 0.024);
        else if (Shot == TEXT("trackbleachers"))
            look(pt(-54.8, -19.7), pt(10.0, -4.0), -0.109);
        else if (Shot == TEXT("trackentry"))
            look(pt(69.0, 24.0), pt(51.0, 23.5), 0.045);
        else if (Shot == TEXT("trackmap")) {
            SendTo(pt(67.0, 24.0), 0.0, 0.14);
            Pin = {T::origin, TEXT("中苑主田径场"), 0.126, true};
            Open(ENLPage::Map);
            MapCenter = MapCursor = T::origin;
            MapSize = 427.0;
        } else {
            const auto start = T::at(12.0, 40.0);
            SendTo(start.p, start.ang, start.h);
            const double finish = Shot == TEXT("tracklap")      ? 0.562
                                  : Shot == TEXT("trackfinish") ? 0.967
                                  : Shot == TEXT("trackresult") ? 1.01
                                                                : 0.0;
            ToastTime = 0.0;
            if (finish > 0.0) {
                Track.start(Sim->player);
                for (int j = 1; j <= int(3900.0 * finish); ++j) {
                    Sim->player = T::at(12.0 + double(j) * T::length / 3900.0, 40.0);
                    Track.tick(Sim->player, 1.0 / 60.0);
                }
                ViewYaw = Sim->player.ang;
                Sim->cadence = 1.43;
                Sim->motion = finish > 1.0 ? 0.0 : 6.5;
            }
            ViewPitch = -0.164;
            bViewSet = false;
        }
        return;
    }
    if (Shot.StartsWith(TEXT("wc")) && City.cuts.size() >= 4) {
        const auto& walk = City.cuts[2];
        const auto& road = City.cuts[3];
        const auto at = [&](const nl::Cut& c, double s, double side, double reach, double pitch,
                            int vehicle = -1) {
            const auto p = c.at(s, side), q = c.at(s + reach, side);
            const double yaw = (q - p).yaw();
            SendTo(p, yaw, City.ground(p, c.level(s)).h);
            if (vehicle >= 0) {
                auto& v = Sim->cars[vehicle];
                v.pose = Sim->player;
                Sim->driving = vehicle;
                v.pitch = std::atan2(c.level(s + (reach < 0 ? -1.0 : 1.0)) - c.level(s), 1.0);
            }
            bFirst = !Shot.EndsWith(TEXT("chase"));
            ViewPitch = pitch;
            ToastTime = 0;
        };
        if (Shot == TEXT("wcair"))
            look({-1773.0, 336.0}, {-1736.0, 392.0}, -0.763, 59.0);
        else if (Shot == TEXT("wcabove"))
            look({-1741.0, 396.5}, {-1739.0, 433.0}, -1.329, 83.0);
        else if (Shot == TEXT("wcstairs"))
            at(walk, -29.0, 0.035, 14.0, -0.086);
        else if (Shot == TEXT("wcstep"))
            at(walk, -21.28, 0.96, 11.0, -0.318);
        else if (Shot == TEXT("wcwalk"))
            at(walk, -5.23, -0.48, 8.0, -0.007);
        else if (Shot == TEXT("wcexit"))
            at(walk, 7.06, 0.28, 11.0, 0.208);
        else if (Shot == TEXT("wcstreets"))
            look({-1745.5, 368.4}, {-1739.0, 397.0}, -0.136);
        else if (Shot == TEXT("wceast"))
            at(walk, 26.7, 0.9, -14.0, -0.053);
        else if (Shot == TEXT("wcroad"))
            at(road, -61.9, 1.82, 18.2, -0.113);
        else if (Shot == TEXT("wccurve"))
            at(road, -43.0, 1.54, 16.0, -0.165);
        else if (Shot == TEXT("wcunder"))
            at(road, -15.69, 1.226, 12.0, -0.03);
        else if (Shot == TEXT("wcportal"))
            at(road, -29.18, 1.53, 14.0, -0.127);
        else if (Shot == TEXT("wcclimb"))
            at(road, 10.89, 0.96, 14.0, 0.03);
        else if (Shot == TEXT("wcreverse"))
            at(road, 48.74, -1.15, -15.0, -0.139);
        else if (Shot == TEXT("wccar"))
            at(road, -33.0, 1.73, 13.0, -0.108, 0);
        else if (Shot == TEXT("wcshuttlechase"))
            at(road, -38.6, 1.77, 6.0, -0.195, 2);
        else if (Shot == TEXT("wcdrivechase"))
            at(road, 37.3, -1.72, -7.0, -0.194, 0);
        else if (Shot == TEXT("wcmap")) {
            Teleport(16);
            Open(ENLPage::Map);
            MapCenter = MapCursor = {-1741.0, 392.0};
            MapSize = 233.0;
        } else
            at(road, -41.53, 1.6, 15.5, -0.194, 1);
        return;
    }
    if (Shot == TEXT("valleyold"))
        look({-1887.6, 380.24}, {-1885.576, 393.448}, 0.079);
    else if (Shot == TEXT("valleycross"))
        look({-1883.47, 410.12}, {-1878.51, 441.5}, 0.144);
    else if (Shot == TEXT("valleyroof"))
        look({-1750.82, 562.8}, {-1908.0, 489.6}, -0.434, 88.0);
    else if (Shot == TEXT("valleyavenue"))
        look({-1800.3, 519.62}, {-1841, 473.6}, 0.276);
    else if (Shot == TEXT("valleywalk"))
        look({-1899.65, 489.97}, {-1934.7, 495.8}, 0.241);
    else if (Shot == TEXT("valleyhall"))
        look({-1843.15, 458.1}, {-1807.0, 435.8}, 0.205);
    else if (Shot == TEXT("valleyair"))
        look({-1951.7, 305.9}, {-1857.0, 456.6}, -0.528, 107.0);
    else if (Shot.StartsWith(TEXT("valley")))
        look({-1879.75, 435.7}, {-1862.88, 451.65}, 0.163);
    else if (Shot == TEXT("centraldrive"))
        look({-1934.91, 410.82}, {-2060.6, 431.25}, 0.028);
    else if (Shot == TEXT("centralroof"))
        look({-2209.2, 503.5}, {-1987.0, 419.2}, -0.465, 101.0);
    else if (Shot == TEXT("centralshops"))
        look({-2089.87, 449.15}, {-2091.0, 514.0}, 0.119);
    else if (Shot == TEXT("centralmarket"))
        look({-1986.61, 418.69}, {-1990.0, 390.0}, 0.143);
    else if (Shot == TEXT("gymroof"))
        look({-1247.0, 79.3}, {-1330.74, 2.35}, -0.56, 81.0);
    else if (Shot == TEXT("gymwide"))
        look({-1286.68, 109.37}, {-1326.0, 49.65}, 0.238);
    else if (Shot == TEXT("gymdoors"))
        look({-1319.24, 77.78}, {-1323.3, 51.74}, 0.335);
    else if (Shot == TEXT("gyminside"))
        look(nl::hall::world(2.28, -43.69), nl::hall::world(0.0, -3.0), 0.019);
    else if (Shot == TEXT("gymcourt"))
        look({-1340.6, 11.0}, {-1328.8, 3.28}, 0.067);
    else if (Shot == TEXT("gymbleachers") || Shot == TEXT("gymbleachersnight"))
        look(nl::hall::world(-27.0, -7.35), nl::hall::world(0.0, -16.8), -0.112);
    else if (Shot == TEXT("gym7"))
        look(nl::hall::world(45.0, -23.0), nl::hall::world(35.0, -23.0), 0.153);
    else if (Shot == TEXT("gymannex"))
        look({-1341.54, -58.86}, {-1334.7, -29.3}, 0.106);
    else if (Shot == TEXT("gymrear"))
        look(nl::hall::world(-3.0, 83.0), nl::hall::world(0.0, 61.0), 0.209);
    else
        look({-1315.71, 102.5}, {-1323.22, 51.12}, 0.214);
}
