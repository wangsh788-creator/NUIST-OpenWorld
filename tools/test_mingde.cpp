// Exercise continuous walking with actual movement, collision and save repair.
#include "TeachingPlan.h"
#include "FreeTravel.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>

namespace {
using namespace nl;
int checks = 0, crossings = 0, migrations = 0;

void expect(bool good, const char* what) {
    ++checks;
    if (!good) {
        std::fprintf(stderr, "FAIL %d %s\n", checks, what);
        std::exit(1);
    }
}

void walk(Run& sim, TeachingPlan& p, V q, double dt) {
    const int level = p.level;
    for (int n = 0; n < int(20. / dt); ++n) {
        const V d = q - p.pos;
        if (d.len() < .023)
            break;
        Commands c;
        c.view = d.yaw() + p.building().yaw;
        c.sprint = true;
        c.throttle = std::min(1., d.len() / (dt * 4.64));
        const V before = p.pos;
        p.walk(sim, dt, c);
        expect(p.mingde() && p.level == level && p.canStand(p.pos), "path stays in the same floor");
        expect((p.pos - before).len() < dt * 4.64 + .001, "no teleport across inner doors");
        expect(std::abs(sim.player.h - p.base()) < .004, "continuous walking height");
        expect((sim.player.p - p.building().world(p.pos)).len() < .001, "unchanged world transform");
    }
    if ((p.pos - q).len() > .04)
        std::fprintf(stderr, "stuck %.3f %.3f aiming %.3f %.3f\n", p.pos.x, p.pos.z, q.x, q.z);
    expect((p.pos - q).len() < .04, "walk reaches requested point");
}

void crossing(Run& sim, TeachingPlan& p, int f, double dt) {
    p.enter(mingde::index, f);
    expect(p.mingde() && p.rooms.size() == 11, "seven original and four added rooms");
    walk(sim, p, {0., 0.}, dt);
    walk(sim, p, {mingde::passage, 0.}, dt);
    walk(sim, p, {mingde::passage, -13.21}, dt);
    expect(mingde::inLink(p.pos), "inside west link");
    expect(p.sight(p.pos, p.pos + V{0., -2.43}, p.base() + 1.36, p.base() + 1.57) > .99,
           "camera on unobstructed axis");
    expect(p.sight(p.pos, p.pos + V{-2.43, 0.}, p.base() + 1.36, p.base() + 1.57) < .5, "clips outer glazing");
    walk(sim, p, {-16.16, -13.21}, dt);
    walk(sim, p, {-16.16, -31.26}, dt);
    expect(mingde::inNorth(p.pos) && p.here() < 0, "north gallery");
    for (int j = mingde::southRooms; j < int(p.rooms.size()); ++j) {
        const auto& room = p.rooms[j];
        walk(sim, p, {room.door, -31.26}, dt);
        walk(sim, p, {room.door, room.gallery() - .997}, dt);
        expect(p.here() == j && room.hasScreen(), "working classroom reached from its own door");
        p.state(j).dim = true;
        p.state(j).slide = (j + f) % 4;
        walk(sim, p, {room.door, -31.26}, dt);
    }
    walk(sim, p, {mingde::doorX, -31.26}, dt);
    walk(sim, p, {mingde::doorX, mingde::court - 1.75}, dt);
    expect(p.byDoor() == !f, "north door on ground floor only");
    if (!f)
        expect(mingde::useNorth(p), "exit through courtyard regardless of old entry");
    ++crossings;
    walk(sim, p, {mingde::doorX, -28.706}, dt);
    walk(sim, p, {-16.16, -28.706}, dt);
    walk(sim, p, {-16.16, -13.21}, dt);
    walk(sim, p, {mingde::passage, -13.21}, dt);
    walk(sim, p, {mingde::passage, 0.}, dt);
    walk(sim, p, {0., 0.}, dt);
    walk(sim, p, {0., p.innerD() - 1.77}, dt);
    expect(p.byDoor() == !f && (!p.byDoor() || !mingde::useNorth(p)), "south door and original vestibule");
    ++crossings;
}

void migrate(TeachingPlan& p, int f) {
    p.enter(1, f);
    TeachingPlan old;
    old.enter(1, f);
    old.arrange(false);
    expect(old.rooms.size() == 7, "old room layout available");
    for (int i = 0; i < int(old.chairs.size()); ++i) {
        const auto c = old.chairs[i];
        const auto newer = p.chairs[i];
        expect(c.person == newer.person && c.room == newer.room, "seat availability and IDs retained");
        if (c.room)
            expect((c.p - newer.p).len() < .00001, "unaffected chair stays in place");
        if (c.person >= 0)
            continue;
        V q;
        expect(old.aisleFor(i, q), "old aisle valid");
        expect(mingde::migrate(p, c.p, q, i) && p.seat == i, "old journey selects same available seat");
        p.stand();
        expect(p.canStand(p.pos) && p.here() == c.room, "migrated aisle clear");
        ++migrations;
    }
    for (double x = -21.; x <= -9.; x += .215)
        for (double z = -6.5; z < -.8; z += .219) {
            const V q{x, z};
            if (!old.canStand(q))
                continue;
            expect(mingde::migrate(p, q, {}, -1) && p.canStand(p.pos) && p.here() == old.roomAt(q),
                   "old classroom and hall walkable");
        }
    expect(!mingde::migrate(p, {44., 41.}, {}, 0), "reject impossible old seat");
    expect(!mingde::migrate(p, {0., 0.}, {}, 999), "reject missing old seat");
}
}

int main(int argc, char** argv) {
    using namespace nl;
    std::ifstream in(argc > 1 ? argv[1] : "Play/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
    City city;
    expect(city.load(bytes.data(), bytes.size()), "real ground model");
    Run sim(city);
    TeachingPlan p;
    auto at = mingde::outside();
    Pose land;
    expect(!city.blocked(at.p, at.h, .31, 1.77) && std::abs(city.ground(at.p, at.h).h - at.h) < .001,
           "courtyard door on upper tread");
    expect(nl::schoolEntrance(at) == 1 && FreeTravel::spot(sim, at, -1, land, 3.) &&
               (at.p - land.p).len() < .11,
           "use courtyard entrance");
    std::printf("Mingde court door %.6f %.6f h %.4f yaw %.8f\n", at.p.x, at.p.z, at.h, at.ang);
    for (double dt : {1. / 24., 1. / 60., 1. / 144.}) {
        const auto from = mingde::outside(5.93);
        sim.place(from.p, from.ang, city.ground(from.p, .05).h);
        Commands c;
        c.view = from.ang;
        c.throttle = 1.;
        for (int i = 0; i < int(6. / dt) && schoolEntrance(sim.player) < 0; ++i)
            sim.tick(dt, c);
        expect(schoolEntrance(sim.player) == 1, "on-foot arrival from courtyard");
        p.enter(1);
        mingde::northLobby(p);
        expect(p.canStand(p.pos) && p.byDoor() && mingde::useNorth(p), "indoor courtyard entry");
        for (int f = 0; f < 7; ++f)
            crossing(sim, p, f, dt);
    }
    for (int f = 0; f < 7; ++f) {
        migrate(p, f);
        expect(!p.canStand({0., -13.}) && !p.canStand({-22., -15.}) && !p.canStand({36., -40.}),
               "no void beside connector or curved bay");
        expect(p.canStand({32., -30.}) && !p.canStand({-11.11, -10.17}),
               "real passage props and rounded glass");
        for (int j = 7; j < 11; ++j)
            expect(p.state(j).dim && p.state(j).slide == (j + f) % 4, "independent north room settings");
        for (int j = 0; j < int(p.rooms.size()); ++j) {
            const auto& room = p.rooms[j];
            const double x = room.b - (room.kind == RoomUse::Reading ? .956 : room.laboratory() ? 1.023 : .729);
            const V choices[] = {{x, room.center() + room.side() * room.depth() * .357},
                                 {x, room.center()},
                                 {x, room.center() - room.side() * room.depth() * .34},
                                 {room.door, room.gallery() + room.side() * .659},
                                 {(room.a + room.b) * .5, room.center()},
                                 {room.door, room.gallery() - room.side() * p.hall}};
            int selected = -1;
            for (auto q : choices)
                if (p.canStand(q)) {
                    selected = p.roomAt(q);
                    break;
                }
            expect(selected == j, "directory fast travel enters the requested classroom");
        }
        // Walk straight through in both directions so an added decoration
        // cannot accidentally block the axis advertised by the inlay.
        p.pos = {mingde::passage, 0.};
        p.smoothHeight = p.base();
        p.sync(sim);
        walk(sim, p, {mingde::passage, -30.951}, 1. / 60.);
        walk(sim, p, {mingde::passage, 0.}, 1. / 60.);
    }
    std::printf("PASS %d checks / %d continuous crossings / %d legacy seat saves\n", checks, crossings,
                migrations);
}
