// Include after the basketball implementation in CampusBasketball.cpp.
#include "FieldSportsGeometry.h"

bool ANingliuMode::FieldAction(int choice){
    using namespace nl::sports;
    if(choice==0&&Sports.active()){
        const auto stats=FString::Printf(TEXT("足球练习结束    %d 次射门    %d 球命中    最长连进 %d 球"),
                                         Sports.taken,Sports.goals,Sports.maxCombo);
        if(Sports.mode==Mode::Free)Note(stats,2.7);
        Scene.StopFieldSounds();Sports.stop();SportKeys={};bViewSet=false;ViewPitch=-.173;return true;
    }
    if(!Sim||!Sim->onFloor||bRide||Line.state.aboard||Line.state.waiting>=0||Flight.flying||School.active()||Record.pending()||
       Sim->posture.active()||Sim->metro.inside()||Sim->metro.live()||Bump.active()||
       Bikes.toss.active()||Sim->driving>=0||Sim->inWater||Track.active()||Court.active()||Action.drill.active())return false;
    auto next=Sports;
    const auto p=Sim->player;
    const bool ok=choice==1?next.cycle(p,ViewYaw):choice==2?next.restart(p,ViewYaw):next.start(p,ViewYaw);
    if(!ok)return false;
    const auto spot=next.startPose();
    if(City.blocked(spot.p,spot.h,.341,1.77)||std::abs(City.ground(spot.p).h-spot.h)>.05){
        Note(TEXT("起点被挡住了，换个位置再试。"),2.);return true;
    }
    for(const auto& v:Sim->cars)if(!v.sunk){
        auto at=spot.p;
        if(v.overlaps(at,spot.h,.41)){
            Note(TEXT("起点有车，请先挪开。"),2.3);return true;
        }
    }
    Sim->place(spot.p,spot.ang,spot.h);
    Sports=next;SportKeys={};Gesture={};Action.stop();Bump.reset();
    bAutoExit=false;bViewSet=false;ToastTime=0.;ViewIdle=0.;
    ViewYaw=spot.ang;ViewPitch=bFirst?-.174:-.132;
    Scene.StopFieldSounds();
    Scene.FieldSound(nl::fieldaudio::opening(Sports),SoundVolume);
    return true;
}
void ANingliuMode::FieldBefore(nl::Commands& cmd){
    if(!Sports.active())return;
    if(!Sim||bRide||Line.state.aboard||Flight.flying||Sim->driving>=0||School.active()||Sim->inWater||
       Record.pending()||Bikes.toss.active()||Court.active()||Track.active()||Action.drill.active()||Sim->posture.active()){
        Scene.StopFieldSounds();Sports.stop();SportKeys={};bViewSet=false;return;
    }
    Sports.prepare(cmd);
    const bool plant=Sports.planted()||(SportKeys.tap&&Sports.canKick());
    if(plant){cmd.steer=cmd.throttle=0.;Sim->walking={};}
    if(Sports.soccer())ViewPitch=nl::clamp(ViewPitch,bFirst?-1.21:-.83,.413);
    cmd.view=ViewYaw;
}
void ANingliuMode::FieldAfter(double dt){
    if(!Sports.active())return;
    using namespace nl::sports;
    const auto phaseBefore=Sports.phase;
    Sports.tick(dt,Sim->player,ViewYaw,SportKeys,Sim->driving<0&&!Sim->inWater,Sim->onFloor);
    SportKeys={};
    if(!Sports.active()){
        Scene.StopFieldSounds();bViewSet=false;
        Note(Sports.call==Call::OffField?TEXT("已经离开场地。本轮结束。"):TEXT("运动已中断，本轮成绩未计入。"),2.5);return;
    }
    if(Sports.soccer()&&(Sports.planted()||Sim->motion<.27))Sim->player.ang=Sports.yaw;
    const auto& signal=Sports.pulse;
    for(const auto hit:nl::fieldaudio::events(Sports,phaseBefore))Scene.FieldSound(hit,SoundVolume);
    if(signal.record&&!bSandbox&&!bTest&&!Save(false))
        Note(TEXT("成绩暂留在本次游戏。旅程写入失败，请按 F6 重试。"),4.);
}

namespace nlFieldMesh {
using Point=nl::sports::geometry::Point;
using Match=nl::sports::Match;
using Mode=nl::sports::Mode;
using Phase=nl::sports::Phase;
UProceduralMeshComponent* component(FNLScene& scene,const FProcMeshSection& surface,
                                    UMaterialInstanceDynamic* material,bool shadow=true){
    auto* out=NewObject<UProceduralMeshComponent>(scene.Host);
    out->SetupAttachment(scene.Host->GetRootComponent());
    out->SetCanEverAffectNavigation(false);
    out->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    out->SetGenerateOverlapEvents(false);
    out->SetProcMeshSection(0,surface);out->SetMaterial(0,material);
    out->SetCastShadow(shadow);out->RegisterComponent();
    return out;
}
void vertex(FProcMeshSection& mesh,FVector pt,FVector norm,FColor tint){
    FProcMeshVertex v;
    v.Position=pt;v.Normal=norm;
    const auto base=std::abs(norm.Z)>.89?FVector::ForwardVector:FVector::UpVector;
    v.Tangent=FProcMeshTangent(FVector::CrossProduct(base,norm).GetSafeNormal(),false);
    v.UV0=FVector2D::ZeroVector;v.Color=tint;
    mesh.SectionLocalBox+=v.Position;
    mesh.ProcVertexBuffer.Add(v);
}
void shell(FProcMeshSection& mesh,bool round){
    mesh.bEnableCollision=false;
    const int size=round?14580:816;
    mesh.ProcVertexBuffer.Reserve(size);mesh.ProcIndexBuffer.Reserve(size);
    auto emit=[&](Point a,Point b,Point c,uint32 colour){
        const auto face=(b-a).cross(c-a).normalized();
        const uint32 i=uint32(mesh.ProcVertexBuffer.Num());
        const auto shade=FNLScene::Color(colour).ToFColor(false);
        for(Point p:{a,b,c}){
            auto n=round?p.normalized():face;
            const double scale=round?nl::sports::Ball::radius*100.:100.;
            vertex(mesh,FVector(p.x,p.y,p.z)*scale,FVector(n.x,n.y,n.z),shade);
        }
        mesh.ProcIndexBuffer.Append({i,i+2u,i+1u});
    };
    if(round)nl::sports::geometry::football(emit);
    else nl::sports::geometry::cone(emit);
}
void contact(FProcMeshSection& mesh){
    mesh.bEnableCollision=false;
    constexpr int n=24;
    constexpr double radius[]={0.,5.5,11.,17.5};
    constexpr uint8 opacity[]={133,110,61,0};
    for(int k=0;k<4;++k)for(int i=0;i<(k?n:1);++i){
        const double t=i*nl::tau/n;
        vertex(mesh,{radius[k]*std::cos(t),radius[k]*std::sin(t),0.},
               FVector::UpVector,FColor(6,9,12,opacity[k]));
        if(!k)continue;
        const uint32 p=uint32(1+(k-1)*n+i),q=uint32(1+(k-1)*n+(i+1)%n);
        if(k==1)mesh.ProcIndexBuffer.Append({0u,q,p});
        else mesh.ProcIndexBuffer.Append({p-n,q-n,p,p,q-n,q});
    }
}
void kicker(FNLRig& body,const Match& m,const nl::Run& run,double seconds){
    if(m.mode==Mode::Sprint||!body.Root||!body.Root->IsVisible())return;
    body.TogglePart(TEXT("bag"),false);
    const bool kick=m.strikeAge<.57;
    if(!m.planted()&&!kick)return;
    auto p=run.player;p.ang=m.yaw;
    const double wind=m.phase==Phase::Windup?1.-nl::ease(1.-m.wait/Match::windup):m.holding()?1.:0.;
    const double follow=kick?1.-nl::ease((m.strikeAge-.082)/.47):0.;
    const double low=.021*m.power*wind+.014*follow;
    body.Pose(p,0.,0.,-low);body.Walk(0.,0.,seconds);
    const double swing=m.phase==Phase::Windup?1.-wind:follow;
    const double load=m.power*wind;
    body.Bone(TEXT("torso"),-.068-.14*load-.135*swing,.032+.11*swing,-.17*load+.29*swing);
    body.Bone(TEXT("head"),.047+.102*load,-.04,-.11*swing);
    body.Bone(TEXT("thighL"),.078+.15*load+.077*follow,-.08);
    body.Bone(TEXT("shinL"),-.17-.26*load-.12*follow);
    body.Bone(TEXT("footL"),.078+.11*load+.047*follow);
    body.Bone(TEXT("thighR"),-.41*load+(.79+.32*m.power)*swing,.038);
    body.Bone(TEXT("shinR"),-.88*load-.14*swing);
    body.Bone(TEXT("footR"),-.19*load+.098*swing);
    body.Bone(TEXT("upperArmL"),.11+.33*load-.28*swing,.16+.43*(swing+load));
    body.Bone(TEXT("upperArmR"),-.09-.34*load+.45*swing,-.16-.39*(swing+load));
    body.Bone(TEXT("foreArmL"),.23+.24*swing);body.Bone(TEXT("foreArmR"),.24+.2*load);
}
void assistant(FNLRig& rival,const Match& m,double seconds){
    const auto& f=m.field;
    if(m.mode==Mode::Sprint){
        const double dist=m.paceDistance();
        const double speed=m.pending()||m.finished()||dist>=100.?0.:100./(m.prior>0.?m.prior:16.35);
        rival.Pose({f.world(m.paceX(),Match::startLine+dist),f.base,f.yaw});
        rival.Walk(2.68*dist,speed,seconds);return;
    }
    const auto& k=m.keeper;
    const auto position=f.world(k.x,m.end*(f.length-.9));
    const auto facing=f.heading({0.,-double(m.end)});
    const double toward=-m.end*k.lean;
    const double relax=m.phase==Phase::Settled?nl::ease(m.wait/.72):m.finished()?0.:1.;
    const double reach=toward*relax;
    rival.Pose({position,f.base,facing},0.,.27*reach,k.jump*relax-.037);
    rival.Walk(0.,0.,seconds);
    rival.Bone(TEXT("torso"),-.183,.18*reach,0.);
    rival.Bone(TEXT("head"),.12,-.076*reach,0.);
    for(int s:{-1,1}){
        const double spread=.21+.12*std::abs(reach);
        rival.Bone(s<0?TEXT("thighL"):TEXT("thighR"),.24,-s*spread);
        rival.Bone(s<0?TEXT("shinL"):TEXT("shinR"),-.397);
        rival.Bone(s<0?TEXT("footL"):TEXT("footR"),.19);
        const auto hand=FVector(31.,s*48.+37.*reach,102.+49.*std::abs(reach)+9.*s*reach);
        rival.Reach(s,hand,FVector(-.12,.62*s,-.81));
    }
}
} // namespace nlFieldMesh

void FNLFieldSportsView::Draw(ANingliuMode& game){
    using namespace nlFieldMesh;
    const auto& m=game.Sports;
    const bool active=m.active()&&game.bGameStarted&&game.Sim&&!game.bRide&&!game.Line.state.aboard&&!game.Flight.flying&&
        game.Sim->driving<0&&game.Page!=ENLPage::Home&&game.Page!=ENLPage::Profile;
    if(!active&&!bVisible)return;
    bVisible=active;
    auto& scene=game.Scene;
    auto show=[](UProceduralMeshComponent* part,bool visible){
        if(part&&part->IsVisible()!=visible)part->SetVisibility(visible,true);
    };
    const bool hasBall=active&&m.soccer();
    if(hasBall&&!Ball){
        FProcMeshSection stitched,patch;
        shell(stitched,true);contact(patch);
        auto* leather=scene.Material(TEXT("solid"),true);
        leather->SetScalarParameterValue(TEXT("Roughness"),.68f);
        leather->SetScalarParameterValue(TEXT("Specular"),.33f);
        leather->SetScalarParameterValue(TEXT("Emit"),.093f);
        Ball=component(scene,stitched,leather);
        Spot=component(scene,patch,scene.Material(TEXT("ripple")),false);
    }
    show(Ball,hasBall);show(Spot,hasBall);
    if(hasBall){
        const auto at=m.ballPose();
        const auto spin=FRotator(FMath::RadiansToDegrees(-m.ball.spin),FMath::RadiansToDegrees(at.ang),17.);
        Ball->SetWorldLocationAndRotation(FNLScene::World(at),spin);
        const double scale=nl::clamp(.86+.31*m.ball.height,.8,1.79);
        Spot->SetWorldLocation(FNLScene::World(at.p,m.field.base+.021));
        Spot->SetWorldScale3D(FVector(scale,scale,1.));
        kicker(game.People[game.Person.Gender],m,*game.Sim,game.WorldTime);
    }
    const bool weave=active&&m.mode==Mode::Weave;
    if(weave&&!Cones[0]){
        FProcMeshSection shape;shell(shape,false);
        auto* surface=scene.Material(TEXT("solid"));
        for(auto& cone:Cones)cone=component(scene,shape,surface);
    }
    for(int i=0;i<Match::gates;++i){
        const auto centre=m.gate(i);
        for(int j=0;j<2;++j){
            auto* cone=Cones[2*i+j];show(cone,weave);
            if(!weave)continue;
            const auto pos=m.field.world(centre.x+(j?1.:-1.)*Match::gateHalf,centre.z);
            cone->SetWorldLocation(FNLScene::World(pos,m.field.base));
            const double size=i<m.passed?.73:1.;
            cone->SetWorldScale3D(FVector(size));
        }
    }
    const bool opponent=active&&(m.mode==Mode::Penalty||m.mode==Mode::Sprint);
    if(opponent&&!Rival.Root){
        Rival=scene.Rig(TEXT("male"));
        scene.Outfit(Rival,3,2,0,5,false);
        Rival.Color(TEXT("jacket"),FNLScene::Color(0xffb74d));
    }
    if(Rival.Root)Rival.Show(opponent);
    if(opponent){
        Rival.TogglePart(TEXT("bag"),false);Rival.TogglePart(TEXT("glasses"),false);
        assistant(Rival,m,game.WorldTime);
    }
}

bool FNLFieldSportsView::Camera(ANingliuMode& game,double seconds){
    using namespace nlFieldMesh;
    const auto& m=game.Sports;
    if(!m.soccer()||!game.Sim||!game.bGameStarted||game.Page==ENLPage::Photo)return false;
    const auto player=game.Sim->player;
    const auto ball=m.ballPose();
    const bool kicked=m.phase==Phase::Flight||m.phase==Phase::Settled;
    double watch=kicked?nl::ease((m.age-.038)/.41):0.;
    if(m.phase==Phase::Settled)watch*=nl::ease(m.wait/.62);
    const double yaw=kicked||m.phase==Phase::Windup?m.yaw:game.ViewYaw;
    const auto ahead=nl::front(yaw),right=nl::right(yaw);
    const auto direct=player.p+ahead*(game.bFirst?7.8:6.5)+right*(game.bFirst?0.:.28);
    const auto look=direct+(ball.p-direct)*std::min(watch,.91);
    const double pitch=game.ViewPitch,base=m.field.base;
    if(game.bFirst){
        const double eyeH=base+(game.Person.Gender==1?1.539:1.633);
        const auto eye=FNLScene::World(player.p+ahead*.083,eyeH);
        const auto gaze=nl::mix(eyeH+std::tan(pitch)*7.72,ball.h+.127,watch);
        game.Scene.View(eye,FNLScene::World(look,gaze),88.);
        game.SmoothEye=eye;game.bViewSet=true;return true;
    }
    const auto root=player.p+(ball.p-player.p)*(watch*.74);
    const double above=base+2.52+nl::clamp(-pitch*1.43,-.45,1.06)+
                       watch*.66*std::max(0.,m.ball.height-.34);
    const double zoom=nl::clamp(game.Zoom,.92,1.36);
    const auto desired=root-ahead*((4.72-.73*watch)*zoom)+right*(1.42-.35*watch);
    const auto anchor=nl::Pose{root,base+1.25,yaw};
    const double fraction=game.City.cameraFraction(anchor,{desired,above,yaw},.24);
    auto eye=FNLScene::World(root+(desired-root)*fraction,nl::mix(anchor.h,above,fraction));
    if(game.bViewSet&&fraction>.997&&FVector::DistSquared(eye,game.SmoothEye)<555.*555.)
        eye=FMath::Lerp(game.SmoothEye,eye,1.-std::exp(-seconds*14.3));
    // The nearest ball and the player's feet must clear the bottom score
    // strip on both 4:3 and ultrawide views, including the closest zoom.
    const double h=nl::mix(base-.21+pitch*3.6,ball.h+.34,watch);
    int32 width=1600,height=900;
    if(game.PC())game.PC()->GetViewportSize(width,height);
    const double ratio=nl::clamp(double(width)/std::max(1,height),1.28,2.47);
    const double fov=FMath::RadiansToDegrees(2.*std::atan(ratio*(.459-.036*watch)));
    game.Scene.View(eye,FNLScene::World(look,h),fov);
    game.SmoothEye=eye;game.bViewSet=true;return true;
}
