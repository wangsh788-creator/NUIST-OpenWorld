#pragma once
#include "CampusLife.h"

// Continuous contacts between the player's actual vehicle and the live
// campus population. No dependency on render actors, pool order or camera.
namespace nl::people {
inline bool target(LifeKind k) {
    return k == LifeKind::Walker || k == LifeKind::Runner || k == LifeKind::Rider;
}

inline double radius(LifeKind k) {
    return k == LifeKind::Rider ? 0.37 : k == LifeKind::Runner ? 0.31 : 0.305;
}

inline double extent(LifeKind k) {
    return k == LifeKind::Rider ? 0.52 : 0.0;
}

inline double height(LifeKind k) {
    return k == LifeKind::Rider ? 1.78 : 1.81;
}

struct Contact {
    double t = 2.0; // first contact in [0,1]
    V normal{};     // from vehicle towards the person

    bool hit() const { return t <= 1.0; }
};

inline Pose tween(Pose a, Pose b, double t) {
    return {a.p + (b.p - a.p) * t, mix(a.h, b.h, t), turn(a.ang + turn(b.ang - a.ang) * t)};
}

// Clip relative translation against the vehicle box plus the person's
// capsule. Eight disc axes bound the rounding error to under 8 mm. The
// normal to the rider's axle is also needed when crossing obliquely.
// Bound rotation by the furthest corner's arc from the mid-step heading.
inline Contact cast(const Vehicle& car, Pose from, Pose to, LifeKind k, Pose a, Pose b, double pad = 0.0) {
    const double half = car.halfLength(), width = car.halfWidth(), arm = extent(k), r = radius(k) + pad;
    const V p = a.p - from.p, delta = (b.p - to.p) - p;
    const double range = half + width + arm + r;
    if (std::min(p.x, p.x + delta.x) > range || std::max(p.x, p.x + delta.x) < -range ||
        std::min(p.z, p.z + delta.z) > range || std::max(p.z, p.z + delta.z) < -range)
        return {};
    double enter = 0.0, leave = 1.0, depth = 1e10;
    V normal{};
    auto slab = [&](double q, double speed, double limit, V axis) {
        if (std::abs(speed) < 1e-12) {
            if (std::abs(q) > limit)
                return false;
        } else {
            const double side = speed < 0.0 ? 1.0 : -1.0;
            const double first = (side * limit - q) / speed, last = (-side * limit - q) / speed;
            if (first > enter) {
                enter = first;
                if (axis.size2() > 0.0)
                    normal = axis * side;
            }
            leave = std::min(leave, last);
            if (enter > leave)
                return false;
        }
        if (axis.size2() > 0.0 && limit - std::abs(q) < depth) {
            depth = limit - std::abs(q);
            if (enter == 0.0 || normal.size2() == 0.0)
                normal = axis * (q < 0.0 ? -1.0 : 1.0);
        }
        return true;
    };
    const double h = height(k), top = car.height() - 0.018;
    if (!slab(a.h - from.h - (top - h) * 0.5, (b.h - a.h) - (to.h - from.h), (top + h) * 0.5, {}))
        return {};
    const double yaw = turn(to.ang - from.ang) * 0.5, spin = arm > 0.0 ? turn(b.ang - a.ang) * 0.5 : 0.0;
    const V axis = front(from.ang + yaw), across = axis.cw(), rider = arm > 0.0 ? front(a.ang + spin) : V{};
    const double round = r + std::abs(yaw) * (half + width) + arm * std::abs(spin);
    auto clip = [&](V n) {
        const double reach = half * std::abs(axis.dot(n)) + width * std::abs(across.dot(n)) +
                             arm * std::abs(rider.dot(n)) + round;
        return slab(p.dot(n), delta.dot(n), reach, n);
    };
    if (!clip(axis) || !clip(across) || (arm > 0.0 && !clip(rider.cw())))
        return {};
    constexpr double c = 0.9238795325112867, s = 0.3826834323650898, d = 0.7071067811865475;
    for (V n : {V{c, s}, V{d, d}, V{s, c}, V{-s, c}, V{-d, d}, V{-c, s}})
        if (!clip(axis * n.x + across * n.z))
            return {};
    return {enter, normal};
}

// A displaced actor keeps a clear route to the ground. Never jump a
// guardrail, enter water, switch bridge levels, or pass through a ceiling.
// Include the two wheels and the span between them for an ambient rider.
inline bool clear(const City& city, LifeKind k, Pose at, double lift) {
    const double tall = height(k) + lift;
    const V wheel = front(at.ang) * extent(k);
    for (double f : {0.0, -1.0, 1.0, -0.5, 0.5}) {
        const V p = at.p + wheel * f;
        if (city.blocked(p, at.h, radius(k) + 0.008, tall))
            return false;
        const Floor roof = city.ground(p, at.h, tall);
        if (roof.wet || roof.h > at.h + 0.34)
            return false;
        if (k != LifeKind::Rider)
            break;
    }
    return true;
}

inline bool step(const Run& run, const LifeActor& a, Pose& next, double base, double lift,
                 const Pose* drivingAt) {
    const Floor floor = run.city->ground(next.p, base, 0.37);
    if (floor.wet || std::abs(floor.h - base) > 0.33)
        return false;
    next.h = floor.h;
    if (!clear(*run.city, a.kind, next, lift))
        return false;
    for (int i = 0; i < int(run.cars.size()); ++i) {
        const auto& v = run.cars[i];
        const auto& pos = i == run.driving && drivingAt ? *drivingAt : v.pose;
        if (v.sunk || (pos.p - next.p).size2() > 36.0)
            continue;
        if (cast(v, pos, pos, a.kind, next, next).hit())
            return false;
    }
    return true;
}

inline void launch(LifeActor& a, V normal, V relative, V offset) {
    auto& hit = a.reaction;
    hit = {};
    hit.active = true;
    hit.base = a.pose.h;
    const double speed = std::max(0.0, normal.dot(relative));
    const V tangent = normal.cw();
    const double side = offset.dot(tangent);
    const double sign = std::abs(side) > 0.045 ? (side < 0.0 ? -1.0 : 1.0) : (a.id & 1u ? 1.0 : -1.0);
    hit.fall = hit.airborne = speed > 4.5;
    hit.up = hit.fall ? clamp(2.74 + 0.149 * speed, 3.45, 8.12) : 0.0;
    const double out = hit.fall ? clamp(speed * 0.72 + 1.8, 5.0, 15.0) : clamp(speed * 0.82 + 0.53, 0.77, 4.1);
    const double across = sign * (hit.fall ? clamp(1.73 + 0.18 * speed, 2.46, 5.2) : 1.47);
    hit.velocity = normal * out + tangent * (across + clamp(relative.dot(tangent) * 0.16, -2.0, 2.0));
    a.hitSide = hit.velocity.dot(right(a.pose.ang)) < 0.0 ? -1.0 : 1.0;
    a.stumble = 0.12;
    a.tumble = a.lift = 0.0;
    a.motion = {};
    a.braking = true;
    a.speed = a.steer = a.roll = a.pitch = 0.0;
}

// Airborne motion, then a brief settling phase and rise. Split by distance
// as well as by time so a long render frame cannot skip thin map geometry.
// Input pose is the visible position. Queries always use the floor below it.
inline void advance(const Run& run, LifeActor& a, double dt, const Pose* drivingAt = nullptr) {
    auto& hit = a.reaction;
    if (!hit.active || dt <= 0.0)
        return;
    const int pieces = std::max(1, int(std::ceil(dt * std::max(60.0, hit.velocity.len() / 0.097))));
    const double ds = dt / pieces;
    for (int i = 0; i < pieces && hit.active; ++i) {
        hit.age += ds;
        const double altitude = a.pose.h + (hit.up - 7.9 * ds) * ds;
        Pose next{a.pose.p, hit.base, a.pose.ang};
        const double peak = hit.airborne ? std::max(a.lift, altitude - hit.base) : 0.0;
        if (hit.velocity.size2() > 0.001) {
            auto attempt = [&](V shift) {
                Pose trial{a.pose.p + shift, hit.base, a.pose.ang};
                if (shift.size2() < 1e-14 || !step(run, a, trial, hit.base, peak, drivingAt))
                    return false;
                next = trial;
                return true;
            };
            if (!attempt(hit.velocity * ds)) {
                if (attempt({hit.velocity.x * ds, 0.0}))
                    hit.velocity.z = 0.0;
                else if (attempt({0.0, hit.velocity.z * ds}))
                    hit.velocity.x = 0.0;
                else
                    hit.velocity = {};
            }
        }
        hit.base = next.h;
        if (hit.airborne) {
            hit.up -= 15.8 * ds;
            double loft = std::max(0.0, altitude - hit.base);
            if (loft > a.lift && !clear(*run.city, a.kind, next, loft)) {
                loft = a.lift;
                hit.up = 0.0;
            }
            a.lift = loft;
            if (loft <= 0.00001 && hit.up <= 0.0) {
                hit.airborne = false;
                hit.up = 0.0;
                hit.velocity = hit.velocity * 0.23;
            }
        } else {
            hit.landed += ds;
            hit.velocity = hit.velocity * std::exp(-ds * (hit.fall ? 11.2 : 5.55));
        }
        a.pose = next;
        a.pose.h += a.lift;
        const double recover = hit.fall ? ease((hit.landed - 0.19) / 0.66) : ease((hit.landed - 0.13) / 0.39);
        a.stumble = ease((hit.age + 0.021) / 0.101) * (1.0 - recover);
        a.tumble = hit.fall ? ease(hit.age / 0.23) * (1.0 - recover) : 0.0;
        if (recover >= 1.0) {
            hit.active = false;
            hit.returning = true;
            hit.cooldown = 0.88;
            hit.velocity = {};
            a.stumble = a.tumble = a.lift = a.hitSide = 0.0;
        }
    }
}

// Vehicle motion is already resolved against the world, gates and grade.
// The NPC route planner runs after the driving substeps. Keep the current
// rendered point solid, and also sweep any crossing with the last measured
// route velocity, validated against intervening walls and parked vehicles.
inline bool move(const Run& run, Vehicle& car, Pose before, std::span<LifeActor> actors, double dt,
                 double elapsed, std::span<LifeActor> stationary = {}) {
    if (dt <= 0.0)
        return false;
    const V movement = car.pose.p - before.p;
    const double yaw = turn(car.pose.ang - before.ang);
    const bool moving = movement.size2() > 1e-14 || std::abs(yaw) > 1.0e-8;
    Contact best;
    LifeActor* struck = nullptr;
    Pose at{};
    V relative{};
    // One earliest contact across both the crowd and scripted roles.
    for (auto group : {actors, stationary})
        for (auto& a : group) {
            if (!target(a.kind))
                continue;
            auto& hit = a.reaction;
            Pose from = a.pose;
            from.h -= a.lift;
            const bool reacting = hit.active;
            if (reacting) {
                hit.swept = true;
                advance(run, a, dt, &before);
            }
            if (!moving || car.sunk)
                continue;
            Pose to = a.pose;
            to.h -= a.lift;
            const V start = from.p - before.p;
            if (start.size2() > 64.0 && movement.size2() < 1.0)
                continue;
            Contact c = cast(car, before, car.pose, a.kind, from, to, 0.014);
            Pose contact = from;
            if (!reacting && !hit.swept && a.motion.size2() > 0.01) {
                Pose p = from, q = from;
                p.p += a.motion * elapsed;
                q.p += a.motion * (elapsed + dt);
                Contact crossing = cast(car, before, car.pose, a.kind, p, q, 0.014);
                // A predicted entry at the beginning of a substep can already
                // be behind the bumper. Never replace the measured contact with
                // a past overlap: a turning vehicle could then miss the rider.
                if (crossing.t > 1e-8 && crossing.t < c.t && crossing.t < best.t) {
                    const V shift = a.motion * (elapsed + dt * crossing.t);
                    const int pieces = std::max(1, int(std::ceil(shift.len() / 0.11)));
                    Pose trial = from;
                    bool ok = true;
                    for (int i = 1; i <= pieces && ok; ++i) {
                        trial.p = from.p + shift * (double(i) / pieces);
                        ok = step(run, a, trial, trial.h, 0.0, &before);
                    }
                    if (ok) {
                        c = crossing;
                        contact = trial;
                    }
                }
            }
            if (!c.hit() || c.t >= best.t)
                continue;
            const V velocity = movement / dt;
            // A touching bumper travelling away must be free to leave.
            const double spin = std::abs(yaw) * (car.halfLength() + car.halfWidth());
            if (c.t <= 1e-8 && movement.dot(c.normal) + spin <= 1e-10)
                continue;
            const V actorVelocity = reacting ? (to.p - from.p) / dt : a.motion;
            if (reacting && c.t <= 1e-8 && (velocity - actorVelocity).dot(c.normal) + spin / dt <= 1e-8)
                continue;
            best = c;
            struck = &a;
            at = contact;
            relative = velocity - actorVelocity;
        }
    if (!struck)
        return false;
    const double backoff = 0.002 / std::max(0.001, movement.len() + std::abs(yaw) * car.halfLength());
    car.pose = tween(before, car.pose, std::max(0.0, best.t - backoff));
    const V n = best.normal;
    auto& hit = struck->reaction;
    if (!hit.active && !hit.swept && hit.cooldown <= 0.0) {
        struck->pose = at;
        launch(*struck, n, relative, at.p - car.pose.p);
        hit.swept = true;
        advance(run, *struck, dt * (1.0 - best.t), &car.pose);
    }
    // Preserve tangential speed. Never push a blocked actor through a wall,
    // relaunch them every substep, or pull a reversing vehicle into them.
    const double retained = std::max(0.0, hit.velocity.dot(n) * 0.56);
    car.vel -= n * std::max(0.0, car.vel.dot(n) - retained);
    car.steerYaw *= 0.6;
    return true;
}

// The three roommates and the duty staff have a home pose rather than a
// circulation route. A save, warp or scheduled change of meeting point can
// leave a parked vehicle over it even before the first driving substep.
inline bool occupiedStand(const Run& run, Pose at, double margin = 0.0) {
    for (const auto& v : run.cars) {
        if (v.sunk || (v.pose.p - at.p).size2() > 25.0)
            continue;
        if (cast(v, v.pose, v.pose, LifeKind::Walker, at, at, margin).hit())
            return true;
    }
    return false;
}

inline bool freeStand(const Run& run, const LifeActor& a, Pose home, Pose& out) {
    // Fixed world directions keep the plaza lineup stable independently of
    // camera movement. Prefer a parallel row over displacing the next person.
    constexpr double d = 0.7071067811865475;
    const bool roommates = a.id >= 0x610000u && a.id <= 0x610002u;
    for (int pass = roommates ? 0 : 1; pass <= 1; ++pass)
        for (int ring = 1; ring <= 18; ++ring) {
            for (V direction : {V{0.0, 1.0}, V{0.0, -1.0}, V{d, d}, V{-d, d}, V{d, -d}, V{-d, -d}, V{1.0, 0.0},
                                V{-1.0, 0.0}}) {
                // Preserve each roommate's x coordinate whenever possible.
                if (!pass && direction.x != 0.0)
                    continue;
                Pose candidate = home;
                candidate.p += direction * (ring * 0.46);
                if (occupiedStand(run, candidate, 0.19) || !step(run, a, candidate, home.h, 0.0, nullptr))
                    continue;
                out = candidate;
                return true;
            }
        }
    return false;
}

inline void stand(const Run& run, LifeActor& a, Pose home, uint32_t id, double dt) {
    auto& h = a.reaction;
    const V offset = run.focus().p - home.p;
    // Changing story locations must not start a kilometre-long return walk.
    if (a.id != id || (a.pose.p - home.p).size2() > 32.0 * 32.0 ||
        ((h.active || h.returning) && offset.size2() > 105.0 * 105.0 && !occupiedStand(run, home, 0.12)))
        a = {};
    h.swept = false;
    if (h.active) {
        if (run.driving < 0)
            advance(run, a, dt);
        return;
    }
    a.id = id;
    a.motion = {};
    a.speed = 0.0;
    h.cooldown = std::max(0.0, h.cooldown - dt);
    if (occupiedStand(run, home, h.returning ? 0.12 : 0.0)) {
        // Latch the waiting pose until the parking spot clears. Re-solving
        // every frame would make a stationary person jump between sides.
        if (!h.returning || occupiedStand(run, a.pose)) {
            Pose waiting;
            if (freeStand(run, a, home, waiting)) {
                a.pose = waiting;
                h.returning = true;
            } else if (!h.returning)
                a.pose = home;
        }
        return;
    }
    if (h.returning) {
        const V gap = home.p - a.pose.p;
        if (gap.len() > 0.025) {
            const double pace = std::min(gap.len(), dt * 1.76);
            Pose next = a.pose;
            next.p += gap.unit() * pace;
            next.ang = gap.yaw();
            if (step(run, a, next, a.pose.h, 0.0, nullptr)) {
                a.motion = (next.p - a.pose.p) / std::max(dt, 1.0e-6);
                a.pose = next;
                a.speed = a.motion.len();
                a.gait = turn(a.gait + pace * tau / 1.57);
            }
            return;
        }
        h.returning = false;
    }
    a.pose = home;
}
} // namespace nl::people
