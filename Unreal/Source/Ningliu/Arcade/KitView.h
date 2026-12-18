#pragma once
#include "CoreMinimal.h"
#include "FreeKit.h"

class ANingliuMode;
class UProceduralMeshComponent;
class UAudioComponent;
struct FNLScene;

struct FNLKitView {
    void Draw(ANingliuMode& mode);
    void Sound(ANingliuMode& mode);
    void Silence();

private:
    double LeftPhase = -10, RightPhase = -10;
    nl::Gear Built = nl::Gear::Empty;
    UProceduralMeshComponent* Body = nullptr;
    UProceduralMeshComponent* Top = nullptr;
    UProceduralMeshComponent* Nose = nullptr;
    UProceduralMeshComponent* GearL = nullptr;
    UProceduralMeshComponent* GearR = nullptr;
    UProceduralMeshComponent* Fx = nullptr;
    TWeakObjectPtr<UAudioComponent> ShotsPlaying[2], Echoes[2];
    TWeakObjectPtr<UAudioComponent> Engine;
    nl::Gear Motor = nl::Gear::Empty;
    int32 Shots = 0, Booms = 0, Hits = 0, Loads = 0;
    void Rebuild(FNLScene& scene, nl::Gear gear);
};
