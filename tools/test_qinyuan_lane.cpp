// Qinyuan Lane on the production movement, collision and route map.
#include "FengCourt.h"
#include "Pathfinder.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>

using namespace nl;

namespace {
int checks = 0, errors = 0, walks = 0;
constexpr double grade = .055;
using Route = std::vector<V>;

void check(bool ok, V p, const char* message) {
    ++checks;
    if (!ok && ++errors <= 14) {
        V q = feng::local(p);
        std::cerr << "FAIL " << message << " at " << p.x << ", " << p.z << " (field " << q.x << ", " << q.z
                  << ")\n";
    }
}

void walk(const City& city, Route path, int hz, bool back) {
    if (back)
        std::reverse(path.begin(), path.end());
    Run run(city);
    if (hz == 120)
        run.enableRoam();
    run.place(path.front(), 0., city.ground(path.front(), 3.1).h);
    for (auto target : path) {
        int frames = int((3. + (target - run.player.p).len() / 1.58) * hz);
        while (frames-- > 0) {
            const auto d = target - run.player.p;
            if (d.len() < .075)
                break;
            Commands in;
            in.view = d.yaw();
            in.throttle = clamp(.57 * d.len(), .11, 1.);
            run.tick(1. / hz, in);
            check(!run.inWater, run.player.p, "water");
        }
        for (int i = 0; i < hz / 4; ++i)
            run.tick(1. / hz, {});
        if ((run.player.p - target).len() > .18 || std::abs(run.player.h - city.ground(target, 3.1).h) > .032) {
            check(false, run.player.p, "continuous walk");
            std::cerr << "  target " << target.x << ", " << target.z << " at " << hz << " Hz\n";
            return;
        }
    }
    ++walks;
}

void passage(const City& city, const Route& path, double r, double tall, const char* message) {
    for (size_t j = 1; j < path.size(); ++j) {
        V delta = path[j] - path[j - 1];
        int n = 1 + int(delta.len() / .042);
        for (int k = 0; k <= n; ++k) {
            V p = path[j - 1] + delta * (double(k) / n);
            auto f = city.ground(p, grade);
            check(!f.wet && std::abs(f.h - grade) < .002 && !city.blocked(p, grade, r, tall), p, message);
        }
    }
}

V ramp(double x, double d) {
    V a = feng::world(65.96, -8.01), b = feng::world(61.12, 12.51);
    V t = (b - a).unit();
    return a + t * x + t.cw() * d;
}

void enclosure(const City& city) {
    for (double offset : {-.30, 0., .30}) {
        double h = grade;
        for (int k = 0; k <= 610; ++k) {
            double x = 1.04 + 14.4 * (k / 610.);
            V p = ramp(x, .979 + offset);
            auto f = city.ground(p, h, .43);
            check(!f.wet && !city.blocked(p, f.h, .32, 1.81), p, "incline body clearance");
            check(f.h >= h - .001 && f.h - h < .024, p, "incline continuity");
            check(f.h < 1.42, p, "no field access from ramp");
            h = f.h;
        }
        check(std::abs(h - 1.419) < .003, ramp(15.44, .979), "closed turning landing");
    }
    for (double x : {1.81, 4.37, 7.12, 10.42, 13.7, 15.61}) {
        auto floor = city.ground(ramp(x, .979), 1.42);
        check(city.blocked(ramp(x, 1.771), floor.h, .33, 1.81), ramp(x, 1.771), "outer ramp rail");
        check(city.blocked(ramp(x, .0), floor.h, .33, 1.81), ramp(x, .0), "inner retaining wall");
    }
    check(city.blocked(ramp(16.15, .979), 1.419, .33, 1.81), ramp(16.15, .979), "closed end");
    const Route fence = {feng::world(51.92, 47.96), feng::world(61.12, 12.51), feng::world(65.96, -8.01),
                         feng::world(66.25, -102.19)};
    for (size_t j = 1; j < fence.size(); ++j) {
        V d = fence[j] - fence[j - 1];
        for (int i = 0; i <= 801; ++i) {
            V p = fence[j - 1] + d * (double(i) / 801.);
            for (double h : {grade, 1.415, feng::deck})
                check(city.blocked(p, h, .33, 1.8), p, "gap in field fence");
        }
    }
    for (int hz : {30, 60, 120})
        for (bool back : {false, true}) {
            walk(city, {ramp(.81, .979), ramp(7.29, .979), ramp(15.39, .979)}, hz, back);
            walk(city, {feng::entry().p, feng::landing().p}, hz, back);
        }
}

void journeys(const City& city) {
    // Original registered approaches. Exercise both, not just the west doors
    // visible from the lane. The third building remains unnumbered.
    const Route hall22 = {{-2041.0896, 286.8791}, {-2007.3381, 284.7062}};
    const Route hall23 = {{-2037.3926, 324.8367}, {-2067.7871, 331.0694}};
    for (const auto& r : {hall22, hall23}) {
        passage(city, r, .46, 1.83, "residence approach");
        for (int hz : {30, 60, 120})
            for (bool back : {false, true})
                walk(city, r, hz, back);
    }
    auto road =
        std::find_if(city.roads.begin(), city.roads.end(), [](const Road& r) { return r.id == "971602094"; });
    check(road != city.roads.end(), {}, "missing service street");
    if (road == city.roads.end())
        return;
    check(road->points.size() >= 6 && std::abs(road->width - 7.5) < .01, {}, "street dimensions");
    if (road->points.size() < 6)
        return;
    Route path(road->points.begin(), road->points.begin() + 6);
    passage(city, path, 1.1, 2.81, "shuttle clearance");
    for (int hz : {30, 60, 120})
        for (bool back : {false, true})
            walk(city, path, hz, back);
    const Pathfinder nav(city);
    for (int mode : {0, 1, 2, 3})
        for (bool back : {false, true}) {
            V a = path[0], b = path.back();
            if (back)
                std::swap(a, b);
            const Route link = nav.path(a, b, mode != 0, grade, grade, mode == 2, mode == 3);
            check(link.size() >= 2 && (link.front() - a).len() < .01 && (link.back() - b).len() < .08, b,
                  "both directions routed");
            check(Pathfinder::length(link) < 188., b, "detour around residences");
            passage(city, link,
                    mode == 2   ? .99
                    : mode == 1 ? .94
                                : .31,
                    mode == 2 ? 2.76 : 1.74, "route through gate or curb");
        }
    for (V v : Route{{72.85, 39.16}, {73.84, 29.15}, {73.41, 6.26}, {72.33, -3.24}}) {
        auto p = feng::world(v.x, v.z);
        check(!city.blocked(p, grade, .35, 1.8) && !city.ground(p).platform, p, "street viewpoint");
    }
    for (V v : Route{{80.51, 3.01}, {80.64, 7.61}, {65.8, 15.}, {66.09, 18.68}, {77.14, 17.34}}) {
        auto p = feng::world(v.x, v.z);
        check(city.blocked(p, grade, .35, 1.8), p, "cycle or hydrant collision");
    }
}
}

int main(int argc, char** argv) {
    std::ifstream file(argc > 1 ? argv[1] : "Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(file)), {});
    City city;
    if (!city.load(bytes.data(), bytes.size()))
        return 2;
    enclosure(city);
    journeys(city);
    std::cout << "Qinyuan Lane: " << walks << " continuous walks, " << checks << " checks, " << errors
              << " failures\n";
    return errors ? 1 : 0;
}
