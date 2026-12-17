// Standalone, C++20. Uses the production City, movement solver and road data.
#include "CampusSim.h"
#include "Save/BankReturn.h"
#include "BikeFleet.h"
#include "Pathfinder.h"
#include <fstream>
#include <iterator>
#include <iostream>
#include <iomanip>
#include <set>
using namespace nl;

namespace {
int checks = 0, errors = 0;

void require(bool ok, const char* name, V p = {}) {
    ++checks;
    if (!ok && ++errors <= 24)
        std::cerr << "FAIL " << name << " near " << std::setprecision(10) << p.x << " " << p.z << "\n";
}

bool load(City& c, const char* path) {
    std::ifstream file(path, std::ios::binary);
    std::vector<std::uint8_t> b((std::istreambuf_iterator<char>(file)), {});
    return c.load(b.data(), b.size());
}

struct Span {
    V a, b;
    int kind;
};

void cross(const City& c, const std::vector<Span>& spans, int first) {
    int walkers = 0, cyclists = 0, drivers = 0, shuttles = 0, eyes = 0;
    if (first <= 0) {
        require(false, "rail batch missing");
        return;
    }
    for (int i = 0; i < int(spans.size()); ++i) {
        const auto& rail = spans[i];
        const auto& b = c.blocks[first + i];
        const V p = (rail.a + rail.b) * .5, u = (rail.b - rail.a).unit();
        const double width = rail.kind ? .112 : .093;
        require(b.outline.contains(p) && std::abs(b.top - (rail.kind ? 1.22 : 1.14)) < .001 &&
                    std::abs(b.bottom - (rail.kind ? -.17 : -.49)) < .001,
                "rail identity", p);
        require(c.blocked(p, .055, .287, 1.73) && c.blocked(p, .055, .99, 2.76),
                "pedestrian and vehicle collision", p);
        for (double sign : {-1., 1.}) {
            const auto n = u.cw() * sign;
            const Pose low{p - n * .8, .76}, high{p + n * .8, .76};
            require(c.cameraFraction(low, high) < .54, "camera blocked", p);
            ++eyes;
            if ((rail.b - rail.a).len() < 1.31)
                continue;
            for (int id : {-1, 1, 0, 2}) {
                if (rail.kind == 2 && (id == 0 || id == 2))
                    continue;
                Run sim(c);
                sim.enableRoam();
                const bool walk = id < 0;
                const double half = walk ? .287 : sim.cars[id].halfLength();
                const double pad = walk ? .287 : sim.cars[id].halfWidth();
                const V start = p + n * (half + .53);
                const auto floor = c.ground(start);
                if (floor.wet || std::abs(floor.h - .055) > .07 || c.blocked(start, .055, pad, 1.74))
                    continue;
                // The rear or front of a bus can already be embedded in an
                // unrelated tree even when the centre of the body is clear.
                bool fits = true;
                for (int j = -12; j <= 12 && fits; ++j) {
                    const auto probe = start + n * ((half - pad) * j / 12.);
                    fits = !c.blocked(probe, .055, pad + .008, id == 2 ? 2.76 : 1.74) && !c.ground(probe).wet;
                }
                if (!fits)
                    continue;
                const auto facing = (n * -1.).yaw();
                Commands cmd;
                cmd.throttle = 1.;
                cmd.sprint = true;
                cmd.view = facing;
                if (walk) {
                    sim.place(start, facing, .055);
                    ++walkers;
                } else {
                    sim.driving = id;
                    auto& v = sim.cars[id];
                    v.pose = {start, .055, facing};
                    v.speed = id == 1 ? 11. : id == 0 ? 31. : 19.;
                    v.vel = n * -v.speed;
                    if (id == 1)
                        ++cyclists;
                    else if (id == 0)
                        ++drivers;
                    else
                        ++shuttles;
                }
                sim.tick(.2, cmd);
                require((sim.focus().p - p).dot(n) > half + width - .14,
                        "swept body stayed on the approach side", p);
            }
        }
    }
    std::cout << "rails " << spans.size() << " cameras " << eyes << " walkers " << walkers << " scooters "
              << cyclists << " sedans " << drivers << " shuttles " << shuttles << "\n";
    require(walkers > 220 && cyclists > 210 && drivers > 120 && shuttles > 120, "approach samples");
}

// Park with the driver's left side against an intact rail. The station
// bank and east bridge have water behind it. The third rail has dry ground
// on both sides, so checking the exit's floor alone cannot pass this test.
void dismount(const City& c) {
    struct Approach {
        int id;
        Pose start;
        bool water;
    };

    const Approach places[] = {{0, {{-1157.36800, 409.83692}, .055, .3959274}, true},
                               {1, {{-1366.89627, 350.20265}, .055, -.1125718}, true},
                               {1, {{-2679.52489, 471.63454}, .055, 2.9965063}, false}};
    for (const auto& a : places) {
        Run sim(c);
        auto& v = sim.cars[a.id];
        v.pose = a.start;
        const auto side = right(a.start.ang);
        sim.place(a.start.p + side * (v.halfWidth() + .69), a.start.ang, a.start.h);
        if (!sim.interact(a.id)) {
            require(false, "board beside rail", a.start.p);
            continue;
        }
        for (int frame = 0; frame < 81; ++frame) {
            Commands cmd;
            cmd.brake = frame >= (a.id == 1 ? 41 : 28);
            cmd.throttle = cmd.brake ? 0. : 1.;
            sim.tick(1. / 60., cmd, .79);
        }
        const auto left = v.pose.p - side * (v.halfWidth() + .73) + front(v.pose.ang) * .28;
        require(std::abs(v.speed) < .1 && !v.sunk && c.ground(left).wet == a.water &&
                    c.cameraFraction({left, 1.105}, {v.pose.p, 1.105}, 0.) < 1.,
                "parked beside rail", v.pose.p);
        require(sim.interact() && sim.onFloor && !sim.inWater && (sim.player.p - v.pose.p).dot(side) > 0.,
                "dismount on dry side of rail", v.pose.p);
        require(sim.interact(a.id) && sim.driving == a.id, "board again without crossing rail", v.pose.p);
    }
}

void oldVehicles(const City& city) {
    const Pose poses[] = {{{-1160.5127871637224, 398.40171294887409}, .055, 3.118683470370339},
                          {{-2678.7033544699329, 475.28928758557527}, .055, -2.5907896155692067},
                          {{-2672.97998046875, 468.58601379394531}, .055, -1.3259148625712629},
                          {{-558.58218703351315, 962.76397161340935}, .055, .23332806606428469}};
    for (int row = 0; row < 4; ++row) {
        const int id = row % 3;
        Run sim(city);
        BikeFleet fleet;
        fleet.init(sim);
        sim.driving = id;
        auto& v = sim.cars[id];
        v.pose = poses[row];
        require(bankVehicle(sim, id), "relocate old vehicle overlapping rail", v.pose.p);
        const auto near = v.pose;
        require(!bankVehicle(sim, id) && (v.pose.p - near.p).len() < .001, "vehicle migration stable",
                v.pose.p);
        if (row != 3)
            require((v.pose.p - poses[row].p).len() < 6.0, "preserve location near the water", v.pose.p);
        for (int frame = 0; frame < 48; ++frame)
            sim.tick(1. / 60., {});
        require(!sim.inWater && !v.sunk && sim.driving == id && (v.pose.p - near.p).len() < .14,
                "old vehicle remains stationary", v.pose.p);
    }
}

void oldFootprints(const City& c, const City* old, const std::vector<Span>& spans) {
    int restored = 0;
    for (const auto& s : spans) {
        const V mid = (s.a + s.b) * .5, dir = (s.b - s.a).unit();
        for (double side : {-.22, 0., .22}) {
            const V at = mid + dir.cw() * side;
            const auto g = (old ? *old : c).ground(at);
            if (g.wet || std::abs(g.h - .055) > .11 || (old && old->blocked(at, g.h, .29, 1.76)))
                continue;
            Pose p{at, g.h, dir.yaw()};
            if (!c.blocked(at, g.h, .286, 1.73))
                continue;
            const bool fixed = bankReturn(c, p);
            require(fixed && (p.p - at).len() < 2.7 && !c.footing(p.p, p.h).wet && p.ang == dir.yaw() &&
                        !c.blocked(p.p, p.h, .286, 1.73),
                    "old footprint moves clear of new rail", at);
            if (fixed) {
                ++restored;
                const auto previous = p;
                require(!bankReturn(c, p) && (previous.p - p.p).size2() == 0., "stable repeat load", at);
            }
        }
    }
    require(restored > 360, "representative old checkpoints");
    std::cout << "legacy rail footprints " << restored << "\n";
}

void swim(const City& c, std::istream& sites) {
    V p, n;
    double r = 0.;
    int count = 0;
    while (sites >> p.x >> p.z >> n.x >> n.z >> r) {
        ++count;
        for (double dt : {.2, 1. / 30., 1. / 144.})
            for (double offset : {-.55, 0., .55}) {
                const auto site = p + n.cw() * offset;
                const auto water = site + n * 2.24, land = site - n * 2.07;
                Run sim(c);
                sim.place(water, (n * -1.).yaw(), -1.31);
                require(sim.inWater && !c.ground(land).wet, "access wet and dry sides", site);
                Commands cmd;
                cmd.throttle = 1.;
                cmd.view = (n * -1.).yaw();
                for (double t = 0.; t < 3.1 && (sim.player.p - site).dot(n) > -1.3; t += dt)
                    sim.tick(dt, cmd);
                require(!sim.inWater && sim.onFloor && (sim.player.p - site).dot(n) < -1.18, "return to shore",
                        site);
                cmd.view = n.yaw();
                for (double t = 0.; t < 3.2 && (sim.player.p - site).dot(n) < 2.16; t += dt)
                    sim.tick(dt, cmd);
                require(sim.inWater && (sim.player.p - site).dot(n) > 1.99, "return to water", site);
            }
    }
    require(count >= 14, "water access count");
    std::cout << "water entries and exits " << count * 18 << " at " << count << " landings\n";
}

void roads(const City& c, const City* before, const std::set<std::string>& ids, int railCount, int first) {
    const int end = first + railCount;
    int samples = 0, newHits = 0, wet = 0;
    for (const auto& road : c.roads)
        if (ids.contains(road.id)) {
            const bool walk = road.kind == "footway" || road.kind == "path" || road.kind == "steps";
            const double radius = walk ? .39 : 1.08;
            for (size_t i = 1; i < road.points.size(); ++i) {
                const auto a = road.points[i - 1], edges = road.points[i] - a;
                const int n = int(std::ceil(edges.len() / .17));
                for (int j = 0; j <= n; ++j) {
                    const auto p = a + edges * (double(j) / std::max(1, n));
                    if (before && before->blocked(p, .055, radius, 1.78))
                        continue;
                    ++samples;
                    bool obstructed = false;
                    if (c.blocked(p, .055, radius, 1.78))
                        for (int k = first; k < end; ++k) {
                            const auto& rim = c.blocks[k].outline;
                            if (rim.contains(p) || (rim.closest(p) - p).len() < radius)
                                obstructed = true;
                        }
                    if (obstructed) {
                        require(false, "new obstruction on crossing centreline", p);
                        ++newHits;
                    }
                    if (c.ground(p).wet) {
                        require(false, "wet deck", p);
                        ++wet;
                    }
                }
            }
        }
    require(samples >= 2000, "crossing samples");
    std::cout << "crossings " << ids.size() << " centreline probes " << samples << " new hits " << newHits
              << " wet " << wet << "\n";
}

// Follow the actual mission waypoints with the local rental clock running.
// A route which is clear on an empty map can be blocked by a bike that was
// ridden up to a railing and left across the promenade by its last customer.
void walkToPhoto(const City& city) {
    if (city.paths.empty() || city.paths.front().empty()) {
        require(false, "station exit");
        return;
    }
    Pathfinder nav(city);
    int samples = 0, arrived = 0;
    for (int gate : {1, 2})
        for (int hz : {30, 60, 144})
            for (double wait : {23.05, 26.4, 39., 61.}) {
                Run sim(city);
                BikeFleet bikes;
                bikes.init(sim);
                const auto& street = city.paths.front().back();
                sim.place(street.p, street.ang, street.h);
                const double dt = 1. / hz;
                for (int frame = 0; frame < hz * wait; ++frame)
                    bikes.tick(sim, dt, false);
                auto follow = [&](V goal) {
                    const auto path = nav.path(sim.player.p, goal, false, sim.player.h, .07, false);
                    if (path.size() < 2) {
                        require(false, "missing walking route", goal);
                        return false;
                    }
                    for (size_t i = 1; i < path.size(); ++i) {
                        const V delta = path[i] - path[i - 1];
                        // Independently check the returned polyline at much finer
                        // spacing than Pathfinder::trace, after collinear reduction.
                        const int n = std::max(1, int(std::ceil(delta.len() / .086)));
                        double h = sim.player.h;
                        for (int j = 0; j <= n; ++j) {
                            const V p = path[i - 1] + delta * (double(j) / n);
                            const auto floor = city.ground(p, h, .43);
                            ++samples;
                            if (floor.wet || std::abs(floor.h - h) > .425 ||
                                city.blocked(p, floor.h, .29, 1.73)) {
                                require(false, "blocked simplified walk segment", p);
                                return false;
                            }
                            h = floor.h;
                        }
                        V d = path[i] - sim.player.p;
                        const double limit = 2.8 + d.len() / 3.;
                        for (int step = 0; step < hz * limit && d.len() > .46; ++step) {
                            Commands input;
                            input.view = d.yaw();
                            input.throttle = clamp(d.len() / 1.13, .13, 1.);
                            input.sprint = true;
                            bikes.before(sim, input);
                            sim.tick(dt, input);
                            bikes.tick(sim, dt, false);
                            d = path[i] - sim.player.p;
                        }
                        if (d.len() > .53 || sim.inWater) {
                            require(false, "walk with shared rentals", sim.player.p);
                            return false;
                        }
                    }
                    return (sim.player.p - goal).len() < 3.25;
                };
                const bool ok = gate == 1 ? follow({-1344.17, 453.2}) && follow({-1351.07, 405.98}) &&
                                                follow({-1359., 365.})
                                          : follow({-1083.2, 165.8}) && follow({-1122.72, 139.88}) &&
                                                follow(V{-1122.72, 139.88} - right(.22649) * 15.);
                const bool done = ok && follow({-1527.34, 253.46});
                require(done, "freshman group photo", sim.player.p);
                if (done)
                    ++arrived;
            }
    std::cout << "group photo " << arrived << "/24, simplified route probes " << samples << "\n";
}

// Follow the narrow waterside path west from the small gate. The first local
// rental begins during this run and must leave the footway unobstructed.
void promenade(const City& city) {
    const auto it =
        std::find_if(city.roads.begin(), city.roads.end(), [](const Road& r) { return r.id == "1057158539"; });
    if (it == city.roads.end() || it->points.size() < 10) {
        require(false, "waterside road");
        return;
    }
    for (int hz : {30, 60, 144}) {
        Run sim(city);
        BikeFleet bikes;
        bikes.init(sim);
        sim.place(it->points.front(), 0., .055);
        bool clear = true;
        for (int i = 1; i <= 9 && clear; ++i) {
            auto d = it->points[i] - sim.player.p;
            const double limit = 2.8 + d.len() / 3.;
            for (int f = 0; f < hz * limit && d.len() > .46; ++f) {
                Commands input;
                input.view = d.yaw();
                input.throttle = clamp(d.len() / 1.13, .13, 1.);
                input.sprint = true;
                bikes.before(sim, input);
                sim.tick(1. / hz, input);
                bikes.tick(sim, 1. / hz, false);
                d = it->points[i] - sim.player.p;
            }
            clear = d.len() <= .53 && !sim.inWater;
        }
        require(clear, "promenade with rental traffic", sim.player.p);
    }
}
}

int main(int argc, char** argv) {
    if (argc < 3 || argc > 4)
        return 2;
    City city, before;
    if (!load(city, argv[1]) || (argc == 4 && !load(before, argv[3])))
        return 2;
    std::ifstream input(argv[2]);
    int count = 0, n = 0, first = 0, after = 0;
    if (!(input >> count >> n >> first >> after) || count < 1 || count > 4000 || n <= 0 || first <= 0 ||
        after < 0)
        return 2;
    if (size_t(first) + count + after + city.gates.size() * 2 != city.blocks.size())
        return 2;
    std::vector<Span> spans(count);
    std::set<std::string> ids;
    for (auto& s : spans)
        if (!(input >> s.a.x >> s.a.z >> s.b.x >> s.b.z >> s.kind))
            return 2;
    for (int j = 0; j < n; ++j) {
        std::string id;
        input >> id;
        ids.insert(id);
    }
    cross(city, spans, first);
    swim(city, input);
    roads(city, argc == 4 ? &before : nullptr, ids, count, first);
    dismount(city);
    oldVehicles(city);
    oldFootprints(city, argc == 4 ? &before : nullptr, spans);
    walkToPhoto(city);
    promenade(city);
    std::cout << checks << " checks, " << errors << " failures\n";
    return errors ? 1 : 0;
}
