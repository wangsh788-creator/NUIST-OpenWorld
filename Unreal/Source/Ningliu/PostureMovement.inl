// Included inside namespace nl in Movement.cpp.
bool Run::postureFits(const Pose& at, int mode, bool rising) const {
    if (mode < 0 || mode > 7 || !std::isfinite(at.p.x + at.p.z + at.h + at.ang))
        return false;
    const auto shape = postureShape(mode);
    const double height = rising ? std::max(1.82, shape.height) : shape.height;
    const double radius = mode == 2 ? 0.34 : mode ? 0.31 : 0.287;
    const V dir = front(at.ang), side = right(at.ang);
    return postureFootprint(
        mode, radius,
        [&](double along, double across) {
            const V p = at.p + dir * along + side * across;
            const auto floor = city->footing(p, at.h, 0.43);
            if (floor.wet || std::abs(floor.h - at.h) > (mode == 2 || mode == 4 ? 0.135 : 0.40))
                return false;
            const double base = std::max(at.h, floor.h);
            V test = p;
            if (city->resolve(test, base, radius, height, base))
                return false;
            for (const auto& v : cars) {
                if (v.sunk || base >= v.pose.h + v.height() || base + height <= v.pose.h + 0.09)
                    continue;
                const V axis = front(v.pose.ang), offset = p - v.pose.p;
                const double span = v.halfLength() - v.halfWidth(), limit = radius + v.halfWidth();
                if ((offset - axis * clamp(offset.dot(axis), -span, span)).size2() < limit * limit)
                    return false;
            }
            return true;
        },
        rising);
}

PostureAccess Run::canPosture(int mode) const {
    if (mode < 0 || mode > 7 || driving >= 0 || !onFloor || inWater || traversal.active())
        return PostureAccess::Busy;
    if (posture.active() && lowPosture(posture.mode()) && !postureFits(player, posture.mode(), true))
        return PostureAccess::NoHeadroom;
    if (mode && !postureFits(player, mode, true))
        return PostureAccess::NoSpace;
    return PostureAccess::Ready;
}

bool Run::requestPosture(int mode) {
    const auto access = canPosture(mode);
    if (access != PostureAccess::Ready) {
        if (access == PostureAccess::NoHeadroom)
            posture.warn();
        return false;
    }
    standingAnchor = player;
    posture.select(mode);
    if (posture.active()) {
        walking = {};
        motion = 0.0;
    }
    return true;
}

bool Run::finishPosture() {
    if (!posture.active())
        return true;
    if (canPosture(0) != PostureAccess::Ready) {
        posture.warn();
        return false;
    }
    posture.reset();
    walking = {};
    motion = 0.0;
    return true;
}

Pose Run::getSafeSavePose() const {
    if (traversal.active() || traversal.armed)
        return traversal.safePose();
    // Keep the ordinary pose schema and avoid spawning upright under a beam.
    return posture.mobile() && !postureFits(player, 0) ? standingAnchor : player;
}

bool Run::preparePosture(double dt, const Commands& input) {
    if (!onFloor || inWater) {
        posture.reset();
        return true;
    }
    if (input.jump || (posture.goal() && !mobilePosture(posture.goal()) &&
                       (std::abs(input.throttle) > 0.01 || std::abs(input.steer) > 0.01)))
        requestPosture(0);
    posture.advance(dt);
    if (!posture.active() || posture.mobile())
        return true;
    walking = {};
    motion = 0.0;
    return false;
}
