// Included by City.cpp. Positions, openings, rendering and contact resolution
// all use the same segments. The bends across the underpasses are on the
// cover slabs, never across an open approach ramp.
bool City::scooterFits(V p, double yaw, double h) const {
    if (!inCampusAt(p, h) || !std::isfinite(yaw))
        return false;
    const V f = front(yaw) * 0.87, r = right(yaw) * 0.34;
    for (double t : {-1.0, 0.0, 1.0}) {
        const V pt = p + f * t;
        if (!inCampusAt(pt + r, h) || !inCampusAt(pt - r, h))
            return false;
    }
    return true;
}

void City::buildPerimeter() {
    // Clear the full working forecourt of the existing gates. Narrower gaps
    // match the actual width of the pedestrian paths and maintenance drives.
    entrances = {{{-1364.92, 407.56}, 22.06}, {{-1119.435, 125.625}, 33.15}, {{-1174.4, 407.9}, 2.14},
                 {{-1169.8, 383.9}, 2.14},    {{-1392.6, -109.6}, 6.14},     {{-1739.4, -33.0}, 6.14},
                 {{-1735.333, 361.097}, 5.6}, {{-1754.915, 363.976}, 5.6},   {{-2731.93, 967.78}, 6.14},
                 {{-2174.8, 664.5}, 6.14},    {{-1890.4, 7.5}, 2.48},        {{-1906.0, 8.1}, 2.12},
                 {{-2321.5, 45.5}, 6.08},     {{-2336.2, 45.3}, 6.08},       {{-2898.64, 92.21}, 6.14},
                 {{-1879.04, 440.77}, 6.48}};
    for (const Area& parcel : campusParcels()) {
        const size_t begin = fences.size();
        V prev = parcel.pts.back();
        for (V next : parcel.pts) {
            const V a = prev;
            prev = next;
            const double length = (next - a).len();
            const V axis = (next - a).unit();
            std::vector<std::pair<double, double>> spaces;
            for (auto opening : entrances) {
                const double u = (opening.center - a).dot(axis), v = (opening.center - a).dot(axis.cw());
                if (std::abs(v) >= opening.radius)
                    continue;
                const double run = std::sqrt(opening.radius * opening.radius - v * v);
                if (u + run <= 0 || u - run >= length)
                    continue;
                spaces.emplace_back(std::max(0.0, u - run), std::min(length, u + run));
            }
            spaces.emplace_back(length, length);
            std::sort(spaces.begin(), spaces.end());
            double start = 0;
            for (auto gap : spaces) {
                if (gap.first - start > 0.27) {
                    const V from = a + axis * start, to = a + axis * gap.first;
                    // Split very long edges before inserting them in the spatial grid.
                    const int chunks = std::max(1, int(std::ceil((to - from).len() / 29.0)));
                    for (int n = 0; n < chunks; ++n) {
                        const V l = from + (to - from) * (double(n) / chunks);
                        const V r = from + (to - from) * (double(n + 1) / chunks);
                        add(l, r, 4.1, 8, int(fences.size()));
                        fences.push_back({l, r});
                    }
                }
                start = std::max(start, gap.second);
            }
        }
        for (size_t i = begin; i < fences.size(); ++i) {
            auto& before = fences[i == begin ? fences.size() - 1 : i - 1];
            auto& here = fences[i];
            before.end = here.start = (before.b - here.a).size2() > 0.08;
        }
    }
    // Main split gates each have a guard at both driveways. Secondary
    // entrances have one. The historic arch is entirely inside campus.
    const auto post = [&](int gate, V center, V outer, double width, double preferred) {
        outer = outer.unit();
        V stand = center;
        double best = 1e20;
        // Keep the larger gates staffed on the shoulder of the drive.
        // The check coverage includes the footpath beyond that shoulder.
        const double shoulder = gate == 0 ? 4.47 : gate == 1 ? 5.59 : width;
        const double target = gate == 0 ? 1.65 : gate == 1 ? -2.52 : 3.55;
        for (double side : {preferred, -preferred})
            for (double depth : {target, 3.55, -3.55, 4.55, -4.55, 2.52, -2.52, 1.65, -1.65}) {
                for (double off : {0.0, 0.7, -0.45, 1.36, -1.12, 2.15, 2.84}) {
                    const V p = center + outer.cw() * (side * (shoulder + off)) + outer * depth;
                    const auto floor = ground(p);
                    if (floor.wet || floor.track || floor.tunnel >= 0 || std::abs(floor.h) > 0.2 ||
                        blocked(p, floor.h, 0.46, 1.94))
                        continue;
                    double cost =
                        std::abs(off) * 1.7 + std::abs(depth - target) * 0.23 + (side == preferred ? 0.0 : 1.1);
                    for (auto item : query(p))
                        if (item.kind == 7) {
                            const auto& lane = lanes[item.index];
                            const double dist = (onLine(p, lane.a, lane.b) - p).len();
                            if (dist < lane.width * 0.5 + 0.46)
                                cost += 12.0;
                        }
                    // Keep sightlines from both stop lines free of tree trunks,
                    // gate pillars and corner wall sections, even at side gates.
                    if (cost >= best)
                        continue;
                    for (double approach : {-GuardPost::stopLine, 4.87}) {
                        const V direction = (center + outer * approach - p).unit();
                        const V r = direction.cw();
                        for (double t = 0.61; t <= 2.86; t += 0.22) {
                            const V q = p + direction * t;
                            if (blocked(q, 1.05, 0.29, 0.79) ||
                                blocked(q - r * (0.512 * t / 2.57), 1.05, 0.18, 0.74)) {
                                cost += 7.0;
                                break;
                            }
                        }
                    }
                    if (cost < best) {
                        stand = p;
                        best = cost;
                    }
                }
            }
        guards.push_back({center, outer, stand, width, gate});
        add(stand, stand, 4.0, 2, int(poles.size()));
        poles.push_back({stand, 0.254, 1.85, 0.0});
    };
    const V south = right(-0.129).cw(), east = right(0.22649);
    for (double k : {1.0, -1.0}) {
        post(0, entrances[0].center + south.cw() * (k * 14.0), south, 7.96, -k);
        post(1, entrances[1].center + east.cw() * (k * 14.63), east, 8.9, -k);
    }
    for (int i = 2; i < int(entrances.size()) - 1; ++i) {
        const auto& g = entrances[i];
        V outer{};
        double best = 1.0e20;
        for (const Area& ring : campusParcels()) {
            V a = ring.pts.back();
            for (V b : ring.pts) {
                const double d = (onLine(g.center, a, b) - g.center).size2();
                if (d < best) {
                    outer = (b - a).unit().cw();
                    best = d;
                }
                a = b;
            }
        }
        // Wenchang has two surface gates north of the twin portals. Match
        // the approach bearing, independent of the skewed property line.
        if (i == 6 || i == 7)
            outer = right(-0.146019) * (i == 6 ? -1.0 : 1.0);
        post(i, g.center, outer, g.radius + 0.34, 1.0);
    }
    // Surveyed pairs in metres (inward, across the gate). The waterside
    // path has no dry shoulder until the first bank. At the service road
    // the pad is on the surface side, clear of the tunnel mouth.
    static constexpr V bays[] = {{10.75, -8.0}, {10.75, 9.5}, {10.75, 8.5},   {10.75, -7.5}, {72.0, 2.0},
                                 {10.75, 7.5},  {11.5, 9.5},  {14.0, -10.25}, {27.3, -8.5},  {11.8, -8.3},
                                 {11.75, 8.0},  {10.75, 8.0}, {10.75, 7.5},   {10.75, -7.5}, {10.75, 8.0},
                                 {10.75, -8.5}, {10.25, 8.0}};
    if (guards.size() == std::size(bays))
        for (size_t i = 0; i < guards.size(); ++i) {
            auto& g = guards[i];
            g.bay = g.center - g.out * bays[i].x + g.out.cw() * bays[i].z;
            if (g.besideCanal()) {
                // The bridge paving falls a few centimetres short of the bank.
                // Join the marked parking to it with a supported, level landing.
                const auto p = g.landing(), u = g.out.cw() * (g.landingWidth * 0.5),
                           v = g.out * (g.landingLength * 0.5);
                Step deck;
                deck.h = g.landingHeight;
                deck.area.pts = {p - u - v, p + u - v, p + u + v, p - u + v};
                for (auto q : deck.area.pts)
                    deck.area.bounds.expand(q);
                add(deck.area.bounds.low, deck.area.bounds.high, 0.0, 5, int(steps.size()));
                steps.push_back(deck);
            }
        }
    // Only the actual perimeter by China Meteorology Valley has a post.
    const auto& valley = entrances.back();
    post(16, valley.center, V{7.77, 51.64}.unit(), valley.radius + 0.34, 1.0);
    auto& g = guards.back();
    g.bay = g.center - g.out * 11.0 + g.out.cw() * 9.0;
}

int City::checkpoint(Pose p, double reach) const {
    if (p.h > 1.98 || p.h < -0.95)
        return -1;
    int id = -1;
    double best = 1.0e20;
    for (int i = 0; i < int(guards.size()); ++i) {
        const auto& check = guards[i];
        const double d = (p.p - check.center).size2();
        if (d < best && (check.nearby(p.p, reach) || (p.p - check.stand).size2() < 18.49)) {
            id = i;
            best = d;
        }
    }
    return id;
}

V City::inspectionAxis(const GuardPost& post, V approach) const {
    // Offset the camera for the dialogue column. For a very close visitor
    // frame over the vacant shoulder so their own head cannot hide the guard.
    V d = approach - post.stand;
    if (d.size2() < 0.01)
        d = post.center - post.stand;
    const double facing = d.yaw();
    const V base = post.stand;
    for (double offset :
         {0.0, 0.37, -0.37, 0.75, -0.75, 1.12, -1.12, 1.57, -1.57, 2.04, -2.04, 2.6, -2.6, halfTurn}) {
        V f = front(facing + offset), r = f.cw();
        bool clear = true;
        for (double t = 0.59; t < 2.82; t += 0.17) {
            const V q = base + f * t;
            if (blocked(q, 1.05, 0.232, 0.75) || blocked(q - r * (0.512 * t / 2.57), 1.08, 0.187, 0.68)) {
                clear = false;
                break;
            }
        }
        if (clear)
            return f;
    }
    return (post.center - base).unit();
}

bool City::fenceBetween(V a, V b, double h) const {
    if (h >= 1.995 || h < -1.85)
        return false;
    // Used for short arm reach, dismounts and summoning, even if both
    // endpoints happen to be clear on opposite sides of a fence.
    const V d = b - a;
    for (auto obj : query((a + b) * 0.5))
        if (obj.kind == 8)
            for (const auto& rail : fenceParts(obj.index)) {
                const V r = rail.b - rail.a;
                const double det = d.cw().dot(r);
                if (std::abs(det) < 1e-8)
                    continue;
                const double u = (rail.a - a).cw().dot(r) / det;
                const double v = d.cw().dot(a - rail.a) / det;
                if (u >= 0 && u <= 1 && v >= 0 && v <= 1)
                    return true;
            }
    return false;
}

bool City::nearFence(V p, double radius, double h) const {
    if (h >= 1.995 || h < -1.85)
        return false;
    for (auto obj : query(p))
        if (obj.kind == 8)
            for (const auto& rail : fenceParts(obj.index)) {
                if ((p - onLine(p, rail.a, rail.b)).size2() < (radius + 0.156) * (radius + 0.156))
                    return true;
            }
    return false;
}

void City::buildTicketBanks() {
    for (int station = 0; station < 2 && station < int(stations.size()); ++station) {
        const auto& path = paths[station * 2];
        if (path.size() < 9)
            continue;
        const auto& st = stations[station];
        const V ax = right(st.angle);
        // Match the measured hall landing, including the different offset
        // at Xiejiadian. Track separation is 5.55 m.
        const V landing = path[7].p + ax * (st.p - path[7].p).dot(ax);
        for (int side : {-1, 1}) {
            TicketBank g{landing + ax * (side < 0 ? -17.23 : 11.68), ax * side, station, path[7].h};
            gates.push_back(g);
            // Fixed readers at the edges of the wide bidirectional lane.
            // Moving leaves are a per-player rule, not permanent path blockers.
            for (double k : {-1.0, 1.0}) {
                Solid stand;
                stand.bottom = g.level;
                stand.top = g.level + 1.13;
                for (auto v : std::array<V, 4>{V{0.91, -0.88}, V{1.68, -0.88}, V{1.68, 0.88}, V{0.91, 0.88}}) {
                    const auto q = g.at(k * v.x, v.z);
                    stand.outline.pts.push_back(q);
                    stand.outline.bounds.expand(q);
                }
                add(stand.outline.bounds.low, stand.outline.bounds.high, 3.7, 1, int(blocks.size()));
                blocks.push_back(std::move(stand));
            }
        }
    }
}

int City::paidSite(Pose p) const {
    if (p.h < 5.54 || p.h > 16.4)
        return -1;
    for (int i = 0; i < int(gates.size()) / 2; ++i) {
        const auto& st = stations[i];
        const double along = (p.p - st.p).dot(front(st.angle));
        if (std::abs(along) > 51.5)
            continue;
        if (gates[2 * i].depth(p.p) <= 0.0 && gates[2 * i + 1].depth(p.p) <= 0.0)
            return i;
    }
    return -1;
}

int City::gateAt(Pose p, double reach) const {
    if (p.h < 5.7 || p.h > 8.3)
        return -1;
    for (int i = 0; i < int(gates.size()); ++i) {
        const auto& g = gates[i];
        if ((p.p - g.center).size2() > reach * reach + 15.0)
            continue;
        if (std::abs(g.depth(p.p)) <= reach && std::abs(g.across(p.p)) < 3.32)
            return i;
    }
    return -1;
}
