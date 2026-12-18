#include "Arcade/FreeKit.h"
#include "BreakArchive.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <string_view>
using namespace nl;

namespace {
int tests = 0, failures = 0;
void check(bool ok, const char* what) {
    ++tests;
    if (!ok && ++failures < 20)
        std::cerr << "FAIL " << what << '\n';
}

struct Block {
    std::vector<uint8_t> data{'N', 'L', '1', '2'};
    template <class T> void write(T n) {
        auto bytes = reinterpret_cast<const uint8_t*>(&n);
        data.insert(data.end(), bytes, bytes + sizeof(n));
    }
    void wall(float x, float z, float w, float d, float h) {
        write(4);
        for (float f : {x, z, x + w, z, x + w, z + d, x, z + d, h, -.1f})
            write(f);
    }
    bool load(City& c) {
        write(3);
        wall(0, -10, 14, 20, 14);
        wall(0, 20, .003f, 12, 5);
        wall(0, -40, 18, 22, 18);
        write(1);
        for (float v : {4.f, 50.f, .2f, 3.65f, 0.f})
            write(v);
        for (int j = 0; j < 5; ++j)
            write(0);
        write(1);
        write(2);
        for (float v : {-120.f, 0.f, 120.f, 0.f, 6.f})
            write(v);
        for (int j = 0; j < 10; ++j)
            write(0);
        return c.load(data.data(), data.size());
    }
};

void geometry() {
    City c;
    check(Block{}.load(c), "test scene");
    DamageField field;
    c.damage = &field;
    auto hit = [&](double h) {
        return c.traceShot({{-22, 0}, h}, {{18, 0}, h});
    };
    auto wall = hit(8);
    check(wall.index == 0 && wall.kind == ImpactKind::Building && std::abs(wall.at.p.x) < 1e-5, "wall");
    check(c.blast(wall, 1) < 0 && field.sites.empty(), "story isolated");
    field.allowFence = true;
    field.allowWall = [](const BreakSite&) {
        return false;
    };
    check(c.blast(wall, 1) < 0 && field.sites.empty() && c.solidParts(0).size() == 1, "veto before cut");
    field.allowWall = {};
    check(c.blast(wall, 1) == 0 && field.sites[0].raised, "upper cut");
    check(hit(8).at.p.x > 4 && hit(1).at.p.x < .01 && hit(13).at.p.x < .01, "upper hole exact");
    check(c.blocked({1, 0}, .05, .25, 1.6) && !c.blocked({1, 0}, 7.2, .25, 1.6), "lower remains");
    check(c.blast(hit(1.5), 1) == 1 && !c.blocked({1, 0}, .05, .25, 1.6), "walk into breach");
    check(c.blast(hit(1.5), 1) == 2 && c.solidParts(0).empty() && !hit(8).hit(), "progressive collapse");
    check(c.solidParts(2).size() == 1 && c.repairOverlap({{3, 0}, .05}, .29, 0, 1.74), "adjacent and repair");
    check(field.sites.back().form == BreakSite::Collapse, "collapse cue");
    break_save::Data out;
    check(!break_save::encode(field, out), "no sandbox save");
    field.clear();
    check(c.blocked({1, 0}, .05, .25, 1.6) && hit(8).at.p.x < .01, "restore");
    auto roof = c.traceShot({{7, 0}, 31}, {{7, 0}, 1});
    check(roof.roof && std::abs(roof.at.h - 14) < .001 && c.blast(roof, 1) == 0, "roof strike");
    check(c.traceShot({{7, 0}, 31}, {{7, 0}, 1}).at.h < 12, "roof opened");
    check(c.traceShot({{-100, 24}, 2}, {{100, 24}, 2}).index == 1, "thin sheet");
    auto tree = c.traceShot({{-2, 50}, 1}, {{18, 50}, 1});
    check(tree.kind == ImpactKind::Tree && c.blast(tree, 1) >= 0 && field.down(0), "tree damage");
    check(c.traceShot({{-40, 10}, 2}, {{-11, 10}, -1}).ground, "ground impact");
    check(c.blast(wall, std::numeric_limits<double>::quiet_NaN()) == -1, "bad hit rejected");
}

void equipment() {
    City city;
    check(Block{}.load(city), "equipment scene");
    DamageField field;
    city.damage = &field;
    Run sim(city);
    sim.cars.clear();
    sim.place({-25, 0}, tau / 4, .055);
    Commands keys;
    keys.view = tau / 4;
    FreeKit kit;
    kit.select(Gear::Pistol, keys.view);
    kit.input.press = true;
    kit.step(sim, keys, 0, .016);
    check(kit.fired == 0, "no story gun");
    sim.enableRoam();
    field.allowFence = true;
    kit.input.held = true;
    for (int j = 0; j < 120; j++)
        kit.step(sim, keys, 0, 1. / 60);
    check(kit.ammo() == 11 && kit.fired == 1 && field.sites.empty(), "single shot");
    kit.select(Gear::Carbine, keys.view);
    kit.input.held = true;
    for (int j = 0; j < 180; j++)
        kit.step(sim, keys, 0, 1. / 60);
    check(kit.ammo() == 0 && kit.fired == 31 && kit.reload > 0, "auto and empty");
    kit.input.held = false;
    for (int j = 0; j < 120; j++)
        kit.step(sim, keys, 0, 1. / 60);
    check(kit.ammo() == 30 && kit.fills == 1 && kit.bursts.size() < 160, "reload");
    check(field.sites.size() == 3 && field.sites.front().kind == ImpactKind::Building, "sustained fire cuts");
    field.clear();
    kit.clearEffects();
    kit.camera(sim, keys.view, 0);
    kit.challenge(sim);
    check(!kit.kites.empty() && kit.contest == 45, "targets");
    kit.input.press = true;
    kit.step(sim, keys, 0, .016);
    check(kit.points == 100 && kit.strikes == 1 && kit.hitMarker > 0, "target pop");
    for (int j = 0; j < 460; j++)
        kit.step(sim, keys, 0, .1);
    check(kit.contest == 0 && kit.kites.empty() && kit.summary > 0 && kit.best >= 100, "clock");
    kit.select(Gear::Launcher, keys.view);
    kit.input.press = true;
    kit.step(sim, keys, 0, .016);
    check(kit.rounds.size() == 1 && kit.booms == 0, "visible projectile");
    for (int i = 0; i < 60; i++)
        kit.step(sim, keys, 0, 1. / 60);
    check(kit.rounds.empty() && kit.booms == 1 && field.sites.size() == 1, "rocket impact");
    field.clear();
    for (bool heli : {false, true}) {
        Pose spawn;
        sim.place({-25, 0}, tau / 4, .055);
        check(Rig::find(sim, sim.player, heli, spawn), "safe arrival");
        sim.player = spawn;
        kit.select(heli ? Gear::Heli : Gear::Tank, keys.view);
        keys.throttle = 1;
        for (int i = 0; i < 320; i++) {
            kit.step(sim, keys, -.06, 1. / 60);
            check(sim.player.p.x < -.82, "vehicle respects solid");
        }
        check(sim.player.p.x > -8 && kit.rig.blocked, "drive and stop");
        keys.throttle = 0;
        if (heli) {
            kit.input.climb = 1;
            for (int j = 0; j < 160; j++)
                kit.step(sim, keys, -.11, 1. / 60);
            check(sim.player.h > 20 && kit.rig.rotor != 0, "lift");
            const double above = sim.player.h;
            kit.input.climb = -1;
            for (int j = 0; j < 90; j++)
                kit.step(sim, keys, -.11, 1. / 60);
            check(sim.player.h < above - 4, "descend");
        } else {
            sim.place({-25, 0}, tau / 4, .055);
            keys.steer = 1;
            for (int i = 0; i < 60; i++)
                kit.step(sim, keys, -.05, 1. / 60);
            check(sim.player.ang > 2 && kit.rig.left != kit.rig.right && kit.rig.turret == keys.view, "pivot");
            keys.steer = 0;
            kit.input.press = true;
            for (int i = 0; i < 50; i++)
                kit.step(sim, keys, -.05, 1. / 60);
            check(kit.booms == 2 && field.sites.size() == 1, "cannon");
            field.clear();
        }
    }
}

void interactions() {
    City c;
    check(Block{}.load(c), "contact scene");
    DamageField field;
    c.damage = &field;
    Run sim(c);
    sim.cars.clear();
    sim.enableRoam();
    field.allowFence = true;
    Commands keys;
    keys.view = tau / 4;
    FreeKit kit;
    auto fire = [&](Gear gear, double pitch = 0., int frames = 60) {
        kit.select(gear, keys.view);
        kit.input.press = true;
        for (int i = 0; i < frames; ++i)
            kit.step(sim, keys, pitch, 1. / 60);
    };
    sim.place({-25, 0}, keys.view, .055);
    kit.people = {{Role::Student, 52, {{-7, 0}, .055}}, {Role::Rider, 42, {{-13, 0}, .055}}};
    fire(Gear::Pistol, -.03, 1);
    check(kit.touches.size() == 1 && kit.touches[0].who.id == 42 && kit.points == 0, "nearest actor only");
    check(kit.touches.size() == 1 && kit.touches[0].impulse < 4.5 && kit.hitMarker > 0, "pistol feedback");
    kit.step(sim, keys, 0, .01);
    check(kit.touches.empty(), "contact consumed exactly once");
    kit.people.pop_back();
    fire(Gear::Carbine, -.03, 1);
    check(kit.touches.size() == 1 && kit.touches[0].who.id == 52 && kit.touches[0].impulse > 4.5, "carbine");
    kit.traffic = {{{{-12, 0}, .055}, .91, 2.3, 1.52}};
    fire(Gear::Carbine, -.03, 1);
    check(kit.touches.empty() && kit.sight.hull == 0, "car blocks shot");
    kit.traffic.clear();
    kit.people = {{Role::Guard, 7, {{14.1, 0}, .055}}};
    fire(Gear::Pistol, -.01, 1);
    check(kit.touches.empty() && kit.sight.kind == ImpactKind::Building, "opaque wall");
    for (auto weapon : {Gear::Launcher, Gear::Tank}) {
        kit.clearEffects();
        field.clear();
        kit.people = {{Role::Friend, 11, {{-7, 0}, .055}},
                      {Role::Student, 8, {{-8, 1.3}, .055}},
                      {Role::Guard, 1, {{-6, 8}, .055}}};
        const int prior = kit.impacts;
        kit.select(weapon, keys.view);
        if (kit.tank())
            kit.scope = true;
        const double angle = kit.tank() ? -.092 : -.03;
        for (int j = 0; j < 20; j++)
            kit.step(sim, keys, angle, .016);
        kit.input.press = true;
        for (int j = 0; j < 50; j++)
            kit.step(sim, keys, angle, j % 2 ? .017 : .04);
        check(kit.impacts == prior + 2 && field.sites.empty(), "swept round and bounded splash");
    }
    kit.clearEffects();
    kit.people = {{Role::Student, 7, {{-8, 0}, .055}}};
    kit.select(Gear::Pistol, keys.view);
    kit.camera(sim, keys.view, 0);
    kit.challenge(sim);
    kit.input.press = true;
    kit.step(sim, keys, 0, .016);
    check(kit.touches.empty() && kit.points == 100, "floating exercise is separate");
    kit.clearEffects();
    sim.place({-22, 50}, keys.view, .055);
    for (int i = 0; i < 3; ++i)
        fire(Gear::Pistol);
    check(!field.down(0), "tree survives three");
    fire(Gear::Pistol);
    check(field.down(0), "sustained pistol breaks tree");
    field.clear();
    kit = {};
    fire(Gear::Tank, -.05);
    check(field.down(0), "tank breaks tree");

    // A new scene for each cell keeps magazines, aim and damage independent.
    for (Gear g : {Gear::Pistol, Gear::Carbine, Gear::Launcher, Gear::Tank, Gear::Heli}) {
        for (int hz : {30, 60, 120}) {
            const bool bullet = !kits[int(g)].speed;
            const double pitch = g == Gear::Tank ? -.048 : -.016;
            auto ready = [&](double z) {
                field.clear();
                kit = {};
                sim.place({-22., z}, keys.view, .055);
                kit.select(g, keys.view);
                kit.scope = kit.mounted();
                for (int j = 0; j < hz / 3; ++j)
                    kit.step(sim, keys, pitch, 1. / hz);
            };
            auto shoot = [&](int n) {
                for (int j = 0; j < 5 * hz && n > 0; ++j) {
                    if (kit.rest <= 0) {
                        kit.input.press = true;
                        --n;
                    }
                    kit.step(sim, keys, pitch, 1. / hz);
                }
                for (int j = 0; j < hz / 2; ++j)
                    kit.step(sim, keys, pitch, 1. / hz);
            };
            ready(0);
            kit.people = {{Role::Friend, 14, {{-5., 0.}, .055}}};
            shoot(1);
            check(kit.impacts == 1 && field.sites.empty(), "live actor across frame rates");
            ready(0);
            shoot(bullet ? 10 : 1);
            check(!field.sites.empty() && field.sites.front().kind == ImpactKind::Building,
                  "wall across frame rates");
            ready(50);
            shoot(bullet ? 4 : 1);
            check(field.down(0), "trunk across frame rates");
            ready(0);
            kit.traffic = {{{{-5., 0.}, .055, .64}, .92, 2.1, 2.12}};
            shoot(1);
            check(kit.sight.hull == 0 && kit.confirmation > 0 && std::string_view(kit.feedback) == "车辆受击" &&
                      field.sites.empty(),
                  "vehicle intercepts the shot before the wall");
        }
    }

    // Hits on one stretch of wall must not damage distant panels.
    kit = {};
    field.clear();
    sim.place({-22, 0}, keys.view, .055);
    for (int i = 0; i < 9; ++i)
        fire(Gear::Carbine);
    sim.place({-22, 6}, keys.view, .055);
    fire(Gear::Carbine);
    check(field.sites.empty() && kit.chips.size() == 2, "separate panels");
    sim.place({-22, 0}, keys.view, .055);
    for (int i = 0; i < 130; ++i)
        kit.step(sim, keys, 0., .1);
    fire(Gear::Carbine);
    check(field.sites.empty() && kit.chips.size() == 1 && kit.chips.front().count == 1, "old chips expire");
    kit.clearEffects();
    check(kit.chips.empty() && kit.touches.empty() && !kit.confirmation, "clear session feedback");
}

// Find a clear approach to a destructible stretch of the actual perimeter.
// Use the real campus grid and repair code so an invisible wall after a
// break or a missing collider after repair cannot pass this test.
void perimeter(City& c, Run& sim, DamageField& field) {
    sim.cars.clear();
    for (int i = 0; i < int(c.fences.size()); ++i) {
        const auto& f = c.fences[i];
        if ((f.b - f.a).len() < 12.)
            continue;
        const V target = (f.a + f.b) * .5;
        const V toward = (f.b - f.a).unit().cw();
        const V start = target - toward * 22.;
        const auto floor = c.ground(start);
        if (floor.wet || std::abs(floor.h) > .1 || c.blocked(start, floor.h, 2., 3.))
            continue;
        auto blocked = [&]() {
            const auto hit = c.traceShot({start, 1.35}, {target + toward, 1.35});
            return hit.kind == ImpactKind::Fence && hit.index == i;
        };
        const auto hit = c.traceShot({start, 1.35}, {target + toward, 1.35});
        if (!blocked() || c.blast(hit, .94) < 0)
            continue;
        field.clear();
        Commands cmd;
        cmd.view = toward.yaw();
        for (Gear gear : {Gear::Pistol, Gear::Carbine, Gear::Launcher, Gear::Tank, Gear::Heli}) {
            for (int rate : {30, 60, 120}) {
                FreeKit kit;
                sim.place(start, cmd.view, floor.h);
                kit.select(gear, cmd.view);
                kit.scope = kit.mounted();
                const double pitch = kit.tank() ? -.062 : -.017;
                for (int j = 0; j < rate / 2; ++j)
                    kit.step(sim, cmd, pitch, 1. / rate);
                check(kit.sight.kind == ImpactKind::Fence && kit.sight.index == i, "fence sight");
                int shots = kits[int(gear)].speed ? 1 : 5;
                for (int j = 0; j < 3 * rate; ++j) {
                    if (shots && kit.rest <= 0) {
                        kit.input.press = true;
                        --shots;
                    }
                    kit.step(sim, cmd, pitch, 1. / rate);
                }
                check(!blocked() && field.sites.size() == 1 && field.sites[0].kind == ImpactKind::Fence,
                      "clear line through the broken fence");
                field.clear();
                check(blocked(), "restored fence stops shots");
            }
        }
        return;
    }
    check(false, "find a clear approach to the perimeter");
}

void realCampus() {
    std::ifstream file("Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> data{std::istreambuf_iterator<char>(file), {}};
    City c;
    check(c.load(data.data(), data.size()), "campus loaded");
    if (c.blocks.empty())
        return;
    DamageField field;
    field.allowFence = true;
    c.damage = &field;
    Run sim(c);
    sim.enableRoam();
    Pose p;
    check(Rig::find(sim, sim.player, true, p), "campus aircraft");
    check(Rig::find(sim, sim.player, false, p), "campus tracks");
    int targets = 0;
    for (int i = 0; i < int(c.blocks.size()); i++) {
        const auto& b = c.blocks[i];
        if (std::abs(b.bottom + .1) > .001 || b.top < 7 || b.outline.pts.size() < 3)
            continue;
        const auto centre = (b.outline.bounds.low + b.outline.bounds.high) * .5;
        auto roof = c.traceShot({centre, b.top + 8}, {centre, b.top - 2});
        if (roof.index != i || !roof.roof || c.blast(roof, 1) < 0)
            continue;
        ++targets;
        check(c.solidParts(i).size() > 1 || c.solidParts(i).empty() || c.solidParts(i)[0].top < b.top,
              "real roof altered");
        field.clear();
        if (targets == 64)
            break;
    }
    std::cout << "real roofs " << targets << "\n";
    check(targets >= 40, "campus coverage");
    perimeter(c, sim, field);
}
}
int main() {
    geometry();
    equipment();
    interactions();
    realCampus();
    std::cout << tests << " checks, " << failures << " failures\n";
    return failures ? 1 : 0;
}
