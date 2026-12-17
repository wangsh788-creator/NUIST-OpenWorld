// Included once by CampusAtmosphere.cpp.
#include "TowerLamps.h"

void FNLClimate::InstallTower(FNLScene& Scene, FProcMeshSection& Source, const float* XYZ, const uint8* RGBA) {
    if (TowerLights)
        return;
    auto& indices = Source.ProcIndexBuffer;
    std::vector<uint32_t> keep;
    const std::span<const uint32_t> sourceIndices(indices.GetData(), size_t(indices.Num()));
    if (!nl::tower::separate(XYZ, RGBA, sourceIndices, keep))
        return;

    auto* surface = Scene.Material(TEXT("soft"), true);
    if (!surface || surface->GetBlendMode() != BLEND_Translucent)
        return;
    constexpr int w = nl::tower::width, h = nl::tower::height;
    auto* mask = Scene.Pin(UTexture2D::CreateTransient(w, h, PF_B8G8R8A8));
    if (!mask)
        return;
    mask->SRGB = true;
    mask->NeverStream = true;
    mask->Filter = TF_Bilinear;
    auto& bytes = mask->GetPlatformData()->Mips[0].BulkData;
    auto* pixels = static_cast<FColor*>(bytes.Lock(LOCK_READ_WRITE));
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i) {
            const auto p = nl::tower::sample(i, j);
            pixels[j * w + i] = FLinearColor(float(p.r), float(p.g), float(p.b), float(p.a)).ToFColor(true);
        }
    bytes.Unlock();
    mask->UpdateResource();
    surface->SetTextureParameterValue(TEXT("Pattern"), mask);
    surface->SetScalarParameterValue(TEXT("Emit"), 3.6f);

    const auto panels = nl::tower::panels();
    FProcMeshSection section;
    section.bEnableCollision = false;
    section.ProcVertexBuffer.Reserve(int32(panels.size() * 4));
    section.ProcIndexBuffer.Reserve(int32(panels.size() * 6));
    for (const auto& panel : panels) {
        const uint32 first = section.ProcVertexBuffer.Num();
        FVector points[4];
        for (int k = 0; k < 4; ++k) {
            const auto& p = panel.corners[k];
            points[k] = FNLScene::World(nl::tower::world(p.p), p.h);
        }
        FProcMeshVertex vertex;
        vertex.Normal = FVector::CrossProduct(points[1] - points[0], points[3] - points[0]).GetSafeNormal();
        vertex.Tangent = FProcMeshTangent((points[1] - points[0]).GetSafeNormal(), false);
        vertex.Color = FColor::White;
        for (int k = 0; k < 4; ++k) {
            const auto uv = panel.uv(k);
            vertex.UV0 = FVector2D(uv.x, uv.z);
            vertex.Position = points[k];
            section.SectionLocalBox += vertex.Position;
            section.ProcVertexBuffer.Add(vertex);
        }
        section.ProcIndexBuffer.Append({first, first + 2, first + 1, first, first + 3, first + 2});
    }

    TowerLights = NewObject<UProceduralMeshComponent>(Scene.Host);
    TowerLights->SetupAttachment(Scene.Host->GetRootComponent());
    TowerLights->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    TowerLights->SetCanEverAffectNavigation(false);
    TowerLights->SetGenerateOverlapEvents(false);
    TowerLights->SetCastShadow(false);
    TowerLights->SetCullDistance(235000.0f);
    TowerLights->SetTranslucentSortPriority(1);
    TowerLights->SetProcMeshSection(0, section);
    TowerLights->SetMaterial(0, surface);
    TowerMaterial = surface;
    TowerLevel(Scene.Solar);
    TowerLights->RegisterComponent();
    Scene.FractureSources.Add({TowerLights, FName(TEXT("glow"))});
    indices.Reset();
    indices.Append(keep.data(), int32(keep.size()));
}

void FNLClimate::TowerLevel(double Solar) {
    if (!TowerLights)
        return;
    const double value = nl::tower::level(Solar);
    if (value == PreviousTower || (value > 0.0 && value < 1.0 && std::abs(value - PreviousTower) < 0.001))
        return;
    if ((PreviousTower > 0.0) != (value > 0.0) || PreviousTower < 0.0)
        TowerLights->SetVisibility(value > 0.0);
    TowerMaterial->SetScalarParameterValue(TEXT("Alpha"), float(value));
    PreviousTower = value;
}
