#pragma once
#include "CampusSim.h"

// Shared, deterministic route planner. World and room adapters provide the
// geometry. Survey, playback and retreat all sample the same continuous path.
namespace nl::traversal {
struct Probe {
    Pose at, anchor;
    V dir;
    double first = 1.0e8, last = 0.0, high = 0.0;
    bool support = false;
    double approach = 1.0, departure = 1.0;
    double lipYaw = 0.0; // Visual orientation only, independent of the sweep.
    TraversalCrossing gate{};

    V local(V p) const {
        const V q = p - at.p;
        return {q.dot(dir.cw()), q.dot(dir)};
    }

    void offer(double a, double b, double bottom, double top, bool stand = false,
               TraversalCrossing crossing = {}, double entryCos = 1.0, double exitCos = 1.0,
               double normal = 0.0) {
        if (!(b >= a && a >= 0.11 && a <= 1.55 && top > anchor.h + 0.228 && bottom < anchor.h + 1.04))
            return;
        if (a > first + 0.014 || (a >= first - 0.014 && high >= top))
            return;
        first = a;
        last = b;
        high = top;
        support = stand;
        gate = crossing;
        lipYaw = clamp(normal, -1.15, 1.15);
        // At an oblique approach the disc touches the obstacle earlier and
        // clears it later than the centre line by radius / cos(angle).
        approach = std::max(0.41, entryCos);
        departure = std::max(0.41, exitCos);
    }

    // Clip a centre ray against the polygon. Use the first continuous run
    // of a concave outline. The full body width is checked in the sweep.
    template <class Ring> void polygon(const Ring& ring, double bottom, double top, bool stand = false) {
        if (ring.size() < 3 || top < anchor.h + 0.228 || bottom > anchor.h + 1.04)
            return;
        double a = 1.0e9, b = 1.0e9, entryCos = 1.0, exitCos = 1.0, normal = 0.0;
        V lastPoint = local(ring.back());
        for (V point : ring) {
            const V next = local(point);
            if ((lastPoint.x < 0.0) != (next.x < 0.0)) {
                const double t = lastPoint.x / (lastPoint.x - next.x);
                const double hit = mix(lastPoint.z, next.z, t);
                const double side = std::abs((next - lastPoint).unit().x);
                if (hit >= 0.0 && hit < a) {
                    b = a;
                    exitCos = entryCos;
                    a = hit;
                    entryCos = side;
                    normal = std::atan(-(next.z - lastPoint.z) / (next.x - lastPoint.x));
                } else if (hit >= 0.0 && hit < b) {
                    b = hit;
                    exitCos = side;
                }
            }
            lastPoint = next;
        }
        if (b < 1.0e8)
            offer(a, b, bottom, top, stand, {}, entryCos, exitCos, normal);
    }

    void capsule(V start, V end, double pad, double low, double top) {
        const V a = local(start), b = local(end);
        double entry = 1.0e8, exit = -1.0e8;
        auto extend = [&](double d) {
            entry = std::min(entry, d);
            exit = std::max(exit, d);
        };
        for (V p : {a, b})
            if (std::abs(p.x) <= pad) {
                const double dz = std::sqrt(std::max(0.0, pad * pad - p.x * p.x));
                extend(p.z - dz);
                extend(p.z + dz);
            }
        const V normal = (b - a).unit().cw();
        if (std::abs(a.x - b.x) > 1.0e-9)
            for (double sign : {-1.0, 1.0}) {
                const V offset = normal * (sign * pad);
                const double t = (a.x + offset.x) / (a.x - b.x);
                if (t >= 0.0 && t <= 1.0)
                    extend(mix(a.z, b.z, t) + offset.z);
            }
        const double side = std::abs(normal.z);
        offer(entry, exit, low, top, false, {}, side, side,
              side > 0.001 ? std::atan(normal.x / normal.z) : 0.0);
    }
};

inline bool finite(Pose p) {
    return std::isfinite(p.p.x) && std::isfinite(p.p.z) && std::isfinite(p.h) && std::isfinite(p.ang);
}

inline TraversalPath makePath(const Probe& hit, double distance, Floor dest, double radius, bool onto,
                              bool indoor) {
    TraversalPath path;
    const double rise = hit.high - hit.anchor.h;
    path.kind = rise <= TraversalState::shortRise ? TraversalKind::Vault : TraversalKind::Climb;
    path.indoor = indoor;
    path.onto = onto;
    path.wet = dest.wet;
    path.gate = hit.gate;
    path.anchor = hit.anchor;
    path.from = hit.at;
    const double yaw = hit.dir.yaw();
    path.top = {hit.at.p + hit.dir * hit.first, hit.high, yaw};
    path.topLength = hit.last - hit.first;
    // Plant along the actual lip. The approach elbow is now above the
    // support even when the walking direction is oblique to a long wall.
    const double gripYaw = turn(yaw + hit.lipYaw);
    const auto along = right(gripYaw);
    const double slide =
        mix(hit.first, std::min(hit.first, radius / hit.approach + 0.015), 0.51) * hit.dir.dot(along);
    path.grip = {path.top.p - along * slide +
                     front(gripYaw) * std::min(0.113 - 0.077 * ease((std::abs(hit.lipYaw) - 0.18) / 0.72),
                                               path.topLength * 0.39 * hit.approach),
                 hit.high, gripYaw};
    path.to = {hit.at.p + hit.dir * distance, dest.h, yaw};
    path.before = std::max(0.0, hit.first - radius / hit.approach - 0.021);
    path.after = onto ? distance - 0.054 : std::min(distance, hit.last + radius / hit.departure + 0.021);
    path.distance = distance;
    path.crest = std::max(hit.high, dest.h) + 0.061;
    const bool high = path.kind == TraversalKind::Climb;
    path.riseTime = (high ? 0.448 : 0.185) + 0.104 * std::max(0.0, path.crest - path.from.h);
    path.crossTime = std::max(0.218, (path.after - path.before) / (high ? 2.73 : 3.46));
    path.duration = path.riseTime + path.crossTime + std::sqrt(2.0 * (path.crest - dest.h) / 13.8);
    return path;
}

// Preflight and runtime use the same spatial resolution. Even if the outer
// frame is 250 ms, the fastest segment advances at most a few centimetres
// between checks. Contact with a moving actor causes a checked retreat.
template <class Context>
TraversalFailure sweep(const Context& ctx, const TraversalPath& path, double a, double b) {
    const int n = std::max(1, int(std::ceil(std::abs(b - a) * 180.0)));
    for (int i = 1; i <= n; ++i) {
        const Pose p = path.sample(mix(a, b, double(i) / n));
        const auto fail = ctx.clear(p);
        if (fail != TraversalFailure::None)
            return fail;
    }
    return TraversalFailure::None;
}

template <class Context>
TraversalFailure plan(const Context& ctx, Pose source, Pose anchor, V dir, TraversalPath& result) {
    using Fail = TraversalFailure;
    if (!finite(source) || !finite(anchor) || !std::isfinite(dir.size2()) || dir.size2() < 0.01)
        return Fail::None;
    Probe hit{source, anchor, dir.unit()};
    ctx.scan(hit);
    if (hit.first > 1.56)
        return Fail::None; // Unobstructed jump.
    if (hit.high > anchor.h + TraversalState::maxRise)
        return Fail::TooHigh;
    if (hit.first > 1.09)
        return Fail::TooFar;
    if (ctx.clear(source) != Fail::None)
        return Fail::Headroom;
    const double width = hit.last - hit.first;
    // A wall top is a destination only when it offers actual support for
    // the entire foot placement. Never perch on a rail, log or room prop.
    const bool onto = hit.support && width > 1.37;
    if (!onto && width > 1.37)
        return Fail::Landing;
    const double edge = onto ? hit.first : hit.last;
    const auto r = ctx.radius;
    const double padding = r / (onto ? hit.approach : hit.departure);
    Fail reason = Fail::Landing;
    for (double offset : {0.553, 0.43, 0.347, 0.30, 0.279, 0.664}) {
        if (offset < padding + 0.019 || (!onto && hit.last + offset > 2.86))
            continue;
        const double distance = edge + offset;
        const V at = source.p + hit.dir * distance;
        const auto dest = ctx.floor(at, onto ? hit.high : anchor.h);
        if (!std::isfinite(dest.h) || dest.h > hit.high + 0.036 ||
            (onto && (dest.wet || std::abs(dest.h - hit.high) > 0.128)) ||
            (!onto && !dest.wet && dest.h < anchor.h - 1.26) || (dest.wet && dest.h < anchor.h - 1.78))
            continue;
        auto trial = makePath(hit, distance, dest, r, onto, ctx.indoor);
        if (!ctx.landing(trial))
            continue;
        const auto fail = sweep(ctx, trial, 0.0, trial.duration);
        if (fail == Fail::None) {
            result = trial;
            return Fail::None;
        }
        reason = fail;
        // Every projection shares the same approach and lip.
        if (fail == Fail::Headroom)
            break;
    }
    return reason;
}

template <class Context>
bool step(const Context& ctx, Run& sim, double dt, const Commands& cmd, V direction, bool eligible) {
    auto& state = sim.traversal;
    using Fail = TraversalFailure;
    using Phase = TraversalPhase;
    if (!state.active()) {
        if (!eligible || !cmd.allowTraversal) {
            state.armed = false;
            return false;
        }
        TraversalPath path;
        if (state.armed) {
            if (!cmd.jumpHeld || sim.inWater) {
                state.armed = false;
                state.withdraw = sim.inWater ? 0.0 : std::min(state.held, state.hold);
                return false;
            }
            state.held += dt;
            if (state.held + 1.0e-9 < TraversalState::hold)
                return ctx.indoor;
            state.armed = false;
            const auto failure = plan(ctx, sim.player, state.anchor, state.approach, path);
            if (path.kind == TraversalKind::None) {
                state.withdraw = state.hold;
                state.warn(failure);
                return false;
            }
        } else {
            if (!cmd.jump || !sim.onFloor || sim.inWater || direction.size2() < 0.0144)
                return false;
            state.failure = Fail::None;
            state.notice = 0.0;
            const auto failure = plan(ctx, sim.player, sim.player, direction, path);
            state.entrySpeed = sim.motion;
            state.cushion = state.withdraw = 0.0;
            if (path.kind == TraversalKind::None) {
                state.warn(failure);
                // Consuming jump here prevents the normal impulse from
                // forcing an upright player through a low overhead slab.
                if (failure == Fail::Headroom || failure == Fail::Blocked || failure == Fail::Landing) {
                    sim.walking = {};
                    sim.motion = 0.0;
                    return true;
                }
                return false;
            }
            if (path.kind == TraversalKind::Climb) {
                if (!cmd.jumpHeld)
                    return false;
                // Retain the proposed hand plant while the physical jump
                // gathers height. Revalidate the path when the hands grab.
                static_cast<TraversalPath&>(state) = path;
                state.elapsed = state.u = 0.0;
                state.armed = true;
                state.held = dt;
                state.approach = direction.unit();
                state.anchor = sim.player;
                return ctx.indoor; // Outside, the normal jump starts immediately.
            }
        }
        state.begin(path);
    }

    const bool retreat = state.phase == Phase::Retreat;
    const double next = clamp(state.elapsed + (retreat ? -dt : dt), 0.0, state.duration);
    Fail failure = sweep(ctx, state, state.elapsed, next);
    if (!retreat && failure == Fail::None && !ctx.landing(state))
        failure = Fail::Landing;
    if (failure != Fail::None) {
        state.phase = Phase::Retreat;
        state.warn(failure);
        sim.walking = {};
        sim.motion = sim.lift = 0.0;
        return true;
    }
    const Pose was = sim.player;
    state.elapsed = next;
    state.u = next / state.duration;
    sim.player = state.sample(next);
    sim.metres += (sim.player.p - was.p).len();
    sim.walking = {};
    sim.motion = sim.lift = 0.0;
    sim.onFloor = false;
    if (retreat) {
        if (next <= 0.0) {
            state.phase = Phase::Idle;
            state.withdraw = state.kind == TraversalKind::Climb ? state.hold : 0.0;
            sim.onFloor = std::abs(state.from.h - state.anchor.h) < 0.025;
        }
        return true;
    }
    state.phase = next < state.riseTime * 0.46              ? Phase::Reach
                  : next < state.riseTime                   ? Phase::Pull
                  : next < state.riseTime + state.crossTime ? Phase::Cross
                                                            : Phase::Drop;
    if (next >= state.duration) {
        state.landed = true;
        state.phase = Phase::Idle;
        state.cushion = state.wet ? 0.0 : 0.185;
        sim.onFloor = true;
        sim.inWater = state.wet;
        sim.enteredWater |= state.wet;
        if (!state.wet)
            sim.standingAnchor = state.to;
        ctx.arrive(state);
    }
    return true;
}
} // namespace nl::traversal
