#pragma once
#include "CampusAction.h"

namespace nl {
// A response is tied to a place and a floor. Walking, riding or flying away
// never moves that location. Simulated time advances only during gameplay.
struct Arrival {
    Pose site{}, officer{};
    int building = -1, floor = 0;
    bool police = false;
    std::vector<Pose> path;
    double arrivalView = 0.0;
    bool hasView = false;
    double age = 0.0, duration = 0.0, length = 0.0, step = 0.0, pace = 0.0;
    static constexpr double linger = 12.0;

    bool here() const { return age >= duration; }

    bool expired() const { return age >= duration + linger; }

    double remaining() const { return std::max(0.0, duration - age); }

    bool sameFloor(const TeachingPlan& room) const {
        return building == room.site && (building < 0 || floor == room.level);
    }

    void sample(double t) {
        age = clamp(t, 0.0, duration + linger);
        if (path.empty())
            return;
        // Constant cruise speed between smooth 12% acceleration and
        // deceleration ramps. Integrate against absolute time for deterministic
        // poses on reload and at low frame rates.
        constexpr double ramp = 0.12;
        const double u = clamp(age / duration, 0.0, 1.0);
        const double v = std::min(u, 1.0 - u);
        const double segment = (v < ramp ? v * v / (2.0 * ramp) : v - ramp * 0.5) / (1.0 - ramp);
        const double part = u < 0.5 ? segment : 1.0 - segment;
        const double s = part * double(path.size() - 1);
        const auto i = std::min(size_t(s), path.size() - 1);
        const auto& a = path[i];
        const auto& b = path[std::min(i + 1, path.size() - 1)];
        const double blend = s - double(i);
        officer = {a.p + (b.p - a.p) * blend, mix(a.h, b.h, blend), a.ang};
        officer.ang = turn(a.ang + turn((site.p - officer.p).yaw() - a.ang) * ease((u - 0.84) / 0.16));
        step = turn(length * part * 3.01);
        pace = length / (duration * (1.0 - ramp)) * clamp(v / ramp, 0.0, 1.0);
    }

    void plot(const Run& sim, const TeachingPlan& room, const Action& contacts, double bearing) {
        const bool indoor = room.active();
        const V player = sim.player.p;
        building = room.site;
        floor = room.level;
        // Search for a walkable strip leading to the actual incident. Use
        // precisely the same metre-space wall and furniture tests as walking.
        auto walkable = [&](V q, double prev, double& h) {
            if (indoor) {
                const V local = room.building().local(q);
                if (!room.canStand(local))
                    return false;
                h = room.ground(local);
            } else {
                const auto g = sim.city->ground(q, prev, 0.37);
                if (g.wet || sim.city->blocked(q, g.h, 0.257, 1.76))
                    return false;
                h = g.h;
                for (const auto& car : sim.cars)
                    if (!car.sunk && (car.pose.p - q).size2() < 61.0 && car.overlaps(q, h, 0.277))
                        return false;
            }
            if (std::abs(h - prev) > 0.36)
                return false;
            if ((q - player).size2() < 0.62 * 0.62 || (q - site.p).size2() < 0.61 * 0.61)
                return false;
            for (const auto& other : contacts.people)
                if (std::abs(h - other.at.h) < 1.45 && (q - other.at.p).size2() < 0.505 * 0.505)
                    return false;
            return true;
        };
        std::vector<Pose> trial;
        trial.reserve(112);
        double best = -1.0e9;
        const V face = front(bearing);
        const double limit = indoor ? 7.8 : 16.65;
        const V mid = player + (site.p - player) * 0.48;
        // Sample several distances so an aisle beside a desk can win over
        // a line through a desk. Prefer a visible approach at an angle.
        for (int n = 0; n < 48; ++n) {
            const double angle = bearing + tau * n / 48.0;
            const V d = front(angle);
            double h = sim.player.h;
            trial.clear();
            for (double r = 0.78; r <= limit; r += 0.16) {
                V q = mid + d * r;
                if (!walkable(q, h, h)) {
                    if (!trial.empty() || r > 1.75)
                        break;
                    continue;
                }
                if (indoor) {
                    const auto b = room.building().local(q);
                    if (trial.empty()) {
                        if (room.sight(room.pos, b, sim.player.h + 1.42, h + 1.42) < 0.98)
                            continue;
                    } else {
                        // Cover corners between accepted points. A diagonal
                        // can just graze a desk despite two clear endpoints.
                        const auto a = room.building().local(trial.back().p);
                        const auto center = (a + b) * 0.5;
                        const V half{std::abs(a.x - b.x) * 0.5 + TeachingPlan::radius,
                                     std::abs(a.z - b.z) * 0.5 + TeachingPlan::radius};
                        auto touches = [&](const PlanBox& box) {
                            return std::abs(box.center.x - center.x) < half.x + box.half.x &&
                                   std::abs(box.center.z - center.z) < half.z + box.half.z;
                        };
                        if (std::any_of(room.walls.begin(), room.walls.end(), touches) ||
                            std::any_of(room.props.begin(), room.props.end(), touches))
                            break;
                    }
                }
                trial.push_back({q, h, turn(angle + halfTurn)});
            }
            if (trial.empty())
                continue;
            const double metres = (trial.front().p - trial.back().p).len();
            const double align = face.dot(d);
            const double merit = std::min(10.0, metres) + 3.8 * align - 3.0 * std::abs(align - 0.69) -
                                 1.27 * (trial.front().p - mid).len() + (metres > 1.3 ? 3.0 : 0.0);
            if (merit > best) {
                best = merit;
                path.assign(trial.rbegin(), trial.rend());
                length = metres;
            }
        }
        // A cul-de-sac may admit one standing person but no straight run.
        // Select the closest reachable floor spot, never an adjacent storey.
        if (path.empty()) {
            for (int i = 1; i <= 12 && path.empty(); ++i)
                for (int j = 0; j < 64; ++j) {
                    auto q = player + front(bearing + tau * j / 64.0) * (0.58 + i * 0.17);
                    double h = sim.player.h;
                    if (!walkable(q, h, h))
                        continue;
                    if (indoor &&
                        room.sight(room.pos, room.building().local(q), sim.player.h + 1.4, h + 1.4) < 0.98)
                        continue;
                    if (!indoor && sim.city->cameraFraction({player, sim.player.h + 1.4, 0.0},
                                                            {q, h + 1.4, 0.0}, 0.09) < 0.98)
                        continue;
                    path.push_back({q, h, (site.p - q).yaw()});
                    break;
                }
            if (path.empty())
                path.push_back({player, sim.player.h, (site.p - player).yaw()});
        }
        duration = clamp(length / (indoor ? 2.36 : 3.09), 0.72, 6.65);
        sample(0.0);
    }
};

struct CampusResponse {
    std::vector<Arrival> calls;

    void clear() { calls.clear(); }

    const Arrival* last() const { return calls.empty() ? nullptr : &calls.back(); }

    // A series of contacts at the same scene cannot reset the arrival clock.
    bool attend(const Run& sim, const TeachingPlan& room, const Action& contacts, const Contact& witness,
                bool police, double bearing) {
        if (witness.role == Role::None || witness.role == Role::Partner)
            return false;
        for (auto& a : calls)
            if (a.sameFloor(room) && a.police == police && std::abs(a.site.h - witness.at.h) < 1.6 &&
                (a.site.p - witness.at.p).size2() < 3.8 * 3.8) {
                if (a.here())
                    a.age = std::min(a.age, a.duration + 2.0);
                return false;
            }
        auto& a = calls.emplace_back();
        a.site = witness.at;
        a.police = police;
        a.plot(sim, room, contacts, bearing);
        return true;
    }

    bool tick(double dt) {
        bool arrived = false;
        for (auto& a : calls) {
            const bool enRoute = !a.here();
            a.sample(a.age + std::max(0.0, dt));
            arrived |= enRoute && a.here();
        }
        calls.erase(std::remove_if(calls.begin(), calls.end(), [](const auto& a) { return a.expired(); }),
                    calls.end());
        return arrived;
    }
};
}
