#pragma once
#include "CampusSim.h"
// All timers advance in played seconds. The game does not inspect the wall
// clock, device identifiers or network. The local phone simulates a scan.
namespace nl {
struct BikeStatus {
    double battery=100,borrowed=0,rest=0,ride=0;
    bool active=false;
};
struct BikeFleet {
    static constexpr int own=1;
    static constexpr V pickup{-1348.1,430.2},gate{-1353.2,400.4},rack{-1365.,390.};
    int stage=0,scanned=-1,pending=-1,event=0,previous=-1;
    double risk=0,nextCheck=75,nextRental=22,grace=0;
    unsigned random=219367;
    std::vector<BikeStatus> slots;
    std::vector<V> racks;
    void init(Run& sim);
    void tick(Run& sim,double dt,bool away=false);
    void before(Run& sim,Commands& keys);
    void departed(Run& sim,int id);
    const char* interact(Run& sim,int id);
    const char* choose(Run& sim,int kind,bool summon,double yaw);
    const char* scan(Run& sim,int id,bool unlock);
    bool valid(int id)const{return id>=0&&id<int(slots.size())&&slots[id].active;}
    bool rented(int id)const{return valid(id)&&id!=own&&slots[id].borrowed>0;}
    bool onQuest()const{return stage>0&&stage<4;}
    bool pushing(const Run& sim)const{return stage==2&&sim.driving==own;}
    bool legal(const Run& sim)const;
    int nearest(const Run& sim,int except=-1)const;
    V goal(const Run& sim)const;
    double charge(int id)const{return valid(id)?slots[id].battery:0.;}
    int count(bool used)const;
    std::string encode()const;
    bool decode(const std::string& str,const Run& sim);
private:
    std::vector<Pose> docks;
    void replenish(Run& sim);
    double rand01();
    bool tow(Run& sim);
    bool canStand(const Run& sim,int ignore,V pos,double ang,double h)const;
    bool bring(Run& sim,int id,double yaw);
    const char* mount(Run& sim,int id);
    bool inRange(const Run& sim,int id)const;
};
}
