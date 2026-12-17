// Public common rooms and dining halls. Rendered only while occupied.
namespace commonsMesh {
using namespace nl::commons;
constexpr uint32 Oak = 0xcd9656, Cream = 0xf6e9d1, Leaf = 0x235850, Leaf2 = 0x3d806c, Ink = 0x203b4b,
                 Warm = 0xffce7a, Brick = 0xbc5034, Tin = 0xb6bec3, Chalk = 0xfaf6ee;

inline UVRect cell(int n) {
    const int i = n % 6, j = n / 6;
    return {(i + 0.012) / 6.0, (j + 0.023) / 16.0, (i + 0.988) / 6.0, (j + 0.977) / 16.0};
}

void label(Geometry& g, int id, double x, double z, double y, double w, double h, int side) {
    g.art(cell(id), x, z, y, w, h, side, CommonsArt);
}

void cup(Geometry& g, double x, double z, double y, double r, double h, uint32 color) {
    g.rod({x, z, y}, {x, z, y + h}, r * 0.78, color, Matte, 10, r, true);
    g.rod({x, z, y + h}, {x, z, y + h + 0.004}, r * 0.864, 0x563125, Matte, 10, r * 0.864, true);
}

void deskFern(Geometry& g, double x, double z, double h, double s) {
    cup(g, x, z, h, s * 0.24, s * 0.42, 0xb96140);
    for (int i = 0; i < 13; i++) {
        const double t = i * 2.399, y = h + 0.56 * s;
        const FVector a(x, z, y - 0.16 * s), u(std::cos(t) * s, std::sin(t) * s, 0.0), v(-u.Y, u.X, 0.0);
        const auto b = a + u * (0.12 + i * 0.017) + FVector(0.0, 0.0, (0.37 + 0.03 * (i % 5)) * s);
        const auto c = b + u * 0.19 + FVector(0.0, 0.0, (i % 3 == 2 ? -0.113 : 0.106) * s);
        const uint32 col = i % 3 == 0 ? 0x74a752 : i % 3 == 1 ? 0x427744 : 0x59954b;
        g.rod(a, b, 0.011 * s, Leaf2);
        const auto r = v * 0.065;
        g.face(a, b + r, c, b - r, col);
        g.face(a, b - r, c, b + r, col);
    }
}

void chair(Geometry& g, nl::V p, int side, uint32 tint) {
    for (double x : {-0.163, 0.163})
        for (double z : {-0.155, 0.155})
            g.rod({p.x + x * 1.13, p.z + z * 1.2, 0.01}, {p.x + x, p.z + z, 0.412}, 0.0175, Charcoal, Steel);
    g.box(p.x, p.z, 0.406, 0.426, 0.434, 0.047, tint);
    for (double x : {-0.166, 0.166})
        g.rod({p.x + x, p.z + side * 0.183, 0.376}, {p.x + x, p.z + side * 0.238, 0.842}, 0.016, Charcoal,
              Steel);
    g.box(p.x, p.z + side * 0.221, 0.671, 0.434, 0.046, 0.204, tint);
    g.box(p.x, p.z + side * 0.223, 0.876, 0.434, 0.046, 0.016, tone(tint, 1.18));
}

void pane(Geometry& g, double x, double z, double y, double w, double h, int side, int time) {
    const bool lateral = (side % 2) != 0;
    const int nx = side == 1 ? 1 : side == 3 ? -1 : 0, nz = side == 0 ? 1 : side == 2 ? -1 : 0;
    const auto piece = [&](double u, double up, double span, double height, uint32 c, double offset = 0.026) {
        g.box(x + u * nz + nx * offset, z - u * nx + nz * offset, y + up - height * 0.5, lateral ? 0.091 : span,
              lateral ? span : 0.091, height, c);
    };
    label(g, time, x, z, y, w, h, side);
    const uint32 frame = 0x344652;
    for (double r : {-0.5, -0.25, 0.0, 0.25, 0.5})
        piece(r * w, 0.0, 0.046, h, frame);
    for (double r : {-0.5, 0.24, 0.5})
        piece(0.0, r * h, w, 0.054, frame);
    piece(0.0, -0.5 * h - 0.035, w + 0.21, 0.087, 0xb5936e, 0.084);
    piece(-w * 0.35, -0.05, 0.029, 0.3, Aluminium, 0.073);
}

void roomEnvelope(Geometry& g, const nl::TeachingPlan& p, int time) {
    const double w = p.innerW(), d = p.innerD(), h = p.building().rise - 0.183;
    const bool hall = kitchen(p.site), room = dorm(p.site);
    const uint32 band = room ? 0xa9ba9f : hall ? Leaf : 0x2c506a;
    g.box(0.0, 0.0, -0.162, w * 2 + 0.45, d * 2 + 0.45, 0.162, room ? 0xc8b38f : 0xc2beb3, Flooring);
    const int nx = hall ? 22 : room ? 7 : 10, nz = hall ? 15 : room ? 14 : 10;
    const double xw = w * 2 / nx, zd = d * 2 / nz;
    for (int i = 0; i < nx; i++)
        for (int j = 0; j < nz; j++) {
            uint32 floor = room ? (((i * 71 + j) % 3) == 0 ? 0xdcb988 : 0xe4c69b)
                           : (hall && (j == 4 || j == 13 || i == 1 || i == 20)) ? 0x8aafa0
                           : (i + j) % 2                                        ? 0xe5e0d5
                                                                                : 0xede9de;
            g.box((i + 0.5) * xw - w, (j + 0.5) * zd - d, 0.0003, xw - 0.012, zd - 0.011, 0.0048, floor,
                  Flooring, false);
        }
    g.box(0.0, 0.0, h, 2 * w + 0.42, 2 * d + 0.42, 0.132, 0xeee9dc);
    for (int side : {-1, 1}) {
        for (int orient = 0; orient < 2; orient++) {
            const bool along = orient == 0;
            const auto wall = [&](double y, double t, double thick, uint32 col, double shift) {
                const double a = side * (w + shift), b = side * (d + shift);
                g.box(along ? 0.0 : a, along ? b : 0.0, y, along ? 2 * w + 0.18 : thick,
                      along ? thick : 2 * d + 0.19, t, col);
            };
            wall(0.0, h, 0.17, Cream, 0.09);
            wall(0.02, 1.05, 0.034, band, -0.017);
            wall(0.0, 0.134, 0.069, Ink, -0.024);
            wall(1.066, 0.041, 0.068, Oak, -0.028);
            wall(h - 0.18, 0.18, 0.184, Chalk, -0.05);
        }
    }
    if (room) {
        pane(g, 0.0, -d + 0.073, 1.92, 4.16, 1.95, 0, time);
        g.rod({-2.93, -d + 0.23, h - 0.175}, {2.93, -d + 0.23, h - 0.175}, 0.023, Ink, Steel);
        for (int a : {-1, 1})
            for (int j = 0; j < 8; j++) {
                const double u = a * (2.11 + j * 0.101);
                g.box(u, -d + 0.233 + 0.034 * (j % 2), 0.272, 0.111, 0.085, h - 0.46,
                      j % 2 ? 0x93aca1 : 0x738d89);
            }
        g.box(0.0, -d + 0.29, 0.624, 3.21, 0.482, 0.14, Oak);
        for (double a : {-1.32, 1.34})
            deskFern(g, a, -d + 0.27, 0.764, 0.528);
    } else {
        for (int sign : {-1, 1}) {
            const int n = hall ? 3 : 2;
            for (int j = 0; j < n; j++)
                pane(g, sign * (w - 0.096), hall ? -0.51 + (j - 1) * 5.69 : -2.08 + j * 4.26,
                     hall ? 2.36 : 2.04, hall ? 4.74 : 3.37, hall ? 2.55 : 1.83, sign > 0 ? 3 : 1, time);
        }
    }
    for (int j = 0; j < (hall ? 11 : 5); j++) {
        const double a = -w + (j + 0.5) * w * 2 / (hall ? 11 : 5);
        g.box(a, 0.0, h - 0.061, 0.051, 2 * d, 0.062, 0xbeb8aa);
    }
    for (int j = 0; j < (hall ? 8 : 4); j++)
        g.box(0.0, -d + (j + 0.5) * d * 2 / (hall ? 8 : 4), h - 0.058, 2 * w, 0.041, 0.059, 0xc9c3b4);
    const int sx = hall ? 5 : room ? 2 : 3, sz = hall ? 4 : room ? 2 : 3;
    for (int i = 0; i < sx; i++)
        for (int j = 0; j < sz; j++) {
            const double a = (i + 0.5) * 2 * w / sx - w, b = (j + 0.5) * 2 * d / sz - d;
            g.box(a, b, h - 0.133, 1.43, 0.357, 0.098, Charcoal);
            g.box(a, b, h - 0.148, 1.381, 0.318, 0.017, 0xe4e5de);
        }
    const double wing = room ? 0.584 : 0.944;
    g.box(0.0, d - 0.051, 0.01, 4.0 * wing * 0.53, 0.171, 2.45, Ink);
    for (int i : {-1, 1}) {
        g.box(i * wing * 0.5, d - 0.156, 0.03, wing - 0.027, 0.104, 2.342, room ? Wood : 0x82a39b);
        g.box(i * wing * 0.5, d - 0.216, 0.69, wing - 0.176, 0.021, 1.443, room ? 0x80462c : 0x465a5f);
        g.box(i * 0.146, d - 0.274, 0.86, 0.043, 0.058, 0.496, 0xe3ca8b, Steel);
    }
    g.box(0.0, d - 0.16, 2.479, 1.07, 0.092, 0.37, Ink);
    label(g, 9, 0.0, d - 0.21, 2.666, 1.032, 0.34, 2);
    label(g, 30 + p.site - nl::interiorCount, -2.43, d - 0.103, 1.72, 1.48, 0.74, 2);
    label(g, 12, 2.45, d - 0.099, 1.67, 1.92, 0.97, 2);
}

void bunks(Geometry& g) {
    constexpr uint32 cotton[] = {0x84acbe, 0xd5a97e, 0x8ba58f, 0xb29db4};
    constexpr uint32 binding[] = {0x30597a, 0x984836, 0x296a61, 0x525072};
    for (int j = 0; j < 4; j++) {
        const auto b = bunk[j];
        const double x = b.x, z = b.z, a = x > 0.0 ? 1.0 : -1.0;
        const int side = a > 0 ? 3 : 1;
        const auto piece = [&](double across, double along, double h, double w, double d, double ht, uint32 c) {
            g.box(x + across * a, z + along, h, w, d, ht, c);
        };
        // A loft frame, individual mattress with turned edge, and end ladder.
        for (double i : {-0.647, 0.647})
            for (double k : {-1.11, 1.11})
                piece(i, k, 0.016, 0.075, 0.071, 2.31, Ink);
        piece(0.0, 0.0, 1.709, 1.431, 2.37, 0.127, Ink);
        piece(0.0, 0.0, 1.842, 1.391, 2.288, 0.168, 0xffefd2);
        piece(0.0, 0.236, 1.997, 1.372, 1.788, 0.119, cotton[j]);
        piece(0.0, -0.711, 2.018, 1.354, 0.198, 0.12, binding[j]);
        for (int k = 0; k < 7; k++)
            piece(0.0, -0.38 + 0.214 * k, 2.113, 1.36, 0.018, 0.008, binding[j]);
        piece(0.04, -0.938, 2.01, 0.878, 0.33, 0.136, Chalk);
        for (double k : {-1.054, -0.295, 0.367})
            piece(-0.644, k, 1.747, 0.043, 0.039, 0.591, Tin);
        piece(-0.644, -0.34, 2.292, 0.062, 1.49, 0.063, Tin);
        piece(-0.644, -0.34, 2.155, 0.047, 1.49, 0.038, Tin);
        for (double k : {0.54, 1.01}) {
            g.rod({x - a * 0.99, z + k, 0.036}, {x - a * 0.69, z + k, 2.108}, 0.029, Ink, Steel);
        }
        for (int n = 0; n < 6; n++) {
            const double u = 0.298 + n * 0.316;
            piece(-0.99 + 0.145 * u, 0.776, u, 0.122, 0.488, 0.036, Tin);
        }
        // Desk, drawers, laptop, pencil tray, posters and book spines.
        piece(0.224, -0.245, 0.719, 0.917, 1.59, 0.066, Oak);
        piece(0.667, 0.0, 0.028, 0.052, 2.138, 1.65, 0xa57648);
        piece(0.237, -0.838, 0.013, 0.804, 0.364, 0.69, 0xe5be8b);
        for (int n = 0; n < 3; n++) {
            piece(-0.18, -0.843, 0.061 + n * 0.218, 0.035, 0.343, 0.2, 0xeed1a6);
            piece(-0.205, -0.843, 0.181 + n * 0.218, 0.025, 0.115, 0.018, Charcoal);
        }
        piece(0.54, -0.236, 1.412, 0.317, 1.59, 0.047, Oak);
        for (int k = 0; k < 12; k++) {
            const double ht = 0.111 + 0.019 * ((j * 19 + k * 7) % 7);
            piece(0.532, -0.957 + k * 0.057, 1.46, 0.203, 0.056, ht,
                  k % 3 ? cotton[(j + k) % 4] : binding[(j + k) % 4]);
            piece(0.427, -0.957 + k * 0.057, 1.486, 0.01, 0.054, 0.019, Cream);
        }
        piece(0.052, -0.218, 0.788, 0.286, 0.46, 0.017, Charcoal);
        piece(0.204, -0.218, 0.809, 0.029, 0.491, 0.307, Ink);
        label(g, 13 + j, x + 0.187 * a, z - 0.218, 0.963, 0.466, 0.249, side);
        cup(g, x + 0.186 * a, z + 0.274, 0.785, 0.043, 0.121, cotton[j]);
        piece(-0.688, -0.668, 1.721, 0.086, 0.621, 0.303, Ink);
        label(g, 17 + j, x - 0.736 * a, z - 0.665, 1.874, 0.605, 0.298, side);
        // Desk chair faces the wall. Wheels and seat are kept inside its prop.
        const double u = a * 1.86, v = z - 0.34;
        g.rod({u, v, 0.08}, {u, v, 0.444}, 0.037, Tin, Steel);
        for (int k = 0; k < 5; k++) {
            const double t = k * nl::tau / 5.0;
            g.rod({u, v, 0.149}, {u + 0.19 * std::cos(t), v + 0.19 * std::sin(t), 0.038}, 0.024, Charcoal);
        }
        g.box(u, v, 0.412, 0.415, 0.457, 0.072, binding[j]);
        g.box(u - a * 0.194, v, 0.446, 0.06, 0.401, 0.471, binding[j]);
        g.box(u - a * 0.188, v, 0.802, 0.075, 0.408, 0.042, cotton[j]);
    }
    for (int a : {-1, 1}) {
        double x = a * 2.43;
        g.box(x, 3.72, 0.016, 2.21, 0.91, 2.514, 0x9f6c44);
        for (int i = 0; i < 4; i++) {
            const double v = x - 0.822 + i * 0.548;
            g.box(v, 3.239, 0.079, 0.531, 0.052, 2.385, i % 2 ? 0xe7c490 : 0xe1bc85);
            g.box(v + (i % 2 ? -0.2 : 0.2), 3.191, 1.14, 0.028, 0.056, 0.241, Ink);
            for (int k = 0; k < 3; k++)
                g.box(v, 3.207, 2.166 + k * 0.041, 0.28, 0.025, 0.014, 0xa3794f);
        }
        g.box(x, 3.73, 2.531, 0.866, 0.591, 0.362, 0x527580);
        g.box(x, 3.73, 2.768, 0.88, 0.605, 0.039, 0x354459);
    }
    label(g, 7, -3.613, 2.534, 1.812, 1.127, 0.56, 1);
    label(g, 11, 3.611, 2.534, 1.749, 1.174, 0.58, 3);
}

void plate(Geometry& g, double x, double z, double y, int dish) {
    g.box(x, z, y, 0.548, 0.361, 0.017, 0x667983, Steel);
    g.rod({x - 0.043, z, y + 0.017}, {x - 0.043, z, y + 0.11}, 0.079, Chalk, Matte, 14, 0.137, true);
    const auto soup = dish == 0 ? 0xcc4e22u : dish == 1 ? 0xffebadu : 0xd7a33cu;
    g.rod({x - 0.043, z, y + 0.108}, {x - 0.043, z, y + 0.117}, 0.12, soup, Matte, 14, 0.12, true);
    for (int j = 0; j < 10; ++j) {
        const double t = j * 2.399, r = 0.024 + 0.007 * j;
        g.box(x - 0.043 + r * std::sin(t), z + r * std::cos(t), y + 0.117, 0.03, 0.032, 0.023,
              j % 3 ? 0xf3d987 : 0x649043);
    }
    for (double u : {0.135, 0.148})
        g.box(x + u, z, y + 0.019, 0.008, 0.263, 0.012, Wood);
    cup(g, x + 0.21, z - 0.076, y + 0.017, 0.042, 0.113, Chalk);
}

void seating(Geometry& g, const nl::TeachingPlan& p) {
    const bool cafe = kitchen(p.site);
    for (int j = 0; j < int(p.desks.size()); ++j) {
        const auto q = p.desks[j].middle;
        const double x = q.x, z = q.z;
        g.box(x, z, 0.704, 2.36, 0.98, 0.062, cafe ? 0xe2ba86 : 0xb88554);
        g.box(x, z, 0.654, 2.274, 0.899, 0.049, 0x755236);
        for (double a : {-0.985, 0.985})
            for (double b : {-0.353, 0.353})
                g.box(x + a, z + b, 0.012, 0.066, 0.068, 0.687, Charcoal, Steel);
        for (int s : {-1, 1})
            for (int a : {-1, 1}) {
                const auto& c = p.chairs[chairIndex(j, s, a)];
                chair(g, c.p, s, cafe ? (j % 3 == 1 ? 0xa65333 : 0x376a65) : 0x395477);
                if (c.person >= 0) {
                    if (cafe)
                        plate(g, c.p.x, z + 0.225 * s, 0.767, (j + a + 1) % 3);
                    else {
                        g.box(c.p.x, z + 0.211 * s, 0.767, 0.381, 0.233, 0.022, Chalk);
                        cup(g, c.p.x + 0.285, z + 0.19 * s, 0.767, 0.041, 0.126, Leaf2);
                    }
                }
            }
        if (cafe) {
            g.box(x, z, 0.77, 0.177, 0.123, 0.098, 0xcee5de);
            g.box(x, z, 0.838, 0.028, 0.095, 0.058, Chalk);
            if (j == sharedTable)
                deskFern(g, x + 0.2, z, 0.767, 0.361);
        } else {
            g.box(x, z, 0.767, 2.125, 0.047, 0.416, 0x8fb2ba);
            g.box(x, z, 1.176, 2.147, 0.056, 0.041, Aluminium);
        }
    }
}

void diningHall(Geometry& g, const nl::TeachingPlan& p) {
    g.box(0.0, -6.584, 0.012, 24.966, 3.14, 1.067, Leaf);
    g.box(0.0, -5.338, 1.05, 24.91, 0.818, 0.084, 0xe5d4b2);
    g.box(0.0, -5.008, 0.102, 24.917, 0.053, 0.075, 0x14332e);
    for (int i = -58; i <= 58; ++i)
        g.box(i * 0.209, -4.991, 0.198, 0.015, 0.062, 0.845, 0x467d70);
    g.box(0.0, -8.221, 1.05, 24.0, 0.839, 1.97, 0xcfbda4);
    for (int j = -16; j < 17; j++) {
        const double x = j * 0.731;
        g.box(x, -7.762, 1.37, 0.692, 0.091, 0.777, 0xeadfd3);
        g.box(x + 0.242, -7.683, 1.684, 0.023, 0.061, 0.163, Tin, Steel);
    }
    for (int k = 0; k < 3; ++k) {
        const double x = counter[k].x;
        for (int n = 0; n < 7; n++) {
            const double y = x + (n - 3) * 0.624;
            g.box(y, -5.42, 1.124, 0.56, 0.43, 0.059, Tin, Steel);
            g.box(y, -5.42, 1.171, 0.49, 0.36, 0.047, n % 3 == 1 ? 0x70a147 : n % 3 == 2 ? 0xde8457 : 0xf0c274);
        }
        for (int sign : {-1, 1})
            g.box(x + sign * 2.41, -5.54, 1.094, 0.106, 0.184, 2.48, Ink);
        g.box(x, -5.214, 1.19, 4.57, 0.034, 0.509, 0xb7d4d3, Window);
        g.box(x, -5.214, 1.695, 4.804, 0.044, 0.06, Tin, Steel);
        g.box(x, -5.531, 2.125, 4.99, 0.317, 1.422, Ink);
        label(g, k, x, -5.36, 2.837, 4.871, 1.319, 0);
        g.box(x, -5.42, 2.022, 4.786, 0.26, 0.072, Warm, Luminous);
        g.box(x, -5.012, 0.306, 1.575, 0.053, 0.614, Cream);
        label(g, 3, x, -4.979, 0.617, 1.548, 0.602, 0);
        for (int h = 0; h < 3; h++)
            g.box(x + 2.0, -5.093, 1.132 + h * 0.056, 0.391, 0.299, 0.034, 0x739a9c);
    }
    for (int a : {-1, 1}) {
        label(g, 4, a * 10.725, -7.382, 2.45, 2.67, 1.15, 0);
        g.box(a * 10.725, -6.87, 1.08, 2.85, 0.875, 0.564, Tin, Steel);
        for (double z : {-3.25, 2.36, 7.53})
            deskFern(g, a * (p.innerW() - 0.57), z, 0.012, 1.475);
    }
    label(g, 30 + p.site - nl::interiorCount, 0.0, -6.3, 3.978, 3.252, 0.869, 0);
    g.box(0.0, -6.42, 3.51, 3.381, 0.217, 0.966, Ink);
    for (int a : {-1, 1}) {
        label(g, 5, a * 7.07, p.innerD() - 0.12, 2.004, 4.17, 1.624, 2);
        g.box(a * 7.07, p.innerD() - 0.071, 1.122, 4.362, 0.083, 1.764, Wood);
    }
}

void studyLounge(Geometry& g, const nl::TeachingPlan& p) {
    g.box(0.0, -4.604, 0.017, 10.531, 0.89, 2.574, 0x704b35);
    for (int j = 0; j < 18; j++)
        for (int k = 0; k < 5; k++) {
            const double x = (j - 8.5) * 0.57, y = 0.156 + k * 0.471;
            g.box(x, -4.151, y, 0.544, 0.044, 0.447, (j + k) % 3 ? 0xb98a56 : 0xe6c08b);
            g.box(x, -4.12, y + 0.303, 0.147, 0.018, 0.074, Chalk);
            g.box(x + 0.192, -4.105, y + 0.123, 0.048, 0.061, 0.101, Ink);
        }
    g.box(0.0, -4.441, 2.59, 9.844, 0.322, 0.851, Ink);
    label(g, 30 + p.site - nl::interiorCount, 0.0, -4.267, 3.01, 2.21, 0.802, 0);
    for (int j : {-1, 1}) {
        label(g, j == 1 ? 8 : 22, j * 3.228, -4.267, 3.01, 2.24, 0.795, 0);
        const double x = j * (p.innerW() - 0.435);
        g.box(x, 0.57, 0.04, 0.82, 7.497, 1.02, Oak);
        g.box(x, 0.57, 1.052, 0.855, 7.537, 0.052, 0xf2e4cc);
        for (int k = 0; k < 5; k++)
            deskFern(g, x, -2.54 + k * 1.46, 1.105, 0.433);
    }
}

void make(Geometry& g, const nl::TeachingPlan& p, int time) {
    roomEnvelope(g, p, time);
    if (dorm(p.site))
        bunks(g);
    else {
        seating(g, p);
        if (kitchen(p.site))
            diningHall(g, p);
        else
            studyLounge(g, p);
    }
}

int period(int now) {
    return now < 345 || now >= 1146 ? 26 : now < 420 || now >= 1037 ? 25 : 24;
}

void furnish(Geometry& g, const nl::TeachingPlan& p, TArray<Bulb>& bulbs, const ANingliuMode& game) {
    const bool cafe = kitchen(p.site), room = dorm(p.site), lit = !p.commonRoom.dim;
    const int sx = cafe ? 5 : room ? 2 : 3, sz = cafe ? 4 : room ? 2 : 3;
    const double h = p.building().rise - 0.183;
    for (int i = 0; i < sx; i++)
        for (int j = 0; j < sz; j++) {
            const double x = (i + 0.5) * 2 * p.innerW() / sx - p.innerW(),
                         z = (j + 0.5) * 2 * p.innerD() / sz - p.innerD();
            if (lit) {
                bulbs.Add(Bulb{{x, z}, h - 0.416, cafe ? 1.66 : room ? 0.89 : 1.11, 0});
                g.box(x, z, h - 0.153, 1.381, 0.318, 0.022, 0xfff1d6, Luminous);
            }
        }
    if (room && game.Edition.bed >= 0 && !game.bSandbox) {
        const auto at = bunk[game.Edition.bed];
        const double a = at.x > 0.0 ? 1.0 : -1.0;
        const int side = a > 0.0 ? 3 : 1;
        const double x = at.x + 0.044 * a, z = at.z + 0.171;
        g.box(at.x - 0.062 * a, at.z + 0.759, 0.025, 0.573, 0.498, 0.594, 0x507682);
        g.box(at.x - 0.062 * a, at.z + 0.759, 0.474, 0.599, 0.513, 0.045, 0x254b64);
        g.box(at.x - 0.062 * a, at.z + 0.759, 0.612, 0.085, 0.293, 0.066, Ink);
        if (game.Edition.caption >= 0) {
            g.box(x, z, 0.791, 0.039, 0.296, 0.175, 0x834830);
            label(g, 10, x - 0.022 * a, z, 0.889, 0.265, 0.135, side);
        }
        if (game.Edition.done()) {
            g.box(at.x + 0.148 * a, at.z + 0.136, 1.458, 0.038, 0.41, 0.231, Oak);
            label(g, 11, at.x + 0.124 * a, at.z + 0.136, 1.578, 0.398, 0.198, side);
        }
    }
    if (cafe && game.Tray >= 0 && p.seat >= 0) {
        const auto& seat = p.chairs[p.seat];
        const auto& desk = p.desks[seat.desk];
        plate(g, seat.p.x, desk.middle.z + 0.225 * seat.slot, 0.767, game.Tray);
    }
}
} // namespace commonsMesh
