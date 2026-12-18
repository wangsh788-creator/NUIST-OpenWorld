// Retain the removed triangles just long enough to see the structure fail.
// Sections share the source materials, including atlas UVs on walls and signs.
struct FFallingBay {
    TMap<UMaterialInterface*, FProcMeshSection> Layers;
    UProceduralMeshComponent* Mesh = nullptr;
    FVector Pivot = FVector::ZeroVector;
    double Wait = 0, Distance = 0, Duration = 0, Lean = 0;

    void Release() {
        if (Mesh) {
            Mesh->DestroyComponent();
            Mesh = nullptr;
        }
    }

    void Drop(const FFrame& frame, double seconds) {
        if (!Mesh || seconds < Wait)
            return;
        const double t = (seconds - Wait) / Duration;
        if (t >= 1.0) {
            Release();
            return;
        }
        const FQuat rotation(frame.Into, Lean * t * t);
        const auto sink = FVector::DownVector * (Distance * t * t);
        Mesh->SetWorldLocationAndRotation(Pivot + sink, rotation);
    }
};

struct FFallingShell {
    static constexpr int Count = 5;
    FFallingBay Bays[Count];
    int32 Vertices = 0;

    void Add(const FRecord& src, const nl::fracture::Polygon& clip, const FFrame& f, const FProcMeshVertex& a,
             const FProcMeshVertex& b, const FProcMeshVertex& c) {
        if (Vertices >= 125000 || !src.Get()->bSectionVisible)
            return;
        double lateral = 0;
        for (int j = 0; j < clip.count; ++j)
            lateral += clip.points[j].x;
        const double u = (lateral / clip.count - f.Box.lo[0]) / (f.Box.hi[0] - f.Box.lo[0]);
        const int k = FMath::Clamp(int(u * Count), 0, Count - 1);
        auto& layer = Bays[k].Layers.FindOrAdd(src.Mesh->GetMaterial(src.Section));
        const uint32 first = layer.ProcVertexBuffer.Num();
        for (int j = 0; j < clip.count; ++j) {
            const auto& v = layer.ProcVertexBuffer.Add_GetRef(Blend(a, b, c, clip.points[j]));
            layer.SectionLocalBox += v.Position;
            if (j >= 2)
                layer.ProcIndexBuffer.Append({first, first + j - 1, first + j});
        }
        Vertices += clip.count;
    }

    void Start(FNLScene& scene, const FFrame& f) {
        for (int i = 0; i < Count; ++i) {
            auto& bay = Bays[i];
            if (bay.Layers.IsEmpty())
                continue;
            FBox bounds(ForceInit);
            for (const auto& pair : bay.Layers)
                bounds += pair.Value.SectionLocalBox;
            bay.Pivot = bounds.GetCenter();
            bay.Distance = FMath::Max(80.0, bounds.Max.Z - f.Origin.Z + 120.0);
            bay.Lean = (2 - i) * .036;
            bay.Wait = .03 + .105 * FMath::Abs(i - 2) + (i % 2 ? .04 : 0.);
            bay.Duration = nl::clamp(std::sqrt(2 * bay.Distance / 981.), .52, 2.30);
            auto* obj = NewObject<UProceduralMeshComponent>(scene.Host);
            obj->SetupAttachment(scene.Host->GetRootComponent());
            obj->SetCanEverAffectNavigation(false);
            obj->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            obj->SetCastShadow(true);
            obj->SetCullDistance(58000.0f);
            int32 slot = 0;
            for (auto& pair : bay.Layers) {
                auto& layer = pair.Value;
                layer.SectionLocalBox.Init();
                for (auto& v : layer.ProcVertexBuffer) {
                    v.Position -= bay.Pivot;
                    layer.SectionLocalBox += v.Position;
                }
                layer.bEnableCollision = false;
                obj->SetProcMeshSection(slot, layer);
                obj->SetMaterial(slot++, pair.Key);
            }
            obj->RegisterComponent();
            obj->SetWorldLocation(bay.Pivot);
            bay.Mesh = obj;
            bay.Layers.Empty();
        }
    }

    void Clear() {
        for (auto& bay : Bays)
            bay.Release();
    }
};
