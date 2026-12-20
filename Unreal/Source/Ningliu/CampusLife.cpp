#include "CampusLife.h"
#include "PeopleSweep.h"

namespace nl {
namespace {
struct LifeBody {
    double radius, extent, height, axle, wheel, accel, brake;
};

constexpr LifeBody lifeBody(LifeKind kind) {
    switch (kind) {
        case LifeKind::Rider:
            return {0.37, 0.52, 1.78, 1.158, 0.245, 1.55, 3.1};
        case LifeKind::Shuttle:
            return {1.03, 1.94, 2.77, 3.49, 0.341, 1.51, 3.4};
        case LifeKind::Car:
            return {0.97, 1.42, 1.46, 2.742, 0.333, 2.22, 4.6};
        case LifeKind::Runner:
            return {0.31, 0, 1.81, 0, 0, 1.75, 3.5};
        default:
            return {0.305, 0, 1.81, 0, 0, 1.27, 2.67};
    }
}

constexpr bool lifePed(LifeKind k) {
    return k == LifeKind::Walker || k == LifeKind::Runner;
}

constexpr bool lifeMotor(LifeKind k) {
    return k == LifeKind::Car || k == LifeKind::Shuttle;
}

constexpr double lifeRadius(LifeKind k) {
    return k == LifeKind::Walker ? 145.0 : k == LifeKind::Runner ? 165.0 : k == LifeKind::Rider ? 169.0 : 198.0;
}

double lifeEndDistance(V d, V axis, double extent) {
    return (d - axis * clamp(d.dot(axis), -extent, extent)).size2();
}

// Capsules cover the whole vehicle, including front and rear overhangs.
// Also test the case where the two centre segments cross in their interiors.
bool lifeTouch(const Pose& a, LifeBody sa, const Pose& b, LifeBody sb, double gap) {
    if (a.h >= b.h + sb.height || b.h >= a.h + sa.height)
        return false;
    const V d = b.p - a.p;
    const double r = sa.radius + sb.radius + gap, reach = r + sa.extent + sb.extent;
    if (d.size2() >= reach * reach)
        return false;
    if (!sa.extent && !sb.extent)
        return true;
    const V af = front(a.ang), bf = front(b.ang);
    const double r2 = r * r;
    if (!sa.extent)
        return lifeEndDistance(d, bf, sb.extent) < r2;
    if (!sb.extent)
        return lifeEndDistance(d, af, sa.extent) < r2;
    if (lifeEndDistance(d + bf * sb.extent, af, sa.extent) < r2 ||
        lifeEndDistance(d - bf * sb.extent, af, sa.extent) < r2 ||
        lifeEndDistance(d + af * sa.extent, bf, sb.extent) < r2 ||
        lifeEndDistance(d - af * sa.extent, bf, sb.extent) < r2)
        return true;
    const double det = std::abs(af.dot(bf.cw()));
    return det > 0.00001 && std::abs(d.dot(bf.cw())) < det * sa.extent &&
           std::abs(d.dot(af.cw())) < det * sb.extent;
}

size_t lifeIndex(const std::vector<double>& arc, double s) {
    const auto it = std::upper_bound(arc.begin(), arc.end(), s);
    return std::min(arc.size() - 1, std::max(size_t{1}, static_cast<size_t>(it - arc.begin())));
}

bool lifeNear(V a, V b) {
    return (a - b).size2() < 0.09;
}
} // namespace

double CampusLife::Path::bound(double s) const {
    if (!loop)
        return clamp(s, 0, length());
    if (s >= 0 && s < length())
        return s;
    const double u = std::fmod(s, length());
    return u < 0 ? u + length() : u;
}

V CampusLife::Path::sample(double s, double* elevation) const {
    const double u = bound(s);
    const size_t j = lifeIndex(distance, u);
    const double f = (u - distance[j - 1]) / (distance[j] - distance[j - 1]);
    if (elevation && !heights.empty())
        *elevation = mix(heights[j - 1], heights[j], f);
    return points[j - 1] + (points[j] - points[j - 1]) * f;
}

V CampusLife::Path::tangent(double s) const {
    const double reach = lifeMotor(kind) ? 1.62 : kind == LifeKind::Rider ? 0.89 : 0.37;
    return (sample(s + reach) - sample(s - reach)).unit();
}

CampusLife::CampusLife(const City& city) : city_(&city) {
    // 43 active slots and one temporary candidate during a courtyard swap.
    actors.reserve(44);
    state_.reserve(44);
    network_.reserve(1400);
}

void CampusLife::reset() {
    actors.clear();
    state_.clear();
    primed_ = false;
    seed_ = 219;
    refresh_ = 0;
    for (auto& list : places_)
        list.clear();
}

double CampusLife::randomUnit() {
    seed_ = seed_ * 1664525u + 1013904223u;
    return static_cast<double>(seed_ >> 8) * (1.0 / 16777216.0);
}

void CampusLife::route(LifeKind kind, const std::vector<V>& center, double offset, double pace,
                       double preference, bool circuit, const std::vector<double>& heights,
                       double spawnRadius) {
    if (center.size() < 2)
        return;
    const bool deck = heights.size() == center.size();
    std::vector<V> raw;
    std::vector<double> levels;
    raw.reserve(center.size());
    for (size_t i = 0; i < center.size(); ++i) {
        if (!raw.empty() && (raw.back() - center[i]).size2() < 0.0025)
            continue;
        raw.push_back(center[i]);
        if (deck)
            levels.push_back(heights[i]);
    }
    if (raw.size() < 2)
        return;
    if (raw.size() > 3 && lifeNear(raw.front(), raw.back())) {
        circuit = true;
        raw.pop_back();
    }
    if (circuit && raw.size() < 3)
        return;
    const size_t n = raw.size();
    // Right-driving lane offset with short mitres. A second pass rounds street
    // corners but leaves stair landing elevations and station bends untouched.
    std::vector<V> lane(n);
    for (size_t i = 0; i < n; ++i) {
        V before = (raw[i] - raw[(i + n - 1) % n]).unit();
        V after = (raw[(i + 1) % n] - raw[i]).unit();
        if (!circuit && i == 0)
            before = after;
        if (!circuit && i + 1 == n)
            after = before;
        const V normal = (before + after).unit().cw();
        lane[i] = raw[i] + normal * (offset / std::max(0.72, normal.dot(after.cw())));
    }
    Path path;
    path.kind = kind;
    path.pace = pace;
    path.loop = circuit;
    path.preference = preference;
    path.spawnRadius = spawnRadius;
    auto push = [&](V p, double height = 0.0) {
        double arc = 0.0;
        if (!path.points.empty()) {
            const double ds = (p - path.points.back()).len();
            if (ds < 0.024)
                return;
            arc = path.distance.back() + ds;
        }
        path.points.push_back(p);
        path.distance.push_back(arc);
        path.bounds.expand(p);
        if (deck)
            path.heights.push_back(height);
    };
    for (size_t i = 0; i < n; ++i) {
        const V p = lane[i];
        if (deck || (!circuit && (i == 0 || i + 1 == n))) {
            push(p, deck ? levels[i] : 0.0);
            continue;
        }
        const V from = p - lane[(i + n - 1) % n], to = lane[(i + 1) % n] - p;
        const double bend = std::min({lifeMotor(kind)           ? 6.2
                                      : kind == LifeKind::Rider ? 3.25
                                                                : 1.2,
                                      0.42 * from.len(), 0.42 * to.len()});
        if (bend < 0.22 || from.unit().dot(to.unit()) > 0.9988) {
            push(p);
            continue;
        }
        const V a = p - from.unit() * bend, b = p + to.unit() * bend;
        const int count = lifeMotor(kind) ? 7 : 4;
        for (int j = 0; j <= count; ++j) {
            const double t = double(j) / count;
            push(a * ((1 - t) * (1 - t)) + p * (2 * t * (1 - t)) + b * (t * t));
        }
    }
    if (circuit && !path.points.empty())
        push(path.points.front());
    if (path.points.size() < 2 || path.length() < (lifeMotor(kind)           ? 61.0
                                                   : kind == LifeKind::Rider ? 31.0
                                                                             : 15.0))
        return;
    network_.push_back(std::move(path));
}

void CampusLife::shuttleLine(const Run& initial, const std::vector<Road>& roads) {
    // One continuous in-game loop on surveyed street geometry. The boarding
    // pauses are gameplay timing, independent of any published timetable.
    std::vector<V> center;
    auto nearest = [](const std::vector<V>& points, V p) {
        size_t best = 0;
        for (size_t j = 1; j < points.size(); ++j)
            if ((points[j] - p).size2() < (points[best] - p).size2())
                best = j;
        return best;
    };
    auto leg = [&](const char* id, V to) {
        for (const auto& road : roads) {
            if (road.id != id || road.points.size() < 2)
                continue;
            const auto& p = road.points;
            const size_t first = center.empty() ? 0 : nearest(p, center.back());
            const size_t last = nearest(p, to);
            if ((p[last] - to).size2() > 4.0 || (!center.empty() && !lifeNear(p[first], center.back())))
                continue;
            for (size_t i = first;;) {
                if (center.empty() || !lifeNear(p[i], center.back()))
                    center.push_back(p[i]);
                if (i == last)
                    break;
                if (first < last)
                    ++i;
                else
                    --i;
            }
            return true;
        }
        return false;
    };
    // Close the loop through the internal avenues behind the two gates.
    // The campus bus never uses Longshan North Road or the metro forecourt.
    if (!leg("682188170", {-1580, 408}) || !leg("682188177", {-1632, 185}) || !leg("971606038", {-1776, 206}) ||
        !leg("1498513299", {-1817, 211}) || !leg("404874360", {-2253, 276}) ||
        !leg("1245446547", {-2300, 278}) || !leg("586028701", {-2599, 324}) ||
        !leg("971606034", {-2633, 326}) || !leg("971606033", {-2765, 329}) || !leg("971606044", {-2811, 329}) ||
        !leg("971606043", {-2992, 321}) || !leg("682188149", {-2891, 722}) || !leg("971606036", {-2733, 635}) ||
        !leg("971606035", {-2696, 614}) || !leg("586028697", {-2050, 429}) || !leg("971602094", {-2085, 258}) ||
        !leg("404874360", {-1817, 211}) || !leg("1498513299", {-1776, 206}) ||
        !leg("971606038", {-1483, 166}) || !leg("971606037", {-1449, 162}) || !leg("682188372", {-1261, 143}) ||
        !leg("682188147", {-1368, 302}) || !leg("971606042", {-1363, 335}) || !leg("971606041", {-1361, 360}) ||
        !lifeNear(center.front(), center.back()))
        return;
    const size_t before = network_.size();
    route(LifeKind::Shuttle, center, 1.73, 7.5, 1.0, true);
    if (network_.size() == before)
        return;
    fitShuttle(before, initial);
    Path& path = network_.back();
    for (V station : {V{-1402, 384}, V{-1618, 278}, V{-1949, 230}, V{-2392, 297}, V{-2756, 329}, V{-2986, 401},
                      V{-2850, 700}, V{-2617, 575}, V{-2370, 483}, V{-2160, 444}, V{-2055, 352}, V{-1545, 177},
                      V{-1345, 152}, V{-1250, 212}, V{-1332, 296}}) {
        double d2 = 100.0, where = -1.0;
        for (size_t k = 1; k < path.points.size(); ++k) {
            const V p = path.points[k - 1], d = path.points[k] - p;
            const double f = clamp((station - p).dot(d) / d.size2(), 0.0, 1.0);
            const double dist = (p + d * f - station).size2();
            if (dist < d2) {
                d2 = dist;
                where = mix(path.distance[k - 1], path.distance[k], f);
            }
        }
        if (where > 0)
            path.stops.push_back(where);
    }
    std::sort(path.stops.begin(), path.stops.end());
}

void CampusLife::fitShuttle(size_t routeIndex, const Run& initial) {
    // Some mapped facades protrude into the nominal right lane. Sample the
    // complete footprint once and blend any correction into a gentle lane
    // change. The nominal centreline still controls the rest of the trip.
    Path& path = network_[routeIndex];
    RouteState state;
    state.path = routeIndex;

    struct Shift {
        double distance, delta;
    };

    std::vector<Shift> shifts;
    // Parked pickup bays are part of the street layout. Respect their home
    // footprints even after the player has taken one of the vehicles away.
    auto open = [&](double s, double lateral) {
        Pose probe;
        if (!placeOnRoute(state, s, lateral, 0.055, probe, true))
            return false;
        for (const auto& vehicle : initial.cars) {
            if ((vehicle.home.p - probe.p).size2() > 81.0)
                continue;
            LifeBody parked{};
            parked.radius = vehicle.halfWidth();
            parked.extent = vehicle.halfLength() - parked.radius;
            parked.height = vehicle.height();
            if (lifeTouch(probe, lifeBody(path.kind), vehicle.home, parked, 0.37))
                return false;
        }
        return true;
    };
    for (double s = 0.0; s < path.length(); s += 0.82) {
        if (open(s, 0.0))
            continue;
        for (int i = 1; i <= 14; ++i) {
            const double sign = i % 2 == 0 ? 1.0 : -1.0;
            const double lateral = sign * 0.38 * ((i + 1) / 2);
            if (!open(s, lateral))
                continue;
            shifts.push_back({s, lateral + sign * 0.32});
            break;
        }
    }
    if (shifts.empty())
        return;
    auto knots = path.distance;
    for (const auto& shift : shifts) {
        for (double j = -16.0; j <= 16.0; j += 2.0) {
            const double s = shift.distance + j;
            if (s > 1.0 && s < path.length() - 1.0)
                knots.push_back(s);
        }
    }
    std::sort(knots.begin(), knots.end());
    Path adjusted;
    adjusted.kind = path.kind;
    adjusted.pace = path.pace;
    adjusted.preference = path.preference;
    adjusted.loop = path.loop;
    double previous = -1.0;
    for (double s : knots) {
        if (s - previous < 0.36 && s < path.length())
            continue;
        previous = s;
        double side = 0.0;
        for (const auto& shift : shifts) {
            if (shift.distance < s - 16.0)
                continue;
            if (shift.distance > s + 16.0)
                break;
            const double correction = shift.delta * ease((16.0 - std::abs(s - shift.distance)) / 13.0);
            if (std::abs(correction) > std::abs(side))
                side = correction;
        }
        const V p = path.sample(s) + path.tangent(s).cw() * side;
        double d = 0.0;
        if (!adjusted.points.empty()) {
            const double step = (p - adjusted.points.back()).len();
            if (step < 0.045)
                continue;
            d = adjusted.distance.back() + step;
        }
        adjusted.points.push_back(p);
        adjusted.distance.push_back(d);
        adjusted.bounds.expand(p);
    }
    path = std::move(adjusted);
}

void CampusLife::buildNetwork(const Run& initial) {
    // The navigator needs two real carriageways around the cedar island.
    // Ambient traffic offsets each direction from the original median, then
    // fitShuttle checks both full-width lanes against the raised stone rim.
    auto roads = city_->roads;
    Road *west = nullptr, *east = nullptr, *north = nullptr, *south = nullptr;
    for (auto& rd : roads) {
        if (rd.id == "404874360")
            west = &rd;
        if (rd.id == "mingde-east")
            east = &rd;
        if (rd.id == "mingde-cedar-north")
            north = &rd;
        if (rd.id == "mingde-cedar-south")
            south = &rd;
    }
    if (west && east && north && south && north->points.size() > 2 &&
        north->points.size() == south->points.size()) {
        for (size_t i = 1; i < north->points.size(); ++i) {
            const V mid = (north->points[i] + south->points[i]) * 0.5;
            if (i + 1 == north->points.size() || i % 6 == 0)
                west->points.push_back(mid);
        }
        for (V p : east->points)
            if (!lifeNear(p, west->points.back()))
                west->points.push_back(p);
        north->points.clear();
        south->points.clear();
        east->points.clear();
    }
    shuttleLine(initial, roads);
    std::vector<bool> used(roads.size(), false);
    for (size_t i = 0; i < roads.size(); ++i) {
        const Road& rd = roads[i];
        if (used[i] || rd.points.size() < 2)
            continue;
        const auto& kind = rd.kind;
        const bool walking = kind == "path" || kind == "footway" || kind == "pedestrian";
        const bool cycling = kind == "cycleway";
        const bool service = kind == "service" || kind == "residential" || kind == "unclassified";
        const bool arterial = kind == "trunk" || kind == "primary" || kind == "secondary" ||
                              kind == "tertiary" || kind == "motorway";
        if (!walking && !cycling && !service && !arterial)
            continue;
        used[i] = true;
        auto points = rd.points;
        // Stitch compatible way fragments before lane offsets so walkers can
        // use bridges and bikes follow the full campus avenue through the cut.
        for (int side : {1, -1}) {
            while (!lifeNear(points.front(), points.back())) {
                const V anchor = side > 0 ? points.back() : points.front();
                const V tangent =
                    side > 0 ? (anchor - points[points.size() - 2]).unit() : (anchor - points[1]).unit();
                size_t best = roads.size();
                bool reverse = false;
                double score = 0.64;
                for (size_t j = 0; j < roads.size(); ++j) {
                    if (used[j])
                        continue;
                    const auto& other = roads[j];
                    if (other.points.size() < 2)
                        continue;
                    const bool sameStreet =
                        arterial && !rd.name.empty() && other.name == rd.name &&
                        (other.kind == "primary" || other.kind == "secondary" || other.kind == "tertiary");
                    if (!sameStreet && (other.kind != kind || std::abs(other.width - rd.width) > 0.29))
                        continue;
                    if (arterial && other.name != rd.name)
                        continue;
                    const auto& z = other.points;
                    const bool start = lifeNear(z.front(), anchor);
                    if (!start && !lifeNear(z.back(), anchor))
                        continue;
                    if (arterial && start != (side > 0))
                        continue;
                    const V next = start ? z[1] : z[z.size() - 2];
                    const double priority = tangent.dot((next - anchor).unit());
                    if (priority > score) {
                        best = j;
                        score = priority;
                        reverse = start != (side > 0);
                    }
                }
                if (best == roads.size())
                    break;
                auto more = roads[best].points;
                if (reverse)
                    std::reverse(more.begin(), more.end());
                if (side > 0)
                    points.insert(points.end(), more.begin() + 1, more.end());
                else
                    points.insert(points.begin(), more.begin(), more.end() - 1);
                used[best] = true;
            }
        }
        const double w = rd.width;
        if (arterial) {
            const double cruise = w > 11.0 ? 14.6 : w > 10.0 ? 11.7 : 9.8;
            // Major roads here are digitized as individual directional ways.
            route(LifeKind::Car, points, w >= 11.0 ? -2.16 : -1.26, cruise);
            if (w > 10.2)
                route(LifeKind::Car, points, 1.82, cruise * 0.89);
            if (kind == "secondary" || kind == "tertiary")
                route(LifeKind::Walker, points, 0.5 * w + 1.49, 1.35, 0.46);
            continue;
        }
        const bool main = service && w > 7.0;
        for (int dir = 0; dir < 2; ++dir) {
            if (dir)
                std::reverse(points.begin(), points.end());
            if (walking) {
                route(LifeKind::Walker, points, std::min(0.62, w * 0.22), 1.42,
                      rd.id == "gatewalk" || rd.id == "library" || rd.id == "square" ? 2.8 : 1.3);
            } else if (cycling) {
                route(LifeKind::Rider, points, 0.82, 5.7, 1.25);
            } else {
                route(LifeKind::Walker, points, 0.5 * w + 1.46, 1.37, main ? 1.0 : 0.63);
                route(LifeKind::Rider, points, 0.5 * w - 0.83, main ? 5.42 : 4.55, main ? 1.0 : 0.6);
            }
        }
    }
    // The athletics ovals were generated with two 64-segment semicircles
    // and two straights. Derive the actual direction and dimensions from City.
    for (const auto& sport : city_->sports) {
        auto points = sport.pts;
        if (points.size() < 65)
            continue;
        const V span = sport.bounds.high - sport.bounds.low;
        if (span.x < 80 || span.z < 145 || span.x > 160 || span.z > 220)
            continue;
        double winding = 0.0;
        for (size_t j = 0; j < points.size(); ++j)
            winding += points[j].cw().dot(points[(j + 1) % points.size()]);
        if (winding > 0)
            std::reverse(points.begin(), points.end());
        for (double off : {-2.15, -4.58, -7.03, -8.27})
            route(LifeKind::Runner, points, off, 3.32, 1.0, true);
    }
    for (const auto& path : city_->paths) {
        std::vector<V> points;
        std::vector<double> heights;
        for (const auto& p : path) {
            points.push_back(p.p);
            heights.push_back(p.h);
        }
        for (int side = 0; side < 2; ++side) {
            route(LifeKind::Walker, points, 0.388, 1.19, 1.38, false, heights);
            std::reverse(points.begin(), points.end());
            std::reverse(heights.begin(), heights.end());
        }
    }
    // These paved walks sit behind the existing pavement lanes. Append
    // them after all street and station routes, only on the surveyed map.
    // Keep the usual actor budget for the garden, Qinyuan and the crossings.
    if (std::any_of(roads.begin(), roads.end(), [](const Road& r) { return r.id == "changwang-entrance"; })) {
        // Swing in from the trees and pass in front of the three risers.
        route(LifeKind::Walker,
              {{-2025.473, 185.2},
               {-2028.5928, 183.8682},
               {-2030.5243, 181.9694},
               {-2032.3460, 171.4256},
               {-2030.9719, 169.1585},
               {-2028.924, 167.1}},
              0.0, 1.29, 3.35, false, {}, 48.0);
    }
    if (std::any_of(city_->labels.begin(), city_->labels.end(),
                    [](const PointOfInterest& p) { return p.name == "文园社区"; })) {
        // Follow the paving joints in front of Houzhen's two bicycle rows.
        route(LifeKind::Walker, {{-3094.3763, 293.9409}, {-3054.3665, 297.8461}, {-3041.75, 299.11}}, 0.0, 1.32,
              1.06, false, {}, 48.0);
    }
}

bool CampusLife::placeOnRoute(const RouteState& state, double s, double side, double prevH, Pose& out,
                              bool first) const {
    const Path& path = network_[state.path];
    double hint = 0.055;
    const V center = path.sample(s, &hint), direction = path.tangent(s) * double(state.direction);
    if (direction.size2() < 0.75)
        return false;
    const V p = center + direction.cw() * side;
    if (first && path.heights.empty()) {
        for (const Cut& cut : city_->cuts) {
            const V from = p - cut.center;
            if (from.size2() > 6700.0)
                continue;
            V axis;
            const V q = cut.local(p, &axis);
            if (std::abs(direction.dot(axis)) > 0.78 && std::abs(q.z) < cut.w && std::abs(q.x) < cut.end())
                hint = cut.level(q.x);
        }
    }
    const LifeBody body = lifeBody(path.kind);
    // On street-level routes check the full headroom beneath station ramps.
    // A deck too low to walk under is a barrier even if we cannot step onto it.
    const double headroom = path.heights.empty() ? body.height + 0.33 : 0.55;
    const Floor floor = city_->ground(p, first ? hint : prevH, headroom);
    if (floor.wet || (!first && std::abs(floor.h - prevH) > 0.46))
        return false;
    if (path.kind == LifeKind::Shuttle && !city_->busFits(p, direction.yaw(), floor.h))
        return false;
    if (path.kind == LifeKind::Rider && !city_->scooterFits(p, direction.yaw(), floor.h))
        return false;
    if (floor.h > 5.5 && city_->gateAt({p, floor.h, 0.0}, 0.49) >= 0)
        return false;
    if (!path.heights.empty()) {
        if (std::abs(floor.h - hint) > 0.27)
            return false;
    } else if (floor.platform && floor.h > 0.21)
        return false;
    if (path.kind == LifeKind::Runner && !floor.track)
        return false;
    auto clear = [&](V q) {
        return !city_->blocked(q, floor.h, body.radius + 0.018, body.height);
    };
    if (!clear(p))
        return false;
    if (body.extent > 0.0) {
        for (double sign : {-1.0, 1.0}) {
            const V probe = p + direction * (sign * body.extent);
            const Floor other = city_->ground(probe, floor.h, headroom);
            if (!clear(probe) || other.wet || (other.platform && other.h > floor.h + 0.22))
                return false;
            if (body.extent > 1.0 && !clear(p + direction * (sign * body.extent * 0.5)))
                return false;
        }
    }
    out = {p, floor.h, direction.yaw()};
    return true;
}

bool CampusLife::occupied(const Run& run, const LifeActor& actor, const Pose& candidate, double margin) const {
    const LifeBody body = lifeBody(actor.kind);
    if (run.driving < 0 && lifeTouch(candidate, body, run.player, lifeBody(LifeKind::Walker), margin + 0.12))
        return true;
    for (const Vehicle& car : run.cars) {
        if (car.sunk || (candidate.p - car.pose.p).size2() > 144.0)
            continue;
        if (people::target(actor.kind)) {
            const double clearance = actor.reaction.returning ? 0.003 : 0.082;
            if (people::cast(car, car.pose, car.pose, actor.kind, candidate, candidate, margin + clearance)
                    .hit())
                return true;
            continue;
        }
        LifeBody other{};
        other.radius = car.halfWidth();
        other.extent = car.halfLength() - other.radius;
        other.height = car.height();
        if (lifeTouch(candidate, body, car.pose, other, margin + 0.082))
            return true;
    }
    for (const auto& it : actors) {
        if (it.id == actor.id || (candidate.p - it.pose.p).size2() > 144.0)
            continue;
        if (lifeTouch(candidate, body, it.pose, lifeBody(it.kind), margin + 0.038))
            return true;
    }
    return false;
}

bool CampusLife::spawn(const Spawn& marker, const Run& run) {
    const Path& path = network_[marker.path];
    const LifeBody body = lifeBody(path.kind);
    RouteState s;
    s.path = marker.path;
    const bool ped = lifePed(path.kind), walking = path.kind == LifeKind::Walker;
    s.s = path.bound(marker.s + (randomUnit() - 0.5) * (ped ? 4.0 : 9.0));
    if (!path.loop)
        s.s = clamp(s.s, 2.0, path.length() - (ped ? 4.0 : path.kind == LifeKind::Rider ? 11.0 : 35.0));
    s.cruise = path.pace * mix(0.82, 1.15, randomUnit());
    s.bias = (randomUnit() - 0.5) * (walking ? 0.41 : ped ? 0.16 : 0.22);
    if (!path.heights.empty())
        s.bias *= 0.23;
    s.nextLook = randomUnit() * 0.12;
    s.nextRest = walking ? mix(13.0, 48.0, randomUnit()) : mix(48.0, 116.0, randomUnit());
    if (!path.stops.empty()) {
        auto it = std::upper_bound(path.stops.begin(), path.stops.end(), s.s + 12.0);
        s.stop = it == path.stops.end() ? path.stops.front() : *it;
    }
    LifeActor out;
    out.kind = path.kind;
    out.variant = static_cast<int>(randomUnit() * 8.0);
    out.gait = randomUnit() * tau;
    out.id = serial_;
    bool valid = false;
    for (double side : {s.bias, s.bias - 0.57, s.bias + 0.51}) {
        if (std::abs(side) > 0.3 && !path.heights.empty())
            continue;
        if (!placeOnRoute(s, s.s, side, 0.055, out.pose, true))
            continue;
        if (occupied(run, out, out.pose, ped ? 0.69 : lifeMotor(path.kind) ? 3.4 : 1.52))
            continue;
        valid = true;
        // Avoid placing someone immediately in front of a tree or a parked car.
        for (double step : {0.81, 2.06, ped ? 3.4 : 5.6}) {
            Pose probe;
            if (!placeOnRoute(s, s.s + step, side, 0.055, probe, true) || occupied(run, out, probe, 0.103)) {
                valid = false;
                break;
            }
        }
        if (valid) {
            s.side = s.sideGoal = side;
            break;
        }
    }
    if (!valid)
        return false;
    const auto player = run.focus();
    const V vec = out.pose.p - player.p;
    // The spawn jitter can move the final pose outside the sampled radius.
    const double limit = path.spawnRadius > 0.0 ? path.spawnRadius : lifeRadius(path.kind);
    if (vec.size2() < (ped ? 2.5 * 2.5 : 12.0 * 12.0) || vec.size2() > limit * limit)
        return false;
    for (const auto& other : actors) {
        if (other.kind != path.kind || std::abs(other.pose.h - out.pose.h) > 2.0)
            continue;
        const double gap = path.kind == LifeKind::Car      ? 14.0
                           : path.kind == LifeKind::Rider  ? 6.6
                           : path.kind == LifeKind::Runner ? 4.7
                                                           : 2.21;
        if ((other.pose.p - out.pose.p).size2() < gap * gap)
            return false;
    }
    if (walking && path.heights.empty() && randomUnit() < 0.11)
        s.rest = mix(1.2, 5.4, randomUnit());
    out.speed = s.speedGoal = s.rest > 0 ? 0.0 : s.cruise * 0.91;
    if (body.axle > 0.0)
        out.spin = randomUnit() * tau;
    actors.push_back(out);
    state_.push_back(s);
    if (++serial_ == 0)
        ++serial_;
    return true;
}

void CampusLife::eraseAt(size_t index) {
    if (index + 1 != actors.size()) {
        actors[index] = actors.back();
        state_[index] = state_.back();
    }
    actors.pop_back();
    state_.pop_back();
}

void CampusLife::populate(const Run& run, bool initial) {
    const V eye = run.focus().p;
    std::array<int, 5> count{};
    for (size_t i = 0; i < actors.size();) {
        const auto& a = actors[i];
        const double limit = lifeRadius(a.kind);
        const double d2 = (a.pose.p - eye).size2();
        if (d2 > limit * limit || (state_[i].blocked > 10.4 && d2 > 54.0 * 54.0)) {
            eraseAt(i);
            continue;
        }
        ++count[static_cast<size_t>(a.kind)];
        ++i;
    }
    for (auto& list : places_)
        list.clear();
    Spawn court{};
    double trackDistance2 = 1.0e9;
    for (size_t i = 0; i < network_.size(); ++i) {
        const Path& path = network_[i];
        const bool ped = lifePed(path.kind);
        const double radius =
            path.spawnRadius > 0.0 ? path.spawnRadius : lifeRadius(path.kind) - (ped ? 17.0 : 12.0);
        if (!path.bounds.near(eye, radius))
            continue;
        const double spacing = ped ? 7.4 : path.kind == LifeKind::Rider ? 12.0 : 18.0;
        const double nearest = initial ? (ped ? 4.0 : 13.0) : (ped ? 36.0 : 62.0);
        auto& places = places_[static_cast<size_t>(path.kind)];
        for (size_t j = 1; j < path.points.size(); ++j) {
            const V a = path.points[j - 1], v = path.points[j] - a;
            const double len = path.distance[j] - path.distance[j - 1];
            const double axis = (eye - a).dot(v) / len;
            const double cross2 = std::max(0.0, (eye - a).size2() - axis * axis);
            if (cross2 >= radius * radius)
                continue;
            const double span = std::sqrt(radius * radius - cross2);
            const double lo = std::max(0.0, axis - span), hi = std::min(len, axis + span);
            if (hi <= lo)
                continue;
            const int samples = std::max(1, static_cast<int>(std::ceil((hi - lo) / spacing)));
            for (int k = 0; k < samples; ++k) {
                const double along = mix(lo, hi, (k + 0.5) / samples);
                const double d2 = cross2 + (along - axis) * (along - axis);
                if (path.kind == LifeKind::Runner)
                    trackDistance2 = std::min(trackDistance2, d2);
                if (d2 < nearest * nearest)
                    continue;
                const double progress = path.distance[j - 1] + along;
                if (!path.loop && progress > path.length() - (ped                            ? 3.0
                                                              : path.kind == LifeKind::Rider ? 9.0
                                                                                             : 29.0))
                    continue;
                const double frontFactor = (!initial && along > axis) ? 0.35 : 1.0;
                const double distanceBias = initial ? (ped ? 640.0 : 1940.0) : 6400.0;
                double score = path.preference * frontFactor * (hi - lo) / (samples * (d2 + distanceBias));
                if (!path.heights.empty() && run.focus().h > 1.0)
                    score *= 4.0;
                const double sum = places.empty() ? 0.0 : places.back().weight;
                places.push_back({i, progress, sum + score});
                if (!initial && path.spawnRadius > 0.0 && court.weight <= 0.0)
                    court = places.back();
            }
        }
    }
    const double hour = run.skytime / 60.0;
    const bool night = hour < 5.5 || hour > 23.0;
    const int running = trackDistance2 < 125.0 * 125.0 ? (night ? 2 : trackDistance2 < 67.0 * 67.0 ? 7 : 4) : 0;
    const std::array<int, 5> quota = {night ? 9 - running : 24 - running, running, night ? 3 : 8, night ? 0 : 1,
                                      night ? 5 : 10};
    // Reserve buses, runners and traffic before adding riders and walkers.
    for (size_t k : {size_t{3}, size_t{1}, size_t{4}, size_t{2}, size_t{0}}) {
        const auto& places = places_[k];
        if (places.empty())
            continue;
        int retries = 0;
        const int maxTrials = initial ? 92 : 24;
        while (count[k] < quota[k] && retries < maxTrials) {
            if (k <= 1 && count[0] + count[1] >= 24)
                break;
            const double draw = randomUnit() * places.back().weight;
            const auto it =
                std::lower_bound(places.begin(), places.end(), draw,
                                 [](const Spawn& candidate, double key) { return candidate.weight < key; });
            if (it != places.end() && spawn(*it, run)) {
                ++count[k];
                retries = 0;
            } else
                ++retries;
        }
    }
    // Someone walking here may have filled the street budget long ago.
    // Prefer an ordinary walker past the draw limit. In dense areas every
    // street can be closer than that. A distant pedestrian screened by a
    // building at both camera heights can free a slot without a visible pop.
    if (court.weight > 0.0 && !night && run.driving < 0 &&
        std::none_of(state_.begin(), state_.end(), [&](const RouteState& s) { return s.path == court.path; })) {
        size_t replace = actors.size();
        double farthest = 55.0 * 55.0;
        for (size_t i = 0; i < actors.size(); ++i) {
            const auto& a = actors[i];
            const auto& s = state_[i];
            const auto& path = network_[s.path];
            if (a.kind != LifeKind::Walker || s.interaction > 0.0 || a.reaction.active ||
                a.reaction.returning || a.reaction.swept || a.reaction.cooldown > 0.0 ||
                path.spawnRadius > 0.0 || !path.heights.empty())
                continue;
            const double distance = (a.pose.p - eye).size2();
            if (distance <= farthest)
                continue;
            if (distance <= 100.0 * 100.0) {
                const Pose head{a.pose.p, a.pose.h + 1.85};
                const double h = run.focus().h;
                if (city_->cameraFraction({eye, h + 1.65}, head, 0.) > .94 ||
                    city_->cameraFraction({eye, h + 3.6}, head, 0.) > .94)
                    continue;
            }
            farthest = distance;
            replace = i;
        }
        if (replace < actors.size() && spawn(court, run))
            eraseAt(replace);
    }
    focus_ = eye;
    refresh_ = 0.58;
    primed_ = true;
}

void CampusLife::plan(const Run& run, const LifeActor& actor, RouteState& s) {
    const Path& path = network_[s.path];
    const LifeBody body = lifeBody(actor.kind);
    const bool ped = lifePed(actor.kind);
    const double speed = actor.speed;
    const double dir = double(s.direction);
    s.nextLook = 0.105 + randomUnit() * 0.047;
    s.speedGoal = s.cruise;
    const auto slowTo = [&](double gap) {
        s.speedGoal = std::min(s.speedGoal, std::sqrt(2.0 * body.brake * std::max(0.0, gap)));
    };
    if (!path.loop) {
        const double remaining = s.direction > 0 ? path.length() - s.s : s.s;
        if (remaining < 0.67 && speed < 0.74 && !lifeMotor(actor.kind)) {
            s.direction = -s.direction;
            s.side = -s.side;
            s.sideGoal = s.side;
            s.rest = mix(0.9, 2.35, randomUnit());
            s.sinceRest = 0.0;
            s.speedGoal = 0;
            return;
        }
        // The end of a disconnected arterial is often the centre of a
        // crossing road. Queue before its stop line, never across that road.
        const double reserve = lifeMotor(actor.kind) ? 10.2 + speed * 0.16 : 0.35;
        slowTo(remaining - reserve);
    }
    if (!path.stops.empty()) {
        double remaining = s.stop - s.s;
        if (remaining < -4.0)
            remaining += path.length();
        if (remaining < 0.81 && speed < 0.95) {
            auto next = std::upper_bound(path.stops.begin(), path.stops.end(), s.stop + 0.01);
            s.stop = next == path.stops.end() ? path.stops.front() : *next;
            s.rest = mix(3.2, 5.7, randomUnit());
            s.speedGoal = 0;
            return;
        }
        slowTo(remaining - 0.26 - speed * 0.151);
    }
    if (!ped) {
        const double ahead = std::max(3.2, speed * 0.98);
        const double bend = std::abs(turn(path.tangent(s.s + dir * ahead).yaw() - path.tangent(s.s).yaw()));
        if (bend > 0.13) {
            const double corner = std::sqrt(2.7 * ahead / bend);
            s.speedGoal = std::min(s.speedGoal, corner);
        }
    }
    // Evaluate a narrow fan of lateral choices. Separate right-hand streams by
    // preferring small displacements to the right when two walkers meet.
    const double range = (ped ? 1.24 : 2.5) + speed * 0.53 + speed * speed / (2.0 * body.brake);
    // A sharp turn can sweep the tail into a stopped bike even when the
    // nose is clear. On first resistance sample that near arc more densely.
    const double step = s.blocked > 0.059 ? 0.18 : ped ? 0.51 : lifeMotor(actor.kind) ? 1.68 : 0.84;
    double best = -1.0e9, clearance = 0.0, chosen = s.side;
    const double space = !path.heights.empty() ? 0.59 : ped ? 0.73 : lifeMotor(actor.kind) ? 1.29 : 0.91;
    for (double change : {0.0, 1.0, -1.0, 2.0, -2.0}) {
        double option = s.bias + change * space;
        if (!path.heights.empty() && std::abs(change) > 1.0)
            continue;
        double clear = range;
        for (double d = step; d < range + step * 0.2; d += step) {
            const double factor = std::min(1.0, d / std::max(0.62, speed * 0.89));
            Pose test;
            if (!placeOnRoute(s, s.s + dir * d, mix(s.side, option, factor), actor.pose.h, test, true) ||
                occupied(run, actor, test, ped ? 0.133 : 0.26)) {
                clear = d;
                break;
            }
        }
        // A small cost for weaving keeps an actor on its current line while
        // actually passing an obstacle, then allows a gradual return.
        const double value = clear - 0.11 * std::abs(option - s.side) - 0.087 * std::abs(option);
        if (value > best) {
            best = value;
            chosen = option;
            clearance = clear;
        }
        if (change == 0.0 && clear >= range - 0.001)
            break;
    }
    s.sideGoal = chosen;
    if (clearance < range - 0.001) {
        slowTo(clearance - (ped ? 0.475 : lifeMotor(actor.kind) ? 1.85 : 0.92));
        if ((ped && clearance < 0.62) || (!ped && clearance <= step + 0.01))
            s.speedGoal = 0.0;
    }

    // Yield to the user's predicted crossing as well as their current body.
    // A student steps aside when possible. Traffic eases off before the
    // user's trajectory reaches the lane. Different bridge levels stay separate.
    const Pose& focus = run.focus();
    const V relative = focus.p - actor.pose.p;
    if (relative.size2() > 50.0 * 50.0 || std::abs(focus.h - actor.pose.h) > 2.8)
        return;
    const V playerMotion = run.driving < 0 ? run.walking : run.cars[run.driving].vel;
    if (playerMotion.size2() < 0.16)
        return;
    const V heading = front(actor.pose.ang), difference = playerMotion - heading * speed;
    const double encounter = clamp(-relative.dot(difference) / std::max(0.001, difference.size2()), 0.0, 1.75);
    if (encounter < 0.025 && relative.size2() > 36.0)
        return;
    LifeBody playerBody = lifeBody(LifeKind::Walker);
    if (run.driving >= 0) {
        const Vehicle& driver = run.cars[run.driving];
        playerBody.radius = driver.halfWidth();
        playerBody.extent = driver.halfLength() - playerBody.radius;
        playerBody.height = driver.height();
    }
    Pose nearActor = actor.pose, nearPlayer = focus;
    nearActor.p += heading * (speed * encounter);
    nearPlayer.p += playerMotion * encounter;
    if (!lifeTouch(nearActor, body, nearPlayer, playerBody, 0.62))
        return;
    const bool following = playerMotion.unit().dot(heading) > 0.74 && relative.dot(heading) < 0.0;
    const bool parallel = std::abs(playerMotion.unit().dot(heading)) > 0.77;
    if (ped || parallel) {
        // Hold the space until the complete passing body (including its rear)
        // has cleared. Measure lateral targets from the lane centre.
        const double across = heading.cw().dot(nearPlayer.p - nearActor.p);
        const double lean = across > 0.0 ? -1.0 : 1.0;
        const double clearanceNeeded = body.radius + playerBody.radius + (ped ? 0.31 : 0.48);
        const double maxShift = !path.heights.empty() ? 0.76 : ped ? 1.73 : 2.76;
        for (double sign : {lean, -lean}) {
            const double candidate = clamp(s.side + across + sign * clearanceNeeded, -maxShift, maxShift);
            if (std::abs(s.side + across - candidate) < body.radius + playerBody.radius + 0.09)
                continue;
            Pose checkPose;
            if (!placeOnRoute(s, s.s + dir * 0.51, candidate, actor.pose.h, checkPose, true))
                continue;
            if (occupied(run, actor, checkPose, 0.04))
                continue;
            s.yieldSide = candidate;
            s.yieldTime = 0.77;
            s.sideGoal = candidate;
            return;
        }
    }
    if (!following)
        slowTo(speed * std::max(0.0, encounter - 0.62));
}

void CampusLife::pauseActor(uint32_t id, double seconds) {
    for (size_t i = 0; i < actors.size() && i < state_.size(); ++i)
        if (actors[i].id == id) {
            if (actors[i].kind == LifeKind::Walker || actors[i].kind == LifeKind::Runner)
                state_[i].interaction = std::max(state_[i].interaction, seconds);
            break;
        }
}

// Rejoin the nearest accessible part of this same route. Searching once
// on landing avoids a snap back to the old sample, or a straight-line
// shortcut through a corner. Recheck each step since a car can park here.
void CampusLife::returnToPath(const Run& run, LifeActor& a, RouteState& s, double dt) {
    const auto& path = network_[s.path];
    auto& hit = a.reaction;
    const bool rider = a.kind == LifeKind::Rider;
    auto routeAt = [&](double along, double side, Pose& p) {
        return placeOnRoute(s, along, side, a.pose.h, p) && !occupied(run, a, p);
    };
    if (!hit.hasGoal) {
        s.nextLook -= dt;
        if (s.nextLook > 0.0)
            return;
        s.nextLook = 0.37;

        // Test the shortest walks first. A busy corner can block many
        // candidates. Bound the clear-line probes per frame and resume
        // the search on a later frame instead of spiking on landing.
        struct Option {
            double d2, along, side;
        };

        std::array<Option, 195> choices;
        size_t count = 0;
        const double span = path.heights.empty() ? (rider ? 2.1 : 1.65) : 0.52;
        for (int j = -32; j <= 32; ++j) {
            const double along = path.bound(s.s + j * 0.625);
            const V offset = a.pose.p - path.sample(along);
            const V axis = path.tangent(along).cw() * double(s.direction);
            const double preferred = clamp(offset.dot(axis), -span, span);
            for (double side : {preferred, s.side, 0.0}) {
                if (count && choices[count - 1].along == along &&
                    std::abs(choices[count - 1].side - side) < 0.01)
                    continue;
                choices[count++] = {(offset - axis * side).size2(), along, side};
            }
        }
        std::sort(choices.begin(), choices.begin() + count,
                  [](const Option& left, const Option& right) { return left.d2 < right.d2; });
        int budget = 110;
        while (hit.nextChoice < count && budget > 0) {
            const auto& option = choices[hit.nextChoice++];
            Pose end;
            budget -= 3;
            if (!routeAt(option.along, option.side, end))
                continue;
            const int n = std::max(1, int(std::ceil(std::sqrt(option.d2) / 0.15)));
            double h = a.pose.h;
            bool open = true;
            for (int i = 1; i <= n; ++i) {
                Pose probe = people::tween(a.pose, end, double(i) / n);
                --budget;
                if (!people::step(run, a, probe, h, 0.0, nullptr)) {
                    open = false;
                    break;
                }
                h = probe.h;
            }
            if (!open)
                continue;
            s.s = option.along;
            s.side = s.sideGoal = option.side;
            hit.hasGoal = true;
            hit.nextChoice = 0;
            break;
        }
        if (!hit.hasGoal) {
            if (hit.nextChoice >= count) {
                hit.nextChoice = 0;
                s.blocked += 0.37;
            } else
                s.nextLook = 0.065;
            return;
        }
    }
    Pose goal;
    if (!routeAt(s.s, s.side, goal)) {
        hit.hasGoal = false;
        a.speed = 0.0;
        return;
    }
    const V delta = goal.p - a.pose.p;
    const double dist = delta.len(), step = std::min(dt * (rider ? 2.46 : 1.62), dist);
    Pose next = a.pose;
    next.p += delta.unit() * step;
    const double face = dist > 0.26 && !rider ? delta.yaw() : goal.ang;
    next.ang = turn(next.ang + clamp(turn(face - next.ang), -3.5 * dt, 3.5 * dt));
    if (!people::step(run, a, next, a.pose.h, 0.0, nullptr) || occupied(run, a, next)) {
        hit.hasGoal = false;
        s.blocked += dt;
        a.speed = 0.0;
        return;
    }
    a.pose = next;
    a.speed = step / std::max(dt, 0.000001);
    a.braking = false;
    if (rider)
        a.spin = turn(a.spin + step / 0.245);
    else
        a.gait = turn(a.gait + tau * step / 1.594);
    if (dist <= step + 0.0001 && std::abs(turn(goal.ang - next.ang)) < 0.001) {
        hit.returning = false;
        hit.hasGoal = false;
        s.blocked = s.nextLook = s.speedGoal = 0.0;
        a.speed = 0.0;
    }
}

void CampusLife::advance(const Run& run, LifeActor& a, RouteState& s, double dt) {
    auto& hit = a.reaction;
    if (hit.active || hit.swept) {
        s.interaction = s.rest = s.yieldTime = s.reverseTime = s.nextLook = s.blocked = 0.0;
        if (!hit.swept)
            people::advance(run, a, dt);
        return;
    }
    if (hit.cooldown > 0.0) {
        bool clear = true;
        if (run.driving >= 0) {
            const auto& car = run.cars[run.driving];
            clear = !people::cast(car, car.pose, car.pose, a.kind, a.pose, a.pose, 0.53).hit();
        }
        hit.cooldown = std::max(clear ? 0.0 : 0.12, hit.cooldown - dt);
    }
    if (hit.returning) {
        returnToPath(run, a, s, dt);
        return;
    }
    if (s.interaction > 0.0) {
        s.interaction = std::max(0.0, s.interaction - dt);
        s.nextLook = s.speedGoal = a.speed = 0.0;
        return;
    }
    const Path& path = network_[s.path];
    const LifeBody body = lifeBody(a.kind);
    const bool ped = lifePed(a.kind);
    if (s.rest > 0.0) {
        s.rest = std::max(0.0, s.rest - dt);
        s.speedGoal = 0.0;
        s.nextLook = 0.0;
    } else {
        s.nextLook -= dt;
        if (s.nextLook <= 0.0)
            plan(run, a, s);
        if (a.kind == LifeKind::Walker && path.heights.empty()) {
            s.sinceRest += dt;
            if (s.sinceRest > s.nextRest) {
                s.rest = mix(1.1, 4.5, randomUnit());
                s.sinceRest = 0.0;
                s.nextRest = mix(26.0, 63.0, randomUnit());
                s.speedGoal = 0.0;
            }
        }
    }
    if (s.yieldTime > 0.0) {
        s.yieldTime = std::max(0.0, s.yieldTime - dt);
        s.sideGoal = s.yieldSide;
    }
    // A bike waiting across the path of a turning shuttle can roll back to
    // clear its swept tail. Only back up along an already validated lane.
    if (s.reverseTime <= 0.0 && s.blocked > 0.62 && a.kind == LifeKind::Rider) {
        for (const auto& vehicle : actors) {
            if (!lifeMotor(vehicle.kind) || vehicle.speed > 1.1 || std::abs(vehicle.pose.h - a.pose.h) > 1.7)
                continue;
            if ((vehicle.pose.p - a.pose.p).size2() < 5.3 * 5.3) {
                s.reverseTime = 1.05;
                break;
            }
        }
    }
    const bool backing = s.reverseTime > 0.0;
    if (backing) {
        s.reverseTime -= dt;
        s.nextLook = 0.0;
        s.sideGoal = s.side;
        if (s.reverseTime <= 0.0)
            s.rest = 1.18;
    }
    const double prevSpeed = a.speed;
    a.speed =
        backing ? 0.0 : approach(a.speed, s.speedGoal, (a.speed < s.speedGoal ? body.accel : body.brake) * dt);
    double increment = backing ? -dt * 1.16 : (prevSpeed + a.speed) * 0.5 * dt;
    if (ped && run.driving >= 0 && path.heights.empty()) {
        // A pedestrian crossing the player's lane must clear the entire lane.
        // Someone waiting at the end of a footpath can step back to the kerb.
        const Vehicle& car = run.cars[run.driving];
        const V gap = a.pose.p - car.pose.p;
        if (gap.size2() < 68.0 * 68.0 && std::abs(a.pose.h - car.pose.h) < 1.86 && car.vel.size2() > 4.0) {
            const V lane = car.vel.unit(), across = lane.cw();
            const double lead = gap.dot(lane), away = gap.dot(across);
            const double crossRate = across.dot(path.tangent(s.s)) * double(s.direction);
            const double edge =
                car.halfWidth() + body.radius + 0.49 +
                std::abs(front(car.pose.ang).dot(across)) * (car.halfLength() - car.halfWidth());
            if (lead > -car.halfLength() - 0.38 && lead < car.vel.len() * 1.6 + car.halfLength() &&
                std::abs(crossRate) > 0.51 && std::abs(away) < edge + 1.3) {
                if (std::abs(away) < edge) {
                    const double escape = std::min(2.14 * dt, (edge - std::abs(away)) / std::abs(crossRate));
                    increment = std::copysign(escape, away * crossRate);
                    a.speed = escape / dt;
                } else if (away * crossRate < 0.0) {
                    increment = 0.0;
                    a.speed = 0.0;
                }
                s.sideGoal = s.side;
            }
        }
    }
    if (!path.stops.empty()) {
        const double gap = path.bound(s.stop - s.s);
        if (increment >= gap) {
            increment = gap;
            a.speed = 0.0;
            s.nextLook = 0.0;
        }
    }
    const double next = path.bound(s.s + double(s.direction) * increment);
    const double lateralRate = s.yieldTime > 0.0   ? (ped ? 1.78 : 1.94)
                               : ped               ? 1.24
                               : lifeMotor(a.kind) ? 1.47
                                                   : 1.31;
    const double offset = approach(s.side, s.sideGoal, lateralRate * dt);
    Pose dest;
    const auto canMove = [&](double along, double side) {
        if (!placeOnRoute(s, along, side, a.pose.h, dest) || occupied(run, a, dest))
            return false;
        if (run.driving >= 0 && people::target(a.kind)) {
            const auto& car = run.cars[run.driving];
            if (!car.sunk && people::cast(car, car.pose, car.pose, a.kind, a.pose, dest, 0.015).hit())
                return false;
        }
        return true;
    };
    bool movable = canMove(next, offset);
    double targetSide = offset, newS = next;
    if (!movable && std::abs(s.side - offset) > 0.0001) {
        // Let a walker clear the obstacle laterally even when no forward step fits.
        if (canMove(next, s.side)) {
            movable = true;
            targetSide = s.side;
        } else if (!lifeMotor(a.kind) && canMove(s.s, offset)) {
            movable = true;
            newS = s.s;
            a.speed = 0.0;
        }
    }
    if (!movable && s.blocked > 0.19) {
        // A moving obstacle can close the last centimetres of a previously
        // feasible lane change. Probe both sides of this step before waiting.
        const double span = path.heights.empty() ? (ped ? 1.82 : lifeMotor(a.kind) ? 2.75 : 2.14) : 0.64;
        for (double sign : {1.0, -1.0}) {
            const double trial = s.side + sign * lateralRate * dt;
            if (std::abs(trial) > span || !canMove(next, trial))
                continue;
            targetSide = trial;
            s.sideGoal = clamp(trial + sign * 0.37, -span, span);
            s.nextLook = 0.116;
            movable = true;
            break;
        }
    }
    if (movable) {
        const V delta = dest.p - a.pose.p;
        const double dist = delta.len();
        const double change = turn(dest.ang - a.pose.ang);
        const double yawRate = ped ? 4.11 : a.kind == LifeKind::Rider ? 2.06 : 1.27;
        double heading = turn(a.pose.ang + clamp(change, -yawRate * dt, yawRate * dt));
        if (!ped && body.extent > 0.0) {
            // Use the grade under the wheels through the cut and compute
            // wheel roll from the actual distance travelled.
            const V axis = front(dest.ang) * (body.axle * 0.5);
            const double fore = city_->ground(dest.p + axis, dest.h, 0.86).h;
            const double aft = city_->ground(dest.p - axis, dest.h, 0.86).h;
            const double angle = std::atan2(fore - aft, body.axle);
            a.pitch = mix(a.pitch, clamp(angle, -0.55, 0.55), 1.0 - std::exp(-13.0 * dt));
            const double bend =
                turn(path.tangent(s.s + double(s.direction) * body.axle).yaw() - path.tangent(s.s).yaw());
            a.steer = approach(a.steer, clamp(bend, -0.58, 0.58), 1.9 * dt);
            if (a.speed > 0.12)
                heading = dest.ang;
            if (std::abs(turn(heading - dest.ang)) > 0.0001) {
                Pose rotated = dest;
                rotated.ang = heading;
                const V endOffset = front(heading) * body.extent;
                if (occupied(run, a, rotated) ||
                    city_->blocked(dest.p + endOffset, dest.h, body.radius, body.height) ||
                    city_->blocked(dest.p - endOffset, dest.h, body.radius, body.height))
                    heading = dest.ang;
            }
            if (a.kind == LifeKind::Rider && !city_->scooterFits(dest.p, heading, dest.h))
                heading = dest.ang;
            if (a.kind == LifeKind::Rider) {
                const double yaw = turn(heading - a.pose.ang) / std::max(dt, 0.00001);
                a.roll = mix(a.roll, riderBank(yaw, a.speed), 1.0 - std::exp(-dt * 7.1));
            }
            a.spin = turn(a.spin + (backing ? -dist : dist) / body.wheel);
        } else if (ped) {
            a.gait = turn(a.gait + tau * dist / (a.kind == LifeKind::Runner ? 2.51 : 1.594));
        }
        a.pose = dest;
        a.pose.ang = heading;
        const bool advanced = ped ? dist > 0.001 : std::abs(s.s - newS) > 0.001;
        s.side = targetSide;
        s.s = newS;
        if (advanced || s.rest > 0.0)
            s.blocked = 0.0;
        else
            s.blocked += dt;
    } else {
        a.speed = 0.0;
        s.blocked += dt;
    }
    if (s.blocked > 2.83 && !lifeMotor(a.kind) && a.kind != LifeKind::Runner) {
        s.direction = -s.direction;
        s.side = -s.side;
        s.sideGoal = s.side;
        s.rest = a.kind == LifeKind::Rider ? 1.68 : 0.84;
        s.blocked = 0.0;
        s.nextLook = 0.0;
    }
    if (a.kind == LifeKind::Rider && a.speed < 0.13)
        a.roll = approach(a.roll, 0.0, dt * 3.21);
    a.braking = !ped && (a.speed < 0.18 || prevSpeed > a.speed + 0.001);
}

void CampusLife::updateDetail(V eye) {
    std::array<std::pair<double, size_t>, 24> ranked{};
    size_t n = 0;
    for (size_t i = 0; i < actors.size(); ++i) {
        auto& a = actors[i];
        a.detailed = false;
        if (lifePed(a.kind) && n < ranked.size())
            ranked[n++] = {(a.pose.p - eye).size2(), i};
    }
    const auto top = std::min(size_t{6}, n);
    std::partial_sort(ranked.begin(), ranked.begin() + top, ranked.begin() + n);
    for (size_t i = 0; i < top; ++i)
        actors[ranked[i].second].detailed = true;
}

void CampusLife::tick(double dt, const Run& run) {
    const V eye = run.focus().p;
    if (!primed_ && network_.empty())
        buildNetwork(run);
    if (primed_ && (eye - focus_).size2() > 105.0 * 105.0)
        reset();
    dt = clamp(dt, 0.0, 0.25);
    refresh_ -= dt;
    if (!primed_ || refresh_ <= 0.0 || (eye - focus_).size2() > 13.0 * 13.0)
        populate(run, !primed_);
    if (dt > 0.0) {
        const int slices = std::max(1, static_cast<int>(std::ceil(dt * 36.0)));
        for (int j = 0; j < slices; ++j) {
            for (size_t i = 0; i < actors.size(); ++i) {
                auto& a = actors[i];
                const V previous = a.pose.p;
                advance(run, a, state_[i], dt / slices);
                a.motion =
                    a.reaction.active || a.reaction.swept ? V{} : (a.pose.p - previous) * (double(slices) / dt);
            }
        }
    }
    for (size_t i = actors.size(); i > 0; --i)
        if ((actors[i - 1].pose.p - eye).size2() > 200.0 * 200.0)
            eraseAt(i - 1);
    for (auto& a : actors)
        a.reaction.swept = false;
    updateDetail(eye);
}
} // namespace nl
