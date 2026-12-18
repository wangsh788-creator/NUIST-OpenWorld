#pragma once
#include <algorithm>
#include <cmath>

// Subtract a rectangular aperture from a triangle in aperture space.
// Preserve barycentric weights to interpolate normals, UVs and vertex colours.
// X is across the opening, Y is vertical, Z points into the wall (metres).
namespace nl::fracture {
struct Corner {
    double x, y, z, u, v;

    double axis(int i) const { return i == 0 ? x : i == 1 ? y : z; }

    Corner mixWith(const Corner& b, double t) const {
        return {x + (b.x - x) * t, y + (b.y - y) * t, z + (b.z - z) * t, u + (b.u - u) * t, v + (b.v - v) * t};
    }
};

struct Triangle {
    Corner a, b, c;
};

inline double area2(const Corner& a, const Corner& b, const Corner& c) {
    const double x = b.x - a.x, y = b.y - a.y, z = b.z - a.z;
    const double s = c.x - a.x, t = c.y - a.y, r = c.z - a.z;
    const double i = y * r - z * t, j = z * s - x * r, k = x * t - y * s;
    return i * i + j * j + k * k;
}

struct Polygon {
    // A triangle clipped by six half spaces has at most nine vertices.
    int count;
    Corner points[12];

    void append(const Corner& p) { points[count++] = p; }
};

struct Aperture {
    double lo[3], hi[3];

    bool overlaps(const Corner& a, const Corner& b, const Corner& c) const {
        for (int i = 0; i < 3; ++i) {
            const double p = a.axis(i), q = b.axis(i), r = c.axis(i);
            if (std::max({p, q, r}) < lo[i] || std::min({p, q, r}) > hi[i])
                return false;
        }
        return true;
    }

    bool contains(const Corner& p) const {
        for (int i = 0; i < 3; ++i)
            if (p.axis(i) < lo[i] || p.axis(i) > hi[i])
                return false;
        return true;
    }

    // false means no change (including mere edge/corner contact). Empty
    // output with true means complete removal. No allocation in this loop.
    template <typename Emit>
    bool cut(const Corner& a, const Corner& b, const Corner& c, Emit emit, double& removed,
             Polygon* debris = nullptr) const {
        removed = 0.0;
        if (!overlaps(a, b, c))
            return false;
        if (contains(a) && contains(b) && contains(c)) {
            if (debris) {
                debris->count = 3;
                debris->points[0] = a;
                debris->points[1] = b;
                debris->points[2] = c;
            }
            removed = 0.5 * std::sqrt(area2(a, b, c));
            return removed > 1.0e-10;
        }
        Polygon polys[2], saved[6];
        int now = 0;
        polys[0].count = 0;
        polys[0].append(a);
        polys[0].append(b);
        polys[0].append(c);
        for (int i = 0; i < 6; ++i) {
            const auto& ring = polys[now];
            now ^= 1;
            auto& keep = polys[now];
            auto& outside = saved[i];
            outside.count = keep.count = 0;
            const int axis = i / 2;
            auto distance = [&](const Corner& p) {
                return (i % 2) ? hi[axis] - p.axis(axis) : p.axis(axis) - lo[axis];
            };
            Corner prev = ring.points[ring.count - 1];
            double dp = distance(prev);
            for (int j = 0; j < ring.count; ++j) {
                const auto& p = ring.points[j];
                const double d = distance(p);
                if ((dp >= 0.0) != (d >= 0.0)) {
                    const auto border = prev.mixWith(p, dp / (dp - d));
                    outside.append(border);
                    keep.append(border);
                }
                if (d >= 0.0)
                    keep.append(p);
                else
                    outside.append(p);
                prev = p;
                dp = d;
            }
            if (keep.count < 3)
                return false;
        }
        const auto& interior = polys[now];
        for (int j = 2; j < interior.count; ++j)
            removed += 0.5 * std::sqrt(area2(interior.points[0], interior.points[j - 1], interior.points[j]));
        if (removed < 1.0e-9)
            return false;
        if (debris) {
            debris->count = 0;
            for (int j = 0; j < interior.count; ++j)
                debris->append(interior.points[j]);
        }
        for (const auto& ring : saved)
            for (int j = 2; j < ring.count; ++j) {
                const auto& first = ring.points[0];
                const auto& second = ring.points[j - 1];
                const auto& last = ring.points[j];
                if (area2(first, second, last) > 4.0e-20)
                    emit(first, second, last);
            }
        return true;
    }
};
} // namespace nl::fracture
