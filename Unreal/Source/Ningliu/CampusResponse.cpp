#include "CampusResponse.h"

namespace nl {
void Arrival::startApproach(double elapsed) {
    length = (path.front().p - path.back().p).len();
    approachSeconds = clamp(length / (building >= 0 ? 2.36 : 3.09), 0.72, 6.65);
    sample(elapsed);
}

void Arrival::sample(double t) {
    age = clamp(t, 0.0, duration);
    if (path.empty() || approachSeconds <= 0.0)
        return;
    // 按绝对时间采样进场路线，读档和低帧率下都会走到同一个落点。
    constexpr double ramp = 0.12;
    const double u = clamp(1.0 - remaining() / approachSeconds, 0.0, 1.0);
    const double v = std::min(u, 1.0 - u);
    const double segment = (v < ramp ? v * v / (2.0 * ramp) : v - ramp * 0.5) / (1.0 - ramp);
    const double part = u < 0.5 ? segment : 1.0 - segment;
    const double s = part * double(path.size() - 1);
    const auto i = std::min(size_t(s), path.size() - 1);
    const auto& a = path[i];
    const auto& b = path[std::min(i + 1, path.size() - 1)];
    const double blend = s - double(i);
    officer = {a.p + (b.p - a.p) * blend, mix(a.h, b.h, blend), a.ang};
    officer.ang = turn(a.ang + turn((site.p - officer.p).yaw() - a.ang) * ease((u - 0.84) / 0.16));
    step = turn(length * part * 3.01);
    pace = length / (approachSeconds * (1.0 - ramp)) * clamp(v / ramp, 0.0, 1.0);
}

void Arrival::plot(const Run& sim, const TeachingPlan& room, const Action& contacts, double bearing) {
    const bool indoor = room.active();
    const V player = sim.player.p;
    building = room.site;
    floor = room.level;
    // 进场路线沿用玩家的墙体和家具碰撞，避开出事时站在附近的人。
    auto walkable = [&](V q, double prev, double& h) {
        if (indoor) {
            const V local = room.building().local(q);
            if (!room.canStand(local))
                return false;
            h = room.ground(local);
        } else {
            const auto g = sim.city->ground(q, prev, 0.37);
            if (g.wet || sim.city->blocked(q, g.h, 0.257, 1.76))
                return false;
            h = g.h;
            for (const auto& car : sim.cars)
                if (!car.sunk && (car.pose.p - q).size2() < 61.0 && car.overlaps(q, h, 0.277))
                    return false;
        }
        if (std::abs(h - prev) > 0.36)
            return false;
        if ((q - player).size2() < 0.62 * 0.62 || (q - site.p).size2() < 0.61 * 0.61)
            return false;
        for (const auto& other : contacts.people)
            if (std::abs(h - other.at.h) < 1.45 && (q - other.at.p).size2() < 0.505 * 0.505)
                return false;
        return true;
    };
    std::vector<Pose> trial;
    trial.reserve(112);
    double best = -1.0e9;
    const V face = front(bearing);
    const double limit = indoor ? 7.8 : 16.65;
    const V mid = player + (site.p - player) * 0.48;
    // 从事发点向外找通道，倒着走回来。教室里优先走过道。
    for (int n = 0; n < 48; ++n) {
        const double angle = bearing + tau * n / 48.0;
        const V d = front(angle);
        double h = sim.player.h;
        trial.clear();
        for (double r = 0.78; r <= limit; r += 0.16) {
            V q = mid + d * r;
            if (!walkable(q, h, h)) {
                if (!trial.empty() || r > 1.75)
                    break;
                continue;
            }
            if (indoor) {
                const auto b = room.building().local(q);
                if (trial.empty()) {
                    if ((q - player).len() > grabDistance ||
                        room.sight(b, room.pos, h + 1.2, sim.player.h + 1.2) < 0.99)
                        continue;
                } else {
                    // 对角移动时，两个落脚点都可通行也可能蹭到桌角。
                    const auto a = room.building().local(trial.back().p);
                    const auto center = (a + b) * 0.5;
                    const V half{std::abs(a.x - b.x) * 0.5 + TeachingPlan::radius,
                                 std::abs(a.z - b.z) * 0.5 + TeachingPlan::radius};
                    auto touches = [&](const PlanBox& box) {
                        return std::abs(box.center.x - center.x) < half.x + box.half.x &&
                               std::abs(box.center.z - center.z) < half.z + box.half.z;
                    };
                    if (std::any_of(room.walls.begin(), room.walls.end(), touches) ||
                        std::any_of(room.props.begin(), room.props.end(), touches))
                        break;
                }
            }
            trial.push_back({q, h, turn(angle + halfTurn)});
        }
        if (trial.empty())
            continue;
        const double metres = (trial.front().p - trial.back().p).len();
        const double align = face.dot(d);
        const double merit = std::min(10.0, metres) + 3.8 * align - 3.0 * std::abs(align - 0.69) -
                             1.27 * (trial.front().p - mid).len() + (metres > 1.3 ? 3.0 : 0.0);
        if (merit > best) {
            best = merit;
            path.assign(trial.rbegin(), trial.rend());
        }
    }
    // 角落里可能没有助跑路段，只选同层能站人的落点。
    if (path.empty()) {
        for (int i = 1; i <= 12 && path.empty(); ++i)
            for (int j = 0; j < 64; ++j) {
                auto q = player + front(bearing + tau * j / 64.0) * (0.58 + i * 0.17);
                double h = sim.player.h;
                if (!walkable(q, h, h))
                    continue;
                if (indoor &&
                    room.sight(room.building().local(q), room.pos, h + 1.2, sim.player.h + 1.2) < 0.99)
                    continue;
                if (!indoor &&
                    sim.city->cameraFraction({player, sim.player.h + 1.4, 0.0}, {q, h + 1.4, 0.0}, 0.09) < 0.98)
                    continue;
                path.push_back({q, h, (site.p - q).yaw()});
                break;
            }
        if (path.empty())
            path.push_back({player, sim.player.h, (site.p - player).yaw()});
    }
    startApproach(0.0);
}

double Arrival::distanceTo(Pose target) const {
    const double dy = target.h - officer.h;
    return std::sqrt((target.p - officer.p).size2() + dy * dy);
}

bool CampusResponse::dispatch(const Run& sim, const TeachingPlan& room, const Action& contacts,
                              const Contact& witness, double bearing) {
    // 连续命中共用一次出警，后续命中不会把倒计时拨回 15 秒。
    if (call || witness.role == Role::None || witness.role == Role::Partner)
        return false;
    auto& response = call.emplace();
    response.site = witness.at;
    response.whom = witness.role;
    response.when = sim.skytime;
    response.campus =
        room.active() || witness.role == Role::Friend || sim.city->inCampusAt(witness.at.p, witness.at.h);
    response.plot(sim, room, contacts, bearing);
    response.remember(room, sim.focus());
    return true;
}

void Arrival::remember(const TeachingPlan& room, Pose target) {
    if (!trail.empty() && trail.back().sameFloor(room.site, room.level) &&
        (trail.back().at.p - target.p).size2() < 0.65 * 0.65)
        return;
    if (trail.size() >= trailLimit)
        trail.pop_front();
    trail.push_back({target, room.site, room.level});
}

bool Arrival::canCatch(const Run& sim, const TeachingPlan& room, Pose target) const {
    if (!here() || !sameFloor(room) || std::abs(officer.h - target.h) > 1.12)
        return false;
    if (sim.driving >= 0) {
        V point = officer.p;
        if (!sim.cars[sim.driving].overlaps(point, officer.h, 0.93))
            return false;
    } else if (distanceTo(target) > grabDistance)
        return false;

    if (room.active())
        return room.sight(room.building().local(officer.p), room.building().local(target.p), officer.h + 1.2,
                          target.h + 1.2) >= 0.99;
    if (sim.city->fenceBetween(officer.p, target.p, officer.h))
        return false;
    if (sim.city->cameraFraction({officer.p, officer.h + 1.15}, {target.p, target.h + 1.15}, 0.0) < 0.99)
        return false;
    for (int i = 0; i < int(sim.cars.size()); ++i) {
        const auto& car = sim.cars[i];
        if (i == sim.driving || car.sunk || (car.pose.p - officer.p).size2() > 25.0)
            continue;
        for (double t : {0.25, 0.5, 0.75}) {
            V q = officer.p + (target.p - officer.p) * t;
            if (car.overlaps(q, officer.h, 0.12))
                return false;
        }
    }
    return true;
}

namespace {
// 只在同一楼层抄近路。室内使用楼层碰撞，室外限制台阶高度、河岸和车辆。
bool walkTo(const Run& sim, const TeachingPlan& room, Pose from, V next, Pose& out) {
    double height;
    if (room.active()) {
        const V p = room.building().local(next);
        if (!room.canStand(p))
            return false;
        height = room.ground(p);
    } else {
        const auto ground = sim.city->ground(next, from.h, 0.37);
        height = ground.h;
        if (ground.wet || sim.city->blocked(next, height, 0.257, 1.76) ||
            sim.city->fenceBetween(from.p, next, from.h))
            return false;
        for (const auto& car : sim.cars)
            if (!car.sunk && (car.pose.p - next).size2() < 25.0 && car.overlaps(next, height, 0.26))
                return false;
    }
    if (std::abs(height - from.h) > 0.36)
        return false;
    out = {next, height, (next - from.p).yaw()};
    return true;
}

bool directPath(const Run& sim, const TeachingPlan& room, Pose at, Pose goal) {
    const V delta = goal.p - at.p;
    const int n = std::max(1, int(std::ceil(delta.len() / 0.21)));
    for (int i = 0; i < n; ++i)
        if (!walkTo(sim, room, at, at.p + delta / double(n), at))
            return false;
    return std::abs(at.h - goal.h) < 0.55;
}
}

void Arrival::pursue(const Run& sim, const TeachingPlan& room, Pose target, double dt) {
    pace = 0.0;
    if (dt <= 0.0)
        return;
    // 先向玩家跑，遇到拐角就沿玩家经过的路线绕行。切楼层须先赶到相同的门或楼梯。
    while (!trail.empty()) {
        const auto& next = trail.front();
        if (!next.sameFloor(building, floor)) {
            building = next.building;
            floor = next.floor;
            officer = next.at;
        } else if ((next.at.p - officer.p).size2() > 0.53 * 0.53)
            break;
        trail.pop_front();
    }
    const bool local = sameFloor(room);
    V goal = trail.empty() ? target.p : trail.front().at.p;
    if (local) {
        if (directPath(sim, room, officer, target)) {
            trail.clear();
            goal = target.p;
        } else {
            // 跳过已能直达的路点，不在操场上复刻玩家的每一次转身。
            for (size_t i = std::min(trail.size(), size_t(13)); i > 1; --i) {
                const auto& point = trail[i - 1];
                if (point.sameFloor(building, floor) && (point.at.p - officer.p).size2() <= 100.0 &&
                    directPath(sim, room, officer, point.at)) {
                    trail.erase(trail.begin(), trail.begin() + (i - 1));
                    goal = point.at.p;
                    break;
                }
            }
        }
    }
    double left = runSpeed * dt;
    while (left > 1.e-8) {
        const V delta = goal - officer.p;
        const double stride = std::min({left, 0.16, delta.len()});
        if (stride < 1.e-8)
            break;
        Pose next;
        if (local) {
            bool found = false;
            for (const double angle : {0.0, 0.53, -0.53, 1.08, -1.08, 1.55, -1.55}) {
                const V q = officer.p + front(delta.yaw() + angle) * stride;
                if (walkTo(sim, room, officer, q, next)) {
                    found = true;
                    break;
                }
            }
            if (!found)
                break;
        } else {
            if (trail.empty())
                break;
            next = {officer.p + delta.unit() * stride, mix(officer.h, trail.front().at.h, stride / delta.len()),
                    delta.yaw()};
        }
        officer = next;
        pace = runSpeed;
        step = turn(step + stride * 3.01);
        left -= stride;
        if (canCatch(sim, room, target))
            break;
    }
}

CampusResponse::Event CampusResponse::advance(const Run& sim, const TeachingPlan& room, Pose target, double dt,
                                              bool exposed) {
    if (!call || dt <= 0.0)
        return Event::None;
    auto& a = *call;
    if (a.distanceTo(target) > Arrival::escapeDistance) {
        clear();
        return Event::Escaped;
    }
    a.remember(room, target);
    const bool travelling = !a.here();
    if (travelling) {
        const double remaining = a.remaining();
        // 例如 60 帧下累加 900 帧会略小于 15，避免额外拖一帧。
        a.sample(dt + 1.e-9 >= remaining ? Arrival::duration : a.age + dt);
        if (a.distanceTo(target) > Arrival::escapeDistance) {
            clear();
            return Event::Escaped;
        }
        if (!a.here())
            return Event::None;
        dt = std::max(0.0, dt - remaining);
    }
    if (!a.canCatch(sim, room, target))
        a.pursue(sim, room, target, dt);
    if (a.distanceTo(target) > Arrival::escapeDistance) {
        clear();
        return Event::Escaped;
    }
    if (exposed && a.canCatch(sim, room, target)) {
        a.pace = 0.0;
        a.officer.ang = (target.p - a.officer.p).yaw();
        return Event::InReach;
    }
    return travelling ? Event::Arrived : Event::None;
}

} // namespace nl
