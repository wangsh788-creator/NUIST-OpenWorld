#pragma once
#include "BallGroundLayout.h"
#include "FengCourt.h"

namespace nl::outdoor {
inline constexpr int count = [] {
    int n = feng::count;
    for (const auto& grid : grounds::grids)
        n += grid.columns * grid.rows;
    return n;
}();

struct Position {
    V center;
    double angle, deck;
    const char* name;
    int number;
};

inline Position position(int id) {
    if (id < 0 || id >= count)
        return {{}, 0.0, 0.0, "", 0};
    if (id < feng::count)
        return {feng::courts[id].centre, feng::angle(id), feng::deck, "风云", id + 1};
    id -= feng::count;
    for (const auto& grid : grounds::grids) {
        const int size = grid.columns * grid.rows;
        if (id < size) {
            const double angle = grid.angle * tau / 360.0;
            const double x = (id % grid.columns - (grid.columns - 1) * 0.5) * grid.columnStep;
            const double z = (id / grid.columns - (grid.rows - 1) * 0.5) * grid.rowStep;
            return {grid.middle + right(-angle) * x + front(-angle) * z, angle, grid.deck, grid.name, id + 1};
        }
        id -= size;
    }
    return {{}, 0.0, 0.0, "", 0};
}

inline V court(int id, double x, double north) {
    const auto site = position(id);
    return site.center + right(-site.angle) * x + front(-site.angle) * north;
}

inline V relative(int id, V p) {
    const auto site = position(id);
    const auto d = p - site.center;
    return {d.dot(right(-site.angle)), d.dot(front(-site.angle))};
}

// Place the player facing the nearer hoop on the first court of a bank.
inline Pose spawn(int bank) {
    if (bank < 0 || bank >= int(std::size(grounds::grids)))
        return {};
    int id = feng::count;
    for (int i = 0; i < bank; ++i)
        id += grounds::grids[i].columns * grounds::grids[i].rows;
    const auto site = position(id);
    return {court(id, 0.0, 6.0), site.deck, -site.angle};
}

inline int index(Pose p) {
    if (!std::isfinite(p.h) || !std::isfinite(p.p.x) || !std::isfinite(p.p.z))
        return -1;
    if (p.h >= feng::deck - 0.15)
        return feng::index(p);
    int first = feng::count;
    for (const auto& grid : grounds::grids) {
        const auto delta = p.p - grid.middle;
        if (p.h >= grid.deck - 0.15 && p.h < grid.deck + 1.35 && delta.size2() < 10000.0) {
            // Only the nearest cell can contain the player. The spaces between
            // painted rectangles are walkways, including the ends behind the pads.
            const double bearing = -grid.angle * tau / 360.0;
            const int col = int(std::floor(delta.dot(right(bearing)) / grid.columnStep + grid.columns * 0.5));
            const int row = int(std::floor(delta.dot(front(bearing)) / grid.rowStep + grid.rows * 0.5));
            if (col >= 0 && col < grid.columns && row >= 0 && row < grid.rows) {
                const int id = first + row * grid.columns + col;
                const auto q = relative(id, p.p);
                if (std::abs(q.x) < 7.70 && std::abs(q.z) < 14.25)
                    return id;
            }
        }
        first += grid.columns * grid.rows;
    }
    return -1;
}
} // namespace nl::outdoor
