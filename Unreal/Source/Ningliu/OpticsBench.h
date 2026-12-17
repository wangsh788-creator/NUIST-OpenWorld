#pragma once
#include <algorithm>
#include <cmath>

namespace nl::optics {
// Angles are measured from the surface normal. The glass slab is an
// illustrative material with index 1.50. Draw only the selected ray.
inline constexpr double rad = 3.14159265358979323846 / 180.0, glass = 1.5;

struct Beam {
    double theta;
    bool reflected;
    bool total;
};

inline constexpr int initial(int question) {
    return question == 2 ? 52 : 30;
}

inline Beam trace(int question, int degrees) {
    const double angle = double(std::clamp(degrees, 0, 85));
    if (question == 0)
        return {angle, true, false};
    const double transmitted = std::sin(angle * rad) * (question == 1 ? 1.0 / glass : glass);
    if (transmitted > 1.0)
        return {angle, true, true};
    return {std::asin(transmitted) / rad, false, false};
}

inline constexpr int change(int degrees, int delta) {
    return std::clamp(degrees + delta, 0, 85);
}
}
