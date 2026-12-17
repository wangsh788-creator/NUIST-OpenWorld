// Daytime foot traffic on the two new paved courts. Link with City.cpp,
// Movement.cpp, BikeFleet.cpp and CampusLife.cpp. No Unreal or save files.
#include "BikeFleet.h"
#include "CampusLife.h"
#include "CampusFrames.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <vector>

namespace {
using namespace nl;
int checks = 0, errors = 0;

void expect(bool ok, const char* what, V p = {}) {
    ++checks;
    if (!ok && ++errors <= 12)
        std::cerr << "FAIL " << what << " at " << p.x << ", " << p.z << '\n';
}

struct Court {
    V corner, forward;
    V viewpoint, lookAt;
    std::vector<V> approach;
    // The middle of each pedestrian corridor excludes the old street
    // pavement. Behind them lie Changwang's stairs and Houzhen's bike rows.
    double left, right, nearEdge, farEdge;

    V local(V p) const {
        const V d = p - corner;
        return {d.dot(forward), d.dot(forward.cw())};
    }

    bool inside(V p) const {
        const V q = local(p);
        return q.x >= left && q.x <= right && q.z >= nearEdge && q.z <= farEdge;
    }
};

constexpr auto& entryView = frames::views[frames::slot(2, 5)];
constexpr auto& diningView = frames::views[frames::slot(2, 8)];
const Court changwang{{-2030.68, 202.80},
                      V{-14.18, -82.07}.unit(),
                      entryView.from,
                      entryView.target,
                      {{-2008.13, 241.55}, {-2012.01, 223.18}, {-2015.04, 210.13}, {-2016.57, 195.88}},
                      18.,
                      33.5,
                      1.82,
                      5.87};
const Court wenyuan{{-3084.19, 282.225},
                    {std::cos(.0972984812), std::sin(.0972984812)},
                    diningView.from,
                    diningView.target,
                    {{-2961.50, 322.46}, {-2992.10, 320.71}, {-3007.40, 319.07}, {-3039., 316.51}},
                    -10.,
                    43.,
                    10.83,
                    14.48};

struct Survey {
    const City& city;
    Run sim;
    BikeFleet bikes;
    CampusLife life;

    explicit Survey(const City& c) : city(c), sim(c), life(c) {
        bikes.init(sim);
        sim.enableRoam();
    }

    void advance(Commands input = {}) {
        constexpr double dt = 1. / 60.;
        bikes.before(sim, input);
        sim.tick(dt, input, .39);
        bikes.tick(sim, dt, false);
        life.tick(dt, sim);
    }

    void walk(V destination) {
        for (int i = 0; i < 1800; ++i) {
            const V d = destination - sim.player.p;
            if (d.len() < .09)
                break;
            Commands input;
            input.view = d.yaw();
            input.throttle = clamp(d.len() * .57, .1, 1.);
            advance(input);
        }
        expect(!sim.inWater && (sim.player.p - destination).len() < .16, "walk to viewpoint", destination);
    }

    void budget(bool night) const {
        std::array<int, 5> count{};
        for (const auto& actor : life.actors)
            ++count[size_t(actor.kind)];
        expect(count[0] + count[1] <= (night ? 9 : 24), "pedestrian budget");
        expect(count[2] <= (night ? 3 : 8) && count[3] <= (night ? 0 : 1) && count[4] <= (night ? 5 : 10),
               "rider or road traffic budget");
    }

    void visit(const Court& court, bool onFoot) {
        const V start = onFoot ? court.approach.front() : court.viewpoint;
        const auto direction = (court.lookAt - court.viewpoint).unit();
        sim.place(start, direction.yaw(), city.ground(start).h);
        sim.skytime = 960.;
        life.reset();
        if (onFoot) {
            for (V waypoint : court.approach)
                walk(waypoint);
            walk(court.viewpoint);
            for (int j = 0; j < 30; ++j)
                advance();
        }
        int inView = 0;
        std::map<uint32_t, int> motion;
        for (int frame = 0; frame < 3600; ++frame) {
            advance();
            if (frame % 15)
                continue;
            budget(false);
            const Pose eye{sim.player.p, sim.player.h + 1.65};
            bool moving = false;
            for (const auto& a : life.actors) {
                if (!court.inside(a.pose.p))
                    continue;
                expect(a.kind == LifeKind::Walker, "vehicle or runner in court", a.pose.p);
                const Floor floor = city.ground(a.pose.p);
                expect(!floor.wet && std::abs(floor.h - .055) < .002 && std::abs(a.pose.h - floor.h) < .002,
                       "walker left the paving", a.pose.p);
                expect(!city.blocked(a.pose.p, a.pose.h, .32, 1.81), "walker inside obstruction", a.pose.p);
                if (a.motion.len() < .25)
                    continue;
                ++motion[a.id];
                const V d = a.pose.p - eye.p;
                if (d.len() <= 46. && std::abs(d.dot(direction.cw())) < .89 * d.dot(direction) &&
                    city.cameraFraction(eye, {a.pose.p, a.pose.h + 1.50}, 0.) > .999)
                    moving = true;
            }
            if (moving)
                ++inView;
        }
        expect(inView >= 12, "no passing pedestrians in front of the building", court.viewpoint);
        expect(std::any_of(motion.begin(), motion.end(), [](const auto& m) { return m.second >= 16; }),
               "no sustained walk on the court", court.viewpoint);
        std::cout << (onFoot ? "Walk-in" : "Arrival") << " at " << court.viewpoint.x << " visible " << inView
                  << "/240, walkers " << motion.size() << '\n';
    }
};

void compare(const City& city) {
    // The same street map without either survey marker keeps all original
    // lanes. Compare outside the 48 m catchments but within the old 128 m
    // walker radius. Also compare vehicle spawns at the two frontages.
    City old = city;
    for (auto& way : old.roads)
        if (way.id == "changwang-entrance")
            way.id.clear();
    for (auto& poi : old.labels)
        if (poi.name == "文园社区")
            poi.name.clear();
    Survey current(city), previous(old);
    for (bool night : {false, true}) {
        for (V p : {changwang.approach.front(), wenyuan.approach.front(), V{-2079.8856, 272.3058},
                    changwang.viewpoint, wenyuan.viewpoint}) {
            const bool near = (p - changwang.viewpoint).len() < 1. || (p - wenyuan.viewpoint).len() < 1.;
            for (auto* test : {&current, &previous}) {
                test->sim.place(p, 0., city.ground(p).h);
                test->sim.skytime = night ? 120. : 950.;
                test->life.reset();
                test->life.tick(0., test->sim);
                test->budget(night);
            }
            const auto& now = current.life.actors;
            const auto& before = previous.life.actors;
            for (LifeKind kind :
                 {LifeKind::Walker, LifeKind::Runner, LifeKind::Rider, LifeKind::Shuttle, LifeKind::Car}) {
                if (near && kind == LifeKind::Walker)
                    continue;
                auto ofKind = [&](const LifeActor& a) {
                    return a.kind == kind;
                };
                auto it = before.begin();
                for (const auto& actor : now)
                    if (ofKind(actor)) {
                        it = std::find_if(it, before.end(), ofKind);
                        expect(it != before.end() && (it->pose.p - actor.pose.p).len() < .001 &&
                                   it->variant == actor.variant && std::abs(it->speed - actor.speed) < .001,
                               "unrelated spawn changed", p);
                        if (it != before.end())
                            ++it;
                    }
                expect(std::none_of(it, before.end(), ofKind), "missing street traffic", p);
            }
        }
    }
}
}

int main(int argc, char** argv) {
    std::ifstream input(argc > 1 ? argv[1] : "Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(input)), {});
    City city;
    if (!city.load(bytes.data(), bytes.size()))
        return 2;
    compare(city);
    for (bool walk : {false, true})
        for (const auto* court : {&changwang, &wenyuan}) {
            Survey test(city);
            test.visit(*court, walk);
        }
    std::cout << "Central life: " << checks << " checks, " << errors << " failures\n";
    return errors ? 1 : 0;
}
