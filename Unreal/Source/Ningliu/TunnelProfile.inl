// Included inside namespace nl. Straight legacy crossings and surveyed
// cross-sections share the same signed-distance, tangent and grade queries.
struct TunnelPoint {
    double s;
    V p;
    double angle, h;
};

struct ApproachPlane {
    double west, north, east, south, h, du, dv;

    bool sample(V q, double& y) const {
        if (q.x < west - 0.0003 || q.x > east + 0.0003 || q.z < north - 0.0003 || q.z > south + 0.0003)
            return false;
        y = h + du * (q.x - west) + dv * (q.z - north);
        return true;
    }
};

struct Cut {
    V center;
    double angle = 0, half = 0, slope = 0, w = 0, depth = 0;
    int form = 0;
    std::vector<TunnelPoint> sections;
    std::vector<ApproachPlane> aprons;

    bool avenue() const { return form == 3; }

    bool approach(V q, double& y) const {
        for (const auto& pad : aprons)
            if (pad.sample(q, y))
                return true;
        return false;
    }

    bool mouth(V q) const {
        if (!avenue() || q.x < half)
            return false;
        double y = 0.0;
        return approach({q.x, std::copysign(w + 0.04, q.z)}, y) && std::abs(y - level(q.x)) < 0.028;
    }

    bool stairs() const { return form == 1; }

    bool bent() const { return form == 2; }

    double end() const { return half + slope; }

    size_t lower(double s) const {
        auto it = std::upper_bound(sections.begin(), sections.end(), s,
                                   [](double u, const TunnelPoint& a) { return u < a.s; });
        if (it == sections.begin())
            return 0;
        return std::min(sections.size() - 2, size_t(it - sections.begin() - 1));
    }

    double level(double u) const {
        if (sections.empty())
            return 0.046 - depth * ease((end() - std::abs(u)) / slope);
        size_t i = lower(u);
        const auto& a = sections[i];
        const auto& b = sections[i + 1];
        return stairs() ? a.h : mix(a.h, b.h, clamp((u - a.s) / (b.s - a.s), 0.0, 1.0));
    }

    V tangent(double u) const {
        if (!bent())
            return right(angle);
        size_t i = lower(u);
        const auto& a = sections[i];
        const auto& b = sections[i + 1];
        return right(mix(a.angle, b.angle, clamp((u - a.s) / (b.s - a.s), 0.0, 1.0)));
    }

    V at(double u, double offset = 0.0) const {
        if (!bent())
            return center + right(angle) * u + right(angle).cw() * offset;
        size_t i = lower(u);
        const auto& a = sections[i];
        const auto& b = sections[i + 1];
        double t = (u - a.s) / (b.s - a.s);
        if (t < 0.0)
            return a.p + right(a.angle) * (u - a.s) + right(a.angle).cw() * offset;
        if (t > 1.0)
            return b.p + right(b.angle) * (u - b.s) + right(b.angle).cw() * offset;
        return (a.p + right(a.angle).cw() * offset) * (1.0 - t) + (b.p + right(b.angle).cw() * offset) * t;
    }

    // Find the two survey planes straddling the player. Interpolate the
    // normal rather than snapping to a polyline edge at each steering step.
    V local(V p, V* axis = nullptr) const {
        if (!bent()) {
            const V along = right(angle), v = p - center;
            if (axis)
                *axis = along;
            return {v.dot(along), v.dot(along.cw())};
        }
        const auto signedAt = [&](size_t i) {
            const auto& q = sections[i];
            return (p - q.p).dot(right(q.angle));
        };
        size_t lo = 0, hi = sections.size() - 1;
        while (hi > lo + 1) {
            size_t mid = (lo + hi) / 2;
            if (signedAt(mid) >= 0.0)
                lo = mid;
            else
                hi = mid;
        }
        const auto& a = sections[lo];
        const auto& b = sections[hi];
        double d0 = signedAt(lo), d1 = signedAt(hi);
        double t = clamp(d0 / std::max(0.000001, d0 - d1), 0.0, 1.0);
        const V along = right(mix(a.angle, b.angle, t));
        if (axis)
            *axis = along;
        double u = d0 < 0.0 ? a.s + d0 : d1 > 0.0 ? b.s + d1 : mix(a.s, b.s, t);
        return {u, (p - (a.p * (1.0 - t) + b.p * t)).dot(along.cw())};
    }

    bool contains(V p, double pad = 0.0) const {
        if ((p - center).size2() > 6400.0)
            return false;
        const V q = local(p);
        return std::abs(q.x) <= end() - pad && std::abs(q.z) <= w - pad;
    }
};
