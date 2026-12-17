#include "CampusResponse.h"
#include <iostream>
#include <fstream>
#include <iterator>
using namespace nl;
static int tests = 0, errors = 0, calls = 0;
static double slowest = 0.;

static void check(bool ok, const char* cause) {
    tests++;
    if (!ok && ++errors < 23)
        std::cerr << cause << "\n";
}

int main() {
    std::ifstream f("Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(f)), {});
    City city;
    if (!f || !city.load(data.data(), data.size()))
        return 2;
    Run sim(city);
    TeachingPlan room;
    Action cast;
    auto scene = [&](Contact target, int hz) {
        ++calls;
        CampusResponse batch;
        const double yaw = (target.at.p - sim.player.p).yaw();
        cast.people = {target};
        check(!batch.dispatch(sim, room, cast, {Role::Partner, 77, target.at}, yaw),
              "practice must remain voluntary");
        check(batch.dispatch(sim, room, cast, target, yaw), "call");
        auto& a = *batch.call;
        check(a.whom == target.role && !a.here() && a.sameFloor(room), "correct service and floor");
        const auto spot = a.site;
        const double dt = 1. / hz;
        const auto p = sim.player;

        int events = 0;
        for (int i = 1; i <= hz * 15; ++i) {
            if (i % 19 == 0)
                check(!batch.dispatch(sim, room, cast, target, yaw), "repeated contact reset response");
            const auto old = a.officer;
            auto result = batch.advance(sim, room, p, dt);
            events += result == CampusResponse::Event::Arrived || result == CampusResponse::Event::InReach;
            if (i < hz * 15)
                check(!a.here() && events == 0, "early arrival");
            check((old.p - a.officer.p).len() < dt * 4.8, "discontinuity");
            check((spot.p - a.site.p).size2() < 1.e-9, "scene followed player");
            if (room.active())
                check(room.canStand(room.building().local(a.officer.p)), "indoor path");
            else
                check(!city.blocked(a.officer.p, a.officer.h, .225, 1.7), "outdoor path");
            if (a.here()) {
                check(a.age <= 15. && a.remaining() == 0. && events == 1, "late");
                check((a.officer.p - target.at.p).len() < 2.75, "too far");
                check((a.officer.p - p.p).len() > .53, "overlap at scene");
                slowest = std::max(slowest, double(i) / hz);
                break;
            }
        }
        check(events == 1 && batch.current(), "one arrival");
        auto caught = batch.advance(sim, room, p, dt);
        for (int i = 0; i < 2 * hz && caught != CampusResponse::Event::InReach; ++i)
            caught = batch.advance(sim, room, p, dt);
        if (caught != CampusResponse::Event::InReach)
            std::cerr << "site " << room.site << " floor " << room.level << " at " << hz << " Hz, gap "
                      << a.distanceTo(p) << " m\n";
        check(caught == CampusResponse::Event::InReach, "stationary player not caught");
        sim.player = p;
    };
    for (int hz : {6, 24, 60, 144}) {
        sim.place({-1528.41, 254.47}, 0., .075);
        for (int i = 0; i < 12; i++)
            scene({Role::Friend, 0, {sim.player.p + front(i * tau / 12.) * .91, sim.player.h}}, hz);
        for (const auto& g : city.guards) {
            V out = (g.center - g.stand).unit();
            const auto h = city.ground(g.stand).h;
            sim.place(g.stand + out * .92, (out * -1.).yaw(), h);
            scene({Role::Guard, 1, {g.stand, h}}, hz);
        }
        for (int site = 0; site < planSites; ++site) {
            if (commons::valid(site))
                continue;
            room.enter(site);
            for (int j = 0; j < room.building().levels; j++) {
                room.changeLevel(j);
                for (int side : {-1, 1}) {
                    V t = room.lift() + V{4. + side * .87, .96};
                    if (!room.canStand(t) || !room.canStand(t + V{.89, 0}))
                        continue;
                    room.pos = t;
                    room.smoothHeight = room.ground(t);
                    room.sync(sim);
                    scene({Role::Student, 2, {room.building().world(t + V{.89, 0}), room.smoothHeight}}, hz);
                }
                if (room.library() || room.rooms.empty())
                    continue;
                const auto& w = room.rooms.front();
                V k = w.lectern() - V{.604, 0.};
                V pos = k + V{0., -.82 * w.side()};
                if (!room.canStand(pos))
                    continue;
                room.pos = pos;
                room.smoothHeight = room.ground(pos);
                room.sync(sim);
                scene({Role::Lecturer, 17, {room.building().world(k), room.ground(k)}}, hz);
            }
            room.leave();
        }
    }
    using Event = CampusResponse::Event;
    sim.place({-1528.41, 254.47}, 0., .075);
    cast.people = {{Role::Friend, 0, {sim.player.p + front(0.) * 0.91, sim.player.h}}};
    CampusResponse patrol;
    auto callPolice = [&]() {
        patrol.clear();
        check(patrol.dispatch(sim, room, cast, cast.people.front(), 0.), "dispatch");
        check(!patrol.dispatch(sim, room, cast, {Role::Guard, 1, sim.player}, 0.), "one active chase");
        check(patrol.current()->whom == Role::Friend, "original incident retained");
    };
    callPolice();
    check(patrol.advance(sim, room, sim.player, 0.) == Event::None && !patrol.current()->age, "paused");
    const auto start = patrol.current()->officer;
    const Pose edge{start.p + V{100., 0.}, start.h};
    check(patrol.advance(sim, room, edge, .1) == Event::None && patrol.current(), "100 metres still active");
    Pose far = edge;
    far.p.x += .0001;
    check(patrol.advance(sim, room, far, .1) == Event::Escaped && !patrol.current(), "strictly over 100");
    check(patrol.advance(sim, room, far, .1) == Event::None, "no second escape notice");
    callPolice();
    check(patrol.advance(sim, room, sim.player, 15., false) == Event::Arrived, "passenger cannot be grabbed");
    // 空旷路段没有转弯点，直接向位于判定边界的玩家移动。
    patrol.call->trail.clear();
    auto at = patrol.current()->officer;
    Pose border{at.p + V{100., 0.}, at.h};
    check(patrol.advance(sim, room, border, 1. / 60.) != Event::Escaped && patrol.current(),
          "chase edge inclusive");
    if (patrol.current())
        at = patrol.current()->officer;
    Pose over{at.p + V{100.01, 0.}, at.h};
    check(patrol.advance(sim, room, over, .01) == Event::Escaped && !patrol.current(), "past chase edge");

    callPolice();
    patrol.advance(sim, room, sim.player, 15., false);
    for (int i = 0; i < 300; ++i)
        patrol.advance(sim, room, sim.player, .1, false);
    check(patrol.current() && patrol.current()->here(), "chase does not expire after waiting");
    auto& cop = *patrol.call;
    cop.officer = sim.player;
    check(cop.canCatch(sim, room, sim.player), "near player");
    cop.building = 0;
    check(!cop.canCatch(sim, room, sim.player), "different building cannot be caught");
    cop.building = -1;
    Pose above{sim.player.p, sim.player.h + 3.};
    check(!cop.canCatch(sim, room, above), "no vertical grab");
    Pose ground = sim.player;
    const auto original = sim.player;
    bool clearStrip = false;
    for (int k = 0; k < 48 && !clearStrip; ++k) {
        clearStrip = true;
        for (int j = 1; j <= 60; ++j) {
            ground.p = original.p + front(k * tau / 48.) * (j * .16);
            ground.h = city.ground(ground.p, original.h).h;
            if (city.blocked(ground.p, ground.h, .31, 1.76)) {
                clearStrip = false;
                break;
            }
        }
    }
    check(clearStrip, "runway on map");
    cop.trail.clear();
    const double gap = cop.distanceTo(ground);
    auto step = patrol.advance(sim, room, ground, .5);
    check(step == Event::None && cop.distanceTo(ground) < gap - 2. && cop.distanceTo(ground) > gap - 3.,
          "real movement at running speed");
    for (int i = 0; i < 60 && step != Event::InReach; ++i)
        step = patrol.advance(sim, room, ground, .05);
    check(step == Event::InReach && cop.distanceTo(ground) <= Arrival::grabDistance, "pursuit catches up");
    auto& bike = sim.cars[1];
    sim.driving = 1;
    bike.pose = {cop.officer.p + V{101., 0.}, cop.officer.h};
    check(patrol.advance(sim, room, sim.focus(), .1) == Event::Escaped && !patrol.current(),
          "rider position comes from vehicle");
    sim.driving = -1;
    room.enter(1);
    room.changeLevel(0);
    auto local = room.lift() + V{3.25, .91};
    room.pos = local;
    room.smoothHeight = room.ground(local);
    room.sync(sim);
    Arrival indoor;
    indoor.building = room.site;
    indoor.floor = room.level;
    indoor.age = Arrival::duration;
    indoor.officer = {room.building().world(local + V{.95, 0.}), sim.player.h};
    check(indoor.canCatch(sim, room, sim.player), "same classroom");
    room.walls.push_back({local + V{.48, 0.}, {.08, .31}, 2.});
    check(!indoor.canCatch(sim, room, sim.player), "no grab through partition");
    room.walls.pop_back();
    ++indoor.floor;
    check(!indoor.canCatch(sim, room, sim.player), "no grab through ceiling");

    room.leave();
    // 用与驾驶镜头回归相同的 204 米直道，实际推进人物和车轮，不改写追击距离。
    const V begin{-2565.32, 317.63}, end{-2591.52, 115.47};
    const V toward = (end - begin).unit();
    for (int hz : {30, 60, 144}) {
        for (int vehicle : {-1, 1, 0}) {
            Run runner(city);
            const V startAt = begin + toward * 12.;
            runner.place(startAt, toward.yaw(), city.ground(startAt).h);
            CampusResponse chase;
            const Contact witness{Role::Student, 8, {startAt + toward * .9, runner.player.h}};
            Action contact;
            contact.people.push_back(witness);
            check(chase.dispatch(runner, room, contact, witness, toward.yaw()), "road dispatch");
            if (vehicle >= 0) {
                runner.cars[vehicle].pose = {startAt + toward.cw() * 1.46, runner.player.h, toward.yaw()};
                check(runner.interact(vehicle), "enter getaway vehicle");
            }
            Commands go;
            go.sprint = true;
            go.throttle = 1.;
            go.view = toward.yaw();
            Event event = Event::None;
            bool arrived = false;
            int frames = 0;
            const int delay = vehicle < 0 ? 0 : 12 * hz;
            for (; frames < hz * 32 && chase.current() && event != Event::InReach; ++frames) {
                runner.tick(1. / hz, frames < delay ? Commands{} : go);
                event = chase.advance(runner, room, runner.focus(), 1. / hz);
                arrived |= event == Event::Arrived;
            }
            std::cout << hz << " Hz, driver " << vehicle << " distance " << (runner.focus().p - startAt).len()
                      << " m after " << frames / double(hz) << " s, arrived " << arrived << ", outcome "
                      << int(event) << "\n";
            check(arrived && event == Event::Escaped && !chase.current(),
                  "continuous road escape after arrival");
        }
    }
    check(calls >= 170, "coverage");
    std::cout << "Response: " << calls << " calls, slowest " << slowest << " s. " << tests << " checks "
              << errors << " errors\n";
    return errors ? 1 : 0;
}
