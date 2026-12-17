// A rotated east wing with a skylit gallery only on the second floor.
// The survey frame used by tools/oufang_facade.py becomes (u+1, d+45.97)
// here. +x runs south past the two schools, +z points west to the pond.
namespace nl::oufang {
inline constexpr double axis = 9.52, door = 45.51, join = 9.85, left = 1.22, rightEdge = 17.98;
inline constexpr double halfOpening = 3.21, court = 41.34;
inline constexpr V piers[] = {{4.46, 42.98}, {13.88, 42.98}, {4.46, 32.66}, {14.58, 32.66},
                              {4.46, 20.65}, {14.58, 20.65}, {4.46, 13.11}, {14.58, 13.11}};
inline constexpr V benches[] = {{2.02, 16.93}, {17.18, 16.93}, {2.02, 36.76}, {17.18, 36.76}};
inline constexpr V plants[] = {{2.12, 11.31}, {17.08, 11.31}, {2.12, 40.35}, {17.08, 40.35}};
inline constexpr V pendulum{4.44, 26.55}, prism{14.60, 26.55};

inline const TeachingSite& building() {
    // An enclosed volume above the campus, as in Commons.inl. Even the
    // lower storey is clear of terrain. The street height is independent.
    static const TeachingSite site = [] {
        const auto yaw = std::atan2(18.94, 3.29);
        const V center = V{-1953.93, 127.13} - right(yaw) + front(yaw) * 45.97;
        return TeachingSite{"藕舫楼", center, yaw,   36.40, 20.14, 68.055,      4.12,
                            8,        axis,   1.005, false, 1.417, door - 10.07};
    }();
    return site;
}

inline bool entrance(Pose p, double reach) {
    const auto& b = building();
    const auto q = b.local(p.p) - b.threshold(b.apron);
    return std::abs(q.x) < 2.11 && q.z >= -0.84 && q.z <= reach && std::abs(p.h - b.landingHeight) < 0.12;
}

// The IDs below also address the small signs in oufang.png. Assignments are
// for play, with 205 and 305 inspired by the campus's physics open day.
inline constexpr int demonstration = 12, optics = 13, modelling = 14, computing = 15, reading = 16,
                     seminar = 17, lecture = 18, lounge = 19;

inline constexpr int topic(int level, int room) {
    constexpr int programmes[8][5] = {{computing, seminar, reading, optics, computing},
                                      {optics, computing, reading, modelling, lecture},
                                      {optics, computing, seminar, optics, demonstration},
                                      {demonstration, optics, computing, reading, optics},
                                      {computing, reading, seminar, modelling, demonstration},
                                      {modelling, computing, reading, seminar, computing},
                                      {computing, reading, seminar, computing, modelling},
                                      {seminar, reading, computing, modelling, lecture}};
    return level >= 0 && level < 8 && room > 0 && room <= 5 ? programmes[level][room - 1] : lounge;
}

inline constexpr const char* name(int level, int room, bool brief = false) {
    constexpr const char* labels[][2] = {{"物理演示室", "物理演示"}, {"光学实验室", "光学实验"},
                                         {"数模研讨室", "数模研讨"}, {"计算实验室", "计算实验"},
                                         {"自习阅览室", "自习"},     {"研讨教室", "研讨"},
                                         {"报告厅", "报告厅"},       {"休息区", "休息"}};
    return labels[topic(level, room) - demonstration][brief ? 1 : 0];
}

inline constexpr RoomUse kind(int level, int room) {
    constexpr RoomUse types[] = {RoomUse::Computer, RoomUse::Computer, RoomUse::Seminar,   RoomUse::Computer,
                                 RoomUse::Reading,  RoomUse::Seminar,  RoomUse::Classroom, RoomUse::Lounge};
    return types[topic(level, room) - demonstration];
}

inline bool optical(int level, int room) {
    return topic(level, room) <= optics;
}

inline bool maths(int level, int room) {
    const auto subject = topic(level, room);
    return subject == modelling || subject == computing || (level >= 5 && subject != lounge);
}

inline bool within(V q, int level, double r) {
    if (std::abs(q.x) > rightEdge - r || q.z < -join + r)
        return false;
    if (q.z <= join - r)
        return true;
    if (level != 1 || q.x < left + r || q.z > door - 0.22 - r)
        return false;
    return q.z >= join + r || std::abs(q.x - axis) <= halfOpening - r;
}

inline V slide(V p, V q, int level, double r) {
    if (within(q, level, r))
        return q;
    if (within({q.x, p.z}, level, r))
        return {q.x, p.z};
    if (within({p.x, q.z}, level, r))
        return {p.x, q.z};
    return p;
}

inline void furnishGallery(TeachingPlan& p) {
    const double height = p.building().rise;
    for (auto v : piers)
        p.props.push_back({v, {0.305, 0.255}, height});
    for (auto v : benches)
        p.props.push_back({v, {0.381, 1.51}, 0.976});
    for (auto v : plants)
        p.props.push_back({v, {0.31, 0.31}, 1.36});
    p.props.push_back({pendulum, {1.51, 1.51}, height});
    p.props.push_back({prism, {1.23, 1.51}, 1.81});
    for (double s : {-1.0, 1.0}) {
        const double end = s > 0 ? rightEdge : left, near = axis + s * 2.72;
        p.props.push_back({{(end + near) * 0.5, court}, {std::abs(end - near) * 0.5, 0.068}, height});
    }
}
}
