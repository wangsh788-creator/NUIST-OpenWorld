// The hull, turret and recoil sleeve have different pivots. The undercarriage
// is symmetrical, with a return run above the road wheels on either side.
static void TankHull(Mesh& m) {
    constexpr uint32 hull = 0x3c6661, trim = 0x87aa98;
    m.skin(Mesh::section(-2.68, .93, 1.10, .47), Mesh::section(1.96, .91, 1.22, .55), Pine, hull, true);
    m.skin(Mesh::section(1.94, .91, 1.22, .55), Mesh::section(2.94, .96, 1.10, .16), hull, trim, true);
    m.rod({0, 0, 1.31}, {0, 0, 1.57}, 1.14, Ink, 24);
    m.rod({0, 0, 1.48}, {0, 0, 1.58}, 1.07, Iron, 24);
    m.block({-2.03, 0, 1.41}, {1.25, 1.64, .13}, Edge);
    for (int j = 0; j < 14; ++j)
        m.block({-2.55 + j * .083, 0, 1.49}, {.044, 1.52, .053}, Ink, {16, 0, 0});
    for (double sign : {-1., 1.}) {
        const double y = sign * 1.14;
        m.finish = Mesh::Enamel;
        m.block({-.06, y, .45}, {4.62, .61, .78}, Rubber);
        m.block({-.13, y, .075}, {4.56, .69, .115}, Edge);
        for (double end : {-1., 1.}) {
            m.block({end * 2.47, y, .37}, {.98, .65, .19}, Rubber, {end * 40, 0, 0});
            m.block({end * 2.46, y, .76}, {.67, .67, .43}, Rubber);
            m.block({end * 2.73, y, .69}, {.27, .66, .62}, Edge, {end * 21, 0, 0});
        }
        for (int j = 0; j < 7; ++j) {
            const double x = (j - 3) * .795, h = .44 + (j == 0 || j == 6 ? .23 : 0);
            const Pt p(x, y, h);
            const Pt side = Y * sign;
            const double r = j == 0 || j == 6 ? .315 : .39;
            m.rod(p - side * .315, p + side * .318, r, Rubber, 16);
            m.finish = Mesh::Metal;
            m.rod(p + side * .297, p + side * .342, r * .86, Iron, 16);
            m.rod(p + side * .34, p + side * .361, r * .69, Pine, 12);
            m.rod(p + side * .358, p + side * .379, r * .32, Edge, 10);
            m.finish = Mesh::Enamel;
        }
        m.block({0, y, 1.15}, {5.71, .86, .21}, hull);
        for (int j = 0; j < 6; ++j) {
            Pt p(-2.28 + j * .91, sign * 1.494, 1.085);
            m.block(p, {.875, .16, .525}, j == 1 || j == 5 ? trim : Pine, {0, 0, sign * 6});
            m.block(p + Pt(0, sign * .086, -.18), {.83, .05, .07}, Edge);
            m.block(p + Pt(0, sign * .092, .16), {.43, .048, .076}, j == 5 ? Orange : Iron);
            for (double x : {-.33, .33})
                m.rod(p + Pt(x, sign * .052, .085), p + Pt(x, sign * .10, .085), .041, Ink, 6);
        }
        m.unitNumber({-1.48 - sign * .195, sign * 1.593, 1.03}, sign, .104, Snow);
        m.block({2.72, sign * 1.18, 1.24}, {.41, .49, .28}, Ink);
        m.block({-2.74, sign * 1.13, 1.19}, {.24, .58, .27}, Edge);
        m.finish = Mesh::Lamp;
        m.block({2.934, sign * 1.18, 1.25}, {.046, .37, .103}, 0xffe8a2);
        m.block({-2.871, sign * 1.13, 1.19}, {.038, .385, .087}, Red);
        m.finish = Mesh::Metal;
        m.rod({-2.45, sign * .65, .75}, {-2.96, sign * .65, .75}, .205, Iron);
        m.rod({-2.91, sign * .65, .75}, {-2.97, sign * .65, .75}, .158, Rubber);
        m.block({2.56, sign * .76, 1.23}, {.69, .21, .042}, Orange, {-19, 0, 0});
    }
}

static void Turret(Mesh& m) {
    m.skin(Mesh::section(-1.62, 0, .92, .315), Mesh::section(.51, 0, 1.17, .456), 0x476d65, 0x668b81, true);
    m.skin(Mesh::section(.5, 0, 1.17, .456), Mesh::section(1.38, .02, .63, .19), Pine, 0x87aca1, true);
    m.block({-1.44, 0, .063}, {.61, 2.09, .55}, Edge);
    for (int i = 0; i < 4; ++i) {
        m.block({-1.745, -.759 + .509 * i, .078}, {.09, .45, .414}, Pine);
        m.block({-1.8, -.759 + .509 * i, .173}, {.038, .26, .066}, Iron);
    }
    for (double sign : {-1., 1.}) {
        m.rod({-.42, sign * .47, .32}, {-.42, sign * .47, .51}, .37, Ink, 18);
        m.rod({-.42, sign * .47, .5}, {-.42, sign * .47, .58}, .335, 0x788f83, 18);
        m.block({-.43, sign * .47, .611}, {.242, .073, .074}, Edge);
        m.rod({-1.12, sign * .9, .29}, {-1.28, sign * .94, sign > 0 ? 1.92 : 1.41}, .019, Ink, 7, .009);
        const Pt side = Y * sign;
        m.block({-.15, sign * 1.124, .03}, {1.225, .17, .485}, Ink, {0, sign * 5, 0});
        m.block({.331, sign * 1.26, .01}, {.075, .049, .33}, Orange, {19, 0, 0});
        m.unitNumber({-.28 - sign * .177, sign * 1.281, .012}, sign, .11, Snow);
        m.rod(Pt(1.09, 0, 0) + side * .19, Pt(1.09, 0, 0) + side * .49, .345, Edge, 14);
    }
    m.block({.35, -.49, .55}, {.352, .43, .24}, Ink);
    m.finish = Mesh::Glass;
    m.block({.538, -.49, .56}, {.045, .341, .144}, Pool);
}

static void Cannon(Mesh& m) {
    m.finish = Mesh::Metal;
    m.rod({-.28, 0, 0}, {.64, 0, 0}, .257, Edge, 12, .185);
    m.rod({.52, 0, 0}, {3.17, 0, 0}, .125, 0x667d76, 16, .092);
    m.rod({1.12, 0, 0}, {1.79, 0, 0}, .163, Ink, 12);
    m.rod({1.26, 0, 0}, {1.39, 0, 0}, .165, Orange, 12);
    m.rod({2.82, 0, 0}, {3.25, 0, 0}, .165, Ink, 10, .142);
    m.rod({3.24, 0, 0}, {3.26, 0, 0}, .105, 0x070d11, 10);
    for (double x : {.51, .68, 1.68, 2.76, 3.12})
        m.rod({x, 0, 0}, {x + .064, 0, 0}, x < 1 ? .192 : x < 2 ? .171 : .136, Iron, 12);
}

// Inextensible tread loop. Opposite wheel rates also animate a stationary pivot.
static void Tread(Mesh& m, double sign, double phase) {
    const double y = sign * 1.14;
    const double loop = 10.16 + nl::tau * .452;
    m.finish = Mesh::Metal;
    for (int j = 0; j < 51; ++j) {
        double at = std::fmod(loop * (j / 51.) + phase * .39 + loop, loop);
        double x, h, tilt;
        if (at < 5.08) {
            x = -2.54 + at;
            h = 1.006;
            tilt = 0;
        } else if (at < 5.08 + nl::halfTurn * .452) {
            const double a = (at - 5.08) / .452;
            x = 2.54 + .452 * std::sin(a);
            h = .554 + .452 * std::cos(a);
            tilt = -a;
        } else if (at < 10.16 + nl::halfTurn * .452) {
            x = 2.54 - (at - 5.08 - nl::halfTurn * .452);
            h = .102;
            tilt = 0;
        } else {
            const double a = (at - 10.16 - nl::halfTurn * .452) / .452;
            x = -2.54 - .452 * std::sin(a);
            h = .554 - .452 * std::cos(a);
            tilt = -a;
        }
        h += .193 * nl::ease((std::abs(x) - 1.92) / .93);
        m.block({x, y, h}, {.172, .708, .116}, j % 3 ? 0x273038 : 0x424e59,
                {FMath::RadiansToDegrees(tilt), 0, 0});
    }
}
