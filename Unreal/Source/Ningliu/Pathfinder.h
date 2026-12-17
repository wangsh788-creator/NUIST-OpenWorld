#pragma once
#include "CampusSim.h"
#include <memory>

namespace nl {

// Construct once after City::load. The City must stay alive and unchanged.
// Paths contain the origin and the closest reachable approach to the target,
// in east/south metres. An empty result means no safe route was found.
class Pathfinder {
public:
    explicit Pathfinder(const City& city);
    std::vector<V> path(V pointFrom, V pointTo, bool drive) const;
    // Use the height-aware overload where the street overlaps a concourse,
    // station platform or tunnel. Bus and scooter routes stay on campus.
    std::vector<V> path(V pointFrom, V pointTo, bool drive, double fromH, double toH, bool shuttle = false,
                        bool scooter = false) const;
    static double length(const std::vector<V>& route);

private:
    struct Network;
    std::shared_ptr<const Network> network_;
};

} // namespace nl
