#include "BikeFleet.h"
#include "FreeTravel.h"
#include "SportsHall.h"
#include <fstream>
#include <iostream>
#include <iterator>
using namespace nl;

static int checks = 0, errors = 0, label = 0;

static void check(bool ok, const char* name) {
    ++checks;
    if (!ok && ++errors <= 32)
        std::cerr << "FAIL " << name << " id=" << label << "\n";
}

static void bicycle(const City& c, const Run& initial, const BikeFleet& base, int i, int direction, bool shared,
                    bool rush, double dt) {
    const auto& post = c.guards[i];
    label = i * 100 + direction * (shared ? 20 : 10) + (rush ? 1 : 0);
    Run r = initial;
    auto fleet = base;
    r.enableRoam();
    const int id = shared ? 11 : 1;
    const V axis = post.out * direction;
    const V road = post.center + post.out.cw() * (i == 9 ? 2.24 : 0.);
    auto& v = r.cars[id];
    v.pose = v.home = {road - axis * 4.3, .055, axis.yaw()};
    r.place(v.pose.p - axis * 1.48, v.pose.ang);
    fleet.slots[id].battery = 0;
    check(std::string(fleet.interact(r, id)) == "enter" && r.driving == id,
          "mount either side, no charge or scan");
    check(fleet.canRush(r, i, true), "rush available in either direction");
    if (rush)
        check(fleet.forceEntry(r, i, true), "start free burst");
    for (int n = 0; n < int(4. / dt) && direction * post.depth(v.pose.p) < 3.3; ++n) {
        Commands cmd;
        cmd.throttle = 1.;
        fleet.before(r, cmd);
        r.tick(dt, cmd);
        fleet.tick(r, dt);
        if (r.guardStop != -1 || r.bikeBoundary) {
            check(false, "blocked by campus rules");
            return;
        }
    }
    check(post.depth(v.pose.p) * direction > 1.2, "crossed checkpoint");
    check(r.breaches == (rush ? 1 : 0) && r.escort < 0 && !r.forcing, "only deliberate bursts count");
    check(fleet.charge(id) == 100. && fleet.hasPermit(id) == shared,
          "no power drain, no forged permanent permit");
    check(r.interact(), "can dismount immediately");
    fleet.departed(r, id);
    check(!fleet.onQuest() && fleet.risk == 0, "no fine or involuntary side quest");
}

int main() {
    std::ifstream in("Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
    City c;
    if (!c.load(bytes.data(), bytes.size()))
        return 2;
    Run initial(c);
    BikeFleet bikes;
    bikes.init(initial);
    check(!initial.unrestricted && !initial.metro.express, "story default");
    for (int i = 0; i < int(c.guards.size()); ++i)
        for (int direction : {1, -1})
            for (bool shared : {true, false})
                for (bool rush : {true, false})
                    for (double dt : {1. / 30, 1. / 60, 1. / 144, .2})
                        bicycle(c, initial, bikes, i, direction, shared, rush, dt);
    for (int i = 0; i < int(c.gates.size()); ++i)
        for (int dir : {-1, 1})
            for (int lane : {-1, 0, 1})
                for (bool tap : {true, false})
                    for (double dt : {1. / 30, 1. / 60, 1. / 144, .2}) {
                        label = i * 100 + dir * 10 + lane;
                        const auto& g = c.gates[i];
                        Run sim = initial;
                        sim.enableRoam();
                        sim.place(g.at(g.laneCenter(lane), -1.73 * dir), (g.out * dir).yaw(), g.level);
                        auto& pass = sim.metro;
                        pass.balance = 0;
                        if (dir > 0) {
                            pass.board(2);
                            pass.site = g.station;
                        }
                        if (tap)
                            check(pass.tap(c, sim.player) == MetroPass::Accepted, "optional tap all lanes");
                        Commands cmd;
                        cmd.throttle = 1;
                        cmd.sprint = true;
                        cmd.view = sim.player.ang;
                        for (int k = 0; k < 1. / dt && g.depth(sim.player.p) * dir < 1.15; ++k)
                            sim.tick(dt, cmd);
                        check(!pass.blocked && g.depth(sim.player.p) * dir > 1.1 && pass.balance == 0,
                              "no ticket required or charged");
                        check(pass.inside() == (dir < 0) &&
                                  (dir < 0 ? pass.site == g.station : pass.lastExit == g.station),
                              "station presence without tap");
                    }
    // Physical curve, steering and body roll must all agree. Use both
    // bicycle variants on a flat, unobstructed apron in both modes.
    for (int id : {1, 4, 11})
        for (int rate : {15, 30, 60, 144})
            for (int sign : {-1, 1})
                for (bool free : {true, false})
                    for (double rain : {0., 1.}) {
                        label = 1000 * id + sign * rate;
                        Run r = initial;
                        if (free)
                            r.enableRoam();
                        auto& v = r.cars[id];
                        const V start = hall::world(0., -99.);
                        v.pose = {start, .055, -hall::angle};
                        r.driving = id;
                        Commands cmd;
                        cmd.steer = double(sign);
                        for (int t = 0; t < rate * .36; ++t)
                            r.tick(1. / rate, cmd, rain);
                        check(sign * v.steer > .45 && std::abs(v.roll) < 1.e-4, "turn handlebar at rest");
                        v.vel = front(v.pose.ang) * 6.9;
                        v.speed = 6.9;
                        cmd.throttle = 1.;
                        for (int t = 0; t < rate * .58; ++t)
                            r.tick(1. / rate, cmd, rain);
                        check(sign * turn(v.pose.ang + hall::angle) > .23 &&
                                  sign * (v.pose.p - start).dot(right(-hall::angle)) > .14,
                              "turn in requested direction");
                        check(sign * v.roll > .167 && sign * v.steer > .18 && std::abs(v.roll) < .451,
                              "bank into bend");
                        cmd = {};
                        cmd.brake = true;
                        for (int t = 0; t < rate * 1.62; ++t)
                            r.tick(1. / rate, cmd, rain);
                        check(std::abs(v.steer) < 1.e-5 && std::abs(v.roll) < 1.e-4, "brake and straighten");
                        v.vel = front(v.pose.ang) * 5.;
                        v.speed = 5.;
                        cmd = {};
                        cmd.steer = -double(sign);
                        for (int t = 0; t < rate * .47; ++t)
                            r.tick(1. / rate, cmd, rain);
                        check(sign * v.steer < -.14 && sign * v.roll < -.16, "change lane and lean");
                        if (free) {
                            FreeTravel sky;
                            sky.launch(r);
                            cmd.steer = double(sign);
                            cmd.view = v.pose.ang;
                            for (int i = 0; i < rate; ++i)
                                sky.tick(r, 1. / rate, cmd, 0.);
                            check(v.roll * sign > .08 && sky.drift.dot(right(cmd.view)) * sign > 1.,
                                  "bank in flight");
                        }
                    }
    for (int id : {-1, 0, 1, 2, 11}) {
        label = id;
        Pose end;
        for (int rate : {30, 60, 144}) {
            Run r = initial;
            r.enableRoam();
            r.place({-1377, 298}, 0);
            r.driving = id;
            FreeTravel sky;
            sky.launch(r);
            sky.ascend = 1.;
            Commands cmd;
            cmd.view = .738;
            cmd.sprint = true;
            cmd.throttle = 1;
            double h = r.focus().h;
            for (int k = 0; k < rate * 4; ++k)
                sky.tick(r, 1. / rate, cmd, .23);
            check(sky.flying && r.focus().h > h + 100., "vertical speed");
            if (rate > 30)
                check((end.p - r.focus().p).len() < .0001 && std::abs(end.h - r.focus().h) < .0001,
                      "frame independent");
            end = r.focus();
            Pose ground;
            check(FreeTravel::spot(r, end, id, ground) && !c.blocked(ground.p, ground.h, .3, 1.7),
                  "safe landing");
        }
    }
    std::cout << checks << " checks, " << errors << " failures\n";
    return errors ? 1 : 0;
}
