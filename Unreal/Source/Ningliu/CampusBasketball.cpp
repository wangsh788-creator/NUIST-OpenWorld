#include "NingliuMode.h"
#include "ProceduralMeshComponent.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace {
using FCourt = nl::CourtPlay;
using FStage = nl::CourtPlay::Phase;

// A single reusable leather shell. Extra rows follow the channels so a
// black seam remains sharp even in the close over-the-shoulder view.
void Leather(FProcMeshSection& mesh) {
    constexpr int slices = 36, bands = 9;
    mesh.ProcVertexBuffer.Reserve(5200);
    mesh.ProcIndexBuffer.Reserve(30000);
    TArray<double> longitudes;
    for (int k = 0; k < 2; ++k) {
        const double a = nl::halfTurn * k;
        longitudes.Append({a, a + 0.030, a + 0.047, a + 0.063});
        for (int j = 1; j < slices; ++j)
            longitudes.Add(a + nl::halfTurn * j / slices);
        longitudes.Append({a + nl::halfTurn - 0.063, a + nl::halfTurn - 0.047, a + nl::halfTurn - 0.030});
    }
    int rows = 0;
    for (int i = 0; i < longitudes.Num(); ++i) {
        const double u = longitudes[i], arc = 0.521 + 0.227 * std::cos(2.0 * u);
        const double edges[] = {-nl::tau * 0.25, -arc, 0.0, arc, nl::tau * 0.25};
        TArray<double, TInlineAllocator<64>> latitudes;
        for (int k = 0; k < 4; ++k) {
            const double a = edges[k], b = edges[k + 1];
            latitudes.Add(a);
            if (k) {
                latitudes.Add(a + 0.029);
                latitudes.Add(a + 0.045);
                latitudes.Add(a + 0.064);
            }
            const double lo = a + (k ? 0.064 : 0.0), hi = b - (k < 3 ? 0.064 : 0.0);
            for (int j = 1; j < bands; ++j)
                latitudes.Add(nl::mix(lo, hi, double(j) / bands));
            if (k < 3) {
                latitudes.Add(b - 0.064);
                latitudes.Add(b - 0.045);
                latitudes.Add(b - 0.029);
            }
        }
        latitudes.Add(edges[4]);
        rows = latitudes.Num();
        for (const double v : latitudes) {
            const double s = std::sin(v), c = std::cos(v);
            const FVector n(c * std::cos(u), c * std::sin(u), s);
            const double dist = std::min({std::abs(n.Y), std::abs(v), std::abs(std::abs(v) - arc)});
            const double seam = 1.0 - nl::ease((dist - 0.028) / 0.016);
            const double groove = 1.0 - nl::ease((dist - 0.019) / 0.044);
            const double grain = std::sin(1733.0 * n.X + 453.0 * n.Y) * std::cos(303.0 * s - 911.0 * n.Y);
            const bool dark = (std::abs(v) > arc) != (n.Y * s > 0.0);
            const FLinearColor leather = FNLScene::Color(dark ? 0xe56826 : 0xf78032);
            const float variation = float(0.985 + 0.052 * grain - 0.21 * groove);
            auto shade = FMath::Lerp(leather * variation, FNLScene::Color(0x281c17), float(seam));
            shade.A = 1.0f;
            FProcMeshVertex vert;
            vert.Position = n * (FCourt::radius * 100.0 - 0.099 * groove + 0.006 * grain);
            vert.Normal = n;
            vert.Tangent = FProcMeshTangent(FVector(-std::sin(u), std::cos(u), 0.0), false);
            vert.UV0 = FVector2D(u / nl::tau, v / nl::halfTurn + 0.5);
            vert.Color = shade.ToFColor(false);
            mesh.SectionLocalBox += vert.Position;
            mesh.ProcVertexBuffer.Add(vert);
        }
    }
    for (int i = 0; i < longitudes.Num(); ++i)
        for (int j = 0; j < rows - 1; ++j) {
            const uint32 a = uint32(i * rows + j), b = uint32(((i + 1) % longitudes.Num()) * rows + j);
            if (j)
                mesh.ProcIndexBuffer.Append({a, a + 1, b});
            if (j < rows - 2)
                mesh.ProcIndexBuffer.Append({a + 1, b + 1, b});
        }
}

UProceduralMeshComponent* BallPart(AActor* owner, USceneComponent* parent) {
    auto* part = NewObject<UProceduralMeshComponent>(owner);
    part->SetupAttachment(parent);
    part->SetCanEverAffectNavigation(false);
    part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    part->SetGenerateOverlapEvents(false);
    return part;
}

#include "CourtScore.inl"

UProceduralMeshComponent* BuildBall(FNLScene& scene) {
    auto* ball = BallPart(scene.Host, scene.Host->GetRootComponent());
    FProcMeshSection leather;
    leather.bEnableCollision = false;
    Leather(leather);
    ball->SetProcMeshSection(0, leather);
    auto* skin = scene.Material(TEXT("solid"), true);
    skin->SetScalarParameterValue(TEXT("Roughness"), 0.72f);
    skin->SetScalarParameterValue(TEXT("Specular"), 0.29f);
    skin->SetScalarParameterValue(TEXT("Emit"), 0.063f);
    ball->SetMaterial(0, skin);
    ball->SetCastShadow(true);
    ball->RegisterComponent();

    // The hall's overhead lamps do not cast dynamic shadows. A soft contact
    // patch on the plank tops makes height and the bounce readable at night.
    auto* shadow = BallPart(scene.Host, ball);
    shadow->SetAbsolute(true, true, true);
    shadow->SetCastShadow(false);
    FProcMeshSection patch;
    patch.bEnableCollision = false;
    constexpr int count = 28;
    constexpr double radius[] = {0.0, 5.0, 10.0, 16.0, 21.0};
    constexpr uint8 alpha[] = {128, 110, 67, 21, 0};
    for (int k = 0; k < 5; ++k)
        for (int i = 0; i < (k ? count : 1); ++i) {
            const double a = nl::tau * i / count;
            FProcMeshVertex v;
            v.Position = FVector(radius[k] * std::cos(a), radius[k] * std::sin(a), 0.0);
            v.Normal = FVector::UpVector;
            v.Tangent = FProcMeshTangent(FVector::ForwardVector, false);
            v.Color = FColor(7, 5, 4, alpha[k]);
            patch.SectionLocalBox += v.Position;
            patch.ProcVertexBuffer.Add(v);
            if (k) {
                const uint32 p = uint32(1 + (k - 1) * count + i),
                             q = uint32(1 + (k - 1) * count + (i + 1) % count);
                if (k == 1)
                    patch.ProcIndexBuffer.Append({0u, q, p});
                else
                    patch.ProcIndexBuffer.Append({p - count, q - count, p, p, q - count, q});
            }
        }
    shadow->SetProcMeshSection(0, patch);
    shadow->SetMaterial(0, scene.Material(TEXT("ripple")));
    shadow->RegisterComponent();
    return ball;
}

void PoseShooter(FNLRig& body, const FCourt& court, const nl::Run& sim) {
    nl::Pose feet = sim.player;
    feet.ang = court.yaw;
    const double m = court.scale(), set = court.set(), extend = court.extension(), bend = court.bend();
    const double speed = nl::clamp(sim.motion / 2.8, 0.0, 1.0);
    const bool moving = !court.planted() && speed > 0.05;
    const double weight = moving ? speed : 0.0;
    const double facing = sim.walking.unit().dot(nl::front(feet.ang));
    const double across = sim.walking.unit().dot(nl::right(feet.ang));
    body.Pose(feet, 0.0, 0.0, court.lift());
    body.Offset(TEXT("torso"), FVector::ZeroVector);
    body.Bone(TEXT("torso"), -0.044 - 0.141 * set + 0.184 * extend - 0.061 * weight, 0.029 * set, -0.092 * set);
    const double watch = court.phase == FStage::Flight ? 1.0 - nl::ease((court.age - 0.45) / 1.09) : 0.0;
    body.Bone(TEXT("head"), 0.124 + 0.232 * set - 0.118 * extend + 0.168 * watch, -0.03 * set, 0.074 * set);
    for (const int side : {-1, 1}) {
        const bool left = side < 0;
        const double stride = std::sin(sim.cadence) * weight * side;
        const double step = 0.37 * stride * facing;
        const double heel = 0.39 * std::max(0.0, -std::cos(sim.cadence) * side) * weight;
        body.Bone(left ? TEXT("thighL") : TEXT("thighR"), bend + step + 0.09 * heel,
                  -0.073 * side + 0.34 * stride * across);
        body.Bone(left ? TEXT("shinL") : TEXT("shinR"), -2.0 * bend - heel);
        body.Bone(left ? TEXT("footL") : TEXT("footR"), bend - 0.72 * step + 0.6 * heel - 0.14 * extend, 0.0,
                  side * 0.131);
    }
    // The shooting hand moves underneath the ball. The guide hand comes
    // away before release instead of stretching an elbow through the mesh.
    const auto hand = court.carry();
    const FVector center(hand.x * 100.0, hand.y * 100.0, hand.h * 100.0);
    const double raised = std::max(set, extend);
    const double follow = court.phase == FStage::Flight ? nl::ease(court.age / 0.135) * extend : 0.0;
    const FVector cradle = center + FVector(-3.0 - 3.9 * raised, 13.1 - 8.3 * raised, -3.8 - 6.7 * raised);
    const FVector release = FVector(45.0, 13.0, 176.0) * m;
    const FVector push = FVector(32.6, 38.5, std::max(91.0, hand.h * 100.0 / m + 14.1)) * m;
    const auto shooting = FMath::Lerp(cradle, release, follow);
    body.Reach(1, FMath::Lerp(shooting, push, court.dribble), FVector(0.06 + 0.79 * raised, 0.41, -0.95));
    const FVector guide = center + FVector(-2.3, -13.9, -3.2);
    const FVector relax = FVector(36.0, -22.0, 169.0 - 31.0 * follow) * m;
    const auto support = FMath::Lerp(guide, relax, nl::ease((extend - 0.38) / 0.62));
    const auto balance = FVector(19.0 - 10.0 * std::sin(sim.cadence), -31.0, 87.0) * m;
    body.Reach(-1, FMath::Lerp(support, balance, court.dribble), FVector(0.18, -0.58, -0.96));
}
}

void ANingliuMode::ToggleCourt() {
    bCourtTap = bCourtHeld = false;
    bViewSet = false;
    if (Court.active()) {
        Court.stop();
        ViewPitch = -0.173;
        Note(FString::Printf(TEXT("投篮结束   ·   %d 投 %d 中    %d 分    最长连中 %d 球"), Court.attempts,
                             Court.made, Court.points, Court.best),
             3.1);
        return;
    }
    if (!Sim || bRide || Flight.flying || Sim->driving >= 0 || School.active() ||
        !nl::CourtPlay::available(Sim->player)) {
        Note(TEXT("走进任意篮球场，按 H 开始投篮。"), 2.4);
        return;
    }
    if (!Sim->onFloor) {
        Note(TEXT("落地后按 H 开始投篮。"), 1.5);
        return;
    }
    if (!LeavePosture())
        return;
    bFirst = false;
    ViewPitch = 0.0;
    ViewIdle = 0.0;
    ToastTime = 0.0;
    ViewYaw = nl::CourtPlay::faceBasket(Sim->player, ViewYaw);
    Sim->player.ang = ViewYaw;
    Court.begin(Sim->player, ViewYaw, Person.Gender == 1);
}

void ANingliuMode::CourtTick(double Dt, nl::Commands& cmd) {
    if (!Court.active())
        return;
    if (!Sim || bRide || Flight.flying || Sim->driving >= 0 || School.active() || Sim->inWater) {
        Court.stop();
        bViewSet = false;
        return;
    }
    if (!Court.within(Sim->player)) {
        ToggleCourt();
        return;
    }
    bFirst = false;
    ViewPitch = nl::clamp(ViewPitch, -0.47, 0.43);
    if (Court.ready() && Court.aligned && ViewIdle > 0.18 && Sim->motion > 0.17) {
        const double look = FCourt::faceBasket(Sim->player, ViewYaw);
        const double delta = nl::turn(look - ViewYaw);
        if (std::abs(delta) < 0.42)
            ViewYaw = nl::turn(ViewYaw + delta * (1.0 - std::exp(-Dt * 8.5)));
    }
    const int shotsBefore = Court.attempts, madeBefore = Court.made;
    Court.step(Dt, Sim->player, ViewYaw, bCourtHeld, bCourtTap, Sim->motion);
    Journal.court(shotsBefore, madeBefore, Court.attempts, Court.made, CurrentTime(), JournalLive());
    if (!Court.outdoors() && (shotsBefore != Court.attempts || madeBefore != Court.made)) {
        const auto event =
            Contacts.courtStep(shotsBefore, madeBefore, Court.attempts, Court.made, ContactContext());
        if (nl::CampusContacts::changed(event)) {
            ContactEventNotice(1, event);
            ContactSave();
        }
    }
    bCourtTap = false;
    cmd.jump = cmd.brake = false;
    cmd.view = ViewYaw;
    if (Court.planted()) {
        cmd.steer = cmd.throttle = 0.0;
        Sim->walking = {};
    } else if (!cmd.sprint) {
        cmd.steer *= 0.83;
        cmd.throttle *= 0.83;
    }
    cmd.sprint = false;
    if (Court.inHands())
        Sim->player.ang = Court.yaw;
    if (Court.sound.level > 0.0)
        Scene.Sound(TEXT("bounce"), 0.55 * Court.sound.level * SoundVolume, Court.sound.pitch);
    if (Court.sound.swish)
        Scene.Sound(TEXT("swish"), 0.71 * SoundVolume);
}

void ANingliuMode::DrawCourt() {
    if (bGameStarted && Sim)
        DrawScore(Scene, CourtDisplay, DisplayedScore, Court, CurrentTime(), Sim->focus().p);
    const bool visible = Court.active() && bGameStarted && Sim && !bRide && !Flight.flying &&
                         Sim->driving < 0 && Page != ENLPage::Photo && Page != ENLPage::Home &&
                         Page != ENLPage::Profile;
    if (!visible) {
        if (CourtBall && CourtBall->IsVisible())
            CourtBall->SetVisibility(false, true);
        return;
    }
    if (!CourtBall)
        CourtBall = BuildBall(Scene);
    if (!CourtBall->IsVisible())
        CourtBall->SetVisibility(true, true);
    auto& player = People[Person.Gender];
    player.TogglePart(TEXT("bag"), false);
    PoseShooter(player, Court, *Sim);
    const auto& ball = Court.ball;
    auto center = Court.world(ball.p);
    // Movement is integrated after CourtTick. Draw the carry position in the
    // final avatar frame, avoiding a one-frame gap between palm and leather.
    if (Court.inHands()) {
        const auto h = Court.carry();
        center.p = Sim->player.p + nl::front(Court.yaw) * h.x + nl::right(Court.yaw) * h.y;
        center.h = Sim->player.h + Court.lift() + h.h;
    }
    const auto q = ball.rotation;
    const auto skew = nl::right(-Court.angle()) * q.x + nl::front(-Court.angle()) * q.y;
    // The map-to-engine conversion includes a reflection. The rotation
    // vector is axial, so reverse it when changing handedness.
    const FQuat spin(skew.z, -skew.x, -q.h, ball.scalar);
    const FQuat grip = FRotator(18.0, FMath::RadiansToDegrees(Court.yaw) + 29.0, -33.0).Quaternion();
    CourtBall->SetWorldLocationAndRotation(FNLScene::World(center), spin * grip);
    if (auto* shadow = CourtBall->GetChildComponent(0)) {
        const double over = center.h - FCourt::deck - Court.offsetH();
        const double size = nl::clamp(0.66 + 0.28 * over, 0.65, 2.4);
        const double z = Court.outdoors() ? FCourt::deck + Court.offsetH() + 0.031
                                          : (nl::hall::relative(center.p).size2() < 3.21 ? 0.101 : 0.083);
        shadow->SetWorldLocation(FNLScene::World(center.p, z));
        shadow->SetWorldScale3D(FVector(size, size, 1.0));
    }
}

bool ANingliuMode::CourtCamera(double Dt) {
    if (!Court.active() || !Sim || Page == ENLPage::Photo || !bGameStarted)
        return false;
    const auto at = Sim->player;
    const auto f = nl::front(ViewYaw), r = f.cw();
    const double follow = Court.tracking();
    const bool flying = Court.phase == FStage::Flight;
    const double gathered = Court.set();
    const double distance = 3.93 - 0.85 * gathered;
    const auto ring = Court.world(FCourt::hoop(Court.end));
    const auto shot = ring.p - at.p;
    const double travel = std::max(0.0, shot.len() - 1.93) * 0.87;
    // Move past the shooting shoulder on the way up, then return to playing
    // distance on the pass. Point at the actual rebound even on a miss.
    const auto slide = shot.unit() * (travel * follow);
    const auto target = at.p + slide;
    const auto eye = target - f * distance + r * (0.93 + 0.87 * follow);
    const double height = at.h + 1.68 + 0.14 * gathered + 0.91 * follow;
    const nl::Pose anchor{target, at.h + 1.64, 0.0};
    const double fraction = City.cameraFraction(anchor, {eye, height, 0.0}, 0.11);
    FVector desired = FNLScene::World(target + (eye - target) * fraction, nl::mix(anchor.h, height, fraction));
    if (bViewSet && fraction > 0.99 && FVector::DistSquared(desired, SmoothEye) < 325.0 * 325.0)
        desired = FMath::Lerp(SmoothEye, desired, 1.0 - std::exp(-Dt * 22.0));
    SmoothEye = desired;
    bViewSet = true;
    const double pitch =
        -0.044 + 0.079 * gathered + ViewPitch * 0.26 + (flying ? 0.146 * nl::ease(Court.age / 0.31) : 0.0);
    const FVector base = FNLScene::World(f * 7.0 - r * 0.61, std::tan(pitch) * 7.0).GetSafeNormal();
    const double watch = flying ? nl::ease(Court.age / 0.51) : follow;
    auto ball = Court.world(Court.ball.p);
    const double mix = Court.award ? 0.43 : 0.74;
    const FVector focus = FMath::Lerp(FNLScene::World(ring), FNLScene::World(ball), mix);
    const FVector direct = (focus - desired).GetSafeNormal();
    const double blend = watch * nl::ease((FVector::DotProduct(base, direct) + 0.2) / 0.46);
    const auto direction = FMath::Lerp(base, direct, blend).GetSafeNormal();
    int32 width = 1600, heightPixels = 900;
    if (PC())
        PC()->GetViewportSize(width, heightPixels);
    const double aspect = nl::clamp(double(width) / std::max(1, heightPixels), 1.25, 2.46);
    const double horizontal =
        FMath::RadiansToDegrees(2.0 * std::atan(aspect * (0.423 - 0.042 * gathered - 0.104 * follow)));
    Scene.View(desired, desired + direction * 1000.0, std::max(55.0, horizontal));
    return true;
}

#include "FieldSports.inl"
