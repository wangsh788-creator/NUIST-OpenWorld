// Headless regression for the same Action / Run / TeachingPlan code used in play.
// No Unreal headers, saved journeys, renderer slots or random seeds are needed.
#include "CampusResponse.h"
#include "SportsHall.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <source_location>
#include <stdexcept>

namespace {
using namespace nl;
using Stage = Conduct::Stage;
using Phase = Sparring::Phase;
using Result = Action::Result;
int checks = 0;

void require(bool ok, const char* label, std::source_location here = std::source_location::current()) {
    ++checks;
    if (!ok)
        throw std::runtime_error("line " + std::to_string(here.line()) + " " + label);
}

bool near(double a, double b) {
    return std::abs(a - b) < 1.e-7;
}

bool reached(double time, double expected, double dt) {
    return time >= expected - 1.e-8 && time <= expected + dt + 1.e-8;
}

// Freeze translation for exact range / timing checks. With motion enabled, use
// the gameplay update order including the real outdoor or indoor movement.
struct Scene {
    const double dt;
    Run run;
    TeachingPlan plan;
    Conduct record;
    Action a;

    explicit Scene(const City& city, int fps, bool sandbox = true) : dt(1. / fps), run(city) {
        if (sandbox)
            run.enableRoam();
        run.place({-1528., 254.}, 0.);
    }

    Pose ahead(double d = .82, double yaw = 0., double rise = 0.) const {
        return {run.player.p + front(yaw) * d, run.player.h + rise, turn(yaw + halfTurn)};
    }

    uint64_t add(Role role, Pose at, uint32_t id = 17) {
        a.add(role, id, at, run.player);
        return castId(role, id);
    }

    uint64_t target(double yaw = 0., double range = Action::reach) const {
        const auto* t = a.nearest(run, plan, yaw, range);
        return t ? t->key() : 0;
    }

    Commands step(ActionInput in = {}, Commands cmd = {}, bool move = false) {
        a.before(run, plan, dt, in, cmd);
        if (move) {
            if (plan.active())
                plan.walk(run, dt, cmd);
            else
                run.tick(dt, cmd);
        }
        a.after(run, plan, dt);
        return cmd;
    }

    void waitForOfficer() {
        const auto* witness = a.find(a.landed);
        CampusResponse response;
        require(!record.pending() && witness && response.dispatch(run, plan, a, *witness, run.player.ang),
                "a hit alone never creates a conduct record");
        auto status = response.advance(run, plan, run.focus(), 14.95);
        require(status == CampusResponse::Event::None && !record.pending(), "no premature capture");
        for (int i = 0; i < 60 && status != CampusResponse::Event::InReach; ++i)
            status = response.advance(run, plan, run.focus(), 0.05);
        const auto* call = response.current();
        require(status == CampusResponse::Event::InReach && call &&
                    record.begin(call->whom, call->campus, call->when, run.unrestricted),
                "catch at the scene");
    }

    void practice(double gap = 2.52) {
        a.stop();
        const V spot = hall::court(0., 1.04);
        run.place(hall::court(0., 1.04 - gap), -hall::angle, .062);
        a.drill.start({spot, run.city->ground(spot).h, (run.player.p - spot).yaw()});
    }

    void drillFrame(ActionInput in = {}, Commands cmd = {}) {
        a.people.clear();
        add(Role::Partner, a.drill.npc, 1);
        add(Role::Student, ahead(.52, (a.drill.npc.p - run.player.p).yaw()), 1);
        step(in, cmd, true);
        require(!a.marked || a.marked == castId(Role::Partner, 1), "sparring isolated from crowd");
        require(!record.count() && !a.response(castId(Role::Student, 1)), "bystander untouched");
    }
};

void selection(const City& city, int fps) {
    Scene s(city, fps);
    auto& a = s.a;
    const auto student = s.add(Role::Student, s.ahead(), 0xffffffffu);
    const auto friendId = s.add(Role::Friend, s.ahead(.71, .84), 0xffffffffu);
    s.add(Role::Rider, s.ahead(.43, halfTurn));
    s.add(Role::Guard, s.ahead(5.01));
    s.add(Role::Guard, s.ahead(.72, 0., 1.11));
    require(a.people.size() == 3 && student != friendId && a.find(friendId), "pose filter and full role/id");
    require(s.target() == student && s.target(.84) == friendId, "prefer centered target over nearer edge");
    std::reverse(a.people.begin(), a.people.end());
    require(s.target() == student && !a.find(castId(Role::Student, 0)), "stable identity after reshuffle");
    auto visible = [&](double distance, double yaw, double rise, double range = Action::reach) {
        a.people.clear();
        s.add(Role::Student, s.ahead(distance, yaw, rise));
        return s.target(0., range) != 0;
    };
    require(!visible(.127, 0, 0) && visible(.129, 0, 0), "avoid coincident poses");
    require(visible(.38, 1.1, 0) && !visible(.55, 1.1, 0) && !visible(.3, halfTurn, 0), "view cone");
    require(visible(1.189, 0, 0) && !visible(1.191, 0, 0), "contact distance");
    require(visible(1.639, 0, 0, Action::acquire) && !visible(1.641, 0, 0, Action::acquire), "lock distance");
    for (double sign : {-1., 1.})
        require(visible(.9, 0, sign * .539) && !visible(.9, 0, sign * .541), "height gap");
    a.people.clear();
    for (auto role : {Role::Classmate, Role::Lecturer, Role::Partner})
        s.add(role, s.ahead());
    require(!s.target(), "indoor and drill samples unavailable outdoors");

    // Acquire one person, then reuse the same numeric id for another role.
    a.people.clear();
    s.add(Role::Student, s.ahead(.94));
    s.step({true});
    a.people.clear();
    s.add(Role::Friend, s.ahead(.81));
    for (int i = 0; i < fps / 3; ++i)
        s.step();
    require(a.feedback == Result::Empty && a.responses.empty(), "no new victim after lost lock");
    for (int i = 0; i < fps; ++i)
        s.step();
    require(a.feedback == Result::None && !a.posing(), "miss recovery");
}

void barriers(const City& city, int fps) {
    Scene s(city, fps);
    // Two walkable endpoints, less than arm's reach apart, on opposite
    // sides of a sports hall wall or a campus perimeter rail in routes.dat.
    auto blocked = [&](V from, V to, bool rail) {
        s.a.stop();
        s.run.place(from, (to - from).yaw());
        const Pose other{to, city.ground(to).h};
        require((to - from).len() < Action::reach && std::abs(other.h - s.run.player.h) < .05 &&
                    !city.blocked(from, s.run.player.h, .29, 1.72) && !city.blocked(to, other.h, .29, 1.72),
                "map fixture has two legal standing positions");
        require(city.fenceBetween(from, to, s.run.player.h) == rail &&
                    (rail || city.blocked((to + from) * .5, 1.2, .05, .08)),
                "map fixture still separates actors");
        s.add(Role::Student, other);
        const double yaw = (to - from).yaw();
        require(!s.target(yaw, Action::acquire), "no lock through solid or rail");
        for (int i = 0; i < fps / 3; ++i)
            s.step({i == 0, false, false, yaw}, {}, true);
        require(s.a.feedback == Result::Empty && s.a.responses.empty(), "no contact through barrier");
    };
    blocked({-1339.48126, -26.73935}, {-1340.60871, -26.57065}, false);
    blocked({-1534.00792, 414.45951}, {-1533.96208, 413.38049}, true);

    s.a.stop();
    s.run.place({-1528., 254.}, 0.);
    const Pose other = s.ahead(1.10);
    const auto id = s.add(Role::Student, other);
    Vehicle car;
    car.pose = s.ahead(.55);
    car.pose.ang = tau * .25;
    s.run.cars.push_back(car);
    auto& v = s.run.cars.back();
    for (auto kind : {Type::Sedan, Type::Shuttle, Type::Scooter}) {
        v.type = kind;
        require(!s.target(), "parked vehicle blocks contact");
        v.sunk = true;
        require(s.target() == id, "sunk vehicle ignored");
        v.sunk = false;
    }
    v.pose = other;
    require(!s.target(), "scooter between player and pedestrian");
    s.a.people.clear();
    const auto rider = s.add(Role::Rider, other, 0x80000001u);
    require(s.target() == rider, "rider's own mount is excluded");
    v.pose.h += 4.;
    s.a.people.clear();
    s.add(Role::Student, other);
    require(s.target() == id, "vehicle on another level is ignored");
}

void guards(const City& city, int fps) {
    Scene s(city, fps, false);
    require(!city.guards.empty(), "actual gate posts loaded");
    for (size_t k = 0; k < city.guards.size(); ++k) {
        const V stand = city.guards[k].stand;
        const Pose guard{stand, city.ground(stand).h + .026};
        int clear = 0;
        for (int i = 0; i < 16; ++i) {
            const double yaw = tau * i / 16.;
            s.run.place(stand - front(yaw) * .95, yaw);
            if (s.run.inWater || city.blocked(s.run.player.p, s.run.player.h, .32, 1.76))
                continue;
            s.a.people.clear();
            const auto id = s.add(Role::Guard, guard, uint32_t(k));
            require(s.target(yaw) == id, "clear standing angle reaches officer despite body collider");
            ++clear;
        }
        require(clear > 0, "at least one standing position per gate");
    }
    // Verify one real post end to end, including officer id zero.
    const V post = city.guards.front().stand;
    s.run.place(post - front(0.) * .95, 0.);
    s.a.people.clear();
    s.add(Role::Guard, {post, city.ground(post).h + .026}, 0);
    for (int i = 0; i < fps * 2 && !s.a.landed; ++i)
        s.step({i == 0, true}, {}, true);
    s.waitForOfficer();
    require(s.record.whom == Role::Guard && s.record.police && s.record.visits == 1 && s.record.school == 0 &&
                s.record.valid(),
            "first incident with officer goes to station");
}

void facing(const City& city, int fps) {
    Scene s(city, fps);
    const double look = halfTurn - .05, yaw = -halfTurn + .11;
    s.run.player.ang = .02;
    const Pose p = s.ahead(1.37, yaw);
    const auto id = s.add(Role::Student, p);
    const auto cmd = s.step({true, false, false, look}, {0., 1., look, true, false, true}, true);
    require(s.a.lock == id && near(turn(cmd.view - yaw), 0.) && cmd.throttle > 0. && !cmd.steer &&
                !cmd.sprint && !cmd.jump,
            "turn and approach across yaw seam");
    for (int i = 0; i < fps / 3 && !s.a.landed; ++i)
        s.step({false, false, false, 0.}, {}, true);
    require(s.a.landed == id && (p.p - s.run.player.p).len() <= Action::reach &&
                std::abs(turn(s.run.player.ang - yaw)) < .025,
            "track original target despite changed camera");
    s.a.stop();
    s.run.place(hall::court(0., 0.), 0.);
    const V start = s.run.player.p;
    for (int i = 0; i < fps; ++i) {
        const auto c = s.step({false, false, true, 0.}, {-1., 0., 0., true}, true);
        require(!c.sprint && c.throttle < 0. && c.throttle > -.8, "guard slows movement");
    }
    require(s.a.braced() && s.run.player.p.z - start.z > 1. && std::abs(turn(s.run.player.ang)) < .03,
            "guard faces camera while walking backwards");
    for (int i = 0; i < fps; ++i)
        s.step();
    require(!s.a.braced() && !s.a.posing(), "release returns to walking");
}

void combo(const City& city, int fps) {
    Scene s(city, fps);
    auto& a = s.a;
    const auto id = s.add(Role::Student, s.ahead());
    constexpr double peak[] = {.15, .179, .247}, duration[] = {.397, .444, .609};
    for (int n = 0; n < 3; ++n) {
        int contacts = 0, swings = 0;
        bool queued = false;
        for (int i = 0; i < fps; ++i) {
            const bool queue = n < 2 && !queued && a.elapsed > .12;
            s.step({(n == 0 && i == 0) || queue, true});
            queued |= queue;
            const double elapsed = (i + 1) * s.dt;
            if (a.swingCue)
                ++swings;
            if (i == 0)
                require(a.swingCue && a.strike == n + 1, "queued action starts in sequence");
            require(a.extension() >= 0. && a.extension() <= 1. && !a.guardCue, "bounded hand pose");
            if (a.landed) {
                ++contacts;
                require(a.landed == id && a.impactCue && reached(elapsed, peak[n], s.dt) && a.extension() > .69,
                        "single contact around full extension");
                auto* r = a.response(id);
                require(r && a.responses.size() == 1 && r->hits == n + 1 && near(r->age, 0.) &&
                            near(r->side, n == 1 ? -1. : 1.) && near(turn(r->turnTo - halfTurn), 0.),
                        "response identity and side");
                require(r->offBalance == (n == 2) && a.feedback == (n == 2 ? Result::Stumble : Result::Touch),
                        "third contact changes reaction");
            } else
                require(!a.impactCue, "impact sound is a pulse");
            if (!a.striking()) {
                require(reached(elapsed, duration[n], s.dt), "action duration");
                break;
            }
        }
        require(contacts == 1 && swings == 1 && !a.striking() && a.chain == n + 1, "one result per gesture");
    }
    require(!s.record.count() && a.longest == 3 && !s.target(), "no new lock during fall");
    double age = a.responses.front().age;
    for (int i = 0; i < fps * 3 && !a.responses.empty(); ++i) {
        s.step();
        age += s.dt;
        if (age < 1.88)
            require(!s.target(), "early recovery is protected");
        if (age > 1.91)
            require(s.target() == id, "target returns on standing");
    }
    require(a.responses.empty() && reached(age, 2.53, s.dt) && !a.chain && !a.streak && !a.posing() &&
                a.feedback == Result::None,
            "fall and combo expire");
    for (auto role : {Role::Student, Role::Rider}) {
        a.stop();
        const auto key = s.add(role, s.ahead());
        int hits = 0;
        for (int i = 0; i < fps * 2; ++i) {
            s.step({i == 0 || (i == 1 && s.dt < .096), true});
            if (a.landed) {
                ++hits;
                const auto* r = a.response(key);
                require(r && near(r->duration(), 1.15) && !r->offBalance, "short contact response");
                if (role == Role::Rider)
                    require(near(a.targetHeight, 1.06), "lower aim for seated rider");
            }
        }
        require(hits == 1 && a.responses.empty() && !a.posing(),
                "early double tap and held button do not repeat");
    }
    Reaction r;
    require(!r.fall() && !r.jolt() && !r.brace(), "neutral reaction at onset");
    r.age = .088;
    require(near(r.jolt(), 1.), "initial recoil");
    r.age = .62;
    require(!r.jolt() && !r.fall() && near(r.brace(), 1.), "standing brace");
    r.offBalance = true;
    require(near(r.fall(), 1.), "full weight shift");
    r.age = 2.41;
    require(!r.fall(), "back upright before blend ends");
    r.age = r.duration();
    require(!r.brace(), "release pose");
}

void evasion(const City& city, int fps) {
    for (double side : {-1., 0., 1.}) {
        Scene s(city, fps);
        s.run.place(hall::court(0., 0.), .32);
        const V start = s.run.player.p;
        const double yaw = .32 + (side == 0. ? halfTurn : side * tau * .25);
        const Commands jump{0., side, .32, true, false, true};
        const ActionInput block{false, false, true, .32};
        const auto cmd = s.step(block, jump, true);
        require(!cmd.jump && !cmd.sprint && !cmd.steer && cmd.throttle == 1. &&
                    near(turn(cmd.view - yaw), 0.) && s.a.stepSide == side,
                "directional dodge consumes jump");
        double peak = s.a.slip(), t = s.dt;
        for (int i = 0; i < fps && s.a.avoid > 0.; ++i) {
            s.step({true, false, true, .32}, jump, true);
            require(!s.a.striking() && s.run.onFloor && !s.a.braced(), "no attack or jump during dodge");
            peak = std::max(peak, s.a.slip());
            t += s.dt;
        }
        require(reached(t, .326, s.dt) && peak > .93 && near(s.a.slip(), 0.) &&
                    (s.run.player.p - start).dot(front(yaw)) > .65,
                "dodge movement and duration");
        for (int i = 0; i < fps && s.a.recover > 0.; ++i) {
            s.step(block, jump);
            require(!s.a.avoid, "dodge cooldown");
            t += s.dt;
        }
        require(reached(t, .637, s.dt), "cooldown duration");
        s.step(block, jump);
        require(s.a.avoid > 0., "dodge available again");
    }
}

void interruptions(const City& city, int fps) {
    for (int kind = 0; kind < 5; ++kind) {
        Scene s(city, fps);
        s.add(Role::Student, s.ahead());
        s.step({true});
        for (int i = 0; i < fps && s.a.elapsed < .1; ++i)
            s.step();
        s.step({true});
        require(s.a.buffer, "follow-up queued before interruption");
        switch (kind) {
            case 0:
                s.run.onFloor = false;
                break;
            case 1:
                s.run.inWater = true;
                break;
            case 2:
                s.run.driving = 0;
                break;
            case 3:
                s.plan.enter(0);
                s.plan.seat = 0;
                break;
            case 4:
                s.plan.enter(0);
                s.plan.between = 0;
                break;
        }
        s.step({true, true, true});
        require(!s.a.striking() && !s.a.buffer && !s.a.arming && !s.a.lock, "interrupt drops queued input");
        s.run.place({-1528., 254.}, 0.);
        s.plan.leave();
        s.step();
        require(!s.a.swingCue && !s.a.striking(), "no surprise swing on return");
    }
}

void accidental(const City& city, int fps) {
    Scene s(city, fps, false);
    auto& a = s.a;
    const auto id = s.add(Role::Student, s.ahead());
    s.step({true, false});
    for (int i = 0; i < fps; ++i)
        s.step({false, true, true});
    require(!a.posing() && !a.arming && !s.record.pending(), "no hold inherited from menu or ordinary tap");
    for (int i = 0; (i + 1) * s.dt < .64; ++i)
        s.step({i == 0, true});
    require(a.arming && a.lock == id && !a.striking() && !a.guard, "release still possible before threshold");
    s.step();
    require(!a.arming && !a.confirm, "release cancels immediately");
    for (int i = 0; i < fps; ++i)
        s.step({false, true});
    require(!a.striking() && !s.record.pending(), "fresh press required after release");
    for (int reason = 0; reason < 3; ++reason) {
        a.people.clear();
        s.add(Role::Student, s.ahead());
        s.step({true, true});
        require(a.arming, "new hold");
        if (reason == 0)
            a.people.clear();
        if (reason == 1)
            a.people.front().id++;
        s.step({false, true, false, reason == 2 ? halfTurn : 0.});
        require(!a.arming && !a.confirm, "lost, changed or turned away from target");
        a.people.clear();
        s.add(Role::Student, s.ahead());
        for (int i = 0; i < fps; ++i)
            s.step({false, true});
        require(!a.striking() && a.responses.empty() && !s.record.count(), "returning target cannot re-arm");
    }
    for (int i = 0; i < fps && !a.striking(); ++i)
        s.step({i == 0, true});
    require(a.striking(), "confirmed windup");
    a.people.front().at = s.ahead(1.39);
    for (int i = 0; i < fps; ++i)
        s.step({false, true});
    require(!s.record.count() && !a.striking() && a.responses.empty(), "confirmed miss has no consequence");
}

// Only the exit edge should let the caller advance journey time. Simulate a
// reload at the desk by copying just the fields persisted by CampusSave.
void meeting(Conduct& event, int fps) {
    const auto dt = 1. / fps;
    const int count = event.count();
    require(event.valid() && event.stage == Stage::Stopped && !event.inside() && !event.interact() &&
                !event.begin(Role::Guard, false, 99., false),
            "no duplicate entry");
    int n = 0;
    for (; n < fps * 2 && !event.inside(); ++n)
        event.step(dt, {1.});
    require(reached(n * dt, 1.28, dt) && event.stage == Stage::Approach && !event.nearDesk(),
            "transition timing");
    require(!event.interact() && event.guided, "automatic approach");
    event.step(dt, {-1., 1.});
    require(!event.guided, "manual input cancels guidance");
    for (int i = 0; i < fps * 3; ++i)
        event.step(dt, {-1., 1.});
    require(event.valid() && !event.nearDesk() && event.speed < .05, "room boundary and deceleration");
    event.interact();
    for (int i = 0; i < fps * 4 && event.stage == Stage::Approach; ++i)
        event.step(dt, {});
    require(event.stage == Stage::Record && event.nearDesk() && event.valid(), "guided arrival at desk");
    Conduct copy;
    copy.school = event.school;
    copy.visits = event.visits;
    copy.police = event.police;
    copy.stage = event.stage;
    copy.whom = event.whom;
    copy.when = event.when;
    copy.local = event.local;
    copy.yaw = event.yaw;
    event = copy;
    require(event.valid() && !event.interact() && event.stage == Stage::Record, "reload keeps unsigned record");
    for (int i = 0; i < fps && event.stage == Stage::Record; ++i) {
        event.step(dt, {1.});
        require(!event.interact(), "signature cannot also exit");
        if ((i + 1) * dt < .3 - 1.e-8)
            require(event.stage == Stage::Record, "minimum reading time");
    }
    require(event.stage == Stage::Signed && event.valid() && !event.interact(), "signature stage");
    int exits = 0;
    for (int i = 0; i < fps; ++i) {
        event.step(dt, {});
        if (event.interact()) {
            require(reached((i + 1) * dt, .32, dt), "confirmation delay");
            ++exits;
        }
    }
    require(exits == 1 && !event.pending() && event.count() == count && event.valid(), "exactly one return");
}

void journey(const City& city, int fps) {
    Scene s(city, fps, false);
    auto& event = s.record;
    require(event.valid() && !event.begin(Role::None, true, 0., false) &&
                !event.begin(Role::Partner, true, 0., false) && !event.begin(Role::Guard, true, 0., true),
            "no story in practice or free roam");
    for (int pass = 0; pass < 3; ++pass) {
        if (pass == 2) {
            event = {};
            s.run.place({-1170.5, 464.5}, 0.);
        }
        s.a.stop();
        const Pose p = s.ahead();
        require(city.inCampusAt(p.p, p.h) == (pass != 2), "inside vs outside parcel");
        const auto key = s.add(Role::Student, p);
        int presses = 0;
        for (int i = 0; i < fps * 2 && !s.a.landed; ++i) {
            s.step({i == 0, true}, {}, true);
            if (s.a.swingCue) {
                ++presses;
                require(reached((i + 1) * s.dt, .64, s.dt), "minimum deliberate hold");
            }
        }
        s.waitForOfficer();
        const bool station = pass != 0;
        require(presses == 1 && s.a.landed == key && event.whom == Role::Student && event.police == station &&
                    event.minutes() == (station ? 40 : 12) && event.school == (pass == 2 ? 0 : 1) &&
                    event.visits == (station ? 1 : 0),
                "warning, repeat and off-campus costs");
        const double when = s.run.skytime;
        const auto pos = s.run.player.p;
        const int balance = s.run.metro.balance;
        meeting(event, fps);
        require(near(event.when, when) && near(s.run.skytime, when) && (pos - s.run.player.p).len() < 1.e-8 &&
                    s.run.metro.balance == balance,
                "desk state is independent of world time, fare and position");
    }
    auto bad = event;
    bad.school = 2;
    require(!bad.valid(), "invalid warning count");
    bad = event;
    bad.visits = 10000;
    require(!bad.valid(), "invalid visit count");
    bad = event;
    bad.when = 1440.;
    require(!bad.valid(), "invalid clock");
    bad = event;
    bad.yaw = std::numeric_limits<double>::quiet_NaN();
    require(!bad.valid(), "invalid yaw");
    bad = event;
    bad.police = false;
    require(!bad.valid(), "station flag inconsistent with visits");
    bad = event;
    bad.whom = Role::Partner;
    require(!bad.valid(), "practice cannot be saved as incident");
    bad = event;
    bad.stage = Stage::Signed;
    bad.local = {1., 2.};
    require(!bad.valid(), "signing away from desk");
}

void classroom(const City& city, int fps) {
    Scene s(city, fps, false);
    auto& p = s.plan;
    p.enter(0);
    require(!p.rooms.empty(), "teaching room fixture");
    const auto& room = p.rooms.front();
    auto stand = [&](V position) {
        require(p.canStand(position), "classroom position is clear");
        p.pos = position;
        p.smoothHeight = p.ground(p.pos);
        p.sync(s.run);
    };
    const V at = room.lectern() - V{.604, 0.};
    stand(at + V{0., -room.side() * .82});
    const Pose teacher{p.building().world(at), p.base()};
    const double yaw = (teacher.p - s.run.player.p).yaw();
    const auto teacherId = s.add(Role::Lecturer, teacher);
    s.add(Role::Student, s.ahead(.52, yaw));
    require(s.target(yaw) == teacherId, "indoor cast only");
    const auto middle = (at + p.pos) * .5;
    p.walls.push_back({middle, {.11, .11}, 2.});
    require(!s.target(yaw), "same-room partition occludes");
    p.walls.pop_back();
    p.props.push_back({middle, {.11, .11}, 1.78});
    require(!s.target(yaw), "tall furniture occludes");
    p.props.pop_back();
    for (int i = 0; i < fps * 2 && !s.a.landed; ++i)
        s.step({i == 0, true, false, yaw}, {}, true);
    s.waitForOfficer();
    require(s.a.landed == teacherId && s.record.school == 1 && s.record.whom == Role::Lecturer &&
                near(turn(p.facing - s.run.player.ang), 0.),
            "classroom facing and incident");
    s.a.stop();
    s.record = {};
    stand({room.door, room.side() * (TeachingPlan::hall - .45)});
    const auto inside = V{room.door, room.side() * (TeachingPlan::hall + .45)};
    require(p.here() != p.roomAt(inside) && p.sight(p.pos, inside, p.base() + 1.22, p.base() + 1.23) > .99,
            "unobstructed doorway fixture");
    s.add(Role::Lecturer, {p.building().world(inside), p.base()});
    require(!s.target((p.building().world(inside) - s.run.player.p).yaw()), "doorway still separates rooms");
    s.a.stop();
    s.run.enableRoam();
    bool found = false;
    for (int i = 0; i < int(p.chairs.size()); ++i) {
        const auto& chair = p.chairs[i];
        V aisle;
        if (chair.person < 0 || !p.aisleFor(i, aisle) || (chair.p - aisle).len() > 1.05)
            continue;
        stand(aisle);
        const Pose seat{p.building().world(chair.p), p.base() + p.desks[chair.desk].top,
                        p.seatedBearing(chair)};
        if (!s.a.clear(s.run, p, {Role::Classmate, uint32_t(i), seat}))
            continue;
        found = true;
        const auto id = s.add(Role::Classmate, seat, uint32_t(i));
        const double face = (seat.p - s.run.player.p).yaw();
        for (int j = 0; j < fps * 2 && s.a.chain < 3; ++j)
            s.step({!s.a.striking(), false, false, face});
        const auto* r = s.a.response(id);
        require(r && r->hits == 3 && !r->offBalance && !s.record.count(), "seated classmate stays seated");
        break;
    }
    require(found, "at least one real occupied seat has a clear aisle");
}

void bouts(const City& city, int fps) {
    for (bool compete : {false, true}) {
        Scene s(city, fps);
        s.practice();
        auto& d = s.a.drill;
        int n = 0, impacts = 0;
        for (; n < fps * 2 && d.phase == Phase::Ready; ++n) {
            s.drillFrame({true, true});
            require(!s.a.striking() && !d.points && !d.against, "ready phase cannot score");
        }
        require(d.phase == Phase::Moving && reached(n * s.dt, 1.28, s.dt), "ready time");
        for (int i = 0; i < fps * 22 && !d.over(); ++i) {
            const bool close = (s.run.player.p - d.npc.p).len() < 1.33;
            const bool tap = compete && close && !s.a.striking() && !d.protects();
            const int before = d.points + d.against;
            s.drillFrame({tap, tap, false, halfTurn});
            const int change = d.points + d.against - before;
            if (s.a.impactCue)
                ++impacts;
            require(d.active() && change == int(s.a.impactCue), "one score for each impact");
            if (s.a.landed)
                require(s.a.landed == castId(Role::Partner, 1), "only partner can score");
        }
        require(d.phase == (compete ? Phase::Won : Phase::Lost) && impacts == 5 &&
                    d.points == (compete ? 5 : 0) && d.against == (compete ? 0 : 5),
                "first to five");
        if (compete) {
            auto* r = s.a.response(castId(Role::Partner, 1));
            require(r && r->offBalance && s.a.feedback == Result::Stumble, "winning response");
        } else
            require(s.a.feedback == Result::Clipped && !s.a.striking(), "loss interrupts attack");
        const double clock = d.clock;
        for (int i = 0; i < fps * 3; ++i) {
            s.drillFrame({true, true});
            require(!s.a.swingCue && !s.a.impactCue && !s.a.landed && d.over(), "final score remains locked");
        }
        require(!d.receive() && near(d.clock, clock) && d.points + d.against == 5 && s.a.responses.empty(),
                "terminal result and expiring animation");
        s.practice();
        require(d.phase == Phase::Ready && !d.clock && !d.points && !d.against && !d.evades && !s.a.longest &&
                    !s.a.buffer,
                "restart cleans up previous bout");
    }
}

void defenses(const City& city, int fps) {
    for (bool dodge : {false, true}) {
        Scene s(city, fps);
        s.practice();
        auto& d = s.a.drill;
        int blocks = 0;
        bool moved = false;
        for (int i = 0; i < fps * 5 && d.turn == 0; ++i) {
            Commands cmd;
            cmd.view = -hall::angle;
            cmd.jump = dodge && !moved && d.phase == Phase::Reach;
            cmd.steer = cmd.jump ? 1. : 0.;
            moved |= cmd.jump;
            s.drillFrame({false, false, !dodge || cmd.jump, cmd.view}, cmd);
            if (s.a.guardCue) {
                ++blocks;
                require(s.a.feedback == Result::Guarded && d.blocked > 0., "guard event");
            }
            if (d.evades && d.phase == Phase::Reach)
                require(s.a.feedback == Result::Duck, "dodge event");
        }
        require(d.turn == 1 && !d.points && !d.against && !d.playerPain && blocks == int(!dodge) &&
                    d.evades == int(dodge),
                "one guard or evade per attempt");
    }
    Scene s(city, fps);
    s.practice(.9);
    auto& d = s.a.drill;
    d.phase = Phase::Moving;
    d.turn = 2;
    require(d.protects(), "partner guard window");
    for (int i = 0; i < fps / 3 && !s.a.guardCue; ++i)
        s.drillFrame({i == 0});
    require(s.a.guardCue && d.deflect > 0. && !d.points && !s.a.landed && s.a.responses.empty() &&
                s.a.feedback == Result::Parry,
            "partner block awards no point or reaction");

    // Both would connect in the same frame at match point. The earlier
    // resolved contact must cancel the other, including its queued follow-up.
    s.practice(.89);
    d.phase = Phase::Reach;
    d.points = d.against = 4;
    d.aim = d.npc.ang;
    d.timer = .117 - s.dt * .5;
    s.a.strike = 1;
    s.a.elapsed = s.a.hitTime() - s.dt * .5;
    s.a.bearing = -hall::angle;
    s.a.buffer = true;
    s.drillFrame();
    require(d.phase == Phase::Lost && d.points == 4 && d.against == 5 && !s.a.striking() && !s.a.buffer &&
                !s.a.landed && s.a.feedback == Result::Clipped,
            "one terminal result on tied frame");
}

void separation(const City& city, int fps) {
    Scene s(city, fps);
    s.practice(1.316);
    auto& d = s.a.drill;
    Vehicle scooter;
    scooter.type = Type::Scooter;
    scooter.pose = {(s.run.player.p + d.npc.p) * .5, s.run.player.h, -hall::angle + tau * .25};
    V first = s.run.player.p, second = d.npc.p;
    require(!scooter.overlaps(first, s.run.player.h, .29) && !scooter.overlaps(second, d.npc.h, .29),
            "both players stand clear of parked scooter");
    s.run.cars.push_back(scooter);
    require(!s.a.clear(s.run, s.plan, {Role::Partner, 1, d.npc}), "player cannot reach through scooter");
    for (int i = 0; i < 4 * fps; ++i)
        s.drillFrame();
    require(d.active() && !d.against && !d.points, "partner cannot reach through scooter");
    s.run.cars.pop_back();
    for (int i = 0; i < fps * 4 && !d.against; ++i)
        s.drillFrame();
    require(d.against == 1, "removing obstacle restores contact");
    for (int i = 0; i < 4; ++i) {
        s.practice();
        if (i == 0)
            s.run.player.p = hall::court(9.5, 0.);
        if (i == 1)
            s.run.player.h = 1.5;
        if (i == 2)
            s.run.driving = 0;
        if (i == 3)
            s.run.unrestricted = false;
        s.step();
        require(!d.active() && !s.record.pending(), "end on separation, exit, driving or change of mode");
    }
}

// These steps land exactly on the contact threshold. Reconstructing the
// previous time by subtraction on the next frame can round it below .117.
void variableFrames(const City& city) {
    Scene s(city, 60);
    for (int response = 0; response < 3; ++response) {
        s.practice(.91);
        auto& d = s.a.drill;
        d.phase = Phase::Reach;
        d.aim = d.npc.ang;
        d.advance(s.run, .017, false, false);
        require(!d.against && !d.evades && !d.blocked, "no early result");
        d.advance(s.run, .100, response == 1, response == 2);
        require(d.against == int(response == 0) && (d.blocked > 0.) == (response == 1) &&
                    d.evades == int(response == 2),
                "single result at contact threshold");
        d.advance(s.run, .0625, false, false);
        require(d.against == int(response == 0) && d.evades == int(response == 2),
                "no duplicate score after change of frame duration");
    }
}
} // namespace

int main() {
    std::ifstream in("Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
    nl::City city;
    if (!in || !city.load(bytes.data(), bytes.size())) {
        std::cerr << "Cannot load Unreal/Content/Campus/assets/routes.dat\n";
        return 2;
    }

    const struct {
        const char* name;
        void (*test)(const nl::City&, int);
    } cases[] = {{"selection", selection},
                 {"barriers", barriers},
                 {"guards", guards},
                 {"facing", facing},
                 {"combo", combo},
                 {"evasion", evasion},
                 {"interruptions", interruptions},
                 {"accidental", accidental},
                 {"journey", journey},
                 {"classroom", classroom},
                 {"bouts", bouts},
                 {"defenses", defenses},
                 {"separation", separation}};

    int failures = 0, runs = 0;
    try {
        variableFrames(city);
    } catch (const std::exception& e) {
        ++failures;
        std::cerr << "FAIL variableFrames, " << e.what() << '\n';
    }
    // Sweep every integer frame rate, including the gameplay cap of .1 s.
    for (int fps = 10; fps <= 240; ++fps) {
        const int start = checks;
        for (const auto& test : cases) {
            ++runs;
            try {
                test.test(city, fps);
            } catch (const std::exception& e) {
                ++failures;
                std::cerr << "FAIL " << test.name << " @ " << fps << " fps, " << e.what() << '\n';
            }
        }
        if (fps == 10 || fps == 15 || fps == 30 || fps == 60 || fps == 144 || fps == 240)
            std::cout << fps << " fps: " << checks - start << " checks\n";
    }
    std::cout << runs << " scenarios at 10-240 fps plus variable frames, " << checks << " checks, " << failures
              << " failures\n";
    return failures ? 1 : 0;
}
