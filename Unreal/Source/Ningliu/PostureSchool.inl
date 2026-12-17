// Included inside namespace nl in TeachingPlan.cpp. Building shells in City
// are solid, so use furniture and local wall tests for all indoor postures.
bool TeachingPlan::postureFits(V p, double heading, int mode, bool changing) const {
    if (!active() || between >= 0 || seat >= 0 || mode < 0 || mode > 7)
        return false;
    const double yaw = heading - building().yaw;
    const V dir = front(yaw), side = right(yaw);
    const double floor = ground(p);
    return postureFootprint(
        mode, radius - 0.001,
        [&](double along, double across) {
            const V q = p + dir * along + side * across;
            return canStand(q) && std::abs(ground(q) - floor) < (mode == 2 || mode == 4 ? 0.11 : 0.21);
        },
        changing);
}

PostureAccess TeachingPlan::canPosture(int mode) const {
    if (!active() || seat >= 0 || mode < 0 || mode > 7)
        return PostureAccess::Busy;
    if (between >= 0)
        return PostureAccess::Uneven;
    if (mode && !postureFits(pos, facing, mode, true))
        return PostureAccess::NoSpace;
    return PostureAccess::Ready;
}

bool TeachingPlan::requestPosture(Run& sim, int mode) {
    if (canPosture(mode) != PostureAccess::Ready)
        return false;
    sim.posture.select(mode);
    if (sim.posture.active()) {
        speed = sim.motion = 0.0;
        sim.walking = {};
    }
    return true;
}

bool TeachingPlan::walkPosture(Run& sim, double dt, const Commands& keys, V input, double amount) {
    auto& p = sim.posture;
    if (seat >= 0 || between >= 0) {
        p.reset();
        return false;
    }
    if (keys.jump || (p.goal() && !mobilePosture(p.goal()) && amount > 0.01))
        p.select(0);
    p.advance(dt);
    if (!p.active())
        return false;
    if (!p.mobile() || amount <= 0.001) {
        speed *= std::exp(-22.0 * dt);
        return true;
    }

    const int mode = p.mode();
    const auto shape = postureShape(mode);
    const double delta = turn(input.yaw() + building().yaw - facing) * (1.0 - std::exp(-18.0 * dt));
    const double angle = facing;
    const int turns = std::max(1, int(std::ceil(std::abs(delta) / 0.10)));
    for (int k = 1; k <= turns; ++k) {
        const double candidate = turn(angle + delta * k / turns);
        if (!postureFits(pos, candidate, mode))
            break;
        facing = candidate;
    }

    const double step = amount * shape.pace * dt;
    const int slices = std::max(1, int(std::ceil(step / 0.045)));
    const V motion = input.unit() * (step / slices), was = pos;
    auto tryStep = [&](V d) {
        const V q = pos + d;
        if (!postureFits(q, facing, mode) || std::abs(ground(q) - ground(pos)) > (mode == 2 ? 0.11 : 0.21))
            return false;
        pos = q;
        return true;
    };
    for (int k = 0; k < slices; ++k) {
        if (tryStep(motion))
            continue;
        // Slide without invoking the ordinary stair/level transition at the
        // body's centre while the feet are still on the landing.
        if (std::abs(motion.x) > 1e-10)
            tryStep({motion.x, 0.0});
        if (std::abs(motion.z) > 1e-10)
            tryStep({0.0, motion.z});
    }
    const double travelled = (pos - was).len();
    sim.metres += travelled;
    sim.cadence = turn(sim.cadence + tau * travelled / shape.stride);
    speed = mix(speed, travelled / std::max(0.00001, dt), 1.0 - std::exp(-19.0 * dt));
    return true;
}
