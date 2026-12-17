#pragma once
#include "NingliuScene.h"
#include "RideMotion.h"

class ANingliuMode;

// Runtime-only presentation. Objects belong to FNLScene::Host for the duration
// of the level. The simulation, inputs, cameras and saves stay in the mode.
struct FNLInterior {
    nl::ride::Fleet Drive;
    void Tick(ANingliuMode& M);

private:
    struct FCabin {
        USceneComponent* Root = nullptr;
        UProceduralMeshComponent* Wheel = nullptr;
        UProceduralMeshComponent* Gauge = nullptr;
        int32 LastReading = -1;
    };

    FCabin Cabins[2];
    FNLRig Passengers[4];
    UProceduralMeshComponent* TrainSigns = nullptr;
    UMaterialInstanceDynamic* ScreenMaterial = nullptr;
    int32 LastRoute = -1;
    double LastSolar = -2.0;
    bool bAtlasRequested = false;
    void Dashboard(ANingliuMode& M, int32 Index, const nl::Vehicle& Vehicle);
    void Metro(ANingliuMode& M);
};
