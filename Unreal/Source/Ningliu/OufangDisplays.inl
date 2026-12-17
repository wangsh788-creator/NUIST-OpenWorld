// Printed material, optical rails and computing displays. The dimensions
// below match the cut-outs in tools/oufang_art.py, including the gutter.
namespace oufangMesh {
UVRect uv(int id) {
    const int w = id < 8 ? 1024 : id < 12 ? 512 : 256;
    const int h = id < 4 ? 512 : id < 12 ? 256 : 128;
    const int l = ((id < 12 ? id : id - 12) % (2048 / w)) * w;
    const int t = id < 4    ? (id / 2) * 512
                  : id < 8  ? 1024 + (id - 4) / 2 * 256
                  : id < 12 ? 1536
                            : 1792 + (id - 12) / 8 * 128;
    constexpr double edge = 3.5;
    return {(l + edge) / 2048.0, (t + edge) / 2048.0, (l + w - edge) / 2048.0, (t + h - edge) / 2048.0};
}

constexpr uint32 graphite = 0x273841, brass = 0xca9247, teal = 0x17727a, beam = 0xff5136;

void chart(Geometry& g, int id, double x, double y, double z, double w, int direction) {
    const int sign = direction == 0 || direction == 1 ? 1 : -1;
    const bool along = direction % 2 == 0;
    const double h = w * (id >= 4 && id < 8 ? 0.25 : 0.5);
    g.box(x, y, z - 0.5 * h - 0.036, along ? w + 0.072 : 0.067, along ? 0.067 : w + 0.072, h + 0.072, graphite,
          Steel);
    const double dx = along ? 0.0 : sign * 0.038, dy = along ? sign * 0.038 : 0.0;
    g.art(uv(id), x + dx, y + dy, z, w, h, direction, OufangArt);
}

// A circular classroom ray table. The three beams meet at the boundary
// of a semicircular acrylic insert. Angles are measured from the normal.
void rayTable(Geometry& g, double x, double y, double z, double a) {
    g.box(x, y, z, 0.253, 0.445, 0.033, graphite);
    g.box(x - 0.039, y, z + 0.03, 0.052, 0.127, 0.264, Aluminium, Steel);
    const double h = z + 0.274;
    g.rod({x - 0.041, y, h}, {x, y, h}, 0.222, teal, Steel, 32, -1.0, true);
    g.rod({x, y, h}, {x + 0.006, y, h}, 0.208, 0xe2ece8, Matte, 32, -1.0, true);
    const FVector center(x + 0.009, y, h);
    auto radial = [](double t) {
        return FVector(0.0, std::sin(t), std::cos(t));
    };
    for (int i = 0; i < 36; ++i) {
        const double t = nl::tau * i / 36.0;
        const auto v = radial(t);
        g.rod(center + v * 0.202, center + v * (i % 3 ? 0.188 : 0.17), 0.0027, SteelBlue, Matte, 4);
        if (i >= 9 && i < 27)
            g.face(center, center + radial(t + nl::tau / 36.0) * 0.159, center + v * 0.159, center + v * 0.159,
                   0x5aa9b6);
    }
    g.box(x + 0.012, y, h - 0.188, 0.005, 0.004, 0.376, SteelBlue);
    g.box(x + 0.014, y, h - 0.002, 0.005, 0.368, 0.004, graphite);
    const double b = std::asin(std::sin(a) / 1.5);
    for (double t : {a, -a, nl::halfTurn + b}) {
        const FVector pivot(x + 0.02, y, h);
        g.rod(pivot, pivot + radial(t) * 0.193, 0.0048, t == a ? beam : 0xee5737, Luminous, 6, -1.0, true);
    }
}

void rail(Geometry& g, double x, double y, double z, double length) {
    const double left = y - length * 0.5;
    for (double s : {-1.0, 1.0}) {
        g.box(x, y + length * 0.422 * s, z, 0.258, 0.069, 0.044, graphite);
        g.box(x + 0.048 * s, y, z + 0.044, 0.048, length, 0.04, Aluminium, Steel);
    }
    for (int k = 1; k < 22; ++k)
        g.box(x + 0.057, left + length * k / 22.0, z + 0.084, k % 5 ? 0.019 : 0.03, 0.005, 0.004, graphite);
    const double h = z + 0.28;
    for (int i = 0; i < 4; ++i) {
        const double p = left + length * (i == 0 ? 0.084 : i == 1 ? 0.365 : i == 2 ? 0.592 : 0.927);
        g.box(x, p, z + 0.084, 0.159, 0.085, 0.033, i == 1 ? brass : graphite);
        g.rod({x, p, z + 0.116}, {x, p, h}, 0.014, Aluminium, Steel, 6);
        g.rod({x + 0.074, p, z + 0.098}, {x + 0.095, p, z + 0.098}, 0.022, graphite, Steel, 8, -1.0, true);
        if (!i) {
            g.rod({x, p - 0.074, h}, {x, p + 0.071, h}, 0.046, 0x943d32, Steel, 10, -1.0, true);
            g.rod({x, p + 0.071, h}, {x, p + 0.086, h}, 0.029, graphite, Steel, 10, -1.0, true);
        } else if (i < 3) {
            // Concentric hollow lens mount and the lightly tinted glass.
            for (int j = 0; j < 12; ++j) {
                const double a = nl::tau * j / 12.0, b = nl::tau * (j + 1) / 12.0;
                g.rod({x + 0.089 * std::cos(a), p, h + 0.089 * std::sin(a)},
                      {x + 0.089 * std::cos(b), p, h + 0.089 * std::sin(b)}, 0.01, graphite, Steel, 5);
            }
            g.rod({x, p - 0.006, h}, {x, p + 0.006, h}, 0.084, 0x68cadd, Window, 12, -1.0, true);
        } else {
            g.box(x, p, h - 0.112, 0.222, 0.018, 0.224, 0xf5f2d9);
            g.box(x, p - 0.012, h - 0.113, 0.004, 0.006, 0.223, 0x526162);
            g.box(x, p - 0.012, h - 0.002, 0.223, 0.006, 0.004, 0x526162);
            g.rod({x, p - 0.021, h}, {x, p - 0.015, h}, 0.013, beam, Luminous, 8, -1.0, true);
        }
    }
    g.rod({x, left + length * 0.084 + 0.087, h}, {x, left + length * 0.927 - 0.02, h}, 0.0038, beam, Luminous,
          5);
}

void scope(Geometry& g, double x, double y, double base, double side) {
    // Operator side faces the chairs on student benches and the central
    // aisle on the larger measuring stations at the back of each lab.
    const double u = x + side * 0.128;
    g.box(x, y, base, 0.228, 0.524, 0.03, graphite);
    g.box(x, y, base + 0.028, 0.25, 0.553, 0.278, 0xdadcd3);
    g.box(u, y + 0.067, base + 0.063, 0.019, 0.377, 0.211, graphite);
    g.art(uv(8), u + side * 0.012, y + 0.067, base + 0.17, 0.353, 0.18, side > 0 ? 1 : 3, OufangScreen);
    for (int j = 0; j < 2; ++j)
        for (int k = 0; k < 3; ++k) {
            const double v = y - 0.155 - j * 0.071, h = base + 0.095 + k * 0.075;
            g.rod({u, v, h}, {u + side * 0.037, v, h}, 0.024,
                  k   ? SteelBlue
                  : j ? teal
                      : brass,
                  Steel, 8, -1.0, true);
            g.box(u + side * 0.039, v, h + 0.005, 0.005, 0.005, 0.015, White);
        }
    for (int j = 0; j < 4; ++j)
        g.box(u + side * 0.012, y + 0.196 - 0.074 * j, base + 0.042, 0.014, 0.04, 0.012,
              j ? Charcoal : 0x7ae7bc, j ? Matte : Luminous);
}

void experiment(Geometry& g, const nl::StudyDesk& b, int level, int id) {
    const auto pos = b.middle;
    const double x = pos.x - 0.054, y = pos.z, z = b.top + 0.763;
    const bool demo = nl::oufang::topic(level, id) == nl::oufang::demonstration;
    // Graduated benches alternate with an optical rail and a two-channel
    // readout. Everything stays below the 1.27 m collision envelope.
    if (demo ? (b.row + b.group) % 2 == 0 : b.group != 0) {
        rayTable(g, x, y - 0.481, z, nl::tau * (3 + b.row % 3) / 36.0);
        scope(g, x, y + 0.484, z, 1.0);
    } else
        rail(g, x, y, z, std::min(1.821, b.width - 0.149));
    g.paper(262, x + 0.247, y - 0.374, z + 0.001, 0.306, 0.172, White);
    g.rod({x + 0.244, y + 0.079, z + 0.013}, {x + 0.263, y + 0.226, z + 0.013}, 0.006, teal, Matte, 5);
}

// A wire grid of the saddle z = x² - y², used on the modelling tables
// and along the west gallery. The two families share all intersections.
void surface(Geometry& g, double x, double y, double z, double scale) {
    auto point = [=](double u, double v) {
        return FVector(x + u * scale, y + v * scale, z + (0.65 + 0.47 * (u * u - v * v)) * scale);
    };
    g.box(x, y, z, 2.21 * scale, 2.21 * scale, 0.066 * scale, graphite, Steel);
    for (int i = -5; i <= 5; ++i)
        for (int j = -5; j < 5; ++j) {
            const double a = i / 5.0, b = j / 5.0, c = (j + 1) / 5.0;
            g.rod(point(a, b), point(a, c), 0.014 * scale, i ? brass : White, Steel, 5);
            g.rod(point(b, a), point(c, a), 0.014 * scale, i ? teal : White, Steel, 5);
        }
    for (double side : {-1.0, 1.0})
        g.rod({x, y + side * scale, z}, point(0.0, side), 0.024 * scale, Aluminium, Steel, 6);
}

void lab(Geometry& g, double x, double y, double w, bool optics) {
    const double u = x + 0.183;
    if (optics) {
        chart(g, 10, u, y, 1.979, 2.27, 3);
        chart(g, 25, u, y - 1.888, 2.01, 0.948, 3);
        chart(g, 26, u, y + 1.888, 2.01, 0.948, 3);
        rail(g, x, y, 0.954, 1.994);
        for (double s : {-1.0, 1.0}) {
            const double p = y + s * (w * 0.338);
            scope(g, x, p, 0.954, -1.0);
            for (int j = 0; j < 2; ++j) {
                const auto v = p + 0.128 - j * 0.25;
                const auto a = FVector(x - 0.154, v, 1.018), b = FVector(x - 0.225, v, 1.235);
                const auto top = FVector(x - 0.071, v + 0.024, 1.336);
                g.rod(a, b, 0.008, j ? graphite : beam, Matte, 5);
                g.rod(b, top, 0.008, j ? graphite : beam, Matte, 5);
                g.rod(top, {x, v, 1.259}, 0.008, j ? graphite : beam, Matte, 5);
            }
        }
        return;
    }
    chart(g, 11, u, y, 1.952, 2.402, 3);
    for (double s : {-1.0, 1.0}) {
        const double p = y + s * (w * 0.351);
        g.box(x, p, 0.954, 0.402, 0.768, 1.458, graphite, Steel);
        for (int j = 0; j < 7; ++j) {
            const double h = 1.032 + j * 0.182;
            g.box(x - 0.211, p, h, 0.038, 0.681, 0.161, 0x526472, Steel);
            g.art(264, x - 0.232, p, h + 0.082, 0.569, 0.143, 3, Letter, 0x454d55);
            g.box(x - 0.236, p - 0.28, h + 0.072, 0.01, 0.021, 0.024, j == 4 ? brass : 0x49e2bb, Luminous);
        }
    }
    surface(g, x, y, 0.954, 0.195);
}
}
