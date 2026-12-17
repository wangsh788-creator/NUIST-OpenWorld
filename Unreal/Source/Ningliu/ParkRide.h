#pragma once
#include "Pathfinder.h"

namespace nl {

// Construct one per navigator. Both legs use the same immutable City and
// Pathfinder as single-mode navigation. Distances are in planar metres.
struct ParkRide {
    int post = -1;
    Pose stop{};
    std::vector<V> ride, walk;
    double walkLength = 0, walkGap = 0;

    void reset() { *this = ParkRide{}; }

    // Pure pedestrian navigation after dismounting or leaving a station.
    static std::vector<V> walking(const City& city, const Pathfinder& nav, Pose from, Pose target) {
        if (!valid(from) || !valid(target))
            return {};
        auto direct = nav.path(from.p, target.p, false, from.h, target.h);
        if (!direct.empty())
            return direct;
        const auto down = station(city, nav, from, true);
        const auto up = station(city, nav, target, false);
        if (down.line.empty() && up.line.empty())
            return {};
        auto middle = pedestrian(nav, down.street, up, target);
        if (down.line.empty())
            return middle;
        if (middle.empty())
            return {};
        middle.insert(middle.begin(), down.line.begin(), down.line.end() - 1);
        return middle;
    }

    bool plan(const City& city, const Pathfinder& nav, Pose from, Pose target, bool shuttle,
              bool force = false) {
        if (!valid(from) || !valid(target))
            return fail();
        const Floor start = city.ground(from.p, from.h, 0.43);
        const Floor finish = city.ground(target.p, target.h, 0.43);
        if (start.wet || (start.tunnel >= 0 && city.cuts[start.tunnel].stairs()) ||
            (start.platform && start.h > 0.18) || std::abs(start.h - from.h) > 0.55 ||
            !city.inCampusAt(from.p, start.h) || (!finish.wet && std::abs(finish.h - target.h) > 0.55) ||
            city.inCampusAt(target.p, finish.h))
            return fail();
        from.h = start.h;
        target.h = finish.h;
        if (!force && map_ == &city && nav_ == &nav && shuttle_ == shuttle && same(goal_, target) &&
            post >= 0 && !walk.empty() && nearRoute(from.p)) {
            if (!ride.empty() && same(origin_, from))
                return true;
            // Moving along a route should not keep changing the exit. Only the
            // approach to the stop changes, including when a ramp changes grade.
            auto next = drive(city, nav, from, stop, shuttle);
            if (!next.empty()) {
                ride = std::move(next);
                origin_ = from;
                return true;
            }
        }
        reset();
        const auto up = station(city, nav, target, false);
        // Weight walking metres more heavily. Straight-line distances bound
        // each leg from below, so a distant but reachable gate is never lost
        // just because the two or three closest gates have no vehicle access.
        constexpr double walkingWeight = 2.5;

        struct Choice {
            int index;
            Pose at;
            double direct, bound;
        };

        std::vector<Choice> choices;
        for (int i = 0; i < int(city.guards.size()); ++i) {
            const GuardPost& gate = city.guards[i];
            if (gate.internal())
                continue;
            const auto offer = [&](Pose at) {
                const double direct = (from.p - at.p).len();
                choices.push_back({i, at, direct, direct + walkingWeight * (target.p - at.p).len()});
            };
            if (shuttle) {
                busStops(city, gate, offer);
            } else {
                const Floor bay = city.ground(gate.bay);
                if (!bay.wet && city.inCampusAt(gate.bay, bay.h))
                    offer({gate.bay, bay.h, gate.out.yaw()});
            }
        }
        std::sort(choices.begin(), choices.end(),
                  [](const Choice& a, const Choice& b) { return a.bound < b.bound; });
        double best = std::numeric_limits<double>::infinity();
        for (auto& c : choices) {
            if (c.bound >= best)
                break;
            auto second = pedestrian(nav, c.at, up, target);
            if (second.empty())
                continue;
            // A map pin in a building or pond has a reachable approach only.
            // Keep Pathfinder's actual endpoint. Never draw through the wall.
            const double gap = (second.back() - target.p).len();
            if (gap > 70.0 || city.inCampusAt(second.back(), target.h))
                continue;
            const double metres = Pathfinder::length(second);
            const double footCost = walkingWeight * (metres + gap * 2.0);
            if (c.direct + footCost >= best)
                continue;
            auto first = drive(city, nav, from, c.at, shuttle);
            if (first.empty())
                continue;
            const double score = Pathfinder::length(first) + footCost;
            if (score >= best)
                continue;
            best = score;
            post = c.index;
            stop = c.at;
            ride = std::move(first);
            walk = std::move(second);
            walkLength = metres;
            walkGap = gap;
        }
        if (post < 0)
            return false;
        map_ = &city;
        nav_ = &nav;
        corridor_ = ride;
        origin_ = from;
        goal_ = target;
        shuttle_ = shuttle;
        return true;
    }

private:
    // Nearby street connectors can miss a ramp. Use its surveyed entrance
    // and a height-aware ascent/descent. Both parts must meet exactly.
    struct StationLeg {
        Pose street;
        std::vector<V> line;
    };

    static StationLeg station(const City& city, const Pathfinder& nav, Pose end, bool down) {
        if (end.h > 0.55 && city.ground(end.p, end.h, 0.43).platform) {
            for (const auto& ramp : city.paths) {
                if (ramp.empty() || (end.p - ramp.front().p).size2() > 62.0 * 62.0)
                    continue;
                const Pose street = ramp.back(), a = down ? end : street, b = down ? street : end;
                auto leg = nav.path(a.p, b.p, false, a.h, b.h);
                if (!leg.empty() && (leg.back() - b.p).size2() < 1.0e-8)
                    return {street, std::move(leg)};
            }
        }
        return {end, {}};
    }

    static std::vector<V> pedestrian(const Pathfinder& nav, Pose from, const StationLeg& up, Pose target) {
        auto leg = nav.path(from.p, up.street.p, false, from.h, up.street.h);
        if (up.line.empty())
            return leg;
        if (leg.empty() || (leg.back() - up.street.p).size2() >= 1.0e-8)
            return nav.path(from.p, target.p, false, from.h, target.h);
        leg.insert(leg.end(), up.line.begin() + 1, up.line.end());
        return leg;
    }

    const City* map_ = nullptr;
    const Pathfinder* nav_ = nullptr;
    Pose origin_{}, goal_{};
    // Keep the first route as a reference. Replacing it on every refresh
    // would miss gradual deviations consisting of several small movements.
    std::vector<V> corridor_;
    bool shuttle_ = false;

    bool fail() {
        reset();
        return false;
    }

    static bool valid(Pose p) {
        return std::abs(p.p.x) < 1.0e7 && std::abs(p.p.z) < 1.0e7 && std::isfinite(p.h);
    }

    static bool same(Pose a, Pose b) { return (a.p - b.p).size2() < 1.0e-8 && std::abs(a.h - b.h) < 1.0e-4; }

    bool nearRoute(V p) const {
        constexpr double limit = 24.0 * 24.0;
        if (!corridor_.empty() && (corridor_.front() - p).size2() < limit)
            return true;
        for (size_t i = 1; i < corridor_.size(); ++i) {
            const V d = corridor_[i] - corridor_[i - 1], v = p - corridor_[i - 1];
            if (d.size2() > 1.0e-8 && (v - d * clamp(v.dot(d) / d.size2(), 0.0, 1.0)).size2() < limit)
                return true;
        }
        return false;
    }

    static std::vector<V> drive(const City& city, const Pathfinder& nav, Pose from, Pose& at, bool shuttle) {
        auto leg = nav.path(from.p, at.p, true, from.h, at.h, shuttle, !shuttle);
        // Approaching a marker is fine on foot. A vehicle must reach its stop.
        if (leg.empty() || (leg.back() - at.p).size2() > 1.0e-8)
            return {};
        const V last = leg.size() > 1 ? leg.back() - leg[leg.size() - 2] : V{};
        const double yaw = last.size2() > 1.0e-8 ? last.yaw() : at.ang;
        if (shuttle && !room(city, at.p, yaw, at.h))
            return {};
        at.ang = yaw;
        return leg;
    }

    static bool room(const City& city, V p, double yaw, double h) {
        if (!city.busFits(p, yaw, h))
            return false;
        for (double offset : {-1.92, -0.96, 0.0, 0.96, 1.92}) {
            const V q = p + front(yaw) * offset;
            if (city.ground(q, h).wet || city.blocked(q, h, 1.10, 2.81))
                return false;
        }
        // Check at least one static door position using the first pair
        // tried by Run::interact. Parked vehicles can still move at runtime.
        for (double side : {-1.72, 1.72}) {
            const V door = p + right(yaw) * side + front(yaw) * 0.28;
            const Floor f = city.ground(door, h, 0.81);
            if (!f.wet && std::abs(f.h - h) < 0.43 && !city.blocked(door, f.h, 0.34, 1.76) &&
                !city.fenceBetween(p, door, h))
                return true;
        }
        return false;
    }

    template <class Offer> static void busStops(const City& city, const GuardPost& gate, Offer offer) {
        // The small blue bays fit scooters. Project onto the nearest motor
        // lanes instead, keeping a full bus width and length inside campus.
        std::vector<Pose> nearby;
        for (const auto& lane : city.lanes) {
            if (lane.width < 3.4)
                continue;
            const V d = lane.b - lane.a;
            if (d.size2() < 0.01)
                continue;
            const V p = lane.a + d * clamp((gate.bay - lane.a).dot(d) / d.size2(), 0.0, 1.0);
            if ((p - gate.bay).size2() > 32.0 * 32.0 || gate.depth(p) > -4.0 || gate.inBay(p))
                continue;
            const auto& kind = city.roads[lane.road].kind;
            if (kind == "footway" || kind == "pedestrian" || kind == "steps" || kind == "path" ||
                kind == "cycleway")
                continue;
            const Floor f = city.ground(p);
            if (f.wet || f.platform || f.tunnel >= 0 || !room(city, p, d.yaw(), f.h))
                continue;
            nearby.push_back({p, f.h, d.yaw()});
        }
        std::sort(nearby.begin(), nearby.end(),
                  [&](Pose a, Pose b) { return (a.p - gate.bay).size2() < (b.p - gate.bay).size2(); });
        if (nearby.empty())
            return;
        offer(nearby.front());
        for (const Pose& at : nearby) {
            if ((at.p - nearby.front().p).size2() > 6.0 * 6.0) {
                offer(at);
                break;
            }
        }
    }
};

} // namespace nl
