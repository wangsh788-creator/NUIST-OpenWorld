// Exercise the real vehicle, fence, street, guard and navigation code, no rendering or saves.
#include "BikeFleet.h"
#include "Pathfinder.h"
#include <fstream>
#include <iostream>
#include <string_view>
#include <iterator>
using namespace nl;
int errors = 0, checks = 0;

void check(bool value, const char* label) {
    ++checks;
    if (!value && ++errors <= 18)
        std::cerr << "FAIL " << label << "\n";
}

void exercise(const City& city, const Pathfinder& nav, double dt, bool free, bool foot) {
    Run r(city);
    BikeFleet f;
    f.init(r);
    r.place({-1528., 254.}, .23, .07);
    if (free)
        r.enableRoam();
    check(std::string_view(f.choose(r, 2, true, 0)) == "towed", "play tow");
    auto& car = r.cars[1];
    const auto a = car.pose;
    r.place(a.p - front(a.ang) * 1.54, a.ang, a.h);
    check(std::string_view(f.interact(r, 1)) == "enter" && f.pushing(r), "collect");
    check(!f.beginToss(r), "cannot lift miles from the wall");
    if (!f.routeToFence(r)) {
        check(false, "find legal launch");
        return;
    }
    const auto end = f.wallGoal;
    const auto route = nav.path(a.p, end.p, false, a.h, end.h);
    std::cout << "Pickup to fence " << a.p.x << " " << a.p.z << " => " << end.p.x << " " << end.p.z << ", path "
              << route.size() << " :";
    for (auto q : route)
        std::cout << " " << q.x << "," << q.z;
    std::cout << "\n";
    check(!route.empty() && (route.back() - end.p).len() < .52, "followable edge waypoint");
    check(f.routeToFence(r) && !f.wallRoute && f.routeToFence(r) && f.wallRoute, "direction toggle");
    auto tick = [&](Commands cmd) {
        f.before(r, cmd);
        r.tick(dt, cmd);
        f.tick(r, dt);
    };
    for (int n = 0; n < int(55 / dt); n++) {
        V delta = end.p - car.pose.p;
        Commands cmd;
        cmd.throttle = delta.len() > 1.07 ? 1. : 0.;
        cmd.brake = cmd.throttle == 0;
        cmd.steer = clamp(turn(delta.yaw() - car.pose.ang) * 2.25, -1., 1.);
        tick(cmd);
        if (cmd.brake && std::abs(car.speed) < .07)
            break;
    }
    std::cout << " reached " << car.pose.p.x << " " << car.pose.p.z << " miss " << (end.p - car.pose.p).len()
              << "\n";
    check((end.p - car.pose.p).len() < 1.13, "pushing from real pickup");
    if (foot) {
        check(r.interact(), "dismount");
        f.departed(r, 1);
    }
    if (!f.beginToss(r)) {
        check(false, "actual throw");
        return;
    }
    const Pose initial = car.pose;
    tick({});
    check(!f.releaseToss(r) && !f.toss.active() && f.stage == 2, "early release");
    check(f.beginToss(r), "reset lift");
    for (int n = 0; n < int(1.1 / dt); n++)
        tick({});
    check(f.releaseToss(r) && !f.releaseToss(r), "commit only once");
    auto plan = f.toss;
    check(city.fenceBetween(plan.feet.p, plan.end.p, .06), "a real fence");
    for (int i = 0; i <= 200; i++) {
        auto p = plan.midair(.005 * i);
        if (city.nearFence(p.p, .38, .06))
            check(p.h >= 2.12, "clears rail");
        check(!city.blocked(p.p, p.h - .05, .35, 1.52), "arc clearance");
    }
    for (int n = 0; n < int(3 / dt) && f.toss.active(); n++) {
        check((car.pose.p - initial.p).len() < .002, "no premature parked state");
        tick({});
    }
    check(!f.toss.active() && f.stage == 3 && r.driving < 0 && r.cars.size() == 58, "same bike and foot");
    check(!city.inCampusAt(r.player.p, r.player.h) && city.scooterFits(car.pose.p, car.pose.ang, car.pose.h),
          "opposite sides");
    check(!f.rented(1) && !f.hasPermit(1) && !f.allowed(r, 1) == !free, "no license");
    check(r.closestCar() != 1 && std::string_view(f.interact(r, 1)) != "enter", "no reach through wall");
    auto path = nav.path(r.player.p, car.pose.p, false, r.player.h, car.pose.h);
    std::cout << "walk around " << path.size() << " points " << nav.length(path) << " m\n";
    if (path.empty()) {
        check(false, "walkable rejoin");
        return;
    }
    check(nav.length(path) > (r.player.p - car.pose.p).len() + 1.1, "through the gate");
    for (auto pt : path) {
        for (int k = 0; k < int(45. / dt); k++) {
            const auto d = pt - r.player.p;
            if (d.len() < .25 || (r.player.p - car.pose.p).len() < 1.96)
                break;
            Commands walk;
            walk.view = d.yaw();
            walk.throttle = clamp(d.len() / .76, .1, 1.);
            walk.sprint = d.len() > 2.;
            tick(walk);
        }
    }
    check(city.inCampusAt(r.player.p, r.player.h), "walked back in");
    check(std::string_view(f.interact(r, 1)) == "enter" && !f.pushing(r) && f.stage == 3, "ride again");
}

int main() {
    std::ifstream in("Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(in)), {});
    City city;
    if (!city.load(data.data(), data.size()))
        return 2;
    Pathfinder nav(city);
    for (double dt : {1. / 15., 1. / 30., 1. / 60., 1. / 144.})
        for (bool free : {false, true})
            for (bool foot : {false, true})
                exercise(city, nav, dt, free, foot);
    std::cout << checks << " checks, " << errors << " failures\n";
    return errors ? 1 : 0;
}
