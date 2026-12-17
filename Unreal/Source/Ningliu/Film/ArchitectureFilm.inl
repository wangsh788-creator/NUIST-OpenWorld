// Independent, HUD-free dolly moves. Only reached by the offscreen film runner.
// Camera positions use the same metre-based campus coordinates as gameplay.
namespace nl::architecture {
struct Key {
    double x, z, h;
};

struct Move {
    const TCHAR* scene;
    double start, end, wide, tight;
    Key eye0, eye1, aim0, aim1;
};

constexpr Move tour[] = {{TEXT("librarywide"),
                          533,
                          542,
                          74,
                          73,
                          {-2385.0, 488.0, 9.2},
                          {-2370.2, 481.4, 13.6},
                          {-2384.0, 399.0, 18.35},
                          {-2384.0, 399.0, 18.5}},
                         {TEXT("librarywide"),
                          563,
                          564,
                          50,
                          45,
                          {-2358.293, 419.1, 1.8},
                          {-2368.592, 413.06, 4.91},
                          {-2384.221, 403.101, 17.53},
                          {-2384.449, 403.128, 18.26}},
                         {TEXT("lib05hallfp"), 598, 598, 79, 68, {}, {}, {}, {}},
                         {TEXT("shangwide"),
                          615,
                          618,
                          78,
                          74,
                          {-1934.0, 328.0, 11.2},
                          {-1919.0, 326.5, 12.8},
                          {-1914.4, 261.0, 19.6},
                          {-1913.0, 262.0, 20.45}},
                         {TEXT("shangwide"),
                          631,
                          631,
                          56,
                          49,
                          {-1890.835, 285.574, 1.76},
                          {-1899.755, 283.783, 2.39},
                          {-1903.698, 269.288, 5.78},
                          {-1903.717, 269.291, 6.13}},
                         {TEXT("study0seatfpslide"), 640, 640, 70, 59, {}, {}, {}, {}},
                         {TEXT("md05door"),
                          648,
                          654,
                          62,
                          56,
                          {-1840.0, 215.3, 18.2},
                          {-1844.0, 181.4, 22.2},
                          {-1913.0, 187.0, 13.9},
                          {-1911.0, 187.0, 13.55}},
                         {TEXT("md05door"),
                          923,
                          923,
                          53,
                          49,
                          {-1923.2, 230.5, 2.14},
                          {-1915.1, 229.4, 2.39},
                          {-1914.64, 216.2, 4.34},
                          {-1914.6, 216.22, 4.56}},
                         {TEXT("md05linkfp"), 945, 945, 81, 73, {}, {}, {}, {}},
                         {TEXT("gymwide"),
                          996,
                          999,
                          57,
                          51,
                          {-1294.0, 112.9, 3.39},
                          {-1314.9, 111.3, 6.35},
                          {-1324.1, 51.0, 12.42},
                          {-1323.0, 51.0, 12.84}},
                         {TEXT("gymbleachers"),
                          1021,
                          1021,
                          82,
                          77,
                          {-1357.35, 5.92, 7.47},
                          {-1353.6, 1.08, 8.1},
                          {-1329.28, 7.1, 4.37},
                          {-1327.1, 4.7, 4.24}},
                         {TEXT("gymnight"),
                          1099,
                          1162,
                          57,
                          51,
                          {-1312.0, 91.9, 3.04},
                          {-1324.23, 87.44, 2.21},
                          {-1323.75, 51.74, 12.62},
                          {-1323.3, 51.74, 12.33}},
                         {TEXT("radarview"),
                          1147,
                          1187,
                          29.0,
                          24.0,
                          {-1630.25, 84.0, 20.7},
                          {-1612.8, 96.0, 24.36},
                          {-1523.4, 197.2, 59.21},
                          {-1523.5, 196.4, 61.28}}};
}

void ANingliuMode::ArchitectureFilm() {
    constexpr int length = 105;
    const int slot = FilmFrame / length;
    if (slot >= TestShots.Num()) {
        if (++TestFrame == 7) {
            UE_LOG(LogTemp, Display, TEXT("N219 ARCHITECTURE COMPLETE %d frames"), FilmFrame);
            FPlatformMisc::RequestExit(false);
        }
        return;
    }
    const int idx = FCString::Atoi(*TestShots[slot]) - 1;
    if (idx < 0 || idx >= int(UE_ARRAY_COUNT(nl::architecture::tour))) {
        UE_LOG(LogTemp, Error, TEXT("N219 invalid architecture move %d"), idx + 1);
        FPlatformMisc::RequestExit(false);
        return;
    }
    const auto& take = nl::architecture::tour[idx];
    if (!TestFrame) {
        SetTestShot(FString(take.scene));
        bFilmHide = true;
        bMusic = false;
        bFirst = true;
        Scene.Climate.SnapNext = true;
        WeatherMode = 1;
        Weather = TargetWeather = idx == 12 ? 0.2 : 0.0;
        FilmNormal = {ViewYaw, ViewPitch};
        UE_LOG(LogTemp, Display, TEXT("N219 ARCHITECTURE %d %s %d"), idx + 1, take.scene, FilmFrame);
    }
    const double u = double(FilmFrame % length) / (length - 1);
    const double t = 0.54 * u + 0.46 * nl::ease(u);
    const auto world = [](nl::architecture::Key p) {
        return FNLScene::World(nl::V{p.x, p.z}, p.h);
    };
    if (take.start != take.end)
        Scene.Climate.SnapNext = true;
    Sim->skytime = nl::mix(take.start, take.end, t);
    bBreakFraming = true;
    CaptureFov = nl::mix(take.wide, take.tight, t);
    if (take.eye0.h == 0.0) {
        const double yaw = FilmNormal.x;
        const auto dir = nl::front(yaw);
        const auto pos = Sim->focus();
        const double above = pos.h + (idx == 5 ? 1.285 : 1.621);
        const double reach = idx == 5 ? 6.4 : idx == 2 ? 3.55 : 9.8;
        const auto offset = dir.cw() * (idx == 5   ? 0.88 * (t - 0.5)
                                        : idx == 2 ? 0.56 * (t - 0.5)
                                                   : 0.29 * (t - 0.5));
        const auto eye = pos.p + offset + dir * (idx == 5 ? 0.29 * t : idx == 2 ? 2.25 * t : 4.7 * t);
        BreakEye = FNLScene::World(eye, above + 0.14 * t);
        BreakAim = FNLScene::World(pos.p + dir * reach, above + std::tan(FilmNormal.z) * reach + 0.08 * t);
    } else {
        BreakEye = FMath::Lerp(world(take.eye0), world(take.eye1), t);
        BreakAim = FMath::Lerp(world(take.aim0), world(take.aim1), t);
    }
    DeltaFrame = 1.0 / FilmRate;
    if (++TestFrame < (slot ? 10 : 42))
        return;
    FScreenshotRequest::RequestScreenshot(TestDir / FString::Printf(TEXT("frame_%05d.png"), FilmFrame), false,
                                          false);
    FilmFrame += bFilmProof && FilmFrame % length != length - 1 ? (length - 1) / 2 : 1;
    if (FilmFrame % length == 0)
        TestFrame = 0;
}
