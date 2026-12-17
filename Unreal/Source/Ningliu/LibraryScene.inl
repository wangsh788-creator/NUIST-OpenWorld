// The library shares existing chair poses, the lift, the stair flights and
// the nine pooled lights. Only the current storey has furniture or readers.
namespace libraryMesh {
constexpr uint32 walnut = 0x754527, oak = 0xb57949, paper = 0xf3e9d4, brass = 0xd1a454, teal = 0x1c504b,
                 ink = 0x20343d, stone = 0xe7decb;

UVRect print(int id) {
    int w = 512, h = 128, x = 0, y = 0;
    if (id < 16) {
        x = (id % 4) * 512;
        y = (id / 4) * 128;
    } else if (id < 32) {
        w = 128;
        h = 256;
        x = (id - 16) * 128;
        y = 512;
    } else if (id < 40) {
        x = (id - 32) % 4 * 512;
        y = 768 + (id - 32) / 4 * 128;
    } else {
        w = h = 84;
        x = 1792 + 84 * ((id - 40) % 3);
        y = 512 + 84 * ((id - 40) / 3);
    }
    return {(x + 3.0) / 2048.0, (y + 3.0) / 1024.0, (x + w - 3.0) / 2048.0, (y + h - 3.0) / 1024.0};
}

void plaque(Geometry& g, int id, double x, double y, double z, double w, int side, bool hanging = false) {
    const double h = w * 0.242;
    g.box(x, y, z - h * 0.5 - 0.022, w + 0.052, 0.098, h + 0.044, brass, Steel);
    g.art(print(id), x, y + side * 0.053, z, w, h, side > 0 ? 0 : 2, LibraryArt);
    if (hanging)
        g.art(print(id), x, y - side * 0.053, z, w, h, side > 0 ? 2 : 0, LibraryArt);
}

void headers(Geometry& g) {
    // Front of each sign clears the horizontal frame on the original door.
    for (int s : {-1, 1}) {
        const double plane = s > 0 ? 17.62 + 0.429 + 0.026 : -(22.27 + 0.34 + 0.026);
        g.box(0.0, plane + s * 0.059, 2.19, 2.381, 0.135, 0.618, ink);
        plaque(g, s > 0 ? 0 : 1, 0.0, plane + s * 0.146, 2.504, 2.295, s);
        g.box(0.0, plane + s * 0.102, 2.172, 1.911, 0.035, 0.022, 0xffe3a2, Luminous);
    }
}

void door(Geometry& g, double y, int s) {
    g.box(0.0, y, 0.0, 5.52, 0.126, 3.352, ink);
    for (int k = 0; k < 6; ++k) {
        const double x = (k - 2.5) * 0.897;
        g.box(x, y + 0.079 * s, 0.091, 0.849, 0.041, 2.956, k % 2 ? 0x476675 : 0x3a5969);
        g.box(x, y + 0.109 * s, 1.096, 0.855, 0.021, 0.08, brass);
        g.box(x, y + 0.108 * s, 2.045, 0.849, 0.024, 0.034, Aluminium, Steel);
    }
    for (double sign : {-1.0, 1.0}) {
        g.box(sign * 0.131, y + 0.165 * s, 0.85, 0.041, 0.086, 0.737, brass, Steel);
        g.box(sign * 2.809, y, 0.0, 0.211, 0.276, 3.384, stone);
    }
    plaque(g, 15, 0.0, y + 0.164 * s, 2.713, 2.26, s);
}

void window(Geometry& g, double x, double y, int side, bool arched) {
    const double r = 1.335, z = arched ? 2.277 : 3.038;
    g.box(x, y, 0.734, 2 * r + 0.21, 0.105, z - 0.687, walnut);
    g.box(x, y + side * 0.092, 0.799, 2 * r, 0.071, z - 0.791, 0x7196a9);
    g.box(x, y + side * 0.14, 1.018, 2 * r, 0.023, 0.651, 0x527686);
    if (arched) {
        const FVector center(x, y + side * 0.121, z);
        for (int k = 0; k < 16; ++k) {
            auto point = [&](int i, double radius) {
                double a = i * nl::halfTurn / 16.0;
                return center + FVector(-side * radius * std::cos(a), 0.0, radius * std::sin(a));
            };
            g.face(point(k, r), point(k + 1, r), center, center, 0x8ab1c6);
            g.face(point(k, r + 0.118), point(k + 1, r + 0.118), point(k + 1, r), point(k, r), 0xc5a878);
            if (k % 4 == 0 && k)
                g.rod(center, point(k, r), 0.021, brass, Steel, 5);
        }
    }
    for (int j : {-1, 0, 1})
        g.box(x + j * 0.667, y + 0.159 * side, 0.79, 0.051, 0.061, z - 0.767, ink, Steel);
    for (double h : {0.785, 1.637, z})
        g.box(x, y + 0.17 * side, h, 2.72, 0.051, 0.058, ink);
    g.box(x, y + side * 0.114, 0.678, 2.969, 0.326, 0.086, stone);
    for (int s : {-1, 1}) {
        g.box(x + s * 1.416, y + side * 0.127, 0.732, 0.106, 0.139, z - 0.687, stone);
        for (int k = 0; k < 3; ++k)
            g.box(x + s * (1.287 - 0.073 * k), y + side * (0.201 + 0.017 * (k % 2)), 0.75, 0.079, 0.072,
                  z - 0.71, k == 1 ? 0xb4a181 : 0xcdbd9c);
    }
}

void shell(Geometry& g, const nl::TeachingPlan& p) {
    const double w = p.innerW(), d = p.innerD(), h = p.building().rise - 0.176, cut = p.stairEnd();
    const double north = -16.962;
    const auto colour = nl::library::hues[p.level];
    auto slab = [&](double l, double r, double n, double s) {
        double x = (l + r) * 0.5, y = (n + s) * 0.5;
        g.box(x, y, -0.152, r - l, s - n, 0.152, 0xddd1bc, Flooring);
        g.box(x, y, h, r - l, s - n, 0.17, 0xf6f1e6);
        for (double j = std::ceil(l / 1.57) * 1.57; j < r; j += 1.57)
            g.box(j, y, 0.001, 0.012, s - n, 0.002, 0xbcb29e, Flooring, false);
        for (double j = std::ceil(n / 1.57) * 1.57; j < s; j += 1.57)
            g.box(x, j, 0.001, r - l, 0.012, 0.003, 0xbcb29e, Flooring, false);
    };
    slab(cut, w, -d, d);
    slab(-w, cut, -d, p.start);
    if (!p.level)
        g.box(p.divider(), (p.start + d) * 0.5, -0.16, p.stairWidth, d - p.start, 0.16, 0xddd1bc);
    if (p.level + 1 == p.building().levels)
        g.box(p.divider(), (p.start + d) * 0.5, h, p.stairWidth, d - p.start, 0.168, stone);
    for (const auto& wall : p.walls) {
        const auto q = wall.center;
        g.box(q.x, q.z, 0.0, wall.half.x * 2.0, wall.half.z * 2.0, h, stone);
    }
    for (double s : {-1.0, 1.0})
        g.box(s * (w + 0.086), 0.0, 0.0, 0.172, d * 2.0, h, stone);
    g.box(0.0, d + 0.086, 0.0, w * 2.0, 0.172, h, stone);
    for (int s : {-1, 1}) {
        const double y = s > 0 ? north : d;
        for (int j = -2; j < 4; ++j) {
            if (j == 0 && !p.level)
                continue;
            window(g, j * 4.08, y, s, p.level == 3 || p.level == 6);
        }
        if (!p.level)
            door(g, y, s);
        g.box((w + cut) * 0.5, y + 0.018 * s, 0.042, w - cut, 0.081, 0.206, walnut);
        // A warm floor inlay runs to each portal and a second one to the lift.
        for (double x : {2.091, 2.222})
            g.box(x * s, 0.0, 0.005, x > 2.2 ? 0.038 : 0.121, 31.66, 0.003, x > 2.2 ? brass : colour, Flooring,
                  false);
        g.box((w + cut) * 0.5, 1.541 * s, 0.0055, w - cut, 0.082, 0.004, brass, Flooring, false);
        g.box((w + cut) * 0.5, 1.76 * s, h - 0.146, w - cut, 0.327, 0.146, stone);
        g.box((w + cut) * 0.5, 1.76 * s, h - 0.18, w - cut, 0.054, 0.035, brass);
    }
    for (const auto q : nl::library::columns) {
        g.rod({q.x, q.z, 0.0}, {q.x, q.z, h}, 0.221, stone, Matte, 16);
        for (double z : {0.0, h - 0.225}) {
            g.rod({q.x, q.z, z}, {q.x, q.z, z + 0.207}, 0.291, 0xc8bba3, Matte, 16, -1.0, true);
            g.rod({q.x, q.z, z + 0.084}, {q.x, q.z, z + 0.119}, 0.296, brass, Steel, 16);
        }
        for (int k = 0; k < 12; ++k) {
            const double x = q.x + 0.211 * std::cos(k * nl::tau / 12.0),
                         y = q.z + 0.211 * std::sin(k * nl::tau / 12.0);
            g.rod({x, y, 0.182}, {x, y, h - 0.19}, 0.019, 0xf2ebd9, Matte, 5);
        }
    }
    for (const auto q : nl::library::greens)
        planter(g, q.x, q.z, 0.0, 1.18);
    for (double y : {-13.2, -8.74, -4.27, 0.03, 4.23, 8.06, 12.49, 16.68}) {
        g.box((cut + w) * 0.5, y, h - 0.108, w - cut, 0.184, 0.108, 0xc2ac8e);
        g.box((cut + w) * 0.5, y, h - 0.117, w - cut, 0.059, 0.011, 0xb38652);
    }
    for (int i = 0; i < 4; ++i) {
        const double y = -6.51 + i * 4.354;
        g.box(0.0, y, h - 0.161, 4.24, 3.704, 0.146, 0xbeb69b);
        for (int j = 0; j < 5; ++j)
            for (int k = 0; k < 4; ++k)
                g.box((j - 2) * 0.796, y + (k - 1.5) * 0.864, h - 0.178, 0.757, 0.817, 0.018,
                      p.level == 6 ? 0xc6e7ef : 0xffebbd, Luminous);
    }
    staircase(g, p);
    lift(g, p);
    for (int delta : {-1, 1})
        if (p.level + delta >= 0 && p.level + delta < p.building().levels)
            g.box(p.divider(), 7.28, p.building().rise * delta, p.stairWidth, 0.18, p.building().rise, stone);
    plaque(g, 8 + p.level, p.divider(), 7.148, 3.31, 2.17, -1);
    g.box(cut + 0.091, -6.39, 0.204, 0.169, 7.94, 2.876, colour);
    for (int i = 0; i < 4; ++i)
        g.art(print(16 + p.level * 2 + i % 2), cut + 0.181, -9.31 + i * 1.941, 1.764, 1.101, 2.202, 1,
              LibraryArt);
    for (int i = 0; i < 7; ++i) {
        const double y = i * 2.04 - 6.12;
        g.box(w - 0.042, y, 0.271, 0.085, 1.886, 2.85, walnut);
        g.art(print(16 + i * 2 + p.level % 2), w - 0.09, y, 1.694, 1.259, 2.514, 3, LibraryArt);
    }
}

// Six long runs of book spines per side and a few books pulled forward.
// The entire stack shares the two solid passes and the single printed atlas.
void stack(Geometry& g, int level, int i) {
    using namespace nl::library;
    const double x = banks[i], n = bookY - rackDepth * 0.5, bay = rackDepth / 5.0;
    const int title = level * 2 + int(x > 0.0);
    shadow(g, x, bookY, 0.009, 1.436, rackDepth + 0.697);
    g.box(x, bookY, 0.032, rackWidth - 0.106, rackDepth - 0.038, 2.19, 0x4d3529);
    g.box(x, bookY, 0.006, rackWidth - 0.043, rackDepth, 0.139, walnut);
    for (int k = 0; k < 7; ++k)
        g.box(x, bookY, 0.14 + k * 0.348, rackWidth, rackDepth, k == 6 ? 0.051 : 0.028, oak);
    for (int j = 0; j <= 5; ++j)
        g.box(x, n + 0.025 + j * (rackDepth - 0.05) / 5.0, 0.129, rackWidth - 0.008, 0.048, 2.107, walnut);
    for (int s : {-1, 1}) {
        const double end = bookY + s * rackDepth * 0.5;
        g.box(x, end - s * 0.017, 0.171, rackWidth - 0.057, 0.038, 2.029, hues[level]);
        g.art(print(16 + title), x, end + s * 0.008, 1.374, 0.606, 1.212, s > 0 ? 0 : 2, LibraryArt);
        g.box(x, end + s * 0.011, 0.719, 0.624, 0.056, 0.047, brass, Steel);
        for (int j = 0; j < 5; ++j)
            for (int k = 0; k < 6; ++k) {
                const int v = 11 * i + level * 5 + 7 * k + 3 * j + 13 + s;
                const double z = 0.171 + k * 0.348, u = n + bay * (j + 0.5), edge = x + s * 0.316;
                g.art(print(32 + v % 8), edge, u, z + 0.156, bay - 0.068, 0.313, s > 0 ? 1 : 3, LibraryArt);
                if (v % 4 == 0) {
                    const double t = u - 0.498 + 0.149 * ((v / 4) % 7);
                    g.box(edge + s * 0.011, t, z, 0.046, 0.077, 0.289, v % 3 ? 0x8d4a35 : teal);
                    g.box(edge + s * 0.035, t, z + 0.046, 0.008, 0.072, 0.026, paper);
                }
            }
    }
}

void table(Geometry& g, const nl::TeachingPlan& p, int id) {
    const auto& d = p.desks[id];
    const double x = d.middle.x, y = d.middle.z, w = d.width;
    shadow(g, x, y, 0.009, w + 1.16, 3.576);
    g.box(x, y, 0.683, w, 1.442, 0.066, walnut);
    g.box(x, y, 0.749, w - 0.022, 1.428, 0.021, 0xce9961);
    g.box(x, y, 0.77, w - 0.052, 0.191, 0.026, walnut);
    for (int j = 0; j <= 4; ++j) {
        const double u = x + w * (j / 4.0 - 0.5);
        if (j && j < 4)
            g.box(u, y, 0.769, 0.012, 1.412, 0.005, walnut);
        if (j % 2 == 0) {
            const double v = u + (2 - j) * 0.069;
            g.box(v, y, 0.031, 0.117, 1.043, 0.669, walnut);
            g.box(v, y, 0.006, 0.181, 1.143, 0.067, ink);
        }
    }
    for (int k = 0; k < 4; ++k) {
        const double u = x + w * ((k + 0.5) / 4.0 - 0.5);
        g.box(u, y, 0.796, 0.31, 0.149, 0.021, ink, Steel);
        for (double dx : {-0.078, 0.078})
            g.box(u + dx, y, 0.816, 0.084, 0.067, 0.009, brass, Steel);
        // Shaded green reading lamps stand below a seated eye line.
        for (double dx : {-0.287, 0.287})
            g.rod({u + dx, y, 0.792}, {u + dx, y, 1.046}, 0.015, brass, Steel, 6);
        g.box(u, y, 1.027, 0.641, 0.233, 0.081, teal);
        g.box(u, y, 1.017, 0.653, 0.24, 0.018, brass, Steel);
    }
    for (const auto& c : p.chairs) {
        if (c.desk != id)
            continue;
        const double u = c.p.x, v = c.p.z, s = c.slot > 0 ? 1.0 : -1.0;
        const auto accent = nl::library::hues[p.level];
        shadow(g, u, v, 0.012, 0.782, 0.735);
        for (double dx : {-0.195, 0.195})
            for (double dy : {-0.188, 0.188})
                g.box(u + dx, v + dy, 0.009, 0.048, 0.048, 0.425, walnut);
        g.box(u, v, 0.381, 0.488, 0.48, 0.062, oak);
        g.box(u, v, 0.44, 0.472, 0.433, 0.04, accent);
        for (double dx : {-0.198, 0.198})
            g.box(u + dx, v + s * 0.223, 0.395, 0.05, 0.044, 0.627, walnut);
        g.box(u, v + s * 0.243, 0.674, 0.457, 0.065, 0.321, oak);
        g.box(u, v + s * 0.21, 0.706, 0.371, 0.025, 0.254, accent);
        g.box(u, v + s * 0.235, 0.986, 0.469, 0.085, 0.042, walnut);
        const int seed = id * 19 + c.slot + 37;
        const double onDesk = y + s * 0.41;
        if (c.person >= 0 || seed % 5 < 3) {
            g.box(u, onDesk, 0.772, 0.422, 0.303, 0.021, paper);
            g.paper(262, u - 0.101, onDesk, 0.794, 0.192, 0.285, White, s * nl::tau * 0.25);
            g.paper(263, u + 0.101, onDesk, 0.794, 0.192, 0.285, White, s * nl::tau * 0.25);
            g.rod({u + 0.25, onDesk, 0.785}, {u + 0.272, onDesk + 0.157 * s, 0.785}, 0.006, ink);
        }
        if (seed % 7 == 0) {
            g.rod({u - 0.347, onDesk, 0.772}, {u - 0.347, onDesk, 0.997}, 0.041, teal, Matte, 8, 0.042, true);
            g.rod({u - 0.347, onDesk, 0.991}, {u - 0.347, onDesk, 1.02}, 0.042, brass, Steel, 8, 0.035, true);
        }
    }
}

void suspended(Geometry& g, int id, double x, double y, double z, double w) {
    for (double s : {-1.0, 1.0})
        g.rod({x + s * w * 0.36, y, z + 0.09}, {x + s * w * 0.36, y, 3.772}, 0.016, brass, Steel);
    plaque(g, id, x, y, z, w, 1, true);
}

void counter(Geometry& g, int level) {
    const double y = nl::library::helpDesk.z + 0.78;
    shadow(g, 0.0, y - 0.66, 0.009, 6.499, 3.037);
    g.box(0.0, y, 0.0, 5.228, 0.552, 1.035, teal);
    for (int k = -25; k <= 25; ++k)
        g.box(k * 0.101, y + 0.281, 0.077, 0.073, 0.054, 0.951, k % 2 ? oak : walnut);
    g.box(0.0, y, 1.02, 5.468, 0.747, 0.084, walnut);
    g.box(0.0, y + 0.369, 1.04, 5.386, 0.025, 0.028, brass, Steel);
    plaque(g, 2, 0.0, y + 0.365, 0.546, 2.597, 1);
    for (double s : {-1.0, 1.0}) {
        g.box(2.489 * s, y - 0.724, 0.009, 0.373, 1.776, 1.021, walnut);
        g.box(2.489 * s, y - 0.839, 1.02, 0.474, 1.668, 0.082, oak);
        g.box(1.391 * s, y - 0.018, 1.104, 0.371, 0.202, 0.022, ink, Steel);
        g.box(1.391 * s, y - 0.018, 1.126, 0.111, 0.097, 0.193, ink, Steel);
        g.box(1.391 * s, y - 0.061, 1.279, 0.716, 0.078, 0.43, ink);
        g.art(print(47), 1.391 * s, y - 0.105, 1.494, 0.661, 0.369, 2, LibraryArt);
        g.box(1.391 * s, y - 0.009, 1.441, 0.111, 0.031, 0.08, brass, Steel);
        for (int k = 0; k < 4; ++k)
            g.box(s * (2.126 + k % 2 * 0.037), y, 1.105 + k * 0.057, 0.278, 0.349, 0.055, k % 2 ? paper : teal);
    }
    suspended(g, 8 + level, 0.0, y, 2.942, 3.206);
    suspended(g, 4, -6.08, -4.251, 2.764, 2.293);
    suspended(g, 5, 6.08, -4.251, 2.764, 2.293);
    suspended(g, 7, 0.0, -12.774, 2.902, 2.659);
    suspended(g, 6, -6.85, 1.036, 2.801, 2.278);
    suspended(g, 6, 6.56, 1.036, 2.801, 2.278);
}

void interior(Geometry& g, const nl::TeachingPlan& p) {
    shell(g, p);
    counter(g, p.level);
    for (int i = 0; i < 8; ++i)
        stack(g, p.level, i);
    for (int i = 0; i < int(p.desks.size()); ++i)
        table(g, p, i);
}

void lamps(Geometry& g, const nl::TeachingPlan& p, TArray<Bulb>& bulbs) {
    using namespace nl::library;
    for (const auto& desk : p.desks) {
        const bool on = !p.state(desk.room).dim;
        const auto q = desk.middle;
        if (on)
            bulbs.Add(Bulb{q, 0.98, 0.728, desk.room});
        for (int k = 0; k < 4; ++k) {
            const double x = q.x + desk.width * ((k + 0.5) / 4.0 - 0.5);
            g.box(x, q.z, 0.984, 0.573, 0.193, 0.033, on ? 0xffdf96 : 0x827e76, on ? Luminous : Matte);
        }
    }
    for (double x : {-13.123, -7.46, -4.70, 0.0, 4.70, 7.46, 10.22, 12.98}) {
        for (double y : {-14.01, -10.42, -6.66, -2.11, 1.779, 5.22, 9.4, 14.78}) {
            if (x < -12.0 && y != 1.779)
                continue;
            int zone = -1;
            if (y < -13.0)
                zone = Quiet;
            else if (y < -3.0 && x != 0.0)
                zone = x < 0.0 ? WestStacks : EastStacks;
            else if (y > 3.0)
                zone = x == 0.0 ? Service : (x < 0.0 ? WestDesks : EastDesks);
            bulbs.Add(Bulb{{x, y}, 3.166, x == 0.0 ? 1.31 : 0.971, zone});
            if (x != 0.0) {
                g.box(x, y, 3.648, 0.109, 0.557, 0.161, brass, Steel);
                g.box(x, y, 3.548, 0.248, 1.636, 0.113, oak);
                g.box(x, y, 3.522, 0.194, 1.558, 0.028, 0xffefcf, Luminous);
            }
        }
    }
}
}
