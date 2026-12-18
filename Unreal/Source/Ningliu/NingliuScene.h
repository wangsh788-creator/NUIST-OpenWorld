#pragma once
#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"
#include "CampusSim.h"
#include "CampusPerformance.h"
#include "CampusClimate.h"
#include "BreakVisual.h"
#include "BreakAudio.h"
#include "FieldAudio.h"

class UStaticMesh;
class UStaticMeshComponent;
class USceneComponent;
class UMaterialInstanceDynamic;
class UTexture2D;
class USoundWave;
class UAudioComponent;
class ACameraActor;
class ADirectionalLight;
class ASkyLight;
class AExponentialHeightFog;
class APointLight;
class ASpotLight;
class UProceduralMeshComponent;
class UMaterialInterface;
class UInstancedStaticMeshComponent;

namespace nl::ride {
struct Axles;
}

struct FNLPart {
    FString Group, Paint, Kind;
    UStaticMesh* Mesh = nullptr;
    UStaticMesh* PhotoHand = nullptr;
    UStaticMesh* Cabin = nullptr;
    FVector Pivot = FVector::ZeroVector;
};

struct FNLModel {
    TArray<FNLPart> Parts;
    TSharedPtr<nl::portrait::Portrait> Portrait;
};

struct FNLRig {
    FNLPerformance Performance;

    struct FGlazing {
        UStaticMeshComponent* Component;
        UStaticMesh *Parked, *Driven;
    };

    TArray<FGlazing> Glazing;
    bool bOccupied = false;

    bool HasCabin() const { return Glazing.Num() == (Asset == TEXT("bus") ? 1 : 2); }

    void Occupy(bool bDriver);
    USceneComponent* Root = nullptr;
    TMap<FString, USceneComponent*> Bones;
    TMap<FString, FVector> Pivots;
    TMap<FString, UMaterialInstanceDynamic*> Tints;
    FString Asset;
    int32 Variant = -1;
    bool bArmsOnly = false;
    bool PostureAnchors = false, StepAnchors = false;
    UStaticMeshComponent* HandPart = nullptr;
    UStaticMesh *RelaxedHand = nullptr, *PhotoHand = nullptr;
    void ReleasePosture();
    void Posture(int Mode, double Alpha, double Stride, double Travel, double Elapsed, double Time);
    void Vault(const nl::TraversalState& Motion, const nl::Pose& At, double Stride, double Speed,
               double Seconds);
    void Show(bool bVisible);
    void Bone(const FString& Group, double Pitch, double Roll = 0, double Yaw = 0);
    void Offset(const FString& Group, const FVector& Delta);
    void Pose(const nl::Pose& At, double Pitch = 0, double Roll = 0, double Lift = 0);
    void Color(const FString& Paint, const FLinearColor& Tint);
    void Swim(const nl::Pose& At, double Step, double Speed, double Time);
    void Walk(double Step, double Speed, double Time, bool bSwim = false, bool bSeat = false,
              bool bJump = false);
    void Reach(int Side, FVector Target, FVector Pole);
    void Wheels(double Spin, double Steering, bool bBrake, bool bLights,
                const nl::ride::Axles* Drive = nullptr);
    void Doors(double Open, bool bCab = false);
    void TogglePart(const FString& Part, bool bVisible);
};

struct FNLFareLane {
    UStaticMeshComponent* Wings[2] = {nullptr, nullptr};
    UMaterialInstanceDynamic* Signal = nullptr;
    double Width = 0, Openness = -1;
    uint32 LastColor = 0;
};

struct FNLFacade {
    UProceduralMeshComponent* Part = nullptr;
    int32 Site = -1, Section = -1;
};

struct FNLScene {
    FNLClimate Climate;
    TArray<FNLFacade> Facades;
    TArray<FNLBreakSource> FractureSources;
    TArray<UInstancedStaticMeshComponent*> Rails;
    void ShowInterior(int Site);
    int HiddenFacade = -1;
    AActor* Host = nullptr;
    ACameraActor* Camera = nullptr;
    ADirectionalLight* Sun = nullptr;
    ASkyLight* SkyLight = nullptr;
    AExponentialHeightFog* Fog = nullptr;
    UProceduralMeshComponent* Dome = nullptr;
    UProceduralMeshComponent* Ripple = nullptr;
    void Wake(const nl::Pose& At, double Speed, double Step, double Time, bool Wet);
    UMaterialInstanceDynamic* SkyMat = nullptr;
    UMaterialInstanceDynamic* HazeMat = nullptr;
    UMaterialInstanceDynamic* Glow = nullptr;
    TArray<APointLight*> NearLights, HallLights, DormLights;
    TArray<float> HallFlux;
    TArray<ASpotLight*> Headlamps;
    TArray<FVector> LampPoints;
    TArray<TStrongObjectPtr<UObject>> Keep;
    TMap<FString, FNLModel> Models;
    TMap<FString, UTexture2D*> Textures;
    TMap<FString, UMaterialInstanceDynamic*> Materials;
    TMap<FString, USoundWave*> Waves;
    TMap<FString, UAudioComponent*> Tracks;
    UAudioComponent *RailVoice = nullptr, *RailMotor = nullptr;
    TWeakObjectPtr<UAudioComponent> BreakVoices[2];
    double Transient(const nl::breakaudio::PCM& Samples, double Level,
                     TWeakObjectPtr<UAudioComponent> (&Voices)[2], float Tail);
    double BreakSound(nl::BreakCue Cue, double Speed, double Level = 1.0, uint32 Variant = 0);
    void StopBreakSounds();
    TWeakObjectPtr<UAudioComponent> FieldVoices[2];
    void FieldSound(nl::fieldaudio::Event Event, double Volume);
    void StopFieldSounds();
    void PreloadCues();
    void SyncRail(bool aboard, bool running);
    TArray<UInstancedStaticMeshComponent*> NearTrees;
    TArray<UInstancedStaticMeshComponent*> FarTrees;
    TArray<UStaticMeshComponent*> Shadows;
    FString Directory;
    uint32 Seed = 219;
    double LastLighting = -333, LastRain = -9, LastLampRefresh = -1;
    FVector LastFocus = FVector(1e9);
    double Solar = 1;
    bool bSilent = false;

    template <class T> T* Pin(T* Obj) {
        if (Obj)
            Keep.Emplace(Obj);
        return Obj;
    }

    static FVector World(nl::V p, double height) { return FVector(-p.z * 100, p.x * 100, height * 100); }

    static FVector World(const nl::Pose& p, double Add = 0) { return World(p.p, p.h + Add); }

    static FLinearColor Color(uint32 rgb) {
        return FLinearColor::FromSRGBColor(FColor((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255));
    }

    bool Load(UWorld* WorldIn, nl::City& City);
    UTexture2D* Texture(const FString& Name);
    UMaterialInstanceDynamic* Material(const FString& Name, bool bOwn = false);
    bool Pack(const FString& Name, bool bFixed);
    void BuildAccess(const nl::City& City);
    void BuildParking(const nl::Run& Sim);
    void AnimateAccess(const nl::Run& Sim, nl::Pose Focus, double Time, bool ShowGuards, int Inspection,
                       int Timing);
    TArray<FNLFareLane> FareLanes;
    TArray<FNLRig> Officers;
    FNLRig Responder;
    TArray<int> OfficerIds;
    void Sky();
    void Light(const nl::Pose& Focus, double Time, double Rain, double Seconds, bool bCar = false,
               bool bBeams = false, double Pitch = 0);
    void View(FVector Eye, FVector Aim, double Fov, double Roll = 0);
    FNLRig Rig(const FString& Name, bool bPaintable = true);
    void Outfit(FNLRig& Who, int Jacket, int Pants, int Hair, int Bag, bool Glasses);
    void Dress(FNLRig& Who, int Variant);
    double Sound(const FString& Clip, double Level = 1, double Rate = 1, double Offset = 0);
    void Loop(const FString& Clip, double Level, double Rate = 1);
    void Mute();
    USoundWave* Wave(const FString& Name, bool bLoop);
    void Quality(int Index);
    void Clear();
};
