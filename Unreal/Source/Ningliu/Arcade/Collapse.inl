// Both passes use the same seed. The slabs settle exactly where their
// persistent rubble will be when the three-second transient is retired.
static void Collapse(FFragments& m, const FCut& e, const FFrame& f, bool live) {
    const auto& s = e.Key;
    FRandomStream random(s.index * 29 + 391);
    auto r = [&](double a, double b) {
        return a + (b - a) * random.FRand();
    };
    const double w = s.width * .5, depth = s.depth;
    const int count = FMath::Clamp(int(s.width * depth * .79), 150, 900);
    for (int i = 0; i < count; ++i) {
        const double x = r(-w, w), z = r(.1, depth);
        const double edge = FMath::Min(w - FMath::Abs(x), FMath::Min(z, depth - z));
        const double a = r(.27, 1.58), b = r(.15, .73), c = r(.085, .29);
        const double bank = (1 - std::exp(-edge * .88)) * (.65 + .35 * std::cos(x * .60 + z * .42));
        const double y = c * .46 + r(.0, .47) * bank;
        const double yaw = r(0, 360);
        const double wait = r(0, .23) + z / depth * .22;
        const double h = r(.78, FMath::Max(1.0, s.height - 4.9));
        const double fall = FMath::Clamp(std::sqrt(h / 9.81), .38, 1.84);
        const double t = nl::clamp((e.Time - wait) / fall, 0, 1);
        const double k = live ? 1.0 - t * t : 0.0;
        const double dx = r(-1.5, 1.5), dz = r(-1.1, 1.1);
        const double pitch = r(-21, 21), roll = r(-20, 20);
        const auto tint = i % 5 == 0   ? 0x744b3c
                          : i % 7 == 1 ? 0x455861
                          : i % 3 == 0 ? 0xb3a593
                          : i % 3 == 1 ? 0x8e8780
                                       : 0x716e69;
        // The low pile stays walkable. The tumbling portion is retired once
        // it meets the pile, without spawning hundreds of physics actors.
        if (live && (k <= 0.0 || i % 3 != 0))
            continue;
        const auto p = f.Map(x + k * dx, y + h * k, z + k * dz);
        const auto rot = FQuat(FRotator(pitch + k * (i % 2 ? 97 : -175), yaw, roll + k * 94));
        m.Chip(p, rot, a, b, c, tint);
        if (live)
            ++m.Flying;
    }
    if (!live)
        return;
    for (int i = 0; i < 88; ++i) {
        const double t = (e.Time - r(.06, .97)) / 1.92;
        const double x = r(-w, w), z = r(-1.8, depth), drift = r(-3.0, 3.0);
        if (t < 0 || t >= 1)
            continue;
        const double size = .78 + 4.1 * std::sqrt(t);
        const auto p = f.Map(x + t * drift, .38 + t * 3.8, z - t * 3.0);
        m.Puff(p, size, size * .82, f, 0xc8b59f, .69 * std::sin(t * nl::halfTurn));
        ++m.Flying;
    }
}
