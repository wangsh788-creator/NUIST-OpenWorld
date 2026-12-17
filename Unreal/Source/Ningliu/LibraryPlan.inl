// Included by TeachingPlan.h. The library fits inside the existing central
// volume of library.py. No changes to the outdoor facade or its blockers.
namespace nl::library {
inline Pose outside(bool north = false, double extra = 0.0) {
    const auto& b = teachingSite(librarySite);
    if (!north)
        return b.outside(extra);
    // The north vestibule projects beyond the main block. Its top step
    // is too shallow for a standing capsule, so use the next tread.
    return {b.world({0.0, -22.27 - 0.85 - extra}), 0.5448, turn(b.yaw + halfTurn)};
}

inline bool entrance(Pose p, double reach) {
    const auto& b = teachingSite(librarySite);
    const auto q = b.local(p.p);
    if (std::abs(q.x) > 2.97)
        return false;
    const bool north = q.z < 0.0;
    const auto door = outside(north);
    const double along = std::abs(q.z) - std::abs(b.local(door.p).z);
    return along >= -0.77 && along <= reach && std::abs(p.h - door.h) < 0.56;
}

inline void northLobby(TeachingPlan& p) {
    p.card.north = true;
    p.pos = {0.0, -p.innerD() + 1.72};
    p.facing = turn(p.building().yaw + halfTurn);
    p.smoothHeight = p.base();
    p.speed = 0.0;
}

inline bool usingNorth(const TeachingPlan& p) {
    return p.byDoor() ? p.pos.z < 0.0 : p.card.north;
}

inline void arrange(TeachingPlan& p) {
    const double cut = p.stairEnd(), w = p.innerW(), d = p.innerD();
    const double rise = p.building().rise;
    auto zone = [&](double west, double east, double north, double south, int id) {
        p.rooms.push_back({west, east, north, south, id + 1,
                           isSeatArea(id) ? RoomUse::Reading : RoomUse::Lounge, destinations[id].x});
    };
    zone(-2.90, 2.90, 2.82, 7.26, Service);
    zone(cut, -2.11, -12.80, -3.22, WestStacks);
    zone(2.11, w, -12.80, -3.22, EastStacks);
    zone(cut, -3.36, 2.07, 15.87, WestDesks);
    zone(3.36, w, 2.07, 15.87, EastDesks);
    zone(cut, w, -d, -12.81, Quiet);
    // The stair and lift bay is shared with the six teaching wings. A
    // return wall keeps the landing within the actual turning area.
    p.walls.push_back({{p.divider(), 7.28}, {p.stairWidth * 0.5, 0.09}, rise});
    // A shallow liner keeps the player and the camera clear of the north
    // extension's inner wall at -17.03 m in the existing outdoor mesh.
    p.walls.push_back({{0.0, -17.19}, {w, 0.228}, rise});
    for (double x : banks)
        p.props.push_back({{x, bookY}, {rackWidth * 0.5, rackDepth * 0.5}, 2.279});
    p.props.push_back({helpDesk, {2.74, 1.164}, 1.784});
    for (const auto q : columns)
        p.props.push_back({q, {0.287, 0.287}, rise});
    for (const auto q : greens)
        p.props.push_back({q, {0.347, 0.347}, 1.479});
    auto table = [&](double x, double y, int room, int row) {
        constexpr double width = 4.32, offset = 1.016;
        const int index = int(p.desks.size());
        p.desks.push_back({{x, y}, width, room, row, 0, 8, 0.0});
        p.props.push_back({{x, y}, {width * 0.5, 1.304}, 1.028});
        p.props.push_back({{x, y}, {width * 0.5, 0.129}, 1.108});
        for (int side : {-1, 1})
            for (int j = 0; j < 4; ++j) {
                const int seed = p.level * 113 + index * 41 + j * 13 + side * 9 + 90;
                const int person = j && seed % 9 == 0 ? (seed / 3) % 8 : -1;
                p.chairs.push_back({{x + width * ((j + 0.5) / 4.0 - 0.5), y + side * offset},
                                    room,
                                    index,
                                    side * (j + 1),
                                    person});
            }
    };
    for (int row = 0; row < 3; ++row) {
        const double y = 4.19 + 4.39 * row;
        table(-6.85, y, WestDesks, row);
        table(6.56, y, EastDesks, row);
        table(12.29, y, EastDesks, row);
    }
    table(-6.85, -14.80, Quiet, 3);
    table(6.56, -14.80, Quiet, 3);
}
}
