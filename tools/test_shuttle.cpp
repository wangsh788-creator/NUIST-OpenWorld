// Build with City.cpp, Movement.cpp, CampusLife.cpp (C++20). Run at repository root.
#include "CampusLife.h"
#include <fstream>
#include <iostream>
#include "drive_tunnel.h"
#include <iterator>
using namespace nl;

int main() {
    std::ifstream in("Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
    City city;
    if (!city.load(bytes.data(), bytes.size()))
        return 2;
    int errors = 0;
    auto check = [&](bool ok, const char* text) {
        if (!ok) {
            if (errors < 12)
                std::cerr << "FAIL " << text << '\n';
            ++errors;
        }
    };
    for (V p : {V{-1171.5, 464.6}, V{-1195.25, 469.91}, V{-1119, 437}, V{-804.53, -953.67}, V{-1256, 469},
                V{-1083.2, 165.8}, V{-1344.17, 453.2}, V{-1300, 790}, V{-1724, 614}}) {
        check(!city.inCampus(p), "off-campus point inside");
    }
    for (V p : {V{-1527.39, 253.4}, V{-2373.1, 465.7}, V{-2550.4, 543.7}, V{-2828.7, 793.8}, V{-1733, 197.83},
                V{-1233, 26.5}, V{-2734.1, 683.4}, V{-1912, 231.6}}) {
        check(city.inCampus(p, 2.), "campus point outside");
    }
    Run initial(city);
    int testedStops = 0;
    for (size_t i = 0; i < initial.cars.size(); ++i) {
        const auto& bus = initial.cars[i];
        if (bus.type != Type::Shuttle)
            continue;
        ++testedStops;
        check(city.busFits(bus.home.p, bus.home.ang, bus.home.h), "parked shuttle");
        for (const int fps : {10, 30, 60, 144}) {
            Run r(city);
            r.driving = int(i);
            Commands keys;
            keys.throttle = 1;
            const auto start = bus.pose.p;
            double dist = 0;
            bool onGrounds = true;
            for (int frame = 0; frame < fps * 6 && dist < 15.; ++frame) {
                r.tick(1. / fps, keys);
                const auto& driver = r.cars[i];
                onGrounds = onGrounds && city.busFits(driver.pose.p, driver.pose.ang, driver.pose.h);
                dist = (driver.pose.p - start).dot(front(bus.pose.ang));
            }
            check(onGrounds, "departure outside campus");
            check(dist >= 15., "obstructed departure");
            keys.throttle = 0;
            keys.brake = true;
            for (int frame = 0; frame < fps * 4 && std::abs(r.cars[i].speed) > .02; ++frame)
                r.tick(1. / fps, keys);
            check(std::abs(r.cars[i].speed) <= .02, "shuttle braking");
            check(r.interact() && r.driving < 0, "shuttle exit");
            check(city.inCampusAt(r.player.p, r.player.h), "shuttle door on campus");
            check(!city.blocked(r.player.p, r.player.h, .325, 1.8), "shuttle door clear");
            std::cout << "Stop " << i << " fps=" << fps << " forward=" << dist
                      << " dismounted=" << (r.driving < 0) << '\n';
        }
    }
    check(testedStops == 2, "two initial shuttles");
    Run legacy(city);
    legacy.driving = 2;
    legacy.cars[2].home = legacy.cars[2].pose = {{-1195.25, 469.91}, .055, -1.4};
    check(legacy.normalizeShuttles() && !legacy.normalizeShuttles(), "migration idempotence");
    check((legacy.cars[2].pose.p - initial.cars[2].home.p).len() < .01, "old shuttle recovery");
    auto gate = [&](V threshold, V outward) {
        for (int id : {0, 1, 2}) {
            Run r(city);
            r.driving = id;
            auto& car = r.cars[id];
            car.pose = {threshold - outward * 15., .055, outward.yaw()};
            Commands cmd;
            cmd.throttle = 1;
            bool stopped = false;
            for (int i = 0; i < 54; i++) {
                r.tick(.12, cmd);
                stopped |= r.busBoundary || r.bikeBoundary;
                if (id == 1)
                    check(city.scooterFits(car.pose.p, car.pose.ang, car.pose.h), "scooter crossed gate");
                if (id == 2)
                    check(city.busFits(car.pose.p, car.pose.ang, car.pose.h), "shuttle crossed gate");
                if ((car.pose.p - threshold).dot(outward) > 5.)
                    break;
            }
            const double beyond = (car.pose.p - threshold).dot(outward);
            std::cout << "gate " << threshold.x << ' ' << id << " signed distance " << beyond << " m\n";
            if (id == 2 || id == 1) {
                check(stopped && beyond < (id == 2 ? -.9 : -.4) && beyond > -5.5, "stops at boundary");
                cmd.throttle = -1;
                for (int i = 0; i < 20; i++)
                    r.tick(.1, cmd);
                check((car.pose.p - threshold).dot(outward) < beyond - 1., "can back up");
            } else
                check(!stopped && beyond > 5., "ordinary traffic crosses gate");
        }
    };
    gate({-1351.07, 405.98}, V{5.04, 36.55}.unit());
    gate({-1122.72, 139.88}, right(.22649));
    for (const auto& cut : city.cuts) {
        check(!city.inCampusAt(cut.center, .055), "public road above tunnel");
        check(city.inCampusAt(cut.center, -cut.depth + .072), "campus tunnel below street");
        for (double sign : {1., -1.}) {
            if (cut.stairs()) {
                check(passage_test::stairsRefuse(city, cut, 2, sign), "no shuttle on foot staircase");
                continue;
            }
            Run r(city);
            r.driving = 2;
            auto& car = r.cars[2];
            const double span = cut.half + cut.slope + 1.;
            passage_test::begin(cut, car, sign, .4, 1.);
            Commands cmd;
            bool stopped = false, passed = false;
            double low = 1.;
            for (int i = 0; i < 440; i++) {
                cmd.throttle = car.speed < 10. ? 1. : .06;
                passage_test::steer(cut, car, sign, cmd);
                r.tick(.06, cmd);
                stopped |= r.busBoundary || r.bikeBoundary;
                low = std::min(low, car.pose.h);
                if (passage_test::station(cut, car, sign) > span - .55) {
                    passed = true;
                    break;
                }
            }
            if (!passed || stopped)
                passage_test::diagnostic(cut, car, 2, sign);
            check(passed && !stopped && low < -cut.depth + .3, "two-way campus tunnel");
        }
    }
    CampusLife life(city);
    int observed = 0;
    for (V p : {V{-1171.5, 464.6}, V{-1348, 410}, V{-1527, 253}, V{-1797, 209}, V{-2373, 466}, V{-2864, 560},
                V{-2180, 481}, V{-2860, 745}, V{-1110, 437}, V{-1543, 326}, V{-2971, 316}}) {
        Run player(city);
        player.place(p, 0);
        life.reset();
        for (int i = 0; i < 240; i++) {
            life.tick(.1, player);
            for (const auto& actor : life.actors)
                if (actor.kind == LifeKind::Rider) {
                    check(city.scooterFits(actor.pose.p, actor.pose.ang, actor.pose.h),
                          "ambient rider left campus");
                } else if (actor.kind == LifeKind::Shuttle) {
                    check(city.busFits(actor.pose.p, actor.pose.ang, actor.pose.h), "NPC left campus");
                    ++observed;
                }
        }
    }
    check(observed > 1000, "ambient shuttles visible");
    std::cout << observed << " shuttle samples, " << errors << " failures\n";
    return errors != 0;
}
