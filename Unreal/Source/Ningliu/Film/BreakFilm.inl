// A repeatable demonstration of real contact, post-impact movement and repair.
// Camera positions follow the sampled impact plane. Only the input state is scripted.
// The offline mixer and scene advance at the same cadence as the captured frames.
void ANingliuMode::BreakFilm() {
    using K = nl::ImpactKind;
    if (!bTest || !bFilm || !bBreakFilm)
        return;
    constexpr int warm = 54, shots = 480;
    constexpr double dt = 1.0 / FilmRate;
    ++TestFrame;
    if (FilmFrame >= shots) {
        if (TestFrame == warm + shots + 1) {
            UAudioMixerBlueprintLibrary::StopRecordingOutputToAnyPath(this, EAudioRecordingExportType::WavFile,
                                                                      TEXT("mix"), TestDir);
            UE_LOG(LogTemp, Display, TEXT("N219 BREAK FILM COMPLETE %d"), FilmFrame);
        }
        if (TestFrame == warm + shots + 31)
            FPlatformMisc::RequestExit(false);
        return;
    }
    if (TestFrame == 1 || ((FilmFrame == 78 || FilmFrame == 144 || FilmFrame == 276) && TestFrame > warm)) {
        const int scene = FilmFrame == 0 ? 0 : FilmFrame == 78 ? 1 : FilmFrame == 144 ? 2 : 3;
        const TCHAR* key[] = {TEXT("breaktree3"), TEXT("breakwall"), TEXT("breakfence"), TEXT("breakthin")};
        // Locate the exact rendered contact surface without recording this scouting pass.
        Scene.bSilent = true;
        Start(false);
        bool valid = DriveImpact(key[scene]);
        if (valid) {
            FilmSurface = Damage.sites.front().point;
            FilmNormal = Damage.sites.front().normal;
        }
        Start(false);
        Scene.bSilent = false;
        bMusic = false;
        SoundVolume = 0.89;
        if (scene == 3) {
            EnableFreedom();
            nl::Pose pose{{-1321.846301, -75.553028}, 0.055, 2.992582};
            pose.p = pose.p - nl::front(pose.ang) * 4.52;
            FreeWarp(pose, 0);
            ViewYaw = pose.ang;
            Weather = TargetWeather = 0.0;
            WeatherMode = 1;
            auto& car = Sim->cars[0];
            car.pose = pose;
            car.speed = 22.2;
            car.vel = nl::front(pose.ang) * car.speed;
        } else {
            valid = valid && BeginImpact(0,
                                         scene == 0   ? K::Tree
                                         : scene == 1 ? K::Wall
                                                      : K::Fence,
                                         scene == 0 ? 3 : 0, 14.35);
        }
        if (!valid)
            UE_LOG(LogTemp, Error, TEXT("N219 BREAK FILM missing approach %d"), scene);
        Sim->skytime = scene == 1 ? 982.0 : scene == 2 ? 1042.0 : 895.0;
        bFilmHide = bBreakFraming = true;
        ViewIdle = 0.0;
        ToastTime = 0.0;
    }
    const bool tree = FilmFrame < 78, rail = FilmFrame >= 144 && FilmFrame < 276;
    const int local = FilmFrame - (tree ? 0 : FilmFrame < 144 ? 78 : rail ? 144 : 276);
    if (TestFrame > warm) {
        if (!FilmFrame)
            UAudioMixerBlueprintLibrary::StartRecordingOutput(this, 17.0f);
        if (FilmFrame == 365) {
            if (!MayRepair()) {
                FreeWarp({FilmSurface + FilmNormal * 10.0 + FilmNormal.cw() * 7.0, 0.07, ViewYaw}, 0);
            }
            RepairSite();
            bFilmHide = false;
        } else if (FilmFrame == 427) {
            RepairSite();
            bFilmHide = true;
            if (!Damage.sites.empty() || Page != ENLPage::Play)
                UE_LOG(LogTemp, Error, TEXT("N219 BREAK FILM repair did not finish"));
        }
        const int hits = BreakView.Count();
        nl::Commands input;
        input.view = ViewYaw;
        AdvanceGameplay(dt, input);
        if (BreakView.Count() > hits) {
            UE_LOG(LogTemp, Display, TEXT("N219 BREAK FILM hit %d kind=%d glass=%d"), FilmFrame,
                   int(Damage.sites.back().kind), int(BreakView.Glass(BreakView.Count() - 1)));
        }
        if ((local == 44) && (Damage.sites.empty() || (FilmFrame >= 276 && !BreakView.Glass(0))))
            UE_LOG(LogTemp, Error, TEXT("N219 BREAK FILM failed scene %d"), FilmFrame);
    }
    const double progress = nl::ease(local / 85.0);
    const double lead =
        FilmFrame >= 276 ? 0.5 * (1.0 - nl::ease(local / 13.0)) : 1.0 - nl::ease((local + 3.0) / 23.0);
    const double drop = nl::ease((local - 23.0) / 21.0);
    const auto side = FilmNormal.cw();
    const auto eye = FilmSurface +
                     side * (tree   ? 10.64 - progress * 1.47
                             : rail ? 7.56 - progress * 1.45
                                    : 6.36 - progress * 1.72) +
                     FilmNormal * (tree ? 4.54 - progress * 1.48 : 7.82 - progress * 1.56);
    const auto aim =
        FilmSurface + FilmNormal * (tree ? 5.36 * lead - 2.66 * drop : 5.85 * lead + 0.81 - 0.49 * drop);
    BreakEye = FNLScene::World(eye, tree   ? 4.42 - 0.87 * progress
                                    : rail ? 2.34 + 0.57 * progress
                                           : 2.17 + 0.74 * progress);
    BreakAim = FNLScene::World(aim, tree ? 2.08 - 0.98 * drop : 1.37);
    if (rail && local >= 22) {
        const auto next = Sim->cars[0].pose.p;
        const double follow = nl::ease((local - 22.0) / 22.0);
        const double pass = 0.43 * nl::ease((local - 49.0) / 31.0);
        BreakEye =
            FMath::Lerp(BreakEye,
                        FNLScene::World(next + FilmNormal * (7.62 - pass * 4.78) + side * (1.7 + pass * 6.7),
                                        4.42 + pass * 2.42),
                        follow);
        BreakAim = FMath::Lerp(BreakAim, FNLScene::World(next - FilmNormal * 2.98, 1.12), follow);
    }
    ViewIdle = 0.0;
    ToastTime = 0.0;
    if (TestFrame <= warm)
        return;
    if (!bFilmProof || FilmFrame % 6 == 0 || FilmFrame == shots - 1) {
        const auto dest = TestDir / FString::Printf(TEXT("frame_%05d.png"), FilmFrame);
        FScreenshotRequest::RequestScreenshot(dest, false, false);
    }
    ++FilmFrame;
}
