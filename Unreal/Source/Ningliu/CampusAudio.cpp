#include "NingliuMode.h"
#include "CampusReadings.h"

void ANingliuMode::UpdateAudio(double Dt) {
    if ((bTest && !bAudioCheck && !bBreakFilm && !bTrailer && !bKitFilm && !TourReel) || Scene.bSilent)
        return;
    double v = SoundVolume;
    const bool music =
        Page == ENLPage::Home || Page == ENLPage::Profile || (!bGameStarted && Page == ENLPage::Help);
    const bool running = Page == ENLPage::Play;
    const bool aboard = bRide && bGameStarted && !music && v > 0.001;
    const int id = Train->announcement;
    if (Page != ENLPage::Help)
        Train->announcement = 0;
    Scene.SyncRail(aboard, running);
    if (!aboard)
        AnnouncementTime = 0.0;
    else if (running) {
        AnnouncementTime = std::max(0.0, AnnouncementTime - Dt);
        if (id >= 1 && id <= 7) {
            const TCHAR* Names[] = {TEXT(""),    TEXT("next"),   TEXT("arrive"), TEXT("pass"),
                                    TEXT("xie"), TEXT("return"), TEXT("door"),   TEXT("close")};
            double duration = Scene.Sound(Names[id], v * (id >= 6 ? 0.45 : 0.81));
            if (id <= 5)
                AnnouncementTime = duration;
        }
    }
    if (!music && !running && Page != ENLPage::Photo)
        v *= 0.24;
    const double duck = AnnouncementTime > 0 ? 0.4 : 1.0;
    Scene.Loop(TEXT("music"), bMusic ? v * (music ? 0.67 : bRide ? 0.19 : 0.055) * duck : 0);
    const bool sheltered = Record.inside() || School.active() || City.covered(Sim->focus());
    Scene.Loop(TEXT("campus"), music ? 0
                                     : v *
                                           (bRide               ? 0.055
                                            : Line.state.aboard ? 0.185
                                            : sheltered         ? 0.139
                                            : Sim->driving >= 0 ? 0.29
                                                                : 0.61) *
                                           (1.0 - Weather * 0.5));
    Scene.Loop(TEXT("rain"), music ? 0
                                   : v * 0.59 * Weather *
                                         (bRide               ? 0.27
                                          : Line.state.aboard ? 0.39
                                          : sheltered         ? 0.29
                                                              : 1.0));
    Scene.Loop(TEXT("train"), running && bRide ? v * (0.15 + Train->speed * 0.021) * duck : 0,
               0.68 + Train->speed * 0.026);
    const int drive = Sim->driving;
    const bool walkingBike = drive >= 0 && Bikes.pushing(*Sim);
    for (int j = 0; j < 3; j++) {
        if (j == 1 && Line.state.aboard) {
            Scene.Loop(TEXT("bus"), running ? v * (0.137 + std::min(0.211, Line.speed() * 0.026)) : 0.0,
                       0.7 + Line.speed() * 0.049);
            continue;
        }
        const bool active =
            drive >= 0 && int(Sim->cars[drive].type) == j && !Sim->inWater && running && !walkingBike;
        const double rate =
            active
                ? nl::clamp((j == 0 ? 0.66 : 0.7) + std::abs(Sim->cars[drive].speed) * (j == 2 ? 0.074 : 0.049),
                            0.64, j == 0 ? 2.1 : 1.82)
                : 1;
        Scene.Loop(j == 0 ? TEXT("car") : j == 1 ? TEXT("bus") : TEXT("bike"), active ? v * 0.53 : 0.0, rate);
    }
    if (!running) {
        Foot.reset();
        return;
    }
    using Step = nl::StepClock::Mode;
    Step kind = Step::Rest;
    double phase = Sim->cadence;
    if (Record.inside()) {
        if (Record.speed > 0.3) {
            phase = Record.gait;
            kind = Step::Office;
        }
    } else if (!bRide && !Line.state.aboard && !Flight.flying) {
        if (walkingBike && std::abs(Sim->cars[drive].speed) > 0.26) {
            phase = Sim->cars[drive].spin * 0.245 * nl::tau / 1.55;
            kind = Step::Push;
        } else if (drive < 0 && Sim->motion > 0.33) {
            if (Sim->inWater)
                kind = Step::Wade;
            else if (Sim->posture.mode() == 2)
                kind = Step::Crawl;
            else if (Sim->posture.mode() == 1)
                kind = Step::Crouch;
            else if (Sim->onFloor)
                kind = School.active() ? Step::Indoor : Step::Walk;
        }
    }
    if (Foot.contact(kind, phase)) {
        const auto floor = City.ground(Sim->focus().p, Sim->focus().h);
        const bool turf = (kind == Step::Walk || kind == Step::Push) && floor.road < 0 && !floor.track &&
                          !floor.platform && !nl::CourtPlay::available(Sim->focus()) && floor.h < 0.15;
        const TCHAR* cue = kind == Step::Wade ? TEXT("splash")
                           : (turf || kind == Step::Crawl)
                               ? TEXT("grass")
                               : ((SampleCount++) % 2 ? TEXT("step") : TEXT("step_alt"));
        const double gain = kind == Step::Crawl                            ? 0.088
                            : kind == Step::Crouch                         ? 0.142
                            : (kind == Step::Wade || kind == Step::Office) ? 0.18
                                                                           : 0.31;
        const double rate = kind == Step::Crawl ? 0.826 : kind == Step::Crouch ? 0.944 : 1.0;
        Scene.Sound(cue, v * gain, bAudioCheck ? 1.0 : rate * (0.96 + 0.082 * FMath::FRand()));
        if (bAudioCheck)
            UE_LOG(LogTemp, Display, TEXT("AUDIO SYNC %d %s phase %.5f"), TestFrame, cue, phase);
    }
    if (Record.inside())
        return;
    if (Sim->enteredWater) {
        Sim->enteredWater = false;
        Scene.Sound(TEXT("splash"), 0.72 * v);
    }
    int h = int(Sim->skytime / 60);
    if (!bSandbox && h != LastHour && h > 6 && h <= 21 && !bRide)
        Scene.Sound(TEXT("bell"), 0.27 * v);
    LastHour = h;
}
