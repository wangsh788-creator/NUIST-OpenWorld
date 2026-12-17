// West gallery and the full-height east wing. Only the second level spans
// the low courtyard roof. All below-ceiling fittings share OufangPlan.inl.
namespace oufangMesh {
constexpr double length = 3.16, amplitude = 0.272;

void bob(Geometry& g) {
    // Model the cable and brass bob relative to the ceiling pivot, so the
    // transform alone can animate the whole assembly at its natural period.
    g.rod({0.0, 0.0, 0.0}, {0.0, 0.0, -length}, 0.012, graphite, Steel, 8);
    g.rod({0.0, 0.0, 0.01}, {0.0, 0.0, -0.265}, 0.025, brass, Steel, 10);
    g.rod({0.0, 0.0, -length + 0.146}, {0.0, 0.0, -length + 0.215}, 0.037, brass, Steel, 10, -1.0, true);
    constexpr double r = 0.168;
    for (int i = -6; i < 6; ++i) {
        const double a = i * nl::tau / 24.0, b = (i + 1) * nl::tau / 24.0;
        const double z0 = -length + r * std::sin(a), z1 = -length + r * std::sin(b);
        // Both poles meet the cable or pointer. End their rings inside
        // those fittings so the normals remain defined at the join.
        g.rod({0.0, 0.0, z0}, {0.0, 0.0, z1}, std::max(0.005, r * std::cos(a)), i == 0 ? 0x825121 : 0xeab563,
              Steel, 24, std::max(0.005, r * std::cos(b)));
    }
    g.rod({0.0, 0.0, -length - r + 0.012}, {0.0, 0.0, -length - r - 0.116}, 0.023, brass, Steel, 10, 0.003,
          true);
}

void pendulumStand(Geometry& g, double h) {
    const auto q = nl::oufang::pendulum;
    const double x = q.x, y = q.z;
    shadow(g, x, y, 0.002, 3.94, 3.94);
    g.rod({x, y, 0.01}, {x, y, 0.107}, 1.52, graphite, Steel, 36, -1.0, true);
    g.rod({x, y, 0.108}, {x, y, 0.161}, 1.445, brass, Steel, 36, -1.0, true);
    g.rod({x, y, 0.161}, {x, y, 0.203}, 1.341, 0xe6ddc8, Matte, 36, -1.0, true);
    g.rod({x, y, 0.204}, {x, y, 0.214}, 1.027, teal, Matte, 36, -1.0, true);
    g.rod({x, y, 0.215}, {x, y, 0.226}, 0.989, 0x303f4d, Matte, 36, -1.0, true);
    for (int i = 0; i < 72; ++i) {
        auto point = [=](int j, double r, double z) {
            const auto a = nl::tau * j / 72.0;
            return FVector(x + r * std::cos(a), y + r * std::sin(a), z);
        };
        g.rod(point(i, 1.298, 0.218), point(i, i % 3 ? 1.201 : 1.084, 0.218), i % 3 ? 0.007 : 0.014, SteelBlue,
              Matte, 5);
        if (i % 6)
            continue;
        g.rod(point(i, 1.436, 0.077), point(i, 1.436, 0.967), 0.029, graphite, Steel, 8);
        g.rod(point(i, 1.436, 0.967), point(i + 6, 1.436, 0.967), 0.035, brass, Steel, 10, -1.0, true);
        g.face(point(i, 1.431, 0.157), point(i + 6, 1.431, 0.157), point(i + 6, 1.431, 0.927),
               point(i, 1.431, 0.927), 0x87bac7, Window);
    }
    g.box(x, y, 0.227, 0.024, 1.88, 0.006, brass);
    g.box(x, y, 0.228, 1.88, 0.024, 0.007, brass);
    g.rod({x, y, h - 0.013}, {x, y, h - 0.116}, 0.567, graphite, Steel, 24, 0.509, true);
    g.rod({x, y, h - 0.118}, {x, y, h - 0.136}, 0.379, 0xffe7c2, Luminous, 24, -1.0, true);
    g.rod({x, y, h - 0.139}, {x, y, h - 0.181}, 0.097, graphite, Steel, 16, -1.0, true);
}

void prismStand(Geometry& g) {
    const auto q = nl::oufang::prism;
    const double x = q.x, y = q.z;
    shadow(g, x, y, 0.001, 3.31, 3.87);
    g.box(x, y, 0.009, 2.309, 2.944, 0.117, graphite, Steel);
    g.box(x, y, 0.126, 2.21, 2.82, 0.477, g.theme.door);
    g.box(x, y, 0.606, 2.45, 3.018, 0.064, brass, Steel);
    g.box(x, y, 0.672, 2.441, 3.011, 0.045, graphite);
    chart(g, 25, x - 1.133, y, 0.374, 0.778, 3);
    for (double s : {-1.0, 1.0}) {
        g.box(x + s * 1.197, y, 0.717, 0.018, 2.967, 1.071, 0xabc9cc, Window);
        g.box(x, y + s * 1.486, 0.717, 2.401, 0.018, 1.071, 0xabc9cc, Window);
        for (double t : {-1.0, 1.0})
            g.box(x + s * 1.194, y + t * 1.484, 0.717, 0.037, 0.036, 1.087, brass, Steel);
    }
    g.box(x, y, 1.784, 2.442, 3.011, 0.023, 0xc3ebea, Window);
    g.box(x + 0.796, y, 0.72, 0.047, 2.786, 0.992, 0x1e3441);
    g.box(x, y, 0.718, 0.554, 0.947, 0.326, SteelBlue, Steel);
    const double top = 1.711, r = 0.38, z = top - std::sqrt(3.0) * r;
    g.box(x, y, 1.044, 0.604, 0.973, z - 1.044, 0xe6ece7);
    auto corner = [=](double end, int k) {
        return FVector(x + end * 0.237, y + k * r, k ? z : top);
    };
    for (double side : {-1.0, 1.0}) {
        auto a = corner(side, -1), b = corner(side, 1), c = corner(side, 0);
        if (side < 0)
            std::swap(a, b);
        g.face(a, b, c, c, 0x7fc7de, Window);
    }
    for (int k = -1; k <= 1; ++k) {
        const auto a = corner(-1.0, k), b = corner(1.0, k), c = corner(1.0, k == 1 ? -1 : k + 1);
        const auto d = corner(-1.0, k == 1 ? -1 : k + 1);
        g.face(a, b, c, d, 0x79b1ca, Window);
        g.rod(a, b, 0.009, 0xc9edef, Matte, 6);
        g.rod(a, d, 0.011, 0x8fdfe6, Steel, 6, -1.0, true);
        g.rod(b, c, 0.011, 0x8fdfe6, Steel, 6, -1.0, true);
    }
    // The same 60-degree prism is traced for each colour, using Snell's
    // law on both faces. The spectrum lands on the matte viewing screen.
    const auto t = nl::tau / 12.0;
    const auto incoming = nl::tau / 24.0;
    const double enterY = -0.19, enterZ = top + std::sqrt(3.0) * enterY;
    const double sourceZ = enterZ - (1.09 + enterY) * std::tan(incoming);
    const FVector start(x, y - 1.09, sourceZ), entry(x, y + enterY, enterZ);
    g.box(x, y - 1.21, 0.721, 0.288, 0.301, sourceZ - 0.722, SteelBlue, Steel);
    g.rod({x, y - 1.344, sourceZ - 0.069}, start, 0.079, graphite, Steel, 12, -1.0, true);
    g.rod(start, entry, 0.017, White, Luminous, 8, -1.0, true);
    g.box(x, y + 1.214, 0.722, 0.798, 0.056, 0.901, 0xe4e1d3);
    constexpr uint32 spectrum[] = {0xff473d, 0xff892b, 0xffd829, 0x58e665, 0x47ddf7, 0x476dfa, 0xae52ff};
    for (int i = 0; i < 7; ++i) {
        const double n = 1.492 + i * 0.012;
        const double inside = std::asin(std::sin(incoming + t) / n) - t;
        const double emergent = t - std::asin(n * std::sin(t - inside));
        const double exitY = (top - enterZ + std::tan(inside) * enterY) / (std::sqrt(3.0) + std::tan(inside));
        const double exitZ = top - std::sqrt(3.0) * exitY;
        const FVector exitPoint(x, y + exitY, exitZ);
        const FVector image(x, y + 1.183, exitZ + (1.183 - exitY) * std::tan(emergent));
        g.rod(entry, exitPoint, 0.007, spectrum[i], Luminous, 6);
        g.rod(exitPoint, image, 0.008, spectrum[i], Luminous, 6);
        g.box(x, image.Y, image.Z - 0.009, 0.191, 0.009, 0.019, spectrum[i], Luminous);
    }
}

void glazing(Geometry& g, double left, double right, double y, double h, int count, bool exterior) {
    // The outer leaves mirror the glass track on the west landing. Behind
    // them a frosted diffuser keeps street and indoor elevations separate.
    if (exterior)
        g.box((left + right) * 0.5, y + 0.116, 0.0, right - left, 0.083, h, 0x77a5be);
    for (int j = 0; j < count; ++j) {
        const double w = (right - left) / count, x = left + (j + 0.5) * w;
        g.box(x, y, 0.0, w, 0.021, h, 0xa7c9d5, Window);
        g.box(x - w * 0.5, y, 0.0, 0.061, 0.121, h, graphite, Steel);
        g.box(x, y, 1.017, w - 0.041, 0.033, 0.121, teal);
        g.box(x, y, 2.451, w, 0.091, 0.083, graphite, Steel);
        g.box(x, y, 0.012, w, 0.089, 0.083, SteelBlue, Steel);
        if (exterior)
            g.box(x, y + 0.088, 2.543, w, 0.044, h - 2.544, 0xb7d0d4);
    }
    g.box(right, y, 0.0, 0.061, 0.123, h, graphite, Steel);
}

void gallery(Geometry& g, const nl::TeachingPlan& p) {
    using namespace nl::oufang;
    const double edge = door - 0.22, h = p.building().rise - 0.176;
    const double w = rightEdge - left, d = edge - join, x = (left + rightEdge) * 0.5, y = (join + edge) * 0.5;
    g.box(x, y, -0.171, w, d, 0.171, g.theme.floor, Flooring);
    for (double u = axis - 8.1; u < rightEdge; u += 0.90)
        g.box(u, y, 0.001, 0.009, d, 0.002, g.theme.tile, Flooring);
    for (double v = join + 0.91; v < edge; v += 0.91)
        g.box(x, v, 0.001, w, 0.008, 0.0028, g.theme.tile, Flooring);
    for (double s : {-1.0, 1.0}) {
        g.box(axis + s * 1.818, y, 0.005, 0.133, d, 0.006, g.theme.accent, Flooring);
        g.box(axis + s * 1.917, y, 0.005, 0.034, d, 0.006, brass, Steel);
        const double u = s < 0 ? left : rightEdge;
        g.box(u + s * 0.118, y, 0.0, 0.236, d + 0.181, h, g.theme.wall);
        g.box(u - s * 0.018, y, 0.002, 0.044, d, 0.162, g.theme.base);
        g.box(u - s * 0.037, y, h - 0.383, 0.074, d, 0.38, g.theme.trim);
        for (double v = join + 0.23; v < edge - 0.5; v += 1.52)
            g.box(u - s * 0.006, v, 0.168, 0.015, 0.013, h - 0.55, 0xbeb9aa);
        const int dir = s < 0 ? 1 : 3;
        for (double v : {16.93, 36.76})
            chart(g, v < 20.0 ? 6 : 7, u - s * 0.078, v, 2.043, 4.78, dir);
        for (int j = 0; j < 3; ++j) {
            constexpr int maths[] = {11, 3, 9};
            chart(g, s < 0 ? maths[j] : j, u - s * 0.082, 23.77 + 2.78 * j, 1.777, 2.38, dir);
        }
    }
    // The two-by-four rooflight array is registered to garden_roof().
    auto soffit = [&](double a, double b, double n, double s) {
        g.box((a + b) * 0.5, (n + s) * 0.5, h, b - a, s - n, 0.167, 0xf6f1e6);
    };
    soffit(left, rightEdge, join, 36.24);
    soffit(left, rightEdge, 39.92, edge);
    soffit(left, 5.39, 36.24, 39.92);
    soffit(12.75, rightEdge, 36.24, 39.92);
    for (int j = 0; j < 4; ++j)
        for (int k = 0; k < 2; ++k) {
            const double u = 6.31 + 1.84 * j, v = 39.0 - 1.84 * k;
            const FVector apex(u, v, h + 0.807);
            const FVector corners[] = {{u - 0.92, v + 0.92, h},
                                       {u + 0.92, v + 0.92, h},
                                       {u + 0.92, v - 0.92, h},
                                       {u - 0.92, v - 0.92, h}};
            for (int i = 0; i < 4; ++i) {
                const auto a = corners[i], b = corners[(i + 1) % 4];
                g.face(a, b, apex, apex, i % 2 ? 0x9fc9d5 : 0xe1f4fa, Luminous);
                g.rod(a, apex, 0.031, SteelBlue, Steel, 6);
                if (i < 2 || (!j && i == 3) || ((k == 1) && i == 2))
                    g.rod(a, b, 0.067, graphite, Steel, 6);
            }
        }
    for (double u : {3.08, 15.99}) {
        for (int j = -7; j <= 7; ++j)
            g.box(u + j * 0.161, y, h - 0.11, 0.074, d, 0.111, g.theme.door);
        for (double side : {-1.0, 1.0})
            g.box(u + side * 1.193, y, h - 0.161, 0.023, d, 0.077, brass, Steel);
    }
    for (double v : {12.03, 17.11, 22.19, 27.27, 32.35, 40.91})
        g.box(x, v, h - 0.207, w, 0.262, 0.205, g.theme.trim);
    for (auto q : piers) {
        g.box(q.x, q.z, 0.0, 0.61, 0.51, h, 0xf2eadb);
        g.box(q.x, q.z, 0.004, 0.646, 0.546, 0.212, g.theme.base);
        g.box(q.x, q.z, 1.086, 0.622, 0.522, 0.043, brass, Steel);
        g.box(q.x, q.z, h - 0.23, 0.699, 0.599, 0.23, g.theme.trim);
        for (double sign : {-1.0, 1.0})
            g.box(q.x + 0.219 * sign, q.z, 0.225, 0.016, 0.52, h - 0.456, 0xbdb7a6);
    }
    for (auto q : plants)
        planter(g, q.x, q.z, 0.009, 1.12);
    for (auto q : benches) {
        const double s = q.x < axis ? -1.0 : 1.0;
        shadow(g, q.x, q.z, 0.008, 1.06, 3.88);
        for (double side : {-1.0, 1.0}) {
            g.box(q.x, q.z + side * 1.14, 0.011, 0.61, 0.086, 0.422, graphite, Steel);
            g.box(q.x, q.z + side * 1.442, 0.399, 0.661, 0.062, 0.262, graphite, Steel);
        }
        for (int j = 0; j < 6; ++j) {
            const auto col = j % 2 ? 0xae7643 : 0xc18c55;
            g.box(q.x + (j - 2.5) * 0.115, q.z, 0.407, 0.107, 3.004, 0.068, col);
            g.box(q.x + s * 0.322, q.z, 0.497 + j * 0.074, 0.062, 2.953, 0.066, col);
        }
    }
    pendulumStand(g, h);
    prismStand(g);
    glazing(g, left, axis - 2.72, court, h, 5, false);
    glazing(g, axis + 2.72, rightEdge, court, h, 5, false);
    g.box(axis, court, 2.755, 5.55, 0.144, h - 2.755, g.theme.trim);
    chart(g, 7, axis, court + 0.11, 3.311, 3.989, 0);
    chart(g, 6, axis, court - 0.11, 3.311, 3.989, 2);
    glazing(g, left, axis - 2.11, edge, h, 5, true);
    glazing(g, axis - 2.11, axis + 2.11, edge, h, 4, true);
    glazing(g, axis + 2.11, rightEdge, edge, h, 6, true);
    g.box(axis, edge - 0.107, 2.433, 4.52, 0.128, 0.162, 0xaaa599, Steel);
    chart(g, 20, axis, edge - 0.138, 3.132, 1.919, 2);
    for (double k : {-1.0, 1.0})
        g.box(axis + 0.14 * k, edge - 0.109, 0.859, 0.042, 0.079, 0.659, Aluminium, Steel);
    g.box(axis, 43.57, 0.009, 4.15, 2.331, 0.012, 0x375869, Flooring);
    for (int i = -7; i <= 7; ++i)
        g.box(axis, 43.57 + i * 0.143, 0.021, 4.127, 0.012, 0.003, 0x647888, Flooring);
    // Suspended entrance sign at the joint with the eight-storey wing.
    chart(g, 6, axis, join + 0.059, 3.147, 5.121, 0);
    chart(g, 20, axis, join - 0.059, 3.146, 1.469, 2);
    for (double s : {-1.0, 1.0}) {
        g.box(axis + s * 2.21, join + 0.052, 3.752, 0.026, 0.031, h - 3.752, Aluminium, Steel);
        const double u = axis + s * 2.54;
        g.box(u, join * 0.615, 0.001, 0.388, 0.388, h, g.theme.wall);
        g.box(u, join * 0.615, 0.006, 0.409, 0.409, 0.238, g.theme.base);
        g.art(53, u, join * 0.615 + 0.201, 1.774, 0.32, 0.48, 0);
    }
}

void wing(Geometry& g, const nl::TeachingPlan& p) {
    const double w = p.innerW(), d = p.innerD(), h = p.building().rise;
    for (double s : {-1.0, 1.0}) {
        g.box(s * (w + 0.113), 0.0, 0.0, 0.226, 2.0 * d, h, g.theme.wall);
        if (s > 0)
            chart(g, 7, w - 0.064, 0.0, 1.939, 3.097, 3);
    }
    // Frosted backing plates keep the separately lit volume self-contained.
    facade(g, p, -1, -w, w);
    g.box(0.0, -d - 0.261, 0.0, 2.0 * w, 0.067, h, 0xacc9d6);
    const bool entry = p.level == p.entranceLevel();
    const double end = entry ? nl::oufang::left : w;
    facade(g, p, 1, -w, p.stairEnd(), true);
    facade(g, p, 1, p.stairEnd(), end);
    g.box((end - w) * 0.5, d + 0.261, 0.0, end + w, 0.067, h, 0xb7cdd5);
    if (entry) {
        for (double side : {-1.0, 1.0}) {
            const double l = side < 0 ? end : w, r = nl::oufang::axis + side * nl::oufang::halfOpening;
            g.box((l + r) * 0.5, d + 0.108, 0.0, std::abs(l - r), 0.216, h, g.theme.wall);
        }
        gallery(g, p);
    }
    lift(g, p);
    staircase(g, p);
    for (double x : {-8.11, 8.88}) {
        for (double v : {-0.478, 0.478})
            g.box(x, v, 3.267, 0.061, 0.042, 0.693, SteelBlue, Steel);
        chart(g, 21, x - 0.036, 0.0, 3.232, 1.302, 3);
        chart(g, 21, x + 0.036, 0.0, 3.232, 1.302, 1);
    }
}

template <class Lamp> void lighting(double h, Lamp& lamp) {
    for (double x : {6.36, 12.68})
        for (double z : {11.22, 15.69, 20.16, 24.63, 29.1, 33.57, 40.61, 43.64})
            lamp(x, z, h - 0.132, 1.84, -1, true);
}
} // namespace oufangMesh
