#include "CourtPlay.h"

namespace nl {
namespace {
V courtForward(double yaw, double angle) {
    const double a = yaw + angle;
    return {std::sin(a), std::cos(a)};
}

double jumpAt(double seconds) {
    const double u = seconds - 0.022;
    return std::max(0.0, 0.148 - 0.5 * CourtPlay::gravity * u * u);
}

int chooseEnd(V p, double view, double angle) {
    const V f = courtForward(view, angle);
    const V north = CourtPlay::hoop(1).xy() - p, south = CourtPlay::hoop(-1).xy() - p;
    // Looking down the long axis can deliberately select the farther rim.
    const double a = north.unit().dot(f), b = south.unit().dot(f);
    if (std::abs(a - b) < 0.018)
        return north.size2() <= south.size2() ? 1 : -1;
    return a > b ? 1 : -1;
}
}

void CourtBallState::rotate(double dt) {
    // q' = (0,omega) q / 2. Keep the radius invariant after a long rebound.
    const CourtVector dq = (spin * scalar + spin.cross(rotation)) * (dt * 0.5);
    scalar -= dt * 0.5 * spin.dot(rotation);
    rotation = rotation + dq;
    const double inv = 1.0 / std::sqrt(rotation.dot(rotation) + scalar * scalar);
    rotation = rotation * inv;
    scalar *= inv;
}

int CourtPlay::worth(V pos, int side) {
    // Outside the curved arc OR beyond the straight corner line. The paint
    // belongs to the two-point area. Use the feet at release, never at landing.
    return std::abs(pos.x) > 6.626 || (pos.z * side < goalY && (pos - hoop(side).xy()).size2() > 6.776 * 6.776)
               ? 3
               : 2;
}

double CourtPlay::faceBasket(Pose at, double view) {
    const int id = outdoor::index(at);
    const double a = id < 0 ? hall::angle : outdoor::position(id).angle;
    const auto q = id < 0 ? hall::relative(at.p) : outdoor::relative(id, at.p);
    const auto delta = hoop(chooseEnd(q, view, a)).xy() - q;
    return delta.size2() < 0.001 ? view : heading(delta, a);
}

void CourtPlay::aim(Pose player, double view) {
    feet = relative(player.p);
    inBounds = std::abs(feet.x) < 7.5 && std::abs(feet.z) < 14.0;
    end = chooseEnd(feet, view, angle());
    value = worth(feet, end);
    const auto delta = hoop(end).xy() - feet;
    distance = delta.len();
    const double center = heading(delta, angle());
    const double offset = turn(view - center);
    const double cone = clamp(0.216 - 0.0105 * distance, 0.071, 0.192);
    aligned = std::abs(offset) <= cone;
    // Inside the cone correct parallax at the wrist. Outside it blend back
    // continuously to free aim so a side-step or an off-target release matters.
    const double edge = std::max(0.0, std::abs(offset) - cone);
    error = std::copysign(edge + cone * ease(edge / 0.49), offset);
    yaw = turn(center + error);
    ideal = clamp(0.42 + 0.03 * distance, 0.43, 0.86);
    window = clamp(0.087 - 0.00445 * distance, 0.028, 0.077);
}

double CourtPlay::set() const {
    if (charging())
        return ease(held / 0.39);
    if (phase == Phase::Lifting)
        return mix(startSet, 1.0, ease(phaseTime / 0.128));
    if (phase == Phase::Flight)
        return 1.0 - ease((age - 0.18) / 0.39);
    return 0.0;
}

double CourtPlay::extension() const {
    if (phase == Phase::Lifting)
        return ease(phaseTime / riseTime);
    if (phase == Phase::Flight)
        return 1.0 - ease((age - 0.19) / 0.48);
    return 0.0;
}

double CourtPlay::bend() const {
    const double landing =
        phase == Phase::Flight ? ease((age - 0.18) / 0.13) * (1.0 - ease((age - 0.31) / 0.23)) : 0.0;
    return (0.126 + 0.454 * set()) * (1.0 - extension()) + 0.246 * landing;
}

double CourtPlay::lift() const {
    const double jump = phase == Phase::Lifting  ? jumpAt(phaseTime - riseTime)
                        : phase == Phase::Flight ? jumpAt(age)
                                                 : 0.0;
    return jump - 0.842 * scale() * (1.0 - std::cos(bend()));
}

double CourtPlay::tracking() const {
    if (phase != Phase::Flight && phase != Phase::Pass)
        return 0.0;
    const double track = ease((age - 0.065) / std::max(0.67, release.time * 0.93));
    return track * (phase == Phase::Pass ? 1.0 - ease(phaseTime / passTime) : 1.0);
}

CourtVector CourtPlay::hand(double gather, double reach, bool isFemale) {
    // Avatar-relative forward, right, height. Shared by the rig and launch.
    const CourtVector rest{0.379, 0.243, 1.147}, setPoint{0.338, 0.099, 1.643}, high{0.374, 0.104, 1.958};
    const auto chest = rest + (setPoint - rest) * gather;
    return (chest + (high - chest) * reach) * (isFemale ? 0.937 : 1.0);
}

CourtVector CourtPlay::carry() const {
    const auto home = hand(set(), extension(), female);
    return home + CourtVector{-0.053 * scale(), 0.142 * scale(), -drop} * dribble;
}

void CourtPlay::handle(double dt, double speed) {
    // During footwork the hand gives the ball a fresh downward impulse at
    // each apex. Solve both parabolas with the same restitution as the floor.
    if (!ready() || (speed < 0.42 && dribbleTime == 0.0)) {
        dribble = approach(dribble, 0.0, dt * 7.8);
        dribbleTime = 0.0;
        if (dribble == 0.0)
            drop = 0.0;
        return;
    }
    dribble = approach(dribble, 1.0, dt * 8.7);
    const double height = hand(0.0, 0.0, female).h + lift() - radius;
    const double up = std::sqrt(2.0 * gravity * height), impact = up / 0.765;
    const double start = std::sqrt(impact * impact - up * up);
    const double down = (impact - start) / gravity, cycle = down + up / gravity;
    const double now = dribbleTime + dt;
    if ((dribbleTime < down && now >= down) || now >= cycle + down) {
        sound.level = 0.51;
        sound.pitch = 1.04;
    }
    dribbleTime = now >= cycle && speed < 0.42 ? 0.0 : std::fmod(now, cycle);
    const double t = dribbleTime;
    drop = t < down ? start * t + 0.5 * gravity * t * t : 0.5 * gravity * (cycle - t) * (cycle - t);
}

CourtVector CourtPlay::origin(Pose player, CourtVector offset, double up) const {
    const auto f = courtForward(yaw, angle());
    const auto p = relative(player.p) + f * offset.x - f.cw() * offset.y;
    return {p.x, p.z, player.h - offsetH() + up + offset.h};
}

CourtPlay::Delivery CourtPlay::plan(Pose player) const {
    const auto start = origin(player, hand(1.0, 1.0, female), jumpAt(0.0));
    const auto delta = hoop(end) - start;
    const double d = delta.xy().len();
    // Solve for a descending entry of about 45 degrees, then perturb launch
    // speed and heading. Flight itself never steers or snaps to the basket.
    const double t = std::sqrt(2.0 * (delta.h + d * clamp(0.956 + 0.011 * d, 0.97, 1.16)) / gravity);
    const double e = power - ideal;
    const double miss = 0.032 * clamp(std::abs(e) / window, 0.0, 1.0) +
                        std::pow(std::max(0.0, std::abs(e) - window), 1.18) * (4.2 + 1.43 * d);
    const double k = clamp(1.0 + std::copysign(miss, e) / (2.05 * (d + 0.42)), 0.46, 1.18);
    const V forward = courtForward(heading(delta.xy(), angle()) + error, angle()) * (d * k / t);
    return {start, {forward.x, forward.z, (delta.h / t + gravity * t * 0.5) * k}, t};
}

void CourtPlay::begin(Pose player, double view, bool isFemale) {
    *this = CourtPlay{};
    courtId = outdoor::index(player);
    if (!within(player))
        return;
    female = isFemale;
    phase = Phase::Ready;
    aim(player, view);
    ball.p = origin(player, hand(0.0, 0.0, female), lift());
}

void CourtPlay::cancel() {
    if (!charging())
        return;
    phase = Phase::Ready;
    power = held = phaseTime = 0.0;
    waitRelease = true;
}

void CourtPlay::launch() {
    phase = Phase::Flight;
    age = phaseTime = onGround = resultAge = 0.0;
    lastBounce = -100.0;
    floorHits = rimHits = boardHits = award = 0;
    result = Result::Pending;
    ++attempts;
    ball = {};
    ball.p = release.start;
    ball.v = release.velocity;
    const auto side = ball.v.xy().unit().cw() * (-tau * 2.21);
    ball.spin = {side.x, side.z, 0.55};
}

bool CourtPlay::hit(CourtVector closest, double skin, Contact kind) {
    const auto d = ball.p - closest;
    const double bound = radius + skin;
    if (d.dot(d) >= bound * bound)
        return false;
    const auto n = d * (1.0 / std::max(0.00000001, d.len()));
    ball.p = closest + n * bound;
    const double toward = -ball.v.dot(n);
    if (toward <= 0.0)
        return false;
    const bool hardwood = kind == Contact::Floor, metal = kind == Contact::Rim;
    const double restitution = hardwood ? 0.765 : metal ? 0.67 : kind == Contact::Board ? 0.735 : 0.47;
    const double normalImpulse = (1.0 + (toward > 0.19 ? restitution : 0.0)) * toward;
    // Thin spherical shell, I = 2mr²/3. Friction at the actual contact
    // exchanges backspin and lateral speed on the wood, glass and steel.
    const auto arm = n * (-radius);
    const auto tangent = ball.v + n * toward + ball.spin.cross(arm);
    const double friction = hardwood ? 0.39 : metal ? 0.215 : 0.27;
    const auto drag = tangent * (-std::min(0.4, friction * normalImpulse / std::max(1.0e-8, tangent.len())));
    ball.v = ball.v + n * normalImpulse + drag;
    ball.spin = ball.spin + arm.cross(drag) * (1.5 / (radius * radius));
    if (toward > 0.29 && age - lastBounce > 0.045) {
        const double level = clamp(0.22 + 0.10 * toward, 0.20, 1.0);
        if (level >= sound.level) {
            sound.level = level;
            sound.pitch = metal ? 1.54 : hardwood ? 0.96 : 1.19;
        }
        lastBounce = age;
    }
    if (hardwood && (toward > 0.19 || floorHits == 0))
        ++floorHits;
    if (metal)
        ++rimHits;
    if (kind == Contact::Board)
        ++boardHits;
    return true;
}

void CourtPlay::frame(int side) {
    const auto ring = hoop(side);
    const auto radial = ball.p.xy() - ring.xy();
    if (std::abs(ball.p.h - goalH) < 0.14 && radial.size2() < 0.15) {
        const auto u = radial.unit();
        if (radial.size2() > 0.001)
            hit({u.x * ringR, ring.y + u.z * ringR, ring.h}, wire, Contact::Rim);
    }
    // Finite boxes allow a ball to bank off the front, or pass the edges.
    const auto box = [&](double width, double a, double b, double bottom, double top, Contact kind) {
        const auto p = ball.p;
        const double along = p.y * side;
        if (std::abs(p.x) > width + radius || along < a - radius || along > b + radius ||
            p.h < bottom - radius || p.h > top + radius)
            return;
        hit({clamp(p.x, -width, width), side * clamp(along, a, b), clamp(p.h, bottom, top)}, 0.0, kind);
    };
    box(0.9, 12.829, 12.905, 2.95, 4.0, Contact::Board);
    box(0.0865, 12.613, 12.903, 3.062, 3.124, Contact::Frame);
    if (outdoors()) {
        box(0.37, 12.89, 14.63, 3.28, 3.597, Contact::Frame);
        box(0.236, 14.435, 14.825, deck, 3.642, Contact::Frame);
        box(0.37, 14.36, 14.90, deck, 0.222, Contact::Frame);
        return;
    }
    box(0.34, 12.79, 12.97, 4.06, 4.534, Contact::Frame);
    box(0.37, 12.89, 15.65, 3.28, 3.597, Contact::Frame);
    box(0.89, 15.65, 16.07, 0.46, 2.31, Contact::Frame);
    box(0.915, 15.655, 18.045, deck, 1.17, Contact::Frame);
}

void CourtPlay::finish(Result what, int side) {
    if (result != Result::Pending)
        return;
    result = what;
    resultAge = 0.0;
    if (!side) {
        streak = 0;
        return;
    }
    award = worth(feet, side);
    points += award;
    ++made;
    best = std::max(best, ++streak);
    sound.swish = true;
}

void CourtPlay::physics() {
    const auto before = ball.p;
    ball.p = ball.p + ball.v * interval;
    ball.p.h -= 0.5 * gravity * interval * interval;
    ball.v.h -= gravity * interval;
    ball.rotate(interval);
    if (std::abs(ball.p.x) < 1.1 && std::abs(ball.p.y) > 12.0)
        frame(ball.p.y < 0.0 ? -1 : 1);
    const int side = ball.p.y < 0.0 ? -1 : 1;
    const auto ring = hoop(side);
    if (result == Result::Pending && !floorHits && before.h >= goalH && ball.p.h < goalH && ball.v.h < 0.0) {
        // Interpolate the down-crossing. Proximity, upward motion, bank
        // contacts and a ball rolling on the rim are never scoring events.
        const double fraction = (before.h - goalH) / (before.h - ball.p.h);
        const auto center = before + (ball.p - before) * fraction;
        const double clearance = ringR - wire - radius + 0.0005;
        if ((center.xy() - ring.xy()).size2() <= clearance * clearance) {
            finish(boardHits ? Result::Bank : rimHits ? Result::RimIn : Result::Swish, side);
            // The net takes momentum only after the ball clears the aperture.
            ball.v.x *= 0.205;
            ball.v.y *= 0.205;
            ball.v.h *= 0.84;
        }
    }
    if (award && ball.p.h < goalH && ball.p.h > goalH - 0.445 && resultAge < 0.32) {
        const double k = std::exp(-23.0 * interval);
        ball.v.x = ball.v.x * k - (ball.p.x - ring.x) * 145.0 * interval;
        ball.v.y = ball.v.y * k - (ball.p.y - ring.y) * 145.0 * interval;
    }
    if (ball.p.h < deck + radius)
        hit({ball.p.x, ball.p.y, deck}, 0.0, Contact::Floor);
    if (floorHits)
        onGround += interval;
}

void CourtPlay::returnPass(Pose player) {
    if (result == Result::Pending) {
        const auto miss = std::abs(error) > 0.019 ? (error < 0.0 ? Result::Left : Result::Right)
                          : power < ideal         ? Result::Short
                                                  : Result::Long;
        finish(rimHits || boardHits ? Result::RimOut : miss);
    }
    passFrom = ball.p;
    phase = Phase::Pass;
    phaseTime = 0.0;
    passTime = clamp(0.27 + (passFrom.xy() - relative(player.p)).len() * 0.057, 0.36, 1.08);
    const auto toPlayer = relative(player.p) - ball.p.xy();
    const auto axis = toPlayer.unit().cw() * (-tau * 1.42);
    ball.spin = {axis.x, axis.z, 0.14};
}

void CourtPlay::step(double dt, Pose player, double view, bool heldNow, bool tap, double speed) {
    sound = {};
    if (!active())
        return;
    if (!within(player)) {
        stop();
        return;
    }
    if (!heldNow)
        waitRelease = false;
    if (ready() || charging())
        aim(player, view);
    if (ready() && playable() && !waitRelease && (tap || heldNow)) {
        phase = Phase::Charging;
        held = phaseTime = power = 0.0;
        result = Result::Pending;
        award = 0;
    } else if (phase == Phase::Flight && tap && (floorHits || award)) {
        returnPass(player);
        waitRelease = heldNow;
    }
    if (charging() && !playable())
        cancel();
    if (charging() && !heldNow) {
        startSet = set();
        release = plan(player);
        phase = Phase::Lifting;
        phaseTime = 0.0;
    }
    // Sample the timing meter at the input boundary, before quantizing
    // elapsed time into rigid-body steps. The visible meter and the launch
    // then agree even for a frame shorter than one physics step.
    if (charging()) {
        held += clamp(dt, 0.0, 10.0);
        power = 1.0 - std::abs(1.0 - std::fmod(held / ramp, 2.0));
    }
    remainder += clamp(dt, 0.0, 10.0);
    const int count = int(std::floor(remainder / interval + 1.0e-9));
    remainder -= count * interval;
    for (int i = 0; i < count; ++i) {
        if (inHands() && heldTicks < 24 * ticksPerSecond)
            ++heldTicks;
        phaseTime += interval;
        if (result != Result::Pending)
            resultAge += interval;
        if (phase == Phase::Lifting) {
            if (phaseTime >= riseTime - 1.0e-9)
                launch();
        } else if (phase == Phase::Flight) {
            age += interval;
            physics();
            const bool out = std::abs(ball.p.x) > 11.68 || std::abs(ball.p.y) > 17.35;
            const bool caught =
                floorHits && ball.p.h < 1.64 && (ball.p.xy() - relative(player.p)).size2() < 0.86 * 0.86;
            if (out || caught || onGround > 0.59 || age > 5.1 || floorHits >= 2)
                returnPass(player);
        } else if (phase == Phase::Pass) {
            const double t = clamp(phaseTime / passTime, 0.0, 1.0);
            const auto catchAt = origin(player, hand(0.0, 0.0, female), lift());
            ball.p = passFrom + (catchAt - passFrom) * t;
            ball.p.h += gravity * 0.5 * passTime * passTime * t * (1.0 - t);
            ball.rotate(interval);
            if (t >= 1.0 - 1.0e-9) {
                phase = Phase::Ready;
                phaseTime = held = power = 0.0;
                heldTicks = 0;
                aim(player, view);
            }
        }
    }
    handle(clamp(dt, 0.0, 10.0), speed);
    if (inHands()) {
        ball = {};
        ball.p = origin(player, carry(), lift());
    }
}

void CourtPlay::review(Pose player, double view, bool isFemale, int stage) {
    begin(player, view, isFemale);
    if (stage <= 0 || !active() || !playable())
        return;
    // Deliberately drive the real controls and integrator for stills as well.
    step(ramp * ideal, player, view, true, true);
    if (stage == 1)
        return;
    step(riseTime + interval, player, view, false, false);
    if (stage == 2)
        return;
    const double t = stage == 3 ? release.time * 0.44 : stage == 4 ? release.time - 0.046 : release.time + 0.19;
    step(std::max(0.0, t - age), player, view, false, false);
}
} // namespace nl
