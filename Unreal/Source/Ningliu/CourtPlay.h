#pragma once
#include "SportsHall.h"

// Court coordinates are metres along the gym's east, north and up axes.
// Only the entry pose and the view angle use the outdoor map's reference frame.
namespace nl {
struct CourtVector {
    double x=0,y=0,h=0;
    V xy()const{return {x,y};}
    CourtVector operator+(CourtVector d)const{return {x+d.x,y+d.y,h+d.h};}
    CourtVector operator-(CourtVector d)const{return {x-d.x,y-d.y,h-d.h};}
    CourtVector operator*(double k)const{return {x*k,y*k,h*k};}
    double dot(CourtVector d)const{return x*d.x+y*d.y+h*d.h;}
    CourtVector cross(CourtVector d)const{return {y*d.h-h*d.y,h*d.x-x*d.h,x*d.y-y*d.x};}
    double len()const{return std::sqrt(dot(*this));}
    Pose world()const{return {hall::court(x,y),h,0.};}
};
struct CourtBallState {
    CourtVector p,v,spin;
    CourtVector rotation;
    double scalar=1.;  // Quaternion in the court frame, integrated from spin.
    void rotate(double dt);
};
struct CourtPlay {
    enum class Phase {Off,Ready,Charging,Lifting,Flight,Pass};
    enum class Result {Pending,Swish,Bank,RimIn,Short,Long,Left,Right,RimOut};
    enum class Contact {Floor,Board,Rim,Frame};
    // sports.py uses a 21 mm wide, 23 mm high ring with its base at G+3.035.
    static constexpr double radius=.1195,gravity=9.81,deck=.062;
    static constexpr double goalY=12.425,goalH=.055+3.035+.023*.5;
    static constexpr double ringR=.243-.021*.5,wire=.0115;
    static constexpr double interval=1./480.,riseTime=80.*interval,ramp=1.2;
    // A practice pace clock, with no shot penalty. It advances only while
    // the player holds the ball, on the same fixed ticks as the shot.
    static constexpr int ticksPerSecond=int(1./interval+.5);
    int heldTicks=0;
    int shotSeconds()const{return 24-heldTicks/ticksPerSecond;}
    static CourtVector hoop(int side){return {0.,side*goalY,goalH};}
    static int worth(V pos,int side);
    static double heading(V dir){return turn(std::atan2(dir.x,dir.z)-hall::angle);}
    static double faceBasket(Pose at,double yaw);
    static CourtVector hand(double set,double extension,bool female);
    struct Delivery {
        CourtVector start,velocity;
        double time=0;
        CourtVector at(double t)const{return start+velocity*t-CourtVector{0.,0.,gravity*t*t*.5};}
    };
    struct Sound {
        double level=0,pitch=1.;
        bool swish=false;
    };
    Phase phase=Phase::Off;
    Result result=Result::Pending;
    CourtBallState ball;
    Sound sound;
    Delivery release;
    int points=0,attempts=0,made=0,streak=0,best=0;
    int end=1,value=2,award=0,floorHits=0,rimHits=0,boardHits=0;
    double yaw=0,held=0,power=0,ideal=0,window=0,distance=0,error=0;
    double phaseTime=0,age=0,resultAge=0;
    double dribble=0;
    bool female=false,aligned=false,inBounds=false;
    bool active()const{return phase!=Phase::Off;}
    bool ready()const{return phase==Phase::Ready;}
    bool charging()const{return phase==Phase::Charging;}
    bool inHands()const{return ready()||charging()||phase==Phase::Lifting;}
    bool planted()const{return charging()||phase==Phase::Lifting||(phase==Phase::Flight&&age<.35);}
    bool timed()const{return std::abs(power-ideal)<=window;}
    bool playable()const{return inBounds&&distance>=1.15;}
    double scale()const{return female?.937:1.;}
    double set()const;
    double extension()const;
    double bend()const;
    double lift()const;
    double tracking()const;
    CourtVector carry()const;
    Delivery plan(Pose player)const;
    void begin(Pose player,double view,bool isFemale);
    void stop(){phase=Phase::Off;sound={};}
    void cancel();
    void step(double dt,Pose player,double view,bool heldNow,bool tap,double speed=0.);
    void review(Pose player,double view,bool isFemale,int stage);
private:
    V feet{};
    double remainder=0,lastBounce=-100.,onGround=0,passTime=0,startSet=0;
    double dribbleTime=0,drop=0;
    bool waitRelease=false;
    CourtVector passFrom;
    void aim(Pose player,double view);
    void handle(double dt,double speed);
    CourtVector origin(Pose player,CourtVector offset,double up)const;
    void launch();
    void physics();
    bool hit(CourtVector closest,double skin,Contact kind);
    void frame(int side);
    void finish(Result what,int side=0);
    void returnPass(Pose player);
};
} // namespace nl
