#pragma once
#include "CampusSim.h"

// Kinematic targets in the same forward/right/up centimetres as FNLRig.
// The world path owns collision and position. This layer only articulates
// the avatar, using the authored bind lengths for each body.
namespace nl::vaultpose {
struct Point {
    double f = 0.0, r = 0.0, z = 0.0;

    Point operator+(Point b) const { return {f + b.f, r + b.r, z + b.z}; }

    Point operator-(Point b) const { return {f - b.f, r - b.r, z - b.z}; }

    Point operator*(double k) const { return {f * k, r * k, z * k}; }

    double length() const { return std::sqrt(f * f + r * r + z * z); }
};

struct Angles {
    double pitch = 0.0, roll = 0.0, yaw = 0.0;

    Point rotate(Point p) const {
        const double c = std::cos(roll), s = std::sin(roll);
        const double y = p.r * c + p.z * s, z = p.z * c - p.r * s;
        const double cp = std::cos(pitch), sp = std::sin(pitch);
        const double x = p.f * cp - z * sp;
        return {x * std::cos(yaw) - y * std::sin(yaw), x * std::sin(yaw) + y * std::cos(yaw),
                z * cp + p.f * sp};
    }
};

struct Limb {
    double upper = 0.0, knee = 0.0, ankle = 0.0, lean = 0.0;
    Point hand{}, pole{}, contact{};
    double plant = 0.0;
};

struct Frame {
    Point shift{}, eye{};
    Angles torso{}, head{};
    Limb side[2];
    double weight = 0.0, hands = 0.0, down = 0.0, aim = 0.0;
};

inline double unit(double v) {
    return clamp(v, 0.0, 1.0);
}

inline double ramp(double v, double lo, double hi) {
    return ease((v - lo) / (hi - lo));
}

inline Point local(Pose base, Pose target) {
    const V q = (target.p - base.p) * 100.0;
    return {q.dot(front(base.ang)), q.dot(right(base.ang)), (target.h - base.h) * 100.0};
}

inline double gait(const TraversalState& t, double speed) {
    if (!t.active() && !t.armed && t.withdraw <= 0.0)
        return speed;
    const double distance = (t.top.p - t.from.p).dot(front(t.grip.ang)) * 100.0;
    return std::min(t.entrySpeed, 0.86 * ramp(distance, 27.0, 83.0) + 6.9 * ramp(distance, 83.0, 132.0));
}

inline Pose basis(const TraversalState& t, Pose at) {
    if (!t.active() && !t.armed && !t.withdraw)
        return at;
    const double age = t.armed            ? t.held
                       : t.withdraw > 0.0 ? t.withdraw
                                          : t.elapsed + (t.kind == TraversalKind::Climb ? t.hold : 0.0);
    const double settle = ramp(t.elapsed, t.riseTime + t.crossTime * 0.61, t.duration - 0.013);
    const double gap = (t.top.p - at.p).dot(front(t.grip.ang));
    const double square = 0.76 * ramp(0.392 - gap, 0.0, 0.113);
    const double weight = mix(square, 1.0, ramp(age, 0.0, 0.093)) * (1.0 - settle);
    at.ang = turn(at.ang + turn(t.grip.ang - at.ang) * weight);
    return at;
}

inline Frame solve(const TraversalState& t, Pose at, double stride, bool female) {
    Frame out;
    if (!t.visual() || t.duration <= 0.0 || t.crossTime <= 0.0 || t.riseTime <= 0.0)
        return out;
    at = basis(t, at);
    const bool high = t.kind == TraversalKind::Climb;
    const double fit = female ? 0.93714 : 1.0;
    const double h0 = female ? 86.017 : 91.8;
    const double upperZ = female ? 39.448 : 42.1, upperX = female ? 1.737 : 1.8;
    const double lowerZ = female ? 37.761 : 40.3, lowerX = female ? -1.448 : -1.5;
    const double thigh = std::hypot(upperZ, upperX), shin = std::hypot(lowerZ, lowerX);
    const double restA = std::atan2(upperX, upperZ), restB = std::atan2(lowerX, lowerZ);
    const bool reaching = t.armed || t.withdraw > 0.0;
    const double elapsed = reaching ? 0.0 : t.elapsed;
    const double age = reaching ? (t.armed ? t.held : t.withdraw) : elapsed + (high ? t.hold : 0.0);
    const double prep = reaching ? unit(age / t.hold) : high ? 1.0 : 0.0;
    const bool recovering = !t.active() && !reaching;
    const double recovery = recovering ? unit(t.cushion / 0.185) : 1.0;
    const double up = unit(elapsed / t.riseTime);
    const double over = unit((elapsed - t.riseTime) / t.crossTime);
    const double drop = unit((elapsed - t.riseTime - t.crossTime) / (t.duration - t.riseTime - t.crossTime));
    const double lip = (t.top.h - t.anchor.h) * 100.0;
    const auto edge = local(at, t.top);
    const double contact = ramp(lip, 37.0, 77.0);
    const double wide = unit((t.topLength - 0.42) / 0.99);
    const double active = std::sin(stride + 0.37) >= 0.0 ? 1.0 : -1.0;
    const double load = high ? prep : ramp(up, 0.02, 0.48);
    const double release = ramp(-edge.f, -14.0, 26.0);
    const double across = 4.0 * over * (1.0 - over);
    const double unfold = t.onto ? mix(0.64 * ramp(over, 0.21, 1.0), 1.0, drop) : drop;
    const double clear = unit(1.0 - ramp(unfold, 0.05, 0.94));
    const double tuck = (0.41 * ramp(up, 0.08, 0.58) + 0.59 * ramp(up, 0.47, 0.975)) * clear;
    const double reach = load * clear * (1.0 - release);
    const double impulse = std::sin(unit(drop) * halfTurn);
    // Early compression keeps the apparent centre of mass below the collision
    // root while the hips rise to the lip. Extend again only on the clear side.
    const double startHip = (reaching ? at.h : t.from.h) * 100.0 - t.top.h * 100.0 + h0 - 9.6 * prep;
    const double crestHip = mix(67.0, 37.6, contact) * fit;
    const double endHip = (t.to.h - t.top.h) * 100.0 + h0 - (t.wet ? 8.8 : 10.42) * fit;
    double hip = mix(startHip, crestHip, ease(up)) + (10.0 + 5.0 * wide) * across;
    if (t.onto)
        hip += ramp(over, 0.31, 0.995) * std::max(0.0, endHip - crestHip - 6.0);
    const double leaveHip = t.onto ? std::max(crestHip, endHip - 6.0) : crestHip;
    if (drop > 0.0)
        hip = mix(leaveHip, endHip, 0.16 * drop + 0.84 * drop * drop) + impulse * 2.5;
    if (t.onto)
        hip += 3.2 * std::sin(drop * halfTurn);
    if (recovering)
        hip = endHip;
    const double lean = 0.11 * prep * (1.0 - up) + 0.84 * reach * (high ? ramp(up, 0.09, 0.70) : 1.0) +
                        0.45 * tuck * (1.0 - reach);
    double forward = (-0.087 * (1.0 - tuck) * prep - 15.7 * tuck + 5.0 * over * clear) * fit;
    forward -= reach * 2.34;
    if (over < 0.01 && edge.f > 0.0) {
        const double headZ = hip + 59.0 * fit * std::cos(lean) - 14.0;
        forward -=
            ramp(12.0 - headZ, 0.0, 12.0) * std::max(0.0, forward + std::sin(lean) * 60.0 + 16.0 - edge.f);
    }
    // Both legs share a continuous pelvis and actual bind offsets. The
    // leading knee rises first, then the second shoe follows over the lip.
    for (int n = 0; n < 2; ++n) {
        const int side = n ? 1 : -1;
        const double lead = active * side;
        auto& leg = out.side[n];
        const double early = high ? prep : load;
        const double time = unit(up + 0.041 * lead * std::sin(up * halfTurn));
        const double folded = ease(time) * clear;
        const double loose = early * (1.0 - folded) * clear;
        const double flex = ramp(unfold, 0.42, 0.99);
        const double angleA =
            0.12 + 0.46 * flex + 0.325 * loose + (1.67 + 0.108 * lead + 0.029 * across) * folded;
        const double angleB =
            -0.15 - 0.30 * flex - 0.89 * loose + (-0.629 + 0.118 * lead - 0.035 * across) * folded;
        const double shoe = 0.043 * folded - 0.27 * loose + 0.075 * lead * impulse;
        leg.upper = angleA - restA;
        leg.knee = angleB - restB - leg.upper;
        leg.ankle = shoe - leg.upper - leg.knee;
        leg.lean = -side * (0.024 + 0.139 * folded + 0.038 * loose);
        const double kneeZ = hip - thigh * std::cos(angleA);
        const double kneeX = thigh * std::sin(angleA);
        const double footX = kneeX + shin * std::sin(angleB);
        // Keep knees and toes back until they clear the face of the obstacle.
        if (drop == 0.0 && over < 0.02) {
            forward -= ramp(14.0 - kneeZ, 0.0, 12.0) * std::max(0.0, forward + kneeX + 9.8 - edge.f);
            const double shoeZ = kneeZ - shin * std::cos(angleB);
            forward -= ramp(16.0 - shoeZ, 0.0, 12.0) * std::max(0.0, forward + footX + 19.9 - edge.f);
        }
    }
    out.shift = {forward, -active * 2.1 * tuck, hip + edge.z - h0};
    if (recovering)
        out.shift.z = -10.42 * fit;
    out.torso = {-0.053 - lean - 0.189 * ramp(drop, 0.37, 1.0), active * (0.047 * tuck + 0.024 * across),
                 active * (0.126 * across + 0.036 * tuck - 0.038 * reach)};
    out.head = {-0.78 * out.torso.pitch - 0.061 * tuck, -out.torso.roll * 0.6, -out.torso.yaw * 0.79};
    const Point body = out.shift + Point{-0.10, 0.0, female ? 85.829 : 91.6};
    const auto head = body + out.torso.rotate({-0.70 * fit, 0.0, 59.2 * fit});
    out.eye = head + out.torso.rotate(out.head.rotate({7.2 * fit, 0.0, 13.9 * fit}));
    out.weight = ramp(age, 0.0, 0.108) * ease(recovery);
    out.hands = ramp(age, 0.0, high ? 0.061 : 0.088) * ease(recovery);
    out.down = tuck * 0.446 + reach * 0.086;
    out.aim = unit(tuck * 0.8 + reach * 0.4);
    for (int n = 0; n < 2; ++n) {
        const int side = n ? 1 : -1;
        const double lead = side * active;
        auto& arm = out.side[n];
        const Point shoulder = body + out.torso.rotate({0.0, (female ? 17.105 : 18.9) * side, 46.10 * fit});
        auto grip = t.grip;
        grip.p += right(grip.ang) * (side * 0.228 * fit);
        grip.h += 0.102 * fit + (female && high ? 0.006 : 0.0);
        arm.contact = local(at, grip);
        const double length = (arm.contact - shoulder).length();
        const double span = female ? 60.25 : 64.21;
        const double heightReady = ramp(shoulder.z - edge.z, -24.0, 11.0);
        const double meet = heightReady * (high ? ramp(prep + up, 0.41, 1.12) : ramp(up, 0.16, 0.71));
        const auto center = local(at, t.grip);
        const double letGo =
            std::max(ramp(-edge.f + lead * 3.5, -6.0, 24.0), ramp(std::abs(center.r), 15.0, 38.0));
        arm.plant = contact * meet * (1.0 - letGo) * ramp(span - length, 0.03, 4.0);
        // The contact is stationary in world space. Release before the wrist
        // reaches full extension, then open the elbows for the descent.
        const double stretch = contact * load * clear;
        const Point hanging = {15.0 + lead * 8.7 + 12.0 * impulse, side * (25.0 + 11.0 * impulse),
                               64.0 + 8.0 * lead * impulse};
        const Point swing = {48.0 + lead * 4.0 + 7.0 * across, side * (28.0 + 6.2 * across),
                             88.0 + lead * 4.0 + 10.0 * across};
        const Point neutral = (hanging * (1.0 - tuck) + swing * tuck) * fit + out.shift;
        Point air = neutral;
        if (over < 0.997 && drop <= 0.0) {
            const double approach = stretch * (1.0 - letGo);
            Point above = arm.contact;
            above.f -= 13.0 * (1.0 - meet) + 10.0 * (1.0 - heightReady);
            above.z += 19.0 * (1.0 - meet) + 12.0 * letGo;
            air = neutral * (1.0 - approach) + above * approach;
        }
        arm.hand = air * (1.0 - arm.plant) + arm.contact * arm.plant;
        if (over <= 0.0) {
            const double guard = (1.0 - arm.plant) * ramp(edge.z + 23.0 - arm.hand.z, 0.0, 27.0);
            arm.hand.f -= guard * std::max(0.0, arm.hand.f - edge.f + 18.84);
            const double loft = reaching ? mix(72.0, 161.0, prep) : 161.0;
            arm.hand.z = std::min(arm.hand.z, loft * fit);
            arm.hand.r += side * 9.0 * (1.0 - heightReady) * load;
        }
        arm.pole = {-0.69 - 0.21 * reach, side * (0.565 + 0.11 * impulse), 0.09 - 0.31 * stretch};
    }
    return out;
}

// A descending shoulder must not drag the camera boom through the rail
// behind it. Raise the boom over that lip, keeping the look target on the
// rider. Use the crossed plane, not a timer, so stopping just after the
// landing does not pull the camera back into the same fence.
inline double armLift(const TraversalState& state, Pose at, V cameraOffset, double baseY, double pitch) {
    if (state.kind == TraversalKind::None || state.u <= 0.34 || state.indoor || state.wet || state.onto)
        return 0.0;
    const V normal = front(state.grip.ang);
    const V beyond = at.p - state.top.p - front(state.top.ang) * state.topLength;
    const double depth = beyond.dot(normal), arm = -cameraOffset.dot(normal);
    if (arm <= -0.44 || depth < -0.42 || depth > arm + 1.58 || beyond.size2() > 121.0)
        return 0.0;
    const double crossing = ramp(state.u, 0.34, 0.61) * ramp(depth, -0.42, 0.09);
    // Blend out as the camera swings parallel to the fence. A hard switch
    // at the broad-phase boundary can be visible even at low rotation speed.
    const double weight = crossing * ramp(arm, -0.44, 0.18) * (1.0 - ramp(depth - arm, 0.25, 1.58)) *
                          (1.0 - ramp(std::abs(beyond.dot(normal.cw())), 3.7, 6.8)) *
                          (1.0 - ramp(pitch, 0.0, 0.42));
    const double room = state.top.h + 0.23 - baseY;
    // Smooth the transition as the avatar drops below the top of the lip.
    const double lift = room < -0.16 ? 0.0 : room > 0.16 ? room : (room + 0.16) * (room + 0.16) / 0.64;
    return std::min(1.66, lift) * weight;
}

struct Lens {
    V p{};
    double h = 0.0, aim = 0.0, pitch = 0.0;
};

inline Lens lens(const TraversalState& state, Pose at, double stride, bool female, double restAim = 1.29) {
    const auto pose = solve(state, at, stride, female);
    const double mixIn = pose.weight;
    at = basis(state, at);
    const double slide = mix(clamp((pose.eye.f - 7.0) * 0.01, -0.16, 0.235), -0.163, pose.aim) * mixIn;
    const double sway = clamp(pose.eye.r * 0.005, -0.05, 0.05) * mixIn;
    const double view = mix(female ? 1.535 : 1.65, pose.eye.z * 0.01, mixIn);
    const double immersion = state.wet ? ramp(state.u, 0.87, 1.0) : 0.0;
    const double aim = mix(mix(restAim, view - 0.246, mixIn), -0.205 - state.to.h, immersion);
    return {at.p + front(at.ang) * slide + right(at.ang) * sway,
            at.h + mix(view, -0.16 - state.to.h, immersion), aim, -pose.down * mixIn};
}
} // namespace nl::vaultpose
