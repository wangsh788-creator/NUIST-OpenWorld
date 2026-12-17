// Per-journey fare state. Positive depth is street-side. The middle lane
// serves both directions; +1 is exit and -1 is entrance, matching the signs.
void MetroPass::shut() {
    phase = Idle;
    bank = -1;
    lane = dir = 0;
    time = slide = 0.0;
    crossed = false;
}

void MetroPass::board(int from) {
    shut();
    event = None;
    blocked = false;
    origin = from;
    site = -1;
}

MetroPass::Response MetroPass::tap(const City& city, Pose p) {
    const int id = city.gateAt(p);
    if (id < 0)
        return Away;
    const auto& g = city.gates[id];
    if (live())
        return Busy;
    if (std::abs(p.h - g.level) > 0.42)
        return Align;
    const int side = g.depth(p.p) <= 0.0 ? 1 : -1;
    if (!express && ((side == 1) != inside() || (side == 1 && site != g.station)))
        return WrongSide;
    const double x = g.across(p.p);
    const int which = g.nearest(x);
    if (!express && !g.allowed(which, side))
        return WrongLane;
    if (std::abs(x - g.laneCenter(which)) > g.halfWidth(which) + 0.035)
        return Align;
    if (!express && !funded())
        return Insufficient;
    shut();
    bank = id;
    dir = side;
    lane = which;
    phase = Checking;
    event = None;
    return Accepted;
}

bool MetroPass::validFor(const City& city, const Pose& p) const {
    if (express || balance < 0 || balance > ceiling)
        return false;
    if (origin < -1 || origin > 2 || site < -1 || site > 1 || (!inside() && site != -1))
        return false;
    if (phase == Idle)
        return bank == -1 && dir == 0 && !crossed;
    if (!crossed && !funded())
        return false;
    if (bank < 0 || bank >= int(city.gates.size()) || std::abs(dir) != 1 || lane < -1 || lane > 1 ||
        !TicketBank::allowed(lane, dir) || phase < Checking || phase > Closing || !std::isfinite(time) ||
        time < 0 || !std::isfinite(slide) || slide < 0 || slide > 1)
        return false;
    if ((inside() != (crossed ? dir < 0 : dir > 0)) || (inside() && site != city.gates[bank].station))
        return false;
    if (crossed && phase != Open && phase != Closing)
        return false;
    const auto& g = city.gates[bank];
    return phase == Closing || (std::abs(p.h - g.level) < 1.75 && (p.p - g.center).size2() < 64.0);
}

void MetroPass::tick(const City& city, Pose p, double dt) {
    if (!live())
        return;
    if (bank < 0 || bank >= int(city.gates.size())) {
        shut();
        return;
    }
    const auto& g = city.gates[bank];
    time += dt;
    const double x = g.across(p.p) - g.laneCenter(lane), d = g.depth(p.p) * dir;
    const bool near = std::abs(p.h - g.level) < 1.68 && std::abs(x) < g.halfWidth(lane) + 0.32;
    const bool occupied = near && std::abs(d) < (crossed ? 0.58 : 0.341);
    if (phase != Closing && !crossed && !occupied &&
        (d < -3.28 || std::abs(x) > g.halfWidth(lane) + 0.88 || std::abs(p.h - g.level) > 1.65 ||
         (phase == Open && time > 5.5))) {
        phase = Closing;
        time = 0;
        event = Expired;
    }
    if (phase == Checking) {
        if (time >= 0.39) {
            time = 0.0;
            phase = Opening;
            event = Ready;
        }
    } else if (phase == Opening) {
        slide = ease(time / 0.43);
        if (time >= 0.43) {
            phase = Open;
            slide = 1.0;
            time = 0.0;
        }
    } else if (phase == Open && crossed && !occupied && time > 0.17) {
        phase = Closing;
        time = 0;
    } else if (phase == Closing) {
        slide = approach(slide, 0.0, dt / 0.44);
        if (slide <= 0.0)
            shut();
    }
}

// In free roam the paid-area flag describes the player's location. Even a
// jump, map transfer or flight can change sides. No balance ever changes.
void MetroPass::observe(const City& city, const Pose& p) {
    if (!express)
        return;
    const int area = city.paidSite(p);
    if (area == site && inside() == (area >= 0))
        return;
    if (area < 0) {
        if (inside() && site >= 0) {
            lastOrigin = origin;
            lastExit = site;
            journeys = std::min(999999, journeys + 1);
            event = Exited;
        }
        origin = site = -1;
    } else {
        if (!inside() || site >= 0)
            origin = area;
        site = area;
        event = Entered;
    }
    if (live()) {
        crossed = true;
        time = 0;
        slide = 1.0;
        phase = Open;
    }
}

void MetroPass::constrain(const City& city, const Pose& before, Pose& p) {
    if (express)
        return;
    if (before.h < 5.6 || before.h > 8.4)
        return;
    for (int i = 0; i < int(city.gates.size()); ++i) {
        const auto& g = city.gates[i];
        if ((p.p - g.center).size2() > 15.0)
            continue;
        const double u = g.across(p.p);
        if (std::abs(u) > 3.56)
            continue;
        const double was = g.depth(before.p), d = g.depth(p.p);
        // Wing contact extends through jump height. Swept sign changes are
        // handled before applying a crossing, even on the slowest frame rate.
        const bool armed =
            i == bank && phase == Open && std::abs(u - g.laneCenter(lane)) <= g.halfWidth(lane) - 0.238;
        const double allowedSign = inside() ? -1.0 : 1.0;
        const bool forward = armed && !crossed && funded() && dir == -allowedSign;
        if (forward) {
            if (d * dir >= 0.0 && was * dir <= 0.00001) {
                crossed = true;
                time = 0.0;
                if (dir > 0) {
                    balance -= fare;
                    lastOrigin = origin;
                    lastExit = g.station;
                    journeys = std::min(999999, journeys + 1);
                    origin = site = -1;
                    event = Exited;
                } else {
                    origin = site = g.station;
                    event = Entered;
                }
            }
            continue;
        }
        const double clearance = (armed && crossed) ? 0.001 : 0.355;
        if (d * allowedSign < clearance && std::abs(was) < 0.81) {
            p.p += g.out * (clearance * allowedSign - d);
            blocked = true;
        }
    }
}
