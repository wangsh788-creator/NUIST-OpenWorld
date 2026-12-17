// Include once at the end of CampusAssets.cpp, after AccessMeshes.inl.
// MakeMesh and SetupComponent are in this translation unit.
#include "CampusBusLook.h"

namespace {
UStaticMesh* LoopMesh(FNLScene& S, const nl::busart::Mesh& Data, UMaterialInterface* Material) {
    FBuffer Buffer;
    Buffer.XYZ = Data.xyz.data();
    Buffer.N = Data.norm.data();
    Buffer.UV = Data.uv.data();
    Buffer.RGBA = Data.color.data();
    Buffer.Index = Data.index.data();
    Buffer.Count = int(Data.count());
    Buffer.NumIndices = int(Data.index.size());
    return MakeMesh(S, Buffer, Material);
}

USceneComponent* LoopNode(FNLScene& S, USceneComponent* Parent, const FVector& Position = FVector::ZeroVector) {
    auto* Node = NewObject<USceneComponent>(S.Host);
    Node->SetupAttachment(Parent);
    Node->SetRelativeLocation(Position);
    Node->RegisterComponent();
    return Node;
}

UStaticMeshComponent* LoopPart(FNLScene& S, USceneComponent* Parent, UStaticMesh* Mesh, bool Shadow = true,
                               int32 Distance = 18000, const FTransform& Local = FTransform::Identity) {
    auto* Part = NewObject<UStaticMeshComponent>(S.Host);
    SetupComponent(Part, Parent);
    Part->SetStaticMesh(Mesh);
    Part->SetRelativeTransform(Local);
    Part->SetCullDistance(float(Distance));
    Part->SetCastShadow(Shadow);
    Part->RegisterComponent();
    return Part;
}

void LoopInstances(FNLScene& S, USceneComponent* Parent, UStaticMesh* Mesh, const TArray<FTransform>& Places,
                   int32 EndDistance, bool Shadow) {
    if (Places.IsEmpty())
        return;
    auto* Row = NewObject<UInstancedStaticMeshComponent>(S.Host);
    SetupComponent(Row, Parent);
    Row->SetStaticMesh(Mesh);
    Row->SetCastShadow(Shadow);
    Row->SetCullDistances(int32(0.88 * EndDistance), EndDistance);
    Row->AddInstances(Places, false, false, false);
    Row->RegisterComponent();
}

FTransform LoopPlacement(const nl::Pose& At) {
    return FTransform(FRotator(0.0, FMath::RadiansToDegrees(At.ang), 0.0), FNLScene::World(At));
}
}

bool FNLCampusBusLook::Build(FNLScene& Scene, const nl::City& City, const nl::CampusBus& Line,
                             const nl::Run* Traffic) {
    if (Coach.Root || !Scene.Host || !Line.ready() || Line.stops.size() != Sites.size())
        return false;
    for (int i = 0; i < 6; ++i)
        Sites[i] = nl::busart::locate(City, Line.stops[i], i, Traffic);
    nl::busart::Coach Model;
    Model.build();
    nl::busart::Shelter Stop;
    Stop.build(Line);
    auto* Solid = Scene.Material(TEXT("solid"));
    auto* Coat = Scene.Material(TEXT("coat"));
    auto* Metal = Scene.Material(TEXT("metal"));
    Windows = Scene.Material(TEXT("glass"), true);
    Windows->SetScalarParameterValue(TEXT("Alpha"), 0.305f);
    Head = Scene.Material(TEXT("headlight"), true);
    Tail = Scene.Material(TEXT("brake"), true);
    Cabin = Scene.Material(TEXT("light"), true);
    Signs = Scene.Material(TEXT("light"), true);
    Shelters = Scene.Material(TEXT("light"), true);
    Coach.Root = LoopNode(Scene, Scene.Host->GetRootComponent());
    Coach.Asset = TEXT("eastLoop");
    auto MakeBone = [&](const TCHAR* Label, const FVector& Pivot) {
        auto* Node = LoopNode(Scene, Coach.Root, Pivot);
        Coach.Bones.Add(Label, Node);
        Coach.Pivots.Add(Label, Pivot);
        return Node;
    };
    LoopPart(Scene, Coach.Root, LoopMesh(Scene, Model.shell, Coat), true, 29000);
    LoopPart(Scene, Coach.Root, LoopMesh(Scene, Model.trim, Metal), true, 21000);
    LoopPart(Scene, Coach.Root, LoopMesh(Scene, Model.glass, Windows), false, 23000);
    LoopPart(Scene, Coach.Root, LoopMesh(Scene, Model.cabin, Solid), true, 10000);
    LoopPart(Scene, Coach.Root, LoopMesh(Scene, Model.lighting, Cabin), false, 13000);
    LoopPart(Scene, Coach.Root, LoopMesh(Scene, Model.ticker, Signs), false, 17000);
    LoopPart(Scene, Coach.Root, LoopMesh(Scene, Model.head, Head), false, 27000);
    LoopPart(Scene, Coach.Root, LoopMesh(Scene, Model.tail, Tail), false, 24000);
    auto* Wheel = LoopMesh(Scene, Model.wheel, Solid);
    for (int Side = 0; Side < 2; ++Side) {
        const double X = Side ? 1.0 : -1.0;
        auto* Front = MakeBone(Side ? TEXT("wheelFR") : TEXT("wheelFL"), FVector(178.2, X * 85.2, 34.1));
        auto* Rear = MakeBone(Side ? TEXT("wheelBR") : TEXT("wheelBL"), FVector(-170.5, X * 85.2, 34.1));
        LoopPart(Scene, Front, Wheel, true, 22500);
        LoopPart(Scene, Rear, Wheel, true, 22500);
        auto* Door = MakeBone(Side ? TEXT("doorRF") : TEXT("doorRB"), FVector(63.6 + X * 25.4, 97.0, 125.5));
        LoopPart(Scene, Door, LoopMesh(Scene, Model.door[Side], Coat));
        LoopPart(Scene, Door, LoopMesh(Scene, Model.panes[Side], Windows), false);
        Turn[Side] = Scene.Material(TEXT("light"), true);
        LoopPart(Scene, Coach.Root, LoopMesh(Scene, Model.signal[Side], Turn[Side]), false, 18000);
    }
    for (int i = 0; i < 6; ++i)
        Names[i] = LoopMesh(Scene, Model.arrivals[i], Signs);
    Destination = LoopPart(Scene, Coach.Root, Names[0], false, 4600);
    if (Scene.Models.Contains(TEXT("male"))) {
        Driver = Scene.Rig(TEXT("male"));
        Driver.Root->AttachToComponent(Coach.Root, FAttachmentTransformRules::KeepRelativeTransform);
        const double Hip = Driver.Pivots.FindRef(TEXT("thighL")).Z;
        const double Z = 100.0 - (Hip > 60.0 ? Hip : 91.0);
        Driver.Root->SetRelativeLocation(FVector(169.0, -43.7, Z));
        Scene.Outfit(Driver, 6, 1, 0, 5, false);
        Driver.Walk(0.0, 0.0, 0.0, false, true);
        for (int Side : {-1, 1})
            Driver.Reach(Side, FVector(37.0, 15.9 * Side, 116.0 - Z), FVector(12.0, 37.0 * Side, 102.0 - Z));
        TArray<USceneComponent*> Children;
        Driver.Root->GetChildrenComponents(true, Children);
        for (auto* Child : Children)
            if (auto* Part = Cast<UStaticMeshComponent>(Child))
                Part->SetCullDistance(6800.0f);
    }
    Street = LoopNode(Scene, Scene.Host->GetRootComponent());
    TArray<FTransform> Locations, Pads;
    for (int i = 0; i < 6; ++i) {
        Pads.Add(LoopPlacement(Line.stops[i].curb));
        if (Sites[i].stop < 0)
            continue; // Never build over a newly parked vehicle.
        const FTransform At = LoopPlacement(Sites[i].at);
        Locations.Add(At);
        LoopPart(Scene, Street, LoopMesh(Scene, Stop.names[i], Signs), false, 14800, At);
    }
    LoopInstances(Scene, Street, LoopMesh(Scene, Stop.frame, Solid), Locations, 20800, true);
    LoopInstances(Scene, Street, LoopMesh(Scene, Stop.glass, Scene.Material(TEXT("glass"))), Locations, 12500,
                  false);
    LoopInstances(Scene, Street, LoopMesh(Scene, Stop.light, Shelters), Locations, 14500, false);
    LoopInstances(Scene, Street, LoopMesh(Scene, Stop.route, Signs), Locations, 14800, false);
    LoopInstances(Scene, Street, LoopMesh(Scene, Stop.pad, Solid), Pads, 10500, false);
    Update(Line, 0.0, Scene.Solar);
    return true;
}

void FNLCampusBusLook::Update(const nl::CampusBus& Line, double Seconds, double Solar, bool bPassengerView) {
    if (!Coach.Root || !Line.ready())
        return;
    const nl::Vehicle& Bus = Line.vehicle();
    Coach.Pose(Bus.pose, Bus.pitch, Bus.roll);
    Coach.Wheels(Bus.spin, Bus.steer, Bus.braking, Solar < 0.31);
    const double Open = Line.doors();
    if (std::abs(Open - LastDoor) > 0.0001) {
        // Plug-slider action clears the weather strip before moving fore/aft.
        for (int Leaf : {0, 1}) {
            const auto Delta = nl::busart::doorCentre(Leaf, Open) - nl::busart::doorCentre(Leaf, 0.0);
            Coach.Offset(Leaf ? TEXT("doorRF") : TEXT("doorRB"),
                         FVector(Delta.y * 100.0, Delta.x * 100.0, 0.0));
        }
        LastDoor = Open;
    }
    const auto Light = nl::busart::lamps(Line, Seconds, Solar);
    if (Light.display >= 0 && Light.display < 6 && Light.display != LastDisplay) {
        Destination->SetStaticMesh(Names[Light.display]);
        LastDisplay = Light.display;
    }
    const int32 State =
        int32(Light.left) + 2 * int32(Light.right) + 4 * int32(Light.dark) + 8 * int32(Light.brake);
    if (State != LastLight) {
        Turn[0]->SetScalarParameterValue(TEXT("Emit"), Light.left ? 4.7f : 0.028f);
        Turn[1]->SetScalarParameterValue(TEXT("Emit"), Light.right ? 4.7f : 0.028f);
        Head->SetScalarParameterValue(TEXT("Emit"), Light.dark ? 4.9f : 0.19f);
        Tail->SetScalarParameterValue(TEXT("Emit"), Light.brake ? 4.6f : Light.dark ? 1.32f : 0.064f);
        Cabin->SetScalarParameterValue(TEXT("Emit"), Light.dark ? 1.84f : 0.23f);
        Signs->SetScalarParameterValue(TEXT("Emit"), Light.dark ? 1.38f : 0.42f);
        Shelters->SetScalarParameterValue(TEXT("Emit"), Light.dark ? 2.55f : 0.19f);
        LastLight = State;
    }
    if (bInside != bPassengerView) {
        bInside = bPassengerView;
        Windows->SetScalarParameterValue(TEXT("Alpha"), bInside ? 0.112f : 0.305f);
    }
    if (Driver.Root)
        Driver.Bone(TEXT("head"), -0.018, 0.0, 0.51 * Bus.steer + 0.041 * std::sin(Seconds * 0.86));
}

void FNLCampusBusLook::Show(bool bVisible) {
    Coach.Show(bVisible);
    if (Street && Street->IsVisible() != bVisible)
        Street->SetVisibility(bVisible, true);
}

bool FNLCampusBusLook::Resolve(nl::Pose& Player, double Radius) const {
    for (const auto& Site : Sites)
        if (Site.resolve(Player, Radius))
            return true;
    return false;
}
