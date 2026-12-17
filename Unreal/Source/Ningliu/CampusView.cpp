#include "NingliuMode.h"
#include "VaultPose.h"
#include "VehicleLens.h"
#include "DriveCamera.h"
#include "RideCabin.h"
#include "GameFramework/PlayerController.h"
#include "Components/SceneComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Misc/CommandLine.h"
#include "Math/UnrealMathUtility.h"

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

void DriverHands(FNLRig& R, const nl::Vehicle& Car, double Time, double Shock, double Sway) {
    const bool Bus = Car.type == nl::Type::Shuttle;
    const auto& P = Car.pose;
    const nl::V Eye = P.p + nl::front(P.ang) * (Bus ? 1.64 : 0.345) + nl::right(P.ang) * (Bus ? -0.41 : -0.333);
    const FRotator Rot(FMath::RadiansToDegrees(Car.pitch), FMath::RadiansToDegrees(P.ang),
                       FMath::RadiansToDegrees(Car.roll));
    const auto Anchor = nl::ride::shoulders(Bus, Shock, Sway);
    const FVector Base(Anchor.forward, Anchor.side, Anchor.up - R.Pivots.FindRef(TEXT("upperArmL")).Z);
    R.Root->SetWorldLocationAndRotation(
        FNLScene::World(Eye, P.h + (Bus ? 1.92 : 1.171)) + Rot.RotateVector(Base), Rot);
    R.Walk(0.0, 0.0, Time, false, true);
    R.Bone(TEXT("torso"), 0.0);
    for (int Side : {-1, 1}) {
        const auto Grip = nl::ride::grip(Bus, Car.steer, Side);
        R.Reach(Side, FVector(Grip.forward, Grip.side, Grip.up) - Base, FVector(-0.32, 0.68 * Side, -1.0));
    }
}

void SeatedDriver(FNLRig& R, const nl::Vehicle& Car, double Pitch, double Roll, double Time, double Shock,
                  double Sway) {
    const auto Seat =
        nl::ride::seat(Car.type == nl::Type::Shuttle, R.Asset == TEXT("female"), Car.steer, Shock, Sway);
    const FVector Base(Seat.hip.forward, Seat.hip.side, Seat.hip.up - R.Pivots.FindRef(TEXT("torso")).Z);
    const FRotator Rot(FMath::RadiansToDegrees(Pitch), FMath::RadiansToDegrees(Car.pose.ang),
                       FMath::RadiansToDegrees(Roll));
    R.Root->SetWorldLocationAndRotation(FNLScene::World(Car.pose) + Rot.RotateVector(Base), Rot);
    R.Walk(0.0, 0.0, Time, false, true);
    R.Bone(TEXT("torso"), Seat.lean, Seat.roll, Seat.yaw);
    R.Bone(TEXT("head"), -Seat.lean * 0.48 - 0.055 * Shock, -Seat.roll * 0.42, Car.steer * 0.17);
    for (int Side : {-1, 1}) {
        R.Bone(Side < 0 ? TEXT("thighL") : TEXT("thighR"), Seat.thigh, -0.04 * Side);
        R.Bone(Side < 0 ? TEXT("shinL") : TEXT("shinR"), Seat.shin);
        R.Bone(Side < 0 ? TEXT("footL") : TEXT("footR"), Seat.ankle);
        const auto Grip = Seat.hold(Side, Car.steer);
        R.Reach(Side, FVector(Grip.forward, Grip.side, Grip.up) - Base, FVector(-0.32, 0.68 * Side, -1.0));
    }
}

void AdjustRider(FNLRig& R, const nl::Pose& P, double Pitch, double Roll, double Steering, double Time,
                 double shock = 0.0, double sway = 0.0) {
    const bool f = R.Asset == TEXT("female");
    const FVector hip(-26.7, 0.0, 87.5 - (f ? 85.8292 : 91.6));
    const FRotator orientation(FMath::RadiansToDegrees(Pitch), FMath::RadiansToDegrees(P.ang),
                               FMath::RadiansToDegrees(Roll));
    R.Root->SetWorldLocationAndRotation(FNLScene::World(P) + orientation.RotateVector(hip), orientation);
    R.Walk(0, 0, Time, false, true, false);
    // Shoulders follow the turn while the head partially stabilizes.
    R.Bone(TEXT("torso"), -(f ? 0.194 : 0.135) - 0.108 * std::abs(Steering) - 0.322 * shock,
           Roll * 0.122 + sway * 0.266, Steering * 0.63);
    R.Bone(TEXT("head"), (f ? 0.158 : 0.113) - 0.144 * shock, -0.39 * Roll + 0.092 * sway, Steering * 0.143);
    const FVector pivot(44.0, 0.0, 67.3);
    const FQuat turn(FVector(-13.9, 0.0, 42.8).GetSafeNormal(), Steering);
    for (int side : {-1, 1}) {
        const FVector grip(28.85, 27.9 * side, 109.75);
        const FVector target = pivot + turn.RotateVector(grip - pivot) - hip;
        R.Reach(side, target, FVector(-0.18, 0.54 * side, -1.0));
    }
}

// Translate the root under the pelvis as the body rolls. The simulation
// supplies both its floor and its altitude. An airborne pose must not add
// a second jump, and each pooled rig returns to Walk on the next frame.
nl::Pose ReactionRoot(const nl::LifeActor& actor, double roll, bool rider) {
    auto p = actor.pose;
    const double s = std::sin(roll);
    p.p -= nl::right(p.ang) * ((rider ? 0.68 : 0.81) * s);
    p.h += (rider ? 0.36 : 0.248) * s * s;
    return p;
}

// Clearance for shoulders, feet and helmet beyond the upright capsule.
// Check both sides so a narrow shoulder still permits the vertical arc.
double LeanRoom(const nl::Run& run, const nl::LifeActor& actor) {
    if (!actor.reaction.active)
        return 1.0;
    const auto side = nl::right(actor.pose.ang);
    const double base = actor.pose.h - actor.lift;
    for (int j = 1; j <= 6; ++j)
        for (double sign : {-1.0, 1.0}) {
            const auto p = actor.pose.p + side * (sign * 0.157 * j);
            if (run.city->blocked(p, base, 0.176, 1.8 + actor.lift))
                return (j - 1) / 6.0;
            if (run.driving >= 0) {
                const auto& v = run.cars[run.driving];
                const auto rel = p - v.pose.p;
                if (actor.pose.h < v.pose.h + v.height() && actor.pose.h + 1.78 > v.pose.h &&
                    std::abs(rel.dot(nl::front(v.pose.ang))) < v.halfLength() + 0.17 &&
                    std::abs(rel.dot(nl::right(v.pose.ang))) < v.halfWidth() + 0.17)
                    return (j - 1) / 6.0;
            }
        }
    return 1.0;
}

void Stagger(FNLRig& body, const nl::LifeActor& a, double room) {
    const double side = a.hitSide, t = a.tumble * room, st = a.stumble;
    const double flight = nl::ease(a.lift / 0.66) * (0.2 + 0.8 * room);
    const double brace = st * (1.0 - flight);
    const double roll = side * (1.496 * t + 0.225 * (st - t));
    const double fold = t * (1.0 - t) * 4.0;
    const double flex = 0.24 * st + 0.35 * fold + 0.37 * flight;
    body.Pose(ReactionRoot(a, roll, false), 0.0, roll);
    body.Offset(TEXT("torso"), FVector(0.0, 0.0, -10.0 * (1.0 - t) * st));
    body.Bone(TEXT("torso"), -0.33 * brace - 0.39 * fold + 0.12 * flight, -0.06 * side * st, 0.21 * side * st);
    body.Bone(TEXT("head"), 0.15 * brace - 0.24 * flight, -0.125 * side * st, -0.12 * side * st);
    for (int i : {-1, 1}) {
        const bool left = i < 0;
        const double reach = i * side;
        const double leg = flex * (0.83 + reach * 0.46);
        body.Bone(left ? TEXT("thighL") : TEXT("thighR"), leg, -i * flight * 0.18);
        body.Bone(left ? TEXT("shinL") : TEXT("shinR"), -leg * 1.55);
        body.Bone(left ? TEXT("footL") : TEXT("footR"), leg * 0.48);
        body.Bone(left ? TEXT("upperArmL") : TEXT("upperArmR"),
                  0.65 * brace + 0.45 * fold + flight * (0.3 + reach * 0.65),
                  -i * (0.064 + 0.97 * flight + 0.26 * (st - t)));
        body.Bone(left ? TEXT("foreArmL") : TEXT("foreArmR"), 0.115 + 0.76 * brace + 0.18 * flight);
    }
}
}

void ANingliuMode::UpdateVisuals(double Dt) {
    if (!bReady)
        return;
    bool menu = Page == ENLPage::Profile;
    const bool meeting = Record.inside() && bGameStarted && !menu && Page != ENLPage::Home;
    Action.people.clear();
    const bool indoor = School.active() && !menu && Page != ENLPage::Home && bGameStarted && !meeting;
    Lessons.Draw(*this, indoor);
    BusLook.Update(Line, WorldTime, Scene.Solar, Line.state.aboard && bFirst);
    bool ride = bRide && !menu;
    bool seated = Sim->driving >= 0;
    bool storyShot = (Page == ENLPage::Photo && bPausedStory) || InFinale();
    const bool portrait = Portrait();
    const auto eyeTarget = Scene.Camera ? Scene.Camera->GetActorLocation() : FVector::ZeroVector;
    bool seeSelf = menu || portrait ||
                   (!ride && (!bFirst || storyShot) && (Page != ENLPage::Photo || storyShot) &&
                    (!seated || Sim->cars[Sim->driving].type == nl::Type::Scooter));
    const bool hands = !seated && Action.posing() && (bFirst || (indoor && bTightCamera)) && !menu && !ride &&
                       !storyShot && Page != ENLPage::Photo;
    const bool groupGesture = storyShot && !InFinale() && Sim->posture.active() &&
                              (Sim->posture.mode() == 3 || Sim->posture.mode() == 6);
    const bool actingPose = Sim->posture.active() && !menu && !ride && !seated && !meeting &&
                            (!storyShot || groupGesture) && !Line.state.aboard && !Sim->inWater &&
                            !Flight.flying && !Bikes.toss.active() && !Action.posing() && !Court.active() &&
                            !Sports.active() && (!indoor || School.seat < 0);
    const bool vaulting = Sim->traversal.visual() && !InFinale() && !menu && !ride && !seated && !meeting &&
                          !storyShot && !Line.state.aboard && !Sim->inWater && !Flight.flying &&
                          !Bikes.toss.active() && !Action.posing() && !Action.drill.active() &&
                          !Sim->posture.active() && !Court.active() && !Sports.active() && !Record.pending() &&
                          (!indoor || School.seat < 0) && Page != ENLPage::Photo;
    const bool canCarry = BagVisibleAllowed() && !actingPose && !InFinale() && !vaulting;
    const int carryItem = Bag.visible(canCarry);
    const bool showCarryArms =
        !portrait && carryItem > 0 && Bag.mode() == 1 && (bFirst || (indoor && bTightCamera));
    const bool crawlHands = actingPose && Sim->posture.mode() == 2 && Sim->posture.alpha() > 0.82 &&
                            (bFirst || (indoor && bTightCamera)) && Page != ENLPage::Photo;
    const bool arms = hands || showCarryArms || crawlHands ||
                      (vaulting && (bFirst || (indoor && bTightCamera))) ||
                      (seated && bFirst && !menu && !ride && !storyShot && Page != ENLPage::Photo &&
                       (Sim->cars[Sim->driving].type != nl::Type::Scooter || !Bikes.pushing(*Sim)));
    const bool outsideDriver = seated && !bFirst && !menu && !ride && !meeting && !indoor &&
                               !Line.state.aboard && Page != ENLPage::Photo && Page != ENLPage::Home &&
                               Cars.IsValidIndex(Sim->driving) && Cars[Sim->driving].HasCabin();
    seeSelf |= arms || outsideDriver;
    nl::Pose focus = ride ? Train->car() : Sim->focus();
    const int inspection = Page == ENLPage::Inspection ? GuardHere() : -1;
    const bool nearGuard = inspection >= 0 && (focus.p - City.guards[inspection].stand).size2() < 14.44;
    if (meeting || nearGuard || (indoor && bTightCamera && !arms && !portrait))
        seeSelf = false;
    Scene.AnimateAccess(*Sim, focus, Page == ENLPage::Inspection ? WorldTime + PhaseSeconds : WorldTime,
                        !menu && !ride, inspection, Bikes.timingPost(*Sim));
    if (!indoor && !meeting && !menu && !ride && Page != ENLPage::Inspection)
        for (int i = 0; i < Scene.OfficerIds.Num(); ++i) {
            const int index = Scene.OfficerIds[i];
            const auto stand = City.guards[index].stand;
            if (const auto* actor = Displaced(3 + index)) {
                auto& model = Scene.Officers[i];
                model.Pose(actor->pose);
                model.Walk(actor->gait, actor->speed, WorldTime);
                if (actor->reaction.active)
                    Stagger(model, *actor, LeanRoom(*Sim, *actor));
                continue;
            }
            SampleContact(Scene.Officers[i], nl::Role::Guard, index,
                          {stand, City.ground(stand).h + 0.026, (focus.p - stand).yaw()});
        }
    for (int j = 0; j < 2; j++) {
        FNLRig& P = People[j];
        bool vis = seeSelf && Person.Gender == j;
        bool changed = P.Root->IsVisible() != vis;
        P.Show(vis);
        if (!vis || !actingPose)
            P.Posture(0, 0.0, 0.0, 0.0, 0.0, WorldTime);
        if (!vis)
            continue;
        if (changed || P.bArmsOnly != arms) {
            // Hide head and torso for the first-person camera, but retain
            // the same two linked arms that grip the bar in third person.
            P.bArmsOnly = arms;
            for (const auto& Pair : P.Bones)
                if (Pair.Value->GetAttachParent() == P.Root)
                    Pair.Value->SetVisibility(!arms, true);
            for (const TCHAR* Part : {TEXT("upperArmL"), TEXT("upperArmR")})
                if (auto* Joint = P.Bones.FindRef(Part))
                    Joint->SetVisibility(true, true);
            Scene.Outfit(P, Person.Jacket, Person.Pants, Person.Hair, Person.Bag, Person.Glasses && !arms);
        }
        if (arms)
            P.TogglePart(TEXT("glasses"), false);
        const bool swim = Sim->inWater && !menu && !storyShot && !seated;
        P.TogglePart(TEXT("bag"), Person.Bag < 5 && !actingPose && !vaulting && !swim && !arms &&
                                      !outsideDriver && !Court.active() && !Sports.active() &&
                                      !Action.drill.active());
        if (menu) {
            focus = {{-1532.7, 249.15}, 0.072, nl::halfTurn - 0.152 + 0.14 * std::sin(Seconds * 0.68)};
            P.Pose(focus);
            P.Performance.Steps(P, focus, nullptr, 0.0, 0.0, Seconds, 1);
        } else if (storyShot) {
            const nl::Pose groupAt{{-1529.45, 253.65}, 0.075, 3.01};
            P.Pose(groupAt);
            if (!groupGesture)
                P.Performance.Steps(P, groupAt, nullptr, 0.0, 0.0, Seconds, 1);
            else
                P.Walk(0, 0, Seconds);
            if (groupGesture)
                P.Posture(Sim->posture.mode(), Sim->posture.alpha(), 0.0, 0.0, Sim->posture.elapsed(),
                          WorldTime);
        } else if (Line.state.aboard) {
            auto seat = Line.seat();
            seat.h -= 0.063;
            FNLSchoolScene::Sit(P, seat, WorldTime, false);
            P.TogglePart(TEXT("bag"), false);
        } else if (indoor && School.seat >= 0) {
            FNLSchoolScene::Sit(P, focus, WorldTime, School.state(School.here()).slide < 0);
        } else if (Bikes.toss.active()) {
            const auto& t = Bikes.toss;
            const double dip = t.dip(), rise = t.launch(),
                         reach = rise * (1.0 - nl::ease((t.time() - 0.17) / 0.42));
            const double bend = 0.68 * dip;
            const double drop = 0.84 * (1.0 - std::cos(bend));
            const double watch = std::sin(t.time() * nl::halfTurn);
            const double brace = nl::ease(t.held / 0.42);
            const auto old =
                seated ? focus.p - nl::right(focus.ang) * 0.526 - nl::front(focus.ang) * 0.078 : Sim->player.p;
            const auto point = old + (t.feet.p - old) * brace;
            P.Pose({point, t.feet.h, t.feet.ang}, 0.0, 0.0, -drop);
            P.Walk(0.0, 0.0, WorldTime);
            P.Bone(TEXT("torso"), -0.18 - 0.347 * dip + 0.095 * reach, 0.0, 0.0);
            P.Bone(TEXT("head"), 0.12 + 0.15 * dip + 0.41 * watch, 0.0, 0.0);
            for (const int side : {-1, 1}) {
                P.Bone(side < 0 ? TEXT("thighL") : TEXT("thighR"), bend, -0.048 * side);
                P.Bone(side < 0 ? TEXT("shinL") : TEXT("shinR"), -2.0 * bend);
                P.Bone(side < 0 ? TEXT("footL") : TEXT("footR"), bend);
                const double release = nl::ease((t.time() - 0.09) / 0.43);
                const auto target =
                    FVector(nl::mix(39.0 + 16.0 * reach, 18.0, release), side * (side < 0 ? 32.0 : 23.0),
                            nl::mix(68.0 + 27.0 * t.power() + drop * 100.0 + 78.0 * reach, 87.0, release));
                P.Reach(side, target, FVector(-0.26, 0.63 * side, -0.93));
            }
        } else if (seated) {
            const auto& v = Sim->cars[Sim->driving];
            if (v.type != nl::Type::Scooter) {
                const double shock = Bump.vehicle == Sim->driving ? Bump.compress() : 0.0;
                if (outsideDriver) {
                    double pitch = v.pitch, roll = v.roll;
                    if (Bump.vehicle == Sim->driving)
                        Bump.rock(v, pitch, roll);
                    SeatedDriver(P, v, pitch, roll, Seconds, shock * Bump.front, shock * Bump.side);
                } else
                    DriverHands(P, v, Seconds, shock * Bump.front, shock * Bump.side);
            } else if (Bikes.pushing(*Sim)) {
                auto walk = focus;
                walk.p -= nl::right(focus.ang) * 0.526 + nl::front(focus.ang) * 0.078;
                P.Pose(walk, 0, 0, 0.008);
                P.Walk(v.spin * 0.245 * nl::tau / 1.55, std::abs(v.speed), Seconds);
                P.Bone(TEXT("torso"), -0.094, 0.047, 0.045);
                const FVector pivot(44.0, 0.0, 67.3);
                const auto grip = FQuat(FVector(-13.9, 0.0, 42.8).GetSafeNormal(), v.steer)
                                      .RotateVector(FVector(28.85, -27.9, 109.75) - pivot) +
                                  pivot;
                const auto pole = FVector(-0.46, 1.0, -0.82);
                P.Reach(1,
                        FRotator(FMath::RadiansToDegrees(v.pitch), 0.0, 0.0).RotateVector(grip) +
                            FVector(7.8, 52.6, -0.8),
                        pole);
                P.Bone(TEXT("head"), 0.048, -0.024, -0.06);
            } else {
                double pitch = v.pitch, roll = v.roll;
                if (Bump.vehicle == Sim->driving)
                    Bump.rock(v, pitch, roll);
                const auto shock = Bump.vehicle == Sim->driving ? Bump.compress() : 0.0;
                AdjustRider(P, focus, pitch, roll, v.steer, Seconds, shock * Bump.front, shock * Bump.side);
            }
        } else if (swim) {
            P.Swim(focus, Sim->cadence, Sim->motion, WorldTime);
        } else if (vaulting) {
            P.Vault(Sim->traversal, focus, Sim->cadence, Sim->motion, WorldTime);
        } else if (Sim->onFloor && !arms && !actingPose && !Action.posing() && !Action.drill.active() &&
                   !Bump.active() && !Flight.flying && !Court.active() && !Sports.active() &&
                   !Record.pending()) {
            const double stride =
                indoor ? (School.between >= 0 ? 164.0
                                              : nl::mix(196.0, 284.0, nl::ease((Sim->motion - 2.82) / 1.61)))
                       : 0.0;
            P.Pose(focus);
            P.Performance.Steps(P, focus, indoor ? nullptr : &City, Sim->cadence, Sim->motion, WorldTime, 1,
                                stride);
        } else {
            double bob = 0.018 * std::sin(Sim->cadence * 2.0) * nl::clamp(Sim->motion / 4.0, 0.0, 1.0);
            P.Pose(focus, 0, 0, actingPose ? 0.0 : bob);
            P.Walk(Sim->cadence, Sim->motion, WorldTime, false, false, !Sim->onFloor);
            if (actingPose)
                P.Posture(Sim->posture.mode(), Sim->posture.alpha(), Sim->cadence, Sim->motion,
                          Sim->posture.elapsed(), WorldTime);
            else if (Action.posing())
                ActionPose(P, focus);
            else if (!indoor && !Flight.flying)
                Bump.brace(P, focus);
        }
        const bool poseForPhoto =
            portrait || storyShot || (actingPose && Sim->posture.mode() == 6 && Sim->posture.alpha() > 0.68);
        const double pace = (menu || storyShot || seated) ? 0.0 : Sim->motion;
        const double interest = poseForPhoto ? 0.99 : menu ? 0.76 : 0.35 * (1.0 - nl::ease(pace / 2.8));
        P.Performance.Face(P, Scene,
                           {(menu || storyShot) ? Seconds : WorldTime, 0.0, 0.0, pace, 0.0, Scene.Solar,
                            Weather, 1, poseForPhoto},
                           eyeTarget, interest);
    }
    auto& avatar = People[Person.Gender == 1 ? 1 : 0];
    if (showCarryArms && avatar.Root)
        avatar.Root->SetWorldRotation(FRotator(0.0, FMath::RadiansToDegrees(ViewYaw), 0.0));
    Carry.Update(Scene, avatar, carryItem, Bag.mode(), Sim->cadence, Sim->motion, WorldTime, Person.Bag < 5,
                 arms);
    if (!ride && !menu && !seated && (bFirst || Page == ENLPage::Photo) && !storyShot)
        focus = Sim->player;
    for (int j = 0; j < 3; j++) {
        if (portrait && PortraitFriends.choice) {
            auto& partner = Roommates[j];
            partner.Show(PortraitFriends.includes(j));
            if (PortraitFriends.includes(j)) {
                const auto where = PortraitFriends.guest[j];
                partner.Pose(where);
                partner.Walk(0, 0, Seconds + 0.41 * j);
                const int style = PortraitFriends.gesture(j);
                partner.Posture(style, style ? 1.0 : 0.0, 0.0, 0.0, 1.28 + 0.19 * j, WorldTime);
            }
            continue;
        }
        if (!menu && !storyShot && !meeting && !ride && !indoor) {
            if (const auto* actor = Displaced(j)) {
                auto& model = Roommates[j];
                model.Show(true);
                model.ReleasePosture();
                model.Pose(actor->pose);
                model.Walk(actor->gait, actor->speed, WorldTime);
                if (actor->reaction.active)
                    Stagger(model, *actor, LeanRoom(*Sim, *actor));
                continue;
            }
        }
        const auto spot = ContactActor(j, storyShot || CanMeetFriends());
        const nl::V p = {spot.x, spot.z};
        double angle = storyShot                  ? 3.015
                       : (focus.p - p).len() < 13 ? (focus.p - p).yaw()
                       : spot.yaw != 0.0          ? spot.yaw
                                                  : 2.86 + 0.22 * j;
        auto& A = Roommates[j];
        A.Show(!menu && !ObscuresLens({p, spot.h, angle}));
        if (storyShot && j == 1)
            A.ReleasePosture();
        else
            A.Posture(0, 0.0, 0.0, 0.0, 0.0, WorldTime);
        if (!menu) {
            const nl::Pose roomAt{p, spot.h, angle};
            A.Pose(roomAt);
            const bool reacts =
                !storyShot && !meeting && !ride && !indoor && Action.response(nl::castId(nl::Role::Friend, j));
            if (!reacts && (storyShot || (focus.p - p).size2() < 484.0))
                A.Performance.Steps(A, roomAt, nullptr, 0.0, 0.0, storyShot ? Seconds : WorldTime, 3 + j);
            else {
                A.ReleasePosture();
                A.Walk(0, 0, Seconds + 0.75 * j);
            }
        }
        if (!menu && !meeting && !ride && !indoor && !storyShot)
            SampleContact(A, nl::Role::Friend, j, {p, spot.h, angle});
        if (storyShot && j == 1)
            A.Posture(6, 1.0, 0.0, 0.0, 1.39, Seconds);
        if (storyShot && j == 2) {
            // The left palm stays outside the silhouette, even mid-wave.
            // Use root-space IK so the elbow never crosses through the head.
            const double phase = Seconds * 6.35;
            const double fit = A.Asset == TEXT("female") ? 0.93714 : 1.0;
            const FVector palm = FVector(18.6 + 1.8 * std::sin(phase * 0.47), -36.0 - 8.8 * std::sin(phase),
                                         173.0 + 2.1 * std::cos(phase)) *
                                 fit;
            A.Reach(-1, palm, FVector(-0.18, -1.0, -0.69));
        }
        if (!menu) {
            const double interest = storyShot ? 1.0 : 0.89 * nl::ease((11.0 - (focus.p - p).len()) / 6.0);
            A.Performance.Face(
                A, Scene,
                {storyShot ? Seconds : WorldTime, 0.0, 0.0, 0.0, 0.0, Scene.Solar, Weather, 3 + j, storyShot},
                storyShot ? eyeTarget : FNLScene::World(focus, Person.Gender ? 1.535 : 1.65), interest);
        }
    }
    bool night = Scene.Solar < 0.69 || Weather > 0.54;
    Interior.Drive.release(Flight.flying ? -1 : Sim->driving);
    for (int i = 0; i < Cars.Num(); i++) {
        auto& v = Sim->cars[i];
        bool player = Sim->driving == i;
        const double limit = v.type == nl::Type::Scooter ? (Quality == 0   ? 68.0
                                                            : Quality == 1 ? 108.0
                                                                           : 143.0)
                                                         : 400.0;
        bool draw = (v.pose.p - focus.p).size2() < limit * limit && !menu && !(player && nearGuard) &&
                    !(storyShot && (v.pose.p - nl::V{-1527.0, 253.0}).size2() < 625.0) &&
                    !(player && (bFirst || Page == ENLPage::Photo) && v.type != nl::Type::Scooter);
        Cars[i].Show(draw);
        if (!draw)
            continue;
        Cars[i].Occupy(player && outsideDriver && seeSelf);
        if (Bikes.toss.id == i) {
            double pitch = 0.0, roll = 0.0;
            const auto pose = Bikes.toss.visual(pitch, roll);
            Cars[i].Pose(pose, pitch, roll);
            Cars[i].Wheels(v.spin + Bikes.toss.time() * 7.3, 0.0, false, night);
            continue;
        }
        double pitch = v.pitch, roll = v.roll;
        if (player && Bump.vehicle == i)
            Bump.rock(v, pitch, roll);
        Cars[i].Pose(v.pose, pitch, roll);
        const auto* gear = Interior.Drive.wheelsFor(i);
        Cars[i].Wheels(v.spin, v.steer, v.braking && (player || Bikes.rented(i)),
                       Bikes.rented(i) ? night : player && (night || bLights || v.pose.h < -0.33), gear);
    }
    for (int k = 0; k < TrainCars.Num(); k++) {
        auto& car = TrainCars[k];
        bool shown = Train->phase != nl::S8::Gone && !menu;
        car.Show(shown);
        if (!shown)
            continue;
        nl::Pose rail = Train->car(2 - k);
        if (k == 3) {
            rail.ang = nl::turn(rail.ang + nl::halfTurn);
            car.Pose(rail);
            car.Doors(0, true);
            car.Offset(TEXT("doorLF"), FVector(70.5 * Train->door, -5.9 * nl::ease(Train->door * 4), 0));
            car.Offset(TEXT("doorLB"), FVector(-70.5 * Train->door, -5.9 * nl::ease(Train->door * 4), 0));
        } else {
            car.Pose(rail);
            car.Doors(Train->door, k == 0);
        }
    }
    CastPartner();
    DrawResponse();
    double hour = menu ? 15.45 * 60 : CurrentTime();
    double tilt = seated ? Sim->cars[Sim->driving].pitch : 0;
    if (Page == ENLPage::Home) {
        focus = {{-1540.0, 218.0}, 27.0, 0};
        hour = 17.24 * 60;
    }
    Scene.Light(focus, hour, menu ? 0.0 : Weather, Seconds, seated, bLights, tilt);
    const bool closedCabin = Line.state.aboard || (seated && Sim->cars[Sim->driving].type != nl::Type::Scooter);
    Scene.Climate.Update(Scene, City, focus, hour, menu ? 0.0 : Weather, menu ? Seconds : WorldTime, Seconds,
                         Quality, !menu && !indoor && !ride && !meeting && !storyShot && Page != ENLPage::Home,
                         closedCabin);
    Scene.Wake(focus, Sim->motion, Sim->cadence, WorldTime,
               !ride && !menu && !storyShot && !seated && Sim->inWater && Page != ENLPage::Home);
    Meeting.Draw(*this, meeting);
    Bump.animate(*this);
    if (!(Page == ENLPage::Home || Page == ENLPage::Profile || bRide || storyShot || meeting))
        Ambient(Dt);
    else
        for (auto& Pair : Pools)
            for (auto& R : Pair.Value)
                if (R.bVisible) {
                    R.Body.Show(false);
                    R.Mount.Show(false);
                    R.bVisible = false;
                }
}

bool ANingliuMode::ObscuresLens(nl::Pose walker) const {
    if (!Sim || !bViewSet || bFirst || bRide || Line.state.aboard || Page == ENLPage::Photo ||
        School.active() || Page == ENLPage::Home || Page == ENLPage::Profile || Record.inside() ||
        Action.drill.active() || Flight.flying)
        return false;
    const auto focus = Sim->focus();
    const auto d = walker.p - focus.p;
    if (d.size2() > 121.0)
        return false;
    const nl::V ray = {SmoothEye.Y * 0.01 - focus.p.x, -SmoothEye.X * 0.01 - focus.p.z};
    if (ray.size2() < 0.35)
        return false;
    const double t = d.dot(ray) / ray.size2();
    if (t < 0.065 || t > 1.08)
        return false;
    const double h = nl::mix(focus.h + 1.12, SmoothEye.Z * 0.01, t);
    const double width = 0.27 + 0.172 * t;
    return walker.h < h + 0.12 && walker.h + 1.86 > h && (d - ray * t).size2() < width * width;
}

void ANingliuMode::Ambient(double Dt) {
    if (!Life)
        return;
    if (Page == ENLPage::Play && !(bTest && !bFilm && Scenario.StartsWith(TEXT("crossing"))))
        Life->tick(Dt, *Sim);
    RenderStamp++;
    TMap<FString, int32> Counts;
    auto Get = [&](const FString& Key, const FString& Mesh, const FString& Mount) -> FNLResident& {
        auto& Pool = Pools.FindOrAdd(Key);
        int32 I = Counts.FindOrAdd(Key)++;
        if (Pool.Num() <= I) {
            FNLResident R;
            R.Body = Scene.Rig(Mesh);
            if (!Mount.IsEmpty())
                R.Mount = Scene.Rig(Mount);
            Pool.Add(MoveTemp(R));
        }
        auto& R = Pool[I];
        R.Stamp = RenderStamp;
        if (!R.bVisible) {
            R.Body.Show(true);
            R.Mount.Show(true);
            R.bVisible = true;
            R.Body.Variant = -1;
        }
        return R;
    };
    for (int i = 0; i < int(Sim->cars.size()); ++i) {
        if (!Bikes.rented(i) || !Cars[i].Root->IsVisible())
            continue;
        const auto& bike = Sim->cars[i];
        int variant = (i * 3 + 1) % 8;
        FString mesh = (variant & 1) ? TEXT("female") : TEXT("male");
        auto& r = Get(mesh + TEXT("Rental"), mesh, FString());
        Scene.Dress(r.Body, variant);
        AdjustRider(r.Body, bike.pose, bike.pitch, bike.roll, bike.steer, WorldTime);
        if (!School.active())
            SampleContact(r.Body, nl::Role::Rider, uint32(i) | 0x80000000u, bike.pose);
    }
    if (!(Page == ENLPage::Photo && bQuietPhoto))
        for (const auto& A : Life->actors) {
            double distance = (A.pose.p - Sim->focus().p).len();
            // Keep passing extras off the tracking dolly during the prologue shoot.
            if (bFilm && FParse::Param(FCommandLine::Get(), TEXT("NingArrival")) && distance < 11.0)
                continue;
            if (!A.reaction.active && distance < 11.0 && ObscuresLens(A.pose))
                continue;
            if (distance < 5.5 && Portrait() && PortraitFriends.choice &&
                std::abs(A.pose.h - Sim->player.h) < 1.8 &&
                (A.kind == nl::LifeKind::Walker || A.kind == nl::LifeKind::Runner))
                continue;
            if (A.kind == nl::LifeKind::Walker || A.kind == nl::LifeKind::Runner ||
                A.kind == nl::LifeKind::Rider) {
                bool bike = A.kind == nl::LifeKind::Rider;
                if (distance > (Quality == 0 ? 46 : Quality == 1 ? 72 : 100) || (!A.detailed && distance > 60))
                    continue;
                FString key = (A.variant & 1) ? TEXT("female") : TEXT("male");
                auto& R = Get(bike ? key + TEXT("B") : key, key, bike ? TEXT("bike") : TEXT(""));
                Scene.Dress(R.Body, A.variant);
                if (bike) {
                    const double roll = A.roll + A.hitSide * LeanRoom(*Sim, A) *
                                                     (1.385 * A.tumble + 0.21 * (A.stumble - A.tumble));
                    const auto at = A.reaction.active ? ReactionRoot(A, roll, true) : A.pose;
                    R.Mount.Pose(at, A.pitch, roll);
                    R.Mount.Wheels(A.spin, A.steer, A.braking, Scene.Solar < 0.68);
                    AdjustRider(R.Body, at, A.pitch, roll, A.steer, WorldTime, A.stumble);
                    if (!A.reaction.active && !School.active())
                        SampleContact(R.Body, nl::Role::Rider, A.id, A.pose);
                } else {
                    R.Body.Pose(A.pose);
                    R.Body.Walk(A.gait, A.speed, WorldTime + A.variant);
                    if (A.reaction.active)
                        Stagger(R.Body, A, LeanRoom(*Sim, A));
                    else if (!School.active())
                        SampleContact(R.Body, nl::Role::Student, A.id, A.pose);
                }
            } else {
                if (distance > (Quality == 0 ? 125 : 210))
                    continue;
                bool bus = A.kind == nl::LifeKind::Shuttle;
                FString key = bus ? TEXT("bus") : TEXT("car");
                auto& R = Get(key, key, FString());
                const uint32 shades[] = {0x546779, 0x955244, 0x333838, 0xa7b4bd,
                                         0xe7e2d4, 0x224878, 0xecebe7, 0x458488};
                if (!bus && R.Body.Variant != A.variant) {
                    R.Body.Color(TEXT("coat"), FNLScene::Color(shades[A.variant % 8]));
                    R.Body.Variant = A.variant;
                }
                R.Body.Pose(A.pose, A.pitch);
                R.Body.Wheels(A.spin, A.steer, A.braking, Scene.Solar < 0.66);
            }
        }
    for (auto& Pair : Pools)
        for (auto& R : Pair.Value)
            if (R.Stamp != RenderStamp && R.bVisible) {
                R.Body.Show(false);
                R.Mount.Show(false);
                R.bVisible = false;
            }
}

void ANingliuMode::UpdateCamera(double Dt) {
    const int previousChase = ChaseVehicle;
    ChaseVehicle = -1; // All special cameras and POV changes break the chase history.
    auto* Camera = Scene.Camera;
    if (!Camera)
        return;
    if (bTest && bBreakFraming) {
        Scene.View(BreakEye, BreakAim, CaptureFov);
        return;
    }
    auto Set = [&](FVector a, FVector b, double fov, double roll = 0.0) {
        if (Page == ENLPage::Play && Bump.vehicle == Sim->driving && !Flight.flying && !bRide &&
            !Record.pending())
            Bump.lens(a, b, fov, roll, bFirst);
        Scene.View(a, b, fov, roll);
        SmoothEye = a;
        bViewSet = true;
    };
    if (Page == ENLPage::Home) {
        FVector p = FNLScene::World(nl::V{-1500.4, 382.4}, 85.0);
        Set(p, FNLScene::World(nl::V{-1538, 212}, 42), 63);
        return;
    }
    if (Page == ENLPage::Profile) {
        nl::V p = {-1532.7, 249.15};
        double a = -0.156;
        FVector eye = FNLScene::World(p - nl::front(a) * 3.32 - nl::right(a) * 0.82, 1.19);
        FVector aim = FNLScene::World(p - nl::right(a) * 0.82, 0.974);
        Set(eye, aim, 58);
        return;
    }
    if (InFinale()) {
        const double t = nl::clamp(PhaseSeconds / 15.0, 0.0, 1.0);
        const auto center = nl::V{-1528.05, 253.36};
        const double orbit = nl::mix(-0.32, 0.27, nl::ease(t * 1.5));
        const double drift = nl::ease((t - 0.52) / 0.48);
        const double distance = nl::mix(8.2, 5.3, nl::ease(t * 2.0)) + drift * 13.0;
        const auto eye = center + nl::V{std::sin(orbit), std::cos(orbit)} * distance;
        Set(FNLScene::World(eye, 1.43 + drift * 2.95), FNLScene::World(center, 1.16 + drift * 5.8),
            51.0 + drift * 5.0);
        return;
    }
    if (Record.inside() && bGameStarted) {
        Meeting.Camera(*this, Dt);
        return;
    }
    if (Court.active() && CourtCamera(Dt))
        return;
    if (Sports.active() && SportView.Camera(*this, Dt))
        return;
    if (Action.drill.active() && !bFirst && Page != ENLPage::Photo) {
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
        Set(eye, FNLScene::World(mid, pivot.h + 0.092 * pulse), 65.0 - 6.2 * pulse, pulse * 3.2);
        return;
    }
    if (Portrait()) {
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
            f = City.cameraFraction(pivot, desired, 0.14);
            for (const auto& s : BusLook.Sites)
                f = s.viewArm(pivot, desired, f);
            f = nl::trafficLens(pivot, desired, f, *Sim, Line);
        }
        const double close = nl::ease((2.94 - f * length) / 1.96);
        const double lift = (eye * 0.874 - (height - origin.h)) * close * (1.0 - pushIn);
        height += lift;
        y += lift;
        Set(FNLScene::World(origin.p + (base - origin.p) * f, nl::mix(height, y, f)),
            FNLScene::World(origin.p, height), PhotoFov);
        return;
    }
    if (School.active() && bGameStarted) {
        SchoolCamera(Dt);
        return;
    }
    if (Line.state.aboard) {
        const bool snap = Page == ENLPage::Photo;
        const auto busAt = Line.pose();
        const auto passenger = BusLook.PassengerEye(Line);
        if (bFirst) {
            const double sway = 0.004 * std::sin(WorldTime * 8.53) * std::min(Line.speed() * 0.15, 1.0);
            const auto eye = FNLScene::World(passenger.p, passenger.h + sway);
            Set(eye, eye + Facing(ViewYaw, ViewPitch) * 1200.0, snap ? PhotoFov : 89.0,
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
                Set(eye, eye + Facing(ViewYaw, ViewPitch) * 1200.0, snap ? PhotoFov : 89.0);
            } else
                Set(FMath::Lerp(aim, FNLScene::World(at, up), f), aim, snap ? PhotoFov : 67.0);
        }
        return;
    }
    if (bRide) {
        auto rail = Train->car();
        const auto f = nl::front(rail.ang), r = f.cw();
        double t = WorldTime - RailStartWorld;
        double shake = std::sin(WorldTime * 10.33) * 0.005 * std::min(1.0, Train->speed / 8.0);
        if (CameraStyle == 1) {
            const double d = 35.1 * std::cos(RailPitch), a = 0.422 + RailPan;
            FVector eye = FNLScene::World(rail.p + r * (d * std::cos(a)) + f * (d * std::sin(a)),
                                          rail.h + 8.0 + 35.1 * std::sin(RailPitch));
            Set(eye, FNLScene::World(rail.p, rail.h + 1.6), Page == ENLPage::Photo ? PhotoFov : 67);
            return;
        }
        if (CameraStyle == 2) {
            FVector eye = FNLScene::World(rail.p + f * 49.59, rail.h + 1.72);
            Set(eye, eye + Facing(rail.ang + RailPan, RailPitch - 0.155) * 1500,
                Page == ENLPage::Photo ? PhotoFov : 85.0);
            return;
        }
        double u = -0.772 + 0.56 * nl::ease((t - 13) / 7.0);
        nl::V eyePosition = rail.p + r * u + f * (Train->direction < 0 ? -2.429 : 2.429);
        if (RailFlyby()) {
            auto a = rail.p - r * (34.0 - 3 * t) + f * (40.0 + 3 * t);
            Set(FNLScene::World(a, rail.h + 7.4 - 0.76 * t), FNLScene::World(rail.p + f * 19.8, rail.h + 1.2),
                65);
            return;
        }
        const double face = rail.ang + nl::tau * 0.25 + CabinPan();
        double eyeHeight = 1.31 + 0.245 * nl::ease((t - 14.0) / 6.0);
        FVector eye = FNLScene::World(eyePosition, rail.h + eyeHeight + shake);
        Set(eye, eye + Facing(face, RailPitch) * 1200, Page == ENLPage::Photo ? PhotoFov : 88.0, shake * 27);
        return;
    }
    const auto& focus = Sim->focus();
    bool driving = Sim->driving >= 0;
    auto* v = driving ? &Sim->cars[Sim->driving] : nullptr;
    bool bike = driving && v->type == nl::Type::Scooter, bus = driving && v->type == nl::Type::Shuttle;
    if (Bikes.toss.active()) {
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
        Set(FNLScene::World(eye, nl::mix(anchor.h, best.h, span)), FNLScene::World(look, height), 72.0);
        return;
    }
    if (Page == ENLPage::Inspection && GuardHere() >= 0) {
        const auto& guard = City.guards[GuardHere()];
        const auto toward = City.inspectionAxis(guard, focus.p);
        const auto ground = City.ground(guard.stand).h;
        const auto normal = nl::turn(toward.yaw() + nl::halfTurn);
        const auto r = nl::right(normal);
        const auto eye = guard.stand + toward * 2.57 + r * 0.512;
        const auto aim = guard.stand + r * 0.512;
        Set(FNLScene::World(eye, ground + 1.53), FNLScene::World(aim, ground + 1.24), 55.5);
        return;
    }
    if (Page == ENLPage::Photo && bPausedStory) {
        int32 sx = 1600, sy = 900;
        if (PC())
            PC()->GetViewportSize(sx, sy);
        const double aspect = nl::clamp(double(sx) / std::max(1, sy), 1.25, 2.4);
        const double height =
            nl::clamp(0.075 + 8.32 * std::tan(PhotoFov * nl::tau / 720.0) / aspect, 1.36, 3.07);
        Set(FNLScene::World(nl::V{-1526.08, 266.16}, 1.64), FNLScene::World(nl::V{-1528.02, 253.26}, height),
            PhotoFov);
        return;
    }
    if (!Flight.flying && driving && ViewIdle > 1.25 && std::abs(v->speed) > 1.7 && Page != ENLPage::Photo) {
        ViewYaw =
            nl::turn(ViewYaw + nl::turn(v->pose.ang - ViewYaw) * (1.0 - std::exp(-Dt * (bFirst ? 11.0 : 4.7))));
        ViewPitch = nl::mix(ViewPitch, bFirst ? -0.058 : -0.173, 1 - std::exp(-1.9 * Dt));
    }
    const bool vaultCamera = Sim->traversal.visual() && !driving && !Sim->inWater && !Flight.flying &&
                             !Action.posing() && !Action.drill.active() && !Sim->posture.active() &&
                             !Record.pending() && Page != ENLPage::Photo;
    const auto vaultLens = vaultCamera
                               ? nl::vaultpose::lens(Sim->traversal, focus, Sim->cadence, Person.Gender == 1)
                               : nl::vaultpose::Lens{};
    if (bFirst || Page == ENLPage::Photo) {
        const double eyeOffset = driving
                                     ? (bus    ? 1.92
                                        : bike ? 1.55
                                               : 1.171)
                                     : Sim->posture.eye(Person.Gender == 1 ? 1.535 : 1.65, Person.Gender == 1);
        const nl::V forward = nl::front(focus.ang);
        double bounce = driving ? 0.015 * std::sin(WorldTime * 9.0) * std::abs(v->speed) / 35.0
                                : 0.023 * std::sin(2.0 * Sim->cadence) * nl::clamp(Sim->motion / 4.0, 0, 1);
        nl::V p = focus.p;
        if (!driving && Sim->posture.mode() == 2)
            p += forward * ((Person.Gender ? 0.557 : 0.594) * nl::ease(Sim->posture.alpha()));
        if (Bikes.pushing(*Sim))
            p -= forward * 0.078 + forward.cw() * 0.526;
        else if (bike)
            p += forward * 0.027 + forward.cw() * (0.83 * std::sin(v->roll));
        else if (driving)
            p += forward * (bus ? 1.64 : 0.345) + forward.cw() * (bus ? -0.41 : -0.333);
        FVector eye =
            FNLScene::World(p, focus.h + eyeOffset + bounce +
                                   (bike && !Bikes.pushing(*Sim) ? 0.85 * (std::cos(v->roll) - 1.0) : 0.0));
        if (vaultCamera)
            eye = FNLScene::World(vaultLens.p, vaultLens.h);
        if (Sim->inWater && !driving)
            eye.Z = -16.0 + 1.9 * std::cos(Sim->cadence) + 1.2 * std::sin(WorldTime * 2.42);
        Set(eye,
            eye + Facing(ViewYaw, vaultCamera ? std::max(-1.32, ViewPitch + vaultLens.pitch)
                                              : ViewPitch + (driving ? v->pitch * 0.78 : 0)) *
                      1250,
            Page == ENLPage::Photo ? PhotoFov
            : driving              ? 88
                                   : 84,
            driving ? v->roll * 12.0 : 0.0);
        return;
    }
    double distance = (driving ? (bus ? 8.55 : bike ? 4.56 : 6.97) : 3.68) * Zoom;
    double cameraLevel = driving ? (bus    ? 1.9
                                    : bike ? 1.26
                                           : 1.47)
                                 : Sim->posture.eye(1.29, Person.Gender == 1);
    if (vaultCamera)
        cameraLevel = vaultLens.aim;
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
    if (Record.pending() && Response.last() && !Record.inside()) {
        const auto* a = Response.last();
        lateral = nl::clamp(
            ((a->path.back().p - focus.p) + (a->site.p - focus.p)).dot(nl::right(ViewYaw)) * 0.33, -0.71, 0.71);
        distance = nl::mix(4.25, 3.62, nl::ease(1.0 - a->remaining() * 0.51));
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
    double f = Flight.flying ? 1.0 : City.cameraFraction(pivot, desired, 0.1);
    if (!Flight.flying) {
        for (const auto& shelter : BusLook.Sites)
            f = shelter.viewArm(pivot, desired, f);
        f = nl::trafficLens(pivot, desired, f, *Sim, Line);
    }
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
        double clear = 1.0;
        if (!Flight.flying) {
            clear = City.cameraFraction(pivot, probe, 0.1);
            for (const auto& shelter : BusLook.Sites)
                clear = shelter.viewArm(pivot, probe, clear);
            clear = nl::trafficLens(pivot, probe, clear, *Sim, Line);
        }
        if (clear > 0.999)
            Eye = FNLScene::World(probe);
    }
    if (following) {
        ChaseVehicle = Sim->driving;
        ChaseFocus = focus.p;
    }
    double speed = driving ? std::abs(v->speed) : Sim->motion;
    Set(Eye, FNLScene::World(aim, aimY),
        driving ? 74.0 + std::min(12.0, speed * 0.35) : 69.5 + std::min(4.0, speed * 0.55),
        driving ? v->roll * 4 : 0.0);
}
