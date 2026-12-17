#pragma once
#include "CoreMinimal.h"
#include "CampusSim.h"
class ANingliuMode;
class UProceduralMeshComponent;
class UInstancedStaticMeshComponent;
struct FNLBreakCache;

// Objects remain owned by the scene host. Only a section that actually loses
// triangles gets a baseline for rebuilding it when a journey is restored.
struct FNLBreakSource {
    UProceduralMeshComponent* Component = nullptr;
    FName Surface;
};

struct FNLBreakView {
    TSharedPtr<FNLBreakCache> Cache;
    void Bind(ANingliuMode& Game);
    void Sync(ANingliuMode& Game, double Dt, bool Instant = false);
    void Clear(ANingliuMode& Game);
    bool Possible(const nl::BreakSite& Site) const;
    int32 Count() const;
    bool Glass(int32 Event) const;
    double Area(int32 Event) const;
    float TreeTilt(int32 Event) const;
    int32 Modified(int32 Event) const;
    int32 Debris() const;
};
