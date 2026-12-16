#include "NingliuMode.h"

bool ANingliuMode::ActionsAllowed()const{
    return bGameStarted&&Page==ENLPage::Play&&!bRide&&!Sim->posture.active()&&!Line.state.aboard&&!Flight.flying&&!Record.pending()&&
        !Court.active()&&!Sports.active()&&!Bikes.toss.active()&&Sim->driving<0&&Sim->onFloor&&!Sim->inWater&&
        (!School.active()||(School.between<0&&School.seat<0));
}

FString ANingliuMode::RoleName(nl::Role Kind)const{
    switch(Kind){
        case nl::Role::Friend:return TEXT("室友");
        case nl::Role::Guard:return TEXT("门岗保安");
        case nl::Role::Lecturer:return TEXT("任课教师");
        case nl::Role::Classmate:return TEXT("上课的同学");
        case nl::Role::Rider:return TEXT("骑车人");
        case nl::Role::Partner:return TEXT("陪练");
        default:return TEXT("路过的同学");
    }
}

void ANingliuMode::Practice(bool Restart){
    if(!bSandbox)return;
    if(Action.drill.active()&&!Restart){
        Action.stop();Gesture={};Note(TEXT("已结束陪练。"),1.5);return;
    }
    if(!ActionsAllowed()||School.active()||!nl::hall::floor(Sim->player))return;
    const auto spot=nl::hall::court(0.,1.04);
    const auto start=nl::hall::court(0.,-1.48);
    // Don't start a session on top of a vehicle from a previous free flight.
    for(const auto& v:Sim->cars){
        if(v.sunk)continue;
        auto partnerPt=spot,playerPt=start;
        if(v.overlaps(partnerPt,.06,.42)||v.overlaps(playerPt,.06,.42)){
            Note(TEXT("场地中央有车，挪开后按 U 再开始。"),3.2);return;
        }
    }
    Action.stop();Gesture={};
    Sim->place(start,-nl::hall::angle,.062);
    Action.drill.start({spot,City.ground(spot,.06).h,(start-spot).yaw()});
    Action.bearing=ViewYaw=-nl::hall::angle;
    ViewPitch=-.137;ViewIdle=0.;bViewSet=false;
    bAutoExit=false;ToastTime=0;
    Scene.Sound(TEXT("stamp"),.42*SoundVolume);
}

void ANingliuMode::AfterContact(double Dt){
    Action.after(*Sim,School,Record,Dt);
    auto& drill=Action.drill;
    if(drill.active()){
        const nl::V gap=Sim->player.p-drill.npc.p;
        if(gap.size2()<.62*.62){
            const auto toward=gap.size2()>.0001?gap.unit():nl::front(drill.npc.ang);
            auto other=drill.npc.p+toward*.62;
            bool clear=!City.blocked(other,Sim->player.h,.29,1.76);
            for(const auto& v:Sim->cars)if(!v.sunk&&v.overlaps(other,Sim->player.h,.32)){clear=false;break;}
            if(clear)Sim->player.p=other;
        }
    }
    if(Action.swingCue)Scene.Sound(TEXT("swing"),.53*SoundVolume,Action.strike==3?.84:1.+.04*Action.strike);
    if(Action.impactCue)Scene.Sound(TEXT("touch"),.74*SoundVolume,Action.strike==3?.83:1.);
    if(Action.guardCue)Scene.Sound(TEXT("guard"),.56*SoundVolume);
    if(Action.landed&&nl::Role(Action.landed>>32)==nl::Role::Student){
        if(const auto* pose=Action.response(Action.landed))Life->pauseActor(uint32(Action.landed),pose->duration());
    }
    if(Action.landed){
        if(const auto* target=Action.find(Action.landed)){
            const bool police=Record.pending()?Record.police:
                !(School.active()||target->role==nl::Role::Friend||City.inCampusAt(target->at.p,target->at.h));
            if(Response.attend(*Sim,School,Action,*target,police,ViewYaw))
                Scene.Sound(TEXT("message"),.28*SoundVolume,.88);
        }
    }
    if(Record.pending()){
        bAutoExit=false;ToastTime=0.;Gesture={};
        Save(false);
    }
}

void ANingliuMode::MeetInput(bool Advance,double Dt){
    if(!Advance||!Record.inside())return;
    const auto stage=Record.stage;
    if(Record.interact()){
        // The clock advances once, on leaving. A reload at the desk cannot
        // avoid the narrative cost or apply the cost a second time.
        const int minutes=Record.minutes();
        Sim->skytime=std::fmod(Sim->skytime+minutes,1440.);
        LastHour=int(Sim->skytime/60.);
        WorldTime+=10.*minutes;
        bViewSet=false;Action.stop();Gesture={};KeyDelay=FMath::Max(.16,Dt);
        Note(FString::Printf(TEXT("%s  ·  已耽搁 %d 分钟，手机可查记录。"),
             Record.police?TEXT("笔录已签字"):TEXT("已收到警告处分"),minutes),5.);
        Scene.Sound(TEXT("step_alt"),.27*SoundVolume,1.54);
    }else if(Record.stage==stage)return;
    else if(Record.stage==nl::Conduct::Stage::Signed)Scene.Sound(TEXT("stamp"),.64*SoundVolume);
    else Scene.Sound(TEXT("step_alt"),.22*SoundVolume,1.18);
    Save(false);
}

namespace {
void PlantFeet(FNLRig& Rig,double bend,double split){
    for(int side:{-1,1}){
        const double hip=bend+split*side;
        Rig.Bone(side<0?TEXT("thighL"):TEXT("thighR"),hip,-.085*side);
        Rig.Bone(side<0?TEXT("shinL"):TEXT("shinR"),-2.*bend);
        Rig.Bone(side<0?TEXT("footL"):TEXT("footR"),2.*bend-hip);
    }
}
}


void ANingliuMode::SampleContact(FNLRig& Rig,nl::Role Kind,uint32 Id,nl::Pose At){
    Action.add(Kind,Id,At,Sim->player);
    if(Action.responses.empty()||!Rig.Root)return;
    const auto* reaction=Action.response(nl::castId(Kind,Id));
    if(!reaction)return;
    const bool riding=Kind==nl::Role::Rider;
    const bool seated=riding||Kind==nl::Role::Classmate;
    const double bend=reaction->fall(),pulse=reaction->jolt(),brace=reaction->brace();
    const double side=reaction->side;
    if(!seated){
        // Keep both shoes in contact with the original patch of ground.
        // The recoil is a weight shift and knee bend, not a second movement
        // system that can kick an NPC through railings or onto another floor.
        const double knee=.072*brace+1.024*bend+.133*pulse;
        const double lower=(Rig.Asset==TEXT("female")?.797:.838)*(1.-std::cos(knee));
        At.ang+=nl::turn(reaction->turnTo-At.ang)*brace;
        Rig.Pose(At,0.,0.,-lower);
        PlantFeet(Rig,knee,side*(.118*brace+.125*bend));
    }
    const double deflect=nl::clamp(nl::turn(reaction->turnTo-At.ang),-.85,.85)*brace;
    Rig.Bone(TEXT("torso"),-.05+.28*pulse-.441*bend-.1*brace,.138*side*pulse+.13*bend,.16*side*pulse+.38*deflect);
    Rig.Bone(TEXT("head"),.112*pulse-.22*bend+.06*brace,.082*side*pulse,.52*deflect-.27*side*pulse);
    if(riding)return;
    const double shoulder=Rig.Asset==TEXT("female")?134.:142.;
    for(int s:{-1,1}){
        const double response=nl::clamp(1.-14.*reaction->age,0.,1.)+.59*(1.-brace);
        Rig.Reach(s,FVector(29.+11.*pulse+8.*bend-21.*response,
            (14.+11.*pulse+11.*bend)*s,shoulder-9.+7.*pulse-36.*bend-49.*response),
            FVector(-.23,.76*s,-.97));
    }
}

void ANingliuMode::ActionPose(FNLRig& Rig,nl::Pose At,bool bOpponent){
    const auto& d=Action.drill;
    using Phase=nl::Sparring::Phase;
    const bool extend=d.phase==Phase::Reach;
    const bool lead=d.phase==Phase::Feint;
    const double swing=bOpponent?(extend?nl::ease(d.timer/.117)*nl::ease((.375-d.timer)/.258):0.):Action.extension();
    const int hand=bOpponent?(d.turn%2?-1:1):(Action.strike==2?1:-1);
    const bool cross=!bOpponent&&Action.strike==3;
    const double rest=bOpponent?1.:Action.stance;
    const double duck=bOpponent?0.:Action.slip();
    const double block=bOpponent?(d.protects()||d.deflect>0.?1.:.19):Action.guard;
    const double wind=bOpponent?(lead?nl::ease(d.timer/.25):0.):
        (Action.arming?nl::ease(Action.confirm/nl::Action::pressTime):
         (Action.striking()?std::sin(nl::halfTurn*nl::clamp(Action.elapsed/Action.hitTime(),0.,1.))*.53:0.));
    const double pain=bOpponent?0.:nl::ease((.446-d.playerPain)/.097)*nl::ease(d.playerPain/.349);
    const double slope=bOpponent?0.:Action.stepSide;
    const double knee=.164*rest+.139*block+.441*duck+.18*pain+.074*swing;
    const bool female=Rig.Asset==TEXT("female");
    const double chest=female?133.:142.;
    const double drop=(female?.795:.838)*(1.-std::cos(knee));
    const double roll=duck*slope*.22+hand*(.048*wind-.094*swing);
    const double twist=hand*(wind*.32-swing*(cross?.628:.4))+.106*rest;
    Rig.Pose(At,0.,0.,-drop);
    if((bOpponent?d.pace:Sim->motion)<.5||swing>.13||duck>.01||block>.58)
        PlantFeet(Rig,knee,.12*rest+.096*hand*swing);
    Rig.Bone(TEXT("torso"),-.021-.119*rest-.096*block-.256*duck-.186*swing+.17*pain,roll,twist);
    Rig.Bone(TEXT("head"),.092*rest+.069*duck+.087*swing+.08*pain,-.38*roll,-.8*twist);
    for(int s:{-1,1}){
        const bool active=s==hand;
        const double reach=active?swing:0.;
        const double out=active?wind:0.;
        const double drawBack=cross?std::sin(nl::halfTurn*swing)*15.:0.;
        const double ahead=nl::mix(10.,s<0?34.:29.,rest)-5.*block-16.*out;
        const double width=nl::mix(24.,16.,rest)-5.*block+8.*out;
        const double high=chest-nl::mix(59.,11.,rest)+15.*block-5.*out;
        Rig.Reach(s,FVector(nl::mix(ahead,cross?73.:80.,reach),
            s*(nl::mix(width,cross?-5.:4.,reach)+drawBack),
            nl::mix(high,bOpponent?127.:Action.targetHeight*100.+drop*100.,reach)),
            FVector(-.26,(.48+.55*out+.42*reach)*s,-1.));
    }
}

void ANingliuMode::CastPartner(){
    const auto& drill=Action.drill;
    const bool visible=drill.active()&&bGameStarted&&!School.active()&&!bRide&&
        Page!=ENLPage::Home&&Page!=ENLPage::Profile;
    if(!visible){Partner.Show(false);return;}
    if(!Partner.Root)Partner=Scene.Rig(TEXT("male"));
    Partner.Show(true);
    Scene.Outfit(Partner,1,2,0,5,false);
    Partner.Pose(drill.npc);
    Partner.Walk(drill.step,drill.pace,Seconds);
    if(!drill.over())ActionPose(Partner,drill.npc,true);
    SampleContact(Partner,nl::Role::Partner,1,drill.npc);
}

void ANingliuMode::AdvanceResponse(double Dt){
    if(Response.calls.empty())return;
    if(Response.tick(Dt))Scene.Sound(TEXT("message"),.46*SoundVolume,1.14);
    if(!Record.pending()||Record.inside()||Response.calls.empty())return;
    {
        auto* a=&Response.calls.back();
        // Leave the sandbox camera untouched. In a story cutaway keep both
        // the incident and the arriving staff member on screen.
        auto target=a->officer.p+(a->site.p-a->officer.p)*(bFirst?.15:.32);
        auto bearing=(target-Sim->player.p).yaw();
        if(!bFirst&&!School.active()){
            const auto& player=Sim->player;
            const auto q=a->path.back().p-player.p,tip=a->site.p-player.p;
            const double centre=tip.yaw();
            double best=-1.e9,view=centre;
            const double begin=(a->path.front().p-player.p).yaw();
            if(!a->hasView)for(int i=-12;i<=12;++i){
                const double yaw=centre+double(i)*.147;
                const auto side=nl::right(yaw);
                const double x=q.dot(side),z=tip.dot(side);
                const double separation=std::min({std::abs(x),std::abs(z),std::abs(x-z)});
                const double mark=3.2*separation+.18*(std::abs(x)+std::abs(z))-.07*std::abs(nl::turn(yaw-begin));
                if(mark<=best)continue;
                const auto eye=player.p-nl::front(yaw)*3.7+(q+tip)*.33;
                const auto f=City.cameraFraction({player.p,player.h+1.23,0.},{eye,player.h+2.29,0.},.1);
                if(mark-(1.-f)*3.>best){best=mark-(1.-f)*3.;view=yaw;}
            }
            if(!a->hasView){a->hasView=true;a->arrivalView=view;}else view=a->arrivalView;
            const double blend=nl::ease((6.1-(a->officer.p-player.p).len())/4.7);
            bearing=nl::turn(begin+nl::turn(view-begin)*blend);
        }
        const double k=1.-std::exp(-Dt*4.15);
        ViewYaw=nl::turn(ViewYaw+nl::turn(bearing-ViewYaw)*k);
        ViewPitch=nl::mix(ViewPitch,bFirst?-.129:-.256,k);
        ViewIdle=0.;
    }
}
void ANingliuMode::DrawResponse(){
    const bool show=bGameStarted&&!bRide&&!Record.inside()&&Page!=ENLPage::Home&&Page!=ENLPage::Profile;
    int count[2]={0,0};
    if(show&&Scene.Responders.Num()==6){
        // Prioritise nearby scenes if the player has been travelling quickly.
        const auto focus=Sim->focus();
        std::vector<const nl::Arrival*> active;
        for(const auto& call:Response.calls)
            if(call.sameFloor(School)&&(call.officer.p-focus.p).size2()<105.*105.)active.push_back(&call);
        std::sort(active.begin(),active.end(),[&](const auto* l,const auto* r){
            return (l->site.p-focus.p).size2()<(r->site.p-focus.p).size2();
        });
        for(const auto* a:active){
            const int kind=a->police?1:0;
            if(count[kind]>=3)continue;
            auto& person=Scene.Responders[3*kind+count[kind]++];
            person.Show(true);person.Pose(a->officer);
            person.Walk(a->step,a->pace,Seconds);
            const double t=a->age-a->duration;
            if(t>-.19){
                const double stop=nl::ease((t+.19)/.39)*nl::ease((3.43-t)/.66);
                person.Reach(1,FVector(12.+27.*stop,22.+19.*stop,83.+61.*stop),FVector(-.44,.42,-.8));
                person.Bone(TEXT("head"),.04*std::sin(t*4.),0.,.29*std::sin(t*1.72));
                person.Bone(TEXT("torso"),-.052*stop,0.,-.11*stop);
            }
        }
    }
    for(int i=0;i<Scene.Responders.Num();++i)
        if(i%3>=count[i/3])Scene.Responders[i].Show(false);
}
