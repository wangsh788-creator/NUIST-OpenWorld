// Gameplay for the towed orange bike. There is no permanent permission,
// money or change to the outbound rule. A free ride may also use the throw.
int BikeFleet::timingPost(const Run& sim) const {
    if (!returning(sim) || sim.escort >= 0 || sim.inWater || toss.active())
        return -1;
    const int id = sim.city->checkpoint(sim.focus());
    if (id < 0)
        return -1;
    const auto& post = sim.city->guards[id];
    if (post.internal() || !post.nearby(sim.focus().p, 7.0) || post.depth(sim.focus().p) < 0.01)
        return -1;
    return id;
}

BikeFleet::Slip BikeFleet::trySlip(Run& sim) {
    const int index = timingPost(sim);
    if (index < 0)
        return Slip::Unavailable;
    auto& v = sim.cars[own];
    const auto& g = sim.city->guards[index];
    if (v.air || v.sunk || std::abs(v.pose.h) > 0.46 || front(v.pose.ang).dot(g.out) > -0.54 ||
        std::abs(g.across(v.pose.p)) > g.width - 0.36)
        return Slip::Align;
    if (!sim.watch(index).gap()) {
        sim.alerted = index;
        sim.attention = 1.65;
        stopBike(v);
        event = 14;
        return Slip::Caught;
    }
    // Commit on the key edge. A green input at the last frame still counts.
    sim.escort = index;
    sim.escortSide = 1;
    sim.slipping = true;
    sim.rushLeft = 7.2;
    wallRoute = false;
    return Slip::Moving;
}

bool BikeFleet::mayToss(const Run& sim) const {
    if (sim.inWater || sim.escort >= 0 || sim.metro.inside() || toss.active())
        return false;
    int id = sim.driving;
    if (id < 0) {
        if (stage != 2 || !inRange(sim, own))
            return false;
        id = own;
    }
    if (!valid(id) || (!sim.unrestricted && (id != own || stage != 2)))
        return false;
    const auto& v = sim.cars[id];
    return !v.air && !v.sunk && std::abs(v.pose.h) < 0.53 && std::abs(v.speed) < 2.12;
}

bool BikeFleet::findToss(const Run& sim, int id, Pose src, FenceToss& result, bool seek) const {
    const City& city = *sim.city;
    const bool inside = city.inCampusAt(src.p, src.h);
    if (inside && !sim.unrestricted)
        return false;
    double best = seek ? 110.0 * 110.0 : 3.3 * 3.3;
    bool found = false;
    for (const auto& span : city.fences) {
        const auto axis = (span.b - span.a).unit();
        const double len = (span.b - span.a).len();
        if (len < 1.92)
            continue;
        const auto s = (src.p - span.a);
        const double a = clamp(s.dot(axis), 0.93, len - 0.93);
        if ((span.a + axis * a - src.p).size2() > (seek ? best + 4.0 * std::sqrt(best) + 5.0 : best))
            continue;
        V across = axis.cw() * (inside ? 1.0 : -1.0);
        // The two campuses have opposite sides on some borders. Check
        // the actual region on both sides at this height.
        if (city.inCampusAt(span.a + axis * a + across * 1.79, 0.055) == inside)
            across = across * -1.0;
        const int samples = seek ? int(len / 0.75) + 2 : 0;
        for (int n = 0; n <= samples; ++n) {
            const double along = n == 0 ? a : clamp(0.93 + (n - 1) * 0.75, 0.93, len - 0.93);
            if (seek && ((span.start && along < 4.25) || (span.end && len - along < 4.25)))
                continue;
            const V edge = span.a + axis * along;
            const double dist = (edge - src.p).dot(across);
            if (!seek && (dist < 0.42 || dist > 3.26 || std::abs((edge - src.p).dot(axis)) > 0.86))
                continue;
            const V p = seek ? edge - across * 1.92 : src.p;
            const double metric = (seek ? p - src.p : edge - src.p).size2();
            if (metric >= best)
                continue;
            const double yaw = across.cw().yaw();
            const V pick = seek ? p : edge - across * clamp(dist, 1.43, 2.96);
            const auto floor = city.ground(pick);
            if (floor.tunnel >= 0 || std::abs(floor.h) > 0.32 || city.inCampusAt(pick, floor.h) != inside ||
                !canStand(sim, id, pick, yaw, floor.h, true))
                continue;
            if (seek && !canStand(sim, id, p, across.yaw(), floor.h, true))
                continue;
            const V foot = pick - across * 0.49;
            const auto step = city.ground(foot);
            if (step.wet || step.track || step.tunnel >= 0 || std::abs(step.h - floor.h) > 0.17 ||
                city.blocked(foot, step.h, 0.32, 1.96) || city.inCampusAt(foot, step.h) != inside)
                continue;
            bool ok = true;
            for (int car = 0; car < int(sim.cars.size()); ++car) {
                V probe = foot;
                if (car != id && !sim.cars[car].sunk && sim.cars[car].overlaps(probe, step.h, 0.31)) {
                    ok = false;
                    break;
                }
            }
            if (!ok)
                continue;
            for (double d : {2.53, 2.11, 3.04, 1.75}) {
                const V q = edge + across * d;
                const auto ground = city.ground(q);
                if (ground.tunnel >= 0 || std::abs(ground.h) > 0.32 || city.inCampusAt(q, ground.h) == inside ||
                    !city.fenceBetween(pick, q, 0.06) || !canStand(sim, id, q, yaw, ground.h, sim.unrestricted))
                    continue;
                FenceToss plan;
                plan.id = id;
                plan.across = across;
                plan.start = seek ? Pose{p, floor.h, across.yaw()} : src;
                plan.ready = {pick, floor.h, yaw};
                plan.feet = {foot, step.h, across.yaw()};
                plan.end = {q, ground.h, yaw};
                // Check below the axle and above the basket all the way
                // through the toss, including the two ends of the frame.
                bool clear = true;
                for (int sample = 0; sample <= 36 && clear; ++sample) {
                    const auto phase = plan.midair(sample / 36.0);
                    for (double k : {-0.57, 0.0, 0.57}) {
                        const V probe = phase.p + axis * k;
                        if (city.blocked(probe, phase.h - 0.054, 0.38, 1.36)) {
                            clear = false;
                            break;
                        }
                    }
                }
                if (!clear)
                    continue;
                result = plan;
                found = true;
                best = metric;
                break;
            }
        }
    }
    return found;
}

bool BikeFleet::routeToFence(const Run& sim) {
    if (!returning(sim) || sim.escort >= 0 || toss.active())
        return false;
    if (wallRoute) {
        wallRoute = false;
        return true;
    }
    FenceToss plan;
    if (!findToss(sim, own, sim.focus(), plan, true))
        return false;
    wallGoal = plan.start;
    wallRoute = true;
    return true;
}

bool BikeFleet::beginToss(Run& sim) {
    if (!mayToss(sim))
        return false;
    const int id = sim.driving < 0 ? own : sim.driving;
    if (!findToss(sim, id, sim.cars[id].pose, toss, false))
        return false;
    stopBike(sim.cars[id]);
    sim.walking = {};
    sim.motion = 0.0;
    return true;
}

bool BikeFleet::releaseToss(Run& sim) {
    if (!toss.active() || toss.released)
        return false;
    if (toss.power() < 1.0 || !valid(toss.id) ||
        !canStand(sim, toss.id, toss.end.p, toss.end.ang, toss.end.h, sim.unrestricted)) {
        toss = {};
        event = 16;
        return false;
    }
    toss.released = true;
    return true;
}

void BikeFleet::advanceToss(Run& sim, double dt) {
    if (!toss.active())
        return;
    const int id = toss.id;
    if (!valid(id) || (sim.driving >= 0 && sim.driving != id) ||
        (sim.cars[id].pose.p - toss.start.p).size2() > 0.025) {
        toss = {};
        return;
    }
    if (!toss.released) {
        toss.held = std::min(toss.held + dt, 2.0);
        return;
    }
    toss.elapsed += dt;
    if (toss.elapsed < toss.raise + toss.flight + toss.settle)
        return;
    const auto plan = toss;
    toss = {};
    if (!canStand(sim, id, plan.end.p, plan.end.ang, plan.end.h, sim.unrestricted)) {
        event = 17;
        return;
    }
    parked(sim.cars[id], plan.end);
    previous = pending = scanned = -1;
    sim.returnBike = sim.returnPost = -1;
    sim.place(plan.feet.p, plan.feet.ang, plan.feet.h);
    wallRoute = false;
    if (id == own && stage == 2 && sim.city->scooterFits(plan.end.p, plan.end.ang, plan.end.h))
        stage = 3;
    slots[id].rest = 0;
    event = 18;
}
