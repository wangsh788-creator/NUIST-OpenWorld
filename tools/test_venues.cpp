// Offline production-map tests for the Wenchang crossings, public square
// and arena. Links the same locomotion, contact solver and navigator as UE.
#include "Pathfinder.h"
#include "drive_tunnel.h"
#include <fstream>
#include <iterator>
#include <iostream>
#include <set>
using namespace nl;

namespace {
int errors = 0, checks = 0;

void expect(bool ok, const char* tag) {
    ++checks;
    if (!ok && ++errors < 25)
        std::cerr << "FAIL " << tag << "\n";
}

bool follow(Run& r, V goal, double dt = 1. / 60., double tolerance = .32, double* lowest = nullptr,
            double* highest = nullptr) {
    double budget = (goal - r.player.p).len() / 1.26 + 3.2;
    for (double t = 0; t < budget; t += dt) {
        const auto d = goal - r.player.p;
        if (d.len() < tolerance)
            return true;
        Commands in;
        in.view = d.yaw();
        in.throttle = clamp(d.len() * .95, .17, 1.);
        in.sprint = true;
        r.tick(dt, in);
        if (lowest)
            *lowest = std::min(*lowest, r.player.h);
        if (highest)
            *highest = std::max(*highest, r.player.h);
    }
    if (errors < 25)
        std::cerr << "Stuck at " << r.player.p.x << "," << r.player.p.z << "," << r.player.h << " to " << goal.x
                  << "," << goal.z << "\n";
    return false;
}

void wenda(const City& city, const Pathfinder& nav) {
    if (city.cuts.size() != 4)
        return;
    const Cut& cut = city.cuts.front();
    expect(cut.avenue() && !cut.stairs() && !cut.bent(), "Wenda shares one walk and drive grade");
    const V start = cut.at(63., -1.35), west = cut.at(-64., -1.35);
    const auto entrance = city.ground(start, .055);
    expect(entrance.h < -4.5 && !entrance.wet, "Wende junction shares its lower approach grade");
    for (double offset : {-4.17, -1.85, 0., 1.85, 4.17}) {
        double h = entrance.h;
        for (double u = 63.; u >= -64.; u -= .137) {
            const V p = cut.at(u, offset);
            const auto f = city.ground(p, h);
            expect(f.h >= h - .0002 && f.h - h < .027, "no down ramp or step on the Wende to Mingde climb");
            expect(!city.blocked(p, f.h, 1.04, 2.81), "Wenda coach clearance");
            if (std::abs(u) < cut.end() - .01)
                expect(std::abs(f.h - cut.level(u) - .026) < .001, "contact matches Wenda profile");
            h = f.h;
        }
        expect(std::abs(h - .055) < .005, "Wenda meets the Mingde road");
    }
    auto street = [&](const char* name) -> const Road* {
        for (const auto& road : city.roads)
            if (road.id == name)
                return &road;
        return nullptr;
    };
    const auto* walk = street("wenda-north-walk");
    expect(walk && walk->kind == "footway" && walk->points.size() >= 5, "separate pedestrian fork");
    if (!walk)
        return;
    expect(cut.local(walk->points[3]).z < -cut.w, "fork on the right when heading to Mingde");
    for (int dir : {-1, 1}) {
        auto path = walk->points;
        path.insert(path.begin(), cut.at(61.12, -2.38));
        if (dir < 0)
            std::reverse(path.begin(), path.end());
        Run r(city);
        r.place(path.front(), 0., city.ground(path.front()).h);
        for (size_t i = 1; i < path.size(); ++i)
            expect(follow(r, path[i], 1. / 60., .21), "right branch passable on foot");
        expect(std::abs(r.player.h - city.ground(path.back()).h) < .08, "right branch meets both roads");
    }
    for (int mode = 0; mode < 4; ++mode) {
        const auto path = nav.path(start, west, mode != 0, entrance.h, .055, mode == 2, mode == 3);
        expect(path.size() > 1 && nav.length(path) < 145., "all travel modes use Wenda");
    }
    for (const auto* name : {"mingde-cedar-north", "mingde-cedar-south"}) {
        const auto* rd = street(name);
        expect(rd && rd->points.size() > 10, "cedar through lanes");
        if (!rd)
            continue;
        const V centre = rd->points[rd->points.size() / 2];
        const V island = (rd->points.front() + rd->points.back()) * .5;
        expect(city.blocked(island, .055, .33, 1.77) && city.blocked(island, 1.4, .33, 1.77),
               "stone island and cedar trunk carry collision");
        for (size_t i = 1; i < rd->points.size(); ++i) {
            const V p = rd->points[i - 1], d = (rd->points[i] - p).unit();
            for (double probe : {-1.94, 0., 1.94})
                expect(!city.blocked(p + d * probe, .055, 1.052, 2.81),
                       "both cedar lanes fit the full campus bus");
        }
        for (double dir : {-1., 1.}) {
            Run r(city);
            const auto d = (rd->points.back() - rd->points.front()).unit() * dir;
            r.place(centre - d * 12., d.yaw(), .055);
            expect(follow(r, centre + d * 12., 1. / 60., .31), "two-way foot passage around cedar");
        }
    }
}

void passages(const City& city, const Pathfinder& nav) {
    expect(city.cuts.size() == 4, "four grade separated crossings");
    if (city.cuts.size() != 4)
        return;
    const Cut& steps = city.cuts[2];
    const Cut& road = city.cuts[3];
    expect(steps.stairs() && road.bent(), "separate Wenchang facilities");
    for (auto& c : city.cuts) {
        const auto surface = city.ground(c.center, .055);
        const auto below = city.ground(c.center, -3.65);
        expect(surface.tunnel < 0 && surface.h > .02 && below.tunnel >= 0 && below.h < -3.32,
               "two floors above tunnel");
    }
    // A fence may cross a tunnel on a bearing deck, never in open air.
    for (const auto& c : city.cuts)
        for (const auto& fence : city.fences) {
            if ((fence.a - c.center).len() > 112.)
                continue;
            const V d = fence.b - fence.a;
            const int n = int(std::ceil(d.len() / .12));
            for (int i = 0; i <= n; ++i) {
                const auto q = c.local(fence.a + d * (double(i) / n));
                if (std::abs(q.z) > c.w + .07 || std::abs(q.x) >= c.end())
                    continue;
                if (std::abs(q.x) > c.half - .08 && errors < 4)
                    std::cerr << "floating rail " << int(&c - city.cuts.data()) << " s " << q.x << ", offset "
                              << q.z << "\n";
                expect(std::abs(q.x) < c.half - .08, "perimeter stays on bridge slab");
            }
        }
    int turns = 0;
    double steep = 0;
    int last = 0;
    for (double u = -road.end() + .05; u <= road.end() - .04; u += .185) {
        for (double side : {-3.48, -1.82, .0, 1.82, 3.48}) {
            const V p = road.at(u, side);
            const V v = road.local(p);
            expect(std::abs(v.x - u) < .033 && std::abs(v.z - side) < .016, "curved section inverse");
            const double h = road.level(u) + .026;
            const auto floor = city.ground(p, h);
            expect(floor.tunnel == 3 && std::abs(h - floor.h) < .014, "mesh matches S grade");
            expect(city.inCampusAt(p, h), "underpass remains in campus");
            if (std::abs(side) < 2.) {
                expect(!city.blocked(p, h, 1.075, 2.88), "two 3 m headroom lanes");
                expect(city.busFits(p, road.tangent(u).yaw(), h), "shuttle swept corners");
                expect(city.scooterFits(p, road.tangent(u).yaw(), h), "scooter swept corners");
            }
        }
        double k = turn(road.tangent(u + .22).yaw() - road.tangent(u - .22).yaw());
        if (std::abs(k) > .002) {
            int d = k > 0. ? 1 : -1;
            if (last && d != last)
                ++turns;
            last = d;
        }
        steep = std::max(steep, std::abs(road.level(u + .01) - road.level(u - .01)) / .02);
    }
    expect(turns >= 2 && steep < .19, "S curves and grade");
    for (const auto* cp : {&road, &steps}) {
        const auto& c = *cp;
        for (double dir : {-1., 1.})
            for (double s = -c.end() + .01; s < c.end(); s += .27) {
                const V p = c.at(s, dir * (c.stairs() ? .27 : 1.83));
                const double boom = c.stairs() ? 3.68 : 8.55;
                const Pose pivot{p, c.level(s) + .026 + (c.stairs() ? 1.29 : 1.9), 0.};
                const auto e =
                    city.tunnelEye(pivot, {p - c.tangent(s) * (dir * boom), pivot.h + boom * .19, 0.},
                                   int(cp - &city.cuts[0]));
                for (double u = .11; u <= 1.001; u += .11) {
                    V pos = p * (1. - u) + e.p * u;
                    const double h = mix(pivot.h, e.h, u);
                    const auto q = c.local(pos);
                    if (std::abs(q.z) > c.w)
                        continue;
                    const bool roof = std::abs(q.x) < c.half + .44;
                    const double floor = std::abs(q.x) < c.end() ? c.level(q.x) : .055;
                    expect(h > floor + .115 && (!roof || h < -.85),
                           "active camera clears both ceiling and grade");
                }
            }
    }
    for (double dir : {-1., 1.}) {
        int risers = 0;
        double h = .055;
        for (double s = -steps.end() - .05; s < steps.end() + .05; s += .035) {
            const V p = steps.at(s * dir, 1.35);
            const auto floor = city.ground(p, h);
            if (std::abs(floor.h - h) > .1)
                ++risers;
            expect(std::abs(floor.h - h) < .181, "no double steps");
            expect(!city.blocked(p, floor.h, .36, 1.88), "stairs and overhead clearance");
            h = floor.h;
        }
        expect(risers == 48, "24 steps at each end");
        for (double dt : {1. / 144., 1. / 60., .05, .2})
            for (double side : {-1.71, 0., 1.71}) {
                Run r(city);
                r.place(steps.at(-dir * (steps.end() + 1.84), side), (steps.tangent(0.) * dir).yaw());
                double low = 0;
                bool ok = follow(r, steps.at(dir * (steps.end() + 1.84), side), dt, .41, &low);
                expect(ok && low < -3.8 && std::abs(r.player.h - .055) < .09, "both stair flights on foot");
            }
        for (int id : {0, 1, 2, 4})
            for (double dt : {1. / 144., 1. / 60., .05, .2})
                for (double rain : {0., .99}) {
                    Run r(city);
                    r.driving = id;
                    auto& v = r.cars[id];
                    passage_test::begin(road, v, dir, .6, 4.2);
                    bool hit = false, arrived = false;
                    double low = 0., err = 0.;
                    for (double t = 0; t <= 31.; t += dt) {
                        Commands cmd;
                        passage_test::steer(road, v, dir, cmd);
                        r.tick(dt, cmd, rain);
                        const auto q = road.local(v.pose.p);
                        err = std::max(err, std::abs(q.z * dir - 1.83));
                        low = std::min(low, v.pose.h);
                        hit |= r.impact > .21 || r.busBoundary || r.bikeBoundary || r.stairBoundary ||
                               r.guardStop != -1;
                        if (q.x * dir > road.end() + 2.) {
                            arrived = true;
                            break;
                        }
                    }
                    if (!arrived || hit || err > 1.58) {
                        passage_test::diagnostic(road, v, id, dir);
                        std::cerr << "dt " << dt << " rain " << rain << " lateral " << err << " hit " << hit
                                  << "\n";
                    }
                    expect(!hit && arrived && err < 1.58 && low < -4.55, "S approach, both lanes, dry + rain");
                }
        for (int mode = 0; mode < 4; ++mode) {
            V a = road.at(-road.end() - 9.8), b = road.at(road.end() + 9.7);
            if (!mode)
                b = steps.at(steps.end() + 2.12);
            if (dir < 0.)
                std::swap(a, b);
            auto path = nav.path(a, b, mode != 0, .055, .055, mode == 2, mode == 3);
            double h0 = .055;
            int used = 0;
            for (size_t i = 1; i < path.size(); ++i) {
                int n = std::max(1, int(std::ceil((path[i] - path[i - 1]).len() / .32)));
                for (int j = 0; j < n; ++j) {
                    const V p = path[i - 1] + (path[i] - path[i - 1]) * (double(j) / n);
                    auto f = city.ground(p, h0, .434);
                    h0 = f.h;
                    if (f.tunnel >= 0)
                        used |= 1 << f.tunnel;
                }
            }
            std::cout << "Wenchang mode " << mode << ", direction " << dir << ", route " << nav.length(path)
                      << "m, cuts " << used << "\n";
            expect(path.size() > 1 && used == (mode ? 8 : 4) && nav.length(path) < 174.,
                   "route selects correct underpass");
        }
    }
    for (const auto& rd : city.roads)
        if (rd.id == "971606030") {
            for (size_t i = 1; i < rd.points.size(); ++i) {
                V a = rd.points[i - 1], d = rd.points[i] - a;
                if ((a - road.center).len() > 120.)
                    continue;
                for (double k = 0; k <= 1.; k += .003)
                    for (double offset : {-3.77, 0., 3.77}) {
                        V p = a + d * k + d.unit().cw() * offset;
                        auto f = city.ground(p, .055);
                        expect(f.tunnel < 0 && !f.wet && std::abs(f.h - .055) < .05, "continuous public road");
                    }
            }
        }
}

void valley(const City& city, const Pathfinder& nav) {
    const std::vector<V> path = {{-1886.98, 380.3}, {-1884.68, 405.14}, {-1879.04, 440.77}, {-1876.5, 457.7},
                                 {-1854.8, 458.4},  {-1820.8, 460.4},   {-1803.5, 491.8},   {-1797.69, 520.91}};
    const std::vector<V> walk = {{-1876.5, 457.7}, {-1874.7, 467.9}, {-1901.6, 490.6},
                                 {-1922.1, 495.6}, {-1954.7, 495.4}, {-1983.5, 511.2},
                                 {-2000.1, 517.1}, {-2036.5, 521.6}, {-2064.3, 527.7}};
    for (auto pts : {path, walk})
        for (int dir : {1, -1}) {
            if (dir < 0)
                std::reverse(pts.begin(), pts.end());
            Run r(city);
            r.place(pts.front(), 0);
            for (size_t i = 1; i < pts.size(); ++i)
                expect(follow(r, pts[i]), "Valley accessible in both directions");
            auto route = nav.path(pts.front(), pts.back(), false, .055, .055);
            expect(route.size() > 1 && nav.length(route) < 283., "valley map routing");
        }
    for (V p : {V{-1808, 434}, V{-1856, 489}, V{-1948, 523}, V{-2030, 555}, V{-2023, 487}, V{-1926., 474.}}) {
        expect(!city.inCampusAt(p, .055) && city.blocked(p, .055, .35, 1.81),
               "six separate external building masses");
    }
    expect(city.inCampusAt({-1884.68, 405.14}, .055) && !city.inCampusAt({-1876.5, 457.7}, .055),
           "street inside, plaza outside");
}

V arena(double x, double north) {
    const double a = 8.53 * 3.141592653589793 / 180.;
    return {-1331.74 + x * std::cos(a) - north * std::sin(a), -5.35 - x * std::sin(a) - north * std::cos(a)};
}

void sports(const City& city) {
    for (double x : {-14.49, -1.72, 0., 1.72, 14.49}) {
        int up = 0;
        double y = .055;
        for (double u = -95.; u < -47.; u += .034) {
            const V p = arena(x, u);
            auto f = city.ground(p, y);
            expect(!f.wet && !city.blocked(p, f.h, .36, 1.85), "clear plaza and open south doors");
            if (f.h > y + .1)
                ++up;
            expect(f.h - y < .17, "south rise");
            y = f.h;
        }
        expect(up == 27 && std::abs(y - 4.375) < .01, "full upper gallery");
    }
    for (double dt : {1. / 144., 1. / 60., .05, .2})
        for (int dir : {1, -1}) {
            std::vector<std::vector<V>> paths;
            for (double side : {-1., 1.}) {
                paths.push_back({arena(0, -109.), arena(0, -50.), arena(2.61 * side, -45.85),
                                 arena(2.61 * side, -23.), arena(0, -11.4), arena(2.61 * side, -1.),
                                 arena(2.61 * side, 8.4), arena(0., 15.3), arena(0., 71.5)});
                paths.push_back({arena(14.49 * side, -97.), arena(14.49 * side, -52.),
                                 arena(18.81 * side, -46.9), arena(18.81 * side, -33.19),
                                 arena(11.61 * side, -33.19), arena(8. * side, -25.), arena(0, -11.4)});
                paths.push_back({arena(41.7 * side, -23.), arena(31.9 * side, -23.), arena(31.9 * side, 11.7),
                                 arena(11.6 * side, 11.7), arena(4.32 * side, 8.27), arena(4.32 * side, 1.),
                                 arena(0, -11.4)});
                paths.push_back({arena(40.7 * side, 45.), arena(31.73 * side, 45.), arena(31.73 * side, 35.7),
                                 arena(0., 35.7), arena(0., 27.8)});
            }
            for (auto pts : paths) {
                if (dir < 0)
                    std::reverse(pts.begin(), pts.end());
                Run r(city);
                r.place(pts.front(), 0);
                double hi = 0.;
                for (size_t i = 1; i < pts.size(); ++i)
                    if (!follow(r, pts[i], dt, .148, nullptr, &hi)) {
                        expect(false, "arena circulation");
                        break;
                    }
                expect(r.player.h < .096, "traverse both halls");
                ++checks;
            }
        }
    for (double side : {-1., 1.}) {
        for (int j = 0; j < 6; ++j) {
            const double y = -11.4 + (j - 2.5) * 8.1;
            Run r(city);
            r.place(arena(14.1 * side, y), 0);
            double hi = 0.;
            expect(follow(r, arena(26.96 * side, y), 1. / 60., .21, nullptr, &hi) && hi > 5.76,
                   "seating aisle ascent");
            expect(follow(r, arena(14.1 * side, y)) && r.player.h < .09, "seating aisle descent");
        }
        expect(city.blocked(arena(side * 15., -11.4), .055, .31, 1.75), "stand contact");
        expect(city.blocked(arena(side * 36.6, -13.4), .055, .31, 1.75), "closed facade");
        expect(city.blocked(arena(0, -11.4 + side * 16.85), .055, .31, 1.75), "basket stanchion");
        expect(city.blocked(arena(side * 4.72, 45.), .055, .31, 1.75), "badminton net");
    }
}
}

int main() {
    std::ifstream in("Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(in)), {});
    City c;
    if (!c.load(data.data(), data.size()))
        return 2;
    Pathfinder nav(c);
    passages(c, nav);
    wenda(c, nav);
    valley(c, nav);
    sports(c);
    std::cout << checks << " checks, " << errors << " failures\n";
    return errors ? 1 : 0;
}
