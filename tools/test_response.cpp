#include "CampusResponse.h"
#include <iostream>
#include <fstream>
#include <iterator>
using namespace nl;
static int tests = 0, errors = 0, calls = 0;
static double slowest = 0.;

static void check(bool ok, const char* cause) {
    tests++;
    if (!ok && ++errors < 9)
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
    auto scene = [&](Contact target, bool police, int hz) {
        ++calls;
        CampusResponse batch;
        const double yaw = (target.at.p - sim.player.p).yaw();
        cast.people = {target};
        check(!batch.attend(sim, room, cast, {Role::Partner, 77, target.at}, police, yaw),
              "practice must remain voluntary");
        check(batch.attend(sim, room, cast, target, police, yaw), "call");
        auto& a = batch.calls.front();
        check(a.police == police && !a.here() && a.sameFloor(room), "correct service and floor");
        const auto spot = a.site;
        const double dt = 1. / hz;
        const auto p = sim.player;
        if (!room.active())
            sim.player.p += V{-192., 82.};
        int events = 0;
        for (int i = 1; i <= hz * 10; ++i) {
            if (i % 19 == 0)
                check(!batch.attend(sim, room, cast, target, police, yaw), "repeated contact reset response");
            const auto old = a.officer;
            events += batch.tick(dt) ? 1 : 0;
            check((old.p - a.officer.p).len() < dt * 4.8, "discontinuity");
            check((spot.p - a.site.p).size2() < 1.e-9, "scene followed player");
            if (room.active())
                check(room.canStand(room.building().local(a.officer.p)), "indoor path");
            else
                check(!city.blocked(a.officer.p, a.officer.h, .225, 1.7), "outdoor path");
            if (a.here()) {
                check(a.age <= 10. && a.remaining() == 0. && events == 1, "late");
                check((a.officer.p - target.at.p).len() < 2.75, "too far");
                check((a.officer.p - p.p).len() > .53, "overlap at scene");
                slowest = std::max(slowest, double(i) / hz);
                break;
            }
        }
        check(events == 1 && !batch.tick(1.), "one notification");
        batch.tick(18.);
        check(!batch.last(), "expired");
        sim.player = p;
    };
    for (int hz : {6, 24, 60, 144}) {
        sim.place({-1528.41, 254.47}, 0., .075);
        for (int i = 0; i < 12; i++)
            scene({Role::Friend, 0, {sim.player.p + front(i * tau / 12.) * .91, sim.player.h}}, false, hz);
        for (const auto& g : city.guards) {
            V out = (g.center - g.stand).unit();
            const auto h = city.ground(g.stand).h;
            sim.place(g.stand + out * .92, (out * -1.).yaw(), h);
            scene({Role::Guard, 1, {g.stand, h}}, true, hz);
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
                    scene({Role::Student, 2, {room.building().world(t + V{.89, 0}), room.smoothHeight}}, false,
                          hz);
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
                scene({Role::Lecturer, 17, {room.building().world(k), room.ground(k)}}, false, hz);
            }
            room.leave();
        }
    }
    check(calls >= 170, "coverage");
    std::cout << "Response: " << calls << " calls, slowest " << slowest << " s. " << tests << " checks "
              << errors << " errors\n";
    return errors ? 1 : 0;
}
