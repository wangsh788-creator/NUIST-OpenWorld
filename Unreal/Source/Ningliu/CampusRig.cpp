#include "NingliuScene.h"
#include "RideMotion.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/Actor.h"

namespace {
FString ParentBone(const FString& Key) {
    if (Key == TEXT("wheelF"))
        return TEXT("steering");
    if (Key == TEXT("glasses") || Key == TEXT("hair"))
        return TEXT("head");
    if (Key == TEXT("bag") || Key == TEXT("upperArmR") || Key == TEXT("upperArmL") || Key == TEXT("head"))
        return TEXT("torso");
    if (Key.StartsWith(TEXT("foreArm")))
        return TEXT("upperArm") + Key.Right(1);
    if (Key.StartsWith(TEXT("shin")))
        return TEXT("thigh") + Key.Right(1);
    if (Key.StartsWith(TEXT("foot")))
        return TEXT("shin") + Key.Right(1);
    return FString();
}

USceneComponent* BoneRoot(AActor* Host, USceneComponent* Parent) {
    USceneComponent* C = NewObject<USceneComponent>(Host);
    C->SetupAttachment(Parent);
    C->RegisterComponent();
    return C;
}
}

FNLRig FNLScene::Rig(const FString& Name, bool bPaintable) {
    FNLRig R;
    R.Root = BoneRoot(Host, Host->GetRootComponent());
    R.Asset = Name;
    FNLModel& Model = Models.FindChecked(Name);
    for (const auto& Part : Model.Parts)
        R.Pivots.FindOrAdd(Part.Group) = Part.Pivot;
    TFunction<USceneComponent*(const FString&)> Ensure;
    Ensure = [&](const FString& Group) -> USceneComponent* {
        if (Group.IsEmpty())
            return R.Root;
        if (auto** Existing = R.Bones.Find(Group))
            return *Existing;
        const FString Parent = ParentBone(Group);
        USceneComponent* Anchor = BoneRoot(Host, Ensure(Parent));
        FVector Rest =
            R.Pivots.FindRef(Group) - (Parent.IsEmpty() ? FVector::ZeroVector : R.Pivots.FindRef(Parent));
        Anchor->SetRelativeLocation(Rest);
        R.Bones.Add(Group, Anchor);
        return Anchor;
    };
    for (const auto& Part : Model.Parts) {
        UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Host);
        C->SetupAttachment(Ensure(Part.Group));
        C->SetStaticMesh(Part.Mesh);
        if (Part.Group == TEXT("head") && Part.Kind == TEXT("features")) {
            R.Performance.Source = Model.Portrait;
            R.Performance.Original = C;
        }
        if (Part.Cabin)
            R.Glazing.Add(FNLRig::FGlazing{C, Part.Mesh, Part.Cabin});
        if (Part.PhotoHand) {
            R.HandPart = C;
            R.RelaxedHand = Part.Mesh;
            R.PhotoHand = Part.PhotoHand;
        }
        C->SetCanEverAffectNavigation(false);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetGenerateOverlapEvents(false);
        C->SetCastShadow(Part.Kind != TEXT("glass") && Part.Kind != TEXT("glow"));
        if (bPaintable && !Part.Paint.IsEmpty() && Part.Paint != TEXT("glass") && Part.Paint != TEXT("glow") &&
            Part.Paint != TEXT("metal")) {
            UMaterialInstanceDynamic*& A = R.Tints.FindOrAdd(Part.Paint);
            if (!A) {
                const bool skin = Part.Paint == TEXT("skin") && Model.Portrait && Model.Portrait->ready();
                A = Material(skin ? FString(TEXT("portraitskin")) : Part.Kind, true);
            }
            C->SetMaterial(0, A);
        }
        C->RegisterComponent();
    }
    if (Name == TEXT("male") || Name == TEXT("female"))
        Outfit(R, 0, 0, 0, 0, false);
    if (Name == TEXT("car"))
        R.Color(TEXT("coat"), Color(0x207c87));
    if (Name == TEXT("bus"))
        R.Color(TEXT("coat"), Color(0x247aba));
    if (Name == TEXT("bike"))
        R.Color(TEXT("coat"), Color(0x0aa7a8));
    return R;
}

void FNLRig::Show(bool v) {
    if (Root && Root->IsVisible() != v)
        Root->SetVisibility(v, true);
}

void FNLRig::Occupy(bool bDriver) {
    if (bOccupied == bDriver || !HasCabin())
        return;
    bOccupied = bDriver;
    for (const auto& Part : Glazing) {
        auto* Tint = Part.Component->GetMaterial(0);
        Part.Component->SetStaticMesh(bDriver ? Part.Driven : Part.Parked);
        Part.Component->SetMaterial(0, Tint);
    }
}

void FNLRig::Bone(const FString& Part, double Pitch, double Roll, double Yaw) {
    if (auto** A = Bones.Find(Part))
        (*A)->SetRelativeRotation(FRotator(FMath::RadiansToDegrees(Pitch), FMath::RadiansToDegrees(Yaw),
                                           FMath::RadiansToDegrees(Roll)));
}

void FNLRig::Offset(const FString& Part, const FVector& Delta) {
    if (auto** A = Bones.Find(Part))
        (*A)->SetRelativeLocation(Pivots.FindRef(Part) + Delta);
}

void FNLRig::TogglePart(const FString& Part, bool V) {
    if (auto** A = Bones.Find(Part)) {
        // Unreal propagates visibility down on a change, but a child can
        // still be made visible independently of its hidden parent. Do not
        // unhide a bag, glasses, or cab when changing looks in first person.
        const bool visible = V && Root && Root->IsVisible();
        if ((*A)->IsVisible() != visible)
            (*A)->SetVisibility(visible, true);
        const FVector size = V ? FVector::OneVector : FVector(0.00001);
        if (!(*A)->GetRelativeScale3D().Equals(size, 1.0e-6))
            (*A)->SetRelativeScale3D(size);
    }
}

void FNLRig::Pose(const nl::Pose& At, double Pitch, double Roll, double Lift) {
    if (Root)
        Root->SetWorldLocationAndRotation(FNLScene::World(At, Lift), FRotator(FMath::RadiansToDegrees(Pitch),
                                                                              FMath::RadiansToDegrees(At.ang),
                                                                              FMath::RadiansToDegrees(Roll)));
}

void FNLRig::Color(const FString& Paint, const FLinearColor& Tint) {
    if (auto** M = Tints.Find(Paint))
        (*M)->SetVectorParameterValue(TEXT("Tint"), Tint);
}

void FNLScene::Outfit(FNLRig& Who, int Jacket, int Pants, int Hair, int Bag, bool Glasses) {
    const uint32 coats[] = {0x204970, 0xb45a43, 0xb8cbbd, 0xf0cf84, 0xd1d6dd, 0x3a414c, 0x45778a, 0x866786};
    const uint32 jeans[] = {0x303d50, 0x777570, 0x27302f, 0xb29a7b};
    const uint32 locks[] = {0x231e22, 0x49332d, 0x24303c, 0x654635};
    const uint32 packs[] = {0xba663c, 0x425541, 0x202d42, 0xd9b86e, 0x545975};
    Who.Color(TEXT("jacket"), Color(coats[Jacket % 8]));
    Who.Color(TEXT("pants"), Color(jeans[Pants % 4]));
    Who.Color(TEXT("hair"), Color(locks[Hair % 4]));
    Who.Color(TEXT("bag"), Color(packs[Bag % 5]));
    Who.Color(TEXT("skin"), Color(0xdca680));
    Who.Color(TEXT("shoes"), Color(0xf4f3ee));
    Who.TogglePart(TEXT("glasses"), Glasses);
    Who.TogglePart(TEXT("bag"), Bag < 5);
}

void FNLScene::Dress(FNLRig& Who, int Variant) {
    if (Variant == Who.Variant)
        return;
    Who.Variant = Variant;
    Outfit(Who, Variant % 8, (Variant * 3 + 2) % 4, (Variant / 3) % 3, (Variant + 1) % 6, (Variant % 4) == 3);
}

void FNLRig::Walk(double Step, double Speed, double Time, bool bSwim, bool bSeat, bool bJump) {
    double weight = nl::clamp(Speed / 0.92, 0.0, 1.0), sprint = nl::ease((Speed - 3.0) / 3.3);
    const double sway = std::cos(Step) * weight;
    const double bounce = bSeat ? 0 : (-0.014 + 0.021 * std::abs(std::sin(Step))) * weight;
    Bone(TEXT("torso"), bSeat ? -0.087 : -0.022 - weight * (0.043 + 0.135 * sprint), sway * 0.039,
         sway * 0.092);
    Bone(TEXT("head"), 0.027 + 0.042 * sprint + 0.017 * std::sin(Time * 2.72), -0.017 * sway,
         -0.055 * sway + 0.097 * std::sin(Time * 0.93) * (1 - weight));
    Offset(TEXT("torso"), FVector(0, 0, bounce * 100 + 0.36 * std::sin(Time * 2.4)));
    for (int i : {-1, 1}) {
        bool L = i < 0;
        double a = Step + (L ? 0.0 : nl::halfTurn);
        double k = std::sin(a), s = std::cos(a), reach = nl::mix(0.54, 0.87, sprint);
        double hip = k * reach * weight,
               knee = -(0.08 + 0.47 * std::max(0.0, -s) + sprint * (0.44 + 0.88 * std::max(0.0, -s))) * weight;
        double ankle = -(hip + knee) * (0.73 - 0.27 * sprint) + 0.078 * k;
        double shoulder = -k * weight * nl::mix(0.53, 0.96, sprint) + 0.023 * std::sin(Time * 2.4);
        double fore = 0.115 + weight * (0.27 + 0.85 * sprint + 0.13 * s);
        if (bJump) {
            hip = 0.46 + 0.32 * i;
            knee = -0.65 + i * 0.16;
            ankle = -0.05;
            shoulder = 0.35 * i;
            fore = 0.44;
        }

        if (bSeat) {
            hip = 1.25;
            knee = -1.52;
            ankle = 0.16;
            shoulder = 0.92;
            fore = 0.46;
        }
        Bone(L ? TEXT("thighL") : TEXT("thighR"), hip, bSeat ? -0.095 * i : -0.008 * i);
        Bone(L ? TEXT("shinL") : TEXT("shinR"), knee);
        Bone(L ? TEXT("footL") : TEXT("footR"), ankle);
        Bone(L ? TEXT("upperArmL") : TEXT("upperArmR"), shoulder, -0.064 * i);
        Bone(L ? TEXT("foreArmL") : TEXT("foreArmR"), fore);
    }
}

// Two-link reach in the avatar root's forward/right/up frame (centimetres).
// The palm offset comes from the relaxed hand in wardrobe.py.
void FNLRig::Reach(int Side, FVector Target, FVector Pole) {
    USceneComponent* Upper = Bones.FindRef(Side < 0 ? TEXT("upperArmL") : TEXT("upperArmR"));
    USceneComponent* Fore = Bones.FindRef(Side < 0 ? TEXT("foreArmL") : TEXT("foreArmR"));
    if (!Upper || !Fore || !Root)
        return;
    const bool female = Asset == TEXT("female");
    const FVector Palm = female ? FVector(7.04, 1.93 * Side, -31.18) : FVector(7.29, 1.51 * Side, -33.3);
    const FTransform Parent =
        Upper->GetAttachParent()->GetComponentTransform().GetRelativeTransform(Root->GetComponentTransform());
    const FVector Shoulder = Parent.TransformPosition(Upper->GetRelativeLocation());
    const FVector Segment = Fore->GetRelativeLocation();
    const double A = Segment.Size(), B = Palm.Size();
    const FVector Dir = (Target - Shoulder).GetSafeNormal();
    const double D = FMath::Clamp((Target - Shoulder).Size(), FMath::Abs(A - B) + 0.04, A + B - 0.025);
    const double U = (A * A + D * D - B * B) / (2.0 * D);
    const double H = FMath::Sqrt(FMath::Max(0.0, A * A - U * U));
    const FVector Elbow = Dir * U + (Pole - Dir * FVector::DotProduct(Pole, Dir)).GetSafeNormal() * H;
    const FQuat UpperAim = FQuat::FindBetweenNormals(Segment.GetSafeNormal(), Elbow.GetSafeNormal());
    const FVector LowerAim = UpperAim.UnrotateVector(Dir * D - Elbow);
    Upper->SetRelativeRotation(Parent.GetRotation().Inverse() * UpperAim);
    Fore->SetRelativeRotation(FQuat::FindBetweenNormals(Palm.GetSafeNormal(), LowerAim.GetSafeNormal()));
}

void FNLRig::Wheels(double Spin, double Steering, bool bBrake, bool bLights, const nl::ride::Axles* Drive) {
    // The tilted steering axis runs through the front hub. Fork, controls,
    // basket and brake turn together. Wheel spin is relative to the fork.
    if (auto** Bar = Bones.Find(TEXT("steering"))) {
        const FVector Axis =
            (Pivots.FindRef(TEXT("steering")) - Pivots.FindRef(TEXT("wheelF"))).GetSafeNormal();
        (*Bar)->SetRelativeRotation(FQuat(Axis, Steering));
    }
    for (auto& Pair : Bones)
        if (Pair.Key.StartsWith(TEXT("wheel"))) {
            if (Pair.Key.Len() != 7) {
                Bone(Pair.Key, -Spin);
                continue;
            }
            const bool front = Pair.Key[5] == 'F', right = Pair.Key[6] == 'R';
            const bool bus = Asset == TEXT("bus") || Asset == TEXT("eastLoop");
            const double yaw = front ? nl::ride::lock(bus, Steering, right ? 1 : -1) : 0.0;
            const double phase = Spin + (Drive ? Drive->extra[front ? 0 : 1][right ? 1 : 0] : 0.0);
            Bone(Pair.Key, -phase, 0.0, yaw);
        }
    if (auto** A = Tints.Find(TEXT("headlight")))
        (*A)->SetScalarParameterValue(TEXT("Emit"), bLights ? 5.0f : 0.14f);
    if (auto** A = Tints.Find(TEXT("brake")))
        (*A)->SetScalarParameterValue(TEXT("Emit"), bBrake ? 5.0f : bLights ? 1.15f : 0.05f);
    if (auto** A = Tints.Find(TEXT("reverse")))
        (*A)->SetScalarParameterValue(TEXT("Emit"), Drive && Drive->reverse ? 5.4f : 0.025f);
}

void FNLRig::Doors(double Open, bool bCab) {
    TogglePart(TEXT("cab"), bCab);
    Offset(TEXT("doorRF"), FVector(70.5 * Open, 5.9 * nl::ease(Open * 4), 0));
    Offset(TEXT("doorRB"), FVector(-70.5 * Open, 5.9 * nl::ease(Open * 4), 0));
}

// Sculling while stationary, a coordinated breaststroke in motion.
// The anatomical reference is the water surface and the base of the neck.
void FNLRig::Swim(const nl::Pose& At, double Step, double Speed, double Time) {
    static constexpr double Stroke[][7] = {
        {0, -0.22, 0.019, 1, -0.27, -0.044, 1},         {0.12, 0.08, 0.013, 1, -0.10, -0.045, 1},
        {0.27, 0.77, 0.04, 0.67, 0.44, -0.10, 0.93},    {0.38, 1.0, -0.055, 0.22, -0.01, -0.33, 0.85},
        {0.47, 0.98, -0.18, -0.24, -0.63, -0.39, 0.69}, {0.57, 0.71, -0.47, -0.46, -0.80, -0.04, 0.64},
        {0.67, 0.19, -0.56, 0.54, -0.56, 0.29, 0.85},   {0.78, -0.16, -0.10, 0.96, -0.32, 0.13, 0.96},
        {0.89, -0.22, 0.019, 1, -0.27, -0.044, 1},      {1, -0.22, 0.019, 1, -0.27, -0.044, 1}};
    const double m = nl::ease((Speed - 0.12) / 1.83);
    const double phase = std::fmod(Step / nl::tau + 2.0, 1.0);
    auto pulse = [&](double a, double b, double c) {
        return nl::ease((phase - a) / (b - a)) * (1.0 - nl::ease((phase - b) / (c - b)));
    };
    const double breath = pulse(0.19, 0.50, 0.75), kick = pulse(0.40, 0.63, 0.87),
                 spread = pulse(0.49, 0.72, 0.93);
    const double tilt = nl::mix(0.22 + 0.043 * std::cos(Time * 2.34), 1.403 - 0.288 * breath, m);
    const bool F = Asset == TEXT("female");
    const double neck = F ? 0.555 : 0.592, hip = F ? 0.85829 : 0.916;
    const double neckLine =
        nl::mix(0.109 + 0.011 * std::sin(2.4 * Time), -0.005 + 0.119 * breath + 0.011 * std::cos(Step), m);
    nl::Pose RootAt = At;
    RootAt.h = -0.41 + nl::clamp((At.h + 1.31) * 0.28, 0.0, 0.14) + neckLine - hip - neck * std::cos(tilt);
    Pose(RootAt);
    Offset(TEXT("torso"), FVector::ZeroVector);
    Bone(TEXT("torso"), -tilt, 0.026 * std::sin(Step) * m);
    Bone(TEXT("head"), tilt - nl::mix(0.03, 0.48 - 0.36 * breath, m), 0.0,
         -0.07 * std::sin(Time * 1.7) * (1.0 - m));
    auto* Torso = Bones.FindRef(TEXT("torso"));
    if (!Torso)
        return;
    int j = 1;
    while (j < 9 && phase > Stroke[j][0])
        ++j;
    double frac = nl::ease((phase - Stroke[j - 1][0]) / (Stroke[j][0] - Stroke[j - 1][0]));
    auto part = [&](int k) {
        return nl::mix(Stroke[j - 1][k], Stroke[j][k], frac);
    };
    for (int side : {-1, 1}) {
        const bool L = side < 0;
        auto* U = Bones.FindRef(L ? TEXT("upperArmL") : TEXT("upperArmR"));
        auto* Lower = Bones.FindRef(L ? TEXT("foreArmL") : TEXT("foreArmR"));
        if (!U || !Lower)
            continue;
        const double scull = Time * 3.14 + side * 0.18, sweep = std::cos(scull), up = std::sin(scull);
        const FVector arm(nl::mix(0.32 - 0.34 * sweep, part(3), m),
                          side * nl::mix(0.84 + 0.12 * sweep, part(1), m),
                          nl::mix(-0.026 + 0.11 * up, part(2), m));
        const FVector fore(nl::mix(0.82, part(6), m), side * nl::mix(0.065 + 0.59 * sweep, part(4), m),
                           nl::mix(0.054 - 0.107 * up, part(5), m));
        const FQuat upper =
            FQuat::FindBetweenNormals(Lower->GetRelativeLocation().GetSafeNormal(), arm.GetSafeNormal());
        const FQuat wrist =
            FQuat::FindBetweenNormals(FVector(0.155, 0.024 * side, -1.0).GetSafeNormal(), fore.GetSafeNormal());
        U->SetRelativeRotation(Torso->GetRelativeTransform().GetRotation().Inverse() * upper);
        Lower->SetRelativeRotation(upper.Inverse() * wrist);
        const double cycle = Time * 3.53 + side * nl::tau * 0.25;
        Bone(L ? TEXT("thighL") : TEXT("thighR"),
             nl::mix(0.21 + 0.32 * std::sin(cycle), -1.448 + 0.72 * kick, m),
             -side * nl::mix(0.22 + 0.07 * std::cos(cycle), 0.04 + 0.45 * spread, m));
        Bone(L ? TEXT("shinL") : TEXT("shinR"),
             nl::mix(-0.69 - 0.37 * std::cos(cycle), -0.065 - 1.38 * kick, m));
        Bone(L ? TEXT("footL") : TEXT("footR"), nl::mix(-0.11, -0.56 + 0.49 * kick, m), 0.0,
             side * 0.53 * spread * m);
    }
}

#include "AvatarPose.inl"
#include "CampusPerformance.inl"
#include "VaultRig.inl"
