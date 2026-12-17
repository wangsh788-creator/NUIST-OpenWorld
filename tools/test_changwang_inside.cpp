// Exercise the live TeachingPlan, stair logic and F/R landing using routes.dat.
// Link with TeachingPlan.obj, City.obj and Movement.obj.
#include "TeachingPlan.h"
#include "FreeTravel.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <queue>
using namespace nl;

static_assert(changwangSite == 63 && oufangSite == 62 && commonsEnd == 62);
static int checks = 0, errors = 0;

static void check(bool good, const TeachingPlan& p, const std::string& name) {
    ++checks;
    if (!good && ++errors < 50)
        std::cerr << "FAIL " << p.site << ":" << p.level << " " << name << " " << p.pos.x << "/" << p.pos.z
                  << std::endl;
}

static void step(TeachingPlan& p, Run& r, V destination, double dt = 1. / 60., bool run = false) {
    Commands cmd;
    cmd.sprint = run;
    for (int i = 0; i < int(30. / dt); ++i) {
        V delta = destination - p.pos;
        if (delta.len() < .026)
            break;
        cmd.view = delta.yaw() + p.building().yaw;
        cmd.throttle = std::min(1., delta.len() / (dt * (run ? 4.64 : 2.72)));
        V before = p.pos;
        double last = p.smoothHeight;
        p.walk(r, dt, cmd);
        if (std::abs(last - p.smoothHeight) > .65)
            check(false, p, "unexpected altitude change");
        if ((p.pos - before).len() < .0001)
            break;
    }
    check((p.pos - destination).len() < .045, p,
          "reachable waypoint " + std::to_string(destination.x) + "," + std::to_string(destination.z));
}

static void stair(TeachingPlan& p, Run& r, int direction, double dt) {
    const int level = p.level;
    auto in = p.stepFoot(direction), out = p.stepFoot(-direction);
    step(p, r, {in.x, 0}, dt);
    step(p, r, in, dt);
    step(p, r, {in.x, p.landing() + .72}, dt, true);
    check(p.between == std::min(level, level + direction), p, "correct stair pair");
    check(std::abs(r.player.h - p.building().base - p.building().rise * (level + .5 * direction)) < .025, p,
          "half floor");
    step(p, r, {out.x, p.landing() + .72}, dt);
    step(p, r, out, dt, true);
    check(p.level == level + direction && p.between == -1, p, "complete dogleg");
    check(std::abs(p.base() - r.player.h) < .04, p, "new floor");
    step(p, r, {out.x, 0}, dt);
}

// A flood fill over the same player radius and wall/furniture boxes as WASD.
// Each seat needs an available aisle approach; no static teleport shortcuts.
static int traverse(TeachingPlan& p) {
    const double spacing = .135;
    const int nx = int(std::ceil(p.innerW() / spacing));
    const int nz = int(std::ceil(p.innerD() / spacing)), w = 2 * nx + 1;
    const int N = w * (2 * nz + 1);
    std::vector<int> previous(N, -1);
    const auto at = [&](int index) {
        return V{(index % w - nx) * spacing, (index / w - nz) * spacing};
    };
    const auto toIndex = [&](V pos) {
        return (int(std::round(pos.z / spacing)) + nz) * w + nx + int(std::round(pos.x / spacing));
    };
    const int start = toIndex(p.pos);
    std::queue<int> q;
    q.push(start);
    previous[start] = start;
    int squares = 0;
    while (q.size()) {
        const int id = q.front();
        q.pop();
        ++squares;
        for (int d : {1, -1, w, -w}) {
            const int next = id + d;
            if (next < 0 || next >= N || previous[next] != -1)
                continue;
            previous[next] = -2;
            if (!p.canStand(at(next)))
                continue;
            previous[next] = id;
            q.push(next);
        }
    }
    const auto nearby = [&](V q, double radius, int room = -1) {
        const auto c = toIndex(q);
        int found = -1;
        const int half = int(radius / spacing) + 1;
        for (int r = -half; r <= half; ++r)
            for (int s = -half; s <= half; ++s) {
                int i = c + w * r + s;
                if (i < 0 || i >= N || previous[i] < 0 || (q - at(i)).len() > radius)
                    continue;
                if (room >= 0 && p.roomAt(at(i)) != room)
                    continue;
                radius = (q - at(i)).len();
                found = i;
            }
        return found;
    };
    {
        check(nearby(p.lift(), 1.58) >= 0, p, "elevator");
        check(nearby(p.stepFoot(1), .39) >= 0, p, "stair left");
        check(nearby(p.stepFoot(-1), .39) >= 0, p, "stair right");
    }
    int total = 0;
    for (int n = 0; n < int(p.rooms.size()); ++n) {
        const auto& room = p.rooms[n];
        std::string id = std::to_string(n + 1);
        check(nearby({room.door, room.center()}, 1.3, n) >= 0, p, "accessible room " + id);
        if (room.hasScreen())
            check(nearby(room.lectern(), 1.26, n) >= 0, p, "teacher console " + id);
        int open = 0;
        for (int k = 0; k < int(p.chairs.size()); ++k) {
            const auto& c = p.chairs[k];
            if (c.room != n || c.person >= 0)
                continue;
            int point = nearby(c.p, 1.37, n);
            check(point >= 0, p, "chair reachable " + id + " / " + std::to_string(k));
            if (point < 0)
                continue;
            V beside{};
            check(p.aisleFor(k, beside) && p.canStand(beside) && p.roomAt(beside) == n, p,
                  "valid dismount aisle");
            auto saved = p.pos;
            p.pos = at(point);
            check(p.closestSeat() >= 0 && p.sit(k) && p.seat == k, p, "sit in chair");
            check(std::abs(p.smoothHeight - p.base() - p.desks[c.desk].top) < .01, p, "seat height");
            p.stand();
            check((p.pos - at(point)).len() < .01 && p.canStand(p.pos), p, "stand in aisle");
            p.pos = beside;
            bool selected =
                p.sit(k) && p.changeSeat(1) && p.seat != k && p.here() == n && p.changeSeat(-1) && p.seat == k;
            check(selected, p, "cycle with real aisle and return");
            p.stand();
            check(p.canStand(p.pos) && p.roomAt(p.pos) == n, p, "leave alternate seat");
            ++open;
            p.pos = saved;
        }
        check(open >= 2, p, "open seats");
        total += open;
    }
    check(squares > 3600, p, "connected walking area");
    return total;
}

static void visit(TeachingPlan& p, Run& player, const City& city) {
    p.enter(changwangSite);
    const auto& s = p.building();
    const auto outside = s.outside();
    const auto surface = city.ground(outside.p, outside.h);
    check(std::abs(surface.h - 4.305) < .002 && !surface.wet, p, "upper support");
    check(!city.blocked(outside.p, surface.h, .34, 1.85), p, "upper landing");
    check((outside.p - V{-2052.734, 180.530}).len() < .01 && schoolEntrance(outside) == p.site, p,
          "outside door");
    check(schoolEntrance({{-2045.964, 179.36}, .565, s.yaw}) < 0, p, "no entry through the inscription");
    check(schoolEntrance({outside.p, .565, s.yaw}) < 0, p, "no entry below the landing");
    check((s.world(s.local(outside.p)) - outside.p).len() < .00001, p, "inverse transform");
    check(p.byDoor() && p.canStand(p.pos) && p.level == 1 && p.shownLevel() == 2, p, "indoor entrance");
    check(!p.social() && p.rooms.size() == 6 && p.rooms[1].id == 2 && p.rooms[1].kind == RoomUse::Computer &&
              changwang::weatherLab(p.level, p.rooms[1].id),
          p, "weather lab");
    const auto spawn = p.pos;
    const auto& lab = p.rooms[1];
    step(p, player, {s.axis, 0.});
    step(p, player, {lab.door, 0.});
    step(p, player, {lab.door, lab.center()});
    check(p.here() == 1, p, "walk into 202");
    step(p, player, {lab.door, lab.lectern().z + .946});
    check(p.byDesk() && p.here() == 1, p, "reachable controls");
    p.state(1) = {3, true};
    step(p, player, {lab.door, 0.});
    step(p, player, {s.axis, 0.});
    step(p, player, spawn);
    check(p.byDoor(), p, "return from 202");
    auto portal = outside;
    portal.ang = turn(halfTurn + portal.ang);
    Pose out;
    check(FreeTravel::spot(player, portal, -1, out, 3.), p, "free exit spot");
    check((out.p - portal.p).len() < .01 && std::abs(out.h - portal.h) < .001, p, "same landing");
    p.leave();
    p.enter(oufangSite);
    check(p.state(1).slide == -1 && !p.state(1).dim, p, "separate Ou Fang projector");
    p.leave();
    p.enter(changwangSite);
    check(p.state(1).slide == 3 && p.state(1).dim, p, "remember projector in 202");
}

int main(int argc, char** argv) {
    std::ifstream in(argc > 1 ? argv[1] : "Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
    City city;
    if (!city.load(bytes.data(), bytes.size()))
        return 2;
    Run player(city);
    TeachingPlan p;
    visit(p, player, city);
    const int floors = p.building().levels;
    check(floors == 5, p, "five floors");
    int rooms = 0, chairs = 0, available = 0;
    for (int f = 0; f < floors; ++f) {
        p.enter(changwangSite, f);
        check(p.canStand(p.pos) && p.byDoor() == (f == 1), p, "spawn and door");
        check(p.rooms.size() == 6, p, "room count");
        for (int i = 0; i < int(p.rooms.size()); ++i) {
            const auto& room = p.rooms[i];
            check(room.id == i + 1 && room.kind == changwang::kind(f, room.id), p, "matching room label");
            check(p.controlIndex(i) >= 1024 && p.controlIndex(i) < int(p.states.size()), p,
                  "independent room state");
        }
        available += traverse(p);
        rooms += int(p.rooms.size());
        chairs += int(p.chairs.size());
        p.changeLevel(f);
        check(p.byLift() && p.canStand(p.pos), p, "lift arrival");
    }
    for (double dt : {1. / 144., 1. / 30., .2}) {
        p.changeLevel(0);
        p.sync(player);
        for (int j = 0; j < floors - 1; ++j)
            stair(p, player, 1, dt);
        for (int j = 0; j < floors - 1; ++j)
            stair(p, player, -1, dt);
        check(!p.level, p, "returned to ground floor");
    }
    std::cout << "Changwang interior: " << floors << " floors, " << rooms << " rooms, " << chairs << " seats, "
              << available << " free, " << checks << " checks, " << errors << " failures\n";
    return errors ? 1 : 0;
}
