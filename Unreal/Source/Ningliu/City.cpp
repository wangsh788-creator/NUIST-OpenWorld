#include "CampusSim.h"

namespace nl {
namespace {
struct Reader {
    const uint8_t* at;
    size_t left;
    bool good = true;

    template <class T> T get() {
        if (left < sizeof(T)) {
            good = false;
            return T{};
        }
        T a;
        std::memcpy(&a, at, sizeof(a));
        at += sizeof(a);
        left -= sizeof(a);
        return a;
    }

    int count() {
        uint32_t n = get<uint32_t>();
        if (n > 1000000 || n > left + 1) {
            good = false;
            return 0;
        }
        return int(n);
    }

    double number() {
        float a = get<float>();
        if (!std::isfinite(a) || std::abs(a) > 1000000) {
            good = false;
            return 0;
        }
        return a;
    }

    V point() { return {number(), number()}; }

    std::string str() {
        size_t n = count();
        if (n > left) {
            good = false;
            return {};
        }
        std::string s((const char*)at, n);
        at += n;
        left -= n;
        return s;
    }

    Area shape() {
        Area a;
        int n = count();
        a.pts.reserve(n);
        for (int j = 0; j < n && good; j++) {
            a.pts.emplace_back(point());
            a.bounds.expand(a.pts.back());
        }
        return a;
    }
};

constexpr double Cell = 23;

int gridInt(double x) {
    return (int)std::floor(x / Cell);
}

uint64_t hashKey(int a, int b) {
    return (uint64_t(uint32_t(a)) << 32) | uint32_t(b);
}

V onLine(V p, V a, V b) {
    V v = b - a;
    return a + v * clamp((p - a).dot(v) / std::max(1e-9, v.size2()), 0, 1);
}
}

bool Area::contains(V p) const {
    if (!bounds.near(p) || pts.size() < 3)
        return false;
    V prev = pts.back();
    bool inside = false;
    for (V a : pts) {
        if (((a.z > p.z) != (prev.z > p.z)) && (p.x < a.x + (prev.x - a.x) * (p.z - a.z) / (prev.z - a.z)))
            inside = !inside;
        prev = a;
    }
    return inside;
}

namespace {
// Current campus.json rings, © OpenStreetMap contributors (ODbL). On the
// eastern parcel the campus property line extends past the two gatehouses
// and onto the S8 forecourt. Stop the service area at the modelled gates.
// Keeping this separately from the NL12/NL13 stream lets older saves and their
// original map data use the same restriction without modifying either file.
const std::array<Area, 2>& campusParcels() {
    static const auto parcels = [] {
        std::array<Area, 2> a;
        a[0].pts = {{-1500.79, 415.33},  {-1402.67, 411.6},   {-1385.45, 410.22}, {-1344.39, 404.9},
                    {-1178.75, 431.0},   {-1127.09, 158.87},  {-1111.79, 92.38},  {-1008.42, -116.06},
                    {-1032.19, -140.22}, {-1170.14, -136.44}, {-1287.1, -125.75}, {-1391.17, -109.77},
                    {-1483.22, -97.18},  {-1595.12, -69.51},  {-1757.23, -28.49}, {-1869.4, -1.2},
                    {-1840.97, 71.94},   {-1840.69, 80.9},    {-1819.85, 129.2},  {-1786.43, 193.74},
                    {-1783.12, 220.94},  {-1751.16, 276.54},
#include "WenchangEdge.inl"
                    {-1709.42, 475.61},  {-1617.76, 438.11},  {-1576.16, 423.14}, {-1545.05, 413.45}};
        a[1].pts = {
            {-3134.64, 149.29}, {-3143.87, 202.51}, {-3164.53, 294.15},  {-3171.93, 372.59}, {-3168.6, 421.0},
            {-3162.65, 462.35}, {-3143.78, 527.1},  {-3132.75, 558.6},   {-3119.69, 582.17}, {-3060.62, 685.25},
            {-2995.65, 801.79}, {-2899.95, 971.98}, {-2860.09, 1042.64}, {-2731.93, 967.78}, {-2445.54, 800.49},
            {-2278.69, 706.39}, {-2192.45, 671.91}, {-2083.96, 626.1},
        // The 1960 shops and the cross-campus drive stay on the campus side.
        // The six Meteorological Valley buildings front Longshan North Road.
#include "ValleyEdge.inl"
            {-1767.63, 306.81}, {-1808.78, 224.06}, {-1812.94, 196.86},  {-1840.96, 128.3},  {-1859.88, 81.49},
            {-1861.03, 72.53},  {-1866.49, 62.4},   {-1891.65, 4.17},    {-1962.58, 22.36},  {-2050.08, 39.47},
            {-2119.37, 47.02},  {-2160.06, 46.81},  {-2219.52, 46.51},   {-2367.71, 45.0},   {-2507.34, 57.08},
            {-2602.43, 69.18},  {-2699.76, 87.54},  {-2779.42, 93.57},   {-2898.64, 92.21},  {-2933.18, 91.81},
            {-3044.2, 81.24},   {-3095.03, 78.22}};
        for (auto& parcel : a)
            for (V p : parcel.pts)
                parcel.bounds.expand(p);
        return a;
    }();
    return parcels;
}
}

bool City::inCampus(V p, double margin) const {
    margin = std::max(0.0, margin);
    for (const Area& area : campusParcels()) {
        if (area.contains(p) && (margin == 0 || (area.closest(p) - p).size2() >= margin * margin))
            return true;
    }
    for (const auto& c : cuts) {
        if (c.contains(p, margin))
            return true;
    }
    return false;
}

bool City::inCampusAt(V p, double h) const {
    if (!inCampus(p) || !std::isfinite(h))
        return false;
    for (const auto& c : cuts) {
        if (h <= -0.93 || (p - c.center).size2() > 6400.0)
            continue;
        const V q = c.local(p);
        if (std::abs(q.x) < c.half && std::abs(q.z) <= c.w)
            return false;
    }
    return true;
}

bool City::busFits(V p, double yaw, double h) const {
    if (!(std::isnan(h) ? inCampus(p) : inCampusAt(p, h)))
        return false;
    const V f = front(yaw) * 2.91, r = right(yaw) * 0.99;
    for (double t : {-1.0, -0.5, 0.0, 0.5, 1.0}) {
        V center = p + f * t;
        if (!inCampus(center + r) || !inCampus(center - r))
            return false;
    }
    return true;
}

#include "CampusAccess.inl"

V Area::closest(V p) const {
    if (pts.empty())
        return p;
    double score = 1e20;
    V q = p, prev = pts.back();
    for (V a : pts) {
        V h = onLine(p, prev, a);
        double d = (p - h).size2();
        if (d < score) {
            score = d;
            q = h;
        }
        prev = a;
    }
    return q;
}

void City::add(V a, V b, double pad, int kind, int index) {
    int x0 = gridInt(std::min(a.x, b.x) - pad), z0 = gridInt(std::min(a.z, b.z) - pad);
    int x1 = gridInt(std::max(a.x, b.x) + pad), z1 = gridInt(std::max(a.z, b.z) + pad);
    if (int64_t(x1 - x0 + 1) * (z1 - z0 + 1) > 200000)
        return;
    for (int x = x0; x <= x1; x++)
        for (int z = z0; z <= z1; z++)
            grid[hashKey(x, z)].push_back({kind, index});
}

const std::vector<Obstacle>& City::query(V p) const {
    static const std::vector<Obstacle> empty;
    auto it = grid.find(hashKey(gridInt(p.x), gridInt(p.z)));
    return it == grid.end() ? empty : it->second;
}

#include "Arcade/Trace.inl"
#include "BreakGeometry.inl"

bool City::load(const uint8_t* data, size_t size) {
    if (size < 8)
        return false;
    bool profiled = std::memcmp(data, "NL13", 4) == 0;
    if (!profiled && std::memcmp(data, "NL12", 4) != 0)
        return false;
    *this = City{};
    Reader r{data + 4, size - 4};
    auto indexArea = [&](const Area& a, int kind, int idx, double pad = 0.0) {
        if (a.pts.size() >= 3)
            add(a.bounds.low, a.bounds.high, pad, kind, idx);
    };
    blocks.resize(r.count());
    for (int j = 0; j < (int)blocks.size(); ++j) {
        auto& b = blocks[j];
        b.outline = r.shape();
        b.top = r.number();
        b.bottom = r.number();
        indexArea(b.outline, 1, j, 3.7);
    }
    poles.resize(r.count());
    for (int j = 0; j < (int)poles.size(); ++j) {
        auto& c = poles[j];
        c = {r.point(), r.number(), r.number(), r.number()};
        add(c.p, c.p, c.r + 3.7, 2, j);
    }
    ponds.resize(r.count());
    for (int j = 0; j < (int)ponds.size(); ++j) {
        ponds[j] = r.shape();
        indexArea(ponds[j], 3, j);
    }
    sports.resize(r.count());
    for (int j = 0; j < (int)sports.size(); ++j) {
        sports[j] = r.shape();
        indexArea(sports[j], 4, j);
    }
    cuts.resize(r.count());
    for (auto& c : cuts) {
        c.center = r.point();
        c.angle = r.number();
        c.half = r.number();
        c.slope = r.number();
        c.w = r.number();
        c.depth = r.number();
        if (c.half < 0.1 || c.slope < 0.1 || c.w < 0.1 || c.depth < 0.1)
            return false;
    }
    steps.resize(r.count());
    for (int j = 0; j < (int)steps.size(); ++j) {
        steps[j] = {r.shape(), r.number()};
        indexArea(steps[j].area, 5, j);
    }
    decks.resize(r.count());
    for (int j = 0; j < (int)decks.size(); ++j) {
        auto& d = decks[j];
        d = {r.point(), r.number(), r.point(), r.number(), r.number()};
        add(d.start, d.end, d.width * 0.5 + 1, 6, j);
    }
    roads.resize(r.count());
    for (int j = 0; j < (int)roads.size(); j++) {
        Road& rd = roads[j];
        rd.points = std::move(r.shape().pts);
        rd.width = r.number();
        rd.name = r.str();
        rd.kind = r.str();
        rd.id = r.str();
        for (size_t k = 1; k < rd.points.size(); k++) {
            Lane lane{rd.points[k - 1], rd.points[k], rd.width, j};
            if ((lane.b - lane.a).size2() < 0.000001)
                continue;
            add(lane.a, lane.b, rd.width * 0.5 + 2.3, 7, (int)lanes.size());
            lanes.push_back(lane);
        }
    }
    labels.resize(r.count());
    for (auto& item : labels)
        item = {r.str(), r.point(), r.number(), r.str()};
    line = std::move(r.shape().pts);
    chain.resize(line.size());
    for (size_t j = 1; j < line.size(); j++)
        chain[j] = chain[j - 1] + (line[j] - line[j - 1]).len();
    stations.resize(r.count());
    for (auto& s : stations)
        s = {r.str(), r.point(), r.number(), r.number()};
    for (auto& path : paths) {
        path.resize(r.count());
        for (auto& a : path)
            a = {r.point(), r.number(), 0};
    }
    if (profiled) {
        const int n = r.count();
        if (n > int(cuts.size()))
            return false;
        for (int j = 0; j < n; ++j) {
            int id = r.count(), type = r.count(), num = r.count();
            if (!r.good || id >= int(cuts.size()) || cuts[id].form || type < 1 || type > 3 || num < 2 ||
                num > 8192)
                return false;
            auto& c = cuts[id];
            c.form = type;
            c.sections.reserve(num);
            for (int k = 0; k < num; ++k) {
                TunnelPoint v{r.number(), r.point(), r.number(), r.number()};
                if (!r.good || (k && v.s - c.sections.back().s < 0.001) || std::abs(v.h) > (c.depth + 0.5) ||
                    (v.p - c.center).size2() > 6100.0)
                    return false;
                c.sections.push_back(v);
            }
            if (std::abs(c.sections.front().s + c.end()) > 0.001 ||
                std::abs(c.sections.back().s - c.end()) > 0.001)
                return false;
            if (c.avenue()) {
                const int count = r.count();
                if (count < 1 || count > 512)
                    return false;
                for (int k = 0; k < count; ++k) {
                    ApproachPlane p{r.number(), r.number(), r.number(), r.number(),
                                    r.number(), r.number(), r.number()};
                    if (!r.good || p.west >= p.east || p.north >= p.south || std::abs(p.h) > c.depth + 0.1 ||
                        p.west < -180.0 || p.east > 180.0 || p.north < -180.0 || p.south > 180.0 ||
                        std::abs(p.du) > 0.35 || std::abs(p.dv) > 0.35)
                        return false;
                    c.aprons.push_back(p);
                }
            }
        }
    }
    if (!r.good || r.left != 0 || roads.empty() || blocks.empty())
        return false;
    buildPerimeter();
    buildTicketBanks();
    return true;
}

Floor City::ground(V p, double oldH, double climb) const {
    Floor f;
    double best = 1e3;
    bool paved = false;
    double step = 0.045;
    for (auto item : query(p)) {
        switch (item.kind) {
            case 3:
                if (!f.wet)
                    f.wet = ponds[item.index].contains(p);
                break;
            case 4:
                if (!f.track)
                    f.track = sports[item.index].contains(p);
                break;
            case 5: {
                const auto& a = steps[item.index];
                if (a.area.contains(p))
                    step = std::max(step, a.h);
                break;
            }
            case 6: {
                const auto& q = decks[item.index];
                V ab = q.end - q.start;
                double len = ab.len();
                if (len < 0.001)
                    break;
                double u = (p - q.start).dot(ab) / len;
                if (u < -0.15 || u > len + 0.15 ||
                    std::abs((p - q.start).dot(ab.cw()) / len) > q.width / 2 + 0.03)
                    break;
                double h = mix(q.h0, q.h1, clamp(u / len, 0, 1));
                if (h <= oldH + climb && h >= f.h - 0.08) {
                    f.h = h;
                    f.platform = true;
                }
                break;
            }
            case 7: {
                const auto& edge = lanes[item.index];
                double dist = (onLine(p, edge.a, edge.b) - p).len();
                if (dist <= edge.width * 0.5 + 2.17) {
                    // Carriageways own a paved shoulder. A pedestrian span ends
                    // at its visible deck, with open water outside the handrail.
                    // Ponds are indexed before lanes at load time. Avoid reading
                    // road type strings during ordinary overland travel.
                    if (!f.wet || dist <= edge.width * 0.5 + 0.025)
                        paved = true;
                    else if (!paved) {
                        const auto& k = roads[edge.road].kind;
                        paved = k != "footway" && k != "steps" && k != "path" && k != "cycleway" &&
                                k != "pedestrian";
                    }
                    double ratio = dist / edge.width;
                    if (ratio < best) {
                        best = ratio;
                        f.road = edge.road;
                    }
                }
                break;
            }
            default:
                break;
        }
    }
    if (f.platform) {
        f.wet = false;
        return f;
    }
    f.h = std::max(step, f.track ? 0.126 : 0.055);
    for (int i = 0; i < (int)cuts.size(); i++) {
        const auto& c = cuts[i];
        V x = p - c.center;
        if (x.size2() > (c.avenue() ? 65536.0 : 6000.0))
            continue;
        const V q = c.local(p);
        double u = q.x, v = q.z;
        if (std::abs(v) > c.w + 0.005 || std::abs(u) > c.half + c.slope) {
            // These exposed streets have no upper deck. They stay ordinary
            // road surfaces for walking, wheeled travel and campus routing.
            double y;
            if (c.avenue() && c.approach(q, y)) {
                f.h = y + 0.026;
                f.wet = false;
                return f;
            }
            continue;
        }
        if (std::abs(u) < c.half && oldH > -0.93)
            continue;
        f.h = c.level(u) + 0.026;
        f.tunnel = i;
        f.wet = false;
        return f;
    }
    if (f.wet && (paved || step > 0.08))
        f.wet = false;
    if (f.wet)
        f.h = -1.31;
    return f;
}

bool City::resolve(V& p, double h, double radius, double tall, double lastH) const {
    bool hit = false;
    for (int pass = 0; pass < 3; pass++) {
        V before = p;
        for (auto item : query(p)) {
            if (item.kind == 1)
                for (const auto& b : solidParts(item.index)) {
                    if (h + 0.048 >= b.top || h + tall <= b.bottom || !b.outline.bounds.near(p, radius))
                        continue;
                    V q = b.outline.closest(p);
                    V dr = p - q;
                    bool inside = b.outline.contains(p);
                    if (!inside && dr.size2() >= radius * radius)
                        continue;
                    V normal = dr.unit();
                    if (dr.size2() < 1e-12) {
                        // A saved position or a landing may be exactly on an
                        // edge. Use the outward edge normal, even on a corner.
                        normal = {};
                        inside = false;
                        V a = b.outline.pts.back();
                        for (V end : b.outline.pts) {
                            if ((end - a).size2() > 1e-12 && (onLine(q, a, end) - q).size2() < 1e-12) {
                                V n = (end - a).cw().unit();
                                if (b.outline.contains((a + end) * 0.5 + n * 0.00001))
                                    n = n * -1.0;
                                normal += n;
                            }
                            a = end;
                        }
                        normal = normal.size2() > 1e-12 ? normal.unit() : V{1.0, 0.0};
                    }
                    p = q + normal * (inside ? -radius - 0.0001 : radius + 0.0001);
                    hit = true;
                }
            else if (item.kind == 8)
                for (const auto& rail : fenceParts(item.index)) {
                    // The rail sits on the surface deck over the tunnels.
                    // Underground movement sees the existing tunnel ceiling.
                    if (h >= 1.995 || h < -1.85 || h + tall < -1.29)
                        continue;
                    const V axis = rail.b - rail.a;
                    const V q = onLine(p, rail.a, rail.b);
                    const V v = p - q;
                    const double r = radius + 0.156;
                    if (v.size2() < r * r) {
                        p = q + (v.size2() > 1e-12 ? v.unit() : axis.cw().unit()) * (r + 0.001);
                        hit = true;
                    }
                }
            else if (item.kind == 2) {
                if (damage && damage->down(item.index))
                    continue;
                const auto& c = poles[item.index];
                if (h + 0.048 >= c.top || h + tall <= c.bottom)
                    continue;
                V q = p - c.p;
                double r = c.r + radius;
                if (q.size2() < r * r) {
                    p = c.p + (q.size2() > 0.0000001 ? q.unit() : V{1, 0}) * (r + 0.0001);
                    hit = true;
                }
            }
        }
        if (damage)
            for (int i : fallenNear(p)) {
                const auto& log = damage->sites[i];
                if (h + 0.048 >= log.base + log.height || h + tall <= log.base)
                    continue;
                const V q = onLine(p, log.point, log.end()), d = p - q;
                const double r = radius + log.width * 0.5;
                if (d.size2() < r * r) {
                    p = q + (d.size2() > 1e-12 ? d.unit() : log.across()) * (r + 0.0001);
                    hit = true;
                }
            }
        for (const auto& c : cuts) {
            V v = p - c.center;
            if (v.size2() > 6400.0)
                continue;
            V ax;
            const V q = c.local(p, &ax), az = ax.cw();
            double u = q.x, z = q.z;
            const double a = std::abs(u), b = std::abs(z);
            if (a > c.half + c.slope + 0.1 || b > c.w + radius + 0.28)
                continue;
            if (b > c.w - radius - 0.04 && c.mouth(q))
                continue;
            const double track = c.level(u);
            if (a <= c.half + 0.45 && h < -0.84 && h + tall > -0.65 && b < c.w) {
                p += ax * (std::copysign(c.half + 0.48 + radius, u) - u);
                hit = true;
            } else if (std::abs(lastH - track) < 0.81 && b > c.w - radius - 0.04 && b < c.w + 0.15 &&
                       a < c.half + c.slope - 0.09) {
                p += az * (std::copysign(c.w - radius - 0.05, z) - z);
                hit = true;
            } else if (a > c.half && a < c.half + c.slope && b > c.w - 0.1 && b < c.w + radius + 0.24 &&
                       lastH > track + 0.82 && h < 0.89) {
                p += az * (std::copysign(c.w + radius + 0.25, z) - z);
                hit = true;
            }
        }
        if ((before - p).size2() < 1e-12)
            break;
    }
    return hit;
}

Pose City::tunnelEye(Pose aim, Pose desired, int passage) const {
    // Clip the range of possible boom pitches to the visible opening, not
    // to a fixed world altitude. The sky above a ramp is completely open.
    if (passage < 0 || passage >= int(cuts.size()))
        return desired;
    const Cut& c = cuts[passage];
    V d = desired.p - aim.p;
    const double span = d.len();
    if (span < 0.01)
        return desired;
    int n = std::max(3, int(std::ceil(span / 0.154)));
    double low = -1000.0, high = 1000.0, length = 1.0;
    for (int j = 1; j <= n; ++j) {
        const double f = double(j) / n;
        const V p = aim.p + d * f;
        const V q = c.local(p);
        const double u = std::abs(q.x);
        bool covered = u < c.half + 0.61;
        bool open = u >= c.end();
        double floor = open ? 0.055 : c.level(q.x) + 0.028;
        double roof = covered ? -1.04 : (c.stairs() && u < c.end() + 0.71 ? 2.58 : 100.0);
        double apron;
        if (c.avenue() && (open || std::abs(q.z) > c.w) && c.approach(q, apron))
            floor = apron + 0.028;
        if (!open && std::abs(q.z) > c.w - 0.22 && !c.mouth(q)) {
            if (covered || c.stairs() || aim.h + (desired.h - aim.h) * f < 1.31) {
                length = std::max(0.009, (double(j) - 1.33) / n);
                break;
            }
            floor = 1.16;
        }
        const double lo = std::max(low, (floor + 0.324 - aim.h) / f);
        const double hi = std::min(high, (roof - aim.h) / f);
        if (lo > hi) {
            length = std::max(0.009, (double(j) - 1.33) / n);
            break;
        }
        low = lo;
        high = hi;
    }
    return {aim.p + d * length, aim.h + clamp(desired.h - aim.h, low, high) * length, desired.ang};
}

bool City::covered(Pose p) const {
    for (auto item : query(p.p))
        if (item.kind == 1)
            for (const auto& b : solidParts(item.index)) {
                if (b.bottom > p.h + 1.36 && b.bottom < p.h + 38.0 && b.outline.contains(p.p))
                    return true;
            }
    for (const auto& c : cuts) {
        if ((p.p - c.center).size2() > 6400.0)
            continue;
        const auto q = c.local(p.p);
        if (std::abs(q.z) > c.w)
            continue;
        if (std::abs(q.x) < c.half && p.h < -0.93)
            return true;
        if (c.stairs() && std::abs(q.x) >= c.half && std::abs(q.x) < c.end() + 0.4 && p.h < 1.8)
            return true;
    }
    return false;
}

double City::cameraFraction(Pose start, Pose end, double minD) const {
    V d = end.p - start.p;
    double len = std::hypot(d.len(), end.h - start.h);
    if (len < 0.08)
        return 1;
    const int n = std::max(2, int(std::ceil(len / 0.165)));
    for (int j = 1; j <= n; j++) {
        double t = double(j) / n;
        V p = start.p + d * t;
        double h = mix(start.h, end.h, t);
        // Overlapping lintels can push in opposite directions. A ray is
        // occluded even when those corrections have a zero net displacement.
        V probe = p;
        bool hit = resolve(probe, h - 0.047, 0.108, 0.095, h - 0.047);
        if (!hit)
            for (const auto& c : cuts) {
                if ((p - c.center).size2() > 4800.0)
                    continue;
                const V q = c.local(p);
                if (std::abs(q.x) < c.half + 0.45 && std::abs(q.z) < c.w + 0.19 && h >= -0.84 && h < 0.09)
                    hit = true;
                if (c.stairs() && std::abs(q.x) > c.half - 0.16 && std::abs(q.x) < c.end() + 0.6 &&
                    std::abs(q.z) <= c.w + 0.41 && h > 2.82 && h < 3.54)
                    hit = true;
            }
        // Never interpolate past the last clear sample at a doorway lintel.
        if (hit)
            return clamp(t - std::max(0.16 / len, 1.0 / n), minD / len, 1.0);
    }
    return 1;
}

Pose City::rail(double d, int dir) const {
    if (line.size() < 2)
        return {};
    int j = (int)(std::upper_bound(chain.begin(), chain.end(), d) - chain.begin());
    j = std::min(std::max(j, 1), (int)line.size() - 1);
    V f = (line[j] - line[j - 1]).unit(), pt = line[j - 1] + f * (d - chain[j - 1]);
    if (dir < 0)
        pt -= f.cw() * 5.55;
    return {pt, 12.4, turn(f.yaw() + (dir < 0 ? halfTurn : 0))};
}
} // namespace nl
