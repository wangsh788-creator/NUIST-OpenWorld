// Standalone C++20 checks for the optional destruction overlay.
#include "CampusSim.h"
#include <fstream>
#include <iostream>
#include <iterator>
using namespace nl;

namespace {
int checks = 0, errors = 0;

void check(bool ok, const char* what) {
    ++checks;
    if (!ok && ++errors <= 40)
        std::cerr << "FAIL " << what << "\n";
}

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

    void wall(float x, float z, float w, float d, float top = 8.f, float base = 0.f) {
        write(4);
        numbers({x, z, x + w, z, x + w, z + d, x, z + d, top, base});
    }

    bool load(City& c) {
        write(13);
        wall(0, -20, 12, 40, 14, -.1f);
        wall(-.11f, -20.11f, 12.22f, 40.22f, 1.03f, -.1f);
        wall(-.42f, -4, .4f, 8, 3.735f, -.1f);
        wall(-.645f, -.08f, .33f, .16f, 3.74f, -.1f);
        wall(-.56f, .19f, .08f, .079f, 2.09f, .99f);
        wall(-.56f, -.269f, .08f, .079f, 2.09f, .99f);
        wall(-2.24f, -4.41f, 2.4f, 8.82f, 4.125f, 3.795f);
        wall(0, -45, .005f, 18);
        wall(0, -67, .25f, 18, .86f);
        wall(0, -89, .25f, 18, 6.4f, 3.75f);
        wall(0, -114, .25f, 20, 7.f, .6f);
        wall(0, -139, .25f, 19, 8.f, 0.f);
        write(8);
        numbers({30, -20, 42, -20, 42, -5, 35, -5, 35, 5, 42, 5, 42, 20, 30, 20, 12, -.1f});
        write(259);
        for (int j = 0; j < 258; ++j)
            numbers({60.f + 12.f * j, 0, .25f, 3.65f, 0});
        numbers({60, -20, .105f, 7.54f, 0});
        for (int i = 0; i < 5; ++i)
            write(0);
        write(1);
        write(2);
        numbers({-120, 0, 120, 0, 6});
        for (int i = 0; i < 10; ++i)
            write(0);
        return c.load(data.data(), data.size());
    }
};

ImpactContact strike(const City& c, V p, V n, int id = 0, double speed = 22.2, double dt = 1. / 60.,
                     bool roam = true, double angle = 0.) {
    Run r(c);
    if (roam)
        r.enableRoam();
    n = n.unit();
    const auto f = front((n * -1.).yaw() + angle);
    const double half = id < 0 ? .287 : r.cars[id].halfLength(),
                 radius = id < 0 ? .287 : r.cars[id].halfWidth();
    const V from = p + n * radius - f * (half - radius + 2.38);
    r.place(from, f.yaw());
    r.driving = id;
    Commands cmd;
    cmd.sprint = true;
    cmd.view = f.yaw();
    if (id < 0) {
        r.walking = f * 9.;
        cmd.throttle = 1.;
    } else {
        auto& car = r.cars[id];
        car.pose = r.player;
        car.vel = f * speed;
        car.speed = speed;
    }
    for (int i = 0; i < int(2. / dt); ++i) {
        r.tick(dt, cmd);
        if (r.impact > .02)
            return r.contact;
    }
    return {};
}

void traverse(const City& c, const BreakSite& s) {
    const V n = s.normal, u = s.across();
    const auto clear = [&](double x, double into, double h = .055, double r = .287) {
        return !c.blocked(s.point + u * x - n * into, h, r, 1.73);
    };
    check(clear(0., .15) && clear(1.68, .2) && clear(-1.68, .2), "opening and shoulders are clear");
    const double flank = s.through ? .002 : .36;
    check(!clear(2.58, flank) && !clear(-2.58, flank), "neighbouring material is still solid");
    if (!s.through) {
        check(clear(0., s.depth - .32) && !clear(0., s.depth + .12), "room has a solid back");
        check(!clear(0., 1., 3.4) && c.covered({s.point - n, 1., 0.}), "lintel, ceiling and cover");
        const Pose in{s.point - n, 1.54, 0.}, out{s.point + n * 2., 1.54, 0.},
            behind{s.point - n * 5., 1.54, 0.};
        check(c.cameraFraction(in, out) > .99 && c.cameraFraction(in, behind) < .72,
              "camera sees opening but not through back");
    }
    Run r(c);
    r.enableRoam();
    Commands walk;
    walk.view = (n * -1.).yaw();
    walk.throttle = 1.;
    walk.sprint = true;
    r.place(s.point + n * 1.1, walk.view);
    for (int i = 0; i < 40; ++i)
        r.tick(1. / 60., walk);
    const double into = -(r.focus().p - s.point).dot(n);
    if (s.through)
        check(into > 2.65, "walk through gap");
    else
        check(into > s.depth - .31 && into < s.depth - .27, "stop inside room at rear");
    for (int i = 0; i < 58; ++i) {
        walk.view = n.yaw();
        r.tick(1. / 60., walk);
    }
    check((r.focus().p - s.point).dot(n) > .42, "walk back out");
}

void synthetic(City& c) {
    const V n{-1., 0.}, door{-.645, 0.}, thin{0., -36.}, tree{59.75, 0.};
    check(strike(c, door, n).broken < 0 && c.blocked({1., 0.}, .055, .287, 1.73), "default immutable city");
    DamageField story, roam;
    c.damage = &story;
    for (int id : {-1, 1})
        for (V p : {door, thin, tree})
            check(strike(c, p, n, id).broken < 0, "walker or scooter safe");
    for (V p : {door, thin, tree})
        check(strike(c, p, n, 0, 5.).broken < 0, "low speed safe");
    check(strike(c, thin, n, 0, 22., 1. / 60., true, 1.34).broken < 0, "graze measures normal speed");
    for (V p : {V{0., -58.}, V{0., -80.}, V{0., -104.}, V{59.895, -20.}})
        check(strike(c, p, n).broken < 0, "steps, overheads, platforms and lamps stay intact");
    story.allowWall = [](const BreakSite&) {
        return false;
    };
    check(strike(c, door, n).broken < 0 && story.sites.empty(), "renderer can veto unsupported surfaces");
    story.allowWall = {};
    auto hit = strike(c, door, n, 0, 21., 1. / 60., false);
    check(hit.kind == ImpactKind::Building && hit.index == 3 && hit.broken == 0,
          "real contact identifies door layer");
    if (story.sites.empty())
        return;
    const auto first = story.sites[0];
    check(!first.through && first.width == 4.2 && first.depth == 3.65, "door and exterior form one recess");
    traverse(c, first);
    check(c.blocked({-.5, .2}, 3.9, .1, .1), "canopy unchanged");
    check(strike(c, door, n).broken < 0 && story.sites.size() == 1, "cannot dig through artificial rear");
    check(strike(c, {-.11, 10.}, n).broken == 1 && !c.blocked({2., 0.}, .055, .28, 1.7),
          "two holes on one building");
    check(strike(c, {30., 0.}, n).broken == 2 && !c.blocked({39., 0.}, .055, .28, 1.7) &&
              c.blocked({34.5, 0.}, .055, .28, 1.7),
          "concave footprint retains original courtyard");
    hit = strike(c, thin, n);
    check(hit.broken >= 0 && story.sites.back().through, "five millimetre wall opens");
    if (hit.broken >= 0)
        traverse(c, story.sites.back());
    check(c.blocked({0., -36.}, 3.6, .2, .2), "upper material not removed");
    hit = strike(c, tree, n);
    check(hit.broken >= 0 && story.down(0), "tree fell");
    check(!c.blocked({60., 0.}, 1., .18, .5) && c.blocked({63., 0.}, .055, .18, 1.73),
          "upright trunk gone, log remains");
    check(strike(c, {63., -.22}, {0., -1.}).broken < 0, "same log cannot break twice");
    c.damage = &roam;
    check(c.blocked({60., 0.}, 1., .18, .5) && !c.blocked({63., 0.}, .055, .18, 1.73) &&
              c.blocked({1., 0.}, .055, .287, 1.73),
          "independent story and F5 worlds");
    for (const auto& saved : story.sites)
        check(c.restoreBreak(saved), "restore a recorded change");
    check(!c.restoreBreak(first) && roam.sites.size() == story.sites.size(), "reject duplicate records");
    roam.clear();
    for (int i = 0; i < 7; ++i) {
        auto bad = first;
        if (i == 0)
            bad.height = 100.;
        if (i == 1)
            bad.depth = 100.;
        if (i == 2)
            bad.index = 10000000;
        if (i == 3)
            bad.point.x = std::numeric_limits<double>::quiet_NaN();
        if (i == 4)
            bad.normal = {};
        if (i == 5)
            bad.speed = -4.;
        if (i == 6)
            bad.kind = ImpactKind::Pole;
        check(!c.restoreBreak(bad) && roam.sites.empty(), "reject invalid save without mutation");
    }
    for (int j = 0; j <= DamageField::limit; ++j) {
        const V p = tree + V{12. * j, 0.};
        const auto event = strike(c, p, n);
        check(j < DamageField::limit ? event.broken == j : event.broken == -1, "bounded session");
        if (j < DamageField::limit)
            check(c.blocked(p + V{4.1, 0.}, .055, .18, 1.73), "log spans grid boundaries");
    }
    roam.clear();
    check(!roam.down(0) && c.blocked({60., 0.}, 1., .18, .5), "reset restores city");
    c.damage = nullptr;
}

void repair(City& c) {
    DamageField field;
    c.damage = &field;
    Run r(c);
    const V n{-1., 0.};
    check(!r.mayRepair(), "nothing to repair");
    check(strike(c, {59.75, 0.}, n).broken == 0, "repair fixture tree");
    r.place({59.48, 0.}, 0.);
    check(r.postureFits(r.player, 0) && !r.mayRepair(), "standing trunk wider than fallen log");
    r.place({60., 0.}, 0., 1.);
    check(!c.blocked(r.player.p, 1., .287, 1.73) && !r.mayRepair(), "jump over stump");
    r.place({63., 0.}, 0., 1.);
    check(r.mayRepair(), "removing the distal log does not add a wall");
    r.place({51., 5.}, 0.);
    for (int id : {0, 1, 2}) {
        auto& v = r.cars[id];
        v.pose = {{60. - v.halfLength() - .235, 0.}, .055, tau * .25};
        check(!r.mayRepair(), "parked bumper intersects standing trunk");
        v.pose = {{60., v.halfWidth() + .234}, .055, tau * .25};
        check(!r.mayRepair(), "parked side intersects standing trunk");
        v.pose.p.z += .05;
        check(r.mayRepair(), "parallel vehicle clears trunk");
        v.pose = v.home;
    }
    check(strike(c, {0., -36.}, n).broken == 1, "repair fixture thin");
    r.place({-.74, -36.}, tau * .25);
    check(r.mayRepair() && r.requestPosture(2), "stand clear before crawling");
    r.posture.advance(1.);
    check(r.postureFits(r.player, 2) && !r.mayRepair(), "crawl across front");
    r.place({.74, -36.}, tau * .25);
    check(r.requestPosture(2) && !r.mayRepair(), "feet crossing rear during transition");
    r.place({-8., -32.}, 0.);
    auto& v = r.cars[2];
    v.pose = {{1., -36.}, .055, tau * .25};
    check(!r.mayRepair(), "long capsule crosses a five millimetre wall");
    v.pose = v.home;
    check(strike(c, {-.42, 1.62}, n).broken == 2, "repair fixture side of doorway");
    r.place({-.87, 0.}, 0.);
    check(r.postureFits(r.player, 0) && !r.mayRepair(), "restored jamb ahead of impact plane");
    r.place({-1.12, 0.}, 0.);
    check(r.mayRepair(), "safe in front of returning door");
    field.clear();
    check(!r.mayRepair() && r.postureFits(r.player, 0), "repair complete");
    c.damage = nullptr;
}

void dismount(City& c) {
    DamageField state;
    state.allowFence = true;
    c.damage = &state;
    for (int id : {0, 2})
        for (double hz : {24., 60., 144.}) {
            state.clear();
            Run r(c);
            r.enableRoam();
            auto& v = r.cars[id];
            const V n = V{.297384, .954758}.unit();
            const double yaw = id ? (n * -1.).yaw() - .18 : 1.422174 + .18;
            const V start = id ? V{-1552.781108, 416.021442} + n * v.halfWidth() -
                                     front(yaw) * (v.halfLength() - v.halfWidth() + 2.38)
                               : V{-1372.648307, 1.694475};
            r.place(start, yaw, .055);
            r.driving = id;
            v.pose = r.player;
            v.speed = id ? 15.3 : 22.2;
            v.vel = front(yaw) * v.speed;
            for (int j = 0; j < 22 && state.sites.empty(); ++j)
                r.tick(1. / hz, {});
            check(!state.sites.empty(), "oblique production break");
            for (int j = 0; j < int(hz * 1.32); ++j)
                r.tick(1. / hz, {});
            check(r.interact() && r.player.h <= v.pose.h + .48, "exit stays at ground level");
            check(r.interact(id), "can reboard after dismount beside opening");
        }
    c.damage = nullptr;
}

void chain() {
    Course data;
    data.write(6);
    for (int j = 0; j < 6; ++j)
        data.wall(7.5f * j, -10.f, .005f, 20.f);
    data.write(0);
    for (int i = 0; i < 5; ++i)
        data.write(0);
    data.write(1);
    data.write(2);
    data.numbers({-120, 0, 120, 0, 6});
    for (int i = 0; i < 10; ++i)
        data.write(0);
    City city;
    if (!city.load(data.data.data(), data.data.size())) {
        check(false, "chain fixture");
        return;
    }
    DamageField state;
    city.damage = &state;
    for (int id : {0, 2})
        for (double hz : {4., 24., 60., 144.}) {
            state.clear();
            Run r(city);
            r.enableRoam();
            auto& v = r.cars[id];
            Commands cmd;
            cmd.sprint = true;
            cmd.throttle = 1.;
            for (int pass : {1, -1}) {
                r.place({pass == 1 ? -5. : 42.5, 0.}, pass * tau * .25);
                r.driving = id;
                v.pose = r.player;
                v.speed = id ? 15.3 : 22.2;
                v.vel = front(v.pose.ang) * v.speed;
                for (int j = 0; j < 7 * hz && (pass == 1 ? v.pose.p.x < 41. : v.pose.p.x > -4.); ++j) {
                    r.tick(1. / hz, cmd);
                    if (r.contact.broken >= 0)
                        check(pass == 1 && v.vel.x > 0., "retained speed through broken panel");
                }
                check(state.sites.size() == 6 && v.pose.p.x * pass > (pass == 1 ? 40. : 3.),
                      "six barriers pass both directions");
                check(r.mayRepair(), "all six clear after crossing");
            }
        }
}

void lintel(City& c) {
    DamageField state;
    c.damage = &state;
    const V n = V{.135378, .990794}.unit();
    const auto hit = strike(c, V{-1565.510010, 62.979998} + n * .645, n);
    check(hit.broken == 0, "production lintel break");
    if (hit.broken == 0) {
        const auto& s = state.sites[0];
        const double yaw = (s.normal * -1.).yaw() + .192 * 29, pitch = -1.12, len = 6.97 * .66;
        const Pose pivot{s.point - s.normal * (s.depth - 2.322), s.base + 1.47, 0.};
        const Pose desired{pivot.p - front(yaw) * (std::cos(pitch) * len), pivot.h - std::sin(pitch) * len, 0.};
        const double f = c.cameraFraction(pivot, desired, .1);
        check(f > .25 && mix(pivot.h, desired.h, f) < s.base + s.height - .047,
              "camera stops beneath overlapping lintels");
    }
    c.damage = nullptr;
}

void production(City& c) {
    struct Sample {
        V point, normal;
        ImpactKind kind;
    };

    const Sample tests[] = {
        {{-1579.385484, 258.357570}, {-.136572, .990630}, ImpactKind::Tree},
        {{-1644.019958, 269.380005}, {.166179, .986096}, ImpactKind::Wall},
        {{-1536.25 + .645 * .189710, 141.764999 + .645 * .981840}, {.189710, .981840}, ImpactKind::Building},
        {{-1533.991620, 414.075859}, {-.042438, .999099}, ImpactKind::Fence}};
    DamageField state;
    c.damage = &state;
    auto fence = tests[3];
    check(strike(c, fence.point, fence.normal).broken < 0, "perimeter requires explicit opt-in");
    state.allowFence = true;
    check(strike(c, fence.point, fence.normal, 0, 22., 1. / 60., false).broken < 0,
          "story perimeter always protected");
    for (auto sample : tests)
        for (int id : {0, 2})
            for (double dt : {1. / 144., 1. / 60., 1. / 30., .2}) {
                state.clear();
                const auto hit = strike(c, sample.point, sample.normal, id, id ? 15.3 : 22.2, dt);
                check(hit.kind == sample.kind && hit.broken == 0 && state.sites.size() == 1,
                      "production collision at multiple frame rates");
                if (state.sites.empty())
                    continue;
                const auto spot = state.sites[0];
                Run r(c);
                r.place(spot.point, 0., spot.kind == ImpactKind::Tree ? 1. : .055);
                check(!r.mayRepair(), "production repair occupied");
                r.place(spot.point + spot.normal * 6., 0.);
                check(r.mayRepair(), "production repair clear");
                if (dt == 1. / 60. && id == 0)
                    std::cout << "kind " << int(spot.kind) << " id " << spot.index << " speed " << spot.speed
                              << " depth " << spot.depth << " width " << spot.width << " height " << spot.height
                              << " through " << spot.through << "\n";
                check(spot.index == hit.index && spot.normal.dot(sample.normal) > .999,
                      "physical source and visual direction");
                if (spot.kind == ImpactKind::Tree) {
                    check(!c.blocked(spot.point, 1., .1, 1.) &&
                              c.blocked((spot.point + spot.end()) * .5, .055, .1, 1.7),
                          "production fallen tree");
                } else if (spot.kind == ImpactKind::Fence) {
                    const V n = spot.normal, p = spot.point, adjacent = spot.across() * 3.4;
                    check(!c.nearFence(p, .31, .055) && !c.fenceBetween(p + n, p - n, .055) &&
                              c.fenceBetween(p + adjacent + n, p + adjacent - n, .055),
                          "only a local fence opening");
                    check(!c.blocked(p, .055, .31, 1.74), "open at rail centre");
                } else
                    traverse(c, spot);
                state.clear();
                check(c.restoreBreak(spot) && state.sites.size() == 1, "restore production changes");
            }
    c.damage = nullptr;
}
}

int main() {
    std::ifstream file("Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    const std::vector<uint8_t> data((std::istreambuf_iterator<char>(file)), {});
    City course, campus;
    if (!Course{}.load(course) || !campus.load(data.data(), data.size()))
        return 2;
    synthetic(course);
    repair(course);
    production(campus);
    dismount(campus);
    chain();
    lintel(campus);
    std::cout << checks << " checks, " << errors << " failures\n";
    return errors ? 1 : 0;
}
