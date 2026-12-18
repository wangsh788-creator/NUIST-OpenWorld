// A rocket may strike a window frame, the plinth or an exposed floor slab.
// Attribute the load to the footprint behind it, even after its front is gone.
namespace {
struct FootprintBox {
    V out, centre;
    double width = 0, depth = 0, area = 1e12;
};

FootprintBox footprintBox(const Area& shape, V facing) {
    FootprintBox best;
    V a = shape.pts.back();
    for (V b : shape.pts) {
        V n = (b - a).cw().unit();
        a = b;
        if (n.size2() < 0.99)
            continue;
        if (std::abs(n.dot(facing)) < 0.7071)
            n = n.cw();
        if (n.dot(facing) < 0)
            n = n * -1;
        Bounds box;
        for (V p : shape.pts)
            box.expand({n.cw().dot(p), n.dot(p)});
        V size = box.high - box.low;
        if (size.x * size.z >= best.area)
            continue;
        const V c = (box.low + box.high) * 0.5;
        best = {n, n.cw() * c.x + n * c.z, size.x, size.z, size.x * size.z};
    }
    return best;
}
} // namespace

int City::blast(const ShotHit& hit, double power) const {
    if (!damage || !damage->allowFence || damage->sites.size() >= DamageField::limit || !hit.hit() ||
        !std::isfinite(power + hit.at.h + hit.at.p.x + hit.at.p.z + hit.normal.size2()) ||
        std::abs(hit.normal.size2() - 1.0) > 0.01 || power < 0.1 || power > 2.0 ||
        std::abs(hit.at.p.x) + std::abs(hit.at.p.z) > 1e5)
        return -1;
    BreakSite site;
    site.speed = 19.0 * power;
    site.point = hit.at.p;
    site.normal = hit.normal.unit();
    site.kind = hit.kind;
    site.index = hit.index;
    if (hit.index >= 0 && (hit.kind == ImpactKind::Tree || hit.kind == ImpactKind::Fence)) {
        if (hit.kind == ImpactKind::Tree) {
            if (hit.index >= int(poles.size()))
                return -1;
            site.point = poles[hit.index].p;
        } else {
            if (hit.index >= int(fences.size()))
                return -1;
            const auto& rail = fences[hit.index];
            site.point = onLine(site.point, rail.a, rail.b) + site.normal * 0.156;
        }
        return addBreak(site, nullptr) ? int(damage->sites.size()) - 1 : -1;
    }

    // A near miss on pavement can break the adjacent wall. Several small
    // hits on the same patch are combined before reaching this function.
    int owner = -1;
    double score = -1.0;
    for (const auto& o : query(hit.at.p)) {
        if (o.kind != 1 || solidParts(o.index).empty())
            continue;
        const auto& b = blocks[o.index];
        if (b.top < 1.40 || b.top < hit.at.h - 1.0 || b.bottom > hit.at.h + 1.0 || b.outline.pts.size() < 3)
            continue;
        const V point = b.outline.closest(hit.at.p);
        const double gap = b.outline.contains(hit.at.p) ? 0.0 : (point - hit.at.p).len();
        if (gap > 2.5 * power)
            continue;
        const double area = std::abs(breakArea(b.outline.pts));
        const double weight = (std::abs(b.bottom + 0.1) < 1e-5 ? 5.0 : 0.0) + std::min(3.0, b.top * 0.18) +
                              std::min(3.0, area * .052) + (o.index == hit.index ? .40 : 0.0) - gap;
        if (weight > score) {
            score = weight;
            owner = o.index;
        }
    }
    if (owner < 0)
        return -1;
    const auto& body = blocks[owner];
    if (hit.ground || hit.kind == ImpactKind::Pole) {
        site.point = body.outline.closest(hit.at.p);
        if ((hit.at.p - site.point).len() > 0.01)
            site.normal = (hit.at.p - site.point).unit();
    }
    site.index = owner;
    site.kind = std::abs(body.bottom + 0.1) < 1e-5 ? ImpactKind::Building : ImpactKind::Wall;
    const auto box = footprintBox(body.outline, site.normal);
    if (box.depth <= 0.001 || box.width <= 0.001)
        return -1;
    const double groundH = ground(site.point + site.normal * 0.5).h;
    if (groundH < -0.15 || checkpoint(hit.at, 5.0) >= 0)
        return -1;
    double load = power;
    int past = 0;
    for (const auto& cut : damage->sites) {
        if (cut.index != owner || cut.kind != site.kind || cut.form != BreakSite::Breach)
            continue;
        load += cut.stress;
        ++past;
    }
    const double limit = clamp(1.66 + box.area * .00093 + body.top * .033, 2.0, 3.95);
    const bool collapse = load >= limit;
    site.form = collapse ? BreakSite::Collapse : BreakSite::Breach;
    site.stress = power;
    site.base = groundH;
    const double half = (2.7 + 0.30 * std::min(3, past)) * std::sqrt(power);
    const double high = hit.at.h + half;
    site.width = 2.40 * half;
    site.depth = half * 1.95;
    if (hit.roof) {
        site.point += site.normal * half;
        site.depth = half * 2;
    }
    if (hit.at.h - half > groundH + 0.65) {
        site.base = hit.at.h - half;
        site.raised = true;
    }
    site.height = std::max(1.0, high - site.base);
    site.through = !body.outline.contains(site.end()) && !hit.roof;
    if (collapse) {
        // Remove the complete footprint of freestanding blocks. For a broad
        // courtyard, keep adjacent wings and cut this bay up to the roof.
        const double filled = std::abs(breakArea(body.outline.pts)) / std::max(0.01, box.area);
        const bool whole = filled >= 0.77 && box.width <= 92.0 && box.depth <= 85.0;
        site.normal = box.out;
        const V rel = site.point - box.centre;
        const double side = whole ? 0.0 : rel.dot(site.across());
        site.width = whole ? box.width + 1.46 : std::min(21.0, box.width + 1.5);
        const double face = whole ? box.depth * 0.5 : std::min(box.depth * 0.5, rel.dot(box.out) + 6.5);
        site.point = box.centre + site.across() * side + box.out * (face + 0.56);
        site.depth = whole ? box.depth + 1.42 : std::min(28.0, face + box.depth * 0.5 + 1.5);
        site.base = groundH;
        site.raised = false;
        site.height = std::max(body.top + 5.2, high);
        site.through = true;
    }

    // The next round can hit a new return or exposed slab, which does not
    // exist in the original map. Only waive the initial surface probe if
    // the current point actually touches a cut of this structure.
    const bool inside = std::any_of(damage->sites.begin(), damage->sites.end(), [&](const BreakSite& prior) {
        const auto delta = hit.at.p - prior.point;
        return prior.index == owner && prior.kind == site.kind && hit.at.h >= prior.base - .1 &&
               hit.at.h <= prior.base + prior.height + .1 &&
               std::abs(delta.dot(prior.across())) <= prior.width * .5 + .1 && delta.dot(prior.normal) <= .8 &&
               delta.dot(prior.normal) >= -prior.depth - .11;
    });
    if (damage->allowWall && !inside && !damage->allowWall(site))
        return -1;
    bool changed = false;
    const V centre = site.point - site.normal * (site.depth * 0.5);
    const double reach = std::hypot(site.width, site.depth) * 0.5 + 1.0;
    // Only on detonation. A large collapse can straddle several grid cells.
    for (int i = 0; i < int(blocks.size()); ++i) {
        const auto& intact = blocks[i];
        if (!intact.outline.bounds.near(centre, reach) || intact.top < 0.34 || intact.bottom < -0.5 ||
            intact.outline.pts.empty())
            continue;
        std::vector<Solid> next;
        bool sliced = false;
        for (const auto& part : solidParts(i)) {
            if (cutPrism(part, site, next))
                sliced = true;
            else
                next.push_back(part);
        }
        if (sliced) {
            damage->pieces[i] = std::move(next);
            changed = true;
        }
    }
    if (!changed)
        return -1;
    damage->sites.push_back(site);
    return int(damage->sites.size()) - 1;
}
