#pragma once
#include "NingliuScene.h"
#include "TeachingPlan.h"

class ANingliuMode;

struct FNLSchoolScene {
    UProceduralMeshComponent* Interior = nullptr;
    UProceduralMeshComponent* Equipment = nullptr;
    UProceduralMeshComponent* Movement = nullptr;
    UProceduralMeshComponent* Pendulum = nullptr;
    TArray<UMaterialInstanceDynamic*> Paints;
    TArray<APointLight*> Lamps;
    TArray<UProceduralMeshComponent*> Portals;

    struct FLamp {
        nl::V pos;
        double h, power;
        int room;
    };

    TArray<FLamp> Candidates;
    nl::V LastLight{};
    double LastLightH = -10.0;
    int ActiveRoom = -1, MovingRoom = -1, MovingImage = -1, LastMinute = -1;
    bool Unroll = false;
    TArray<FNLRig> Classmates;
    TArray<FNLRig> Lecturers;
    int VisibleSite = -1, VisibleLevel = -1, LastHour = -1;
    int LastSlide = -1, LastRoom = -2;
    double LastMotion = -10, LastShade = -1;
    int ScreenStamp = -1;
    bool Dirty = false;
    void Init(FNLScene& Scene);
    void Draw(ANingliuMode& Game, bool Active);
    static void Sit(FNLRig& Actor, nl::Pose p, double time, bool writing);
};
