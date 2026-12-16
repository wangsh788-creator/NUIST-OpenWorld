#pragma once
#include "CampusSim.h"

// Kinematic targets in the same forward/right/up centimetres as FNLRig.
// The world path owns collision and position. This layer only articulates
// the avatar, using the authored bind lengths for each body.
namespace nl::vaultpose {
struct Point {
    double f=0.,r=0.,z=0.;
    Point operator+(Point b)const{return {f+b.f,r+b.r,z+b.z};}
    Point operator-(Point b)const{return {f-b.f,r-b.r,z-b.z};}
    Point operator*(double k)const{return {f*k,r*k,z*k};}
    double length()const{return std::sqrt(f*f+r*r+z*z);}
};
struct Angles {
    double pitch=0.,roll=0.,yaw=0.;
    Point rotate(Point p)const{
        const double c=std::cos(roll),s=std::sin(roll);
        const double y=p.r*c+p.z*s,z=p.z*c-p.r*s;
        const double cp=std::cos(pitch),sp=std::sin(pitch);
        const double x=p.f*cp-z*sp;
        return {x*std::cos(yaw)-y*std::sin(yaw),x*std::sin(yaw)+y*std::cos(yaw),z*cp+p.f*sp};
    }
};
struct Limb {
    double upper=0.,knee=0.,ankle=0.,lean=0.;
    Point hand{},pole{},contact{};
    double plant=0.;
};
struct Frame {
    Point shift{},eye{};
    Angles torso{},head{};
    Limb side[2];
    double weight=0.,hands=0.,down=0.,aim=0.;
};
inline double unit(double v){return clamp(v,0.,1.);}
inline double ramp(double v,double lo,double hi){return ease((v-lo)/(hi-lo));}
inline Point local(Pose base,Pose target){
    const V q=(target.p-base.p)*100.;
    return {q.dot(front(base.ang)),q.dot(right(base.ang)),(target.h-base.h)*100.};
}
inline double gait(const TraversalState& t,double speed){
    if(!t.active()&&!t.armed&&t.withdraw<=0.)return speed;
    const double distance=(t.top.p-t.from.p).dot(front(t.grip.ang))*100.;
    return std::min(t.entrySpeed,.86*ramp(distance,27.,83.)+6.9*ramp(distance,83.,132.));
}
inline Pose basis(const TraversalState& t,Pose at){
    if(!t.active()&&!t.armed&&!t.withdraw)return at;
    const double age=t.armed?t.held:t.withdraw>0.?t.withdraw:t.elapsed+(t.kind==TraversalKind::Climb?t.hold:0.);
    const double settle=ramp(t.elapsed,t.riseTime+t.crossTime*.61,t.duration-.013);
    const double gap=(t.top.p-at.p).dot(front(t.grip.ang));
    const double square=.76*ramp(.392-gap,0.,.113);
    const double weight=mix(square,1.,ramp(age,0.,.093))*(1.-settle);
    at.ang=turn(at.ang+turn(t.grip.ang-at.ang)*weight);
    return at;
}
inline Frame solve(const TraversalState& t,Pose at,double stride,bool female){
    Frame out;
    if(!t.visual()||t.duration<=0.||t.crossTime<=0.||t.riseTime<=0.)return out;
    at=basis(t,at);
    const bool high=t.kind==TraversalKind::Climb;
    const double fit=female?.93714:1.;
    const double h0=female?86.017:91.8;
    const double upperZ=female?39.448:42.1,upperX=female?1.737:1.8;
    const double lowerZ=female?37.761:40.3,lowerX=female?-1.448:-1.5;
    const double thigh=std::hypot(upperZ,upperX),shin=std::hypot(lowerZ,lowerX);
    const double restA=std::atan2(upperX,upperZ),restB=std::atan2(lowerX,lowerZ);
    const bool reaching=t.armed||t.withdraw>0.;
    const double elapsed=reaching?0.:t.elapsed;
    const double age=reaching?(t.armed?t.held:t.withdraw):elapsed+(high?t.hold:0.);
    const double prep=reaching?unit(age/t.hold):high?1.:0.;
    const bool recovering=!t.active()&&!reaching;
    const double recovery=recovering?unit(t.cushion/.185):1.;
    const double up=unit(elapsed/t.riseTime);
    const double over=unit((elapsed-t.riseTime)/t.crossTime);
    const double drop=unit((elapsed-t.riseTime-t.crossTime)/(t.duration-t.riseTime-t.crossTime));
    const double lip=(t.top.h-t.anchor.h)*100.;
    const auto edge=local(at,t.top);
    const double contact=ramp(lip,37.,77.);
    const double wide=unit((t.topLength-.42)/.99);
    const double active=std::sin(stride+.37)>=0.?1.:-1.;
    const double load=high?prep:ramp(up,.02,.48);
    const double release=ramp(-edge.f,-14.,26.);
    const double across=4.*over*(1.-over);
    const double unfold=t.onto?mix(.64*ramp(over,.21,1.),1.,drop):drop;
    const double clear=unit(1.-ramp(unfold,.05,.94));
    const double tuck=(.41*ramp(up,.08,.58)+.59*ramp(up,.47,.975))*clear;
    const double reach=load*clear*(1.-release);
    const double impulse=std::sin(unit(drop)*halfTurn);
    // Early compression keeps the apparent centre of mass below the collision
    // root while the hips rise to the lip. Extend again only on the clear side.
    const double startHip=(reaching?at.h:t.from.h)*100.-t.top.h*100.+h0-9.6*prep;
    const double crestHip=mix(67.,37.6,contact)*fit;
    const double endHip=(t.to.h-t.top.h)*100.+h0-(t.wet?8.8:10.42)*fit;
    double hip=mix(startHip,crestHip,ease(up))+(10.+5.*wide)*across;
    if(t.onto)hip+=ramp(over,.31,.995)*std::max(0.,endHip-crestHip-6.);
    const double leaveHip=t.onto?std::max(crestHip,endHip-6.):crestHip;
    if(drop>0.)hip=mix(leaveHip,endHip,.16*drop+.84*drop*drop)+impulse*2.5;
    if(t.onto)hip+=3.2*std::sin(drop*halfTurn);
    if(recovering)hip=endHip;
    const double lean=.11*prep*(1.-up)+.84*reach*(high?ramp(up,.09,.70):1.)+.45*tuck*(1.-reach);
    double forward=(-.087*(1.-tuck)*prep-15.7*tuck+5.*over*clear)*fit;
    forward-=reach*2.34;
    if(over<.01&&edge.f>0.){
        const double headZ=hip+59.*fit*std::cos(lean)-14.;
        forward-=ramp(12.-headZ,0.,12.)*std::max(0.,forward+std::sin(lean)*60.+16.-edge.f);
    }
    // Both legs share a continuous pelvis and actual bind offsets. The
    // leading knee rises first, then the second shoe follows over the lip.
    for(int n=0;n<2;++n){
        const int side=n?1:-1;
        const double lead=active*side;
        auto& leg=out.side[n];
        const double early=high?prep:load;
        const double time=unit(up+.041*lead*std::sin(up*halfTurn));
        const double folded=ease(time)*clear;
        const double loose=early*(1.-folded)*clear;
        const double flex=ramp(unfold,.42,.99);
        const double angleA=.12+.46*flex+.325*loose+
            (1.67+.108*lead+.029*across)*folded;
        const double angleB=-.15-.30*flex-.89*loose+
            (-.629+.118*lead-.035*across)*folded;
        const double shoe=.043*folded-.27*loose+.075*lead*impulse;
        leg.upper=angleA-restA;
        leg.knee=angleB-restB-leg.upper;
        leg.ankle=shoe-leg.upper-leg.knee;
        leg.lean=-side*(.024+.139*folded+.038*loose);
        const double kneeZ=hip-thigh*std::cos(angleA);
        const double kneeX=thigh*std::sin(angleA);
        const double footX=kneeX+shin*std::sin(angleB);
        // Keep knees and toes back until they clear the face of the obstacle.
        if(drop==0.&&over<.02){
            forward-=ramp(14.-kneeZ,0.,12.)*std::max(0.,forward+kneeX+9.8-edge.f);
            const double shoeZ=kneeZ-shin*std::cos(angleB);
            forward-=ramp(16.-shoeZ,0.,12.)*std::max(0.,forward+footX+19.9-edge.f);
        }
    }
    out.shift={forward,-active*2.1*tuck,hip+edge.z-h0};
    if(recovering)out.shift.z=-10.42*fit;
    out.torso={-.053-lean-.189*ramp(drop,.37,1.),active*(.047*tuck+.024*across),
               active*(.126*across+.036*tuck-.038*reach)};
    out.head={-.78*out.torso.pitch-.061*tuck,-out.torso.roll*.6,-out.torso.yaw*.79};
    const Point body=out.shift+Point{-.10,0.,female?85.829:91.6};
    const auto head=body+out.torso.rotate({-.70*fit,0.,59.2*fit});
    out.eye=head+out.torso.rotate(out.head.rotate({7.2*fit,0.,13.9*fit}));
    out.weight=ramp(age,0.,.108)*ease(recovery);
    out.hands=ramp(age,0.,high?.061:.088)*ease(recovery);
    out.down=tuck*.446+reach*.086;
    out.aim=unit(tuck*.8+reach*.4);
    for(int n=0;n<2;++n){
        const int side=n?1:-1;
        const double lead=side*active;
        auto& arm=out.side[n];
        const Point shoulder=body+out.torso.rotate({0.,(female?17.105:18.9)*side,46.10*fit});
        auto grip=t.grip;
        grip.p+=right(grip.ang)*(side*.228*fit);
        grip.h+=.102*fit+(female&&high?.006:0.);
        arm.contact=local(at,grip);
        const double length=(arm.contact-shoulder).length();
        const double span=female?60.25:64.21;
        const double heightReady=ramp(shoulder.z-edge.z,-24.,11.);
        const double meet=heightReady*(high?ramp(prep+up,.41,1.12):ramp(up,.16,.71));
        const auto center=local(at,t.grip);
        const double letGo=std::max(ramp(-edge.f+lead*3.5,-6.,24.),ramp(std::abs(center.r),15.,38.));
        arm.plant=contact*meet*(1.-letGo)*ramp(span-length,.03,4.);
        // The contact is stationary in world space. Release before the wrist
        // reaches full extension, then open the elbows for the descent.
        const double stretch=contact*load*clear;
        const Point hanging={15.+lead*8.7+12.*impulse,side*(25.+11.*impulse),64.+8.*lead*impulse};
        const Point swing={48.+lead*4.+7.*across,side*(28.+6.2*across),88.+lead*4.+10.*across};
        const Point neutral=(hanging*(1.-tuck)+swing*tuck)*fit+out.shift;
        Point air=neutral;
        if(over<.997&&drop<=0.){
            const double approach=stretch*(1.-letGo);
            Point above=arm.contact;
            above.f-=13.*(1.-meet)+10.*(1.-heightReady);
            above.z+=19.*(1.-meet)+12.*letGo;
            air=neutral*(1.-approach)+above*approach;
        }
        arm.hand=air*(1.-arm.plant)+arm.contact*arm.plant;
        if(over<=0.){
            const double guard=(1.-arm.plant)*ramp(edge.z+23.-arm.hand.z,0.,27.);
            arm.hand.f-=guard*std::max(0.,arm.hand.f-edge.f+18.84);
            const double loft=reaching?mix(72.,161.,prep):161.;
            arm.hand.z=std::min(arm.hand.z,loft*fit);
            arm.hand.r+=side*9.*(1.-heightReady)*load;
        }
        arm.pole={-.69-.21*reach,side*(.565+.11*impulse),.09-.31*stretch};
    }
    return out;
}
// A descending shoulder must not drag the camera boom through the rail
// behind it. Raise the boom over that lip, keeping the look target on the
// rider. Use the crossed plane, not a timer, so stopping just after the
// landing does not pull the camera back into the same fence.
inline double armLift(const TraversalState& state,Pose at,V cameraOffset,double baseY,double pitch){
    if(state.kind==TraversalKind::None||state.u<=.34||state.indoor||state.wet||state.onto)return 0.;
    const V normal=front(state.grip.ang);
    const V beyond=at.p-state.top.p-front(state.top.ang)*state.topLength;
    const double depth=beyond.dot(normal),arm=-cameraOffset.dot(normal);
    if(arm<=-.44||depth<-.42||depth>arm+1.58||beyond.size2()>121.)return 0.;
    const double crossing=ramp(state.u,.34,.61)*ramp(depth,-.42,.09);
    // Blend out as the camera swings parallel to the fence. A hard switch
    // at the broad-phase boundary can be visible even at low rotation speed.
    const double weight=crossing*ramp(arm,-.44,.18)*(1.-ramp(depth-arm,.25,1.58))*
                        (1.-ramp(std::abs(beyond.dot(normal.cw())),3.7,6.8))*
                        (1.-ramp(pitch,0.,.42));
    const double room=state.top.h+.23-baseY;
    // Smooth the transition as the avatar drops below the top of the lip.
    const double lift=room<-.16?0.:room>.16?room:(room+.16)*(room+.16)/.64;
    return std::min(1.66,lift)*weight;
}
struct Lens { V p{};double h=0.,aim=0.,pitch=0.; };
inline Lens lens(const TraversalState& state,Pose at,double stride,bool female,double restAim=1.29){
    const auto pose=solve(state,at,stride,female);
    const double mixIn=pose.weight;
    at=basis(state,at);
    const double slide=mix(clamp((pose.eye.f-7.)*.01,-.16,.235),-.163,pose.aim)*mixIn;
    const double sway=clamp(pose.eye.r*.005,-.05,.05)*mixIn;
    const double view=mix(female?1.535:1.65,pose.eye.z*.01,mixIn);
    const double immersion=state.wet?ramp(state.u,.87,1.):0.;
    const double aim=mix(mix(restAim,view-.246,mixIn),-.205-state.to.h,immersion);
    return {at.p+front(at.ang)*slide+right(at.ang)*sway,at.h+mix(view,-.16-state.to.h,immersion),aim,-pose.down*mixIn};
}
} // namespace nl::vaultpose
