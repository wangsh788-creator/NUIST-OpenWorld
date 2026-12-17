#pragma once
#include "CampusSim.h"

// Old checkpoints may occupy the space now taken by bank and
// bridge railings. Stay on the same level and prefer a dry, walkable shoulder.
namespace nl {
inline bool newRailContact(const City& city,V at,double radius){
    for(const auto& block:city.blocks){
        const bool bridge=std::abs(block.top-1.14)<.002&&std::abs(block.bottom+.49)<.002;
        const bool shore=std::abs(block.top-1.22)<.002&&std::abs(block.bottom+.17)<.002;
        if(!(bridge||shore)||block.outline.pts.size()!=4||!block.outline.bounds.near(at,radius))continue;
        if(block.outline.contains(at)||(block.outline.closest(at)-at).size2()<radius*radius)return true;
    }
    return false;
}
inline bool bankReturn(const City& city,Pose& pose){
    if(std::abs(pose.h-.055)>.42||!city.blocked(pose.p,pose.h,.286,1.73)||!newRailContact(city,pose.p,.30))return false;
    const bool inside=city.inCampusAt(pose.p,pose.h);
    const int site=city.paidSite(pose);
    for(double radius:{.39,.56,.81,1.04,1.32,1.64,2.08,2.68}){
        double best=-1.;
        Pose target=pose;
        for(int j=0;j<24;++j){
            const V dir=front(tau*j/24.);
            const V at=pose.p+dir*radius;
            const auto floor=city.footing(at,pose.h,.42);
            if(floor.wet||std::abs(floor.h-pose.h)>.36||city.blocked(at,floor.h,.34,1.74))continue;
            if(city.fenceBetween(pose.p,at,pose.h)||city.paidSite({at,floor.h,pose.ang})!=site||
               city.inCampusAt(at,floor.h)!=inside)continue;
            const V extra=at+dir*.32;
            const auto next=city.footing(extra,floor.h,.42);
            const double space=!next.wet&&std::abs(next.h-floor.h)<.36&&!city.blocked(extra,next.h,.3,1.74)?2.:0.;
            const double rank=space+(floor.road<0?.40:0.)+.25*front(pose.ang).dot(dir);
            if(rank>best){best=rank;target={at,floor.h,pose.ang};}
        }
        if(best>=0.){pose=target;return true;}
    }
    return false;
}

// Move only vehicles intersecting changed scenery. Check both the
// chassis and wheel track and prefer the saved heading.
template<class Contact>
inline bool relocateVehicle(Run& sim,int id,Contact changed){
    if(!sim.city||id<0||id>=int(sim.cars.size()))return false;
    auto& car=sim.cars[id];
    const auto start=car.pose;
    if(car.air||car.sunk||std::abs(start.h-.055)>.42)return false;
    const auto& city=*sim.city;
    const double radius=car.halfWidth(),half=car.halfLength()-radius;
    bool overlaps=false;
    for(double k:{0.,1.,-1.,.5,-.5}){
        const auto at=start.p+front(start.ang)*(half*k);
        if(city.blocked(at,start.h,radius,car.height())&&changed(city,at,radius+.008)){
            overlaps=true;break;
        }
    }
    if(!overlaps)return false;
    const bool inside=city.inCampusAt(start.p,start.h);
    const auto fits=[&](Pose dst){
        const V f=front(dst.ang);
        if(city.inCampusAt(dst.p,dst.h)!=inside||city.fenceBetween(start.p,dst.p,start.h))return false;
        if(inside&&car.type==Type::Scooter&&!city.scooterFits(dst.p,dst.ang,dst.h))return false;
        if(car.type==Type::Shuttle&&!city.busFits(dst.p,dst.ang,dst.h))return false;
        for(double k:{0.,1.,-1.,.5,-.5}){
            const V at=dst.p+f*(half*k);
            if(city.blocked(at,dst.h,radius+.055,car.height()))return false;
            for(const auto& other:sim.cars){
                if(&other==&car||other.sunk||(at-other.pose.p).size2()>25.)continue;
                V probe=at;
                if(other.overlaps(probe,dst.h,radius+.02))return false;
            }
        }
        for(double k:{0.,.5,-.5})for(double side:{-.78,.78}){
            const auto g=city.ground(dst.p+f*(car.axle()*k)+f.cw()*(radius*side),dst.h);
            if(g.wet||std::abs(g.h-dst.h)>.21)return false;
        }
        return true;
    };
    for(double gap:{.24,.43,.67,.94,1.24,1.61,2.04,2.51,3.04,3.62,4.32,5.15,6.3,7.8,
                    9.,10.5,12.,16.,18.,21.,25.,30.,36.}){
        for(double difference:{0.,tau*.25,-tau*.125,tau*.125}){
            if(gap<3.62&&difference!=0.)continue;
            for(int j=0;j<32;++j){
                const V pt=start.p+right(start.ang+double(j)*tau/32.)*gap;
                const auto ground=city.ground(pt,start.h);
                if(ground.wet||std::abs(ground.h-start.h)>.29)continue;
                const Pose dst{pt,ground.h,turn(start.ang+difference)};
                if(!fits(dst))continue;
                if((car.home.p-start.p).size2()<.01&&std::abs(car.home.h-start.h)<.25)car.home=dst;
                car.pose=dst;car.vel={};car.speed=car.vert=car.slide=car.steer=car.roll=car.pitch=car.steerYaw=0.;
                car.braking=true;
                if(sim.driving==id){sim.inWater=false;sim.enteredWater=false;}
                return true;
            }
        }
    }
    return false;
}
inline bool bankVehicle(Run& sim,int id){
    return relocateVehicle(sim,id,newRailContact);
}
} // namespace nl
