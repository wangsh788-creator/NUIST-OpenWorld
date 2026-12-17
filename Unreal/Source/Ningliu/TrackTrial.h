#pragma once
#include "CampusSim.h"

namespace nl {

// The middle-campus oval. Coordinates follow the field markings: positive
// u points right and positive v points towards the southern bend.
struct TrackTrial {
    enum class Event {
        None,
        Direction,
        Split,
        Finish,
        LeftTrack,
        Teleport,
        Reverse,
        Interrupted,
        Cancel
    };
    static constexpr V origin{-2514.71, 644.74};
    static constexpr double yaw = -0.133, half = 42.195, inner = 36.5, width = 1.22, outer = inner + 8 * width;
    static constexpr double straight = 2.0 * half, reference = inner + 0.30, bend = halfTurn * reference;
    // Project all lanes onto the same closed course. This is a progress
    // coordinate, not a claim that every lane covers the same distance.
    static constexpr double length = 2.0 * (straight + bend);

    struct Sample {
        double along = 0, radius = 0;
    };

    static V local(V p) {
        const V u = right(yaw), d = p - origin;
        return {d.dot(u), d.dot(u.cw())};
    }

    static V world(V p) {
        const V u = right(yaw);
        return origin + u * p.x + u.cw() * p.z;
    }

    static Sample locate(V p) {
        const V q = local(p);
        if (q.z > half) {
            const V d = q - V{0, half};
            return {straight + reference * std::atan2(d.z, d.x), d.len()};
        }
        if (q.z < -half) {
            const V d = q - V{0, -half};
            return {2.0 * straight + bend + reference * std::atan2(-d.z, -d.x), d.len()};
        }
        return {q.x >= 0.0 ? q.z + half : straight + bend + half - q.z, std::abs(q.x)};
    }

    // Along zero is the northeast tangent. Positive travel is clockwise.
    static Pose at(double along, double radius = reference) {
        double s = std::fmod(along, length);
        if (s < 0.0)
            s += length;
        V q, axis;
        if (s < straight) {
            q = {radius, s - half};
            axis = {0.0, 1.0};
        } else if (s < straight + bend) {
            const double a = (s - straight) / reference;
            const V normal{std::cos(a), std::sin(a)};
            q = V{0, half} + normal * radius;
            axis = normal.cw();
        } else if (s < 2.0 * straight + bend) {
            q = {-radius, half - (s - straight - bend)};
            axis = {0.0, -1.0};
        } else {
            const double a = (s - 2.0 * straight - bend) / reference;
            const V normal{-std::cos(a), -std::sin(a)};
            q = V{0, -half} + normal * radius;
            axis = normal.cw();
        }
        return {world(q), 0.126, turn(axis.yaw() + yaw)};
    }

    static bool onTrack(Pose p) {
        return finite(p) && std::abs(p.h - 0.126) < 0.25 && inLanes(locate(p.p).radius);
    }

    int direction = 0, completed = 0;
    double elapsed = 0, progress = 0, best = 0;
    std::array<double, 4> splits{};
    bool record = false;
    Event last = Event::None;
    double displayLeft = 0.0;

    bool active() const { return running_; }

    bool restoreBest(double seconds) {
        if (!std::isfinite(seconds) || seconds < 0.0 || (seconds > 0.0 && seconds < minimumLap))
            return false;
        best = seconds;
        return true;
    }

    bool start(Pose player) {
        if (running_ || !onTrack(player))
            return false;
        const double previousBest = best;
        *this = TrackTrial{};
        restoreBest(previousBest);
        running_ = true;
        previous_ = player;
        lastAlong_ = locate(player.p).along;
        return true;
    }

    Pose startLine(double radius = reference) const { return at(lastAlong_ - net_, radius); }

    Event cancel() { return running_ ? stop(Event::Cancel) : Event::None; }

    Event tick(Pose player, double dt, bool paused = false, bool onFoot = true, bool teleported = false) {
        if (!running_) {
            if (!paused && std::isfinite(dt) && dt > 0.0)
                displayLeft = std::max(0.0, displayLeft - dt);
            return Event::None;
        }
        if (teleported || !finite(player))
            return stop(Event::Teleport);
        if (!onFoot || !std::isfinite(dt) || dt < 0.0)
            return stop(Event::Interrupted);
        const double chord = (player.p - previous_.p).len();
        const double dz = std::abs(player.h - previous_.h);
        // Keep the last unpaused anchor. Multiple tiny position changes
        // in a menu can never accumulate free progress.
        if (paused || dt == 0.0) {
            if (chord > 0.04 || dz > 0.04)
                return stop(Event::Teleport);
            return Event::None;
        }
        const Sample sample = locate(player.p);
        if (!inLanes(sample.radius) || player.h < -0.085 || player.h > 1.34)
            return stop(Event::LeftTrack);
        // Movement.cpp tops out at 9.2 m/s even in free exploration. Check
        // both one-frame discontinuities and sustained speed. Long stationary
        // frames still count as played time, never as extra travel credit.
        if (chord > std::min(2.55, 9.52 * dt + 0.004) || dz > 7.3 * dt + 0.087)
            return stop(Event::Teleport);
        excess_ = std::max(0.0, excess_ + chord - 9.24 * dt);
        if (excess_ > 0.063)
            return stop(Event::Teleport);
        if (chord > 0.4) {
            const double middle = locate((player.p + previous_.p) * 0.5).radius;
            // An honest 2.55 m chord on the innermost arc sags by 2.3 cm.
            if (middle < inner - 0.024)
                return stop(Event::LeftTrack);
        }
        const double delta = std::remainder(sample.along - lastAlong_, length);
        const double before = net_;
        net_ += delta;
        previous_ = player;
        lastAlong_ = sample.along;
        elapsed += dt;
        Event event = Event::None;
        if (direction == 0) {
            if (std::abs(net_) < 0.045)
                return Event::None;
            direction = net_ > 0.0 ? 1 : -1;
            event = Event::Direction;
        }
        const double course = net_ * direction;
        furthest_ = std::max(furthest_, course);
        if (furthest_ - course > 0.85)
            return stop(Event::Reverse);
        progress = clamp(course / length, 0.0, 1.0);
        const double gate = (completed + 1) * length * 0.25;
        if (course >= gate - 1.0e-7 && delta * direction > 0.0) {
            // Interpolate the crossing, so a 24 Hz client and a 144 Hz
            // client record the same split when both follow the same path.
            const double ratio = clamp((gate - before * direction) / (delta * direction), 0.0, 1.0);
            const double crossing = elapsed - (1.0 - ratio) * dt;
            if (completed == 3 && crossing < minimumLap)
                return stop(Event::Teleport);
            splits[completed++] = crossing - lastSplit_;
            lastSplit_ = crossing;
            if (completed == 4) {
                progress = 1.0;
                elapsed = crossing;
                record = best <= 0.0 || elapsed < best - 1.0e-6;
                if (record)
                    best = elapsed;
                return stop(Event::Finish);
            }
            event = Event::Split;
        }
        if (event != Event::None)
            last = event;
        return event;
    }

private:
    static constexpr double minimumLap = (2.0 * straight + tau * inner) / 9.25;

    static bool finite(Pose p) { return std::isfinite(p.p.x) && std::isfinite(p.p.z) && std::isfinite(p.h); }

    static bool inLanes(double r) { return r >= inner - 1.0e-6 && r <= outer + 1.0e-6; }

    bool running_ = false;
    Pose previous_{};
    double lastAlong_ = 0.0, net_ = 0.0, furthest_ = 0.0, lastSplit_ = 0.0, excess_ = 0.0;

    Event stop(Event event) {
        running_ = false;
        displayLeft = event == Event::Finish ? 7.5 : event == Event::Cancel ? 1.5 : 3.2;
        last = event;
        return event;
    }
};

} // namespace nl
