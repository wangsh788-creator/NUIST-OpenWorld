#pragma once
#include "FieldSports.h"
#include "NingliuScene.h"

class ANingliuMode;

struct FNLFieldSportsView {
    UProceduralMeshComponent* Ball = nullptr;
    UProceduralMeshComponent* Spot = nullptr;
    UProceduralMeshComponent* Cones[nl::sports::Match::gates * 2]{};
    FNLRig Rival;
    bool bVisible = false;
    void Draw(ANingliuMode& game);
    bool Camera(ANingliuMode& game, double seconds);
};
