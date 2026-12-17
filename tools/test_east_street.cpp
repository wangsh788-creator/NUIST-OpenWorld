// Dongyuan pedestrian street, residence steps and side ramp.
// Link with City.cpp and Movement.cpp. Accept a staged routes.dat as argv[1].
#include "CampusSim.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>

using namespace nl;

namespace {
// Facade frames from tools/east_street.py. Local u runs to the right along
// the wall, d points out of the shop or the residence.
struct Facade {
    double x, z, angle;

    V at(double u, double d) const {
        const double s = std::sin(angle), c = std::cos(angle);
        return {x + u * c + d * s, z - u * s + d * c};
    }
};

constexpr Facade shops{-1679.39, -36.015, .1727027582};
constexpr Facade house{-1668.595, -7.27, .1670101489};
constexpr Facade hui12{-1728.507906, 138.950528, 1.741111662};
constexpr Facade hui14{-1748.156229, 62.110902, 1.728970626};
constexpr double grade = .055, landing = .45;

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
        expect(ok, "continuous East Street walk");
        if (!ok)
            return;
    }
    ++walks;
}

void huiyuan(const City& city) {
    // Keep the original F endpoints. The route from 11 now follows the
    // retaining wall to the Wenda stair instead of crossing a 5 m drop.
    // At 12 the accessible turn is at the northern end of the cutting.
    constexpr double lane = -4.914;
    const std::vector<std::vector<Stop>> approaches{{{{-1744.9013, 176.0083}},
                                                     {{-1720.5605, 173.0538}},
                                                     {{-1720.2173, 175.878}},
                                                     {{-1732.904, 177.4197}, lane},
                                                     {{-1732.3798, 181.733}, lane},
                                                     {{-1740.52, 182.7221}, lane},
                                                     {{-1744.1879, 180.5728}, lane}},
                                                    {{{-1756.5804, 137.0814}},
                                                     {{-1731.3951, 139.4468}},
                                                     {{-1721.0009, 137.598}},
                                                     {{-1721.6933, 131.8999}},
                                                     {{-1715.7977, 131.1835}},
                                                     {{-1715.1338, 136.6502}, -.148}},
                                                    {{{-1769.0233, 96.921}}, {{-1770.8113, 105.9381}}},
                                                    {{{-1784.4601, 58.2813}}, {{-1783.0048, 67.406}}}};
    std::vector<std::vector<Stop>> paths = approaches;
    for (const auto& path : approaches) {
        for (size_t j = 1; j < path.size(); ++j) {
            const V start = path[j - 1].p, delta = path[j].p - start;
            const int n = int(std::ceil(10. * delta.len()));
            double last = path[j - 1].h;
            int drops = 0;
            for (int k = 0; k <= n; ++k) {
                const V p = start + delta * (double(k) / n);
                const double h = city.ground(p, last).h;
                expect(!city.blocked(p, h, .34, 1.86), "mapped Huiyuan approach");
                expect(std::abs(h - last) < .176, "walkable rise on Huiyuan approach");
                if (path[j - 1].h == path[j].h)
                    expect(std::abs(h - path[j].h) < .002, "mapped Huiyuan grade");
                if (last - h > .16)
                    ++drops;
                last = h;
            }
            expect(std::abs(last - path[j].h) < .002, "Huiyuan path elevation");
            if (path[j - 1].h - path[j].h > 4.)
                expect(drops == 29, "Wenda side stair");
        }
    }
    for (const auto& hall : {hui12, hui14}) {
        // A full-width 2.7 m through lane under each curved roof.
        const double edge = hall.x == hui12.x ? 11.1 : 12.8;
        for (int j = 0; j <= 225; ++j)
            for (int s : {-1, 0, 1}) {
                const V p = hall.at(s * 1.03, edge - (edge + 9.7) * j / 225.);
                expect(!city.blocked(p, grade, .32, 1.92), "open passage");
                expect(std::abs(city.ground(p).h - grade) < .002, "level passage");
            }
        paths.push_back({{hall.at(0, edge)}, {hall.at(0, -9.7)}});
        expect(city.blocked(hall.at(0, 0), 3.78, .2, .28), "passage soffit");
        for (int s : {-1, 1}) {
            const double x = s * 4.96, ramp = x + 2.032;
            for (int k = 0; k <= 176; ++k) {
                const V p = hall.at(ramp, 1.43 + .025 * k);
                const double h = landing + (.056 - landing) * k / 176.;
                const auto floor = city.ground(p, h);
                expect(!city.blocked(p, h, .32, 1.88), "clear Huiyuan ramp");
                expect(floor.platform && std::abs(floor.h - h) < .002, "Huiyuan ramp height");
            }
            expect(city.blocked(hall.at(x, 0), .45, .32, 1.89), "closed side of passage");
            paths.push_back({{hall.at(x, 10.)}, {hall.at(x, 2.62)}, {hall.at(x, 1.11), landing}});
            paths.push_back(
                {{hall.at(ramp, 9.65)}, {hall.at(ramp, 1.08), landing}, {hall.at(x, 1.08), landing}});
        }
    }
    for (int hz : {30, 60, 120})
        for (bool roam : {false, true})
            for (bool reverse : {false, true})
                for (const auto& path : paths)
                    traverse(city, path, reverse, roam, hz);
}

void circulation(const City& city) {
    const auto it =
        std::find_if(city.roads.begin(), city.roads.end(), [](const Road& r) { return r.id == "1316175151"; });
    if (it == city.roads.end() || it->points.size() < 2) {
        expect(false, "missing East Street footway");
        return;
    }
    expect(it->kind == "footway" && it->width >= 2.699, "mapped pedestrian width");
    // Sweep the centre and both margins of the actual path every 10 cm.
    std::vector<Stop> lane;
    for (const V p : it->points)
        lane.push_back({p});
    for (size_t j = 1; j < lane.size(); ++j) {
        const V a = lane[j - 1].p, delta = lane[j].p - a;
        const int n = int(std::ceil(10. * delta.len()));
        if (!n)
            continue;
        const V side = delta.unit().cw() * (it->width * .5 - .31);
        for (int i = 0; i <= n; ++i)
            for (int s : {-1, 0, 1}) {
                const V p = a + delta * (double(i) / n) + side * s;
                const auto floor = city.ground(p);
                expect(!city.blocked(p, grade, .302, 1.854), "clear pedestrian lane");
                expect(!floor.wet && std::abs(floor.h - grade) < .002, "footway at grade");
            }
    }
    // The approach to the residence remains 2.8 m wide below the new steps.
    for (int i = 0; i <= 202; ++i)
        for (int s : {-1, 0, 1}) {
            const V p = house.at(1.065 * s, 2.65 + .1 * i);
            expect(!city.blocked(p, grade, .32, 1.854), "door approach");
        }
    for (const Stop step :
         std::vector<Stop>{{house.at(0, 1.98), .185}, {house.at(0, 1.6), .317}, {house.at(0, 1.17), landing}}) {
        expect(std::abs(city.ground(step.p).h - step.h) < .002, "individual step height");
    }
    for (int j = 0; j <= 176; ++j) {
        const V p = house.at(3.35, 1.43 + .025 * j);
        const double h = landing + (.056 - landing) * j / 176.;
        const auto floor = city.ground(p, h);
        expect(!city.blocked(p, h, .32, 1.935), "ramp clearance");
        expect(floor.platform && std::abs(floor.h - h) < .002, "ramp slope");
    }
    for (V p :
         {shops.at(-30.55, 7.563), shops.at(-37.71, 7.398), shops.at(-41.25, .473), shops.at(-19.73, 2.05),
          shops.at(-28.36, .502), house.at(3.11, 9.78), house.at(31.646, 1.604), house.at(6.5, 4.418)}) {
        expect(city.blocked(p, grade, .245, 1.87), "cart, bike, counter or street fixture");
    }
    expect(!city.blocked(shops.at(-34.3, 1.14), grade, .31, 1.85), "pass below awning");
    expect(city.blocked(shops.at(-34.3, 1.14), 2.5, .21, .28), "awning has an upper collider");
    const std::vector<Stop> stairs{{house.at(0, 24.)}, {house.at(0, 2.6)}, {house.at(0, 1.1), landing}};
    const std::vector<Stop> ramp{
        {house.at(3.35, 7.6)}, {house.at(3.35, 1.11), landing}, {house.at(0, 1.11), landing}};
    const std::vector<Stop> kiosk{{shops.at(-38, 4.1)}, {shops.at(-22, 4.1)}, {shops.at(-22.25, 1.203)}};
    for (int hz : {30, 60, 120})
        for (bool roam : {false, true})
            for (bool reverse : {false, true})
                for (const auto& path : {lane, stairs, ramp, kiosk})
                    traverse(city, path, reverse, roam, hz);
}
}

int main(int argc, char** argv) {
    std::ifstream in(argc > 1 ? argv[1] : "Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    const std::vector<uint8_t> data((std::istreambuf_iterator<char>(in)), {});
    City city;
    if (!city.load(data.data(), data.size()))
        return 2;
    circulation(city);
    huiyuan(city);
    std::cout << "East Street: " << walks << " continuous walks, " << checks << " checks, " << failures
              << " failures\n";
    return failures ? 1 : 0;
}
