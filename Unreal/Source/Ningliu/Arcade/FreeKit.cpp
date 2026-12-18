#include "FreeKit.h"

namespace nl {
namespace {
Pose along(Pose from, double tilt, double distance) {
    return {from.p + front(from.ang) * (distance * std::cos(tilt)), from.h + distance * std::sin(tilt),
            from.ang};
}

double rangeTo(Pose a, Pose b) {
    return std::hypot((a.p - b.p).len(), a.h - b.h);
}
} // namespace

Pose Kite::position(double time) const {
    Pose p = anchor;
    p.p += right(p.ang) * (amplitude * std::sin(phase + time * 1.23));
    p.h += .47 * std::sin(phase * 2.7 + time * 2.1);
    return p;
}

void FreeKit::clearEffects() {
    touches.clear();
    chips.clear();
    people.clear();
    traffic.clear();
    confirmation = 0;
    rounds.clear();
    bursts.clear();
    kites.clear();
    contest = summary = 0;
}

void FreeKit::select(Gear item, double yaw) {
    gear = item;
    input = {};
    rig = {};
    rig.turret = yaw;
    rig.elevation = -.04;
    scope = false;
    rest = reload = recoil = flash = zoom = shake = hitMarker = 0;
}

void FreeKit::camera(const Run& sim, double yaw, double tilt) {
    if (!active())
        return;
    const auto& p = sim.player;
    pitch = tilt + recoil * (mounted() ? .012 : .025);
    eye = {p.p, p.h + 1.60, yaw};
    if (mounted()) {
        const bool high = heli();
        Pose anchor = {p.p, p.h + (high ? 2.46 : 2.3), yaw};
        const double arm = high ? 19.2 : 14.4;
        const double lift = high ? 1.86 : 1.18;
        pitch = clamp(pitch, high ? -1.4 : -.51, high ? 1.14 : .83);
        if (scope) {
            // A forward sight between the pods or over the turret.
            eye = {p.p + front(yaw) * (high ? 2.30 : .91), p.h + (high ? 1.51 : 2.68), yaw};
        } else {
            const double raised = lift * (1.0 - .86 * zoom);
            auto desired = along(anchor, pitch, -arm * (1.0 - .36 * zoom));
            desired.h = std::max(desired.h + raised, sim.city->ground(desired.p, desired.h).h + .34);
            double t = sim.city->cameraFraction(anchor, desired, .22);
            eye.p = anchor.p + (desired.p - anchor.p) * t;
            eye.h = mix(anchor.h, desired.h, t);
        }
    }
    sight = sim.city->traceShot(eye, along(eye, pitch, 475.0));
    traceActors(sim, eye, along(eye, pitch, 475.0), sight, contest > 0);
    traceKite(eye, along(eye, pitch, 475.0), sight);
    range = rangeTo(eye, sight.at);
}

void FreeKit::trail(Burst::Kind type, Pose a, Pose b, double duration, double size) {
    if (bursts.size() >= 160)
        bursts.erase(bursts.begin());
    bursts.push_back({type, a, b, 0.0, duration, size, fired * 23 + int(bursts.size())});
}

void FreeKit::challenge(const Run& sim) {
    if (!active() || !sim.unrestricted)
        return;
    if (contest > 0) {
        contest = 0;
        kites.clear();
        return;
    }
    // Place targets where they can be seen, even on a narrow street. A
    // separate visibility test at the time of impact still respects cover.
    points = 0;
    kites.clear();
    summary = 0;
    for (int j = 0; j < 7; ++j) {
        const double angle = (j & 1 ? 1 : -1) * ((j + 1) / 2) * .168;
        Pose start = eye;
        start.ang += angle;
        const double reach = (mounted() ? 38.0 : 18.0) + (j % 3) * 7.5;
        const double elev = clamp(pitch, -.24, .42) + (j % 2) * .096;
        Pose spot = along(start, elev, reach);
        spot.h = std::max(spot.h, sim.city->ground(spot.p).h + (j == 0 ? 1.62 : 2.25));
        const ShotHit clip = sim.city->traceShot(eye, spot);
        if (clip.hit()) {
            const double safe = rangeTo(eye, clip.at) - 2.1;
            if (safe < (mounted() ? 14.0 : 5.0))
                continue;
            spot = along(start, elev, safe);
            spot.h = std::max(spot.h, sim.city->ground(spot.p).h + 1.65);
        }
        const double sway = j == 0 ? 0.0 : std::min(1.5, rangeTo(eye, spot) * .06);
        bool blocked = false;
        for (double side : {-1.0, 0.0, 1.0}) {
            const V q = spot.p + right(spot.ang) * (sway * side);
            if (sim.city->blocked(q, spot.h - 1.1, .84, 2.2) || sim.city->traceShot(eye, {q, spot.h}).hit())
                blocked = true;
        }
        if (!blocked)
            kites.push_back({spot, j * 1.54, 0, sway});
    }
    contest = kites.empty() ? 0 : 45;
}

// Return the first floating target before the world hit on this segment.
int FreeKit::traceKite(Pose start, Pose finish, ShotHit& hit) const {
    int first = -1;
    const V path = finish.p - start.p;
    const double rise = finish.h - start.h;
    const double den = path.size2() + rise * rise;
    if (den < 1e-8)
        return first;
    for (int i = 0; i < int(kites.size()); ++i) {
        if (kites[i].down > 0)
            continue;
        const Pose q = kites[i].position(clock);
        const double t = clamp(((q.p - start.p).dot(path) + (q.h - start.h) * rise) / den, 0, 1);
        Pose at{start.p + path * t, start.h + rise * t, start.ang};
        if (t < hit.fraction && rangeTo(at, q) <= .79) {
            hit = {at, front(start.ang) * -1, t, ImpactKind::Vehicle, i};
            first = i;
        }
    }
    return first;
}

void FreeKit::pop(int index) {
    auto& k = kites[index];
    k.down = 1.36;
    const auto p = k.position(clock);
    trail(Burst::Pop, p, p, .58, 1);
    hitMarker = .24;
    points += 100;
    best = std::max(best, points);
    ++strikes;
}

#include "KitContacts.inl"

void FreeKit::explode(const Run& sim, const ShotHit& hit, double power, bool practice) {
    const City& city = *sim.city;
    const Pose p = hit.at;
    ++booms;
    trail(Burst::Fireball, p, p, 1.44, power);
    shake = std::max(shake, power * clamp(1.0 - rangeTo(eye, p) / 95, .04, 1));
    // Resolve the shock front before opening the wall it just reached.
    if (!practice && contest <= 0 && hit.hit()) {
        for (int i = 0; i < int(people.size()); ++i) {
            Pose q = people[i].at;
            q.h += .93;
            const auto d = rangeTo(q, p);
            const double radius = 3.65 * std::sqrt(power);
            if (i != hit.person && d > radius)
                continue;
            Pose above{p.p + hit.normal * .09, p.h + .18};
            if (i != hit.person && city.traceShot(above, q).hit())
                continue;
            const V outward = (q.p - p.p).size2() < .001 ? hit.normal * -1 : (q.p - p.p).unit();
            contact(i, outward, 5.2 + 4.0 * clamp(1 - d / radius, 0, 1));
        }
    }
    if (hit.hull >= 0)
        mark("车辆受击");
    if (hit.kind != ImpactKind::Vehicle && hit.hit() && hit.person < 0 && hit.hull < 0) {
        const int id = city.blast(hit, power);
        if (id >= 0 && touches.empty())
            mark(hit.kind == ImpactKind::Tree ? "树干折断" : "结构受损");
    }
    for (int i = 0; i < int(kites.size()); ++i) {
        const auto q = kites[i].position(clock);
        if (!kites[i].down && rangeTo(q, p) <= power * 4.8)
            pop(i);
    }
}

void FreeKit::shoot(const Run& sim) {
    const auto& city = *sim.city;
    const auto& style = spec();
    --magazines[int(gear)];
    ++fired;
    rest = style.interval;
    flash = .072;
    recoil = gear == Gear::Carbine ? .47 : 1.0;
    Pose muzzle = eye;
    muzzle.p += right(eye.ang) * mix(.21, .088, zoom);
    muzzle.h -= .18;
    if (style.speed == 0) {
        auto stop = city.traceShot(eye, along(eye, pitch, 475.0));
        traceActors(sim, eye, along(eye, pitch, 475.0), stop, contest > 0);
        const int target = traceKite(eye, along(eye, pitch, 475.0), stop);
        trail(Burst::Trace, along(muzzle, pitch, .71), stop.at, .077, 1.0);
        if (target >= 0)
            pop(target);
        else if (stop.person >= 0)
            contact(stop.person, front(eye.ang), gear == Gear::Pistol ? 4.0 : 5.2);
        else if (stop.hit()) {
            trail(Burst::Spark, stop.at, stop.at, .28, 1.0);
            if (stop.hull >= 0)
                mark("车辆受击");
            else if (!stop.ground && contest <= 0)
                chip(city, stop);
            if (!stop.ground && stop.hull < 0)
                trail(Burst::Ring, stop.at, {stop.normal, 0}, 6.0, 1.0);
        }
        return;
    }
    const auto& p = sim.player;
    Pose at = eye;
    if (mounted()) {
        at = {p.p, p.h + (tank() ? 1.94 : 1.33), rig.turret};
        if (tank())
            muzzle = along(at, rig.elevation, 4.34);
        else {
            muzzle = along(at, rig.pitch, 1.31);
            muzzle.p += right(p.ang) * ((fired & 1) ? -1.65 : 1.65);
        }
    } else
        muzzle = along(muzzle, pitch, .79);
    auto wall = city.traceShot(at, muzzle);
    traceActors(sim, at, muzzle, wall, contest > 0);
    if (wall.hit()) {
        explode(sim, wall, style.power, contest > 0);
        return;
    }
    // Converge the muzzle and the lens on the selected point. A turning
    // turret must catch up before it can fire along the sight line.
    double heading = eye.ang, elev = pitch;
    const double dist = (sight.at.p - muzzle.p).len();
    if (sight.hit() && dist > .4) {
        heading = (sight.at.p - muzzle.p).yaw();
        elev = std::atan2(sight.at.h - muzzle.h, dist);
    }
    if (tank()) {
        heading = turn(rig.turret + clamp(turn(heading - rig.turret), -.08, .08));
        elev = rig.elevation + clamp(elev - rig.elevation, -.1, .1);
    }
    muzzle.ang = heading;
    rounds.push_back({muzzle, muzzle, front(heading) * (style.speed * std::cos(elev)),
                      style.speed * std::sin(elev), 0, gear, contest > 0});
}

void FreeKit::advanceRounds(const Run& sim, double dt) {
    for (auto& round : rounds) {
        const auto& spec0 = kits[int(round.gear)];
        Pose next = round.at;
        next.p += round.velocity * dt;
        next.h += round.rise * dt - .5 * spec0.gravity * dt * dt;
        auto hit = sim.city->traceShot(round.at, next);
        traceActors(sim, round.at, next, hit, round.practice || contest > 0);
        traceKite(round.at, next, hit);
        round.age += dt;
        round.rise -= dt * spec0.gravity;
        round.at = hit.at;
        if (hit.hit() || round.age >= 7.0) {
            explode(sim, hit, spec0.power, round.practice);
            round.age = 8;
        }
    }
    std::erase_if(rounds, [](const Round& r) { return r.age >= 7; });
}

void FreeKit::step(Run& sim, const Commands& cmd, double tilt, double dt) {
    touches.clear();
    if (!sim.unrestricted || !sim.city || dt <= 0)
        return;
    dt = std::min(.15, dt);
    clock += dt;
    for (auto& b : bursts)
        b.age += dt;
    std::erase_if(bursts, [](const Burst& b) { return b.age >= b.duration; });
    if (contest > 0) {
        contest = std::max(0.0, contest - dt);
        for (auto& k : kites)
            k.down = std::max(0.0, k.down - dt);
        if (contest == 0) {
            summary = 5.0;
            kites.clear();
        }
    } else
        summary = std::max(0.0, summary - dt);
    confirmation = std::max(0., confirmation - dt);
    advanceRounds(sim, dt);
    if (!active())
        return;
    if (mounted())
        rig.step(sim, heli(), cmd, input.climb, tilt, dt);
    recoil *= std::exp(-dt * 12.5);
    flash = std::max(0.0, flash - dt);
    shake *= std::exp(-dt * 5.8);
    hitMarker = std::max(0.0, hitMarker - dt);
    zoom = mix(zoom, input.aim ? 1.0 : 0.0, 1.0 - std::exp(-dt * 14.0));
    camera(sim, cmd.view, tilt);
    if (tank() && sight.hit()) {
        const V d = sight.at.p - sim.player.p;
        const double aim = std::atan2(sight.at.h - sim.player.h - 1.94, d.len());
        rig.elevation = approach(rig.elevation, clamp(aim, -.32, .88), 1.85 * dt);
    }
    rest -= dt;
    if (reload > 0) {
        reload = std::max(0.0, reload - dt);
        if (reload <= 0) {
            magazines[int(gear)] = spec().capacity;
            ++fills;
        }
    }
    if (reload == 0 && ammo() < spec().capacity && (input.reload || !ammo()))
        reload = spec().reload;
    const bool fire = input.press || (input.held && gear != Gear::Pistol);
    if (fire && reload <= 0 && ammo() && rest <= 0) {
        const double spare = input.held ? clamp(rest, -dt, 0) : 0;
        shoot(sim);
        rest += spare;
        if (!ammo())
            reload = spec().reload;
    }
    input.press = input.reload = false;
}
} // namespace nl
