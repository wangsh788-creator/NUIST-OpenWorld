#pragma once
#include "CoreMinimal.h"
#include "CampusSim.h"

class ANingliuMode;
class UProceduralMeshComponent;
struct FNLRig;

// Presentation only. It never changes a vehicle's actual collision shape,
// path or velocity and is never written to the player's save file.
struct FNLImpactView {
    nl::ImpactContact hit;
    int vehicle = -1;
    double age = 10.0, strength = 0.0, side = 0.0, front = 0.0, floor = 0.0, lockout = 0.0;
    UProceduralMeshComponent* Particles = nullptr;

    bool active() const { return hit.kind != nl::ImpactKind::None && age < 2.5; }

    double compress() const;
    void reset();
    void step(ANingliuMode& game, double dt);
    void animate(ANingliuMode& game);
    void brace(FNLRig& rig, nl::Pose pose) const;
    void rock(const nl::Vehicle& car, double& pitch, double& roll) const;
    void lens(FVector& eye, FVector& aim, double& fov, double& roll, bool first) const;
};
