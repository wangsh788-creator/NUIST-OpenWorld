#pragma once
#include "NingliuScene.h"
#include "CampusBusDesign.h"

// Include before the Mode's .generated.h. Build once after the vehicle and
// human models are loaded. The scene's host owns all registered components.
struct FNLCampusBusLook {
    bool Build(FNLScene& Scene, const nl::City& City, const nl::CampusBus& Line,
               const nl::Run* Traffic = nullptr);
    void Update(const nl::CampusBus& Line, double Seconds, double Solar, bool bPassengerView = false);
    void Show(bool bVisible);
    bool Resolve(nl::Pose& Player, double Radius = 0.34) const;

    static nl::Pose PassengerEye(const nl::CampusBus& Line) { return nl::busart::eye(Line); }

    FNLRig Coach, Driver;
    std::array<nl::busart::Placement, 6> Sites{};

private:
    USceneComponent* Street = nullptr;
    UStaticMeshComponent* Destination = nullptr;
    UStaticMesh* Names[6] = {};
    UMaterialInstanceDynamic *Windows = nullptr, *Head = nullptr, *Tail = nullptr, *Cabin = nullptr,
                             *Signs = nullptr, *Shelters = nullptr;
    UMaterialInstanceDynamic* Turn[2] = {};
    int32 LastDisplay = -1, LastLight = -1;
    double LastDoor = -1.0;
    bool bInside = false;
};
