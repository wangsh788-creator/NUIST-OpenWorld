#pragma once
#include "CampusSim.h"

namespace nl::readings {
// At walking height only. These are optional observations, not a mission
// trigger. Nearby doors, group activities and vehicles keep priority.
struct Place {
    V at;
    double h, reach;
    const char* prompt;
    const char* text;
};

inline constexpr Place stops[] = {
    {{-2045.964, 179.36}, 0.565, 2.45, "读《师说》", "韩愈《师说》   /   师者，所以传道受业解惑也。"},
    {{-2054.832, 233.183},
     0.055,
     2.35,
     "看范仲淹像",
     "范仲淹《岳阳楼记》   /   先天下之忧而忧，后天下之乐而乐。"},
    {{-1998.25, 139.599},
     0.202,
     2.66,
     "在水亭辨方向",
     "藕舫园   /   沿折桥原路上岸，再去池北走直桥，就能到藕舫楼。"},
    {{-2025.96, 228.42},
     0.055,
     2.4,
     "读花坛字牌",
     "从南信大走向世界   /   往草坪深处看，路的中间是范仲淹像。"}};

inline const Place* nearPoint(const Pose& pose) {
    for (const auto& stop : stops) {
        if (std::abs(stop.at.x - pose.p.x) > stop.reach || std::abs(stop.h - pose.h) > 0.22)
            continue;
        if ((stop.at - pose.p).len() <= stop.reach)
            return &stop;
    }
    return nullptr;
}
} // namespace nl::readings
