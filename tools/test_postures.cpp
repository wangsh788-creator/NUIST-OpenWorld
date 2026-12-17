#include "TeachingPlan.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <random>
using namespace nl;

namespace {
int checks = 0, failures = 0;

void test(bool ok, const char* name) {
    ++checks;
    if (!ok && ++failures < 26)
        std::cerr << "FAIL " << name << '\n';
}

bool same(double a, double b) {
    return std::abs(a - b) < 1e-8;
}

struct Course {
    std::vector<uint8_t> bytes{'N', 'L', '1', '2'};

    template <class T> void add(T x) {
        const auto* p = reinterpret_cast<const uint8_t*>(&x);
        bytes.insert(bytes.end(), p, p + sizeof(T));
    }

    void values(std::initializer_list<float> numbers) {
        for (float x : numbers)
            add(x);
    }

    void box(float x, float z, float w, float d, float bottom = 0.f) {
        add(4);
        values({x, z, x + w, z, x + w, z + d, x, z + d, 4.f, bottom});
    }

    bool load(City& city) {
        add(7);
        box(0, -2, 6, 4, 1.43f); // crouch, not standing
        box(0, 8, 6, 4, .72f);   // prone only
        box(0, 18, 6, 4, 2.05f); // standing, not stretching
        box(-10, 29.18f, 24, .02f);
        box(-10, 30.8f, 24, .02f);
        box(0, 36, .005f, 8);   // thin wall across path
        box(0, 47, 2, 6, .46f); // too low for any mode
        add(1);
        values({0, 60, .025f, 3.65f, 0.f});
        for (int i = 0; i < 5; ++i)
            add(0);
        add(1);
        add(2);
        values({-30, 0, 30, 0, 4});
        for (int i = 0; i < 10; ++i)
            add(0);
        return city.load(bytes.data(), bytes.size());
    }
};

void run(Run& sim, double seconds, Commands input = {}, int hz = 60) {
    const int frames = std::max(1, int(std::ceil(seconds * hz)));
    for (int i = 0; i < frames; ++i) {
        sim.tick(seconds / frames, input);
        input.jump = false;
    }
}

void transitions() {
    for (int from = 1; from <= 7; ++from)
        for (int to = 0; to <= 7; ++to) {
            if (from == to)
                continue;
            const double a = postureShape(from).seconds, b = postureShape(to).seconds;
            PostureState p;
            p.select(from);
            p.advance(a);
            test(p.mode() == from && p.goal() == from && p.settled() && p.alpha() == 1., "settled");
            const auto body = postureShape(from);
            test(same(p.eye(1.59, false), lowPosture(from) ? body.male : 1.59), "male eye");
            test(same(p.eye(1.52, true), lowPosture(from) ? body.female : 1.52), "female eye");
            p.select(to);
            auto reference = p;
            p.advance(a * .49);
            test(p.mode() == from && same(p.alpha(), .51) && p.goal() == to, "old gesture fades first");
            p.advance(a * .51);
            test(p.mode() == to && same(p.alpha(), 0.) && same(p.elapsed(), 0.), "cross through neutral");
            p.advance(b * .4);
            reference.advance(a + .4 * b);
            test(same(p.alpha(), reference.alpha()) && same(p.elapsed(), reference.elapsed()),
                 "long frame preserves time");
            p.advance(1.);
            test(p.mode() == to && p.settled(), "next pose ready");
            p.reset();
            test(!p.active() && p.elapsed() == 0. && p.goal() == 0, "reset");
        }
    PostureState p;
    p.select(2);
    p.advance(.15);
    p.select(5);
    p.advance(.05);
    p.select(1);
    p.advance(.099);
    test(p.mode() == 2 && p.goal() == 1, "interrupted transition preserves latest choice");
    p.advance(.01);
    test(p.mode() == 1 && p.alpha() < .1, "cancelled gesture never appears");
    p.advance(std::numeric_limits<double>::infinity());
    test(std::isfinite(p.elapsed()), "infinite delta ignored");
}

void outdoors(const City& city, int hz) {
    Run sim(city);
    Commands forward;
    forward.view = tau * .25;
    forward.throttle = 1.;
    forward.sprint = true;
    for (int mode : {1, 2}) {
        const double z = mode == 1 ? 0. : 10.;
        sim.place({-3, z}, forward.view);
        test(sim.requestPosture(mode), "accept on level ground");
        run(sim, 1., {}, hz);
        test(sim.posture.mobile() && sim.onFloor && sim.lift == 0., "mobile blend complete");
        run(sim, 6. / postureShape(mode).pace, forward, hz);
        test(sim.player.p.x > 2.55 && sim.player.p.x < 3.1, "cross low beam at capped pace");
        test(!sim.postureFits(sim.player, 0), "standing shape obstructed");
        test(sim.canPosture(0) == PostureAccess::NoHeadroom && !sim.requestPosture(0), "deny stand in tunnel");
        test(!sim.requestPosture(3) && sim.posture.mode() == mode, "cannot skip clearance via wave");
        test(!sim.finishPosture() && sim.posture.blocked(), "cannot skip clearance via interaction");
        Commands jump;
        jump.jump = true;
        run(sim, .25, jump, hz);
        test(sim.onFloor && sim.lift == 0. && sim.posture.mode() == mode && sim.posture.blocked(),
             "jump only attempts to stand");
        const Pose safe = sim.getSafeSavePose();
        test(sim.postureFits(safe, 0) && safe.p.x < -.28 && safe.p.x > -.40 && same(safe.p.z, z),
             "safe nearby standing save");
        Run restored(city);
        restored.place(safe.p, safe.ang, safe.h);
        test(!restored.posture.active() && restored.postureFits(restored.player, 0), "load stands clear");
        run(sim, 5.5 / postureShape(mode).pace, forward, hz);
        test(sim.player.p.x > 8.0 && sim.requestPosture(0), "can leave beam");
        run(sim, 1., {}, hz);
        test(!sim.posture.active() && !sim.posture.blocked() && sim.onFloor, "upright after recovery");
        test((sim.getSafeSavePose().p - sim.player.p).len() < 1e-8, "current normal save");
        test(sim.requestPosture(mode), "pose after returning upright");
        run(sim, 1., {}, hz);
        run(sim, .25, jump, hz);
        run(sim, 1., {}, hz);
        test(!sim.posture.active() && sim.onFloor && sim.lift == 0., "space consumed once");
    }

    sim.place({-3, 10}, forward.view);
    sim.requestPosture(1);
    run(sim, 5., forward, hz);
    test(sim.player.p.x < -.49 && sim.player.p.x > -.65, "crouch denied in lower tunnel");
    sim.place({2, 20}, forward.view);
    test(!sim.requestPosture(5) && sim.requestPosture(6), "arm clearance for stretch");
    run(sim, 2., {}, hz);
    test(sim.posture.mode() == 6 && sim.posture.settled(), "photo stays posed");
    run(sim, 1., forward, hz);
    test(!sim.posture.active() && sim.player.p.x > 3., "walk ends gesture");

    for (double z : {40., 50., 60.}) {
        sim.place({-.44, z}, forward.view);
        test(!sim.requestPosture(2) && !sim.requestPosture(4), "no foot clipping on selection");
        sim.place({-3, z}, forward.view);
        sim.requestPosture(2);
        run(sim, 6., forward, hz);
        test(sim.player.p.x < -1.08 && sim.player.p.x > -1.25 && sim.postureFits(sim.player, 2),
             "no crawl through wall, pole, or beam");
    }

    sim.place({-3, 30}, forward.view);
    test(sim.requestPosture(2), "straight alignment fits narrow corridor");
    run(sim, 1., {}, hz);
    Commands cross = forward;
    cross.view = 0.;
    for (int i = 0; i < 2 * hz; ++i) {
        sim.tick(1. / hz, cross);
        test(sim.postureFits(sim.player, 2), "rotation never crosses wall");
    }
    const double x = sim.player.p.x;
    Commands reverse = forward;
    reverse.throttle = -1.;
    run(sim, 1., reverse, hz);
    test(sim.player.p.x < x - .45 && sim.postureFits(sim.player, 2), "back out of narrow path");

    sim.place({-5, 40}, forward.view);
    auto& car = sim.cars[0];
    car.pose = {{-2., 40.}, .055, 0.};
    test(sim.requestPosture(2), "pose beside car");
    run(sim, 6., forward, hz);
    test(sim.player.p.x < -4.01 && sim.postureFits(sim.player, 2), "feet stop at parked car");
    test(sim.interact(0) && sim.driving == 0 && !sim.posture.active(), "mount stows pose");
    test(!sim.requestPosture(3), "no gestures while driving");
    sim.place({-7, 40}, 0.);
    sim.requestPosture(3);
    sim.place({-6, 41}, 1.);
    test(!sim.posture.active(), "teleport resets");
    sim.inWater = true;
    test(!sim.requestPosture(1), "no pose in water");
    sim.inWater = false;
    sim.onFloor = false;
    test(!sim.requestPosture(2), "no pose in air");
}

void indoors(const City& city) {
    Run sim(city);
    TeachingPlan school;
    for (int id = 0; id < planSites; ++id) {
        if (commons::valid(id))
            continue;
        school.enter(id);
        school.sync(sim);
        bool found = false;
        for (double z = -school.innerD() + .63; z < school.innerD() - .63 && !found; z += .45)
            for (double x = -school.innerW() + 1.; x < school.innerW() - 1.; x += .39) {
                school.pos = {x, z};
                school.facing = school.building().yaw + tau * .25;
                bool free = true;
                for (int mode = 1; mode <= 7 && free; ++mode)
                    free = school.postureFits(school.pos, school.facing, mode, true);
                for (int step = 1; step <= 8 && free; ++step)
                    free = school.postureFits(school.pos + V{.1 * step, 0.}, school.facing, 2);
                if (free) {
                    found = true;
                    break;
                }
            }
        if (!found)
            std::cerr << "no clear aisle in building " << id << '\n';
        test(found, "each building has clear space");
        if (!found)
            continue;
        school.smoothHeight = school.ground(school.pos);
        school.sync(sim);
        for (int mode = 1; mode <= 7; ++mode) {
            test(school.requestPosture(sim, mode), "indoor gesture accepted");
            for (int t = 0; t < 10; ++t)
                school.walk(sim, .2, {});
            test(sim.posture.mode() == mode && sim.posture.settled() && sim.motion < .01,
                 "indoor fade complete");
            test(school.requestPosture(sim, 0), "rise indoors");
            for (int t = 0; t < 5; ++t)
                school.walk(sim, .2, {});
        }
        const V start = school.pos;
        school.props.push_back({start + V{1.8, 0.}, {.02, 1.}, 1.});
        test(school.requestPosture(sim, 2), "prone clear of desk");
        Commands walk;
        walk.throttle = 1.;
        walk.view = school.facing;
        walk.sprint = true;
        for (int t = 0; t < 60; ++t) {
            school.walk(sim, .125, walk);
            test(school.postureFits(school.pos, school.facing, 2) && school.between < 0,
                 "indoor collision and stairs");
        }
        test(school.pos.x - start.x > .39 && school.pos.x - start.x < .73, "desk blocks crawling");
        school.seat = 0;
        school.walk(sim, .1, {});
        test(!sim.posture.active() && !school.requestPosture(sim, 3), "classroom seat wins");
        school.seat = -1;
        school.between = 0;
        test(!school.requestPosture(sim, 3), "no gestures on stairs");
        school.leave();
    }
}

void realMap(const City& city) {
    std::mt19937 rng(42);
    Run sim(city);
    for (int m = 0; m < 2; ++m) {
        if (m)
            sim.enableRoam();
        int played = 0;
        for (int i = 0; i < 420 && played < 32; ++i) {
            V p = {-2600. + double(rng() % 1500), 170. + double(rng() % 520)};
            if (city.ground(p).wet)
                continue;
            sim.place(p, rng() * .01, city.ground(p).h);
            const int mode = 1 + (played % 2);
            if (!sim.requestPosture(mode))
                continue;
            ++played;
            run(sim, 1.);
            for (int j = 0; j < 48; ++j) {
                Commands input;
                input.throttle = 1.;
                input.view = (j / 8) * 1.27;
                input.sprint = true;
                sim.tick(.08, input);
                test(sim.posture.mobile() && sim.postureFits(sim.player, mode), "campus walking clearance");
                test(sim.postureFits(sim.getSafeSavePose(), 0), "campus save clearance");
            }
        }
        test(played == 32, "campus reachability");
    }
}
}

int main(int argc, char** argv) {
    transitions();
    Course course;
    City city;
    if (!course.load(city))
        return 2;
    for (int hz : {5, 30, 60, 144})
        outdoors(city, hz);
    indoors(city);
    std::ifstream map(argc > 1 ? argv[1] : "Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(map)), {});
    City campus;
    if (bytes.empty() || !campus.load(bytes.data(), bytes.size()))
        return 3;
    realMap(campus);
    std::cout << checks << " posture checks, " << failures << " failures\n";
    return failures ? 1 : 0;
}
