// Run the real UE mixer into its offline output, never the OS mixer.
// No live input, save writes, home-directory audio or microphone access.
#include "NingliuMode.h"
#include "AudioMixerBlueprintLibrary.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/PlatformMisc.h"

void ANingliuMode::AudioProbe() {
    if (!bTest || !bAudioCheck)
        return;
    const int t = ++TestFrame;
    constexpr double dt = 1.0 / 30.0;
    if (t == 1) {
        bMusic = false;
        SoundVolume = 0.96;
        bSandbox = true;
        UAudioMixerBlueprintLibrary::StartRecordingOutput(this, 31.0f);
    }
    if (t == 15 || t == 567) {
        Scene.Sound(TEXT("shutter"), 0.62);
        UE_LOG(LogTemp, Display, TEXT("AUDIO SYNC %d shutter"), t);
    }
    if (t == 36) {
        Start(false);
        bSandbox = true;
        UE_LOG(LogTemp, Display, TEXT("AUDIO SYNC %d next"), t);
    }
    if (t == 72)
        Open(ENLPage::Pause);
    if (t == 102)
        Open(ENLPage::Play);
    if (t == 115) {
        Train->time = Train->duration - 3.5;
        UE_LOG(LogTemp, Display, TEXT("AUDIO PROBE approach"));
    }
    if (t >= 36 && t < 292 && Page == ENLPage::Play) {
        Train->tick(dt, true);
        if (Train->announcement == 2)
            UE_LOG(LogTemp, Display, TEXT("AUDIO SYNC %d arrive"), t);
        if (Train->announcement == 6)
            UE_LOG(LogTemp, Display, TEXT("AUDIO SYNC %d door"), t);
    }
    if (t == 290) {
        Train->leave();
        UE_LOG(LogTemp, Display, TEXT("AUDIO SYNC %d close"), t);
    }
    if (t >= 292 && t < 367)
        Train->tick(dt, true);
    if (t == 367) {
        bRide = false;
        bFirst = false;
        Train->phase = nl::S8::Gone;
        Sim->place(nl::hall::court(-3.0, -5.0), -nl::hall::angle, 0.062);
        Sim->cadence = 0.0;
        ViewYaw = Sim->player.ang;
        LastHour = int(Sim->skytime / 60.0);
    }
    if (t >= 367 && t < 435) {
        nl::Commands cmd;
        cmd.throttle = 1;
        cmd.view = ViewYaw;
        cmd.sprint = t >= 405;
        Sim->tick(dt, cmd);
    }
    if (t == 435) {
        Sim->place(nl::hall::court(0, 6.0), -nl::hall::angle, 0.062);
        ViewYaw = Sim->player.ang;
        ToggleCourt();
    }
    if (t >= 435 && t < 555) {
        nl::Commands cmd;
        bCourtTap = t == 450;
        bCourtHeld = bCourtTap || (Court.charging() && Court.power < Court.ideal - 0.004);
        CourtTick(dt, cmd);
        if (Court.sound.swish)
            UE_LOG(LogTemp, Display, TEXT("AUDIO SYNC %d swish"), t);
        if (Court.sound.level > 0.001)
            UE_LOG(LogTemp, Display, TEXT("AUDIO SYNC %d bounce pitch %.5f"), t, Court.sound.pitch);
    }
    if (t == 555)
        Court.stop();
    if (t >= 608 && t < 832) {
        constexpr int spacing = 56;
        const int which = (t - 608) / spacing;
        const int off = (t - 608) % spacing;
        if (off == 0) {
            const TCHAR* drive[] = {TEXT("breaktree"), TEXT("breakthin"), TEXT("breakwall"),
                                    TEXT("breakfence")};
            const TCHAR* names[] = {TEXT("timber"), TEXT("glass"), TEXT("masonry"), TEXT("metal")};
            if (DriveImpact(drive[which])) {
                const auto& site = Damage.sites.back();
                const auto samples =
                    nl::breakaudio::render(nl::BreakCue(which), site.speed, uint32(site.index));
                const TArrayView<const uint8> bytes(reinterpret_cast<const uint8*>(samples.data()),
                                                    int32(2 * samples.size()));
                if (FFileHelper::SaveArrayToFile(bytes, *(TestDir / (FString(names[which]) + TEXT(".pcm")))))
                    UE_LOG(LogTemp, Display, TEXT("AUDIO SHATTER %d %s"), t, names[which]);
            }
        } else {
            const float angle = BreakView.TreeTilt(0);
            DamageStep(dt);
            if (which == 0 && off <= 26 && angle < 85.5f && BreakView.TreeTilt(0) >= 85.5f)
                UE_LOG(LogTemp, Display, TEXT("AUDIO LAND %d"), t);
        }
    }
    if (t == 849) {
        UAudioMixerBlueprintLibrary::StopRecordingOutputToAnyPath(this, EAudioRecordingExportType::WavFile,
                                                                  TEXT("mix"), TestDir);
        UE_LOG(LogTemp, Display, TEXT("AUDIO PROBE DONE %d frames"), t);
    }
    if (t == 881)
        FPlatformMisc::RequestExit(false);
}
