#pragma once
#include "CampusWeather.h"

// CPU sky generator. The output uses exactly the longitude, latitude and
// seam of CampusAtmosphere's existing sky sphere. No GPU readback or scene
// capture is needed. Frame and Atlas have no engine or UObject references.
namespace nl::weather {
inline uint32_t scramble(uint32_t n) {
    n ^= n >> 16;
    n *= 0x7feb352du;
    n ^= n >> 15;
    n *= 0x846ca68bu;
    return n ^ (n >> 16);
}

inline double unorm(uint32_t seed) {
    return double(scramble(seed) >> 8) * (1.0 / 16777216.0);
}

inline double fract(double n) {
    return n - std::floor(n);
}

struct Rgb {
    double r = 0, g = 0, b = 0;

    Rgb operator+(Rgb s) const { return {r + s.r, g + s.g, b + s.b}; }

    Rgb operator*(double f) const { return {r * f, g * f, b * f}; }

    uint32_t pixel(double noise) const {
        auto ch = [&](double v) {
            return uint32_t(clamp(v + noise, 0.0, 255.0));
        };
        return 0xff000000u | (ch(r) << 16) | (ch(g) << 8) | ch(b);
    }
};

inline Rgb blend(Rgb a, Rgb b, double u) {
    return a * (1.0 - u) + b * u;
}

// The tile wraps exactly even at negative world coordinates. Warp both
// axes before baking ridges to avoid a square grid on the moving layer.
class Atlas {
    static constexpr int side = 512, mask = side - 1;
    std::vector<float> field;

    static double noise(double x, double z, int n, uint32_t key) {
        x *= n;
        z *= n;
        const int i = int(std::floor(x)), j = int(std::floor(z));
        const double a = ease(x - i), b = ease(z - j);
        auto at = [&](int u, int v) {
            return unorm(key + uint32_t(u & (n - 1)) * 971 + uint32_t(v & (n - 1)) * 2791);
        };
        return mix(mix(at(i, j), at(i + 1, j), a), mix(at(i, j + 1), at(i + 1, j + 1), a), b);
    }

public:
    Atlas() : field(side * side) {
        for (int j = 0; j < side; ++j)
            for (int i = 0; i < side; ++i) {
                const double x = double(i) / side, z = double(j) / side;
                const double u =
                    x + 0.048 * noise(x, z, 8, 11) + 0.019 * noise(x, z, 16, 13) + 0.005 * noise(x, z, 64, 15);
                const double v =
                    z + 0.048 * noise(x, z, 8, 19) + 0.019 * noise(x, z, 16, 23) + 0.005 * noise(x, z, 64, 29);
                double cumulus =
                    0.48 * noise(u, v, 8, 57) + 0.24 * noise(u, v, 16, 63) + 0.128 * noise(u, v, 32, 79);
                for (int k = 64; k <= 512; k *= 2) {
                    const double edge = 1.0 - std::abs(2.0 * noise(u, v, k, 83 + k) - 1.0);
                    cumulus += edge * (5.185 / k);
                }
                field[i + j * side] = float(cumulus);
            }
    }

    double at(double x, double z) const {
        x *= side;
        z *= side;
        const int i = int(std::floor(x)), j = int(std::floor(z));
        const int a = i & mask, b = (i + 1) & mask, c = (j & mask) * side, d = ((j + 1) & mask) * side;
        return mix(mix(field[c + a], field[c + b], x - i), mix(field[d + a], field[d + b], x - i), z - j);
    }
};

struct SkyFrame {
    static constexpr int width = 1280, height = width / 2;
    std::vector<uint32_t> data;
    V position, drift;
    double minutes = 0, rain = 0, seconds = 0;
    Sample air{};

    SkyFrame(V p, V travel, double time, double precipitation, double elapsed)
        : position(p), drift(travel), minutes(time), rain(precipitation), seconds(elapsed),
          air(sample(p, time, precipitation, elapsed)) {}

    void paint(const Atlas& atlas) {
        data.resize(width * height);
        std::array<V, width> horizon;
        for (int i = 0; i < width; ++i)
            horizon[i] = front(tau * ((i + 0.5) / width - 0.5) + 0.45);
        const double day = air.solar, dusk = air.gold, storm = air.storm,
                     over = ease((air.cloud - 0.11) / 0.86);
        const double afterglow = air.twilight * (1.0 - day), night = 1.0 - air.twilight;
        const V sun = front(air.sunAzimuth), moon = front(air.moonAzimuth);
        const double su = std::sin(air.sunAltitude), mu = std::sin(air.moonAltitude);
        const double sh = std::cos(air.sunAltitude), mh = std::cos(air.moonAltitude);
        const V low = (position - drift) * (0.00028),
                high = (position - drift * 1.75 - drift.cw() * 0.26) * 0.00015;
        const Rgb zenith = blend({7, 14, 37}, blend({36, 104, 181}, {51, 75, 136}, dusk), day);
        const Rgb horizonColor = blend({46, 63, 93}, blend({185, 215, 235}, {255, 163, 88}, dusk), day) +
                                 Rgb{111, 42, 37} * afterglow;
        const Rgb fog = blend({46, 53, 69}, blend({174, 191, 202}, {115, 134, 146}, storm), day);
        const Rgb deep = blend({16, 21, 38}, blend({123, 146, 173}, {42, 56, 73}, storm), day);
        const Rgb middle = blend({36, 46, 70}, blend({186, 205, 222}, {88, 106, 122}, storm), day);
        const Rgb rim = blend({85, 111, 154}, blend({255, 255, 251}, {255, 175, 97}, dusk), day);
        const double opacity = 1.0 - 0.92 * over;
        for (int j = 0; j < height; ++j) {
            const double el = halfTurn * (0.5 - (j + 0.5) / height);
            const double alt = std::sin(el), e = std::max(0.0, alt), hor = std::cos(el);
            const double fall = 1.0 - std::sqrt(e);
            const double haze = ease((e + 0.005) / 0.125);
            const double ratio = hor / (e + 0.127);
            Rgb base = blend(zenith, horizonColor, fall);
            base = blend(base, fog, over * (0.57 + 0.38 * fall));
            if (alt < -0.22) {
                const auto value = (base * (1.0 + 0.48 * alt)).pixel(0.5);
                std::fill_n(data.begin() + j * width, width, value);
                continue;
            }
            for (int i = 0; i < width; ++i) {
                const V ray = horizon[i];
                const double below = ease(-alt / 0.22);
                const double along = ray.dot(sun), opposite = ray.dot(moon);
                const double s2 = std::max(0.0, 2.0 - 2.0 * (along * hor * sh + alt * su));
                const double m2 = std::max(0.0, 2.0 - 2.0 * (opposite * hor * mh + alt * mu));
                const double halo = 1.0 / (1.0 + s2 * 10.0);
                const double aureole = 1.0 / (1.0 + s2 * 280.0);
                const double glow = std::max(0.0, 0.5 + 0.5 * along) * fall * dusk;
                Rgb color =
                    base + Rgb{61, 34, 9} * (glow * opacity) + Rgb{40, 10, 18} * (afterglow * halo * opacity);
                color = color + blend({116, 105, 86}, {83, 63, 27}, dusk) *
                                    (opacity * (halo * 0.71 + aureole) * air.twilight);
                color = color + Rgb{77, 103, 153} *
                                    ((0.24 / (1.0 + m2 * 12.0) + 0.54 / (1.0 + m2 * 380.0)) * night * opacity);
                const uint32_t seed = scramble(uint32_t(i + j * width) * 337u + 3u);
                if (night > 0.12 && alt > 0.047 && (seed & 511u) == 1) {
                    const double strength = night * opacity * haze * hor * (63.0 + (seed >> 25));
                    color = color + Rgb{0.91, 0.94, 1.0} * strength;
                }
                if (s2 < 0.00052) {
                    const double disc = ease((0.00045 - s2) * 3780.0) * ease((alt + 0.015) * 60.0) * opacity;
                    color = blend(color, blend({255, 255, 255}, {255, 249, 208}, dusk), disc);
                }
                if (m2 < 0.00099 && night > 0.01) {
                    const double u = ray.dot(moon.cw()) * hor * 37.0,
                                 v = (alt * mh - opposite * hor * mu) * 37.0;
                    const double mare = atlas.at(1.0 + u * 0.134, 0.22 + v * 0.134);
                    const double phase = ease((0.34 - u - v * v * 0.375) * 5.0);
                    Rgb lunar = blend({92, 118, 153}, {248, 248, 232}, (0.72 + 0.27 * mare) * phase + 0.14);
                    color = blend(color, lunar, night * ease((0.00097 - m2) * 2200.0) * opacity);
                }
                if (haze > 0) {
                    // High cirrus trails have a different speed and orientation.
                    const V top = high + ray * (0.24 * ratio);
                    const double veil = atlas.at(0.58 * top.x + 0.25 * top.z, 2.55 * top.z - 0.92 * top.x);
                    const double silk = ease((veil - 0.52) * 4.12) * (0.25 + 0.23 * over) * haze;
                    color = blend(color, rim, silk * (1.0 - storm * 0.8));
                    // The offset samples approximate sun-facing edges, deep
                    // undersides and a lower, faster deck of storm fragments.
                    const V a = low + ray * (0.195 * ratio);
                    const double clump = atlas.at(a.x, a.z);
                    const double detail = atlas.at(a.z * 2.53 + 0.41 + 0.00028 * seconds, 0.25 - a.x * 2.53);
                    const double cover = clump + 0.23 * (detail - 0.5) - (0.723 - 0.50 * air.cloud);
                    const double mask = ease((cover + 0.064) * 7.12) * haze;
                    if (mask > 0.00001) {
                        const V offset = sun * (0.025 + 0.013 * (1.0 - day));
                        const double edge = clump - atlas.at(a.x + offset.x, a.z + offset.z);
                        const double scatter =
                            clamp(0.69 - 1.58 * cover + edge * 1.39 + (detail - 0.5) * 0.59, 0.04, 1.0);
                        const double backlight = (0.5 + 0.5 * along) * dusk;
                        const double light = ease((scatter - 0.29) * 1.62) * (0.94 - 0.68 * storm);
                        const double cap = ease((scatter - 0.72) * 3.1) * (0.48 + 0.52 * day);
                        Rgb cloud = blend(deep, middle, clamp(0.34 + scatter * 0.88, 0.0, 1.0));
                        cloud = blend(cloud, rim, light);
                        cloud = cloud + Rgb{49, 33, 10} * (cap * halo) +
                                Rgb{88, 18, 4} * (backlight * (0.47 + 0.53 * light));
                        cloud = cloud +
                                Rgb{42, 59, 84} * (night * ease((scatter - 0.29) * 2.0) / (1.0 + m2 * 27.0));
                        cloud = blend(cloud, fog, fall * fall * (0.61 + 0.24 * over));
                        color = blend(color, cloud, mask * (0.88 + 0.12 * over));
                    }
                    if (storm > 0.001) {
                        const V q = low * 1.82 + ray * (0.38 * ratio);
                        const double scud = atlas.at(0.125 - q.z, q.x + 0.283);
                        const double shadow = ease((scud - 0.477) * 5.15) * storm * haze * 0.55;
                        color = blend(color, deep * 0.67, shadow);
                    }
                }
                if (alt < 0)
                    color = blend(color, base, below) * (1.0 + 0.48 * alt);
                data[i + j * width] = color.pixel(double(seed >> 24) / 255.0);
            }
        }
    }
};
} // namespace nl::weather
