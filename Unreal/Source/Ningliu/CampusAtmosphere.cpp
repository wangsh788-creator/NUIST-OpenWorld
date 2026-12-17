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

void FNLScene::Sky(){
    UWorld* W=Host->GetWorld();
    Camera=W->SpawnActor<ACameraActor>();auto* V=Camera->GetCameraComponent();
    V->SetConstraintAspectRatio(false);V->SetFieldOfView(77.f);
    FPostProcessSettings& P=V->PostProcessSettings;
    P.bOverride_AutoExposureMethod=1;P.AutoExposureMethod=AEM_Manual;
    P.bOverride_AutoExposureApplyPhysicalCameraExposure=1;P.AutoExposureApplyPhysicalCameraExposure=false;
    P.bOverride_AutoExposureBias=1;P.AutoExposureBias=-.14f;
    P.bOverride_BloomIntensity=1;P.BloomIntensity=.235f;
    P.bOverride_VignetteIntensity=1;P.VignetteIntensity=.29f;
    P.bOverride_AmbientOcclusionIntensity=1;P.AmbientOcclusionIntensity=1.05f;
    P.bOverride_AmbientOcclusionRadius=1;P.AmbientOcclusionRadius=120.f;
    P.bOverride_AmbientOcclusionRadiusInWS=1;P.AmbientOcclusionRadiusInWS=true;
    P.bOverride_MotionBlurAmount=1;P.MotionBlurAmount=0;
    P.bOverride_ColorSaturation=1;P.ColorSaturation=FVector4(1.,1.,1.,1.047);
    P.bOverride_ColorContrast=1;P.ColorContrast=FVector4(1.,1.,1.,1.035);
    P.bOverride_LensFlareIntensity=1;P.LensFlareIntensity=.008f;
    V->PostProcessBlendWeight=1;
    Dome=NewObject<UProceduralMeshComponent>(Host);
    Dome->SetupAttachment(Host->GetRootComponent());Dome->SetCastShadow(false);
    Dome->SetCollisionEnabled(ECollisionEnabled::NoCollision);Dome->SetCanEverAffectNavigation(false);
    FProcMeshSection S;constexpr int Cols=80,Rows=40;
    for(int j=0;j<=Rows;j++)for(int i=0;i<=Cols;i++){
        double u=double(i)/Cols,v=double(j)/Rows;
        double az=nl::tau*(u-.5)+.45,lat=nl::halfTurn*(.5-v);
        FVector Dir(std::cos(lat)*std::cos(az),std::cos(lat)*std::sin(az),std::sin(lat));
        FProcMeshVertex A;A.Position=Dir*924000;A.Normal=-Dir;A.UV0=FVector2D(u,v);A.Color=FColor::White;
        A.Tangent=FProcMeshTangent(FVector(-std::sin(az),std::cos(az),0.),false);
        S.SectionLocalBox+=A.Position;S.ProcVertexBuffer.Add(A);
        if(j&&i){
            uint32 a=uint32(j*(Cols+1)+i);
            S.ProcIndexBuffer.Append({a-Cols-2,a-1,a,a-Cols-2,a,a-Cols-1});
        }
    }
    SkyMat=Material(TEXT("sky"));Dome->SetProcMeshSection(0,S);Dome->SetMaterial(0,SkyMat);
    Dome->SetRelativeLocation(World(nl::V{-1750,340},9));Dome->RegisterComponent();
    Sun=W->SpawnActor<ADirectionalLight>();auto* D=CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
    D->SetMobility(EComponentMobility::Movable);D->SetCastShadows(true);D->SetAtmosphereSunLight(false);
    D->SetDynamicShadowDistanceMovableLight(14400);D->SetDynamicShadowCascades(3);
    D->SetCascadeDistributionExponent(2.39f);D->SetLightSourceAngle(1.55f);
    SkyLight=W->SpawnActor<ASkyLight>();auto* L=SkyLight->GetLightComponent();
    L->SetMobility(EComponentMobility::Movable);SkyLight->SetActorLocation(World(nl::V{-1984,429},200));
    L->SkyDistanceThreshold=478000;L->SetLowerHemisphereColor(FLinearColor(.18f,.205f,.225f,1));
    L->SetIntensity(1.04f);L->SetCastShadows(false);L->RecaptureSky();
    Fog=W->SpawnActor<AExponentialHeightFog>();auto* G=Fog->GetComponent();
    Fog->SetActorLocation(FVector(0,0,-39));G->SetFogHeightFalloff(.125f);
    G->SetFogMaxOpacity(.945f);G->SetStartDistance(935);G->SetDirectionalInscatteringExponent(12.5f);
    for(int j=0;j<8;j++){
        auto* A=W->SpawnActor<APointLight>();auto* Q=CastChecked<UPointLightComponent>(A->GetLightComponent());
        Q->SetMobility(EComponentMobility::Movable);Q->SetCastShadows(false);Q->SetAttenuationRadius(1580);
        Q->SetLightColor(FLinearColor(1,.736f,.451f));Q->SetIntensity(0);NearLights.Add(A);
    }
    // Dedicated court and entrance lights. Keep their positions fixed as
    // players cross between the two halls, without stealing street lights.
    const auto addHall=[&](double x,double y,double z,float flux,float radius,FLinearColor tint){
        auto* A=W->SpawnActor<APointLight>();auto* Q=CastChecked<UPointLightComponent>(A->GetLightComponent());
        Q->SetMobility(EComponentMobility::Movable);Q->SetCastShadows(false);
        Q->SetAttenuationRadius(radius*100.f);Q->SetLightColor(tint);Q->SetIntensity(0);
        A->SetActorLocation(World(nl::hall::world(x,y),z));
        HallLights.Add(A);HallFlux.Add(flux);
    };
    const FLinearColor warmWhite(1.f,.86f,.717f);
    for(double x:{-16.,0.,16.})for(double y:{-24.,1.})addHall(x,y,11.,18000,21.,FLinearColor(1.f,.97f,.946f));
    for(double x:{-23.,-7.5,7.5,23.})addHall(x,45.,8.2,13000,16.4f,FLinearColor(.951f,.987f,1.f));
    for(double x:{-14.45,0.,14.45}){
        addHall(x,-51.,10.2,6300,12.,warmWhite);
        addHall(x,-64.1,7.45,4180,9.6f,warmWhite);
    }
    for(double x:{-26.,26.})addHall(x,-77.8,5.28,5710,16.,warmWhite);
    addHall(0.,22.4,3.63,1370,6.,warmWhite);
    // Four fixed pools of sodium light on the tiled street frontage.
    for(nl::V p:{nl::V{-2062.4,441.4},nl::V{-2074.8,436.8},nl::V{-2008.7,434.9},nl::V{-2021.1,430.7}}){
        auto* A=W->SpawnActor<APointLight>();auto* Q=CastChecked<UPointLightComponent>(A->GetLightComponent());
        Q->SetMobility(EComponentMobility::Movable);Q->SetCastShadows(false);
        Q->SetAttenuationRadius(1810.f);Q->SetLightColor(FLinearColor(1.f,.47f,.19f));
        Q->SetIntensity(0);A->SetActorLocation(World(p,6.5));DormLights.Add(A);
    }
    for(int i=0;i<2;i++){
        auto* A=W->SpawnActor<ASpotLight>();auto* Q=CastChecked<USpotLightComponent>(A->GetLightComponent());
        Q->SetMobility(EComponentMobility::Movable);Q->SetCastShadows(false);Q->SetAttenuationRadius(4600);
        Q->SetOuterConeAngle(28);Q->SetInnerConeAngle(11);Q->SetLightColor(FLinearColor(1,.96f,.85f));Q->SetIntensity(0);Headlamps.Add(A);
    }
}
void FNLScene::Light(const nl::Pose& Focus,double Time,double Rain,double Seconds,bool bCar,bool bBeams,double Pitch){
    if(std::abs(Time-LastLighting)>.075||std::abs(LastRain-Rain)>.009){
        LastLighting=Time;LastRain=Rain;
        const auto air=nl::weather::sample(Focus.p,Time,Rain,0.);
        Solar=air.solar;
        const double warm=air.gold;
        const double night=1.-air.twilight;
        const bool moon=air.sunAltitude<-.092;
        const double az=(moon?air.moonAzimuth:air.sunAzimuth)*360./nl::tau+180.;
        const double degrees=std::max(2.,(moon?air.moonAltitude:air.sunAltitude)*360./nl::tau);
        Sun->SetActorRotation(FRotator(-degrees,az,0));
        auto* D=Sun->GetLightComponent();
        const float amber=float(warm);
        D->SetLightColor(moon?FLinearColor(.41f,.59f,1.f):FLinearColor(1.f,.94f-.38f*amber,.86f-.60f*amber));
        const double direct=Solar*(4.18+1.47*std::max(0.,std::sin(air.sunAltitude)));
        D->SetIntensity(float((direct+.305*night)*(1.-.8*Rain)));
        auto* L=SkyLight->GetLightComponent();
        L->SetIntensity(float(.45+Solar*(.79+Rain*.29)));
        L->SetLightColor(FLinearColor(.52+.48*Solar,.65+.34*Solar,1.-.11*warm));
        if(!Climate.Live()){
            SkyMat->SetVectorParameterValue(TEXT("Tint"),FLinearColor::LerpUsingHSV(FLinearColor(.088f,.16f,.31f),FLinearColor::White,Solar));
            SkyMat->SetScalarParameterValue(TEXT("Dusk"),float(warm));
            SkyMat->SetScalarParameterValue(TEXT("Brightness"),float((1.82-.76*Rain)*(.144+.86*Solar)));
        }
        auto* G=Fog->GetComponent();
        G->SetFogDensity(float(.0097+.018*Rain+.017*air.storm+.004*night));
        G->SetFogInscatteringColor(FLinearColor(.018+.51*Solar+.25*warm,.031+.62*Solar-.04*warm,.067+.69*Solar-.25*warm));
        G->SetDirectionalInscatteringColor(FLinearColor(.43f,.3f,.19f)*float(Solar*(1.-Rain)));
        Climate.TowerLevel(Solar);
        if(Glow)Glow->SetScalarParameterValue(TEXT("Emit"),float(.36+4.8*(1.-Solar)+Rain*.57));
        if(auto** M=Materials.Find(TEXT("signboard")))(*M)->SetScalarParameterValue(TEXT("Emit"),float(.22+.6*(1-Solar)));
        Camera->GetCameraComponent()->PostProcessSettings.AutoExposureBias=float(-.16+.58*(1.-Solar)+.27*Rain);
    }
    FVector focusPt=World(Focus);
    if(Seconds-LastLampRefresh>.38||Seconds<LastLampRefresh||(focusPt-LastFocus).SizeSquared()>1620000){
        LastFocus=focusPt;LastLampRefresh=Seconds;
        for(int i=0;i<HallLights.Num();++i){
            auto* L=HallLights[i];
            const double distance=(L->GetActorLocation()-focusPt).Size()*.01;
            const double fade=nl::ease((99.-distance)/44.);
            L->GetLightComponent()->SetIntensity(float(HallFlux[i]*fade*(1.-.73*Solar)));
        }
        for(auto* lamp:DormLights){
            const double d=(lamp->GetActorLocation()-focusPt).Size()*.01;
            const double fade=nl::ease((115.-d)/52.)*nl::ease((.72-Solar)/.52);
            lamp->GetLightComponent()->SetIntensity(float(22900.*fade));
        }
        TArray<TPair<float,FVector>,TInlineAllocator<64>> Nearby;
        if(Solar<.92||Rain>.675)for(FVector p:LampPoints){
            double d=(p-focusPt).SizeSquared();if(d<7250.*7250.)Nearby.Emplace(float(d),p);
        }
        Nearby.Sort([](const auto& Left,const auto& Right){return Left.Key<Right.Key;});
        for(int j=0;j<NearLights.Num();j++){
            if(Nearby.IsValidIndex(j))NearLights[j]->SetActorLocation(Nearby[j].Value);
            NearLights[j]->GetLightComponent()->SetIntensity(Nearby.IsValidIndex(j)?float(7150.*(1.-Solar+.3*Rain)):0.f);
        }
    }
    for(int j=0;j<Headlamps.Num();j++){
        const bool bOn=bCar&&(Solar<.63||bBeams||Rain>.5||Focus.h<-.23);
        auto* Lamp=Headlamps[j];
        if(bOn)Lamp->SetActorLocationAndRotation(World(Focus.p+nl::front(Focus.ang)*2.23+nl::right(Focus.ang)*(j==0?-.65:.65),Focus.h+.81),
            FRotator(FMath::RadiansToDegrees(Pitch)-5.8,FMath::RadiansToDegrees(Focus.ang)+(j==0?-4.:4.),0));
        Lamp->GetLightComponent()->SetIntensity(bOn?float(5280.+1380.*(1.-Solar)+760.*Rain):0.f);
    }
}
void FNLScene::View(FVector Eye,FVector Aim,double Fov,double Roll){
    if(!Camera)return;
    FRotator R=(Aim-Eye).Rotation();R.Roll=Roll;
    Camera->SetActorLocationAndRotation(Eye,R);Camera->GetCameraComponent()->SetFieldOfView(float(Fov));
    Dome->SetWorldLocation(Eye);
}
void FNLScene::Quality(int Index){
    auto Set=[](const TCHAR* Key,int Value){if(auto* V=IConsoleManager::Get().FindConsoleVariable(Key))V->Set(Value,ECVF_SetByGameSetting);};
    Set(TEXT("r.ScreenPercentage"),Index==0?70:Index==1?86:100);
    Set(TEXT("r.ShadowQuality"),Index==0?2:Index==1?3:4);
    Set(TEXT("r.MaxAnisotropy"),Index==0?4:8);
    Set(TEXT("r.SSR.Quality"),Index==0?0:2);
    if(Sun){auto* D=CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());D->SetDynamicShadowDistanceMovableLight(Index==0?6300:Index==1?11200:15900);D->SetDynamicShadowCascades(Index==0?2:3);}
    for(auto* M:FarTrees)M->SetCullDistances(Index==0?50000:94000,Index==0?57000:Index==1?112000:156000);
}
USoundWave* FNLScene::Wave(const FString& Name,bool bLoop){
    if(auto** Found=Waves.Find(Name))return *Found;
    FString Path=FString::Printf(TEXT("/Game/Runtime/Audio/%s.%s"),*Name,*Name);
    USoundWave* S=Pin(LoadObject<USoundWave>(nullptr,*Path));
    if(S)S->bLooping=bLoop;
    Waves.Add(Name,S);return S;
}
void FNLScene::PreloadCues(){
    if(bSilent)return;
    nl::breakaudio::prepare();
    nl::fieldaudio::prepare();
    for(const TCHAR* Cue:{TEXT("step"),TEXT("step_alt"),TEXT("grass"),TEXT("splash"),TEXT("swing"),TEXT("touch"),
        TEXT("bounce"),TEXT("swish"),TEXT("scuff"),TEXT("guard"),TEXT("shutter"),TEXT("horn"),TEXT("latch"),
        TEXT("stamp"),TEXT("message"),TEXT("timber"),TEXT("panel"),TEXT("masonry"),TEXT("bell"),TEXT("start"),
        TEXT("next"),TEXT("arrive"),TEXT("xie"),TEXT("pass"),TEXT("return"),TEXT("door"),TEXT("close")})Wave(Cue,false);
    for(const TCHAR* Cue:{TEXT("campus"),TEXT("train"),TEXT("car"),TEXT("bus"),TEXT("bike"),TEXT("music"),TEXT("rain")})Wave(Cue,true);
}
static double PlayCampusTransient(AActor* Host,const nl::breakaudio::PCM& Samples,double Level,
                                  TWeakObjectPtr<UAudioComponent> (&Voices)[2],float Tail){
    if(Samples.empty())return 0.;
    auto* Waveform=NewObject<USoundWaveProcedural>();
    Waveform->NumChannels=1;
    Waveform->SetSampleRate(nl::breakaudio::Rate);
    Waveform->bLooping=false;
    // The procedural FIFO can enter the mix on the preceding mini-block.
    // Add five milliseconds here, outside the reference wave used in tests.
    constexpr int32 head=nl::breakaudio::Rate/200;
    const int16 silence[head]={};
    Waveform->Duration=float(Samples.size()+head)/nl::breakaudio::Rate;
    Waveform->QueueAudio(reinterpret_cast<const uint8*>(silence),sizeof(silence));
    Waveform->QueueAudio(reinterpret_cast<const uint8*>(Samples.data()),int32(Samples.size()*sizeof(int16)));
    auto* Voice=UGameplayStatics::SpawnSound2D(Host,Waveform,float(std::min(Level,1.)));
    if(!Voice)return 0.;
    // An exhausted procedural FIFO emits silence. Explicitly retire its
    // auto-destroy component, retaining only one quieter overlapping tail.
    Voice->StopDelayed(Waveform->Duration+.09f);
    if(auto* Old=Voices[1].Get())Old->Stop();
    if(auto* Last=Voices[0].Get())Last->SetVolumeMultiplier(Tail*Last->VolumeMultiplier);
    Voices[1]=Voices[0];Voices[0]=Voice;
    return Waveform->Duration;
}
double FNLScene::BreakSound(nl::BreakCue Cue,double Speed,double Level,uint32 Variant){
    if(bSilent||!Host||!std::isfinite(Level)||Level<.001)return 0.;
    return PlayCampusTransient(Host,nl::breakaudio::render(Cue,Speed,Variant),Level,BreakVoices,.22f);
}
void FNLScene::FieldSound(nl::fieldaudio::Event Event,double Volume){
    if(bSilent||!Host)return;
    const double Level=nl::fieldaudio::level(Event,Volume,RailVoice&&RailVoice->IsPlaying());
    if(Level<.001)return;
    PlayCampusTransient(Host,nl::fieldaudio::clip(Event.cue,Event.take),Level,FieldVoices,.67f);
}
void FNLScene::StopFieldSounds(){
    for(auto& Voice:FieldVoices){
        if(auto* C=Voice.Get())C->Stop();
        Voice.Reset();
    }
}
void FNLScene::StopBreakSounds(){
    for(auto& Voice:BreakVoices){
        if(auto* C=Voice.Get())C->Stop();
        Voice.Reset();
    }
}
void FNLScene::SyncRail(bool aboard,bool running){
    for(auto* C:{RailVoice,RailMotor})if(C&&C->IsPlaying()){
        if(!aboard){C->Stop();continue;}
        if((C->GetPlayState()==EAudioComponentPlayState::Paused)==running)C->SetPaused(!running);
    }
}
double FNLScene::Sound(const FString& Clip,double Level,double Rate,double Offset){
    if(bSilent||!Host||Level<.001||Rate<=0.)return 0.;
    USoundWave* S=Wave(Clip,false);
    if(!S)return 0.;
    const bool voice=Clip==TEXT("next")||Clip==TEXT("arrive")||Clip==TEXT("xie")||Clip==TEXT("pass")||Clip==TEXT("return");
    if(voice||Clip==TEXT("door")||Clip==TEXT("close")){
        UAudioComponent*& C=voice?RailVoice:RailMotor;
        if(!C)C=Pin(UGameplayStatics::SpawnSound2D(Host,S,float(Level),float(Rate),float(Offset),nullptr,false,false));
        else{
            C->Stop();C->SetSound(S);C->SetVolumeMultiplier(float(Level));C->SetPitchMultiplier(float(Rate));
            C->SetPaused(false);C->Play(float(Offset));
        }
    }else UGameplayStatics::PlaySound2D(Host,S,float(Level),float(Rate));
    return std::max(0.,(S->GetDuration()-Offset)/Rate);
}
void FNLScene::Loop(const FString& Clip,double Level,double Rate){
    if(bSilent||!Host)return;
    UAudioComponent*& C=Tracks.FindOrAdd(Clip);
    if(!C){
        if(Level>.001)if(USoundWave* S=Wave(Clip,true))
            C=Pin(UGameplayStatics::SpawnSound2D(Host,S,float(Level),float(Rate),0,nullptr,false,false));
        return;
    }
    const bool paused=C->GetPlayState()==EAudioComponentPlayState::Paused;
    if(Level<=.001){if(!paused&&C->IsPlaying())C->SetPaused(true);return;}
    if(std::abs(C->VolumeMultiplier-float(Level))>.0005f)C->SetVolumeMultiplier(float(Level));
    if(std::abs(C->PitchMultiplier-float(Rate))>.001f)C->SetPitchMultiplier(float(Rate));
    if(paused)C->SetPaused(false);
    else if(!C->IsPlaying())C->Play();
}
void FNLScene::Mute(){
    StopBreakSounds();StopFieldSounds();
    SyncRail(false,false);
    for(auto& Track:Tracks)if(Track.Value)Track.Value->SetPaused(true);
}
void FNLScene::Clear(){Climate.Stop();StopBreakSounds();StopFieldSounds();SyncRail(false,false);RailVoice=RailMotor=nullptr;Waves.Empty();for(auto& Track:Tracks)if(Track.Value)Track.Value->Stop();Tracks.Empty();Keep.Empty();}

