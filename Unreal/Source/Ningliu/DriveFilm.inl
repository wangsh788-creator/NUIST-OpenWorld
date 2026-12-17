// Offscreen drive review. Each run uses one real-time actor, the live
// campus population and the same advance function as keyboard driving.
if (FParse::Param(FCommandLine::Get(), TEXT("NingDriveFilm"))) {
    constexpr int length = 84;
    const int slot = FilmFrame / length, j = FilmFrame % length;
    if (slot >= TestShots.Num()) {
        if (++TestFrame == 7) {
            UE_LOG(LogTemp, Display, TEXT("N219 DRIVEFILM COMPLETE %d frames"), FilmFrame);
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    const int n = FCString::Atoi(*TestShots[slot]);
    if (!TestFrame) {
        SetTestShot(TEXT("crossingmovie"));
        bFilmHide = true;
        Scene.Climate.SnapNext = true;
        FilmNormal = nl::front(Sim->focus().ang);
        bFirst = false;
        bMusic = false;
        auto& car = Sim->cars[0];
        if (n == 2) {
            car.speed = 2.65;
            car.vel = FilmNormal * car.speed;
        }
        if (n == 3 || n == 4) {
            const nl::V start{-2565.32, 317.63}, axis = nl::V{-26.2, -202.16}.unit();
            FreeWarp({start + axis * 12.0, 0.055, axis.yaw()}, 0);
            car.speed = n == 3 ? 39.0 : 39.0 * 1.82;
            car.vel = axis * car.speed;
            ViewPitch = -0.173;
            ViewIdle = 10.0;
            FilmNormal = axis;
        }
    }
    if (++TestFrame < (slot ? 12 : 32))
        return;
    nl::Commands keys;
    keys.view = FilmNormal.yaw();
    ViewYaw = keys.view;
    if (n == 3 || n == 4) {
        keys.throttle = 1.0;
        keys.sprint = n == 4 && j < 43;
    }
    AdvanceGameplay(1.0 / FilmRate, keys);
    if (n <= 2) {
        auto it =
            std::find_if(Life->actors.begin(), Life->actors.end(), [](const auto& a) { return a.id == 3401; });
        if (it != Life->actors.end()) {
            const auto& a = *it;
            const auto p = Sim->focus().p;
            const auto center = p + (a.pose.p - p) * 0.56;
            bBreakFraming = true;
            CaptureFov = 66.0;
            BreakEye = FNLScene::World(
                center + FilmNormal.cw() * (8.35 - 1.6 * nl::ease(j / 62.0)) + FilmNormal * 1.15, 3.67);
            BreakAim = FNLScene::World(center, 1.06 + 0.245 * a.lift);
            if (j % 3 == 0)
                UE_LOG(LogTemp, Display, TEXT("N219 DRIVEFILM %d:%d lift=%.3f tumble=%.3f stagger=%.3f"), n, j,
                       a.lift, a.tumble, a.stumble);
        }
    }
    ToastTime = 0.0;
    DeltaFrame = 1.0 / FilmRate;
    if (!bFilmProof || j % 6 == 0 || j == 83)
        FScreenshotRequest::RequestScreenshot(TestDir / FString::Printf(TEXT("frame_%05d.png"), FilmFrame),
                                              false, false);
    if (++FilmFrame % length == 0)
        TestFrame = 0;
    return;
}
