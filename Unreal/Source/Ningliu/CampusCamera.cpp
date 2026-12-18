#include "NingliuMode.h"
#include "VaultPose.h"
#include "VehicleLens.h"
#include "DriveCamera.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraActor.h"

// The first ride opens on a flyby and then pans toward the door. Once
// the rider looks around, zero means straight ahead, never 'take over'.
bool ANingliuMode::RailFlyby() const {
    return !bRailManual && CameraStyle == 0 && Page != ENLPage::Photo && Train->phase == nl::S8::Approaching &&
           WorldTime - RailStartWorld < 4.15 && Train->time < 5.0;
}

double ANingliuMode::CabinPan() const {
    if (bRailManual || CameraStyle != 0 || Train->phase != nl::S8::Approaching || Train->time <= 3.0 ||
        RailFlyby())
        return RailPan;
    return RailPan - 0.84 * (1.0 - nl::ease((WorldTime - RailStartWorld - 4.15) / 12.5));
}

namespace {
FVector Facing(double yaw, double pitch) {
    return FVector(std::cos(yaw) * std::cos(pitch), std::sin(yaw) * std::cos(pitch), std::sin(pitch));
}
} // namespace

struct FNLCameraSubject {
    const nl::Pose& focus;
    const nl::Vehicle* vehicle;
    const nl::vaultpose::Lens* vault;

    bool bike() const { return vehicle && vehicle->type == nl::Type::Scooter; }
    bool bus() const { return vehicle && vehicle->type == nl::Type::Shuttle; }
};
void ANingliuMode::PlaceCamera(FVector a, FVector b, double fov, double roll) {
    if (Page == ENLPage::Play && Bump.vehicle == Sim->driving && !Flight.flying && !bRide && !Record.pending())
        Bump.lens(a, b, fov, roll, bFirst);
    Scene.View(a, b, fov, roll);
    SmoothEye = a;
    bViewSet = true;
}

double ANingliuMode::ClearArm(const nl::Pose& pivot, const nl::Pose& desired, double radius) const {
    double f = City.cameraFraction(pivot, desired, radius);
    for (const auto& shelter : BusLook.Sites)
        f = shelter.viewArm(pivot, desired, f);
    return nl::trafficLens(pivot, desired, f, *Sim, Line);
}

void ANingliuMode::UpdateCamera(double Dt) {
    const int previousChase = ChaseVehicle;
    ChaseVehicle = -1; // All special cameras and POV changes break the chase history.
    if (!Scene.Camera)
        return;
    if (bTest && bBreakFraming) {
        Scene.View(BreakEye, BreakAim, CaptureFov);
        return;
    }

    if (bSandbox && Kit.active() && Page != ENLPage::Home && Page != ENLPage::Photo &&
        Page != ENLPage::Profile) {
        Kit.camera(*Sim, ViewYaw, ViewPitch);
        auto eye = FNLScene::World(Kit.eye);
        const double tremor = Kit.shake * std::sin(Kit.clock * 94.0);
        eye.Z += tremor * 4.2;
        PlaceCamera(eye, eye + Facing(Kit.eye.ang, Kit.pitch) * 1800.0, Kit.fov(),
                    tremor * .51 + (Kit.heli() && Kit.scope ? Kit.rig.roll * 13.0 : 0.0));
        return;
    }

    // 过场、交互和乘车先选定机位。仅普通跟拍会沿用上一帧的车身轨迹。
    if (Page == ENLPage::Home) {
        FVector p = FNLScene::World(nl::V{-1500.4, 382.4}, 85.0);
        PlaceCamera(p, FNLScene::World(nl::V{-1538, 212}, 42), 63);
        return;
    }
    if (Page == ENLPage::Profile) {
        nl::V p = {-1532.7, 249.15};
        double a = -0.156;
        FVector eye = FNLScene::World(p - nl::front(a) * 3.32 - nl::right(a) * 0.82, 1.19);
        FVector aim = FNLScene::World(p - nl::right(a) * 0.82, 0.974);
        PlaceCamera(eye, aim, 58);
        return;
    }
    if (InFinale())
        return FinaleCamera();
    if (Record.inside() && bGameStarted) {
        Meeting.Camera(*this, Dt);
        return;
    }
    if (Court.active() && CourtCamera(Dt))
        return;
    if (Sports.active() && SportView.Camera(*this, Dt))
        return;
    if (Action.drill.active() && !bFirst && Page != ENLPage::Photo)
        return SparringCamera(Dt);
    if (Portrait())
        return PortraitCamera();
    if (School.active() && bGameStarted)
        return SchoolCamera(Dt);
    if (Line.state.aboard)
        return BusCamera();
    if (bRide)
        return RailCamera();
    if (Bikes.toss.active())
        return BikeTossCamera();

    const auto& focus = Sim->focus();
    if (Page == ENLPage::Inspection && GuardHere() >= 0) {
        const auto& guard = City.guards[GuardHere()];
        const auto toward = City.inspectionAxis(guard, focus.p);
        const auto ground = City.ground(guard.stand).h;
        const auto normal = nl::turn(toward.yaw() + nl::halfTurn);
        const auto r = nl::right(normal);
        const auto eye = guard.stand + toward * 2.57 + r * 0.512;
        const auto aim = guard.stand + r * 0.512;
        PlaceCamera(FNLScene::World(eye, ground + 1.53), FNLScene::World(aim, ground + 1.24), 55.5);
        return;
    }
    if (Page == ENLPage::Photo && bPausedStory) {
        int32 sx = 1600, sy = 900;
        if (PC())
            PC()->GetViewportSize(sx, sy);
        const double aspect = nl::clamp(double(sx) / std::max(1, sy), 1.25, 2.4);
        const double height =
            nl::clamp(0.075 + 8.32 * std::tan(PhotoFov * nl::tau / 720.0) / aspect, 1.36, 3.07);
        PlaceCamera(FNLScene::World(nl::V{-1526.08, 266.16}, 1.64),
                    FNLScene::World(nl::V{-1528.02, 253.26}, height), PhotoFov);
        return;
    }

    const bool driving = Sim->driving >= 0;
    const auto* vehicle = driving ? &Sim->cars[Sim->driving] : nullptr;
    if (!Flight.flying && driving && ViewIdle > 1.25 && std::abs(vehicle->speed) > 1.7 &&
        Page != ENLPage::Photo) {
        ViewYaw = nl::turn(ViewYaw + nl::turn(vehicle->pose.ang - ViewYaw) *
                                         (1.0 - std::exp(-Dt * (bFirst ? 11.0 : 4.7))));
        ViewPitch = nl::mix(ViewPitch, bFirst ? -0.058 : -0.173, 1 - std::exp(-1.9 * Dt));
    }
    const bool vaultCamera = Sim->traversal.visual() && !driving && !Sim->inWater && !Flight.flying &&
                             !Action.posing() && !Action.drill.active() && !Sim->posture.active() &&
                             !Record.pending() && Page != ENLPage::Photo;
    const auto vaultLens = vaultCamera
                               ? nl::vaultpose::lens(Sim->traversal, focus, Sim->cadence, Person.Gender == 1)
                               : nl::vaultpose::Lens{};

    const FNLCameraSubject subject{focus, vehicle, vaultCamera ? &vaultLens : nullptr};
    if (bFirst || Page == ENLPage::Photo)
        FirstPersonCamera(subject);
    else
        FollowCamera(subject, Dt, previousChase);
}

void ANingliuMode::FinaleCamera() {
    const double t = nl::clamp(PhaseSeconds / 15.0, 0.0, 1.0);
    const auto center = nl::V{-1528.05, 253.36};
    const double orbit = nl::mix(-0.32, 0.27, nl::ease(t * 1.5));
    const double drift = nl::ease((t - 0.52) / 0.48);
    const double distance = nl::mix(8.2, 5.3, nl::ease(t * 2.0)) + drift * 13.0;
    const auto eye = center + nl::V{std::sin(orbit), std::cos(orbit)} * distance;
    PlaceCamera(FNLScene::World(eye, 1.43 + drift * 2.95), FNLScene::World(center, 1.16 + drift * 5.8),
                51.0 + drift * 5.0);
}

void ANingliuMode::SparringCamera(double Dt) {
    const nl::V source = Sim->player.p, other = Action.drill.npc.p;
    const auto mid = source + (other - source) * 0.478;
    const double span = (source - other).len();
    const double radius = (3.36 + nl::clamp(span - 0.88, 0.0, 7.0) * 0.825) * nl::clamp(Zoom, 0.88, 1.33);
    const double yaw = ViewYaw - 0.924;
    const double pitch = nl::clamp(ViewPitch - 0.079, -0.82, 0.047);
    const auto base = Sim->player.h;
    const auto pivot = nl::Pose{mid, base + 1.036, yaw};
    const auto at = mid - nl::front(yaw) * (radius * std::cos(pitch));
    const double up = base + 1.036 - std::sin(pitch) * radius;
    const double f = City.cameraFraction(pivot, {at, up, yaw}, 0.25);
    auto eye = FNLScene::World(mid + (at - mid) * f, nl::mix(pivot.h, up, f));
    if (bViewSet && f > 0.997 && FVector::DistSquared(eye, SmoothEye) < 425.0 * 425.0)
        eye = FMath::Lerp(SmoothEye, eye, 1.0 - std::exp(-Dt * 14.2));
    const double pulse = std::sin(Action.glance * 19.14) * Action.glance;
    PlaceCamera(eye, FNLScene::World(mid, pivot.h + 0.092 * pulse), 65.0 - 6.2 * pulse, pulse * 3.2);
}

void ANingliuMode::BusCamera() {
    const bool snap = Page == ENLPage::Photo;
    const auto busAt = Line.pose();
    const auto passenger = BusLook.PassengerEye(Line);
    if (bFirst) {
        const double sway = 0.004 * std::sin(WorldTime * 8.53) * std::min(Line.speed() * 0.15, 1.0);
        const auto eye = FNLScene::World(passenger.p, passenger.h + sway);
        PlaceCamera(eye, eye + Facing(ViewYaw, ViewPitch) * 1200.0, snap ? PhotoFov : 89.0,
                    Line.vehicle().roll * 18.0);
    } else {
        const auto aim = FNLScene::World(busAt.p, busAt.h + 1.34);
        const auto pitch = nl::clamp(ViewPitch - 0.193, -1.21, 0.047);
        const double d = 8.7;
        const auto at = busAt.p - nl::front(ViewYaw) * (d * std::cos(pitch));
        const double up = busAt.h + 1.34 - d * std::sin(pitch);
        const double f = City.cameraFraction({busAt.p, busAt.h + 1.34, busAt.ang}, {at, up, ViewYaw}, 0.21);
        if (f < 0.435) {
            const auto eye = FNLScene::World(passenger.p, passenger.h);
            PlaceCamera(eye, eye + Facing(ViewYaw, ViewPitch) * 1200.0, snap ? PhotoFov : 89.0);
        } else
            PlaceCamera(FMath::Lerp(aim, FNLScene::World(at, up), f), aim, snap ? PhotoFov : 67.0);
    }
}

void ANingliuMode::RailCamera() {
    auto rail = Train->car();
    const auto f = nl::front(rail.ang), r = f.cw();
    double t = WorldTime - RailStartWorld;
    double shake = std::sin(WorldTime * 10.33) * 0.005 * std::min(1.0, Train->speed / 8.0);
    if (CameraStyle == 1) {
        const double d = 35.1 * std::cos(RailPitch), a = 0.422 + RailPan;
        FVector eye = FNLScene::World(rail.p + r * (d * std::cos(a)) + f * (d * std::sin(a)),
                                      rail.h + 8.0 + 35.1 * std::sin(RailPitch));
        PlaceCamera(eye, FNLScene::World(rail.p, rail.h + 1.6), Page == ENLPage::Photo ? PhotoFov : 67);
        return;
    }
    if (CameraStyle == 2) {
        FVector eye = FNLScene::World(rail.p + f * 49.59, rail.h + 1.72);
        PlaceCamera(eye, eye + Facing(rail.ang + RailPan, RailPitch - 0.155) * 1500,
                    Page == ENLPage::Photo ? PhotoFov : 85.0);
        return;
    }
    double u = -0.772 + 0.56 * nl::ease((t - 13) / 7.0);
    nl::V eyePosition = rail.p + r * u + f * (Train->direction < 0 ? -2.429 : 2.429);
    if (RailFlyby()) {
        auto a = rail.p - r * (34.0 - 3 * t) + f * (40.0 + 3 * t);
        PlaceCamera(FNLScene::World(a, rail.h + 7.4 - 0.76 * t),
                    FNLScene::World(rail.p + f * 19.8, rail.h + 1.2), 65);
        return;
    }
    const double face = rail.ang + nl::tau * 0.25 + CabinPan();
    double eyeHeight = 1.31 + 0.245 * nl::ease((t - 14.0) / 6.0);
    FVector eye = FNLScene::World(eyePosition, rail.h + eyeHeight + shake);
    PlaceCamera(eye, eye + Facing(face, RailPitch) * 1200, Page == ENLPage::Photo ? PhotoFov : 88.0,
                shake * 27);
}

void ANingliuMode::BikeTossCamera() {
    const auto& t = Bikes.toss;
    const auto d = t.across, r = d.cw();
    const double u = nl::ease(t.time()), loft = std::sin(nl::halfTurn * t.time());
    const auto middle = t.feet.p + (t.end.p - t.feet.p) * 0.42;
    const auto look = middle + d * (0.72 * u);
    const double height = 1.73 + loft * 1.08 + 0.34 * u;
    nl::Pose anchor{t.feet.p, 2.32, 0};
    nl::Pose best{t.feet.p - d * 4.0, 3.48, 0};
    double span = -1.0;
    for (double dir : {1.0, -1.0}) {
        const nl::Pose candidate{t.feet.p - d * (3.4 - u * 0.4) + r * (5.05 * dir), 3.51 + loft * 0.75, 0};
        const double f = City.cameraFraction(anchor, candidate, 0.1);
        if (f > span) {
            best = candidate;
            span = f;
        }
        if (f > 0.97)
            break;
    }
    const auto eye = anchor.p + (best.p - anchor.p) * span;
    PlaceCamera(FNLScene::World(eye, nl::mix(anchor.h, best.h, span)), FNLScene::World(look, height), 72.0);
}

void ANingliuMode::PortraitCamera() {
    auto origin = Sim->player;
    const bool company = PortraitFriends.choice != 0;
    if (company)
        origin.p += PortraitFriends.offset;
    const auto& stance = Sim->posture;
    const double eye = stance.eye(Person.Gender ? 1.535 : 1.65, Person.Gender == 1);
    const auto direction = nl::front(PortraitYaw);
    const double length = company ? (PortraitFriends.choice == 4 ? 5.08 : 4.17)
                          : School.active()
                              ? 3.43
                              : (BagVisibleAllowed() && Bag.item() == 4 && Bag.mode() == 1 ? 4.29 : 3.86);
    const double center = company                                                     ? 1.05
                          : BagVisibleAllowed() && Bag.item() == 4 && Bag.mode() == 1 ? 1.12
                                                                                      : eye * 0.60;
    const double zoomAim = company ? 1.47 : std::min(1.6, eye * 0.951);
    const double pushIn = nl::ease((58.0 - PhotoFov) / 32.0);
    double height = origin.h + nl::mix(center, zoomAim, pushIn);
    const auto base = origin.p - direction * (length * std::cos(PortraitPitch));
    double y = std::max(origin.h + 0.24, height - length * std::sin(PortraitPitch));
    double f = 1.0;
    if (School.active()) {
        f = School.sight(School.pos, School.building().local(base), height, y);
    } else {
        const nl::Pose pivot = {origin.p, height, 0.0}, desired = {base, y, 0.0};
        f = ClearArm(pivot, desired, 0.14);
    }
    const double close = nl::ease((2.94 - f * length) / 1.96);
    const double lift = (eye * 0.874 - (height - origin.h)) * close * (1.0 - pushIn);
    height += lift;
    y += lift;
    PlaceCamera(FNLScene::World(origin.p + (base - origin.p) * f, nl::mix(height, y, f)),
                FNLScene::World(origin.p, height), PhotoFov);
}

void ANingliuMode::FirstPersonCamera(const FNLCameraSubject& subject) {
    const auto& focus = subject.focus;
    const auto* vehicle = subject.vehicle;
    const bool driving = vehicle != nullptr;
    const double eyeOffset = driving ? (subject.bus()    ? 1.92
                                        : subject.bike() ? 1.55
                                                         : 1.171)
                                     : Sim->posture.eye(Person.Gender == 1 ? 1.535 : 1.65, Person.Gender == 1);
    const nl::V forward = nl::front(focus.ang);
    double bounce = driving ? 0.015 * std::sin(WorldTime * 9.0) * std::abs(vehicle->speed) / 35.0
                            : 0.023 * std::sin(2.0 * Sim->cadence) * nl::clamp(Sim->motion / 4.0, 0, 1);
    nl::V p = focus.p;
    if (!driving && Sim->posture.mode() == 2)
        p += forward * ((Person.Gender ? 0.557 : 0.594) * nl::ease(Sim->posture.alpha()));
    if (Bikes.pushing(*Sim))
        p -= forward * 0.078 + forward.cw() * 0.526;
    else if (subject.bike())
        p += forward * 0.027 + forward.cw() * (0.83 * std::sin(vehicle->roll));
    else if (driving)
        p += forward * (subject.bus() ? 1.64 : 0.345) + forward.cw() * (subject.bus() ? -0.41 : -0.333);
    FVector eye = FNLScene::World(
        p, focus.h + eyeOffset + bounce +
               (subject.bike() && !Bikes.pushing(*Sim) ? 0.85 * (std::cos(vehicle->roll) - 1.0) : 0.0));
    if (subject.vault)
        eye = FNLScene::World(subject.vault->p, subject.vault->h);
    if (Sim->inWater && !driving)
        eye.Z = -16.0 + 1.9 * std::cos(Sim->cadence) + 1.2 * std::sin(WorldTime * 2.42);
    PlaceCamera(eye,
                eye + Facing(ViewYaw, subject.vault ? std::max(-1.32, ViewPitch + subject.vault->pitch)
                                                    : ViewPitch + (driving ? vehicle->pitch * 0.78 : 0)) *
                          1250,
                Page == ENLPage::Photo ? PhotoFov
                : driving              ? 88
                                       : 84,
                driving ? vehicle->roll * 12.0 : 0.0);
}

void ANingliuMode::FollowCamera(const FNLCameraSubject& subject, double Dt, int previousChase) {
    const auto& focus = subject.focus;
    const auto* vehicle = subject.vehicle;
    const bool driving = vehicle != nullptr;
    double distance = (driving ? (subject.bus() ? 8.55 : subject.bike() ? 4.56 : 6.97) : 3.68) * Zoom;
    double cameraLevel = driving ? (subject.bus()    ? 1.9
                                    : subject.bike() ? 1.26
                                                     : 1.47)
                                 : Sim->posture.eye(1.29, Person.Gender == 1);
    if (subject.vault)
        cameraLevel = subject.vault->aim;
    if (Sim->inWater)
        cameraLevel = -0.205 - focus.h;
    if (Sim->posture.mode() == 1)
        cameraLevel -= 0.34 * nl::ease(Sim->posture.alpha());
    if (Sim->posture.mode() == 4)
        cameraLevel -= 0.233 * nl::ease(Sim->posture.alpha());
    if (Sim->posture.mode() == 2)
        distance *= 1.0 + Sim->posture.alpha() * 0.212;
    double lateral = driving ? 0 : Sim->inWater ? 0.13 : 0.36;
    const bool contact = !driving && !Flight.flying && Page == ENLPage::Play && Action.posing();
    const double bump = contact ? std::sin(Action.glance * 19.14) * Action.glance : 0.0;
    if (contact) {
        lateral += 0.233 * Action.stance;
        cameraLevel -= 0.068 * Action.stance + 0.17 * Action.slip();
        distance += 0.26 * Action.stance - 0.47 * bump;
    }
    if (Record.pending() && Response.current() && !Record.inside()) {
        const auto& officer = Response.current()->officer;
        lateral = nl::clamp((officer.p - focus.p).dot(nl::right(ViewYaw)) * 0.43, -0.71, 0.71);
        distance = 3.62;
        cameraLevel = 1.175;
    }
    nl::V aim = focus.p + nl::right(ViewYaw) * lateral;
    const int watcher = Sim->slipping ? Sim->escort : Bikes.timingPost(*Sim);
    if (watcher >= 0) {
        const auto& gate = City.guards[watcher];
        const double blend = nl::ease((ViewIdle - 0.35) / 0.66) * nl::ease((7.0 - gate.depth(focus.p)) / 2.65) *
                             nl::ease((gate.depth(focus.p) + 1.25) / 2.25);
        const auto shoulder = nl::right(ViewYaw);
        const auto offset = nl::clamp((gate.stand - focus.p).dot(shoulder) * 0.422, -3.8, 3.8);
        aim += shoulder * (offset * blend);
        cameraLevel -= 0.14 * blend;
        const double frame = 3.73 + std::abs(offset) * 0.68;
        distance = nl::mix(distance, std::max(frame, distance), blend);
    }
    const double aimY = focus.h + cameraLevel;
    const auto offset = nl::front(ViewYaw) * (-std::cos(ViewPitch) * distance);
    double eyeY = aimY - std::sin(ViewPitch) * distance;
    double surface = City.ground(aim + offset, focus.h, 0.7).h;
    eyeY = std::max(eyeY, std::min(focus.h + 0.42, surface + 0.39));
    if (Sim->inWater)
        eyeY = std::max(0.29, eyeY + 0.66);
    const int passage = Flight.flying ? -1 : City.ground(focus.p, focus.h).tunnel;
    nl::Pose pivot{focus.p, aimY, 0};
    if (!driving && !Flight.flying && passage < 0 && !Sim->inWater && !School.active() &&
        !Sim->posture.active() && !contact && !Record.pending()) {
        const double rise =
            nl::vaultpose::armLift(Sim->traversal, focus, aim + offset - focus.p, aimY, ViewPitch);
        if (rise > 0.001) {
            // The boom can move up only through empty space. The normal
            // world, shelter and vehicle checks still constrain its length.
            const nl::Pose raised{focus.p, aimY + rise, 0};
            const double clear = City.cameraFraction(pivot, raised, 0.0);
            pivot.h += rise * clear;
            eyeY += rise * 1.52 * clear;
        }
    }
    const nl::Pose desired = City.tunnelEye(pivot, {aim + offset, eyeY, 0}, passage);

    const double f = Flight.flying ? 1.0 : ClearArm(pivot, desired, 0.1);
    nl::V p = focus.p + (desired.p - focus.p) * f;
    double h = nl::mix(pivot.h, desired.h, f);
    // Match the horizontal offset of a shortened boom. Otherwise a close
    // wall swings the target abruptly to the character's side.
    if (!driving && f < 1.0)
        aim = focus.p + (aim - focus.p) * f;
    FVector Eye = FNLScene::World(p, h);
    const bool following = driving && !Flight.flying && passage < 0;
    const bool continuous =
        nl::trackableDriveMove(ChaseFocus, focus.p, Dt, following && bViewSet && previousChase == Sim->driving);
    if (bViewSet && passage < 0 && f > 0.998 &&
        (continuous || (!driving && FVector::DistSquared(Eye, SmoothEye) < 350.0 * 350.0))) {
        const double weight = 1.0 - std::exp(-Dt * (driving ? 15.8 : 25.5));
        const nl::V prev{SmoothEye.Y * 0.01, -SmoothEye.X * 0.01};
        const auto xy =
            continuous ? nl::chaseArc(focus.p, nl::trackedEye(prev, ChaseFocus, focus.p, Dt, true), p, weight)
                       : prev + (p - prev) * weight;
        const nl::Pose probe{xy, nl::mix(SmoothEye.Z * 0.01, h, weight), 0.0};

        if (Flight.flying || ClearArm(pivot, probe, 0.1) > 0.999)
            Eye = FNLScene::World(probe);
    }
    if (following) {
        ChaseVehicle = Sim->driving;
        ChaseFocus = focus.p;
    }
    double speed = driving ? std::abs(vehicle->speed) : Sim->motion;
    PlaceCamera(Eye, FNLScene::World(aim, aimY),
                driving ? 74.0 + std::min(12.0, speed * 0.35) : 69.5 + std::min(4.0, speed * 0.55),
                driving ? vehicle->roll * 4 : 0.0);
}
