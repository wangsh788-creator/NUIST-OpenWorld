#pragma once
#include "CoreMinimal.h"
#include "Async/Future.h"
#include "CampusPrecipitation.h"

struct FNLScene;
struct FProcMeshSection;
struct FNLSkyImage;
class UMaterialInstanceDynamic;
class UProceduralMeshComponent;
class UTexture2D;

struct FNLClimate {
    using FSkyPtr=TSharedPtr<FNLSkyImage,ESPMode::ThreadSafe>;
    FSkyPtr Front;
    TFuture<FSkyPtr> Work;
    UTexture2D* Textures[2]={nullptr,nullptr};
    UProceduralMeshComponent *Streaks=nullptr,*Pools=nullptr;
    UMaterialInstanceDynamic* Windows=nullptr;
    nl::weather::Motion Movement;
    nl::weather::Shower Shower;
    nl::weather::Puddles Water;
    nl::V RequestedPoint{};
    double RequestedClock=-1.,RequestedTime=-1.,RequestedRain=-1.,Transition=0.,Duration=.5;
    double PreviousWet=-1.,PreviousNight=-1.,PreviousBlend=-1.,PreviousRoof=-1.;
    int Target=0;
    bool Fast=false;
    // Offscreen cinematic cuts request a fresh sky on this exact frame.
    bool SnapNext=false;
    bool Live()const{return Front.IsValid();}
    // After a warp the old frame may be visible while a replacement is being painted.
    bool Settled(double Seconds)const;
    UProceduralMeshComponent* TowerLights=nullptr;
    UMaterialInstanceDynamic* TowerMaterial=nullptr;
    double PreviousTower=-1.;
    void InstallTower(FNLScene& Scene,FProcMeshSection& Source,const float* XYZ,const uint8* RGBA);
    void TowerLevel(double Solar);
    void InstallWindows(FNLScene& Scene,UProceduralMeshComponent* Piece,const FProcMeshSection& Source);
    void Update(FNLScene& Scene,const nl::City& City,nl::Pose Focus,double Time,double Rain,
                double Clock,double Seconds,int Quality,bool Outdoors,bool Cabin);
    void Stop();
private:
    void Sky(FNLScene& Scene,nl::V At,double Time,double Rain,double Clock,double Seconds,int Quality);
    void Submit(FNLScene& Scene,UProceduralMeshComponent*& Part,const nl::weather::Surface& Surface,
                int Priority,bool Rebuild);
};
