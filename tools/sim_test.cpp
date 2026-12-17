#include "CampusSim.h"
#include <fstream>
#include <iostream>
#include "drive_tunnel.h"
#include <iomanip>
#include <vector>
#include <algorithm>
using namespace nl;
int failed = 0;

void check(bool ok, const std::string& name) {
    std::cout << (ok ? "[OK] " : "[FAIL] ") << name << "\n";
    failed += !ok;
}

int main(int argc, char** argv) {
    std::ifstream stream("Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(stream)), {});
    City c;
    check(c.load(bytes.data(), bytes.size()), "collision data");
    if (failed)
        return failed;
    std::cout << std::fixed << std::setprecision(3);
    Run test(c);
    if (argc > 2) {
        for (int j = 1; j + 1 < argc; j += 2) {
            V p = {std::atof(argv[j]), std::atof(argv[j + 1])};
            auto h = c.ground(p);
            std::cout << p.x << ' ' << p.z << " surface " << h.h << " wet " << h.wet << " road " << h.road
                      << " " << (h.road < 0 ? "" : c.roads[h.road].id) << " block "
                      << c.blocked(p, h.h, .32, 1.75) << ' ' << c.blocked(p, h.h, .985, 2.7) << "\n";
        }
        return 0;
    }
    for (int j = 0; j < (int)test.cars.size(); j++) {
        auto v = test.cars[j];
        double max = 0;
        for (int k = -4; k <= 4; k++) {
            V p = v.pose.p + front(v.pose.ang) * ((v.halfLength() - v.halfWidth()) * k / 4.);
            V q = p;
            c.resolve(q, v.pose.h, v.halfWidth(), v.height(), v.pose.h);
            max = std::max(max, (q - p).len());
        }
        check(max < .01 && !c.ground(v.pose.p).wet,
              "parked vehicle " + std::to_string(j) + " clear " + std::to_string(max));
    }
    int index = 0;
    for (const auto& path : c.paths) {
        bool pass = true;
        int reports = 0;
        double lastH = 12.4;
        for (int j = 1; j < (int)path.size(); j++) {
            Pose a = path[j - 1], b = path[j];
            int n = int((b.p - a.p).len() * 16) + 1;
            for (int k = 0; k <= n; k++) {
                double alpha = (double)k / n;
                V p = a.p + (b.p - a.p) * alpha;
                V q = p;
                double h = mix(a.h, b.h, alpha);
                Floor floor = c.ground(p, lastH, .43);
                bool hit = c.resolve(q, h, .29, 1.73, h);
                if (std::abs(floor.h - h) > .19 || hit) {
                    if (reports++ < 4)
                        std::cout << "   path " << index << " segment " << j << " sample " << k << " at " << p.x
                                  << ' ' << p.z << " h " << h << " floor " << floor.h << " moved "
                                  << (q - p).len() << "\n";
                    pass = false;
                }
                lastH = std::abs(floor.h - h) > .3 ? h : floor.h;
            }
        }
        check(pass && path.size() > 4, "station ramp and clearances " + std::to_string(index++));
    }
    if (c.stations.size() == 2) {
        for (int k = 0; k < 2; k++)
            check((c.rail(c.stations[k].dist).p - c.stations[k].p).len() < .12,
                  "rail alignment " + std::to_string(k));
        S8 train(c);
        for (int i = 0; i < 27 * 60; i++)
            train.tick(1. / 60, true);
        check(train.canExit() && train.target == 0, "doors and stop");
        train.leave();
        for (int i = 0; i < 95 * 60; i++)
            train.tick(1. / 60, true);
        check(train.canExit() && train.target == 1, "ride to Xiejiadian");
        train.begin(true, 1, -1);
        for (int i = 0; i < 3 * 60; i++)
            train.tick(1. / 60, true);
        train.leave();
        for (int i = 0; i < 95 * 60; i++)
            train.tick(1. / 60, true);
        check(train.canExit() && train.target == 0 && train.direction == -1, "return to campus");
    }
    for (auto& cut : c.cuts) {
        for (double side : {-1., 1.}) {
            if (cut.stairs()) {
                check(passage_test::stairsRefuse(c, cut, 0, side), "pedestrian stair blocks car");
                continue;
            }
            Run go(c);
            go.driving = (cut.w > 6 || cut.bent()) ? 0 : 2;
            auto& a = go.cars[go.driving];
            double r = cut.half + cut.slope;
            passage_test::begin(cut, a, side, .4, 1.);
            bool through = false;
            double low = 0;
            int hit = 0;
            for (int k = 0; k < 1600; k++) {
                Commands cmd;
                cmd.throttle = a.speed < 10 ? 1. : .06;
                passage_test::steer(cut, a, side, cmd);
                go.tick(1. / 60, cmd);
                low = std::min(low, a.pose.h);
                hit += go.impact > .1;
                if (passage_test::station(cut, a, side) > r + .2) {
                    through = true;
                    break;
                }
            }
            if (!through)
                std::cout << "  stuck " << a.pose.p.x << " " << a.pose.p.z << " " << a.pose.h << " hits " << hit
                          << "\n";
            check(through && low < -cut.depth + .25,
                  "two-way underpass " + std::to_string(cut.center.x) + " " + std::to_string(side));
        }
    }
    for (double offset : {-14.63, 14.63}) {
        V center = {-1119.435, 125.625};
        V f = right(.22649);
        V gate = center + f.cw() * offset;
        bool ok = true;
        for (double u = -9; u <= 9; u += .2)
            if (c.blocked(gate + f * u, .055, 1.01, 2.8))
                ok = false;
        check(ok, "main gate lane " + std::to_string(offset));
    }
    for (int id = 0; id < 3; id++) {
        auto& v = test.cars[id];
        test.place(v.pose.p + right(v.pose.ang) * (v.halfWidth() + .69), v.pose.ang);
        check(test.interact() && test.driving == id, "enter " + std::to_string(id));
        check(test.interact() && test.driving == -1, "exit " + std::to_string(id));
    }
    Run game(c);
    game.driving = 0;
    for (int i = 0; i < 360; i++) {
        Commands cmd;
        cmd.throttle = 1;
        game.tick(1. / 60, cmd);
    }
    check(game.driven > 25, "initial sedan can accelerate down Longshan North Road");
    std::cout << "travel " << game.driven << " at " << game.focus().p.x << ' ' << game.focus().p.z << "\n";
    std::cout << failed << " failures\n";
    return failed;
}
