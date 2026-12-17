// Both flights in the Changwang court and the return flight at Changwang
// Tower share the ordinary City and Run movement code. No warps en route.
#include "CampusSim.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>

using namespace nl;

namespace {
constexpr double grade = .055, lobby = .565, upper = 4.305;
int checks = 0, failures = 0, walks = 0;

// +u runs north to the smaller wing. +d runs east across Oufang Garden.
V point(double u, double d) {
    const double a = std::atan2(-82.07, -14.18);
    return {-2030.68 + u * std::cos(a) - d * std::sin(a), 202.80 + u * std::sin(a) + d * std::cos(a)};
}

void expect(bool ok, V p, const char* what) {
    ++checks;
    if (!ok && ++failures <= 16)
        std::cerr << "FAIL " << what << " at " << p.x << ", " << p.z << '\n';
}

double sweep(const City& city, V a, V b, double oldHeight) {
    // Sample at most 17 mm apart. Pass the last height to ground() so a
    // discontinuity cannot be hidden by querying from above the stairs.
    const int n = 1 + int((a - b).len() / .017);
    for (int i = 0; i <= n; ++i) {
        const V p = a + (b - a) * (double(i) / n);
        const auto floor = city.ground(p, oldHeight);
        expect(!city.blocked(p, floor.h, .34, 1.85), p, "body clearance");
        expect(!floor.wet, p, "dry route");
        expect(std::abs(oldHeight - floor.h) < .19, p, "step height");
        oldHeight = floor.h;
    }
    return oldHeight;
}

struct Stop {
    V p;
    double h;
};

void walk(const City& city, std::vector<Stop> stops, int hz, bool reverse) {
    if (reverse)
        std::reverse(stops.begin(), stops.end());
    Run run(city);
    run.place(stops.front().p, 0., stops.front().h);
    for (const Stop& stop : stops) {
        // Place only at the start. Use the game's walking acceleration,
        // capsule, steps and gravity on every turn of the ascent and descent.
        const int budget = hz * int(3. + (stop.p - run.player.p).len() / 1.6);
        for (int i = 0; i < budget; ++i) {
            const V delta = stop.p - run.player.p;
            if (delta.len() < .075)
                break;
            Commands cmd;
            cmd.view = delta.yaw();
            cmd.throttle = clamp(delta.len() * .57, .1, 1.);
            run.tick(1. / hz, cmd);
        }
        for (int i = 0; i < hz / 4; ++i)
            run.tick(1. / hz, {});
        if ((stop.p - run.player.p).len() > .18 || std::abs(stop.h - run.player.h) > .015) {
            if (++failures <= 16)
                std::cerr << "FAIL continuous walk at " << hz << " Hz towards " << stop.p.x << ", " << stop.p.z
                          << ", height " << stop.h << "; reached " << run.player.p.x << ", " << run.player.p.z
                          << ", height " << run.player.h << '\n';
            return;
        }
    }
    ++walks;
}

void route(const City& city, std::vector<Stop> path) {
    for (bool reverse : {false, true}) {
        if (reverse)
            std::reverse(path.begin(), path.end());
        double h = path.front().h;
        for (size_t i = 1; i < path.size(); ++i) {
            h = sweep(city, path[i - 1].p, path[i].p, h);
            expect(std::abs(h - path[i].h) < .003, path[i].p, "landing height");
        }
        for (int hz : {30, 60, 120})
            walk(city, path, hz, false);
    }
}

void building(const City& city, double side, double offset) {
    const double x = 25.70 + offset, end = 25.70 + 8.989 * side, lane = -14.545 + offset;
    route(city, {{point(x, 14.83), grade},
                 {point(x, -6.835), lobby},
                 {point(end, -6.835), lobby},
                 {point(end, lane), lobby},
                 {point(25.70, lane), upper},
                 {point(25.70, -17.94), upper}});
    const V barrier = point(25.70 + side * 5.576, -13.15);
    expect(city.blocked(barrier, 2.84, .34, 1.81), barrier, "front guard");
    // Inspect each of the 22 physical steps independently. A single ramp
    // with matching endpoints must not mask missing tread contacts.
    for (int k = 0; k < 22; ++k) {
        V p = point(25.70 + side * (3.04 + .245 * (21.5 - k)), lane);
        expect(std::abs(city.ground(p).h - (lobby + .17 * (k + 1))) < .001, p, "actual riser");
    }
}

void tower(const City& city, double offset) {
    const double u = 92.4 + offset, d = -61.;
    route(city, {{point(u, -25.), grade},
                 {point(u, d + 5.946), 2.615},
                 {point(97.664, d + 5.946), 2.615},
                 {point(97.664, d + 4.074), 2.615},
                 {point(92.4, d + 4.074), 4.055}});
    const V door = point(92.4, d + 2.967);
    expect(city.blocked(door, 4.055, .34, 1.81), door, "tower door");
    for (int k = 0; k < 16; ++k) {
        V p = point(u, d + 11. - .263 * (k + .5));
        expect(std::abs(city.ground(p).h - (grade + .16 * (k + 1))) < .001, p, "tower steps");
    }
}
}

int main(int argc, char** argv) {
    std::ifstream in(argc > 1 ? argv[1] : "Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(in)), {});
    City city;
    if (!city.load(data.data(), data.size()))
        return 2;
    for (double offset : {-.652, 0., .652}) {
        for (double side : {-1., 1.})
            building(city, side, offset);
        tower(city, offset);
    }
    for (V p : {point(25.70, -18.74), point(25.70, -13.15)})
        expect(city.blocked(p, upper, .34, 1.81), p, "upper door and guard");
    for (V p : {point(25.70, -5.20), point(92.4, -48.9), point(24.1, 18.67), point(95.7, 17.24)}) {
        const auto floor = city.ground(p);
        expect(!floor.wet && !city.blocked(p, floor.h, .34, 1.81), p, "entrance and camera");
    }
    std::cout << "Changwang: " << walks << " continuous walks, " << checks << " clearance checks, " << failures
              << " failures\n";
    return failures ? 1 : 0;
}
