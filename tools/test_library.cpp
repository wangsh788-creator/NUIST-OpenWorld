// Engine-free walk, seating, save-state and camera checks.
#include "TeachingPlan.h"
#include "LibraryPages.h"
#include "FreeTravel.h"
#include <fstream>
#include <iterator>
#include <queue>
#include <cstdio>
#include <cstdlib>

namespace {
using namespace nl;
int checks = 0, freeSeats = 0;

void expect(bool ok, const char* message) {
    ++checks;
    if (!ok) {
        std::fprintf(stderr, "FAILED %d: %s\n", checks, message);
        std::exit(1);
    }
}

void walk(TeachingPlan& p, Run& r, V q, double dt) {
    for (int n = 0; n < int(20. / dt); ++n) {
        const auto delta = q - p.pos;
        if (delta.len() < .015)
            break;
        Commands c;
        c.view = p.building().yaw + delta.yaw();
        c.throttle = std::min(delta.len() / (dt * 4.64), 1.);
        c.sprint = true;
        p.walk(r, dt, c);
        expect(p.canStand(p.pos), "walked into shelf, table or wall");
    }
    if ((p.pos - q).len() > .035)
        std::fprintf(stderr, "stuck (%.3f %.3f) -> (%.3f %.3f)\n", p.pos.x, p.pos.z, q.x, q.z);
    expect((p.pos - q).len() < .035, "reachable waypoint");
}

void staircase(TeachingPlan& p, Run& r, int dir, double dt) {
    auto a = p.stepFoot(dir), b = p.stepFoot(-dir);
    const int floor = p.level;
    walk(p, r, {a.x, 0.}, dt);
    walk(p, r, a, dt);
    walk(p, r, {a.x, p.landing() + .77}, dt);
    expect(p.between == std::min(floor, floor + dir), "correct landing");
    expect(std::abs(r.player.h - p.base() - dir * p.building().rise * .5) < .02, "height on landing");
    walk(p, r, {b.x, p.landing() + .77}, dt);
    walk(p, r, b, dt);
    expect(p.between < 0 && p.level == floor + dir, "complete return flight");
    walk(p, r, {b.x, 0.}, dt);
}

void connected(TeachingPlan& p) {
    constexpr double spacing = .122;
    constexpr int w = 270, h = 302;
    std::vector<bool> visited(w * h);
    auto index = [](V q) {
        return w * (h / 2 + int(std::round(q.z / spacing))) + w / 2 + int(std::round(q.x / spacing));
    };
    auto point = [](int k) {
        return V{(k % w - w / 2) * spacing, (k / w - h / 2) * spacing};
    };
    std::queue<int> queue;
    queue.push(index(p.pos));
    visited[queue.front()] = true;
    while (!queue.empty()) {
        int k = queue.front();
        queue.pop();
        for (int d : {-w, -1, 1, w})
            if (!visited[k + d] && p.canStand(point(k + d))) {
                visited[k + d] = true;
                queue.push(k + d);
            }
    }
    for (int id = 0; id < library::Zones; ++id) {
        const auto q = library::destinations[id];
        expect(visited[index(q)] && p.roomAt(q) == id, "every directory link is walkable in its own zone");
    }
    expect(library::atCounter(library::destinations[0]), "catalogue from service desk");
    expect(p.byLift(), "start on elevator landing");
    for (double x : library::banks)
        for (double side : {-1., 1.}) {
            const V q{x + side * .926, library::bookY};
            expect(visited[index(q)], "access to both sides of a bookcase");
            expect(library::shelf(q, p.level) == 2 * p.level + int(x > 0.),
                   "correct title on each side of aisle");
            expect(!p.canStand({x, q.z}), "bookcase blocks walker");
            expect(p.sight(q, q - V{1.9 * side, 0.}, p.base() + 1.43, p.base() + 1.65) < .48,
                   "shelf clips camera");
        }
    expect(!p.canStand(library::helpDesk), "service counter blocks walker");
    expect(p.sight({0., 11.}, {0., 14.}, p.base() + 1.5, p.base() + 1.6) > .99,
           "lobby camera stays third person");
    for (int i = 0; i < int(p.chairs.size()); ++i) {
        const auto& c = p.chairs[i];
        const auto facing = front(p.seatedBearing(c) - p.building().yaw);
        const V aisle = c.p - facing * .784;
        expect(visited[index(aisle)] && p.canStand(aisle), "usable approach to every chair");
        p.pos = aisle;
        if (c.person >= 0) {
            expect(!p.sit(i), "no occupied seats");
            continue;
        }
        expect(p.closestSeat() == i && p.sit(i), "F chooses the intended open seat");
        expect(p.here() == c.room && p.seat == i, "seat belongs to correct reading zone");
        expect(facing.dot(p.desks[c.desk].middle - c.p) > .9, "faces own desk");
        auto camera = c.p - facing * 1.78 + facing.cw() * .287;
        const double clear = p.sight(c.p, camera, p.base() + 1.288, p.base() + 1.866);
        expect(clear > 0. && clear <= 1., "third-person boom is finite");
        if (c.room != library::Quiet)
            expect(clear * 1.79 > 1.102, "third-person reading view in main hall");
        for (double eye : {1.212, 1.276}) {
            const V ahead = c.p + facing * 1.12;
            expect(p.sight(c.p, ahead, p.base() + eye, p.base() + eye) > .99,
                   "clear seated first-person eye line");
        }
        expect(p.changeSeat(1) && p.seat != i && p.canStand(p.beforeSeat), "change to a vacant seat");
        expect(p.changeSeat(-1) && p.seat == i, "reverse seat order");
        p.stand();
        expect(p.canStand(p.pos) && visited[index(p.pos)], "safe standing after cycling");
        p.pos = aisle;
        expect(p.sit(i), "retake seat");
        p.stand();
        expect((p.pos - aisle).size2() < 1.e-9, "restore saved aisle");
        ++freeSeats;
    }
}
}

int main(int argc, char** argv) {
    using namespace nl;
    std::ifstream in(argc > 1 ? argv[1] : "Play/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
    City city;
    expect(city.load(bytes.data(), bytes.size()), "routes.dat");
    Run r(city);
    TeachingPlan p;
    for (bool north : {false, true}) {
        auto a = library::outside(north);
        expect(schoolEntrance(a) == librarySite, "recognize correct facade");
        expect(!city.blocked(a.p, a.h, .307, 1.76) && std::abs(city.ground(a.p, a.h).h - a.h) < .003,
               "clear outdoor landing");
        auto off = a;
        off.h += 1.;
        expect(schoolEntrance(off) < 0, "reject wrong elevation");
        off = a;
        off.p += right(a.ang) * 4.5;
        expect(schoolEntrance(off) < 0, "reject columns");
        Pose out;
        expect(FreeTravel::spot(r, a, -1, out, 3.) && (a.p - out.p).len() < .1, "free travel lands outside");
        for (double dt : {1. / 24., 1. / 60., 1. / 144.}) {
            const auto from = library::outside(north, 6.4);
            r.place(from.p, from.ang, city.ground(from.p, .05).h);
            Commands c;
            c.view = from.ang;
            c.throttle = 1.;
            for (int n = 0; n < int(6. / dt) && schoolEntrance(r.player) < 0; ++n)
                r.tick(dt, c);
            expect(schoolEntrance(r.player) == librarySite, "walk to facade from street grade");
            expect((r.player.p - a.p).len() < 2.31, "approach trigger lies within arm's reach");
            r.place(a.p, turn(a.ang + halfTurn), a.h);
            c.view = r.player.ang;
            for (int n = 0; n < int(2. / dt); ++n)
                r.tick(dt, c);
            expect((r.player.p - a.p).len() > 4. && schoolEntrance(r.player) < 0,
                   "walk down steps after leaving");
        }
        p.enter(librarySite);
        if (north)
            library::northLobby(p);
        expect(p.library() && p.byDoor() && p.canStand(p.pos) && library::usingNorth(p) == north,
               "enter through correct door");
        walk(p, r, {0., north ? -1. : 6.05}, 1. / 30.);
        expect(!p.byDoor(), "move away from door");
        p.leave();
    }
    for (int f = 0; f < library::floors; ++f) {
        p.enter(librarySite);
        p.changeLevel(f);
        expect(p.here() < 0 && p.canStand(p.pos) && p.byLift(), "clear lift landing");
        expect(p.chairs.size() == 88 && p.rooms.size() == library::Zones, "capacity");
        connected(p);
    }
    for (double dt : {1. / 24., 1. / 60., 1. / 144.}) {
        p.enter(librarySite);
        walk(p, r, {0., 6.27}, dt);
        walk(p, r, {-4.13, 6.27}, dt);
        walk(p, r, {-4.13, 0.}, dt);
        for (int i = 1; i < library::floors; ++i)
            staircase(p, r, 1, dt);
        for (int i = 1; i < library::floors; ++i)
            staircase(p, r, -1, dt);
        expect(!p.level, "return to floor one");
    }
    for (int i = 0; i < library::books; ++i) {
        expect(library::catalogue[i].title[0] && library::catalogue[i].pages[0][0] &&
                   library::catalogue[i].pages[1][0],
               "nonempty two-page book");
        p.card.open(i);
        expect(!p.card.page() && p.card.turnPage(1) && p.card.page(), "read second page");
        p.card.moveCursor(-1);
        p.card.moveCursor(1);
        expect(p.card.cursor == i && p.card.title == i, "browse independently of selection");
        expect(!p.card.turnPage(1) && p.card.valid(), "end of story");
    }
    p.leave();
    p.enter(librarySite);
    expect(p.card.finished == library::all && p.card.pages == library::all, "bookmarks survive leaving");
    p.card.open(1);
    expect(p.card.page() == 1 && p.card.turnPage(-1) && !p.card.page(), "resume and go back");
    p.card.pages = -1;
    expect(!p.card.valid(), "reject corrupted reading mask");
    p.card = {};
    p.card.pages = 1;
    expect(!p.card.valid(), "page 2 requires a completion bit");
    p.card = {};
    p.card.title = library::books;
    expect(!p.card.valid(), "reject corrupted selection");
    p.card = {};
    p.card.finished = library::all + 1;
    expect(!p.card.valid(), "reject unsupported title bit");
    std::printf("PASS %d checks, %d floors, %d available seats, %d titles, both doors\n", checks,
                library::floors, freeSeats, library::books);
}
