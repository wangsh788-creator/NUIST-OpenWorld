#pragma once
#include "CampusSim.h"

namespace nl {
// Sandbox-only, never serialized. The actual actor (including its mounted
// vehicle) flies, so taking a photo and dropping back to the road are continuous.
struct FreeTravel {
    bool flying = false;
    double speed = 14.0, vertical = 0.0, ascend = 0.0;
    V drift;

    void reset() {
        flying = false;
        vertical = ascend = 0.0;
        drift = {};
    }

    double velocity() const { return std::sqrt(drift.size2() + vertical * vertical); }

    void launch(Run& sim) {
        if (!sim.unrestricted)
            return;
        reset();
        flying = true;
        sim.walking = {};
        sim.lift = sim.motion = 0.0;
        sim.inWater = sim.enteredWater = sim.onFloor = false;
        sim.clearEscort();
        sim.returnBike = sim.returnPost = -1;
        sim.metro.board(-1);
        auto& p = sim.driving >= 0 ? sim.cars[sim.driving].pose : sim.player;
        p.h = std::max(0.1, p.h) + 0.35;
        if (sim.driving >= 0) {
            auto& v = sim.cars[sim.driving];
            v.sunk = false;
            v.air = true;
            v.braking = false;
            v.vel = {};
            v.speed = v.slide = v.steer = v.steerYaw = v.vert = 0.0;
        }
    }

    void tick(Run& sim, double dt, const Commands& keys, double pitch) {
        if (!flying || !sim.unrestricted)
            return;
        dt = clamp(dt, 0.0, 0.25);
        Pose& p = sim.driving >= 0 ? sim.cars[sim.driving].pose : sim.player;
        V toward = front(keys.view) * (keys.throttle * std::cos(pitch)) + right(keys.view) * keys.steer;
        double up = keys.throttle * std::sin(pitch) + ascend;
        const double scale =
            speed * (keys.sprint ? 3.6 : 1.0) / std::max(1.0, std::sqrt(toward.size2() + up * up));
        // Exact integration of the first-order response prevents a high-speed
        // camera from stopping at different places at 30, 60 and 144 fps.
        const double damping = up * up + toward.size2() > 0.001 ? 8.0 : 15.0;
        const double weight = 1.0 - std::exp(-dt * damping);
        const V goal = toward * scale;
        const double rise = up * scale;
        const V delta = goal * dt + (drift - goal) * (weight / damping);
        p.p += delta;
        p.h = clamp(p.h + rise * dt + (vertical - rise) * (weight / damping), -7.0, 1350.0);
        drift += (goal - drift) * weight;
        vertical += (rise - vertical) * weight;
        if (std::abs(vertical) < 0.001)
            vertical = 0.0;
        if (drift.size2() < 0.000001)
            drift = {};
        p.ang = turn(p.ang + turn(keys.view - p.ang) * weight);
        if (sim.driving >= 0) {
            auto& v = sim.cars[sim.driving];
            v.pitch = mix(v.pitch, clamp(vertical * 0.009, -0.22, 0.22), weight);
            v.roll = mix(v.roll, 0.11 * keys.steer, weight);
            v.speed = drift.len();
            v.vel = drift;
            v.spin = turn(v.spin + delta.len() / v.radius());
        }
        sim.skytime = std::fmod(sim.skytime + dt * sim.clockRate, 1440.0);
        sim.impact = 0;
        sim.contact = {};
    }

    // Used by Z landing, map travel, switching vehicles and classroom exits.
    // Search for a clear *footprint*, not just an unoccupied centre point.
    static bool spot(const Run& sim, Pose target, int id, Pose& out, double maxRadius = 55.0) {
        if (id >= int(sim.cars.size()) || !std::isfinite(target.p.x + target.p.z + target.h + target.ang))
            return false;
        const auto& city = *sim.city;
        const Vehicle* car = id >= 0 ? &sim.cars[id] : nullptr;
        const double r = car ? car->halfWidth() + 0.045 : 0.305, tall = car ? car->height() : 1.76;
        const double half = car ? car->halfLength() - car->halfWidth() : 0.0;
        const int slices = car ? std::max(1, int(std::ceil(half / r * 1.5))) : 0;
        const V axis = front(target.ang);
        for (int layer = 0; layer <= 1; ++layer) {
            for (int j = 0; j <= 780; ++j) {
                const double distance = j < 96 ? 0.125 * j : 12.0 + (j - 96) * 0.068;
                if (distance > maxRadius)
                    break;
                V q = target.p + front(j * 2.39996323) * distance;
                auto floor = city.ground(q, layer ? 0.06 : target.h, 0.66);
                if ((car && (floor.wet || floor.platform)) || city.blocked(q, floor.h, r, tall))
                    continue;
                bool used = false;
                for (int k = -slices; k <= slices && !used; ++k) {
                    V point = q + axis * (k * half / std::max(1, slices));
                    if (k) {
                        const auto side = city.ground(point, floor.h, 0.57);
                        if (side.wet || std::abs(side.h - floor.h) > 0.31 ||
                            city.blocked(point, floor.h, r, tall)) {
                            used = true;
                            break;
                        }
                    }
                    for (int i = 0; i < int(sim.cars.size()); ++i) {
                        if (i == id || sim.cars[i].sunk)
                            continue;
                        V probe = point;
                        if (sim.cars[i].overlaps(probe, floor.h, r)) {
                            used = true;
                            break;
                        }
                    }
                }
                if (!used) {
                    out = {q, floor.h, turn(target.ang)};
                    return true;
                }
            }
            if (target.h < 0.66)
                break;
        }
        return false;
    }
};
}
