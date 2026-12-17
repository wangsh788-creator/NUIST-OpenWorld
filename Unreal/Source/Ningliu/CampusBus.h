#pragma once
#include "Pathfinder.h"

namespace nl {

// Route time is measured in played seconds. A save needs only this state,
// never a raw struct dump, the generated path, or an index into Run::cars.
struct CampusBusState {
    double phase = 0;
    int waiting = -1;
    bool aboard = false, requested = false;
    int exitStop = -1;
    double pace = 1.0; // Fraction of timetable speed while yielding to traffic.
};

class CampusBus {
public:
    struct Stop {
        const char* name = "";
        Pose at{}, curb{};
        double arrival = 0;
    };
    enum class Event {
        None,
        Boarded,
        Alighted,
        LeftQueue
    };
    std::vector<Stop> stops;
    std::vector<V> path; // Closed centreline for the map, in metres.
    CampusBusState state{};
    static constexpr double dwell = 6.5, opening = 0.45;

    bool build(const City& city, const Pathfinder& nav) {
        *this = CampusBus{};
        city_ = &city;
        if (!makeCurve() || !schedule(nav)) {
            *this = CampusBus{};
            return false;
        }
        refresh();
        return true;
    }

    bool ready() const { return period_ > 0; }

    double period() const { return period_; }

    double length() const { return metres_; }

    Pose pose() const { return vehicle_.pose; }

    Pose doorway() const {
        const Pose p = pose();
        return {p.p + right(p.ang) * 1.037 + front(p.ang) * 0.636, p.h + 0.261, p.ang + halfTurn * 0.5};
    }

    Pose seat() const {
        const Pose p = pose();
        return {p.p + right(p.ang) * 0.49 - front(p.ang) * 0.63, p.h + 0.48, p.ang};
    }

    const Vehicle& vehicle() const { return vehicle_; }

    double speed() const { return vehicle_.speed; }

    bool yielding() const { return state.pace < 0.999; }

    int currentStop() const { return at_; }

    int nextStop() const { return next_; }

    double doors() const {
        if (at_ < 0)
            return 0;
        const double t = state.phase - stops[at_].arrival;
        return ease(std::min(t, dwell - t) / opening);
    }

    double eta(int index) const {
        if (!valid(index))
            return -1;
        if (index == at_)
            return 0;
        const double dt = stops[index].arrival - state.phase;
        return dt < 0 ? period_ + dt : dt;
    }

    double departure() const { return at_ < 0 ? 0.0 : dwell - (state.phase - stops[at_].arrival); }

    double waitTime() const { return valid(state.waiting) ? untilOpen(state.waiting) : 0.0; }

    int nearStop(Pose player) const {
        if (!ready() || !std::isfinite(player.h) ||
            !(std::abs(player.p.x) < 1.0e7 && std::abs(player.p.z) < 1.0e7))
            return -1;
        for (int i = 0; i < int(stops.size()); ++i) {
            const Pose& curb = stops[i].curb;
            if (std::abs(player.h - curb.h) > 0.43 || (player.p - curb.p).size2() > 3.1 * 3.1)
                continue;
            if ((player.p - stops[i].at.p).dot(right(stops[i].at.ang)) < 1.65)
                continue;
            if (clearWalk(player, curb))
                return i;
        }
        return -1;
    }

    bool queue(Pose actor) {
        if (state.aboard)
            return false;
        const int id = nearStop(actor);
        if (id < 0)
            return false;
        state.waiting = id;
        return true;
    }

    bool board(Pose actor) {
        if (state.aboard || at_ < 0 || doors() < 0.999 || nearStop(actor) != at_)
            return false;
        enter();
        return true;
    }

    bool requestExit() {
        if (!state.aboard || next_ < 0)
            return false;
        if (!state.requested) {
            state.requested = true;
            state.exitStop = next_;
        }
        return true;
    }

    bool alight(Pose& actor, const Run* traffic = nullptr) {
        if (!state.aboard || at_ < 0 || doors() < 0.999)
            return false;
        return leave(actor, at_, traffic);
    }

    void cancel() {
        state.waiting = state.exitStop = -1;
        state.requested = false;
    }

    bool restore(CampusBusState saved) {
        if (!ready() || !std::isfinite(saved.phase) || saved.phase < 0 || saved.phase >= period_ ||
            !(saved.pace >= 0.0 && saved.pace <= 1.0) || (saved.waiting != -1 && !valid(saved.waiting)) ||
            (saved.waiting >= 0 && saved.aboard) ||
            (saved.requested ? (!saved.aboard || !valid(saved.exitStop)) : saved.exitStop != -1))
            return false;
        state = saved;
        refresh();
        return true;
    }

    void tick(double dt, bool paused = false, const Run* traffic = nullptr) {
        if (paused || !ready() || !std::isfinite(dt) || dt <= 0.0)
            return;
        runClock(dt, traffic);
    }

    // Call instead of tick when a passenger can board. A long frame cannot
    // skip a scheduled pickup or drop-off, even across the end of a lap.
    Event advance(double dt, Pose& actor, bool paused = false, const Run* traffic = nullptr) {
        if (paused || !ready() || !std::isfinite(dt) || dt < 0)
            return Event::None;
        Event result = Event::None;
        const int which = state.aboard ? state.exitStop : state.waiting;
        const double due = valid(which) ? untilOpen(which) : 0.0;
        const double elapsed = runClock(dt, traffic);
        if (state.aboard && state.requested) {
            if (due <= elapsed && leave(actor, which, traffic))
                result = Event::Alighted;
        } else if (state.waiting >= 0) {
            if ((traffic && traffic->driving >= 0) || nearStop(actor) != state.waiting) {
                cancel();
                result = Event::LeftQueue;
            } else if (due <= elapsed) {
                enter();
                result = Event::Boarded;
            }
        }
        if (state.aboard)
            actor = seat();
        return result;
    }

private:
    struct Node {
        Pose pose{};
        double curvature = 0, v = 0, s = 0, arrival = 0, leave = 0;
        int station = -1;
    };

    const City* city_ = nullptr; // The loaded City outlives this line.
    std::vector<Node> nodes_;
    Vehicle vehicle_{};
    double period_ = 0, metres_ = 0;
    double distance_ = 0, nominal_ = 0;
    size_t segment_ = 0;
    int at_ = -1, next_ = -1;

    bool valid(int id) const { return id >= 0 && id < int(stops.size()); }

    void enter() {
        cancel();
        state.aboard = true;
    }

    bool leave(Pose& actor, int id, const Run* traffic) {
        const Stop& s = stops[id];
        for (double side : {0.0, 1.0, -1.0, 1.9, -1.9, 2.7, -2.7}) {
            Pose foot = s.curb;
            foot.p += front(s.at.ang) * side;
            foot.h = city_->ground(foot.p, foot.h, 0.43).h;
            if (!clearWalk(s.curb, foot))
                continue;
            bool free = true;
            if (traffic)
                for (const auto& car : traffic->cars) {
                    V q = foot.p;
                    if (!car.sunk && car.overlaps(q, foot.h, 0.40)) {
                        free = false;
                        break;
                    }
                }
            if (free) {
                actor = foot;
                state.aboard = false;
                cancel();
                return true;
            }
        }
        return false;
    }

    // Look along the curved path, not a straight ray from the front axle.
    // Test the full bus rectangle against the capsules of existing vehicles
    // and the on-foot player. The line never moves a hand-driven vehicle.
    double clearance(const Run& world) const {
        double nearest = 23.0;
        const auto scan = [&](Pose body, double axis, double radius, double height) {
            const V centre = body.p - pose().p;
            if (centre.size2() > 30.0 * 30.0 || body.h > pose().h + 2.76 || body.h + height < pose().h)
                return;
            const V longitudinal = front(body.ang);
            const double wide = radius + 0.18;
            for (size_t k = 0; k < 150; k += 2) {
                const size_t j = (segment_ + k) % (nodes_.size() - 1);
                const Node& n = nodes_[j];
                const double ahead = n.s - distance_ + (j < segment_ ? metres_ : 0.0);
                if (ahead >= nearest)
                    break;
                const V v = body.p - n.pose.p;
                if (v.size2() > 7.0 * 7.0)
                    continue;
                const V f = front(n.pose.ang);
                const int steps = axis > 0 ? 10 : 1;
                for (int i = 0; i <= steps; ++i) {
                    const V q = v + longitudinal * (axis * (2.0 * i / steps - 1.0));
                    const double x = std::max(0.0, std::abs(q.dot(f)) - 2.91);
                    const double y = std::max(0.0, std::abs(q.dot(f.cw())) - 0.99);
                    if (x * x + y * y < wide * wide) {
                        nearest = std::max(0.0, ahead - 0.18);
                        return;
                    }
                }
            }
        };
        for (const auto& car : world.cars)
            if (!car.sunk) {
                scan(car.pose, car.halfLength() - car.halfWidth(), car.halfWidth(), car.height());
            }
        if (!state.aboard && world.driving < 0)
            scan(world.player, 0.0, 0.34, 1.76);
        return nearest;
    }

    double runClock(double dt, const Run* traffic) {
        if (dt <= 0)
            return 0.0;
        if (!traffic) {
            state.pace = 1.0;
            state.phase = std::fmod(state.phase + std::fmod(dt, period_), period_);
            refresh();
            return dt;
        }
        // A stationary obstacle blocks within one lap. Bound pathological
        // deltas and process ordinary long frames in small braking steps.
        double elapsed = 0.0;
        if (dt > period_ * 2.0)
            dt = period_ + std::fmod(dt, period_);
        while (dt > 0.0) {
            const double step = std::min(0.08, dt);
            const double free = departure() > 1.0 ? 23.0 : clearance(*traffic);
            const double scale = std::max(3.0, nominal_);
            const double target = std::min(1.0, std::sqrt(4.2 * std::max(0.0, free - 0.85)) / scale);
            const double old = state.pace;
            state.pace = free < 0.32 ? 0.0 : approach(old, target, step * (target < old ? 3.1 : 1.42) / scale);
            const double delta = free < 0.32 ? 0.0 : step * 0.5 * (old + state.pace);
            elapsed += delta;
            state.phase = std::fmod(state.phase + delta, period_);
            refresh();
            if (delta <= 0.0)
                break;
            dt -= step;
        }
        return elapsed;
    }

    double untilOpen(int id) const {
        const double t = state.phase - stops[id].arrival;
        if (t < opening)
            return opening - t;
        if (t <= dwell - opening)
            return 0.0;
        return period_ - t + opening;
    }

    bool clearWalk(Pose a, Pose b) const {
        if (city_->fenceBetween(a.p, b.p, a.h))
            return false;
        const V d = b.p - a.p;
        const int n = 1 + int(d.len() / 0.19);
        double h = a.h;
        for (int j = 0; j <= n; ++j) {
            const V p = a.p + d * (double(j) / n);
            const Floor f = city_->ground(p, h, 0.43);
            if (f.wet || std::abs(h - f.h) > 0.43 || city_->blocked(p, f.h, 0.34, 1.76))
                return false;
            h = f.h;
        }
        return std::abs(h - b.h) < 0.2;
    }

    bool clearBus(Pose p) const {
        if (!city_->busFits(p.p, p.ang, p.h))
            return false;
        const V axis = front(p.ang), side = right(p.ang);
        // Check the collision capsule and the four square corners drawn by the rig.
        for (int i = -5; i <= 5; ++i) {
            const V q = p.p + axis * (1.92 * i / 5.0);
            if (city_->blocked(q, p.h, 1.055, 2.81) || city_->ground(q, p.h).wet)
                return false;
        }
        for (double u : {-2.91, 2.91})
            for (double v : {-0.99, 0.99}) {
                const V q = p.p + axis * u + side * v;
                const auto floor = city_->ground(q, p.h);
                if (floor.wet || std::abs(floor.h - p.h) > 0.13 || city_->blocked(q, p.h, 0.06, 2.8))
                    return false;
            }
        return true;
    }

    bool makeCurve() {
        // Surveyed control points on the east campus loop. The last value is
        // the tangent length of the quadratic arc at each road junction.
        struct Knot {
            V p;
            double trim;
        };

        static constexpr Knot k[] = {
            {{-1356.25, 375.4}, 13}, {{-1386.4, 376.8}, 10},  {{-1440, 384.6}, 16},    {{-1514.6, 394.6}, 14},
            {{-1580.3, 408.2}, 4},   {{-1594.5, 408.2}, 9.9}, {{-1598, 365}, 16},      {{-1609.35, 303.4}, 14},
            {{-1621.3, 237.6}, 16},  {{-1632, 184.9}, 14},    {{-1587.3, 185.5}, 15},  {{-1482.8, 169.9}, 14},
            {{-1449.2, 165.45}, 12}, {{-1345.4, 155.7}, 12},  {{-1285.2, 147.3}, 10},  {{-1261, 142.6}, 13},
            {{-1252.6, 212.4}, 13},  {{-1248.45, 252.6}, 10}, {{-1239.45, 284.4}, 13}, {{-1281.3, 287.45}, 14},
            {{-1332.4, 294.15}, 11}, {{-1369.8, 300.85}, 13}, {{-1363.3, 335.2}, 9},   {{-1360.6, 359.8}, 2},
        };
        constexpr int count = int(sizeof(k) / sizeof(k[0]));
        std::vector<V> coarse;
        for (int i = 0; i < count; ++i) {
            const Knot a = k[(i + count - 1) % count], b = k[i], c = k[(i + 1) % count];
            const V u = (b.p - a.p).unit(), v = (c.p - b.p).unit();
            const V start = a.p + u * a.trim, end = b.p - u * b.trim, exit = b.p + v * b.trim;
            if ((end - start).dot(u) <= 0)
                return false;
            const int line = int(std::ceil((end - start).len() / 0.15));
            for (int j = 0; j < line; ++j)
                coarse.push_back(start + (end - start) * (double(j) / line));
            const int arc = int(std::ceil(2.0 * b.trim / 0.15));
            for (int j = 0; j < arc; ++j) {
                const double t = double(j) / arc;
                coarse.push_back(end * ((1.0 - t) * (1.0 - t)) + b.p * (2.0 * t * (1.0 - t)) + exit * (t * t));
            }
        }
        coarse.push_back(coarse.front());
        std::vector<double> s(coarse.size(), 0.0);
        for (size_t i = 1; i < s.size(); ++i)
            s[i] = s[i - 1] + (coarse[i] - coarse[i - 1]).len();
        const int n = int(std::ceil(s.back() / 0.20));
        std::vector<V> p(n), smooth(n);
        size_t j = 1;
        for (int i = 0; i < n; ++i) {
            const double d = s.back() * i / n;
            while (j + 1 < s.size() && s[j] < d)
                ++j;
            p[i] = coarse[j - 1] + (coarse[j] - coarse[j - 1]) * ((d - s[j - 1]) / (s[j] - s[j - 1]));
        }
        // Smooth the change in steering at the tangent points. Filtering the
        // closed loop also makes heading continuous across the timetable seam.
        for (int pass = 0; pass < 3; ++pass) {
            for (int i = 0; i < n; ++i) {
                V sum;
                for (int offset = -6; offset <= 6; ++offset)
                    sum += p[(i + n + offset) % n];
                smooth[i] = sum / 13.0;
            }
            p.swap(smooth);
        }

        struct Marker {
            const char* name;
            V point;
        };

        static constexpr Marker marks[] = {{"东苑南门", {-1386.4, 376.8}},   {"文德楼", {-1605.4, 325.8}},
                                           {"气象楼北", {-1538, 178.1}},     {"体育馆南路", {-1316.9, 151.5}},
                                           {"国际教育学院", {-1252, 219.8}}, {"行政楼", {-1339, 295.1}}};
        auto nearest = [&](V q) {
            return std::min_element(p.begin(), p.end(),
                                    [&](V a, V b) { return (a - q).size2() < (b - q).size2(); });
        };
        std::rotate(p.begin(), nearest(marks[0].point), p.end());
        nodes_.resize(n + 1);
        for (int i = 0; i < n; ++i) {
            Node& node = nodes_[i];
            const double yaw = (p[(i + 1) % n] - p[(i + n - 1) % n]).yaw();
            const Floor f = city_->ground(p[i], 0.055, 0.43);
            node.pose = {p[i], f.h, yaw};
            if (f.road < 0 || f.wet || f.platform || f.tunnel >= 0 || !clearBus(node.pose))
                return false;
            if (i)
                node.s = nodes_[i - 1].s + (p[i] - p[i - 1]).len();
            if (i % 10 == 0)
                path.push_back(p[i]);
        }
        path.push_back(p[0]);
        int previous = -1;
        for (const Marker& mark : marks) {
            const int index = int(nearest(mark.point) - p.begin());
            if (index <= previous)
                return false;
            previous = index;
            Node& node = nodes_[index];
            const Pose at = node.pose;
            const V door = at.p + front(at.ang) * 0.636;
            const V curb = door + right(at.ang) * 2.74;
            const Pose foot{curb, city_->ground(curb, at.h).h, at.ang + halfTurn * 0.5};
            if (!city_->inCampusAt(curb, foot.h) || !clearWalk({door, at.h}, foot))
                return false;
            node.station = int(stops.size());
            stops.push_back({mark.name, at, foot, 0.0});
        }
        for (int i = 0; i < n; ++i) {
            const int a = (i + n - 1) % n, b = (i + 1) % n;
            Node& node = nodes_[i];
            node.curvature = turn(nodes_[b].pose.ang - nodes_[a].pose.ang) / (p[b] - p[a]).len();
            // Side acceleration stays below 1.3 m/s². Rear-wheel geometry
            // and the steering limit match the hand-driven campus shuttle.
            node.v = node.station >= 0
                         ? 0.0
                         : std::min(8.55, std::sqrt(1.28 / std::max(0.001, std::abs(node.curvature))));
            if (std::abs(std::atan(3.49 * node.curvature)) > 0.61 / (1.0 + 0.048 * node.v))
                return false;
        }
        nodes_[n] = nodes_[0];
        metres_ = nodes_[n].s = nodes_[n - 1].s + (p.front() - p.back()).len();
        return true;
    }

    bool schedule(const Pathfinder& nav) {
        for (size_t i = 0; i < stops.size(); ++i) {
            const Pose a = stops[i].at, b = stops[(i + 1) % stops.size()].at;
            const auto route = nav.path(a.p, b.p, true, a.h, b.h, true, false);
            if (route.empty() || (route.back() - b.p).len() > 0.01)
                return false;
        }
        // Integrate a speed envelope in distance space, then use exact times
        // at runtime. Updates are independent of frame rate and replay count.
        for (size_t i = 1; i < nodes_.size(); ++i) {
            Node& n = nodes_[i];
            const Node& a = nodes_[i - 1];
            n.v = std::min(n.v, std::sqrt(a.v * a.v + 2.0 * 1.38 * (n.s - a.s)));
        }
        for (size_t i = nodes_.size() - 1; i > 0; --i) {
            const Node& n = nodes_[i];
            Node& a = nodes_[i - 1];
            a.v = std::min(a.v, std::sqrt(n.v * n.v + 2.0 * 1.72 * (n.s - a.s)));
        }
        for (size_t i = 0; i + 1 < nodes_.size(); ++i) {
            Node& a = nodes_[i];
            Node& b = nodes_[i + 1];
            if (a.station >= 0)
                stops[a.station].arrival = a.arrival;
            a.leave = a.arrival + (a.station >= 0 ? dwell : 0.0);
            if (a.v + b.v < 0.001)
                return false;
            b.arrival = a.leave + 2.0 * (b.s - a.s) / (a.v + b.v);
        }
        period_ = nodes_.back().arrival;
        vehicle_.type = Type::Shuttle;
        vehicle_.home = nodes_.front().pose;
        return true;
    }

    void refresh() {
        const auto it = std::upper_bound(nodes_.begin(), nodes_.end(), state.phase,
                                         [](double t, const Node& v) { return t < v.arrival; });
        const Node& a = *(it - 1);
        const Node& b = *it;
        segment_ = size_t(it - nodes_.begin() - 1);
        const double dt = std::max(0.0, state.phase - a.leave);
        const double speed = mix(a.v, b.v, dt / (b.arrival - a.leave));
        const double distance = 0.5 * (a.v + speed) * dt;
        distance_ = a.s + distance;
        nominal_ = speed;
        const double u = clamp(distance / (b.s - a.s), 0.0, 1.0);
        const double k = mix(a.curvature, b.curvature, u);
        const double yaw = turn(a.pose.ang + turn(b.pose.ang - a.pose.ang) * u);
        vehicle_.pose = {a.pose.p + (b.pose.p - a.pose.p) * u, mix(a.pose.h, b.pose.h, u), yaw};
        vehicle_.speed = speed * state.pace;
        vehicle_.vel = front(yaw) * vehicle_.speed;
        vehicle_.steer = std::atan(vehicle_.axle() * k);
        vehicle_.steerYaw = vehicle_.speed * k;
        vehicle_.roll = clamp(0.0065 * vehicle_.speed * vehicle_.steerYaw, -0.067, 0.067);
        vehicle_.spin =
            turn(tau * std::round(metres_ / (tau * vehicle_.radius())) * (a.s + distance) / metres_);
        vehicle_.braking = yielding() || state.phase < a.leave || b.v < a.v - 0.0001;
        at_ = state.phase < a.leave ? a.station : -1;
        next_ = 0;
        for (int i = 1; i < int(stops.size()); ++i)
            if (stops[i].arrival > state.phase) {
                next_ = i;
                break;
            }
    }
};

} // namespace nl
