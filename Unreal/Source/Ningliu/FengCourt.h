#pragma once
#include "CampusSim.h"

// World metres. +x runs east along the southern courts, +north points up the stairs.
// The mapped centres and site outline are also checked by tools/feng_layout.py.
namespace nl::feng {
inline constexpr int count = 8;
inline constexpr double deck = 3.06, siteAngle = 8.67 * tau / 360.0, stairsX = -6.8;
inline constexpr double goalY = 12.425, goalH = deck + 3.0395, ringR = 0.2325, wire = 0.0115;
inline constexpr double boardNear = 12.829, boardFar = 12.905, boardBottom = deck + 2.888,
                        boardTop = deck + 3.938;
inline constexpr double postY = 14.63, postHalfWidth = 0.236, postHalfLength = 0.195;
inline constexpr V origin{-2146.0, 322.0};

struct Court {
    V centre;
    double degrees;
};

// South row from west to east, then the two remaining eastern courts going north.
inline constexpr Court courts[count] = {
    {{-2166.5375, 410.5200}, 10.011059}, {{-2148.8100, 407.6600}, 10.021526},
    {{-2131.2575, 404.8600}, 10.011059}, {{-2112.6275, 402.5350}, 9.990121},
    {{-2095.0800, 399.2550}, 10.021526}, {{-2077.4100, 396.8125}, 10.023376},
    {{-2082.2475, 366.4525}, 10.012907}, {{-2087.0975, 336.8050}, 7.903067}};

inline V world(double x, double north) {
    return origin + right(-siteAngle) * x + front(-siteAngle) * north;
}

inline V local(V p) {
    const auto d = p - origin;
    return {d.dot(right(-siteAngle)), d.dot(front(-siteAngle))};
}

inline double angle(int i) {
    return courts[i].degrees * tau / 360.0;
}

inline V court(int i, double x, double north) {
    return courts[i].centre + right(-angle(i)) * x + front(-angle(i)) * north;
}

inline V relative(int i, V p) {
    const auto d = p - courts[i].centre;
    return {d.dot(right(-angle(i))), d.dot(front(-angle(i)))};
}

inline int index(Pose p) {
    if (p.h < deck - 0.15 || p.h >= deck + 1.35 || (p.p - origin).size2() > 125.0 * 125.0)
        return -1;
    for (int i = 0; i < count; ++i) {
        const auto q = relative(i, p.p);
        if (std::abs(q.x) < 7.70 && std::abs(q.z) < 14.25)
            return i;
    }
    return -1;
}

inline bool floor(Pose p) {
    return index(p) >= 0;
}

inline Pose entrance() {
    return {world(stairsX, -110.0), 0.055, -siteAngle};
}

inline Pose entry() {
    return entrance();
}

inline Pose landing() {
    return {world(stairsX, -100.36), deck, -siteAngle};
}

inline Pose spawn(int i = 2) {
    return {court(i, 0.0, -6.0), deck, -angle(i)};
}

inline Pose viewpoint() {
    const auto eye = world(-43.0, -100.2);
    return {eye, deck, (court(2, 0.0, 0.0) - eye).yaw()};
}
} // namespace nl::feng
