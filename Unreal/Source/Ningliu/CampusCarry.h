#pragma once
#include "CoreMinimal.h"
#include "CampusCarryPose.h"

class UStaticMesh;
class UStaticMeshComponent;
class USceneComponent;
class UMaterialInstanceDynamic;
struct FNLScene;
struct FNLRig;

struct FNLCarry {
    struct FPieceSet {
        UStaticMesh* Pieces[4] = {};
        FVector MobilePivot = FVector::ZeroVector;
    } Shapes[9];

    USceneComponent* Root = nullptr;
    UStaticMeshComponent* Parts[4] = {};
    UMaterialInstanceDynamic* Shine = nullptr;
    int Display = -1;
    nl::carry::Wheel Wheel;
    void Hide();
    void Update(FNLScene& Scene, FNLRig& Actor, int Item, int Mode, double Stride, double Speed, double Seconds,
                bool Pack, bool First);

private:
    void Prepare(FNLScene& Scene, int Item, bool Stowed);
};
