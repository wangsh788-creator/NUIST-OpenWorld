// Included by TeachingPlan.cpp inside namespace nl. Furniture heights use the
// current floor's base, including the stepped desks in the lecture theatre.
struct TraversalRoom {
    TeachingPlan& school;
    static constexpr bool indoor = true;
    static constexpr double radius = TeachingPlan::radius - 0.001;
    using Fail = TraversalFailure;

    Floor floor(V p, double) const {
        Floor value;
        value.h = school.ground(school.building().local(p));
        return value;
    }

    void scan(traversal::Probe& hit) const {
        const auto& b = school.building();
        const V local = b.local(hit.at.p);
        auto add = [&](const PlanBox& item, bool wall) {
            if (!item.inside(local, 1.61))
                return;
            const auto q = item.center, d = item.half;
            const std::array<V, 4> ring{
                {b.world(q - d), b.world(q + V{d.x, -d.z}), b.world(q + d), b.world(q + V{-d.x, d.z})}};
            hit.polygon(ring, school.base(), school.base() + (wall ? b.rise : item.height));
        };
        for (const auto& part : school.walls)
            add(part, true);
        for (const auto& part : school.props)
            add(part, false);
    }

    Fail clear(Pose p) const {
        if (!traversal::finite(p))
            return Fail::Blocked;
        const auto& b = school.building();
        const V q = b.local(p.p);
        if (school.oufang()) {
            if (!oufang::within(q, school.level, radius))
                return Fail::Blocked;
        } else if (school.mingde()) {
            if (!mingde::within(q, radius))
                return Fail::Blocked;
        } else if (std::abs(q.x) > school.innerW() - radius || std::abs(q.z) > school.innerD() - radius)
            return Fail::Blocked;
        if (school.library() && q.x < school.stairEnd() && (q.z < -school.hall || q.z > 7.19))
            return Fail::Blocked;
        if (!b.auditorium() && q.x < school.stairEnd() && q.z > school.start)
            return Fail::Blocked;
        if (p.h + 1.79 > school.base() + b.rise - 0.22)
            return Fail::Headroom;
        if (p.h + 0.046 < school.ground(q))
            return Fail::Blocked;
        for (const auto& wall : school.walls)
            if (wall.inside(q, radius))
                return Fail::Blocked;
        for (const auto& item : school.props)
            if (p.h + 0.039 < school.base() + item.height && item.inside(q, radius))
                return Fail::Blocked;
        for (const auto& c : school.chairs)
            if (c.person >= 0 && (q - c.p).size2() < 0.495 * 0.495)
                return Fail::Blocked;
        return Fail::None;
    }

    bool landing(const TraversalPath& path) const {
        const auto p = school.building().local(path.to.p);
        return school.canStand(p) && clear(path.to) == Fail::None &&
               std::abs(school.ground(p) - path.to.h) < 0.045;
    }

    void arrive(TraversalState&) const {}

    static bool step(TeachingPlan& school, Run& sim, double dt, const Commands& cmd) {
        auto& tr = sim.traversal;
        tr.frame(dt);
        if (!tr.active() && !tr.armed && !(cmd.jump && cmd.allowTraversal))
            return false;
        const bool eligible = school.between < 0 && school.seat < 0 && !sim.posture.active() &&
                              school.canStand(school.pos) && sim.driving < 0;
        if (!tr.active() && eligible) {
            sim.player = {school.building().world(school.pos), school.ground(school.pos), school.facing};
        }
        const V input = front(cmd.view) * cmd.throttle + right(cmd.view) * cmd.steer;
        const int count = std::max(1, int(std::ceil(dt * 120.0)));
        Commands keys = cmd;
        bool consumed = false;
        for (int i = 0; i < count; ++i) {
            if (!traversal::step(TraversalRoom{school}, sim, dt / count, keys, input, eligible))
                break;
            consumed = true;
            keys.jump = false;
            if (!tr.active() && !tr.armed)
                break;
        }
        if (!consumed)
            return false;
        school.pos = school.building().local(sim.player.p);
        school.smoothHeight = sim.player.h;
        school.facing = sim.player.ang;
        school.speed = 0.0;
        sim.walking = {};
        sim.motion = sim.lift = sim.impact = 0.0;
        sim.skytime = std::fmod(sim.skytime + dt * sim.clockRate, 1440.0);
        return true;
    }
};
