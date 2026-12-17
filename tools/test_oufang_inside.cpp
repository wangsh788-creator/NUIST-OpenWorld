// Exercise the raised west porch, second-floor lobby, teaching core and
// append-only room controls against the baked map. No player files are used.
#include "TeachingPlan.h"
#include "FreeTravel.h"
#include "Pathfinder.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <queue>
#include <string_view>

namespace {
using namespace nl;
static_assert(teachingCount == 6 && librarySite == 6 && interiorCount == 7);
static_assert(commons::dining == 7 && commons::home == 8 && commons::count == 55);
static_assert(commonsEnd == 62 && oufangSite == 62 && changwangSite == 63 && planSites == 64);
static_assert(oufang::topic(1, 1) == oufang::optics && oufang::topic(1, 5) == oufang::lecture);
static_assert(oufang::topic(2, 5) == oufang::demonstration && oufang::topic(6, 5) == oufang::modelling);
constexpr int oldControls = 7 * 8 * 16;
int checks = 0, flights = 0, visited = 0, places = 0;

void expect(bool ok, const char* what, const TeachingPlan& p) {
    ++checks;
    if (!ok) {
        std::cerr << "FAIL " << what << " at site " << p.site << ", floor " << p.level + 1 << ", local "
                  << p.pos.x << ',' << p.pos.z << ", seat " << p.seat << '\n';
        std::exit(1);
    }
}

// Reconstruct from the fields recorded by CampusSave, not from a copy of
// the room layout. A seated player must still have a valid dismount aisle.
void restore(const TeachingPlan& p, const Run& sim) {
    TeachingPlan q;
    q.states = p.states;
    q.enter(p.site, p.level);
    q.between = p.between;
    q.pos = p.seat >= 0 ? p.beforeSeat : p.pos;
    expect(q.restoreAisle(q.pos), "restore standing point", p);
    if (p.seat >= 0)
        expect(q.sit(p.seat) && q.seat == p.seat, "restore seat", p);
    expect(q.level == p.level && (q.pos - p.pos).len() < .0001, "restore exact floor and position", p);
    expect((q.building().world(q.pos) - sim.player.p).len() < .001 &&
               std::abs(q.ground(q.pos) - sim.player.h) < .035,
           "restored world pose", p);
}

void legacy() {
    TeachingPlan p;
    expect(!p.active() && !commons::valid(oufangSite), "new site outside commons", p);
    expect(TeachingPlan::capacity == 16 && p.states.size() >= oldControls + 8 * 16, "append control storage",
           p);
    const std::string_view names[] = {"尚贤楼", "明德楼", "文德楼", "南阶教室", "逸夫楼", "滨江楼", "图书馆"};
    for (int id = 0; id < oufangSite; ++id) {
        const auto& b = teachingSite(id);
        expect(schoolEntrance(b.outside()) == id, "legacy entrance ID", p);
        p.enter(id);
        if (id < interiorCount) {
            expect(names[id] == b.name && !p.social() && p.level == 0, "legacy teaching and library order", p);
            for (int f = 0; f < b.levels; ++f) {
                p.enter(id, f);
                for (int j = 0; j < int(p.rooms.size()); ++j) {
                    expect(&p.state(j) == &p.states[(id * 8 + f) * 16 + j], "legacy control slot", p);
                }
            }
        } else {
            expect(p.social() && commons::valid(id) && (&p.state(0) == &p.commonRoom), "legacy commons state",
                   p);
        }
    }
    p.leave();
    p.enter(planSites);
    expect(!p.active(), "reject past the final site", p);
    p.enter(-1);
    expect(!p.active(), "reject negative site", p);
    for (int i = 0; i < oldControls; ++i)
        p.states[i] = {i % 5 - 1, i % 2 == 0};
    for (int f = 0; f < 8; ++f) {
        p.enter(oufangSite, f);
        expect(p.oufang() && !p.social() && !p.library() && !p.mingde(), "distinct teaching plan", p);
        expect(p.level == f && p.shownLevel() == f + 1 && p.canStand(p.pos), "explicit floor and valid spawn",
               p);
        expect(p.rooms.size() == 6 && p.rooms.size() <= TeachingPlan::capacity, "five classrooms and a lounge",
               p);
        for (int j = 0; j < int(p.rooms.size()); ++j) {
            const auto& room = p.rooms[j];
            expect(room.id == j + 1 && room.kind == oufang::kind(f, room.id) &&
                       (room.kind == RoomUse::Lounge) == (j == 5),
                   "room sign and use match", p);
            expect(p.controlIndex(j) == oldControls + f * 16 + j, "append control slot", p);
            auto& s = p.state(j);
            expect(&s == &p.states[oldControls + f * 16 + j] && s.slide == -1 && !s.dim,
                   "new controls start clear", p);
            s = {(f + j) % 4, (f + j) % 2 == 0};
        }
    }
    p.leave();
    p.enter(commonsEnd - 1);
    expect(p.social() && std::string_view(p.building().name) == "西苑老食堂", "last commons ID", p);
    p.leave();
    for (int i = 0; i < oldControls; ++i)
        expect(p.states[i].slide == i % 5 - 1 && p.states[i].dim == (i % 2 == 0), "preserve old settings", p);
    TeachingPlan loaded;
    loaded.states = p.states;
    const TeachingPlan& view = loaded;
    for (int f = 7; f >= 0; --f) {
        loaded.enter(oufangSite, f);
        for (int j = 0; j < int(loaded.rooms.size()); ++j) {
            const auto& s = view.state(j);
            expect(s.slide == (f + j) % 4 && s.dim == ((f + j) % 2 == 0), "independent restored controls",
                   loaded);
        }
    }
}

void walk(TeachingPlan& p, Run& sim, V target, double dt) {
    const double step = 4.64 * dt;
    const int budget = 8 + int((target - p.pos).len() / step);
    for (int tick = 0; tick < budget; ++tick) {
        const V delta = target - p.pos;
        if (delta.len() < .005)
            break;
        Commands c;
        c.sprint = true;
        c.view = p.building().yaw + delta.yaw();
        c.throttle = std::min(1., delta.len() / step);
        const V from = p.pos;
        const double h = sim.player.h;
        p.walk(sim, dt, c);
        expect(p.oufang() && p.canStand(p.pos) && sim.onFloor, "continuous walking contact", p);
        expect((from - p.pos).len() <= step + .001 && std::abs(sim.player.h - h) < step + .04, "no jumps", p);
        expect((sim.player.p - p.building().world(p.pos)).len() < .0001, "world transform", p);
    }
    if ((p.pos - target).len() > .012)
        std::cerr << "target " << target.x << ',' << target.z << '\n';
    expect((p.pos - target).len() <= .012, "walk to waypoint", p);
}

void stairs(TeachingPlan& p, Run& sim, int dir, double dt) {
    const int old = p.level;
    const V a = p.stepFoot(dir), b = p.stepFoot(-dir);
    walk(p, sim, {a.x, 0.}, dt);
    walk(p, sim, {a.x, p.landing() + .74}, dt);
    expect(p.between == std::min(old, old + dir) && !p.byLift() && !p.byDoor(), "half landing", p);
    expect(std::abs(sim.player.h - p.base() - dir * p.building().rise * .5) < .012, "half-storey height", p);
    expect(!p.requestPosture(sim, 1), "no gestures on stairs", p);
    restore(p, sim);
    walk(p, sim, {b.x, p.landing() + .74}, dt);
    walk(p, sim, {b.x, 0.}, dt);
    expect(p.level == old + dir && p.between < 0 && std::abs(sim.player.h - p.base()) < .035, "complete dogleg",
           p);
    ++flights;
}

// Flood the actual walkable core from the lift. Follow the resulting path
// with movement input to the first open desk in every teaching room.
void floorTour(TeachingPlan& p, Run& sim) {
    constexpr double cell = .125, dt = 1. / 60.;
    const int w = 2 * int(std::ceil(p.innerW() / cell)) + 1, h = 2 * int(std::ceil(p.innerD() / cell)) + 1;
    auto at = [&](int k) {
        return V{(k % w - w / 2) * cell, (k / w - h / 2) * cell};
    };
    auto index = [&](V u) {
        return (int(std::round(u.z / cell)) + h / 2) * w + int(std::round(u.x / cell)) + w / 2;
    };
    const int start = index(p.pos);
    expect(start >= 0 && start < w * h && p.canStand(at(start)) && p.byLift(), "lift exit", p);
    walk(p, sim, at(start), dt);
    std::vector<int> prev(w * h, -1);
    std::queue<int> fringe;
    fringe.push(start);
    prev[start] = start;
    while (!fringe.empty()) {
        int k = fringe.front();
        fringe.pop();
        for (int q : {k - 1, k + 1, k - w, k + w}) {
            if (q < 0 || q >= w * h || prev[q] != -1)
                continue;
            prev[q] = -2;
            if (!p.canStand(at(q)))
                continue;
            prev[q] = k;
            fringe.push(q);
        }
    }
    auto nearby = [&](V u, int room) {
        int best = -1;
        double dist = 1.36;
        const int center = index(u);
        for (int i = -11; i <= 11; ++i)
            for (int j = -11; j <= 11; ++j) {
                const int k = center + i * w + j;
                if (k < 0 || k >= w * h || prev[k] < 0 || p.roomAt(at(k)) != room)
                    continue;
                const double d = (at(k) - u).len();
                if (d < dist) {
                    best = k;
                    dist = d;
                }
            }
        return best;
    };
    expect(!p.desks.empty() && !p.chairs.empty(), "furnished teaching floor", p);
    for (const auto& desk : p.desks) {
        expect(desk.room >= 0 && desk.room < int(p.rooms.size()) && desk.width > 0., "desk metadata", p);
        expect(!p.canStand(desk.middle), "cannot stand inside desk", p);
    }
    std::vector<int> goal(p.rooms.size(), -1);
    TeachingPlan seating = p;
    for (int i = 0; i < int(p.chairs.size()); ++i) {
        const auto& c = p.chairs[i];
        expect(c.room >= 0 && c.room < int(p.rooms.size()) && c.desk >= 0 && c.desk < int(p.desks.size()) &&
                   p.desks[c.desk].room == c.room && p.roomAt(c.p) == c.room,
               "chair and desk agree", p);
        V aisle;
        expect(p.aisleFor(i, aisle) && p.canStand(aisle) && p.roomAt(aisle) == c.room, "valid dismount aisle",
               p);
        seating.pos = aisle;
        if (c.person >= 0) {
            expect(!seating.sit(i) && seating.seat < 0, "cannot displace a classmate", seating);
            continue;
        }
        expect(seating.sit(i) && seating.seat == i && seating.here() == c.room, "use open seat", seating);
        seating.stand();
        expect(seating.canStand(seating.pos) && (seating.pos - aisle).len() < .001, "clear seat exit", seating);
        int k = nearby(c.p, c.room);
        expect(k >= 0, "every open chair reachable from lift", p);
        if (goal[c.room] < 0)
            goal[c.room] = k;
        ++places;
    }
    for (int room = 0; room < int(p.rooms.size()); ++room) {
        const auto& r = p.rooms[room];
        if (r.hasScreen())
            expect(nearby(r.lectern(), room) >= 0, "walkable lectern", p);
        if (r.kind == RoomUse::Lounge)
            continue;
        int k = goal[room];
        expect(k >= 0, "at least one usable seat in each classroom", p);
        std::vector<int> path{k};
        while (k != start) {
            const int delta = prev[k] - k;
            do {
                k = prev[k];
            } while (k != start && prev[k] - k == delta);
            path.push_back(k);
        }
        for (auto i = path.rbegin(); i != path.rend(); ++i)
            walk(p, sim, at(*i), dt);
        const V beside = p.pos;
        const int chair = p.closestSeat();
        expect(p.here() == room && chair >= 0 && p.sit(chair), "sit after walking through the doorway", p);
        p.sync(sim);
        expect(!p.requestPosture(sim, 1) && p.seat == chair, "seated posture lock", p);
        restore(p, sim);
        p.stand();
        p.sync(sim);
        expect(p.canStand(p.pos) && (p.pos - beside).len() < .001, "return to original aisle", p);
        TeachingPlan swap = p;
        expect(swap.sit(chair) && swap.changeSeat(1) && swap.seat != chair && swap.here() == room &&
                   swap.changeSeat(-1) && swap.seat == chair,
               "cycle only among free seats in this room", p);
        swap.stand();
        expect(swap.canStand(swap.pos) && swap.here() == room, "stand safely after swapping seats", swap);
        for (int id : path)
            walk(p, sim, at(id), dt);
        ++visited;
    }
    expect(p.byLift(), "return to lift on foot", p);
}

void guidance(const City& city) {
    const Pathfinder nav(city);
    TeachingPlan p;
    const Pose door = teachingSite(oufangSite).outside();
    const V along = right(door.ang), out = front(door.ang) * -1.;
    const V court = door.p + out * 16.405;
    const V ramp = door.p + along * (29.5 - 8.52) + out * (3.295 - .545);
    for (auto start : {court, ramp, door.p - along * 37.17 + out * 12.655})
        for (bool arriving : {true, false}) {
            const V a = arriving ? start : door.p, b = arriving ? door.p : start;
            const double h0 = arriving ? .055 : door.h, h1 = arriving ? door.h : .055;
            const auto path = nav.path(a, b, false, h0, h1);
            expect(path.size() > 1 && nav.length(path) < 56. && (path.back() - b).len() < .01,
                   "two-way guidance to the exact landing", p);
            Run run(city);
            run.place(a, 0., h0);
            for (size_t i = 1; i < path.size(); ++i) {
                const int limit = int(300. + 60. * (path[i] - run.player.p).len());
                for (int t = 0; t < limit; ++t) {
                    const V d = path[i] - run.player.p;
                    if (d.len() < .08)
                        break;
                    Commands cmd;
                    cmd.view = d.yaw();
                    cmd.throttle = clamp(d.len() * .57, .1, 1.);
                    run.tick(1. / 60., cmd);
                }
                expect((path[i] - run.player.p).len() < .14, "follow the generated turns on foot", p);
            }
            expect(std::abs(run.player.h - h1) < .01 && (schoolEntrance(run.player) == oufangSite) == arriving,
                   "route ends on the intended level", p);
            // A vehicle can stop short of the porch. Even a direct, very short
            // scooter query must not jump the graph and route over the risers.
            for (int mode : {1, 2, 3}) {
                const auto route = nav.path(a, b, true, h0, h1, mode == 2, mode == 3);
                expect(route.empty() || (route.back() - b).len() > 1., "no vehicle shortcut up stairs", p);
                double h = h0;
                for (size_t i = 1; i < route.size(); ++i) {
                    const V d = route[i] - route[i - 1];
                    const int n = 1 + int(d.len() / .11);
                    for (int j = 0; j <= n; ++j) {
                        h = city.ground(route[i - 1] + d * (double(j) / n), h, .43).h;
                        expect(h < .18, "wheel route stays below the raised steps", p);
                    }
                }
            }
        }
}

void visit(const City& city, int hz) {
    const double dt = 1. / hz;
    Run sim(city);
    TeachingPlan p;
    const auto& b = teachingSite(oufangSite);
    const auto door = b.outside();
    expect(std::string_view(b.name) == "藕舫楼" && b.levels == 8, "eight-storey Ou Fang", p);
    expect((door.p - V{-1953.008816, 135.617570}).len() < .08 && std::abs(door.h - 1.417) < .01, "west porch",
           p);
    auto off = door;
    off.h = .055;
    expect(schoolEntrance(off) < 0, "reject wrong elevation", p);
    off = door;
    off.p += right(door.ang) * 7.;
    expect(schoolEntrance(off) < 0, "avoid entering through a wall", p);
    const V street = door.p - front(door.ang) * 16.4;
    sim.place(street, door.ang, .055);
    auto outside = [&](V to) {
        for (int i = 0; i < 14 * hz; ++i) {
            const V delta = to - sim.player.p;
            if (delta.len() < .08)
                break;
            Commands c;
            c.view = delta.yaw();
            c.throttle = clamp(delta.len() * .57, .1, 1.);
            sim.tick(dt, c);
        }
        expect((sim.player.p - to).len() < .15, "walk exterior staircase", p);
    };
    outside(door.p);
    expect(schoolEntrance(sim.player) == oufangSite && std::abs(sim.player.h - door.h) < .01,
           "recognize door on foot", p);
    p.enter(schoolEntrance(sim.player));
    p.sync(sim);
    expect(p.level == 1 && p.entranceLevel() == 1 && p.shownLevel() == 2 && p.byDoor() && p.canStand(p.pos),
           "arrive in second-floor lobby", p);
    restore(p, sim);
    const V lobby = p.pos;
    expect(lobby.z > 40. && p.sight(lobby, lobby + V{0., -2.}, p.base() + 1.6, p.base() + 1.6) > .99,
           "clear lobby camera", p);
    expect(p.sight(lobby, lobby + V{0., 5.}, p.base() + 1.6, p.base() + 1.6) < .61,
           "camera stops at west doors", p);
    for (auto v : oufang::piers)
        expect(!p.canStand(v), "solid gallery piers", p);
    for (auto v : oufang::benches)
        expect(!p.canStand(v), "solid gallery benches", p);
    for (auto v : {oufang::pendulum, oufang::prism}) {
        expect(!p.canStand(v), "solid exhibits", p);
        expect(p.sight({b.axis, v.z}, v, p.base() + 1.5, p.base() + 1.5) < .85, "camera stops at exhibit", p);
    }
    walk(p, sim, {b.axis, 0.}, dt);
    expect(!p.byDoor() && p.requestPosture(sim, 1), "standing gesture in clear corridor", p);
    for (int i = 0; i < hz; ++i)
        p.walk(sim, dt, {});
    expect(sim.posture.settled() && p.requestPosture(sim, 0), "return to standing", p);
    for (int i = 0; i < hz; ++i)
        p.walk(sim, dt, {});
    expect(!sim.posture.active() && p.canStand(p.pos), "normal walk restored", p);
    for (int j = 1; j < 7; ++j)
        stairs(p, sim, 1, dt);
    for (int j = 7; j > 0; --j)
        stairs(p, sim, -1, dt);
    stairs(p, sim, 1, dt);
    walk(p, sim, {p.divider(), -.18}, dt);
    for (int f = 0; f < b.levels; ++f) {
        expect(p.byLift(), "call elevator from landing", p);
        p.changeLevel(f);
        p.sync(sim);
        expect(p.level == f && p.byLift() && p.canStand(p.pos) && !p.byDoor(), "elevator arrival", p);
        expect(p.canStand(lobby) == (f == 1), "west lobby only exists on floor two", p);
        restore(p, sim);
        if (hz == 60)
            floorTour(p, sim);
    }
    p.changeLevel(1);
    p.sync(sim);
    walk(p, sim, {b.axis, 0.}, dt);
    walk(p, sim, lobby, dt);
    expect(p.byDoor(), "walk back to original exit", p);
    auto exit = p.building().outside();
    exit.ang = turn(exit.ang + halfTurn);
    p.leave();
    Pose back;
    expect(!p.active() && FreeTravel::spot(sim, exit, -1, back, 3.), "exit to street", p);
    sim.place(back.p, back.ang, back.h);
    expect((back.p - door.p).len() < .01 && std::abs(back.h - door.h) < .01 &&
               schoolEntrance(back) == oufangSite,
           "same porch and elevation after leaving", p);
    outside(street);
    expect(std::abs(sim.player.h - .055) < .01 && schoolEntrance(sim.player) < 0, "return to street grade", p);
}
}

int main(int argc, char** argv) {
    std::ifstream in(argc > 1 ? argv[1] : "Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(in)), {});
    nl::City city;
    if (!city.load(data.data(), data.size()))
        return 2;
    legacy();
    guidance(city);
    for (int hz : {30, 60, 120})
        visit(city, hz);
    std::cout << "Ou Fang interior: " << flights << " storey changes, " << visited << " classrooms, " << places
              << " open seats, " << checks << " checks passed\n";
}
