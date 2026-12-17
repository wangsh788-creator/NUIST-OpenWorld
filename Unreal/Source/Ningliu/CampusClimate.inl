// Include once in CampusAtmosphere.cpp, after the engine includes.
#include "Async/Async.h"
#include "RHITypes.h"
#include "Serialization/BulkData.h"
#include "SkyTransition.inl"

void FNLClimate::Stop() {
    if (Work.IsValid())
        Work.Wait();
    Front.Reset();
}

// One extra translucent section only on tiles with exterior windows. The
// teaching wings have already been split off, so entering them never leaves
// detached lit panes behind. Preserve the original mesh and UVs.
void FNLClimate::InstallWindows(FNLScene& Scene, UProceduralMeshComponent* Piece,
                                const FProcMeshSection& Source) {
    const auto& vertices = Source.ProcVertexBuffer;
    const auto& indices = Source.ProcIndexBuffer;
    FProcMeshSection lit;
    lit.bEnableCollision = false;
    for (int i = 0; i + 2 < indices.Num(); i += 3) {
        const uint32 id = indices[i] / 4;
        if (indices[i + 1] / 4 != id || indices[i + 2] / 4 != id || id * 4 + 3 >= uint32(vertices.Num()))
            continue;
        const auto& a = vertices[id * 4];
        const auto& b = vertices[id * 4 + 2];
        const auto diagonal = b.Position - a.Position;
        if (std::abs(a.Normal.Z) > 0.12 || std::abs(diagonal.Z) < 52.0 || std::abs(diagonal.Z) > 390.0 ||
            diagonal.SizeSquared() > 875.0 * 875.0 || a.Position.Z < 46.0)
            continue;
        const uint32 key = nl::weather::scramble(id * 1939u + uint32(int32(a.Position.X)) * 1201u);
        if ((key & 255u) > 95u)
            continue;
        const double value = 0.57 + 0.43 * nl::weather::unorm(key + 9);
        const auto tint = (key & 512u) ? FLinearColor(1.0f, 0.65f, 0.34f) : FLinearColor(1.0f, 0.84f, 0.62f);
        for (int j = 0; j < 3; ++j) {
            auto v = vertices[indices[i + j]];
            v.Position += v.Normal * 1.32;
            const double level = v.Position.Z > (a.Position.Z + b.Position.Z) * 0.5 ? 1.0 : 0.56;
            v.Color = (tint * float(level * value)).ToFColor(false);
            lit.SectionLocalBox += v.Position;
            lit.ProcIndexBuffer.Add(uint32(lit.ProcVertexBuffer.Add(v)));
        }
    }
    if (lit.ProcIndexBuffer.IsEmpty())
        return;
    if (!Windows) {
        Windows = Scene.Material(TEXT("glass"), true);
        Windows->SetScalarParameterValue(TEXT("Alpha"), 0.0f);
        Windows->SetScalarParameterValue(TEXT("Emit"), 1.32f);
        Windows->SetScalarParameterValue(TEXT("Specular"), 0.14f);
    }
    const int section = Piece->GetNumSections();
    Piece->SetProcMeshSection(section, lit);
    Piece->SetMaterial(section, Windows);
}

void FNLClimate::Submit(FNLScene& Scene, UProceduralMeshComponent*& Part, const nl::weather::Surface& Surface,
                        int Priority, bool Rebuild) {
    if (Surface.points.empty()) {
        if (Part && Part->IsVisible())
            Part->SetVisibility(false);
        return;
    }
    const bool create = Part == nullptr;
    if (create) {
        Part = NewObject<UProceduralMeshComponent>(Scene.Host);
        Part->SetupAttachment(Scene.Host->GetRootComponent());
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCastShadow(false);
        Part->SetTranslucentSortPriority(Priority);
        auto* material = Scene.Material(TEXT("ripple"), true);
        material->SetScalarParameterValue(TEXT("Emit"), Priority > 2 ? 1.31f : 1.12f);
        Part->SetMaterial(0, material);
    }
    TArray<FVector> points;
    TArray<FColor> colors;
    points.Reserve(int(Surface.points.size()));
    colors.Reserve(int(Surface.points.size()));
    for (const auto& v : Surface.points) {
        points.Add(FNLScene::World(v.p, v.h));
        colors.Emplace(uint8(v.rgb >> 16), uint8(v.rgb >> 8), uint8(v.rgb), uint8(255.0 * v.alpha + 0.5));
    }
    const TArray<FVector> normals;
    const TArray<FVector2D> uv;
    const TArray<FProcMeshTangent> tangent;
    if (create || Rebuild) {
        TArray<int32> faces;
        faces.Append(Surface.faces.data(), int(Surface.faces.size()));
        Part->CreateMeshSection(0, points, faces, normals, uv, colors, tangent, false);
        if (create)
            Part->RegisterComponent();
    } else
        Part->UpdateMeshSection(0, points, normals, uv, colors, tangent);
    if (!Part->IsVisible())
        Part->SetVisibility(true);
}

void FNLClimate::Update(FNLScene& Scene, const nl::City& City, nl::Pose Focus, double Time, double Rain,
                        double Clock, double Seconds, int Quality, bool Outdoors, bool Cabin) {
    const auto air = nl::weather::sample(Focus.p, Time, Rain, Clock);
    Movement.tick(air, Clock);
    Sky(Scene, Focus.p, Time, Rain, Clock, Seconds, Quality);
    const double night = 1.0 - air.solar;
    const double late = nl::ease((Time - 45.0) / 80.0) * nl::ease((312.0 - Time) / 62.0);
    const double windows = night * (0.78 - 0.43 * late);
    if (Windows && std::abs(windows - PreviousNight) > 0.003) {
        Windows->SetScalarParameterValue(TEXT("Alpha"), float(windows));
        PreviousNight = windows;
    }
    // Diffuse light through the courtyard roof fades with the sun.
    const double roof = 0.038 + 1.13 * air.solar * (1.0 - 0.55 * Rain);
    if (std::abs(roof - PreviousRoof) > 0.004) {
        if (auto** material = Scene.Materials.Find(TEXT("skylight"))) {
            (*material)->SetScalarParameterValue(TEXT("Emit"), float(roof));
            PreviousRoof = roof;
        }
    }
    if (std::abs(Movement.wetness - PreviousWet) > 0.004) {
        PreviousWet = Movement.wetness;
        for (const auto* key :
             {TEXT("asphalt"), TEXT("paving"), TEXT("cement"), TEXT("slabs"), TEXT("tarmac")}) {
            if (auto** material = Scene.Materials.Find(key)) {
                (*material)->SetScalarParameterValue(TEXT("Roughness"), float(0.82 - 0.65 * PreviousWet));
                const float g = float(1.0 - 0.33 * PreviousWet);
                (*material)->SetVectorParameterValue(TEXT("Tint"), FLinearColor(g, g, g));
            }
        }
    }
    const auto hide = [](UProceduralMeshComponent* Part) {
        if (Part && Part->IsVisible())
            Part->SetVisibility(false);
    };
    if (!Outdoors || !Scene.Camera || City.covered(Focus)) {
        hide(Streaks);
        hide(Pools);
        return;
    }
    const FVector loc = Scene.Camera->GetActorLocation();
    const nl::Pose eye{{loc.Y * 0.01, -loc.X * 0.01}, loc.Z * 0.01};
    if (air.rainRate > 0.1) {
        const bool changed = Shower.rebuild(City, eye, Focus, Cabin, Quality, air, Movement, Clock);
        Submit(Scene, Streaks, Shower.mesh, 4, changed);
    } else
        hide(Streaks);
    if (Movement.wetness < 0.037 || eye.h < 0.12 || eye.h > 36.0) {
        hide(Pools);
        return;
    }
    if (Water.locate(City, eye.p, Quality) || Clock < Water.last ||
        Clock - Water.last > (Quality == 0 ? 0.083 : 0.044) ||
        (Pools && !Pools->IsVisible() && !Water.pools.empty())) {
        Water.lights.clear();
        for (auto* lamp : Scene.NearLights) {
            auto* light = lamp->GetLightComponent();
            if (light->Intensity < 40.0f)
                continue;
            const FVector pos = lamp->GetActorLocation();
            const nl::Pose source{{pos.Y * 0.01, -pos.X * 0.01}, pos.Z * 0.01};
            Water.lights.push_back(nl::weather::Gleam::reflect(eye, source, light->Intensity / 7200.0));
        }
        const bool changed = Water.rebuild(eye, air, Movement.wetness, Clock, Front ? &Front->Frame : nullptr);
        Submit(Scene, Pools, Water.mesh, 1, changed);
    }
}
