#include "NingliuMode.h"

bool ANingliuMode::ActionsAllowed()const{
    return bGameStarted&&Page==ENLPage::Play&&!bRide&&!Flight.flying&&!Record.pending()&&
        !Court.active()&&!Bikes.toss.active()&&Sim->driving<0&&Sim->onFloor&&!Sim->inWater&&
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
    Scene.Sound(TEXT("start"),.42*SoundVolume);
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
        Scene.Sound(TEXT("next"),.35*SoundVolume);
    }else if(Record.stage==stage)return;
    else if(Record.stage==nl::Conduct::Stage::Signed)Scene.Sound(TEXT("stamp"),.64*SoundVolume);
    else Scene.Sound(TEXT("next"),.31*SoundVolume);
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
