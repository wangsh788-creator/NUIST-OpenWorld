// Native street, stairs, garden and camera regression on the shipped NL13 map.
// Link with City.cpp, Movement.cpp and Pathfinder.cpp, like test_lotus_walk.cpp.
#include "CampusFrames.h"
#include "Pathfinder.h"
#include "Save/MingdeReturn.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string_view>
#include <vector>

using namespace nl;

namespace {
using Path = std::vector<V>;
constexpr double grade = .055, base = .565, upper = 4.305, statue = -27.10;
const V metro{-1171.44, 464.81}, gazebo{-1998.249896, 139.599033};
// CampusInput redirects the Oufang label to this teaching-site west door.
const V oufang{-1953.008816, 135.617570};
int checks = 0, errors = 0, walks = 0, queries = 0;

struct Frame {
    V origin;
    double a;

    V at(double u, double d) const {
        double s = std::sin(a), c = std::cos(a);
        return {origin.x + c * u + s * d, origin.z - s * u + c * d};
    }
};

const Frame north{{-2006.195179718, 81.197202741}, std::atan2(8.27, 51.18)};
const Frame lawn{{-2031.30, 229.30}, std::atan2(1., -.165)};
const Frame hall{{-2030.68, 202.80}, std::atan2(82.07, -14.18)};

void expect(bool ok, V p, const char* message) {
    ++checks;
    if (!ok && ++errors <= 20)
        std::cerr << "FAIL " << message << " at " << p.x << ", " << p.z << '\n';
}

V label(const City& city, std::string_view name, V expected) {
    auto match = [&](const PointOfInterest& p) {
        return p.name == name;
    };
    expect(std::count_if(city.labels.begin(), city.labels.end(), match) == 1, expected,
           "missing or duplicate navigation label");
    const auto it = std::find_if(city.labels.begin(), city.labels.end(), match);
    if (it == city.labels.end())
        return expected;
    const V p = it->p;
    expect((p - expected).len() < .025, p, "label moved away from the landmark");
    const auto f = city.ground(p);
    expect(!f.wet && !city.blocked(p, f.h, .34, 1.84), p, "label in water or inside a solid");
    return p;
}

void append(Path& path, const Path& segment) {
    for (V p : segment)
        if (path.empty() || (p - path.back()).len() > .01)
            path.push_back(p);
}

void sweep(const City& city, const Path& path, double spacing, double radius) {
    if (path.empty())
        return;
    double h = city.ground(path.front(), upper).h;
    for (size_t j = 1; j < path.size(); ++j) {
        V delta = path[j] - path[j - 1];
        const int n = 1 + int(delta.len() / spacing);
        for (int i = 0; i <= n; ++i) {
            V p = path[j - 1] + delta * (double(i) / n);
            const auto f = city.ground(p, h, .43);
            expect(!f.wet, p, "route enters pond");
            expect(std::abs(f.h - h) <= .43, p, "ledge on walking route");
            expect(!city.blocked(p, f.h, radius, 1.76), p, "body intersects solid on walking route");
            h = f.h;
        }
    }
}

Path navigate(const City& city, const Pathfinder& nav, V a, V b, double limit) {
    ++queries;
    Path path = nav.path(a, b, false, city.ground(a, upper).h, city.ground(b, upper).h);
    expect(path.size() >= 2 && (path.front() - a).len() < .01 && (path.back() - b).len() < .07, b,
           "incomplete pedestrian navigation");
    expect(Pathfinder::length(path) < limit, b, "walking detour");
    sweep(city, path, .089, .287);
    return path;
}

void walk(const City& city, const Path& path, int hz, bool roam) {
    if (path.size() < 2) {
        expect(false, {}, "empty walk");
        return;
    }
    Run sim(city);
    if (roam)
        sim.enableRoam();
    // One placement for the entire trip. Keep inertia, height and mode on
    // both bridge crossings, at the pavilion and through the return trip.
    double routeHeight = city.ground(path.front(), upper).h;
    sim.place(path.front(), 0., routeHeight);
    for (size_t j = 1; j < path.size(); ++j) {
        const V destination = path[j];
        // An S8 trip can pass under a surface road at the same x,z.
        // Advance the expected floor along the route independently of Run.
        const V leg = destination - path[j - 1];
        const int probes = 1 + int(leg.len() / .084);
        for (int k = 1; k <= probes; ++k)
            routeHeight = city.ground(path[j - 1] + leg * (double(k) / probes), routeHeight, .43).h;
        int budget = hz * int(3. + (destination - sim.player.p).len() / 1.6);
        while (budget-- > 0) {
            V d = destination - sim.player.p;
            if (d.len() < .06)
                break;
            Commands cmd;
            cmd.throttle = clamp(d.len() * .57, .09, 1.);
            cmd.view = d.yaw();
            const V before = sim.player.p;
            sim.tick(1. / hz, cmd);
            expect(!sim.inWater && !sim.enteredWater, sim.player.p, "player fell in the pond");
            expect((sim.player.p - before).len() < .38, sim.player.p, "position jump on foot");
            expect(!city.blocked(sim.player.p, sim.player.h, .272, 1.73), sim.player.p,
                   "player passed through scenery");
        }
        for (int k = 0; k < hz / 4; ++k)
            sim.tick(1. / hz, {});
        if ((destination - sim.player.p).len() > .155 || std::abs(sim.player.h - routeHeight) > .021) {
            if (errors < 20)
                std::cerr << "Stopped short of " << destination.x << ", " << destination.z << " target height "
                          << routeHeight << " reached height " << sim.player.h << " at " << hz << " Hz\n";
            expect(false, sim.player.p, "continuous walk");
            return;
        }
    }
    ++walks;
}

void roundTrip(const City& city, Path path) {
    for (bool reverse : {false, true}) {
        if (reverse)
            std::reverse(path.begin(), path.end());
        sweep(city, path, .028, .34);
        for (int hz : {30, 60, 120})
            walk(city, path, hz, hz == 120);
    }
}

void stairs(const City& city, const Pathfinder& nav) {
    const V main = label(city, "北辰楼", north.at(0., 9.01));
    for (bool side : {false, true}) {
        const double u = side ? 29.65 : 0., edge = side ? 7.34 : 6.61, step = side ? .329 : .369;
        const double high = side ? .785 : .835, door = side ? 5.71 : 1.96;
        const int count = side ? 5 : 6;
        for (double offset : {-.83, 0., .83}) {
            const double x = u + offset;
            for (int j = 0; j < count; ++j) {
                const V p = north.at(x, edge - (j + .5) * step);
                const auto f = city.ground(p);
                const double target = grade + (high - grade) * (j + 1) / count;
                expect(std::abs(f.h - target) < .001, p, "individual Beichen riser");
                expect(!city.blocked(p, f.h, .34, 1.84), p, "stair headroom");
            }
            roundTrip(city, {north.at(x, 18.7), north.at(x, edge + .65), north.at(x, door)});
        }
        V closed = north.at(u, side ? 4.92 : 1.15);
        expect(city.blocked(closed, high, .3, 1.79), closed, "closed Beichen door");
        V at = north.at(u, door);
        expect(std::abs(city.ground(at).h - high) < .002, at, "door landing height");
        V street = north.at(u, 21.3);
        navigate(city, nav, street, at, 25.);
        navigate(city, nav, at, street, 25.);
        navigate(city, nav, metro, at, 1350.);
        navigate(city, nav, at, metro, 1350.);
    }
    for (double x : {-6.42, -3.45, 3.45, 6.42}) {
        const V post = north.at(x, 4.27);
        expect(city.blocked(post, .835, .29, 1.83), post, "main portico column");
        expect(city.cameraFraction({north.at(x, 5.83), 2.38}, {north.at(x, 2.76), 2.38}) < .49, post,
               "camera passed through portico column");
    }
    const Path portals = {north.at(0., 1.96), main, north.at(0., 18.72), north.at(29.65, 18.72),
                          north.at(29.65, 5.71)};
    roundTrip(city, portals);
}

void garden(const City& city) {
    auto p = [](double u, double d) {
        return lawn.at(u, d);
    };
    for (double u : {-5.62, -2.3, 0., 2.48, 5.63}) {
        expect(city.blocked(p(u, 0.), grade, .29, 1.84), p(u, 0.), "sign plinth");
        expect(city.blocked(p(u, 2.18), grade, .29, 1.84), p(u, 2.18), "flowerbed border");
    }
    for (double d : {.61, 1.37, 2.15, 3.86})
        expect(city.blocked(p(.02, d), grade, .29, 1.84), p(.02, d), "flower pots");
    for (double h : {grade, 1.57, 3.91, 4.59})
        expect(city.blocked(p(0., statue), h, .20, .43), p(0., statue), "bronze and base");
    // Faces and backs can be read from both sides. A ray continuing into
    // the actual plinth or the raised letters must stop at that object.
    for (double sign : {-1., 1.}) {
        const Pose eye{p(0., statue + 3.33 * sign), 1.70};
        expect(city.cameraFraction(eye, {p(0., statue + 1.18 * sign), .78}) > .99, eye.p,
               "stone tablet obscured");
        expect(city.cameraFraction(eye, {p(0., statue - 2. * sign), .72}) < .56, eye.p,
               "camera through statue base");
        const Pose viewer{p(0., 7.52 * sign), 1.70};
        expect(city.cameraFraction(viewer, {p(0., .57 * sign), .78}) > .99, viewer.p, "lawn sign obscured");
        expect(city.cameraFraction(viewer, {p(0., -2.61 * sign), .68}) < .78, viewer.p,
               "camera through lawn sign");
    }
    // Walk round the rounded flower border on both ends. The path behind
    // the sign continues up to the inscribed base and round the sculpture.
    const Path loop = {p(0., 12.10), p(0., 6.53), p(-6.92, 6.53), p(-6.92, -1.6), p(0., -1.6),
                       p(0., statue + 3.25), p(-2.65, statue + 3.25), p(-2.65, statue - 3.14),
                       p(0., statue - 3.14), p(2.65, statue - 3.14), p(2.65, statue + 3.25),
                       p(0., statue + 3.25), p(0., -1.6),
                       // Centre the return between the end of the sign
                       // (6.14 m) and the existing tree at 7.51 m.
                       p(6.67, -1.6), p(6.67, 6.53), p(0., 6.53), p(0., 12.10)};
    roundTrip(city, loop);
}

void landmarks(const City& city, const Pathfinder& nav) {
    for (V target :
         {label(city, "长望塔", {-2094.598, 120.075}), label(city, "藕舫园", {-1979.09826, 124.75231}),
          label(city, "文园社区", {-3045.08, 301.04}), label(city, "范仲淹像", lawn.at(0., statue + 3.25))}) {
        double limit = (target - metro).len() * 1.67;
        auto route = navigate(city, nav, metro, target, limit);
        append(route, navigate(city, nav, target, metro, limit));
        walk(city, route, 30, false);
    }
    int seen = 0;
    for (const auto& view : frames::views) {
        const std::string_view name = view.name;
        if (name != "范仲淹像" && name != "长望楼" && name != "长望塔" && name != "藕舫楼西门" &&
            name != "漏窗与秋池" && name != "沁园坡道" && name != "文园社区" && name != "北辰楼" &&
            name != "水亭望藕舫" && name != "隔池长望")
            continue;
        const V p = view.from;
        const auto f = city.ground(p);
        expect(!f.wet && !city.blocked(p, f.h, .319, 1.82), p, "postcard position");
        const Pose eye{p, view.eye};
        const double ahead = std::min(1., 2. / (view.target - p).len());
        expect(city.cameraFraction(
                   eye, {p + (view.target - p) * ahead, view.eye + (view.height - view.eye) * ahead}) > .99,
               p, "obstruction in front of camera");
        ++seen;
    }
    expect(seen == 10, {}, "landmark viewpoints not all present");
}

void mingdeShop(const City& city, const Pathfinder& nav) {
    const V former{-1860.68, 229.71}, entry = label(city, "德克士", {-1868.902, 208.203});
    const V yard{-1906., 193.27}, landing{-1857.69, 206.794}, garden{-1849.5, 241.5};
    const V shop{-1869.65, 202.25};
    const auto at = [&](double x, double v) {
        return shop + right(-.125) * x - front(-.125) * v;
    };
    for (double sign : {-1., 1.})
        expect(city.blocked(at(sign * 3.13, 3.55), grade, .22, 1.76), entry, "planter missing");
    expect(std::abs(city.footing(at(0., 3.8), grade, .43).h - .144) < .003, entry, "shop lower step");
    expect(std::abs(city.footing(at(0., 3.45), grade, .43).h - .229) < .003, entry, "shop threshold");
    roundTrip(city, {yard,
                     {-1895.405, 193.15},
                     {-1889.75, 192.439},
                     {-1880.361, 198.657},
                     {-1879.003, 209.472},
                     entry,
                     at(0., 3.80),
                     at(0., 3.45)});
    roundTrip(city, {entry,
                     landing,
                     {-1855.70, 216.10},
                     {-1854.8, 221.7},
                     {-1854.4, 224.2},
                     {-1851.8, 227.2},
                     {-1849., 235.5},
                     garden});
    roundTrip(city, {{-1869., 231.1}, former, {-1856., 231.5}, {-1852., 236.8}, garden});
    // Restore only a character or a parked / occupied vehicle that
    // intersects new scenery, then verify a second load leaves it alone.
    for (V p : {shop, at(0., -7.1), at(3.13, 3.55), at(5.82, 2.93), V{-1867.6, 190.2}, entry, former}) {
        Run sim(city);
        sim.place(p, -.125, grade);
        const bool blocked = city.blocked(p, grade, .286, 1.73);
        restoreMingdeStreet(sim, true);
        const Pose safe = sim.player;
        expect(!city.blocked(safe.p, safe.h, .286, 1.73) && !sim.inWater && sim.onFloor, p,
               "stranded old save");
        expect((safe.p - p).len() < (blocked ? 8. : .001) && std::abs(safe.ang + .125) < .001, p,
               "old save moved too far");
        restoreMingdeStreet(sim, true);
        expect((sim.player.p - safe.p).len() < .001, p, "repeat save moved player");
    }
    for (int id : {0, 1, 2})
        for (bool riding : {false, true}) {
            Run sim(city);
            sim.place(entry, -.125, grade);
            auto& car = sim.cars[id];
            car.pose = car.home = {shop, grade, -.125};
            car.speed = 4.;
            sim.driving = riding ? id : -1;
            const auto other = sim.cars[4].pose;
            restoreMingdeStreet(sim, true);
            const Pose near = car.pose;
            expect((near.p - shop).len() > 3. && (near.p - shop).len() < 28., shop,
                   "vehicle inside shop or too far away");
            expect((car.home.p - near.p).len() < .001 && car.speed == 0., near.p,
                   "invalid vehicle recovery point");
            expect(sim.driving == (riding ? id : -1) && (sim.cars[4].pose.p - other.p).len() < .001, near.p,
                   "vehicle selection");
            restoreMingdeStreet(sim, true);
            expect((car.pose.p - near.p).len() < .001, near.p, "repeat save moved vehicle");
        }
    // The local paths must connect to the rest of campus in both directions.
    for (V marker : {entry, label(city, "明德楼", {-1917., 189.})}) {
        navigate(city, nav, metro, marker, 1250.);
        navigate(city, nav, marker, metro, 1250.);
    }
    for (const auto stop : {yard, landing, garden, former}) {
        const double limit = (stop - entry).len() * 1.65 + 9.;
        const auto path = navigate(city, nav, stop, entry, limit);
        const auto back = navigate(city, nav, entry, stop, limit);
        walk(city, path, 60, true);
        walk(city, back, 30, false);
        std::cout << "To shop from " << stop.x << ", " << stop.z << ": " << Pathfinder::length(path)
                  << " m, return " << Pathfinder::length(back) << " m\n";
    }
}

void pondWalk(const City& city, const Pathfinder& nav) {
    const V lobby = label(city, "长望楼", hall.at(25.70, -5.2));
    const V door = hall.at(25.70, -17.94);
    expect(std::abs(city.ground(door).h - upper) < .001, door, "Changwang upper door");
    expect(std::abs(city.ground(lobby).h - base) < .001, lobby, "Changwang lobby");
    expect(std::abs(city.ground(gazebo).h - .202) < .001, gazebo, "pavilion floor");
    expect(std::abs(city.ground(oufang).h - 1.417) < .001, oufang, "Oufang west door");
    // Starting on the upper landing must work without descending manually.
    // Also start on the middle tread of each flight, away from a route node.
    auto thereAndBack = [&](V start, V goal, double limit, bool roam) {
        auto trip = navigate(city, nav, start, goal, limit);
        append(trip, navigate(city, nav, goal, start, limit));
        walk(city, trip, 60, roam);
    };
    thereAndBack(door, gazebo, 132., true);
    thereAndBack(door, oufang, 195., true);
    for (double side : {-1., 1.})
        thereAndBack(hall.at(25.70 + side * 5.86, -14.545), hall.at(25.70, 14.82), 46., false);
    // Cars, shuttles and scooters can approach the court, but must stop
    // outside the steps, even when the destination is off the centreline.
    for (int mode = 0; mode < 3; ++mode)
        for (double offset : {-4.35, 0., 4.35}) {
            const V street = hall.at(25.70 + offset, 14.82);
            const V target = offset == 0. ? door : hall.at(25.70 + offset, -.35);
            const auto route =
                nav.path(street, target, true, grade, city.ground(target).h, mode == 1, mode == 2);
            ++queries;
            expect(!route.empty() && (route.front() - street).len() < .01, street, "no vehicle approach");
            for (size_t i = 1; i < route.size(); ++i) {
                const V leg = route[i] - route[i - 1];
                const int n = 1 + int(leg.len() / .14);
                for (int k = 0; k <= n; ++k) {
                    const V p = route[i - 1] + leg * (double(k) / n);
                    expect(city.ground(p).h < .18, p, "motor route climbs the Changwang steps");
                }
            }
        }
    auto court = [&](double side) {
        const double end = 25.70 + side * 8.989;
        return Path{
            door, hall.at(25.70, -14.545), hall.at(end, -14.545), hall.at(end, -6.835), hall.at(25.70, -6.835),
            lobby};
    };
    Path itinerary = court(1.);
    append(itinerary, navigate(city, nav, lobby, gazebo, 103.));
    append(itinerary, navigate(city, nav, gazebo, oufang, 222.));
    auto across = navigate(city, nav, oufang, gazebo, 222.);
    append(itinerary, across);
    append(itinerary, navigate(city, nav, gazebo, lobby, 103.));
    auto returnFlight = court(-1.);
    std::reverse(returnFlight.begin(), returnFlight.end());
    append(itinerary, returnFlight);
    sweep(city, itinerary, .03, .287);
    for (int hz : {30, 60, 120})
        for (bool roam : {false, true})
            walk(city, itinerary, hz, roam);
    std::cout << "Changwang - pavilion - Oufang round trip: " << Pathfinder::length(itinerary) << " m, "
              << itinerary.size() << " waypoints\n";
}
}

int main(int argc, char** argv) {
    std::ifstream in(argc > 1 ? argv[1] : "Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(in)), {});
    City city;
    if (!city.load(data.data(), data.size()))
        return 2;
    const Pathfinder nav(city);
    stairs(city, nav);
    garden(city);
    landmarks(city, nav);
    mingdeShop(city, nav);
    pondWalk(city, nav);
    std::cout << "Central campus: " << queries << " navigation queries, " << walks << " continuous walks, "
              << checks << " checks, " << errors << " failures\n";
    return errors ? 1 : 0;
}
