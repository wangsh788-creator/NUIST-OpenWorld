#pragma once
#include "CampusSim.h"

namespace nl {
enum class LifeKind : int {
    Walker = 0,
    Runner = 1,
    Rider = 2,
    Shuttle = 3,
    Car = 4
};

// State belongs to a persistent actor, never to a pooled render slot. Route
// progress pauses during the reaction, then resumes from a reachable point.
struct LifeReaction {
    V velocity{};
    double up = 0, base = 0, age = 0, landed = 0, cooldown = 0;
    size_t nextChoice = 0;
    bool active = false, airborne = false, fall = false, returning = false, swept = false, hasGoal = false;
};

// A transient render snapshot. Match the renderer to each persistent id.
// Positions in metres. Heading, gait cycle, steering, wheel roll and pitch in radians.
struct LifeActor {
    uint32_t id = 0;
    LifeKind kind = LifeKind::Walker;
    int variant = 0; // 0..7, odd variants for women
    Pose pose;
    double speed = 0, gait = 0, steer = 0, spin = 0, pitch = 0, roll = 0;
    bool braking = false, detailed = false;
    double stumble = 0, tumble = 0, lift = 0, hitSide = 0; // pose.h already includes lift
    V motion{}; // Actual map velocity of the last accepted route step.
    LifeReaction reaction{};
};

// The City owns map data and must outlive the simulation. CampusLife follows
// the player state read-only. Run resolves contacts before the route update.
class CampusLife {
public:
    explicit CampusLife(const City& city);
    void tick(double dt, const Run& run);
    void reset();
    void pauseActor(uint32_t id, double seconds);
    // Only Run's short borrowed span may advance a contact before tick().
    // Sort a copy when preparing render batches.
    std::vector<LifeActor> actors;

private:
    struct Path {
        LifeKind kind = LifeKind::Walker;
        std::vector<V> points;
        std::vector<double> distance, heights, stops;
        Bounds bounds;
        double pace = 0, preference = 1;
        double spawnRadius = 0; // Zero uses the normal street radius. Existing walkers can continue farther.
        bool loop = false;

        double length() const { return distance.back(); }

        double bound(double s) const;
        V sample(double s, double* elevation = nullptr) const;
        V tangent(double s) const;
    };

    struct RouteState {
        size_t path = 0;
        int direction = 1;
        double s = 0, cruise = 0, side = 0, bias = 0, sideGoal = 0, speedGoal = 0;
        double nextLook = 0, rest = 0, sinceRest = 0, nextRest = 0, blocked = 0;
        double stop = 0, yieldTime = 0, yieldSide = 0, reverseTime = 0;
        double interaction = 0;
    };

    struct Spawn {
        size_t path;
        double s, weight;
    };

    const City* city_;
    std::vector<Path> network_;
    std::vector<RouteState> state_;
    std::array<std::vector<Spawn>, 5> places_;
    uint32_t seed_ = 219, serial_ = 1;
    double refresh_ = 0;
    V focus_{};
    bool primed_ = false;

    double randomUnit();
    void buildNetwork(const Run& initial);
    void route(LifeKind kind, const std::vector<V>& center, double offset, double pace, double preference = 1,
               bool circuit = false, const std::vector<double>& heights = {}, double spawnRadius = 0.0);
    void shuttleLine(const Run& initial, const std::vector<Road>& roads);
    void fitShuttle(size_t routeIndex, const Run& initial);
    void populate(const Run& run, bool initial);
    bool spawn(const Spawn& place, const Run& run);
    void eraseAt(size_t index);
    bool placeOnRoute(const RouteState& state, double s, double side, double prevH, Pose& out,
                      bool first = false) const;
    bool occupied(const Run& run, const LifeActor& actor, const Pose& candidate, double margin = 0) const;
    void plan(const Run& run, const LifeActor& actor, RouteState& state);
    void advance(const Run& run, LifeActor& actor, RouteState& state, double dt);
    void returnToPath(const Run& run, LifeActor& actor, RouteState& state, double dt);
    void updateDetail(V eye);
};
} // namespace nl
