// Include once in CampusRig.cpp, directly below AvatarPose.inl.
#include "CampusFootwork.h"
#include "Camera/CameraActor.h"
#include "ProceduralMeshComponent.h"

struct FNLFaceFrame {
    UProceduralMeshComponent* Detail = nullptr;
    nl::portrait::Animator Animator;
    nl::portrait::Mesh Shape;
    TArray<FVector> Positions, Normals;
    TArray<FColor> Colors;

    void Publish(FNLScene& Scene, USceneComponent* Head, const nl::portrait::Portrait& Source) {
        Source.animate(Animator.current, Shape);
        const int32 count = int32(Shape.xyz.size() / 3);
        Positions.SetNumUninitialized(count);
        Normals.SetNumUninitialized(count);
        Colors.SetNumUninitialized(count);
        for (int32 i = 0; i < count; ++i) {
            const float* p = Shape.xyz.data() + i * 3;
            const float* n = Shape.norm.data() + i * 3;
            const uint8* c = Shape.rgba.data() + i * 4;
            Positions[i] = FVector(-p[2] * 100.0, p[0] * 100.0, p[1] * 100.0);
            Normals[i] = FVector(-n[2], n[0], n[1]).GetSafeNormal();
            Colors[i] = FLinearColor::FromSRGBColor(FColor(c[0], c[1], c[2], 255)).ToFColor(false);
        }
        const TArray<FVector2D> uv;
        const TArray<FProcMeshTangent> tangent;
        if (!Detail) {
            TArray<int32> triangles;
            triangles.Reserve(int32(Source.triangles.size()));
            for (const uint32 id : Source.triangles)
                triangles.Add(int32(id));
            Detail = NewObject<UProceduralMeshComponent>(Scene.Host);
            Detail->SetupAttachment(Head);
            Detail->SetCanEverAffectNavigation(false);
            Detail->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Detail->SetGenerateOverlapEvents(false);
            Detail->SetCastShadow(false);
            Detail->SetMaterial(0, Scene.Material(TEXT("features")));
            Detail->CreateMeshSection(0, Positions, triangles, Normals, uv, Colors, tangent, false);
            Detail->RegisterComponent();
        } else
            Detail->UpdateMeshSection(0, Positions, Normals, uv, Colors, tangent);
    }
};

void FNLPerformance::Face(FNLRig& Rig, FNLScene& Scene, nl::portrait::Cue Cue, FVector Target,
                          double Interest) {
    if (!Source || !Source->ready() || !Original || !Rig.Root)
        return;
    auto* head = Rig.Bones.FindRef(TEXT("head"));
    const bool visible = head && Rig.Root->IsVisible() && head->IsVisible() && !Rig.bArmsOnly;
    const bool live = Frame && Frame->Detail && Frame->Detail->IsVisible();
    bool draw = false;
    if (visible && Scene.Camera) {
        const auto& pose = head->GetComponentTransform();
        const auto eye = Rig.Asset == TEXT("female") ? FVector(8.6, 0.0, 10.55) : FVector(8.9, 0.0, 11.25);
        const auto lens = pose.InverseTransformPosition(Scene.Camera->GetActorLocation()) - eye;
        const double metres = lens.Size() * 0.01;
        // Prefer a static neutral mesh when distant or looking at the back
        // of a head. Hysteresis keeps the transition stable on an orbit.
        if (metres < (live ? 17.0 : 14.0) && lens.X > (live ? -35.0 : -18.0) * metres) {
            if (!Frame)
                Frame = MakeShared<FNLFaceFrame>();
            const auto delta = pose.InverseTransformPosition(Target) - eye;
            nl::portrait::attend(Cue, delta.X, delta.Y, delta.Z, Interest);
            if (Frame->Animator.next(Cue, metres, !live))
                Frame->Publish(Scene, head, *Source);
            draw = Frame->Detail != nullptr;
        }
    }
    // Show() and outfit changes can propagate visibility back down the tree.
    // Reconcile both children even on a paused frame with no mesh upload.
    const bool neutral = visible && !draw;
    if (Original->IsVisible() != neutral)
        Original->SetVisibility(neutral);
    if (Frame && Frame->Detail && Frame->Detail->IsVisible() != draw)
        Frame->Detail->SetVisibility(draw);
}

void FNLPerformance::Steps(FNLRig& Rig, const nl::Pose& At, const nl::City* City, double Phase, double Speed,
                           double Seconds, int Actor, double Stride) {
    const bool female = Rig.Asset == TEXT("female");
    const nl::footwork::Request request{Phase, Speed, Seconds, Stride, Actor, female};
    auto step = nl::footwork::targets(request);
    if (City) {
        nl::footwork::conform(step, At, female,
                              [&](nl::V p, double h, double climb) { return City->ground(p, h, climb); });
        if (!Ground)
            Ground = MakeShared<nl::footwork::Cushion>();
        Ground->smooth(step, At, Seconds);
    } else if (Ground)
        Ground->stamp = -1.0;
    const auto body = nl::footwork::solve(request, step);
    const auto offset = FVector(body.forward, body.right, body.drop);
    Rig.StepAnchors = true;
    Rig.Offset(TEXT("torso"), offset);
    Rig.Bone(TEXT("torso"), body.pitch, body.roll, body.yaw);
    Rig.Bone(TEXT("head"), body.nod, body.tilt, body.look);
    const auto pitch = [](double p) {
        return FRotator(FMath::RadiansToDegrees(p), 0.0, 0.0).Quaternion();
    };
    for (int n = 0; n < 2; ++n) {
        const auto& leg = body.limb[n];
        const auto* thigh = n ? TEXT("thighR") : TEXT("thighL");
        const auto* foot = n ? TEXT("footR") : TEXT("footL");
        Rig.Offset(thigh, offset);
        const auto lean = FRotator(0.0, 0.0, FMath::RadiansToDegrees(leg.lean)).Quaternion();
        const auto upper = lean * pitch(leg.thigh);
        if (auto* part = Rig.Bones.FindRef(thigh))
            part->SetRelativeRotation(upper);
        Rig.Bone(n ? TEXT("shinR") : TEXT("shinL"), leg.knee);
        if (auto* part = Rig.Bones.FindRef(foot))
            part->SetRelativeRotation((upper * pitch(leg.knee)).Inverse() *
                                      pitch(leg.thigh + leg.knee + leg.ankle));
        Rig.Bone(n ? TEXT("upperArmR") : TEXT("upperArmL"), leg.shoulder, leg.spread);
        Rig.Bone(n ? TEXT("foreArmR") : TEXT("foreArmL"), leg.fore);
    }
}
