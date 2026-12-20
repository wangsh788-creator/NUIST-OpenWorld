// Walk the actual NL13 map, without relying on the source mesh or waypoint metadata.
#include "CampusSim.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>

using namespace nl;

namespace {
struct Building {
    double x, y, angle;
    V at(V p) const {
        return {x + p.x * std::cos(angle) + p.z * std::sin(angle),
                y + p.x * std::sin(angle) - p.z * std::cos(angle)};
    }
};
constexpr Building hall{-1816.959387, 345.998490, -.1466260921};
constexpr Building theatre{-2022.662682, 392.282711, -.1781629268};
constexpr Building yue{-2945.185, 804.155, -.5173287740};
constexpr Building lan{-2888.305, 906.310, -.5284225354};
int checks = 0, completed = 0, failures = 0;
struct Waypoint {
    V p;
    double h;
};

void expect(bool ok, const char* route, const char* kind, V p, double height) {
    ++checks;
    if (!ok && ++failures <= 18)
        std::cerr << "FAIL " << route << " " << kind << " at " << p.x << ", " << p.z << " h " << height << '\n';
}

void route(const City& city, const char* name, Building b, std::vector<Waypoint> path) {
    for (auto& step : path)
        step.p = b.at(step.p);
    for (int direction = 0; direction < 2; ++direction) {
        if (direction)
            std::reverse(path.begin(), path.end());
        double old = path.front().h;
        V prev = path.front().p;
        for (auto& step : path) {
            const int n = 1 + int((step.p - prev).len() / .018);
            for (int j = 0; j <= n; ++j) {
                V p = prev + (step.p - prev) * (double(j) / n);
                auto ground = city.ground(p, old, .43);
                expect(!ground.wet && !city.blocked(p, ground.h, .34, 1.8), name, "capsule", p, ground.h);
                expect(std::abs(ground.h - old) < .234, name, "riser", p, ground.h);
                old = ground.h;
            }
            expect(std::abs(old - step.h) < .025, name, "landing", step.p, old);
            prev = step.p;
        }
        for (int hz : {30, 60, 120}) {
            Run run(city);
            run.place(path.front().p, 0., path.front().h);
            const int before = failures;
            for (const auto& step : path) {
                const int budget = hz * int(4. + (step.p - run.player.p).len() / 1.58);
                for (int j = 0; j < budget; ++j) {
                    const V d = step.p - run.player.p;
                    if (d.len() < .065)
                        break;
                    Commands cmd;
                    cmd.view = d.yaw();
                    cmd.throttle = clamp(d.len() * .56, .1, 1.);
                    run.tick(1. / hz, cmd);
                }
                for (int j = 0; j < hz / 3; ++j)
                    run.tick(1. / hz, {});
                const auto& pos = run.player;
                expect((pos.p - step.p).len() < .18 && std::abs(pos.h - step.h) < .042, name,
                       direction ? "return walk" : "forward walk", pos.p, pos.h);
                if (failures != before)
                    break;
            }
            if (before == failures)
                ++completed;
        }
    }
}

void wall(const City& city, Building b, V p, double height) {
    const auto q = b.at(p);
    expect(city.blocked(q, height, .34, 1.8), "closed volume", "passed through", q, height);
}
}

int main(int argc, char** argv) {
    std::ifstream input(argc > 1 ? argv[1] : "Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(input)), {});
    City city;
    if (!city.load(bytes.data(), bytes.size()))
        return 2;
    constexpr double g = .055, dh = .343, fy = 2.385, y = .945, l = 2.175;
    route(city, "student entrance and yard", hall,
          {{{-39.14, -4.11}, g},
           {{-26.01, -4.11}, dh},
           {{-23.15, -7.35}, dh},
           {{-7.6, -7.35}, dh},
           {{5.8, -8.7}, dh}});
    route(city, "student half turn", hall,
          {{{-27.51, -4.11}, dh},
           {{-26.62, -4.11}, dh},
           {{-26.62, 2.15}, dh},
           {{-25.78, 3.42}, dh},
           {{-25.78, 9.42}, 2.445},
           {{-23.59, 9.42}, 2.445},
           {{-23.59, 2.33}, 4.544}});
    route(city, "under student landing", hall, {{{-25.98, 1.9}, dh}, {{-21.71, 1.9}, dh}});
    route(city, "side wing", theatre, {{{33.4, 18.22}, g}, {{21.17, 18.22}, .595}, {{11.66, 18.22}, fy}});
    for (double offset : {-5.1, 0., 5.1}) {
        route(city, "theatre steps", theatre, {{{31.37, -5.18 + offset}, g}, {{20.74, -5.18 + offset}, fy}});
    }
    route(city, "yue through court", yue,
          {{{36.51, 19.47}, g},
           {{19.62, 19.47}, y},
           {{10.77, 17.6}, y},
           {{-.63, 16.63}, y},
           {{-19.24, 16.63}, y},
           {{-36.79, 16.63}, g}});
    route(city, "waterford stair", yue,
          {{{-.63, 16.63}, y},
           {{-7.31, 10.24}, y},
           {{-10.4, 1.17}, y},
           {{-10.4, -6.36}, y},
           {{-10.4, -18.12}, 4.694},
           {{5.25, -18.12}, 4.694}});
    route(city, "under waterford terrace", yue,
          {{{5.25, -12.3}, y}, {{6.98, -18.12}, y}, {{-11.5, -18.12}, y}});
    route(city, "lanjiang east", lan, {{{36.77, .0}, g}, {{23.16, .0}, l}, {{.0, .0}, l}});
    route(city, "lanjiang two courts", lan, {{{0., 21.36}, l}, {{0., 0.}, l}, {{0., -21.36}, l}});
    route(city, "lanjiang north", lan, {{{0., 66.67}, .128}, {{0., 59.57}, l}});
    route(city, "shared square", lan,
          {{{-32.61, 68.13}, g}, {{-26., 67.71}, .128}, {{12.22, 66.47}, .128}, {{33.15, 65.6}, g}});
    route(city, "square to court", lan,
          {{{8.26, 73.16}, .128}, {{8.26, 66.24}, .128}, {{0., 66.55}, .128}, {{0., 59.57}, l}});
    route(city, "lanjiang south", lan, {{{0., -74.87}, g}, {{0., -59.57}, l}});
    constexpr Building mingyuan{-1920.345, 59.87, -.09729};
    route(city, "mingyuan outside stairs", mingyuan, {{{-7.75, -11.36}, g}, {{-7.75, -1.87}, 3.92}});
    constexpr Building houxue{-2341.66095, 697.12731, -.51495531};
    route(city, "Houxue turn to upper door", houxue,
          {{{6.15, -3.81}, g}, {{-5.42, -3.81}, 4.235}, {{-5.42, -1.52}, 4.235},
           {{5.42, -1.52}, 8.415}});
    wall(city, houxue, {-.73,-2.69}, 2.51);
    constexpr Building houxian{-3135.19718, 343.73106, 1.66188633};
    route(city, "Houxian covered stair", houxian,
          {{{9.3, -1.93}, g}, {{-9.16, -1.93}, 7.86}});
    wall(city, houxian, {0.,-3.45}, 3.96);
    constexpr Building pool{-2595.809,814.423,-1.7038};
    route(city, "pool foyer to court", pool, {{{0., -6.8},g},{{0., 1.36},g}});
    wall(city, pool, {-4.71,-1.4},g);
    // South is -z in Building::at. The two stand tunnels are at +/-39.25.
    constexpr Building oval{-2514.71,644.74,-.133};
    for (double offset : {-39.25,39.25}) {
        route(city, "west stand to garden", oval,
              {{{-45.2,offset},.126},{{-51.,offset},g},{{-61.5,offset},g},
               {{-69.35,offset},g},{{-91.45,offset},g},{{-118.,offset},g}});
    }
    route(city, "sculptures to open canopy", oval,
          {{{-69.35,-39.25},g},{{-69.35,16.15},g},{{-91.45,16.15},g},
           {{-104.,16.15},g},{{-127.,16.15},g},{{-132.5,16.15},g},
           {{-132.5,-39.25},g},{{-117.,-39.25},g}});
    route(city, "garden river walk", oval,
          {{{-118.,39.25},g},{{-164.,39.25},g},{{-164.,-39.25},g},{{-118.,-39.25},g}});
    route(city, "lab to pool", oval,
          {{{-130.,-111.},g},{{-130.,-115.},g},{{-97.,-115.},g},{{-96.,-129.},g},
           {{-94.,-130.},g},{{-96.,-157.},g},{{-103.,-157.},g}});
    wall(city, oval, {-106.,.0}, g);
    wall(city, oval, {-97.42,16.15}, 3.72);
    wall(city, oval, {-106.,16.15}, 7.56);
    constexpr Building world{0.,0.,0.};
    route(city, "north lake", world,
          {{{-2449.,-169.},g},{{-2421.,-166.},g},{{-2371.,-170.},g},{{-2344.,-178.},g},
           {{-2340.,-213.},g},{{-2333.,-241.},g},{{-2339.,-266.},g},{{-2413.,-281.},g},
           {{-2434.,-278.},g},{{-2445.,-217.},g},{{-2449.,-169.},g}});
    route(city, "north residence walk", world,
          {{{-2261.,-181.},g},{{-2181.,-179.},g},{{-2140.,-202.},g},{{-2140.,-216.},g},{{-2135.,-228.},g},{{-2135.,-248.},g},
           {{-2147.,-261.},g}});
    // Validate both directions of every new footway read by the game.
    // Independent checks above still cover the joins between separate paths.
    int surveyed = 0;
    for (const auto& road : city.roads) {
        bool selected = false;
        for (const char* prefix : {"garden-", "swim-", "ocean-", "lab-", "south-gates", "qinyuan-",
                                   "farm-", "station-", "lake-", "north-", "office-to-plots",
                                   "residence-", "steps-131630", "valley-gate", "lane-", "oval-apron-", "access-"})
            if (road.id.rfind(prefix, 0) == 0)
                selected = true;
        if (!selected || road.kind != "footway")
            continue;
        std::vector<Waypoint> aisle;
        for (auto p : road.points)
            aisle.push_back({{p.x, -p.z}, city.ground(p, g, .43).h});
        expect(aisle.size() >= 2, road.id.c_str(), "missing segment", {}, 0.);
        if (aisle.size() > 1) {
            const int before = failures;
            route(city, road.id.c_str(), world, std::move(aisle));
            if (failures > before)
                std::cerr << road.id << ": " << failures - before << " failed checks\n";
            ++surveyed;
        }
    }
    expect(surveyed >= 115, "new buildings", "missing path", {}, surveyed);
    wall(city, hall, {-28.46, 3.78}, dh);
    wall(city, theatre, {19.33, -5.18}, fy);
    wall(city, yue, {23.91, 15.77}, y);
    wall(city, yue, {25.72, -3.62}, g);
    wall(city, lan, {24.49, 4.47}, l);
    wall(city, lan, {-19.6, 17.8}, l);
    std::cout << "Landmarks: " << completed << " walks, " << checks << " checks, " << failures
              << " failures.\n";
    return failures ? 1 : 0;
}
