#pragma once
#include "CampusSim.h"

// Local frame of Models/Landmarks/sports.py in metres, +z towards north.
// Reused for court physics, lighting, room names, review and traversal tests.
namespace nl::hall {
inline constexpr double angle = 8.53 * tau / 360.0, center = -11.4;
inline constexpr V origin{-1331.74, -5.35};

inline V world(double x, double north) {
    return origin + right(-angle) * x + front(-angle) * north;
}

inline V local(V p) {
    const auto d = p - origin;
    return {d.dot(right(-angle)), d.dot(front(-angle))};
}

inline V relative(V p) {
    const auto q = local(p);
    return {q.x, q.z - center};
}

inline V court(double x, double depth) {
    return world(x, center + depth);
}

inline bool floor(Pose p) {
    const auto q = relative(p.p);
    return std::abs(q.x) < 10.35 && std::abs(q.z) < 14.83 && p.h >= 0.0 && p.h < 1.25;
}

inline int section(Pose p) {
    if ((p.p - origin).size2() > 88.0 * 88.0 || p.h > 19.0)
        return -1;
    const auto q = local(p.p);
    if (std::abs(q.x) < 36.6 && q.z >= 27.0 && q.z <= 63.0 && p.h < 12.5)
        return 4;
    if (std::abs(q.x) < 5.3 && q.z > 17.6 && q.z < 27.0 && p.h < 4.2)
        return 3;
    if (std::abs(q.x) >= 36.6 || q.z < -60.0 || q.z > 17.6)
        return -1;
    if (q.z < -33.64)
        return 2;
    return std::abs(q.x) > 14.5 && std::abs(q.z - center) < 21.13 && std::abs(q.x) < 28.65 ? 1 : 0;
}
} // namespace nl::hall
