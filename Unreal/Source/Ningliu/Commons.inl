#pragma once

// Four-person model dorm, shared lobbies and dining rooms. Street co-ordinates
// come from the same apertures as the outside models. One enclosed interior is
// built on demand on a separate elevation so street geometry never clips in.
namespace nl::commons {
struct Address {
    const char *name, *osm;
    V landing, normal;
    bool hall;
};

inline constexpr Address sites[] = {
#include "CommonsSites.inl"
};
inline constexpr int count = int(sizeof(sites) / sizeof(Address));
static_assert(count == commonsEnd - interiorCount);
inline constexpr int dining = interiorCount, home = dining + 1;

inline bool valid(int id) {
    return id >= interiorCount && id < commonsEnd;
}

inline const Address& address(int id) {
    return sites[valid(id) ? id - interiorCount : 0];
}

inline bool kitchen(int id) {
    return valid(id) && address(id).hall;
}

inline bool dorm(int id) {
    return id == home;
}

inline const TeachingSite& floor(int id) {
    static const auto plans = []() {
        std::array<TeachingSite, count> rows{};
        for (int i = 0; i < count; ++i) {
            const auto& a = sites[i];
            const bool room = i == 1;
            const double depth = a.hall ? 18.2 : room ? 9.6 : 10.8, width = a.hall ? 25.4 : room ? 7.8 : 12.0;
            const double yaw = std::atan2(-a.normal.x, a.normal.z);
            rows[i] = {a.name,
                       a.landing + front(yaw) * (depth * 0.5 + 2.65),
                       yaw,
                       width,
                       depth,
                       68.055,
                       a.hall ? 4.88
                       : room ? 3.44
                              : 3.86,
                       1,
                       0.0,
                       2.65,
                       false,
                       0.055};
        }
        return rows;
    }();
    return plans[valid(id) ? id - interiorCount : 0];
}

inline int near(Pose p, double reach) {
    if (std::abs(p.h - 0.055) > 0.62)
        return -1;
    double best = 100.0;
    int result = -1;
    for (int i = 0; i < count; ++i) {
        const V delta = p.p - sites[i].landing;
        if (delta.size2() > 25.0)
            continue;
        const double out = delta.dot(sites[i].normal);
        if (out < -2.12 || out > reach || std::abs(delta.dot(sites[i].normal.cw())) > 2.69)
            continue;
        if (delta.size2() < best) {
            best = delta.size2();
            result = i + interiorCount;
        }
    }
    return result;
}

inline constexpr V bunk[4] = {{-2.82, -2.44}, {2.82, -2.44}, {-2.82, 0.92}, {2.82, 0.92}};
inline constexpr V counter[3] = {{-6.4, -5.23}, {0.0, -5.23}, {6.4, -5.23}};
inline constexpr V table[9] = {{-9.47, 0.25}, {-5.0, 0.25}, {5.0, 0.25},  {9.47, 0.25}, {-9.47, 4.66},
                               {-5.0, 4.66},  {5.0, 4.66},  {9.47, 4.66}, {0.0, -1.53}};
inline constexpr V lounge[4] = {{-3.04, -1.08}, {3.04, -1.08}, {-3.04, 2.38}, {3.04, 2.38}};
inline constexpr int sharedTable = 0;

inline V stop(int i) {
    return {bunk[i].x * 0.44, bunk[i].z};
}

inline V buy(int i) {
    return counter[i] + V{0.0, 1.14};
}

inline V eat() {
    return table[sharedTable] + V{0.58, 1.56};
}

template <int N> inline int closest(const V (&objects)[N], V p, double reach) {
    int picked = -1;
    for (int i = 0; i < N; ++i) {
        const double d = (objects[i] - p).len();
        if (d <= reach) {
            picked = i;
            reach = d;
        }
    }
    return picked;
}

inline int byBed(V p) {
    return closest(bunk, p, 2.17);
}

inline int byWindow(V p) {
    return p.z < -3.37 ? closest(counter, p, 2.74) : -1;
}

inline int chairIndex(int desk, int side, int across) {
    return desk * 4 + (side > 0 ? 2 : 0) + (across > 0 ? 1 : 0);
}

inline constexpr int reserved = sharedTable * 4 + 3;

inline void arrange(TeachingPlan& p) {
    const double w = p.innerW(), d = p.innerD();
    p.rooms.push_back({-w, w, -d, d, 1, RoomUse::Lounge, 0.0});
    const auto solid = [&](V at, double width, double depth, double height) {
        p.props.push_back({at, {width * 0.5, depth * 0.5}, height});
    };
    if (dorm(p.site)) {
        for (const auto& k : bunk) {
            solid(k, 1.54, 2.44, 2.47);
            solid({k.x > 0 ? 1.92 : -1.92, k.z + 0.75}, 0.32, 0.47, 2.16);
            solid({k.x > 0 ? 1.86 : -1.86, k.z - 0.34}, 0.45, 0.49, 0.94);
        }
        for (int s : {-1, 1})
            solid({s * 2.43, 3.72}, 2.22, 0.92, 2.56);
        solid({0.0, -4.31}, 3.17, 0.52, 0.77);
        return;
    }
    const bool hall = kitchen(p.site);
    if (hall) {
        p.walls.push_back({{0.0, -6.85}, {w, 1.86}, 1.08});
        for (int sign : {-1, 1})
            for (double z : {-3.25, 2.36, 7.53})
                solid({sign * (w - 0.57), z}, 0.91, 0.87, 1.46);
    } else {
        solid({0.0, -4.62}, 10.56, 0.92, 2.6);
        for (int sign : {-1, 1})
            solid({sign * (w - 0.43), 0.57}, 0.83, 7.5, 1.3);
    }
    for (int j = 0; j < (hall ? 9 : 4); ++j) {
        const V at = hall ? table[j] : lounge[j];
        p.desks.push_back({at, 2.36, 0, j, 0, 4, 0.0});
        solid(at, 2.36, 0.98, 0.77);
        for (int s : {-1, 1})
            for (int a : {-1, 1}) {
                const V seat = at + V{0.58 * a, 0.791 * s};
                const int n = chairIndex(j, s, a);
                const int person = hall && p.site == dining && j == sharedTable ? (n == reserved ? -1 : n + 2)
                                   : (n * 3 + p.site) % 7 <= 1                  ? (n + p.site) % 7
                                                                                : -1;
                p.chairs.push_back({seat, 0, j, s, person});
                solid(seat, 0.43, 0.45, 0.87);
            }
    }
}
} // namespace nl::commons
