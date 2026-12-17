// Run the real driving substeps on a flat, unoccupied test site. Reproduce
// the chase boom's unobstructed XY path without starting Unreal.
#include "DriveCamera.h"
#include <iostream>

namespace {
using namespace nl;
int failures = 0;
int frames = 0;

void check(bool ok, const char* what) {
    if (!ok && ++failures < 10)
        std::cerr << "FAIL " << what << '\n';
}

// Use a real indexed lane so scooters and shuttles can sustain their
// boosted caps. Unpaved ground would reduce traction and raise drag.
const City& road() {
    static const City city = [] {
        std::vector<uint8_t> data{'N', 'L', '1', '2'};
        const auto write = [&](auto value) {
            const auto* p = reinterpret_cast<const uint8_t*>(&value);
            data.insert(data.end(), p, p + sizeof(value));
        };
        write(1);
        write(4); // one wall beyond the end of the timed run
        for (float v : {-1810.f, -1885.f, -1790.f, -1885.f, -1790.f, -1884.f, -1810.f, -1884.f, 4.f, 0.f})
            write(v);
        for (int i = 0; i < 6; ++i)
            write(0); // poles, ponds, fields, cuts, steps, decks
        write(1);
        write(2);
        for (float v : {-1800.f, -2000.f, -1800.f, -600.f, 9.f})
            write(v);
        for (int i = 0; i < 10; ++i)
            write(0); // road strings, labels, transit and routes
        City loaded;
        check(loaded.load(data.data(), data.size()), "load paved course");
        return loaded;
    }();
    return city;
}

void continuity() {
    const V p{-1850., 245.}, eye = p + V{3., -5.};
    const V move{.51, -.68};
    const double dt = 1. / 60.;
    check((trackedEye(eye, p, p + move, dt, true) - eye - move).len() < 1.e-9, "diagonal translation");
    check((trackedEye(eye, p, p - move, dt, true) - eye + move).len() < 1.e-9, "reverse translation");
    check((trackedEye(eye, p, p, dt, true) - eye).len() == 0., "no drift when stopped");
    // The first-person view and the first chase frame after a switch have
    // no shared boom history. Only consecutive chase frames may transport it.
    const V first = p + V{.32, .34};
    check((trackedEye(eye, p, p + move, dt, false) - eye).len() == 0., "enter first person");
    check((trackedEye(first, p, p + move, dt, false) - first).len() == 0., "leave first person");
    check(!trackableDriveMove(p, p + move, dt, false), "changed vehicle");
    check(!trackableDriveMove(p, p + V{6., 0.}, dt, true), "short teleport at 60 Hz");
    check((trackedEye(eye, p, p + V{20., 0.}, .1, true) - eye).len() == 0., "long teleport");
    check(!trackableDriveMove(p, p, 0., true) && !trackableDriveMove(p, p, -dt, true) &&
              !trackableDriveMove(p, p, .2, true),
          "stale time step");
    check(trackableDriveMove(p, p + V{9.23, 0.}, .1, true), "legal travel during 100 ms frame");
    check(std::abs((chaseArc(p, eye, p - (eye - p), .5) - p).len() - (eye - p).len()) < 1.e-8,
          "180 degree orbit stays outside cabin");
    check((chaseArc(p, p, p + move, .2) - p - move).len() < 1.e-8, "reacquire a collapsed boom");
}

void stopAndReverse() {
    Run sim(road());
    sim.driving = 0;
    sim.cars.resize(1);
    auto& car = sim.cars[0];
    car.pose = {{-1800., -1810.}, .055, 0.};
    car.speed = 39.;
    car.vel = front(car.pose.ang) * car.speed;
    const V arm{0., 6.97};
    V eye = car.pose.p + arm;
    bool hit = false;
    constexpr double pattern[] = {1. / 60., 1. / 144., 1. / 30., .1, 1. / 45., 1. / 60., 1. / 90., 1. / 85.};
    for (int i = 0; i < 120; ++i) {
        ++frames;
        const double dt = pattern[i % 8];
        Commands cmd;
        cmd.throttle = hit ? -1. : 1.;
        const V old = sim.focus().p;
        sim.tick(dt, cmd);
        hit |= sim.contact.kind != ImpactKind::None;
        const V now = sim.focus().p;
        check(trackableDriveMove(old, now, dt, true), "collision correction mistaken for teleport");
        eye = trackedEye(eye, old, now, dt, true);
        check((eye - now - arm).len() < 1.e-8, "drift at impact or reverse");
    }
    check(hit && car.speed < -.5, "physical wall stop and reversal");
}

// Count cuts in an uncorrected control and require no cuts in the corrected
// run. A rig that never hits the old failure could hide broken coverage.
int drive(int hz, bool boost, int direction, bool jitter, Type kind = Type::Sedan) {
    const City& site = road();
    Run sim(site);
    sim.cars.resize(1);
    sim.driving = 0;
    if (boost || kind != Type::Sedan)
        sim.enableRoam();
    auto& car = sim.cars[0];
    car.type = kind;
    car.pose.p = {-1800., -1300.};
    car.pose.h = site.ground(car.pose.p).h;
    const double cap = (kind == Type::Sedan ? 39. : kind == Type::Shuttle ? 22. : 12.4) * (boost ? 1.82 : 1.);
    car.pose.ang = direction * (halfTurn - .055); // A and D cross opposite yaw wrap boundaries.
    car.speed = cap;
    car.vel = front(car.pose.ang) * cap;
    Commands cmd;
    cmd.throttle = 1.;
    cmd.sprint = boost;
    const double arm = (kind == Type::Sedan ? 6.97 : kind == Type::Shuttle ? 8.55 : 4.56) * std::cos(.173);
    double yaw = car.pose.ang;
    V eye = sim.focus().p - front(yaw) * arm, control = eye;
    int oldCuts = 0;
    bool wrapped = false;
    constexpr double pattern[] = {1.01, .99, 1., 1.};
    for (int i = 0; i < hz * 5; ++i) {
        ++frames;
        const double dt = (jitter ? pattern[i % 4] : 1.) / hz;
        const V old = sim.focus().p;
        cmd.steer = i >= hz ? direction : 0;
        sim.tick(dt, cmd);
        const auto& focus = sim.focus();
        if (direction * focus.ang < 0.)
            wrapped = true;
        check(trackableDriveMove(old, focus.p, dt, true), "legal move rejected");
        yaw = turn(yaw + turn(focus.ang - yaw) * (1. - std::exp(-dt * 4.7)));
        const V target = focus.p - front(yaw) * arm;
        const double alpha = 1. - std::exp(-dt * 15.8);
        if ((target - control).len() >= 3.5) {
            ++oldCuts;
            control = target;
        } else
            control += (target - control) * alpha;
        const V prior = trackedEye(eye, old, focus.p, dt, true);
        const V next = chaseArc(focus.p, prior, target, alpha);
        const double relativeSpeed = ((next - eye) - (focus.p - old)).len() / dt;
        check(relativeSpeed < (direction ? 6. : 1.e-7), "chase speed spike");
        if (!direction) {
            check(std::abs((focus.p - old).len() / dt - cap * Run::travelScale) < 1.e-6,
                  "test failed to reach road speed");
            check((target - next).len() < 1.e-8, "straight travel changed arm length");
        }
        eye = next;
    }
    check(!direction || wrapped, "steering did not exercise angle wrapping");
    return oldCuts;
}
} // namespace

int main() {
    continuity();
    stopAndReverse();
    const int normal = drive(60, false, 0, false);
    const int shift = drive(90, true, 0, false);
    const int variable = drive(90, false, 0, true);
    check(normal == 23 && shift == 90 && variable > 0, "failed to reproduce legacy snap");
    for (int hz : {10, 30, 45, 60, 75, 90, 120, 144}) {
        for (bool boost : {false, true}) {
            drive(hz, boost, 0, false);
            drive(hz, boost, -1, hz != 10);
            drive(hz, boost, 1, hz != 10);
        }
    }
    drive(60, true, 0, true, Type::Shuttle);
    drive(90, true, 0, true, Type::Scooter);
    std::cout << "Drive camera: " << frames << " frames, legacy cuts (60 Hz, 90 Hz Shift, 90 Hz jitter) "
              << normal << ", " << shift << ", " << variable << ", failures " << failures << '\n';
    return failures ? 1 : 0;
}
