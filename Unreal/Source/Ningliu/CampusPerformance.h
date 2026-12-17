#pragma once
#include "CoreMinimal.h"
#include "CampusExpression.h"

struct FNLRig;
struct FNLScene;
struct FNLFaceFrame;
class UStaticMeshComponent;

namespace nl::footwork {
struct Cushion;
}

// One shared neutral mesh per model. Only a near, visible main character or
// roommate needs a procedural component and a per-instance animation buffer.
struct FNLPerformance {
    TSharedPtr<nl::portrait::Portrait> Source;
    UStaticMeshComponent* Original = nullptr;
    TSharedPtr<FNLFaceFrame> Frame;
    TSharedPtr<nl::footwork::Cushion> Ground;
    void Face(FNLRig& Rig, FNLScene& Scene, nl::portrait::Cue Cue, FVector Target, double Interest);
    void Steps(FNLRig& Rig, const nl::Pose& At, const nl::City* City, double Phase, double Speed,
               double Seconds, int Actor, double Stride = 0.0);
};
