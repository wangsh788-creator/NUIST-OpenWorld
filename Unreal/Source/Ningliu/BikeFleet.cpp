#include "BikeFleet.h"
#include <charconv>
#include <string_view>
#include <iterator>

namespace nl {
namespace {
struct BikeLot {
    V centre;
    double yaw;
};

// The centres belong to the game map. Extra space in front of each row
// lets someone walk up to any lock and manoeuvre a bike out.
constexpr BikeLot lots[] = {// Both entrance rows face along the road, away from the canal. Riders
                            // otherwise leave returned rentals across the narrow promenade.
                            {{-1339.02, 390.09}, 1.441},
                            {{-1368.0, 390.6}, -1.701},
                            {{-1141.5, 139.4}, -1.32},
                            {{-1226, 29}, 1.51},
                            {{-1394, 291.5}, 3.0},
                            {{-1543.0, 265.3}, -0.15},
                            // Park parallel to the south verge, clear of the underpass approach.
                            {{-1782.0, 39}, -0.31},
                            {{-1893.12, 230.1}, -1.7363},
                            {{-1938.2, 304.2}, 0.08},
                            {{-2361, 438}, 1.41},
                            {{-2158, 455}, -0.03},
                            {{-2588, 545}, 1.30},
                            {{-2735, 683}, -2.12},
                            {{-2866, 655}, -0.20},
                            {{-2317.0, 695.5}, 1.53},
                            {{-3038.2, 322.4}, -0.52}};

void parked(Vehicle& v, Pose p) {
    v = Vehicle{};
    v.type = Type::Scooter;
    v.pose = v.home = p;
}

void stopBike(Vehicle& v) {
    v.vel = {};
    v.speed = v.steer = v.steerYaw = v.slide = v.roll = v.pitch = v.vert = 0;
    v.braking = false;
    v.air = false;
}

void limitPush(Vehicle& v) {
    const double velocity = v.vel.len();
    if (velocity > 1.85)
        v.vel = v.vel * (1.85 / velocity);
    v.speed = clamp(v.speed, -1.85, 1.85);
    v.roll = v.pitch = 0;
}
}

double BikeFleet::rand01() {
    random = random * 1664525u + 1013904223u;
    return double(random) / 4294967296.0;
}

bool BikeFleet::canStand(const Run& sim, int ignore, V p, double a, double h, bool recovery) const {
    if (!recovery && !sim.city->scooterFits(p, a, h))
        return false;
    const auto f = front(a);
    for (double k : {0.53, 0.0, -0.53}) {
        V sample = p + f * k;
        const auto floor = sim.city->ground(sample, h, 0.55);
        if (floor.wet || floor.track || std::abs(floor.h - h) > 0.23 ||
            sim.city->blocked(sample, h, 0.373, 1.82))
            return false;
        for (int n = 0; n < int(sim.cars.size()); ++n) {
            if (n == ignore)
                continue;
            const auto& other = sim.cars[n];
            if (!other.sunk && (other.pose.p - sample).size2() < 16.0 && other.overlaps(sample, h, 0.37))
                return false;
        }
    }
    return true;
}

void BikeFleet::init(Run& sim) {
    *this = BikeFleet{};
    if (sim.cars.size() > 10)
        sim.cars.resize(10);
    sim.cars.reserve(10 + 3 * std::size(lots));
    for (int i : {1, 4, 6})
        racks.push_back(sim.cars[i].pose.p);
    racks.push_back(rack);
    // Preserve the initial 10 vehicle indices used by v1 saves.
    for (const auto& lot : lots) {
        V centre = lot.centre;
        const V f = front(lot.yaw), r = right(lot.yaw);
        double best = 1e8;
        for (int ring = 0; ring < 26; ++ring) {
            for (int point = 0, n = std::max(1, ring * 6); point < n; ++point) {
                const auto pos = lot.centre + front(tau * point / n) * (0.91 * ring);
                const auto ground = sim.city->ground(pos);
                if (ground.wet || ground.track || std::abs(ground.h) > 0.35)
                    continue;
                double score = 0.91 * ring + (ground.road >= 0 ? 5.4 : 0.0) +
                               (sim.city->inCampus(pos) != sim.city->inCampus(lot.centre) ? 11.0 : 0.0);
                if (score >= best)
                    continue;
                bool good = true;
                for (double s : {0.0, 1.16, -1.16}) {
                    const auto seat = pos + r * s;
                    if (!canStand(sim, -1, seat, lot.yaw, ground.h) ||
                        !canStand(sim, -1, seat + f * 1.12, lot.yaw, ground.h)) {
                        good = false;
                        break;
                    }
                }
                if (good) {
                    centre = pos;
                    best = score;
                }
            }
            if (best <= (ring + 1) * 0.91)
                break;
        }
        racks.push_back(centre);
        for (double s : {-1.16, 0.0, 1.16}) {
            auto seat = centre + r * s;
            auto h = sim.city->ground(seat).h;
            if (!canStand(sim, -1, seat, lot.yaw, h)) {
                for (int ring = 1; ring <= 50; ++ring) {
                    bool found = false;
                    for (int point = 0; point < ring * 6; ++point) {
                        auto p = centre + front(tau * point / (ring * 6)) * 0.93 * ring;
                        auto height = sim.city->ground(p).h;
                        if (canStand(sim, -1, p, lot.yaw, height) && std::abs(height) < 0.4) {
                            seat = p;
                            h = height;
                            found = true;
                            break;
                        }
                    }
                    if (found)
                        break;
                }
            }
            Vehicle v;
            parked(v, {seat, h, lot.yaw});
            sim.cars.push_back(v);
        }
    }
    docks.reserve(sim.cars.size());
    for (const auto& car : sim.cars)
        docks.push_back(car.pose);
    slots.resize(sim.cars.size());
    for (int i = 0; i < int(slots.size()); ++i) {
        if (sim.cars[i].type != Type::Scooter)
            continue;
        auto& b = slots[i];
        b.active = true;
        b.battery = i == own ? 98.0 : std::floor(27.0 + rand01() * 72.0);
        if (i >= 10) {
            int row = (i - 10) / 3, col = (i - 10) % 3;
            if (row % 2 == 0 && col == (row + 1) % 3)
                b.battery = 0;
            else if (row % 3 == 1 && col == row % 3)
                b.battery = 3;
        }
    }
}

// Reconcile the pre-perimeter saves with the new bays. A passenger riding
// outside is left on foot at that same point. A pending tow remains playable.
int BikeFleet::normalizeCampus(Run& sim) {
    int changed = 0;
    for (int id = 0; id < int(slots.size()); ++id) {
        if (!valid(id))
            continue;
        auto& v = sim.cars[id];
        const auto safe = [&](Pose q) {
            if (!sim.city->scooterFits(q.p, q.ang, q.h))
                return false;
            for (double k : {-0.53, 0.0, 0.53})
                if (sim.city->nearFence(q.p + front(q.ang) * k, 0.34, q.h))
                    return false;
            return true;
        };
        if (recovering(id)) {
            if (safe(v.pose) && stage == 2) {
                stage = 3;
                v.home = v.pose;
            } else {
                if (sim.driving == own)
                    limitPush(v);
                continue;
            }
        }
        if (!safe(v.home))
            v.home = docks[id];
        if (safe(v.pose))
            continue;
        const bool mounted = sim.driving == id;
        const Pose prior = v.pose;
        Pose bay = docks[id];
        for (int ring = 0; ring < 30; ++ring) {
            bool found = false;
            const int n = std::max(1, ring * 6);
            for (int j = 0; j < n; ++j) {
                const V q = docks[id].p + front(tau * j / n) * (ring * 0.98);
                const auto floor = sim.city->ground(q);
                if (std::abs(floor.h) > 0.4 || !canStand(sim, id, q, bay.ang, floor.h))
                    continue;
                bay.p = q;
                bay.h = floor.h;
                found = true;
                break;
            }
            if (found)
                break;
        }
        parked(v, bay);
        slots[id].borrowed = slots[id].rest = slots[id].ride = 0;
        if (pending == id)
            pending = -1;
        if (scanned == id)
            scanned = -1;
        if (mounted) {
            V p = prior.p;
            const auto floor = sim.city->ground(p, prior.h);
            sim.city->resolve(p, floor.h, 0.296, 1.75, floor.h);
            sim.place(p, prior.ang, floor.h);
            previous = -1;
        }
        if (id == own)
            risk = 0;
        ++changed;
    }
    return changed;
}

bool BikeFleet::allowed(const Run& sim, int id) const {
    if (!valid(id) || id >= int(sim.cars.size()) || sim.cars[id].type != Type::Scooter)
        return false;
    if (sim.unrestricted || recovering(id) || id == sim.returnBike)
        return true;
    const auto& q = sim.cars[id].pose;
    return sim.city->inCampusAt(sim.player.p, sim.player.h) && sim.city->scooterFits(q.p, q.ang, q.h);
}

int BikeFleet::count(bool used) const {
    int total = 0;
    for (int i = 0; i < int(slots.size()); ++i)
        if (valid(i) && i != own && rented(i) == used)
            ++total;
    return total;
}

bool BikeFleet::inRange(const Run& sim, int id) const {
    return valid(id) && !toss.active() && std::isfinite(sim.vehicleGap(id));
}

bool BikeFleet::selectable(const Run& sim, int id) const {
    if (!valid(id) || id >= int(sim.cars.size()) || rented(id) || id == toss.id)
        return false;
    const auto& bike = sim.cars[id];
    if (bike.type != Type::Scooter || bike.sunk || bike.air)
        return false;
    // Only a scan or the player's own ride can reveal a flat battery.
    if (sim.unrestricted)
        return true;
    if (knownEmpty(id))
        return false;
    return recovering(id) || id == sim.returnBike ||
           sim.city->scooterFits(bike.pose.p, bike.pose.ang, bike.pose.h);
}

bool BikeFleet::canInteract(const Run& sim, int id) const {
    return inRange(sim, id) && !rented(id) && (sim.unrestricted || !knownEmpty(id)) && allowed(sim, id);
}

int BikeFleet::interactionTarget(const Run& sim, int preferred) const {
    if (sim.driving >= 0 || toss.active())
        return -1;
    if (canInteract(sim, preferred))
        return preferred;
    // Never swap a marked bike for its neighbour while the player is walking
    // to it. A distant recovery task must not force the player to finish it.
    const bool pinned = selectable(sim, preferred) && !(preferred == own && onQuest());
    if (!pinned) {
        for (int id : {sim.returnBike, pending, scanned, onQuest() ? own : -1})
            if (canInteract(sim, id))
                return id;
    }
    int hit = -1;
    double closest = std::numeric_limits<double>::infinity();
    for (int i = 0; i < int(sim.cars.size()); ++i) {
        const bool bike = sim.cars[i].type == Type::Scooter;
        if (bike && (pinned || !valid(i) || rented(i) || (!sim.unrestricted && knownEmpty(i))))
            continue;
        const double gap = sim.vehicleGap(i);
        if (gap < closest && (!bike || allowed(sim, i))) {
            hit = i;
            closest = gap;
        }
    }
    return hit;
}

int BikeFleet::nearest(const Run& sim, int except, int preferred) const {
    auto eligible = [&](int i) {
        return i != except && i != own && selectable(sim, i);
    };
    if (valid(sim.driving) && sim.driving != own && sim.driving != except)
        return sim.driving;
    if (eligible(preferred))
        return preferred;
    if (eligible(sim.returnBike))
        return sim.returnBike;
    int id = -1, nearby = -1;
    double best = 1.0e20, closest = std::numeric_limits<double>::infinity();
    for (int i = 0; i < int(slots.size()); ++i) {
        if (!eligible(i))
            continue;
        const auto& pos = sim.cars[i].pose;
        const double gap = sim.vehicleGap(i);
        if (gap < closest && allowed(sim, i)) {
            nearby = i;
            closest = gap;
        }
        const double d = (pos.p - sim.focus().p).size2() + std::abs(pos.h - sim.focus().h) * 4.0;
        if (d < best) {
            id = i;
            best = d;
        }
    }
    return nearby >= 0 ? nearby : id;
}

V BikeFleet::goal(const Run& sim) const {
    if (sim.driving != own)
        return sim.cars[own].pose.p;
    if (stage == 2 && wallRoute)
        return wallGoal.p;
    return stage == 2 ? gate : rack;
}

bool BikeFleet::legal(const Run& sim) const {
    const auto& p = sim.cars[own].pose;
    if (!sim.city->scooterFits(p.p, p.ang, p.h))
        return false;
    if (std::abs(p.h - 0.055) < 0.28)
        for (const auto& post : sim.city->guards)
            if (post.inBay(p.p))
                return true;
    for (V mark : racks)
        if ((p.p - mark).size2() <= 25.0)
            return true;
    // Model origin (-1379,266), facade rotated -9.5 degrees in the map.
    // Test in garage axes to include the outer bays, not the adjacent street.
    const V offset = p.p - V{-1379.0, 266.0};
    const double a = -9.5 * tau / 360.0;
    return std::abs(offset.dot(right(a))) <= 35.65 && std::abs(offset.dot(front(a))) <= 21.08 && p.h > -0.15 &&
           p.h < 0.63;
}

bool BikeFleet::bring(Run& sim, int id, double yaw) {
    if (!valid(id) || rented(id) || sim.driving >= 0 || sim.inWater || !sim.onFloor)
        return false;
    if (id == own && onQuest())
        return false;
    if (!sim.unrestricted && !sim.city->inCampusAt(sim.player.p, sim.player.h))
        return false;
    for (double d : {1.39, 1.78, 2.25}) {
        for (double off : {0.0, 0.62, -0.62, 1.24, -1.24, 1.86, -1.86, 2.48, -2.48, halfTurn}) {
            const auto p = sim.player.p + front(yaw + off) * d;
            auto floor = sim.city->ground(p, sim.player.h, 0.58);
            if (std::abs(floor.h - sim.player.h) > 0.47 || floor.platform || floor.track)
                continue;
            if (!canStand(sim, id, p, yaw, floor.h, sim.unrestricted) ||
                sim.city->fenceBetween(sim.player.p, p, floor.h))
                continue;
            parked(sim.cars[id], {p, floor.h, turn(yaw)});
            return true;
        }
    }
    return false;
}

bool BikeFleet::tow(Run& sim) {
    if (sim.driving == own || onQuest())
        return false;
    for (int ring = 0; ring <= 18; ++ring) {
        for (int q = 0, n = std::max(1, ring * 6); q < n; ++q) {
            V p = pickup + front(tau * q / n) * (0.98 * ring);
            const auto floor = sim.city->ground(p);
            const double a = (gate - p).yaw();
            if (floor.wet || floor.track || sim.city->inCampusAt(p, floor.h) ||
                (sim.focus().p - p).size2() < 1.65 || !canStand(sim, own, p, a, floor.h, true))
                continue;
            if (!canStand(sim, own, p + front(a) * 1.4, a, floor.h, true))
                continue;
            parked(sim.cars[own], {p, floor.h, a});
            toss = {};
            wallRoute = false;
            stage = 1;
            risk = 0;
            grace = 0;
            nextCheck = 75.0;
            event = 5;
            return true;
        }
    }
    return false;
}

const char* BikeFleet::mount(Run& sim, int id) {
    if (!inRange(sim, id))
        return "locate";
    if (rented(id))
        return "inUse";
    if (!allowed(sim, id))
        return "campusOnly";
    if (!sim.unrestricted && knownEmpty(id)) {
        pending = scanned = id;
        return "emptyBike";
    }
    if (!sim.unrestricted && id != own && scanned != id) {
        pending = id;
        scanned = -1;
        return "needScan";
    }
    if (sim.unrestricted) {
        slots[id].battery = 100.0;
        slots[id].knownFlat = false;
        if (id != own)
            scanned = id;
    }
    sim.driving = id;
    sim.walking = {};
    sim.motion = sim.lift = 0;
    sim.inWater = false;
    sim.onFloor = true;
    auto& v = sim.cars[id];
    v.braking = false;
    pending = -1;
    previous = id;
    slots[id].ride = 0;
    if (id == own) {
        risk = 0;
        nextCheck = 75.0;
        scanned = -1;
        if (stage == 1) {
            stage = 2;
            event = 6;
        }
    } else if (charge(id) <= 8.0)
        event = 3;
    return "enter";
}

const char* BikeFleet::interact(Run& sim, int id) {
    if (!valid(id) || sim.driving >= 0)
        return "none";
    if (rented(id))
        return "inUse";
    if (!allowed(sim, id))
        return "campusOnly";
    if (!inRange(sim, id))
        return id == own && stage == 1 ? "towed" : "locate";
    return mount(sim, id);
}

const char* BikeFleet::choose(Run& sim, int kind, bool summon, double yaw, int preferred) {
    if (kind == 2) {
        if (!summon)
            return "none";
        if (onQuest() || sim.returnBike >= 0)
            return "towed";
        if (sim.driving == own) {
            if (!sim.interact())
                return "blocked";
            departed(sim, own);
        }
        return tow(sim) ? "towed" : "blocked";
    }
    if (kind == 3 && sim.driving >= 0)
        return "blocked";
    if (kind != 0 && kind != 1 && kind != 3)
        return "none";
    if (sim.driving >= 0) {
        if (valid(sim.driving) && ((kind == 0) == (sim.driving == own)))
            return "enter";
        return "blocked";
    }
    const int id = kind == 0 ? own : nearest(sim, kind == 3 ? scanned : -1, preferred);
    if (id < 0)
        return "none";
    if (!sim.unrestricted && !recovering(id) && sim.returnBike != id &&
        !sim.city->inCampusAt(sim.player.p, sim.player.h))
        return "campusOnly";
    if (!inRange(sim, id)) {
        if (id == own && onQuest())
            return stage == 1 ? "towed" : "locate";
        if (!summon) {
            if (kind == 3)
                pending = id;
            return "locate";
        }
        if (!bring(sim, id, turn(yaw)))
            return "blocked";
    }
    return interact(sim, id);
}

const char* BikeFleet::scan(Run& sim, int id, bool unlock) {
    if (!valid(id) || id == own || sim.driving >= 0)
        return "none";
    if (rented(id))
        return "inUse";
    if (!allowed(sim, id))
        return "campusOnly";
    if (!inRange(sim, id))
        return "locate";
    if (unlock)
        return mount(sim, id);
    scanned = id;
    pending = id;
    slots[id].knownFlat = charge(id) <= 0.0;
    return charge(id) > 0.0 ? "scanned" : "emptyBike";
}

void BikeFleet::departed(Run& sim, int id) {
    previous = -1;
    if (!valid(id))
        return;
    sim.clearEscort();
    pending = scanned = -1;
    if (sim.returnBike == id) {
        if (!sim.unrestricted) {
            cancelEntry(sim);
            event = 13;
            return;
        }
        sim.returnBike = sim.returnPost = -1;
    }
    auto& v = sim.cars[id];
    if (v.sunk)
        parked(v, v.home);
    else
        stopBike(v);
    slots[id].rest = 0;
    if (id == own) {
        if (stage == 3 && (v.pose.p - rack).size2() <= 25.0 && sim.city->inCampusAt(v.pose.p, v.pose.h)) {
            stage = 4;
            event = 8;
            grace = 150.0;
            risk = 0;
            v.home = v.pose;
        } else if (!onQuest() && !sim.unrestricted) {
            bool safe = legal(sim);
            event = safe ? 10 : 9;
            risk = 0;
            nextCheck = 75.0;
            if (safe)
                v.home = v.pose;
        }
    }
}

#include "BikeEntry.inl"
#include "ReturnPlay.inl"

void BikeFleet::before(Run& sim, Commands& keys) {
    if (toss.active()) {
        keys = {};
        keys.brake = true;
    }
    keys.walkRecovery = crossing(sim);
    if (!valid(sim.driving))
        return;
    auto& v = sim.cars[sim.driving];
    if ((sim.forcing || sim.slipping) && sim.escort >= 0 && sim.escort < int(sim.city->guards.size())) {
        const auto& post = sim.city->guards[sim.escort];
        if (!keys.brake && keys.throttle >= 0) {
            keys.throttle = 1.0;
            if (std::abs(keys.steer) < 0.05)
                keys.steer = clamp(turn((post.out * (-sim.escortSide)).yaw() - v.pose.ang) * 1.8, -1.0, 1.0);
        }
        keys.speedLimit = sim.forcing ? 5.2 : 1.85;
        if (sim.slipping)
            limitPush(v);
    } else if (pushing(sim)) {
        limitPush(v);
        keys.speedLimit = 1.85;
        keys.sprint = false;
    } else if (!sim.unrestricted && sim.driving != own && charge(sim.driving) <= 0.0) {
        keys.throttle = 0;
        keys.brake = true;
    }
}

// A returned rental can be parked facing a wall. Simulate a trip from an
// unattended bike back to its bay only when both ends lie beyond the maximum
// scooter draw distance (143 m). The dock layout comes from init(), not from
// the moving vehicle home positions, and adds no fields to saved games.
void BikeFleet::replenish(Run& sim) {
    const V eye = sim.focus().p;
    int pick = -1, service = -1;
    double longest = 0.0, waiting = 280.0;
    for (int id = 0; id < int(slots.size()); ++id) {
        if (!valid(id) || id == own || id == sim.driving || rented(id) || scanned == id || pending == id)
            continue;
        const auto& b = slots[id];
        const auto& current = sim.cars[id].pose;
        // Rotate depleted batteries gradually instead of charging every
        // low vehicle in a single frame 280 seconds into a new journey.
        if (b.battery < 7.0) {
            if (b.rest > waiting && (current.p - eye).size2() > 165.0 * 165.0) {
                waiting = b.rest;
                service = id;
            }
            continue;
        }
        if (b.rest < 210.0 || b.rest <= longest)
            continue;
        const auto& bay = docks[id];
        if ((current.p - bay.p).size2() < 1.0 ||
            std::min((current.p - eye).size2(), (bay.p - eye).size2()) < 165.0 * 165.0)
            continue;
        if (!canStand(sim, id, bay.p, bay.ang, bay.h) ||
            !canStand(sim, id, bay.p + front(bay.ang) * 1.15, bay.ang, bay.h))
            continue;
        pick = id;
        longest = b.rest;
    }
    if (service >= 0) {
        auto& b = slots[service];
        b.battery = std::floor(73.0 + rand01() * 28.0);
        b.knownFlat = false;
        b.rest = 0.0;
    }
    if (pick >= 0) {
        auto& b = slots[pick];
        // Price the unseen trip at the same 40 m per percent as visible
        // rides. Bound travel by time off duty and a cross-campus trip.
        const auto direct = (sim.cars[pick].pose.p - docks[pick].p).len();
        const double budget = std::min(2400.0, b.rest * 4.0);
        const double trip = std::min(budget, std::max(direct, budget * (0.25 + 0.75 * rand01())));
        b.battery = std::max(0.0, b.battery - trip / 40.0);
        parked(sim.cars[pick], docks[pick]);
        b.rest = b.ride = 0.0;
    }
}

void BikeFleet::tick(Run& sim, double dt, bool away) {
    if (dt <= 0 || slots.empty())
        return;
    if (toss.active())
        advanceToss(sim, dt);
    if (previous >= 0 && previous != sim.driving)
        departed(sim, previous);
    previous = valid(sim.driving) ? sim.driving : -1;
    if (valid(sim.returnBike) && sim.driving != sim.returnBike &&
        (away || sim.driving >= 0 || !inRange(sim, sim.returnBike)))
        cancelEntry(sim);
    if (scanned >= 0 && sim.driving != scanned &&
        (away || rented(scanned) || sim.driving >= 0 ||
         (sim.cars[scanned].pose.p - sim.focus().p).size2() > 36.0 ||
         std::abs(sim.focus().h - sim.cars[scanned].pose.h) > 2.0))
        scanned = -1;
    if (pending >= 0 && (!inRange(sim, pending) || rented(pending) || away))
        pending = -1;
    if (valid(sim.driving)) {
        int id = sim.driving;
        auto& v = sim.cars[id];
        auto& b = slots[id];
        const double amount = sim.lastDrive;
        b.ride += amount;
        if (sim.unrestricted) {
            b.battery = 100.0;
            if (id == own && stage == 2 && sim.escort < 0 &&
                sim.city->scooterFits(v.pose.p, v.pose.ang, v.pose.h)) {
                stage = 3;
                event = 7;
            }
            if (sim.returnBike == id && sim.escort < 0 && sim.returnPost >= 0) {
                const auto& post = sim.city->guards[sim.returnPost];
                if (post.depth(v.pose.p) < -0.9 || !post.nearby(v.pose.p, 8.2))
                    sim.returnBike = sim.returnPost = -1;
            }
        }
        if (crossing(sim)) {
            if (!sim.forcing)
                limitPush(v);
            bool atPost = sim.escort >= 0 && sim.escort < int(sim.city->guards.size());
            if (atPost) {
                const auto& post = sim.city->guards[sim.escort];
                const double progress = post.depth(v.pose.p) * sim.escortSide;
                const bool clear = !v.sunk && !v.air && sim.city->scooterFits(v.pose.p, v.pose.ang, v.pose.h);
                const bool passed = post.internal()    ? progress < -2.95
                                    : sim.unrestricted ? progress < -1.16
                                                       : clear && progress < 0.0;
                if (passed) {
                    if (sim.forcing) {
                        ++sim.breaches;
                        event = 11;
                    } else
                        event = 12;
                    if (!post.internal()) {
                        if (id == own && stage == 2) {
                            stage = 3;
                            wallRoute = false;
                            if (!sim.forcing)
                                event = sim.slipping ? 15 : 7;
                        }
                        if (sim.returnBike == id) {
                            sim.returnBike = sim.returnPost = -1;
                            grace = 40.0;
                        }
                        v.home = v.pose;
                    }
                    sim.clearEscort();
                } else if (!post.nearby(v.pose.p, 8.2) ||
                           ((sim.forcing || sim.slipping) && (sim.rushLeft -= dt) <= 0.0)) {
                    sim.clearEscort();
                }
            }
        } else if (!sim.unrestricted && id != own) {
            double was = b.battery;
            b.battery = std::max(0.0, b.battery - amount / 40.0);
            if (was > 8.0 && b.battery <= 8.0)
                event = 3;
            if (was > 0.0 && b.battery <= 0.0) {
                b.knownFlat = true;
                event = 4;
            }
        } else if (!sim.unrestricted)
            b.battery = std::max(1.0, b.battery - amount / 260.0);
    } else if (sim.driving < 0 && sim.cars[own].sunk)
        parked(sim.cars[own], sim.cars[own].home);
    grace = std::max(0.0, grace - dt);
    if (!sim.unrestricted && sim.driving != own && !onQuest() && sim.returnBike != own) {
        auto& b = slots[own];
        if (legal(sim)) {
            risk = 0;
            b.battery = std::min(100.0, b.battery + dt * 0.021);
        } else if (grace <= 0.0) {
            risk += dt;
            if (risk >= nextCheck && (sim.cars[own].pose.p - sim.focus().p).size2() > 100.0) {
                nextCheck += 40.0 + rand01() * 18.0;
                if (rand01() < 0.56)
                    tow(sim);
            }
        }
    }
    // Short local rentals are simulated, with the same footprint and charge
    // rules as player bikes. Never assign a bike the player is riding.
    for (int i = 0; i < int(slots.size()); ++i) {
        if (!valid(i) || i == own || i == sim.driving)
            continue;
        auto& b = slots[i];
        auto& v = sim.cars[i];
        if (!rented(i)) {
            b.rest = std::min(86400.0, b.rest + dt);
            if (v.sunk) {
                parked(v, v.home);
                b.rest = 0;
            }
            continue;
        }
        b.borrowed = std::max(0.0, b.borrowed - dt);
        const double target = std::min({5.45, b.borrowed * 2.25, b.battery * 4.0});
        double speed = approach(v.speed, target, dt * 2.45);
        bool ok = false;
        double stride = speed * dt;
        for (double k : {0.0, 0.45, -0.45, 1.0, -1.0}) {
            double a = turn(v.pose.ang + k * dt * 1.48);
            auto f = front(a);
            auto ahead = v.pose.p + f * stride;
            const auto floor = sim.city->ground(ahead, v.pose.h, 0.45);
            if (std::abs(floor.h - v.pose.h) > 0.16 || floor.track || floor.wet)
                continue;
            if (!away && sim.driving < 0 && std::abs(floor.h - sim.player.h) < 1.9 &&
                (sim.player.p - ahead - f * 0.48).size2() < 1.12)
                continue;
            if (!canStand(sim, i, ahead, a, floor.h))
                continue;
            if (k == 0.0 && speed > 2.2 && !canStand(sim, i, ahead + f * 1.65, a, floor.h))
                continue;
            v.pose = {ahead, floor.h, a};
            v.vel = f * speed;
            v.speed = speed;
            v.steer = k * 0.24;
            v.spin = turn(v.spin + stride / v.radius());
            v.braking = target < speed;
            v.roll = mix(v.roll, riderBank(k * 1.48, speed), 1.0 - std::exp(-dt * 6.7));
            b.battery = std::max(0.0, b.battery - stride / 40.0);
            b.ride += stride;
            ok = true;
            break;
        }
        if (!ok || b.borrowed <= 0.0 || b.battery <= 0.0) {
            stopBike(v);
            v.home = v.pose;
            b.borrowed = 0;
            b.rest = 0;
            if (!event && !away && (v.pose.p - sim.focus().p).size2() < 2500.0)
                event = 2;
        }
    }
    nextRental -= dt;
    if (nextRental <= 0.0) {
        nextRental = 18.0 + rand01() * 19.0;
        if (!away)
            replenish(sim);
        int chosen = -1;
        double best = 1.0e10;
        for (int i = 0; i < int(slots.size()); ++i) {
            if (!valid(i) || i == own || i == sim.driving || i == sim.returnBike || rented(i))
                continue;
            auto& b = slots[i];
            const auto& v = sim.cars[i];
            if (b.battery < 2.0 || b.rest < 13.0 || v.sunk ||
                !sim.city->scooterFits(v.pose.p, v.pose.ang, v.pose.h))
                continue;
            double distance = (v.pose.p - sim.focus().p).len();
            if (distance < 1.35 || std::abs(v.pose.h - sim.focus().h) > 8.0)
                continue;
            if (!canStand(sim, i, v.pose.p + front(v.pose.ang) * 1.15, v.pose.ang, v.pose.h))
                continue;
            const double score = distance * (0.65 + 0.53 * rand01()) + rand01() * 16.0;
            if (score < best) {
                chosen = i;
                best = score;
            }
        }
        if (chosen >= 0) {
            auto& b = slots[chosen];
            b.ride = 0;
            b.borrowed = 8.0 + rand01() * 13.0;
            b.rest = 0;
            if (pending == chosen)
                pending = -1;
            if (scanned == chosen)
                scanned = -1;
            if (!event && !away && (sim.cars[chosen].pose.p - sim.focus().p).size2() < 2500.0)
                event = 1;
        }
    }
}

std::string BikeFleet::encode() const {
    std::string s;
    s.reserve(2700);
    auto add = [&](double value) {
        char buf[48];
        auto end = std::to_chars(buf, buf + sizeof(buf), value);
        if (!s.empty())
            s += ' ';
        s.append(buf, end.ptr);
    };
    add(1);
    add(double(slots.size()));
    add(stage);
    add(scanned);
    add(pending);
    add(risk);
    add(nextCheck);
    add(nextRental);
    add(grace);
    add(random);
    for (auto& b : slots)
        if (b.active) {
            add(b.battery);
            add(b.borrowed);
            add(b.rest);
            add(b.ride);
        }
    return s;
}

bool BikeFleet::decode(const std::string& str, const Run& sim) {
    if (slots.size() != sim.cars.size() || slots.empty())
        return false;
    BikeFleet result = *this;
    std::string_view text(str);
    bool good = true;
    auto take = [&](double lo, double hi, bool whole = false) {
        double n = 0;
        if (!good || text.empty()) {
            good = false;
            return 0.0;
        }
        auto end = text.data() + text.size();
        auto r = std::from_chars(text.data(), end, n);
        if (r.ec != std::errc{} || !std::isfinite(n) || n < lo || n > hi || (whole && n != std::floor(n)) ||
            (r.ptr != end && *r.ptr != ' ')) {
            good = false;
            return 0.0;
        }
        text.remove_prefix(r.ptr - text.data() + (r.ptr != end));
        return n;
    };
    take(1, 1);
    take(double(slots.size()), double(slots.size()));
    result.stage = int(take(0, 4, true));
    result.scanned = int(take(-1, double(slots.size() - 1), true));
    result.pending = int(take(-1, double(slots.size() - 1), true));
    result.risk = take(0, 1.0e10);
    result.nextCheck = take(0, 1.0e10);
    result.nextRental = take(0, 100.0);
    result.grace = take(0, 300.0);
    result.random = static_cast<unsigned>(take(0, 4294967295.0, true));
    for (int i = 0; i < int(slots.size()); ++i) {
        auto& b = result.slots[i];
        if (!b.active)
            continue;
        if (sim.cars[i].type != Type::Scooter)
            return false;
        b.battery = take(0, 100.0);
        b.borrowed = take(0, 60.0);
        b.rest = take(0, 86400.0);
        b.knownFlat = i == result.scanned && b.battery <= 0.0;
        b.ride = take(0, 1.0e12);
        if (b.borrowed > 0 && (i == own || i == sim.driving || b.battery <= 0))
            return false;
    }
    if (!good || !text.empty())
        return false;
    for (int id : {result.scanned, result.pending})
        if (id != -1 && (id == own || !valid(id) || result.rented(id)))
            return false;
    if (sim.driving == own && result.stage == 1)
        return false;
    result.event = 0;
    result.previous = valid(sim.driving) ? sim.driving : -1;
    *this = std::move(result);
    return true;
}
} // namespace nl
