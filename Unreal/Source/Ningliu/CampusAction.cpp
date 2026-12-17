#include "CampusAction.h"
#include "SportsHall.h"

namespace nl {
bool Conduct::begin(Role role, bool campus, double at, bool free) {
    if (free || pending() || role == Role::None || role == Role::Partner)
        return false;
    police = !campus || role == Role::Guard || count() > 0;
    auto& n = police ? visits : school;
    n = std::min(n + 1, 9999);
    when = at;
    whom = role;
    stage = Stage::Stopped;
    elapsed = gait = speed = 0.0;
    local = {-0.82, 2.54};
    yaw = 0.21;
    guided = false;
    return true;
}

bool Conduct::valid() const {
    if (school < 0 || school > 1 || visits < 0 || visits > 9999 || int(stage) < 0 ||
        int(stage) > int(Stage::Signed))
        return false;
    if (!count())
        return !pending() && whom == Role::None && !police;
    if (int(whom) < 1 || int(whom) >= int(Role::Partner) || police != (visits != 0))
        return false;
    if (!police && whom == Role::Guard)
        return false;
    return when >= 0.0 && when < 1440.0 && std::isfinite(when) && std::abs(local.x) <= 2.39 &&
           local.z >= -0.35 && local.z <= 2.95 && std::isfinite(yaw) &&
           ((stage != Stage::Record && stage != Stage::Signed) || nearDesk());
}

void Conduct::step(double dt, const Commands& cmd) {
    if (!pending())
        return;
    elapsed += dt;
    if (stage == Stage::Stopped && elapsed >= 1.28) {
        stage = Stage::Approach;
        elapsed = 0.0;
    }
    if (stage != Stage::Approach) {
        speed = 0.0;
        return;
    }
    V v{cmd.steer, -cmd.throttle};
    if (v.len() > 0.01)
        guided = false;
    const V destination{0.0, -0.08};
    if (guided)
        v = destination - local;
    const V old = local;
    if (v.len() > 0.001) {
        local += v.unit() * std::min(v.len(), dt * (guided ? 1.61 : 2.16));
        local.x = clamp(local.x, -2.39, 2.39);
        local.z = clamp(local.z, -0.35, 2.95);
        yaw = turn(yaw + turn(v.yaw() - yaw) * clamp(dt * 13.0, 0.0, 1.0));
    }
    double distance = (local - old).len();
    gait = turn(gait + distance * 3.51);
    speed = mix(speed, distance / std::max(0.001, dt), 1.0 - std::exp(-19.0 * dt));
    if (guided && (destination - local).len() < 0.07)
        interact();
}

bool Conduct::interact() {
    if (!inside())
        return false;
    if (stage == Stage::Approach && !nearDesk()) {
        guided = true;
        return false;
    }
    if (stage == Stage::Record && elapsed < 0.3)
        return false;
    if (stage == Stage::Signed && elapsed < 0.32)
        return false;
    guided = false;
    elapsed = 0.0;
    yaw = speed = 0.0;
    if (stage == Stage::Approach) {
        stage = Stage::Record;
        return false;
    }
    if (stage == Stage::Record) {
        stage = Stage::Signed;
        return false;
    }
    stage = Stage::Clear;
    return true;
}

namespace {
bool outdoorSight(const Run& run, const Contact& other) {
    const auto& p = run.player;
    const auto delta = other.at.p - p.p;
    const double a = p.h + 1.22, b = other.at.h + (other.seated() ? 1.05 : 1.23);
    // The officer's own 25.4 cm body collider is in the pole grid. Stop
    // the sight ray on its near surface, including the camera query radius.
    // The full segment still has to be clear of fences and other vehicles.
    const auto endpoint =
        other.role == Role::Guard ? other.at.p - delta.unit() * std::min(delta.len(), 0.374) : other.at.p;
    if (run.city->fenceBetween(p.p, other.at.p, p.h) ||
        run.city->cameraFraction({p.p, a, 0}, {endpoint, b, 0}, 0.0) < 0.98)
        return false;
    for (const auto& car : run.cars) {
        if (car.sunk || (car.pose.p - p.p).size2() > 36.0)
            continue;
        if (other.role == Role::Rider && (car.pose.p - other.at.p).size2() < 0.04)
            continue;
        for (int i = 1; i <= 6; i++) {
            V q = p.p + delta * (i / 7.0);
            if (car.overlaps(q, mix(a, b, i / 7.0) - 0.04, 0.075))
                return false;
        }
    }
    return true;
}
}

void Sparring::start(Pose at) {
    *this = Sparring{};
    phase = Phase::Ready;
    npc = at;
}

void Sparring::advance(const Run& player, double dt, bool guard, bool dodge) {
    if (!active())
        return;
    if (!player.unrestricted || !hall::floor(player.player) || player.driving >= 0 ||
        (npc.p - player.player.p).size2() > 9.0 * 9.0) {
        *this = {};
        return;
    }
    if (!over())
        clock += dt;
    const double previous = timer;
    timer += dt;
    impact = std::max(0.0, impact - dt);
    stun = std::max(0.0, stun - dt);
    deflect = std::max(0.0, deflect - dt);
    playerPain = std::max(0.0, playerPain - dt);
    blocked = std::max(0.0, blocked - dt);
    pace = 0.0;
    if (over() || stun > 0.0)
        return;
    const V delta = player.player.p - npc.p;
    double distance = delta.len();
    if (phase != Phase::Reach && (phase != Phase::Feint || timer < 0.26))
        npc.ang = nl::turn(npc.ang + clamp(nl::turn(delta.yaw() - npc.ang), -dt * 8.0, dt * 8.0));
    auto change = [&](Phase q) {
        timer = 0.0;
        phase = q;
    };
    auto move = [&](V v) {
        V next = npc.p + v * dt;
        const V q = hall::relative(next);
        if (std::abs(q.x) > 6.9 || std::abs(q.z) > 8.5 || player.city->blocked(next, npc.h, 0.29, 1.73))
            return;
        for (const auto& car : player.cars)
            if (!car.sunk && car.overlaps(next, npc.h, 0.30))
                return;
        npc.p = next;
        pace = v.len();
        step = nl::turn(step + dt * pace * 3.73);
    };
    if (phase == Phase::Ready) {
        if (timer >= 1.28)
            change(Phase::Moving);
    } else if (phase == Phase::Moving) {
        if (distance > 1.04)
            move(delta.unit() * std::min(2.44, 1.0 + (distance - 1.0) * 3.27));
        else if (distance < 0.71)
            move(front(npc.ang) * (-1.18));
        if (distance <= 1.32 && timer > 0.32 && std::abs(nl::turn(npc.ang - delta.yaw())) < 0.7) {
            change(Phase::Feint);
            aim = npc.ang;
        }
    } else if (phase == Phase::Feint) {
        if (timer >= (turn % 2 ? 0.54 : 0.66))
            change(Phase::Reach);
    } else if (phase == Phase::Reach) {
        if (timer >= 0.117 && previous < 0.117) {
            const auto f = front(aim);
            if (distance > 1.38 || dodge || delta.dot(f) < -0.05 || std::abs(delta.dot(f.cw())) > 0.525 ||
                std::abs(npc.h - player.player.h) > 0.54 || !outdoorSight(player, {Role::Partner, 1, npc}))
                ++evades;
            else if (guard)
                blocked = 0.452;
            else {
                ++against;
                playerPain = 0.446;
            }
            if (against >= limit)
                change(Phase::Lost);
        } else if (timer > 0.375)
            change(Phase::Reset);
    } else if (phase == Phase::Reset) {
        if (timer < 0.278 && distance < 1.7)
            move(front(npc.ang) * (-1.24) + right(npc.ang) * (turn % 2 ? 0.78 : -0.78));
        if (timer > 0.58) {
            ++turn;
            change(Phase::Moving);
        }
    }
}

bool Sparring::receive() {
    if (!busy() || phase == Phase::Ready)
        return false;
    if (protects()) {
        deflect = 0.36;
        return false;
    }
    ++points;
    impact = 0.41;
    stun = 0.258;
    phase = points >= limit ? Phase::Won : Phase::Reset;
    timer = 0.0;
    return true;
}

const Contact* Action::find(uint64_t id) const {
    for (const auto& a : people)
        if (a.key() == id)
            return &a;
    return nullptr;
}

const Reaction* Action::response(uint64_t id) const {
    for (const auto& r : responses)
        if (r.key == id)
            return &r;
    return nullptr;
}

bool Action::clear(const Run& run, const TeachingPlan& school, const Contact& other) const {
    const Pose& p = run.player;
    auto d = other.at.p - p.p;
    if (std::abs(p.h - other.at.h) > 0.54 || d.size2() < 0.016)
        return false;
    const double a = p.h + 1.22, b = other.at.h + (other.seated() ? 1.05 : 1.23);
    if (school.active()) {
        if (school.seat >= 0 || school.between >= 0 ||
            (other.role != Role::Lecturer && other.role != Role::Classmate))
            return false;
        const V there = school.building().local(other.at.p);
        if (school.here() != school.roomAt(there))
            return false;
        return school.sight(school.pos, there, a, b) >= 0.99;
    }
    if (other.role == Role::Classmate || other.role == Role::Lecturer)
        return false;
    return outdoorSight(run, other);
}

const Contact* Action::nearest(const Run& run, const TeachingPlan& school, double angle, double range) const {
    const Contact* best = nullptr;
    double score = 100.0;
    for (const auto& a : people) {
        if (drill.active() != (a.role == Role::Partner))
            continue;
        V delta = a.at.p - run.player.p;
        double d = delta.len();
        if (d > range || d < 0.128)
            continue;
        double facing = delta.dot(front(angle)) / d;
        if (facing < (d < 0.425 ? 0.15 : 0.645))
            continue;
        const auto* r = response(a.key());
        if (r && r->offBalance && r->age < 1.89)
            continue;
        const double cost = d + 0.89 * (1.0 - facing) - (a.key() == streak ? 0.067 : 0.0);
        if (cost < score && clear(run, school, a)) {
            best = &a;
            score = cost;
        }
    }
    return best;
}

void Action::stop() {
    *this = Action{};
}

void Action::swing(int index, double look, const Run& run, const TeachingPlan& plan) {
    strike = index;
    next = strike % 3 + 1;
    elapsed = 0.0;
    scored = buffer = false;
    swingCue = true;
    stance = 1.0;
    guard = 0.0;
    hold = 0.89;
    lock = 0;
    targetHeight = 1.26;
    const Contact* other = nearest(run, plan, look, acquire);
    if (other) {
        lock = other->key();
        bearing = (other->at.p - run.player.p).yaw();
        targetHeight = clamp(other->at.h - run.player.h + (other->seated() ? 1.06 : 1.26), 0.98, 1.43);
    } else
        bearing = look;
}

void Action::feedbackFor(Result what, double time) {
    feedback = what;
    tint = time;
}

void Action::touch(Run& run, const TeachingPlan& plan, Conduct& record) {
    const auto* other = nearest(run, plan, bearing, reach);
    if (!other || (lock && lock != other->key())) {
        feedbackFor(Result::Empty, 0.364);
        chain = 0;
        streak = 0;
        return;
    }
    if (other->role == Role::Partner && !drill.receive()) {
        guardCue = true;
        chain = 0;
        streak = 0;
        feedbackFor(Result::Parry);
        return;
    }
    uint64_t id = other->key();
    if (streak != id || window <= 0.0)
        chain = 0;
    ++chain;
    longest = std::max(longest, chain);
    window = 1.04;
    streak = id;
    const bool offBalance = other->role == Role::Partner ? drill.over()
                                                         : run.unrestricted && !other->seated() &&
                                                               other->role != Role::Lecturer && chain % 3 == 0;
    Reaction* current = nullptr;
    for (auto& r : responses)
        if (r.key == id) {
            current = &r;
            break;
        }
    if (!current) {
        responses.emplace_back();
        current = &responses.back();
    }
    *current = {id, 0.0, turn(bearing + halfTurn), strike == 2 ? -1.0 : 1.0, chain, offBalance};
    feedbackFor(offBalance ? Result::Stumble : Result::Touch);
    glance = 0.164;
    landed = id;
    impactCue = true;
    const bool campus =
        plan.active() || other->role == Role::Friend || run.city->inCampusAt(other->at.p, other->at.h);
    record.begin(other->role, campus, run.skytime, run.unrestricted);
}

void Action::before(const Run& run, const TeachingPlan& plan, double dt, const ActionInput& input,
                    Commands& cmd) {
    swingCue = impactCue = guardCue = false;
    landed = 0;
    fromYaw = run.player.ang;
    if (!run.onFloor || run.inWater || run.driving >= 0 ||
        (plan.active() && (plan.seat >= 0 || plan.between >= 0))) {
        if (run.driving >= 0 || run.inWater || plan.active())
            stop();
        else {
            arming = buffer = scored = false;
            guard = confirm = stance = hold = avoid = recover = elapsed = 0.0;
            strike = next = 0;
            lock = marked = 0;
        }
        return;
    }
    const bool free = run.unrestricted;
    if (drill.active() && (!free || plan.active()))
        drill = {};
    const double look = input.look;
    double angle = look;
    if (drill.active())
        angle = (drill.npc.p - run.player.p).yaw();
    const auto* target = nearest(run, plan, angle, acquire);
    marked = target ? target->key() : 0;
    // Single taps are inert in a saved journey. A hold is armed by a fresh
    // down event; clicking a menu button and keeping it down cannot trigger it.
    if (!free && !striking()) {
        if (input.tap && target) {
            arming = true;
            lock = target->key();
            confirm = 0.0;
        }
        if (!input.held || !target || lock != marked) {
            arming = false;
            confirm = 0.0;
        }
        if (arming) {
            confirm += dt;
            if (confirm >= pressTime) {
                swing(1, angle, run, plan);
                arming = false;
                confirm = 0.0;
            }
        }
    }
    if (free && !drill.over() && drill.phase != Sparring::Phase::Ready) {
        if (input.tap && striking() && elapsed >= 0.096)
            buffer = true;
        if ((input.tap || buffer) && !striking() && avoid <= 0.0 && drill.playerPain < 0.31) {
            swing(next && hold > 0.22 ? next : 1, angle, run, plan);
        }
        if (input.guard && cmd.jump && recover <= 0.0 && avoid <= 0.0 && !striking()) {
            stepSide = std::abs(cmd.steer) > 0.16 ? (cmd.steer > 0.0 ? 1.0 : -1.0) : 0.0;
            avoid = 0.326;
            recover = 0.637;
            evadeYaw = turn(cmd.view + (stepSide ? stepSide * tau * 0.25 : halfTurn));
            stance = 1.0;
            hold = 0.66;
        }
    } else
        buffer = false;
    if (input.guard && free)
        cmd.jump = false;
    guard = approach(guard, free && input.guard && !striking() && avoid <= 0.0 ? 1.0 : 0.0, dt * 9.0);
    if (guard > 0.01 || arming || drill.active()) {
        stance = 1.0;
        hold = 0.53;
    }
    if (avoid > 0.0) {
        cmd.view = evadeYaw;
        cmd.throttle = 1.0;
        cmd.steer = 0.0;
        cmd.sprint = false;
        cmd.jump = false;
    } else if (striking() || drill.playerPain > 0.31) {
        cmd.throttle = cmd.steer = 0.0;
        cmd.sprint = cmd.jump = false;
        if (striking() && elapsed < hitTime() && lock) {
            if (const auto* victim = find(lock)) {
                const auto delta = victim->at.p - run.player.p;
                double offset = turn(delta.yaw() - bearing);
                if (std::abs(offset) < 0.76 && delta.len() < acquire + 0.125) {
                    bearing = turn(bearing + clamp(offset, -dt * 3.55, dt * 3.55));
                    cmd.throttle = clamp((delta.len() - 0.814) * 4.1, -0.52, 0.96);
                    cmd.view = bearing;
                }
            }
        }
    } else if (arming || guard > 0.01 || drill.active()) {
        cmd.sprint = false;
        double factor = arming ? 0.52 : guard > 0.01 ? 0.632 : 0.84;
        cmd.throttle *= factor;
        cmd.steer *= factor;
    }
    if (!striking()) {
        bearing = angle;
        if (target && guard > 0.01)
            bearing = (target->at.p - run.player.p).yaw();
    }
}

void Action::after(Run& run, TeachingPlan& plan, Conduct& record, double dt) {
    auto down = [dt](double& t) {
        t = std::max(0.0, t - dt);
    };
    down(tint);
    down(window);
    down(hold);
    down(glance);
    down(avoid);
    down(recover);
    if (window <= 0.0) {
        chain = 0;
        streak = 0;
    }
    if (hold <= 0.0 && !striking())
        stance = approach(stance, 0.0, dt * 4.6);
    if (tint <= 0.0)
        feedback = Result::None;
    for (auto& r : responses)
        r.age += dt;
    responses.erase(
        std::remove_if(responses.begin(), responses.end(), [](auto& r) { return r.age > r.duration(); }),
        responses.end());
    if (drill.active()) {
        const int past = drill.against, missed = drill.evades;
        const bool held = drill.blocked > 0.0;
        drill.advance(run, dt, braced(), avoid > 0.035);
        if (drill.active()) {
            if (drill.against > past) {
                feedbackFor(Result::Clipped);
                impactCue = true;
                strike = 0;
                buffer = false;
                chain = 0;
                window = 0.0;
                glance = 0.12;
            } else if (drill.evades > missed)
                feedbackFor(Result::Duck);
            else if (!held && drill.blocked > 0.0) {
                feedbackFor(Result::Guarded);
                guardCue = true;
            }
        }
    }
    if (posing() && run.driving < 0 && !run.inWater) {
        const double rate = striking() ? 51.0 : 24.0;
        auto& a = run.player.ang;
        // Restore the orientation from before Run::walk turned towards
        // the movement vector. This keeps orbiting and stepping back in
        // guard consistent at both 30 and 144 fps.
        fromYaw = turn(fromYaw + turn(bearing - fromYaw) * (1.0 - std::exp(-dt * rate)));
        a = fromYaw;
        if (plan.active())
            plan.facing = a;
    }
    if (!striking())
        return;
    elapsed += dt;
    if (!scored && elapsed >= hitTime()) {
        scored = true;
        if (run.driving < 0 && run.onFloor && !run.inWater)
            touch(run, plan, record);
    }
    if (elapsed >= span()) {
        strike = 0;
        elapsed = 0.0;
        lock = 0;
        scored = false;
    }
}
} // namespace nl
