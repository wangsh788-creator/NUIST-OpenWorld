// Include after CampusPerformance.inl in CampusRig.cpp.
#include "VaultPose.h"

void FNLRig::Vault(const nl::TraversalState& motion, const nl::Pose& at, double stride, double speed,
                   double seconds) {
    if (!Root || !motion.visual())
        return;
    ReleasePosture();
    Pose(nl::vaultpose::basis(motion, at));
    const bool female = Asset == TEXT("female");
    const auto frame = nl::vaultpose::solve(motion, at, stride, female);
    const double going = nl::vaultpose::gait(motion, speed);
    Performance.Steps(*this, at, nullptr, stride, going, seconds, 1);
    if (frame.weight <= 0.0)
        return;
    auto point = [](nl::vaultpose::Point p) {
        return FVector(p.f, p.r, p.z);
    };
    auto offset = [&](const TCHAR* id) {
        if (auto* bone = Bones.FindRef(id)) {
            const auto previous = bone->GetRelativeLocation() - Pivots.FindRef(id);
            Offset(id, FMath::Lerp(previous, point(frame.shift), frame.weight));
        }
    };
    auto rotate = [&](const TCHAR* id, nl::vaultpose::Angles a) {
        if (auto* bone = Bones.FindRef(id)) {
            const auto to = FRotator(FMath::RadiansToDegrees(a.pitch), FMath::RadiansToDegrees(a.yaw),
                                     FMath::RadiansToDegrees(a.roll))
                                .Quaternion();
            bone->SetRelativeRotation(FQuat::Slerp(bone->GetRelativeRotation().Quaternion(), to, frame.weight));
        }
    };
    offset(TEXT("torso"));
    rotate(TEXT("torso"), frame.torso);
    rotate(TEXT("head"), frame.head);
    for (int n = 0; n < 2; ++n) {
        const auto& leg = frame.side[n];
        const auto* thigh = n ? TEXT("thighR") : TEXT("thighL");
        offset(thigh);
        rotate(thigh, {leg.upper, leg.lean, 0.0});
        rotate(n ? TEXT("shinR") : TEXT("shinL"), {leg.knee, 0.0, 0.0});
        rotate(n ? TEXT("footR") : TEXT("footL"), {leg.ankle, 0.0, 0.0});
        // Spherical blending between the folded knee and a running step can
        // briefly extend a shoe below its supporting plane. Resolve the same
        // authored sole used for crouch/prone recovery, never the actor root.
        if (motion.cushion > 0.0 || motion.armed || motion.withdraw > 0.0)
            if (auto* foot = Bones.FindRef(n ? TEXT("footR") : TEXT("footL"))) {
                const auto local =
                    foot->GetComponentTransform().GetRelativeTransform(Root->GetComponentTransform());
                const auto up = local.GetRotation().UnrotateVector(FVector::UpVector);
                const double lift = nl::avatar::footLift(up.X, up.Y, up.Z, local.GetTranslation().Z, female);
                if (lift > 0.001)
                    if (auto* joint = Bones.FindRef(thigh))
                        Offset(thigh,
                               joint->GetRelativeLocation() - Pivots.FindRef(thigh) + FVector(0.0, 0.0, lift));
            }
        auto* upper = Bones.FindRef(n ? TEXT("upperArmR") : TEXT("upperArmL"));
        auto* lower = Bones.FindRef(n ? TEXT("foreArmR") : TEXT("foreArmL"));
        if (!upper || !lower)
            continue;
        const auto a = upper->GetRelativeRotation().Quaternion(), b = lower->GetRelativeRotation().Quaternion();
        Reach(n ? 1 : -1, point(leg.hand), point(leg.pole));
        upper->SetRelativeRotation(FQuat::Slerp(a, upper->GetRelativeRotation().Quaternion(), frame.hands));
        lower->SetRelativeRotation(FQuat::Slerp(b, lower->GetRelativeRotation().Quaternion(), frame.hands));
    }
}
