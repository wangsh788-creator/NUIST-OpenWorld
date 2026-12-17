// Included in Movement.cpp, inside namespace nl.
Floor City::footing(V p, double h, double climb) const {
    Floor f = ground(p, h, climb);
    if (h <= f.h + 0.124)
        return f;
    // Static caps remain walkable after a mantle or an ordinary landing.
    // Retain support up to the disc's trailing edge before beginning a fall.
    for (auto item : query(p))
        if (item.kind == 1)
            for (const auto& part : solidParts(item.index)) {
                if (part.top > h + 0.048 || part.top <= f.h + 0.042 || !part.outline.bounds.near(p, 0.287))
                    continue;
                if (!part.outline.contains(p) && (part.outline.closest(p) - p).size2() >= 0.287 * 0.287)
                    continue;
                f.h = part.top;
                f.wet = false;
                f.platform = true;
            }
    return f;
}

struct TraversalWorld {
    Run& sim;
    const City& city;
    const Commands& keys;
    static constexpr bool indoor = false;
    static constexpr double radius = 0.286;
    using Fail = TraversalFailure;

    Floor floor(V p, double h) const { return city.footing(p, h, 0.415); }

    void scan(traversal::Probe& hit) const {
        for (auto item : city.query(hit.at.p)) {
            if (item.kind == 1)
                for (const auto& s : city.solidParts(item.index)) {
                    if (s.outline.bounds.near(hit.at.p, 1.58))
                        hit.polygon(s.outline.pts, s.bottom, s.top, true);
                }
            else if (item.kind == 8)
                for (const auto& rail : city.fenceParts(item.index)) {
                    hit.capsule(rail.a, rail.b, 0.156, -1.29, 1.995);
                }
        }
        if (city.damage)
            for (int index : city.fallenNear(hit.at.p)) {
                const auto& log = city.damage->sites[index];
                hit.capsule(log.point, log.end(), log.width * 0.5, log.base, log.base + log.height);
            }

        // Raised steps and deck edges can have a walking surface but no
        // polygon wall. Ignore the ordinary slope of a ramp or staircase.
        auto sample = [&](double d) {
            return city.ground(hit.at.p + hit.dir * d, hit.anchor.h, 2.55);
        };
        auto prior = sample(0.0);
        for (int i = 1; i <= 30; ++i) {
            const double d = i * 0.05;
            if (d > hit.first + 0.057)
                break;
            const auto now = sample(d);
            if (!now.wet && now.h - prior.h > 0.475 && now.h > hit.anchor.h + 0.475) {
                double lo = d - 0.05, hi = d;
                for (int k = 0; k < 9; ++k) {
                    const double t = (lo + hi) * 0.5;
                    if (sample(t).h < now.h - 0.236)
                        lo = t;
                    else
                        hi = t;
                }
                double back = hi;
                for (int k = 1; k <= 40; ++k) {
                    if (std::abs(sample(hi + 0.04 * k).h - now.h) > 0.18)
                        break;
                    back = hi + 0.04 * k;
                }
                hit.offer(hi, back, hit.anchor.h, now.h, true);
                break;
            }
            prior = now;
        }

        // The moving barrier is a virtual game prop. Leave normal transit
        // untouched when a trip is already armed or the F5 copy is active.
        if (sim.unrestricted || sim.metro.live() || sim.traversal.crossing.valid())
            return;
        const int bank = city.gateAt(hit.anchor, 1.55);
        if (bank < 0)
            return;
        const auto& g = city.gates[bank];
        const double approach = hit.dir.dot(g.out);
        if (std::abs(approach) < 0.65 || std::abs(hit.anchor.h - g.level) > 0.32)
            return;
        const int dir = approach < 0.0 ? -1 : 1;
        if ((dir > 0) != sim.metro.inside() || (dir > 0 && sim.metro.site != g.station))
            return;
        const double centre = -g.depth(hit.at.p) / approach;
        if (centre <= 0.0 || centre > 1.58)
            return;
        const double x = g.across(hit.at.p + hit.dir * centre);
        const int lane = g.nearest(x);
        if (std::abs(x - g.laneCenter(lane)) > g.halfWidth(lane) - 0.237)
            return;
        const double pad = 0.038 / std::abs(approach);
        hit.offer(centre - pad, centre + pad, g.level, g.level + 1.04, false,
                  {g.station, bank, dir, sim.metro.origin});
    }

    bool vehicle(Pose p, const Vehicle& v) const {
        if (v.sunk || p.h >= v.pose.h + v.height() || p.h + 1.79 <= v.pose.h + 0.09)
            return false;
        const V offset = p.p - v.pose.p;
        if (offset.size2() > 13.0)
            return false;
        const V ax = front(v.pose.ang);
        const double width = v.halfWidth() + radius, arm = v.halfLength() - v.halfWidth();
        return (offset - ax * clamp(offset.dot(ax), -arm, arm)).size2() < width * width;
    }

    Fail clear(Pose p) const {
        if (!traversal::finite(p))
            return Fail::Blocked;
        V q = p.p;
        if (city.resolve(q, p.h, radius, 1.79, p.h)) {
            q = p.p;
            return city.resolve(q, p.h, radius, 0.42, p.h) ? Fail::Blocked : Fail::Headroom;
        }
        const auto f = city.ground(p.p, p.h, 0.022);
        if (!f.wet && f.h > p.h + 0.047)
            return Fail::Blocked;
        for (auto item : city.query(p.p))
            if (item.kind == 6) {
                const auto& d = city.decks[item.index];
                const V a = d.end - d.start;
                const double length = a.len();
                if (length < 0.001)
                    continue;
                const V rel = p.p - d.start;
                const double t = rel.dot(a) / length;
                if (t < -radius || t > length + radius ||
                    std::abs(rel.dot(a.cw()) / length) > d.width * 0.5 + radius)
                    continue;
                const double h = mix(d.h0, d.h1, clamp(t / length, 0.0, 1.0));
                if (h > p.h + 0.24 && h - 0.14 < p.h + 1.79)
                    return Fail::Headroom;
            }
        for (const auto& v : sim.cars)
            if (vehicle(p, v))
                return Fail::Blocked;
        if (keys.traversalBus && vehicle(p, *keys.traversalBus))
            return Fail::Blocked;
        return Fail::None;
    }

    bool landing(const TraversalPath& path) const {
        const Pose p = path.to;
        if (clear(p) != Fail::None)
            return false;
        for (V q : {p.p, p.p + front(p.ang) * 0.179, p.p - front(p.ang) * 0.179, p.p + right(p.ang) * 0.181,
                    p.p - right(p.ang) * 0.181}) {
            const auto dest = floor(q, p.h);
            if (dest.wet != path.wet || std::abs(dest.h - p.h) > 0.175)
                return false;
        }
        if (!sim.unrestricted) {
            const int old = city.paidSite(path.anchor), now = city.paidSite(path.to);
            if (!path.gate.valid())
                return old == now;
            if (sim.metro.live() || sim.traversal.crossing.valid())
                return false;
            if (path.gate.dir < 0)
                return old < 0 && now == path.gate.station;
            return old == path.gate.station && now < 0;
        }
        return true;
    }

    void arrive(TraversalState& state) const {
        if (!state.gate.valid() || sim.unrestricted)
            return;
        const auto event = state.gate;
        auto& pass = sim.metro;
        pass.shut();
        pass.blocked = false;
        pass.event = MetroPass::None;
        if (event.dir < 0)
            pass.origin = pass.site = event.station;
        else {
            pass.lastOrigin = event.origin;
            pass.lastExit = event.station;
            pass.journeys = std::min(pass.journeys + 1, 999999);
            pass.origin = pass.site = -1;
        }
        state.crossing = event;
    }

    static bool step(Run& sim, const Commands& cmd, double dt) {
        const V input = front(cmd.view) * cmd.throttle + right(cmd.view) * cmd.steer;
        if (cmd.jump && cmd.allowTraversal && sim.onFloor && sim.metro.live() && input.size2() > 0.01 &&
            sim.city->gateAt(sim.player, 1.12) >= 0)
            sim.traversal.warn(Fail::Busy);
        const bool eligible = sim.driving < 0 && !sim.inWater && !sim.posture.active() && !sim.metro.live();
        return traversal::step(TraversalWorld{sim, *sim.city, cmd}, sim, dt, cmd, input, eligible);
    }
};
