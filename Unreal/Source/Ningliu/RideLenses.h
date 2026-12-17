#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace nl::ride {
// The baked vehicle kit combines the sedan's white reversing strips with
// opaque trim, and the shuttle's round lenses with silver. Split the original
// triangles at load time, without overlay polygons or changes to the assets.
struct Lenses {
    std::vector<std::uint32_t> rest, lit;

    bool split(bool bus, const float* xyz, const std::uint8_t* colors, const std::uint32_t* index, int count) {
        auto lamp = [&](std::uint32_t i) {
            const float* p = xyz + 3 * i;
            const auto* c = colors + 4 * i;
            const double x = std::abs(p[0]), h = p[1], back = p[2];
            if (bus)
                return c[0] == 204 && c[1] == 207 && c[2] == 210 && back > 2.84 && x > 0.699 && x < 0.839 &&
                       h > 0.585 && h < 0.723;
            return c[0] == 242 && c[1] == 246 && c[2] == 252 && back > 2.25 && x > 0.372 && x < 0.52 &&
                   h > 0.707 && h < 0.739;
        };
        rest.reserve(count);
        for (int j = 0; j + 2 < count; j += 3) {
            const auto* tri = index + j;
            auto& keep = lamp(tri[0]) && lamp(tri[1]) && lamp(tri[2]) ? lit : rest;
            keep.insert(keep.end(), tri, tri + 3);
        }
        return lit.size() == (bus ? 360u : 120u) && !rest.empty();
    }
};
}
