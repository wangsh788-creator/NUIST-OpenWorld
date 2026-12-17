// West entrance of Ou Fang Building. Link with City.obj and Movement.obj.
// The map's eight separate treads and inclined NL13 deck must meet the same
// landing. Test both the swept body clearance and ordinary player input.
#include "CampusFrames.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>

using namespace nl;

namespace {
constexpr double grade = .055, landing = 1.417;
int checks = 0, failures = 0, walks = 0;

// +u runs south towards Mingde. +d runs west towards Oufang Garden.
V point(double u, double d) {
    const double a = std::atan2(18.94, 3.29);
    return {-1953.93 + u * std::cos(a) - d * std::sin(a), 127.13 + u * std::sin(a) + d * std::cos(a)};
}

void expect(bool ok, V p, const char* what) {
    ++checks;
    if (!ok && ++failures <= 16)
        std::cerr << "FAIL " << what << " at " << p.x << ", " << p.z << '\n';
}

double sweep(const City& city, V a, V b, double oldHeight) {
    // Sample at most 17 mm apart. Pass the last height to ground() so a
    // discontinuity cannot be hidden by querying from above the ramp.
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
        // capsule, steps and gravity throughout the two turns on the ramp.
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

void approaches(const City& city, double side) {
    const V foot = point(8.52 + side * 1.46, 16.95), top = point(8.52 + side * 1.46, .545);
    double h = sweep(city, foot, top, grade);
    expect(std::abs(h - landing) < .002, top, "top tread");
    h = sweep(city, top, foot, h);
    expect(std::abs(h - grade) < .001, foot, "stair foot");

    const V start = point(29.5, 3.295 + side * .42), end = point(13.66, 3.295 + side * .42);
    const V bend = point(13.66, 1.36), doors = point(8.52, 1.36);
    h = sweep(city, start, end, grade);
    expect(std::abs(h - landing) < .002, end, "ramp landing");
    h = sweep(city, end, bend, h);
    h = sweep(city, bend, doors, h);
    h = sweep(city, doors, bend, h);
    h = sweep(city, bend, end, h);
    h = sweep(city, end, start, h);
    expect(std::abs(h - grade) < .001, start, "ramp foot");

    for (int hz : {30, 60, 120})
        for (bool reverse : {false, true}) {
            walk(city, {{foot, grade}, {top, landing}}, hz, reverse);
            walk(city, {{start, grade}, {end, landing}, {bend, landing}, {doors, landing}}, hz, reverse);
        }
}
}

int main(int argc, char** argv) {
    std::ifstream in(argc > 1 ? argv[1] : "Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(in)), {});
    City city;
    if (!city.load(data.data(), data.size()))
        return 2;
    for (double side : {-1., 0., 1.})
        approaches(city, side);
    const V door = point(8.52, -.44);
    expect(city.blocked(door, landing, .30, 1.81), door, "closed glass doors");
    // Live postcard viewpoints and the previous approach around the pond.
    for (V p : {frames::views[frames::slot(1, 4)].from, V{-1967.26, 145.22}, V{-1969.48, 146.29},
                frames::views[frames::slot(1, 5)].from}) {
        const auto floor = city.ground(p);
        expect(!floor.wet && !city.blocked(p, floor.h, .35, 1.8), p, "west camera");
    }
    std::cout << "Ou Fang: " << walks << " continuous walks, " << checks << " clearance checks, " << failures
              << " failures\n";
    return failures ? 1 : 0;
}
