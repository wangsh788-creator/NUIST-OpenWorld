#include "NingliuMode.h"
#include "FrameInput.h"

void ANingliuMode::ReadPlayKeys(const FNLInputFrame& Keys, nl::Commands& Cmd) {
    const auto canOpenPhoneTool = [&] {
        return !Sports.active() && !School.active() && !bRide && !Line.state.aboard && !Flight.flying &&
               !Court.active() && !Track.active() && !Action.drill.active();
    };
    if (Keys.press(EKeys::O) && canOpenPhoneTool())
        return ObserveAction(nl::ui::Observation);
    if (Keys.press(EKeys::N) && canOpenPhoneTool()) {
        ContactMeet();
        return;
    }
    if (Keys.press(EKeys::K)) {
        BikeAction(nl::ui::Bikes);
        return;
    }
    if (Keys.press(EKeys::C)) {
        Act(nl::ui::TransitCard);
        return;
    }
    if (Keys.press(EKeys::J) && StationPath >= 0 && !bRide && Sim->driving < 0) {
        bAutoExit = !bAutoExit;
        AutoLastIndex = -1;
        AutoProgress = 0;
        Note(bAutoExit ? TEXT("自动出站已开启。WASD 随时接手。") : TEXT("已停止自动出站。"), 2.45);
        return;
    }
    if (Keys.press(EKeys::F6)) {
        Save(true);
        return;
    }
    if (Keys.press(EKeys::End)) {
        RepairSite();
        return;
    }
    if (Keys.press(EKeys::F9)) {
        if (!bSandbox)
            Resume();
        return;
    }
    if (Keys.press(EKeys::F2)) {
        bHUD = !bHUD;
        return;
    }
    if (Keys.press(EKeys::P)) {
        Act(nl::ui::Camera);
        return;
    }
    if (Sports.active())
        return ReadSportKeys(Keys, Cmd);
    if (bSandbox && ReadFreeKeys(Keys))
        return;
    if (Line.state.aboard)
        return;
    if (Keys.press(EKeys::V) && !Court.active()) {
        if (bRide)
            NextRailCamera();
        else {
            bFirst = !bFirst;
            ViewPitch = -0.079;
            bViewSet = false;
            ViewYaw = Sim->focus().ang;
        }
    }
    if (Keys.press(EKeys::H) && !bRide && !Flight.flying && Sim->driving < 0 && !School.active()) {
        if (Track.active()) {
            Track.cancel();
            return;
        }
        if (FieldAction(0))
            return;
        if (Sim->onFloor && !Bikes.toss.active() && Track.start(Sim->player)) {
            Scene.Sound(TEXT("stamp"), 0.48 * SoundVolume);
            ToastTime = 0.0;
            return;
        }
    }
    if (!bRide && !Flight.flying && Sim->driving < 0 && !School.active() &&
        (Court.active() || Action.drill.active() || nl::CourtPlay::available(Sim->player))) {
        if (Keys.press(EKeys::H)) {
            Action.stop();
            ToggleCourt();
            return;
        }
        if (Keys.press(EKeys::U) && bSandbox && nl::hall::floor(Sim->player)) {
            Court.stop();
            Practice();
            return;
        }
        if (Action.drill.over() && Keys.confirm) {
            Practice(true);
            return;
        }
    }
    if (Court.active()) {
        bCourtTap = Keys.click;
        bCourtHeld = Keys.hold(EKeys::LeftMouseButton);
        Keys.movement(Cmd, ViewYaw);
        return;
    }
    if (ActionsAllowed()) {
        Gesture = {Keys.click, Keys.hold(EKeys::LeftMouseButton), Keys.hold(EKeys::RightMouseButton), ViewYaw};
        if (Keys.click || Gesture.guard)
            bAutoExit = false;
        if (!bSandbox && Keys.click && !Action.marked)
            Note(TEXT("主线中需面向近处的人并长按左键。动手会受到处理。"), 2.7);
    }
    if (Keys.press(EKeys::Y)) {
        SchoolAction(nl::ui::Directory);
        return;
    }
    if (School.active())
        return ReadClassroomKeys(Keys, Cmd);
    ReadTravelKeys(Keys, Cmd);
}

void ANingliuMode::ReadTraversalKeys(const FNLInputFrame& Keys, nl::Commands& Cmd) {
    if (Keys.back) {
        Open(ENLPage::Pause);
        return;
    }
    if (Keys.press(EKeys::F5)) {
        Sandbox();
        return;
    }
    if (Keys.press(EKeys::F6)) {
        Save(true);
        return;
    }
    if (Keys.press(EKeys::F2))
        bHUD = !bHUD;
    if (Keys.press(EKeys::V)) {
        bFirst = !bFirst;
        bViewSet = false;
    }
    Cmd.view = ViewYaw;
    Cmd.jumpHeld = Keys.hold(EKeys::SpaceBar);
    Cmd.allowTraversal = true;
    if (Sim->traversal.armed) {
        Cmd.throttle = Keys.axis(EKeys::W, EKeys::S);
        Cmd.steer = Keys.axis(EKeys::D, EKeys::A);
        Cmd.sprint = Keys.shiftHeld;
    }
}

void ANingliuMode::ReadMeetingKeys(const FNLInputFrame& Keys, nl::Commands& Cmd, double Dt) {
    if (Keys.press(EKeys::F5)) {
        Sandbox();
        return;
    }
    if (Keys.press(EKeys::F6)) {
        Save(true);
        return;
    }
    if (Keys.press(EKeys::F2))
        bHUD = !bHUD;
    Cmd.throttle = Keys.axis(EKeys::W, EKeys::S);
    Cmd.steer = Keys.axis(EKeys::D, EKeys::A);
    if (Keys.press(EKeys::F) || Keys.confirm || Keys.click)
        MeetInput(true, Dt);
}

void ANingliuMode::ReadTossKeys(const FNLInputFrame& Keys) {
    if (Keys.press(EKeys::F5)) {
        Sandbox();
        return;
    }
    if (Keys.press(EKeys::F2))
        bHUD = !bHUD;
    if (!Bikes.toss.released) {
        if (Keys.back || Keys.press(EKeys::RightMouseButton)) {
            Bikes.toss = {};
            Note(TEXT("已放下车。"), 1.35);
            return;
        }
        if (!Keys.hold(EKeys::G))
            LiftBike(true);
    } else if (Keys.back)
        Open(ENLPage::Pause);
}

void ANingliuMode::ReadSportKeys(const FNLInputFrame& Keys, nl::Commands& Cmd) {
    if (Keys.press(EKeys::H)) {
        FieldAction(0);
        return;
    }
    if (Keys.press(EKeys::E) && Sports.soccer()) {
        FieldAction(1);
        return;
    }
    if (Keys.press(EKeys::R)) {
        FieldAction(2);
        return;
    }
    if (Keys.press(EKeys::V)) {
        bFirst = !bFirst;
        ViewPitch = bFirst ? -0.174 : -0.132;
        bViewSet = false;
    }
    Keys.movement(Cmd, ViewYaw);
    SportKeys = {Keys.click, Keys.hold(EKeys::LeftMouseButton), Keys.press(EKeys::RightMouseButton), Cmd.steer};
    Zoom = nl::clamp(Zoom - Keys.scroll * 0.09, 0.81, 1.36);
}

bool ANingliuMode::ReadFreeKeys(const FNLInputFrame& Keys) {
    if (Keys.press(EKeys::T))
        Act(Keys.shiftHeld ? nl::ui::TwoHoursEarlier : nl::ui::TwoHoursLater);
    if (Keys.press(EKeys::B))
        Act(nl::ui::NextWeather);
    if (Keys.press(EKeys::Zero))
        Act(nl::ui::PauseClock);
    if (Keys.press(EKeys::One)) {
        NewCar(0);
        return true;
    }
    if (Keys.press(EKeys::Two)) {
        NewCar(1);
        return true;
    }
    if (Keys.press(EKeys::Three)) {
        NewCar(2);
        return true;
    }
    if (Keys.press(EKeys::Four)) {
        FreeAction(nl::ui::RideMetro);
        return true;
    }
    if (Keys.press(EKeys::Five)) {
        NewCar(3);
        return true;
    }
    if (Keys.press(EKeys::Z)) {
        ToggleFlight();
        return true;
    }
    return false;
}

void ANingliuMode::ReadClassroomKeys(const FNLInputFrame& Keys, nl::Commands& Cmd) {
    if (Keys.press(EKeys::R)) {
        LeaveSchool();
        return;
    }
    if (Keys.press(EKeys::F) || Keys.press(EKeys::E)) {
        Interact();
        return;
    }
    if (Keys.press(EKeys::G)) {
        SchoolAction(nl::ui::RoomActivity);
        return;
    }
    if (Keys.press(EKeys::L)) {
        SchoolAction(nl::ui::ToggleRoomLight);
        return;
    }
    if (Keys.press(EKeys::O) && School.seat >= 0 && !School.library() && !School.social()) {
        LessonAction(nl::ui::Lesson);
        return;
    }
    if (School.seat >= 0 && (Keys.press(EKeys::A) || Keys.press(EKeys::D))) {
        SchoolAction(Keys.press(EKeys::A) ? nl::ui::SeatLeft : nl::ui::SeatRight);
        return;
    }
    if (Keys.press(EKeys::SpaceBar) && School.seat >= 0) {
        SchoolAction(nl::ui::InteractIndoors);
        return;
    }
    Cmd.jump = Keys.press(EKeys::SpaceBar);
    Cmd.jumpHeld = Keys.hold(EKeys::SpaceBar);
    Cmd.allowTraversal = true;
    Zoom = nl::clamp(Zoom - Keys.scroll * 0.12, 0.61, 2.3);
    Keys.movement(Cmd, ViewYaw);
}

void ANingliuMode::ReadTravelKeys(const FNLInputFrame& Keys, nl::Commands& Cmd) {
    if (!bRide && !Flight.flying) {
        if (Keys.press(EKeys::X) && Bikes.returning(*Sim) && (!bSandbox || Keys.shiftHeld)) {
            SlipGate();
            return;
        }
        if (Keys.press(EKeys::J) && Bikes.returning(*Sim)) {
            FenceRoute();
            return;
        }
        if (Keys.press(EKeys::G) && (Bikes.returning(*Sim) || Bikes.mayToss(*Sim))) {
            LiftBike(false);
            return;
        }
    }
    if (Keys.press(EKeys::X) && bSandbox && GuardHere() >= 0) {
        RushGate();
        return;
    }
    if (Keys.press(EKeys::E) && GuardHere() >= 0) {
        Inspect(false);
        return;
    }
    if (Keys.press(EKeys::F) || Keys.press(EKeys::E) || (bRide && Keys.confirm)) {
        Interact();
        return;
    }
    if (bRide) {
        if (Keys.press(EKeys::SpaceBar))
            Interact();
        if ((Keys.press(EKeys::G) || Keys.press(EKeys::R)) && Train->canExit()) {
            if (Train->target == 1)
                Board(1, -1);
            else if (Train->direction == 1) {
                Train->leave();
                Scene.Sound(TEXT("close"), 0.61 * SoundVolume);
            } else {
                Board(0, 1);
            }
        }
        return;
    }
    if (Keys.press(EKeys::R)) {
        if (Flight.flying) {
            ToggleFlight();
            return;
        }
        if (Sim->driving >= 0) {
            Sim->restoreVehicle();
            ViewYaw = Sim->focus().ang;
            bViewSet = false;
            Note(TEXT("载具已回到停放点。"));
        } else
            ResetOnFoot();
    }
    if (Keys.press(EKeys::L))
        bLights = !bLights;
    if (Keys.press(EKeys::H) && Sim->driving >= 0)
        Scene.Sound(TEXT("horn"), SoundVolume * 0.44);
    if (Flight.flying) {
        Flight.ascend = (Keys.hold(EKeys::SpaceBar) ? 1.0 : 0.0) -
                        (Keys.hold(EKeys::LeftControl) || Keys.hold(EKeys::RightControl) ? 1.0 : 0.0);
        Flight.speed = nl::clamp(Flight.speed * std::pow(1.25, Keys.scroll), 1.5, 70.0);
    } else
        Zoom = nl::clamp(Zoom - Keys.scroll * 0.12, 0.61, 2.3);
    Keys.movement(Cmd, ViewYaw);
    Cmd.jump = Keys.press(EKeys::SpaceBar);
    Cmd.brake = Keys.hold(EKeys::SpaceBar);
    Cmd.jumpHeld = Cmd.brake;
    Cmd.allowTraversal = true;
}
