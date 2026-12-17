// Native traversal of the two west dining halls and Wenyuan arcade.
// Link with City.cpp and Movement.cpp. Optional argv[1] overrides routes.dat.
#include "CampusSim.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>

using namespace nl;

namespace {
// Facade frames from tools/wenyuan_gate.py. Local u runs to the right along
// the wall, d points away from the entrance.
struct Facade {
    double x, z, angle;

    V at(double u, double d) const {
        const double s = std::sin(angle), c = std::cos(angle);
        return {x + u * c + d * s, z - u * s + d * c};
    }
};

constexpr Facade plaza{-3084.19, 282.225, -.0972984812};
constexpr Facade galleries{-3101.21, 321.465, 3.0503486127};
constexpr Facade community{-3035.42, 305.61, -.08105};
constexpr Facade talent{-3033.07212255, 276.70519985, -1.6518463268};
constexpr double grade = .055, landing = .575;

struct Stop {
    V p;
    double h = grade;
};

int checks = 0, failures = 0, walks = 0;

void expect(bool ok, const char* what) {
    ++checks;
    if (!ok && ++failures < 18)
        std::cerr << "FAIL " << what << '\n';
}

// Set the start only once. Every turn, rise and descent uses real movement.
void traverse(const City& city, std::vector<Stop> path, bool reverse, bool roam, int hz) {
    if (reverse)
        std::reverse(path.begin(), path.end());
    Run run(city);
    if (roam)
        run.enableRoam();
    run.place(path.front().p, 0., path.front().h);
    for (const auto& target : path) {
        const double limit = (target.p - run.player.p).len() / 1.77 + 2.;
        for (double elapsed = 0.; elapsed < limit; elapsed += 1. / hz) {
            const auto delta = target.p - run.player.p;
            if (delta.len() < .071)
                break;
            Commands in;
            in.view = delta.yaw();
            in.sprint = roam;
            in.throttle = clamp(delta.len() * .53, .1, 1.);
            run.tick(1. / hz, in);
        }
        for (int i = 0; i < hz / 4; ++i)
            run.tick(1. / hz, {});
        const bool ok = (target.p - run.player.p).len() < .18 && std::abs(target.h - run.player.h) < .018;
        if (!ok && failures < 18) {
            const auto p = run.player.p;
            std::cerr << "stopped at " << p.x << ',' << p.z << ',' << run.player.h << " towards " << target.p.x
                      << ',' << target.p.z << ',' << target.h << " at " << hz << " Hz, roam=" << roam
                      << ", reverse=" << reverse << '\n';
        }
        expect(ok, "continuous Wenyuan walk");
        if (!ok)
            return;
    }
    ++walks;
}

void verify(const City& city) {
    // Preserve the three previously mapped F points as well as both margins
    // of each public approach. The northbound one now enters an arcade.
    const std::vector<std::vector<Stop>> approaches{{{{-3084.4474, 284.8626}}, {{-3086.6914, 307.8534}}},
                                                    {{{-3105.8011, 371.1688}}, {{-3107.302, 387.6004}}},
                                                    {{{-3009.1201, 276.9666}}, {{-3009.0513, 315.9569}}}};
    auto paths = approaches;
    for (const auto& route : approaches) {
        const V from = route.front().p, delta = route.back().p - from;
        const int n = int(std::ceil(10. * delta.len()));
        for (int j = 0; j <= n; ++j)
            for (int side : {-1, 0, 1}) {
                const V p = from + delta * (double(j) / n) + delta.unit().cw() * (1.068 * side);
                expect(!city.blocked(p, grade, .32, 1.92), "unobstructed F route");
                const auto floor = city.ground(p);
                expect(!floor.wet && std::abs(floor.h - grade) < .002, "F route at grade");
            }
    }
    for (double u : {24.27, 26.335, 28.41}) {
        for (int i = 0; i <= 178; ++i) {
            const V p = community.at(u, 4.4 - i * .1);
            expect(!city.blocked(p, grade, .32, 1.9), "passage under the service building");
            expect(std::abs(city.ground(p).h - grade) < .002, "level passage");
        }
        expect(city.blocked(community.at(u, -4.), 3.23, .2, .21), "arcade ceiling");
        paths.push_back({{community.at(u, 4.4)}, {community.at(u, -13.4)}});
    }
    // Use the four actual risers to reach the community glass doors.
    auto entrance = [&](const Facade& f, double x) {
        for (int j = 0; j < 4; ++j) {
            const double d = .901 + j * .333;
            const double h = landing - .13 * j;
            const V p = f.at(x, d);
            expect(!city.blocked(p, h, .32, 1.91), "community step clear");
            expect(std::abs(city.ground(p).h - h) < .002, "community step height");
        }
        expect(city.blocked(f.at(x, .175), landing, .21, 1.86), "closed glass door");
        paths.push_back({{f.at(x, 3.2)}, {f.at(x, 2.37)}, {f.at(x, .817), landing}});
    };
    for (double x : {7.1, 11.2, 19.5, 24.9})
        entrance(talent, x);
    for (double x : {5.05, 12.7, 19.4, 32.1, 38.62, 43.37})
        entrance(community, x);
    for (double x : {-21.602, 10.874}) {
        auto at = [&](double u, double d) {
            return galleries.at(x + u, d);
        };
        // Twelve treads out and twelve back to the upper door.
        for (int j = 0; j < 12; ++j)
            for (int s : {-1, 1}) {
                const double u = -1.76 + .32 * j;
                const double h = grade + (j + 1) * 1.97 / 12. + (s > 0 ? 1.97 : 0.);
                for (double shift : {-.41, 0., .41}) {
                    const V p = at(-s * u, (s > 0 ? 1.138 : 3.056) + shift);
                    expect(std::abs(city.ground(p).h - h) < .001, "gallery stair height");
                    expect(!city.blocked(p, h, .313, 1.913), "gallery headroom");
                }
            }
        expect(city.blocked(at(0., 2.11), 2.4, .241, 1.83), "inside stair guardrail");
        expect(city.blocked(at(3., 4.012), 2.025, .241, 1.83), "return landing rail");
        expect(city.blocked(at(-4.368, 3.17), grade, .26, 1.86), "gallery pier");
        paths.push_back({{at(-3., 5.538)},
                         {at(-3., 3.047)},
                         {at(2.922, 3.047), 2.025},
                         {at(2.922, 1.138), 2.025},
                         {at(-2.963, 1.138), 3.995}});
    }
    for (double x : {-6.316, 5.517, 16.767, 27.604}) {
        expect(city.blocked(plaza.at(x, 4.976), grade, .31, 1.94), "stone column");
        expect(!city.blocked(plaza.at(x, 3.961), grade, .31, 1.94), "beside the column");
    }
    for (V p : {plaza.at(38.39, 4.062), plaza.at(-13.071, 2.561), plaza.at(6.91, 6.773), plaza.at(19.29, 9.221),
                talent.at(5.11, 4.474), community.at(41.153, 3.317), community.at(45.282, 1.171),
                community.at(19., -4.)})
        expect(city.blocked(p, grade, .26, 1.85), "pier, bicycle, signpost or service wing");
    paths.push_back(
        {{plaza.at(0, 2.971)}, {plaza.at(34.317, 2.971)}, {plaza.at(34.317, 4.93)}, {plaza.at(35.643, 4.93)}});
    paths.push_back({{community.at(44., 5.085)}, {community.at(.831, 5.085)}});
    for (int hz : {30, 60, 120})
        for (bool roam : {false, true})
            for (bool reverse : {false, true})
                for (const auto& path : paths)
                    traverse(city, path, reverse, roam, hz);
}
}

int main(int argc, char** argv) {
    std::ifstream in(argc > 1 ? argv[1] : "Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    const std::vector<uint8_t> data((std::istreambuf_iterator<char>(in)), {});
    City city;
    if (!city.load(data.data(), data.size()))
        return 2;
    verify(city);
    std::cout << "Wenyuan: " << walks << " continuous walks, " << checks << " checks, " << failures
              << " failures\n";
    return failures ? 1 : 0;
}
