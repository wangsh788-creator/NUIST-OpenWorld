#pragma once
#include "CampusBus.h"
#include <string_view>

namespace nl::busart {

// Author in metres: +x right, +y forward, +z up. Convert to the CAMPUS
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
constexpr RGB navy = 0x12364c, blue = 0x1178bd, water = 0x39c6d2, ice = 0xd2f4f4, milk = 0xf3f7f4;
constexpr RGB tyre = 0x1b222c, seal = 0x12202b, rail = 0x9aaeb8, alum = 0xc3d1d7, ink = 0x243846;
constexpr RGB warm = 0xffe4a1, gold = 0xffbf53, cold = 0xd6f5ff, seatBlue = 0x1d6388, fog = 0xc9dfeb;

struct Mesh {
    std::vector<float> xyz, norm, uv;
    std::vector<uint8_t> color;
    std::vector<uint32_t> index;

    uint32_t count() const { return uint32_t(color.size() / 4); }

    void put(P p, P n, RGB c, float u = 0, float v = 0) {
        xyz.insert(xyz.end(), {float(p.x), float(p.z), float(-p.y)});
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

// Original single-line route lettering. Pairs give pen coordinates on a
// 16-by-16 grid. A space lifts the pen. No font or texture asset is needed.
inline const char* strokes(char16_t code) {
    switch (code) {
        case u'0':
            return "3251a1c2d4dbcdae5e3d2b2432";
        case u'1':
            return "35727e 3ece";
        case u'2':
            return "244352b2d4d6c72ede";
        case u'3':
            return "22d287 67b7d9dcbe4e2c";
        case u'4':
            return "cec22aea";
        case u'5':
            return "d23237a7c8dbbd4e2c";
        case u'6':
            return "b16244282b4eaeccc9a76728";
        case u'7':
            return "22d26e";
        case u'8':
            return "52a2c4c5a757353452 57292c4ebedcd9a7";
        case u'9':
            return "cc9e6e ccd8c4b252343658b8d6";
        case u'E':
            return "d2222ede 27b7";
        case u'N':
            return "2e22ded2";
        case u'U':
            return "222b5eaeDbd2";
        case u'I':
            return "32c2 828e 3ece";
        case u'S':
            return "d3b252343557a8d9dcbe4e2d";
        case u'T':
            return "12e2 828e";
        case u'P':
            return "2e22b2d4d6b828";
        case u'L':
            return "222ede";
        case u'O':
            return "52a2c4ccae5e3c3452";
        case u'A':
            return "1e72ee 4aaa";
        case u'B':
            return "2e22a2c4b727 b7d9dcbe2e";
        case u'M':
            return "2e2279d2de";
        case u'C':
            return "d4b242242b4dbeDc";
        case u'R':
            return "2e22b2d4d6b828 88de";
        case u'X':
            return "22de d22e";
        case u':':
            return "8485 8a8b";
        case u'-':
            return "37c7";
        case u'东':
            return "13e3 7128c8 858e6e 5a2d baed";
        case u'苑':
            return "13e3 5155 b1b5 4619 37776a4d1e 395b 97e7ebca 979daedeeeec";
        case u'南':
            return "13e3 8185 151e 15e5eece 5677 b697 48c8 4bcb 888e";
        case u'门':
            return "2143 151e 62d2debe";
        case u'文':
            return "7183 14e4 44689bee c4a87b1e";
        case u'德':
            return "4114 4619 383e 53e3 a1a5 55e5e85855 8588 b5b8 5aea 6c5e 8c8edeec abbc dcee";
        case u'楼':
            return "1454 313e 3519 3558 65e5 a1a8 7284 d2c4 9568 b5e8 69e9 a87bbcde d9ac7e5e";
        case u'气':
            return "4125 33d3 45c5 27b7ccdeeeec";
        case u'象':
            return "6124 43b395 35d5d83835 8588 885a2b 789aabae8e 896b3d 9b7d4e d9ba aaccee";
        case u'北':
            return "1666 616e 1c6a a1acbdedeb e4a7";
        case u'体':
            return "5117 353e 54e4 a1ae 946b b4ed 7cCc";
        case u'育':
            return "7182 13e3 6336c6 a4d7 383d2f 38c8ceae 3aca 3ccc";
        case u'馆':
            return "3114 235345 363d5b 91b2 63e3e5 6365 76d6d979 767e 7bebee7e";
        case u'路':
            return "1262661612 464c 4969 292c 1d6c a175 93e3c679 94b6f9 8aeaee8e8a";
        case u'国':
            return "12e2ee1e12 44c4 48c8 3bcb 848b a9ba";
        case u'际':
            return "121e 12523557594a2a 72d2 66e6 a6ae8e 795d c9ed";
        case u'教':
            return "1363 4146 1686 825719 39795b5e3e 1c8a b187 a4f4 d4cc9e 97baee";
        case u'学':
            return "2234 6274 d2a4 15e5e7 1517 48c88a 1beb 8a8e6e";
        case u'院':
            return "121e 12523557594a2a 91b2 63e3e5 6365 76d6 68f8 989b8d6e c8cddefefc";
        case u'行':
            return "5114 5619 393e 72d2 66e6 b6be9e";
        case u'政':
            return "1262 424c 4777 272c 1d7b b187 a4f4 d4cc9e 97baee";
        case u'环':
            return "1252 1757 1c5b 323b 62e2 b28669 a6ae b6ed";
        case u'线':
            return "311444 521857 1b5a 74e3 77e6 91a9ccdeeeec c1d2 e8bc7e";
        case u'下':
            return "12e2 727e 85da";
        case u'一':
            return "17e7";
        case u'站':
            return "3143 1555 275b 655c 1d7b a1a8 a4e4 88d8de8e88";
        case u'车':
            return "13e3 6128d8 787e 1beb";
        case u' ':
            return "";
        default:
            return "22d2de2e22 22de";
    }
}

inline void label(Mesh& m, P middle, P across, P up, std::u16string_view text, double height, RGB c,
                  double width = 0.075) {
    const P normal = across.cross(up).unit();
    const auto pitch = [](char16_t a) {
        return a == u' ' ? 0.42 : a < 128 ? 0.78 : 1.10;
    };
    double total = 0.0;
    for (auto a : text)
        total += pitch(a);
    double cursor = -total * 0.5;
    auto digit = [](char a) {
        return a <= '9' ? a - '0' : (a >= 'a' ? a - 'a' : a - 'A') + 10;
    };
    for (auto a : text) {
        const double cell = pitch(a);
        const char* t = strokes(a);
        bool open = false;
        P prev{};
        while (*t) {
            if (*t == ' ') {
                ++t;
                open = false;
                continue;
            }
            const double x = digit(*t++), z = digit(*t++);
            const P at = middle +
                         across * (height * (cursor + cell * 0.5 + (x - 7.5) / 15.0 * (a < 128 ? 0.78 : 1.0))) +
                         up * (height * ((7.5 - z) / 15.0));
            if (open && (at - prev).len() > 1.0e-7) {
                const P axis = (at - prev).unit(), extension = axis * (height * width * 0.42);
                const P side = normal.cross(axis) * (height * width * 0.5);
                m.quad(prev - extension - side, at + extension - side, at + extension + side,
                       prev - extension + side, c);
            }
            prev = at;
            open = true;
        }
        cursor += cell;
    }
}

inline constexpr std::u16string_view labels[] = {u"东苑南门",   u"文德楼",       u"气象楼北",
                                                 u"体育馆南路", u"国际教育学院", u"行政楼"};

struct Coach {
    Mesh shell, glass, cabin, trim, wheel, head, tail, signal[2], door[2], panes[2], ticker, lighting;
    std::array<Mesh, 6> arrivals;
    static constexpr double axleF = 1.782, axleR = -1.705, offset = 0.852;

    void wheels() {
        // Revolved shoulder, continuous dark tread and twin alloy rims.
        auto point = [](double a, double x, double r) {
            return P{x, r * std::cos(a), r * std::sin(a)};
        };
        auto ring = [&](double x1, double r1, double x2, double r2, RGB c) {
            for (int j = 0; j < 32; ++j) {
                const double a = tau * j / 32.0, b = tau * (j + 1) / 32.0;
                const P u = point(a, r1 - r2, x2 - x1).unit(), v = point(b, r1 - r2, x2 - x1).unit();
                wheel.quad(point(a, x1, r1), point(b, x1, r1), point(b, x2, r2), point(a, x2, r2), c, u, v);
            }
        };
        ring(-0.114, 0.226, -0.113, 0.292, tyre);
        ring(-0.113, 0.292, -0.085, 0.333, tyre);
        ring(-0.085, 0.333, -0.06, 0.341, 0x28313b);
        ring(-0.06, 0.341, 0.06, 0.341, tyre);
        ring(0.06, 0.341, 0.085, 0.333, 0x28313b);
        ring(0.085, 0.333, 0.113, 0.292, tyre);
        ring(0.113, 0.292, 0.114, 0.226, tyre);
        wheel.tube(X * (-0.097), X * 0.097, 0.233, ink, 24);
        for (double s : {1.0, -1.0}) {
            wheel.loop(X * (s * 0.111), Y, Z, 0.221, 0.017, alum, 24);
            wheel.tube(X * (s * 0.11), X * (s * 0.127), 0.099, rail, 18);
            wheel.tube(X * (s * 0.127), X * (s * 0.132), 0.055, navy, 15);
            wheel.tube(X * (s * 0.132), X * (s * 0.133), 0.036, water, 14);
            for (int j = 0; j < 8; ++j) {
                const double t = tau * j / 8.0;
                const P radial = point(t, 0.0, 1.0), along = X.cross(radial);
                wheel.basisBox(X * (s * 0.106) + radial * 0.147, X * 0.009, radial * 0.066, along * 0.024,
                               alum);
                wheel.tube(X * (s * 0.129) + radial * 0.075, X * (s * 0.137) + radial * 0.075, 0.011, seal, 6);
            }
        }
    }

    void side(double s) {
        const bool rightSide = s > 0.0;
        const P across = Y * s;
        // Leave the real doorway and both wheel cut-outs open all the way
        // through the lower skirt. Paint follows a continuous rising curve.
        auto base = [](double y) {
            const double d = std::min(std::abs(y - axleF), std::abs(y - axleR));
            return d < 0.396 ? 0.34 + std::sqrt(0.396 * 0.396 - d * d) : 0.255;
        };
        auto stripe = [](double y) {
            return 0.858 + 0.041 * std::cos(y * 1.39) + 0.035 * std::sin(y * 0.76);
        };
        auto layer = [&](double x, double a, double b, double u, double v, double w, double t, RGB c) {
            const P p{x * s, a, u}, q{x * s, b, v}, r{x * s, b, t}, l{x * s, a, w};
            if (s > 0)
                shell.quad(p, q, r, l, c);
            else
                shell.quad(q, p, l, r, c);
        };
        auto skirt = [&](double lo, double hi) {
            const int count = int(std::ceil((hi - lo) / 0.052));
            for (int i = 0; i < count; ++i) {
                const double a = mix(lo, hi, double(i) / count), b = mix(lo, hi, double(i + 1) / count);
                const double f = stripe(a), g = stripe(b);
                layer(0.971, a, b, base(a), base(b), f, g, blue);
                layer(0.971, a, b, f, g, f + 0.048, g + 0.048, water);
                layer(0.971, a, b, f + 0.048, g + 0.048, 1.09, 1.09, milk);
            }
            cabin.box({0.934 * s, (lo + hi) * 0.5, 0.897}, {0.071, hi - lo, 0.382}, fog);
        };
        if (rightSide) {
            skirt(-2.62, 0.113);
            skirt(1.159, 2.62);
        } else
            skirt(-2.62, 2.62);
        for (double a : {axleF, axleR}) {
            for (int j = 0; j < 18; ++j) {
                const double q = tau * 0.5 * j / 18.0, t = tau * 0.5 * (j + 1) / 18.0;
                const P p0{0.979 * s, a + 0.4 * std::cos(q), 0.341 + 0.4 * std::sin(q)};
                const P p1{0.979 * s, a + 0.4 * std::cos(t), 0.341 + 0.4 * std::sin(t)};
                trim.tube(p0, p1, 0.019, ice, 5, false);
            }
            shell.box({0.826 * s, a, 0.74}, {0.264, 0.83, 0.077}, ink);
        }
        auto opening = [&](double a, double b) {
            const double h = (a + b) / 2.0;
            glass.sheet({0.959 * s, h, 1.671}, across * ((b - a) * 0.5), Z * 0.556, 0x79adbf);
            cabin.box({0.948 * s, h, 1.092}, {0.055, b - a, 0.059}, seal);
            cabin.box({0.948 * s, h, 2.222}, {0.052, b - a, 0.067}, seal);
            trim.box({0.958 * s, h, 2.013}, {0.029, b - a, 0.025}, ink);
            trim.box({0.954 * s, a, 1.66}, {0.057, 0.074, 1.166}, seal);
        };
        if (rightSide) {
            opening(-2.61, -1.242);
            opening(-1.242, 0.113);
            opening(1.159, 2.61);
        } else {
            opening(-2.61, -1.242);
            opening(-1.242, 0.07);
            opening(0.07, 1.36);
            opening(1.36, 2.61);
        }
        shell.box({0.943 * s, 0.0, 2.326}, {0.06, 5.3, 0.171}, milk);
        trim.box({0.977 * s, 0.0, 2.327}, {0.012, 5.28, 0.042}, water);
        for (double end : {-1.0, 1.0}) {
            trim.box({0.951 * s, 2.602 * end, 1.652}, {0.066, 0.1, 1.196}, ink);
            shell.box({0.925 * s, end * 2.637, 0.676}, {0.084, 0.073, 0.83}, milk);
            signal[s > 0 ? 1 : 0].panel({0.98 * s, 2.343 * end, 0.619}, across, Z, 0.098, 0.046, 0.012, 0.019,
                                        0xffac25, 2);
        }
        for (int j = 0; j < 6; ++j)
            trim.box({0.976 * s, -2.39, 0.476 + 0.037 * j}, {0.009, 0.35, 0.015}, navy);
        label(shell, {0.977 * s, -0.729, 0.585}, across, Z, u"NUIST", 0.14, milk, 0.083);
        label(shell, {0.978 * s, -0.729, 0.437}, across, Z, u"EAST LOOP", 0.063, ice, 0.08);
        trim.tube({0.91 * s, 2.44, 2.18}, {1.085 * s, 2.33, 2.18}, 0.023, ink, 8);
        trim.tube({1.085 * s, 2.33, 2.18}, {1.085 * s, 2.33, 1.97}, 0.019, ink, 8);
        trim.panel({1.085 * s, 2.33, 1.877}, X, Z, 0.151, 0.264, 0.086, 0.04, ink);
        trim.panel({1.085 * s, 2.28, 1.877}, X, Z, 0.12, 0.222, 0.015, 0.03, 0x819eaa);
    }

    void doors() {
        for (int i = 0; i < 2; ++i) {
            auto& m = door[i];
            const double s = i ? 1.0 : -1.0;
            // Both moving leaves share their own local origin.
            m.box({0, 0, -0.875}, {0.046, 0.505, 0.215}, blue);
            m.box({0, 0, 0.946}, {0.052, 0.506, 0.103}, ink);
            for (double edge : {-1.0, 1.0})
                m.box({0, 0.236 * edge, 0.01}, {0.048, 0.034, 1.858}, seal);
            m.box({0, 0, -0.233}, {0.051, 0.489, 0.075}, ink);
            m.box({0.027, 0, -0.226}, {0.006, 0.47, 0.022}, water);
            panes[i].sheet({0, 0, 0.35}, Y * 0.216, Z * 0.54, 0x85aabd);
            panes[i].sheet({0, 0, -0.52}, Y * 0.216, Z * 0.242, 0x729cad);
            m.tube({-0.049, 0.159 * s, -0.216}, {-0.049, 0.159 * s, 0.382}, 0.015, gold);
            m.box({0.029, 0.185 * s, -0.149}, {0.013, 0.043, 0.137}, alum);
        }
        for (double y : {0.101, 1.171})
            trim.box({0.944, y, 1.256}, {0.065, 0.045, 1.97}, navy);
        trim.box({0.891, 0.636, 0.275}, {0.295, 1.042, 0.066}, tyre);
        lighting.box({1.039, 0.636, 0.286}, {0.014, 0.961, 0.018}, warm);
        cabin.box({0.828, 0.636, 0.364}, {0.214, 1.034, 0.087}, navy);
        cabin.box({0.931, 0.636, 0.402}, {0.024, 0.984, 0.012}, gold);
    }

    void ends() {
        for (double s : {1.0, -1.0}) {
            const bool frontEnd = s > 0.0;
            const P u = X * (-s);
            shell.panel({0, 2.565 * s, 0.613}, X, Y, 1.935, 0.512, 0.739, 0.186, blue, 6);
            shell.panel({0, 2.56 * s, 1.017}, X, Y, 1.927, 0.515, 0.114, 0.186, milk, 6);
            trim.panel({0, 2.566 * s, 0.274}, X, Y, 1.917, 0.527, 0.118, 0.172, ink);
            trim.panel({0, 2.827 * s, 0.437}, u, Z, 0.858, 0.169, 0.017, 0.038, seal, 4);
            trim.panel({0, 2.84 * s, 0.431}, u, Z, 0.482, 0.122, 0.012, 0.014, 0x249578, 2);
            label(trim, {0, 2.849 * s, 0.431}, u, Z, u"N 219E", 0.079, milk, 0.08);
            const double lower = 2.811 * s, upper = (frontEnd ? 2.658 : 2.76) * s;
            glass.quad({0.823 * s, lower, 1.065}, {-0.823 * s, lower, 1.065}, {-0.823 * s, upper, 2.212},
                       {0.823 * s, upper, 2.212}, 0x638fa8);
            trim.box({0, upper, 2.194}, {1.678, 0.062, 0.061}, ink);
            trim.box({0, lower, 1.079}, {1.668, 0.046, 0.063}, tyre);
            for (double sideIn : {-1.0, 1.0}) {
                const P a{0.823 * sideIn, lower, 1.056}, b{0.823 * sideIn, upper, 2.235};
                const P l{0.944 * sideIn, s * 2.604, 1.056}, h{0.944 * sideIn, s * 2.604, 2.235};
                trim.tube(a, b, 0.042, seal, 8);
                shell.quad(a, b, h, l, milk);
                const RGB tint = frontEnd ? cold : 0xff3238;
                const double x = 0.609 * sideIn;
                trim.panel({x, 2.821 * s, 0.784}, u, Z, 0.385, 0.192, 0.026, 0.075, navy);
                auto& lights = frontEnd ? head : tail;
                lights.panel({x, 2.841 * s, 0.814}, u, Z, 0.327, 0.046, 0.024, 0.02, tint, 3);
                for (double dx : {-0.066, 0.066}) {
                    lights.tube({x + dx, 2.831 * s, 0.747}, {x + dx, 2.855 * s, 0.747}, 0.032, tint, 12);
                }
                signal[sideIn > 0.0 ? 1 : 0].panel({x, 2.835 * s, 0.619}, u, Z, 0.307, 0.048, 0.021, 0.022,
                                                   0xffaf1c, 3);
                trim.panel({0.675 * sideIn, 2.81 * s, 0.399}, u, Z, 0.177, 0.058, 0.027, 0.023, navy, 3);
            }
            shell.panel({0, 2.596 * s, 2.308}, X, Y, 1.863, 0.365, 0.24, 0.161, milk);
            trim.panel({0, 2.773 * s, 2.305}, u, Z, 1.543, 0.225, 0.038, 0.058, seal);
            label(ticker, {0, 2.796 * s, 2.305}, u, Z, u"E1  东苑环线", 0.152, 0xffc961);
        }
        for (double x : {-0.55, 0.115}) {
            trim.tube({x, 2.855, 1.092}, {x + 0.431, 2.84, 1.208}, 0.013, seal, 7);
            trim.tube({x + 0.166, 2.84, 1.208}, {x + 0.732, 2.84, 1.225}, 0.014, ink, 6);
        }
        trim.panel({0, 2.83, 0.808}, X, Z, 0.237, 0.12, 0.027, 0.05, milk);
        trim.panel({0, 2.851, 0.808}, X, Z, 0.191, 0.088, 0.02, 0.038, water);
        tail.panel({0, -2.808, 2.456}, X, Z, 0.616, 0.04, 0.021, 0.016, 0xff3424, 3);
        label(trim, {0, -2.841, 0.81}, X, Z, u"E1", 0.106, milk);
    }

    void roof() {
        shell.panel({0, 0, 2.439}, X, Y, 1.955, 5.536, 0.109, 0.199, milk, 6);
        shell.panel({0, 0, 2.499}, X, Y, 1.886, 5.456, 0.052, 0.19, 0xd9e6eb, 6);
        trim.panel({0, -0.59, 2.546}, X, Y, 1.28, 2.29, 0.089, 0.122, ink);
        shell.panel({0, -0.59, 2.631}, X, Y, 1.253, 2.25, 0.135, 0.129, milk);
        for (double y : {-0.047, -1.14}) {
            trim.tube({0, y, 2.691}, {0, y, 2.706}, 0.394, seal, 24);
            trim.tube({0, y, 2.704}, {0, y, 2.72}, 0.079, rail, 12);
            for (int j = 0; j < 10; ++j) {
                const double a = tau * j / 10;
                const P v = X * std::cos(a) + Y * std::sin(a);
                trim.basisBox(P{0, y, 2.711} + v * 0.231, v * 0.14, Z.cross(v) * 0.015, Z * 0.004, rail);
            }
            for (double radius : {0.159, 0.266, 0.36})
                trim.loop({0, y, 2.721}, X, Y, radius, 0.009, alum, 20);
        }
        for (double s : {1.0, -1.0})
            for (int i = 0; i < 17; ++i)
                trim.box({s * 0.63, -1.435 + 0.107 * i, 2.632}, {0.012, 0.063, 0.076}, ink);
        for (int i = 0; i < 2; ++i)
            trim.panel({0, 1.22 + 0.68 * i, 2.546}, X, Y, 1.036, 0.486, 0.037, 0.073, 0x92adbb);
    }

    void interior() {
        cabin.box({0, 0, 0.369}, {1.66, 5.23, 0.097}, 0x394858);
        cabin.box({0, 0, 0.424}, {0.438, 4.726, 0.014}, 0x526777);
        for (double s : {-1.0, 1.0}) {
            cabin.box({0.238 * s, 0, 0.43}, {0.021, 4.587, 0.009}, gold);
            cabin.tube({0.515 * s, -2.42, 2.034}, {0.515 * s, 2.03, 2.034}, 0.022, rail);
            for (double y : {-2.225, -1.251, 0.049, 1.229}) {
                cabin.tube({0.511 * s, y, 2.033}, {0.511 * s, y, 2.357}, 0.023, rail);
                if (s < 0 || y < 0.0)
                    cabin.tube({0.726 * s, y, 0.41}, {0.726 * s, y, 2.316}, 0.021, gold);
            }
            for (double y : {-1.816, -0.376, 0.925}) {
                cabin.tube({0.512 * s, y, 2.029}, {0.512 * s, y, 1.913}, 0.013, navy, 6);
                cabin.loop({0.512 * s, y, 1.85}, Y, Z, 0.064, 0.012, gold, 10);
            }
            lighting.box({s * 0.66, 0.0, 2.361}, {0.067, 4.628, 0.023}, 0xffedc8);
            cabin.box({s * 0.694, 0.0, 2.322}, {0.426, 4.76, 0.051}, fog);
        }
        for (double x : {-0.49, 0.49})
            for (double y : {-1.846, -0.63, 0.618}) {
                if (x > 0.0 && y > 0.0)
                    continue;
                cabin.box({x, y, 0.596}, {0.251, 0.25, 0.359}, ink);
                cabin.panel({x, y, 0.824}, X, Y, 0.543, 0.567, 0.118, 0.09, seatBlue, 3);
                cabin.panel({x, y - 0.236, 1.153}, X, Z, 0.556, 0.78, 0.113, 0.097, seatBlue, 3);
                cabin.panel({x, y - 0.175, 1.158}, X, Z, 0.466, 0.605, 0.038, 0.077, 0x448eaa, 3);
                cabin.panel({x, y - 0.239, 1.469}, X, Z, 0.534, 0.106, 0.125, 0.046, ice, 3);
                cabin.tube({x - 0.173, y - 0.238, 1.567}, {x + 0.173, y - 0.238, 1.567}, 0.022, gold);
                for (double s : {-1.0, 1.0})
                    cabin.tube({x + 0.173 * s, y - 0.238, 1.502}, {x + 0.173 * s, y - 0.238, 1.567}, 0.02,
                               gold);
            }
        // Driver station and ticket validator remain clear of the boarding aisle.
        cabin.panel({-0.437, 1.691, 0.864}, X, Y, 0.522, 0.562, 0.129, 0.074, ink);
        cabin.panel({-0.437, 1.413, 1.212}, X, Z, 0.528, 0.768, 0.137, 0.077, ink);
        cabin.panel({-0.437, 1.393, 1.672}, X, Z, 0.323, 0.209, 0.141, 0.064, navy);
        cabin.box({-0.278, 2.312, 0.919}, {1.013, 0.393, 0.378}, ink);
        cabin.panel({-0.442, 2.17, 1.157}, X, Z, 0.317, 0.174, 0.067, 0.044, navy);
        lighting.box({-0.441, 2.133, 1.173}, {0.246, 0.011, 0.088}, 0x65b6c3);
        cabin.tube({-0.436, 2.236, 0.957}, {-0.436, 2.055, 1.157}, 0.048, seal);
        cabin.loop({-0.436, 2.055, 1.157}, X, (Y + Z).unit(), 0.198, 0.019, tyre, 18);
        cabin.tube({-0.608, 2.055, 1.157}, {-0.261, 2.055, 1.157}, 0.026, tyre);
        cabin.tube({0.411, 1.229, 0.401}, {0.411, 1.229, 2.316}, 0.024, gold);
        cabin.panel({0.411, 1.229, 1.186}, X, Z, 0.214, 0.289, 0.097, 0.041, navy);
        lighting.box({0.411, 1.177, 1.227}, {0.157, 0.014, 0.101}, water);
        cabin.panel({0, 1.746, 2.101}, X, Z, 1.061, 0.257, 0.075, 0.048, seal);
        for (int i = 0; i < 6; ++i)
            label(arrivals[i], {0, 1.702, 2.103}, X, Z, labels[i], 0.138, warm);
    }

    void build() {
        wheels();
        side(1.0);
        side(-1.0);
        doors();
        ends();
        roof();
        interior();
    }
};

struct Shelter {
    Mesh frame, glass, light, route, pad;
    std::array<Mesh, 6> names;

    static std::u16string duration(double seconds) {
        const int t = int(std::round(seconds));
        return {char16_t(u'0' + t / 600 % 10), char16_t(u'0' + t / 60 % 10), u':', char16_t(u'0' + t / 10 % 6),
                char16_t(u'0' + t % 10)};
    }

    void build(const CampusBus& line) {
        // Local x points away from the bus, y runs along the platform.
        frame.panel({0.991, 0, 0.017}, X, Y, 2.09, 5.17, 0.046, 0.115, 0xa6adb0);
        frame.panel({0.991, 0, 0.046}, X, Y, 2.027, 5.09, 0.013, 0.105, 0xc3c6c1);
        for (int j = -4; j <= 4; ++j)
            frame.box({1.0, 0.527 * j, 0.054}, {1.902, 0.008, 0.003}, 0x828e92);
        for (double y : {-2.26, 2.26}) {
            frame.panel({1.76, y, 0.139}, X, Y, 0.314, 0.318, 0.173, 0.051, 0x667a84);
            frame.box({1.76, y, 1.276}, {0.123, 0.115, 2.333}, navy);
            frame.tube({1.737, y, 1.875}, {0.194, y, 2.354}, 0.043, rail, 8);
            frame.box({0.93, y, 2.343}, {1.932, 0.119, 0.074}, navy);
            frame.box({1.76, y, 1.126}, {0.156, 0.126, 0.108}, water);
        }
        frame.panel({0.875, 0.0, 2.449}, X, Y, 2.297, 5.445, 0.159, 0.121, navy);
        frame.panel({0.875, 0.0, 2.538}, X, Y, 2.25, 5.408, 0.046, 0.126, water);
        frame.panel({0.91, 0, 2.569}, X, Y, 2.075, 5.238, 0.027, 0.103, 0xc1d8dd);
        light.box({0.357, 0.0, 2.353}, {0.082, 4.142, 0.035}, warm);
        frame.box({1.764, 0.0, 0.379}, {0.084, 4.463, 0.088}, navy);
        frame.box({1.764, 0.0, 2.217}, {0.066, 4.469, 0.073}, navy);
        glass.sheet({1.773, 0.0, 1.285}, Y * 2.217, Z * 0.862, 0x92c5cc);
        for (double y : {-0.825, 0.825})
            frame.box({1.762, y, 1.302}, {0.052, 0.049, 1.828}, rail);
        for (double z : {1.014, 1.073})
            frame.box({1.735, 0, z}, {0.013, 4.434, 0.022}, water);
        // Three seats with open slats and rounded arm rails.
        for (double y : {-0.486, 0.372, 1.23}) {
            frame.box({1.357, y, 0.281}, {0.119, 0.132, 0.449}, navy);
            frame.box({1.346, y, 0.116}, {0.421, 0.232, 0.125}, 0x657985);
            for (int i = 0; i < 4; ++i)
                frame.box({1.166 + 0.124 * i, y, 0.527}, {0.111, 0.797, 0.077}, i % 2 ? 0xb47646 : 0xc99055);
            for (int i = 0; i < 3; ++i)
                frame.box({1.599, y, 0.702 + 0.111 * i}, {0.077, 0.798, 0.091}, i % 2 ? 0xb47646 : 0xc99055);
        }
        for (double y : {-0.91, -0.052, 0.806, 1.664}) {
            frame.tube({1.162, y, 0.509}, {1.162, y, 0.737}, 0.019, rail);
            frame.tube({1.162, y, 0.737}, {1.602, y, 0.737}, 0.019, rail);
        }
        frame.panel({1.557, -1.603, 1.278}, Y, Z, 1.084, 1.792, 0.121, 0.071, navy);
        frame.panel({1.485, -1.603, 1.278}, Y, Z, 0.968, 1.669, 0.03, 0.042, 0x173c51);
        label(route, {1.463, -1.601, 1.993}, Y * (-1), Z, u"E1  东苑环线", 0.099, ice);
        route.box({1.462, -1.211, 1.257}, {0.008, 0.016, 1.019}, water);
        for (int i = 0; i < 6; ++i) {
            const double z = 1.767 - i * 0.203;
            route.tube({1.45, -1.211, z}, {1.46, -1.211, z}, 0.031, water, 10);
            const double centre = -1.274 - 0.5 * double(labels[i].size()) * 0.075 * 1.10;
            label(route, {1.459, centre, z}, Y * (-1), Z, labels[i], 0.075, milk);
            label(route, {1.459, -1.918, z}, Y * (-1), Z, duration(line.stops[i].arrival), 0.057, ice, 0.096);
        }
        label(route, {1.457, -1.601, 0.537}, Y * (-1), Z, duration(line.period()) + u"  LOOP", 0.075, warm);
        frame.panel({-0.242, 0.338, 2.365}, Y, Z, 3.672, 0.436, 0.106, 0.074, navy);
        frame.panel({-0.313, 1.802, 2.365}, Y, Z, 0.637, 0.359, 0.041, 0.048, blue);
        label(route, {-0.34, 1.802, 2.366}, Y * (-1), Z, u"E1", 0.259, milk);
        for (int i = 0; i < 6; ++i) {
            label(names[i], {-0.301, 0.178, 2.365}, Y * (-1), Z, labels[i], 0.264, milk, 0.079);
            const char16_t number[] = {u'0', char16_t(u'1' + i), 0};
            label(names[i], {-0.302, -1.318, 2.366}, Y * (-1), Z, number, 0.155, gold);
            names[i].tube({1.432, -1.211, 1.767 - i * 0.203}, {1.44, -1.211, 1.767 - i * 0.203}, 0.044, gold,
                          12);
        }
        // The yellow boarding line stays with the surveyed doorway even
        // when the street furniture is shifted to avoid a tree or a wall.
        pad.box({0.016, 0, 0.011}, {0.085, 2.258, 0.01}, 0xf3c65a);
        for (int i = -4; i <= 4; ++i)
            pad.box({0.147, 0.234 * i, 0.009}, {0.059, 0.147, 0.009}, 0xffedb4);
        for (double s : {-1.0, 1.0}) {
            pad.box({-0.314, s * 1.097, 0.01}, {0.717, 0.087, 0.011}, milk);
            pad.box({-0.646, s * 0.908, 0.009}, {0.066, 0.356, 0.008}, milk);
        }
    }
};

struct Placement {
    Pose at{};
    int stop = -1;

    V world(double x, double y) const { return at.p + right(at.ang) * x + front(at.ang) * y; }

    struct Solid {
        V middle, extent;
    };

    static constexpr Solid pieces[] = {
        {{1.76, 0.0}, {0.082, 2.329}}, {{1.368, 0.377}, {0.269, 1.308}}, {{1.55, -1.603}, {0.082, 0.554}}};

    // Clip the camera arm against the window frame, roof and display board
    // in station-local coordinates. Only shorten the arm when the car or
    // furniture falls between the camera and the visible character.
    double viewArm(Pose from, Pose to, double fraction) const {
        if (stop < 0 || (from.p - at.p).size2() > 196.0)
            return fraction;
        const V r = right(at.ang), f = front(at.ang), d = from.p - at.p, dir = to.p - from.p;
        const auto hit = [&](double x, double y, double z, double dx, double dy, double dz) {
            double enter = 0.0, leave = fraction;
            const auto axis = [&](double a, double delta, double size) {
                if (std::abs(delta) < 1.0e-8)
                    return std::abs(a) < size;
                double lo = (-size - a) / delta, hi = (size - a) / delta;
                if (hi < lo)
                    std::swap(lo, hi);
                enter = std::max(enter, lo);
                leave = std::min(leave, hi);
                return leave > enter;
            };
            if (axis(d.dot(r) - x, dir.dot(r), dx) && axis(d.dot(f) - y, dir.dot(f), dy) &&
                axis(from.h - at.h - z, to.h - from.h, dz))
                fraction = std::min(fraction, std::max(0.06, enter - 0.015));
        };
        hit(1.76, 0.0, 1.30, 0.194, 2.47, 1.08);
        hit(1.56, -1.614, 1.36, 0.193, 0.654, 1.04);
        hit(0.875, 0.0, 2.45, 1.219, 2.857, 0.225);
        hit(1.368, 0.377, 0.48, 0.36, 1.39, 0.52);
        return fraction;
    }

    // This is also available to the optional Mode collision hook. A circular
    // player footprint is projected out of seat, screen and rear posts.
    bool resolve(Pose& player, double radius = 0.34) const {
        if (stop < 0 || std::abs(player.h - at.h) > 0.67 || (player.p - at.p).size2() > 25.0)
            return false;
        const V r = right(at.ang), f = front(at.ang), d = player.p - at.p;
        V p{d.dot(r), d.dot(f)};
        bool hit = false;
        for (int pass = 0; pass < 2; ++pass)
            for (const auto& block : pieces) {
                const V q = p - block.middle, e = block.extent;
                const V edge{clamp(q.x, -e.x, e.x), clamp(q.z, -e.z, e.z)};
                const V delta = q - edge;
                if (delta.size2() >= radius * radius)
                    continue;
                if (delta.size2() > 1.0e-10)
                    p = block.middle + edge + delta.unit() * (radius + 0.002);
                else if (e.x - std::abs(q.x) < e.z - std::abs(q.z))
                    p.x = block.middle.x + (q.x >= 0 ? 1.0 : -1.0) * (e.x + radius + 0.002);
                else
                    p.z = block.middle.z + (q.z >= 0 ? 1.0 : -1.0) * (e.z + radius + 0.002);
                hit = true;
            }
        if (hit)
            player.p = at.p + r * p.x + f * p.z;
        return hit;
    }
};

inline Placement locate(const City& city, const CampusBus::Stop& s, int id, const Run* sim = nullptr) {
    const V r = right(s.at.ang), f = front(s.at.ang);
    for (double offset : {0.42, 0.76, 1.18, 1.62, 2.1})
        for (double shift : {0.0, 0.55, -0.55, 1.13, -1.13, 1.64, -1.64}) {
            const V origin = s.curb.p + r * offset + f * shift;
            const double h = city.ground(origin, s.curb.h).h;
            if (std::abs(h - s.curb.h) > 0.064)
                continue;
            Placement site{{origin, h, s.at.ang}, id};
            bool ok = true;
            for (int i = 0; i < 8 && ok; ++i)
                for (int j = -8; j <= 8 && ok; ++j) {
                    const V p = site.world(-0.19 + 0.305 * i, 0.315 * j);
                    const Floor floor = city.ground(p, h, 0.43);
                    if (floor.wet || floor.tunnel >= 0 || floor.platform || std::abs(floor.h - h) > 0.061 ||
                        !city.inCampusAt(p, h) || city.blocked(p, h, 0.25, 2.63)) {
                        ok = false;
                        break;
                    }
                    if (sim)
                        for (const auto& car : sim->cars) {
                            V q = p;
                            if (!car.sunk && car.overlaps(q, h, 0.29)) {
                                ok = false;
                                break;
                            }
                        }
                }
            if (ok && !city.fenceBetween(s.curb.p, site.world(0.915, 0.0), h))
                return site;
        }
    return {};
}

inline Pose eye(const CampusBus& line) {
    Pose p = line.seat();
    p.p += front(p.ang) * 0.091;
    p.h += 1.057;
    return p;
}

inline P doorCentre(int leaf, double open) {
    const double x = 0.970 + 0.071 * ease(open / 0.24);
    const double slide = 0.516 * ease((open - 0.12) / 0.88);
    return {x, 0.636 + (leaf == 1 ? 1.0 : -1.0) * (0.254 + slide), 1.255};
}

struct Lamps {
    bool left = false, right = false, dark = false, brake = false;
    int display = -1;
};

inline Lamps lamps(const CampusBus& line, double seconds, double sun) {
    const bool blink = std::fmod(seconds, 1.0) < 0.48;
    const bool dock = line.currentStop() >= 0;
    const bool hazard = dock || (line.yielding() && line.speed() < 0.3);
    double turnAngle = line.vehicle().steer;
    // Signal before reaching the curve. Map nodes are about two metres apart.
    if (blink && !hazard && std::abs(turnAngle) < 0.061 && line.path.size() > 12) {
        const size_t n = line.path.size() - 1;
        const Pose at = line.pose();
        size_t closest = 0;
        double distance = 1.0e20;
        for (size_t i = 0; i < n; ++i) {
            const double d = (line.path[i] - at.p).size2();
            if (d < distance) {
                distance = d;
                closest = i;
            }
        }
        const size_t ahead = closest + size_t(2.0 + line.speed() * 0.67);
        const V axis = line.path[(ahead + 1) % n] - line.path[(ahead - 1) % n];
        const double change = turn(axis.yaw() - at.ang);
        if (std::abs(change) > 0.18)
            turnAngle = change;
    }
    return {blink && (hazard || turnAngle < -0.061), blink && (hazard || turnAngle > 0.061), sun < 0.31,
            line.vehicle().braking, dock ? line.currentStop() : line.nextStop()};
}
} // namespace nl::busart
