// World geometry already clipped this segment. Keep the nearest visible
// object, including on the short segment from a turret to its muzzle.
void FreeKit::traceActors(const Run& sim, Pose start, Pose finish, ShotHit& hit, bool practice) const {
    const V path = finish.p - start.p;
    const double rise = finish.h - start.h;
    const V backwards = path.size2() > 1e-10 ? path.unit() * -1 : front(start.ang) * -1;
    auto capture = [&](double t, int person, int hull) {
        if (t < 0 || t > 1 || (hit.hit() && t >= hit.fraction))
            return;
        hit = {{start.p + path * t, start.h + t * rise, start.ang}, backwards, t};
        hit.person = person;
        hit.hull = hull;
    };
    auto interval = [](double x, double dx, double lo, double hi, double& first, double& last) {
        if (std::abs(dx) < 1e-10)
            return x >= lo && x <= hi;
        const double a = (lo - x) / dx, b = (hi - x) / dx;
        first = std::max(first, std::min(a, b));
        last = std::min(last, std::max(a, b));
        return first <= last;
    };
    auto vehicle = [&](int index, const Hull& body) {
        const auto d = start.p - body.at.p;
        double first = 0, last = hit.fraction;
        if (!interval(start.h - body.at.h, rise, .06, body.height, first, last))
            return;
        const auto axis = front(body.at.ang), side = right(body.at.ang);
        if (interval(d.dot(side), path.dot(side), -body.halfWidth, body.halfWidth, first, last) &&
            interval(d.dot(axis), path.dot(axis), -body.halfLength, body.halfLength, first, last))
            capture(first, -1, index);
    };
    for (int i = 0; i < int(sim.cars.size()); ++i) {
        const auto& car = sim.cars[i];
        if (!car.sunk && i != sim.driving)
            vehicle(i, {car.pose, car.halfWidth(), car.halfLength(),
                        car.type == Type::Scooter ? 1.02 : car.height()});
    }
    for (int i = 0; i < int(traffic.size()); ++i)
        vehicle(i + int(sim.cars.size()), traffic[i]);
    if (practice)
        return;
    const double a = path.size2();
    for (int i = 0; i < int(people.size()); ++i) {
        const auto& actor = people[i];
        const auto d = start.p - actor.at.p;
        double first = 0, last = hit.fraction;
        if (!interval(start.h - actor.at.h, rise, actor.seated() ? .33 : .02, actor.seated() ? 1.64 : 1.78,
                      first, last))
            continue;
        const double radius = actor.seated() ? .36 : .31;
        const double b = d.dot(path), c = d.size2() - radius * radius;
        if (a < 1e-10) {
            if (c > 0)
                continue;
        } else {
            const double disc = b * b - a * c;
            if (disc < 0)
                continue;
            const double root = std::sqrt(disc);
            first = std::max(first, (-b - root) / a);
            last = std::min(last, (-b + root) / a);
        }
        if (first <= last)
            capture(first, i, -1);
    }
}

void FreeKit::mark(const char* text) {
    feedback = text;
    confirmation = .81;
    hitMarker = .19;
}

void FreeKit::contact(int index, V direction, double impulse) {
    const Contact& person = people[index];
    for (const auto& prior : touches)
        if (prior.who.key() == person.key())
            return;
    touches.push_back({person, direction, impulse});
    ++impacts;
    mark(impulse > 4.5 ? "击倒" : "击退");
}

// Only hits near one another on the same object contribute to a break.
// Discard stale chips and cap storage during long free-roam sessions.
void FreeKit::chip(const City& city, const ShotHit& hit) {
    const auto kind = hit.kind;
    if (kind != ImpactKind::Tree && kind != ImpactKind::Fence && kind != ImpactKind::Building &&
        kind != ImpactKind::Wall) {
        mark("击中");
        return;
    }
    std::erase_if(chips, [&](const Chip& c) { return clock - c.touched > 12; });
    const int needed = kind == ImpactKind::Tree ? 4 : kind == ImpactKind::Fence ? 5 : 10;
    mark(kind == ImpactKind::Tree ? "树干受力" : kind == ImpactKind::Fence ? "围栏受力" : "墙体受力");
    for (auto it = chips.begin(); it != chips.end(); ++it) {
        if (it->spot.kind != kind || it->spot.index != hit.index ||
            (kind != ImpactKind::Tree && rangeTo(hit.at, it->spot.at) > 1.24))
            continue;
        it->touched = clock;
        if (++it->count >= needed) {
            if (city.blast(hit, kind == ImpactKind::Tree || kind == ImpactKind::Fence ? .94 : .32) >= 0)
                mark(kind == ImpactKind::Tree ? "树干折断" : "结构受损");
            chips.erase(it);
        }
        return;
    }
    if (chips.size() >= 40)
        chips.erase(chips.begin());
    chips.push_back({hit, clock, 1});
}
