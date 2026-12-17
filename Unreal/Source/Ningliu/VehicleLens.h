#pragma once
#include "CampusBus.h"

namespace nl {
// Trim a camera boom where it first touches the oriented body. Simulation
// collision only considers the player, so test the camera segment separately.
inline double clearVehicleLens(Pose pivot, Pose desired, double limit, const Vehicle& car) {
    if (car.sunk || limit <= 0.0)
        return limit;
    const V d = desired.p - pivot.p, base = pivot.p - car.pose.p;
    const double vertical = desired.h - pivot.h;
    if (base.len() > d.len() + 4.4 || std::min(pivot.h, desired.h) > car.pose.h + car.height() + 0.25 ||
        std::max(pivot.h, desired.h) < car.pose.h - 0.18)
        return limit;
    const V u = front(car.pose.ang), v = right(car.pose.ang);
    double first = 0.0, last = limit;
    auto slab = [&](double p, double step, double extent) {
        if (std::abs(step) < 1.0e-8)
            return std::abs(p) <= extent;
        double a = (-extent - p) / step, b = (extent - p) / step;
        if (a > b)
            std::swap(a, b);
        first = std::max(first, a);
        last = std::min(last, b);
        return first < last;
    };
    const double top = car.type == Type::Scooter ? 1.22 : car.height();
    if (!slab(base.dot(u), d.dot(u), car.halfLength() + 0.1) ||
        !slab(base.dot(v), d.dot(v), car.halfWidth() + 0.11) ||
        !slab(pivot.h - car.pose.h - top * 0.5, vertical, top * 0.5 + 0.12) || first < 1.0e-5)
        return limit;
    return std::min(limit, std::max(0.01, first - 0.08 / std::max(0.1, std::hypot(d.len(), vertical))));
}

inline double trafficLens(Pose pivot, Pose desired, double limit, const Run& run, const CampusBus& line) {
    if (line.ready() && !line.state.aboard)
        limit = clearVehicleLens(pivot, desired, limit, line.vehicle());
    for (int i = 0; i < int(run.cars.size()); ++i) {
        const auto& car = run.cars[i];
        if (i == run.driving || car.type == Type::Scooter)
            continue;
        limit = clearVehicleLens(pivot, desired, limit, car);
    }
    return limit;
}
} // namespace nl
