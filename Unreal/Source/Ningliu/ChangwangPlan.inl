// The outdoor map has its own stair flights and landing. The five teaching
// floors occupy a separately lit copy of the central block. Room allocations
// are for the game. The second-floor portal uses the actual courtyard frame.
namespace nl::changwang {
inline constexpr double landing = 4.305, gate = -18.63, apron = 0.69;
inline constexpr int floors = 5, roomsPerFloor = 6, weatherRoom = 2;

inline const TeachingSite& building() {
    static const TeachingSite site = [] {
        const double yaw = std::atan2(-82.07, -14.18);
        // Local x follows the long east elevation toward the north wing.
        // Local z points out of the building, towards Oufang Garden.
        const V center = V{-2030.68, 202.8} + right(yaw) * 25.70 - front(yaw) * (gate - 10.11);
        return TeachingSite{"长望楼", center, yaw, 46.40, 20.22, 68.055,
                            3.74,     floors, 0.0, apron, false, landing};
    }();
    return site;
}

inline bool entrance(Pose at, double reach) {
    const auto& b = building();
    const auto q = b.local(at.p) - b.threshold(apron);
    // The top steps also have height 4.305. Do not open the building from
    // a flight or the inscription one full floor below the glass doors.
    return std::abs(at.h - landing) < 0.108 && std::abs(q.x) < 1.884 && q.z >= -0.539 &&
           q.z <= std::min(reach, 1.963);
}

// Topic numbers are also the door labels in tools/changwang_rooms.py.
// The first three rooms face the rear wall, the next three the courtyard.
inline constexpr int weather = 18, computer = 19, network = 20, lecture = 21, visual = 22, seminar = 23,
                     reading = 24, media = 25;

inline constexpr int topic(int level, int room) {
    constexpr int use[floors][roomsPerFloor] = {{computer, network, reading, lecture, seminar, computer},
                                                {network, weather, visual, lecture, seminar, reading},
                                                {computer, visual, computer, network, media, seminar},
                                                {media, seminar, network, visual, computer, reading},
                                                {reading, computer, visual, lecture, seminar, media}};
    return level >= 0 && level < floors && room >= 1 && room <= roomsPerFloor ? use[level][room - 1] : -1;
}

inline constexpr const char* name(int level, int room, bool brief = false) {
    constexpr const char* labels[][2] = {{"天气数据机房", "天气数据"}, {"计算机基础机房", "基础机房"},
                                         {"网络实验室", "网络实验"},   {"报告厅", "报告厅"},
                                         {"可视化机房", "可视化"},     {"研讨室", "研讨"},
                                         {"技术阅览室", "阅览"},       {"数字媒体教室", "数字媒体"}};
    const int id = topic(level, room);
    return id < 0 ? "信息中心" : labels[id - weather][brief ? 1 : 0];
}

inline constexpr RoomUse kind(int level, int room) {
    // A level-floor presentation hall fits the same two aisles as the
    // classrooms. RoomUse::Forum is reserved for the standalone amphitheatre.
    constexpr RoomUse uses[] = {RoomUse::Computer, RoomUse::Computer, RoomUse::Computer, RoomUse::Classroom,
                                RoomUse::Computer, RoomUse::Seminar,  RoomUse::Reading,  RoomUse::Classroom};
    const int id = topic(level, room);
    return id < 0 ? RoomUse::Classroom : uses[id - weather];
}

inline constexpr bool weatherLab(int level, int room) {
    return topic(level, room) == weather;
}

inline constexpr V cabinet{2.78, 3.912}, terminal{2.578, 7.884};

inline void furnishHall(TeachingPlan& p) {
    // The two pillars on the entrance floor are already in the common plan.
    // Displays sit entirely in the side pockets, keeping the central walk,
    // the two hall turns and the cross-corridor clear on all five floors.
    for (double s : {-1.0, 1.0}) {
        p.props.push_back({{cabinet.x * s, cabinet.z}, {0.346, 1.097}, 2.352});
        p.props.push_back({{terminal.x * s, terminal.z}, {0.331, 0.522}, 1.891});
    }
}
}
