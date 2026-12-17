// C++20, compile with City.cpp and Movement.cpp. Run from repository root.
#include "TrackTrial.h"
#include <fstream>
#include <iostream>
#include <iomanip>
#include <iterator>
using namespace nl;
using Lap = TrackTrial;
using Event = Lap::Event;
static int checks = 0, errors = 0;

static void check(bool pass, const char* name) {
    ++checks;
    if (!pass && ++errors < 14)
        std::cerr << "FAILED " << name << "\n";
}

static double difference(double a, double b) {
    return std::abs(std::remainder(a - b, Lap::length));
}

static void course(const City& city) {
    int samples = 0, blocked = 0, paint = 0;
    for (int i = 0; i < 8; ++i)
        for (int j = 0; j < 1024; ++j) {
            const double r = 36.5 + 1.22 * (i + .5), s = Lap::length * j / 1024.;
            const Pose at = Lap::at(s, r);
            const auto sample = Lap::locate(at.p);
            check(difference(s, sample.along) < 1.e-7 && std::abs(r - sample.radius) < 1.e-7,
                  "inverse track coordinates");
            check(Lap::onTrack(at), "eight lane centres");
            const auto floor = city.ground(at.p);
            ++samples;
            if (floor.track)
                ++paint;
            if (city.blocked(at.p, floor.h, .34, 1.76) || floor.wet)
                ++blocked;
        }
    std::cout << "Track samples " << samples << ", on paint " << paint << ", blocked " << blocked << "\n";
    check(blocked == 0 && paint == samples, "clear painted walking path");
    check(!Lap::onTrack({Lap::origin, .126}) && !Lap::onTrack(Lap::at(110., 36.49)) &&
              !Lap::onTrack(Lap::at(210., 46.27)),
          "infield and apron");
    for (double s : {0., Lap::straight, Lap::straight + Lap::bend, Lap::length - .0001}) {
        check(Lap::onTrack(Lap::at(s, Lap::inner)) && Lap::onTrack(Lap::at(s, Lap::outer)),
              "lane paint bounds");
    }
}

static double scripted(Lap& lap, double start, int sign, int hz, double pace, double base, bool changeLane) {
    const auto pose = [&](double seconds) {
        const double s = seconds * pace;
        const double radius = base + (changeLane ? 4.4 * std::sin(3. * tau * s / Lap::length) : 0.);
        return Lap::at(start + sign * s, radius);
    };
    const auto initial = pose(0.);
    check(lap.start(initial) && !lap.start(initial), "only one active lap");
    const double dt = 1. / hz;
    int directions = 0, splits = 0, finishes = 0;
    for (int i = 1; i <= (Lap::length / pace + 1.) * hz && lap.active(); ++i) {
        const auto p = pose(i * dt);
        const Event e = lap.tick(p, dt);
        if (e == Event::Direction)
            ++directions;
        if (e == Event::Split)
            ++splits;
        if (e == Event::Finish)
            ++finishes;
        if (i % 139 == 0) {
            const double elapsed = lap.elapsed;
            check(lap.tick(p, 19., true) == Event::None && elapsed == lap.elapsed, "menu timing freeze");
        }
    }
    check(directions == 1 && splits == 3 && finishes == 1, "exact event sequence");
    check(lap.direction == sign && lap.last == Event::Finish && lap.progress == 1. && lap.completed == 4,
          "direction and finish");
    check(std::abs(lap.elapsed - Lap::length / pace) < 1.e-6, "sub-frame timing");
    check((lap.startLine(base).p - initial.p).len() < 1.e-6, "original start after crossing seam");
    for (double t : lap.splits)
        check(std::abs(t - lap.elapsed * .25) < 1.e-6, "individual split");
    check(lap.tick(initial, 1.) == Event::None && !lap.active() && lap.displayLeft > 0., "finish once");
    return lap.elapsed;
}

static void directions() {
    for (int i = 0; i < 8; ++i)
        for (int sign : {-1, 1})
            for (int hz : {12, 30, 60, 144}) {
                Lap lap;
                const double radius = Lap::inner + Lap::width * (i + .5);
                const double time = scripted(lap, 49.71 * i + .011, sign, hz, 5.71, radius, false);
                check(lap.record && lap.best == time, "first personal best");
                scripted(lap, Lap::length - .021, -sign, hz, 4.73, 41.38, true);
                check(!lap.record && lap.best == time, "slower finish preserves best");
            }
    Lap lap;
    check(lap.restoreBest(111.45), "load previous best");
    scripted(lap, 0., 1, 60, 6.13, 41.38, true);
    check(lap.best == lap.elapsed && lap.record, "faster lap takes record");
    Lap copy;
    check(copy.restoreBest(lap.best) && copy.best == lap.best && !copy.active(), "save only best");
    check(!copy.restoreBest(-1.) && !copy.restoreBest(12.) &&
              !copy.restoreBest(std::numeric_limits<double>::quiet_NaN()) &&
              !copy.restoreBest(std::numeric_limits<double>::infinity()) && copy.best == lap.best,
          "reject invalid times");
    check(copy.restoreBest(0.) && !copy.best, "clear best");
}

static void shortcuts() {
    Lap lap;
    const Pose p = Lap::at(31.), q = Lap::at(31.23);
    check(!lap.start({Lap::origin, .126}) && !lap.start({p.p, 5.}), "reject off-course and flying start");
    lap.restoreBest(99.);
    check(lap.start(p) && lap.tick(q, .05) == Event::Direction, "initial step");
    for (int i = 0; i < 200; ++i) {
        lap.tick(p, .05);
        lap.tick(q, .05);
    }
    check(lap.active() && lap.completed == 0 && lap.progress < .001 && lap.direction == 1,
          "oscillation cannot earn progress");
    for (int i = 0; i < 8 && lap.active(); ++i)
        lap.tick(Lap::at(31. - i * .22), .05);
    check(lap.last == Event::Reverse && !lap.active(), "turnback forfeits lap");
    check(lap.start(p) && lap.tick(Lap::at(31., 36.41), .12) == Event::LeftTrack, "cuts inside");
    check(lap.start(Lap::at(31., 46.2)) && lap.tick(Lap::at(31., 46.31), .05) == Event::LeftTrack,
          "runs outside");
    check(lap.start(p) && lap.tick(Lap::at(231.), .1) == Event::Teleport, "warp across infield");
    check(lap.start(p) && lap.tick(Lap::at(38.), 60.) == Event::Teleport, "slow frame cannot hide warp");
    check(lap.start(p) && lap.tick(q, .05, false, true, true) == Event::Teleport, "explicit short teleport");
    check(lap.start(p) && lap.tick(q, 100., true) == Event::Teleport, "menu warp");
    check(lap.start(p) && lap.tick(q, 0.) == Event::Teleport, "movement without time");
    check(lap.start(p) && lap.tick(q, .05, false, false) == Event::Interrupted, "vehicle or flight");
    check(lap.start(p) && lap.tick({p.p, 6.}, .04) == Event::LeftTrack, "wrong height");
    check(lap.start(p) && lap.tick(p, -.1) == Event::Interrupted, "bad clock");
    check(lap.start(p) && lap.tick({{std::numeric_limits<double>::quiet_NaN(), 0}, .16}, .1) == Event::Teleport,
          "bad position");
    check(lap.start(p) && lap.cancel() == Event::Cancel && lap.cancel() == Event::None, "manual stop once");
    lap.start(p);
    for (int i = 1; i <= 500 && lap.active(); ++i)
        lap.tick(Lap::at(31. + .0095 * i), .001);
    check(lap.last == Event::Teleport && !lap.active(), "sustained overspeed");
    lap.start(p);
    for (int i = 0; i < 40; ++i)
        lap.tick(Lap::at(31., 36.8 + .22 * i), .05);
    check(lap.direction == 0 && lap.completed == 0 && lap.active(),
          "lane change alone does not choose a direction");
    lap.cancel();
    check(lap.best == 99. && lap.displayLeft > 0., "failed laps keep existing best");
    lap.tick(p, 5., true);
    check(lap.displayLeft > 0., "paused result remains visible");
    lap.tick(p, 5.);
    check(lap.displayLeft == 0., "exit overlay");
}

static void simulation(const City& city, bool roam, bool sprint, int sign, double start, double radius,
                       int hz = 60, bool variation = false) {
    Run sim(city);
    if (roam)
        sim.enableRoam();
    Pose player = Lap::at(start, radius);
    sim.place(player.p, player.ang, city.ground(player.p).h);
    Lap lap;
    check(lap.start(sim.player), "physical start");
    const double dt = 1. / hz;
    for (int i = 0; i < hz * 175 && lap.active(); ++i) {
        const auto here = Lap::locate(sim.player.p);
        const auto ahead = Lap::at(here.along + sign * 1.5, radius);
        Commands input;
        input.throttle = 1.;
        input.sprint = sprint;
        input.view = (ahead.p - sim.player.p).yaw();
        input.jump = variation && (i == hz * 9 || i == hz * 31);
        if (variation && i % 143 == 0)
            lap.tick(sim.player, 12., true);
        sim.tick(dt, input);
        lap.tick(sim.player, dt);
    }
    if (lap.last != Event::Finish)
        std::cerr << "physical lap failed " << int(lap.last) << " at " << sim.player.p.x << ","
                  << sim.player.p.z << " h " << sim.player.h << " elapsed " << lap.elapsed << " progress "
                  << lap.progress << "\n";
    check(lap.last == Event::Finish && lap.direction == sign && lap.completed == 4, "physical lap");
    check(std::abs(sim.metres - (4. * Lap::half + tau * radius)) < 1.1, "physical lap length");
    if (!variation)
        std::cout << "mode " << (roam ? "free" : "story") << (sprint ? " run" : " walk") << " radius " << radius
                  << " direction " << sign << " time " << lap.elapsed << " distance " << sim.metres << "\n";
}

int main() {
    std::ifstream in("Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
    City city;
    if (!city.load(bytes.data(), bytes.size()))
        return 2;
    std::cout << std::fixed << std::setprecision(3);
    directions();
    shortcuts();
    course(city);
    for (int sign : {1, -1}) {
        simulation(city, false, false, sign, 56.08, 37.11);
        simulation(city, false, true, sign, 104.42, 40.77);
        simulation(city, true, true, sign, 389.91, 45.65);
        for (int lane = 0; lane < 8; ++lane) {
            const double r = Lap::inner + (lane + .5) * Lap::width;
            simulation(city, lane % 2 == 0, true, sign, 109. + lane * 6.8, r, 24, true);
            simulation(city, lane % 2 != 0, true, sign, 304. + lane * 7.1, r, 75, true);
        }
    }
    std::cout << checks << " checks, " << errors << " errors\n";
    return errors ? 1 : 0;
}
