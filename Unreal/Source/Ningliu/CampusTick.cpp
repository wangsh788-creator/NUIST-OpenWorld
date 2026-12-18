#include "NingliuMode.h"
#include "CampusReadings.h"
#include "PeopleSweep.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraActor.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"

bool ANingliuMode::AdvanceBus(double delta) {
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
    // 到站自动下车的这一帧仍按乘客处理，不能再走一步。
    return wasPassenger;
}

bool ANingliuMode::PrepareActions(double delta, nl::Commands& cmd) {
    if (Court.active())
        CourtTick(delta, cmd);
    if (Sports.active())
        FieldBefore(cmd);
    if (Kit.active()) {
        Action.advanceReactions(delta);
        cmd.allowTraversal = false;
        return false;
    }
    const bool acting = ActionsAllowed() || (!Sports.active() && !Court.active() && !Flight.flying && !bRide &&
                                             Sim->driving < 0 && Action.posing());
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
    return acting;
}

void ANingliuMode::AdvanceOutdoors(double delta, nl::Commands& cmd) {
    ExitAssist(delta, cmd);
    Bikes.before(*Sim, cmd);
    const auto beforeTick = Sim->focus();
    // A restored car can cover a meeting spot even after the player
    // has stepped out. Resolve occupied home positions on foot too.
    Roadside.resize(3 + City.guards.size());
    for (int i = 0; i < 3; ++i) {
        const auto place = ContactActor(i, CanMeetFriends());
        const nl::V p{place.x, place.z};
        nl::people::stand(*Sim, Roadside[i], {p, place.h, (beforeTick.p - p).yaw()}, 0x610000u + i, delta);
    }
    for (int i = 0; i < int(City.guards.size()); ++i) {
        auto& npc = Roadside[3 + i];
        const auto p = City.guards[i].stand;
        if (npc.id && !Displaced(3 + i) && (beforeTick.p - p).size2() > 625.0)
            continue;
        nl::people::stand(*Sim, npc, {p, City.ground(p).h + 0.026, (beforeTick.p - p).yaw()}, 0x620000u + i,
                          delta);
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

void ANingliuMode::ResolveMovement(double delta, bool acting) {
    DamageStep(delta);
    if (Sim->traversal.active() || Sim->traversal.armed)
        Bump.reset();
    else
        Bump.step(*this, delta);
    // 先结算移动，再看追击距离。刚命中时从下一帧开始倒计时。
    AdvanceResponse(delta);
    if (bSandbox && !Kit.touches.empty())
        ResolveKitContacts();
    if (acting && !Record.pending())
        AfterContact(delta);
    if (Sports.active())
        FieldAfter(delta);
}

void ANingliuMode::AdvanceTrack(double delta) {
    const bool stride = !bRide && !Line.state.aboard && !Flight.flying && Sim->driving < 0 &&
                        !School.active() && !Bikes.toss.active() && !Record.pending() &&
                        !Action.drill.active() && !Sim->inWater && !Court.active() && !Sports.active();
    const auto lap = Track.tick(Sim->player, delta, false, stride);
    using Lap = nl::TrackTrial::Event;
    if (lap == Lap::Split)
        Scene.Sound(TEXT("message"), 0.35 * SoundVolume, 1.0 + 0.08 * Track.completed);
    if (lap == Lap::Finish) {
        Scene.Sound(TEXT("stamp"), 0.62 * SoundVolume);
        const bool attended = ClubResult(1);
        if (!bSandbox && (Track.record || attended))
            Save(false);
    }
}

void ANingliuMode::AdvanceGameplay(double delta, nl::Commands cmd) {
    if (Page == ENLPage::Photo && !bPhotoDelay && Sim && Sim->posture.active())
        Sim->posture.advance(delta);
    if (Page == ENLPage::Play) {
        if (Track.active() && Record.pending())
            Track.cancel();
        if (Sports.active() && Record.pending())
            Sports.stop();
        if (Record.pending()) {
            Bump.reset();
            const bool meeting = Record.inside();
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

        const bool wasPassenger = AdvanceBus(delta);
        const bool acting = PrepareActions(delta, cmd);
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
        else if (Kit.mounted()) {
            // Rig::step owns both the player pose and the clock while mounted.
        } else if (Flight.flying)
            Flight.tick(*Sim, delta, cmd, ViewPitch);
        else
            AdvanceOutdoors(delta, cmd);

        if (bSandbox && (Kit.active() || !Kit.rounds.empty() || !Kit.bursts.empty())) {
            if (Kit.active() && !Kit.mounted() && Sim->inWater)
                StoreKit();
            Kit.step(*Sim, cmd, ViewPitch, delta);
        }
        SyncTermClock();
        ResolveMovement(delta, acting);
        AdvanceTrack(delta);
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
        KitView.Sound(*this);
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
    KitView.Draw(*this);
    KitView.Sound(*this);
    Interior.Tick(*this);
    UpdateAudio(delta);
    if (PC() && PC()->GetViewTarget() != Scene.Camera)
        PC()->SetViewTarget(Scene.Camera);
}
