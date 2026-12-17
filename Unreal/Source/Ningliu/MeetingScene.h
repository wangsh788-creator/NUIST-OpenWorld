#pragma once
#include "NingliuScene.h"

class ANingliuMode;

// Built on first visit. The detached rooms have their own cast, so the
// campus avatars keep their original appearance and pose after a visit.
struct FNLMeetingScene {
    UProceduralMeshComponent* Room = nullptr;
    UProceduralMeshComponent* Footing = nullptr;
    UProceduralMeshComponent* Pen = nullptr;
    UProceduralMeshComponent* Ink = nullptr;
    TArray<APointLight*> Lamps;
    FNLRig Staff[2], Visitor[2];
    int RoomKind = -1, ClockMinute = -1, Shown = -1, Gender = -1, InkStep = -1;
    void Draw(ANingliuMode& Game, bool Visible);
    void Camera(ANingliuMode& Game, double Dt);
};
