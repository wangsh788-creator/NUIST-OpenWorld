#pragma once
#include "CampusSim.h"

namespace nl::itemart {

// Author in centimetres: +x right, +y forward, +z up. Convert to the CAMPUS
// model coordinates only when writing the shared runtime mesh buffer.
struct P {
    double x = 0, y = 0, z = 0;

    P operator+(P b) const { return {x + b.x, y + b.y, z + b.z}; }

    P operator-(P b) const { return {x - b.x, y - b.y, z - b.z}; }

    P operator*(double v) const { return {x * v, y * v, z * v}; }

    double dot(P b) const { return x * b.x + y * b.y + z * b.z; }

    P cross(P b) const { return {y * b.z - z * b.y, z * b.x - x * b.z, x * b.y - y * b.x}; }

    double len() const { return std::sqrt(dot(*this)); }

    P unit() const { return *this * (1.0 / std::max(1.0e-12, len())); }
};

inline constexpr P X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1};
using RGB = uint32_t;
constexpr RGB navy = 0x173656, blue = 0x116a91, teal = 0x25969e, sky = 0x77e6f9, cream = 0xffefc8;
constexpr RGB ivory = 0xfff8e6, amber = 0xe9a643, gold = 0xffda77, red = 0xd84949, coral = 0xf77061;
constexpr RGB ink = 0x14243e, indigo = 0x514696, orchid = 0x9f8ade, pearl = 0xf1eafe, bronze = 0xae6336;
constexpr RGB bamboo = 0xc58855, leaf = 0x61ceb3;

struct Mesh {
    std::vector<float> xyz, norm, uv;
    std::vector<uint8_t> color;
    std::vector<uint32_t> index;

    uint32_t count() const { return uint32_t(color.size() / 4); }

    void put(P p, P n, RGB c, float u = 0, float v = 0) {
        xyz.insert(xyz.end(), {float(p.x * 0.01), float(p.z * 0.01), float(-p.y * 0.01)});
        norm.insert(norm.end(), {float(n.x), float(n.z), float(-n.y)});
        uv.insert(uv.end(), {u, v});
        color.insert(color.end(), {uint8_t(c >> 16), uint8_t(c >> 8), uint8_t(c), 255});
    }

    void tri(P a, P b, P c, RGB tint) {
        const P n = (b - a).cross(c - a).unit();
        const auto j = count();
        put(a, n, tint);
        put(b, n, tint, 1, 0);
        put(c, n, tint, 0, 1);
        index.insert(index.end(), {j, j + 1, j + 2});
    }

    void quad(P a, P b, P c, P d, RGB tint, P na = {}, P nb = {}) {
        if (na.dot(na) < 0.5)
            na = nb = (b - a).cross(c - a).unit();
        const auto j = count();
        put(a, na, tint);
        put(b, nb, tint, 1, 0);
        put(c, nb, tint, 1, 1);
        put(d, na, tint, 0, 1);
        index.insert(index.end(), {j, j + 1, j + 2, j, j + 2, j + 3});
    }

    void sheet(P p, P u, P v, RGB c) { quad(p - u - v, p + u - v, p + u + v, p - u + v, c); }

    void basisBox(P p, P a, P b, P d, RGB c) {
        sheet(p + d, a, b, c);
        sheet(p - d, b, a, c);
        sheet(p + a, b, d, c);
        sheet(p - a, d, b, c);
        sheet(p + b, d, a, c);
        sheet(p - b, a, d, c);
    }

    void box(P p, P size, RGB c) { basisBox(p, X * (size.x * 0.5), Y * (size.y * 0.5), Z * (size.z * 0.5), c); }

    // Extruded rounded rectangle in a local orthogonal plane.
    void panel(P p, P u, P v, double span, double height, double depth, double radius, RGB c, int steps = 4) {
        const P n = u.cross(v), d = n * (depth * 0.5);
        const double r = std::min({radius, 0.499 * span, 0.499 * height});
        const int countArc = 4 * (steps + 1);
        auto corner = [&](int i) {
            const int side = (i % (countArc)) / (steps + 1);
            const double t = (side + double(i % (steps + 1)) / steps) * tau * 0.25;
            return u * ((side == 0 || side == 3 ? 1.0 : -1.0) * (span * 0.5 - r) + r * std::cos(t)) +
                   v * ((side < 2 ? 1.0 : -1.0) * (height * 0.5 - r) + r * std::sin(t));
        };
        for (int i = 0; i < countArc; ++i) {
            const P a = p + corner(i), b = p + corner(i + 1);
            tri(p + d, a + d, b + d, c);
            tri(p - d, b - d, a - d, c);
            quad(a - d, b - d, b + d, a + d, c);
        }
    }

    void tube(P a, P b, double r, RGB c, int slices = 9, bool caps = true) {
        const P n = (b - a).unit(), u = n.cross(std::abs(n.z) < 0.84 ? Z : Y).unit(), v = n.cross(u);
        auto ring = [&](int i) {
            return u * std::cos(tau * i / slices) + v * std::sin(tau * i / slices);
        };
        for (int j = 0; j < slices; ++j) {
            const P x = ring(j), y = ring(j + 1);
            quad(a + x * r, a + y * r, b + y * r, b + x * r, c, x, y);
            if (caps) {
                tri(a, a + y * r, a + x * r, c);
                tri(b, b + x * r, b + y * r, c);
            }
        }
    }

    void loop(P p, P u, P v, double radius, double gauge, RGB colorIn, int countIn = 16) {
        auto pt = [&](int i) {
            return p + u * (radius * std::cos(tau * i / countIn)) + v * (radius * std::sin(tau * i / countIn));
        };
        for (int i = 0; i < countIn; ++i)
            tube(pt(i), pt(i + 1), gauge, colorIn, 5, false);
    }
};

inline P plane(double t) {
    return {std::cos(t), 0.0, std::sin(t)};
}

inline P circle(double t) {
    return {std::cos(t), std::sin(t), 0.0};
}

inline RGB tint(RGB c, double f) {
    auto ch = [&](int i) {
        return uint32_t(clamp(((c >> i) & 255u) * f, 0.0, 255.0));
    };
    return ch(16) << 16 | ch(8) << 8 | ch(0);
}

inline void cone(Mesh& m, P a, P b, double r, double s, RGB color, int count = 14) {
    const P axis = (b - a).unit();
    const P u = axis.cross(std::abs(axis.z) > 0.92 ? Y : Z).unit(), v = axis.cross(u);
    auto at = [&](int n) {
        return u * std::cos(tau * n / count) + v * std::sin(tau * n / count);
    };
    for (int k = 0; k < count; ++k) {
        const auto p = at(k), q = at(k + 1);
        m.quad(a + p * r, a + q * r, b + q * s, b + p * s, color, (p + axis * ((r - s) / (b - a).len())).unit(),
               (q + axis * ((r - s) / (b - a).len())).unit());
        m.tri(a, a + q * r, a + p * r, color);
        m.tri(b, b + p * s, b + q * s, color);
    }
}

inline void bead(Mesh& m, P p, P size, RGB color, int count = 10, int rows = 6) {
    const auto first = m.count();
    for (int j = 0; j <= rows; ++j) {
        const double a = halfTurn * (double(j) / rows - 0.5);
        for (int i = 0; i < count; ++i) {
            const P dir = circle(tau * i / count) * std::cos(a) + Z * std::sin(a);
            const P q = {dir.x * size.x, dir.y * size.y, dir.z * size.z};
            const P normal = {dir.x / size.x, dir.y / size.y, dir.z / size.z};
            m.put(p + q, normal.unit(), color);
            if (j > 0) {
                const uint32_t x = first + (j - 1) * count + i, y = first + (j - 1) * count + (i + 1) % count;
                if (j > 1)
                    m.index.insert(m.index.end(), {x, y, y + count});
                if (j < rows)
                    m.index.insert(m.index.end(), {x, y + count, x + count});
            }
        }
    }
}

inline void star(Mesh& m, P p, double r, double depth, RGB color, int petals = 5, double angle = 0.0) {
    const auto pt = [&](int i) {
        return p + plane(0.25 * tau + angle + i * halfTurn / petals) * (r * (i % 2 ? 0.49 : 1.0));
    };
    for (int i = 0; i < petals * 2; ++i) {
        m.tri(p - Y * depth, pt(i), pt(i + 1), tint(color, i % 2 ? 0.84 : 1.11));
        m.tri(p + Y * depth, pt(i + 1), pt(i), tint(color, i % 2 ? 1.11 : 0.84));
    }
}

inline void cloud(Mesh& m, P p, double size, RGB c) {
    bead(m, p + X * (size * -0.35) + Z * (-size * 0.05), {size * 0.32, size * 0.16, size * 0.235}, c);
    bead(m, p + Z * (size * 0.078), {size * 0.33, size * 0.207, size * 0.339}, c);
    bead(m, p + X * (size * 0.32), {size * 0.247, size * 0.185, size * 0.253}, c);
    m.panel(p - Z * (size * 0.175), X, Z, size * 1.1, size * 0.22, size * 0.26, size * 0.09, c, 3);
}

inline void crescent(Mesh& m, P p, double r, double depth, double facing, RGB color, RGB border) {
    auto pt = [&](int i, double reach) {
        const double a = halfTurn * (i / 28.0 - 0.5);
        return p + X * ((0.38 - reach * std::cos(a)) * r * facing) + Z * (r * std::sin(a));
    };
    for (int i = 0; i < 28; ++i) {
        const P a = pt(i, 1.38), b = pt(i + 1, 1.38), c = pt(i + 1, 0.66), d = pt(i, 0.66), off = Y * depth;
        for (double sign : {-1.0, 1.0}) {
            const P shift = off * sign;
            if (i == 0)
                m.tri(a + shift, b + shift, c + shift, color);
            else if (i == 27)
                m.tri(a + shift, b + shift, d + shift, color);
            else
                m.quad(a + shift, b + shift, c + shift, d + shift, color);
        }
        m.quad(a - off, b - off, b + off, a + off, border);
        m.quad(c - off, d - off, d + off, c + off, border);
        m.tube(a, b, r * 0.028, border, 5, false);
    }
}

inline void tassel(Mesh& m, P top, double length, RGB c) {
    const P knot = top - Z * (length * 0.39);
    m.tube(top, knot, 0.16, c, 6);
    bead(m, knot, {0.74, 0.74, 1.14}, amber);
    cone(m, knot - Z * 0.78, top - Z * length, 0.47, 1.36, c, 10);
    m.tube(knot - Z * 1.01, knot - Z * 1.68, 0.61, gold, 8);
    for (int j = 0; j < 6; ++j) {
        const P d = circle(tau * j / 6.0);
        m.tube(knot - Z * 1.92 + d * 0.69, top - Z * (length + 0.21) + d * 1.43, 0.096, tint(c, 1.24), 5);
    }
}

struct Model {
    Mesh body, trim, light, mobile;
    P pivot{};
    static constexpr int total = 8;

    size_t triangles() const {
        return (body.index.size() + trim.index.size() + light.index.size() + mobile.index.size()) / 3;
    }

    void build(int id, bool stowed = false) {
        *this = Model{};
        switch (id) {
            case 1:
                cloudStars();
                break;
            case 2:
                moonFan();
                break;
            case 3:
                brush();
                break;
            case 4:
                parasol(stowed);
                break;
            case 5:
                pinwheel();
                break;
            case 6:
                journal();
                break;
            case 7:
                balloon();
                break;
            case 8:
                moonChime();
                break;
            default:
                break;
        }
    }

    // A floating column of light, stars and curling clouds.
    void cloudStars() {
        body.tube(Z * -13.0, Z * 10.0, 1.79, navy, 14);
        for (double h : {-13.0, -10.2, 7.1, 9.8})
            trim.tube(Z * h, Z * (h + 0.97), 2.08, amber, 14);
        for (int i = 0; i < 6; ++i) {
            const double h = i * 2.48 - 8.7;
            body.tube(Z * h, Z * (h + 1.17), 1.87, teal, 12);
        }
        bead(trim, Z * -14.0, {2.23, 2.23, 2.53}, gold);
        star(light, Z * -15.8, 3.72, 1.32, sky, 4, 0.2);
        light.panel(Z * 40.0, X, Z, 6.35, 56.0, 2.1, 3.12, 0x48ddfb);
        for (double side : {-1.0, 1.0}) {
            light.panel(Z * 40.0 + Y * (side * 1.09), X, Z, 2.64, 53.0, 0.25, 1.29, ivory);
            for (int i = 0; i < 4; ++i) {
                auto trail = [&](int n) {
                    const double t = (n * 0.04 + i) * 1.48;
                    return Z * (18.0 + t * 7.27) + P{std::sin(t + side) * 4.7, std::cos(t + side) * 2.76, 0.0};
                };
                for (int j = 0; j < 25; ++j)
                    light.tube(trail(j), trail(j + 1), 0.265, i % 2 ? cream : sky, 5, false);
            }
            cloud(body, Z * 12.0 + X * (side * 6.2), 5.4, 0x7ce7ea);
            auto curl = [&](int n) {
                const double t = double(n) / 22;
                return P{side * (8.0 + (1.0 - t) * 6.6 * std::cos(t * 7.92)), 0.0,
                         15.0 + (1.0 - t) * 6.6 * std::sin(t * 7.92)};
            };
            for (int n = 0; n < 22; ++n)
                trim.tube(curl(n), curl(n + 1), 0.42, gold, 7, false);
        }
        cloud(body, Z * 13.0, 6.6, ivory);
        star(trim, Z * 65.3, 9.1, 2.35, gold, 5, 0.15);
        for (double d : {-1.0, 1.0})
            star(light, Z * 65.3 + Y * (2.13 * d), 4.6, 0.91, cream, 5, 0.15);
        for (int i = 0; i < 3; ++i) {
            const P origin = Z * (24.0 + 12.0 * i) + X * ((i % 2 ? 1.0 : -1.0) * 5.9);
            star(light, origin, 3.1, 0.72, cream, 4, 0.15);
            light.tube(origin, origin - X * ((i % 2 ? 1.0 : -1.0) * 3.8), 0.21, sky, 5);
        }
    }

    void moonFan() {
        body.tube(Z * -14.0, Z * 17.0, 1.22, 0x633f34, 12);
        for (double h : {-13.8, -11.8, 8.0, 10.0, 13.8})
            trim.tube(Z * h, Z * (h + 0.77), 1.45, gold, 12);
        pivot = Z * -13.8;
        tassel(mobile, {}, 12.81, red);
        const P p = Z * 29.4;
        constexpr double r = 17.9;
        body.tube(p - Y * 0.39, p + Y * 0.39, r, navy, 48);
        trim.loop(p, X, Z, r, 0.47, amber, 48);
        for (double side : {-1.0, 1.0}) {
            const P face = p + Y * (side * 0.43);
            body.loop(face, X, Z, r - 1.18, 0.14, 0x6caec7, 40);
            for (int i = 0; i < 16; ++i) {
                const P dir = plane(tau * i / 16.0);
                body.tube(face + dir * 11.6, face + dir * (r - 1.3), 0.098, 0x285274, 5, false);
            }
            crescent(trim, face - X * 1.16 + Y * (side * 0.27), 10.57, 0.25, side, gold, amber);
            star(light, face + X * (side * 5.58) + Z * 4.15 + Y * (side * 0.38), 3.31, 0.29, cream);
            star(trim, face + X * (side * 8.76) - Z * 3.4 + Y * (side * 0.34), 1.94, 0.24, gold, 4, 0.26);
            star(light, face + X * (side * 2.45) - Z * 1.3 + Y * (side * 0.34), 1.26, 0.21, cream, 4);
            for (int i = 0; i < 17; ++i) {
                const double phase = i * 7.2;
                const P q = face + plane(phase) * (13.31 + 1.64 * std::cos(i * 3.47));
                bead(trim, q + Y * (side * 0.155), {0.23, 0.15, 0.23}, i % 2 ? gold : cream, 5, 3);
            }
            cloud(body, face + X * (side * 3.21) - Z * 10.8 + Y * (side * 0.56), 4.62, 0x92d8df);
        }
        star(trim, Z * 11.0, 3.1, 1.75, gold, 4, 0.1);
    }

    void brush() {
        body.tube(Z * -30.0, Z * 22.0, 1.92, bamboo, 16);
        for (int n = 0; n < 10; ++n) {
            const auto off = circle(tau * n / 10) * 1.93;
            body.tube(Z * -27.0 + off, Z * 17.0 + off, 0.056, n % 2 ? 0xdaa975 : 0xb77747, 4, false);
        }
        for (double h : {-30.0, -19.0, 1.0, 16.0, 20.0}) {
            body.tube(Z * h, Z * (h + 1.24), 2.08, bronze, 16);
            trim.tube(Z * (h + 0.89), Z * (h + 1.36), 2.13, gold, 16);
        }
        body.tube(Z * -32.0, Z * -28.0, 2.26, ink, 16);
        trim.loop(Z * -34.0, X, Z, 2.28, 0.41, bronze, 16);
        pivot = Z * -36.0;
        tassel(mobile, {}, 12.0, 0xb33237);
        cone(body, Z * 21.0, Z * 26.0, 2.16, 3.68, ink, 18);
        trim.tube(Z * 25.0, Z * 26.4, 3.89, gold, 18);
        cone(body, Z * 26.4, Z * 32.0, 3.63, 4.22, ivory, 18);
        cone(body, Z * 32.0, Z * 38.0, 4.22, 3.15, cream, 18);
        cone(body, Z * 38.0, Z * 40.6, 3.15, 2.52, 0x91a5b1, 18);
        cone(body, Z * 40.6, Z * 46.0 + X * 0.46, 2.52, 1.38, ink, 18);
        cone(body, Z * 46.0 + X * 0.46, Z * 50.2 + X * 1.97, 1.38, 0.156, ink, 18);
        for (int i = 0; i < 12; ++i) {
            const auto a = circle(tau * i / 12);
            const P q = Z * 32.0 + a * 4.22;
            body.tube(q, Z * 26.4 + a * 3.64, 0.082, 0xe0bd87, 4, false);
            body.tube(q, Z * 38.0 + a * 3.15, 0.095, i % 3 ? 0xe0bd87 : 0x547083, 4, false);
        }
    }

    void parasol(bool folded) {
        body.tube(Z * -14.0, Z * 80.0, 1.02, bronze, 12);
        body.tube(Z * -15.0, Z * 7.0, 1.48, bamboo, 14);
        for (double h : {-15.0, -12.0, 4.0, 6.0})
            trim.tube(Z * h, Z * (h + 0.83), 1.6, gold, 14);
        if (folded) {
            for (int n = 0; n < 16; ++n) {
                const auto a = circle(tau * n / 16), b = circle(tau * (n + 1) / 16);
                const double r = n % 2 ? 4.46 : 6.92, s = n % 2 ? 6.92 : 4.46;
                const auto color = n % 2 ? coral : red;
                body.quad(Z * 19.0 + a * r, Z * 19.0 + b * s, Z * 21.0 + b * s, Z * 21.0 + a * r, cream);
                body.quad(Z * 21.0 + a * r, Z * 21.0 + b * s, Z * 74.0 + b * 2.18, Z * 74.0 + a * 2.18, color);
                body.tri(Z * 74.0 + a * 2.18, Z * 74.0 + b * 2.18, Z * 77.0, 0xbc3647);
            }
            body.tube(Z * 35.0, Z * 39.0, 5.93, 0xbe3943, 16);
            trim.tube(Z * 37.1, Z * 38.0, 6.05, amber, 16);
            bead(trim, Z * 80.0, {1.55, 1.55, 2.4}, gold);
            return;
        }
        constexpr int sides = 32;
        body.tube(Z * 19.5, Z * 25.8, 1.28, red, 12);
        for (double h : {19.2, 21.2, 25.6})
            trim.tube(Z * h, Z * (h + 0.56), 1.42, gold, 12);
        auto point = [&](int i, double r) {
            const double t = tau * i / sides;
            const double rib = 0.5 + 0.5 * std::cos(8.0 * t);
            const double span = (52.9 + 2.25 * rib) * r;
            return circle(t) * span + Z * (92.4 - 17.2 * r - 6.2 * r * r + 1.79 * r * std::sin(8.0 * t + 0.31));
        };
        for (int i = 0; i < sides; ++i) {
            const auto c = i % 4 < 2 ? coral : 0xf05d56;
            body.tri(Z * 92.4, point(i, 0.40), point(i + 1, 0.40), i % 2 ? red : 0xe74b4a);
            for (int k = 0; k < 4; ++k) {
                constexpr double d[] = {0.40, 0.73, 0.87, 0.95, 1.0};
                const double a = d[k], b = d[k + 1];
                body.quad(point(i, a), point(i, b), point(i + 1, b), point(i + 1, a),
                          k == 3   ? cream
                          : k == 1 ? 0xe64b4b
                                   : c);
            }
            const P end = point(i, 1.0);
            body.tube(end, point(i + 1, 1.0), 0.28, 0xe8a55e, 5, false);
            if (i % 2 == 0) {
                const P middle = point(i, 0.53) - Z * 0.35;
                body.tube(Z * 91.1, middle, 0.41, bronze, 6);
                body.tube(middle, end, 0.32, bamboo, 6);
                body.tube(middle, Z * 55.0, 0.32, bronze, 6);
                bead(trim, end, {0.74, 0.74, 0.88}, gold, 7, 4);
            }
            if (i % 4 == 1) {
                const P mid = point(i, 0.8) + Z * 0.34;
                const P radial = circle(tau * i / sides), side = Z.cross(radial);
                for (int j = 0; j < 5; ++j) {
                    const auto dir = plane(tau * j / 5.0);
                    const P shift = (radial - Z * 0.52) * dir.x + side * dir.z;
                    bead(body, mid + shift * 2.0, {1.41, 1.41, 0.84}, ivory, 7, 4);
                }
                bead(trim, mid + Z * 0.48, {0.98, 0.98, 0.88}, gold, 7, 4);
            }
        }
        body.tube(Z * 77.0, Z * 92.9, 0.94, bamboo, 10);
        trim.tube(Z * 90.0, Z * 93.2, 2.1, amber, 12);
        bead(trim, Z * 93.5, {2.25, 2.25, 2.33}, gold);
        pivot = point(1, 1.0);
        tassel(mobile, {}, 13.2, red);
    }

    void pinwheel() {
        body.tube(Z * -14.0, Z * 43.0, 1.18, bamboo, 12);
        trim.tube(Z * -14.0, Z * -12.0, 1.33, amber, 12);
        trim.tube(Z * 40.0, Z * 43.5, 1.36, gold, 12);
        body.tube(Z * 42.0 - Y * 1.64, Z * 42.0 + Y * 6.3, 1.2, navy, 12);
        pivot = Z * 42.0 + Y * 5.28;
        constexpr RGB colors[] = {0x24b0cd, leaf, 0xffcb48, coral};
        for (int i = 0; i < 4; ++i) {
            const P u = plane(tau * i / 4.0), v = plane(tau * (i + 1) / 4.0);
            const P base = u * 0.72 + v * 0.76;
            const P tip = u * 17.7 - v * 7.3;
            const P corner = u * 17.93 + v * 7.86;
            mobile.tri(base, tip, corner, colors[i]);
            const P end = Y * 1.48 + v * 1.26;
            auto fold = [&](int j) {
                const double t = j * 0.125;
                return corner * (1.0 - t) + end * t + v * (std::sin(t * halfTurn) * 3.7) +
                       Y * (std::sin(t * halfTurn) * 5.0);
            };
            for (int j = 0; j < 8; ++j)
                mobile.tri(base, fold(j), fold(j + 1), tint(colors[i], 0.93 - 0.22 * std::cos(j * 0.68)));
            mobile.tube(tip, corner, 0.14, ivory, 5);
            star(mobile, u * 14.0 - v * 2.3 + Y * 0.24, 1.51, 0.25, ivory, 4, 0.4);
        }
        bead(mobile, Y * 1.33, {2.88, 1.82, 2.88}, gold);
        star(mobile, Y * 3.13, 1.84, 0.42, cream, 5);
        bead(mobile, Y * (-1.27), {2.05, 1.37, 2.05}, amber);
    }

    void journal() {
        const P p = Z * 9.4 - X * 5.8;
        body.panel(p, X, Z, 18.32, 25.78, 2.78, 0.68, cream);
        body.tube(p - X * 9.21 - Z * 13.36, p - X * 9.21 + Z * 13.36, 1.87, 0x144354, 14);
        for (double h : {-11.0, -8.6, 8.6, 11.0})
            trim.tube(p - X * 9.21 + Z * h, p - X * 9.21 + Z * (h + 0.47), 1.945, amber, 12);
        for (double s : {-1.0, 1.0}) {
            const P face = p + Y * (s * 1.61);
            body.panel(face, X, Z, 19.65, 26.72, 0.44, 0.74, 0x095566);
            const auto q = face + Y * (s * 0.252);
            for (double x : {-8.0, 8.0})
                trim.box(q + X * x, {0.19, 0.091, 23.58}, gold);
            for (double z : {-11.8, 11.8})
                trim.box(q + Z * z, {16.17, 0.091, 0.19}, gold);
            auto inkLine = [&](double x, double z, double u, double v, double r = 0.134) {
                trim.tube(q + P{x, 0, z}, q + P{u, 0, v}, r, gold, 6);
            };
            for (double x : {-5.2, -4.1, -2.27, -1.34, 1.34, 2.27, 4.1, 5.2})
                inkLine(x, -3.0, x, 2.6);
            inkLine(-6.3, 2.75, 6.3, 2.75);
            inkLine(-6.0, -3.0, 6.0, -3.0);
            inkLine(-6.3, 3.05, 0.0, 5.84);
            inkLine(6.3, 3.05, 0.0, 5.84);
            inkLine(-6.63, -3.9, 6.63, -3.9);
            star(trim, q + Z * 8.26, 1.61, 0.36, cream);
            for (double x : {-3.2, -1.6, 0.0, 1.6, 3.2})
                inkLine(x - 0.36, -7.8, x + 0.36, -7.8, 0.28);
        }
        for (int j = 0; j < 6; ++j) {
            const double y = (j - 2.5) * 0.426;
            body.box(p + P{9.17, y, 0.0}, {0.065, 0.059, 24.66}, 0xd7b782);
        }
        const P tag = p - X * 3.4 - Z * 12.31;
        body.box(tag - Z * 2.29, {2.12, 0.22, 5.23}, red);
        body.tri(tag - Z * 4.9 - X * 1.06, tag - Z * 4.9, tag - Z * 6.2 - X * 1.06, red);
        body.tri(tag - Z * 4.9 + X * 1.06, tag - Z * 4.9, tag - Z * 6.2 + X * 1.06, red);
    }

    void balloon() {
        body.tube(Z * -8.0, Z * 3.4, 0.38, 0xf5de9e, 8);
        body.loop(Z * -9.0, X, Z, 1.8, 0.29, coral, 14);
        pivot = Z * 2.8;
        P previous{};
        for (int n = 1; n <= 18; ++n) {
            const double t = n / 18.0;
            const P next = Z * (57.0 * t) + P{std::sin(t * tau) * 1.32, 1.76 * std::sin(t * halfTurn), 0};
            mobile.tube(previous, next, 0.177, ivory, 5, false);
            previous = next;
        }
        const P mid = Z * 79.0;
        bead(mobile, mid, {17.2, 17.2, 21.7}, 0x39b6df, 24, 14);
        cone(mobile, Z * 55.3, Z * 59.9, 1.64, 2.19, 0x278fca, 12);
        for (double s : {-1.0, 1.0}) {
            cloud(mobile, mid + Y * (s * 16.58), 12.0, ivory);
            star(mobile, mid + P{6.38, s * 14.74, 7.24}, 2.49, 0.9, cream);
            bead(mobile, Z * 56.31 + X * (s * 2.24), {2.5, 1.04, 1.7}, gold);
            const P a = Z * 55.62 + X * (s * 0.75);
            mobile.quad(a, a + X * s, a + X * (s * 2.26) - Z * 6.39, a + X * (s * 1.01) - Z * 5.92, coral);
            bead(mobile, mid + P{-8.68, s * 11.45, 11.84}, {1.37, 1.79, 3.14}, 0xa3eff9);
        }
        bead(mobile, Z * 56.3, {1.21, 1.36, 1.25}, coral);
    }

    // Paired moon ornaments on a common ring. No gameplay collision.
    void moonChime() {
        body.tube(Z * -9.0, Z * 11.0, 1.42, indigo, 12);
        for (double z : {-9.0, -6.0, 7.0, 10.0})
            trim.tube(Z * z, Z * (z + 0.71), 1.68, gold, 12);
        trim.loop(Z * 15.0, X, Z, 4.3, 0.72, amber, 22);
        trim.loop(Z * 32.0, X, Z, 14.6, 0.55, amber, 44);
        for (double s : {-1.0, 1.0}) {
            const P q = Z * (32.4 + s * 2.31) + X * (s * 5.89) + Y * (s * 1.12);
            crescent(body, q, 14.88, 0.715, -s, indigo, orchid);
            for (double d : {-1.0, 1.0}) {
                crescent(light, q + Y * (d * 0.839) + X * (s * 0.41), 13.92, 0.157, -s, pearl, orchid);
                const P center = q + X * (s * 5.98) + Y * (d * 1.27);
                star(trim, center, 2.53, 0.44, amber, 4, 0.28);
                bead(body, center + Y * (d * 0.45), {0.83, 0.68, 0.83}, orchid);
            }
        }
        star(trim, Z * 32.0, 8.62, 1.85, gold, 5, -0.12);
        for (double s : {-1.0, 1.0})
            star(light, Z * 32.0 + Y * (s * 1.58), 4.6, 0.73, cream, 5, -0.12);
        bead(trim, Z * -9.8, {2.04, 2.04, 2.01}, gold);
        pivot = Z * -10.0;
        tassel(mobile, {}, 15.2, indigo);
    }
};
} // namespace nl::itemart
