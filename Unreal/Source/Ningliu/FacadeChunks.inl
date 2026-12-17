// Keep classroom visibility groups together. Subdivide only the remaining
// large outdoor batches, so cutting a window never re-uploads a whole stadium.
// Triangle winding, UV seams, materials and shadows are retained verbatim.
void DivideFacade(FNLScene& scene, FProcMeshSection& source, UMaterialInterface* mat, const FString& kind,
                  bool chunk) {
    auto& faces = source.ProcIndexBuffer;
    const auto& vs = source.ProcVertexBuffer;
    if (faces.Num() < 36000)
        return;

    struct FTriangleAt {
        int32 Start;
        FVector Center;
    };

    TArray<FTriangleAt> ground, upper;
    for (int32 i = 0; i + 2 < faces.Num(); i += 3) {
        const auto &a = vs[faces[i]].Position, &b = vs[faces[i + 1]].Position, &c = vs[faces[i + 2]].Position;
        auto& list = FMath::Min3(a.Z, b.Z, c.Z) < 370.0 ? ground : upper;
        list.Add({i, (a + b + c) / 3.0});
    }
    if (ground.Num() < 10)
        return;
    TArray<int32> mapping;
    mapping.Init(INDEX_NONE, vs.Num());
    auto copyPart = [&](TArrayView<FTriangleAt> list, FProcMeshSection& out) {
        out.bEnableCollision = false;
        out.ProcIndexBuffer.Reserve(list.Num() * 3);
        out.ProcVertexBuffer.Reserve(FMath::Min(vs.Num(), list.Num() * 2));
        for (const auto& entry : list) {
            for (int j = 0; j < 3; ++j) {
                const int32 key = faces[entry.Start + j];
                int32& newId = mapping[key];
                if (newId == INDEX_NONE) {
                    newId = out.ProcVertexBuffer.Add(vs[key]);
                    out.SectionLocalBox += vs[key].Position;
                }
                out.ProcIndexBuffer.Add(newId);
            }
        }
        for (const auto& entry : list)
            for (int j = 0; j < 3; ++j)
                mapping[faces[entry.Start + j]] = INDEX_NONE;
    };
    auto partition = [&](auto&& self, TArrayView<FTriangleAt> list) -> void {
        if (list.Num() > 7776) {
            FBox box(ForceInit);
            for (const auto& face : list)
                box += face.Center;
            const int coord = box.GetSize().X > box.GetSize().Y ? 0 : 1;
            const int32 mid = list.Num() / 2;
            std::nth_element(list.GetData(), list.GetData() + mid, list.GetData() + list.Num(),
                             [coord](const auto& a, const auto& b) {
                                 if (a.Center[coord] == b.Center[coord])
                                     return a.Start < b.Start;
                                 return a.Center[coord] < b.Center[coord];
                             });
            self(self, list.Slice(0, mid));
            self(self, list.Slice(mid, list.Num() - mid));
            return;
        }
        FProcMeshSection part;
        copyPart(list, part);
        auto* obj = NewObject<UProceduralMeshComponent>(scene.Host);
        obj->SetupAttachment(scene.Host->GetRootComponent());
        obj->SetCanEverAffectNavigation(false);
        obj->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        obj->SetProcMeshSection(0, part);
        obj->SetMaterial(0, mat);
        if (chunk)
            obj->SetCullDistance(235000.0f);
        obj->RegisterComponent();
        scene.FractureSources.Add({obj, FName(*kind)});
    };
    partition(partition, TArrayView<FTriangleAt>(ground));
    FProcMeshSection high;
    copyPart(TArrayView<FTriangleAt>(upper), high);
    source = MoveTemp(high);
}
