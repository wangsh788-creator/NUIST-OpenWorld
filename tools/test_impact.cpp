// The native simulator and the production map loader, without UE or a GPU.
#include "FreeTravel.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <random>
using namespace nl;

namespace {
int checks = 0, errors = 0;

void check(bool ok, const char* message, int id, V at) {
    ++checks;
    if (!ok && ++errors < 25)
        std::cerr << "FAIL " << message << " id=" << id << " at " << at.x << "," << at.z << "\n";
}

// Construct genuine NL12 bytes to exercise the spatial index and also
// retain coverage of the previous map version alongside packaged NL13.
struct Course {
    std::vector<uint8_t> data{'N', 'L', '1', '2'};

    template <class T> void write(T n) {
        const auto p = reinterpret_cast<const uint8_t*>(&n);
        data.insert(data.end(), p, p + sizeof(n));
    }

    void numbers(std::initializer_list<float> values) {
        for (float f : values)
            write(f);
    }

    void wall(float x, float z, float w, float d, float top = 4.f, float bottom = 0.f) {
        write(4);
        numbers({x, z, x + w, z, x + w, z + d, x, z + d, top, bottom});
    }

    bool load(City& city) {
        write(4);
        wall(0, -22, .005f, 44);
        wall(-22, 20, 22, .005f);
        wall(20, -22, 10, 44, 12.f, -.1f);
        wall(12, -80, .005f, 12, 7.f, 3.5f);
        write(3);
        numbers({0, -50, .13f, 3.65f, 0.f, 0, -75, .03f, 7.f, 0.f, 0, -100, .03f, 5.f, 3.5f});
        for (int i = 0; i < 5; ++i)
            write(0); // ponds, fields, cuts, steps, decks
        write(1);
        write(2);
        numbers({-30, 0, 30, 0, 4});
        for (int i = 0; i < 10; ++i)
            write(0); // road strings, POIs, rail, stations, paths
        return city.load(data.data(), data.size());
    }
};

constexpr double speeds[] = {9.2, 69., 21., 38.}; // walking, sedan, scooter, shuttle

double length(const Run& r, int id) {
    return id < 0 ? .287 : r.cars[id].halfLength();
}

double width(const Run& r, int id) {
    return id < 0 ? .287 : r.cars[id].halfWidth();
}

V velocity(const Run& r) {
    return r.driving < 0 ? r.walking : r.cars[r.driving].vel;
}

void launch(Run& r, int id, V from, V direction, double speed) {
    r.enableRoam();
    r.place(from, direction.yaw());
    r.driving = id;
    if (id < 0)
        r.walking = direction * speed;
    else {
        auto& car = r.cars[id];
        car.pose = r.player;
        car.vel = direction * speed;
        car.speed = speed;
        car.steer = car.steerYaw = car.roll = car.pitch = car.vert = 0.;
        car.air = car.sunk = false;
    }
}

Commands keys(int id, V direction) {
    Commands cmd;
    cmd.sprint = true;
    cmd.throttle = id < 0 ? 1. : 0.;
    cmd.view = direction.yaw();
    return cmd;
}

void frontal(const City& c, int id, V point, V normal, ImpactKind kind, double dt) {
    Run r(c);
    if (kind == ImpactKind::Vehicle)
        r.cars[8].pose = {{0, -125}, .055, 0.};
    const double half = length(r, id), speed = speeds[id + 1];
    const V from = point + normal * (half + .035);
    launch(r, id, from, normal * -1., speed);
    r.tick(dt, keys(id, normal * -1.));
    const auto& hit = r.contact;
    check(hit.kind == kind && hit.speed == r.impact && r.impact > speed * .9, "material and incoming velocity",
          id, point);
    check((hit.point - point).len() < .004 && hit.normal.dot(normal) > .999 && hit.scrape < .002,
          "surface and outgoing normal", id, point);
    check(hit.height > .12 && hit.height < 2. && velocity(r).len() < speed * .22,
          "bounded rebound and plausible height", id, point);
    check((r.focus().p - point).dot(normal) >= half - .001, "no penetration", id, point);
    for (int i = 0; i < 10; ++i)
        r.tick(1. / 60., {});
    check(!r.impact && r.contact.kind == ImpactKind::None, "one-frame contact", id, point);
    if (id >= 0) {
        Commands reverse;
        reverse.throttle = -1.;
        for (int i = 0; i < 96 && (r.focus().p - point).dot(normal) < half + .55; ++i)
            r.tick(1. / 60., reverse);
        check((r.focus().p - point).dot(normal) > half + .37, "reverse out", id, point);
    }
}

void glancing(const City& c, int id) {
    Run r(c);
    const V along = {.18, std::sqrt(1. - .18 * .18)};
    const double rad = width(r, id), arm = length(r, id) - rad, speed = speeds[id + 1];
    const V start = {-rad - .18 * arm - .01, -10.};
    launch(r, id, start, along, speed);
    r.tick(1. / 60., keys(id, along));
    check(r.contact.kind == ImpactKind::Wall && r.contact.scrape > speed * .9 && r.impact < speed * .21,
          "glancing contact measures only closing speed", id, start);
    check(velocity(r).z > speed * .78 && std::abs(velocity(r).x) < speed * .02, "slide keeps tangent", id,
          start);
    for (int i = 0; i < 24; ++i) {
        r.tick(1. / 120., keys(id, along));
        const auto& p = r.focus();
        check(p.p.x + rad + std::abs(front(p.ang).x) * arm < .001, "rotating footprint clear", id, p.p);
    }
    check(r.focus().p.z > start.z + speed * .11, "slides along the wall", id, start);

    // Directly inject an extreme lateral impulse onto the spot midway
    // between the old discrete body probes. Both endpoints finish clear.
    const V origin = {-4., -75. + arm * .25};
    launch(r, id, origin, {0., -1.}, 0.);
    if (id < 0)
        r.walking = {1450., 0.};
    else
        r.cars[id].vel = {1450., 0.};
    r.tick(1. / 120., {});
    check(r.contact.kind == ImpactKind::Pole && r.focus().p.x <= -rad - .029 && r.impact > 1000.,
          "continuous broadside strike against a thin post", id, origin);
    launch(r, id, {-5., 2.}, {1., 0.}, 0.);
    if (id < 0)
        r.walking = {1450., 0.};
    else {
        r.cars[id].air = true;
        r.cars[id].vel = {1450., 0.};
    }
    r.tick(1. / 120., {});
    check(r.contact.kind == ImpactKind::Wall && r.focus().p.x <= -length(r, id) + .001,
          "both endpoints clear across five millimetre wall", id, r.focus().p);
}

void clearance(const City& c, int id) {
    Run r(c);
    const double half = length(r, id), speed = speeds[id + 1];
    for (auto point : {V{0., -100.}, V{12., -75.}, V{0., -50. + .13 + width(r, id) + .002}}) {
        launch(r, id, point - V{half + .03, 0.}, {1., 0.}, speed);
        r.tick(.25, keys(id, {1., 0.}));
        check(r.impact == 0. && r.focus().p.x > point.x - half + .45, "height or side clearance", id, point);
    }
    V diagonal = V{1., 1.}.unit();
    launch(r, id, {-4., 16.}, diagonal, speed);
    auto cmd = keys(id, diagonal);
    cmd.throttle = 1.;
    for (int k = 0; k < 180; ++k)
        r.tick(1. / 60., cmd);
    const double rad = width(r, id);
    check(r.focus().p.x <= -rad && r.focus().p.z <= 20. - rad && velocity(r).len() < 1.5,
          "two contact planes stop the mover", id, r.focus().p);
    if (id < 0)
        cmd.view = diagonal.yaw() + halfTurn;
    else
        cmd.throttle = -1.;
    const V stuck = r.focus().p;
    for (int k = 0; k < 100; ++k)
        r.tick(1. / 60., cmd);
    check((stuck - r.focus().p).len() > .75, "escape an inside corner", id, r.focus().p);
    launch(r, id, {-5., 0.}, {1., 0.}, 0.);
    FreeTravel flight;
    flight.launch(r);
    cmd = keys(id, {1., 0.});
    cmd.throttle = 1.;
    for (int k = 0; k < 18; ++k)
        flight.tick(r, 1. / 60., cmd, 0.);
    check(r.focus().p.x > 1. && !r.impact, "flight bypasses solids", id, r.focus().p);
}

void edgeCases(const City& c, int id) {
    Run r(c);
    const double rad = width(r, id), half = length(r, id), arm = half - rad;
    const V post = {0., -75.};
    // Sweep through a tiny chord of a post from both sides. Each trajectory
    // starts and ends clear. Just outside it there must be no phantom hit.
    for (double side : {-1., 1.})
        for (double cosine : {.985, .56, .26, .07, .01, 0.}) {
            const double offset = (rad + .03) * std::sqrt(1. - cosine * cosine) + (cosine == 0. ? .00025 : 0.);
            const V start = post + V{-half - 1.7, side * offset};
            launch(r, id, start, {1., 0.}, 0.);
            if (id < 0)
                r.walking = {1200., 0.};
            else {
                r.cars[id].vel = {1200., 0.};
                r.cars[id].air = true;
            }
            r.tick(1. / 120., {});
            if (cosine == 0.)
                check(r.impact == 0., "near-miss beside a post", id, start);
            else {
                const double speed = 1200. * (id < 0 ? std::exp(-18.3 / 120.) : 1.);
                check(r.contact.kind == ImpactKind::Pole && std::abs(r.impact / speed - cosine) < .003 &&
                          side * r.contact.normal.z > 0.,
                      "grazing speed and side", id, start);
                check(velocity(r).len() <= speed + .001 && side * velocity(r).z > 0.,
                      "deflect without adding energy", id, start);
            }
        }
    V edge = {-8., 20.};
    check(c.resolve(edge, .055, rad, 1.73, .055) && edge.z <= 20. - rad && std::abs(edge.x + 8.) < .001,
          "recover exactly on horizontal edge", id, edge);
    launch(r, id, {-half + .02, 1.}, {1., 0.}, 0.);
    if (id < 0)
        r.walking = {950., 0.};
    else {
        r.cars[id].air = true;
        r.cars[id].vel = {950., 0.};
    }
    r.tick(1. / 120., {});
    check(r.focus().p.x <= -half + .001 && r.contact.kind == ImpactKind::Wall,
          "repair overlapping saved pose before sweep", id, r.focus().p);
    if (id >= 0) {
        launch(r, id, post + V{-rad - .024, arm * .25}, {0., -1.}, 0.);
        r.tick(1. / 120., {});
        check(r.focus().p.x <= -rad - .029, "separate between old probes", id, r.focus().p);
        launch(r, id, {-half - .01, -2.}, {-1., 0.}, -5.);
        r.tick(1. / 60., {});
        check(r.impact > 4.8 && r.focus().p.x <= -half && r.contact.normal.x < -.999, "reversing into a wall",
              id, r.focus().p);
    }
    launch(r, id, {-half - .015, 1.}, {1., 0.}, speeds[id + 1]);
    auto cmd = keys(id, {1., 0.});
    cmd.throttle = 1.;
    double late = 0.;
    for (int k = 0; k < 240; ++k) {
        r.tick(1. / 60., cmd);
        if (k > 120)
            late = std::max(late, r.impact);
    }
    check(late < 1.5 && std::abs(r.focus().p.x + half) < .002 && velocity(r).len() < .01,
          "held throttle settles without repeated hard hits", id, r.focus().p);
}

void randomSweeps(const City& c) {
    // Start from a known point of tangency and back away along a random
    // incoming ray. Body heading, ray and contact normal vary independently.
    std::mt19937 rng(713238);
    std::uniform_real_distribution<double> unit(0., 1.);
    const V post = {0., -75.};
    for (int id : {-1, 0, 1, 2}) {
        Run r(c);
        const double rad = width(r, id), arm = length(r, id) - rad;
        for (int t = 0; t < 50000; ++t) {
            const V n = front(unit(rng) * tau), axis = front(unit(rng) * tau);
            const double into = .001 + unit(rng) * .999;
            const V d = n * (-into) + n.cw() * std::sqrt(1. - into * into) * (t % 2 ? 1. : -1.);
            const double gap = .001 + unit(rng) * 5., dist = gap + .001 + unit(rng) * 4.;
            const V p = post + n * (rad + .03) + axis * std::copysign(arm, axis.dot(n)) - d * gap;
            launch(r, id, p, axis, 0.);
            // Isolate the impact from tyre grip and walking acceleration.
            if (id < 0)
                r.walking = d * (dist * 120. * std::exp(18.3 / 120.));
            else {
                auto& v = r.cars[id];
                v.air = true;
                v.vel = d * (dist * 120.);
            }
            // The analytic one-sweep reference requires exactly 1/120 s in
            // vehicle time. Multi-step cases above use real frame intervals.
            r.tick((1. / 120.) / (id < 0 ? 1. : Run::travelScale), {});
            const V q = post - r.focus().p;
            const double space = (q - axis * clamp(q.dot(axis), -arm, arm)).len() - rad - .03;
            check(r.contact.kind == ImpactKind::Pole && std::abs(r.impact / (dist * 120.) - into) < .004 &&
                      space >= -.0001,
                  "randomized contact speed and separation", id, p);
        }
    }
}

void realMap(const City& c, int id) {
    const Run initial(c);
    const double half = length(initial, id), rad = width(initial, id),
                 tall = id < 0 ? 1.73 : initial.cars[id].height();
    constexpr int goal = 36;
    int reached[7] = {};
    auto test = [&](ImpactKind kind, V point, V n) {
        int& count = reached[int(kind)];
        if (count >= goal)
            return;
        // Require one clear dry approach. Dense walls and parked vehicles
        // are intentionally tested separately on the synthetic course.
        for (double s = rad + .003; s <= 2. * half - rad + 1.5; s += .11) {
            const V q = point + n * s;
            const auto g = c.ground(q);
            if (g.wet || g.platform || std::abs(g.h - .055) > .001 || c.blocked(q, g.h, rad, tall))
                return;
            for (auto& car : initial.cars)
                if ((q - car.pose.p).size2() < 36.)
                    return;
        }
        frontal(c, id, point, n, kind, 1. / 60.);
        ++count;
    };
    for (size_t j = 0; j < c.poles.size(); ++j) {
        const auto& pole = c.poles[j * 7919 % c.poles.size()];
        const auto kind = std::abs(pole.top - 3.65) < .0001 ? ImpactKind::Tree : ImpactKind::Pole;
        if (pole.bottom > 0. || pole.top < 3.)
            continue;
        const V n = front(double(j) * 2.39996323);
        test(kind, pole.p + n * pole.r, n);
    }
    for (size_t j = 0; j < c.blocks.size(); ++j) {
        const auto& b = c.blocks[j * 7919 % c.blocks.size()];
        if (b.bottom > .08 || b.top < .55)
            continue;
        const auto kind = b.bottom < -.099 && b.bottom > -.101 ? ImpactKind::Building : ImpactKind::Wall;
        if (reached[int(kind)] >= goal)
            continue;
        const auto& ring = b.outline;
        V a = ring.pts.back();
        for (V end : ring.pts) {
            if ((end - a).len() > 1.2) {
                const V mid = (end + a) * .5, n = (end - a).cw().unit();
                test(kind, mid, ring.contains(mid + n * .001) ? n * -1. : n);
                break;
            }
            a = end;
        }
    }
    for (const auto& fence : c.fences) {
        const V n = (fence.b - fence.a).cw().unit();
        test(ImpactKind::Fence, (fence.b + fence.a) * .5 + n * .156, n);
    }
    std::cout << "Map id=" << id << " trees/poles/walls/buildings/rails";
    for (int k = 1; k <= 5; ++k) {
        std::cout << " " << reached[k];
        check(reached[k] == goal, "map sample count", id, {double(k), double(reached[k])});
    }
    std::cout << "\n";
}
}

int main() {
    std::ifstream map("Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(map)), {});
    City campus, course;
    if (!campus.load(bytes.data(), bytes.size()) || !Course{}.load(course))
        return 2;
    for (int id : {-1, 0, 1, 2}) {
        for (double dt : {1. / 144., 1. / 60., 1. / 30., .25}) {
            frontal(course, id, {0., 0.}, {-1., 0.}, ImpactKind::Wall, dt);
            frontal(course, id, {20., 0.}, {-1., 0.}, ImpactKind::Building, dt);
            frontal(course, id, {-.13, -50.}, {-1., 0.}, ImpactKind::Tree, dt);
            frontal(course, id, {-.03, -75.}, {-1., 0.}, ImpactKind::Pole, dt);
            frontal(course, id, {-.94, -125.}, {-1., 0.}, ImpactKind::Vehicle, dt);
        }
        glancing(course, id);
        clearance(course, id);
        edgeCases(course, id);
        realMap(campus, id);
    }
    randomSweeps(course);
    std::cout << checks << " checks, " << errors << " failures\n";
    return errors ? 1 : 0;
}
