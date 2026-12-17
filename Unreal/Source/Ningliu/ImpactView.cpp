#include "ImpactView.h"
#include "NingliuMode.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/Actor.h"

namespace {
using Kind = nl::ImpactKind;
constexpr double End = 2.5;

bool metal(Kind kind) {
    return kind == Kind::Vehicle || kind == Kind::Pole || kind == Kind::Fence;
}
}

double FNLImpactView::compress() const {
    // Peak, overshoot and settle. The visual suspension never feeds back
    // into simulation and cannot make the collision fire again.
    if (!active() || age > 0.68)
        return 0.0;
    return strength * (nl::ease(age / 0.076) * nl::ease((0.274 - age) / 0.198) -
                       0.29 * nl::ease((age - 0.202) / 0.121) * nl::ease((0.602 - age) / 0.279));
}

void FNLImpactView::reset() {
    hit = {};
    age = 10.0;
    strength = lockout = side = front = 0.0;
    vehicle = -1;
    if (Particles && Particles->IsVisible())
        Particles->SetVisibility(false, true);
}

void FNLImpactView::step(ANingliuMode& game, double dt) {
    const auto& sim = *game.Sim;
    if (game.bRide || game.Flight.flying || game.School.active() || game.Record.pending() ||
        game.Bikes.toss.active() || sim.inWater || game.Court.active()) {
        reset();
        return;
    }
    if (active() && (vehicle != sim.driving || (hit.point - sim.focus().p).size2() > 22.0 * 22.0))
        reset();
    age += dt;
    lockout = std::max(0.0, lockout - dt);
    const auto& event = sim.contact;
    if (event.kind == Kind::None)
        return;
    const bool walker = sim.driving < 0, bike = !walker && sim.cars[sim.driving].type == nl::Type::Scooter;
    const double limit = walker ? 1.66 : bike ? 1.89 : 2.37;
    const bool scrape = event.scrape > 3.05 && event.speed > 0.68;
    if (event.speed < limit && !scrape)
        return;
    // A run of adjacent contacts is a single event. Permit a distinctly
    // stronger second contact, e.g. a slide along a wall into a corner.
    if (lockout > 0.0 && event.speed < hit.speed * 1.52 + 1.0)
        return;
    hit = event;
    vehicle = sim.driving;
    age = 0.0;
    lockout = scrape ? 0.42 : 0.295;
    const auto& pose = sim.focus();
    front = -hit.normal.dot(nl::front(pose.ang));
    side = -hit.normal.dot(nl::right(pose.ang));
    floor = pose.h + 0.023;
    strength = nl::clamp((event.speed - 0.62) / (walker ? 5.71 : bike ? 8.92 : 13.4), 0.065, 1.0);
    const double pitch = (walker ? 1.18
                          : bike ? 1.028
                                 : 0.894) +
                         0.055 * std::sin(game.WorldTime * 21.0) - 0.117 * strength;
    if (event.speed >= limit && event.broken < 0) {
        const TCHAR* sample = hit.kind == Kind::Tree ? TEXT("timber")
                              : metal(hit.kind)      ? TEXT("panel")
                                                     : TEXT("masonry");
        const double volume = (walker ? 0.55 : bike ? 0.83 : 0.96) * (0.19 + 0.8 * strength) * game.SoundVolume;
        game.Scene.Sound(sample, volume, pitch);
        if (bike && strength > 0.38 && hit.kind != Kind::Pole)
            game.Scene.Sound(TEXT("latch"), 0.226 * strength * game.SoundVolume, 1.18);
    }
    if (scrape)
        game.Scene.Sound(TEXT("scuff"), (0.11 + 0.36 * nl::ease((event.scrape - 3.0) / 9.0)) * game.SoundVolume,
                         pitch);
}

void FNLImpactView::rock(const nl::Vehicle& car, double& pitch, double& roll) const {
    const double k = compress();
    if (!k)
        return;
    const bool bike = car.type == nl::Type::Scooter;
    pitch -= front * k * (bike ? 0.051 : car.type == nl::Type::Shuttle ? 0.014 : 0.029);
    roll += side * k * (bike ? 0.119 : 0.035);
}

void FNLImpactView::brace(FNLRig& rig, nl::Pose pose) const {
    if (!active() || vehicle >= 0 || age > 0.59 || strength < 0.12)
        return;
    const double contact = nl::ease(age / 0.076) * nl::ease((0.584 - age) / 0.418);
    const double k = strength * contact, move = compress();
    const double bend = k * 0.423;
    rig.Pose(pose, 0.0, 0.0, -0.823 * (1.0 - std::cos(bend)));
    rig.Bone(TEXT("torso"), -0.04 + move * 0.256 * front - 0.207 * k, -0.226 * side * move, -0.047 * side * k);
    rig.Bone(TEXT("head"), -0.231 * move * front + 0.041, 0.17 * move * side);
    for (int s : {-1, 1}) {
        rig.Bone(s < 0 ? TEXT("thighL") : TEXT("thighR"), bend + s * 0.213 * k, -0.073 * s);
        rig.Bone(s < 0 ? TEXT("shinL") : TEXT("shinR"), -2.0 * bend);
        rig.Bone(s < 0 ? TEXT("footL") : TEXT("footR"), bend - s * 0.213 * k);
        const double ahead = std::max(0.0, front);
        // Palms meet the obstacle on the near side only, with elbows bent.
        const double nearSide = nl::clamp(0.75 * side * s + 0.68 * ahead + 0.29, 0.0, 1.0);
        const double upper = 1.04 * nearSide + 0.42, lower = 1.53 - 0.27 * nearSide;
        rig.Bone(s < 0 ? TEXT("upperArmL") : TEXT("upperArmR"), upper * k, -s * (0.09 + 0.491 * k));
        rig.Bone(s < 0 ? TEXT("foreArmL") : TEXT("foreArmR"), 0.15 + lower * k);
    }
}

void FNLImpactView::lens(FVector& eye, FVector& aim, double& fov, double& roll, bool first) const {
    if (!active() || age > 0.465 || strength < 0.19)
        return;
    const double k = compress(), v = first ? 0.55 : 1.0;
    const double echo = std::sin(46.0 * age) * strength * std::exp(-age * 8.8);
    const auto lateral = FVector::CrossProduct(FVector::UpVector, (aim - eye).GetSafeNormal()).GetSafeNormal();
    const double d = (aim - eye).Size();
    aim += (lateral * (-side * k * 0.028) + FVector::UpVector * (-0.021 * k + 0.014 * echo)) * (v * d);
    fov += v * (1.86 * k + 0.68 * echo);
    roll += v * (1.67 * side * k + echo * 0.61);
}

void FNLImpactView::animate(ANingliuMode& game) {
    // A tiny, pooled, depth-tested mesh. Each particle is evaluated in
    // world space at its absolute age, so it stays behind when we reverse.
    auto hide = [&]() {
        if (Particles && Particles->IsVisible())
            Particles->SetVisibility(false, true);
    };
    if (!active() || game.bRide || game.Flight.flying || game.Record.inside() || game.School.active() ||
        game.Page == ENLPage::Home || game.Page == ENLPage::Profile || strength < 0.155) {
        hide();
        return;
    }
    const bool tree = hit.kind == Kind::Tree;
    const bool metalHit = metal(hit.kind);
    const double rain = nl::ease((game.Weather - 0.38) / 0.41);
    const double amount = game.Scene.Solar * 0.75 + 0.25;
    if (!tree && age > 0.72) {
        hide();
        return;
    }
    const auto base = FNLScene::World(hit.point, hit.height);
    const auto n = FNLScene::World(hit.normal, 0.0) * 0.01;
    const auto across = FVector::CrossProduct(FVector::UpVector, n);
    const auto dir = (game.SmoothEye - base).GetSafeNormal();
    auto horizontal = FVector::CrossProduct(FVector::UpVector, dir).GetSafeNormal();
    if (horizontal.IsNearlyZero())
        horizontal = across;
    const auto vertical = FVector::CrossProduct(dir, horizontal).GetSafeNormal();
    FProcMeshSection mesh;
    mesh.bEnableCollision = false;
    mesh.ProcVertexBuffer.Reserve(400);
    mesh.ProcIndexBuffer.Reserve(1000);
    const double ground = (floor - hit.height) * 100.0;
    FRandomStream stream(219 + FMath::FloorToInt(hit.point.x * 10.0) + FMath::FloorToInt(hit.point.z * 7.0));
    auto rnd = [&]() {
        return double(stream.GetFraction());
    };
    auto particle = [&](FVector p, FVector u, FVector v, uint32 rgb, double opacity, bool diffuse = false) {
        if (opacity <= 0.012)
            return;
        const auto first = uint32(mesh.ProcVertexBuffer.Num());
        const auto color = FNLScene::Color(rgb) * amount;
        auto add = [&](FVector loc, double k) {
            FProcMeshVertex vertex;
            vertex.Position = loc;
            vertex.Normal = dir;
            vertex.Tangent = FProcMeshTangent(horizontal, false);
            vertex.Color = color.ToFColor(false);
            vertex.Color.A = uint8(nl::clamp(255.0 * k, 0.0, 255.0));
            mesh.SectionLocalBox += loc;
            mesh.ProcVertexBuffer.Add(vertex);
        };
        add(p, opacity);
        const int count = diffuse ? 8 : 6;
        for (int i = 0; i < count; ++i) {
            const double angle = i * nl::tau / count;
            add(p + u * std::cos(angle) + v * std::sin(angle), diffuse ? 0.0 : opacity * 0.86);
            mesh.ProcIndexBuffer.Append({first, first + 1 + uint32(i), first + 1 + uint32((i + 1) % count)});
        }
    };
    // Dry masonry leaves a short dust puff. In a shower the tyre throws
    // water instead. There is no generic smoke plume on a wet surface.
    if (age < 0.53 && !metalHit && rain < 0.9) {
        const double blend = nl::ease((0.53 - age) / 0.42) * nl::ease(age / 0.035) * strength;
        for (int i = 0; i < 8; i++) {
            const double dx = (rnd() - 0.5) * (29.0 + 137.0 * age);
            const double distance = 7.0 + rnd() * 9.0 + age * (16.0 + rnd() * 47.0);
            const double radius = (8.0 + rnd() * 15.0) * (0.58 + age * 1.81);
            const auto p = across * dx + n * distance + FVector::UpVector * ((rnd() - 0.5) * 21.0 + age * 38.0);
            particle(p, horizontal * radius, vertical * (radius * 0.82), tree ? 0xa8916a : 0xc9bdab,
                     0.26 * blend * (1.0 - rain), true);
        }
    }
    if (age < 0.72) {
        const int bits = int((vehicle < 0 ? 8.0 : 25.0) * strength);
        for (int i = 0; i < bits; i++) {
            const double speed = 63.0 + rnd() * 137.0;
            const double dx = (rnd() - 0.5) * 236.0, dy = 24.0 + rnd() * 117.0;
            const double size = 0.78 + rnd() * 1.5;
            const double z = (rain > 0.73 ? ground + 3.0 : 0.0) + speed * age - 490.5 * age * age;
            if (z < ground)
                continue;
            const auto p = across * (dx * age) + n * (3.0 + dy * age) + FVector::UpVector * z;
            const auto vector =
                (across * dx + n * dy + FVector::UpVector * (speed - 981.0 * age)).GetSafeNormal();
            particle(p, vector * (size * 1.4), horizontal * (size * 0.6),
                     rain > 0.73 ? 0xd9e7ed
                     : metalHit  ? 0xa6a6a8
                     : tree      ? 0x927044
                                 : 0x9c9382,
                     nl::ease((0.72 - age) / 0.22) * (rain > 0.73 ? 0.45 : 0.82));
        }
    }
    if (tree && strength > 0.27) {
        const int leaves = int(21.0 * strength);
        for (int j = 0; j < leaves; j++) {
            const double t = age - rnd() * 0.31, phase = rnd() * nl::tau;
            const double spread = rnd() * 1.58 - 0.79, height = 212.0 + rnd() * 148.0;
            const double flutter = 7.0 + rnd() * 8.0, size = 4.7 + rnd() * 5.6;
            const uint32 colors[] = {0x617939, 0x9ea541, 0x94a951, 0x86933b};
            if (t < 0.0)
                continue;
            // Linear air resistance produces a finite leaf terminal speed.
            const double fallen = 199.0 * (t - (1.0 - std::exp(-4.93 * t)) / 4.93);
            const double z = ground + std::max(1.4, height - fallen);
            const double fallTime = std::min(t, height / 199.0 + 0.20);
            const auto p =
                across * (spread * (65.0 + 58.0 * fallTime) + std::sin(flutter * fallTime + phase) * 13.0) +
                n * (20.0 + std::cos(phase) * 28.0 + fallTime * 41.0) + FVector::UpVector * z;
            const double theta = 4.2 * fallTime + phase;
            const auto u = horizontal * std::cos(theta) + vertical * std::sin(theta);
            const auto v = horizontal * std::sin(theta) - vertical * std::cos(theta);
            particle(p, u * size, v * (0.43 * size * std::cos(flutter * fallTime)), colors[j % 4],
                     nl::ease((End - age) / 0.57));
        }
    }
    if (!mesh.ProcIndexBuffer.Num()) {
        hide();
        return;
    }
    if (!Particles) {
        Particles = NewObject<UProceduralMeshComponent>(game.Scene.Host);
        Particles->SetupAttachment(game.Scene.Host->GetRootComponent());
        Particles->SetCanEverAffectNavigation(false);
        Particles->SetGenerateOverlapEvents(false);
        Particles->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Particles->SetCastShadow(false);
        Particles->SetMaterial(0, game.Scene.Material(TEXT("ripple")));
        Particles->RegisterComponent();
    }
    Particles->SetWorldLocation(base);
    Particles->SetProcMeshSection(0, mesh);
    if (!Particles->IsVisible())
        Particles->SetVisibility(true, true);
}
