// Included inside CampusBasketball.cpp's anonymous namespace, after BallPart.
// The court anchor keeps vertex values small. Use world-space axes only
// once, keeping south-basket glyph order readable from centre court.
void DrawScore(FNLScene& scene, UProceduralMeshComponent*& part, nl::score::State& shown, const FCourt& game,
               double minutes, nl::V viewer) {
    const nl::V centre = nl::hall::court(0.0, 0.0);
    if ((viewer - centre).size2() > 220.0 * 220.0)
        return;
    const auto next = nl::score::read(game, minutes);
    if (part && next == shown)
        return;
    const auto origin = FNLScene::World(centre, 0.0);
    if (!part) {
        UTexture2D* atlas = scene.Texture(TEXT("court_led.png"));
        if (!atlas)
            return;
        auto* material = scene.Material(TEXT("solid"), true);
        material->SetTextureParameterValue(TEXT("Pattern"), atlas);
        material->SetScalarParameterValue(TEXT("Emit"), 1.12f);
        material->SetScalarParameterValue(TEXT("Specular"), 0.065f);
        material->SetScalarParameterValue(TEXT("Roughness"), 0.89f);
        part = BallPart(scene.Host, scene.Host->GetRootComponent());
        part->SetRelativeLocation(origin);
        part->SetCastShadow(false);
        part->SetCullDistance(18000.0f);
        part->SetMaterial(0, material);
    }
    FProcMeshSection section;
    section.bEnableCollision = false;
    section.ProcVertexBuffer.Reserve(128);
    section.ProcIndexBuffer.Reserve(192);
    const FVector east = FNLScene::World(nl::right(-nl::hall::angle), 0.0) * 0.01;
    const FVector north = FNLScene::World(nl::front(-nl::hall::angle), 0.0) * 0.01;
    nl::score::compose(next, [&](const nl::score::Quad& q) {
        const double side = q.end < 0 ? -1.0 : 1.0;
        const FVector center = (east * q.x + north * q.y + FVector::UpVector * q.z) * 100.0;
        const FVector r = east * (side * q.w * 50.0), up = FVector::UpVector * (q.h * 50.0);
        FProcMeshVertex v;
        v.Tangent = FProcMeshTangent(east * side, false);
        v.Normal = north * (-side);
        v.Color = FNLScene::Color(q.tint).ToFColor(false);
        const uint32 first = uint32(section.ProcVertexBuffer.Num());
        auto put = [&](FVector p, double u, double t) {
            v.Position = p;
            v.UV0 = FVector2D(u, t);
            section.SectionLocalBox += p;
            section.ProcVertexBuffer.Add(v);
        };
        put(center - r + up, q.u0, q.v0);
        put(center + r + up, q.u1, q.v0);
        put(center + r - up, q.u1, q.v1);
        put(center - r - up, q.u0, q.v1);
        section.ProcIndexBuffer.Append({first, first + 2, first + 1, first, first + 3, first + 2});
    });
    part->SetProcMeshSection(0, section);
    if (!part->IsRegistered())
        part->RegisterComponent();
    shown = next;
}
