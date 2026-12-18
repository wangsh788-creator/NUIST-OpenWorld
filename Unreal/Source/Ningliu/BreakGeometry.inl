// Included by City.cpp. Only the volume cut out of the original map changes.
// Fragment generation runs at impact/load, never in the movement hot path.
std::span<const Solid> City::solidParts(int index) const {
    if (damage && !damage->pieces.empty()) {
        const auto it = damage->pieces.find(index);
        if (it != damage->pieces.end())
            return it->second;
    }
    return {&blocks[index], 1};
}

std::span<const FenceSpan> City::fenceParts(int index) const {
    if (damage && !damage->rails.empty()) {
        const auto it = damage->rails.find(index);
        if (it != damage->rails.end())
            return it->second;
    }
    return {&fences[index], 1};
}

std::span<const int> City::fallenNear(V p) const {
    if (damage && !damage->logs.empty()) {
        auto it = damage->logs.find(hashKey(gridInt(p.x), gridInt(p.z)));
        if (it != damage->logs.end())
            return it->second;
    }
    return {};
}

namespace {
using BreakRing = std::vector<V>;

double breakArea(const BreakRing& ring) {
    double area = 0.0;
    for (size_t i = 2; i < ring.size(); ++i)
        area += (ring[i - 1] - ring[0]).cw().dot(ring[i] - ring[0]);
    return area * 0.5;
}

// Clip convex solids directly. A concave courtyard may become disconnected
// after a cut. Split only those footprints into trapezoids at vertex x values.
std::vector<BreakRing> breakCells(const BreakRing& ring) {
    const double area = breakArea(ring);
    bool convex = true;
    for (size_t i = 0; i < ring.size(); ++i) {
        const V a = ring[i], b = ring[(i + 1) % ring.size()], c = ring[(i + 2) % ring.size()];
        if ((b - a).cw().dot(c - b) * area < -1e-9) {
            convex = false;
            break;
        }
    }
    if (convex)
        return {ring};
    std::vector<double> xs;
    for (V a : ring)
        xs.push_back(a.x);
    std::sort(xs.begin(), xs.end());
    std::vector<BreakRing> out;
    for (size_t j = 1; j < xs.size(); ++j) {
        const double l = xs[j - 1], r = xs[j], mid = (l + r) * 0.5;
        if (r - l < 1e-9)
            continue;
        std::vector<std::pair<double, double>> rows;
        V a = ring.back();
        for (V b : ring) {
            if ((a.x > mid) != (b.x > mid)) {
                const auto z = [&](double x) {
                    return mix(a.z, b.z, (x - a.x) / (b.x - a.x));
                };
                rows.emplace_back(z(l), z(r));
            }
            a = b;
        }
        std::sort(rows.begin(), rows.end(),
                  [](auto a0, auto b0) { return a0.first + a0.second < b0.first + b0.second; });
        for (size_t k = 1; k < rows.size(); k += 2) {
            const auto& low = rows[k - 1];
            const auto& high = rows[k];
            out.push_back({{l, low.first}, {r, low.second}, {r, high.second}, {l, high.first}});
        }
    }
    return out;
}

// Retain the material outside each plane and pass the interior to the next
// plane. The final common intersection is the actual (empty) doorway.
bool cutPrism(const Solid& solid, const BreakSite& site, std::vector<Solid>& out) {
    const V u = site.across(), n = site.normal;
    const double ceiling = site.base + site.height;
    const auto& ring = solid.outline.pts;
    const double lower = site.raised ? std::max(site.base, solid.bottom) : solid.bottom;
    const double reach = std::max(5.0, site.depth + site.width * 0.5);
    if (lower >= ceiling - 0.0001 || solid.top <= lower + 0.0001 ||
        !solid.outline.bounds.near(site.point, reach))
        return false;
    const size_t begin = out.size();
    auto retain = [&](BreakRing poly) {
        if (std::abs(breakArea(poly)) < 1e-9)
            return;
        Solid piece;
        piece.top = std::min(solid.top, ceiling);
        piece.bottom = lower;
        for (V p : poly)
            piece.outline.bounds.expand(p);
        piece.outline.pts = std::move(poly);
        out.push_back(std::move(piece));
    };
    bool changed = false;
    for (auto& cell : breakCells(ring)) {
        for (auto plane : {std::pair{u, site.width * 0.5}, std::pair{u * -1.0, site.width * 0.5},
                           std::pair{n, 0.70}, std::pair{n * -1.0, site.depth}}) {
            if (cell.empty())
                break;
            BreakRing inside, outside;
            V a = cell.back();
            double from = (a - site.point).dot(plane.first) - plane.second;
            for (V b : cell) {
                const double to = (b - site.point).dot(plane.first) - plane.second;
                if ((from > 0.0) != (to > 0.0)) {
                    V q = a + (b - a) * (from / (from - to));
                    inside.push_back(q);
                    outside.push_back(q);
                }
                (to > 0.0 ? outside : inside).push_back(b);
                a = b;
                from = to;
            }
            retain(std::move(outside));
            cell = std::move(inside);
        }
        changed |= std::abs(breakArea(cell)) > 1e-9;
    }
    if (!changed) {
        out.resize(begin);
        return false;
    }
    if (lower > solid.bottom + 0.0001) {
        out.push_back(solid);
        out.back().top = lower;
    }
    // Keep all upper floors and the lintel. The upper volume also keeps a
    // third-person camera below the ceiling while inside the recess.
    if (solid.top > ceiling + 0.0001) {
        out.push_back(solid);
        out.back().bottom = ceiling;
    }
    return true;
}

bool breakableSurface(const Solid& s) {
    // Real facades include buried plinths, the door, jambs and raised grips.
    // Other floor-level walls must be tall enough not to be steps or curbs.
    return std::abs(s.bottom + 0.1) < 0.00001 || (s.bottom < 0.13 && s.top > 1.45) ||
           (std::abs(s.bottom - 0.99) < 0.001 && std::abs(s.top - 2.09) < 0.001);
}

// Accumulate connected layers behind the impact. A glass leaf can sit on
// top of a plinth and an entire building. It is not a through wall then.
struct BreakLayer {
    double entry, exit, top, span;
};

void breakLayers(const Solid& s, const BreakSite& site, std::vector<BreakLayer>& layers) {
    const auto u = site.across();
    std::vector<double> roots;
    V a = s.outline.pts.back() - site.point;
    double left = 0.0, rightmost = 0.0;
    for (V v : s.outline.pts) {
        const V b = v - site.point;
        const double x = a.dot(u), y = b.dot(u);
        left = std::min(left, y);
        rightmost = std::max(rightmost, y);
        if ((x > 0.0) != (y > 0.0))
            roots.push_back(-(a + (b - a) * (x / (x - y))).dot(site.normal));
        a = b;
    }
    std::sort(roots.begin(), roots.end());
    for (size_t i = 1; i < roots.size(); i += 2)
        if (roots[i] > -0.01 && roots[i - 1] < 4.0)
            layers.push_back({roots[i - 1], roots[i], s.top, rightmost - left});
}
}

#include "Arcade/Blast.inl"

int City::breakImpact(const ImpactContact& event, const Vehicle& car, bool sandbox) const {
    if (!damage || car.type == Type::Scooter || car.sunk || car.air || event.index < 0 ||
        event.kind == ImpactKind::Pole || event.kind == ImpactKind::Vehicle ||
        (event.kind == ImpactKind::Fence && !sandbox))
        return -1;
    const double threshold =
        (event.kind == ImpactKind::Tree ? 8.5 : 11.5) * (car.type == Type::Shuttle ? 0.8 : 1.0);
    if (event.speed < threshold)
        return -1;
    BreakSite site;
    site.kind = event.kind;
    site.index = event.index;
    site.speed = event.speed;
    site.point = event.point;
    site.normal = event.normal;
    if (site.kind == ImpactKind::Tree) {
        site.point = poles[site.index].p;
        site.normal = car.vel.unit() * -1.0;
    }
    if (std::abs(car.pose.h - ground(site.point + site.normal * 0.4, car.pose.h).h) > 0.35)
        return -1;
    return addBreak(site, nullptr) ? int(damage->sites.size()) - 1 : -1;
}

bool City::restoreBreak(const BreakSite& saved) const {
    return addBreak(saved, &saved);
}

// Compare the whole capsule with the original geometry of changed objects.
// This includes the wider standing tree and trim outside the opening plane.
bool City::repairOverlap(Pose at, double radius, double half, double height) const {
    if (!damage)
        return false;
    const V arm = front(at.ang) * half, a = at.p - arm, b = at.p + arm;
    auto contact = [&](V c, V d, double pad) {
        const double r = radius + pad;
        const V n = arm.cw(), m = (d - c).cw();
        return (onLine(c, a, b) - c).size2() < r * r || (onLine(d, a, b) - d).size2() < r * r ||
               (onLine(a, c, d) - a).size2() < r * r || (onLine(b, c, d) - b).size2() < r * r ||
               ((c - a).dot(n) * (d - a).dot(n) < 0.0 && (a - c).dot(m) * (b - c).dot(m) < 0.0);
    };
    for (auto obj : query(at.p)) {
        if (obj.kind == 2 && damage->down(obj.index)) {
            const auto& p = poles[obj.index];
            if (at.h + 0.048 < p.top && at.h + height > p.bottom && contact(p.p, p.p, p.r))
                return true;
        } else if (obj.kind == 8 && damage->rails.contains(obj.index)) {
            const auto& f = fences[obj.index];
            if (at.h < 1.995 && at.h >= -1.85 && at.h + height >= -1.29 && contact(f.a, f.b, 0.156))
                return true;
        } else if (obj.kind == 1 && damage->pieces.contains(obj.index)) {
            const auto& s = blocks[obj.index];
            if (at.h + 0.048 >= s.top || at.h + height <= s.bottom ||
                !s.outline.bounds.near(at.p, radius + half))
                continue;
            if (s.outline.contains(at.p))
                return true;
            V c = s.outline.pts.back();
            for (V d : s.outline.pts) {
                if (contact(c, d, 0.0))
                    return true;
                c = d;
            }
        }
    }
    return false;
}

bool City::addBreak(BreakSite site, const BreakSite* saved) const {
    if (!damage || int(damage->sites.size()) >= DamageField::limit || site.index < 0 ||
        !std::isfinite(site.point.x + site.point.z + site.normal.x + site.normal.z + site.speed) ||
        std::abs(site.point.x) > 1.0e6 || std::abs(site.point.z) > 1.0e6 ||
        std::abs(site.normal.size2() - 1.0) > 0.001 || site.speed < 6.79 || site.speed > 160.0)
        return false;
    site.normal = site.normal.unit();
    const auto floor = ground(site.point + site.normal * 0.4);
    if (floor.wet || floor.platform || floor.tunnel >= 0 || floor.h > 0.31 || floor.h < -0.1)
        return false;
    site.base = floor.h;
    const bool tree = site.kind == ImpactKind::Tree, rail = site.kind == ImpactKind::Fence;
    if (tree) {
        if (site.index >= int(poles.size()) || damage->down(site.index))
            return false;
        const auto& trunk = poles[site.index];
        if (std::abs(trunk.top - 3.65) > 0.00001 || trunk.bottom != 0.0 || trunk.r <= 0.0 || trunk.r > 0.65 ||
            (site.point - trunk.p).size2() > 0.0001)
            return false;
        site.point = trunk.p;
        site.width = trunk.r * 1.76;
        site.height = site.width;
        site.depth = clamp(trunk.r * 19.6, 1.6, 7.6);
        site.through = false;
    } else {
        if (site.speed < 9.19 || checkpoint({site.point, site.base, 0.0}, 5.0) >= 0)
            return false;
        for (const auto& station : stations) {
            const auto q = site.point - station.p;
            if (std::abs(q.dot(front(station.angle))) < 57.0 && std::abs(q.dot(right(station.angle))) < 31.0)
                return false;
        }
        site.width = 4.20;
        if (rail) {
            if (!damage->allowFence || site.index >= int(fences.size()))
                return false;
            const auto& f = fences[site.index];
            const auto q = onLine(site.point, f.a, f.b);
            if (std::abs((f.b - f.a).unit().dot(site.normal)) > 0.02 ||
                (site.point - q - site.normal * 0.156).size2() > 0.0001)
                return false;
            site.depth = 0.312;
            site.height = 1.995 - site.base;
            site.through = true;
        } else {
            if (site.index >= int(blocks.size()))
                return false;
            const auto& b = blocks[site.index];
            if (site.kind != (std::abs(b.bottom + 0.1) < 0.00001 ? ImpactKind::Building : ImpactKind::Wall) ||
                !breakableSurface(b) || (b.outline.closest(site.point) - site.point).size2() > 0.0001 ||
                b.outline.contains(site.point + site.normal * 0.01))
                return false;
            std::vector<BreakLayer> layers;
            for (auto obj : query(site.point - site.normal * 1.48))
                if (obj.kind == 1 && breakableSurface(blocks[obj.index]))
                    breakLayers(blocks[obj.index], site, layers);
            std::sort(layers.begin(), layers.end(), [](auto a, auto b0) { return a.entry < b0.entry; });
            double deep = 0.0, top = 0.0;
            for (const auto& layer : layers) {
                if (layer.entry > deep + 0.18)
                    break;
                deep = std::max(deep, layer.exit);
                if (layer.span > 1.5)
                    top = std::max(top, layer.top);
            }
            if (top < 1.45 || deep < 0.001)
                return false;
            site.through = deep < 3.65;
            site.depth = site.through ? deep + 0.035 : 3.65;
            site.height = std::min(3.10, top - site.base + 0.015);
        }
        for (const auto& prior : damage->sites)
            if (prior.kind != ImpactKind::Tree) {
                const V d = site.point - prior.point;
                if (std::abs(d.dot(prior.across())) < (prior.width + site.width) * 0.5 + 0.10 &&
                    std::abs(d.dot(prior.normal)) < std::max(prior.depth, site.depth) + 0.1)
                    return false;
            }
    }
    // Reject stale or corrupt data before mutating any collision state.
    if (saved && (!std::isfinite(saved->width + saved->height + saved->depth + saved->base) ||
                  std::abs(saved->base - site.base) > 0.01 || std::abs(saved->height - site.height) > 0.01 ||
                  std::abs(saved->width - site.width) > 0.01 || std::abs(saved->depth - site.depth) > 0.01 ||
                  saved->through != site.through))
        return false;
    if (!tree && damage->allowWall && !damage->allowWall(site))
        return false;
    const int id = int(damage->sites.size());
    if (tree) {
        damage->fallen.emplace(site.index, id);
        const V a = site.point, b = site.end();
        const double pad = 3.7 + site.width * 0.5;
        for (int x = gridInt(std::min(a.x, b.x) - pad); x <= gridInt(std::max(a.x, b.x) + pad); ++x)
            for (int z = gridInt(std::min(a.z, b.z) - pad); z <= gridInt(std::max(a.z, b.z) + pad); ++z)
                damage->logs[hashKey(x, z)].push_back(id);
    } else if (rail) {
        bool changed = false;
        for (auto obj : query(site.point))
            if (obj.kind == 8) {
                std::vector<FenceSpan> rows;
                bool cut = false;
                for (const auto& f : fenceParts(obj.index)) {
                    const V axis = (f.b - f.a).unit();
                    const double s = (site.point - f.a).dot(axis), len = (f.b - f.a).len(),
                                 half = site.width * 0.5 + 0.156;
                    if (std::abs(axis.dot(site.normal)) > 0.04 ||
                        std::abs((site.point - f.a).dot(site.normal) - 0.156) > 0.06 || s - half >= len ||
                        s + half <= 0.0) {
                        rows.push_back(f);
                        continue;
                    }
                    if (s > half)
                        rows.push_back({f.a, f.a + axis * (s - half), f.start, true});
                    if (s + half < len)
                        rows.push_back({f.a + axis * (s + half), f.b, true, f.end});
                    cut = true;
                }
                if (cut) {
                    damage->rails[obj.index] = std::move(rows);
                    changed = true;
                }
            }
        if (!changed)
            return false;
    } else {
        bool changed = false;
        for (auto obj : query(site.point - site.normal * 1.48))
            if (obj.kind == 1 && breakableSurface(blocks[obj.index])) {
                std::vector<Solid> rows;
                bool cut = false;
                for (const auto& solid : solidParts(obj.index)) {
                    if (cutPrism(solid, site, rows))
                        cut = true;
                    else
                        rows.push_back(solid);
                }
                if (cut) {
                    damage->pieces[obj.index] = std::move(rows);
                    changed = true;
                }
            }
        if (!changed)
            return false;
    }
    damage->sites.push_back(site);
    return true;
}
