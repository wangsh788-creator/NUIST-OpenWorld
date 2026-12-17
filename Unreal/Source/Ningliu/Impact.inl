// Included by Movement.cpp. Walkers are discs and vehicles are capsules,
// including the space between the axles. Cast the whole footprint before
// applying an impulse so a thin object never changes sides in one step.
struct ImpactSweep {
    V start, travel, arm, turnArm, clearance;
    double base, tall, radius;
    Bounds path;
    double fraction = 1.0;
    ImpactContact hit;
    bool overlap = false;

    ImpactSweep(const Pose& from, const Pose& to, const Vehicle* car, double walkerHeight = 1.73)
        : start(from.p), travel(to.p - from.p), base(from.h), tall(car ? car->height() : walkerHeight),
          radius(car ? car->halfWidth() : 0.287) {
        const double half = car ? car->halfLength() - radius : 0.0;
        arm = front(from.ang) * half;
        const V endArm = front(to.ang) * half;
        turnArm = endArm - arm;
        path.expand(start + arm);
        path.expand(start - arm);
        path.expand(to.p + endArm);
        path.expand(to.p - endArm);
        // Bound the bow between the chord and the true turning arc.
        if (half > 0.0)
            radius += (turnArm.size2() / (4.0 * half));
    }

    bool near(V a, V b, double pad) const {
        const double r = radius + pad;
        return std::min(a.x, b.x) <= path.high.x + r && std::max(a.x, b.x) >= path.low.x - r &&
               std::min(a.z, b.z) <= path.high.z + r && std::max(a.z, b.z) >= path.low.z - r;
    }

    // Closest points on two separate 2D segments include an endpoint of at
    // least one of the segments. A zero-length segment represents a post.
    void cast(V a, V b, double pad, double low, double high, ImpactKind kind, int index = -1) {
        if (!near(a, b, pad))
            return;
        const V edge = b - a;
        const double e2 = edge.size2(), reach = radius + pad;
        double t = 0.0;
        for (int i = 0; i < 18; ++i) {
            const V p = start + travel * t, u = arm + turnArm * t;
            V surface{}, gap{};
            double best = 1e30;
            auto keep = [&](V mover, V fixed) {
                const V d = mover - fixed;
                const double d2 = d.size2();
                if (d2 < best) {
                    best = d2;
                    surface = fixed;
                    gap = d;
                }
            };
            auto end = [&](V v) {
                keep(v, e2 > 1e-14 ? a + edge * clamp((v - a).dot(edge) / e2, 0.0, 1.0) : a);
            };
            end(p + u);
            const double u2 = u.size2();
            if (u2 > 1e-14) {
                end(p - u);
                keep(p + u * clamp((a - p).dot(u) / u2, -1.0, 1.0), a);
                if (e2 > 1e-14)
                    keep(p + u * clamp((b - p).dot(u) / u2, -1.0, 1.0), b);
            }
            const double distance = std::sqrt(best);
            const V n = gap / std::max(distance, 1e-12);
            if (t == 0.0 && distance < reach - 0.0001) {
                // A valid pre-update save can graze a post between two of
                // the old probes. Remember the deepest penetration.
                const V push = n * (reach - distance + 0.0002);
                if (push.size2() > clearance.size2())
                    clearance = push;
                overlap = true;
                return;
            }
            // Neither moving endpoint can cross the separating plane before
            // its own arrival time. Testing the ends separately lets a car
            // steer away even while the opposite bumper rotates toward us.
            double step = 2.0;
            auto approachPlane = [&](V tip, V delta) {
                const double closing = -delta.dot(n);
                if (closing > 1e-10)
                    step = std::min(step, std::max(0.0, (tip - surface).dot(n) - reach) / closing);
            };
            approachPlane(p + u, travel + turnArm);
            if (u2 > 1e-14)
                approachPlane(p - u, travel - turnArm);
            if (step > fraction - t + 1e-9)
                return;
            if (step < 1e-8 || i == 17) {
                fraction = t;
                const double h = base + (tall > 2.0 ? 0.84 : arm.size2() < 0.01 ? 0.98 : 0.52);
                hit = {kind, surface + n * pad, n, clamp(h, low, high), 0.0, 0.0, index};
                return;
            }
            t = std::min(fraction, t + step);
        }
    }

    void scan(const Run& sim) {
        const auto& city = *sim.city;
        // The grid is padded by at least 3.7 m. The longest vehicle is
        // 2.91 m from centre to bumper. Cover longer exceptional steps too.
        const int pieces = std::max(1, int(std::ceil(travel.len() / 1.4)));
        for (int i = 0; i < pieces; ++i)
            for (auto item : city.query(start + travel * ((i + 0.5) / pieces))) {
                if (item.kind == 1)
                    for (const auto& solid : city.solidParts(item.index)) {
                        const auto& ring = solid.outline;
                        if (base + 0.048 >= solid.top || base + tall <= solid.bottom ||
                            !near(ring.bounds.low, ring.bounds.high, 0.0))
                            continue;
                        // The NL12/13 baker gives building footprints a buried base.
                        const auto kind = std::abs(city.blocks[item.index].bottom + 0.1) < 0.00001
                                              ? ImpactKind::Building
                                              : ImpactKind::Wall;
                        if (ring.contains(start))
                            overlap = true;
                        V a = ring.pts.back();
                        for (V b : ring.pts) {
                            cast(a, b, 0.0, solid.bottom, solid.top, kind, item.index);
                            a = b;
                        }
                    }
                else if (item.kind == 2) {
                    if (city.damage && city.damage->down(item.index))
                        continue;
                    const auto& pole = city.poles[item.index];
                    if (base + 0.048 >= pole.top || base + tall <= pole.bottom)
                        continue;
                    // tools/navigation.py writes a fixed 3.65 m trunk cylinder.
                    const bool tree = std::abs(pole.top - 3.65) < 0.00001 && pole.bottom == 0.0;
                    cast(pole.p, pole.p, pole.r, pole.bottom, pole.top,
                         tree ? ImpactKind::Tree : ImpactKind::Pole, item.index);
                } else if (item.kind == 8 && base < 1.995 && base >= -1.85 && base + tall >= -1.29) {
                    for (const auto& rail : city.fenceParts(item.index))
                        cast(rail.a, rail.b, 0.156, -1.29, 1.995, ImpactKind::Fence, item.index);
                }
            }
        if (city.damage)
            for (int i = 0; i < pieces; ++i)
                for (int j : city.fallenNear(start + travel * ((i + 0.5) / pieces))) {
                    const auto& log = city.damage->sites[j];
                    if (base + 0.048 >= log.base + log.height || base + tall <= log.base)
                        continue;
                    cast(log.point, log.end(), log.width * 0.5, log.base, log.base + log.height,
                         ImpactKind::Tree, log.index);
                }
        for (int i = 0; i < int(sim.cars.size()); ++i) {
            const auto& v = sim.cars[i];
            if (i == sim.driving || v.sunk || base >= v.pose.h + v.height() || base + tall <= v.pose.h + 0.09 ||
                !near(v.pose.p, v.pose.p, v.halfLength()))
                continue;
            const V u = front(v.pose.ang) * (v.halfLength() - v.halfWidth());
            cast(v.pose.p - u, v.pose.p + u, v.halfWidth(), v.pose.h, v.pose.h + v.height(),
                 ImpactKind::Vehicle, i);
        }
    }

    static void respond(Run& sim, ImpactContact event, V& velocity, Vehicle* car, V centre) {
        const V n = event.normal;
        const double speed = -velocity.dot(n);
        if (speed <= 0.0)
            return;
        const V tangent = velocity + n * speed;
        if (speed > sim.impact) {
            event.speed = sim.impact = speed;
            event.scrape = tangent.len();
            if (car && sim.city->damage)
                event.broken = sim.city->breakImpact(event, *car, sim.unrestricted);
            sim.contact = event;
        }
        // Friction is limited by normal impulse. A grazing scrape keeps its
        // momentum along the wall, while a square hit loses most of it.
        const bool tree = event.kind == ImpactKind::Tree;
        const bool rail = event.kind == ImpactKind::Fence || event.kind == ImpactKind::Pole;
        const double friction = car ? (tree ? 0.32 : rail ? 0.19 : 0.14) : 0.09;
        const double loss =
            std::min(0.45, friction * std::max(0.0, speed - 1.35) / std::max(0.001, tangent.len()));
        double recoil = clamp((speed - 3.7) * 0.24, 0.0, 1.2);
        if (car) {
            const bool bus = car->type == Type::Shuttle, bike = car->type == Type::Scooter;
            const double restitution = tree ? 0.085 : rail ? 0.15 : 0.115;
            recoil = clamp((speed - 1.55) * restitution * (bus ? 0.65 : 1.0), 0.0,
                           bus    ? 1.7
                           : bike ? 1.45
                                  : 3.0);
            if (event.broken >= 0 && !tree && sim.city->damage) {
                const auto& site = sim.city->damage->sites[event.broken];
                // A yielded panel takes energy out of the impact. Let the
                // remaining motion sweep the opening and any obstacle beyond.
                const double retained = rail ? 0.58 : site.through ? 0.39 : 0.13;
                recoil = -std::min(rail ? 12.0 : site.through ? 9.0 : 2.5, speed * retained);
            }
            // Signed moment of the normal impulse about the vehicle centre.
            // A symmetrical head-on hit has no torque, a corner glances away.
            const double lever = (event.point - centre).cw().dot(n) / car->halfLength();
            const double yaw = lever * clamp((speed - 1.4) * 0.097, 0.0, bus ? 0.63 : bike ? 1.32 : 1.04);
            car->steerYaw = car->steerYaw * clamp(1.0 - 0.083 * speed, 0.22, 1.0) + yaw;
        }
        velocity = tangent * (1.0 - loss) + n * recoil;
    }

    // Tunnel ramps have a height-dependent envelope rather than a polygon
    // footprint. The same resolver also recovers an embedded starting pose.
    static V separate(Run& sim, Pose& pose, const Vehicle* car, bool parked) {
        const V initial = pose.p;
        const V axis = car ? front(pose.ang) * (car->halfLength() - car->halfWidth()) : V{};
        const double r = car ? car->halfWidth() : 0.287;
        for (double k : {1.0, -1.0, 0.5, -0.5, 0.0}) {
            const V probe = pose.p + axis * k;
            V q = probe;
            if (parked)
                for (int i = 0; i < int(sim.cars.size()); ++i) {
                    const auto& other = sim.cars[i];
                    if (i != sim.driving && !other.sunk)
                        other.overlaps(q, pose.h, r);
                }
            sim.city->resolve(q, pose.h, r, car ? car->height() : sim.posture.height(), pose.h);
            pose.p += q - probe;
            if (!car)
                break;
        }
        return pose.p - initial;
    }

    static void move(Run& sim, Pose before, Pose& target, V& velocity, double dt, Vehicle* car = nullptr) {
        Pose safe = before;
        // Recast the remaining time after sliding so a second wall or post
        // in a corner can stop us. A bounded loop never advances unchecked.
        for (int pass = 0; pass < 4; ++pass) {
            ImpactSweep sweep(safe, target, car, sim.posture.height());
            sweep.scan(sim);
            if (sweep.overlap && pass == 0) {
                // Repair the old pose first so a loaded velocity cannot
                // carry the player out through the far side of a thin wall.
                V shift = separate(sim, safe, car, true);
                if (shift.size2() < 1e-14) {
                    shift = sweep.clearance;
                    safe.p += shift;
                }
                if (shift.size2() > 1e-14) {
                    target.p += shift;
                    continue;
                }
            }
            if (sweep.hit.kind == ImpactKind::None) {
                safe = target;
                break;
            }
            safe.p += sweep.travel * sweep.fraction + sweep.hit.normal * 0.0002;
            safe.ang = turn(safe.ang + turn(target.ang - safe.ang) * sweep.fraction);
            respond(sim, sweep.hit, velocity, car, safe.p);
            dt *= 1.0 - sweep.fraction;
            target = safe;
            target.p += velocity * dt;
            if ((target.p - safe.p).size2() < 1e-14)
                break;
        }
        target = safe;
        for (const auto& cut : sim.city->cuts)
            if ((target.p - cut.center).size2() < 7100.0) {
                const V push = separate(sim, target, car, false);
                if (push.size2() > 0.00000001) {
                    const V n = push.unit();
                    const double r = car ? car->halfWidth() : 0.287;
                    respond(sim, {ImpactKind::Wall, target.p - n * r, n, target.h + (car ? 0.52 : 0.98)},
                            velocity, car, target.p);
                }
                break;
            }
    }
};
