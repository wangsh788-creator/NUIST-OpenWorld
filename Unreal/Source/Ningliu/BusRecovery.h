#pragma once
#include "CampusBus.h"

namespace nl {
// Transient dispatcher. The six existing eastLoop save values remain unchanged.
// Ordinary traffic, braking and boarding are handled by CampusBus as before.
class BusRecovery {
public:
    using Event = CampusBus::Event;

    struct Result {
        int site = -1;
        Event event = Event::None;
        bool skipped = false;
    };

    static constexpr double offerAt = 2.5, dispatchAt = 15.0, nearbyAt = 25.0;

    void reset() { blocked_ = 0.0; }

    bool offered(const CampusBus& line) const {
        return line.state.aboard && stalled(line) && blocked_ + 1.0e-9 >= offerAt;
    }

    int secondsLeft() const { return std::max(0, int(std::ceil(dispatchAt - blocked_))); }

    // R returns only the rider. The timetable, parked vehicles, driving state,
    // metro pass, pins and fares do not change. Test another curb if occupied.
    int release(CampusBus& line, Run& sim) {
        if (!offered(line) || sim.driving >= 0)
            return -1;
        const int count = int(line.stops.size());
        const int previous =
            line.currentStop() >= 0 ? line.currentStop() : (line.nextStop() + count - 1) % count;
        for (int k = 0; k < count; ++k) {
            const int id = (previous + count - k) % count;
            Pose landing{};
            if (!findLanding(line, sim, id, landing))
                continue;
            V test = landing.p;
            if (line.vehicle().overlaps(test, landing.h, 0.40))
                continue;
            line.state.aboard = false;
            line.cancel();
            sim.place(landing.p, landing.ang, landing.h);
            return id;
        }
        return -1;
    }

    // Called once per played frame after E1 has advanced. Never pass the
    // queue fast-forward duration here. A real pause must not dispatch a bus.
    Result tick(CampusBus& line, Run& sim, double played) {
        if (!stalled(line)) {
            reset();
            return {};
        }
        if (!(played > 0.0) || !std::isfinite(played))
            return {};
        blocked_ = std::min(nearbyAt, blocked_ + std::min(0.25, played));
        // Give a nearby driver or pedestrian an extra ten seconds to move.
        // This grace period must not let an idle observer freeze the route.
        const bool close = !line.state.aboard && line.state.waiting < 0 &&
                           (sim.focus().p - line.pose().p).size2() < 14.0 * 14.0;
        const double delay = close ? nearbyAt : dispatchAt;
        if (blocked_ + 1.0e-9 < delay)
            return {};
        const auto saved = line.state;
        const int count = int(line.stops.size()), first = line.nextStop();
        for (int k = 0; k < count - 1; ++k) {
            const int id = (first + k) % count;
            Pose landing{};
            if (!findLanding(line, sim, id, landing))
                continue;
            const bool booked = saved.requested && skipped(saved.exitStop, first, k, count);
            const bool queue = saved.waiting >= 0 && skipped(saved.waiting, first, k, count);
            auto next = saved;
            next.phase = line.stops[id].arrival + 1.0;
            next.pace = 1.0;
            if (!line.restore(next))
                continue;
            if (!bayClear(line, sim)) {
                line.restore(saved);
                continue;
            }
            // A reserved stop was obstructed. Let the rider choose whether
            // to get off at this replacement stop; do not silently alight.
            if (booked || queue)
                line.cancel();
            const auto event = line.advance(0.0, sim.player, false, &sim);
            reset();
            return {id, queue ? Event::LeftQueue : event, booked || queue};
        }
        // No replacement vehicle can fit. Retain the old line, keep R
        // available, and retry periodically without a full scan every frame.
        line.restore(saved);
        blocked_ = delay - 4.0;
        return {};
    }

private:
    double blocked_ = 0.0;

    static bool stalled(const CampusBus& line) {
        // The clock can also stop in the last second of station dwell with
        // open doors. F still alights normally, and the route must recover.
        return line.ready() && line.nextStop() >= 0 && line.state.pace < 0.0001 &&
               std::abs(line.speed()) < 0.001;
    }

    static bool skipped(int selected, int first, int steps, int count) {
        return selected >= 0 && (selected + count - first) % count < steps;
    }

    static bool findLanding(CampusBus& line, const Run& sim, int id, Pose& landing) {
        const auto saved = line.state;
        CampusBusState test{};
        test.aboard = true;
        test.phase = line.stops[id].arrival + 1.0;
        if (!line.restore(test))
            return false;
        const bool ok = line.alight(landing, &sim);
        line.restore(saved);
        return ok && sim.city->paidSite(landing) < 0 && sim.city->inCampusAt(landing.p, landing.h) &&
               !sim.city->ground(landing.p, landing.h, 0.43).wet &&
               !sim.city->blocked(landing.p, landing.h, 0.34, 1.82);
    }

    static bool bayClear(const CampusBus& line, const Run& sim) {
        const auto& bus = line.vehicle();
        const auto f = front(bus.pose.ang), r = f.cw();
        const auto clear = [&](Pose p, double extent, double radius, double height) {
            if (p.h >= bus.pose.h + bus.height() || p.h + height <= bus.pose.h)
                return true;
            const V d = p.p - bus.pose.p, a = front(p.ang) * extent;
            // Project the entire other capsule on each bus axis. Reject even
            // corner cases where an actual segment would only just miss it.
            return std::abs(d.dot(f)) > bus.halfLength() + std::abs(a.dot(f)) + radius + 0.20 ||
                   std::abs(d.dot(r)) > bus.halfWidth() + std::abs(a.dot(r)) + radius + 0.20;
        };
        for (const auto& vehicle : sim.cars)
            if (!vehicle.sunk && !clear(vehicle.pose, vehicle.halfLength() - vehicle.halfWidth(),
                                        vehicle.halfWidth(), vehicle.height()))
                return false;
        return line.state.aboard || sim.driving >= 0 ||
               clear(sim.player, sim.posture.active() ? 0.82 : 0.0, sim.posture.active() ? 0.56 : 0.34, 1.82);
    }
};
} // namespace nl
