#pragma once
#include "BankReturn.h"
#include "FreeTravel.h"

namespace nl {
// The old pavement east of Mingde was open to people and vehicles.
// Derive the affected strip from the door marker, facing into the shop.
// Include the four transplanted trees behind it. Leave clear saves alone.
inline void restoreMingdeStreet(Run& sim, bool outdoors) {
    const City& city = *sim.city;
    const auto marker = std::find_if(city.labels.begin(), city.labels.end(),
                                     [](const PointOfInterest& item) { return item.name == "德克士"; });
    if (marker == city.labels.end())
        return;
    const auto affected = [&](const City&, V p, double radius) {
        const V along = front(marker->angle);
        const V offset = p - marker->p;
        const double depth = offset.dot(along), side = offset.dot(along.cw());
        return depth >= 1.72 - radius && depth <= 22.0 + radius && side >= -12.0 - radius &&
               side <= 8.0 + radius;
    };
    for (int i = 0; i < int(sim.cars.size()); ++i)
        relocateVehicle(sim, i, affected);
    const auto foot = sim.player;
    if (!outdoors || sim.driving >= 0 || !sim.onFloor || sim.inWater || std::abs(foot.h - 0.055) > 0.42 ||
        !affected(city, foot.p, 0.30) || !city.blocked(foot.p, foot.h, 0.286, 1.73))
        return;
    Pose safe;
    if (FreeTravel::spot(sim, foot, -1, safe, 9.0) && std::abs(safe.h - foot.h) < 0.42)
        sim.place(safe.p, foot.ang, safe.h);
}
} // namespace nl
