// C++20, same simulator as the game. Run from repository root.
#include "Pathfinder.h"
#include "TrackTrial.h"
#include "FengCourt.h"
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
using namespace nl;
using Clock = std::chrono::steady_clock;

static double ms(Clock::time_point t) {
    return std::chrono::duration<double, std::milli>(Clock::now() - t).count();
}

struct Place {
    const char* name;
    V point;
    double h = .055;
};

int main(int argc, char** argv) {
    std::ifstream in("Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
    City city;
    if (!city.load(bytes.data(), bytes.size()))
        return 2;
    auto start = Clock::now();
    Pathfinder finder(city);
    std::cout << std::fixed << std::setprecision(2) << "Built road graph in " << ms(start) << " ms\n";
    const Place metro{"S8 exit 2", {-1171.44, 464.81}};
    const Place east{"East avenue", {-1514.58, 396.58}};
    const Place destinations[] = {{"South gate", {-1351.07, 405.98}},
                                  {"Nine columns", {-1122.72, 139.88}},
                                  {"Main gate approach", {-1083.2, 165.8}},
                                  {"Weather plaza", {-1527.39, 253.4}},
                                  {"Central avenue", {-1912, 231.6}},
                                  {"Library", {-2373.1, 465.7}},
                                  {"Yifu", {-2550.4, 543.7}},
                                  {"West campus", {-2828.7, 793.8}},
                                  {"Athletics", {-1233, 26.5}},
                                  {"Science hall", {-2734.1, 683.4}},
                                  {"Cherry avenue", {-2326, 473}},
                                  {"East underpass", {-1796.78, 208.8}, -4.39},
                                  {"Xiejiadian", {-804.53, -953.67}},
                                  {"South turn", {-1344.17, 453.2}},
                                  {"West turn", {-1529.78, 315.46}}};
    int errors = 0;
    std::vector<double> times;
    auto test = [&](Place from, Place to, int mode, bool exact = true) {
        const auto begin = Clock::now();
        const auto route = finder.path(from.point, to.point, mode != 0, from.h, to.h, mode == 2, mode == 3);
        const double query = ms(begin);
        times.push_back(query);
        const double length = Pathfinder::length(route);
        const double gap = route.empty() ? 1.e5 : (route.back() - to.point).len();
        std::string failure;
        if (route.size() < 2)
            failure = "NO ROUTE";
        else if ((route.front() - from.point).len() > .01)
            failure = "START";
        else if (exact && gap > .1)
            failure = "ENDPOINT";
        else if (length > (to.point - from.point).len() * 2.65 + 100)
            failure = "DETOUR";
        double h = from.h, low = h;
        V invalid{};
        for (size_t i = 1; i < route.size() && failure.empty(); ++i) {
            V d = route[i] - route[i - 1];
            const int count = int(d.len() / .155) + 1;
            for (int j = 0; j <= count; ++j) {
                const V p = route[i - 1] + d * (double(j) / count);
                const Floor floor = city.ground(p, h, .43);
                if (floor.wet)
                    failure = "WATER";
                else if (std::abs(floor.h - h) > .43)
                    failure = "LEDGE";
                else if (city.blocked(p, floor.h,
                                      mode == 2   ? .99
                                      : mode == 3 ? .34
                                      : mode      ? .94
                                                  : .287,
                                      mode == 2   ? 2.76
                                      : mode == 3 ? 1.74
                                      : mode      ? 1.45
                                                  : 1.73))
                    failure = "SOLID";
                else if (mode == 2 && !city.busFits(p, d.yaw(), floor.h))
                    failure = "BUS OUTSIDE";
                else if (mode == 3 && !city.scooterFits(p, d.yaw(), floor.h))
                    failure = "SCOOTER OUTSIDE";
                if (mode)
                    for (double amount : {-1., -.5, .5, 1.}) {
                        const V probe = p + d.unit() * (amount * (mode == 2 ? 1.92 : mode == 3 ? .53 : 1.37));
                        if (city.blocked(probe, floor.h,
                                         mode == 2   ? .99
                                         : mode == 3 ? .34
                                                     : .94,
                                         mode == 2   ? 2.76
                                         : mode == 3 ? 1.74
                                                     : 1.45)) {
                            failure = "OVERHANG";
                            break;
                        }
                    }
                if (!failure.empty()) {
                    invalid = p;
                    break;
                }
                h = floor.h;
                low = std::min(h, low);
            }
        }
        if (failure.empty() && exact && std::abs(h - to.h) > .38)
            failure = "WRONG LEVEL";
        std::cout << (mode == 3   ? "BIKE "
                      : mode == 2 ? "BUS "
                      : mode      ? "CAR "
                                  : "WALK ")
                  << from.name << " -> " << to.name << " n=" << route.size() << " m=" << length
                  << " gap=" << gap << " low=" << low << " t=" << query;
        if (!failure.empty()) {
            ++errors;
            std::cout << " FAIL " << failure << " at " << invalid.x << ',' << invalid.z;
        }
        std::cout << '\n';
        if (argc > 1 && std::string(argv[1]) == to.name) {
            for (V p : route)
                std::cout << "  " << p.x << ' ' << p.z << '\n';
        }
    };
    const Place fengSteps{"Fengyun entrance", feng::entrance().p, .055};
    const Place pitch{"Fengyun pitch", feng::origin, feng::deck};
    test(fengSteps, pitch, 0);
    test(pitch, metro, 0);
    for (int i = 0; i < feng::count; ++i) {
        const Place court{"Fengyun basketball", feng::spawn(i).p, feng::deck};
        test(fengSteps, court, 0);
        test(court, fengSteps, 0);
        test(court, pitch, 0);
    }
    const Place oval{"Zhongyuan main oval", TrackTrial::origin, .126};
    const Place eastDoor{"Oval east gate", TrackTrial::world({67., 24.}), .055};
    test(eastDoor, oval, 0);
    test(oval, eastDoor, 0);
    test(metro, oval, 0);
    test(oval, destinations[7], 0);
    if (Pathfinder::length(finder.path(eastDoor.point, oval.point, false)) > 73.) {
        ++errors;
        std::cerr << "detour through the east gate\n";
    }
    for (int mode : {0, 1})
        for (const auto& dst : destinations)
            test(metro, dst, mode);
    for (int mode : {0, 1, 2, 3}) {
        test(east, destinations[3], mode);
        test(east, destinations[4], mode);
        test(east, destinations[5], mode);
        test(east, destinations[7], mode);
        test(destinations[7], east, mode);
    }
    for (const auto& ramp : city.paths) {
        const Place platform{"Platform", ramp.front().p, ramp.front().h};
        const Place street{"Street", ramp.back().p, ramp.back().h};
        test(platform, street, 0);
        test(street, platform, 0);
    }
    test(east, {"Building", {-1538, 211}}, 0, false);
    test(east, {"Pond", {-2000.52, 143.06}}, 0, false);
    for (const auto& landmark : city.labels)
        for (int mode : {0, 1})
            test(metro, {landmark.name.c_str(), landmark.p}, mode, false);
    if (!finder.path(metro.point, east.point, true, .055, .055, true).empty()) {
        std::cout << "FAIL shuttle route off campus\n";
        ++errors;
    }
    if (!finder.path(metro.point, east.point, true, .055, .055, false, true).empty() ||
        !finder.path(east.point, metro.point, true, .055, .055, false, true).empty()) {
        std::cout << "FAIL scooter route to or from an exterior point\n";
        ++errors;
    }
    if (finder.path(metro.point, destinations[3].point, false).size() < 2) {
        std::cout << "FAIL public API\n";
        ++errors;
    }
    std::sort(times.begin(), times.end());
    std::cout << "Queries " << times.size() << " median " << times[times.size() / 2] << " ms, p95 "
              << times[95 * times.size() / 100] << " ms, max " << times.back() << " ms, " << errors
              << " failures\n";
    return errors ? 1 : 0;
}
