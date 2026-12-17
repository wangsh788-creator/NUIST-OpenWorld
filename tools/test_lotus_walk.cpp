// Walk both Oufang Garden spans using NL13 data, collision and player input.
#include "Pathfinder.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>

using namespace nl;

namespace {
constexpr double deck = .202;
int checks = 0, errors = 0, walks = 0;
using Path = std::vector<V>;

// The independent reference is in metres along the west facade (+u south,
// +d west). The bridge and the stair-stepped pier have different widths.
V world(double u, double d) {
    const double a = std::atan2(18.94, 3.29);
    return {-1953.93 + u * std::cos(a) - d * std::sin(a), 127.13 + u * std::sin(a) + d * std::cos(a)};
}

const Path crossing = {{-6.65, 69.04}, {-6.65, 25.65}};
const Path pier = {{28., 55.6},   {22.6, 55.6}, {22.6, 61.52}, {15.4, 61.52}, {15.4, 58.12}, {10.68, 58.12},
                   {10.68, 54.8}, {7.34, 54.8}, {7.34, 51.56}, {4.7, 51.56},  {4.7, 45.8}};

void expect(bool ok, V p, const char* message) {
    ++checks;
    if (!ok && ++errors <= 16)
        std::cerr << "FAIL " << message << " at " << p.x << ", " << p.z << '\n';
}

void walk(const City& city, Path path, int hz, bool reverse) {
    if (reverse)
        std::reverse(path.begin(), path.end());
    Run run(city);
    if (hz == 120)
        run.enableRoam();
    run.place(path.front(), 0., city.ground(path.front()).h);
    for (V target : path) {
        int frames = hz * int(3. + (target - run.player.p).len() / 1.6);
        while (frames-- > 0) {
            const V d = target - run.player.p;
            if (d.len() < .075)
                break;
            Commands cmd;
            cmd.view = d.yaw();
            cmd.throttle = clamp(d.len() * .57, .1, 1.);
            run.tick(1. / hz, cmd);
            expect(!run.inWater && !run.enteredWater, run.player.p, "wet while crossing");
        }
        for (int j = 0; j < hz / 4; ++j)
            run.tick(1. / hz, {});
        if ((target - run.player.p).len() > .18 || std::abs(city.ground(target).h - run.player.h) > .016) {
            expect(false, run.player.p, "did not reach next landing");
            std::cerr << "  target " << target.x << ", " << target.z << " at " << hz << " Hz\n";
            return;
        }
    }
    ++walks;
}

void span(const City& city, const Path& local, double half, const char* id) {
    auto it = std::find_if(city.roads.begin(), city.roads.end(), [&](const auto& r) { return r.id == id; });
    expect(it != city.roads.end(), {}, "missing crossing in road graph");
    if (it == city.roads.end())
        return;
    expect(it->kind == "footway" && it->width <= half * 2., {}, "not a footway");
    for (size_t j = 1; j < local.size(); ++j) {
        const V a = local[j - 1], delta = local[j] - a;
        const int n = 1 + int(delta.len() / .032);
        for (int i = 1; i < n; ++i) {
            const V q = a + delta * (double(i) / n);
            for (double side : {-.43, 0., .43}) {
                const V s = q + delta.unit().cw() * side, p = world(s.x, s.z);
                auto f = city.ground(p);
                expect(!f.wet && f.platform && std::abs(f.h - deck) < .001, p, "deck coverage");
                expect(!city.blocked(p, f.h, .34, 1.84), p, "deck clearance");
            }
        }
    }
    for (int hz : {30, 60, 120})
        for (bool reverse : {false, true})
            walk(city, it->points, hz, reverse);
}

void wetGrid(const City& city) {
    // Off the boardwalk a footway's shoulder must not make dry paths across
    // the water, including the inside corners and the unbridged south side.
    auto over = [](V p, const Path& line, double w) {
        for (size_t i = 1; i < line.size(); ++i) {
            V a = line[i - 1], b = line[i];
            if (std::abs(p.x - (a.x + b.x) * .5) < w + std::abs(b.x - a.x) * .5 &&
                std::abs(p.z - (a.z + b.z) * .5) < w + std::abs(b.z - a.z) * .5)
                return true;
        }
        return false;
    };
    for (int u = -1037; u <= 2531; u += 17)
        for (int d = 2927; d <= 6613; d += 17) {
            // Offset by 3 mm so the grid never tests a float-rounded boundary.
            const V q{.01 * u + .003, .01 * d + .003}, p = world(q.x, q.z);
            const bool covered = over(q, crossing, 1.21) || over(q, pier, 1.06) ||
                                 (std::abs(q.x - 4.7) < 2.91 && std::abs(q.z - 45.8) < 2.91);
            const Floor f = city.ground(p);
            expect(f.wet != covered && f.platform == covered, p, "bridge outline vs. open water");
        }
}

void boundaries(const City& city) {
    for (V q : Path{{-7.86, 48.2},
                    {-5.44, 43.2},
                    {25., 54.54},
                    {25., 56.66},
                    {17.3, 62.58},
                    {14.34, 60.2},
                    {11.93, 57.06},
                    {6.28, 53.24},
                    {1.79, 45.8},
                    {4.7, 42.89},
                    {2.98, 44.08},
                    {6.42, 47.52},
                    {4.7, 44.28},
                    {-23.75, 41.},
                    {29.31, 37.7},
                    {10.4, 26.59},
                    {-10., 68.21},
                    {26.67, 57.73}}) {
        const V p = world(q.x, q.z);
        for (double r : {.29, .34, .94})
            expect(city.blocked(p, deck, r, 1.76), p, "rail, wall or pavilion obstruction missing");
    }
    for (V q : Path{{8.45, 69.75},
                    {-30.52, 39.6},
                    {8.25, 19.29},
                    {4.7, 45.8},
                    {-13., 47.02},
                    {-12.19, 47.02},
                    {-6.65, 24.39},
                    {7.36, 54.8}}) {
        V p = world(q.x, q.z);
        auto f = city.ground(p);
        expect(!f.wet && !city.blocked(p, f.h, .34, 1.8), p, "bank viewpoint or swim access");
    }
    V p = world(-9.94, 47.02);
    expect(city.ground(p).wet && !city.blocked(p, -1.31, .31, 1.71), p, "swim landing");
    const Pose from{world(-6.65, 43.2), .87, 0.}, to{world(-2.3, 43.2), .87, 0.};
    expect(city.cameraFraction(from, to) < .47, to.p, "camera passed through rail");
}

void routes(const City& city) {
    Pathfinder nav(city);
    const V west = world(-6.65, 75.04), east = world(-6.65, 13.2), gazebo = world(4.7, 45.8);
    const V door = world(8.52, .545), south = world(30.1, 73.8);
    auto check = [&](V a, V b, double limit) {
        auto path = nav.path(a, b, false, city.ground(a).h, city.ground(b).h);
        expect(path.size() >= 2 && (path.front() - a).len() < .01 && (path.back() - b).len() < .08, b,
               "pedestrian route endpoint");
        expect(Pathfinder::length(path) < limit, b, "pedestrian detour");
        double h = city.ground(a).h;
        for (size_t i = 1; i < path.size(); ++i) {
            V delta = path[i] - path[i - 1];
            const int n = 1 + int(delta.len() / .065);
            for (int j = 0; j <= n; ++j) {
                V p = path[i - 1] + delta * (double(j) / n);
                const auto f = city.ground(p, h, .43);
                expect(!f.wet && std::abs(h - f.h) < .43 && !city.blocked(p, f.h, .287, 1.73), p,
                       "invalid walking route");
                h = f.h;
            }
        }
    };
    check(west, east, 64.);
    check(east, west, 64.);
    check(south, gazebo, 69.);
    check(gazebo, south, 69.);
    check(door, gazebo, 225.);
    check(gazebo, door, 225.);
    for (int mode = 0; mode < 3; ++mode)
        for (V q : Path{gazebo, east}) {
            auto path = nav.path(west, q, true, .055, city.ground(q).h, mode == 1, mode == 2);
            for (size_t j = 1; j < path.size(); ++j) {
                const V delta = path[j] - path[j - 1];
                const int n = 1 + int(delta.len() / .16);
                for (int k = 0; k <= n; ++k) {
                    const V p = path[j - 1] + delta * (double(k) / n);
                    auto f = city.ground(p);
                    expect(!f.wet && !f.platform, p, "motor route crossing timber deck");
                }
            }
        }
}
}

int main(int argc, char** argv) {
    std::ifstream in(argc > 1 ? argv[1] : "Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> stream((std::istreambuf_iterator<char>(in)), {});
    City city;
    if (!city.load(stream.data(), stream.size()))
        return 2;
    span(city, crossing, 1.21, "lotus-north");
    span(city, pier, 1.06, "lotus-pier");
    wetGrid(city);
    boundaries(city);
    routes(city);
    std::cout << "Oufang Garden: " << walks << " continuous walks, " << checks << " checks, " << errors
              << " failures\n";
    return errors ? 1 : 0;
}
