#include "CampusSim.h"
#include "PeopleSweep.h"
#include "TraversalMotion.h"

namespace nl {
#include "MetroAccess.inl"
#include "Impact.inl"
#include "PostureMovement.inl"
#include "TraversalWorld.inl"

bool Run::mayRepair() const {
    if (traversal.active() || traversal.armed)
        return false;
    if (!city || !city->damage || city->damage->sites.empty())
        return false;
    if (driving < 0) {
        auto clearFor = [&](int mode) {
            const double r = mode == 2 ? 0.34 : mode ? 0.31 : 0.287;
            const double h = std::max(posture.height(), postureShape(mode).height);
            return postureFootprint(
                mode, r,
                [&](double along, double across) {
                    const Pose at{player.p + front(player.ang) * along + right(player.ang) * across, player.h,
                                  player.ang};
                    return !city->repairOverlap(at, r, 0.0, h);
                },
                !posture.settled());
        };
        if (!clearFor(posture.mode()) || (posture.goal() != posture.mode() && !clearFor(posture.goal())))
            return false;
        if (posture.mobile() && city->repairOverlap(getSafeSavePose(), 0.287, 0.0, 1.73))
            return false;
    }
    for (const auto& v : cars) {
        const double r = v.halfWidth();
        if (city->repairOverlap(v.pose, r, v.halfLength() - r, v.height()))
            return false;
    }
    return true;
}

bool Vehicle::overlaps(V& pt, double h, double r) const {
    if (h >= pose.h + height() || h + 1.44 <= pose.h + 0.09)
        return false;
    V ax = front(pose.ang), q = pt - pose.p;
    double u = q.dot(ax);
    V nearest = pose.p + ax * clamp(u, -halfLength() + halfWidth(), halfLength() - halfWidth());
    V dr = pt - nearest;
    double rr = r + halfWidth();
    if (dr.size2() >= rr * rr)
        return false;
    pt = nearest + (dr.size2() > 0.00000001 ? dr.unit() : ax.cw()) * (rr + 0.004);
    return true;
}

Run::Run(const City& town) : city(&town) {
    auto spawn = [&](Type type, double x, double z, double a) {
        Vehicle v;
        v.type = type;
        v.pose = {{x, z}, town.ground({x, z}).h, a};
        v.home = v.pose;
        cars.push_back(v);
    };
    spawn(Type::Sedan, -1180.6, 479.28, -1.4011);
    spawn(Type::Scooter, -1341.8, 390.45, -0.13);
    // Keep the original vehicle indices so old saves still select their car.
    spawn(Type::Shuttle, -1402.12, 385.79, -1.696);
    spawn(Type::Sedan, -1541.7, 323.93, -0.145);
    spawn(Type::Scooter, -1539.5, 265.38, -0.148);
    spawn(Type::Sedan, -2370.2, 471.32, 1.36);
    spawn(Type::Scooter, -2364.2, 436.28, 1.41);
    spawn(Type::Shuttle, -1860.5, 219.78, -1.695);
    spawn(Type::Sedan, -2840.2, 637.4, -2.12);
    spawn(Type::Sedan, -817.8, -943.8, -1.35);
}

bool Run::normalizeShuttles() {
    bool movedDriver = false;
    for (size_t i = 0; i < cars.size(); ++i) {
        auto& bus = cars[i];
        if (bus.type != Type::Shuttle)
            continue;
        auto legal = [&](const Pose& q) {
            return city->busFits(q.p, q.ang, q.h);
        };
        const bool move = !legal(bus.pose), home = !legal(bus.home);
        if (!move && !home)
            continue;
        const Run initial(*city);
        const auto& parked =
            initial.cars[i < initial.cars.size() && initial.cars[i].type == Type::Shuttle ? i : 2];
        if (home)
            bus.home = parked.home;
        if (move) {
            const Pose base = bus.home;
            bus = parked;
            bus.home = bus.pose = base;
            if (driving == int(i)) {
                movedDriver = true;
                inWater = false;
                enteredWater = false;
            }
        }
    }
    return movedDriver;
}

double Run::vehicleGap(int id, double reach) const {
    constexpr double away = std::numeric_limits<double>::infinity();
    if (driving >= 0 || inWater || !onFloor || id < 0 || id >= int(cars.size()))
        return away;
    const auto& v = cars[id];
    if (v.sunk || v.air || std::abs(player.h - v.pose.h) > (v.type == Type::Scooter ? 0.8 : 1.59))
        return away;
    const V dir = front(v.pose.ang), q = player.p - v.pose.p;
    const double len = v.halfLength() - v.halfWidth();
    const V nearPoint = v.pose.p + dir * clamp(q.dot(dir), -len, len);
    const double gap = (player.p - nearPoint).len() - v.halfWidth();
    if (!(gap < reach) || city->fenceBetween(player.p, v.pose.p, player.h))
        return away;
    // Reach the lock on a scooter or the adjacent section of a longer vehicle.
    // A short segment through a wall must not count as an arrival on either side.
    const V contactPoint = v.type == Type::Scooter ? v.pose.p : nearPoint;
    if (city->cameraFraction({player.p, player.h + 1.05, 0.0}, {contactPoint, v.pose.h + 1.05, 0.0}, 0.0) < 1.0)
        return away;
    return gap;
}

int Run::closestCar(double reach) const {
    int hit = -1;
    double closest = reach;
    for (int i = 0; i < (int)cars.size(); i++) {
        const double gap = vehicleGap(i, closest);
        if (gap < closest) {
            closest = gap;
            hit = i;
        }
    }
    return hit;
}

bool Run::interact() {
    return interact(driving < 0 ? closestCar() : -1);
}

bool Run::interact(int id) {
    if (traversal.active())
        return false;
    if (driving < 0) {
        if (!std::isfinite(vehicleGap(id)))
            return false;
        const auto& t = cars[id];
        if (!unrestricted && t.type == Type::Scooter &&
            (!city->inCampusAt(player.p, player.h) || !city->scooterFits(t.pose.p, t.pose.ang, t.pose.h)))
            return false;
        if (!finishPosture())
            return false;
        driving = id;
        walking = {};
        motion = 0;
        lift = 0;
        inWater = false;
        impact = 0;
        contact = {};
        return true;
    }
    Vehicle& v = cars[driving];
    if (!unrestricted && std::abs(v.speed) > 4.2)
        return false;
    V r = right(v.pose.ang), f = front(v.pose.ang);
    for (double distance : {0.73, 1.42, 2.3})
        for (int j = 0; j < 8; j++) {
            double sign = j % 2 == 0 ? -1.0 : 1.0;
            V pt = v.pose.p;
            if (j < 6)
                pt += r * (sign * (v.halfWidth() + distance)) +
                      f * (j < 2 ? 0.28 : (j < 4 ? -0.82 : 0.83) * v.halfLength());
            else
                pt += f * (sign * (v.halfLength() + distance));
            double h = city->ground(pt, v.pose.h, 0.81).h;
            if (city->blocked(pt, h, 0.34, 1.76) || city->fenceBetween(v.pose.p, pt, v.pose.h))
                continue;
            if (!v.sunk) {
                // Check the same sightline on intact ground, too. Never dismount
                // through a rail or into a river from a dry path or bridge.
                if (h > v.pose.h + 0.48 || h < v.pose.h - 1.28 || (h < -0.52 && city->footing(pt, h, 0.92).wet))
                    continue;
                const double half = v.type == Type::Scooter ? 0.0 : v.halfLength() - v.halfWidth();
                const V door = v.pose.p + f * clamp((pt - v.pose.p).dot(f), -half, half);
                if (city->cameraFraction({pt, h + 1.05, 0.0}, {door, v.pose.h + 1.05, 0.0}, 0.0) < 1.0)
                    continue;
            }
            bool busy = false;
            for (auto& car : cars)
                if (car.overlaps(pt, h, 0.29)) {
                    busy = true;
                    break;
                }
            if (busy)
                continue;
            v.vel = {};
            v.speed = v.roll = v.steer = v.steerYaw = v.slide = 0.0;
            v.braking = true;
            driving = -1;
            place(pt, v.pose.ang, h);
            return true;
        }
    return false;
}

void Run::place(V pt, double angle, double h) {
    traversal.reset();
    posture.reset();
    driving = -1;
    clearEscort();
    impact = 0;
    contact = {};
    player = {pt, h, angle};
    Floor floor = city->footing(pt, h, 0.92);
    player.h = std::max(floor.h, h);
    if (player.h - floor.h < 0.25)
        player.h = floor.h;
    onFloor = player.h < floor.h + 0.15;
    inWater = floor.wet && player.h < -0.52;
    walking = {};
    motion = lift = 0;
}

void Run::restoreVehicle() {
    if (driving < 0)
        return;
    clearEscort();
    impact = 0;
    contact = {};
    if (!unrestricted && cars[driving].type == Type::Shuttle)
        normalizeShuttles();
    auto& v = cars[driving];
    if (!unrestricted && v.type == Type::Scooter && !city->scooterFits(v.home.p, v.home.ang, v.home.h) &&
        city->scooterFits(v.pose.p, v.pose.ang, v.pose.h))
        v.home = v.pose;
    v.pose = v.home;
    v.vel = {};
    v.speed = v.steer = v.vert = v.roll = v.pitch = v.steerYaw = v.slide = 0;
    v.sunk = false;
    v.air = false;
    inWater = false;
}

void Run::tick(double dt, const Commands& input, double rain) {
    dt = clamp(dt, 0, 0.25);
    impact = 0;
    contact = {};
    enteredWater = false;
    stairBoundary = busBoundary = bikeBoundary = metro.blocked = false;
    guardStop = -1;
    duty = std::fmod(duty + dt, 86400.0);
    attention = std::max(0.0, attention - dt);
    Commands cmd = input;
    traversal.frame(dt);
    if (driving >= 0) {
        posture.reset();
        traversal.reset();
    }
    const double travel = driving >= 0 && !input.walkRecovery ? travelScale : 1.0;
    const double startOdometer = driven;
    int count = std::max(1, int(std::ceil(dt * travel * 120)));
    double slice = dt / count;
    for (int s = 0; s < count; s++) {
        if (driving >= 0)
            drive(slice * travel, cmd, rain, s * slice);
        else
            walk(slice, cmd);
        cmd.jump = false;
        skytime = std::fmod(skytime + clockRate * slice, 1440.0);
    }
    lastDrive = driven - startOdometer;
    if (unrestricted && driving < 0 && !traversal.active())
        metro.observe(*city, player);
}

void Run::walk(double dt, const Commands& input) {
    metro.tick(*city, player, dt);
    if ((traversal.active() || traversal.armed || (input.allowTraversal && input.jump)) &&
        TraversalWorld::step(*this, input, dt))
        return;
    const bool wasPosing = posture.active();
    if (wasPosing && !preparePosture(dt, input))
        return;
    const int low = posture.mobile() ? posture.mode() : 0;
    V desired = front(input.view) * input.throttle + right(input.view) * input.steer;
    double amount = clamp(desired.len(), 0, 1);
    double pace = inWater ? 2.27 : input.sprint ? (unrestricted ? 9.2 : 6.62) : 3.21;
    if (low)
        pace = postureShape(low).pace;
    V goal = desired.unit() * (amount * pace);
    double damp = 1.0 - std::exp(-(onFloor ? 18.3 : 5.0) * dt);
    walking += (goal - walking) * damp;
    if (desired.size2() > 0.001) {
        const double delta = turn(desired.yaw() - player.ang) * (1 - std::exp(-16.4 * dt));
        if (!low)
            player.ang = turn(player.ang + delta);
        else {
            // Preserve the last clear bearing in a narrow passage. In particular
            // the player can still back out without swinging feet through a wall.
            const int turns = std::max(1, int(std::ceil(std::abs(delta) / 0.10)));
            const double start = player.ang;
            for (int k = 1; k <= turns; ++k) {
                Pose next = player;
                next.ang = turn(start + delta * k / turns);
                if (!postureFits(next, low))
                    break;
                player.ang = next.ang;
            }
        }
    }
    // A kick should move the swimmer forward without clearing the water
    // state. One impulse per stroke, even under repeated key presses.
    if (input.jump && onFloor && !wasPosing) {
        if (inWater) {
            lift = 2.12;
            if (amount > 0.01)
                walking += desired.unit() * 0.94;
        } else
            lift = 5.5;
        onFloor = false;
    }
    Pose prev = player;
    player.p += walking * dt;
    // A few centimetres of sideways drift should not wedge the passenger on
    // the reader. While the light changes, take a short step toward that lane.
    // The player remains in control: never pull forward or counter a sidestep.
    if (!unrestricted && onFloor && (metro.phase == MetroPass::Checking || metro.phase == MetroPass::Opening) &&
        metro.bank >= 0 && metro.bank < int(city->gates.size())) {
        const auto& g = city->gates[metro.bank];
        const V sideways = g.out.cw();
        const double x = g.across(player.p) - g.laneCenter(metro.lane);
        if (std::abs(x) < g.halfWidth(metro.lane) + 0.07 && std::abs(desired.dot(sideways)) < 0.13 &&
            desired.dot(g.out) * metro.dir > -0.1) {
            player.p -= sideways * clamp(x, -0.89 * dt, 0.89 * dt);
        }
    }
    ImpactSweep::move(*this, prev, player, walking, dt);
    // Keep an impulse from another body from pushing a walker across a rail.
    if ((player.p - prev.p).size2() > 0.068 && city->fenceBetween(prev.p, player.p, prev.h))
        player.p = prev.p;
    metro.constrain(*city, prev, player);
    Floor floor = city->footing(player.p, player.h, 0.43);
    if (low) {
        const Pose candidate{player.p, floor.h, player.ang};
        if (floor.wet || std::abs(floor.h - prev.h) > (low == 2 ? 0.135 : 0.40) ||
            (player.p - prev.p).size2() > 0.04 || !postureFits(candidate, low)) {
            player = prev;
            walking = {};
            floor = city->footing(player.p, player.h, 0.43);
        } else if (postureFits(candidate, 0))
            standingAnchor = candidate;
    }
    bool leavingWater = inWater && !floor.wet;
    if (floor.h > player.h + 0.475 && !leavingWater && !floor.wet) {
        player.p = prev.p;
        walking = {};
        floor = city->footing(player.p, player.h, 0.44);
    }
    if (leavingWater) {
        player.h = floor.h;
        lift = 0;
        onFloor = true;
    }
    if (onFloor && floor.h >= player.h - 0.44)
        player.h = floor.h;
    else {
        lift -= dt * (inWater ? 9.0 : 13.8);
        player.h += lift * dt;
        onFloor = player.h <= floor.h + 0.0001;
        if (onFloor) {
            player.h = floor.h;
            lift = 0;
        }
    }
    bool nowWet = floor.wet && (inWater || player.h < -0.52);
    enteredWater |= nowWet && !inWater;
    inWater = nowWet;
    double d = (player.p - prev.p).len();
    if (d < 0.21) {
        metres += d;
        cadence = turn(cadence + tau * d /
                                     (low            ? postureShape(low).stride
                                      : inWater      ? 2.35
                                      : input.sprint ? 3.28
                                                     : 2.04));
        motion = mix(motion, d / std::max(0.000001, dt), 1.0 - std::exp(-15 * dt));
    }
}

void Run::drive(double dt, const Commands& input, double rain, double elapsed) {
    Vehicle& v = cars[driving];
    const bool bike = v.type == Type::Scooter, bus = v.type == Type::Shuttle;
    Pose before = v.pose;
    const bool wasAir = v.air;
    const double previousVert = v.vert;
    Floor old = city->ground(before.p, before.h);
    V forward = front(before.ang), lateral = forward.cw();
    double longitudinal = v.vel.dot(forward), side = v.vel.dot(lateral);
    const double speedAbs = std::abs(longitudinal);
    const bool boost = input.sprint && unrestricted && !input.walkRecovery;
    double maxSpeed = (bike ? 12.4 : bus ? 22.0 : 39.0) * (boost ? 1.82 : 1.0);
    double traction = 1.0 - clamp(rain, 0, 1) * 0.29;
    if (old.road < 0 && !old.platform)
        traction *= 0.84;
    double target = input.steer *
                    (bike  ? 0.635
                     : bus ? 0.61
                           : 0.595) /
                    (1.0 + speedAbs * (bike ? 0.06 : 0.048));
    v.steer = approach(v.steer, target, dt * (bike ? 2.69 : 1.94));
    double force = input.throttle;
    v.braking = input.brake || longitudinal * force < -0.08;
    if (!v.air) {
        double power = bike ? 3.94 : bus ? 3.27 : 7.52;
        if (boost && force > 0.0)
            power *= 2.95;
        if (longitudinal * force < -0.05)
            power = bus ? 6.2 : 10.35;
        else if (force < 0)
            power *= 0.62;
        double roll = (old.road < 0 && !old.platform ? 0.91 : 0.254) + speedAbs * speedAbs *
                                                                           (bike  ? 0.018
                                                                            : bus ? 0.0052
                                                                                  : 0.0030);
        if (v.sunk)
            force = 0;
        if (input.brake)
            force = 0;
        longitudinal += force * power * dt * traction;
        longitudinal -= std::sin(v.pitch) * dt * 6.8;
        longitudinal = approach(longitudinal, 0,
                                dt * (roll + (input.brake ? 8.5 : 0) + (old.wet ? 4.35 + speedAbs * 1.4 : 0)));
        if (v.sunk)
            longitudinal = approach(longitudinal, 0, dt * 5.0);
        longitudinal = clamp(longitudinal, -maxSpeed * 0.39, maxSpeed);
        double rate = std::tan(v.steer) * longitudinal / v.axle();
        const double limit = (bike ? 7.95 : bus ? 6.9 : 10.5) * traction / std::max(1.0, speedAbs);
        rate = clamp(rate, -limit, limit);
        if (input.brake && !bike)
            rate *= 1.54;
        v.steerYaw = mix(v.steerYaw, rate, 1.0 - std::exp(-dt * 9.28));
        v.pose.ang = turn(before.ang + v.steerYaw * dt);
        side *= std::exp(-dt * traction * (input.brake ? 1.85 : bike ? 15.0 : 11.5));
        v.vel = forward * longitudinal + lateral * side;
    }
    const bool handoff =
        bike && driving == returnBike && returnPost >= 0 && returnPost < int(city->guards.size());
    const bool pushing = bike && input.walkRecovery && (driving == 1 || handoff || escort >= 0);
    const double cap = pushing ? (forcing ? 5.2 : 1.85) : input.speedLimit;
    if (cap > 0.0 && v.vel.size2() > cap * cap)
        v.vel = v.vel * (cap / v.vel.len());
    v.pose.p += v.vel * dt;
    ImpactSweep::move(*this, before, v.pose, v.vel, dt, &v);
    forward = front(v.pose.ang);
    double heightBefore = before.h;
    Floor floor = city->ground(v.pose.p, heightBefore, 0.48);
    if (floor.h > heightBefore + 0.5 && !old.wet) {
        v.pose.p = before.p;
        v.vel = v.vel * -0.069;
        floor = old;
    }
    double fw = city->ground(v.pose.p + forward * (0.5 * v.axle()), heightBefore, bus ? 0.95 : 0.85).h;
    double bw = city->ground(v.pose.p - forward * (0.5 * v.axle()), heightBefore, bus ? 0.95 : 0.85).h;
    double tilt = clamp(std::atan2(fw - bw, v.axle()), -0.64, 0.64);
    double y = floor.h;
    if (!floor.wet && std::abs(fw - floor.h) < 0.68 && std::abs(bw - floor.h) < 0.68)
        y = std::max(y, (fw + bw) * 0.5);
    if (!v.air && heightBefore - y < 0.082 && y - heightBefore < 0.5) {
        v.pose.h = y;
        v.vert = clamp((y - heightBefore) / std::max(dt, 0.00001), -8, 8);
    } else {
        v.vert -= dt * 12.44;
        v.pose.h += v.vert * dt;
        v.air = v.pose.h > y;
        if (!v.air) {
            v.pose.h = y;
            v.vert = 0;
        }
    }
    // Check after collision resolution and grade selection, at each physics
    // substep. Stopping here preserves the last valid pose and allows reverse.
    // Police the aperture, not the entire road: traffic parallel to the
    // fence and movement away from a stop always remain possible.
    if (!unrestricted && bike && (pushing || (before.h > -0.85 && before.h < 1.4))) {
        const int post = city->checkpoint(v.pose, 4.5);
        const bool mine = driving == 1;
        const bool signedIn = pushing && escort == post && post >= 0;
        if (handoff) {
            const auto& g = city->guards[returnPost];
            if (g.depth(v.pose.p) > 6.8 || std::abs(g.across(v.pose.p)) > g.width - 0.12)
                guardStop = -2;
        }
        if (post >= 0) {
            const auto& g = city->guards[post];
            const double a = g.depth(before.p), b = g.depth(v.pose.p);
            const bool approach =
                std::abs(b) < g.stopLine && (std::abs(b) < std::abs(a) - 0.00000001 || a * b <= 0.0);
            const bool through = g.internal() ? mine : (!pushing ? b > a && a < 0.0 : b < a && a > 0.0);
            if (approach && through && !signedIn)
                guardStop = post;
        }
        // A recovered bike may cross the outside perimeter only at the
        // particular opening chosen for the current attempt.
        if (pushing) {
            const bool wasInside = city->inCampusAt(before.p, before.h);
            const bool nowInside = city->inCampusAt(v.pose.p, v.pose.h);
            if ((wasInside && !nowInside) ||
                (!wasInside && nowInside && (!signedIn || city->guards[post].internal() || escortSide != 1)))
                guardStop = post >= 0 ? post : -2;
        }
    }
    const bool hitsCampus = (bus && !city->busFits(v.pose.p, v.pose.ang, v.pose.h)) ||
                            (bike && !pushing && !city->scooterFits(v.pose.p, v.pose.ang, v.pose.h));
    if (!unrestricted) {
        // Stop at the first tread, while leaving reversing out possible.
        const V axle = front(v.pose.ang) * v.halfLength();
        for (double sign : {1.0, -1.0, 0.0}) {
            if (city->stairAccess(v.pose.p + axle * sign, v.pose.h) &&
                !city->stairAccess(before.p + axle * sign, before.h)) {
                stairBoundary = true;
                break;
            }
        }
    }
    const bool denied =
        stairBoundary || guardStop != -1 || (!unrestricted && hitsCampus) ||
        ((v.pose.p - before.p).size2() > 0.23 && city->fenceBetween(before.p, v.pose.p, before.h));
    if (denied) {
        v.pose = before;
        v.air = wasAir;
        v.vert = previousVert;
        v.vel = {};
        v.speed = v.steerYaw = v.slide = v.roll = 0.0;
        v.braking = true;
        busBoundary |= hitsCampus && bus;
        bikeBoundary |= bike && (hitsCampus || guardStop != -1);
    }
    // Even a rejected step consumes game time. Resolve a zero-length sweep
    // so an existing reaction can land while the gate keeps the bike still.
    if ((!input.people.empty() || !input.stationary.empty()) &&
        people::move(*this, v, before, input.people, dt / (input.walkRecovery ? 1.0 : travelScale), elapsed,
                     input.stationary)) {
        forward = front(v.pose.ang);
        floor = city->ground(v.pose.p, before.h, 0.48);
    }
    if (denied)
        return;
    v.sunk = floor.wet && v.pose.h < -0.79;
    enteredWater |= v.sunk && !inWater;
    inWater = v.sunk;
    v.pitch = mix(v.pitch, v.air ? clamp(v.vert * 0.045, -0.47, 0.32) : tilt, 1.0 - std::exp(-dt * 15.7));
    v.speed = v.vel.dot(forward);
    v.slide = v.vel.dot(forward.cw());
    const double bank = bike ? (pushing ? 0.0 : riderBank(v.steerYaw, v.speed))
                             : clamp(0.0065 * v.steerYaw * longitudinal, -0.067, 0.067);
    v.roll = mix(v.roll, bank, 1.0 - std::exp(-dt * (bike ? 12.6 : 8.7)));
    v.spin = turn(v.spin + v.speed * dt / v.radius());
    driven += std::min(0.65, (v.pose.p - before.p).len());
}

void S8::begin(bool instant, int stop, int dir) {
    direction = dir;
    target = stop;
    if (city->stations.size() < 2) {
        phase = Gone;
        return;
    }
    phase = Approaching;
    end = city->stations[target].dist;
    start = end - 255.0 * direction;
    door = 0;
    speed = 19;
    duration = 24;
    time = instant ? duration - 0.05 : 0;
    position = instant ? end : start;
    announcement = target ? 3 : dir > 0 ? 1 : 5;
}

void S8::leave() {
    // The prompt is already active during the last fraction of the opening
    // stroke. Honour a key press then, including at low frame rates.
    if (phase == DoorsOpening && canExit()) {
        door = 1;
        phase = Waiting;
    }
    if (phase != Waiting)
        return;
    time = 0;
    phase = Closing;
    announcement = 7;
}

void S8::tick(double dt, bool rider) {
    announcement = 0;
    if (phase == Gone)
        return;
    time += dt;
    if (phase == Approaching) {
        double u = clamp(time / duration, 0, 1);
        // Constant initial velocity followed by a smooth brake to zero.
        const double m = 1.61;
        position = mix(start, end, m * u + (3 - 2 * m) * u * u + (m - 2) * u * u * u);
        speed = std::abs((end - start) / duration) * (m + 2 * (3 - 2 * m) * u + 3 * (m - 2) * u * u);
        if (time - dt < duration - arrivalLead() && time >= duration - arrivalLead())
            announcement = target == 0 ? 2 : 4;
        if (time >= duration) {
            phase = DoorsOpening;
            position = end;
            speed = 0;
            time = 0;
            announcement = 6;
        }
    } else if (phase == DoorsOpening) {
        door = ease((time - 0.25) / 1.20);
        if (time >= 1.55) {
            door = 1;
            phase = Waiting;
            time = 0;
        }
    } else if (phase == Waiting) {
        if (!rider && time > 5.6)
            leave();
    } else if (phase == Closing) {
        door = 1.0 - ease((time - 0.84) / 1.20);
        if (time > 2.51) {
            door = 0;
            time = 0;
            phase = Departing;
            start = position;
            speed = 0;
            announcement = target == 0 ? 3 : 5;
        }
    } else if (phase == Departing) {
        if (rider && ((direction == 1 && target == 0) || (direction == -1 && target == 1))) {
            int dest = 1 - target;
            double d = city->stations[dest].dist - start;
            double T = std::abs(d) / 20.0 + 16, u = clamp(time, 0, T);
            double dist = u < 16       ? 0.5 * 1.25 * u * u
                          : u > T - 16 ? std::abs(d) - 0.625 * (T - u) * (T - u)
                                       : 20 * (u - 8);
            speed = std::min(20.0, 1.25 * std::min(u, T - u));
            position = start + direction * dist;
            if (u >= T - 15) {
                target = dest;
                end = city->stations[dest].dist;
                phase = Approaching;
                start = position;
                time = 0;
                duration = 15;
            }
        } else {
            speed = std::min(21.0, time * 1.42);
            position += speed * dt * direction;
            if (time > 21.0)
                phase = Gone;
        }
    }
}
} // namespace nl
