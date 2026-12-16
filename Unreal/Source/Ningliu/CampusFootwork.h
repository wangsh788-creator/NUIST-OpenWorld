#pragma once
#include "CampusSim.h"

// Included after AvatarPose.inl so the walking and seated poses use the
// same measured shoe contact function. Offsets are centimetres and angles
// are radians. Nothing here edits the simulation's root or collision hull.
namespace nl::footwork {
struct Request {
    double phase=0.,speed=0.,time=0.,length=0.;
    int actor=0;
    bool female=false;
};
struct Foot {
    double forward=0.,up=0.,pitch=0.,floor=0.,cycle=0.,duty=0.;
    bool planted=false;
};
struct Step {
    Foot foot[2];
    double weight=0.,run=0.,fit=1.,stride=0.,level=0.;
};
inline double cubic(double a,double b,double da,double db,double t){
    const double q=t*t;
    return a+(b-a)*(3.*q-2.*q*t)+da*(q*t-2.*q+t)+db*(q*t-q);
}
inline double fraction(double n){return n-std::floor(n);}
inline double contactX(double shoe,double x,double h){
    return x*std::cos(shoe)+h*std::sin(shoe);
}
inline double shoeDepth(double angle,bool female){
    if(!female)return nl::avatar::sole(angle);
    // The authored female shoe differs in length and depth. Transform
    // the support direction before evaluating the shared profile.
    const double x=.9071*std::sin(angle),z=.937*std::cos(angle);
    return nl::avatar::sole(std::atan2(x,z))*std::hypot(x,z);
}
inline Step targets(Request r){
    Step p;
    p.fit=r.female?.93714:1.;
    p.weight=ease((std::abs(r.speed)-.039)/.89);
    p.run=ease((std::abs(r.speed)-3.32)/2.57);
    p.stride=r.length>0.?r.length:mix(204.,328.,p.run);
    const double span=std::min(p.stride*.507,mix(94.8,87.9,p.run)*p.fit);
    const double duty=span/p.stride;
    const double heel=mix(.242,.105,p.run),toe=mix(-.91,-1.147,p.run);
    const double rear=r.female?-7.146:-7.878,frontEdge=r.female?17.458:19.246;
    const double depth=r.female?8.714:9.3;
    const double rollIn=contactX(heel,rear,depth)-rear;
    const double rollOut=frontEdge-contactX(toe,frontEdge,depth);
    const double reach=(span-rollIn-rollOut)*.5;
    for(int n=0;n<2;++n){
        const int sign=n?1:-1;
        auto& shoe=p.foot[n];
        shoe.cycle=fraction(r.phase/tau-.25+n*.5+1.);
        shoe.duty=duty;
        const double c=shoe.cycle;
        double pitch=0.,forward=0.,lift=0.;
        if(c<=duty){
            const double t=c/duty;
            // Heel strike, flat sole, toe off. During each roll the contact
            // point stays fixed against the road, even as the ankle turns.
            const double down=ease(t/.236),up=ease((t-.643)/.357);
            pitch=heel*(1.-down)+toe*up;
            const double correction=pitch>0?contactX(heel,rear,depth)-contactX(pitch,rear,depth):
                rollIn+frontEdge-contactX(pitch,frontEdge,depth);
            forward=reach-p.stride*c+correction;
            shoe.planted=true;
        }else{
            const double s=(c-duty)/(1.-duty);
            const double derivative=-p.stride*(1.-duty);
            const double tuck=mix(49.,54.,p.run)*p.fit;
            const double pass=46.1*p.fit;
            // Ground velocity is continuous at both boundaries. The knee
            // folds on recovery before the heel starts moving forward.
            if(s<.157)forward=cubic(-reach,-tuck,derivative*.157,0.,s/.157);
            else if(s<.831)forward=cubic(-tuck,pass,0.,0.,(s-.157)/.674);
            else forward=cubic(pass,reach,0.,derivative*.169,(s-.831)/.169);
            const double curl=mix(-1.05,-1.48,p.run);
            pitch=mix(toe,curl,ease(s/.182));
            pitch=mix(pitch,heel,ease((s-.18)/.59));
            const double recovery=ease(s/.24)*ease((.784-s)/.62);
            const double clearance=ease(s/.48)*ease((1.-s)/.251);
            lift=(mix(8.34,26.21,p.run)*recovery+mix(6.94,9.62,p.run)*clearance)*p.fit;
        }
        const double stagger=sign*1.74*(r.actor%2==0?1.:-1.);
        shoe.pitch=pitch*p.weight;
        shoe.forward=mix(stagger,forward,p.weight);
        shoe.up=shoeDepth(shoe.pitch,r.female)+lift*p.weight;
        shoe.planted|=p.weight<.01;
    }
    return p;
}
// Sample both ends of each sole against the existing floor resolver. Never
// search down through a bridge or reach over a kerb for the next floor.
// The two-contact fit is only used for gentle continuous slopes.
template<class Ground>
inline void conform(Step& step,Pose root,bool female,Ground ground){
    const auto forward=nl::front(root.ang),rightward=nl::right(root.ang);
    for(int n=0;n<2;++n){
        auto& foot=step.foot[n];
        const auto origin=root.p+forward*((foot.forward-.30)*.01)+
            rightward*((n?1.:-1.)*(female?.101:.109));
        const double heel=female?-.071:-.079,toe=female?.175:.192;
        const auto rear=ground(origin+forward*heel,root.h,.18);
        const auto fore=ground(origin+forward*toe,root.h,.18);
        if(rear.wet||fore.wet||std::abs(root.h-rear.h)>.172||std::abs(root.h-fore.h)>.172)continue;
        const double rise=fore.h-rear.h;
        const double ledge=ease((std::abs(rise)-.048)/.037);
        const double high=100.*(std::max(rear.h,fore.h)-root.h);
        if(ledge>=1.)foot.floor=high;
        else{
            const double tangent=rise/(toe-heel);
            const double relative=rear.h-heel*tangent-root.h;
            const double lift=shoeDepth(foot.pitch,female)*(std::hypot(1.,tangent)-1.);
            foot.floor=mix(100.*relative+lift,high,ledge);
            foot.pitch+=std::atan(tangent)*(1.-ledge);
        }
    }
}
// Keep the simulation's discrete step height, but absorb a sudden riser in
// the pelvis and knees. Continuous grades, flat ground and ordinary gait
// retain their unfiltered foot targets. Discard history on teleports,
// abrupt heading changes and time discontinuities.
struct Cushion {
    struct Filter {
        double previous=0.,offset=0.;
        double next(double value,double dt,bool follow,double rate){
            const double change=value-previous;
            if(!follow)offset=0.;
            else{
                if(std::abs(change)>std::max(2.75,dt*161.))offset-=change;
                const double decay=std::abs(offset)*std::exp(-rate*dt);
                const double gap=std::max(decay,std::abs(offset)-dt*285.);
                offset=clamp(std::copysign(gap,offset),-23.,38.);
                if(std::abs(offset)<.008)offset=0.;
            }
            previous=value;
            return offset;
        }
    } pelvis,legs[2];
    Pose last{};
    double stamp=-1.;
    void smooth(Step& s,Pose at,double seconds){
        const double dt=seconds-stamp;
        const bool same=(at.p-last.p).size2()<1.e-10&&std::abs(at.h-last.h)<1.e-8;
        const bool follow=stamp>=0.&&dt>=0.&&dt<.112&&(dt>0.||same)&&
            (at.p-last.p).size2()<.82&&std::abs(at.h-last.h)<.36&&std::abs(turn(at.ang-last.ang))<.85;
        const double base=at.h*100.;
        s.level=pelvis.next(base,dt,follow,19.);
        for(int n=0;n<2;++n){
            auto& shoe=s.foot[n];
            const double delta=legs[n].next(base+shoe.floor,dt,follow,18.);
            shoe.floor+=shoe.planted?std::max(-3.6,delta):delta;
        }
        stamp=seconds;last=at;
    }
};
inline double softLimit(double value,double ceiling,double width){
    const double w=clamp((width-std::abs(value-ceiling))/width,0.,1.);
    return std::min(value,ceiling)-width*.25*w*w;
}
struct Limb {
    double thigh=0.,knee=0.,ankle=0.,fore=0.,shoulder=0.,spread=0.,lean=0.;
};
struct Stance {
    Limb limb[2];
    double forward=0.,right=0.,drop=0.;
    double pitch=0.,roll=0.,yaw=0.,nod=0.,tilt=0.,look=0.;
};
inline Stance solve(Request r,const Step& step){
    Stance s;
    const double w=step.weight,sprint=step.run,fit=step.fit;
    const double hipH=r.female?86.017:91.8;
    const double uZ=r.female?39.448:42.1,uX=r.female?1.737:1.8;
    const double lZ=r.female?37.761:40.3,lX=r.female?-1.448:-1.5;
    const double a=std::hypot(uZ,uX),b=std::hypot(lZ,lX);
    const double upperRest=std::atan2(uX,uZ),lowerRest=std::atan2(lX,lZ);
    const double t=r.time+r.actor*2.714;
    const double breath=std::sin(2.19*t+.216*std::sin(.66*t));
    const double idle=.73*std::sin(t*.67)+.27*std::sin(t*1.22+1.9);
    const double swing=std::sin(r.phase)*w,cross=std::cos(r.phase)*w;
    const double mid=std::cos(2.*r.phase);
    s.forward=(.41*idle*(1.-w)+.64*swing)*fit;
    s.right=(2.15*idle*(1.-w)+1.74*cross)*fit;
    double hip=step.level+mix(hipH-.078+.064*breath,(85.15+3.22*mid+sprint*(1.74-5.03*mid))*fit,w);
    for(const auto& f:step.foot){
        const double x=f.forward-s.forward;
        const double reach=a+b-.018-.17*w;
        hip=softLimit(hip,f.up+f.floor+std::sqrt(std::max(1.,reach*reach-x*x)),.077+2.12*w);
    }
    s.drop=hip-hipH;
    s.pitch=-.021-.056*w-.109*sprint+.009*breath;
    s.roll=.041*idle*(1.-w)+.043*cross;
    s.yaw=-.043*idle*(1.-w)+.096*swing;
    s.nod=-s.pitch*.73+.012*breath+.019*std::sin(t*1.01);
    s.tilt=-s.roll*.82+.019*std::sin(.825*t+.24);
    s.look=-s.yaw*.65+(.094*std::sin(.72*t)+.027*std::sin(1.41*t))*(1.-w);
    for(int n=0;n<2;++n){
        const auto& f=step.foot[n];auto& leg=s.limb[n];
        const int side=n?1:-1;
        const double dx=f.forward-s.forward,dz=hip-f.up-f.floor;
        const double d=clamp(std::hypot(dx,dz),std::abs(a-b)+.02,a+b-.01);
        const double upper=std::atan2(dx,dz)+std::acos(clamp((d*d+a*a-b*b)/(2.*a*d),-1.,1.));
        const double lower=std::atan2(dx-a*std::sin(upper),dz-a*std::cos(upper));
        leg.thigh=upper-upperRest;
        leg.knee=lower-lowerRest-leg.thigh;
        leg.ankle=f.pitch-leg.thigh-leg.knee;
        leg.lean=std::asin(clamp(s.right/std::max(14.,dz),-.12,.12));
        const double oscillation=std::sin(r.phase+(n?halfTurn:0.)+.11)*w;
        leg.shoulder=-.074-.093*w-.147*sprint-oscillation*(.465+.438*sprint)+
            (1.-w)*(.031*breath+.054*side*idle+.033*std::sin(t*.91+side));
        leg.fore=.192+.24*w+.744*sprint-.133*side*cross+.019*breath;
        leg.spread=-side*(.084+.034*sprint+.018*breath);
    }
    return s;
}
} // namespace nl::footwork
