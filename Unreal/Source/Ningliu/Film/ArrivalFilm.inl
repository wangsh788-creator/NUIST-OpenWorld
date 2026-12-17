// Five first-day tracking shots. Every step, curb and braking distance is
// resolved by the same world as an ordinary session; the camera alone is staged.
if (FParse::Param(FCommandLine::Get(), TEXT("NingArrival"))) {
    constexpr int length = 120;
    const int slot = FilmFrame / length;
    if (slot >= TestShots.Num()) {
        if (++TestFrame == 7) {
            UE_LOG(LogTemp, Display, TEXT("N219 ARRIVAL COMPLETE %d frames"), FilmFrame);
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    const int n = FCString::Atoi(*TestShots[slot]);
    const int j = FilmFrame % length;
    const double s = double(j) / (length - 1), t = 0.56 * s + 0.44 * nl::ease(s);
    if (!TestFrame) {
        SetTestShot(n == 3 ? TEXT("md05link") : TEXT("shangwide"));
        if (n != 3) {
            if (!bSandbox)
                EnableFreedom();
            const nl::Pose start = n == 1   ? nl::Pose{{-2381.7, 446.2}, 0.065, -0.117}
                                   : n == 2 ? nl::Pose{{-1900.69, 284.1}, 0.045, -0.168}
                                   : n == 4 ? nl::Pose{{-1529.3, 272.6}, 0.06, 0.092}
                                            : nl::Pose{{-1318.15, 87.65}, 0.06, -0.149};
            FreeWarp(start, n == 1 ? 1 : -1);
            if (n == 1) {
                auto& v = Sim->cars[1];
                v.speed = 7.45;
                v.vel = nl::front(start.ang) * v.speed;
            }
            if (n == 4) {
                bSandbox = false;
                QuestStep = 2;
            }
            FilmNormal = nl::front(start.ang);
        } else
            FilmNormal = nl::front(School.facing);
        Scene.Climate.SnapNext = true;
        WeatherMode = 1;
        Weather = TargetWeather = 0.0;
        bFilmHide = true;
        bMusic = false;
        bFirst = false;
        ToastTime = 0.0;
        bViewSet = false;
        ApplyLook();
        Sim->skytime = n == 1 ? 534 : n == 2 ? 627 : n == 3 ? 903 : n == 4 ? 1047 : 997;
    }
    if (++TestFrame < (slot ? 13 : 41))
        return;
    nl::Commands cmd;
    cmd.view = FilmNormal.yaw();
    ViewYaw = cmd.view;
    cmd.throttle = n == 1 ? (j < 70 ? 0.22 : 0.0) : n == 3 ? 0.667 : n == 4 ? 0.47 : n == 5 ? 0.92 : 0.88;
    cmd.brake = n == 1 && j >= 79;
    cmd.sprint = n == 4;
    if (n == 4 && j >= 108)
        cmd.throttle = 0.16;
    AdvanceGameplay(1.0 / FilmRate, cmd);
    const auto q = Sim->focus();
    const auto follow = [&](double back, double side, double h, nl::V target, double height, double fov) {
        const auto pos = q.p - FilmNormal * back + FilmNormal.cw() * side;
        BreakEye = FNLScene::World(pos, h);
        BreakAim = FNLScene::World(target, height);
        CaptureFov = fov;
        bBreakFraming = true;
    };
    if (n == 1)
        follow(6.3 - 0.9 * t, -2.22 + 1.94 * t, 1.58 + 0.15 * t, q.p + FilmNormal * 12.0, 3.93 - 2.48 * t,
               75.0 - 5.0 * t);
    if (n == 2)
        follow(4.47 - 0.42 * t, 1.4 - 1.8 * t, 1.64 + q.h * 0.69, q.p + FilmNormal * 6.0, 2.91 - 0.91 * t,
               67.0 + 2.0 * t);
    if (n == 3)
        follow(2.88, 0.58 - 0.55 * t, 2.04, q.p + FilmNormal * 2.65, 1.95, 73.0);
    if (n == 4)
        follow(4.71 - 1.73 * t, -1.21 + 2.65 * t, 1.47 + 0.22 * t, q.p + FilmNormal * (7.4 - 4.66 * t),
               1.89 - 0.44 * t, 68.0 - 9.0 * t);
    if (n == 5)
        follow(5.78 - 0.27 * t, 1.47 - 1.92 * t, 1.46 + q.h * 0.75, q.p + FilmNormal * 10.0, 4.8 - 1.14 * t,
               66.0);
    ToastTime = 0.0;
    DeltaFrame = 1.0 / FilmRate;
    if (!bFilmProof || j % 30 == 0 || j == 119)
        FScreenshotRequest::RequestScreenshot(TestDir / FString::Printf(TEXT("frame_%05d.png"), FilmFrame),
                                              false, false);
    if (j == 0 || j == 60 || j == 119)
        UE_LOG(LogTemp, Display, TEXT("N219 ARRIVAL %d:%d pos %.2f %.2f %.2f"), n, j, q.p.x, q.p.z, q.h);
    if (++FilmFrame % length == 0)
        TestFrame = 0;
    return;
}
