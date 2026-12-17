#pragma once
#include "CampusSky.h"

namespace nl::weather {
struct Motion {
    V clouds{}, drops{};
    double last = -1.0, wetness = 0;

    void tick(const Sample& a, double now) {
        if (last < 0.0 || now < last || now - last > 5.0) {
            wetness = a.wet;
            clouds = drops = {};
        } else {
            const double dt = now - last;
            const V step = a.wind() * dt;
            clouds += step * 1.51;
            drops += step * 0.32;
            // The edge of a shower moves quickly. Tarmac takes longer
            // than the falling drops to dry once the rain has stopped.
            wetness = mix(wetness, a.wet, 1.0 - std::exp(-dt * (a.wet > wetness ? 0.81 : 0.061)));
        }
        last = now;
    }
};

struct Vertex {
    V p;
    double h;
    uint32_t rgb;
    double alpha;
}; // linear RGB bytes

struct Surface {
    std::vector<Vertex> points;
    std::vector<int> faces;

    void start(bool rebuild) {
        points.clear();
        if (rebuild)
            faces.clear();
    }

    void quad(int a, int b, int c, int d) { faces.insert(faces.end(), {a, b, c, a, c, d}); }
};

inline bool insideCabin(V p, double h, const Pose& vehicle) {
    if (h > vehicle.h + 3.15 || h < vehicle.h - 0.1)
        return false;
    const V delta = p - vehicle.p;
    const V axis = front(vehicle.ang);
    return std::abs(delta.dot(axis)) < 3.32 && std::abs(delta.dot(axis.cw())) < 1.31;
}

struct Shower {
    static constexpr int edge = 17;
    static constexpr double spacing = 1.65;

    struct Node {
        double floor = 0.0;
        bool covered = false;
    };

    std::array<Node, edge * edge> canopy{};
    V origin{1.0e9, 1.0e9};
    double layer = 1.0e9;
    Surface mesh;
    int drops = 0;

    void sampleGround(const City& city, const Pose& eye) {
        if ((eye.p - origin).size2() < 13.42 && std::abs(eye.h - layer) < 1.45)
            return;
        origin = eye.p;
        layer = eye.h;
        for (int n = 0; n < edge * edge; ++n) {
            const V p = origin + V{double(n % edge - edge / 2), double(n / edge - edge / 2)} * spacing;
            const auto f = city.ground(p, eye.h);
            canopy[n] = {f.wet ? -0.4 : f.h, city.covered({p, f.h, 0})};
        }
    }

    bool rebuild(const City& city, const Pose& eye, const Pose& focus, bool cabin, int quality,
                 const Sample& air, const Motion& motion, double seconds) {
        sampleGround(city, eye);
        const int count = quality == 0 ? 700 : quality == 1 ? 1260 : 1820;
        const bool changed = drops != count;
        drops = count;
        mesh.start(changed);
        if (changed) {
            mesh.points.reserve(count * 4);
            mesh.faces.reserve(count * 6);
        }
        const double rain = clamp(air.rainRate / 29.0, 0.0, 1.0);
        const double radius = quality == 0 ? 7.28 : 9.28;
        const double near = cabin ? 1.98 : 0.67;
        const V tilt = air.wind() * 0.32;
        const auto wrap = [](double u, double period) {
            return u - period * std::floor((u + period * 0.5) / period);
        };
        for (int n = 0; n < count; ++n) {
            const uint32_t key = uint32_t(n) * 37u;
            const double speed = 7.4 + unorm(key + 1) * 5.8;
            const double size = 0.016 + unorm(key + 2) * 0.022;
            const V ray = {wrap(unorm(key + 3) * radius * 2.0 + motion.drops.x - eye.p.x, 2.0 * radius),
                           wrap(unorm(key + 4) * radius * 2.0 + motion.drops.z - eye.p.z, 2.0 * radius)};
            const V p = eye.p + ray;
            const double h = eye.h + wrap(unorm(key + 5) * 9.7 - seconds * speed - eye.h, 9.7);
            const double distance = ray.len();
            const int i = int(std::floor((p.x - origin.x) / spacing + 0.5)) + edge / 2;
            const int j = int(std::floor((p.z - origin.z) / spacing + 0.5)) + edge / 2;
            const auto& ground = canopy[std::clamp(i, 0, edge - 1) + std::clamp(j, 0, edge - 1) * edge];
            const double height = speed * size;
            const bool hidden = ground.covered || h < ground.floor + 0.063 || distance < near ||
                                (cabin && insideCabin(p, h, focus)) || unorm(key + 6) > 0.31 + rain * 0.69;
            const double alpha = hidden ? 0.0
                                        : (0.14 + 0.21 * unorm(key + 7)) * ease((radius - distance) * 0.59) *
                                              ease((distance - near) * 2.25) * (0.46 + 0.54 * air.solar) *
                                              ease(rain * 2.9);
            const V dx = ray.cw() * ((0.0028 + distance * 0.00079) / std::max(0.1, distance));
            const V tail = p - tilt * size;
            const uint32_t tint = n % 3 == 0 ? 0xe3f6ffu : 0xbed6e8u;
            mesh.points.push_back({p - dx, h, tint, alpha});
            mesh.points.push_back({p + dx, h, tint, alpha});
            mesh.points.push_back({tail + dx * 0.49, h + height, tint, alpha * 0.086});
            mesh.points.push_back({tail - dx * 0.49, h + height, tint, alpha * 0.086});
            if (changed)
                mesh.quad(4 * n, 4 * n + 1, 4 * n + 2, 4 * n + 3);
        }
        return changed;
    }
};

struct Pool {
    V p, axis;
    double size, breadth;
    uint32_t key;
    // Road tops in the terrain pack are 0.046 m. Puddles sit below
    // the road markings (0.066 m). Ground() returns the walking plane.
    static constexpr double height = 0.054;

    V outline(double u) const {
        const double t = u * tau, phase = unorm(key) * tau;
        const double r = 0.88 + 0.12 * std::sin(t * 3.0 + phase) + 0.10 * std::cos(5.0 * t - phase) +
                         0.056 * std::sin(9.0 * t + phase);
        return axis * (size * r * std::cos(t)) + axis.cw() * (breadth * r * std::sin(t));
    }

    static bool valid(const City& city, V at) {
        const auto f = city.ground(at);
        return f.road >= 0 && f.tunnel < 0 && !f.track && !f.wet && !f.platform &&
               std::abs(f.h - 0.055) < 0.002 && !city.covered({at, f.h}) && !city.blocked(at, f.h, 0.08, 0.16);
    }

    bool clear(const City& city) const {
        if (!valid(city, p))
            return false;
        // Check both the 16/24-vertex render contours and intermediate
        // samples. The lobes may reach a step between two cardinal rays.
        for (int j = 0; j < 32; ++j)
            if (!valid(city, p + outline(double(j) / 32)))
                return false;
        for (int j = 1; j < 24; ++j)
            if (j % 3 != 0 && !valid(city, p + outline(double(j) / 24)))
                return false;
        return true;
    }
};

struct Gleam {
    V p, axis;
    double lum = 0.0;

    // Mirror image of a lamp on the road, stretched along the viewing
    // ray by the rippled surface. Positions are all in metres.
    static Gleam reflect(const Pose& eye, const Pose& lamp, double emission) {
        const V delta = lamp.p - eye.p;
        const double lower = eye.h - Pool::height, upper = lamp.h - Pool::height;
        if (lower <= 0 || upper <= 0 || delta.size2() < 0.01)
            return {};
        return {eye.p + delta * (lower / (lower + upper)), delta.unit(),
                emission * ease((48.0 - delta.len()) * 0.042)};
    }

    double amount(V at) const {
        const V d = at - p;
        const double cross = d.dot(axis.cw()), along = d.dot(axis);
        return lum / (1.0 + cross * cross * 5.7 + along * along * 0.166);
    }
};

struct Puddles {
    std::vector<Pool> pools;
    std::vector<Gleam> lights;
    Surface mesh;
    V center{1.0e9, 1.0e9};
    int detail = -1;
    double last = -1;
    bool dirty = true;

    static uint32_t pack(Rgb v) {
        return (uint32_t(clamp(v.r, 0.0, 255.0)) << 16) | (uint32_t(clamp(v.g, 0.0, 255.0)) << 8) |
               uint32_t(clamp(v.b, 0.0, 255.0));
    }

    bool locate(const City& city, V focus, int quality) {
        if ((focus - center).size2() < 8.0 * 8.0 && detail == quality)
            return false;
        center = focus;
        detail = quality;
        pools.clear();
        const double limit = quality == 0 ? 24.0 : 35.0;
        const size_t count = quality == 0 ? 10 : quality == 1 ? 19 : 28;
        for (size_t i = 0; i < city.lanes.size(); ++i) {
            const auto& lane = city.lanes[i];
            if (lane.width < 3.24 || std::min(lane.a.x, lane.b.x) > focus.x + limit ||
                std::min(lane.a.z, lane.b.z) > focus.z + limit ||
                std::max(lane.a.x, lane.b.x) < focus.x - limit ||
                std::max(lane.a.z, lane.b.z) < focus.z - limit)
                continue;
            const V path = lane.b - lane.a;
            const double len = path.len();
            if (len < 4.4)
                continue;
            const V axis = path / len;
            const int steps = 1 + int(len / 10.65);
            for (int n = 0; n < steps; ++n) {
                const uint32_t key = scramble(uint32_t(i) * 3817u + uint32_t(n) * 12343u + 1u);
                if (unorm(key + 1) > 0.86)
                    continue;
                const double offset = (n + 0.24 + 0.52 * unorm(key + 2)) * len / steps;
                const double side =
                    (unorm(key + 3) < 0.5 ? -1.0 : 1.0) * (0.15 + 0.17 * unorm(key + 4)) * lane.width;
                const V p = lane.a + axis * offset + axis.cw() * side;
                if ((p - focus).size2() > limit * limit)
                    continue;
                const double size =
                    std::min({0.67 + 1.02 * unorm(key + 5), offset * 0.74, (len - offset) * 0.74});
                const double across = std::min({0.23 + 0.42 * unorm(key + 6), lane.width * 0.138, size * 0.68});
                const Pool a{p, axis, size, across, key};
                bool clear = true;
                for (const auto& b : pools)
                    if ((b.p - p).size2() < (a.size + b.size) * (a.size + b.size)) {
                        clear = false;
                        break;
                    }
                if (clear && a.clear(city))
                    pools.push_back(a);
            }
        }
        std::sort(pools.begin(), pools.end(),
                  [&](const auto& a, const auto& b) { return (a.p - focus).size2() < (b.p - focus).size2(); });
        if (pools.size() > count)
            pools.resize(count);
        dirty = true;
        return true;
    }

    // A low-cost sky reflection sampled in the reflected view direction.
    // This remains visible when SSR is disabled on a low graphics setting.
    static Rgb skyColor(V ray, double height, const Sample& air, const SkyFrame* image) {
        if (!image || image->data.empty())
            return blend({9, 12, 21}, {106, 126, 144}, air.solar);
        const double u = fract((ray.yaw() - 0.45) / tau + 0.5);
        const double v = 0.5 - std::atan2(height, ray.len()) / halfTurn;
        const int x = int(u * image->width) % image->width;
        const int y = int(clamp(v * image->height, 0.0, image->height - 1.0));
        const auto rgb = image->data[x + y * image->width];
        auto linear = [&](int shift) {
            const double ch = double((rgb >> shift) & 255u);
            return ch * ch / 255.0;
        };
        return {linear(16), linear(8), linear(0)};
    }

    bool rebuild(const Pose& eye, const Sample& air, double wetness, double seconds, const SkyFrame* image) {
        const bool changed = dirty;
        dirty = false;
        last = seconds;
        mesh.start(changed);
        const int segments = detail == 0 ? 16 : 24;
        for (const auto& a : pools) {
            const double distance = (a.p - eye.p).len();
            const double alpha =
                ease((detail == 0 ? 21.0 : 30.0) * 0.18 - distance * 0.18) * ease(wetness * 1.1);
            const double strength = alpha * (0.23 + 0.33 * ease(distance * 0.15));
            auto shade = [&](V p, double fraction) {
                const double ripples = 0.031 * std::sin((p.x + p.z * 0.88) * 24.0 + seconds * 3.7);
                const V ray = p - eye.p;
                const Rgb sky = skyColor(ray, eye.h - a.height + ripples, air, image);
                double shine = 0.0;
                for (const auto& lamp : lights)
                    shine += lamp.amount(p);
                Rgb tint = sky * (0.86 + ripples) + Rgb{255, 126, 41} * (shine * 1.4);
                mesh.points.push_back({p, a.height, pack(tint), strength * fraction});
            };
            const int start = int(mesh.points.size());
            shade(a.p, 0.96);
            for (int n = 0; n < segments; ++n) {
                const V delta = a.outline(double(n) / segments) * (0.81 + 0.19 * wetness);
                const int i = start + 1 + n * 3;
                const int j = start + 1 + ((n + 1) % segments) * 3;
                shade(a.p + delta * 0.45, 0.89);
                shade(a.p + delta * 0.84, 1.0);
                shade(a.p + delta, 0);
                if (changed) {
                    mesh.faces.insert(mesh.faces.end(), {start, i, j});
                    mesh.quad(i, i + 1, j + 1, j);
                    mesh.quad(i + 1, i + 2, j + 2, j + 1);
                }
            }
            const double rain = clamp(air.rainRate / 29.0, 0.0, 1.0);
            for (int q = 0; q < (detail == 0 ? 1 : 3); ++q) {
                const uint32_t seed = a.key + 31 + q * 11;
                const double clock = seconds * (1.84 + 0.88 * unorm(seed)) + unorm(seed + 1);
                const uint32_t cycle = uint32_t(std::max(0.0, std::floor(clock)));
                const double life = fract(clock);
                const V centerPoint = a.p + a.axis * ((unorm(seed + 2 + cycle) - 0.5) * a.size * 0.79) +
                                      a.axis.cw() * ((unorm(seed + 4 + cycle) - 0.5) * a.breadth * 0.55);
                const double radius = std::min(0.164, a.breadth * 0.39) * (0.08 + 0.92 * life);
                const double opacity = (1.0 - life) * rain * 0.57 * alpha * (0.36 + 0.64 * air.solar);
                const int first = int(mesh.points.size());
                constexpr int sides = 12;
                for (int j = 0; j < sides; ++j) {
                    const V dir = front(tau * j / sides);
                    mesh.points.push_back({centerPoint + dir * radius, a.height + 0.0032, 0xc1d8eeu, opacity});
                    mesh.points.push_back(
                        {centerPoint + dir * (radius + 0.012), a.height + 0.0032, 0xd3efffu, opacity * 0.08});
                    if (changed) {
                        const int b = first + 2 * j, c = first + 2 * ((j + 1) % sides);
                        mesh.quad(b, b + 1, c + 1, c);
                    }
                }
            }
        }
        return changed;
    }
};
} // namespace nl::weather
