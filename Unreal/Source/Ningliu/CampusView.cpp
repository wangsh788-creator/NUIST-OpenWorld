#include "NingliuMode.h"
#include "GameFramework/PlayerController.h"
#include "Components/SceneComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Misc/CommandLine.h"
#include "Math/UnrealMathUtility.h"

namespace {
FVector Facing(double yaw,double pitch){
    return FVector(std::cos(yaw)*std::cos(pitch),std::sin(yaw)*std::cos(pitch),std::sin(pitch));
}
void AdjustRider(FNLRig& R,const nl::Pose& P,double Pitch,double Roll,double Time){
    double hip=R.Asset==TEXT("female")?.858:.916;
    auto Seat=P;Seat.p-=nl::front(P.ang)*.267;Seat.h+=.875-hip;
    R.Pose(Seat,Pitch,Roll);R.Walk(0,0,Time,false,true,false);
    const bool f=R.Asset==TEXT("female");
    for(int side:{-1,1}){
        R.Bone(side<0?TEXT("upperArmL"):TEXT("upperArmR"),f?1.157:.889,(f?-.070:-.063)*side,(f?.019:-.005)*side);
        R.Bone(side<0?TEXT("foreArmL"):TEXT("foreArmR"),f?.065:.487,(f?-.014:.001)*side);
    }
}
}
void ANingliuMode::UpdateVisuals(double Dt){
    if(!bReady)return;
    bool menu=Page==ENLPage::Profile;
    bool ride=bRide&&!menu;bool seated=Sim->driving>=0;
    bool storyShot=Page==ENLPage::Photo&&bPausedStory;
    bool seeSelf=menu||(!ride&&(!bFirst||storyShot)&&(Page!=ENLPage::Photo||storyShot)&&(!seated||Sim->cars[Sim->driving].type==nl::Type::Scooter));
    nl::Pose focus=ride?Train->car():Sim->focus();
    const int inspection=Page==ENLPage::Inspection?GuardHere():-1;
    const bool nearGuard=inspection>=0&&(focus.p-City.guards[inspection].stand).size2()<14.44;
    if(nearGuard)seeSelf=false;
    Scene.AnimateAccess(*Sim,focus,Page==ENLPage::Inspection?WorldTime+PhaseSeconds:WorldTime,!menu&&!ride,inspection);
    for(int j=0;j<2;j++){
        FNLRig& P=People[j];bool vis=seeSelf&&Person.Gender==j;
        bool changed=P.Root->IsVisible()!=vis;P.Show(vis);
        if(!vis)continue;
        if(changed)Scene.Outfit(P,Person.Jacket,Person.Pants,Person.Hair,Person.Bag,Person.Glasses);
        const bool swim=Sim->inWater&&!menu&&!storyShot&&!seated;
        P.TogglePart(TEXT("bag"),Person.Bag<5&&!swim);
        if(menu){
            focus={{-1532.7,249.15},.072,nl::halfTurn-.152+.14*std::sin(Seconds*.68)};
            P.Pose(focus);P.Walk(0,0,Seconds);
        }else if(storyShot){
            P.Pose({{-1529.45,253.65},.075,3.01});P.Walk(0,0,Seconds);
        }else if(seated){
            const auto& v=Sim->cars[Sim->driving];
            if(Bikes.pushing(*Sim)){
                auto walk=focus;
                walk.p-=nl::right(focus.ang)*.526+nl::front(focus.ang)*.078;
                P.Pose(walk,0,0,.008);P.Walk(v.spin*.245*nl::tau/1.55,std::abs(v.speed),Seconds);
                const bool f=j==1;
                P.Bone(TEXT("torso"),-.083,.045,.075);
                P.Bone(TEXT("upperArmR"),f?.319:.187,f?-.119:-.099,f?-.213:-.251);
                P.Bone(TEXT("foreArmR"),f?1.372:1.296,f?-.070:-.055,f?.020:.014);
                P.Bone(TEXT("head"),.048,-.024,-.06);
            }else AdjustRider(P,focus,v.pitch,v.roll,Seconds);
        }else if(swim){
            P.Swim(focus,Sim->cadence,Sim->motion,WorldTime);
        }else{
            double bob=.018*std::sin(Sim->cadence*2.)*nl::clamp(Sim->motion/4.,0.,1.);
            P.Pose(focus,0,0,bob);P.Walk(Sim->cadence,Sim->motion,WorldTime,false,false,!Sim->onFloor);
        }
    }
    if(!ride&&!menu&&!seated&&(bFirst||Page==ENLPage::Photo)&&!storyShot)focus=Sim->player;
    for(int j=0;j<3;j++){
        nl::V p={-1528.41+j*1.045,253.49-.178*j};
        double angle=storyShot?3.015:(focus.p-p).len()<13?(focus.p-p).yaw():2.86+.22*j;
        auto& A=Roommates[j];A.Show(!menu);
        if(!menu){A.Pose({p,.075,angle});A.Walk(0,0,Seconds+.75*j);}
        if(storyShot&&j==2){A.Bone(TEXT("upperArmL"),.16,-2.04);A.Bone(TEXT("foreArmL"),.63,-.55);}
    }
    bool night=Scene.Solar<.69||Weather>.54;
    for(int i=0;i<Cars.Num();i++){
        auto& v=Sim->cars[i];bool player=Sim->driving==i;
        const double limit=v.type==nl::Type::Scooter?(Quality==0?68.:Quality==1?108.:143.):400.;
        bool draw=(v.pose.p-focus.p).size2()<limit*limit&&!menu&&!(player&&nearGuard)&&!(storyShot&&(v.pose.p-nl::V{-1527.,253.}).size2()<625.)&&!(player&&(bFirst||Page==ENLPage::Photo)&&v.type!=nl::Type::Scooter);
        Cars[i].Show(draw);if(!draw)continue;
        Cars[i].Pose(v.pose,v.pitch,v.roll);
        Cars[i].Wheels(v.spin,v.steer,v.braking&&(player||Bikes.rented(i)),Bikes.rented(i)?night:player&&(night||bLights||v.pose.h<-.33));
    }
    for(int k=0;k<TrainCars.Num();k++){
        auto& car=TrainCars[k];
        bool shown=Train->phase!=nl::S8::Gone&&!menu;car.Show(shown);if(!shown)continue;
        nl::Pose rail=Train->car(2-k);
        if(k==3){rail.ang=nl::turn(rail.ang+nl::halfTurn);car.Pose(rail);car.Doors(0,true);
            car.Offset(TEXT("doorLF"),FVector(70.5*Train->door,-5.9*nl::ease(Train->door*4),0));
            car.Offset(TEXT("doorLB"),FVector(-70.5*Train->door,-5.9*nl::ease(Train->door*4),0));}
        else {car.Pose(rail);car.Doors(Train->door,k==0);}
    }
    double hour=menu?15.45*60:CurrentTime();double tilt=seated?Sim->cars[Sim->driving].pitch:0;
    if(Page==ENLPage::Home){focus={{-1540.,218.},27.,0};hour=17.24*60;}
    Scene.Light(focus,hour,menu?0.:Weather,Seconds,seated,bLights,tilt);
    Scene.Wake(focus,Sim->motion,Sim->cadence,WorldTime,!ride&&!menu&&!storyShot&&!seated&&Sim->inWater&&Page!=ENLPage::Home);
    if(!(Page==ENLPage::Home||Page==ENLPage::Profile||bRide||storyShot))Ambient(Dt);
    else for(auto& Pair:Pools)for(auto& R:Pair.Value)if(R.bVisible){R.Body.Show(false);R.Mount.Show(false);R.bVisible=false;}
}
void ANingliuMode::Ambient(double Dt){
    if(!Life)return;
    if(Page==ENLPage::Play)Life->tick(Dt,*Sim);
    RenderStamp++;
    TMap<FString,int32> Counts;
    auto Get=[&](const FString& Key,const FString& Mesh,const FString& Mount)->FNLResident&{
        auto& Pool=Pools.FindOrAdd(Key);int32 I=Counts.FindOrAdd(Key)++;
        if(Pool.Num()<=I){
            FNLResident R;R.Body=Scene.Rig(Mesh);
            if(!Mount.IsEmpty())R.Mount=Scene.Rig(Mount);Pool.Add(MoveTemp(R));
        }
        auto& R=Pool[I];R.Stamp=RenderStamp;
        if(!R.bVisible){R.Body.Show(true);R.Mount.Show(true);R.bVisible=true;R.Body.Variant=-1;}
        return R;
    };
    for(int i=0;i<int(Sim->cars.size());++i){
        if(!Bikes.rented(i)||!Cars[i].Root->IsVisible())continue;
        const auto& bike=Sim->cars[i];int variant=(i*3+1)%8;
        FString mesh=(variant&1)?TEXT("female"):TEXT("male");
        auto& r=Get(mesh+TEXT("Rental"),mesh,FString());
        Scene.Dress(r.Body,variant);
        AdjustRider(r.Body,bike.pose,bike.pitch,bike.roll,WorldTime);
    }
    for(const auto& A:Life->actors){
        double distance=(A.pose.p-Sim->focus().p).len();
        if(A.kind==nl::LifeKind::Walker||A.kind==nl::LifeKind::Runner||A.kind==nl::LifeKind::Rider){
            bool bike=A.kind==nl::LifeKind::Rider;
            if(distance>(Quality==0?46:Quality==1?72:100)||(!A.detailed&&distance>60))continue;
            FString key=(A.variant&1)?TEXT("female"):TEXT("male");
            auto& R=Get(bike?key+TEXT("B"):key,key,bike?TEXT("bike"):TEXT(""));
            Scene.Dress(R.Body,A.variant);
            if(bike){
                R.Mount.Pose(A.pose,A.pitch);R.Mount.Wheels(A.spin,A.steer,A.braking,Scene.Solar<.68);
                AdjustRider(R.Body,A.pose,A.pitch,0,WorldTime);
            }else{
                R.Body.Pose(A.pose);R.Body.Walk(A.gait,A.speed,WorldTime+A.variant);
            }
        }else{
            if(distance>(Quality==0?125:210))continue;
            bool bus=A.kind==nl::LifeKind::Shuttle;
            FString key=bus?TEXT("bus"):TEXT("car");auto& R=Get(key,key,FString());
            const uint32 shades[]={0x546779,0x955244,0x333838,0xa7b4bd,0xe7e2d4,0x224878,0xecebe7,0x458488};
            if(!bus&&R.Body.Variant!=A.variant){R.Body.Color(TEXT("coat"),FNLScene::Color(shades[A.variant%8]));R.Body.Variant=A.variant;}
            R.Body.Pose(A.pose,A.pitch);R.Body.Wheels(A.spin,A.steer,A.braking,Scene.Solar<.66);
        }
    }
    for(auto& Pair:Pools)for(auto& R:Pair.Value)if(R.Stamp!=RenderStamp&&R.bVisible){R.Body.Show(false);R.Mount.Show(false);R.bVisible=false;}
}
void ANingliuMode::UpdateCamera(double Dt){
    auto* Camera=Scene.Camera;if(!Camera)return;
    auto Set=[&](FVector a,FVector b,double fov,double roll=0.){
        Scene.View(a,b,fov,roll);SmoothEye=a;bViewSet=true;
    };
    if(Page==ENLPage::Home){
        FVector p=FNLScene::World(nl::V{-1500.4,382.4},85.);
        Set(p,FNLScene::World(nl::V{-1538,212},42),63);return;
    }
    if(Page==ENLPage::Profile){
        nl::V p={-1532.7,249.15};double a=-.156;
        FVector eye=FNLScene::World(p-nl::front(a)*3.32-nl::right(a)*.82,1.19);
        FVector aim=FNLScene::World(p-nl::right(a)*.82,.974);
        Set(eye,aim,58);return;
    }
    if(bRide){
        auto rail=Train->car();const auto f=nl::front(rail.ang),r=f.cw();
        double t=Seconds-LookStart;
        double shake=std::sin(WorldTime*10.33)*.005*std::min(1.,Train->speed/8.);
        if(CameraStyle==1){
            const double d=35.1*std::cos(RailPitch),a=.422+RailPan;
            FVector eye=FNLScene::World(rail.p+r*(d*std::cos(a))+f*(d*std::sin(a)),rail.h+8.+35.1*std::sin(RailPitch));
            Set(eye,FNLScene::World(rail.p,rail.h+1.6),Page==ENLPage::Photo?PhotoFov:67);return;
        }
        if(CameraStyle==2){
            FVector eye=FNLScene::World(rail.p+f*49.59,rail.h+1.72);
            Set(eye,eye+Facing(rail.ang+RailPan,RailPitch-.155)*1500,85);return;
        }
        double u=-.772+.56*nl::ease((t-13)/7.);
        nl::V eyePosition=rail.p+r*u+f*(Train->direction<0?-2.429:2.429);
        bool trainOutside=Page!=ENLPage::Photo&&Train->phase==nl::S8::Approaching&&t<4.15&&Train->time<5&&std::abs(RailPan)<.05;
        if(trainOutside){
            auto a=rail.p-r*(34.-3*t)+f*(40.+3*t);
            Set(FNLScene::World(a,rail.h+7.4-.76*t),FNLScene::World(rail.p+f*19.8,rail.h+1.2),65);return;
        }
        double face=rail.ang+nl::tau*.25+RailPan;
        if(Train->phase==nl::S8::Approaching&&Train->time>3&&std::abs(RailPan)<.05)
            face-=.84*(1-nl::ease((t-4.15)/12.5));
        double eyeHeight=1.31+.245*nl::ease((t-14.)/6.);
        FVector eye=FNLScene::World(eyePosition,rail.h+eyeHeight+shake);
        Set(eye,eye+Facing(face,RailPitch)*1200,Page==ENLPage::Photo?PhotoFov:88.,shake*27);return;
    }
    const auto& focus=Sim->focus();
    bool driving=Sim->driving>=0;auto* v=driving?&Sim->cars[Sim->driving]:nullptr;
    bool bike=driving&&v->type==nl::Type::Scooter,bus=driving&&v->type==nl::Type::Shuttle;
    if(Page==ENLPage::Inspection&&GuardHere()>=0){
        const auto& guard=City.guards[GuardHere()];
        const auto toward=City.inspectionAxis(guard,focus.p);
        const auto ground=City.ground(guard.stand).h;
        const auto normal=nl::turn(toward.yaw()+nl::halfTurn);
        const auto r=nl::right(normal);
        const auto eye=guard.stand+toward*2.57+r*.512;
        const auto aim=guard.stand+r*.512;
        Set(FNLScene::World(eye,ground+1.53),FNLScene::World(aim,ground+1.24),55.5);
        return;
    }
    if(Page==ENLPage::Photo&&bPausedStory){
        int32 sx=1600,sy=900;if(PC())PC()->GetViewportSize(sx,sy);
        const double aspect=nl::clamp(double(sx)/std::max(1,sy),1.25,2.4);
        const double height=nl::clamp(.075+8.32*std::tan(PhotoFov*nl::tau/720.)/aspect,1.36,3.07);
        Set(FNLScene::World(nl::V{-1526.08,266.16},1.64),FNLScene::World(nl::V{-1528.02,253.26},height),PhotoFov);return;
    }
    if(driving&&ViewIdle>1.25&&std::abs(v->speed)>1.7&&Page!=ENLPage::Photo){
        ViewYaw=nl::turn(ViewYaw+nl::turn(v->pose.ang-ViewYaw)*(1.-std::exp(-Dt*(bFirst?11.:4.7))));
        ViewPitch=nl::mix(ViewPitch,bFirst?-.058:-.173,1-std::exp(-1.9*Dt));
    }
    if(bFirst||Page==ENLPage::Photo){
        const double eyeOffset=driving?(bus?1.92:bike?1.55:1.171):(Person.Gender==1?1.535:1.65);
        const nl::V forward=nl::front(focus.ang);
        double bounce=driving?.015*std::sin(WorldTime*9.)*std::abs(v->speed)/35.:.023*std::sin(2.*Sim->cadence)*nl::clamp(Sim->motion/4.,0,1);
        nl::V p=focus.p;
        if(Bikes.pushing(*Sim))p-=forward*.078+forward.cw()*.526;
        else if(driving)p+=forward*(bike?.06:bus?1.64:.345)+forward.cw()*(bike?0.:bus?-.41:-.333);
        FVector eye=FNLScene::World(p,focus.h+eyeOffset+bounce);
        if(Sim->inWater&&!driving)eye.Z=-16.+1.9*std::cos(Sim->cadence)+1.2*std::sin(WorldTime*2.42);
        Set(eye,eye+Facing(ViewYaw,ViewPitch+(driving?v->pitch*.78:0))*1250,Page==ENLPage::Photo?PhotoFov:driving?88:84,driving?v->roll*12.:0.);return;
    }
    double distance=(driving?(bus?8.55:bike?4.56:6.97):3.68)*Zoom;
    double cameraLevel=driving?(bus?1.9:bike?1.26:1.47):1.29;
    if(Sim->inWater)cameraLevel=-.205-focus.h;
    double lateral=driving?0:Sim->inWater?.13:.36;
    const nl::V aim=focus.p+nl::right(ViewYaw)*lateral;
    const double aimY=focus.h+cameraLevel;
    const auto offset=nl::front(ViewYaw)*(-std::cos(ViewPitch)*distance);
    double eyeY=aimY-std::sin(ViewPitch)*distance;
    double surface=City.ground(aim+offset,focus.h,.7).h;
    eyeY=std::max(eyeY,std::min(focus.h+.42,surface+.39));
    if(Sim->inWater)eyeY=std::max(.29,eyeY+.66);
    double f=City.cameraFraction({focus.p,aimY,0},{aim+offset,eyeY,0},.1);
    nl::V p=focus.p+(aim+offset-focus.p)*f;
    double h=nl::mix(aimY,eyeY,f);
    if(focus.h<-.7&&!Sim->inWater)h=std::min(-.86,h);
    FVector Eye=FNLScene::World(p,h);
    if(bViewSet&&f>.998&&FVector::DistSquared(Eye,SmoothEye)<350.*350.){
        Eye=FMath::Lerp(SmoothEye,Eye,1.-std::exp(-Dt*(driving?15.8:25.5)));
    }
    double speed=driving?std::abs(v->speed):Sim->motion;
    Set(Eye,FNLScene::World(aim,aimY),driving?74.+std::min(12.,speed*.35):69.5+std::min(4.,speed*.55),driving?v->roll*4:0.);
}

