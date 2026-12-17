#pragma once
#include "CampusSim.h"

// Portrait animation in the original model's millimetre coordinate frame.
// Authored local X points right, Y forward and Z up. At the boundaries,
// convert back to the campus vertex buffers (metres, X / Z / -Y).
namespace nl::portrait {
struct Cue {
    double seconds = 0.0, lookRight = 0.0, lookUp = 0.0, speed = 0.0, engagement = 0.0, sun = 1.0, rain = 0.0;
    int actor = 0;
    bool photo = false;
};

// The target is in head-local centimetres. Reject an object behind the
// character, even if the camera is close to the back of the head.
inline void attend(Cue& c, double forward, double rightward, double upward, double interest) {
    const double across = std::hypot(forward, rightward);
    const double distance = std::hypot(across, upward);
    const double visible =
        ease((forward / std::max(1.0, distance) - 0.27) / 0.53) * ease((distance - 9.0) / 24.0);
    const double focus = clamp(interest, 0.0, 1.0) * visible;
    c.engagement = focus;
    c.lookRight = clamp(std::atan2(rightward, forward) * 1.82, -0.97, 0.97) * focus;
    c.lookUp = clamp(std::atan2(upward, across) * 1.87, -0.86, 0.86) * focus;
}

struct Expression {
    double blink = 0.0, lookRight = 0.0, lookUp = 0.0, smile = 0.0, lift = 0.0, squint = 0.0, tilt = 0.0;

    double distance(const Expression& b) const {
        return std::max({std::abs(blink - b.blink), std::abs(lookRight - b.lookRight),
                         std::abs(lookUp - b.lookUp), std::abs(smile - b.smile), std::abs(lift - b.lift),
                         std::abs(squint - b.squint), std::abs(tilt - b.tilt)});
    }
};

inline double randomUnit(uint32_t k) {
    k = (k ^ (k >> 16)) * 0x45d9f3bu;
    k = (k ^ (k >> 16)) * 0x45d9f3bu;
    return double((k ^ (k >> 16)) >> 8) / 16777216.0;
}

inline Expression expression(Cue cue) {
    const double clock = std::max(0.0, cue.seconds);
    const uint32_t key = uint32_t(cue.actor) * 9791u + 313u;
    const double phase = clock + 0.37 + 3.2 * randomUnit(key);
    const double period = 4.2 + 0.67 * randomUnit(key + 1);
    const double event = std::floor(phase / period);
    const uint32_t serial = uint32_t(std::fmod(event, 4294967296.0)) * 379u + key;
    const double start = 0.58 + 2.46 * randomUnit(serial + 2);
    const auto close = [](double t, double length) {
        return ease(t / (length * 0.31)) * ease((length - t) / (length * 0.56));
    };
    const double t = phase - period * event - start;
    const double len = 0.172 + 0.049 * randomUnit(serial + 3);
    const double twice = randomUnit(serial + 4) < 0.132 ? close(t - 0.287, len * 0.87) : 0.0;
    const double pace = ease(cue.speed / 5.8), nearby = clamp(cue.engagement, 0.0, 1.0);
    auto glance = [&](double cycle, uint32_t id) {
        const double n = std::floor(phase / cycle);
        const uint32_t a = uint32_t(std::fmod(n, 4294967296.0)) * 17u + key + id;
        const double shift = phase - cycle * n;
        return 2.0 * mix(randomUnit(a), randomUnit(a + 17), ease(shift / 0.163)) - 1.0;
    };
    Expression s;
    s.blink = cue.photo ? 0.0 : std::max(close(t, len), twice);
    const double focus = cue.photo ? 0.068 : 0.56 - 0.39 * nearby - 0.13 * pace;
    s.lookRight = clamp(cue.lookRight + focus * glance(1.36, 57) + 0.016 * std::sin(phase * 4.32), -1.0, 1.0);
    s.lookUp = clamp(cue.lookUp + 0.52 * focus * glance(1.81, 79) - 0.081 * pace, -0.92, 0.92);
    s.smile = clamp((cue.photo ? 0.84 : 0.085 + 0.46 * nearby) + 0.065 * std::sin(phase * 1.35) - 0.09 * pace,
                    0.0, 0.96);
    s.lift =
        clamp(0.31 * nearby + 0.16 * std::sin(phase * 2.24) + 0.24 * glance(2.71, 91) - 0.28 * pace, -1.0, 1.0);
    s.squint =
        clamp(0.097 * s.smile + 0.073 * clamp(cue.sun, 0.0, 1.0) + 0.15 * cue.rain + 0.064 * pace, 0.0, 0.31);
    s.tilt = 0.24 * glance(2.38, 33) + 0.16 * std::sin(phase * 0.88);
    return s;
}

// Update the attached head in its own local frame. Gaze follows actual
// targets with a short delay. Eye closures are never smoothed across frames.
struct Animator {
    double clock = -1.0, published = -1.0, horizontal = 0.0, vertical = 0.0;
    Expression current{};
    bool frozenPortrait = false;

    bool next(Cue request, double metres, bool force = false) {
        const double dt = request.seconds - clock;
        // Photo framing can change while the simulation clock is paused.
        const bool orbit =
            request.photo && dt == 0.0 &&
            (std::abs(request.lookRight - horizontal) > 0.008 || std::abs(request.lookUp - vertical) > 0.008);
        const bool snap =
            clock < 0.0 || dt < 0.0 || dt > 0.48 || request.photo != frozenPortrait || force || orbit;
        const double f = snap ? 1.0 : 1.0 - std::exp(-dt * 13.8);
        horizontal = mix(horizontal, request.lookRight, f);
        vertical = mix(vertical, request.lookUp, f);
        request.lookRight = horizontal;
        request.lookUp = vertical;
        clock = request.seconds;
        frozenPortrait = request.photo;
        const auto value = expression(request);
        const bool blinking = value.blink > 0.003 || current.blink > 0.003;
        const double interval = blinking && metres < 7.0 ? 1.0 / 75.0
                                : metres < 5.0           ? 1.0 / 36.0
                                : metres < 11.0          ? 1.0 / 24.0
                                                         : 1.0 / 14.0;
        if (!snap && (clock - published < interval || current.distance(value) < 0.009))
            return false;
        current = value;
        published = clock;
        return true;
    }
};

struct Point {
    double x = 0.0, y = 0.0, z = 0.0;

    Point operator+(Point p) const { return {x + p.x, y + p.y, z + p.z}; }

    Point operator-(Point p) const { return {x - p.x, y - p.y, z - p.z}; }

    Point operator*(double f) const { return {x * f, y * f, z * f}; }

    double dot(Point p) const { return x * p.x + y * p.y + z * p.z; }

    Point unit() const { return *this * (1.0 / std::sqrt(std::max(1.0e-16, dot(*this)))); }

    Point cross(Point p) const { return {y * p.z - z * p.y, z * p.x - x * p.z, x * p.y - y * p.x}; }
};

inline double bell(double v, double span) {
    const double x = v / span;
    return std::exp(-x * x);
}

inline Point read(const float* p) {
    return {p[0], -p[2], p[1]};
}

inline void write(float* dest, Point p) {
    dest[0] = float(p.x);
    dest[1] = float(p.z);
    dest[2] = float(-p.y);
}

inline uint32_t rgb(const uint8_t* c) {
    return uint32_t(c[0]) << 16 | uint32_t(c[1]) << 8 | c[2];
}

inline void putColor(uint8_t* bytes, uint32_t c) {
    bytes[0] = uint8_t(c >> 16);
    bytes[1] = uint8_t(c >> 8);
    bytes[2] = uint8_t(c);
    bytes[3] = 255;
}

inline uint32_t color(double r, double g, double b) {
    return (uint32_t(clamp(r, 0.0, 255.0)) << 16) | (uint32_t(clamp(g, 0.0, 255.0)) << 8) |
           uint32_t(clamp(b, 0.0, 255.0));
}

inline uint32_t tone(uint32_t a, uint32_t b, double f) {
    auto blend = [&](int n) {
        return mix(double((a >> n) & 255u), double((b >> n) & 255u), clamp(f, 0.0, 1.0));
    };
    return color(blend(16), blend(8), blend(0));
}

struct Mesh {
    std::vector<float> xyz, norm;
    std::vector<uint8_t> rgba;

    void resize(size_t count) {
        xyz.resize(3 * count);
        norm.resize(3 * count);
        rgba.resize(4 * count);
    }
};
enum class Detail : uint8_t {
    Other,
    White,
    Iris,
    Pupil,
    Glint,
    Lash,
    Fold,
    Brow,
    Nostril,
    Lower,
    Upper,
    Seam
};

inline Detail part(uint32_t c) {
    switch (c) {
        case 0xefe8da:
            return Detail::White;
        case 0x4a302d:
            return Detail::Iris;
        case 0x201e24:
            return Detail::Pupil;
        case 0xfff7e4:
            return Detail::Glint;
        case 0x35232a:
            return Detail::Lash;
        case 0xb8775e:
        case 0xc78773:
            return Detail::Fold;
        case 0x352728:
        case 0x402e2c:
            return Detail::Brow;
        case 0x965c4a:
            return Detail::Nostril;
        case 0xcc7f74:
        case 0xc38571:
            return Detail::Lower;
        case 0xb66962:
        case 0xaf6b5b:
            return Detail::Upper;
        case 0x884c46:
            return Detail::Seam;
        default:
            return Detail::Other;
    }
}

struct Feature {
    Point p, normal;
    double relief = 0.0, t = 0.0, v = 0.0;
    uint32_t base = 0;
    Detail type = Detail::Other;
};

struct Contour {
    double low = 0.0, high = 0.0;
};

class Portrait {
    static constexpr int width = 137, height = 146;
    static constexpr double bottom = 1530.0;
    std::vector<float> surface;
    double sx = 1.0, sy = 1.0, sz = 1.0, span = 1.0;
    bool female = false;

    Point unpack(const float* xyz) const {
        const Point v = read(xyz);
        return {v.x * 1000.0 / sx, v.y * 1000.0 / sy - 8.0, v.z * 1000.0 / sz + 1508.0};
    }

    void pack(float* dest, Point p) const {
        write(dest, {p.x * sx * 0.001, (p.y + 8.0) * sy * 0.001, (p.z - 1508.0) * sz * 0.001});
    }

    void project(Point a, Point b, Point c) {
        if (std::max({a.y, b.y, c.y}) < 33.0)
            return;
        const double area = (b.x - a.x) * (c.z - a.z) - (b.z - a.z) * (c.x - a.x);
        if (std::abs(area) < 1.0e-7)
            return;
        const int x0 = std::max(0, int(std::ceil(std::min({a.x, b.x, c.x}) + width / 2)));
        const int x1 = std::min(width - 1, int(std::floor(std::max({a.x, b.x, c.x}) + width / 2)));
        const int y0 = std::max(0, int(std::ceil(std::min({a.z, b.z, c.z}) - bottom)));
        const int y1 = std::min(height - 1, int(std::floor(std::max({a.z, b.z, c.z}) - bottom)));
        for (int j = y0; j <= y1; ++j)
            for (int i = x0; i <= x1; ++i) {
                const double x = i - width / 2 - a.x, z = bottom + j - a.z;
                const double u = (x * (c.z - a.z) - z * (c.x - a.x)) / area;
                const double v = (z * (b.x - a.x) - x * (b.z - a.z)) / area;
                if (u < -0.0001 || v < -0.0001 || u + v > 1.0001)
                    continue;
                auto& value = surface[j * width + i];
                value = std::max(value, float(a.y + u * (b.y - a.y) + v * (c.y - a.y)));
            }
    }

    Contour profile(double t) const {
        const double shape = std::pow(std::max(0.001, 1.0 - t * t), 0.8);
        const double z = 1620.5 + (female ? 2.8 : 2.0) * t;
        return {z - (female ? 5.7 : 4.88) * shape, z + (female ? 7.3 : 5.85) * shape};
    }

public:
    std::vector<Feature> features;
    std::vector<uint32_t> triangles;

    explicit Portrait(bool girl)
        : sx(girl ? 0.945 : 1.0), sy(girl ? 0.965 : 1.0), sz(girl ? 0.937 : 1.0), span(girl ? 16.3 : 15.85),
          female(girl) {}

    bool ready() const { return !surface.empty() && !features.empty() && !triangles.empty(); }

    double depth(double x, double z) const {
        x = clamp(x + width / 2, 0.0, width - 1.0001);
        z = clamp(z - bottom, 0.0, height - 1.0001);
        const int i = int(x), j = int(z), p = j * width + i;
        return mix(mix(surface[p], surface[p + 1], x - i),
                   mix(surface[p + width], surface[p + width + 1], x - i), z - j);
    }

    // Bake a projection of the actual facial triangles. The eyelids follow
    // the curved skin at every gaze angle, including the close-up profile.
    bool skin(const float* xyz, const float* normals, const uint32_t* indices, int count, int indexCount,
              Mesh& result) {
        if (!xyz || !normals || !indices || count != 1626 || indexCount != 9696)
            return false;
        result.resize(count);
        std::vector<Point> points(count), smooth(count), corrected(count);
        for (int i = 0; i < count; ++i) {
            Point p = unpack(xyz + 3 * i);
            const double face = ease((p.y - 26.0) / 35.0);
            const double u = std::abs(p.x);
            const double nose = bell(p.x, 13.2) * bell(p.z - 1586.0, 11.5);
            const double wing = bell(u - 12.0, 7.3) * bell(p.z - 1581.0, 6.5);
            const double eye = bell(u - 30.0, 20.0) * bell(p.z - 1621.0, 14.0);
            const double cheek = bell(u - 41.0, 19.0) * bell(p.z - 1593.0, 17.0);
            const double lips = bell(p.x, 28.0) * bell(p.z - 1554.0, 11.0);
            const double chin = bell(p.x, 23.0) * bell(p.z - 1522.0, 12.0);
            const double blend =
                bell(u - 31.0, 24.0) * (1.82 * bell(p.z - 1578.0, 16.0) - 0.66 * bell(p.z - 1559.0, 13.0));
            p.y += face * (-2.14 * nose - 0.65 * wing + 0.78 * eye + 1.25 * cheek - 0.87 * chin + blend);
            points[i] = p;
            pack(result.xyz.data() + 3 * i, p);
            const double blush = face * (0.77 * cheek + 0.29 * nose + 0.27 * lips);
            const double shade = face * (0.91 * eye + 0.21 * wing + 0.22 * lips);
            putColor(result.rgba.data() + 4 * i,
                     color(255.0 - 12.0 * shade, 253.0 - 19.0 * blush - 18.0 * shade,
                           251.0 - 11.0 * blush - 13.0 * shade));
        }
        surface.assign(width * height, 0.0f);
        for (int i = 0; i < indexCount; i += 3) {
            const auto a = indices[i], b = indices[i + 1], c = indices[i + 2];
            if (std::max({a, b, c}) >= uint32_t(count)) {
                surface.clear();
                return false;
            }
            project(points[a], points[b], points[c]);
            Point n = (points[b] - points[a]).cross(points[c] - points[a]);
            n = n * (1.0 / std::sqrt(std::sqrt(std::max(0.001, n.dot(n)))));
            if (n.dot(read(normals + 3 * a)) < 0.0)
                n = n * -1.0;
            for (auto j : {a, b, c})
                corrected[j] = corrected[j] + n;
        }
        if (depth(0.0, 1585.0) < 75.0 || depth(38.0, 1619.0) < 41.0) {
            surface.clear();
            return false;
        }
        for (auto& n : corrected)
            n = n.unit();
        for (int pass = 0; pass < 2; ++pass) {
            std::fill(smooth.begin(), smooth.end(), Point{});
            for (int i = 0; i < indexCount; ++i) {
                const int start = i - i % 3;
                auto& n = smooth[indices[i]];
                n = n + corrected[indices[start + (i + 1) % 3]] + corrected[indices[start + (i + 2) % 3]];
            }
            for (int i = 0; i < count; ++i)
                corrected[i] = (corrected[i] * 0.57 + smooth[i].unit() * 0.43).unit();
        }
        for (int i = 0; i < count; ++i) {
            const Point p = points[i], base = read(normals + 3 * i);
            const double alpha =
                ease((p.y - 27.0) / 35.0) * ease((p.z - 1510.0) / 22.0) * ease((1686.0 - p.z) / 25.0);
            const double bridge = bell(p.x, 18.0) * bell(p.z - 1588.0, 18.0);
            const Point face = {p.x / 83.0, 1.0, (p.z - 1606.0) * 0.0039};
            const double center = 0.45 * bell(p.z - 1573.0, 26.0) * bell(p.x, 52.0);
            const Point n = (base * (1.0 - 0.91 * alpha) + corrected[i] * (alpha * 0.91) +
                             face.unit() * (alpha * (0.084 + center + 0.24 * bridge)))
                                .unit();
            write(result.norm.data() + 3 * i, n);
        }
        return true;
    }

    bool bind(const float* xyz, const float* normals, const uint8_t* colors, const uint32_t* indices, int count,
              int indexCount) {
        if (surface.empty() || !xyz || !normals || !indices || !colors || count != (female ? 1093 : 1013) ||
            indexCount != (female ? 5598 : 5166))
            return false;
        std::vector<Feature> captured;
        captured.reserve(count);
        int irises = 0, pupils = 0, white = 0;
        for (int i = 0; i < count; ++i) {
            const Point p = unpack(xyz + i * 3), n = read(normals + i * 3);
            const auto base = rgb(colors + i * 4);
            const auto type = part(base);
            Feature a{p, n, p.y - depth(p.x, p.z), (std::abs(p.x) - 32.1) / span, 0.0, base, type};
            if (type == Detail::Iris || type == Detail::Pupil) {
                int& row = type == Detail::Iris ? irises : pupils;
                const double r = (female ? 6.45 : 5.96) * (type == Detail::Iris ? 1.0 : 0.64);
                a.t = clamp((std::abs(p.x) - 31.25) / r, -0.985, 0.985);
                a.v = ((row % 50) / 10) * 0.25;
                ++row;
            } else if (type == Detail::White) {
                const auto lid = profile(a.t);
                a.v = clamp((p.z - lid.low) / std::max(0.001, lid.high - lid.low), 0.0, 1.0);
                ++white;
            }
            captured.push_back(a);
        }
        if (irises != 100 || pupils != 100 || white != 130)
            return false;
        for (int i = 0; i < indexCount; ++i)
            if (indices[i] >= uint32_t(count))
                return false;
        triangles.assign(indices, indices + indexCount);
        features = std::move(captured);
        return true;
    }

    Contour aperture(double t, const Expression& s) const {
        const double k = std::pow(std::max(0.001, 1.0 - t * t), 0.77);
        const double mid = 1620.34 + (female ? 2.01 : 1.50) * t + 0.86 * s.lookUp * k;
        const double low = mid - (female ? 5.65 : 5.09) * k + 1.27 * s.squint * k;
        const double high = mid + (female ? 7.26 : 6.52) * k - 2.8 * s.squint * k;
        const double shut = mid - 1.83 * k;
        return {mix(low, shut - 0.018, s.blink), mix(high, shut + 0.018, s.blink)};
    }

    void animate(const Expression& s, Mesh& result) const {
        if (!ready())
            return;
        result.resize(features.size());
        const double open = 1.0 - s.blink;
        for (size_t i = 0; i < features.size(); ++i) {
            const auto& a = features[i];
            Point p = a.p, n = a.normal;
            const double side = p.x < 0.0 ? -1.0 : 1.0;
            uint32_t c = a.base;
            const double dx = 3.82 * s.lookRight, dy = 2.24 * s.lookUp;
            const double center = 31.42 * side + dx;
            const double middle = 1621.36 + dy;
            auto globe = [&](double t, double z, double layer) {
                const auto lid = aperture(t, s);
                const double v = clamp((z - lid.low) / std::max(0.001, lid.high - lid.low), 0.0, 1.0);
                const double bump = 2.08 * std::max(0.0, 1.0 - t * t) * std::sin(halfTurn * v) * open;
                return depth(p.x, z) + 1.39 + bump + layer - (open < 0.038 ? 8.0 : 0.0);
            };
            switch (a.type) {
                case Detail::White: {
                    const auto lid = aperture(a.t, s);
                    p.z = mix(lid.low, lid.high, a.v);
                    p.y = globe(a.t, p.z, 0.0);
                    const double shade = ease((a.v - 0.48) * 2.0) * 0.65 + std::abs(a.t) * 0.33 + s.blink * 0.3;
                    c = tone(0xeae4dc, 0xaa8879, shade);
                    n = (Point{side * 0.28 + 0.37 * a.t * side, 1.0, (a.v - 0.5) * 0.37}).unit();
                    break;
                }
                case Detail::Iris:
                case Detail::Pupil: {
                    const bool pupil = a.type == Detail::Pupil;
                    const double radius = (female ? 6.86 : 6.66) * (pupil ? 0.608 : 1.0);
                    p.x = center + side * radius * a.t;
                    const double t = (std::abs(p.x) - 32.1) / span;
                    const auto lid = aperture(t, s);
                    const double segment = radius * std::sqrt(1.0 - a.t * a.t);
                    const double lo = clamp(middle - segment, lid.low, lid.high - 0.015);
                    const double hi = clamp(middle + segment, lo + 0.015, lid.high);
                    p.z = mix(lo, hi, a.v);
                    p.y = globe(t, p.z, pupil ? 1.38 : 0.82);
                    const double u = (p.z - middle) / radius;
                    const double border = ease((a.t * a.t + u * u - 0.41) / 0.53);
                    c = pupil ? 0x17151a : tone(tone(0xa77048, 0x4f332c, 0.42 + 0.61 * u), 0x2e201f, border);
                    n = (Point{side * 0.18 + 0.26 * a.t * side, 1.0, u * 0.28}).unit();
                    break;
                }
                case Detail::Glint: {
                    const double glintX = center - 1.78, glintZ = middle + 1.51;
                    const auto cover = aperture((std::abs(glintX) - 32.1) / span, s);
                    const double visibility = ease((cover.high - glintZ - 0.23) / 1.84);
                    const double size = std::max(0.038, visibility);
                    const double x0 = side * 31.4 - 1.9, z0 = 1623.45;
                    const double f0 = depth(x0, z0) + 5.68;
                    p.x = glintX + (p.x - x0) * size;
                    p.z = glintZ + (p.z - z0) * size;
                    const double t = (std::abs(p.x) - 32.1) / span;
                    const double f = globe(t, p.z, 2.14) + (p.y - f0) * size;
                    p.y = visibility < 0.04 ? depth(p.x, p.z) - 3.2 + (p.y - f0) * size : f;
                    c = 0xfff5dc;
                    n = {0.0, 1.0, 0.0};
                    break;
                }
                case Detail::Lash:
                case Detail::Fold: {
                    const bool upper = a.type == Detail::Lash;
                    const auto before = profile(a.t), after = aperture(a.t, s);
                    const bool lower = !upper && p.z < before.low + 1.7;
                    if (lower)
                        p.z += after.low - before.low;
                    else
                        p.z += (after.high - before.high) * (upper ? 1.0 : 0.58);
                    p.y = depth(p.x, p.z) + a.relief + (upper ? 1.15 : 0.31);
                    c = upper ? (female ? 0x30202a : 0x402a29) : tone(0xc98b72, 0xdb9f7c, s.blink);
                    n = (n + Point{side * 0.12, 0.68, 0.21}).unit();
                    break;
                }
                case Detail::Brow: {
                    const double arc = clamp((std::abs(p.x) - 12.0) / 45.0, 0.0, 1.0);
                    p.z += s.lift * (1.4 + 1.79 * (1.0 - arc)) + 0.97 * s.tilt * side - 0.39 * s.blink + 0.63 -
                           1.18 * arc;
                    p.y = depth(p.x, p.z) + a.relief + 0.37;
                    c = female ? 0x483332 : 0x38282a;
                    n = (n + Point{side * 0.09, 0.76, 0.12}).unit();
                    break;
                }
                case Detail::Nostril:
                    p.z = 1579.7 + 1.27 * (p.z - 1579.7);
                    p.y = depth(p.x, p.z) + clamp(a.relief - 1.24, 0.56, 2.31);
                    c = 0x8d5548;
                    n = (n + Point{0.0, 0.72, 0.23}).unit();
                    break;
                case Detail::Upper:
                case Detail::Lower:
                case Detail::Seam: {
                    const double x = clamp(p.x / 22.0, -1.0, 1.0);
                    p.x *= 1.052 + 0.073 * s.smile;
                    p.z += s.smile * (4.26 * x * x - 0.28) + x * s.tilt * 0.51 + 0.109 * (p.z - 1554.4);
                    p.y = depth(p.x, p.z) + a.relief + 0.48;
                    if (a.type == Detail::Upper)
                        c = female ? 0xbf6e68 : 0xb16c5f;
                    if (a.type == Detail::Lower)
                        c = female ? 0xd38b81 : 0xc98876;
                    if (a.type == Detail::Seam)
                        c = female ? 0x874845 : 0x804840;
                    n = (n + Point{x * 0.21, 0.84, 0.16}).unit();
                    break;
                }
                default:
                    break;
            }
            pack(result.xyz.data() + i * 3, p);
            write(result.norm.data() + i * 3, n);
            putColor(result.rgba.data() + i * 4, c);
        }
    }
};
} // namespace nl::portrait
