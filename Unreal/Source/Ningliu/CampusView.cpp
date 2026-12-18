#include "NingliuMode.h"
#include "VaultPose.h"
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

namespace {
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

// 在动骨骼之前决定本帧显示谁。第一人称的手臂、第三人称的驾驶员和
// 车内座位用同一组可见性结果，避免切镜头时多出一个人。
struct FActorFrame {
    ANingliuMode& M;
    const bool menu;
    const bool meeting;
    const bool indoor;
    const bool ride = M.bRide && !menu;
    const bool seated = M.Sim->driving >= 0;
    const bool storyShot = (M.Page == ENLPage::Photo && M.bPausedStory) || M.InFinale();
    const bool portrait = M.Portrait();
    const FVector eyeTarget = M.Scene.Camera ? M.Scene.Camera->GetActorLocation() : FVector::ZeroVector;
    const bool showBody = menu || portrait ||
                          (!ride && (!M.bFirst || storyShot) && (M.Page != ENLPage::Photo || storyShot) &&
                           (!seated || M.Sim->cars[M.Sim->driving].type == nl::Type::Scooter));
    const bool firstPerson = M.bFirst || (indoor && M.bTightCamera);
    const bool hands =
        !seated && M.Action.posing() && firstPerson && !menu && !ride && !storyShot && M.Page != ENLPage::Photo;
    const bool groupGesture = storyShot && !M.InFinale() && M.Sim->posture.active() &&
                              (M.Sim->posture.mode() == 3 || M.Sim->posture.mode() == 6);
    const bool actingPose = M.Sim->posture.active() && !menu && !ride && !seated && !meeting &&
                            (!storyShot || groupGesture) && !M.Line.state.aboard && !M.Sim->inWater &&
                            !M.Flight.flying && !M.Bikes.toss.active() && !M.Action.posing() &&
                            !M.Court.active() && !M.Sports.active() && (!indoor || M.School.seat < 0);
    const bool vaulting = M.Sim->traversal.visual() && !M.InFinale() && !menu && !ride && !seated && !meeting &&
                          !storyShot && !M.Line.state.aboard && !M.Sim->inWater && !M.Flight.flying &&
                          !M.Bikes.toss.active() && !M.Action.posing() && !M.Action.drill.active() &&
                          !M.Sim->posture.active() && !M.Court.active() && !M.Sports.active() &&
                          !M.Record.pending() && (!indoor || M.School.seat < 0) && M.Page != ENLPage::Photo;
    const bool canCarry = M.BagVisibleAllowed() && !actingPose && !M.InFinale() && !vaulting;
    const int carryItem = M.Bag.visible(canCarry);
    const bool showCarryArms = !portrait && carryItem > 0 && M.Bag.mode() == 1 && firstPerson;
    const bool crawlHands = actingPose && M.Sim->posture.mode() == 2 && M.Sim->posture.alpha() > 0.82 &&
                            firstPerson && M.Page != ENLPage::Photo;
    const bool arms = hands || showCarryArms || crawlHands || (vaulting && firstPerson) ||
                      (seated && M.bFirst && !menu && !ride && !storyShot && M.Page != ENLPage::Photo &&
                       (M.Sim->cars[M.Sim->driving].type != nl::Type::Scooter || !M.Bikes.pushing(*M.Sim)));
    const bool outsideDriver = seated && !M.bFirst && !menu && !ride && !meeting && !indoor &&
                               !M.Line.state.aboard && M.Page != ENLPage::Photo && M.Page != ENLPage::Home &&
                               M.Cars.IsValidIndex(M.Sim->driving) && M.Cars[M.Sim->driving].HasCabin();
    nl::Pose focus = ride ? M.Train->car() : M.Sim->focus();
    const int inspection = M.Page == ENLPage::Inspection ? M.GuardHere() : -1;
    const bool nearGuard = inspection >= 0 && (focus.p - M.City.guards[inspection].stand).size2() < 14.44;
    const bool seeSelf = !M.Kit.active() && (showBody || arms || outsideDriver) && !meeting && !nearGuard &&
                         !(indoor && M.bTightCamera && !arms && !portrait);

    void DrawGuards() {
        M.Scene.AnimateAccess(*M.Sim, focus,
                              M.Page == ENLPage::Inspection ? M.WorldTime + M.PhaseSeconds : M.WorldTime,
                              !menu && !ride, inspection, M.Bikes.timingPost(*M.Sim));
        if (!indoor && !meeting && !menu && !ride && M.Page != ENLPage::Inspection)
            for (int i = 0; i < M.Scene.OfficerIds.Num(); ++i) {
                const int index = M.Scene.OfficerIds[i];
                const auto stand = M.City.guards[index].stand;
                if (const auto* actor = M.Displaced(3 + index)) {
                    auto& model = M.Scene.Officers[i];
                    model.Pose(actor->pose);
                    model.Walk(actor->gait, actor->speed, M.WorldTime);
                    if (actor->reaction.active)
                        Stagger(model, *actor, LeanRoom(*M.Sim, *actor));
                    continue;
                }
                M.SampleContact(M.Scene.Officers[i], nl::Role::Guard, index,
                                {stand, M.City.ground(stand).h + 0.026, (focus.p - stand).yaw()});
            }
    }

    void LiftBike(FNLRig& P) {
        const auto& t = M.Bikes.toss;
        const double dip = t.dip(), rise = t.launch(),
                     reach = rise * (1.0 - nl::ease((t.time() - 0.17) / 0.42));
        const double bend = 0.68 * dip;
        const double drop = 0.84 * (1.0 - std::cos(bend));
        const double watch = std::sin(t.time() * nl::halfTurn);
        const double brace = nl::ease(t.held / 0.42);
        const auto old =
            seated ? focus.p - nl::right(focus.ang) * 0.526 - nl::front(focus.ang) * 0.078 : M.Sim->player.p;
        const auto point = old + (t.feet.p - old) * brace;
        P.Pose({point, t.feet.h, t.feet.ang}, 0.0, 0.0, -drop);
        P.Walk(0.0, 0.0, M.WorldTime);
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
    }

    void PoseDriver(FNLRig& P) {
        const auto& v = M.Sim->cars[M.Sim->driving];
        if (v.type != nl::Type::Scooter) {
            const double shock = M.Bump.vehicle == M.Sim->driving ? M.Bump.compress() : 0.0;
            if (outsideDriver) {
                double pitch = v.pitch, roll = v.roll;
                if (M.Bump.vehicle == M.Sim->driving)
                    M.Bump.rock(v, pitch, roll);
                SeatedDriver(P, v, pitch, roll, M.Seconds, shock * M.Bump.front, shock * M.Bump.side);
            } else
                DriverHands(P, v, M.Seconds, shock * M.Bump.front, shock * M.Bump.side);
        } else if (M.Bikes.pushing(*M.Sim)) {
            auto walk = focus;
            walk.p -= nl::right(focus.ang) * 0.526 + nl::front(focus.ang) * 0.078;
            P.Pose(walk, 0, 0, 0.008);
            P.Walk(v.spin * 0.245 * nl::tau / 1.55, std::abs(v.speed), M.Seconds);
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
            if (M.Bump.vehicle == M.Sim->driving)
                M.Bump.rock(v, pitch, roll);
            const auto shock = M.Bump.vehicle == M.Sim->driving ? M.Bump.compress() : 0.0;
            AdjustRider(P, focus, pitch, roll, v.steer, M.Seconds, shock * M.Bump.front, shock * M.Bump.side);
        }
    }

    void DrawPlayer() {
        for (int j = 0; j < 2; j++) {
            FNLRig& P = M.People[j];
            bool vis = seeSelf && M.Person.Gender == j;
            bool changed = P.Root->IsVisible() != vis;
            P.Show(vis);
            if (!vis || !actingPose)
                P.Posture(0, 0.0, 0.0, 0.0, 0.0, M.WorldTime);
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
                M.Scene.Outfit(P, M.Person.Jacket, M.Person.Pants, M.Person.Hair, M.Person.Bag,
                               M.Person.Glasses && !arms);
            }
            if (arms)
                P.TogglePart(TEXT("glasses"), false);
            const bool swim = M.Sim->inWater && !menu && !storyShot && !seated;
            P.TogglePart(TEXT("bag"), M.Person.Bag < 5 && !actingPose && !vaulting && !swim && !arms &&
                                          !outsideDriver && !M.Court.active() && !M.Sports.active() &&
                                          !M.Action.drill.active());
            if (menu) {
                focus = {{-1532.7, 249.15}, 0.072, nl::halfTurn - 0.152 + 0.14 * std::sin(M.Seconds * 0.68)};
                P.Pose(focus);
                P.Performance.Steps(P, focus, nullptr, 0.0, 0.0, M.Seconds, 1);
            } else if (storyShot) {
                const nl::Pose groupAt{{-1529.45, 253.65}, 0.075, 3.01};
                P.Pose(groupAt);
                if (!groupGesture)
                    P.Performance.Steps(P, groupAt, nullptr, 0.0, 0.0, M.Seconds, 1);
                else
                    P.Walk(0, 0, M.Seconds);
                if (groupGesture)
                    P.Posture(M.Sim->posture.mode(), M.Sim->posture.alpha(), 0.0, 0.0, M.Sim->posture.elapsed(),
                              M.WorldTime);
            } else if (M.Line.state.aboard) {
                auto seat = M.Line.seat();
                seat.h -= 0.063;
                FNLSchoolScene::Sit(P, seat, M.WorldTime, false);
                P.TogglePart(TEXT("bag"), false);
            } else if (indoor && M.School.seat >= 0) {
                FNLSchoolScene::Sit(P, focus, M.WorldTime, M.School.state(M.School.here()).slide < 0);
            } else if (M.Bikes.toss.active()) {
                LiftBike(P);
            } else if (seated) {
                PoseDriver(P);
            } else if (swim) {
                P.Swim(focus, M.Sim->cadence, M.Sim->motion, M.WorldTime);
            } else if (vaulting) {
                P.Vault(M.Sim->traversal, focus, M.Sim->cadence, M.Sim->motion, M.WorldTime);
            } else if (M.Sim->onFloor && !arms && !actingPose && !M.Action.posing() &&
                       !M.Action.drill.active() && !M.Bump.active() && !M.Flight.flying && !M.Court.active() &&
                       !M.Sports.active() && !M.Record.pending()) {
                const double stride =
                    indoor ? (M.School.between >= 0
                                  ? 164.0
                                  : nl::mix(196.0, 284.0, nl::ease((M.Sim->motion - 2.82) / 1.61)))
                           : 0.0;
                P.Pose(focus);
                P.Performance.Steps(P, focus, indoor ? nullptr : &M.City, M.Sim->cadence, M.Sim->motion,
                                    M.WorldTime, 1, stride);
            } else {
                double bob = 0.018 * std::sin(M.Sim->cadence * 2.0) * nl::clamp(M.Sim->motion / 4.0, 0.0, 1.0);
                P.Pose(focus, 0, 0, actingPose ? 0.0 : bob);
                P.Walk(M.Sim->cadence, M.Sim->motion, M.WorldTime, false, false, !M.Sim->onFloor);
                if (actingPose)
                    P.Posture(M.Sim->posture.mode(), M.Sim->posture.alpha(), M.Sim->cadence, M.Sim->motion,
                              M.Sim->posture.elapsed(), M.WorldTime);
                else if (M.Action.posing())
                    M.ActionPose(P, focus);
                else if (!indoor && !M.Flight.flying)
                    M.Bump.brace(P, focus);
            }
            const bool poseForPhoto =
                portrait || storyShot ||
                (actingPose && M.Sim->posture.mode() == 6 && M.Sim->posture.alpha() > 0.68);
            const double pace = (menu || storyShot || seated) ? 0.0 : M.Sim->motion;
            const double interest = poseForPhoto ? 0.99 : menu ? 0.76 : 0.35 * (1.0 - nl::ease(pace / 2.8));
            P.Performance.Face(P, M.Scene,
                               {(menu || storyShot) ? M.Seconds : M.WorldTime, 0.0, 0.0, pace, 0.0,
                                M.Scene.Solar, M.Weather, 1, poseForPhoto},
                               eyeTarget, interest);
        }
        auto& avatar = M.People[M.Person.Gender == 1 ? 1 : 0];
        if (showCarryArms && avatar.Root)
            avatar.Root->SetWorldRotation(FRotator(0.0, FMath::RadiansToDegrees(M.ViewYaw), 0.0));
        M.Carry.Update(M.Scene, avatar, carryItem, M.Bag.mode(), M.Sim->cadence, M.Sim->motion, M.WorldTime,
                       M.Person.Bag < 5, arms);
        if (!ride && !menu && !seated && (M.bFirst || M.Page == ENLPage::Photo) && !storyShot)
            focus = M.Sim->player;
    }

    void DrawRoommates() {
        for (int j = 0; j < 3; j++) {
            if (portrait && M.PortraitFriends.choice) {
                auto& partner = M.Roommates[j];
                partner.Show(M.PortraitFriends.includes(j));
                if (M.PortraitFriends.includes(j)) {
                    const auto where = M.PortraitFriends.guest[j];
                    partner.Pose(where);
                    partner.Walk(0, 0, M.Seconds + 0.41 * j);
                    const int style = M.PortraitFriends.gesture(j);
                    partner.Posture(style, style ? 1.0 : 0.0, 0.0, 0.0, 1.28 + 0.19 * j, M.WorldTime);
                }
                continue;
            }
            if (!menu && !storyShot && !meeting && !ride && !indoor) {
                if (const auto* actor = M.Displaced(j)) {
                    auto& model = M.Roommates[j];
                    model.Show(true);
                    model.ReleasePosture();
                    model.Pose(actor->pose);
                    model.Walk(actor->gait, actor->speed, M.WorldTime);
                    if (actor->reaction.active)
                        Stagger(model, *actor, LeanRoom(*M.Sim, *actor));
                    continue;
                }
            }
            const auto spot = M.ContactActor(j, storyShot || M.CanMeetFriends());
            const nl::V p = {spot.x, spot.z};
            double angle = storyShot                  ? 3.015
                           : (focus.p - p).len() < 13 ? (focus.p - p).yaw()
                           : spot.yaw != 0.0          ? spot.yaw
                                                      : 2.86 + 0.22 * j;
            auto& A = M.Roommates[j];
            A.Show(!menu && !M.ObscuresLens({p, spot.h, angle}));
            if (storyShot && j == 1)
                A.ReleasePosture();
            else
                A.Posture(0, 0.0, 0.0, 0.0, 0.0, M.WorldTime);
            if (!menu) {
                const nl::Pose roomAt{p, spot.h, angle};
                A.Pose(roomAt);
                const bool reacts = !storyShot && !meeting && !ride && !indoor &&
                                    M.Action.response(nl::castId(nl::Role::Friend, j));
                if (!reacts && (storyShot || (focus.p - p).size2() < 484.0))
                    A.Performance.Steps(A, roomAt, nullptr, 0.0, 0.0, storyShot ? M.Seconds : M.WorldTime,
                                        3 + j);
                else {
                    A.ReleasePosture();
                    A.Walk(0, 0, M.Seconds + 0.75 * j);
                }
            }
            if (!menu && !meeting && !ride && !indoor && !storyShot)
                M.SampleContact(A, nl::Role::Friend, j, {p, spot.h, angle});
            if (storyShot && j == 1)
                A.Posture(6, 1.0, 0.0, 0.0, 1.39, M.Seconds);
            if (storyShot && j == 2) {
                // The left palm stays outside the silhouette, even mid-wave.
                // Use root-space IK so the elbow never crosses through the head.
                const double phase = M.Seconds * 6.35;
                const double fit = A.Asset == TEXT("female") ? 0.93714 : 1.0;
                const FVector palm = FVector(18.6 + 1.8 * std::sin(phase * 0.47), -36.0 - 8.8 * std::sin(phase),
                                             173.0 + 2.1 * std::cos(phase)) *
                                     fit;
                A.Reach(-1, palm, FVector(-0.18, -1.0, -0.69));
            }
            if (!menu) {
                const double interest = storyShot ? 1.0 : 0.89 * nl::ease((11.0 - (focus.p - p).len()) / 6.0);
                A.Performance.Face(
                    A, M.Scene,
                    {storyShot ? M.Seconds : M.WorldTime, 0.0, 0.0, 0.0, 0.0, M.Scene.Solar, M.Weather, 3 + j,
                     storyShot},
                    storyShot ? eyeTarget : FNLScene::World(focus, M.Person.Gender ? 1.535 : 1.65), interest);
            }
        }
    }

    void DrawVehicles() {
        bool night = M.Scene.Solar < 0.69 || M.Weather > 0.54;
        M.Interior.Drive.release(M.Flight.flying ? -1 : M.Sim->driving);
        for (int i = 0; i < M.Cars.Num(); i++) {
            auto& v = M.Sim->cars[i];
            bool player = M.Sim->driving == i;
            const double limit = v.type == nl::Type::Scooter ? (M.Quality == 0   ? 68.0
                                                                : M.Quality == 1 ? 108.0
                                                                                 : 143.0)
                                                             : 400.0;
            bool draw = (v.pose.p - focus.p).size2() < limit * limit && !menu && !(player && nearGuard) &&
                        !(storyShot && (v.pose.p - nl::V{-1527.0, 253.0}).size2() < 625.0) &&
                        !(player && (M.bFirst || M.Page == ENLPage::Photo) && v.type != nl::Type::Scooter);
            M.Cars[i].Show(draw);
            if (!draw)
                continue;
            M.Cars[i].Occupy(player && outsideDriver && seeSelf);
            if (M.Bikes.toss.id == i) {
                double pitch = 0.0, roll = 0.0;
                const auto pose = M.Bikes.toss.visual(pitch, roll);
                M.Cars[i].Pose(pose, pitch, roll);
                M.Cars[i].Wheels(v.spin + M.Bikes.toss.time() * 7.3, 0.0, false, night);
                continue;
            }
            double pitch = v.pitch, roll = v.roll;
            if (player && M.Bump.vehicle == i)
                M.Bump.rock(v, pitch, roll);
            M.Cars[i].Pose(v.pose, pitch, roll);
            const auto* gear = M.Interior.Drive.wheelsFor(i);
            M.Cars[i].Wheels(v.spin, v.steer, v.braking && (player || M.Bikes.rented(i)),
                             M.Bikes.rented(i) ? night : player && (night || M.bLights || v.pose.h < -0.33),
                             gear);
        }
    }

    void DrawTrain() {
        for (int k = 0; k < M.TrainCars.Num(); k++) {
            auto& car = M.TrainCars[k];
            bool shown = M.Train->phase != nl::S8::Gone && !menu;
            car.Show(shown);
            if (!shown)
                continue;
            nl::Pose rail = M.Train->car(2 - k);
            if (k == 3) {
                rail.ang = nl::turn(rail.ang + nl::halfTurn);
                car.Pose(rail);
                car.Doors(0, true);
                car.Offset(TEXT("doorLF"),
                           FVector(70.5 * M.Train->door, -5.9 * nl::ease(M.Train->door * 4), 0));
                car.Offset(TEXT("doorLB"),
                           FVector(-70.5 * M.Train->door, -5.9 * nl::ease(M.Train->door * 4), 0));
            } else {
                car.Pose(rail);
                car.Doors(M.Train->door, k == 0);
            }
        }
    }

    void LightCampus() {
        double hour = menu ? 15.45 * 60 : M.CurrentTime();
        double tilt = seated ? M.Sim->cars[M.Sim->driving].pitch : 0;
        if (M.Page == ENLPage::Home) {
            focus = {{-1540.0, 218.0}, 27.0, 0};
            hour = 17.24 * 60;
        }
        M.Scene.Light(focus, hour, menu ? 0.0 : M.Weather, M.Seconds, seated, M.bLights, tilt);
        const bool closedCabin =
            M.Line.state.aboard || (seated && M.Sim->cars[M.Sim->driving].type != nl::Type::Scooter);
        M.Scene.Climate.Update(M.Scene, M.City, focus, hour, menu ? 0.0 : M.Weather,
                               menu ? M.Seconds : M.WorldTime, M.Seconds, M.Quality,
                               !menu && !indoor && !ride && !meeting && !storyShot && M.Page != ENLPage::Home,
                               closedCabin);
        M.Scene.Wake(focus, M.Sim->motion, M.Sim->cadence, M.WorldTime,
                     !ride && !menu && !storyShot && !seated && M.Sim->inWater && M.Page != ENLPage::Home);
    }

    void Draw(double Dt) {
        DrawGuards();
        DrawPlayer();
        DrawRoommates();
        DrawVehicles();
        DrawTrain();
        M.CastPartner();
        M.DrawResponse();
        LightCampus();
        M.Meeting.Draw(M, meeting);
        M.Bump.animate(M);
        if (!(M.Page == ENLPage::Home || M.Page == ENLPage::Profile || M.bRide || storyShot || meeting))
            M.Ambient(Dt);
        else
            for (auto& Pair : M.Pools)
                for (auto& R : Pair.Value)
                    if (R.bVisible) {
                        R.Body.Show(false);
                        R.Mount.Show(false);
                        R.bVisible = false;
                    }
    }
};
} // namespace

void ANingliuMode::UpdateVisuals(double Dt) {
    if (!bReady)
        return;
    bool menu = Page == ENLPage::Profile;
    const bool meeting = Record.inside() && bGameStarted && !menu && Page != ENLPage::Home;
    Action.people.clear();
    Kit.people.clear();
    Kit.traffic.clear();
    const bool indoor = School.active() && !menu && Page != ENLPage::Home && bGameStarted && !meeting;
    Lessons.Draw(*this, indoor);
    BusLook.Update(Line, WorldTime, Scene.Solar, Line.state.aboard && bFirst);
    if (bSandbox && (Kit.active() || !Kit.rounds.empty()) && Line.ready()) {
        const auto& bus = Line.vehicle();
        Kit.traffic.push_back({bus.pose, bus.halfWidth(), bus.halfLength(), bus.height()});
    }
    FActorFrame{*this, menu, meeting, indoor}.Draw(Dt);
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
                if (bSandbox && (Kit.active() || !Kit.rounds.empty()))
                    Kit.traffic.push_back({A.pose, bus ? .99 : .94, bus ? 2.91 : 2.31, bus ? 2.76 : 1.45});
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
