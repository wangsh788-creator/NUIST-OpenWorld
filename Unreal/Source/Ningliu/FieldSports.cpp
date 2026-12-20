#include "FieldSports.h"
#include "BallGroundLayout.h"

namespace nl::sports {
namespace {
bool finitePose(Pose p) {
    return std::isfinite(p.p.x) && std::isfinite(p.p.z) && std::isfinite(p.h);
}

bool validTime(double t, double minSeconds) {
    return std::isfinite(t) && (t == 0.0 || (t >= minSeconds && t < 86400.0));
}

int direction(double y) {
    return y < 0.0 ? -1 : 1;
}
}

const char* Field::name(Site site) {
    switch (site) {
    case Site::East: return "东苑运动场";
    case Site::West: return "西苑运动场";
    case Site::Main: return "中苑主田径场";
    case Site::Fengyun:
    case Site::Straight: return "风云赛场";
    default: return "";
    }
}

Field Field::get(Site which) {
    if (which == Site::East || which == Site::West) {
        const auto& pitch = grounds::ovals[which == Site::West ? 1 : 0];
        return {which, pitch.middle, pitch.yaw * tau / 360.0, pitch.deck, pitch.halfWidth,
                pitch.halfLength, 2.44, 0.067, 1.8};
    }
    if (which == Site::Fengyun)
        return {which, feng::world(-0.45, 0.33), -feng::siteAngle, feng::deck, 27.42, 36.85, 2.44, 0.061, 1.56};
    if (which == Site::Main)
        return {which, TrackTrial::origin, TrackTrial::yaw, 0.126, 34.0, 52.5, 2.55 - 0.126, 0.067, 2.0};
    if (which == Site::Straight)
        return {which, feng::origin, -feng::siteAngle, feng::deck, 4.88, 50.0, 0.0, 0.0, 0.0};
    return {};
}

bool Field::contains(Pose p, double margin) const {
    if (site == Site::Away || !finitePose(p) || std::abs(p.h - base) > 0.205)
        return false;
    const V q = local(p.p);
    if (site == Site::Straight)
        return std::abs(q.x - Match::laneX) <= width + margin && q.z >= -62.8 - margin && q.z <= 42.7 + margin;
    return std::abs(q.x) <= width + margin && std::abs(q.z) <= length + margin;
}

Site Field::here(Pose p) {
    if (!finitePose(p))
        return Site::Away;
    if ((p.p - feng::origin).size2() < 84.0 * 84.0) {
        if (get(Site::Fengyun).contains(p))
            return Site::Fengyun;
        if (get(Site::Straight).contains(p))
            return Site::Straight;
    }
    if ((p.p - TrackTrial::origin).size2() < 68.0 * 68.0 && get(Site::Main).contains(p))
        return Site::Main;
    for (const auto site : {Site::East, Site::West}) {
        const auto f = get(site);
        if ((p.p - f.origin).size2() < 66.0 * 66.0 && f.contains(p))
            return site;
    }
    return Site::Away;
}

// Optional personal bests are independent. A bad timer must not erase the
// other venue's scores when the next automatic save replaces this slot.
Records Records::fromArchive(double first, double second, double drill1, double drill2, double dash,
                             double east, double west, double eastDrill, double westDrill) {
    auto points = [](double v) {
        return std::isfinite(v) && v >= 0.0 && v <= 10.0 && std::floor(v) == v ? int(v) : 0;
    };
    const auto drill = [](double t) { return validTime(t, 3.0) ? t : 0.0; };
    return {{points(first), points(second), points(east), points(west)},
            {drill(drill1), drill(drill2), drill(eastDrill), drill(westDrill)},
            validTime(dash, 100.0 / 9.25) ? dash : 0.0};
}

bool Records::restore(double first, double second, double drill1, double drill2, double dash) {
    const auto next = fromArchive(first, second, drill1, drill2, dash);
    if (next.penalty[0] != first || next.penalty[1] != second || next.weave[0] != drill1 ||
        next.weave[1] != drill2 || next.sprint != dash)
        return false;
    *this = next;
    return true;
}

V Match::gate(int i) const {
    constexpr double xs[gates] = {-1.72, 2.28, -2.28, 2.28, -0.79};
    i = std::clamp(i, 0, gates - 1);
    return {xs[i] * end, (field.length - 33.0 + 5.0 * i) * end};
}

// The two coordinates here are horizontal offset and height within the mouth.
V Match::target() const {
    constexpr V marks[attempts] = {{-2.44, 0.72}, {2.46, 1.61}, {-1.96, 1.57}, {2.61, 0.72}, {-2.65, 1.65}};
    V m = marks[std::clamp(taken - (phase == Phase::Flight || phase == Phase::Settled || finished() ? 1 : 0), 0,
                           attempts - 1)];
    m.x *= end;
    return m;
}

Pose Match::startPose() const {
    return {field.world(anchor_.x, anchor_.z), field.base, yaw};
}

bool Match::planted() const {
    return mode == Mode::Penalty || pending() || finished() || phase == Phase::Charging ||
           phase == Phase::Windup || phase == Phase::Flight || phase == Phase::Settled;
}

bool Match::canKick() const {
    return soccer() && aiming() && (mode != Mode::Weave || passed == gates) &&
           std::abs(ball.p.x) < field.width && std::abs(ball.p.z) < field.length;
}

bool Match::reset(Mode choice, Pose player, double view, int side) {
    if (!std::isfinite(view) || !finitePose(player) || choice == Mode::Off)
        return false;
    const Field venueField = field;
    const Records previousRecords = records;
    const int preferredLane = lane;
    *this = Match{};
    records = previousRecords;
    field = venueField;
    mode = choice;
    end = side;
    anchor_ = field.local(player.p);
    phase = Phase::Ready;
    if (choice == Mode::Sprint) {
        lane = std::clamp(preferredLane, 0, 7);
        end = 1;
        anchor_ = {runX(), startLine};
        yaw = field.yaw;
        prior = records.sprint;
        phase = Phase::Countdown;
        wait = 3.0;
    } else if (choice == Mode::Penalty) {
        anchor_ = {0.0, end * (field.length - 11.0)};
        yaw = field.heading({0.0, double(end)});
    } else if (choice == Mode::Weave) {
        anchor_ = {0.0, end * (field.length - 38.0)};
        yaw = field.heading({0.0, double(end)});
        prior = records.weave[venue()];
        phase = Phase::Countdown;
        wait = 2.0;
    } else {
        const V goal{0.0, end * field.length};
        yaw = (goal - anchor_).len() > 0.9 ? field.heading(goal - anchor_) : view;
    }
    feet = previous_ = anchor_;
    if (soccer())
        carry(0.0);
    return true;
}

bool Match::start(Pose player, double view) {
    if (active() || !std::isfinite(view))
        return false;
    const auto where = Field::here(player);
    if (where == Site::Away)
        return false;
    field = Field::get(where);
    const auto q = field.local(player.p);
    if (where == Site::Straight) {
        lane = std::clamp(int(std::floor((q.x - laneX) / 1.22 + 4.0)), 0, 7);
        return reset(Mode::Sprint, player, view, 1);
    }
    const int side = std::abs(q.z) > 3.0 ? direction(q.z) : direction(field.direction(view).z);
    return reset(Mode::Free, player, view, side);
}

bool Match::cycle(Pose player, double view) {
    if (!soccer() || !field.contains(player, 0.24))
        return false;
    const Mode choice = mode == Mode::Free ? Mode::Penalty : mode == Mode::Penalty ? Mode::Weave : Mode::Free;
    return reset(choice, player, view, end);
}

bool Match::restart(Pose player, double view) {
    if (!active() || !field.contains(player, 0.26) || !std::isfinite(view))
        return false;
    if (mode == Mode::Free) {
        if (phase == Phase::Flight)
            combo = 0;
        yaw = view;
        feet = previous_ = anchor_ = field.local(player.p);
        takeBall();
        return true;
    }
    return reset(mode, player, view, end);
}

void Match::pause() {
    if (holding()) {
        phase = Phase::Ready;
        power = curve = 0.0;
    }
    pulse = {};
}

void Match::stop(Call why) {
    mode = Mode::Off;
    phase = Phase::Idle;
    pulse = {};
    call = why;
    flash = why == Call::Open ? 0.0 : 2.2;
    wait = 0.0;
}

void Match::prepare(Commands& commands) const {
    if (!active())
        return;
    commands.jump = false;
    if (planted()) {
        commands.throttle = commands.steer = 0.0;
        commands.sprint = false;
    }
}

void Match::takeBall() {
    phase = Phase::Ready;
    power = curve = age = remainder_ = wait = 0.0;
    ball = {};
    keeper = {};
    call = Call::Open;
    loft = false;
    carry(0.0);
}

void Match::carry(double motion) {
    const V forward = field.direction(yaw);
    const double pace = clamp(motion / 6.6, 0.0, 1.0);
    const double touch = pace * (0.5 - 0.5 * std::cos(clock * 13.2));
    const double reach = 0.594 + 0.23 * touch;
    ball.p = feet + forward * reach + V{forward.z, -forward.x} * (0.071 + 0.045 * touch);
    ball.height = Ball::radius + 0.036 * touch;
}

void Match::updateGates(V old, V now) {
    if (passed >= gates)
        return;
    const auto g = gate(passed);
    if ((old.z - g.z) * end < 0.0 && (now.z - g.z) * end >= 0.0) {
        const double t = clamp((g.z - old.z) / (now.z - old.z), 0.0, 1.0);
        if (std::abs(mix(old.x, now.x, t) - g.x) < gateHalf - 0.095) {
            ++passed;
            pulse.point = true;
            missedGate = false;
            flash = 0.44;
        } else
            missedGate = true;
    }
    if ((now.z - g.z) * end < -0.15)
        missedGate = false;
}

void Match::runTrial(V old, V now, double dt) {
    if (phase != Phase::Ready)
        return;
    if (std::abs(now.x - laneX) > 4.88 || now.z < startLine - 0.62) {
        stop(Call::OffField);
        return;
    }
    const double from = elapsed;
    elapsed += dt;
    distance = clamp(now.z - startLine, 0.0, 100.0);
    const double mark = startLine + 25.0 * (passed + 1);
    if (passed < 4 && old.z < mark && now.z >= mark) {
        const double at = from + dt * (mark - old.z) / (now.z - old.z);
        splits[passed++] = at;
        pulse.point = true;
        if (passed == 4) {
            elapsed = at;
            if (!validTime(elapsed, 100.0 / 9.25)) {
                stop(Call::Interrupted);
                return;
            }
            finish();
        }
    }
}

void Match::finish() {
    phase = Phase::Finished;
    pulse.finish = true;
    if (mode == Mode::Penalty) {
        auto& best = records.penalty[venue()];
        personal = score > best;
        if (personal)
            best = score;
    } else {
        auto& best = mode == Mode::Sprint ? records.sprint : records.weave[venue()];
        if (!validTime(total(), mode == Mode::Sprint ? 100.0 / 9.25 : 3.0) || total() == 0.0) {
            stop(Call::Interrupted);
            return;
        }
        personal = best <= 0.0 || total() < best - 1.0e-6;
        if (personal)
            best = total();
    }
    pulse.record = personal;
    call = personal ? Call::Record : Call::Time;
}

void Match::launch() {
    const auto forward = field.direction(launchYaw_);
    const double speed = 9.0 + 20.8 * power;
    const double pitch = 0.066 + 0.187 * power + (loft ? 0.164 : 0.0);
    ball.velocity = forward * (speed * std::cos(pitch));
    ball.up = speed * std::sin(pitch);
    ball.curl = 0.56 * curve;
    ball.height = Ball::radius + 0.012;
    keeper.start = keeper.x;
    const double travel = (field.length - 0.9 - ball.p.z * end) / std::max(0.3, ball.velocity.z * end);
    keeper.aim = clamp(ball.p.x + ball.velocity.x * std::min(travel, 0.79), -2.62, 2.62);
    ++taken;
    phase = Phase::Flight;
    age = 0.0;
    strikeAge = 0.0;
    pulse.kick = true;
    call = Call::Open;
}

void Match::keeperStep(double) {
    if (mode != Mode::Penalty)
        return;
    // The keeper reacts to the launch direction, then commits to the dive.
    // Late bend can carry the ball away from the chosen line.
    const double reaction = 0.154 + 0.018 * ((taken + 1) % 3);
    const double distanceX = keeper.aim - keeper.start;
    const double effort = clamp(std::abs(distanceX) / 1.51, 0.0, 1.0);
    const double lean = ease((age - reaction) / 0.29);
    const double extend = ease((age - reaction) / (0.325 + 0.139 * effort));
    const double rise = std::sin(halfTurn * clamp((age - reaction) / 0.71, 0.0, 1.0));
    keeper.lean = lean * clamp(distanceX / 1.8, -0.92, 0.92);
    keeper.x = keeper.start + distanceX * 0.81 * extend;
    keeper.reach = 0.48 + 0.32 * effort * lean;
    keeper.jump = 0.27 * effort * rise;
}

void Match::scoreShot(Call what) {
    if (phase != Phase::Flight)
        return;
    call = what;
    phase = Phase::Settled;
    flash = 1.15;
    const bool scored = what == Call::Goal || what == Call::Target;
    if (scored) {
        ++goals;
        ++combo;
        maxCombo = std::max(combo, maxCombo);
        score += 1 + (what == Call::Target ? 1 : 0);
        pulse.net = true;
    } else {
        combo = 0;
        if (mode == Mode::Weave)
            penalty += 3.0;
    }
    if (mode == Mode::Penalty)
        shots[std::clamp(taken - 1, 0, attempts - 1)] = what;
    wait = mode == Mode::Penalty ? 1.33 : scored ? 1.22 : 0.89;
    ball.velocity = ball.velocity * (scored ? 0.27 : 0.13);
    ball.up *= 0.35;
    if (what == Call::Save) {
        ball.velocity.z = -end * 4.0;
        ball.up = 1.6;
        pulse.bounce = 0.65;
    }
}

void Match::settle() {
    if ((mode == Mode::Penalty && taken >= attempts) ||
        (mode == Mode::Weave && (call == Call::Goal || call == Call::Target))) {
        finish();
        return;
    }
    takeBall();
}

void Match::fixed(double dt) {
    const bool settled = phase == Phase::Settled;
    if (settled) {
        wait -= dt;
        if (wait <= 0.0) {
            settle();
            return;
        }
    }
    const Ball before = ball;
    age += dt;
    if (!settled)
        keeperStep(dt);
    const bool turf = ball.height <= Ball::radius + 0.0001 && ball.up <= 0.05;
    const double travelSpeed = ball.velocity.len();
    const double turnAngle = ball.curl * dt * (turf ? 0.14 : 1.0);
    const double decel =
        turf ? std::max(0.0, 1.0 - 3.95 * dt / std::max(0.01, travelSpeed)) : std::exp(-0.054 * dt);
    const double c = std::cos(turnAngle), s = std::sin(turnAngle);
    ball.velocity =
        V{ball.velocity.x * c + ball.velocity.z * s, ball.velocity.z * c - ball.velocity.x * s} * decel;
    ball.curl *= std::exp(-0.62 * dt);
    ball.p += (before.velocity + ball.velocity) * (0.5 * dt);
    ball.spin = std::remainder(ball.spin + travelSpeed * dt / Ball::radius, tau);
    ball.height += ball.up * dt - 4.905 * dt * dt;
    ball.up -= 9.81 * dt;
    if (ball.height < Ball::radius) {
        ball.height = Ball::radius;
        if (ball.up < -0.73) {
            pulse.bounce = std::max(pulse.bounce, clamp(-ball.up / 10.0, 0.12, 0.88));
            ball.up *= -0.49;
            ball.velocity = ball.velocity * 0.82;
        } else
            ball.up = 0.0;
    }
    if (settled) {
        if (call == Call::Goal || call == Call::Target) {
            // Sloped net, bounded by the geometry in both generated pitches.
            const double back =
                field.length + field.net -
                (field.site == Site::Main ? 1.11 : field.site == Site::Fengyun ? 1.0 : 1.08) * clamp(ball.height / field.bar, 0.0, 1.0) -
                Ball::radius;
            if (ball.p.z * end > back) {
                ball.p.z = end * back;
                ball.velocity.z = -end * std::abs(ball.velocity.z) * 0.084;
                ball.velocity.x *= 0.38;
                ball.up *= 0.23;
            }
            ball.p.x = clamp(ball.p.x, -goalHalf + 0.19, goalHalf - 0.19);
            if (ball.p.z * end < field.length + Ball::radius) {
                ball.p.z = end * (field.length + Ball::radius);
                ball.velocity.z = 0.0;
            }
        } else {
            ball.p.x = clamp(ball.p.x, -field.width - 0.4, field.width + 0.4);
            ball.p.z = clamp(ball.p.z, -field.length - 0.46, field.length + 0.46);
        }
        return;
    }
    const double rim = Ball::radius + field.post;
    if (std::abs(ball.p.z * end - field.length) < rim + 0.014) {
        // Closest point on each cylindrical post and the horizontal bar.
        // A substep moves at most 8.3 cm, below half the collision diameter.
        auto hit = [&](V point, double h) {
            const V d = ball.p - point;
            const double dh = ball.height - h;
            const double r2 = d.size2() + dh * dh;
            if (r2 >= rim * rim || r2 < 1.0e-12)
                return;
            const double r = std::sqrt(r2);
            const V n = d / r;
            const double nh = dh / r;
            const double vn = n.dot(ball.velocity) + nh * ball.up;
            ball.p = point + n * (rim + 0.00001);
            ball.height = h + nh * (rim + 0.00001);
            if (vn < 0.0) {
                ball.velocity = ball.velocity - n * (1.62 * vn);
                ball.up -= nh * (1.62 * vn);
                pulse.wood = true;
                call = Call::Post;
            }
        };
        const double z = end * field.length;
        for (double side : {-1.0, 1.0})
            hit({side * goalHalf, z}, clamp(ball.height, 0.0, field.bar));
        hit({clamp(ball.p.x, -goalHalf, goalHalf), z}, field.bar);
    }
    if (mode == Mode::Penalty && std::abs(ball.p.z * end - (field.length - 0.9)) < 0.18) {
        const double x = ball.p.x - keeper.x;
        const double torso = std::abs(x - 0.26 * keeper.lean);
        const double hands = std::abs(x - 0.52 * keeper.lean);
        const double h = ball.height - keeper.jump;
        if ((torso < 0.435 && h < 1.81) ||
            (hands < keeper.reach && h > 0.81 && h < 1.72 + 0.18 * std::abs(keeper.lean))) {
            scoreShot(Call::Save);
            return;
        }
    }
    if (std::abs(ball.p.z) >= field.length + Ball::radius) {
        const double diff = (ball.p.z - before.p.z) * end;
        const double t =
            diff > 1.0e-8 ? clamp((field.length + Ball::radius - before.p.z * end) / diff, 0.0, 1.0) : 1.0;
        const double x = mix(before.p.x, ball.p.x, t), h = mix(before.height, ball.height, t);
        if (ball.p.z * end > 0.0 && std::abs(x) < goalHalf - rim && h < field.bar - rim) {
            const bool bonus =
                mode == Mode::Penalty && (V{x, h} - target()).size2() <= bonusRadius * bonusRadius;
            if (mode == Mode::Weave)
                elapsed -= (1.0 - t) * dt;
            scoreShot(bonus ? Call::Target : Call::Goal);
        } else
            scoreShot(call == Call::Post ? Call::Post : h >= field.bar - rim ? Call::High : Call::Wide);
        return;
    }
    if (std::abs(ball.p.x) >= field.width + Ball::radius) {
        scoreShot(Call::Wide);
        return;
    }
    if (age >= 4.1 || (age > 0.28 && ball.velocity.size2() < 0.18 && ball.height < 0.17))
        scoreShot(call == Call::Post ? Call::Post : Call::Short);
}

Preview Match::preview() const {
    Preview result;
    if (!canKick())
        return result;
    Match projected = *this;
    projected.launchYaw_ = yaw;
    projected.launch();
    const double distanceToEnd = std::abs(end * field.length - ball.p.z);
    const double seconds = distanceToEnd / std::max(6.0, std::abs(projected.ball.velocity.z));
    const int stride = std::clamp(int(std::ceil(seconds / (interval * 23.0))), 8, 55);
    for (int n = 0; n < 1480 && projected.phase == Phase::Flight; ++n) {
        projected.fixed(interval);
        if (((n + 1) % stride == 0 || projected.phase == Phase::Settled) &&
            result.count < int(result.samples.size()))
            result.samples[result.count++] = projected.ball;
    }
    result.outcome = projected.call;
    return result;
}

void Match::tick(double dt, Pose player, double view, Input in, bool legal, bool grounded) {
    pulse = {};
    if (!active())
        return;
    if (!legal || !grounded || !finitePose(player) || !std::isfinite(dt) || dt < 0.0 || dt > 0.25 ||
        !std::isfinite(view) || !std::isfinite(in.steer)) {
        stop(Call::Interrupted);
        return;
    }
    const auto q = field.local(player.p);
    const auto delta = q - previous_;
    const double travel = delta.len();
    if (!field.contains(player, mode == Mode::Sprint ? 0.04 : 0.24)) {
        stop(Call::OffField);
        return;
    }
    budget_ = std::max(0.0, budget_ + travel - 9.24 * dt);
    if (travel > std::min(2.55, 9.52 * dt + 0.006) || budget_ > 0.072 || (planted() && travel > 0.079)) {
        stop(Call::Interrupted);
        return;
    }
    if (dt == 0.0)
        return;
    const auto old = previous_;
    previous_ = feet = q;
    clock += dt;
    strikeAge += dt;
    flash = std::max(0.0, flash - dt);
    if (finished())
        return;
    if (pending()) {
        const int oldCount = int(std::ceil(wait));
        wait = std::max(0.0, wait - dt);
        if (wait < 1.0e-7) {
            phase = Phase::Ready;
            wait = 0.0;
            flash = 0.53;
            pulse.step = true;
        } else
            pulse.step = int(std::ceil(wait)) != oldCount;
        return;
    }
    if (mode == Mode::Sprint) {
        runTrial(old, q, dt);
        return;
    }
    if (aiming()) {
        yaw = turn(view);
        if (mode == Mode::Free)
            end = direction(field.direction(yaw).z);
        carry(travel / dt);
        ball.spin = std::remainder(ball.spin + travel / Ball::radius, tau);
        if (mode == Mode::Penalty && (!holding() || in.held))
            keeper.x = 0.43 * std::sin(clock * 1.73 + taken * 1.11);
        if (mode == Mode::Weave)
            updateGates(old, q);
        if (in.chip)
            loft = !loft;
        if (in.tap && phase == Phase::Ready && canKick()) {
            phase = Phase::Charging;
            power = curve = 0.0;
        }
        if (holding()) {
            if (!canKick()) {
                pause();
                return;
            }
            if (in.held) {
                power = std::min(1.0, power + dt / chargeTime);
                curve = clamp(curve + clamp(in.steer, -1.0, 1.0) * dt * 1.96, -1.0, 1.0);
            } else {
                phase = Phase::Windup;
                launchYaw_ = yaw;
                wait = windup;
            }
        }
    }
    if (aiming()) {
        if (mode == Mode::Weave)
            elapsed += dt;
        return;
    }
    remainder_ += dt;
    while (remainder_ + 1.0e-10 >= interval) {
        remainder_ -= interval;
        if (mode == Mode::Weave && (phase != Phase::Settled || !(call == Call::Goal || call == Call::Target)))
            elapsed += interval;
        if (phase == Phase::Windup) {
            wait -= interval;
            if (wait <= 0.0)
                launch();
        } else if (phase == Phase::Flight || phase == Phase::Settled)
            fixed(interval);
        if (aiming() || finished() || !active()) {
            remainder_ = 0.0;
            break;
        }
    }
}
} // namespace nl::sports
