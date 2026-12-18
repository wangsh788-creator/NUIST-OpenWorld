#include "FreeKit.h"

namespace nl {
namespace {
bool fits(const Run& sim, Pose at, bool heli) {
    const auto& city = *sim.city;
    const V axis = front(at.ang);
    const double radius = heli ? 1.08 : 1.39;
    for (int j : {0, -1, 1, -2, 2}) {
        const V p = at.p + axis * (j * (heli ? 0.83 : 0.75));
        if (city.blocked(p, at.h, radius, heli ? 2.94 : 2.36))
            return false;
        if (!heli) {
            const auto f = city.ground(p, at.h, 0.34);
            if (f.wet || f.platform || std::abs(f.h - at.h) > 0.32 || city.nearFence(p, radius, at.h))
                return false;
        }
        for (const auto& car : sim.cars) {
            if (car.sunk || car.pose.h >= at.h + 2.6 || car.pose.h + car.height() <= at.h)
                continue;
            V q = p;
            if (car.overlaps(q, at.h, radius))
                return false;
        }
    }
    if (heli) {
        if (city.blocked(at.p - axis * 4.0, at.h + 1.0, 0.61, 1.63))
            return false;
        // The cabin and tail can clear a parapet while the rotor would clip it.
        for (int j = 0; j < 10; ++j)
            if (city.blocked(at.p + front(j * tau * 0.1) * 3.34, at.h + 2.76, 1.12, 0.48))
                return false;
    }
    return true;
}
} // namespace

bool Rig::find(const Run& sim, Pose target, bool airborne, Pose& result) {
    if (!sim.unrestricted || !sim.city || !std::isfinite(target.p.x + target.p.z + target.h + target.ang))
        return false;
    for (int i = 0; i < (airborne ? 156 : 650); ++i) {
        Pose p = target;
        if (airborne) {
            p.h = clamp(std::max(target.h, 6.0) + i * 1.15, 6.0, 620.0);
        } else {
            p.p += front(i * 2.39996323) * (0.086 * i);
            const auto floor = sim.city->ground(p.p, 0.08);
            if (floor.wet || floor.platform || floor.tunnel >= 0)
                continue;
            p.h = floor.h;
        }
        if (fits(sim, p, airborne)) {
            result = p;
            return true;
        }
    }
    return false;
}

void Rig::step(Run& sim, bool airborne, const Commands& keys, double up, double aim, double dt) {
    if (!sim.unrestricted || !sim.city || sim.driving >= 0)
        return;
    Pose& p = sim.player;
    const auto& city = *sim.city;
    blocked = false;
    dt = clamp(dt, 0.0, .15);
    const int count = 1 + int(dt * 90);
    const double step = dt / count;
    for (int i = 0; i < count; ++i) {
        const V f = front(p.ang);
        const double speed = velocity.dot(f);
        const double steer = keys.steer;
        const double steerAim = airborne ? clamp(turn(keys.view - p.ang) * 3.1, -1.9, 1.9)
                                         : steer * (1.29 - 0.023 * std::abs(speed));
        yawRate = mix(yawRate, steerAim, 1.0 - std::exp(-step * 6.4));
        const double oldYaw = p.ang;
        p.ang = turn(p.ang + yawRate * step);
        if (!fits(sim, p, airborne)) {
            p.ang = oldYaw;
            yawRate = 0;
            blocked = true;
        }
        const double rate = 1.0 - std::exp(-step * 3.7);
        const V nose = front(p.ang);
        if (airborne) {
            const double top = keys.sprint ? 45.0 : 25.0;
            V goal = (nose * keys.throttle + nose.cw() * (steer * .78)) * top;
            if (goal.len() > top)
                goal = goal.unit() * top;
            velocity += (goal - velocity) * (1.0 - std::exp(-step * (goal.size2() > 0 ? 1.56 : 2.42)));
            const double rise = clamp(up, -1.0, 1.0) * (keys.sprint ? 18.0 : 10.0);
            vertical = mix(vertical, rise, 1.0 - std::exp(-step * (up == 0 ? 4.8 : 3.1)));
            const double floor = std::max(0.045, city.ground(p.p, p.h + .05).h);
            const double oldH = p.h;
            p.h = clamp(p.h + vertical * step, floor, 620.0);
            if (!fits(sim, p, true)) {
                p.h = oldH;
                vertical = 0;
                blocked = true;
            }
            landed = p.h <= floor + .003;
            if ((landed && vertical < 0) || (p.h >= 620.0 && vertical > 0))
                vertical = 0;
            if (landed)
                velocity = velocity * std::exp(-step * 17.0);
            roll = mix(roll, landed ? 0.0 : clamp(yawRate * .10 + steer * .21, -.38, .38), rate);
            pitch = mix(pitch, landed ? 0.0 : clamp(-.0063 * velocity.dot(nose), -.23, .15), rate);
            rotor = turn(rotor + step * (landed ? 13.0 : 33.4));
            turret = p.ang;
            elevation = aim;
        } else {
            const double target = keys.brake ? 0.0
                                             : keys.throttle * (keys.throttle < 0 ? 7.5
                                                                : keys.sprint     ? 19.0
                                                                                  : 12.5);
            const double accel = keys.brake ? 20.0 : speed * target <= 0 ? 9.0 : 5.9;
            velocity = nose * approach(speed, target, step * accel);
            pitch = mix(pitch, keys.brake && speed > 1.0 ? -.041 : (target - speed) * .0028, rate);
            roll = mix(roll, -yawRate * speed * .0029, rate);
            turret = turn(turret + clamp(turn(keys.view - turret), -2.6 * step, 2.6 * step));
            elevation = approach(elevation, clamp(aim, -.28, .83), 1.55 * step);
            landed = true;
        }
        const Pose before = p;
        p.p += velocity * step;
        if (!airborne)
            p.h = city.ground(p.p, before.h, 0.34).h;
        if (!fits(sim, p, airborne) || (!airborne && std::abs(p.h - before.h) > .34)) {
            p = before;
            velocity = {};
            blocked = true;
        }
        const double travel = (p.p - before.p).dot(nose);
        left = turn(left + (travel + yawRate * step * 1.19) / .39);
        right = turn(right + (travel - yawRate * step * 1.19) / .39);
        sim.driven += std::abs(travel);
    }
    sim.onFloor = landed;
    sim.inWater = sim.enteredWater = false;
    sim.skytime = std::fmod(sim.skytime + dt * sim.clockRate, 1440.0);
    sim.contact = {};
    sim.impact = sim.lift = sim.motion = 0.0;
    sim.walking = {};
}
} // namespace nl
