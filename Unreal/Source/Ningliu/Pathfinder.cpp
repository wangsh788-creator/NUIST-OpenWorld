#include "Pathfinder.h"
#include "TrackTrial.h"
#include "FengCourt.h"
#include <queue>

namespace nl {
namespace {
constexpr unsigned Foot = 1, Car = 2, Bus = 4, Scooter = 8, All = Foot | Car | Bus | Scooter;
constexpr double CellWidth = 18.0;
constexpr double Infinity = std::numeric_limits<double>::infinity();

int bucket(double x) {
    return int(std::floor(x / CellWidth));
}

uint64_t key(int x, int z) {
    return (uint64_t(uint32_t(x)) << 32) | uint32_t(z);
}

bool usablePoint(V p) {
    return std::abs(p.x) < 1.0e7 && std::abs(p.z) < 1.0e7;
}

double spaceDistance(Pose a, Pose b) {
    return std::hypot((a.p - b.p).len(), a.h - b.h);
}

struct Edge {
    int to;
    unsigned modes;
    double walking, driving;
    bool onCampus;
};

struct Node {
    Pose pose;
    std::vector<Edge> edges;
    unsigned modes = 0;
};

struct Entry {
    int id;
    Pose approach;
    double cost;
};

struct Hop {
    double estimate, cost;
    int id;

    bool operator<(const Hop& other) const {
        if (estimate != other.estimate)
            return estimate > other.estimate;
        return id > other.id;
    }
};
}

// The graph stores separate nodes at a road crossing if their heights differ.
// All data is immutable after construction, including the proximity index.
struct Pathfinder::Network {
    const City& city;
    std::vector<Node> nodes;
    std::unordered_map<uint64_t, std::vector<int>> cells;

    explicit Network(const City& c) : city(c) {
        nodes.reserve(city.lanes.size() * 5);
        cells.reserve(city.lanes.size() * 2);
        for (const Lane& lane : city.lanes)
            road(lane);
        for (const auto& ramp : city.paths)
            station(ramp);
        athletics();
        fengyun();
        stitch();
    }

    template <class Visit> void nearby(V p, double radius, Visit visit) const {
        const int minX = bucket(p.x - radius), maxX = bucket(p.x + radius);
        const int minZ = bucket(p.z - radius), maxZ = bucket(p.z + radius);
        for (int x = minX; x <= maxX; ++x)
            for (int z = minZ; z <= maxZ; ++z) {
                auto tile = cells.find(key(x, z));
                if (tile == cells.end())
                    continue;
                for (int id : tile->second) {
                    const double d2 = (nodes[id].pose.p - p).size2();
                    if (d2 <= radius * radius)
                        visit(id, d2);
                }
            }
    }

    int insert(Pose p) {
        int found = -1;
        nearby(p.p, 0.12, [&](int id, double) {
            if (std::abs(p.h - nodes[id].pose.h) < 0.12)
                found = id;
        });
        if (found >= 0)
            return found;
        const int id = int(nodes.size());
        nodes.push_back({p, {}, 0});
        cells[key(bucket(p.p.x), bucket(p.p.z))].push_back(id);
        return id;
    }

    // Keep the previous floor while sweeping a segment, just as Movement.cpp
    // does. This prevents a connection from a tunnel to the road above and
    // prevents ordinary road users from cutting through a station stairwell.
    unsigned trace(Pose a, Pose b, unsigned modes, Pose* reached = nullptr) const {
        const V displacement = b.p - a.p;
        const double distance = displacement.len();
        const double yaw = displacement.yaw();
        // Interior probes already sweep the centreline. At each end also
        // check the overhang beyond it, especially at turns beside walls.
        const V axis = displacement.unit();
        const auto cap = [&](const Pose& end, double sign, bool bus) {
            const int steps = bus ? 5 : 4;
            for (int j = 1; j <= steps; ++j) {
                const V p = end.p + axis * (sign * (bus ? 1.92 : 1.37) * j / steps);
                if (city.blocked(p, end.h, bus ? 1.055 : 1.018, bus ? 2.81 : 1.49) || city.ground(p, end.h).wet)
                    return false;
            }
            return true;
        };
        const auto scooterCap = [&](const Pose& end, double sign) {
            if (!city.scooterFits(end.p, yaw, end.h))
                return false;
            for (double k : {0.26, 0.53}) {
                const V p = end.p + axis * (sign * k);
                if (city.blocked(p, end.h, 0.39, 1.8) || city.ground(p, end.h).wet)
                    return false;
            }
            return true;
        };
        if ((modes & Scooter) && !scooterCap(a, -1.0))
            modes &= ~Scooter;
        if ((modes & Car) && !cap(a, -1.0, false))
            modes &= ~Car;
        if ((modes & Bus) && !cap(a, -1.0, true))
            modes &= ~Bus;
        if (!modes)
            return 0;
        const int count = std::max(1, int(std::ceil(distance / 0.44)));
        double previous = a.h;
        for (int i = 0; i <= count; ++i) {
            const V p = a.p + displacement * (double(i) / count);
            const auto floor = city.ground(p, previous, 0.43);
            if (floor.wet || std::abs(floor.h - previous) > 0.425)
                return 0;
            // Short access segments are swept independently of the road
            // graph. A series of small risers can otherwise pass the height
            // test even on a stairway whose graph edges are foot-only.
            if (floor.h > 0.18 &&
                (floor.platform || (floor.road >= 0 && city.roads[floor.road].kind == "steps")))
                modes &= Foot;
            if (floor.tunnel >= 0) {
                const auto& cut = city.cuts[floor.tunnel];
                if (cut.stairs())
                    modes &= Foot;
                if (cut.bent())
                    modes &= ~Foot;
                if (!modes)
                    return 0;
            }
            // A little extra width covers the space between consecutive tests.
            // Once a larger footprint clears, a smaller one is already clear.
            bool open = false;
            if (modes & Bus) {
                open = !city.blocked(p, floor.h, 1.10, 2.81);
                if (!open || !city.busFits(p, yaw, floor.h))
                    modes &= ~Bus;
            }
            if ((modes & Car) && !open) {
                open = !city.blocked(p, floor.h, 1.055, 1.81);
                if (!open)
                    modes &= ~Car;
            }
            if (modes & Scooter) {
                if (!city.scooterFits(p, yaw, floor.h))
                    modes &= ~Scooter;
                else if (!open) {
                    open = !city.blocked(p, floor.h, 0.401, 1.83);
                    if (!open)
                        modes &= ~Scooter;
                }
            }
            if ((modes & Foot) && !open && city.blocked(p, floor.h, 0.374, 1.76))
                return 0;
            if (!modes)
                return 0;
            previous = floor.h;
            if (reached)
                *reached = {p, previous, yaw};
        }
        if (std::abs(previous - b.h) >= 0.20)
            return 0;
        if ((modes & Scooter) && !scooterCap(b, 1.0))
            modes &= ~Scooter;
        if ((modes & Car) && !cap(b, 1.0, false))
            modes &= ~Car;
        if ((modes & Bus) && !cap(b, 1.0, true))
            modes &= ~Bus;
        return modes;
    }

    void link(int a, int b, unsigned modes, double walkCost, double driveCost) {
        if (a == b || !modes)
            return;
        auto& from = nodes[a];
        auto& to = nodes[b];
        const double span = spaceDistance(from.pose, to.pose);
        if (span < 0.02)
            return;
        modes = trace(from.pose, to.pose, modes);
        if (!modes)
            return;
        const bool campus = city.inCampusAt((from.pose.p + to.pose.p) * 0.5, (from.pose.h + to.pose.h) * 0.5);
        from.edges.push_back({b, modes, walkCost * span, driveCost * span, campus});
        to.edges.push_back({a, modes, walkCost * span, driveCost * span, campus});
        from.modes |= modes;
        to.modes |= modes;
    }

    double streetHeight(V point, V direction) const {
        for (const auto& cut : city.cuts) {
            const V d = point - cut.center;
            if (d.size2() > 6400.0)
                continue;
            V axis;
            const V q = cut.local(point, &axis);
            if (std::abs(direction.dot(axis)) > 0.74 && std::abs(q.z) < cut.w && std::abs(q.x) < cut.end())
                return cut.level(q.x);
        }
        return 0.055;
    }

    Pose alignRoad(V p, V axis, double width, bool motor) const {
        // Some OSM centre lines hit a tree, traffic island or a gate post.
        // Try both sides within the mapped road before dropping a connection.
        Pose result{p, city.ground(p, streetHeight(p, axis)).h, axis.yaw()};
        const double radius = motor ? 1.055 : 0.374;
        const double half = std::max(0.0, width * 0.5 - radius);
        for (int i = 0; i <= 12; ++i) {
            const double side = (i % 2 ? -1.0 : 1.0) * ((i + 1) / 2) * 0.8;
            if (std::abs(side) > half + 0.25)
                break;
            const V q = p + axis.cw() * side;
            const Floor floor = city.ground(q, streetHeight(q, axis));
            if (!floor.wet && !city.blocked(q, floor.h, radius, 1.81))
                return {q, floor.h, axis.yaw()};
        }
        return result;
    }

    void road(const Lane& lane) {
        const auto& kind = city.roads[lane.road].kind;
        const bool walkOnly = lane.width < 3.4 || kind == "footway" || kind == "pedestrian" ||
                              kind == "steps" || kind == "path" || kind == "cycleway";
        const bool arterial = kind == "motorway" || kind == "trunk" || kind == "trunk_link";
        // The canal-side campus approach joins a gate to the first dry bank.
        // Its 2.7 m path accepts scooters, while its outward segment still
        // fails the campus footprint test like every other road.
        const bool bikes =
            kind == "cycleway" || (kind == "footway" && city.roads[lane.road].id == "1057158539");
        const unsigned allowed = walkOnly ? (bikes ? Foot | Scooter : Foot) : All;
        const double foot = walkOnly ? 1.0 : arterial ? 2.0 : 1.12;
        const double drive = lane.width >= 7.0 ? 1.0 : 1.16;
        const V delta = lane.b - lane.a;
        const V axis = delta.unit();
        const int count = std::max(1, int(std::ceil(delta.len() / 11.5)));
        int previous = -1;
        for (int i = 0; i <= count; ++i) {
            const V p = lane.a + delta * (double(i) / count);
            const int index = insert(alignRoad(p, axis, lane.width, !walkOnly));
            if (previous >= 0)
                link(previous, index, allowed, foot, drive);
            previous = index;
        }
    }

    void fengyun() {
        if (std::abs(city.ground(feng::origin).h - feng::deck) > 0.01)
            return;
        auto strip = [&](double x, double y, double dx, double dy, int count) {
            int last = -1;
            for (int j = 0; j <= count; ++j) {
                const auto p = feng::world(x + dx * j, y + dy * j);
                const int i = insert({p, city.ground(p).h, 0.0});
                if (last >= 0)
                    link(last, i, Foot, 1.0, 1.0);
                last = i;
            }
        };
        // Foot-only links follow each flight. Every edge is swept again
        // during insertion, including the shorter links to the side courts.
        strip(feng::stairsX, -118.0, 0.0, 2.0, 12);
        strip(feng::stairsX, -94.0, 0.0, 6.0, 23);
        for (double y : {-97.0, -86.0, -75.0, -63.0, -49.0, -25.0, 0.0, 24.0, 41.0})
            strip(-44.0, y, 6.2, 0.0, 17);
        for (double x : {-39.0, -24.0, 7.0, 25.0, 39.0, 51.0})
            strip(x, -98.0, 0.0, 6.0, 23);
    }

    void athletics() {
        const auto at = [](V local) {
            return TrackTrial::world(local);
        };
        if (!city.ground(TrackTrial::origin, 0.126).track)
            return;
        // The pitch is a pedestrian destination. Openings are in the east
        // rail and at the ends. Route around both nets and the west stand.
        auto strip = [&](std::initializer_list<V> points) {
            V previous{};
            int last = -1;
            for (const V q : points) {
                const int count = last < 0 ? 1 : int(std::ceil((q - previous).len() / 7.5));
                for (int j = 1; j <= count; ++j) {
                    const auto p = at(previous + (q - previous) * (double(j) / count));
                    const int i = insert({p, city.ground(p, 0.126).h, 0.0});
                    if (last >= 0)
                        link(last, i, Foot, 1.0, 1.0);
                    last = i;
                }
                previous = q;
            }
        };
        strip({{74.0, 23.5}, {58.0, 23.5}, {39.0, 23.5}, {0.0, 0.0}, {-41.0, 0.0}, {-48.0, 0.0}});
        for (const double d : {1.0, -1.0}) {
            strip({{0.0, 0.0},
                   {0.0, 37.0 * d},
                   {8.0, 53.0 * d},
                   {8.0, 67.0 * d},
                   {0.0, 90.0 * d},
                   {0.0, 101.0 * d}});
            strip({{0.0, 90.0 * d}, {-33.0, 75.0 * d}, {-42.0, 53.0 * d}, {-41.0, 0.0}});
            strip({{0.0, 90.0 * d}, {36.0, 73.0 * d}, {46.0, 54.0 * d}, {39.0, 23.5}});
        }
    }

    void station(const std::vector<Pose>& ramp) {
        if (ramp.empty())
            return;
        int last = insert(ramp.front());
        for (size_t i = 1; i < ramp.size(); ++i) {
            const Pose a = ramp[i - 1], b = ramp[i];
            const int count = std::max(1, int(std::ceil(spaceDistance(a, b) / 4.0)));
            for (int j = 1; j <= count; ++j) {
                const double t = double(j) / count;
                const int next = insert({a.p + (b.p - a.p) * t, mix(a.h, b.h, t), 0});
                link(last, next, Foot, 1.0, 1.0);
                last = next;
            }
        }
    }

    void stitch() {
        // OSM splits the two carriageways and footways into independent ways.
        // Join only near neighbours with a physically clear crossing.
        const size_t total = nodes.size();
        for (size_t i = 0; i < total; ++i) {
            const Node& n = nodes[i];
            if (!n.modes)
                continue;
            nearby(n.pose.p, 9.2, [&](int j, double d2) {
                if (j <= int(i) || d2 < 0.014 || std::abs(n.pose.h - nodes[j].pose.h) > 1.45)
                    return;
                const auto modes = n.modes & nodes[j].modes;
                if (!modes)
                    return;
                for (const auto& e : n.edges)
                    if (e.to == j)
                        return;
                link(int(i), j, modes, 1.30, 1.55);
            });
        }
    }

    // Access segments are actual swept paths. Inside a pond or a closed
    // building, use a reachable shore or the outside of the footprint.
    std::vector<Entry> entries(Pose where, unsigned mode, bool target) const {
        std::vector<std::pair<double, int>> candidates;
        const auto ground = city.ground(where.p, where.h);
        const bool raised = ground.platform && where.h > 0.55;
        nearby(where.p, raised ? 62.0 : 165.0, [&](int id, double d2) {
            const auto& n = nodes[id];
            if (!(n.modes & mode))
                return;
            const double y = n.pose.h - where.h;
            if (raised && std::abs(y) > 3.3)
                return;
            candidates.emplace_back(d2 + 6 * y * y, id);
        });
        std::sort(candidates.begin(), candidates.end());
        // A marker inside a solid cannot have an exact connector. Limit the
        // search to the nearby approaches facing that building or shoreline.
        if (target && candidates.size() > 42 &&
            (ground.wet || city.blocked(where.p, where.h,
                                        mode == Foot      ? 0.374
                                        : mode == Scooter ? 0.401
                                                          : 1.055,
                                        mode == Foot ? 1.76 : 1.81)))
            candidates.resize(42);
        std::vector<Entry> exact, edge;
        const double cost = mode == Foot ? 1.35 : 2.12;
        for (const auto& item : candidates) {
            if (exact.size() >= 11 || (raised && !exact.empty() && item.first > 225.0))
                break;
            const int id = item.second;
            const Pose at = nodes[id].pose;
            // An outward connector to a point between a guard's stop line
            // and the perimeter can start an otherwise valid route by telling
            // a rider to drive through the checkpoint in the wrong direction.
            if (!target && mode == Scooter) {
                const int post = city.checkpoint(at, GuardPost::stopLine);
                if (post >= 0) {
                    const auto& g = city.guards[post];
                    if (!g.internal() && g.depth(at.p) > -g.stopLine && g.depth(at.p) > g.depth(where.p))
                        continue;
                }
            }
            Pose end = at;
            const unsigned open = target ? trace(at, where, mode, &end) : trace(where, at, mode);
            if (open) {
                exact.push_back({id, where, cost * spaceDistance(where, at)});
            } else if (target && exact.empty() && !raised && at.h < 1.0) {
                if (mode != Foot) {
                    const V delta = end.p - at.p;
                    const double stop = std::max(0.0, delta.len() - (mode == Bus       ? 2.15
                                                                     : mode == Scooter ? 0.73
                                                                                       : 1.61));
                    end.p = at.p + delta.unit() * stop;
                    end.h = city.ground(end.p, end.h, 0.8).h;
                    if (stop > 0.001 && !trace(at, end, mode))
                        continue;
                }
                const double gap = spaceDistance(end, where);
                const double penalty = spaceDistance(at, end) * cost + gap * 5.0;
                edge.push_back({id, end, penalty});
            }
        }
        if (!exact.empty() || !target)
            return exact;
        std::sort(edge.begin(), edge.end(), [](const Entry& a, const Entry& b) { return a.cost < b.cost; });
        if (edge.size() > 12)
            edge.resize(12);
        return edge;
    }

    double inferHeight(V p, V other, bool drive) const {
        if (!drive) {
            for (const auto& route : city.paths)
                for (const Pose& q : route)
                    if (q.h > 0.45 && (q.p - p).size2() < 0.85 * 0.85)
                        return q.h;
        }
        return streetHeight(p, (other - p).unit());
    }

    std::vector<V> find(V from, V to, unsigned mode, double h0, double h1) const {
        if (!usablePoint(from) || !usablePoint(to))
            return {};
        if (!std::isfinite(h0))
            h0 = inferHeight(from, to, mode != Foot);
        if (!std::isfinite(h1))
            h1 = inferHeight(to, from, mode != Foot);
        const Pose a{from, city.ground(from, h0, 0.43).h, 0};
        const Pose b{to, city.ground(to, h1, 0.43).h, 0};
        const bool fromCampus = city.inCampusAt(from, a.h), toCampus = city.inCampusAt(to, b.h);
        if ((mode == Bus || mode == Scooter) && (!fromCampus || !toCampus))
            return {};
        // Prefer the campus passages to a diversion along a public highway,
        // while still allowing ordinary vehicles to use any available exit.
        const double outsideCost = fromCampus && toCampus ? 1.85 : fromCampus || toCampus ? 1.52 : 1.0;
        const double direct = mode == Foot && (to - TrackTrial::origin).size2() < 112.0 * 112.0 ? 125.0 : 36.0;
        if ((to - from).size2() < direct * direct && trace(a, b, mode))
            return {from, to};
        const auto starts = entries(a, mode, false);
        if (starts.empty())
            return {};
        const auto goals = entries(b, mode, true);
        if (goals.empty())
            return {};
        std::vector<double> cost(nodes.size(), Infinity);
        std::vector<int> parent(nodes.size(), -1), goalAt(nodes.size(), -1);
        std::priority_queue<Hop> open;
        auto push = [&](int id, double distance, int previous) {
            if (distance >= cost[id])
                return;
            cost[id] = distance;
            parent[id] = previous;
            open.push({distance + (nodes[id].pose.p - to).len(), distance, id});
        };
        for (const auto& start : starts)
            push(start.id, start.cost, -1);
        for (size_t g = 0; g < goals.size(); ++g)
            goalAt[goals[g].id] = int(g);
        double best = Infinity;
        int exit = -1;
        while (!open.empty()) {
            const auto next = open.top();
            open.pop();
            if (next.estimate >= best)
                break;
            if (next.cost > cost[next.id])
                continue;
            const int goal = goalAt[next.id];
            if (goal >= 0 && next.cost + goals[goal].cost < best) {
                exit = goal;
                best = next.cost + goals[goal].cost;
            }
            for (const Edge& edge : nodes[next.id].edges) {
                if (!(edge.modes & mode))
                    continue;
                const double distance = mode == Foot ? edge.walking : edge.driving;
                push(edge.to, next.cost + distance * (edge.onCampus ? 1.0 : outsideCost), next.id);
            }
        }
        if (exit < 0)
            return {};
        std::vector<V> result;
        auto append = [&](V p) {
            if (!result.empty() && (result.back() - p).size2() < 1.0e-8)
                return;
            // Remove subdivided straight segments, never cut a corner.
            if (result.size() >= 2) {
                const V a0 = result[result.size() - 2], b0 = result.back();
                const V axis = (p - a0).unit();
                if ((b0 - a0).dot(p - b0) > 0.0 && std::abs((b0 - a0).dot(axis.cw())) < 0.005) {
                    result.back() = p;
                    return;
                }
            }
            result.push_back(p);
        };
        append(goals[exit].approach.p);
        for (int i = goals[exit].id; i >= 0; i = parent[i])
            append(nodes[i].pose.p);
        append(from);
        std::reverse(result.begin(), result.end());
        return result;
    }
};

Pathfinder::Pathfinder(const City& city) : network_(std::make_shared<Network>(city)) {
}

std::vector<V> Pathfinder::path(V from, V to, bool drive) const {
    return network_->find(from, to, drive ? Car : Foot, Infinity, Infinity);
}

std::vector<V> Pathfinder::path(V from, V to, bool drive, double fromH, double toH, bool shuttle,
                                bool scooter) const {
    return network_->find(from, to, shuttle ? Bus : scooter ? Scooter : drive ? Car : Foot, fromH, toH);
}

double Pathfinder::length(const std::vector<V>& route) {
    double metres = 0.0;
    for (size_t i = 1; i < route.size(); ++i)
        metres += (route[i] - route[i - 1]).len();
    return metres;
}
} // namespace nl
