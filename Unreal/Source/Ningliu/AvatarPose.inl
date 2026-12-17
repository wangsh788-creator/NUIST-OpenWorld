// Included once at the end of CampusRig.cpp. The evaluator is also used by
// the standalone model-space checks. Positions are in rig centimetres.
namespace nl::avatar {
struct P {
    double f = 0.0, r = 0.0, z = 0.0;
};

struct Angles {
    double pitch = 0.0, roll = 0.0, yaw = 0.0;
};

struct Limb {
    Angles thigh{}, shin{}, foot{};
    P shift{}, hand{}, pole{};
    double arm = 0.0;
};

struct Posture {
    P shift{};
    Angles torso{}, head{};
    Limb limbs[2]{};
    double body = 0.0, legs = 0.0;
};

inline double sole(double pitch) {
    // Maximum projected shoe depth, every 0.1 radian, sampled from the
    // same shoe as the avatar. The long toes contact first when kneeling.
    static constexpr double support[] = {
        8.11,  9.69,  11.17, 12.59, 13.99, 15.26, 16.38, 17.36, 18.3,  19.06, 19.73, 20.24, 20.55, 20.74,
        20.74, 20.54, 20.13, 19.52, 18.71, 17.72, 16.55, 15.24, 13.81, 12.29, 10.77, 9.30,  9.97,  10.54,
        11.01, 11.36, 11.62, 11.79, 11.84, 11.78, 11.59, 11.29, 10.88, 10.36, 9.76,  9.14,  8.43};
    const double pos = clamp(pitch * 10.0 + 25.0, 0.0, 39.9999);
    const int i = int(pos);
    return mix(support[i], support[i + 1], pos - i) + 0.137;
}

inline Posture solve(int mode, double alpha, double stride, double travel, double elapsed, double time,
                     bool female) {
    Posture out;
    if (mode < 1 || mode > 7 || alpha <= 0.0)
        return out;
    const double t = ease(alpha), fit = female ? 0.93714 : 1.0;
    const double weight = ease(travel / 0.93), breath = std::sin(2.61 * time);
    const double sway = std::sin(stride) * weight;
    const double a = std::hypot(42.1, 1.8), b = std::hypot(40.3, 1.5);
    const double restA = std::atan2(1.8, 42.1), restB = std::atan2(-1.5, 40.3);
    const auto point = [&](double x, double y, double z) {
        return P{x * fit, y * fit, z * fit};
    };
    const auto legs = [&](Limb& limb, double upper, double lower, double shoe, double yaw) {
        limb.thigh = {upper - restA, 0.0, yaw};
        limb.shin.pitch = lower - restB - limb.thigh.pitch;
        limb.foot.pitch = shoe - lower + restB;
    };
    out.body = t;
    if (mode == 1 || mode == 4) {
        const bool seated = mode == 4;
        const double target = seated ? 11.2 : 43.6 + 1.74 * std::abs(sway) + 0.32 * breath;
        const double unfold = ease((alpha - 0.358) / 0.627);
        const double brace = ease(alpha / 0.48) * ease((0.925 - alpha) / 0.35);
        const double hip = mix(91.8, target, seated ? ease(alpha * 1.295) : t);
        const double forward = seated ? -5.6 * t - 8.2 * brace : -9.7 * t;
        const double sidestep = seated ? 0.0 : sway * 1.79 * t;
        out.shift = point(forward, sidestep, hip - 91.8);
        out.torso = seated ? Angles{0.086 + 0.017 * breath - 0.89 * brace, 0.011 * breath, -0.061}
                           : Angles{-0.477 + 0.019 * breath, 0.036 * sway, 0.093 * sway};
        out.head = seated ? Angles{-0.16 + 0.026 * breath, 0.0, 0.11 * std::sin(time * 0.86)}
                          : Angles{0.432 + 0.019 * breath, -0.034 * sway, -0.087 * sway};
        out.legs = ease(alpha * 4.5);
        for (int n = 0; n < 2; ++n) {
            const int side = n ? 1 : -1;
            auto& l = out.limbs[n];
            const double cycle = stride + (n ? halfTurn : 0.0);
            const double walk = std::sin(cycle) * weight;
            const double lift = std::max(0.0, std::cos(cycle)) * weight;
            const double extension = seated ? (n ? unfold : ease((alpha - 0.43) / 0.57)) : t;
            const double step = seated ? (n ? 70.0 : 61.0) : 12.4 * walk;
            const double shoe = seated ? (n ? 1.23 : 1.13) * extension : 0.034 * walk * t;
            const double ankle = sole(shoe) + (seated ? 0.0 : 4.18 * lift * t);
            const double x = step * extension - forward, z = hip - ankle;
            const double dist = clamp(std::hypot(x, z), std::abs(a - b) + 0.003, a + b - 0.003);
            const double upper = std::atan2(x, z) +
                                 std::acos(clamp((a * a + dist * dist - b * b) / (2.0 * a * dist), -1.0, 1.0));
            const double lower = std::atan2(x - a * std::sin(upper), z - a * std::cos(upper));
            legs(l, upper, lower, shoe, side * (seated ? 0.074 : 0.091) * t);
            l.shift = point(forward, sidestep + side * (seated ? 2.8 : 3.82) * t, hip - 91.8);
            l.hand = seated ? point(n ? 30.0 : 21.0, side * 16.8, n ? 32.0 : 38.0)
                            : point(31.0 - walk * 8.0, side * 26.8, 53.0 + 3.1 * walk);
            l.pole = {-0.57, side * (seated ? 0.49 : 0.73), -0.96};
            l.arm = t;
        }
    } else if (mode == 2) {
        const double kneel = ease((alpha - 0.014) / 0.586), flat = ease((alpha - 0.32) / 0.68);
        out.body = ease(alpha * 1.023);
        // cadence wraps at +/- pi. Keep a whole cycle per stride so
        // alternating palms meet the ground without a jump across the seam.
        const double cycle = stride;
        const double sideShift = weight * std::sin(cycle) * 2.55 * flat;
        const double kneeLevel = mix(49.7, 8.31, kneel);
        const double tuck = 4.1 * ease((alpha - 0.21) / 0.137) * ease((0.74 - alpha) / 0.30);
        const double hip = mix(91.8, 12.86 + weight * 0.56 * std::cos(2.0 * cycle) + 0.19 * breath, flat) -
                           42.1 * kneel * (1.0 - flat) - tuck;
        const double pelvis = -6.45 * kneel * (1.0 - flat);
        out.shift = point(pelvis, sideShift, hip - 91.8);
        out.torso = {-1.388 + 0.009 * breath, 0.021 * sideShift, 0.022 * sideShift};
        out.head = {1.09 + 0.026 * breath, -0.018 * sideShift, -0.039 * sideShift};
        out.legs = ease(alpha * 4.08);
        for (int n = 0; n < 2; ++n) {
            const int side = n ? 1 : -1;
            auto& l = out.limbs[n];
            const double step = std::sin(cycle) * side * weight, drive = 0.5 + 0.5 * step;
            const double knee = kneeLevel + flat * (drive * 1.06 + 0.25);
            const double shoe = -1.25 * kneel - 0.91 * flat + step * 0.067 * flat;
            const double ankle = sole(shoe) + 0.68 * drive * flat;
            const double upper = -std::acos(clamp((hip - knee) / a, -1.0, 1.0));
            const double lower = -std::acos(clamp((knee - ankle) / b, -1.0, 1.0));
            const double spread = side * (-0.048 - (0.042 + 0.148 * drive) * flat);
            legs(l, upper, lower, shoe, spread * kneel);
            l.shift = point(pelvis, sideShift + side * 1.5 * flat, hip - 91.8);
            l.hand = point(mix(33.0, 89.0 + step * 9.1, flat), side * (21.9 + drive * 3.2),
                           mix(33.0, 8.65 + std::max(0.0, std::cos(cycle) * side) * 3.6 * weight, flat));
            l.pole = {-0.31, side * 1.0, -0.175};
            l.arm = ease(alpha / 0.72);
        }
    } else {
        const double a0 = std::sin(elapsed * 3.11), a1 = std::sin(elapsed * 7.64);
        out.torso = {-0.018 + 0.013 * breath, 0.0, 0.0};
        out.head = {0.033 + 0.012 * breath, 0.024 * breath, 0.043 * std::sin(time * 0.93)};
        auto& left = out.limbs[0];
        auto& right = out.limbs[1];
        if (mode == 3) {
            out.torso = {0.012 * breath, 0.041, -0.109};
            out.head = {0.031, -0.094, 0.137};
            right.hand = point(18.0 + 2.31 * a0, 34.0 + 10.1 * a1, 172.0 + 3.34 * std::cos(7.64 * elapsed));
            right.pole = {-0.18, 1.0, -0.69};
            right.arm = t;
        } else if (mode == 5) {
            const double reach = ease(elapsed / 0.66);
            out.torso = {0.077 + 0.033 * breath, 0.052 * a0, 0.04 * breath};
            out.head = {0.164, 0.067 * a0, -0.044 * breath};
            for (int i = 0; i < 2; ++i) {
                const int side = i ? 1 : -1;
                auto& arm = out.limbs[i];
                arm.hand =
                    point(5.1, side * (24.0 - 15.5 * reach) + 5.1 * a0, 184.0 + 11.3 * reach + 1.92 * breath);
                arm.pole = {-0.54, side * 1.0, -0.22};
                arm.arm = t;
            }
        } else if (mode == 6) {
            out.torso = {-0.072, -0.083, 0.123};
            out.head = {0.09, 0.214, -0.093};
            right.hand = point(19.7, 22.2, 156.8 + 1.31 * breath);
            right.pole = {-0.23, 0.92, -0.74};
            right.arm = t;
            left.hand = point(6.1, -21.4, 100.0);
            left.pole = {-0.48, -1.0, -0.16};
            left.arm = t;
        } else {
            out.torso = {0.077, 0.0, -0.11};
            out.head = {0.54, -0.11, 0.21 + 0.17 * std::sin(elapsed * 0.91)};
            right.hand = point(16.0, 9.0, 174.5);
            right.pole = {0.12, 1.0, -0.46};
            right.arm = t;
        }
    }
    return out;
}

// Final toe / heel contact for partial steps, blended poses and uneven
// knee phase. Project the shoe into the actor's up axis.
inline double footLift(double forward, double side, double up, double height, bool female) {
    const double angle = std::atan2(forward, up);
    const double depth = sole(angle) * std::hypot(forward, up) + 7.04 * std::abs(side);
    return clamp(depth * (female ? 0.94 : 1.0) - height, 0.0, 6.5);
}

inline P reachPath(P start, P target, int mode, double f) {
    const double arc = mode == 5 ? 31.0 : mode == 7 ? 17.0 : mode == 6 ? 13.0 : mode == 3 ? 18.0 : 0.0;
    return {mix(start.f, target.f, f) + arc * 4.0 * f * (1.0 - f), mix(start.r, target.r, f),
            mix(start.z, target.z, f)};
}

inline bool handPath(int mode) {
    return mode == 3 || mode == 5 || mode == 6 || mode == 7;
}
} // namespace nl::avatar

// This implementation assumes Pose() and Walk() have already supplied the
// base pose for this frame. Reset the two independent thigh anchors before
// the next animation, including vehicle, swim and jump transitions.
#ifndef NL_POSTURE_TEST
void FNLRig::ReleasePosture() {
    if (!PostureAnchors && !StepAnchors)
        return;
    Offset(TEXT("thighL"), FVector::ZeroVector);
    Offset(TEXT("thighR"), FVector::ZeroVector);
    PostureAnchors = StepAnchors = false;
}

void FNLRig::Posture(int Mode, double Alpha, double Stride, double Travel, double Elapsed, double Time) {
    ReleasePosture();
    if (HandPart && RelaxedHand && PhotoHand) {
        auto* hand = (Mode == 6 && Alpha > 0.68) ? PhotoHand : RelaxedHand;
        if (HandPart->GetStaticMesh() != hand)
            HandPart->SetStaticMesh(hand);
    }
    if (!Root || Mode < 1 || Mode > 7 || Alpha <= 0.0)
        return;
    const auto pose = nl::avatar::solve(Mode, Alpha, Stride, Travel, Elapsed, Time, Asset == TEXT("female"));
    const auto position = [](nl::avatar::P p) {
        return FVector(p.f, p.r, p.z);
    };
    const auto rotate = [&](const TCHAR* id, nl::avatar::Angles a, double weight) {
        if (auto* limb = Bones.FindRef(id)) {
            const auto to = FRotator(FMath::RadiansToDegrees(a.pitch), FMath::RadiansToDegrees(a.yaw),
                                     FMath::RadiansToDegrees(a.roll))
                                .Quaternion();
            limb->SetRelativeRotation(FQuat::Slerp(limb->GetRelativeRotation().Quaternion(), to, weight));
        }
    };
    if (pose.legs > 0.0) {
        Offset(TEXT("torso"), position(pose.shift));
        PostureAnchors = true;
    }
    rotate(TEXT("torso"), pose.torso, pose.body);
    rotate(TEXT("head"), pose.head, pose.body);
    for (int n = 0; n < 2; ++n) {
        const auto& limb = pose.limbs[n];
        if (pose.legs > 0.0) {
            const auto* thigh = n ? TEXT("thighR") : TEXT("thighL");
            Offset(thigh, position(limb.shift));
            rotate(thigh, limb.thigh, pose.legs);
            rotate(n ? TEXT("shinR") : TEXT("shinL"), limb.shin, pose.legs);
            rotate(n ? TEXT("footR") : TEXT("footL"), limb.foot, pose.legs);
        }
        if (auto* foot = Bones.FindRef(n ? TEXT("footR") : TEXT("footL"))) {
            const auto local =
                foot->GetComponentTransform().GetRelativeTransform(Root->GetComponentTransform());
            const auto up = local.GetRotation().UnrotateVector(FVector::UpVector);
            const double dz =
                nl::avatar::footLift(up.X, up.Y, up.Z, local.GetTranslation().Z, Asset == TEXT("female"));
            if (dz > 0.001) {
                Offset(n ? TEXT("thighR") : TEXT("thighL"), position(limb.shift) + FVector(0.0, 0.0, dz));
                PostureAnchors = true;
            }
        }
        if (limb.arm <= 0.0)
            continue;
        auto* upper = Bones.FindRef(n ? TEXT("upperArmR") : TEXT("upperArmL"));
        auto* lower = Bones.FindRef(n ? TEXT("foreArmR") : TEXT("foreArmL"));
        if (!upper || !lower)
            continue;
        const auto fromUpper = upper->GetRelativeRotation().Quaternion(),
                   fromLower = lower->GetRelativeRotation().Quaternion();
        auto target = limb.hand;
        double weight = limb.arm;
        if (nl::avatar::handPath(Mode)) {
            const int side = n ? 1 : -1;
            const FVector palm = Asset == TEXT("female") ? FVector(7.04, 1.93 * side, -31.18)
                                                         : FVector(7.29, 1.51 * side, -33.3);
            const auto old = lower->GetComponentTransform()
                                 .GetRelativeTransform(Root->GetComponentTransform())
                                 .TransformPosition(palm);
            target = nl::avatar::reachPath({old.X, old.Y, old.Z}, target, Mode, limb.arm);
            weight = nl::ease(Alpha * 4.0);
        }
        Reach(n ? 1 : -1, position(target), position(limb.pole));
        upper->SetRelativeRotation(FQuat::Slerp(fromUpper, upper->GetRelativeRotation().Quaternion(), weight));
        lower->SetRelativeRotation(FQuat::Slerp(fromLower, lower->GetRelativeRotation().Quaternion(), weight));
    }
}
#endif
