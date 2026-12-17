// Free-roam checkpoint drill. No extra persistent bikes or permits are
// created. Until it has come through, a delivery belongs to this apron only.
void BikeFleet::cancelEntry(Run& sim) {
    const int id = sim.returnBike;
    if (!valid(id))
        return;
    if (sim.driving == id)
        sim.driving = -1;
    if (pending == id)
        pending = -1;
    if (scanned == id)
        scanned = -1;
    if (previous == id)
        previous = -1;
    sim.cars[id] = original;
    sim.clearEscort();
    sim.returnBike = sim.returnPost = -1;
}

int BikeFleet::startEntry(Run& sim, int post, bool shared, bool sandbox) {
    if (!sandbox || sim.metro.inside() || sim.driving >= 0 || post < 0 ||
        post >= int(sim.city->guards.size()) || onQuest())
        return -1;
    const auto& g = sim.city->guards[post];
    if (g.internal())
        return -1;
    cancelEntry(sim);
    int id = own;
    if (shared) {
        id = -1;
        for (int i = 0; i < int(slots.size()); ++i)
            if (hasPermit(i) && !rented(i) && !sim.cars[i].sunk && charge(i) > 12.0 &&
                (id < 0 || charge(i) > charge(id)))
                id = i;
        if (id < 0)
            return -1;
    }
    const double yaw = (g.out * -1.0).yaw();
    for (double offset : {-g.cycleLane, 0.0, 1.12, -1.12, 2.24, -2.24, 3.36, -3.36, 4.48, -4.48}) {
        if ((offset == -g.cycleLane && !g.markedRoad()) || std::abs(offset) > g.width - 0.64)
            continue;
        V base = g.center + g.out.cw() * offset;
        V p = base + g.out * 4.87;
        bool free = !sim.city->inCampusAt(base + g.out * 3.18, 0.05) &&
                    sim.city->scooterFits(base - g.out * 2.54, yaw, 0.05);
        for (int i = -12; i <= 23 && free; ++i) {
            const auto q = base + g.out * (i * 0.28);
            const auto floor = sim.city->ground(q);
            free = std::abs(floor.h) < 0.22 && floor.tunnel < 0 && canStand(sim, id, q, yaw, floor.h, true);
        }
        if (!free)
            continue;
        original = sim.cars[id];
        parked(sim.cars[id], {p, sim.city->ground(p).h, yaw});
        pending = scanned = previous = -1;
        sim.place(p + g.out * 1.47, yaw, 0.055);
        sim.returnBike = id;
        sim.returnPost = post;
        return id;
    }
    return -1;
}

bool BikeFleet::canRegister(const Run& sim, int post) const {
    if (!valid(sim.driving) || post < 0 || post >= int(sim.city->guards.size()) || sim.escort >= 0 ||
        sim.city->checkpoint(sim.focus()) != post || sim.inWater ||
        (!sim.unrestricted && std::abs(sim.cars[sim.driving].speed) > 1.25))
        return false;
    const auto& g = sim.city->guards[post];
    if (!g.nearby(sim.focus().p, 7.0))
        return false;
    if (g.internal())
        return sim.driving == own && stage != 2 && sim.city->inCampusAt(sim.focus().p, sim.focus().h);
    return ((sim.unrestricted && sim.driving == own && stage == 2) ||
            (sim.driving == sim.returnBike && sim.returnPost == post)) &&
           !sim.city->scooterFits(sim.focus().p, sim.focus().ang, sim.focus().h);
}

bool BikeFleet::registerWalk(Run& sim, int post) {
    if (!canRegister(sim, post))
        return false;
    const auto& g = sim.city->guards[post];
    sim.escort = post;
    sim.escortSide = g.internal() && g.depth(sim.focus().p) < 0 ? -1 : 1;
    stopBike(sim.cars[sim.driving]);
    return true;
}

bool BikeFleet::canRush(const Run& sim, int post, bool sandbox) const {
    if (!sandbox || sim.metro.inside() || !valid(sim.driving) || sim.inWater || sim.escort >= 0 ||
        sim.forcing || post < 0 || post >= int(sim.city->guards.size()) ||
        sim.city->checkpoint(sim.focus()) != post)
        return false;
    const auto& g = sim.city->guards[post];
    if (!g.nearby(sim.focus().p, 7.0) || std::abs(sim.focus().h) > 0.6 || sim.cars[sim.driving].air)
        return false;
    const double side = g.depth(sim.focus().p);
    if (sim.unrestricted)
        return std::abs(side) > 0.1;
    if (g.internal())
        return std::abs(side) > 0.42 && sim.city->inCampusAt(sim.focus().p, sim.focus().h);
    return side > 0.1 &&
           ((sim.returnBike == sim.driving && sim.returnPost == post) ||
            (sim.driving == own && stage == 2 && !sim.city->inCampusAt(sim.focus().p, sim.focus().h)));
}

bool BikeFleet::forceEntry(Run& sim, int post, bool sandbox) {
    if (!canRush(sim, post, sandbox))
        return false;
    const auto& g = sim.city->guards[post];
    const int side = g.depth(sim.focus().p) < 0 ? -1 : 1;
    if (front(sim.focus().ang).dot(g.out) * side > -0.45)
        return false;
    sim.escort = post;
    sim.escortSide = side;
    sim.forcing = true;
    sim.rushLeft = 5.5;
    return true;
}
