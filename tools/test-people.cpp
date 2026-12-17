// Deterministic production movement + dynamic actors. Run tools/test-people.cmd.
#include "PeopleSweep.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <random>

namespace {
using namespace nl;
int checks = 0, errors = 0;

void expect(bool yes, const char* what) {
    ++checks;
    if (!yes && ++errors < 24)
        std::cerr << "FAIL " << what << '\n';
}

struct Map {
    std::vector<uint8_t> bytes{'N', 'L', '1', '2'};

    template <class T> void put(T x) {
        const auto p = reinterpret_cast<const uint8_t*>(&x);
        bytes.insert(bytes.end(), p, p + sizeof(x));
    }

    void values(std::initializer_list<float> v) {
        for (float x : v)
            put(x);
    }

    bool load(City& city) {
        put(2);
        put(4);
        values({8, -50, 8.005f, -50, 8.005f, -30, 8, -30, 5, 0}); // 5 mm wall
        put(4);
        values({-25, -100, 25, -100, 25, -80, -25, -80, 3.2f, 2.5f});
        for (int i = 0; i < 6; ++i)
            put(0);
        put(1);
        put(2);
        values({-130, 0, 130, 0, 4});
        put(0);
        put(7);
        for (char ch : std::string("footway"))
            put(ch);
        for (int i = 0; i < 8; ++i)
            put(0);
        return city.load(bytes.data(), bytes.size());
    }
};

LifeActor actorAt(V p, LifeKind kind = LifeKind::Walker) {
    LifeActor a;
    a.kind = kind;
    a.pose = {p, .055, 0.};
    a.id = 1;
    return a;
}

void setup(Run& r, int id, V p, double speed, bool free = true) {
    if (free)
        r.enableRoam();
    r.driving = id;
    auto& car = r.cars[id];
    car.pose = {p, .055, tau * .25};
    car.vel = {speed, 0.};
    car.speed = speed;
}

void geometry() {
    Vehicle v;
    const Pose from{{-12., 0.}, .055, tau * .25}, to{{12., 0.}, .055, tau * .25};
    const auto k = LifeKind::Walker;
    auto a = actorAt({0., 0.});
    const auto hit = people::cast(v, from, to, k, a.pose, a.pose);
    expect(hit.hit() && std::abs(hit.t - (12. - 2.31 - .305) / 24.) < 1e-5 && hit.normal.x > .999,
           "front timing");
    const auto rear = people::cast(v, to, from, k, a.pose, a.pose);
    expect(rear.hit() && rear.normal.x < -.999, "reverse sweep");
    Pose p{{0., -4.}, .055, 0.}, q{{0., 4.}, .055, 0.};
    expect(people::cast(v, from, to, k, p, q).hit(), "both trajectories cross between samples");
    p.h = q.h = 4.;
    expect(!people::cast(v, from, to, k, p, q).hit(), "separate levels");
    p = {{0., 1.80}, .055, 0.};
    expect(!people::cast(v, from, to, k, p, p).hit(), "side clearance");
    expect(people::cast(v, from, to, LifeKind::Rider, p, p).hit(), "rider front tyre");
    p = {{2.25, .99}, .055, 0.};
    q = {{2.25, 4.}, .055, 0.};
    Pose mid{{0., 0.}, .055, tau * .25};
    expect(people::cast(v, mid, mid, k, q, p).hit(), "front corner outside old capsule");
    Pose turned = mid;
    turned.ang += .07;
    p = {{2.23, 1.36}, .055, 0.};
    expect(people::cast(v, mid, turned, k, p, p).hit(), "turning overhang");
}

struct Result {
    double peak = 0, travel = 0, time = 0;
};

Result scenario(const City& c, int id, LifeKind kind, double speed, double dt, double z, bool free = true) {
    Run r(c);
    const double sign = speed < 0. ? -1. : 1.;
    setup(r, id, {-(r.cars[id].halfLength() + 1.08) * sign, z}, speed, free);
    auto& v = r.cars[id];
    LifeActor a = actorAt({0., z}, kind);
    Commands keys;
    keys.people = {&a, 1};
    keys.sprint = true;
    Result result;
    int started = 0;
    bool active = false, stood = false;
    for (double t = 0.; t < 3.25; t += dt) {
        a.reaction.swept = false;
        r.tick(dt, keys);
        if (a.reaction.active && !active)
            ++started;
        if (active && !a.reaction.active)
            stood = true;
        active = a.reaction.active;
        if (a.lift > .00001)
            result.time += dt;
        result.peak = std::max(result.peak, a.lift);
        expect(std::isfinite(a.pose.h + a.pose.p.x + a.pose.p.z) && a.pose.h >= .05499, "valid height");
        expect(!c.blocked(a.pose.p, a.pose.h, people::radius(kind), people::height(kind)), "world penetration");
        expect(!people::cast(v, v.pose, v.pose, kind, a.pose, a.pose).hit(), "vehicle penetration");
        if (z == -40.)
            expect(a.pose.p.x < 7.70, "thin wall");
        if (z == -90.)
            expect(a.pose.h + people::height(kind) <= 2.50001, "low ceiling");
        if (stood)
            break;
    }
    expect(started == 1 && stood, "single contact then rise");
    expect(a.lift == 0. && a.tumble == 0. && a.stumble == 0., "animation settles");
    result.travel = sign * a.pose.p.x;
    expect(result.travel > .04, "movement follows impact");
    return result;
}

void transitions(const City& c) {
    for (double dt : {.25, .1, 1. / 30., 1. / 60., 1. / 144.}) {
        for (LifeKind k : {LifeKind::Walker, LifeKind::Runner, LifeKind::Rider}) {
            const auto fast = scenario(c, 0, k, 68., dt, 0.);
            const auto slow = scenario(c, 0, k, 2.3, dt, 0., false);
            const auto medium = scenario(c, 0, k, 9., dt, 0., false);
            expect(fast.peak > 1.85 && fast.travel > 7. && fast.time > .74, "visible high speed arc");
            expect(slow.peak == 0. && slow.time == 0. && slow.travel < 1., "low speed stagger");
            expect(medium.peak > 0. && medium.peak < fast.peak && medium.travel < fast.travel,
                   "scales with speed");
            expect(scenario(c, 0, k, -14., dt, 0.).peak > .5, "reverse");
            expect(scenario(c, 1, k, 18., dt, 0.).peak > .5, "scooter");
            expect(scenario(c, 2, k, 31., dt, 0.).peak > .5, "shuttle");
            scenario(c, 0, k, 65., dt, -40.);
            scenario(c, 0, k, 65., dt, -90.);
        }
    }
}

void special(const City& c) {
    Run r(c);
    setup(r, 0, {0., -40.}, 60.);
    LifeActor a = actorAt({8.55, -40.});
    Commands keys;
    keys.people = {&a, 1};
    keys.sprint = true;
    r.tick(.25, keys);
    expect(!a.reaction.active && a.pose.p.x == 8.55, "cannot touch through a wall");
    setup(r, 0, {0., 0.}, 60.);
    a = actorAt({8., 0.});
    a.pose.h = 4.;
    r.tick(.25, keys);
    expect(!a.reaction.active, "overpass ignored");
    setup(r, 0, {0., 0.}, 60.);
    a = actorAt({8., 0.}, LifeKind::Car);
    r.tick(.25, keys);
    expect(!a.reaction.active, "do not animate traffic as people");
    setup(r, 0, {0., 0.}, 0.);
    r.cars[0].vel = {0., 14.};
    a = actorAt({1.8, 1.62});
    r.tick(.1, keys);
    expect(a.reaction.active && a.pose.p.z > 1.62, "side contact");
    setup(r, 0, {0., 0.}, 28.);
    a = actorAt({8., 1.63});
    a.motion = {0., -4.};
    r.tick(.25, keys);
    expect(a.reaction.active, "moving crossing from outside the swept lane");
    setup(r, 0, {0., 0.}, 35.);
    a = actorAt({3., 0.});
    a.reaction.cooldown = .5;
    r.tick(.1, keys);
    expect(!a.reaction.active && r.focus().p.x < .39, "cooldown preserves separation");
    setup(r, 0, {0., 0.}, 30.);
    std::array<LifeActor, 2> crowd{actorAt({7., 0.}), actorAt({4., 0.})};
    crowd[1].id = 2;
    keys.people = crowd;
    r.tick(.05, keys);
    expect(crowd[1].reaction.active && !crowd[0].reaction.active, "earliest person independent of list order");
}

void population(const City& c) {
    Run r(c);
    r.place({0., 0.}, 0.);
    CampusLife life(c);
    life.tick(.01, r);
    auto nearest = std::min_element(life.actors.begin(), life.actors.end(), [](const auto& a, const auto& b) {
        return std::abs(a.pose.p.x) < std::abs(b.pose.p.x);
    });
    expect(nearest != life.actors.end(), "route produced pedestrians");
    if (nearest == life.actors.end())
        return;
    const auto id = nearest->id;
    const V origin = nearest->pose.p;
    setup(r, 0, origin - V{3.25, 0.}, 16.);
    life.pauseActor(id, 8.);
    bool airborne = false, restored = false;
    V previous = origin;
    for (int f = 0; f < 960; ++f) {
        Commands k;
        k.people = life.actors;
        r.tick(1. / 60., k);
        life.tick(1. / 60., r);
        const auto it =
            std::find_if(life.actors.begin(), life.actors.end(), [&](const auto& a) { return a.id == id; });
        if (it == life.actors.end()) {
            expect(false, "actor stays present");
            break;
        }
        expect((it->pose.p - previous).len() < .35, "continuous movement during recovery");
        previous = it->pose.p;
        airborne |= it->lift > .02;
        if (f == 14) {
            r.driving = -1;
            r.player = {origin - V{6., 0.}, .055, 0.};
        }
        if (airborne && !it->reaction.active && !it->reaction.returning && it->speed > .1) {
            restored = true;
            break;
        }
    }
    expect(airborne && restored, "live actor resumes route after driver exits");
}

// A missed crossing once let an older extrapolation hide a real wheel
// touching the turning bumper. Keep a mix of heading changes, opposite-
// direction travel, and long-delta frames, with repeatable initial states.
void randomAngles() {
    City open;
    std::mt19937 rng(42);
    auto random = [&](double low, double high) {
        return std::uniform_real_distribution<double>(low, high)(rng);
    };
    int frames = 0, contacts = 0;
    for (int i = 0; i < 6500; ++i) {
        Run r(open);
        r.enableRoam();
        r.driving = i % 3;
        auto& v = r.cars[r.driving];
        v.pose = {{0., 0.}, .055, random(-3., 3.)};
        v.speed = random(-22., 65.);
        v.vel = front(v.pose.ang) * v.speed + right(v.pose.ang) * random(-11., 11.);
        const V heading = v.vel.unit();
        auto a = actorAt(heading * random(2.1, 5.1) + heading.cw() * random(-2., 2.), LifeKind(i / 3 % 3));
        a.pose.ang = random(-3., 3.);
        a.motion = front(a.pose.ang) * random(0., a.kind == LifeKind::Rider ? 6. : 2.);
        const double dt = 1. / std::array<double, 6>{4., 7., 13., 30., 60., 144.}[i / 9 % 6];
        if (people::cast(v, v.pose, v.pose, a.kind, a.pose, a.pose, .1).hit())
            continue;
        Commands k;
        k.people = {&a, 1};
        k.sprint = true;
        k.throttle = v.speed > 0. ? .25 : -.2;
        k.steer = random(-1., 1.);
        bool reacted = false;
        for (int j = 0; j < std::ceil(1.1 / dt); ++j) {
            a.reaction.swept = false;
            r.tick(dt, k);
            ++frames;
            if (a.reaction.active && !reacted) {
                ++contacts;
                reacted = true;
            }
            expect(!people::cast(v, v.pose, v.pose, a.kind, a.pose, a.pose).hit(),
                   "oblique contact separation");
        }
    }
    expect(contacts > 2000, "random sample includes enough contacts");
    std::cout << frames << " oblique frames, " << contacts << " reactions\n";
}

// Select live actors on real paths. Require them to survive a pool refresh,
// land on the right level, and continue walking/riding without a teleport.
void standTests(const City& city) {
    constexpr uint32_t id = 0x610001u;
    const Pose home{{0., 0.}, .075, 0.};
    for (int type : {0, 1, 2}) {
        for (double angle : {0., .72, 1.49}) {
            Run r(city);
            auto& v = r.cars[type];
            v.pose = home;
            v.pose.ang = angle;
            v.pose.h = .055;
            LifeActor actor;
            r.player = {{0., 4.}, .055, 0.};
            people::stand(r, actor, home, id, .016);
            expect(actor.id == id && actor.reaction.returning && !actor.reaction.active, "waiting after load");
            const auto wait = actor.pose.p;
            for (int f = 0; f < 90; ++f) {
                Pose toward = home;
                toward.ang = .1 * f;
                people::stand(r, actor, toward, id, .016);
                expect(!people::occupiedStand(r, actor.pose) && actor.speed == 0. &&
                           (actor.pose.p - wait).size2() < 1e-12,
                       "no jitter by parked vehicle");
            }
            v.pose.p = {0., 8.};
            for (int f = 0; f < 240; ++f) {
                const auto old = actor.pose;
                people::stand(r, actor, home, id, .016);
                expect((actor.pose.p - old.p).len() < .031, "gradual return after car leaves");
            }
            expect(!actor.reaction.returning && (actor.pose.p - home.p).size2() < 1e-12,
                   "resumes story position");
            auto destination = home;
            destination.p = v.pose.p;
            people::stand(r, actor, destination, id, .016);
            expect(actor.reaction.returning && !people::occupiedStand(r, actor.pose),
                   "changed meeting position");
        }
    }
    // The synthetic course is outside the campus perimeter. An ordinary
    // e-bike attempting to move here is denied on every physics substep.
    Run r(city);
    setup(r, 1, {0., 0.}, 0., false);
    LifeActor officer;
    const Pose gate{{2.5, 0.}, .055, 0.};
    people::stand(r, officer, gate, id, .016);
    people::launch(officer, {1., 0.}, {16., 0.}, {2.5, 0.});
    Commands key;
    key.throttle = 1.;
    key.stationary = {&officer, 1};
    bool denied = false, rose = false;
    for (int f = 0; f < 90; ++f) {
        people::stand(r, officer, gate, id, 1. / 30.);
        r.tick(1. / 30., key);
        denied |= r.bikeBoundary;
        rose |= officer.lift > .3;
        expect(r.focus().p.size2() < 1.e-12, "no gate bypass");
    }
    expect(denied && rose && !officer.reaction.active && officer.lift == 0.,
           "landing continues during boundary stop");
}

void realMap() {
    City city;
    std::ifstream in("Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
    if (!city.load(bytes.data(), bytes.size())) {
        expect(false, "real routes.dat");
        return;
    }
    // Probe all real duty posts and all three waiting roommates with a
    // parked sedan occupying their assigned location during initialization.
    for (int i = -3; i < int(city.guards.size()); ++i) {
        Run parked(city);
        LifeActor a;
        const int j = i + 3;
        const V p = i < 0 ? V{-1528.41 + j * 1.045, 253.49 - .178 * j} : city.guards[i].stand;
        const Pose home{p, city.ground(p).h + .026, 0.};
        parked.cars[0].pose = home;
        parked.player = home;
        people::stand(parked, a, home, 0x610000u + j, .016);
        expect(a.reaction.returning && !people::occupiedStand(parked, a.pose), "real occupied post after load");
        expect(!city.blocked(a.pose.p, a.pose.h, .305, 1.81), "legal waiting pose");
    }
    for (double angle : {0., .72, 1.49}) {
        Run parked(city);
        parked.cars[0].pose = {{-1527.365, 253.312}, .055, angle};
        std::array<LifeActor, 3> friends{};
        for (int j = 0; j < 3; ++j) {
            const Pose home{{-1528.41 + j * 1.045, 253.49 - .178 * j}, .075, 0.};
            people::stand(parked, friends[j], home, 0x610000u + j, .016);
            expect(!people::occupiedStand(parked, friends[j].pose), "plaza group car clearance");
            for (int k = 0; k < j; ++k)
                expect((friends[j].pose.p - friends[k].pose.p).len() > .8, "plaza group spacing");
        }
    }
    int contacts = 0, rejoined = 0;
    for (V place :
         {V{-1171.5, 464.6}, V{-1348, 410}, V{-1527, 253}, V{-1797, 209}, V{-2373, 466}, V{-2864, 560},
          V{-2180, 481}, V{-2860, 745}, V{-1110, 437}, V{-1543, 326}, V{-2971, 316}, V{-2292, 469}}) {
        for (int n = 0; n < 3; ++n) {
            Run r(city);
            r.place(place, 0.);
            r.enableRoam();
            CampusLife life(city);
            life.tick(.04, r);
            LifeActor* selected = nullptr;
            V start{};
            double best = 1e9;
            for (auto& a : life.actors) {
                if (!people::target(a.kind) || (n == 1) != (a.kind == LifeKind::Rider))
                    continue;
                const V f = front(a.pose.ang), p = a.pose.p - f * (n == 1 ? 3.55 : 3.03);
                bool ok = true;
                for (int j = -5; j <= 5; ++j) {
                    const V q = p + f * (j * .31);
                    if (city.blocked(q, a.pose.h, .975, 1.45) || city.ground(q, a.pose.h).wet) {
                        ok = false;
                        break;
                    }
                }
                const double d2 = (a.pose.p - place).size2();
                if (ok && d2 < best) {
                    start = p;
                    best = d2;
                    selected = &a;
                }
            }
            if (!selected)
                continue;
            const uint32_t id = selected->id;
            r.driving = 0;
            auto& v = r.cars[0];
            v.pose = {start, selected->pose.h, selected->pose.ang};
            v.speed = n == 0 ? 30. : n == 1 ? 19. : 6.;
            v.vel = front(v.pose.ang) * v.speed;
            bool touched = false;
            V last = selected->pose.p;
            for (int frame = 0; frame < 900; ++frame) {
                Commands k;
                k.people = life.actors;
                k.brake = frame > 3;
                r.tick(1. / 60., k);
                life.tick(1. / 60., r);
                auto it = std::find_if(life.actors.begin(), life.actors.end(),
                                       [&](const auto& a) { return a.id == id; });
                if (it == life.actors.end()) {
                    expect(false, "actor still tracked");
                    break;
                }
                if (it->reaction.active && !touched) {
                    touched = true;
                    ++contacts;
                }
                expect((it->pose.p - last).len() < .36, "no teleport on real paths");
                last = it->pose.p;
                if (touched && !it->reaction.active && !it->reaction.returning) {
                    ++rejoined;
                    break;
                }
                if (it->reaction.active) {
                    expect(!people::cast(v, v.pose, v.pose, it->kind, it->pose, it->pose).hit(),
                           "real vehicle clearance");
                    expect(!city.blocked(it->pose.p, it->pose.h, people::radius(it->kind),
                                         people::height(it->kind)),
                           "real course clearance");
                }
                if (frame == 10 && !touched)
                    break;
            }
        }
    }
    expect(contacts >= 20 && rejoined == contacts, "live actors return to a legal route");
    std::cout << contacts << " live contacts, " << rejoined << " returned to routes\n";
}
}

int main() {
    City c;
    if (!Map{}.load(c)) {
        std::cerr << "bad map\n";
        return 2;
    }
    geometry();
    transitions(c);
    special(c);
    population(c);
    standTests(c);
    randomAngles();
    realMap();
    std::cout << checks << " people checks, " << errors << " failures\n";
    return errors ? 1 : 0;
}
