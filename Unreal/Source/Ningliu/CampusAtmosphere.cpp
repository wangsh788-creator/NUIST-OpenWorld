#include "NingliuScene.h"
#include "SportsHall.h"
#include "Engine/World.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/PointLight.h"
#include "Engine/SpotLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "ProceduralMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "Sound/SoundWaveProcedural.h"
#include "Components/AudioComponent.h"
#include "BreakAudio.inl"
#include "FieldAudio.inl"

#include "CampusClimate.inl"
#include "TowerLamps.inl"

void FNLScene::Sky() {
    UWorld* W = Host->GetWorld();
    Camera = W->SpawnActor<ACameraActor>();
    auto* V = Camera->GetCameraComponent();
    V->SetConstraintAspectRatio(false);
    V->SetFieldOfView(77.0f);
    FPostProcessSettings& P = V->PostProcessSettings;
    P.bOverride_AutoExposureMethod = 1;
    P.AutoExposureMethod = AEM_Manual;
    P.bOverride_AutoExposureApplyPhysicalCameraExposure = 1;
    P.AutoExposureApplyPhysicalCameraExposure = false;
    P.bOverride_AutoExposureBias = 1;
    P.AutoExposureBias = -0.14f;
    P.bOverride_BloomIntensity = 1;
    P.BloomIntensity = 0.235f;
    P.bOverride_VignetteIntensity = 1;
    P.VignetteIntensity = 0.29f;
    P.bOverride_AmbientOcclusionIntensity = 1;
    P.AmbientOcclusionIntensity = 1.05f;
    P.bOverride_AmbientOcclusionRadius = 1;
    P.AmbientOcclusionRadius = 120.0f;
    P.bOverride_AmbientOcclusionRadiusInWS = 1;
    P.AmbientOcclusionRadiusInWS = true;
    P.bOverride_MotionBlurAmount = 1;
    P.MotionBlurAmount = 0;
    P.bOverride_ColorSaturation = 1;
    P.ColorSaturation = FVector4(1.0, 1.0, 1.0, 1.047);
    P.bOverride_ColorContrast = 1;
    P.ColorContrast = FVector4(1.0, 1.0, 1.0, 1.035);
    P.bOverride_LensFlareIntensity = 1;
    P.LensFlareIntensity = 0.008f;
    V->PostProcessBlendWeight = 1;
    Dome = NewObject<UProceduralMeshComponent>(Host);
    Dome->SetupAttachment(Host->GetRootComponent());
    Dome->SetCastShadow(false);
    Dome->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Dome->SetCanEverAffectNavigation(false);
    FProcMeshSection S;
    constexpr int Cols = 80, Rows = 40;
    for (int j = 0; j <= Rows; j++)
        for (int i = 0; i <= Cols; i++) {
            double u = double(i) / Cols, v = double(j) / Rows;
            double az = nl::tau * (u - 0.5) + 0.45, lat = nl::halfTurn * (0.5 - v);
            FVector Dir(std::cos(lat) * std::cos(az), std::cos(lat) * std::sin(az), std::sin(lat));
            FProcMeshVertex A;
            A.Position = Dir * 924000;
            A.Normal = -Dir;
            A.UV0 = FVector2D(u, v);
            A.Color = FColor::White;
            A.Tangent = FProcMeshTangent(FVector(-std::sin(az), std::cos(az), 0.0), false);
            S.SectionLocalBox += A.Position;
            S.ProcVertexBuffer.Add(A);
            if (j && i) {
                uint32 a = uint32(j * (Cols + 1) + i);
                S.ProcIndexBuffer.Append({a - Cols - 2, a - 1, a, a - Cols - 2, a, a - Cols - 1});
            }
        }
    SkyMat = Material(TEXT("sky"));
    Dome->SetProcMeshSection(0, S);
    Dome->SetMaterial(0, SkyMat);
    Dome->SetRelativeLocation(World(nl::V{-1750, 340}, 9));
    Dome->RegisterComponent();
    Sun = W->SpawnActor<ADirectionalLight>();
    auto* D = CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
    D->SetMobility(EComponentMobility::Movable);
    D->SetCastShadows(true);
    D->SetAtmosphereSunLight(false);
    D->SetDynamicShadowDistanceMovableLight(14400);
    D->SetDynamicShadowCascades(3);
    D->SetCascadeDistributionExponent(2.39f);
    D->SetLightSourceAngle(1.55f);
    SkyLight = W->SpawnActor<ASkyLight>();
    auto* L = SkyLight->GetLightComponent();
    L->SetMobility(EComponentMobility::Movable);
    SkyLight->SetActorLocation(World(nl::V{-1984, 429}, 200));
    L->SkyDistanceThreshold = 478000;
    L->SetLowerHemisphereColor(FLinearColor(0.18f, 0.205f, 0.225f, 1));
    L->SetIntensity(1.04f);
    L->SetCastShadows(false);
    L->RecaptureSky();
    Fog = W->SpawnActor<AExponentialHeightFog>();
    auto* G = Fog->GetComponent();
    Fog->SetActorLocation(FVector(0, 0, -39));
    G->SetFogHeightFalloff(0.125f);
    G->SetFogMaxOpacity(0.945f);
    G->SetStartDistance(935);
    G->SetDirectionalInscatteringExponent(12.5f);
    for (int j = 0; j < 8; j++) {
        auto* A = W->SpawnActor<APointLight>();
        auto* Q = CastChecked<UPointLightComponent>(A->GetLightComponent());
        Q->SetMobility(EComponentMobility::Movable);
        Q->SetCastShadows(false);
        Q->SetAttenuationRadius(1580);
        Q->SetLightColor(FLinearColor(1, 0.736f, 0.451f));
        Q->SetIntensity(0);
        NearLights.Add(A);
    }
    // Dedicated court and entrance lights. Keep their positions fixed as
    // players cross between the two halls, without stealing street lights.
    const auto addHall = [&](double x, double y, double z, float flux, float radius, FLinearColor tint) {
        auto* A = W->SpawnActor<APointLight>();
        auto* Q = CastChecked<UPointLightComponent>(A->GetLightComponent());
        Q->SetMobility(EComponentMobility::Movable);
        Q->SetCastShadows(false);
        Q->SetAttenuationRadius(radius * 100.0f);
        Q->SetLightColor(tint);
        Q->SetIntensity(0);
        A->SetActorLocation(World(nl::hall::world(x, y), z));
        HallLights.Add(A);
        HallFlux.Add(flux);
    };
    const FLinearColor warmWhite(1.0f, 0.86f, 0.717f);
    for (double x : {-16.0, 0.0, 16.0})
        for (double y : {-24.0, 1.0})
            addHall(x, y, 11.0, 18000, 21.0, FLinearColor(1.0f, 0.97f, 0.946f));
    for (double x : {-23.0, -7.5, 7.5, 23.0})
        addHall(x, 45.0, 8.2, 13000, 16.4f, FLinearColor(0.951f, 0.987f, 1.0f));
    for (double x : {-14.45, 0.0, 14.45}) {
        addHall(x, -51.0, 10.2, 6300, 12.0, warmWhite);
        addHall(x, -64.1, 7.45, 4180, 9.6f, warmWhite);
    }
    for (double x : {-26.0, 26.0})
        addHall(x, -77.8, 5.28, 5710, 16.0, warmWhite);
    addHall(0.0, 22.4, 3.63, 1370, 6.0, warmWhite);
    // Four fixed pools of sodium light on the tiled street frontage.
    for (nl::V p :
         {nl::V{-2062.4, 441.4}, nl::V{-2074.8, 436.8}, nl::V{-2008.7, 434.9}, nl::V{-2021.1, 430.7}}) {
        auto* A = W->SpawnActor<APointLight>();
        auto* Q = CastChecked<UPointLightComponent>(A->GetLightComponent());
        Q->SetMobility(EComponentMobility::Movable);
        Q->SetCastShadows(false);
        Q->SetAttenuationRadius(1810.0f);
        Q->SetLightColor(FLinearColor(1.0f, 0.47f, 0.19f));
        Q->SetIntensity(0);
        A->SetActorLocation(World(p, 6.5));
        DormLights.Add(A);
    }
    for (int i = 0; i < 2; i++) {
        auto* A = W->SpawnActor<ASpotLight>();
        auto* Q = CastChecked<USpotLightComponent>(A->GetLightComponent());
        Q->SetMobility(EComponentMobility::Movable);
        Q->SetCastShadows(false);
        Q->SetAttenuationRadius(4600);
        Q->SetOuterConeAngle(28);
        Q->SetInnerConeAngle(11);
        Q->SetLightColor(FLinearColor(1, 0.96f, 0.85f));
        Q->SetIntensity(0);
        Headlamps.Add(A);
    }
}

void FNLScene::Light(const nl::Pose& Focus, double Time, double Rain, double Seconds, bool bCar, bool bBeams,
                     double Pitch) {
    if (std::abs(Time - LastLighting) > 0.075 || std::abs(LastRain - Rain) > 0.009) {
        LastLighting = Time;
        LastRain = Rain;
        const auto air = nl::weather::sample(Focus.p, Time, Rain, 0.0);
        Solar = air.solar;
        const double warm = air.gold;
        const double night = 1.0 - air.twilight;
        const bool moon = air.sunAltitude < -0.092;
        const double az = (moon ? air.moonAzimuth : air.sunAzimuth) * 360.0 / nl::tau + 180.0;
        const double degrees = std::max(2.0, (moon ? air.moonAltitude : air.sunAltitude) * 360.0 / nl::tau);
        Sun->SetActorRotation(FRotator(-degrees, az, 0));
        auto* D = Sun->GetLightComponent();
        const float amber = float(warm);
        D->SetLightColor(moon ? FLinearColor(0.41f, 0.59f, 1.0f)
                              : FLinearColor(1.0f, 0.94f - 0.38f * amber, 0.86f - 0.60f * amber));
        const double direct = Solar * (4.18 + 1.47 * std::max(0.0, std::sin(air.sunAltitude)));
        D->SetIntensity(float((direct + 0.305 * night) * (1.0 - 0.8 * Rain)));
        auto* L = SkyLight->GetLightComponent();
        L->SetIntensity(float(0.45 + Solar * (0.79 + Rain * 0.29)));
        L->SetLightColor(FLinearColor(0.52 + 0.48 * Solar, 0.65 + 0.34 * Solar, 1.0 - 0.11 * warm));
        if (!Climate.Live()) {
            SkyMat->SetVectorParameterValue(
                TEXT("Tint"),
                FLinearColor::LerpUsingHSV(FLinearColor(0.088f, 0.16f, 0.31f), FLinearColor::White, Solar));
            SkyMat->SetScalarParameterValue(TEXT("Dusk"), float(warm));
            SkyMat->SetScalarParameterValue(TEXT("Brightness"),
                                            float((1.82 - 0.76 * Rain) * (0.144 + 0.86 * Solar)));
        }
        auto* G = Fog->GetComponent();
        G->SetFogDensity(float(0.0097 + 0.018 * Rain + 0.017 * air.storm + 0.004 * night));
        G->SetFogInscatteringColor(FLinearColor(0.018 + 0.51 * Solar + 0.25 * warm,
                                                0.031 + 0.62 * Solar - 0.04 * warm,
                                                0.067 + 0.69 * Solar - 0.25 * warm));
        G->SetDirectionalInscatteringColor(FLinearColor(0.43f, 0.3f, 0.19f) * float(Solar * (1.0 - Rain)));
        Climate.TowerLevel(Solar);
        if (Glow)
            Glow->SetScalarParameterValue(TEXT("Emit"), float(0.36 + 4.8 * (1.0 - Solar) + Rain * 0.57));
        if (auto** M = Materials.Find(TEXT("signboard")))
            (*M)->SetScalarParameterValue(TEXT("Emit"), float(0.22 + 0.6 * (1 - Solar)));
        Camera->GetCameraComponent()->PostProcessSettings.AutoExposureBias =
            float(-0.16 + 0.58 * (1.0 - Solar) + 0.27 * Rain);
    }
    FVector focusPt = World(Focus);
    if (Seconds - LastLampRefresh > 0.38 || Seconds < LastLampRefresh ||
        (focusPt - LastFocus).SizeSquared() > 1620000) {
        LastFocus = focusPt;
        LastLampRefresh = Seconds;
        for (int i = 0; i < HallLights.Num(); ++i) {
            auto* L = HallLights[i];
            const double distance = (L->GetActorLocation() - focusPt).Size() * 0.01;
            const double fade = nl::ease((99.0 - distance) / 44.0);
            L->GetLightComponent()->SetIntensity(float(HallFlux[i] * fade * (1.0 - 0.73 * Solar)));
        }
        for (auto* lamp : DormLights) {
            const double d = (lamp->GetActorLocation() - focusPt).Size() * 0.01;
            const double fade = nl::ease((115.0 - d) / 52.0) * nl::ease((0.72 - Solar) / 0.52);
            lamp->GetLightComponent()->SetIntensity(float(22900.0 * fade));
        }
        TArray<TPair<float, FVector>, TInlineAllocator<64>> Nearby;
        if (Solar < 0.92 || Rain > 0.675)
            for (FVector p : LampPoints) {
                double d = (p - focusPt).SizeSquared();
                if (d < 7250.0 * 7250.0)
                    Nearby.Emplace(float(d), p);
            }
        Nearby.Sort([](const auto& Left, const auto& Right) { return Left.Key < Right.Key; });
        for (int j = 0; j < NearLights.Num(); j++) {
            if (Nearby.IsValidIndex(j))
                NearLights[j]->SetActorLocation(Nearby[j].Value);
            NearLights[j]->GetLightComponent()->SetIntensity(
                Nearby.IsValidIndex(j) ? float(7150.0 * (1.0 - Solar + 0.3 * Rain)) : 0.0f);
        }
    }
    for (int j = 0; j < Headlamps.Num(); j++) {
        const bool bOn = bCar && (Solar < 0.63 || bBeams || Rain > 0.5 || Focus.h < -0.23);
        auto* Lamp = Headlamps[j];
        if (bOn)
            Lamp->SetActorLocationAndRotation(
                World(Focus.p + nl::front(Focus.ang) * 2.23 + nl::right(Focus.ang) * (j == 0 ? -0.65 : 0.65),
                      Focus.h + 0.81),
                FRotator(FMath::RadiansToDegrees(Pitch) - 5.8,
                         FMath::RadiansToDegrees(Focus.ang) + (j == 0 ? -4.0 : 4.0), 0));
        Lamp->GetLightComponent()->SetIntensity(bOn ? float(5280.0 + 1380.0 * (1.0 - Solar) + 760.0 * Rain)
                                                    : 0.0f);
    }
}

void FNLScene::View(FVector Eye, FVector Aim, double Fov, double Roll) {
    if (!Camera)
        return;
    FRotator R = (Aim - Eye).Rotation();
    R.Roll = Roll;
    Camera->SetActorLocationAndRotation(Eye, R);
    Camera->GetCameraComponent()->SetFieldOfView(float(Fov));
    Dome->SetWorldLocation(Eye);
}

void FNLScene::Quality(int Index) {
    auto Set = [](const TCHAR* Key, int Value) {
        if (auto* V = IConsoleManager::Get().FindConsoleVariable(Key))
            V->Set(Value, ECVF_SetByGameSetting);
    };
    Set(TEXT("r.ScreenPercentage"), Index == 0 ? 70 : Index == 1 ? 86 : 100);
    Set(TEXT("r.ShadowQuality"), Index == 0 ? 2 : Index == 1 ? 3 : 4);
    Set(TEXT("r.MaxAnisotropy"), Index == 0 ? 4 : 8);
    Set(TEXT("r.SSR.Quality"), Index == 0 ? 0 : 2);
    if (Sun) {
        auto* D = CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
        D->SetDynamicShadowDistanceMovableLight(Index == 0 ? 6300 : Index == 1 ? 11200 : 15900);
        D->SetDynamicShadowCascades(Index == 0 ? 2 : 3);
    }
    for (auto* M : FarTrees)
        M->SetCullDistances(Index == 0 ? 50000 : 94000, Index == 0 ? 57000 : Index == 1 ? 112000 : 156000);
}

USoundWave* FNLScene::Wave(const FString& Name, bool bLoop) {
    if (auto** Found = Waves.Find(Name))
        return *Found;
    FString Path = FString::Printf(TEXT("/Game/Runtime/Audio/%s.%s"), *Name, *Name);
    USoundWave* S = Pin(LoadObject<USoundWave>(nullptr, *Path));
    if (S)
        S->bLooping = bLoop;
    Waves.Add(Name, S);
    return S;
}

void FNLScene::PreloadCues() {
    if (bSilent)
        return;
    nl::breakaudio::prepare();
    nl::fieldaudio::prepare();
    for (const TCHAR* Cue :
         {TEXT("step"),   TEXT("step_alt"), TEXT("grass"),   TEXT("splash"), TEXT("swing"),   TEXT("touch"),
          TEXT("bounce"), TEXT("swish"),    TEXT("scuff"),   TEXT("guard"),  TEXT("shutter"), TEXT("horn"),
          TEXT("latch"),  TEXT("stamp"),    TEXT("message"), TEXT("timber"), TEXT("panel"),   TEXT("masonry"),
          TEXT("bell"),   TEXT("start"),    TEXT("next"),    TEXT("arrive"), TEXT("xie"),     TEXT("pass"),
          TEXT("return"), TEXT("door"),     TEXT("close")})
        Wave(Cue, false);
    for (const TCHAR* Cue :
         {TEXT("campus"), TEXT("train"), TEXT("car"), TEXT("bus"), TEXT("bike"), TEXT("music"), TEXT("rain")})
        Wave(Cue, true);
}

static double PlayCampusTransient(AActor* Host, const nl::breakaudio::PCM& Samples, double Level,
                                  TWeakObjectPtr<UAudioComponent> (&Voices)[2], float Tail) {
    if (Samples.empty())
        return 0.0;
    auto* Waveform = NewObject<USoundWaveProcedural>();
    Waveform->NumChannels = 1;
    Waveform->SetSampleRate(nl::breakaudio::Rate);
    Waveform->bLooping = false;
    // The procedural FIFO can enter the mix on the preceding mini-block.
    // Add five milliseconds here, outside the reference wave used in tests.
    constexpr int32 head = nl::breakaudio::Rate / 200;
    const int16 silence[head] = {};
    Waveform->Duration = float(Samples.size() + head) / nl::breakaudio::Rate;
    Waveform->QueueAudio(reinterpret_cast<const uint8*>(silence), sizeof(silence));
    Waveform->QueueAudio(reinterpret_cast<const uint8*>(Samples.data()), int32(Samples.size() * sizeof(int16)));
    auto* Voice = UGameplayStatics::SpawnSound2D(Host, Waveform, float(std::min(Level, 1.0)));
    if (!Voice)
        return 0.0;
    // An exhausted procedural FIFO emits silence. Explicitly retire its
    // auto-destroy component, retaining only one quieter overlapping tail.
    Voice->StopDelayed(Waveform->Duration + 0.09f);
    if (auto* Old = Voices[1].Get())
        Old->Stop();
    if (auto* Last = Voices[0].Get())
        Last->SetVolumeMultiplier(Tail * Last->VolumeMultiplier);
    Voices[1] = Voices[0];
    Voices[0] = Voice;
    return Waveform->Duration;
}

double FNLScene::BreakSound(nl::BreakCue Cue, double Speed, double Level, uint32 Variant) {
    if (bSilent || !Host || !std::isfinite(Level) || Level < 0.001)
        return 0.0;
    return PlayCampusTransient(Host, nl::breakaudio::render(Cue, Speed, Variant), Level, BreakVoices, 0.22f);
}

void FNLScene::FieldSound(nl::fieldaudio::Event Event, double Volume) {
    if (bSilent || !Host)
        return;
    const double Level = nl::fieldaudio::level(Event, Volume, RailVoice && RailVoice->IsPlaying());
    if (Level < 0.001)
        return;
    PlayCampusTransient(Host, nl::fieldaudio::clip(Event.cue, Event.take), Level, FieldVoices, 0.67f);
}

void FNLScene::StopFieldSounds() {
    for (auto& Voice : FieldVoices) {
        if (auto* C = Voice.Get())
            C->Stop();
        Voice.Reset();
    }
}

void FNLScene::StopBreakSounds() {
    for (auto& Voice : BreakVoices) {
        if (auto* C = Voice.Get())
            C->Stop();
        Voice.Reset();
    }
}

void FNLScene::SyncRail(bool aboard, bool running) {
    for (auto* C : {RailVoice, RailMotor})
        if (C && C->IsPlaying()) {
            if (!aboard) {
                C->Stop();
                continue;
            }
            if ((C->GetPlayState() == EAudioComponentPlayState::Paused) == running)
                C->SetPaused(!running);
        }
}

double FNLScene::Sound(const FString& Clip, double Level, double Rate, double Offset) {
    if (bSilent || !Host || Level < 0.001 || Rate <= 0.0)
        return 0.0;
    USoundWave* S = Wave(Clip, false);
    if (!S)
        return 0.0;
    const bool voice = Clip == TEXT("next") || Clip == TEXT("arrive") || Clip == TEXT("xie") ||
                       Clip == TEXT("pass") || Clip == TEXT("return");
    if (voice || Clip == TEXT("door") || Clip == TEXT("close")) {
        UAudioComponent*& C = voice ? RailVoice : RailMotor;
        if (!C)
            C = Pin(UGameplayStatics::SpawnSound2D(Host, S, float(Level), float(Rate), float(Offset), nullptr,
                                                   false, false));
        else {
            C->Stop();
            C->SetSound(S);
            C->SetVolumeMultiplier(float(Level));
            C->SetPitchMultiplier(float(Rate));
            C->SetPaused(false);
            C->Play(float(Offset));
        }
    } else
        UGameplayStatics::PlaySound2D(Host, S, float(Level), float(Rate));
    return std::max(0.0, (S->GetDuration() - Offset) / Rate);
}

void FNLScene::Loop(const FString& Clip, double Level, double Rate) {
    if (bSilent || !Host)
        return;
    UAudioComponent*& C = Tracks.FindOrAdd(Clip);
    if (!C) {
        if (Level > 0.001)
            if (USoundWave* S = Wave(Clip, true))
                C = Pin(UGameplayStatics::SpawnSound2D(Host, S, float(Level), float(Rate), 0, nullptr, false,
                                                       false));
        return;
    }
    const bool paused = C->GetPlayState() == EAudioComponentPlayState::Paused;
    if (Level <= 0.001) {
        if (!paused && C->IsPlaying())
            C->SetPaused(true);
        return;
    }
    if (std::abs(C->VolumeMultiplier - float(Level)) > 0.0005f)
        C->SetVolumeMultiplier(float(Level));
    if (std::abs(C->PitchMultiplier - float(Rate)) > 0.001f)
        C->SetPitchMultiplier(float(Rate));
    if (paused)
        C->SetPaused(false);
    else if (!C->IsPlaying())
        C->Play();
}

void FNLScene::Mute() {
    StopBreakSounds();
    StopFieldSounds();
    SyncRail(false, false);
    for (auto& Track : Tracks)
        if (Track.Value)
            Track.Value->SetPaused(true);
}

void FNLScene::Clear() {
    Climate.Stop();
    StopBreakSounds();
    StopFieldSounds();
    SyncRail(false, false);
    RailVoice = RailMotor = nullptr;
    Waves.Empty();
    for (auto& Track : Tracks)
        if (Track.Value)
            Track.Value->Stop();
    Tracks.Empty();
    Keep.Empty();
}
