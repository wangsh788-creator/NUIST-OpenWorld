// Included by CampusReview.cpp. All tests drive the normal Run instance with
// the same vehicle, camera, loading and visual paths as an interactive session.
bool ANingliuMode::DriveImpact(const FString& which, int* frames) {
    using K = nl::ImpactKind;
    if (!bTest)
        return false;
    BreakView.Bind(*this);
    const bool thin = which.Contains(TEXT("thin")), story = which.Contains(TEXT("story"));
    const K kind = which.Contains(TEXT("tree"))    ? K::Tree
                   : which.Contains(TEXT("fence")) ? K::Fence
                   : which.Contains(TEXT("shop"))  ? K::Building
                                                   : K::Wall;
    const int id = which.Contains(TEXT("bus")) ? 2 : 0;
    const int sample = FCString::Atoi(*which.Right(1));
    if (thin) {
        EnableFreedom();
        const nl::Pose pose = sample == 1 ? nl::Pose{{-1372.648307, 1.694475}, 0.055, 1.422174}
                                          : nl::Pose{{-1321.846301, -75.553028}, 0.055, 2.992582};
        FreeWarp(pose, id);
        ViewYaw = pose.ang;
        Weather = TargetWeather = 0.0;
        WeatherMode = 1;
        auto& car = Sim->cars[id];
        car.pose = pose;
        car.speed = id == 2 ? 15.3 : 22.2;
        car.vel = nl::front(pose.ang) * car.speed;
    } else if (!BeginImpact(id, kind, sample, 2.38))
        return false;
    const double angle = ViewYaw;
    if (story) {
        bSandbox = Sim->unrestricted = Damage.allowFence = Sim->metro.express = false;
    }
    if (which.Contains(TEXT("rain"))) {
        Weather = TargetWeather = 1.0;
        WeatherMode = 3;
    }
    Sim->skytime = which.Contains(TEXT("night")) ? 1178.0 : which.Contains(TEXT("dusk")) ? 1062.0 : 895.0;
    const int previous = int(Damage.sites.size());
    const double start = FPlatformTime::Seconds();
    for (int i = 0; i < 80; ++i) {
        nl::Commands cmd;
        cmd.view = angle;
        AdvanceGameplay(1.0 / 60.0, cmd);
        if (frames)
            ++*frames;
        if (BreakView.Count() > previous)
            break;
        if (Sim->impact > 0.1 && Sim->contact.broken < 0)
            break;
    }
    const double ms = 1000.0 * (FPlatformTime::Seconds() - start);
    UE_LOG(LogTemp, Display, TEXT("N219 BREAK %s hit=%d obstacle=%d at %.3f ms=%.2f"), *which,
           int(Sim->contact.kind), Sim->contact.index, Sim->contact.speed, ms);
    return BreakView.Count() == previous + 1 && Sim->contact.broken == previous;
}

void ANingliuMode::BreakShot(const FString& which) {
    if (!DriveImpact(which)) {
        UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD impact failed %s"), *which);
        return;
    }
    const auto s = Damage.sites.back();
    const bool tree = s.kind == nl::ImpactKind::Tree;
    const int n = which.Contains(TEXT("early"))    ? 7
                  : which.Contains(TEXT("air"))    ? (tree ? 31 : 16)
                  : which.Contains(TEXT("bounce")) ? (tree ? 52 : 37)
                  : which.Contains(TEXT("late"))   ? 75
                                                   : 196;
    for (int i = 0; i < n; ++i) {
        nl::Commands cmd;
        cmd.view = ViewYaw;
        AdvanceGameplay(1.0 / 60.0, cmd);
    }
    const bool approach = which.Contains(TEXT("driver"));
    bFirst = which.Contains(TEXT("first"));
    if (which.Contains(TEXT("clear"))) {
        FreeWarp({s.point + s.normal * 10.0 + s.across() * 7.0, 0.07, ViewYaw}, 0);
        RepairSite();
        RepairSite();
        if (!Damage.sites.empty())
            UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD repair left damage"));
    }
    if (which.Contains(TEXT("repair")) || which.Contains(TEXT("summary"))) {
        if (which.Contains(TEXT("summary"))) {
            for (const TCHAR* other : {TEXT("breaktree"), TEXT("breakwall"), TEXT("breakfence")})
                DriveImpact(other);
            FreeWarp({{-1527.42, 260.34}, 0.07, -2.72}, 0);
        }
        RepairSite();
        if (which.Contains(TEXT("summary")))
            RepairIndex = 0;
        if (which.Contains(TEXT("pin")))
            Act(nl::ui::LocateRepair);
        if (which.Contains(TEXT("tow")))
            Act(nl::ui::ShowObstruction);
        return;
    }
    if (which.Contains(TEXT("pause"))) {
        Open(ENLPage::Pause);
        return;
    }
    if (!approach) {
        const auto side = s.across() * (which.Contains(TEXT("flip")) ? -1.0 : 1.0);
        const bool near = which.Contains(TEXT("close"));
        const auto eye = s.point +
                         side * (tree   ? (near ? 4.07 : 8.63)
                                 : near ? 2.86
                                        : 5.72) +
                         s.normal * (tree   ? (near ? 1.24 : 3.68)
                                     : near ? 3.76
                                            : 6.61);
        const auto aim = s.point - s.normal * (tree ? 2.47 : -0.64);
        BreakEye = FNLScene::World(eye, near ? 1.61 : tree ? 4.7 : 2.72);
        BreakAim = FNLScene::World(aim, tree ? (n < 45 ? 2.09 : 1.23) : 1.36);
        bBreakFraming = true;
    }
    ViewIdle = 0;
    ViewPitch = -0.216;
    if (!approach)
        ToastTime = 0;
}
