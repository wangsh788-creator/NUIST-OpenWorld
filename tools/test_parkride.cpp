// From repository root, compile with City.cpp and Pathfinder.cpp (C++20).
#include "ParkRide.h"
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>

using namespace nl;
using Clock = std::chrono::steady_clock;

static double ms(Clock::time_point start) {
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

static bool equal(V a, V b) {
    return (a - b).size2() < 1.e-8;
}

static bool followsFloor(const City& city, const std::vector<V>& line, double h, double targetH, bool drive,
                         bool bus) {
    for (size_t i = 1; i < line.size(); ++i) {
        const V v = line[i] - line[i - 1];
        const int n = int(std::ceil(v.len() / .22));
        const double yaw = v.yaw();
        for (int j = 0; j <= n && n > 0; ++j) {
            const V p = line[i - 1] + v * (double(j) / n);
            const auto floor = city.ground(p, h, .43);
            if (floor.wet || std::abs(floor.h - h) > .43)
                return false;
            h = floor.h;
            if (city.blocked(p, h, !drive ? .287 : bus ? .99 : .34, !drive ? 1.73 : bus ? 2.76 : 1.74))
                return false;
            if (drive && !(bus ? city.busFits(p, yaw, h) : city.scooterFits(p, yaw, h)))
                return false;
        }
    }
    return std::abs(h - targetH) < .21;
}

int main() {
    std::ifstream in("Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
    City city;
    if (!city.load(bytes.data(), bytes.size()))
        return 2;
    const Pathfinder nav(city);
    const Pose metro{{-1171.44, 464.81}, .055}, east{{-1514.58, 396.58}, .055};
    const Pose central{{-1912, 231.6}, .055}, west{{-2828.7, 793.8}, .055};
    const Pose outbound{{-804.53, -953.67}, .055}, south{{-1344.17, 453.2}, .055};
    const Pose depot{{-1402.12, 385.79}, .055}, bike{{-1341.8, 390.45}, .055};
    int errors = 0, checks = 0;
    auto check = [&](bool ok, const char* name) {
        ++checks;
        if (!ok) {
            std::cerr << "FAIL " << name << "\n";
            ++errors;
        }
    };
    ParkRide plan;
    std::vector<double> cold, warm, repeat;
    std::cout << std::fixed << std::setprecision(3);
    auto query = [&](Pose from, Pose goal, bool shuttle, bool force = true) {
        const auto begin = Clock::now();
        const bool ok = plan.plan(city, nav, from, goal, shuttle, force);
        const double t = ms(begin);
        if (ok && force)
            cold.push_back(t);
        if (!ok) {
            check(plan.post == -1 && plan.ride.empty() && plan.walk.empty() && plan.walkLength == 0,
                  "failure cleanup");
            return false;
        }
        if (plan.post < 0 || plan.post >= int(city.guards.size()) || plan.ride.empty() || plan.walk.empty()) {
            check(false, "valid post and legs");
            return false;
        }
        const auto& g = city.guards.at(plan.post);
        check(!g.internal() && city.inCampusAt(plan.stop.p, plan.stop.h), "inside external gate");
        check(shuttle ? (!g.inBay(plan.stop.p) && city.busFits(plan.stop.p, plan.stop.ang, plan.stop.h) &&
                         (plan.stop.p - g.bay).len() < 32.01)
                      : g.inBay(plan.stop.p),
              "vehicle parking geometry");
        check(equal(plan.ride.front(), from.p) && equal(plan.ride.back(), plan.stop.p), "ride endpoints");
        check(equal(plan.walk.front(), plan.stop.p), "walk starts at stop");
        check(std::abs(plan.walkGap - (plan.walk.back() - goal.p).len()) < .001, "gap");
        check(std::abs(plan.walkLength - Pathfinder::length(plan.walk)) < .001, "walking distance");
        check(followsFloor(city, plan.ride, from.h, plan.stop.h, true, shuttle), "drive floor");
        check(followsFloor(city, plan.walk, plan.stop.h, goal.h, false, false), "walk floor");
        return true;
    };
    for (bool shuttle : {false, true}) {
        for (Pose origin : {shuttle ? depot : bike, east, central, west}) {
            for (Pose destination : {metro, south, outbound}) {
                check(query(origin, destination, shuttle) && plan.walkGap < .01, "campus to street");
            }
        }
    }
    // The street and the campus underpass at the same XY are different
    // routes. Only motor passages accept a bike or bus at the lower level.
    for (const auto& c : city.cuts) {
        const Pose bottom{c.at(0), c.level(0) + .026};
        const Pose street{bottom.p, .055};
        for (bool shuttle : {false, true}) {
            check(query(bottom, metro, shuttle) == !c.stairs(), "passage vehicle access");
            check(!query(street, metro, shuttle, false), "no cached route above tunnel");
        }
        check(query(east, street, false), "public road above crossing");
        const int firstPost = plan.post;
        check(query(west, street, false, false) && firstPost != plan.post, "off-route exit selection");
        const int rerouted = plan.post;
        check(query(west, street, false, true) && rerouted == plan.post, "force agrees with reroute");
        check(!query(west, bottom, false, false), "target level invalidates cache");
    }
    for (const auto& p : city.paths) {
        if (p.empty() || !query(east, p.front(), false) || plan.walkGap > .01) {
            check(false, "elevated station");
            continue;
        }
        const auto up = ParkRide::walking(city, nav, plan.stop, p.front());
        const auto down = ParkRide::walking(city, nav, p.front(), plan.stop);
        check(!up.empty() && equal(up.back(), p.front().p) &&
                  followsFloor(city, up, plan.stop.h, p.front().h, false, false),
              "walk from exit to platform");
        check(!down.empty() && equal(down.back(), plan.stop.p) &&
                  followsFloor(city, down, p.front().h, plan.stop.h, false, false),
              "walk from platform to exit");
    }

    // This marker is inside a closed building east of the station.
    const Pose marker{{-1006.075, 434.5}, .055};
    check(city.blocked(marker.p, marker.h, .374, 1.76), "solid marker fixture");
    check(query(east, marker, false) && plan.walkGap > 3 && plan.walkGap < 20, "stop outside solid");
    check(query(east, metro, false, false) && plan.walkGap < .01, "changed destination");
    check(query(east, metro, true, false), "changed vehicle");
    check(!query(east, central, false, false), "campus destination uses normal routing");
    check(!query(east, {{1.e6, 1.e6}, .055}, false, false), "off-map destination");
    check(!query({east.p, -4.4}, metro, false, false), "missing start floor");
    check(!query({east.p, std::numeric_limits<double>::quiet_NaN()}, metro, false, false), "invalid height");
    check(!query(east, {{std::numeric_limits<double>::infinity(), 0}, .055}, true, false), "invalid marker");

    // Check the branch-and-bound result against every real scooter bay.
    double best = std::numeric_limits<double>::infinity();
    for (const auto& gate : city.guards) {
        if (gate.internal())
            continue;
        const double h = city.ground(gate.bay).h;
        auto ride = nav.path(east.p, gate.bay, true, east.h, h, false, true);
        auto walk = nav.path(gate.bay, metro.p, false, h, metro.h);
        if (ride.empty() || !equal(ride.back(), gate.bay) || walk.empty() || !equal(walk.back(), metro.p))
            continue;
        best = std::min(best, Pathfinder::length(ride) + 2.5 * Pathfinder::length(walk));
    }
    check(query(east, metro, false) &&
              std::abs(Pathfinder::length(plan.ride) + 2.5 * plan.walkLength - best) < .001,
          "minimum weighted road distance");

    // Follow the existing polyline using the mode's normal movement cadence.
    // Moving the ride vector out of the planner must not discard the walk.
    for (bool shuttle : {false, true}) {
        if (!query(west, metro, shuttle)) {
            check(false, "cache setup");
            continue;
        }
        const auto reference = plan.ride;
        const int chosen = plan.post;
        const V* const tail = plan.walk.data();
        Pose last = west;
        double h = last.h;
        for (size_t i = 1; i < reference.size() && warm.size() < (shuttle ? 80u : 40u); ++i) {
            const V delta = reference[i] - reference[i - 1];
            const int count = int(delta.len() / .3) + 1;
            for (int j = 1; j <= count && warm.size() < (shuttle ? 80u : 40u); ++j) {
                const V p = reference[i - 1] + delta * (double(j) / count);
                h = city.ground(p, h, .43).h;
                if ((p - last.p).size2() < 44.)
                    continue;
                last = {p, h};
                if (warm.size() % 10 == 0)
                    plan.ride.clear();
                const auto begin = Clock::now();
                const bool ok = plan.plan(city, nav, last, metro, shuttle);
                warm.push_back(ms(begin));
                check(ok && plan.post == chosen && plan.walk.data() == tail && !plan.ride.empty() &&
                          equal(plan.ride.front(), p),
                      "reuse walking route after movement");
                const V* const leg = plan.ride.data();
                const auto same = Clock::now();
                const bool cached = plan.plan(city, nav, last, metro, shuttle);
                repeat.push_back(ms(same));
                check(cached && plan.walk.data() == tail && plan.ride.data() == leg, "repeat cache");
            }
        }
        check(warm.size() == (shuttle ? 80u : 40u), "enough route updates");
        check(query(plan.stop, metro, shuttle, false) && Pathfinder::length(plan.ride) < .01, "at stop");
    }
    plan.reset();
    check(plan.post == -1 && plan.ride.empty() && plan.walk.empty() && plan.walkGap == 0 &&
              plan.walkLength == 0,
          "reset");
    auto stats = [](const char* label, std::vector<double>& samples) {
        if (samples.empty())
            return;
        std::sort(samples.begin(), samples.end());
        std::cout << label << " n=" << samples.size() << " median " << samples[samples.size() / 2]
                  << " ms, p95 " << samples[samples.size() * 95 / 100] << " ms, max " << samples.back()
                  << " ms\n";
    };
    stats("Selection", cold);
    stats("Movement", warm);
    stats("Cached", repeat);
    std::cout << "Total " << checks << " checks, " << errors << " errors.\n";
    return errors ? 1 : 0;
}
