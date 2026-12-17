#pragma once

#include "CampusSim.h"

namespace nl {

// The caller owns view continuity. Pass false on a vehicle, POV or scene
// change. A valid boosted car may cover more than the 3.5 m boom cut in
// one frame. Classify teleports by the focus displacement instead.
inline bool trackableDriveMove(V previousFocus, V currentFocus, double dt, bool driving) {
    if (!driving || !(dt > 0.0 && dt <= 0.10001))
        return false;
    // Run::drive caps forward speed before scaling simulation time. Leave
    // room for lateral slip and a small collision correction on the road.
    constexpr double topSpeed = 39.0 * 1.82 * Run::travelScale;
    const double limit = topSpeed * 1.08 * dt + 0.25;
    return (currentFocus - previousFocus).size2() <= limit * limit;
}

// Move the old camera into this frame's horizontal vehicle reference
// before spring smoothing. Use actual travel, including reversals and
// stops at obstacles. Height and clearance stay with UE.
inline V trackedEye(V previousEye, V previousFocus, V currentFocus, double dt, bool driving) {
    if (!trackableDriveMove(previousFocus, currentFocus, dt, driving))
        return previousEye;
    return previousEye + (currentFocus - previousFocus);
}

// Stay on the shorter arc around the car even for a very fast mouse
// turn. Lerping the endpoints directly can cross the cabin mid-orbit.
inline V chaseArc(V pivot, V previous, V goal, double alpha) {
    const V start = previous - pivot, end = goal - pivot;
    if (start.size2() < 0.04 || end.size2() < 0.04)
        return goal;
    const double angle = start.yaw();
    return pivot + front(angle + turn(end.yaw() - angle) * alpha) * mix(start.len(), end.len(), alpha);
}

} // namespace nl
