#include "KitView.h"
#include "NingliuMode.h"
#include "KitMesh.h"
#include "Camera/CameraActor.h"

namespace kitart {
#include "Tracks.inl"
#include "Airframe.inl"
#include "Handheld.inl"
#include "Pyro.inl"

static void Show(UProceduralMeshComponent* part, Pt origin, FQuat rotation) {
    if (!part)
        return;
    part->SetWorldLocationAndRotation(origin, rotation);
    if (!part->IsVisible())
        part->SetVisibility(true);
}

static void Hide(UProceduralMeshComponent* part) {
    if (part && part->IsVisible())
        part->SetVisibility(false);
}
} // namespace kitart

void FNLKitView::Rebuild(FNLScene& scene, nl::Gear gear) {
    using namespace kitart;
    Built = gear;
    for (auto* mesh : {Body, Top, Nose, GearL, GearR})
        Hide(mesh);
    if (gear == nl::Gear::Empty)
        return;
    Mesh body, upper, front;
    if (gear == nl::Gear::Tank) {
        TankHull(body);
        Turret(upper);
        Cannon(front);
    } else if (gear == nl::Gear::Heli) {
        Airframe(body);
        Rotor(upper, false);
        Rotor(front, true);
    } else {
        Handheld(body, gear);
        body.commit(scene, Body, false);
        return;
    }
    body.commit(scene, Body);
    upper.commit(scene, Top);
    front.commit(scene, Nose);
}

void FNLKitView::Draw(ANingliuMode& mode) {
    using namespace kitart;
    auto& kit = mode.Kit;
    auto& scene = mode.Scene;
    const bool live = mode.bSandbox && mode.bGameStarted && mode.Sim && scene.Camera &&
                      mode.Page != ENLPage::Home && mode.Page != ENLPage::Profile;
    const auto gear = live ? kit.gear : nl::Gear::Empty;
    if (gear != Built)
        Rebuild(scene, gear);
    if (!live || (!kit.active() && kit.bursts.empty() && kit.rounds.empty())) {
        Hide(Fx);
        return;
    }
    const auto& p = mode.Sim->player;
    const auto& drive = kit.rig;
    const Pt origin = FNLScene::World(p);
    const FQuat hull = FQuat(Z, p.ang) * FQuat(Y, -drive.pitch) * FQuat(X, -drive.roll);
    const bool photo = mode.Page == ENLPage::Photo;
    const Pt eye = scene.Camera->GetActorLocation();
    const FQuat view = scene.Camera->GetActorQuat();
    Pt muzzle = eye;
    Pt direction = view.RotateVector(X);
    if (kit.mounted()) {
        const bool hide =
            !photo && (kit.scope || kit.zoom > .78 ||
                       ((eye - origin).SizeSquared2D() < FMath::Square(kit.heli() ? 530.0 : 350.0) &&
                        eye.Z - origin.Z < 427.0));
        if (hide) {
            for (auto* part : {Body, Top, Nose, GearL, GearR})
                Hide(part);
        } else {
            Show(Body, origin, hull);
            if (kit.heli()) {
                Show(Top, origin + hull.RotateVector(Z * 296), hull * FQuat(Z, drive.rotor));
                Show(Nose, origin + hull.RotateVector(Pt(-501, 21, 201)),
                     hull * FQuat(X, -nl::tau * .25) * FQuat(Z, -drive.rotor * 3.37));
            } else {
                const FQuat turret(Z, drive.turret);
                const Pt axis = origin + Z * 194;
                const FQuat barrel = turret * FQuat(Y, -drive.elevation);
                direction = barrel.RotateVector(X);
                const Pt base = axis + turret.RotateVector(X * 109) - direction * (kit.recoil * 28);
                Show(Top, axis, turret);
                Show(Nose, base, barrel);
                muzzle = base + direction * 326;
                auto track = [&](UProceduralMeshComponent*& mesh, double sign, double phase, double& last) {
                    if (!mesh || std::abs(phase - last) > .001) {
                        Mesh belt;
                        Tread(belt, sign, phase);
                        belt.commit(scene, mesh);
                        last = phase;
                    }
                    Show(mesh, origin, hull);
                };
                track(GearL, -1, drive.left, LeftPhase);
                track(GearR, 1, drive.right, RightPhase);
            }
        }
        if (kit.heli())
            muzzle = origin + hull.RotateVector(Pt(122, kit.fired % 2 ? -171 : 171, 119));
    } else if (gear != nl::Gear::Empty && !photo) {
        const bool launcher = gear == nl::Gear::Launcher;
        const bool pistol = gear == nl::Gear::Pistol;
        const double loading = kit.reload > 0 ? std::sin(nl::halfTurn * kit.reload / kit.spec().reload) : 0;
        const double movement = nl::clamp(mode.Sim->motion * .29, 0, 1);
        const double sway = movement * std::sin(mode.Sim->cadence * 2.0);
        const double aim = kit.zoom;
        const double y = nl::mix(launcher ? 28.8 : pistol ? 15.1 : 18.6, launcher ? 5.8 : 0.0, aim);
        const double down = nl::mix(launcher ? 23.4
                                    : pistol ? 15.8
                                             : 18.6,
                                    launcher ? 19.0
                                    : pistol ? 9.6
                                             : 12.4,
                                    aim);
        const Pt relative(-kit.recoil * 5.26 + 1.31, y + .84 * sway * (1 - aim) + 4 * loading,
                          -down + (.58 * std::cos(kit.clock * 3.0) + sway) * (1 - aim) - 9.7 * loading);
        const FQuat q = view * FQuat(Z, -.077 * (1 - aim)) * FQuat(Y, -kit.recoil * .071 + loading * .29) *
                        FQuat(X, loading * .67 + .017 * sway);
        const Pt grip = eye + view.RotateVector(relative);
        Show(Body, grip, q);
        direction = q.RotateVector(X);
        muzzle = grip + direction * (pistol ? 61.6 : launcher ? 117.0 : 91.8);
    } else {
        Hide(Body);
    }
    if (kit.kites.empty() && kit.rounds.empty() && kit.bursts.empty() && kit.flash <= 0) {
        Hide(Fx);
        return;
    }
    Mesh m;
    DrawEffects(m, kit, eye * .01, view, muzzle * .01, direction, !photo && !(kit.mounted() && kit.scope));
    m.commit(scene, Fx, false);
    Show(Fx, Pt::ZeroVector, FQuat::Identity);
}
