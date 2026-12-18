// A run of -NingTest -NingFilm -NingTour=N records one chapter.
// Reuse the gameplay and review entry points. A cut resets the starting
// location, except that the fight and the chase share the very same call.
void ANingliuMode::TourFilm() {
    using Beat = nl::tour::Beat;
    constexpr int warmup = 54;
    constexpr double dt = 1. / FilmRate;
    const int length = nl::tour::frames(TourReel);
    ++TestFrame;
    if (!length) {
        UE_LOG(LogTemp, Error, TEXT("N219 TOUR unknown chapter %d"), TourReel);
        FPlatformMisc::RequestExit(false);
        return;
    }
    if (TestFrame == 1) {
        Start(false);
        bMusic = bGuide = bHUD = true;
        SoundVolume = .86;
    }
    if (TestFrame <= warmup)
        return;
    if (FilmFrame >= length) {
        if (TestFrame == warmup + length + 1) {
            UAudioMixerBlueprintLibrary::StopRecordingOutputToAnyPath(this, EAudioRecordingExportType::WavFile,
                                                                      TEXT("mix"), TestDir);
            UE_LOG(LogTemp, Display, TEXT("N219 TOUR COMPLETE %d frames=%d"), TourReel, FilmFrame);
        }
        if (TestFrame >= warmup + length + 31)
            FPlatformMisc::RequestExit(false);
        return;
    }
    if (!FilmFrame)
        UAudioMixerBlueprintLibrary::StartRecordingOutput(this, float(length * dt + 1.));
    int local = 0;
    const auto& cut = *nl::tour::find(TourReel, FilmFrame, local);
    const auto beat = cut.beat;
    const double u = local / double(cut.frames - 1), eased = nl::ease(u);
    const bool last = local == cut.frames - 1;
    const auto ramp = [&](double a, double b) {
        return nl::ease(nl::clamp((local - a) / (b - a), 0., 1.));
    };
    const auto verifyCut = [&](bool ok, const TCHAR* intent) {
        if (!ok)
            UE_LOG(LogTemp, Error, TEXT("N219 TOUR BAD reel=%d frame=%d %s"), TourReel, FilmFrame, intent);
    };
    if (!local) {
        bBreakFraming = false;
        bFilmHide = false;
        bViewSet = false;
        if (beat != Beat::Escape)
            SetTestShot(FString(cut.scene));
        bFilmHide = cut.clean;
        bGuide = bHUD = bMusic = true;
        Scene.Climate.SnapNext = true;
        ToastTime = 0;
        KeyDelay = 0;
        UE_LOG(LogTemp, Display, TEXT("N219 TOUR CUT %d %s frames %d-%d page=%d"), int(beat), cut.scene,
               FilmFrame, FilmFrame + cut.frames - 1, int(Page));
    }
    nl::Commands cmd;
    cmd.view = ViewYaw;
    Gesture = {};
    SportKeys = {};
    bCourtHeld = bCourtTap = false;
    const int sportTake = beat == Beat::Penalty ? 1 : beat == Beat::Basket ? 2 : beat == Beat::Dash ? 3 : 0;
    if (sportTake) {
#include "TrailerSports.inl"
        if (last && beat == Beat::Penalty)
            verifyCut(Sports.goals > 0, TEXT("penalty did not score"));
        if (last && beat == Beat::Basket)
            verifyCut(Court.made > 0, TEXT("basket did not score"));
    } else if (TourReel == 2) {
#include "TourGate.inl"
    } else if (TourReel == 8) {
#include "TourSemester.inl"
    } else if (TourReel == 6) {
#include "TourChase.inl"
    } else if (TourReel == 7 && beat != Beat::Loadout) {
#include "TourRange.inl"
    } else {
#include "TourLife.inl"
    }
    DeltaFrame = dt;
    if (!bFilmProof || local == 0 || last || local % 15 == 7) {
        FScreenshotRequest::RequestScreenshot(TestDir / FString::Printf(TEXT("frame_%05d.png"), FilmFrame),
                                              false, false);
    }
    if (last) {
        const auto p = Sim->focus();
        UE_LOG(
            LogTemp, Display,
            TEXT(
                "N219 TOUR END %d %s at=%.1f/%.1f/%.1f page=%d drive=%d stage=%d breach=%d goals=%d basket=%d spar=%d hits=%d booms=%d damage=%d"),
            int(beat), cut.scene, p.p.x, p.p.z, p.h, int(Page), Sim->driving, Bikes.stage, Sim->breaches,
            Sports.goals, Court.made, Action.drill.points, Kit.impacts, Kit.booms, int(Damage.sites.size()));
    }
    ++FilmFrame;
}
