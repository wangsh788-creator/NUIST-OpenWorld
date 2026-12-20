// Standalone movement regression against the same routes.dat consumed by UE.
#include "OutdoorCourt.h"
#include <fstream>
#include <iostream>
#include <iterator>
using namespace nl;

namespace {
int checks = 0, errors = 0, routes = 0;

void expect(bool ok, const char* what, int id = -1) {
    ++checks;
    if (!ok && ++errors < 24)
        std::cerr << "FAIL " << what << " " << id << "\n";
}

bool walk(Run& r, V target, double dt) {
    const double timeout = (target - r.player.p).len() / 1.56 + 2.4;
    for (double t = 0.; t < timeout; t += dt) {
        const auto delta = target - r.player.p;
        if (delta.len() < .18) {
            ++routes;
            return true;
        }
        Commands in;
        in.view = delta.yaw();
        in.throttle = clamp(delta.len() * .73, .18, 1.);
        in.sprint = true;
        r.tick(dt, in);
    }
    auto p = feng::local(r.player.p), q = feng::local(target);
    if (errors < 20)
        std::cerr << "Stuck near (" << p.x << "," << p.z << "," << r.player.h << ") heading to (" << q.x << ","
                  << q.z << ")\n";
    return false;
}

void steps(const City& c) {
    const auto entry = feng::entry(), land = feng::landing();
    expect(std::abs(c.ground(entry.p).h - entry.h) < .002, "entry grade");
    expect(std::abs(c.ground(land.p).h - land.h) < .002, "landing grade");
    expect(!c.blocked(feng::viewpoint().p, feng::deck, .36, 1.83), "viewpoint");
    for (double dx : {-5., -2.5, 0., 2.5, 5.}) {
        const auto axis = right(-feng::siteAngle) * dx;
        int count = 0;
        double h = entry.h;
        for (int k = 0; k <= 1000; ++k) {
            auto p = entry.p + axis + (land.p - entry.p) * (k * .001);
            auto q = c.ground(p, h);
            if (std::abs(q.h - h) > .001) {
                expect(q.h - h > .164 && q.h - h < .17, "one stair rise", k);
                ++count;
            }
            expect(!c.blocked(p, q.h, .332, 1.76), "stair route clear", k);
            h = q.h;
        }
        expect(count == 18 && std::abs(h - feng::deck) < .001, "eighteen risers", count);
        for (double dt : {1. / 30., 1. / 60., 1. / 120.}) {
            for (int mode : {0, 1}) {
                Run r(c);
                r.unrestricted = mode == 1;
                r.place(entry.p + axis, entry.ang);
                expect(walk(r, land.p + axis, dt) && std::abs(r.player.h - feng::deck) < .001, "ascend");
                expect(walk(r, entry.p + axis, dt) && std::abs(r.player.h - entry.h) < .001, "descend");
            }
        }
    }
    Run r(c);
    r.place(entry.p, entry.ang);
    expect(walk(r, feng::world(feng::stairsX, -65.), 1. / 60.), "between courts");
    expect(walk(r, feng::world(feng::stairsX, -38.), 1. / 60.), "between volleyball nets");
    expect(walk(r, feng::world(-6.8, 0.), 1. / 60.), "access football pitch");
    expect(walk(r, feng::world(-38.95, 0.), 1. / 60.), "access running lanes");
    expect(walk(r, feng::world(-38.95, 40.), 1. / 60.), "sprint finish");
    expect(walk(r, feng::world(-38.95, -60.), 1. / 60.), "100 m sprint");
}

void wall(const City& c) {
    const V start = feng::world(65.96, -8.01), end = feng::world(66.25, -102.19);
    const auto outward = (end - start).unit().cw() * -1.;
    for (int k = 1; k < 94; ++k) {
        const V p = start + (end - start) * (k / 94.);
        const auto outer = c.ground(p + outward);
        const auto inner = c.ground(p - outward);
        expect(std::abs((inner.h - outer.h) - 3.005) < .002, "Qinyuan wall", k);
        expect(c.blocked(p, .055, .34, 1.75) && c.blocked(p, feng::deck, .34, 1.75), "perimeter barrier", k);
        expect(c.blocked(p - outward * 2, .055, .34, 1.75), "no undercroft", k);
        expect(c.cameraFraction({p + outward * 2, 1.68, 0.}, {p - outward * 2, 1.68, 0.}) < .56,
               "outside camera stops at wall", k);
        if (k % 8 != 0)
            continue;
        Run r(c);
        r.place(p + outward * 2., (outward * -1.).yaw());
        Commands in;
        in.throttle = 1.;
        in.view = r.player.ang;
        in.sprint = true;
        for (int t = 0; t < 60; ++t)
            r.tick(1. / 60., in);
        expect((r.player.p - p).dot(outward) > .31 && r.player.h < .1, "no wall climb", k);
    }
}

void groundCourts(const City& c) {
    for (int id = feng::count; id < outdoor::count; ++id) {
        const auto loc = outdoor::position(id);
        for (int x = -7; x <= 7; ++x)
            for (int y = -14; y <= 14; ++y) {
                const auto p = outdoor::court(id, x, y);
                const auto floor = c.ground(p);
                const auto q = outdoor::relative(id, p);
                expect(outdoor::index({p, floor.h, 0}) == id, "outdoor lookup", id);
                expect(std::abs(floor.h - loc.deck) < .002, "outdoor height", id);
                expect(!c.blocked(p, floor.h, .335, 1.75), "outdoor clearance", id);
                expect(std::abs(q.x - x) + std::abs(q.z - y) < .00001, "outdoor transform", id);
            }
        for (int sign : {-1, 1}) {
            expect(c.blocked(outdoor::court(id, 0., sign * feng::postY), loc.deck, .34, 1.76), "pad", id);
            expect(c.blocked(outdoor::court(id, -.79, sign * 12.86), loc.deck + 2.91, .052, .5), "board", id);
            expect(outdoor::index({outdoor::court(id, 8., sign * 3.), loc.deck, 0}) == -1, "outside", id);
            Run r(c);
            r.place(outdoor::court(id, -8., sign * 5.), -loc.angle);
            expect(walk(r, outdoor::court(id, 0., sign * 6.), 1. / 60.), "walk onto court", id);
            expect(walk(r, outdoor::court(id, 0., -sign * 12.), 1. / 60.), "cross court", id);
        }
    }
}

void courts(const City& c) {
    for (int i = 0; i < feng::count; ++i) {
        const auto spawn = feng::spawn(i);
        expect(feng::index(spawn) == i && feng::floor(spawn), "practice spawn", i);
        expect(feng::index({spawn.p, .055, spawn.ang}) < 0, "no launch below deck", i);
        expect(!c.blocked(spawn.p, spawn.h, .36, 1.75), "spawn clear", i);
        for (int x = -7; x <= 7; ++x)
            for (int y = -14; y <= 14; ++y) {
                const auto p = feng::court(i, x, y);
                const auto pos = c.ground(p);
                const auto q = feng::relative(i, p);
                expect(feng::index({p, pos.h, 0}) == i && std::abs(pos.h - feng::deck) < .001,
                       "playing surface", i);
                expect(!c.blocked(p, pos.h, .335, 1.75), "court clear", i);
                expect(std::abs(q.x - x) + std::abs(q.z - y) < .00001, "local round trip", i);
            }
        for (int s : {-1, 1}) {
            auto p = feng::court(i, 0., s * feng::goalY);
            expect(!c.blocked(p, feng::deck, .34, 1.76), "under rim", i);
            expect(c.blocked(feng::court(i, 0., s * feng::postY), feng::deck, .34, 1.76), "post pad", i);
            expect(c.blocked(feng::court(i, -.79, s * 12.86), feng::deck + 2.91, .052, .5), "backboard", i);
            const auto shoulder = spawn.p - front(spawn.ang) * 4.;
            expect(c.cameraFraction({spawn.p, feng::deck + 1.52, 0.}, {shoulder, feng::deck + 2.58, 0.}) > .99,
                   "third-person practice view", i);
        }
        Run r(c);
        r.place(feng::landing().p, -feng::siteAngle, feng::deck);
        if (i < 6) {
            const auto gap = feng::local(feng::court(i, -3., -16.28));
            expect(walk(r, feng::world(gap.x, -100.42), 1. / 60.), "south apron route", i);
        } else {
            expect(walk(r, feng::world(feng::stairsX, -68.03), 1. / 60.), "centre aisle", i);
            expect(walk(r, feng::world(51., -68.03), 1. / 60.), "east access", i);
        }
        expect(walk(r, feng::court(i, -3., -6.), 1. / 60.) && walk(r, spawn.p, 1. / 60.), "court access", i);
        expect(walk(r, feng::court(i, 0., 12.), 1. / 60.), "baseline practice", i);
    }
    int found = 0;
    for (const auto& p : c.labels) {
        if ((p.p - feng::entry().p).len() < .02 || (p.p - feng::spawn().p).len() < .02)
            ++found;
    }
    expect(found == 2, "both POIs");
}
}

int main(int argc, char** argv) {
    std::ifstream in(argc > 1 ? argv[1] : "Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
    City city;
    if (!city.load(bytes.data(), bytes.size()))
        return 2;
    steps(city);
    wall(city);
    courts(city);
    groundCourts(city);
    std::cout << checks << " checks, " << routes << " walk sections, " << errors << " failures\n";
    return errors ? 1 : 0;
}
