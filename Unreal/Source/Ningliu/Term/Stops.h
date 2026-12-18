#pragma once
#include <array>

namespace nl::term {
enum class Stop {
    Dicos,
    Coffee,
    Library,
    Mingde,
    Gate,
    Square,
    Track,
    Wind,
    None
};
struct StopInfo {
    const char* name;
    double x, z, height, radius;
};

// Walkable approaches, not building centroids. Coffee is a fictional pop-up
// on the library terrace. The last row has no navigation target.
inline constexpr StopInfo places[] = {{"德克士门口", -1868.90, 208.20, 0.055, 6.0},
                                      {"图书馆瑞幸", -2368.00, 406.00, 0.683, 5.5},
                                      {"图书馆南门", -2384.23, 400.684, 0.683, 7.0},
                                      {"明德楼入口", -1914.19, 217.69, 0.51, 7.0},
                                      {"中苑老校门", -1885.58, 393.45, 0.055, 8.0},
                                      {"气象楼招新点", -1528.00, 253.40, 0.055, 12.0},
                                      {"中苑主田径场", -2514.71, 644.74, 0.126, 9.0},
                                      {"南广场测风点", -1554.00, 273.00, 0.055, 5.0},
                                      {"", 0, 0, 0, 0}};
static_assert(std::size(places) == int(Stop::None) + 1);

constexpr const StopInfo& place(Stop stop) {
    return places[int(stop) >= 0 && stop < Stop::None ? int(stop) : int(Stop::None)];
}

inline Stop nearby(double x, double z, double height) {
    for (int i = 0; i < int(Stop::None); ++i) {
        const auto& p = places[i];
        const double dx = p.x - x, dz = p.z - z, dy = p.height - height;
        if (dy * dy < 2.25 && dx * dx + dz * dz <= p.radius * p.radius)
            return Stop(i);
    }
    return Stop::None;
}
} // namespace nl::term
