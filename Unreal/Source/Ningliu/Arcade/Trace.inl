// Query the same damaged solids that stop the player. Rays test the edges of
// each polygon, including thin rails and the two lips of a previous opening.
ShotHit City::traceShot(Pose from, Pose to) const {
    ShotHit result;
    result.at = to;
    const V path = to.p - from.p;
    const double rise = to.h - from.h;
    const double distance = std::hypot(path.len(), rise);
    if (!std::isfinite(distance + from.h + from.p.x + from.p.z) || distance > 3200.0 || distance < 1e-8 ||
        std::abs(from.p.x) + std::abs(from.p.z) > 1e6)
        return result;
    auto sample = [&](double t) {
        return Pose{from.p + path * t, from.h + t * rise, from.ang};
    };
    const V back = path.size2() > 1e-9 ? path.unit() * -1.0 : front(from.ang) * -1.0;
    auto take = [&](double t, ImpactKind kind, int index, V n, bool roof = false) {
        if (t < 0.0 || t > result.fraction)
            return;
        result.at = sample(t);
        result.normal = n.dot(path) > 0 ? n * -1.0 : n;
        result.fraction = t;
        result.kind = kind;
        result.index = index;
        result.roof = roof;
        result.ground = kind == ImpactKind::None;
    };
    auto edge = [&](V a, V b, double low, double high, ImpactKind kind, int index) {
        const V delta = b - a;
        const V n = delta.cw();
        const double denom = path.dot(n);
        if (std::abs(denom) < 1e-10)
            return;
        const double t = (a - from.p).dot(n) / denom;
        if (t < 0 || t > result.fraction)
            return;
        const auto q = sample(t);
        if (q.h < low || q.h > high)
            return;
        const double u = (q.p - a).dot(delta);
        if (u >= -1e-8 && u <= delta.size2() + 1e-8)
            take(t, kind, index, n.unit());
    };
    // Grid entries have a 3.7 m margin. Test each visited bucket just once.
    const int spans = 1 + int(path.len() / 2.9);
    const std::vector<Obstacle>* previous = nullptr;
    for (int k = 0; k < spans && double(k) / spans <= result.fraction; ++k) {
        const auto mid = sample((k + 0.5) / spans);
        const auto& bucket = query(mid.p);
        if (&bucket != previous) {
            previous = &bucket;
            for (const auto& o : bucket) {
                if (o.kind == 1) {
                    const auto kind =
                        std::abs(blocks[o.index].bottom + 0.1) < 1e-5 ? ImpactKind::Building : ImpactKind::Wall;
                    for (const Solid& s : solidParts(o.index)) {
                        if (s.outline.pts.empty() || s.top < std::min(from.h, to.h) ||
                            s.bottom > std::max(from.h, to.h))
                            continue;
                        if (from.h >= s.bottom && from.h <= s.top && s.outline.contains(from.p))
                            take(0, kind, o.index, back);
                        V a = s.outline.pts.back();
                        for (V b : s.outline.pts) {
                            edge(a, b, s.bottom, s.top, kind, o.index);
                            a = b;
                        }
                        if (std::abs(rise) > 1e-9) {
                            const double t = ((rise < 0 ? s.top : s.bottom) - from.h) / rise;
                            if (t >= 0 && t <= result.fraction && s.outline.contains(sample(t).p))
                                take(t, kind, o.index, back, true);
                        }
                    }
                } else if (o.kind == 2 && !(damage && damage->down(o.index))) {
                    const auto& p = poles[o.index];
                    const V d = from.p - p.p;
                    const double a = path.size2(), b = d.dot(path), c = d.size2() - p.r * p.r;
                    const double det = b * b - a * c;
                    if (det < 0 || (a < 1e-10 && c > 0))
                        continue;
                    double start = 0, end = result.fraction;
                    if (a > 1e-10) {
                        start = std::max(start, (-b - std::sqrt(det)) / a);
                        end = std::min(end, (-b + std::sqrt(det)) / a);
                    }
                    if (std::abs(rise) > 1e-9) {
                        const double lo = (p.bottom - from.h) / rise, hi = (p.top - from.h) / rise;
                        start = std::max(start, std::min(lo, hi));
                        end = std::min(end, std::max(lo, hi));
                    } else if (from.h < p.bottom || from.h > p.top)
                        continue;
                    if (start > end)
                        continue;
                    const bool tree = std::abs(p.top - 3.65) < 1e-5 && p.bottom == 0 && p.r <= 0.65;
                    take(start, tree ? ImpactKind::Tree : ImpactKind::Pole, o.index, back);
                } else if (o.kind == 8) {
                    for (auto f : fenceParts(o.index))
                        edge(f.a, f.b, -1.29, 1.995, ImpactKind::Fence, o.index);
                }
            }
        }
        if (std::min(from.h, to.h) > 7.0)
            continue;
        double lo = double(k) / spans;
        auto touches = [&](double t) {
            const auto p = sample(t);
            return p.h <= ground(p.p, p.h).h;
        };
        for (double t : {(k + 0.5) / spans, (k + 1.0) / spans}) {
            if (t > result.fraction)
                break;
            if (touches(t)) {
                double hi = t;
                for (int j = 0; j < 15; ++j) {
                    const double m = (lo + hi) * 0.5;
                    (touches(m) ? hi : lo) = m;
                }
                take(hi, ImpactKind::None, -1, back);
                break;
            }
            lo = t;
        }
    }
    return result;
}
