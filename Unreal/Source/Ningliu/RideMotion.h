#pragma once
#include "CampusSim.h"

// Presentation only. Keep steering, dashboard and lamps on the same driver
// input. Never overwrite vehicle speed, odometer, wheel phase or save data.
namespace nl::ride {
inline double track(bool bus) {
    return bus ? 0.843 : 0.798;
}

inline double axle(bool bus) {
    return bus ? 3.487 : 2.742;
}

inline double lock(bool bus, double steer, int side) {
    // Ackermann geometry around a common turn centre. Positive steers right.
    const double l = axle(bus), s = std::sin(steer);
    return std::atan2(l * s, l * std::cos(steer) - side * track(bus) * s);
}

struct Axles {
    bool reverse = false;
    double extra[2][2]{}; // front/rear, left/right
};

struct Fleet {
    int driver = -1;
    std::vector<Axles> wheels;

    const Axles* wheelsFor(int id) const { return id >= 0 && id < int(wheels.size()) ? &wheels[id] : nullptr; }

    bool reversing(int id) const { return id >= 0 && driver == id && wheels[id].reverse; }

    void release(int current) {
        if (driver >= 0 && current != driver) {
            wheels[driver].reverse = false;
            driver = -1;
        }
    }

    void update(const Run& run, Pose before, const Commands& cmd) {
        const int id = run.driving;
        release(id);
        if (id < 0 || run.cars[id].type == Type::Scooter) {
            driver = -1;
            return;
        }
        if (id >= int(wheels.size()))
            wheels.resize(id + 1);
        driver = id;
        auto& reverse = wheels[id].reverse;
        auto& extra = wheels[id].extra;
        const auto& car = run.cars[id];
        const bool bus = car.type == Type::Shuttle;
        // A collision rebound alone never selects reverse.
        if (car.sunk || car.speed > 0.06)
            reverse = false;
        else if (!cmd.brake && cmd.throttle < -0.05)
            reverse = true;
        else if (!cmd.brake && car.speed >= -0.055)
            reverse = false;
        const double yaw = turn(car.pose.ang - before.ang);
        const double metres = (car.pose.p - before.p).dot(front(before.ang + 0.5 * yaw));
        if (std::abs(yaw) < 1.0e-9 && std::abs(metres) < 1.0e-9)
            return;
        for (int side : {-1, 1}) {
            const int j = side > 0;
            const double a = lock(bus, car.steer, side), delta = -side * track(bus) * yaw;
            // Project front hub motion onto the turned tyre. Accumulate only
            // distance relative to the centre, so wrapping never loses a lap.
            const double correction = (metres + delta) * std::cos(a) + yaw * axle(bus) * std::sin(a) - metres;
            extra[0][j] = turn(extra[0][j] + correction / car.radius());
            extra[1][j] = turn(extra[1][j] + delta / car.radius());
        }
    }
};

inline double wheelTurn(double steering) {
    return steering * 3.16;
}

struct Hand {
    double forward, side, up;
};

inline Hand shoulders(bool bus, double shock, double sway) {
    return {(bus ? 4.8 : 1.4) + 3.2 * shock, 1.7 * sway, -26.4 - 1.6 * shock};
}

inline Hand grip(bool bus, double steering, int side) {
    // Ten and two. At high lock the rim slides through the hands, leaving
    // the upper arms on their own side of the steering column.
    const double roll = 0.35 * std::tanh(wheelTurn(steering) / 0.35);
    const double a = side * 1.06 + roll, pitch = (bus ? 38.96 : 20.05) * tau / 360.0;
    const double r = bus ? 22.1 : 17.8, z = r * std::cos(a);
    return {(bus ? 50.0 : 45.5) + z * std::sin(pitch), r * std::sin(a),
            (bus ? -46.8 : -39.6) + z * std::cos(pitch)};
}
}
