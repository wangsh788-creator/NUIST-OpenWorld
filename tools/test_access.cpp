// Native map and collision regression suite. Runs without a rendering device.
#include "BikeFleet.h"
#include "Pathfinder.h"
#include <fstream>
#include <iostream>
#include "drive_tunnel.h"
#include <iterator>
using namespace nl;
static int checks = 0, errors = 0, where = 0;

static void check(bool good, const char* label) {
    ++checks;
    if (!good && ++errors < 40)
        std::cerr << "FAIL " << where << " " << label << "\n";
}

static void move(Run& r, double dt, double t, Commands cmd = {}) {
    for (; t > 1.e-6; t -= dt) {
        r.tick(std::min(dt, t), cmd);
        cmd.jump = false;
    }
}

static void metro(const City& c, int id, double dt, int lane, int dir) {
    using Pass = MetroPass;
    const auto& g = c.gates[id];
    where = id * 100 + dir * 10 + lane;
    const auto start = g.at(g.laneCenter(lane), dir * -1.73);
    Run r(c);
    auto& p = r.metro;
    r.place(start, (g.out * dir).yaw(), g.level);
    if (dir > 0) {
        p.board();
        p.site = g.station;
    }
    Commands go;
    go.sprint = true;
    go.throttle = 1;
    go.view = r.player.ang;
    check(c.gateAt(r.player) == id && std::abs(r.player.h - g.level) < .03, "reader");
    if (!g.allowed(lane, dir)) {
        check(p.tap(c, r.player) == Pass::WrongLane && !p.live(), "wrong lane");
        move(r, dt, 1.6, go);
        check(p.blocked && g.depth(r.player.p) * dir < -.3, "wrong direction blocked");
        return;
    }
    go.jump = true;
    move(r, dt, 1.6, go);
    go.jump = false;
    check(p.blocked && g.depth(r.player.p) * dir < -.35 && p.journeys == 0, "jump");
    move(r, dt, .8);
    p.balance = 0;
    check(p.tap(c, r.player) == Pass::Insufficient && !p.live(), "low balance");
    check(p.topUp() == 20 && p.balance == 20, "offline top up");
    check(p.tap(c, r.player) == Pass::Accepted, "tap");
    check(p.tap(c, r.player) == Pass::Busy && p.validFor(c, r.player), "double tap");
    move(r, dt, .26, go);
    check(p.phase == Pass::Checking && p.slide == 0 && !p.crossed, "checking");
    move(r, dt, .35, go);
    check(p.phase == Pass::Opening && p.slide > .1 && p.slide < .99 && !p.crossed && p.validFor(c, r.player),
          "opening");
    move(r, dt, .4, go);
    check(p.phase == Pass::Open && p.crossed && p.inside() == (dir < 0) && p.validFor(c, r.player), "crossing");
    check(p.event == (dir == 1 ? Pass::Exited : Pass::Entered), "event");
    check(p.balance == (dir == 1 ? 18 : 20), "one debit only on exit");
    check(dir < 0 ? (p.origin == g.station && p.site == g.station && p.journeys == 0)
                  : (p.origin == -1 && p.site == -1 && p.journeys == 1 && p.lastOrigin == 2 &&
                     p.lastExit == g.station),
          "trip");
    go.throttle = -1;
    move(r, dt, 1.2, go);
    check(g.depth(r.player.p) * dir >= -.00001 && p.journeys == (dir > 0) && p.inside() == (dir < 0),
          "reverse through same opening");
    go.throttle = 1;
    move(r, dt, .42, go);
    move(r, dt, .74);
    check(!p.live() && p.validFor(c, r.player), "re-closed");
    r.place(start, 0, g.level);
    p.board(dir > 0 ? 2 : -1);
    p.site = dir > 0 ? g.station : -1;
    check(p.tap(c, r.player) == Pass::Accepted, "timeout tap");
    move(r, dt, 7.23);
    check(!p.live() && p.inside() == (dir > 0) && p.event == Pass::Expired, "timeout");
    check(p.tap(c, r.player) == Pass::Accepted, "retry");
    go.throttle = -1;
    move(r, dt, .87, go);
    check(!p.live() && p.inside() == (dir > 0), "walk away");
    check(p.tap(c, r.player) == Pass::Away, "far tap");
    check(p.balance == (dir == 1 ? 18 : 20), "no debit for abandoned tap");
    for (int i = 0; i < 12; ++i)
        p.topUp();
    check(p.topUp() == 0 && p.balance == Pass::ceiling, "balance limit");
}

static void rails(const City& c) {
    double total = 0;
    int tests = 0;
    for (auto f : c.fences) {
        auto d = f.b - f.a;
        total += d.len();
        auto p = (f.a + f.b) * .5, n = d.unit().cw();
        check(c.nearFence(p, .22, .1) && c.fenceBetween(p - n, p + n, .1), "contact");
        check(!c.fenceBetween(p - n, p + n, -3.), "underground");
        if (d.len() < 3. || c.blocked(p - n, .05, .32, 1.8) || c.ground(p - n).wet ||
            c.ground(p - n).tunnel >= 0)
            continue;
        Run r(c);
        r.place(p - n, n.yaw());
        Commands cmd;
        cmd.throttle = 1;
        cmd.view = n.yaw();
        cmd.jump = true;
        cmd.sprint = true;
        move(r, .2, 1., cmd);
        check((r.player.p - p).dot(n) < -.38, "solid rail");
        ++tests;
    }
    std::cout << "rail " << c.fences.size() << " spans " << total << "m, " << tests << " sprints\n";
    check(total > 5500. && tests > 145, "physical fence coverage");
}

static void parking(const City& c) {
    Pathfinder pf(c);
    int pads = 0, routes = 0;
    double longest = 0.;
    for (int id = 0; id < int(c.guards.size()); ++id) {
        where = id;
        const auto& g = c.guards[id];
        if (g.internal())
            continue;
        ++pads;
        const V side = g.out.cw();
        // Check the entire rectangle against cylindrical obstacles. A thin
        // tree can fit between samples even when both parking centres are clear.
        double clearance = 1.e6;
        for (const auto& pole : c.poles)
            if (pole.top > .10 && pole.bottom < 2.03) {
                const auto delta = pole.p - g.bay;
                const double x = std::max(0., std::abs(delta.dot(side)) - 1.55);
                const double y = std::max(0., std::abs(delta.dot(g.out)) - 1.57);
                clearance = std::min(clearance, std::hypot(x, y) - pole.r);
            }
        check(clearance >= .50, "whole bay clear of tree trunks, lamps and guards");
        for (int i = -8; i <= 8; i++)
            for (int j = -8; j <= 8; j++) {
                const auto p = g.bay + g.out * (1.57 * j / 8.) + side * (1.55 * i / 8.);
                const auto z = c.ground(p);
                check(!z.wet && !z.track && z.tunnel < 0 && z.road < 0 && !z.platform &&
                          std::abs(z.h - .055) < .006 && !c.nearFence(p, .42, z.h) && c.inCampusAt(p, z.h) &&
                          !c.blocked(p, z.h, .36, 1.91),
                      "flat dry parking");
            }
        for (double pos : {0., -1., 1., -1.74, 1.74, 2.24}) {
            auto start = g.center - g.out * 3.15 + side * pos;
            if (c.ground(start).tunnel >= 0 || c.blocked(start, .055, .37, 1.76) ||
                !c.scooterFits(start, g.out.yaw(), .055))
                continue;
            auto path = pf.path(start, g.bay, true, .055, .055, false, true);
            ++routes;
            check(path.size() > 1, "parking route");
            if (path.size() < 2)
                continue;
            longest = std::max(longest, pf.length(path));
            check((path.back() - g.bay).len() < .08 && pf.length(path) < 79. &&
                      g.depth(path[1]) < g.depth(path.front()),
                  "park without driving out");
            for (size_t i = 1; i < path.size(); ++i) {
                const auto d = path[i] - path[i - 1];
                const auto dir = d.unit();
                bool valid = true;
                for (double l = 0.; l < d.len(); l += .14) {
                    const auto p = path[i - 1] + dir * l;
                    auto z = c.ground(p);
                    valid &= !z.wet && z.tunnel < 0 && !c.blocked(p, .055, .36, 1.81) &&
                             c.scooterFits(p, d.yaw(), .055);
                }
                check(valid, "swept parking path");
            }
        }
        Run r(c);
        BikeFleet f;
        f.init(r);
        for (int bike : {1, 4}) {
            auto& v = r.cars[bike];
            r.driving = bike;
            v.pose = {g.bay + side * (bike == 1 ? -.71 : .71), .055, g.out.yaw()};
            check(g.inBay(v.pose.p) && !c.blocked(v.pose.p, .055, .89, 1.8), "clear bay");
            check(r.interact() && !r.inWater && r.driving == -1, "park and walk");
            f.departed(r, bike);
            check(f.legal(r), "safe from towing");
        }
        check(!g.inBay(g.bay + side * 2.) && !g.inBay(g.bay + g.out * 1.8), "outside pad");
    }
    std::cout << "parking " << pads << " pairs " << routes << " routes up to " << longest << "m\n";
    check(pads == 18 && routes >= 104, "outer posts covered");
}

static void gate(const City& c, int id) {
    const auto& post = c.guards[id];
    where = id;
    check(c.checkpoint({post.stand, .05}) == id, "guard stand");
    check(c.checkpoint({post.center, .06}) == id, "post centre");
    std::cout << "post " << id << " gate " << post.gate << " offset " << post.across(post.stand) << " depth "
              << post.depth(post.stand);
    Run r(c);
    BikeFleet bikes;
    bikes.init(r);
    auto& v = r.cars[1];
    r.driving = 1;
    const V road = post.center;
    v.pose = {road - post.out * 4.67, .055, post.out.yaw()};
    v.home = v.pose;
    check(c.scooterFits(v.pose.p, v.pose.ang, v.pose.h), "legal starting lane");
    std::cout << " fits " << c.scooterFits(v.pose.p, v.pose.ang, v.pose.h) << " street "
              << !c.inCampusAt(post.center + post.out * 3.5, .05);
    Commands cmd;
    cmd.throttle = 1;
    cmd.sprint = true;
    const auto advance = [&](double seconds) {
        for (int n = 0; n < int(seconds * 60); ++n) {
            auto input = cmd;
            bikes.before(r, input);
            r.tick(1. / 60., input);
            bikes.tick(r, 1. / 60.);
        }
    };
    advance(2.);
    std::cout << " stopped " << post.depth(v.pose.p) << " by " << r.guardStop << "\n";
    check(!bikes.hasPermit(1) && bikes.hasPermit(4), "pass status");
    check(r.guardStop == id && post.depth(v.pose.p) < -2.95 && v.speed == 0, "inspect");
    if (!post.internal()) {
        check(!bikes.registerWalk(r, id) && !bikes.pushing(r), "no exit");
        check(!bikes.forceEntry(r, id, true), "no outbound private rush");
        cmd.throttle = -1;
        advance(1.4);
        check(post.depth(v.pose.p) < -4.3, "back away");
        auto& other = r.cars[4];
        other.pose = v.home;
        r.driving = 4;
        v.pose = {{-1341.8, 390.45}, .05, -.13};
        cmd.throttle = 1;
        advance(2.);
        check(r.guardStop == id && post.depth(other.pose.p) < -2.95, "shared no exit");
        check(!bikes.registerWalk(r, id) && !bikes.forceEntry(r, id, true), "no outbound shared rush");
        return;
    }
    check(bikes.registerWalk(r, id) && bikes.pushing(r), "push local");
    advance(4.25);
    std::cout << "old gate " << post.depth(v.pose.p) << " post " << r.escort << "\n";
    check(r.escort < 0 && !bikes.pushing(r) && post.depth(v.pose.p) > 2.95, "one time");
    cmd.throttle = -1;
    advance(4.);
    check(post.depth(v.pose.p) > 2.95 && r.guardStop == id, "return inspected");
}

static void trial(const City& c, int id, bool shared, bool force, double dt) {
    where = id;
    const auto& post = c.guards[id];
    Run r(c);
    BikeFleet bikes;
    bikes.init(r);
    check(bikes.startEntry(r, id, shared, false) == -1, "no story challenge");
    const int bike = bikes.startEntry(r, id, shared, true);
    check(bike >= 0, "clear approach");
    if (bike < 0)
        return;
    check(c.checkpoint(r.player) == id && !c.inCampusAt(r.focus().p, r.focus().h), "outside staging");
    if (shared) {
        check(std::string_view(bikes.interact(r, bike)) == "needScan", "scan needed");
        check(std::string_view(bikes.scan(r, bike, false)) == "scanned", "scan at handoff");
        check(std::string_view(bikes.scan(r, bike, true)) == "enter", "unlock at handoff");
    } else
        check(std::string_view(bikes.interact(r, bike)) == "enter", "private handoff");
    const auto advance = [&](double t, double throttle) {
        for (; t > 0.00001; t -= dt) {
            Commands cmd;
            cmd.throttle = throttle;
            bikes.before(r, cmd);
            r.tick(dt, cmd);
            bikes.tick(r, dt);
        }
    };
    advance(2., -1.);
    check(post.depth(r.focus().p) < 6.81, "cannot escape to road");
    advance(5., 1.);
    check(bikes.pushing(r) && r.guardStop == id && post.depth(r.focus().p) > 3.1, "needs inspection");
    check(!bikes.forceEntry(r, id, false), "story rejects rush");
    if (force)
        check(bikes.forceEntry(r, id, true) && !bikes.pushing(r), "sandbox launch");
    else
        check(bikes.registerWalk(r, id), "approve");
    check(!bikes.forceEntry(r, id, true) && !bikes.registerWalk(r, id), "no second approval");
    advance(force ? 2.3 : 3.5, force ? 0. : 1.);
    check(r.returnBike < 0 && !r.forcing && r.escort < 0 && !bikes.pushing(r) && r.breaches == int(force),
          "consume");
    check(c.scooterFits(r.focus().p, r.focus().ang, r.focus().h) && !bikes.hasPermit(1) &&
              post.depth(r.focus().p) < -.83,
          "inside after crossing");
    advance(4., -1.);
    check(!bikes.forceEntry(r, id, true) && post.depth(r.focus().p) < -.69 &&
              c.inCampusAt(r.focus().p, r.focus().h),
          "no outbound");
}

// Carry speed up to every external post from both ends of the vehicle.
// Include diagonal approaches on wet pavement and long rendered frames.
static void fastExit(const City& c) {
    Run initial(c);
    BikeFleet fleet;
    fleet.init(initial);
    int total = 0, blocked = 0;
    for (int id = 0; id < int(c.guards.size()); ++id) {
        const auto& g = c.guards[id];
        if (g.internal())
            continue;
        where = id;
        for (int bike : {1, 4})
            for (int sign : {1, -1}) {
                int attempts = 0, stops = 0;
                for (double angle : {0., -.48, .48})
                    for (double lateral : {0., -1.45, 1.45, -2.24, 2.24}) {
                        const auto base = g.center - g.out * 4.67 + g.out.cw() * lateral;
                        const auto z = c.ground(base);
                        const auto direction = front(g.out.yaw() + angle);
                        const double yaw = (direction * sign).yaw();
                        if (z.tunnel >= 0 || z.wet || z.track || std::abs(z.h) > .16 ||
                            !c.scooterFits(base, yaw, z.h) || c.blocked(base, z.h, .36, 1.81))
                            continue;
                        for (double dt : {.2, 1. / 60.})
                            for (double rain : {0., 1.}) {
                                Run r = initial;
                                BikeFleet bikes = fleet;
                                r.driving = bike;
                                if (bike != 1)
                                    bikes.scanned = bike;
                                auto& v = r.cars[bike];
                                v.pose = {base, z.h, yaw};
                                v.speed = sign > 0 ? 12.4 : -4.8;
                                v.vel = front(yaw) * v.speed;
                                bool stopped = false, contained = true;
                                for (int f = 0; f < static_cast<int>(1.4 / dt) + 1; ++f) {
                                    Commands cmd;
                                    cmd.throttle = sign;
                                    bikes.before(r, cmd);
                                    r.tick(dt, cmd, rain);
                                    bikes.tick(r, dt);
                                    contained &= c.scooterFits(v.pose.p, v.pose.ang, v.pose.h) &&
                                                 !bikes.canRush(r, id, true) && !bikes.canRegister(r, id) &&
                                                 !r.breaches;
                                    stopped |= r.guardStop == id && v.speed == 0.;
                                }
                                check(contained, "no exit at speed, reversing or at an angle");
                                if (!stopped)
                                    check(std::abs(g.across(v.pose.p)) > g.width && g.depth(v.pose.p) < 0.,
                                          "uninspected approach ends outside the driveway on the campus side");
                                ++attempts;
                                if (stopped)
                                    ++stops;
                            }
                    }
                check(attempts >= 4 && stops >= 4, "each post stops both bikes in both gears");
                total += attempts;
                blocked += stops;
            }
    }
    std::cout << "outbound approaches " << total << ", stopped by guard " << blocked << "\n";
}

static void sightlines(const City& c, int id) {
    const auto& post = c.guards[id];
    where = id;
    for (double angle : {-2.9, -2., -1., -.3, 0., .4, 1., 2., 2.95}) {
        const V f = c.inspectionAxis(post, post.stand + front(angle) * 2.4);
        const auto camera = post.stand + f * 2.57 - f.cw() * .512;
        const auto dir = (camera - post.stand).unit();
        check(std::abs(f.len() - 1.) < 1e-6 &&
                  c.cameraFraction({post.stand + dir * .48, 1.35}, {camera, 1.53}) >= .99,
              "clear camera");
    }
}

static void oldGate(const City& c, bool shared, bool roam, double dt, int side) {
    where = 17;
    Run r(c);
    BikeFleet bikes;
    bikes.init(r);
    if (roam)
        r.enableRoam();
    const int id = shared ? 4 : 1;
    r.driving = id;
    auto& v = r.cars[id];
    const V out = right(-.129).cw() * side;
    v.pose = {City::oldArch - out * 5., .055, out.yaw()};
    for (double t = 0; t < 4.4; t += dt) {
        check(c.checkpoint(v.pose) < 0, "unattended arch");
        Commands cmd;
        cmd.throttle = 1.;
        bikes.before(r, cmd);
        r.tick(dt, cmd);
        bikes.tick(r, dt);
        if ((v.pose.p - City::oldArch).dot(out) > 4.6)
            break;
    }
    check((v.pose.p - City::oldArch).dot(out) > 4.5 && r.escort < 0 && r.guardStop < 0 && !r.forcing &&
              r.breaches == 0,
          "both directions pass without a prompt");
    check(bikes.hasPermit(id) == shared, "permit is intrinsic");
}

static void offsetTap(const City& c, int id, double dt, int lane, int dir) {
    where = id;
    const auto& g = c.gates[id];
    if (!g.allowed(lane, dir))
        return;
    for (double sign : {-1., 1.}) {
        Run r(c);
        auto& p = r.metro;
        const auto start = g.at(g.laneCenter(lane) + sign * (g.halfWidth(lane) - .01), dir * -1.94);
        r.place(start, (g.out * dir).yaw(), g.level);
        if (dir == 1) {
            p.board();
            p.site = g.station;
        }
        check(p.tap(c, r.player) == MetroPass::Accepted, "off-centre approach");
        Commands cmd;
        cmd.view = r.player.ang;
        cmd.throttle = 1;
        cmd.sprint = true;
        move(r, dt, 1.35, cmd);
        check(p.inside() == (dir < 0) && p.balance == (dir == 1 ? 18 : 20) && g.depth(r.player.p) * dir > .35,
              "alignment allows crossing");
    }
}

static void interrupted(const City& c, int id, bool shared) {
    const auto& post = c.guards[id];
    where = id;
    Run r(c);
    BikeFleet bikes;
    bikes.init(r);
    const auto old = r.cars;
    const int v = bikes.startEntry(r, id, shared, true);
    if (!bikes.valid(v)) {
        check(false, "drill ready");
        return;
    }
    if (shared) {
        bikes.interact(r, v);
        bikes.scan(r, v, false);
        bikes.scan(r, v, true);
    } else
        bikes.interact(r, v);
    check(r.driving == v && bikes.forceEntry(r, id, true), "challenge at handoff");
    const auto run = [&](int n, bool brake) {
        for (int i = 0; i < n; ++i) {
            Commands cmd;
            cmd.brake = brake;
            bikes.before(r, cmd);
            r.tick(.1, cmd);
            bikes.tick(r, .1);
        }
    };
    run(60, true);
    check(r.escort < 0 && !r.forcing && !r.breaches && post.depth(r.focus().p) > 0 && bikes.pushing(r),
          "braked rush times out safely");
    check(bikes.forceEntry(r, id, true), "new attempt");
    run(6, false);
    r.restoreVehicle();
    check(r.escort < 0 && !r.forcing && r.returnBike == v && bikes.pushing(r) && post.depth(r.focus().p) > 4.6,
          "reset cancels pass");
    check(r.interact(), "leave temporary delivery");
    bikes.tick(r, .1);
    check(r.driving < 0 && !r.breaches && r.returnBike == -1 && r.escort < 0 && bikes.scanned < 0 &&
              (old[v].pose.p - r.cars[v].pose.p).size2() < 1.e-9,
          "no extra bike");
}

static void underpasses(const City& c) {
    int tests = 0;
    for (const auto& cut : c.cuts) {
        for (int sign : {-1, 1})
            for (int id : {1, 4})
                for (double dt : {.2, 1. / 60., 1. / 144.}) {
                    where = ++tests;
                    const V heading = right(cut.angle) * sign;
                    if (cut.stairs()) {
                        check(passage_test::stairsRefuse(c, cut, id, sign),
                              "stop and reverse at pedestrian steps");
                        continue;
                    }
                    const double limit = cut.half + cut.slope + 1.25;
                    Run r(c);
                    BikeFleet bikes;
                    bikes.init(r);
                    r.driving = id;
                    auto& v = r.cars[id];
                    passage_test::begin(cut, v, sign, .47);
                    if (id != 1)
                        bikes.scanned = id;
                    bool stopped = false, inside = true, passed = false;
                    double low = 1.;
                    for (int i = 0; i * dt < 28.; ++i) {
                        Commands cmd;
                        cmd.throttle = v.speed < 7. ? 1. : .06;
                        passage_test::steer(cut, v, sign, cmd);
                        bikes.before(r, cmd);
                        r.tick(dt, cmd);
                        bikes.tick(r, dt);
                        stopped |= r.bikeBoundary || r.guardStop >= 0;
                        inside &= c.scooterFits(v.pose.p, v.pose.ang, v.pose.h);
                        low = std::min(low, v.pose.h);
                        if (passage_test::station(cut, v, sign) > limit - .4) {
                            passed = true;
                            break;
                        }
                    }
                    if (stopped || !inside || !passed)
                        passage_test::diagnostic(cut, v, id, sign);
                    check(!stopped && inside && passed && low < -cut.depth + .34,
                          "ride through without a surface checkpoint");
                    check(!c.scooterFits(cut.center, heading.yaw(), .055), "no public road riding over tunnel");
                }
    }
    std::cout << "tunnel rides " << tests << "\n";
}

int main() {
    std::ifstream in("Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(in)), {});
    City c;
    if (!c.load(data.data(), data.size()))
        return 2;
    check(c.gates.size() == 4 && c.guards.size() == 18, "map counts");
    check(City::currentPost(17) < 0 && City::currentPost(18) == City::valleyPost, "archive key migration");
    for (int i = 0; i < int(c.guards.size()); ++i) {
        check(City::currentPost(City::savedPost(i)) == i, "saved external post");
        check((City::oldArch - c.guards[i].stand).len() > 32. && !c.guards[i].internal(),
              "no officer at the arch");
    }
    rails(c);
    underpasses(c);
    parking(c);
    fastExit(c);
    for (int i = 0; i < int(c.guards.size()); ++i) {
        gate(c, i);
        sightlines(c, i);
        if (!c.guards[i].internal())
            for (bool shared : {false, true})
                interrupted(c, i, shared);
    }
    for (int side : {1, -1})
        for (bool shared : {false, true})
            for (bool force : {false, true})
                for (double dt : {.2, 1. / 60., 1. / 144.})
                    oldGate(c, shared, force, dt, side);
    for (int i = 0; i < int(c.guards.size()); ++i)
        if (!c.guards[i].internal())
            for (bool shared : {false, true})
                for (bool force : {false, true})
                    for (double dt : {.2, 1. / 60})
                        trial(c, i, shared, force, dt);
    for (double dt : {.2, 1. / 30, 1. / 60, 1. / 144})
        for (int id = 0; id < int(c.gates.size()); ++id)
            for (int lane : {0, 1, -1})
                for (int dir : {1, -1}) {
                    metro(c, id, dt, lane, dir);
                    offsetTap(c, id, dt, lane, dir);
                }
    std::cout << checks << " checks, " << errors << " failures\n";
    return errors ? 1 : 0;
}
