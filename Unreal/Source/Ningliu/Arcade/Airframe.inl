static void Airframe(Mesh& m) {
    auto tail = Mesh::section(-5.03, 1.86, .127, .154);
    auto boom = Mesh::section(-1.54, 1.51, .436, .43);
    auto door = Mesh::section(-.96, 1.33, 1.01, .96, .40);
    auto cabin = Mesh::section(.68, 1.31, 1.118, 1.031, .46);
    auto glass = Mesh::section(1.81, 1.163, .924, .81, .42);
    auto nose = Mesh::section(2.48, .96, .56, .43, .77);
    m.skin(tail, boom, 0xeedfc7, Orange, true);
    m.skin(boom, door, Orange, Orange, true);
    m.skin(door, cabin, Blue, Snow, true);
    m.finish = Mesh::Glass;
    m.skin(cabin, glass, 0x17415b, 0x356282);
    m.skin(glass, nose, 0x183b56, 0x376789, true);
    m.finish = Mesh::Enamel;
    m.skin(Mesh::section(.69, .72, 1.019, .37), Mesh::section(1.86, .75, .88, .337), Blue, Orange, true);
    m.skin(Mesh::section(1.83, .75, .88, .348), Mesh::section(2.47, .883, .57, .31), Blue, Orange, true);
    m.rod({.68, 0, 2.36}, {1.81, 0, 1.99}, .05, Edge);
    m.rod({1.81, 0, 1.99}, {2.49, 0, 1.39}, .048, Ink);
    m.rod({2.49, 0, 1.39}, {2.49, 0, 1.08}, .04, Ink);
    m.block({-4.99, 0, 2.38}, {.62, .16, 1.585}, Blue, {21, 0, 0});
    m.block({-5.21, 0, 3.064}, {.636, .178, .231}, Orange, {21, 0, 0});
    m.block({-4.65, 0, 1.46}, {.449, .136, 1.29}, Ink, {21, 0, 0});
    m.block({-3.89, 0, 1.81}, {.48, 2.274, .108}, Blue, {5, 0, 0});
    m.block({-3.92, 0, 1.81}, {.145, 2.312, .111}, Orange, {5, 0, 0});
    for (int i = 0; i < 3; ++i)
        m.block({-4.56 + i * .172, 0, 1.826 - i * .018}, {.096, .391 + i * .041, .367 + i * .028}, Ink,
                {14, 0, 0});
    m.block({-.126, 0, 2.289}, {1.538, 1.339, .357}, Snow);
    m.rod({0, 0, 2.4}, {0, 0, 2.68}, .369, Ink, 15, .226);
    m.rod({0, 0, 2.57}, {0, 0, 2.952}, .143, Iron, 14);
    m.rod({0, 0, 2.84}, {0, 0, 3.068}, .298, Blue, 14, .227);
    for (double sign : {-1., 1.}) {
        Pt side = Y * sign;
        auto i = sign > 0 ? 3 : 6;
        auto j = sign > 0 ? 4 : 5;
        m.finish = Mesh::Enamel;
        m.rod(cabin.p[i], glass.p[i], .046, Ink);
        m.rod(glass.p[i], nose.p[i], .046, Ink);
        m.rod(cabin.p[j], glass.p[j], .047, Snow);
        m.rod(glass.p[j], nose.p[j], .048, Snow);
        m.rod(glass.p[i], glass.p[j], .041, Edge);
        m.rod(glass.p[i], glass.p[sign > 0 ? 2 : 7], .05, Ink);
        m.rod(cabin.p[i], cabin.p[sign > 0 ? 2 : 7], .068, Snow);
        m.rod(cabin.p[i], cabin.p[j], .051, Snow);
        m.block({-.196, sign * 1.047, 1.374}, {1.37, .093, 1.18}, Ink, {0, sign * 3.8, 0});
        m.finish = Mesh::Glass;
        for (double x : {-.495, .129})
            m.block({x, sign * (1.129 + .066 * x), 1.527}, {.568, .051, .62}, 0x345f75, {0, sign * 3.8, 0});
        m.finish = Mesh::Enamel;
        m.block({-.167, sign * 1.112, .984}, {1.343, .088, .391}, Blue, {0, sign * 3.8, 0});
        m.block({-.165, sign * 1.178, 1.107}, {1.36, .03, .093}, Orange, {0, sign * 3.8, 0});
        m.block({-.52, sign * 1.179, .966}, {.24, .037, .051}, Snow);
        m.unitNumber({-.02 - sign * .14, sign * 1.19, .947}, sign, .076, Snow);
        m.rod({-.898, sign * 1.02, 1.88}, {-.898, sign * .87, .62}, .055, Snow);
        m.rod({.648, sign * 1.126, 1.89}, {.65, sign * .926, .484}, .046, Snow);
        m.rod({-1.45, .56 * sign, 1.994}, {.668, .56 * sign, 2.131}, .294, Blue, 12, .322);
        m.rod({-1.537, .56 * sign, 1.99}, {-1.354, .56 * sign, 1.997}, .269, Iron, 12);
        m.rod({-1.576, .56 * sign, 1.99}, {-1.53, .56 * sign, 1.99}, .211, Ink, 12);
        for (int k = 0; k < 6; ++k)
            m.block({-.749 + k * .112, .838 * sign, 2.043 + k * .007}, {.062, .036, .253}, Edge, {-19, 0, 0});
        m.finish = Mesh::Metal;
        m.rod({-1.814, sign * 1.109, .118}, {1.794, sign * 1.109, .118}, .092, Edge);
        m.rod({1.794, sign * 1.109, .118}, {2.073, sign * 1.109, .293}, .092, Edge, 10, .076);
        for (double x : {-.91, 1.086}) {
            m.rod({x, .616 * sign, .704}, {x - .165, 1.109 * sign, .121}, .081, Iron);
            m.rod({x - .27, 1.109 * sign, .117}, {x - .014, 1.109 * sign, .117}, .099, Orange);
        }
        m.finish = Mesh::Enamel;
        m.block({.12, sign * 1.35, 1.021}, {.79, 1.12, .117}, Edge);
        const Pt pod = side * 1.711 + Z * 1.171;
        m.rod(pod - X * .66, pod + X * .95, .32, Ink, 14);
        m.rod(pod - X * .49, pod - X * .35, .328, Orange, 14);
        m.rod(pod + X * .931, pod + X * .976, .281, Iron, 14);
        for (int k = 0; k < 6; ++k) {
            Pt point = pod + Y * (.165 * std::cos(k * nl::tau / 6)) + Z * (.165 * std::sin(k * nl::tau / 6));
            m.rod(point + X * .968, point + X * .983, .067, Rubber, 8);
        }
        m.finish = Mesh::Lamp;
        m.ball(pod - X * .685, Pt(.071, .094, .095), sign > 0 ? Pool : Red);
        m.ball({-3.896, sign * 1.182, 1.83}, Pt(.07, .06, .07), sign > 0 ? Pool : Red);
    }
    m.finish = Mesh::Metal;
    m.ball({2.06, 0, .547}, {.251, .229, .221}, Ink);
    m.finish = Mesh::Lamp;
    m.ball({2.255, 0, .528}, {.064, .137, .117}, 0xfff1c7);
    m.ball({-5.30, 0, 3.25}, {.069, .079, .074}, Red);
}

static void Rotor(Mesh& m, bool tail) {
    const double size = tail ? .858 : 4.934;
    const int blades = tail ? 3 : 4;
    for (int i = 0; i < blades; ++i) {
        m.frame(Pt::ZeroVector, FQuat(Z, i * nl::tau / blades));
        const double w = tail ? .115 : .246, h = tail ? .034 : .051;
        m.rod({0, 0, 0}, {size * .252, 0, 0}, h * 1.247, Iron, 8, h * .741);
        m.block({size * .558, 0, 0}, {size * .809, w, h}, Ink, {0, 0, 6});
        m.block({size * .874, 0, 0}, {size * .067, w + .005, h + .003}, Orange, {0, 0, 6});
        m.block({size * .963, 0, 0}, {size * .072, w + .007, h + .004}, Snow, {0, 0, 6});
        if (!tail) {
            m.block({1.334, 0, 0}, {.213, .249, .062}, Iron, {0, 0, 6});
            m.rod({.16, .09, -.25}, {.851, .109, 0}, .039, Edge, 7);
        }
    }
    m.frame();
    m.rod({0, 0, -.095}, {0, 0, .10}, tail ? .108 : .21, Iron, 12);
}
