// Access furniture shares the simulation's metre coordinates, collision
// openings and materials. Repeated sections use hardware instancing.
namespace {
struct FAccessGeometry {
    TArray<float> V, N, T;
    TArray<uint8> C;
    TArray<uint32> I;

    void Face(FVector a, FVector b, FVector c, FVector d, uint32 color) {
        const FVector normal = FVector::CrossProduct(b - a, c - a).GetSafeNormal();
        const uint32 base = C.Num() / 4;
        int corner = 0;
        const float w = float((a - b).Size() * 0.65), h = float((b - c).Size() * 0.65);
        for (const auto& p : {a, b, c, d}) {
            V.Append({float(p.X), float(p.Y), float(p.Z)});
            N.Append({float(normal.X), float(normal.Y), float(normal.Z)});
            T.Add(corner == 1 || corner == 2 ? w : 0.0f);
            T.Add(corner > 1 ? h : 0.0f);
            ++corner;
            C.Append({uint8(color >> 16), uint8(color >> 8), uint8(color), uint8(255)});
        }
        I.Append({base, base + 1, base + 2, base, base + 2, base + 3});
    }

    void Box(double x, double y, double z, double w, double h, double d, uint32 color, double tilt = 0.0) {
        const double cs = std::cos(tilt), sn = std::sin(tilt);
        FVector lo[4], hi[4];
        for (int j = 0; j < 4; ++j) {
            const double X = (j == 1 || j == 2 ? 0.5 : -0.5) * w, Z = z + (j > 1 ? 0.5 : -0.5) * d;
            lo[j] = FVector(x + cs * X + sn * h * 0.5, y + sn * X - cs * h * 0.5, Z);
            hi[j] = FVector(x + cs * X - sn * h * 0.5, y + sn * X + cs * h * 0.5, Z);
        }
        Face(lo[0], lo[1], lo[2], lo[3], color);
        Face(hi[3], hi[2], hi[1], hi[0], color);
        for (int j = 0; j < 4; ++j) {
            int k = (j + 1) % 4;
            Face(lo[j], hi[j], hi[k], lo[k], color);
        }
    }

    void Band(double x, double z, double h0, double h1, double r0, double d0, double r1, double d1,
              uint32 color, int sides = 16) {
        const auto arc = [&](double i, double h, double r, double d) {
            const auto a = i * nl::tau / sides;
            return FVector(x + r * std::sin(a), h, z - d * std::cos(a));
        };
        for (int j = 0; j < sides; ++j)
            Face(arc(j, h0, r0, d0), arc(j, h1, r1, d1), arc(j + 1, h1, r1, d1), arc(j + 1, h0, r0, d0), color);
    }

    UStaticMesh* Finish(FNLScene& scene, UMaterialInterface* mat) const {
        return MakeMesh(
            scene,
            {V.GetData(), N.GetData(), T.GetData(), C.GetData(), I.GetData(), C.Num() / 4, I.Num(), false},
            mat);
    }
};

UStaticMeshComponent* AttachAccess(FNLScene& scene, UStaticMesh* mesh, USceneComponent* parent,
                                   const FTransform& transform, UMaterialInterface* mat = nullptr,
                                   bool shadow = true) {
    auto* c = NewObject<UStaticMeshComponent>(scene.Host);
    SetupComponent(c, parent);
    c->SetStaticMesh(mesh);
    c->SetRelativeTransform(transform);
    if (mat)
        c->SetMaterial(0, mat);
    c->SetCastShadow(shadow);
    c->SetCullDistance(23000.0f);
    c->RegisterComponent();
    return c;
}

UInstancedStaticMeshComponent* RepeatAccess(FNLScene& scene, const FAccessGeometry& model, const TCHAR* kind,
                                            const TArray<FTransform>& transforms, int cutoff) {
    if (transforms.Num() == 0)
        return nullptr;
    auto* mat = scene.Material(kind);
    auto* c = NewObject<UInstancedStaticMeshComponent>(scene.Host);
    SetupComponent(c, scene.Host->GetRootComponent());
    c->SetStaticMesh(model.Finish(scene, mat));
    c->SetMaterial(0, mat);
    c->SetCullDistances(int(cutoff * 0.91), cutoff);
    c->SetCastShadow(true);
    c->AddInstances(transforms, false, false, false);
    c->RegisterComponent();
    return c;
}

void AccessFence(FNLScene& scene, const nl::City& city) {
    // Masonry plinth and granite cap, blue-green pickets, gate-side inlays.
    FAccessGeometry base, panel, pier, terminal, foundation;
    // Only extend the foot into water or earth. Tunnel caps are .45 m
    // thick and should have smooth ceilings throughout the clearance.
    base.Box(0, 0.039, 0, 3.003, 0.598, 0.263, 0xe2ebf4);
    foundation.Box(0, -0.821, 0, 3.003, 1.122, 0.263, 0xe2ebf4);
    base.Box(0, 0.10, 0, 3.004, 0.054, 0.283, 0xbdc9dc);
    panel.Box(0, 0.33, 0, 3.005, 0.034, 0.284, 0x505c61);
    panel.Box(0, 0.383, 0, 3.008, 0.075, 0.31, 0xc1bdb0);
    for (double h : {0.54, 1.61, 1.836})
        panel.Box(0, h, 0, 3.01, 0.062, 0.08, 0x234449);
    panel.Box(0, 1.884, 0, 3.01, 0.038, 0.102, 0x416364);
    for (int j = -8; j <= 8; ++j) {
        const double x = j * (3.0 / 18.0);
        panel.Box(x, 1.139, 0, 0.033, 1.43, 0.034, 0x25454b);
        if (j % 3 == 0) {
            panel.Box(x, 1.729, 0, 0.069, 0.078, 0.065, 0xb69759);
            panel.Box(x, 0.601, 0, 0.06, 0.047, 0.059, 0x446661);
        }
    }
    pier.Box(0, 0.7395, 0, 0.308, 1.999, 0.313, 0xbeb9aa);
    pier.Box(0, 1.781, 0, 0.342, 0.12, 0.342, 0xd3cfc0);
    pier.Box(0, 1.879, 0, 0.318, 0.081, 0.316, 0x455d64);
    pier.Box(0, 1.951, 0, 0.4, 0.083, 0.402, 0xe2d9c7);
    pier.Box(0, 0.27, 0, 0.37, 0.312, 0.37, 0x848889);
    pier.Box(0, 0.447, 0, 0.36, 0.043, 0.36, 0xcecabd);
    for (int side : {-1, 1}) {
        pier.Box(0, 1.095, side * 0.158, 0.197, 1.105, 0.012, 0x80837e);
        pier.Box(0, 1.091, side * 0.166, 0.164, 1.073, 0.009, 0xa6a59e);
        pier.Box(0, 1.518, side * 0.175, 0.072, 0.072, 0.013, 0xffcd77);
    }
    terminal.Box(0, 1.02, 0, 0.352, 1.987, 0.348, 0xd2c5b3);
    terminal.Box(0, 1.786, 0, 0.38, 0.044, 0.381, 0x7b6b56);
    terminal.Box(0, 1.948, 0, 0.451, 0.14, 0.444, 0xe0d6c4);
    terminal.Box(0, 1.13, 0, 0.364, 1.14, 0.361, 0x224453);
    terminal.Box(0, 1.61, 0, 0.373, 0.044, 0.372, 0xe4bf78);
    TArray<FTransform> sections, piers, ends, footings;
    for (const auto& f : city.fences) {
        const auto axis = f.b - f.a;
        const double length = axis.len();
        const FRotator rot(0.0, FMath::RadiansToDegrees(std::atan2(axis.z, axis.x)), 0.0);
        const int count = FMath::Max(1, FMath::RoundToInt(length / 3.1));
        for (int j = 0; j < count; ++j) {
            const auto p = f.a + axis * ((j + 0.5) / count);
            sections.Emplace(rot, scene.World(p, 0.0), FVector(1.0, length / (3.0 * count), 1.0));
            bool slab = false;
            for (const nl::Cut& cut : city.cuts)
                if (cut.contains(p, -2.0)) {
                    slab = true;
                    break;
                }
            if (!slab)
                footings.Add(sections.Last());
            if (j > 0 || !f.start)
                piers.Emplace(rot, scene.World(f.a + axis * (double(j) / count), 0.0));
        }
        if (f.start)
            ends.Emplace(rot, scene.World(f.a, 0.0));
        if (f.end)
            ends.Emplace(rot, scene.World(f.b, 0.0));
    }
    scene.Rails.Add(RepeatAccess(scene, base, TEXT("slabs"), sections, 66000));
    scene.Rails.Add(RepeatAccess(scene, foundation, TEXT("slabs"), footings, 52000));
    scene.Rails.Add(RepeatAccess(scene, panel, TEXT("solid"), sections, 39000));
    scene.Rails.Add(RepeatAccess(scene, pier, TEXT("solid"), piers, 54000));
    scene.Rails.Add(RepeatAccess(scene, terminal, TEXT("solid"), ends, 58000));
}

void AccessTurnstiles(FNLScene& scene, const nl::City& city) {
    FAccessGeometry cases, arrows, frame, glass, rim, signal;
    constexpr uint32 ink = 0x132a38, chrome = 0xc9d8d9;
    for (int side : {-1, 1}) {
        const double x = 1.287 * side;
        cases.Box(x, 0.088, 0, 0.74, 0.176, 1.738, 0x334a59);
        cases.Box(x, 0.544, 0, 0.685, 0.798, 1.684, 0xa5b6bc);
        cases.Box(x, 0.936, 0, 0.747, 0.186, 1.749, ink);
        cases.Box(x, 1.039, 0, 0.754, 0.068, 1.781, chrome);
        cases.Box(x, 1.082, 0, 0.70, 0.036, 1.732, 0x193442);
        for (int k : {-1, 1}) {
            cases.Box(x + 0.343 * k, 0.727, 0, 0.018, 0.045, 1.69, 0xf88730);
            cases.Box(x + 0.348 * k, 0.544, 0, 0.062, 0.823, 0.128, 0x3b5668);
            cases.Box(x, 0.522, k * 0.848, 0.582, 0.624, 0.022, 0x5a707b);
            cases.Box(x, 0.506, k * 0.862, 0.548, 0.587, 0.023, 0x95acb4);
            cases.Box(x, 0.752, k * 0.884, 0.431, 0.318, 0.053, ink);
            cases.Box(x, 0.712, k * 0.911, 0.379, 0.218, 0.013, 0x0a1c27);
            for (int i = 0; i < 4; ++i)
                cases.Box(x, 0.302 + i * 0.047, k * 0.88, 0.263, 0.018, 0.018, 0x385361);
            // Arrow on the end panel and an outlined reader target on top.
            arrows.Box(x, 0.704, k * 0.924, 0.04, 0.121, 0.014, 0x5dffbf);
            for (int s : {-1, 1}) {
                arrows.Box(x + 0.038 * s, 0.729, k * 0.924, 0.043, 0.133, 0.014, 0x5dffbf, s * 0.79);
                arrows.Box(x + 0.161 * s, 1.126, k * 0.591, 0.016, 0.012, 0.296, 0x68cce1);
                arrows.Box(x, 1.126, k * 0.591 + s * 0.144, 0.322, 0.012, 0.015, 0x68cce1);
            }
            cases.Box(x, 1.104, k * 0.586, 0.46, 0.035, 0.409, 0x07151e);
            arrows.Box(x, 1.128, k * 0.58, 0.15, 0.016, 0.083, 0x8ed7db);
            arrows.Box(x, 1.136, k * 0.58, 0.096, 0.01, 0.041, ink);
        }
    }
    // Extend from the hinge to the centre. A separate translucent panel and
    // opaque gasket keep the closed gate readable against the backlit lobby.
    frame.Box(0.016, 0.589, 0, 0.048, 0.888, 0.113, ink);
    frame.Box(0.493, 0.238, 0, 0.962, 0.089, 0.092, 0x527883);
    frame.Box(0.485, 0.95, 0, 0.95, 0.067, 0.083, 0x39616d);
    frame.Box(0.954, 0.59, 0, 0.068, 0.777, 0.077, 0x315b6a);
    frame.Box(0.485, 0.52, 0, 0.903, 0.055, 0.064, 0xa3d6d9);
    frame.Box(0.486, 0.61, 0, 0.91, 0.016, 0.064, 0xe9f3f0);
    glass.Box(0.489, 0.592, 0, 0.927, 0.707, 0.043, 0x66bdd1);
    rim.Box(0.487, 0.995, 0, 0.963, 0.046, 0.091, 0xffffff);
    rim.Box(0.965, 0.588, 0, 0.049, 0.797, 0.083, 0xffffff);
    for (int s : {-1, 1}) {
        signal.Box(0.0, 1.012, 0.91 * s, 0.265, 0.043, 0.092, 0xffffff);
        signal.Box(0.0, 1.136, 0.302 * s, 0.186, 0.025, 0.044, 0xffffff);
    }
    auto* solid = scene.Material(TEXT("solid"));
    auto* lit = scene.Material(TEXT("light"));
    auto* clear = scene.Material(TEXT("glass"), true);
    clear->SetScalarParameterValue(TEXT("Alpha"), 0.57f);
    auto* boxes = cases.Finish(scene, solid);
    auto* chevrons = arrows.Finish(scene, lit);
    auto* shutter = frame.Finish(scene, solid);
    auto* inserts = glass.Finish(scene, clear);
    auto* strips = rim.Finish(scene, lit);
    auto* status = signal.Finish(scene, lit);
    auto* root = scene.Host->GetRootComponent();
    for (const auto& gate : city.gates) {
        const FRotator direction(0.0, FMath::RadiansToDegrees(gate.out.yaw()), 0.0);
        const FTransform origin(direction, scene.World(gate.center, gate.level));
        AttachAccess(scene, boxes, root, origin);
        AttachAccess(scene, chevrons, root, origin, nullptr, false);
        for (int lane = -1; lane <= 1; ++lane) {
            auto& part = scene.FareLanes.AddDefaulted_GetRef();
            part.Width = gate.halfWidth(lane);
            auto* lamp = scene.Material(TEXT("light"), true);
            lamp->SetScalarParameterValue(TEXT("Emit"), 1.18f);
            part.Signal = lamp;
            const double u = gate.laneCenter(lane);
            for (int j = 0; j < 2; ++j) {
                const double k = j ? 1.0 : -1.0;
                const double x = u + part.Width * k;
                auto a = direction;
                if (j)
                    a.Yaw += 180.0;
                auto transform =
                    FTransform(a, scene.World(gate.at(x, 0.0), gate.level), FVector(1.0, part.Width, 1.0));
                auto* leaf = AttachAccess(scene, shutter, root, transform);
                part.Wings[j] = leaf;
                AttachAccess(scene, inserts, leaf, FTransform::Identity, clear, false);
                AttachAccess(scene, strips, leaf, FTransform::Identity, lamp, false);
                const auto marker = gate.at(lane ? x + k * 0.15 : 1.287 * k, 0.0);
                AttachAccess(scene, status, root, FTransform(direction, scene.World(marker, gate.level)), lamp,
                             false);
            }
        }
    }
}

// Pavement markings only on the broad, paved approaches. The outer stroke
// lies at the front tyre when the rider's centre reaches the stop distance.
void AccessCycleBays(FNLScene& scene, const nl::City& city) {
    FAccessGeometry paint;
    constexpr uint32 chalk = 0xece9d2, amber = 0xffbd3c;
    auto stroke = [&](double x0, double z0, double x1, double z1, double width, uint32 color) {
        const double scale = width / (2.0 * std::hypot(x1 - x0, z1 - z0));
        const FVector a(x0, 0.0, z0), b(x1, 0.0, z1);
        const FVector n((z0 - z1) * scale, 0.0, (x1 - x0) * scale);
        paint.Face(a + n, b + n, b - n, a - n, color);
    };
    stroke(-1.39, -0.93, 1.39, -0.93, 0.155, amber);
    stroke(-1.39, -0.733, 1.39, -0.733, 0.043, amber);
    for (double side : {-1.0, 1.0}) {
        stroke(1.36 * side, -0.75, 1.36 * side, -0.11, 0.064, amber);
        for (int k = 0; k < 3; ++k)
            stroke(1.36 * side, 0.19 + 0.62 * k, 1.36 * side, 0.50 + 0.62 * k, 0.057, chalk);
    }
    // Bicycle stencil on the approach side of each line.
    constexpr double r = 0.248, centre = 0.82;
    for (double x : {-0.528, 0.528})
        for (int j = 0; j < 24; ++j) {
            const double a = j * (nl::tau / 24.0), b = a + nl::tau / 24.0;
            stroke(x + std::cos(a) * r, centre + std::sin(a) * r, x + std::cos(b) * r, centre + std::sin(b) * r,
                   0.061, chalk);
        }
    stroke(-0.53, centre, -0.219, 0.34, 0.071, chalk);
    stroke(-0.53, centre, 0.016, centre, 0.066, chalk);
    stroke(0.014, centre, -0.24, 0.232, 0.068, chalk);
    stroke(-0.365, 0.236, -0.125, 0.236, 0.081, chalk);
    stroke(0.019, centre, 0.349, 0.35, 0.072, chalk);
    stroke(-0.197, 0.35, 0.357, 0.35, 0.072, chalk);
    stroke(0.532, centre, 0.275, 0.145, 0.076, chalk);
    stroke(0.254, 0.15, 0.487, 0.15, 0.068, chalk);
    TArray<FTransform> pads;
    for (const auto& post : city.guards)
        if (post.markedRoad()) {
            for (double k : {1.0, -1.0}) {
                const nl::V heading = post.out * k;
                const nl::V p = post.center - heading * post.stopLine + heading.cw() * post.cycleLane;
                const auto f = city.ground(p);
                if (f.tunnel >= 0 || f.wet || f.road < 0 || f.h > 0.14)
                    continue;
                pads.Emplace(FRotator(0.0, FMath::RadiansToDegrees(heading.yaw()), 0.0),
                             scene.World(p, f.h + 0.014));
            }
        }
    RepeatAccess(scene, paint, TEXT("solid"), pads, 12000);
}

void AccessOfficers(FNLScene& scene, const nl::City& city) {
    // Bone-local uniform fittings: service cap, badge, reflective vest,
    // shoulder microphone, belt and armband. No change to student outfits.
    constexpr uint32 navy = 0x192e49, black = 0x13232c, reflective = 0xe4f0e7, lime = 0xc5db43,
                     brass = 0xe1be72;
    FAccessGeometry cap, vest, sleeve, pad;
    cap.Band(0, 0.001, 0.145, 0.205, 0.106, 0.122, 0.112, 0.13, navy, 24);
    cap.Band(0, 0.001, 0.18, 0.19, 0.109, 0.126, 0.111, 0.129, brass, 24);
    cap.Band(0, 0.001, 0.199, 0.25, 0.113, 0.132, 0.127, 0.149, navy, 24);
    cap.Band(0, 0.001, 0.25, 0.276, 0.127, 0.149, 0.112, 0.133, 0x294766, 24);
    cap.Band(0, 0.001, 0.276, 0.292, 0.112, 0.133, 0.001, 0.001, navy, 24);
    cap.Band(0, -0.098, 0.147, 0.161, 0.096, 0.103, 0.098, 0.104, black, 20);
    cap.Band(0, -0.098, 0.161, 0.164, 0.098, 0.104, 0.001, 0.001, black, 20);
    cap.Band(0, -0.098, 0.146, 0.147, 0.001, 0.001, 0.096, 0.103, black, 20);
    cap.Box(0, 0.219, -0.145, 0.035, 0.037, 0.013, brass, 0.78);
    cap.Box(0, 0.22, -0.152, 0.024, 0.024, 0.006, 0xc1d2dd);
    for (int k : {-1, 1})
        cap.Box(0.053 * k, 0.172, -0.115, 0.035, 0.007, 0.01, brass, k * 0.64);
    vest.Band(0, 0.006, 0.063, 0.138, 0.181, 0.121, 0.171, 0.111, lime);
    vest.Band(0, 0.006, 0.137, 0.254, 0.171, 0.111, 0.177, 0.119, lime);
    vest.Band(0, 0.006, 0.254, 0.366, 0.177, 0.119, 0.196, 0.127, lime);
    vest.Band(0, 0.006, 0.366, 0.451, 0.196, 0.127, 0.205, 0.12, navy);
    vest.Band(0, 0.006, 0.129, 0.164, 0.175, 0.116, 0.176, 0.117, reflective);
    vest.Band(0, 0.006, 0.263, 0.294, 0.184, 0.125, 0.189, 0.127, reflective);
    vest.Band(0, 0.006, 0.017, 0.068, 0.192, 0.131, 0.185, 0.126, black);
    vest.Box(0, 0.04, -0.124, 0.068, 0.037, 0.016, brass);
    vest.Box(0, 0.231, -0.118, 0.018, 0.367, 0.018, navy);
    for (int k : {-1, 1}) {
        vest.Box(k * 0.127, 0.392, 0, 0.058, 0.23, 0.179, lime, 0.081 * k);
        vest.Box(k * 0.122, 0.392, 0, 0.025, 0.215, 0.191, reflective, 0.081 * k);
        vest.Box(k * 0.123, 0.219, -0.104, 0.081, 0.077, 0.035, navy);
        vest.Box(k * 0.123, 0.236, -0.123, 0.084, 0.014, 0.01, 0x4a5e6c);
        vest.Box(k * 0.173, 0.066, 0.024, 0.054, 0.103, 0.105, black);
        vest.Box(k * 0.152, 0.496, 0.009, 0.085, 0.038, 0.137, navy);
        vest.Box(k * 0.149, 0.516, 0.002, 0.013, 0.006, 0.093, brass);
    }
    vest.Box(-0.075, 0.363, -0.114, 0.072, 0.086, 0.028, black);
    vest.Box(-0.093, 0.424, -0.113, 0.012, 0.092, 0.013, black);
    for (int j = 0; j < 4; ++j)
        vest.Box(-0.075, 0.352 + j * 0.009, -0.129, 0.051, 0.004, 0.008, 0x83a6a5);
    vest.Box(0.067, 0.336, -0.122, 0.064, 0.073, 0.009, 0x163454);
    vest.Box(0.067, 0.337, -0.129, 0.049, 0.045, 0.008, brass);
    vest.Box(0.067, 0.327, -0.134, 0.046, 0.012, 0.003, reflective);
    vest.Box(0, 0.36, 0.13, 0.184, 0.075, 0.011, navy);
    for (int i : {-1, 1})
        vest.Box(i * 0.044, 0.36, 0.137, 0.025, 0.026, 0.01, reflective, 0.78);
    sleeve.Band(-0.026, 0, -0.202, -0.142, 0.076, 0.081, 0.079, 0.081, 0xa32d25);
    sleeve.Band(-0.026, 0, -0.166, -0.159, 0.077, 0.083, 0.079, 0.083, brass);
    auto* solid = scene.Material(TEXT("solid"));
    auto* hat = cap.Finish(scene, solid);
    auto* highVis = vest.Finish(scene, solid);
    auto* red = sleeve.Finish(scene, solid);
    for (int i = 0; i < 4; ++i) {
        auto& r = scene.Officers.Add_GetRef(scene.Rig(TEXT("male")));
        scene.Outfit(r, 0, 0, 0, 5, false);
        r.Color(TEXT("jacket"), scene.Color(navy));
        r.Color(TEXT("pants"), scene.Color(0x1c3046));
        r.Color(TEXT("shoes"), scene.Color(0x19232b));
        r.Color(TEXT("hair"), scene.Color(black));
        AttachAccess(scene, hat, r.Bones.FindRef(TEXT("head")), FTransform::Identity);
        AttachAccess(scene, highVis, r.Bones.FindRef(TEXT("torso")), FTransform::Identity);
        AttachAccess(scene, red, r.Bones.FindRef(TEXT("upperArmL")), FTransform::Identity);
        r.Show(false);
    }
    // Scene responders use their own pool so a call never empties a gate.
    FAccessGeometry jacket;
    jacket.Band(0, 0.006, 0.017, 0.068, 0.192, 0.131, 0.185, 0.126, black);
    jacket.Box(0, 0.04, -0.124, 0.068, 0.037, 0.018, brass);
    jacket.Box(0, 0.231, -0.115, 0.015, 0.362, 0.018, navy);
    for (int s : {-1, 1}) {
        jacket.Box(s * 0.152, 0.496, 0.009, 0.085, 0.038, 0.137, navy);
        for (int j = 0; j < 2; ++j)
            jacket.Box(s * 0.149, 0.516, -0.03 + 0.029 * j, 0.064, 0.006, 0.01, reflective);
        jacket.Box(s * 0.087, 0.342, -0.111, 0.074, 0.037, 0.027, navy);
        jacket.Box(s * 0.087, 0.347, -0.126, 0.06, 0.008, 0.005, reflective);
    }
    jacket.Box(0, 0.444, -0.123, 0.064, 0.082, 0.012, navy);
    auto* blue = jacket.Finish(scene, solid);
    for (int i = 0; i < 6; ++i) {
        const bool police = i >= 3;
        auto& r = scene.Responders.Add_GetRef(scene.Rig(TEXT("male")));
        scene.Outfit(r, 0, 0, 0, 5, false);
        r.Color(TEXT("jacket"), scene.Color(police ? 0x598dbb : navy));
        r.Color(TEXT("pants"), scene.Color(0x172b43));
        r.Color(TEXT("shoes"), scene.Color(black));
        r.Color(TEXT("hair"), scene.Color(black));
        AttachAccess(scene, hat, r.Bones.FindRef(TEXT("head")), FTransform::Identity);
        AttachAccess(scene, police ? blue : highVis, r.Bones.FindRef(TEXT("torso")), FTransform::Identity);
        if (!police)
            AttachAccess(scene, red, r.Bones.FindRef(TEXT("upperArmL")), FTransform::Identity);
        r.Show(false);
    }
    // Paint the duty box on clear ground without adding collision geometry.
    pad.Box(0, 0.003, 0, 0.938, 0.012, 0.943, 0x566469);
    for (int s : {-1, 1}) {
        pad.Box(s * 0.437, 0.014, 0, 0.035, 0.011, 0.905, 0xfad570);
        pad.Box(0, 0.014, s * 0.437, 0.89, 0.011, 0.038, 0xfad570);
    }
    for (int j = 0; j < 4; ++j)
        pad.Box(-0.3 + 0.2 * j, 0.014, 0.361, 0.121, 0.011, 0.052, reflective);
    TArray<FTransform> posts;
    for (const auto& guard : city.guards)
        posts.Emplace(FRotator(0.0, FMath::RadiansToDegrees(guard.out.yaw()), 0.0),
                      scene.World(guard.stand, city.ground(guard.stand).h + 0.008));
    RepeatAccess(scene, pad, TEXT("solid"), posts, 19000);
}
}

void FNLScene::BuildAccess(const nl::City& City) {
    AccessFence(*this, City);
    AccessTurnstiles(*this, City);
    AccessOfficers(*this, City);
    AccessCycleBays(*this, City);
    UE_LOG(LogTemp, Display, TEXT("N219 ACCESS %d fence spans %d posts %d fare lanes"), int(City.fences.size()),
           int(City.guards.size()), FareLanes.Num());
}

void FNLScene::AnimateAccess(const nl::Run& Sim, nl::Pose Focus, double Time, bool ShowGuards, int Inspection,
                             int Timing) {
    const auto& pass = Sim.metro;
    for (int i = 0; i < FareLanes.Num(); ++i) {
        auto& part = FareLanes[i];
        const bool on = pass.bank == i / 3 && pass.lane == i % 3 - 1;
        const auto& bank = Sim.city->gates[i / 3];
        const double near =
            std::max(std::abs(bank.depth(Focus.p)),
                     std::max(std::abs(bank.across(Focus.p)) - 2.4, std::abs(Focus.h - bank.level)));
        const double open = pass.express ? nl::ease((5.2 - near) / 3.7) : on ? pass.slide : 0.0;
        if (std::abs(open - part.Openness) > 0.0001) {
            for (auto* wing : part.Wings)
                wing->SetRelativeScale3D(FVector(1.0, part.Width * (1.0 - 0.961 * open), 1.0));
            part.Openness = open;
        }
        const uint32 lamp = pass.express ? (on && pass.phase == nl::MetroPass::Checking ? 0xffcf39 : 0x31ffac)
                            : !on || pass.phase == nl::MetroPass::Closing ? 0xff5644
                            : pass.phase == nl::MetroPass::Open           ? 0x31ffac
                                                                          : 0xffcf39;
        if (part.LastColor != lamp) {
            part.Signal->SetVectorParameterValue(TEXT("Tint"), Color(lamp));
            part.LastColor = lamp;
        }
    }
    const auto& city = *Sim.city;
    int used = 0;
    OfficerIds.Reset();
    if (ShowGuards)
        for (int index = 0; index < int(city.guards.size()) && used < Officers.Num(); ++index) {
            const auto& post = city.guards[index];
            const auto delta = Focus.p - post.stand;
            if (delta.size2() > 102.0 * 102.0)
                continue;
            OfficerIds.Add(index);
            auto& r = Officers[used++];
            r.Show(true);
            r.TogglePart(TEXT("bag"), false);
            r.TogglePart(TEXT("glasses"), false);
            const bool close = delta.size2() < 18.0 * 18.0 && std::abs(Focus.h) < 2.0;
            const bool timing = index == Timing && Inspection != index;
            const auto watch = Sim.watch(index);
            const double distract = timing ? watch.away : 0.0;
            const double awaySign = post.across(post.stand) < 0.0 ? -1.0 : 1.0;
            const double angle = Inspection == index ? city.inspectionAxis(post, Focus.p).yaw()
                                 : close             ? delta.yaw()
                                                     : (post.center - post.stand).yaw();
            r.Pose({post.stand, city.ground(post.stand).h + 0.026, angle + awaySign * 2.39 * distract});
            r.Walk(0.0, 0.0, Time + 0.43 * index);
            const bool cycle = Sim.driving >= 0 && Sim.cars[Sim.driving].type == nl::Type::Scooter;
            if (close && cycle && (city.checkpoint(Focus, 9.0) == index || Sim.escort == index)) {
                if (timing && distract > 0.01) {
                    r.Bone(TEXT("torso"), -0.096 * distract, 0.0, 0.241 * distract * awaySign);
                    r.Bone(TEXT("head"), -0.218 * distract, 0.0, 0.395 * distract * awaySign);
                    r.Bone(TEXT("upperArmR"), nl::mix(1.36, 0.583, distract), 0.06, 0.053);
                    r.Bone(TEXT("foreArmR"), nl::mix(1.32, 1.91, distract), 0.074, 0.53 * distract);
                    r.Bone(TEXT("upperArmL"), 0.39, 0.04, 0.04);
                    r.Bone(TEXT("foreArmL"), 1.48, -0.13, 0.31);
                } else if (Sim.escort == index && !Sim.forcing && !Sim.slipping) {
                    r.Reach(-1, FVector(30.0, -68.0, 132.0), FVector(-0.13, -0.58, -0.95));
                } else if (!Sim.slipping) {
                    r.Bone(TEXT("upperArmR"), 1.36, 0.23, -0.06);
                    r.Bone(TEXT("foreArmR"), 1.32, 0.03, Sim.forcing ? 0.23 * std::sin(Time * 12.0) : -0.08);
                    r.Bone(TEXT("upperArmL"), 0.3, 0.08, 0.03);
                    r.Bone(TEXT("foreArmL"), 1.63, 0.02, 0.57);
                }
            }
        }
    while (used < Officers.Num())
        Officers[used++].Show(false);
}
