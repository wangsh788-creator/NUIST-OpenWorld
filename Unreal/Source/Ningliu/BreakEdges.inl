// A damaged facade has a thin finish, aggregate behind it and a broken
// reveal. Build the three from the material sampled on each side of the cut.
static void BrokenEdge(FFragments& m, const FFrame& f, const FCut& e, int side) {
    const auto& b = f.Box;
    const bool top = side == 2;
    const double r0 = b.lo[top ? 0 : 1], length = b.hi[top ? 0 : 1] - r0;
    const double border = top ? b.hi[1] : (side ? b.hi[0] : b.lo[0]);
    FRandomStream rng(e.Key.index * 13 + side * 971 + 11);
    auto r = [&](double a, double end) {
        return a + (end - a) * rng.FRand();
    };
    auto point = [&](double t, double inset, double depth) {
        return top ? f.Map(t, border - inset, depth) : f.Map(border + (side ? -inset : inset), t, depth);
    };
    auto shaded = [](const FColor& tint, float light) {
        auto c = tint.ReinterpretAsLinear() * light;
        c.A = 1.0f;
        return c.ToFColor(false);
    };
    const FVector along = top ? f.Right : FVector::UpVector;
    const FVector intoGap = top ? FVector::DownVector : (side ? -f.Right : f.Right);
    const int n = FRim::Cells;
    double rip[n + 1], wear[n + 1];
    const double phase = r(0, nl::tau);
    for (int j = 0; j <= n; ++j) {
        const double t = double(j) / n;
        const double corner = top ? FMath::Pow(FMath::Abs(2.0 * t - 1.0), 7.0) : FMath::Pow(t, 8.0);
        rip[j] = r(0.033, 0.155) + 0.053 * std::sin(24.0 * t + phase) +
                 0.085 * (0.5 + 0.5 * std::cos(8.0 * t + phase)) + 0.274 * corner;
        rip[j] = FMath::Clamp(rip[j], 0.025, 0.48);
        wear[j] = FMath::Max(0.0, rip[j] - r(0.027, 0.106));
    }
    for (int i = 0; i < n; ++i) {
        const auto& sample = e.Rim.Tips[side][i];
        const bool through = e.Key.through;
        if (sample.front > 100.0)
            continue;
        const double a = r0 + length * i / n, z = a + length / n;
        const double front = sample.front - 0.007;
        const double back =
            through ? FMath::Max(front + 0.067, sample.back + 0.008) : FMath::Max(front + 0.19, 0.23);
        const bool glass = sample.nearGlass;
        const double gap = glass ? 0.67 : 1.0;
        const double left = rip[i] * gap, right = rip[i + 1] * gap;
        const auto A = point(a, left, front + 0.056), B = point(z, right, front + 0.056);
        const auto C = point(z, right * 0.71, back - 0.038), D = point(a, left * 0.71, back - 0.038);
        auto quad = [&](FProcMeshSection& g, const FVector& p, const FVector& q, const FVector& u,
                        const FVector& v, FVector out, FColor color) {
            FFragments::Tri(g, p, q, u, out, color);
            FFragments::Tri(g, p, u, v, out, color);
        };
        const FColor core = m.Paint(i % 6 == 0 ? 0x755348 : i % 3 ? 0x948f87 : 0xb7a994, float(r(0.48, 0.86)));
        const FColor torn = m.Paint(i % 4 ? 0xc0b6a7 : 0x956958, float(r(0.62, 1.07)));
        quad(m.Stone, A, B, C, D, intoGap, core);
        for (int pass = 0; pass <= (through ? 1 : 0); ++pass) {
            const bool pane = pass ? sample.farGlass : glass;
            const double depth = pass ? back : front, sign = pass ? 1.0 : -1.0;
            const FVector outside = f.Into * sign;
            const FColor tint = pass ? sample.dark : sample.light;
            auto& skin = pane ? m.Glint : m.Stone;
            const auto P = point(a, -0.006, depth), Q = point(z, -0.006, depth);
            const auto U = point(a, wear[i] * (pass ? 0.62 : 1.0) * gap, depth);
            const auto V = point(z, wear[i + 1] * (pass ? 0.62 : 1.0) * gap, depth);
            const auto H = pass ? D : A, I = pass ? C : B;
            quad(skin, P, Q, V, U, outside, shaded(tint, float(r(0.89, 1.02))));
            if (pane) {
                const FVector shard = point(r(a, z), r(0.072, 0.294), depth + sign * r(0.024, 0.151));
                FFragments::Tri(m.Glint, U, V, shard, outside, m.Paint(i % 3 ? 0x6495a9 : 0x48758b));
                FFragments::Tri(m.Glint, V, V - along * 1.06, shard, outside, m.Paint(0xdbffff));
                quad(m.Stone, U, V, I, H, outside, m.Paint(0x3a4f55));
            } else {
                quad(m.Stone, U, V, I, H, outside, torn);
                if (r(0.0, 1.0) < 0.20) {
                    const auto p = (H + I) * 0.5;
                    m.Chip(p, FQuat(FRotator(r(-15, 23), r(-75, 81), r(-58, 65))), r(0.044, 0.091),
                           r(0.034, 0.085), r(0.028, 0.079), i % 4 ? 0x958a7e : 0x8d6251);
                }
            }
            if (r(0.0, 1.0) > (pane ? 0.38 : 0.14))
                continue;
            // Tapered cracks spreading away from the opening along the face.
            const int count = pane ? 6 : 5;
            FVector prev = point(r(a, z), 0.018, depth + sign * 0.008);
            const double slope = r(-0.69, 0.69), step = pane ? r(4.0, 8.0) : r(6.0, 12.0);
            for (int j = 0; j < count; ++j) {
                const FVector next = prev + (along * (slope + r(-0.53, 0.53)) - intoGap) * step;
                const double width = (pane ? 0.48 : 0.83) * (count - j) / count;
                const FVector end = next + along * (width * 0.7);
                quad(skin, prev, next, end, prev + along * width, outside,
                     pane ? m.Paint(0xc3edf6) : shaded(tint, 0.17f));
                if (j == 2) {
                    const FVector tip = next + along * (slope < 0.0 ? -10.0 : 10.0) - intoGap * 7.0;
                    FFragments::Tri(skin, next, end, tip, outside,
                                    pane ? m.Paint(0xe5ffff) : shaded(tint, 0.3f));
                }
                prev = next;
            }
        }
    }
}
