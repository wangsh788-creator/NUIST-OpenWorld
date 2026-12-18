static Pt Position(nl::Pose at) {
    return FNLScene::World(at) * .01;
}

static void Cloud(Mesh& m, Pt p, const FQuat& eye, double r, double alpha, uint32 colour) {
    if (r < .01 || alpha < .001)
        return;
    auto& part = m.Part[Mesh::Mist];
    const uint32 start = uint32(part.ProcVertexBuffer.Num());
    FProcMeshVertex v;
    v.Color = FNLScene::Color(colour).ToFColor(false);
    v.Color.A = uint8(nl::clamp(alpha, 0, 1) * 255);
    v.Normal = eye.RotateVector(-X);
    v.Tangent = FProcMeshTangent(eye.RotateVector(Y), false);
    v.Position = p * 100;
    part.ProcVertexBuffer.Add(v);
    part.SectionLocalBox += v.Position;
    v.Color.A = 0;
    for (int j = 0; j < 10; ++j) {
        double a = j * nl::tau / 10;
        v.Position = (p + eye.RotateVector((Y * std::cos(a) + Z * std::sin(a)) * r)) * 100;
        part.ProcVertexBuffer.Add(v);
        part.SectionLocalBox += v.Position;
        part.ProcIndexBuffer.Append({start, start + 1 + uint32(j), start + 1 + uint32((j + 1) % 10)});
    }
}

static void DrawEffects(Mesh& m, const nl::FreeKit& kit, Pt eye, const FQuat& camera, Pt muzzle, Pt aim,
                        bool armed) {
    for (const auto& kite : kit.kites) {
        if (kite.down > 0)
            continue;
        const Pt q = Position(kite.position(kit.clock));
        const double a = kit.clock * 4 + kite.phase;
        m.finish = Mesh::Enamel;
        m.frame(q, FQuat(Z, kite.anchor.ang));
        m.rod({-.15, 0, 0}, {.15, 0, 0}, .59, Ink, 18);
        for (double sign : {-1., 1.}) {
            m.block({0, sign * .711, .137}, {.21, .575, .139}, Blue);
            m.rod({0, sign * .92, .14}, {0, sign * .92, .254}, .187, Edge);
            m.block({0, sign * .92, .286}, {.627, .048, .031}, Snow, {0, a * 420 * sign, 0});
            m.rod({.161 * sign, 0, 0}, {.185 * sign, 0, 0}, .418, Orange, 16);
            m.rod({.185 * sign, 0, 0}, {.196 * sign, 0, 0}, .317, Ink, 16);
            m.finish = Mesh::Lamp;
            m.rod({.196 * sign, 0, 0}, {.209 * sign, 0, 0}, .183, Orange, 12);
            m.finish = Mesh::Enamel;
        }
        m.finish = Mesh::Lamp;
        for (int j = 0; j < 12; ++j) {
            const double t = a + j * nl::tau / 12;
            m.rod({0, .697 * std::cos(t), .697 * std::sin(t)},
                  {0, .697 * std::cos(t + .392), .697 * std::sin(t + .392)}, .023, Pool, 5);
        }
        m.frame();
    }
    m.finish = Mesh::Lamp;
    if (kit.flash > 0 && armed) {
        const double w = (kit.tank() ? .73 : kit.heli() ? .40 : .106) * kit.flash / .072;
        m.rod(muzzle - aim * w * .2, muzzle + aim * w * 2.28, w * .42, 0xffc047, 8, w * .09);
        for (int j = 0; j < 6; ++j) {
            const double t = nl::tau * j / 6 + kit.clock * 3.5;
            Pt end = aim * .89 + camera.RotateVector(Y * std::cos(t) + Z * std::sin(t)) * .84;
            m.rod(muzzle + aim * .015, muzzle + end * w, .187 * w, j % 2 ? Orange : Snow, 4, 0);
        }
        Cloud(m, muzzle, camera, w * 2.5, .52, 0xff952c);
    }
    for (const auto& round : kit.rounds) {
        const Pt p = Position(round.at);
        const Pt f = Pt(-round.velocity.z, round.velocity.x, round.rise).GetSafeNormal();
        m.finish = Mesh::Metal;
        m.rod(p - f * .56, p, .089, Iron, 8, .031);
        m.finish = Mesh::Lamp;
        m.rod(p - f * .44, p - f * 1.34, .111, 0xff9822, 7, .015);
        m.rod(p - f * .52, p - f * 1.10, .116, 0xffefbe, 7, .054);
        const double len = FMath::Min(24., (p - Position(round.origin)).Size());
        for (int k = 0; k < 27; ++k) {
            const double u = k / 27.;
            const Pt at = p - f * (len * u + .75) + Z * (.39 * u * u);
            Cloud(m, at, camera, .23 + u * .71, .48 * (1 - u), k < 3 ? 0xffcf80 : 0xcaccbd);
        }
    }
    for (const auto& b : kit.bursts) {
        using Burst = nl::Burst;
        m.finish = Mesh::Lamp;
        const Pt p = Position(b.at);
        const double age = b.age, t = age / b.duration;
        const double d = (eye - p).Size();
        if (b.kind == Burst::Trace) {
            const Pt end = Position(b.end);
            const Pt a = armed ? muzzle : p;
            m.rod(a + (end - a) * (t * .93), end, .0085 * (1 - t), 0xffd165, 4, .024 * (1 - t));
            continue;
        }
        if (b.kind == Burst::Ring) {
            const auto n = FNLScene::World(b.end.p, 0).GetSafeNormal();
            m.finish = Mesh::Enamel;
            m.rod(p + n * .001, p + n * .022, .065, Ink, 8, .039);
            continue;
        }
        const bool boom = b.kind == Burst::Fireball, pop = b.kind == Burst::Pop;
        const double w = b.size;
        FRandomStream rng(uint32(b.seed + 697));
        const int count = boom ? 44 : pop ? 27 : 12;
        for (int j = 0; j < count; ++j) {
            const double a = nl::tau * rng.FRand(), z = rng.FRand() * 1.66 - .45;
            const Pt v = Pt(std::cos(a), std::sin(a), z).GetSafeNormal() * ((boom  ? 8.4
                                                                             : pop ? 6.0
                                                                                   : 3.25) *
                                                                            (.31 + rng.FRand()));
            const Pt at = p + v * age - Z * (4.92 * age * age);
            if (t < .58 && d < 245) {
                m.finish = Mesh::Lamp;
                m.rod(at, at + v * .035, (boom ? .037 : .021) * (1 - t),
                      pop     ? Pool
                      : j % 2 ? Orange
                              : 0xffdd8b,
                      4, 0);
            }
        }
        if (boom) {
            const double strength = 1 - nl::ease(t / .53);
            for (int j = 0; j < 15; ++j) {
                double a = nl::tau * j / 15;
                const double reach = .268 + 1.28 * rng.FRand();
                Pt delta = (Y * std::cos(a) + X * std::sin(a) + Z * (rng.FRand() * .96 + .04)) * reach * w;
                const Pt q = p + delta * (.5 + 1.98 * std::sqrt(t)) + Z * (1.14 * age);
                double size = (.53 + .57 * rng.FRand()) * w * strength;
                if (size > .055) {
                    m.finish = Mesh::Lamp;
                    m.ball(q, Pt(size, size, size * 1.12), j % 3 ? 0xff7625 : 0xffc33a, 7, 4);
                }
                Cloud(m, q + Z * (t * 1.8), camera, w * (1.33 + 3.21 * t), .68 * nl::ease(t * 6) * (1 - t),
                      j % 3 ? 0x5b5758 : 0xb5a488);
            }
            if (t < .31) {
                m.finish = Mesh::Lamp;
                m.ball(p, Pt(1.26, 1.26, 1.61) * strength * w, 0xffefbb);
                Cloud(m, p, camera, w * 5.5 * strength, .99 * strength, 0xffb45a);
            }
        } else
            Cloud(m, p, camera, (pop ? 1.52 : .41) + t * .72, .53 * (1 - t), pop ? Pool : 0xffb24a);
    }
}
