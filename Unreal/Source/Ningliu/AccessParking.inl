// Static, flush parking markings. Use the actual initial cycle positions
// (including any rows adjusted for trees), never the live rental positions.
void FNLScene::BuildParking(const nl::Run& Sim) {
    const auto tile = [](FAccessGeometry& model, double x, double z, double w, double d, double h,
                         uint32 tint) {
        model.Face({x - w * 0.5, h, z + d * 0.5}, {x + w * 0.5, h, z + d * 0.5}, {x + w * 0.5, h, z - d * 0.5},
                   {x - w * 0.5, h, z - d * 0.5}, tint);
    };
    const auto markP = [&](FAccessGeometry& paint, double x, double z, double size) {
        constexpr uint32 white = 0xf2f0df;
        const auto mark = [&](double u, double v, double w, double d) {
            tile(paint, x + u * size, z + v * size, w * size, d * size, 0.012, white);
        };
        mark(-0.264, 0.0, 0.161, 1.0);
        mark(-0.037, -0.421, 0.33, 0.158);
        mark(-0.037, 0.025, 0.33, 0.147);
        const auto pt = [&](double a, double r) {
            return FVector(x + (0.123 + r * std::cos(a)) * size, 0.012, z + (-0.199 + r * std::sin(a)) * size);
        };
        for (int i = 0; i < 12; ++i) {
            const double a = (i - 6) * (nl::halfTurn / 12.0), b = (i - 5) * (nl::halfTurn / 12.0);
            paint.Face(pt(a, 0.145), pt(b, 0.145), pt(b, 0.301), pt(a, 0.301), white);
        }
    };
    constexpr uint32 white = 0xececdc, blue = 0x0b355d;
    FAccessGeometry apron, slot, personal;
    apron.Box(0.0, -0.048, 0.0, 3.10, 0.098, 3.14, 0x768288);
    tile(apron, 0.0, 0.0, 3.02, 3.065, 0.003, 0x425664);
    tile(apron, 0.0, 0.0, 2.94, 2.987, 0.004, 0x89959c);
    // The two blue P symbols face the approach from inside campus. A pale
    // perimeter and amber corners keep both spaces distinct after dark.
    for (int i : {-1, 1}) {
        tile(apron, 1.43 * i, 0.0, 0.062, 2.95, 0.008, white);
        tile(apron, 0.0, 1.444 * i, 2.89, 0.069, 0.008, white);
        tile(apron, 0.714 * i, 0.0, 1.337, 2.802, 0.006, blue);
        markP(apron, 0.699 * i, 0.08, 0.89);
        for (int j = 0; j < 5; ++j)
            tile(apron, 0.708 * i + (j - 2) * 0.219, -1.19, 0.14, 0.173, 0.011, 0xffc956);
        tile(apron, 0.71 * i, 1.214, 0.674, 0.047, 0.011, 0x95eae0);
        tile(apron, 0.71 * i, 1.126, 0.674, 0.037, 0.011, 0x95eae0);
    }
    tile(apron, 0.0, 0.0, 0.064, 2.90, 0.008, white);
    FAccessGeometry landing;
    using Post = nl::GuardPost;
    landing.Box(0.0, -0.105, 0.0, Post::landingWidth, 0.21, Post::landingLength, 0x647075);
    for (int i = 0; i < 6; ++i)
        for (int j = 0; j < 6; ++j) {
            const double w = Post::landingWidth / 6.0, d = Post::landingLength / 6.0;
            tile(landing, (i - 2.5) * w, (j - 2.5) * d, w - 0.012, d - 0.01, 0.002,
                 (i + j) % 2 ? 0x8d9089 : 0x97988e);
        }
    for (int i : {-1, 1})
        tile(landing, 0.0, i * (Post::landingLength * 0.5 - 0.073), Post::landingWidth, 0.07, 0.009, 0xecd2a3);
    TArray<FTransform> gates, sharedRows, ownRows, bridges;
    const auto transform = [](nl::Pose pose) {
        return FTransform(FRotator(0.0, FMath::RadiansToDegrees(pose.ang), 0.0),
                          FNLScene::World(pose.p, pose.h));
    };
    for (const auto& g : Sim.city->guards)
        if (!g.internal()) {
            gates.Add(transform({g.bay, Sim.city->ground(g.bay).h, g.out.yaw()}));
            if (g.besideCanal())
                bridges.Add(transform({g.landing(), g.landingHeight, g.out.yaw()}));
        }
    for (auto* paint : {&slot, &personal}) {
        const auto color = paint == &slot ? 0x117775 : 0xa55320;
        paint->Box(0.0, -0.043, 0.0, 1.155, 0.086, 2.63, 0x74838a);
        tile(*paint, 0.0, 0.0, 1.108, 2.565, 0.002, 0x45575e);
        tile(*paint, 0.0, -1.009, 1.009, 0.49, 0.004, color);
        markP(*paint, 0.0, -1.006, -0.346);
        for (int side : {-1, 1}) {
            tile(*paint, side * 0.518, 0.0, 0.042, 2.533, 0.008, white);
            tile(*paint, 0.0, 1.248 * side, 1.064, 0.051, 0.008, white);
            tile(*paint, 0.359 * side, 1.162, 0.29, 0.103, 0.011, 0xf3bc56);
        }
    }
    for (int i = 0; i < int(Sim.cars.size()); ++i) {
        if (Sim.cars[i].type != nl::Type::Scooter)
            continue;
        (i == nl::BikeFleet::own ? ownRows : sharedRows).Add(transform(Sim.cars[i].pose));
    }
    ownRows.Add(transform({nl::BikeFleet::rack, Sim.city->ground(nl::BikeFleet::rack).h, -0.13}));
    RepeatAccess(*this, landing, TEXT("solid"), bridges, 17000);
    RepeatAccess(*this, apron, TEXT("solid"), gates, 16000);
    RepeatAccess(*this, personal, TEXT("solid"), ownRows, 13500);
    RepeatAccess(*this, slot, TEXT("solid"), sharedRows, 13500);
    UE_LOG(LogTemp, Display, TEXT("N219 PARKING posts=%d bays=%d shared=%d private=%d"), gates.Num(),
           2 * gates.Num(), sharedRows.Num(), ownRows.Num());
}
