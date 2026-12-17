// C++20, from repo root. Compile with City.cpp Pathfinder.cpp Movement.cpp BikeFleet.cpp.
#include "CampusBus.h"
#include "BikeFleet.h"
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>

using namespace nl;
using Clock = std::chrono::steady_clock;
using Event = CampusBus::Event;

static double ms(Clock::time_point begin) {
    return std::chrono::duration<double, std::milli>(Clock::now() - begin).count();
}

static int checks = 0, errors = 0;

static void check(bool pass, const char* message) {
    ++checks;
    if (!pass && ++errors <= 14)
        std::cerr << "FAILED " << message << "\n";
}

static bool same(Pose a, Pose b, double tolerance = 1.e-5) {
    return (a.p - b.p).len() < tolerance && std::abs(a.h - b.h) < tolerance &&
           std::abs(turn(a.ang - b.ang)) < tolerance;
}

static double margin(const Vehicle& a, V p) {
    const V d = p - a.pose.p, axis = front(a.pose.ang);
    const double axial = a.halfLength() - a.halfWidth();
    return (d - axis * clamp(axis.dot(d), -axial, axial)).len() - a.halfWidth();
}

static void physics(const City& city, const Run& sim, CampusBus& bus) {
    check(bus.restore({}), "start from zero");
    const int frames = int(std::ceil(120. * bus.period()));
    const double dt = bus.period() / frames;
    int dockings = 0, probes = 0;
    double distance = 0, top = 0, accel = 0, brake = 0, lateral = 0, steerRate = 0, wheelError = 0,
           minGap = 1.e8;
    V lastChecked{};
    for (int i = 0; i < frames; ++i) {
        const auto before = bus.vehicle();
        const int old = bus.currentStop();
        bus.tick(dt);
        const auto& car = bus.vehicle();
        const Pose p = car.pose;
        const double step = (p.p - before.pose.p).len();
        distance += step;
        top = std::max(top, car.speed);
        accel = std::max(accel, (car.speed - before.speed) / dt);
        brake = std::max(brake, (before.speed - car.speed) / dt);
        lateral = std::max(lateral, car.speed * std::abs(turn(p.ang - before.pose.ang)) / dt);
        steerRate = std::max(steerRate, std::abs(car.steer - before.steer) / dt);
        wheelError =
            std::max(wheelError, std::abs(std::abs(turn(car.spin - before.spin)) * car.radius() - step));
        check(car.type == Type::Shuttle && !car.air && !car.sunk && std::abs(car.roll) < .067 &&
                  std::abs(car.pitch) < .03,
              "stable body");
        check(std::abs(car.steer) < .61 / (1. + .048 * car.speed) + .001, "steering limit");
        check(std::abs(step / dt - (before.speed + car.speed) * .5) < .012, "position integrates speed");
        check(bus.doors() <= 0 || car.speed < .001, "no moving open door");
        if (bus.currentStop() >= 0) {
            const auto& stop = bus.stops[bus.currentStop()];
            check(same(stop.at, p) && car.speed < .001, "at designated halt");
            if (old < 0)
                ++dockings;
        }
        if ((p.p - lastChecked).len() < .045)
            continue;
        lastChecked = p.p;
        ++probes;
        const V f = front(p.ang), r = right(p.ang);
        const auto floor = city.ground(p.p, p.h, .43);
        check(floor.road >= 0 && !floor.wet && std::abs(floor.h - p.h) < .02 && city.busFits(p.p, p.ang, p.h),
              "on campus and paved");
        bool clear = true;
        for (int j = -8; j <= 8; ++j) {
            const V q = p.p + f * (j * .24);
            if (city.blocked(q, p.h, 1.065, 2.82) || city.ground(q, p.h).wet)
                clear = false;
            for (const auto& other : sim.cars) {
                if ((other.pose.p - q).size2() > 100.)
                    continue;
                minGap = std::min(minGap, margin(other, q) - car.halfWidth());
            }
        }
        for (int j = -6; j <= 6; ++j)
            for (double side : {-1., 1.}) {
                const V q = p.p + f * (j * car.halfLength() / 6.) + r * (side * car.halfWidth());
                const auto under = city.ground(q, p.h, .43);
                if (under.wet || std::abs(under.h - p.h) > .1 ||
                    city.blocked(q, p.h, .075, car.height() + .045))
                    clear = false;
            }
        check(clear, "no impact at sides, corners or swept capsule");
    }
    check(probes > 10000 && std::abs(distance - bus.length()) < .07, "full ring sampled");
    check(minGap > 1. && dockings >= int(bus.stops.size()) - 1, "all bays clear of initial fleet");
    check(top <= 8.56 && accel < 1.39 && brake < 1.73 && lateral < 1.5, "passenger acceleration limits");
    check(steerRate < 1.94 && wheelError < .0002, "steering rate and wheel continuity");
    check(same(bus.pose(), bus.stops.front().at), "seamless lap wrap");
    std::cout << "physics " << frames << " frames, " << probes << " independent clearance samples, min gap "
              << minGap << " m, peak " << top << " m/s, acceleration " << accel << " brake " << brake
              << " lateral " << lateral << " m/s^2, steer rate " << steerRate << " rad/s, wheel error "
              << wheelError * 1000 << " mm\n";
}

static void passengers(const City& city, const Run& sim, CampusBus& bus) {
    const int count = int(bus.stops.size());
    for (int i = 0; i < count; ++i) {
        const auto& stop = bus.stops[i];
        const int next = (i + 1) % count;
        Pose actor = stop.curb;
        check(bus.restore({stop.arrival}), "station restore");
        check(bus.currentStop() == i && bus.nextStop() == next && bus.eta(i) == 0, "station and destination");
        check(bus.nearStop(actor) == i && !city.blocked(actor.p, actor.h, .34, 1.76), "safe waiting point");
        for (const auto& parked : sim.cars)
            check(margin(parked, actor.p) > .45, "waiting point clear of parked cars");
        const Pose high{actor.p, actor.h + 2.};
        const Pose wrongSide{stop.at.p - right(stop.at.ang) * 1.65, actor.h};
        check(!bus.queue(high) && !bus.queue(wrongSide), "same floor and correct side");
        check(!bus.board(actor) && !bus.requestExit() && !bus.alight(actor), "closed doors and no rider");
        check(bus.queue(actor) && bus.waitTime() > .4, "join queue");
        bus.cancel();
        check(bus.state.waiting == -1 && bus.queue(actor), "cancel queue");
        const auto waiting = bus.state;
        auto away = bus.stops[next].curb;
        check(bus.advance(.1, away) == Event::LeftQueue && bus.state.waiting == -1, "walk away");
        check(bus.restore(waiting), "load waiting");
        check(bus.advance(20., actor, true) == Event::None && same(actor, stop.curb) &&
                  bus.state.phase == waiting.phase,
              "paused queue");
        check(bus.advance(.25, actor) == Event::None && !bus.state.aboard, "opening animation");
        check(bus.advance(.30, actor) == Event::Boarded && same(actor, bus.seat()) && bus.state.aboard,
              "auto board");
        check(!bus.board(stop.curb) && !bus.queue(stop.curb), "no duplicate board");
        check(bus.requestExit() && bus.state.exitStop == next, "reserve next station while docked");
        check(bus.advance(.1, actor) == Event::None && bus.state.aboard, "do not leave at pickup");
        bus.cancel();
        check(bus.state.aboard && !bus.state.requested && bus.state.exitStop == -1, "cancel only reservation");
        check(bus.alight(actor) && same(actor, stop.curb) && bus.board(actor), "manual alight and board");
        bus.advance(10., actor);
        check(!bus.alight(actor) && bus.currentStop() < 0 && bus.speed() > 0 && same(actor, bus.seat()),
              "cannot leave in motion");
        check(bus.requestExit() && bus.requestExit(), "reserve idempotently");
        const auto saved = bus.state;
        const auto position = bus.pose();
        check(bus.advance(200., actor, true) == Event::None && same(bus.pose(), position) &&
                  same(bus.seat(), actor),
              "pause in motion");
        bus.tick(100.);
        check(bus.restore(saved) && same(bus.pose(), position) && bus.state.exitStop == next, "load riding");
        const double t = bus.eta(next);
        check(t > 0. && bus.advance(t + .16, actor) == Event::None && bus.currentStop() == next,
              "arrive before opening");
        check(bus.advance(.49, actor) == Event::Alighted && same(actor, bus.stops[next].curb) &&
                  !bus.state.aboard,
              "actual drop-off");
        check(bus.restore({stop.arrival + CampusBus::dwell - .15}), "door closing");
        actor = stop.curb;
        check(!bus.board(actor) && bus.queue(actor) && bus.waitTime() > bus.period() - 7.,
              "missed closing bus");
        check(bus.advance(bus.waitTime() + .05, actor) == Event::Boarded && bus.currentStop() == i,
              "fast-forward queue");
        check(bus.requestExit() && bus.advance(2. * bus.period(), actor) == Event::Alighted &&
                  same(actor, bus.stops[next].curb),
              "skip long frame without missing stop");
    }
}

static void traffic(const Run& world, CampusBus& bus) {
    Run sim = world;
    const auto start = Clock::now();
    check(bus.restore({}), "traffic initial");
    for (int i = 0; i < 15000; ++i) {
        bus.tick(1. / 60., false, &sim);
        check(!bus.yielding(), "initial traffic does not impede service");
    }
    std::cout << "traffic 15000 updates with " << sim.cars.size() << " other vehicles in " << ms(start)
              << " ms\n";
    const auto curb = bus.stops[1].curb;
    for (int mode : {0, 1, 2, 3}) {
        sim = world;
        bus.restore({18.});
        const auto obstacle = bus.pose();
        bus.restore({});
        if (mode == 0)
            sim.player = obstacle;
        else {
            sim.cars[0].pose = obstacle;
            sim.cars[0].type = Type(mode - 1);
        }
        const auto pose = mode == 0 ? sim.player : sim.cars[0].pose;
        Pose waiting = curb;
        check(bus.queue(waiting), "queue before obstruction");
        double peakBrake = 0.;
        for (int i = 0; i < 4200; ++i) {
            const double speed = bus.speed();
            check(bus.advance(1. / 60., waiting, false, &sim) == Event::None, "no early board while delayed");
            peakBrake = std::max(peakBrake, 60. * (speed - bus.speed()));
            check(margin(bus.vehicle(), pose.p) > (mode == 0 ? .34 : sim.cars[0].halfLength()),
                  "keep safe distance");
        }
        check(bus.speed() < 1.e-6 && bus.yielding() && peakBrake < 4., "yield smoothly");
        const auto held = bus.state;
        check(bus.restore(held) && bus.yielding() && bus.speed() < .001, "restore yield");
        check(same(pose, mode == 0 ? sim.player : sim.cars[0].pose), "do not move the obstruction");
        sim = world;
        check(bus.advance(45., waiting, false, &sim) == Event::Boarded && bus.state.aboard,
              "resume and serve delayed passenger");
    }
    bus.restore({1.});
    Pose actor = bus.stops.front().curb;
    check(bus.board(actor), "blocked landing setup");
    sim.cars[0].pose = actor;
    sim.cars[0].type = Type::Scooter;
    check(bus.alight(actor, &sim) && margin(sim.cars[0], actor.p) > .39,
          "alternate drop-off beside blocked curb");
    // A passenger standing at the actual marker must never halt the service.
    for (int i = 0; i < int(bus.stops.size()); ++i) {
        sim = world;
        sim.player = bus.stops[i].curb;
        const double t0 = std::fmod(bus.stops[i].arrival + bus.period() - 8., bus.period());
        bus.restore({t0});
        check(bus.queue(sim.player), "live curb queue");
        check(bus.advance(8.8, sim.player, false, &sim) == Event::Boarded && bus.currentStop() == i,
              "live queue is clear of bus");
        check(bus.requestExit() &&
                  bus.advance(bus.eta(bus.nextStop()) + .8, sim.player, false, &sim) == Event::Alighted,
              "live passenger does not impede bus");
        check(same(sim.player, bus.stops[(i + 1) % int(bus.stops.size())].curb), "safe exit to actual player");
    }
    // Obstacles immediately after a bend and across the timetable seam
    // must be found along the curve even when the current tangent misses them.
    int curved = 0;
    for (double t = 0.; t < bus.period(); t += .8) {
        sim = world;
        bus.restore({t});
        if (std::abs(bus.vehicle().steer) < .27 || bus.speed() < 1.)
            continue;
        ++curved;
        sim.cars[0].pose = bus.pose();
        sim.cars[0].pose.ang += .53;
        sim.cars[0].type = Type::Sedan;
        bus.restore({std::fmod(t + bus.period() - 12., bus.period())});
        bus.tick(22., false, &sim);
        check(bus.speed() < .001 && bus.yielding(), "stopped before obstruction on a bend");
        bool clear = true;
        for (int j = -5; j <= 5; ++j) {
            const V pt = bus.pose().p + front(bus.pose().ang) * (j * 1.92 / 5.);
            if (margin(sim.cars[0], pt) < .99)
                clear = false;
        }
        check(clear, "vehicle corner clearance in bends");
    }
    check(curved > 12, "test bends around the route");
}

static void replay(CampusBus& bus) {
    const auto restore = bus.state;
    check(!bus.restore({-1.}) && !bus.restore({bus.period()}) && !bus.restore({0., 99}) &&
              !bus.restore({std::numeric_limits<double>::quiet_NaN()}) && !bus.restore({0., 0, true}) &&
              !bus.restore({0., -1, true, true, -1}) && !bus.restore({0., -1, false, true, 2}) &&
              !bus.restore({0., -1, false, false, -1, -1.}) &&
              !bus.restore({0., -1, false, false, -1, std::numeric_limits<double>::quiet_NaN()}),
          "reject malformed save");
    check(bus.state.phase == restore.phase, "atomic state validation");
    bus.tick(std::numeric_limits<double>::infinity());
    bus.tick(-3.);
    bus.tick(200., true);
    check(bus.state.phase == restore.phase, "non-finite, paused and negative time");
    check(bus.restore({0.}), "initial state");
    for (int hz : {12, 24, 30, 60, 90, 120, 144, 240}) {
        const double span = bus.period() * 2. + 20.305;
        const auto begin = Clock::now();
        bus.restore({});
        const int steps = int(span * hz);
        for (int i = 0; i < steps; ++i)
            bus.tick(1. / hz);
        bus.tick(span - double(steps) / hz);
        const double elapsed = ms(begin);
        const auto actual = bus.vehicle();
        bus.restore({20.305});
        check(same(actual.pose, bus.pose()) && std::abs(actual.speed - bus.speed()) < 1.e-6,
              "fixed-rate and direct-time agreement");
        if (hz == 240)
            std::cout << "replay " << steps << " updates in " << elapsed << " ms\n";
    }
}

int main() {
    std::ifstream in("Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
    City city;
    if (!city.load(bytes.data(), bytes.size()))
        return 2;
    Pathfinder nav(city);
    Run sim(city);
    BikeFleet fleet;
    fleet.init(sim);
    const auto cars = sim.cars;
    CampusBus bus;
    {
        const City absent;
        const Pathfinder disconnected(absent);
        Pose actor{};
        check(!bus.ready() && !bus.build(absent, disconnected) && !bus.ready() && bus.stops.empty() &&
                  bus.path.empty(),
              "fail closed when road geometry is missing");
        check(bus.advance(1., actor) == Event::None && !bus.restore({}) && !bus.queue(actor) &&
                  !bus.requestExit(),
              "inactive line cannot accept passengers");
    }
    const auto begin = Clock::now();
    if (!bus.build(city, nav)) {
        std::cerr << "No safe loop\n";
        return 3;
    }
    std::cout << std::fixed << std::setprecision(4) << "build " << ms(begin) << " ms, " << bus.length()
              << " m loop, " << bus.period() << " s, " << bus.stops.size() << " sites, " << cars.size()
              << " other vehicles\n";
    check(bus.stops.size() == 6 && bus.path.size() > 250 && (bus.path.front() - bus.path.back()).len() < 1.e-6,
          "closed map and stations");
    physics(city, sim, bus);
    passengers(city, sim, bus);
    traffic(sim, bus);
    replay(bus);
    sim.enableRoam();
    passengers(city, sim, bus);
    check(sim.cars.size() == cars.size() && sim.driving == -1, "separate from hand-driven vehicles");
    for (size_t i = 0; i < cars.size(); ++i)
        check(same(sim.cars[i].pose, cars[i].pose) && cars[i].type == sim.cars[i].type,
              "legacy vehicle identity");
    std::cout << checks << " checks, " << errors << " failures\n";
    return errors ? 1 : 0;
}
