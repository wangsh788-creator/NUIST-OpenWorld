#pragma once
#include "CampusAction.h"
#include <deque>
#include <optional>

namespace nl {
struct TrailPoint {
    Pose at{};
    int building = -1;
    int floor = 0;

    bool sameFloor(int site, int level) const { return building == site && (site < 0 || floor == level); }
};

// 案发位置和时间保留到问询。追击只看民警和玩家的实时位置。
struct Arrival {
    static constexpr double duration = 15.0;
    static constexpr double escapeDistance = 100.0;
    static constexpr double grabDistance = 1.42;
    static constexpr double runSpeed = 5.6;
    static constexpr size_t trailLimit = 384;

    Pose site{}, officer{};
    Role whom = Role::None;
    double when = 0.0;
    bool campus = false;
    int building = -1, floor = 0;
    double age = 0.0, approachSeconds = 0.0, length = 0.0, step = 0.0, pace = 0.0;
    std::vector<Pose> path;
    std::deque<TrailPoint> trail;

    bool here() const { return age >= duration; }
    double remaining() const { return std::max(0.0, duration - age); }
    bool visible() const { return remaining() <= approachSeconds; }
    double distanceTo(Pose target) const;
    bool sameFloor(const TeachingPlan& room) const {
        return building == room.site && (building < 0 || floor == room.level);
    }
    void startApproach(double elapsed);
    void sample(double t);
    void plot(const Run& sim, const TeachingPlan& room, const Action& contacts, double bearing);
    void remember(const TeachingPlan& room, Pose target);
    void pursue(const Run& sim, const TeachingPlan& room, Pose target, double dt);
    bool canCatch(const Run& sim, const TeachingPlan& room, Pose target) const;
};

struct CampusResponse {
    enum class Event {
        None,
        Arrived,
        InReach,
        Escaped
    };
    std::optional<Arrival> call;

    void clear() { call.reset(); }
    const Arrival* current() const { return call ? &*call : nullptr; }

    bool dispatch(const Run& sim, const TeachingPlan& room, const Action& contacts, const Contact& witness,
                  double bearing);
    Event advance(const Run& sim, const TeachingPlan& room, Pose target, double dt, bool exposed = true);
};
} // namespace nl
