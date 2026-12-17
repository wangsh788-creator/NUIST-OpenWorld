// Include once at the end of CampusAssets.cpp to reuse MakeMesh and SetupComponent.
#include "CampusCarry.h"
#include "CampusItemDesign.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"

void FNLCarry::Hide() {
    if (Root && Root->IsVisible())
        Root->SetVisibility(false, true);
}

void FNLCarry::Prepare(FNLScene& Scene, int Item, bool Stowed) {
    const int index = Item == 4 && Stowed ? 8 : Item - 1;
    if (Display == index && Root)
        return;
    if (!Root) {
        Root = NewObject<USceneComponent>(Scene.Host);
        Root->SetupAttachment(Scene.Host->GetRootComponent());
        Root->RegisterComponent();
        Shine = Scene.Material(TEXT("light"), true);
        for (int slot = 0; slot < 4; ++slot) {
            auto* part = NewObject<UStaticMeshComponent>(Scene.Host);
            SetupComponent(part, Root);
            part->SetCastShadow(slot != 2);
            part->SetCullDistance(5200.0f);
            part->RegisterComponent();
            Parts[slot] = part;
        }
    }
    auto& shape = Shapes[index];
    if (!shape.Pieces[0]) {
        nl::itemart::Model design;
        design.build(Item, Stowed);
        const nl::itemart::Mesh* data[] = {&design.body, &design.trim, &design.light, &design.mobile};
        auto* solid = Scene.Material(TEXT("solid"));
        UMaterialInterface* finishes[] = {solid, Scene.Material(TEXT("metal")), Shine, solid};
        for (int k = 0; k < 4; ++k) {
            const auto& model = *data[k];
            if (model.index.empty())
                continue;
            FBuffer temp;
            temp.XYZ = model.xyz.data();
            temp.N = model.norm.data();
            temp.UV = model.uv.data();
            temp.RGBA = model.color.data();
            temp.Index = model.index.data();
            temp.Count = int(model.count());
            temp.NumIndices = int(model.index.size());
            shape.Pieces[k] = MakeMesh(Scene, temp, finishes[k]);
        }
        shape.MobilePivot = FVector(design.pivot.y, design.pivot.x, design.pivot.z);
    }
    for (int slot = 0; slot < 4; ++slot)
        Parts[slot]->SetStaticMesh(shape.Pieces[slot]);
    Parts[3]->SetRelativeLocation(shape.MobilePivot);
    Display = index;
}

void FNLCarry::Update(FNLScene& Scene, FNLRig& Actor, int Item, int Mode, double Stride, double Speed,
                      double Seconds, bool Pack, bool First) {
    if (!Scene.Host || !Actor.Root || !Actor.Root->IsVisible() || !nl::carry::enabled(Item, Mode, First)) {
        Hide();
        return;
    }
    const bool back = Mode == 2;
    auto* bone = Actor.Bones.FindRef(back ? TEXT("torso") : TEXT("foreArmR"));
    if (!bone) {
        Hide();
        return;
    }
    Prepare(Scene, Item, back);
    const bool female = Actor.Asset == TEXT("female");
    const auto mount = nl::carry::placement(Item, Mode, female, Pack, First, Stride, Speed, Seconds,
                                            Wheel.tick(Seconds, Speed));
    const FVector target(mount.forward, mount.right, mount.up);
    if (!back) {
        // Reuse the rig's two-link IK. Read the actual palm after the
        // solver, including reach clamping, the gait and torso lean.
        Actor.Reach(1, target, FVector(-0.43, 0.66, -1.0));
    }
    const auto& anchor = bone->GetComponentTransform();
    const FVector palm = female ? FVector(7.04, 1.93, -31.18) : FVector(7.29, 1.51, -33.3);
    const FVector location = anchor.TransformPosition(back ? target : palm);
    const FQuat basis = back ? anchor.GetRotation() : Actor.Root->GetComponentQuat();
    const auto rotation = basis * FRotator(mount.pitch, mount.yaw, mount.roll).Quaternion();
    Root->SetWorldTransform(FTransform(rotation, location, FVector(mount.scale)));
    if (Shapes[Display].Pieces[3]) {
        const FRotator motion(mount.mobilePitch, 0.0, mount.mobileRoll);
        if (mount.worldHanging)
            Parts[3]->SetWorldRotation(Actor.Root->GetComponentQuat() * motion.Quaternion());
        else
            Parts[3]->SetRelativeRotation(motion);
    }
    if (Shapes[Display].Pieces[2]) {
        const double pulse = 0.91 + 0.09 * std::sin(Seconds * 2.17);
        Shine->SetScalarParameterValue(TEXT("Emit"),
                                       float((Item == 1 ? 2.33 : 1.05) * pulse * (1.14 - 0.29 * Scene.Solar)));
    }
    if (!Root->IsVisible())
        Root->SetVisibility(true, true);
}
