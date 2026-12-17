// Coordinates are relative to the original south building, with positive y
// south. The west link and north entrance follow Models/Landmarks/mingde.py.
// Both wings form one continuous walkable floor, including the curved bay.
namespace nl::mingde {
inline constexpr int index = 1, southRooms = 7, northRooms = 4;
inline constexpr double southLimit = -6.82, west = -19.903, east = -6.21, throat = -18.045;
inline constexpr double passage = (west + throat) * 0.5, court = -21.43, farWall = -41.96, doorX = 5.415;
inline constexpr double curveX = 22.08, curveY = -28.595, curveR = 14.94;
inline constexpr double hallLine = -32.64, left = -25.70, right = curveX + curveR;
inline constexpr V gate{doorX, court};
inline constexpr V supports[] = {{-11.11, -10.17}, {-11.11, -17.93}, {-21.82, -26.14}, {-6.72, -26.14},
                                 {2.64, -26.14},   {8.19, -26.14},   {19.46, -26.14},  {28.23, -26.14}};
inline constexpr V seats[] = {{-11.77, -14.04}, {-13.88, -23.67}, {-4.11, -23.67},
                              {16.05, -23.67},  {27.53, -23.67},  {30.19, -31.46}};
inline constexpr V plants[] = {{-7.27, -7.92},  {-7.27, -20.33}, {-24.77, -22.61},
                               {-8.85, -29.47}, {23.09, -30.28}, {33.87, -23.14}};

inline Pose outside(double extra = 0.0) {
    const auto& b = teachingSite(index);
    return {b.world({doorX, -21.21 + 1.06 + extra}), 0.51, b.yaw};
}

inline bool entrance(Pose p, double reach) {
    const auto& b = teachingSite(index);
    const auto q = b.local(p.p);
    const double delta = q.z - (-21.21 + 1.06);
    return std::abs(q.x - doorX) < 2.64 && delta >= -0.81 && delta <= reach && std::abs(p.h - 0.51) < 0.56;
}

inline void northLobby(TeachingPlan& p) {
    p.northMingde = true;
    p.pos = {doorX, court - 1.75};
    p.facing = p.building().yaw;
    p.smoothHeight = p.base();
    p.speed = 0.0;
}

inline bool inNorth(V q) {
    return q.z <= court;
}

inline bool inLink(V q) {
    return q.z < court + 0.001 ? false : q.z < southLimit;
}

inline bool byNorth(V q) {
    return std::abs(q.x - doorX) < 2.48 && std::abs(q.z - court) < 2.16;
}

inline bool useNorth(const TeachingPlan& p) {
    return p.byDoor() ? byNorth(p.pos) : p.northMingde;
}

// A capsule that straddles a joint has to fit in its actual clear opening.
// The same outline also sweeps the camera boom and validates save positions.
inline bool within(V q, double r) {
    if (q.z >= southLimit + r)
        return std::abs(q.x) <= 25.7 - r && q.z <= 6.82 - r;
    if (q.z > court - r) {
        if (q.x < west + r || q.x > east - r)
            return false;
        return q.z <= southLimit - r || q.x <= throat - r;
    }
    if (q.z < farWall + r || q.x < left + r || q.x > right - r)
        return false;
    if (q.x <= curveX || q.z >= curveY)
        return true;
    return (q - V{curveX, curveY}).size2() <= (curveR - r) * (curveR - r);
}

inline V slide(V p, V q, double r) {
    if (within(q, r))
        return q;
    if (within({q.x, p.z}, r))
        return {q.x, p.z};
    if (within({p.x, q.z}, r))
        return {p.x, q.z};
    return p;
}

// Restrict terrain removal to the footprint of the upper facade. Outdoor
// tree clusters, paving and the remainder of the court remain visible.
inline bool facade(V q) {
    if (q.z >= -20.18)
        return q.z <= -6.13 && q.x >= west - 1.21 && q.x <= east + 1.21;
    if (q.x < -27.54 || q.x > 38.41 || q.z < -44.97)
        return false;
    return q.x <= curveX || q.z >= curveY || (q - V{curveX, curveY}).size2() < 17.11 * 17.11;
}

inline void furnishHall(TeachingPlan& p) {
    const double rise = p.building().rise;
    for (auto q : supports)
        p.props.push_back({q, {0.237, 0.237}, rise});
    for (auto q : seats)
        p.props.push_back({q, {1.743, 0.37}, 1.041});
    for (auto q : plants)
        p.props.push_back({q, {0.285, 0.285}, 1.281});
    // Rounded corner gallery with the campus model's fan of windows.
    p.props.push_back({{26.74, -34.44}, {2.437, 0.391}, 2.334});
    p.props.push_back({{26.74, -37.24}, {2.437, 0.391}, 2.334});
    for (double z : {-10.271, -14.046, -17.821})
        p.props.push_back({{-8.91, z}, {0.183, 1.456}, 2.094});
}

// Validate a pre-connector journey against its actual old floor, then move
// only the seats and aisles affected by the narrower 01 classroom.
inline bool migrate(TeachingPlan& p, V local, V aisle, int chair) {
    if (!p.mingde() || std::abs(local.z) > p.innerD() || std::abs(local.x) > p.innerW())
        return false;
    TeachingPlan old;
    old.site = p.site;
    old.level = p.level;
    old.between = p.between;
    old.arrange(false);
    if (chair >= 0) {
        if (!old.restoreAisle(aisle))
            return false;
        old.pos = aisle;
        if (!old.sit(chair) || (old.pos - local).size2() > 0.0001)
            return false;
        const auto& c = p.chairs[chair];
        if ((c.p - local).size2() > 0.0001 || !p.canStand(aisle) || p.roomAt(aisle) != c.room) {
            if (!p.aisleFor(chair, aisle))
                return false;
        }
        p.pos = aisle;
        return p.sit(chair);
    }
    if (!old.restoreAisle(local))
        return false;
    p.pos = local;
    if (p.canStand(local) && old.roomAt(local) == p.here())
        return true;
    // A former clear aisle may now be a desk. Find a nearby clear position
    // on the same side of the classroom door, without changing floors.
    for (int ring = 1; ring <= 48; ++ring)
        for (int j = 0; j < 48; ++j) {
            V candidate = local + front(j * tau / 48.0) * (0.125 * ring);
            if (p.canStand(candidate) && p.roomAt(candidate) == old.roomAt(local)) {
                p.pos = candidate;
                return true;
            }
        }
    return false;
}
}
