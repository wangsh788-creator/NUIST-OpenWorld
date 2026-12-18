// Included inside NLBreak. All distances below are in metres in the
// opening frame. This renderer has no physics: City owns the changed shape.
struct FFragments {
    FProcMeshSection Stone, Glint, Mist;
    int32 Flying = 0;

    static FColor Paint(uint32 rgb, float value = 1.0f) {
        auto c = FNLScene::Color(rgb) * value;
        c.A = 1.0f;
        return c.ToFColor(false);
    }

    static void Tri(FProcMeshSection& g, FVector a, FVector b, FVector c, const FVector& outside, FColor tint) {
        auto n = FVector::CrossProduct(b - a, c - a).GetSafeNormal();
        if (n.IsNearlyZero())
            return;
        if (n.Dot(outside) < 0.0) {
            Swap(b, c);
            n = -n;
        }
        const uint32 first = g.ProcVertexBuffer.Num();
        const FVector axis = Unit(b - a, FVector::RightVector);
        FProcMeshVertex v;
        v.Normal = n;
        v.Tangent = FProcMeshTangent(axis, false);
        v.Color = tint;
        for (const auto& p : {a, b, c}) {
            v.Position = p;
            g.SectionLocalBox += p;
            g.ProcVertexBuffer.Add(v);
        }
        g.ProcIndexBuffer.Append({first, first + 2, first + 1});
    }

    void Tile(const FFrame& f, double ax, double ay, double az, double bx, double by, double bz, int normal,
              uint32 tint, float level = 1.0f) {
        const FVector a = f.Map(ax, ay, az), c = f.Map(bx, by, bz);
        const FVector b = normal == 1 ? f.Map(ax, by, az) : f.Map(bx, ay, az);
        const FVector d = c - b + a;
        const FVector n = normal == 1   ? (ax < 0.0 ? f.Right : -f.Right)
                          : normal == 2 ? (ay < 0.3 ? FVector::UpVector : FVector::DownVector)
                                        : -f.Into;
        const FColor color = Paint(tint, level);
        Tri(Stone, a, b, c, n, color);
        Tri(Stone, a, c, d, n, color);
    }

    // A chipped prism with offset ridges. The same geometry spins in the air
    // and lies flat after it lands. Avoid a separate actor for every fragment.
    void Chip(const FVector& center, const FQuat& q, double a, double b, double c, uint32 rgb,
              bool glass = false, float light = 1.0f) {
        const auto x = q.RotateVector(FVector(100.0 * a, 0, 0));
        const auto y = q.RotateVector(FVector(0, 100.0 * b, 0));
        const auto z = q.RotateVector(FVector(0, 0, 100.0 * c));
        const FVector p = center - x - y * 0.57, r = center + x * 0.76 - y, s = center + x * 0.52 + y * 0.88;
        if (glass) {
            Tri(Glint, p, r, s, z, Paint(rgb, light));
            Tri(Glint, p, s, s - y * 0.13, z, Paint(0xe2ffff, light));
            Tri(Glint, p, r, r + y * 0.056, z, Paint(0xe4fcff, light));
            return;
        }
        const FVector ring[5] = {p, r, center + x + y * 0.16 + z * 0.16, s, center - x * 0.85 + y * 0.65};
        const auto crown = center + z + x * 0.17 - y * 0.29, base = center - z * 0.75 - x * 0.1 + y * 0.24;
        for (int j = 0; j < 5; ++j) {
            const auto& u = ring[j];
            const auto& v = ring[(j + 1) % 5];
            Tri(Stone, u, v, crown, z, Paint(rgb, light * (j == 0 ? 1.15f : j == 2 ? 0.86f : 1.0f)));
            Tri(Stone, v, u, base, -z, Paint(rgb, light * 0.65f));
        }
    }

    void Shard(const FVector& p, const FQuat& q, double length, double width, double glimmer) {
        const FVector a = q.RotateVector(FVector(100.0 * length, 0.0, 0.0));
        const FVector b = q.RotateVector(FVector(0.0, 100.0 * width, 0.0));
        const FVector n = FVector::CrossProduct(a, b).GetSafeNormal();
        const FVector u = p - a * 0.9 - b, v = p + a, w = p - a * 0.24 + b;
        auto tint = Paint(0x94e3f6);
        tint.A = uint8(81 + 94 * glimmer);
        auto edge = Paint(0xecffff);
        edge.A = uint8(196 + 59 * glimmer);
        Tri(Mist, u, v, w, n, tint);
        Tri(Mist, u, v, v + b * 0.093, n, edge);
        Tri(Mist, w, v, v - b * 0.13, n, edge);
        Tri(Glint, w, u, u + a * 0.13, n, Paint(glimmer > 0.65 ? 0xe4fdff : 0x6597a9));
    }

    void Puff(const FVector& p, double w, double h, const FFrame& f, uint32 rgb, double alpha) {
        // Loose overlapping translucent wisps expand and dissolve.
        const uint32 idx = Mist.ProcVertexBuffer.Num();
        FProcMeshVertex v;
        v.Normal = -f.Into;
        v.Tangent = FProcMeshTangent(f.Right, false);
        v.Color = Paint(rgb);
        v.Color.A = uint8(255 * FMath::Clamp(alpha, 0.0, 1.0));
        v.Position = p;
        Mist.SectionLocalBox += p;
        Mist.ProcVertexBuffer.Add(v);
        v.Color.A = 0;
        for (uint32 k = 0; k < 9; ++k) {
            const double a = k * nl::tau / 9.0;
            v.Position = p + (f.Right * (w * std::cos(a)) + FVector::UpVector * (h * std::sin(a))) * 100.0;
            Mist.SectionLocalBox += v.Position;
            Mist.ProcVertexBuffer.Add(v);
            Mist.ProcIndexBuffer.Append({idx, idx + 1 + k, idx + 1 + (k + 1) % 9});
        }
    }

    UProceduralMeshComponent* Commit(FNLScene& scene, UProceduralMeshComponent* target = nullptr,
                                     bool live = false) {
        if (!target) {
            target = NewObject<UProceduralMeshComponent>(scene.Host);
            target->SetupAttachment(scene.Host->GetRootComponent());
            target->SetCanEverAffectNavigation(false);
            target->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            target->SetCastShadow(!live);
            target->SetCullDistance(live ? 9000.0f : 45000.0f);
            target->SetMaterial(0, scene.Material(TEXT("solid")));
            target->SetMaterial(1, scene.Material(TEXT("window")));
            if (live)
                target->SetMaterial(2, scene.Material(TEXT("ripple")));
        }
        Stone.bEnableCollision = false;
        Glint.bEnableCollision = false;
        Mist.bEnableCollision = false;
        target->SetProcMeshSection(0, Stone);
        target->SetProcMeshSection(1, Glint);
        if (live)
            target->SetProcMeshSection(2, Mist);
        if (!target->IsRegistered())
            target->RegisterComponent();
        target->SetVisibility(true);
        return target;
    }
};

#include "BreakEdges.inl"
#include "Arcade/Collapse.inl"

static void Rubble(FCut& e, FNLScene& scene) {
    const auto& s = e.Key;
    FFrame f(s);
    const bool tree = s.kind == Kind::Tree, rail = s.kind == Kind::Fence;
    const double w = 0.5 * s.width, h = s.height, d = s.depth;
    FRandomStream rng(s.index + 491);
    auto r = [&](double a, double b) {
        return a + (b - a) * rng.FRand();
    };
    FFragments m;
    if (s.form == Site::Collapse) {
        Collapse(m, e, f, false);
        e.Ruins = m.Commit(scene);
        return;
    }
    if (tree) {
        // Soil mound, torn root fibres and pale splinters around the hinge.
        for (int i = 0; i < 32; ++i) {
            const double angle = r(0.0, nl::tau), l = r(0.04, 0.64);
            const double height = i < 15 ? r(0.12, 0.32) : r(0.014, 0.055);
            m.Chip(f.Map(std::cos(angle) * l, 0.42 * height, std::sin(angle) * l),
                   FQuat(FRotator(r(-24, 24), r(0, 360), r(-23, 23))), i < 15 ? 0.14 : 0.17, r(0.025, 0.078),
                   height,
                   i < 15  ? 0x74503a
                   : i % 3 ? 0xdfbb87
                           : 0xd9c7a9);
        }
    } else if (!rail) {
        if (!s.through) {
            // Recess with visible returns, skirting, panel joints, floor
            // and dark soffit. The back plane matches the collision volume.
            m.Tile(f, -w - 0.025, 0.005, d, w + 0.025, h + 0.03, d, 3, 0x41464a);
            m.Tile(f, -w - 0.028, h, -0.018, w + 0.028, h, d + 0.03, 2, 0x4a4f53);
            m.Tile(f, -w - 0.028, 0.012, 0.025, w + 0.028, 0.012, d + 0.03, 2, 0x6a6966);
            for (int i = 0; i < 7; ++i) {
                const double a = -w + i * 2.0 * w / 7.0, b = a + 2.0 * w / 7.0 - 0.016;
                for (int j = 0; j < 5; ++j) {
                    const double y = 0.018 + j * (h - 0.018) / 5.0;
                    m.Tile(f, a, y, d - 0.018, b, y + (h - 0.018) / 5.0 - 0.012, d - 0.018, 3, 0x686460,
                           float(r(0.6, 0.92)));
                }
            }
            m.Tile(f, -w, 0.02, d - 0.042, w, 0.204, d - 0.042, 3, 0x363837);
            m.Tile(f, -w, h - 0.245, d - 0.042, w, h, d - 0.042, 3, 0x3f4448);
            for (double x : {-w, w}) {
                m.Tile(f, x, 0.012, -0.018, x, h + 0.03, d, 1, 0x817a71);
                m.Tile(f, x * 0.996, 0.042, 0.06, x * 0.996, 0.247, d, 1, 0x444647);
                for (int j = 0; j < 6; ++j) {
                    const double z = j * d / 6.0;
                    m.Tile(f, x * 0.997, 0.253, z, x * 0.997, h - 0.022, z + d / 6.0 - 0.016, 1, 0x827d76,
                           float(1.0 - 0.082 * j));
                }
            }
        }
        for (int side = 0; side < 3; ++side)
            BrokenEdge(m, f, e, side);
    }
    if (!tree && !s.raised) {
        for (int i = 0; i < (rail ? 38 : 98); ++i) {
            const bool bank = i % 3 != 0;
            const double x = bank ? (i % 2 ? -1.0 : 1.0) * (w - r(-0.17, 0.63)) : r(-w, w);
            const double z = r(-1.4, FMath::Min(d + 1.0, 1.6));
            const double length = r(0.055, 0.235) * (bank ? 1.0 : 0.56), height = length * r(0.24, 0.74);
            m.Chip(f.Map(x, height * 0.54, z), FQuat(FRotator(r(-16, 16), r(0, 360), r(-11, 11))), length,
                   r(0.043, 0.154), height,
                   rail         ? (i % 2 ? 0x274454 : 0xe0dbcf)
                   : i % 6 == 3 ? 0x915c44
                   : i % 3      ? 0xcabfb2
                                : 0x928a82);
        }
        if (e.GlassArea > 0.005) {
            for (int i = 0; i < 80; ++i)
                m.Chip(f.Map(r(-w - 0.22, w + 0.22), r(0.017, 0.053), r(-1.83, 1.6)),
                       FQuat(FRotator(r(-12, 12), r(0, 360), r(-18, 18))), r(0.028, 0.137), r(0.028, 0.077),
                       0.004, i % 2 ? 0x9dbfcd : 0xbcdce1, true);
        }
    }
    e.Ruins = m.Commit(scene);
}

static void Airborne(FFragments& m, const FCut& e, double wet) {
    const auto& s = e.Key;
    FFrame f(s);
    const bool tree = s.kind == Kind::Tree, rail = s.kind == Kind::Fence;
    FRandomStream rng(s.index + 2831);
    auto r = [&](double a, double b) {
        return a + (b - a) * rng.FRand();
    };
    if (s.form == Site::Collapse)
        Collapse(m, e, f, true);
    const double thrust = FMath::Clamp(s.speed / 16.0, 0.58, 1.6);
    const int n = tree ? 92 : rail ? 42 : 76, glass = e.GlassArea > 0.005 ? 82 : 0;
    for (int i = 0; i < n + glass; ++i) {
        const bool pane = i >= n, leaf = tree && i >= 34;
        const double start = leaf ? r(0.63, 0.98) : r(0.0, 0.116);
        const double u = e.Time - start;
        const double length = pane   ? r(0.038, 0.182)
                              : leaf ? r(0.036, 0.098)
                              : tree ? r(0.038, 0.167)
                                     : r(0.037, 0.153);
        const double thick = (pane || leaf) ? 0.003 : tree ? r(0.009, 0.032) : length * 0.62;
        const double x0 = r(-0.49, 0.49) * (leaf ? 3.2 : s.width),
                     z0 = leaf ? r(0.39, 1.27) * s.depth : r(-0.03, 0.11);
        const double h0 = leaf                                       ? r(0.31, 1.8)
                          : tree                                     ? r(0.08, 0.63)
                          : pane && e.Rim.PaneFloor < e.Rim.PaneHead ? r(e.Rim.PaneFloor, e.Rim.PaneHead)
                                                                     : r(0.24, s.height);
        const double vx = r(-2.73, 2.73) * thrust, vz = r(-2.96, 3.58) * thrust;
        const double vy = leaf ? r(0.32, 2.2) : r(-0.6, 2.93) * thrust;
        const double grav = leaf ? 3.2 : 9.81, dt = FMath::Max(0.0, u);
        const double floor = s.raised ? 0.05 - s.base : 0;
        const double touch = (vy + FMath::Sqrt(FMath::Max(0.0,
            vy * vy + 2.0 * grav * (h0 - thick - floor)))) / grav;
        const double bounce = FMath::Max(0.0, dt - touch);
        const double after = (touch * grav - vy) * (leaf ? 0.06 : pane ? 0.32 : 0.212);
        const double y = dt < touch ? h0 + vy * dt - 0.5 * grav * dt * dt
                                    : floor + thick + after * bounce - 0.5 * grav * bounce * bounce;
        const double t = FMath::Min(dt, touch) + 0.43 * bounce;
        const double x = x0 + vx * t * (leaf ? 0.39 : 1.0) + (leaf ? 0.29 * FMath::Sin(t * 6.8 + i) : 0.0);
        const double z = z0 + vz * t * (leaf ? 0.29 : 1.0);
        const FQuat q(FRotator(r(0, 359) + r(-500, 642) * dt, r(0, 359) + r(-613, 710) * dt,
                               r(0, 359) + r(-796, 892) * dt));
        if (u < 0 || y < floor || bounce > 2.0 * after / grav + 0.11 || u > 2.3)
            continue;
        const double k = FMath::Clamp((2.0 * after / grav + 0.11 - bounce) / 0.124, 0.001, 1.0);
        const uint32 rgb = leaf    ? (i % 2 ? 0x7e9541 : 0x4f7a31)
                           : tree  ? 0xcfa774
                           : pane  ? (i % 3 ? 0x9ed3df : 0xd9f8ff)
                           : rail  ? (i % 2 ? 0x244154 : 0xacb9bf)
                           : i % 3 ? 0xbeb7a9
                                   : 0x97705a;
        const auto center = f.Map(x, FMath::Max(floor + 0.011, y), z);
        if (pane)
            m.Shard(center, q, k * length, k * length * 0.61, 0.5 + 0.5 * FMath::Cos(i + 13.0 * t));
        else
            m.Chip(center, q, k * length, k * length * (tree ? 0.31 : 0.71), k * thick, rgb);
        ++m.Flying;
    }
    if (wet > 0.82)
        return;
    for (int i = 0; i < (tree ? 18 : 48); ++i) {
        const double a = tree && i > 5 ? 0.71 : r(0.0, 0.22), duration = r(0.33, 0.87);
        const double x = r(-0.48, 0.48) * s.width, z = tree && i > 5 ? 0.65 * s.depth : r(-0.76, 0.24);
        const double y = r(0.12, tree ? 0.31 : s.height * 0.5), lift = r(0.45, 1.34), side = r(-1.22, 1.22);
        const double t = (e.Time - a) / duration;
        if (t < 0.0 || t > 1.0)
            continue;
        const double w = 0.18 + 0.97 * std::sqrt(t);
        const double fade = (1.0 - wet) * 0.33 * std::sin(std::sqrt(t) * 0.5 * nl::tau);
        m.Puff(f.Map(x + side * t, y + lift * t, z - 0.65 * t), w, 0.77 * w, f, tree ? 0xae9578 : 0xc6b9a8,
               fade);
        ++m.Flying;
    }
}
