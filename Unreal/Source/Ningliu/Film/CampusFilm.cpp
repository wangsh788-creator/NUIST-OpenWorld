// A deterministic local gameplay capture for inspecting moving joints, platform
// transitions, route guidance and opening hours without reading the user's input.
// It is reached only by -NingTest -NingFilm. Each cut begins with a review setup,
// then goes through the normal command integrator, HUD, camera and animation code.
#include "NingliuMode.h"
#include "CampusFrames.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "HAL/PlatformMisc.h"
#include "UnrealClient.h"
#include "AudioMixerBlueprintLibrary.h"
#include "HAL/FileManager.h"
#include "Input/FrameInput.h"
#include "KitFilm.inl"
#include "Tour.h"
#include "Term/Finals.h"
#include "TourFilm.inl"
#include "BreakFilm.inl"
#include "TrailerFilm.inl"
#include "ArchitectureFilm.inl"

namespace {
struct FFilmSetup {
    const TCHAR* Scene;
    double End;
    bool Clean;
};

constexpr FFilmSetup Cuts[] = {{TEXT("title"), 3.0, false},
                               {TEXT("student"), 5.5, false},
                               {TEXT("intro"), 8.5, false},
                               {TEXT("cabin"), 12.0, false},
                               {TEXT("front"), 14.5, true},
                               {TEXT("doors"), 18.5, false},
                               {TEXT("platform"), 25.5, false},
                               {TEXT("turnauto"), 31.5, false},
                               {TEXT("metromark"), 34.0, true},
                               {TEXT("rack"), 36.0, true},
                               {TEXT("scan"), 44.0, false},
                               {TEXT("gate"), 47.0, false},
                               {TEXT("fence"), 49.5, true},
                               {TEXT("pushside"), 52.5, false},
                               {TEXT("challengemenu"), 62.0, false},
                               {TEXT("slipwait"), 67.0, false},
                               {TEXT("throwedgegirl"), 71.0, false},
                               {TEXT("leanstraight"), 73.5, true},
                               {TEXT("impacttree1"), 76.5, true},
                               {TEXT("bus"), 79.0, false},
                               {TEXT("centraldrive"), 81.0, true},
                               {TEXT("oldgate"), 83.0, true},
                               {TEXT("valley"), 85.5, true},
                               {TEXT("valleyroof"), 88.0, true},
                               {TEXT("wcair"), 90.5, true},
                               {TEXT("wcstep"), 94.5, true},
                               {TEXT("wcdrivechase"), 107.5, false},
                               {TEXT("shangwide"), 110.0, true},
                               {TEXT("study0hallfp"), 113.0, true},
                               {TEXT("study2room"), 116.0, true},
                               {TEXT("study3roomslide"), 119.0, true},
                               {TEXT("study0seatfp"), 122.0, false},
                               {TEXT("gym"), 124.5, true},
                               {TEXT("gymbleachers"), 127.0, true},
                               {TEXT("basket0"), 131.5, false},
                               {TEXT("spar"), 135.5, false},
                               {TEXT("teachernote"), 138.0, false},
                               {TEXT("swimside"), 141.0, true},
                               {TEXT("takeoff"), 144.0, false},
                               {TEXT("photo"), 146.5, false},
                               {TEXT("sunset"), 150.0, true}};
}

void ANingliuMode::FilmTest() {
    if (!bTest || !bFilm)
        return;
    if (TourReel)
        return TourFilm();
    if (bKitFilm)
        return KitFilm();
#include "DriveFilm.inl"
#include "ArrivalFilm.inl"
    if (FParse::Param(FCommandLine::Get(), TEXT("NingArchitecture"))) {
        ArchitectureFilm();
        return;
    }
    if (FParse::Param(FCommandLine::Get(), TEXT("NingPostcards"))) {
        constexpr int length = 3 * FilmRate;
        const int slot = FilmFrame / length;
        if (slot >= TestShots.Num()) {
            if (++TestFrame == 8) {
                UE_LOG(LogTemp, Display, TEXT("N219 POSTCARDS COMPLETE %d frames"), FilmFrame);
                FPlatformMisc::RequestExit(false);
            }
            return;
        }
        const int idx = FCString::Atoi(*TestShots[slot]) - 1;
        if (!nl::frames::valid(idx)) {
            UE_LOG(LogTemp, Error, TEXT("N219 invalid shot number %d"), idx + 1);
            FPlatformMisc::RequestExit(false);
            return;
        }
        const auto& v = nl::frames::views[idx];
        if (!TestFrame) {
            SetTestShot(FString::Printf(TEXT("frame1%d%d"), idx / nl::frames::perPage + 1,
                                        idx % nl::frames::perPage + 1));
            bFilmHide = true;
            bMusic = false;
            Scene.Climate.SnapNext = true;
            UE_LOG(LogTemp, Display, TEXT("N219 POSTCARD %d starts %d"), idx + 1, FilmFrame);
        }
        const double u = double(FilmFrame % length) / (length - 1);
        const double t = 0.72 * u + 0.28 * nl::ease(u);
        const auto forward = nl::front(v.yaw());
        const double span = nl::clamp((v.target - v.from).len() * 0.19, 1.7, 10.8);
        auto eye = v.from + forward * (span * t * 0.64) + forward.cw() * ((t - 0.48) * span * 0.27);
        auto aim = v.target;
        double above = v.eye, look = v.height;
        if (idx == 1) {
            Scene.Climate.SnapNext = true;
            Sim->skytime = 1076.0 + 55.0 * t;
            above += 0.9 * t;
        } else if (idx == 2) {
            above -= t * 2.7;
            look += 0.8 * t;
        } else if (v.onStand) {
            eye = v.from - forward * (t * 14.0) + forward.cw() * (t * 17.0);
            above += 9.2 * t;
            look -= 3.5 * t;
        } else if (idx == 0) {
            above += 0.65 * t;
            look -= 5.0 * t;
        }
        bBreakFraming = true;
        CaptureFov = v.lens - 3.8 * t;
        BreakEye = FNLScene::World(eye, above);
        BreakAim = FNLScene::World(aim, look);
        DeltaFrame = 1.0 / FilmRate;
        if (++TestFrame < (slot ? 10 : 44))
            return;
        if (!bFilmProof || FilmFrame % 15 == 0 || FilmFrame % length == length - 1)
            FScreenshotRequest::RequestScreenshot(TestDir / FString::Printf(TEXT("frame_%05d.png"), FilmFrame),
                                                  false, false);
        if (++FilmFrame % length == 0)
            TestFrame = 0;
        return;
    }
    if (bBreakFilm) {
        BreakFilm();
        return;
    }
    if (bTrailer) {
        TrailerFilm();
        return;
    }
    if (TestIndex >= int(UE_ARRAY_COUNT(Cuts))) {
        if (++TestFrame == 8) {
            UE_LOG(LogTemp, Display, TEXT("N219 FILM COMPLETE %d frames at %d fps"), FilmFrame, FilmRate);
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    const FFilmSetup& cut = Cuts[TestIndex];
    const double dt = 1.0 / FilmRate;
    const int settle = TestIndex == 0 ? 70 : 13;
    const int first = TestIndex == 0 ? 0 : FMath::RoundToInt(Cuts[TestIndex - 1].End * FilmRate);
    const int last = FMath::RoundToInt(cut.End * FilmRate);
    if (!TestFrame) {
        SetTestShot(FString(cut.Scene));
        bFilmHide = cut.Clean;
        if (Scenario == TEXT("intro") || Scenario == TEXT("doors")) {
            double elapsed = Scenario == TEXT("intro") ? 0.7 : 22.14;
            Train->begin(false);
            Train->tick(elapsed, true);
            RailStartWorld = 0.0;
            WorldTime = elapsed;
        }
        if (Scenario == TEXT("platform")) {
            bAutoExit = true;
            ViewIdle = 1.0;
        }
        if (Scenario == TEXT("pushside")) {
            Zoom = 0.92;
            ViewIdle = 0.0;
        }
        if (Scenario == TEXT("slipwait")) {
            Sim->duty = 6.8; // Less than 1.2 s before the next visible turn.
        }
        if (Scenario == TEXT("leanstraight")) {
            auto& bike = Sim->cars[1];
            bike.pose.p += nl::right(bike.pose.ang) * 4.6;
            Person.Gender = 1;
            ApplyLook();
        }
        if (Scenario == TEXT("impacttree1")) {
            // Begin in motion, then coast. The scene and solver decide time of impact.
            if (!BeginImpact(1, nl::ImpactKind::Tree, 1, 11.75))
                UE_LOG(LogTemp, Error, TEXT("N219 could not stage the tree approach"));
            ViewYaw = Sim->focus().ang - 0.96;
            ViewPitch = -0.156;
            Zoom = 0.82;
            bFirst = false;
            ViewIdle = 0.0;
            bViewSet = false;
            ToastTime = 0.0;
        }
        if (Scenario == TEXT("wcdrivechase")) {
            auto& v = Sim->cars[0];
            const auto& cutroad = City.cuts[3];
            const double u = cutroad.end() - 0.98;
            v.pose = {cutroad.at(u, -1.83), cutroad.level(u), (cutroad.tangent(u) * -1.0).yaw()};
            v.speed = 8.9;
            v.vel = nl::front(v.pose.ang) * v.speed;
            ViewYaw = v.pose.ang;
            ViewIdle = 3.0;
            Zoom = 0.97;
            bViewSet = false;
        }
        if (Scenario == TEXT("bus")) {
            SendTo({-1510.2, 307.5}, 0.403, 0.06);
            NewCar(1);
            ToastTime = 0.0;
        }
        if (Scenario == TEXT("garage")) {
            NewCar(0);
            bFirst = true;
            ViewPitch = -0.032;
            ToastTime = 0.0;
        }
        if (Scenario == TEXT("swimside")) {
            Zoom = 0.96;
            ViewPitch = -0.16;
        }
        if (Scenario == TEXT("oldgate")) {
            bFirst = true;
            ViewPitch = 0.145;
        }
        if (Scenario == TEXT("photo")) {
            Sim->skytime = 1039.0;
        }
        UE_LOG(LogTemp, Display, TEXT("N219 FILM %s frames %d - %d"), cut.Scene, first, last - 1);
    }
    ++TestFrame;
    if (TestFrame <= settle)
        return;
    const int local = FilmFrame - first;
    const double t = local * dt;
    const double alpha = double(local) / FMath::Max(1, last - first - 1);
    const double eased = nl::ease(alpha);
    nl::Commands cmd;
    cmd.view = ViewYaw;
    Gesture = {};
    bCourtHeld = bCourtTap = false;
    if (Scenario == TEXT("turnauto")) {
        if (local == 15)
            Act(nl::ui::TransitCard); // C opens the actual transit card.
        if (local == 77)
            Act(nl::ui::TapFare); // Tap. J waits for green.
    }
    if (Scenario == TEXT("challengemenu")) {
        if (local == 48)
            Act(nl::ui::GateChallenge); // Deliver the selected private bike.
        if (local == 76)
            Inspect(false); // E, then choose X at the guard.
        if (local == 168)
            Act(nl::ui::RushGate);
        if (local >= 239) {
            cmd.throttle = 0.31;
            ViewIdle = 3.0;
        }
    }
    if (Scenario == TEXT("fence")) {
        const auto& post = City.guards[2];
        const auto axis = post.out.cw();
        ViewYaw = (axis * -1.0 - post.out * (0.29 + 0.39 * eased)).yaw();
        ViewPitch = 0.023 - 0.112 * eased;
        cmd.view = (axis * -1.0).yaw();
        cmd.throttle = 0.62;
    }
    if (Scenario == TEXT("scan")) {
        if (local == 19)
            BikeAction(nl::ui::ScanBike);
        if (local == 83)
            BikeAction(nl::ui::AnotherBike);
        if (local == 101)
            BikeAction(nl::ui::ScanBike);
        if (local == 160) {
            BikeAction(nl::ui::UnlockBike);
            ToastTime = 0.0;
        }
        if (local > 160) {
            cmd.throttle = 0.89;
            cmd.steer = local <= 224 ? 1.0 : 0.11;
        }
    }
    if (Scenario == TEXT("metromark")) {
        ViewYaw = 1.25 + 0.26 * eased;
        ViewPitch = 0.396 + 0.075 * eased;
    }
    if (Scenario == TEXT("rack")) {
        ViewYaw = nl::turn(Sim->player.ang - 0.19 + 0.32 * eased);
        ViewPitch = -0.205;
    }
    if (Scenario == TEXT("platform") && local >= 105)
        bFilmHide = true;
    if (Scenario == TEXT("gate")) {
        cmd.throttle = 0.84;
        cmd.view = -1.331;
        ViewYaw = -1.31 - 0.12 * eased;
        ViewPitch = -0.095 + 0.12 * eased;
    }
    if (Scenario == TEXT("pushside")) {
        cmd.throttle = 1;
        ViewIdle = 0.0;
        ViewYaw = nl::turn(Sim->focus().ang + 1.34 - 0.38 * eased);
        ViewPitch = -0.125;
    }
    if (Scenario == TEXT("bus")) {
        cmd.throttle = 0.93;
        cmd.steer = t > 0.92 ? -0.18 : 0.0;
        ViewIdle = 2.0;
    }
    if (Scenario == TEXT("slipwait")) {
        if (local == 43)
            SlipGate();
        if (Bikes.stage == 3)
            cmd.throttle = 0.31;
    }
    if (Scenario == TEXT("throwedgegirl")) {
        if (local == 11)
            LiftBike(false);
        if (local == 43)
            LiftBike(true);
    }
    if (Scenario == TEXT("leanstraight")) {
        const auto& v = Sim->cars[1];
        cmd.throttle = 0.37;
        cmd.steer = nl::ease((t - 0.17) / 0.31) * nl::ease((2.05 - t) / 0.64);
        ViewIdle = 0;
        ViewYaw = nl::turn(v.pose.ang - 0.14 + 0.29 * eased);
        ViewPitch = -0.13;
        Zoom = 0.74;
    }
    if (Scenario == TEXT("impacttree1")) {
        ViewIdle = 0;
        ViewYaw = Sim->focus().ang - 1.04 - 0.38 * eased;
        ViewPitch = -0.139 - 0.046 * eased;
        Zoom = 0.8 - 0.105 * eased;
        if (t > 2.06)
            cmd.throttle = -0.62;
    }
    if (Scenario == TEXT("centraldrive") || Scenario == TEXT("valley")) {
        cmd.throttle = 0.65;
        ViewYaw = nl::turn(ViewYaw + dt * (Scenario == TEXT("valley") ? -0.118 : 0.046));
        ViewPitch = Scenario == TEXT("valley") ? 0.109 + 0.124 * eased : 0.007 + 0.042 * eased;
    }
    if (Scenario == TEXT("valleyroof") || Scenario == TEXT("wcair")) {
        cmd.throttle = 0.47;
        cmd.steer = -0.38;
        Flight.ascend = 0.156;
        ViewYaw = nl::turn(ViewYaw + dt * 0.063);
        ViewPitch = (Scenario == TEXT("valleyroof") ? -0.421 : -0.728) - 0.105 * eased;
    }
    if (Scenario == TEXT("wcstep")) {
        cmd.view = City.cuts[2].tangent(0.0).yaw();
        cmd.throttle = 1.0;
        cmd.sprint = local >= 16;
        ViewYaw = cmd.view + 0.025 * std::sin(t * 1.41);
        ViewPitch = -0.294 + 0.396 * eased;
    }
    if (Scenario == TEXT("wcdrivechase")) {
        const auto& v = Sim->cars[0];
        const auto& route = City.cuts[3];
        const double s = route.local(v.pose.p).x;
        const nl::V ahead = route.at(s - 7.1, -1.83) - v.pose.p;
        const double angle =
            std::atan2(2.0 * v.axle() * ahead.dot(nl::right(v.pose.ang)), std::max(0.1, ahead.size2()));
        cmd.steer = nl::clamp(angle * (1.0 + std::abs(v.speed) * 0.058) / 0.624, -1.0, 1.0);
        cmd.speedLimit = 9.2;
        cmd.throttle = v.speed < 9.05 ? 1.0 : 0.19;
        bool cockpit = local >= 112 && local < 271;
        if (cockpit != bFirst) {
            bFirst = cockpit;
            bViewSet = false;
        }
        bFilmHide = cockpit;
        ViewIdle = 0.0;
        ViewYaw = nl::turn(v.pose.ang + 0.37 * nl::turn(ahead.yaw() - v.pose.ang));
        ViewPitch = cockpit ? -0.061 : -0.167;
    }
    if (Scenario == TEXT("study0hallfp")) {
        cmd.throttle = 0.76;
        cmd.view = School.building().yaw + nl::tau * 0.25;
        ViewYaw = cmd.view + 0.122 * std::sin(t * 1.35);
        ViewPitch = -0.087 + 0.055 * eased;
    }
    if (Scenario == TEXT("study2room") || Scenario == TEXT("study3roomslide")) {
        ViewYaw = nl::turn(ViewYaw + dt * (Scenario == TEXT("study2room") ? -0.103 : -0.086));
        ViewPitch = -0.122 + 0.093 * eased;
    }
    if (Scenario == TEXT("study0seatfp")) {
        if (local == 23 || local == 63) {
            SchoolAction(nl::ui::RoomActivity);
            ToastTime = 0.0;
        }
    }
    if (Scenario == TEXT("gym") || Scenario == TEXT("gymbleachers")) {
        ViewYaw = nl::turn(ViewYaw + dt * (Scenario == TEXT("gym") ? 0.085 : -0.15));
        if (Scenario == TEXT("gym")) {
            ViewPitch = 0.156 + 0.105 * eased;
            cmd.throttle = 0.57;
        } else
            ViewPitch = -0.144 + 0.131 * eased;
    }
    if (Scenario == TEXT("basket0")) {
        bCourtHeld = local >= 10 && local <= 31;
        bCourtTap = local == 10;
    }
    if (Scenario == TEXT("spar")) {
        const auto& opponent = Action.drill;
        const bool attacking = opponent.phase == nl::Sparring::Phase::Feint && opponent.timer > 0.135;
        const bool counter = attacking && !Action.striking() && opponent.points != 1;
        Gesture = {counter, counter, opponent.points == 1 && t < 2.34, ViewYaw};
        ViewIdle = 1.0;
    }
    if (Scenario == TEXT("teachernote") && local == 25)
        MeetInput(true, dt);
    if (Scenario == TEXT("takeoff")) {
        cmd.throttle = 0.95;
        cmd.steer = 0.23;
        ViewYaw = -0.28 + 0.244 * eased;
        ViewPitch = -0.33 + 0.131 * eased;
        Flight.ascend = 0.441;
    }
    if (Scenario == TEXT("garage")) {
        cmd.throttle = t < 2.15 ? 0.83 : 0.12;
        ViewYaw = -0.1654;
        ViewPitch = -0.054;
    }
    if (Scenario == TEXT("bloom")) {
        ViewYaw = 1.34 + 0.22 * eased;
        ViewPitch = 0.19 - 0.15 * eased;
    }
    if (Scenario == TEXT("oldgate")) {
        ViewYaw = 0.275 + 0.215 * eased;
        ViewPitch = 0.16 - 0.044 * eased;
    }
    if (Scenario == TEXT("shangwide")) {
        ViewYaw = 0.216 + 0.153 * eased;
        ViewPitch = 0.202 + 0.147 * eased;
    }
    if (Scenario == TEXT("librarywide")) {
        ViewYaw = -0.216 + 0.14 * eased;
        ViewPitch = 0.191 + 0.093 * eased;
    }
    if (Scenario == TEXT("swimside")) {
        cmd.throttle = 1;
        cmd.view = 1.0;
        cmd.sprint = true;
        ViewYaw = 2.35 - 0.91 * eased;
        ViewPitch = -0.145 - 0.127 * eased;
        cmd.jump = local == 57;
    }
    if (Scenario == TEXT("qixwide")) {
        ViewYaw = -0.214 + 0.1 * eased;
        ViewPitch = 0.15 + 0.27 * eased;
    }
    if (Scenario == TEXT("photo")) {
        PhotoFov = 64.0 - 5.0 * nl::ease(alpha * 1.45);
        if (local >= 42)
            bFilmHide = true;
    }
    if (Scenario == TEXT("sunset")) {
        Sim->skytime = 1094.0 + 96.0 * nl::ease(alpha * 1.28);
        ViewYaw = -2.66 + 0.162 * eased;
        ViewPitch = 0.364 + 0.142 * eased;
    }
    AdvanceGameplay(dt, cmd);
    if (Scenario == TEXT("impacttree1") && Sim->impact > 3.0)
        UE_LOG(LogTemp, Display, TEXT("N219 CUE contact %d kind=%d"), FilmFrame, int(Sim->contact.kind));
    if (Scenario == TEXT("spar") && (Action.swingCue || Action.impactCue || Action.guardCue))
        UE_LOG(LogTemp, Display, TEXT("N219 CUE spar %d swing=%d hit=%d guard=%d"), FilmFrame,
               int(Action.swingCue), int(Action.impactCue), int(Action.guardCue));
    if (Scenario == TEXT("basket0") && (Court.sound.level > 0.0 || Court.sound.swish))
        UE_LOG(LogTemp, Display, TEXT("N219 CUE ball %d swish=%d"), FilmFrame, int(Court.sound.swish));
    DeltaFrame = dt;
    if (!bFilmProof || local == 0 || local % 15 == 7 || FilmFrame == last - 1) {
        const FString dest = TestDir / FString::Printf(TEXT("frame_%05d.png"), FilmFrame);
        FScreenshotRequest::RequestScreenshot(dest, false, false);
    }
    if (++FilmFrame >= last) {
        if (Scenario == TEXT("turnauto") &&
            (Sim->metro.balance != 18 || Sim->metro.journeys != 1 || Sim->metro.inside())) {
            UE_LOG(LogTemp, Error, TEXT("N219 film did not complete the fare transaction"));
        }
        if (Scenario == TEXT("challengemenu") &&
            (Sim->breaches != 1 || Sim->driving != 1 || Sim->returnBike != -1 || Sim->escort != -1)) {
            UE_LOG(LogTemp, Error, TEXT("N219 film did not finish the gate challenge"));
        }
        if (Scenario == TEXT("wcdrivechase")) {
            auto q = City.cuts[3].local(Sim->focus().p);
            UE_LOG(LogTemp, Display, TEXT("N219 FILM ramp end s=%.2f side=%.2f"), q.x, q.z);
            if (q.x > -51.0 || std::abs(q.z + 1.83) > 1.4)
                UE_LOG(LogTemp, Error, TEXT("N219 film did not drive through both ramps"));
        }
        if ((Scenario == TEXT("slipwait") && (Bikes.stage != 3 || Sim->breaches)) ||
            (Scenario == TEXT("throwedgegirl") && (Bikes.stage != 3 || Sim->driving != -1)) ||
            (Scenario == TEXT("basket0") && Court.made != 1) ||
            (Scenario == TEXT("spar") && Action.drill.points < 1))
            UE_LOG(LogTemp, Error, TEXT("N219 film missing outcome %s, stage=%d made=%d points=%d"), cut.Scene,
                   Bikes.stage, Court.made, Action.drill.points);
        const auto f = bRide ? Train->car() : Sim->focus();
        UE_LOG(
            LogTemp, Display,
            TEXT(
                "N219 FILM END %s position %.2f %.2f %.2f, mode %d, drive %d, water %d, walked %.2f, drove %.2f, scan %d"),
            cut.Scene, f.p.x, f.p.z, f.h, int(Page), Sim->driving, int(Sim->inWater), Sim->metres, Sim->driven,
            ScanId);
        ++TestIndex;
        TestFrame = 0;
    }
}
