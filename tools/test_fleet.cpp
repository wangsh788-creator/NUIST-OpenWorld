// Uses production physics, map and random parking events. No user profile is read.
#include "BikeFleet.h"
#include <fstream>
#include <iostream>
#include <string_view>
#include <iterator>
using namespace nl;
int errors = 0, checks = 0;

void require(bool value, const char* label) {
    ++checks;
    if (value)
        return;
    if (++errors <= 35)
        std::cerr << "FAIL " << label << "\n";
}

struct Session {
    Run sim;
    BikeFleet fleet;

    explicit Session(const City& city) : sim(city) { fleet.init(sim); }

    void step(double dt, Commands cmd = {}) {
        fleet.before(sim, cmd);
        sim.tick(dt, cmd);
        fleet.tick(sim, dt);
    }

    void beside(int id) {
        auto p = sim.cars[id].pose;
        sim.place(p.p + front(p.ang) * 1.46, turn(p.ang + halfTurn), p.h);
    }

    void roundTrip() {
        auto before = fleet.encode();
        BikeFleet temp = fleet;
        require(temp.decode(before, sim) && temp.encode() == before, "fleet roundtrip");
        require(!temp.decode(before.substr(0, before.size() / 2), sim) && temp.encode() == before,
                "incomplete state rolls back");
        require(!temp.decode(before + " x", sim) && temp.encode() == before, "extra data rolls back");
    }
};

// Shared rentals must not start on the surveyed approach to the underpass.
// The same street is followed on foot between the dorms and the group photo.
void underpassApproach(const City& city) {
    constexpr V west{-1946.14, 230.48}, east{-1873.81, 218.40};
    // The former straight centreline crosses the planted island now. Keep
    // both original endpoints and take each of the mapped branches both ways.
    for (const char* branch : {"mingde-cedar-north", "mingde-cedar-south"}) {
        const auto rd =
            std::find_if(city.roads.begin(), city.roads.end(), [&](const auto& r) { return r.id == branch; });
        require(rd != city.roads.end() && rd->points.size() > 10, "both through lanes are present");
        if (rd == city.roads.end() || rd->points.size() <= 10)
            continue;
        const V middle = rd->points[rd->points.size() / 2];
        for (bool outward : {true, false})
            for (int mode : {0, 1, 2}) {
                Session s(city);
                auto& sim = s.sim;
                const V start = outward ? west : east, goal = outward ? east : west;
                const V along = (goal - start).unit();
                auto route = rd->points;
                if (!outward)
                    std::reverse(route.begin(), route.end());
                route.insert(route.begin(), start);
                route.push_back(goal + along * 7.);
                sim.place(start, along.yaw(), city.ground(start).h);
                if (mode) {
                    sim.cars[mode - 1].pose = sim.player;
                    sim.driving = mode - 1;
                }
                Commands input;
                input.throttle = 1.;
                input.sprint = true;
                double closest = 100.;
                bool hit = false;
                for (int n = 0; n < 60 * 16 && (goal - sim.focus().p).dot(along) > .45; ++n) {
                    const Pose current = sim.focus();
                    closest = std::min(closest, (middle - current.p).len());
                    const double look = mode == 1 ? 4.48 : mode == 2 ? 2.97 : 1.12;
                    const auto aim = current.p + along * look;
                    size_t j = 1;
                    while (j + 1 < route.size() && (aim - route[j]).dot(along) > 0.)
                        ++j;
                    const V segment = route[j] - route[j - 1];
                    const V point =
                        route[j - 1] +
                        segment * clamp((aim - route[j - 1]).dot(along) / segment.dot(along), 0., 1.);
                    const V delta = point - current.p;
                    input.view = delta.yaw();
                    if (mode) {
                        const auto& car = sim.cars[mode - 1];
                        const double curvature = 2. * delta.dot(right(current.ang)) / delta.size2();
                        const double limit =
                            (mode == 1 ? .595 : .635) / (1. + std::abs(car.speed) * (mode == 1 ? .048 : .06));
                        input.steer = clamp(std::atan(curvature * car.axle()) / limit, -1., 1.);
                        input.speedLimit = std::abs((middle - current.p).dot(along)) < 23. ? 6.72 : 12.;
                    }
                    s.step(1. / 60., input);
                    hit |= sim.contact.kind != ImpactKind::None;
                }
                const auto error = (goal - sim.focus().p).len();
                if (hit || error >= .55 || closest >= .68)
                    std::cerr << branch << " dir=" << outward << " mode=" << mode << " hit=" << hit
                              << " goal=" << error << " midpoint=" << closest << "\n";
                require(closest < .68, "pass the cedar on the selected side");
                require(!hit && error < .55, mode == 0   ? "walk to group photo"
                                             : mode == 1 ? "sedan underpass approach"
                                                         : "bike underpass approach");
            }
    }
}

void fleetTests(const City& map) {
    Session s(map);
    auto& f = s.fleet;
    auto& r = s.sim;
    require(f.count(false) == 50 && f.count(true) == 0 && r.cars.size() == 58, "50 shared, 1 own");
    int flat = 0, low = 0, rides = 0;
    for (int id = 0; id < int(r.cars.size()); id++) {
        if (!f.valid(id) || id == BikeFleet::own)
            continue;
        auto& car = r.cars[id];
        const auto pose = car.pose;
        require(map.scooterFits(pose.p, pose.ang, pose.h), "on campus bay");
        for (double k : {-.53, 0., .53}) {
            const auto p = pose.p + front(pose.ang) * k;
            require(!map.blocked(p, pose.h, .34, 1.74) && !map.ground(p, pose.h).wet, "parked scooter clear");
            for (int n = 0; n < int(r.cars.size()); n++)
                if (n != id) {
                    V q = p;
                    require(!r.cars[n].overlaps(q, pose.h, .34), "parked scooter separated");
                }
        }
        s.beside(id);
        require(f.nearest(r) == id, "nearest independent of battery");
        require(f.interact(r, id) == std::string_view("needScan") && f.scanned < 0 && r.driving < 0,
                "F opens scan");
        require(f.scan(r, id, true) == std::string_view("needScan") && r.driving < 0, "no unlock before scan");
        const auto result = std::string_view(f.scan(r, id, false));
        require(f.scanned == id, "scan success");
        if (f.charge(id) <= 0) {
            ++flat;
            require(result == "emptyBike" && f.scan(r, id, true) == std::string_view("emptyBike") &&
                        r.driving < 0,
                    "empty cannot ride");
        } else {
            ++rides;
            low += f.charge(id) <= 8;
            require(result == "scanned" && f.scan(r, id, true) == std::string_view("enter") && r.driving == id,
                    "unlock");
            s.roundTrip();
            require(r.interact() && r.driving < 0, "dismount at rack");
            f.departed(r, id);
            require(f.scanned < 0 && f.pending < 0, "return clears scan");
            s.beside(id);
            f.interact(r, id);
            f.scan(r, id, false);
        }
        const int alt = f.nearest(r, id);
        require(alt >= 0 && alt != id, "alternate exists");
        std::string_view state = f.choose(r, 3, false, r.player.ang);
        require((state == "needScan" || state == "locate") && f.pending == alt && r.driving < 0,
                "explicit alternate never auto-unlocks");
        f.scanned = f.pending = -1;
    }
    std::cout << "Shared fleet: charged " << rides << " (low " << low << "), flat " << flat << "\n";
    require(flat > 0 && low > 0 && rides + flat == 50, "battery cases");
    s.roundTrip();
    // An unlocked shared scooter drives itself to zero in a straight, clear lane.
    const int id = 14;
    auto& car = r.cars[id];
    car.pose = {{-1530., 250.}, .055, -.13};
    s.beside(id);
    f.interact(r, id);
    f.scan(r, id, false);
    f.scan(r, id, true);
    require(r.driving == id && f.event == 3, "low alarm before depletion");
    Commands go;
    go.throttle = 1;
    // Keep the run short and entirely on this lane. Consumption is in metres.
    f.slots[id].battery = .18;
    for (int j = 0; j < 240 && f.charge(id) > 0; j++)
        s.step(1. / 60., go);
    require(f.charge(id) == 0 && f.event == 4 && r.driven > 6.8, "depletion");
    for (int j = 0; j < 180; j++)
        s.step(1. / 60., go);
    require(std::abs(car.speed) < .0001, "empty scooter cannot accelerate");
    s.roundTrip();
}

void targeting(const City& map) {
    // Use a real three-bike rack. The selected lock is one space away from
    // the physically closest vehicle; only the selected id should be scanned.
    Session initial(map);
    constexpr int first = 10, selected = 11;
    {
        auto s = initial;
        auto& r = s.sim;
        auto& f = s.fleet;
        s.beside(first);
        require(r.closestCar() == first && f.nearest(r) == first, "nearest rack bike");
        require(f.charge(selected) == 0. && !f.knownEmpty(selected) && f.canInteract(r, selected),
                "unknown flat is still approachable");
        require(f.nearest(r, -1, selected) == selected && f.interactionTarget(r, selected) == selected,
                "pin beats closer bike");
        require(f.choose(r, 1, false, 0., selected) == std::string_view("needScan") && f.pending == selected,
                "K and F select same lock");
        require(f.interactionTarget(r) == selected, "pending scan stays on target");
        require(f.scan(r, selected, false) == std::string_view("emptyBike") && f.knownEmpty(selected),
                "first scan reveals flat");
        require(!f.selectable(r, selected) && !f.canInteract(r, selected) &&
                    f.interactionTarget(r, selected) == first,
                "do not reselect scanned flat");
        auto saved = f.encode();
        auto loaded = initial.fleet;
        require(loaded.decode(saved, r) && loaded.encode() == saved && loaded.knownEmpty(selected),
                "legacy scan restores known flat");
        require(f.choose(r, 3, false, 0., first) == std::string_view("needScan") && f.pending == first,
                "change to specified alternative");
        s.beside(selected);
        require(f.knownEmpty(selected) && f.nearest(r) != selected && f.interactionTarget(r) == first,
                "switching locks remembers empty neighbour");
        require(f.scan(r, first, false) == std::string_view("scanned") && f.interactionTarget(r) == first,
                "scanned target before adjacent bike");
        auto race = s;
        race.fleet.slots[first].borrowed = 3.;
        require(race.fleet.interactionTarget(race.sim, first) != first &&
                    race.fleet.scan(race.sim, first, true) == std::string_view("inUse") && race.sim.driving < 0,
                "bike taken between scan and unlock");
        race.fleet.tick(race.sim, .01);
        require(race.fleet.pending < 0 && race.fleet.scanned < 0, "rental clears pending and scanned lock");
        require(race.fleet.interact(race.sim, selected) == std::string_view("emptyBike") &&
                    race.fleet.scanned == selected,
                "empty response always identifies the matching lock");
        require(f.interact(r, f.interactionTarget(r)) == std::string_view("enter") && r.driving == first,
                "same lock unlocked");
        require(f.interactionTarget(r) == -1 && !f.canInteract(r, first) && r.interact(-1) && r.driving < 0,
                "explicit no target still permits dismount");
        f.departed(r, first);
        f.slots[selected].battery = 68.;
        require(!f.knownEmpty(selected) && f.selectable(r, selected), "serviced bike becomes selectable");
        s.roundTrip();
    }
    {
        auto s = initial;
        auto& r = s.sim;
        auto& f = s.fleet;
        s.beside(first);
        require(!r.interact(-1) && !r.interact(int(r.cars.size())) && r.driving < 0,
                "no target cannot fall back to closest");
        require(!f.selectable(r, -1) && !f.canInteract(r, 999) && f.nearest(r, first, first) != first,
                "invalid and excluded pins");
        f.slots[first].borrowed = 6.;
        require(f.interactionTarget(r, first) != first && f.nearest(r, -1, first) != first &&
                    !f.canInteract(r, first),
                "newly rented bike not offered");
        require(f.interact(r, first) == std::string_view("inUse") && r.driving < 0,
                "rental race rechecked at input");
        f.slots[first].borrowed = 0.;
        r.cars[selected].pose.h += 3.5;
        require(!f.canInteract(r, selected) && f.interactionTarget(r, selected) < 0,
                "another floor cannot steal an adjacent scan");
        require(f.interact(r, selected) == std::string_view("locate") && !r.interact(selected),
                "no unlock across floors");
        r.cars[selected].pose = initial.sim.cars[selected].pose;
        r.cars[selected].sunk = true;
        require(!f.selectable(r, selected) && !f.canInteract(r, selected), "submerged bike skipped");
        r.cars[selected].sunk = false;
        r.onFloor = false;
        require(f.interactionTarget(r) < 0 && !f.canInteract(r, first), "no midair arrival");
        r.onFloor = true;
        r.inWater = true;
        require(f.interactionTarget(r) < 0 && !f.canInteract(r, first), "no underwater arrival");
    }
    for (int id : {0, 2}) {
        auto s = initial;
        auto& r = s.sim;
        auto& f = s.fleet;
        const auto& car = r.cars[id];
        const V side = right(car.pose.ang);
        r.enableRoam();
        r.place(car.pose.p + side * (car.halfWidth() + 1.15), car.pose.ang, car.pose.h);
        r.cars[first].pose = {r.player.p + side * .84, r.player.h, car.pose.ang};
        f.slots[first].borrowed = 5.;
        require(r.closestCar() == first && f.interactionTarget(r) == id, "rented bike cannot mask car or bus");
        require(f.interactionTarget(r, selected) == id && r.interact(id) && r.driving == id,
                "pin elsewhere keeps exact car or bus usable");
        require(r.interact(-1) && r.driving < 0, "exact car or bus exit");
    }
    {
        auto s = initial;
        auto& r = s.sim;
        auto& f = s.fleet;
        s.beside(first);
        require(f.choose(r, 2, true, 0.) == std::string_view("towed") && f.stage == 1, "recovery started");
        require(f.interactionTarget(r, BikeFleet::own) == first && f.canInteract(r, first),
                "distant tow leaves other bikes usable");
        f.interact(r, first);
        f.scan(r, first, false);
        require(f.scan(r, first, true) == std::string_view("enter") && r.driving == first && f.stage == 1,
                "shared ride does not cancel tow");
        require(r.interact(-1), "dismount during tow");
        f.departed(r, first);
        s.beside(BikeFleet::own);
        require(f.selectable(r, BikeFleet::own) && f.interactionTarget(r) == BikeFleet::own,
                "recovery still works outside campus");
        require(f.interact(r, BikeFleet::own) == std::string_view("enter") && f.stage == 2, "resume recovery");
    }
    {
        auto s = initial;
        auto& r = s.sim;
        auto& f = s.fleet;
        s.beside(selected);
        f.scan(r, selected, false);
        r.enableRoam();
        require(f.canInteract(r, selected) && f.interactionTarget(r, selected) == selected,
                "free ride can use a known flat");
        require(f.interact(r, selected) == std::string_view("enter") && f.charge(selected) == 100.,
                "free ride replenishes the same bike");
    }
    // Find real short cross-sections with clear endpoints on either side.
    // Free roam removes the campus rule while keeping physical barriers.
    auto barrier = [&](V a, V b, bool rail) {
        if ((a - b).len() < 2.)
            return false;
        const V mid = (a + b) * .5, n = (b - a).unit().cw(), from = mid - n * 1.1, to = mid + n * 1.1;
        if (map.fenceBetween(from, to, .055) != rail || !map.blocked(mid, 1.05, .12, .2))
            return false;
        for (V p : {from, to}) {
            if (std::abs(map.ground(p).h - .055) > .1 || map.blocked(p, .055, .35, 1.74))
                return false;
        }
        auto s = initial;
        auto& r = s.sim;
        auto& f = s.fleet;
        r.enableRoam();
        r.place(from, n.yaw(), .055);
        r.cars[first].pose = {to, .055, n.yaw()};
        require(f.selectable(r, first) && !f.canInteract(r, first) && f.interactionTarget(r, first) != first,
                "blocked pin is not an arrival");
        require(!r.interact(first) && f.interact(r, first) == std::string_view("locate") && r.driving < 0,
                "F cannot pass through barrier");
        return true;
    };
    bool fence = false, wall = false;
    for (const auto& span : map.fences)
        if ((fence = barrier(span.a, span.b, true)))
            break;
    for (const auto& solid : map.blocks) {
        if (solid.bottom > 1. || solid.top < 1.3 || solid.outline.pts.empty())
            continue;
        V prev = solid.outline.pts.back();
        for (V p : solid.outline.pts) {
            if ((wall = barrier(prev, p, false)))
                break;
            prev = p;
        }
        if (wall)
            break;
    }
    require(fence && wall, "exercised physical fence and wall");
}

void autoTow(const City& map) {
    int first = 0, late = 0;
    for (int seed = 0; seed < 24; seed++) {
        Session s(map);
        auto& f = s.fleet;
        auto& r = s.sim;
        f.random ^= unsigned(seed + 7) * 0x9e3779b9u;
        r.cars[1].pose = {{-1527.34, 253.46}, .08, 0};
        require(!f.legal(r), "plaza outside designated bay");
        s.beside(1);
        f.interact(r, 1);
        require(r.interact(), "leave personal bike");
        f.departed(r, 1);
        require(f.event == 9, "warning for improper parking");
        for (int t = 0; t < 420; t++)
            f.tick(r, .2);
        require(f.stage == 0 && f.risk >= 83.9, "no removal while standing at vehicle");
        r.place({-1520., 279.}, -.1, .07);
        f.event = 0;
        f.tick(r, .2);
        if (f.stage == 1)
            ++first;
        else
            ++late;
        for (int t = 0; t < 5000 && !f.onQuest(); ++t)
            f.tick(r, .2);
        require(f.stage == 1 && f.event == 5 && !map.inCampus(r.cars[1].pose.p), "natural tow goes off campus");
        auto pos = r.cars[1].pose.p;
        require(f.choose(r, 0, true, 0) == std::string_view("towed") && (pos - r.cars[1].pose.p).len() < .001,
                "cannot bypass tow");
        s.roundTrip();
    }
    require(first > 0 && late > 0, "randomized checks have both outcomes");
    std::cout << "Tow trials: " << first << " first check, " << late << " later check\n";
    Session safe(map);
    safe.sim.cars[1].pose = {{-1175.4, 465.06}, .055, 0.};
    require(!safe.fleet.legal(safe.sim), "old station rack is not a campus bay");
    require(safe.fleet.normalizeCampus(safe.sim) == 1 && safe.fleet.legal(safe.sim),
            "restore to inner campus bay");
    for (V p : {BikeFleet::rack, V{-1376.082, 283.438}, V{-1381.5, 246.5}, V{-1341.8, 390.45}}) {
        safe.sim.cars[1].pose = {p, .072, 0};
        require(safe.fleet.legal(safe.sim), "parking and garage exemptions");
        for (int j = 0; j < 1600; ++j)
            safe.fleet.tick(safe.sim, .2);
        require(!safe.fleet.onQuest() && safe.fleet.risk == 0, "safe parking");
    }
}

void returnToCampus(const City& map, double dt) {
    Session s(map);
    auto& f = s.fleet;
    auto& r = s.sim;
    r.place({-1528., 254.}, 0, .07);
    require(std::string_view(f.choose(r, 2, false, 0)) == "none" && !f.onQuest(), "story cannot force tow");
    require(std::string_view(f.choose(r, 2, true, 0)) == "towed" && f.stage == 1, "sandbox event");
    auto& car = r.cars[1];
    const auto a = car.pose;
    r.place(a.p - front(a.ang) * 1.54, a.ang, a.h);
    require(r.closestCar() == 1 && std::string_view(f.interact(r, 1)) == "enter" && f.pushing(r), "collect");
    s.roundTrip();
    double maxSpeed = 0;
    bool spotted = false, passed = false;
    require(!f.hasPermit(1) && !f.registerWalk(r, 0), "no permit and no remote approval");
    for (int n = 0; n < int(50 / dt) && f.stage == 2; n++) {
        auto p = car.pose;
        Commands cmd;
        cmd.throttle = 1;
        cmd.steer = clamp(turn((BikeFleet::gate - p.p).yaw() - p.ang) * 2.25, -1, 1);
        s.step(dt, cmd);
        maxSpeed = std::max(maxSpeed, (car.pose.p - p.p).len() / dt);
        if (r.guardStop >= 0) {
            int post = r.guardStop;
            require(!passed && f.stage == 2 && std::abs(car.speed) < .01, "guard must stop before recovery");
            require(!f.registerWalk(r, post), "the impounded bike has no permit");
            if (!spotted && !r.watch(post).gap()) {
                require(f.trySlip(r) == BikeFleet::Slip::Caught && r.escort < 0, "watched");
                spotted = true;
            } else if (spotted && r.watch(post).gap()) {
                require(f.trySlip(r) == BikeFleet::Slip::Moving && r.slipping, "take opportunity");
                require(f.trySlip(r) == BikeFleet::Slip::Unavailable, "consume once");
                passed = true;
            }
        }
    }
    require(spotted && passed && r.escort < 0 && !r.slipping && !f.hasPermit(1), "one crossing consumed");
    require(maxSpeed <= 1.85001 && maxSpeed > 1.76 && f.stage == 3 && r.driving == 1, "walk, then ride");
    s.roundTrip();
    for (int n = 0; n < int(30 / dt) && f.stage == 3; n++) {
        auto p = car.pose;
        Commands cmd;
        const V to = BikeFleet::rack - p.p;
        double d = to.len();
        if (d < 4.33 && std::abs(car.speed) < 3.7)
            break;
        cmd.throttle = car.speed < 3.4 ? .88 : .12;
        cmd.brake = d < 4.;
        cmd.steer = clamp(turn(to.yaw() - p.ang) * 2.1, -1, 1);
        s.step(dt, cmd);
    }
    require(r.interact() && r.driving < 0, "allow dismount");
    f.departed(r, 1);
    require(f.stage == 4 && f.event == 8 && f.legal(r), "complete at rack");
    s.roundTrip();
    std::cout << "Return: dt=" << dt << " cap=" << maxSpeed << " stage=" << f.stage << " at " << car.pose.p.x
              << ',' << car.pose.p.z << "\n";
}

void neighbours(const City& city) {
    Session s(city);
    auto& r = s.sim;
    auto& f = s.fleet;
    r.place({-1174.4, 459.1}, 0, .06);
    int rentals = 0, ends = 0;
    double total = 0;
    std::vector<bool> was(r.cars.size(), false);
    for (int j = 0; j < 3600; ++j) {
        f.tick(r, .1);
        for (int i = 0; i < int(r.cars.size()); ++i) {
            if (f.rented(i)) {
                if (!was[i]) {
                    ++rentals;
                    was[i] = true;
                    require(f.charge(i) > 0 && i != 1 && f.interact(r, i) == std::string_view("inUse"),
                            "cannot take occupied bike");
                }
                total += .1 * std::abs(r.cars[i].speed);
                require(!city.ground(r.cars[i].pose.p, r.cars[i].pose.h).wet, "rental stays dry");
            } else if (was[i]) {
                ++ends;
                was[i] = false;
            }
        }
        if (j % 120 == 0)
            s.roundTrip();
    }
    std::cout << "NPC: rentals=" << rentals << " returned=" << ends << " distance=" << total << " m\n";
    require(rentals >= 9 && ends >= 8 && total > 35., "real NPC pickups, rides and returns");
}

// Hold the player at one spot for two hours. A useful failure case is that
// all riders eventually park against obstacles and no further trips start.
void sustainedRentals(const City& map, V watch, double dt, unsigned seed) {
    Session s(map);
    auto& f = s.fleet;
    auto& r = s.sim;
    f.random ^= seed;
    r.place(watch, -1, .06);
    const int n = int(r.cars.size());
    std::vector<bool> used(n, false);
    std::vector<Pose> last(n);
    for (int i = 0; i < n; i++)
        last[i] = r.cars[i].pose;
    int rentals = 0, ends = 0, longest = 0, inWindow = 0, minimum = 999, swaps = 0, missing = 0, overlap = 0;
    double distance = 0, furthest = 0;
    int flatWindows = 0, lowWindows = 0, stockouts = 0;
    std::vector<double> charge(n);
    for (int id = 0; id < n; id++)
        charge[id] = f.charge(id);
    const int ticks = int(std::lround(7200. / dt)), window = int(std::lround(600. / dt));
    for (int j = 1; j <= ticks; j++) {
        f.tick(r, dt);
        for (int id = 0; id < n; ++id)
            if (f.valid(id) && id != BikeFleet::own) {
                const auto& v = r.cars[id];
                const auto pos = v.pose;
                const auto prev = last[id];
                const double moved = (pos.p - prev.p).len();
                if (f.rented(id)) {
                    if (!used[id]) {
                        ++rentals;
                        ++inWindow;
                        used[id] = true;
                    }
                    distance += moved;
                } else if (used[id]) {
                    used[id] = false;
                    ++ends;
                }
                if (moved > 6. * dt + .02) {
                    ++swaps;
                    require(!f.rented(id) && std::min((prev.p - watch).len(), (pos.p - watch).len()) > 150.,
                            "no visible service move");
                    require(!map.ground(pos.p, pos.h).wet && !map.blocked(pos.p, pos.h, .355, 1.75),
                            "returned to dry rack");
                    for (int other = 0; other < n; other++)
                        if (other != id) {
                            for (double d : {-.53, 0., .53}) {
                                auto q = pos.p + front(pos.ang) * d;
                                if (r.cars[other].overlaps(q, pos.h, .34))
                                    ++overlap;
                            }
                        }
                }
                if (f.charge(id) > charge[id])
                    require((pos.p - watch).len() > 165. && !f.rented(id),
                            "never recharge observed or occupied bike");
                charge[id] = f.charge(id);
                last[id] = pos;
            }
        if (j % window == 0) {
            int flat = 0, low = 0;
            for (int id = 0; id < n; id++)
                if (f.valid(id) && id != BikeFleet::own && !f.rented(id)) {
                    if (f.charge(id) == 0.)
                        ++flat;
                    else if (f.charge(id) <= 8.)
                        ++low;
                }
            flatWindows += flat > 0;
            lowWindows += low > 0;
            stockouts += flat + low > 20;
            minimum = std::min(minimum, inWindow);
            longest = std::max(longest, inWindow);
            if (!inWindow)
                ++missing;
            inWindow = 0;
            s.roundTrip();
            require(f.count(true) + f.count(false) == 50, "fleet size preserved over time");
            const int id = f.nearest(r);
            if (id >= 0)
                furthest = std::max(furthest, (r.cars[id].pose.p - watch).len());
        }
    }
    std::cout << "Two hours dt=" << dt << " rentals=" << rentals << " returned=" << ends
              << " distance=" << distance << " m, min/peak per 10min=" << minimum << '/' << longest
              << " empty windows=" << missing << " farthest nearest=" << furthest << "m service=" << swaps
              << " overlaps=" << overlap << " flat windows=" << flatWindows << " low=" << lowWindows << "\n";
    require(minimum >= 8 && rentals > 150 && rentals - ends < 3, "rentals continue across two hours");
    require(distance > 2500. && swaps >= 25, "offscreen circulation and pickup");
    require(!overlap, "clearance for parked bikes after service");
    require(flatWindows > 1 && lowWindows > 1 && !stockouts, "long-term battery variety and availability");
}

void swim(const City& city, double dt) {
    Run r(city);
    r.place({-2393., 223.}, 0, -1.31);
    require(r.inWater && r.onFloor, "water start");
    double peak = -2.;
    for (int j = 0; j < int(12. / dt); ++j) {
        Commands c;
        c.jump = true;
        c.throttle = (j % 30 < 12 ? .18 : 0.);
        c.view = j * .65;
        r.tick(dt, c);
        peak = std::max(peak, r.player.h);
        require(r.inWater && !r.enteredWater && r.player.h < -.55, "repeated kick never switches to standing");
    }
    require(peak > -1.23, "moves vertically");
    bool left = false;
    for (int j = 0; j < int(55. / dt); ++j) {
        Commands c;
        c.throttle = 1;
        c.view = 0;
        r.tick(dt, c);
        if (!r.inWater && r.onFloor) {
            left = true;
            break;
        }
    }
    require(left && r.player.h > -.22, "climb onto dry bank");
    std::cout << "Swim: dt=" << dt << " peak=" << peak << " bank=" << r.player.h << "\n";
}

int main() {
    std::ifstream in("Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(in)), {});
    City town;
    if (!town.load(data.data(), data.size()))
        return 2;
    underpassApproach(town);
    fleetTests(town);
    targeting(town);
    neighbours(town);
    autoTow(town);
    sustainedRentals(town, {-1174.4, 459.1}, .2, 0);
    sustainedRentals(town, {-2373.1, 465.7}, 1. / 30., 0x983817a1u);
    for (double dt : {.2, .1, 1. / 30., 1. / 60., 1. / 144.}) {
        returnToCampus(town, dt);
        swim(town, dt);
    }
    std::cout << checks << " checks, " << errors << " failures\n";
    return errors ? 1 : 0;
}
