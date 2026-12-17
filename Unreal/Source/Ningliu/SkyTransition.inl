// Sky images are generated on a worker, then cross-faded between two textures.
struct FNLSkyImage {
    TSharedPtr<const nl::weather::Atlas, ESPMode::ThreadSafe> Clouds;
    nl::weather::SkyFrame Frame;
    FUpdateTextureRegion2D Area;

    FNLSkyImage(nl::V Point, nl::V Travel, double Time, double Rain, double Clock)
        : Frame(Point, Travel, Time, Rain, Clock), Area(0, 0, 0, 0, Frame.width, Frame.height) {}
};

bool FNLClimate::Settled(double Seconds) const {
    if (!Front || Seconds < Transition)
        return false;
    const auto& frame = Front->Frame;
    return std::abs(std::remainder(frame.minutes - RequestedTime, 1440.0)) <= 5.0 &&
           std::abs(frame.rain - RequestedRain) <= 0.043 &&
           (frame.position - RequestedPoint).size2() <= 90000.0 &&
           (!Fast || (!Work.IsValid() && Seconds - Transition >= Duration));
}

void FNLClimate::Sky(FNLScene& Scene, nl::V At, double Time, double Rain, double Clock, double Seconds,
                     int Quality) {
    if (!Scene.SkyMat)
        return;
    const double period = Quality == 0 ? 1.36 : Quality == 1 ? 0.84 : 0.57;
    const double gap = std::abs(std::remainder(Time - RequestedTime, 1440.0));
    const bool jump =
        gap > 5.0 || Clock < RequestedClock || Seconds < Transition || (At - RequestedPoint).size2() > 90000.0;
    const bool changing = std::abs(Rain - RequestedRain) > 0.043;
    // The validation clock and recorded timelines can rewind by many minutes.
    // Finish the old blend once. Leaving its start in the future would keep
    // discarding every new image before it can reach the GPU.
    if (Seconds < Transition)
        Transition = Seconds - Duration;
    const double weight = nl::clamp((Seconds - Transition) / Duration, 0.0, 1.0);
    if ((jump || changing) && Duration > 0.16 && weight < 0.999) {
        Duration = 0.15;
        Transition = Seconds - weight * Duration;
    }
    const bool complete = weight > 0.999 || !Front || jump;
    const auto paint = [&]() {
        Fast = jump || changing;
        RequestedTime = Time;
        RequestedRain = Rain;
        RequestedPoint = At;
        RequestedClock = Clock;
        auto next = MakeShared<FNLSkyImage, ESPMode::ThreadSafe>(At, Movement.clouds, Time, Rain, Clock);
        if (Front)
            next->Clouds = Front->Clouds;
        Work = Async(EAsyncExecution::ThreadPool, [next]() -> FSkyPtr {
            if (!next->Clouds)
                next->Clouds = MakeShared<nl::weather::Atlas, ESPMode::ThreadSafe>();
            next->Frame.paint(*next->Clouds);
            return next;
        });
    };
    const bool cut = SnapNext;
    SnapNext = false;
    if (cut) {
        // Only the deterministic recorder may wait here. Render the actual
        // weather of this shot, never a worker result from the previous shot.
        if (Work.IsValid())
            (void)Work.Consume();
        paint();
        Fast = false;
    }
    if (cut || (complete && Work.IsValid() && Work.IsReady())) {
        const auto next = Work.Consume();
        // Drop an obsolete background job after a time, map or save jump.
        if (cut || !jump) {
            const auto& image = next->Frame;
            if (!Front) {
                for (int i = 0; i < 2; ++i) {
                    auto* texture =
                        Scene.Pin(UTexture2D::CreateTransient(image.width, image.height, PF_B8G8R8A8));
                    if (!texture)
                        return;
                    Textures[i] = texture;
                    texture->SRGB = true;
                    texture->NeverStream = true;
                    texture->Filter = TF_Bilinear;
                    texture->AddressX = TA_Wrap;
                    texture->AddressY = TA_Clamp;
                    auto& mip = texture->GetPlatformData()->Mips[0];
                    void* dst = mip.BulkData.Lock(LOCK_READ_WRITE);
                    FMemory::Memcpy(dst, image.data.data(), image.data.size() * sizeof(uint32));
                    mip.BulkData.Unlock();
                    texture->UpdateResource();
                }
                Scene.SkyMat->SetTextureParameterValue(TEXT("Pattern"), Textures[0]);
                Scene.SkyMat->SetTextureParameterValue(TEXT("DuskMap"), Textures[1]);
                Scene.SkyMat->SetVectorParameterValue(TEXT("Tint"), FLinearColor::White);
                Transition = Seconds - period;
                Duration = period;
            } else {
                Target = 1 - Target;
                // The render command owns the frame, including its region
                // and backing bytes. It can outlive the game-thread scene.
                Textures[Target]->UpdateTextureRegions(
                    0, 1, &next->Area, image.width * 4, 4, reinterpret_cast<uint8*>(next->Frame.data.data()),
                    [hold = next](uint8*, const FUpdateTextureRegion2D*) { (void)hold; });
                Duration = Fast ? 0.15 : period;
                Transition = cut ? Seconds - Duration : Seconds;
            }
            Front = next;
            Scene.SkyMat->SetScalarParameterValue(
                TEXT("Brightness"), float(1.17 + 0.47 * image.air.solar - 0.24 * image.air.storm));
        }
    }
    if (Front) {
        const double f = nl::clamp((Seconds - Transition) / Duration, 0.0, 1.0);
        const double blend = Target == 1 ? f : 1.0 - f;
        if (std::abs(PreviousBlend - blend) > 0.0001) {
            PreviousBlend = blend;
            Scene.SkyMat->SetScalarParameterValue(TEXT("Dusk"), float(blend));
        }
    }
    if (!cut && !Work.IsValid() && (!Front || jump || changing || Clock - RequestedClock >= period))
        paint();
}
