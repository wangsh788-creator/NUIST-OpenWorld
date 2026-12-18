#pragma once
#include "CampusSim.h"
#include "TeachingPlan.h"

namespace nl {
// Targets are short-lived pose samples, not render slots. An NPC keeps the
// same id even if the renderer reuses its rig for a different person.
enum class Role : int {
    None,
    Student,
    Friend,
    Guard,
    Lecturer,
    Classmate,
    Rider,
    Partner
};

inline uint64_t castId(Role r, uint32_t id) {
    return (uint64_t(r) << 32) | id;
}

struct Contact {
    Role role = Role::None;
    uint32_t id = 0;
    Pose at{};

    uint64_t key() const { return castId(role, id); }

    bool seated() const { return role == Role::Classmate || role == Role::Rider; }
};

struct Reaction {
    uint64_t key = 0;
    double age = 0, turnTo = 0, side = 0;
    int hits = 0;
    bool offBalance = false;

    double duration() const { return offBalance ? 2.53 : 1.15; }

    double fall() const { return offBalance ? ease((age - 0.09) / 0.48) * ease((2.41 - age) / 0.74) : 0.0; }

    double jolt() const { return ease(age / 0.088) * ease((0.53 - age) / 0.442); }

    double brace() const { return ease(age / 0.16) * ease((duration() - age) / 0.48); }
};

// Story consequences are fictional. Keep only the latest event and aggregate
// counts. The original on-campus pose, fare, vehicles and task remain intact
// during this short location change, even when leaving the game at the desk.
struct Conduct {
    enum class Stage : int {
        Clear,
        Stopped,
        Approach,
        Record,
        Signed
    };
    int school = 0, visits = 0;
    bool police = false;
    Role whom = Role::None;
    Stage stage = Stage::Clear;
    double when = 0, elapsed = 0;
    V local{-0.82, 2.54};
    double yaw = 0.21, gait = 0, speed = 0;
    bool guided = false;

    bool pending() const { return stage != Stage::Clear; }

    bool inside() const { return pending() && stage != Stage::Stopped; }

    int count() const { return school + visits; }

    int minutes() const { return police ? 40 : 12; }

    bool nearDesk() const { return local.z < 0.38 && std::abs(local.x) < 0.88; }

    bool begin(Role role, bool campus, double at, bool free);
    void step(double dt, const Commands& cmd);
    bool interact();
    bool valid() const;
};

struct Sparring {
    enum class Phase : int {
        Idle,
        Ready,
        Moving,
        Feint,
        Reach,
        Reset,
        Won,
        Lost
    };
    Pose npc{};
    Phase phase = Phase::Idle;
    double clock = 0, step = 0, timer = 0, impact = 0, stun = 0, deflect = 0, aim = 0;
    double pace = 0, playerPain = 0, blocked = 0;
    int points = 0, against = 0, turn = 0, evades = 0;
    static constexpr int limit = 5;

    bool active() const { return phase != Phase::Idle; }

    bool over() const { return phase == Phase::Won || phase == Phase::Lost; }

    bool protects() const { return phase == Phase::Moving && turn % 3 == 2 && timer < 0.31; }

    bool busy() const { return active() && !over(); }

    void start(Pose at);
    void advance(const Run& player, double dt, bool guard, bool dodge);
    bool receive();
};

struct ActionInput {
    bool tap = false, held = false, guard = false;
    double look = 0.0;
};

struct Action {
    std::vector<Contact> people;
    std::vector<Reaction> responses;
    Sparring drill;
    enum class Result : int {
        None,
        Empty,
        Touch,
        Stumble,
        Parry,
        Duck,
        Clipped,
        Guarded
    };
    Result feedback = Result::None;
    double confirm = 0, stance = 0, guard = 0, elapsed = 0, bearing = 0, fromYaw = 0;
    double avoid = 0, recover = 0, evadeYaw = 0, stepSide = 0, tint = 0, hold = 0, window = 0, glance = 0;
    double targetHeight = 1.26;
    int strike = 0, next = 0, chain = 0, longest = 0;
    uint64_t lock = 0, landed = 0, marked = 0, streak = 0;
    bool arming = false, scored = false, buffer = false, swingCue = false, impactCue = false, guardCue = false;

    bool striking() const { return strike != 0; }

    bool posing() const {
        return striking() || guard > 0.01 || stance > 0.005 || avoid > 0 || arming || drill.active();
    }

    bool braced() const { return guard > 0.45 && !striking() && avoid <= 0; }

    static constexpr double pressTime = 0.64, reach = 1.19, acquire = 1.64;

    double hitTime() const { return strike == 3 ? 0.247 : strike == 2 ? 0.179 : 0.15; }

    double span() const { return strike == 3 ? 0.609 : strike == 2 ? 0.444 : 0.397; }

    double extension() const {
        return striking()
                   ? ease(elapsed / hitTime()) * ease((span() - 0.039 - elapsed) / (span() - hitTime() - 0.039))
                   : 0.0;
    }

    double slip() const { return ease((0.326 - avoid) / 0.089) * ease(avoid / 0.187); }

    const Contact* find(uint64_t id) const;
    const Reaction* response(uint64_t id) const;
    bool clear(const Run& run, const TeachingPlan& school, const Contact& other) const;
    const Contact* nearest(const Run& run, const TeachingPlan& school, double angle, double range) const;

    void add(Role role, uint32_t id, Pose p, Pose viewer) {
        if ((p.p - viewer.p).size2() <= 25.0 && std::abs(p.h - viewer.h) < 1.1)
            people.push_back({role, id, p});
    }

    void stop();
    void advanceReactions(double dt);
    void before(const Run& run, const TeachingPlan& plan, double dt, const ActionInput& input, Commands& cmd);
    void after(Run& run, TeachingPlan& plan, double dt);

private:
    void swing(int index, double look, const Run& run, const TeachingPlan& plan);
    void touch(const Run& run, const TeachingPlan& plan);
    void feedbackFor(Result what, double time = 0.705);
};
} // namespace nl
