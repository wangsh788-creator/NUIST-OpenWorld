// SI units throughout the simulation. p.x is east, p.z is south, height is up.
// This module also builds with a stock C++20 compiler for deterministic route tests.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
namespace nl {
constexpr double tau=6.2831853071795864769;
constexpr double halfTurn=tau*.5;
inline double clamp(double v,double a,double b){return std::max(a,std::min(v,b));}
inline double mix(double a,double b,double t){return a+(b-a)*t;}
inline double ease(double v){v=clamp(v,0,1);return v*v*(3-2*v);}
inline double turn(double angle){return std::remainder(angle,tau);}
inline double approach(double a,double b,double step){return a+clamp(b-a,-step,step);}
struct V {
    double x=0,z=0;
    V operator+(V q)const{return {x+q.x,z+q.z};}
    V operator-(V q)const{return {x-q.x,z-q.z};}
    V operator*(double k)const{return {x*k,z*k};}
    V operator/(double k)const{return {x/k,z/k};}
    V& operator+=(V q){x+=q.x;z+=q.z;return *this;}
    V& operator-=(V q){x-=q.x;z-=q.z;return *this;}
    double dot(V q)const{return x*q.x+z*q.z;}
    double size2()const{return x*x+z*z;}
    double len()const{return std::sqrt(size2());}
    V unit()const{return *this/std::max(.000001,len());}
    V cw()const{return {-z,x};}
    double yaw()const{return std::atan2(x,-z);}
};
inline V front(double a){return {std::sin(a),-std::cos(a)};}
inline V right(double a){return {std::cos(a),std::sin(a)};}
struct Pose {V p;double h=0,ang=0;};
struct Bounds {
    V low{1e10,1e10},high{-1e10,-1e10};
    void expand(V p){
        low.x=std::min(p.x,low.x);low.z=std::min(p.z,low.z);
        high.x=std::max(p.x,high.x);high.z=std::max(p.z,high.z);
    }
    bool near(V p,double d=0)const{return p.x>=low.x-d&&p.z>=low.z-d&&p.x<=high.x+d&&p.z<=high.z+d;}
};
struct Area {
    std::vector<V> pts;
    Bounds bounds;
    bool contains(V p)const;
    V closest(V p)const;
};
struct Solid {Area outline;double top=0,bottom=0;};
struct Pole {V p;double r,top,bottom;};
struct Cut {
    V center;
    double angle,half,slope,w,depth;
    double level(double u)const{return .046-depth*ease((half+slope-std::abs(u))/slope);}
};
struct Deck {V start;double h0;V end;double h1,width;};
struct Step { Area area;double h;};
struct Road {std::vector<V> points;double width=0;std::string name,kind,id;};
struct Lane {V a,b;double width;int road;};
struct PointOfInterest {std::string name;V p;double angle;std::string kind;};
struct Floor {double h=.045;int road=-1,tunnel=-1;bool wet=false,platform=false,track=false;};
struct Halt {std::string name;V p;double angle,dist;};
struct Obstacle {int kind,index;};
class City {
    using Hash=std::unordered_map<uint64_t,std::vector<Obstacle>>;
    Hash grid;
    void add(V a,V b,double pad,int kind,int idx);
    const std::vector<Obstacle>& query(V p)const;
public:
    std::vector<Solid> blocks;
    std::vector<Pole> poles;
    std::vector<Area> ponds,sports;
    std::vector<Cut> cuts;
    std::vector<Deck> decks;
    std::vector<Step> steps;
    std::vector<Road> roads;
    std::vector<Lane> lanes;
    std::vector<PointOfInterest> labels;
    std::vector<V> line;
    std::vector<double> chain;
    std::vector<Halt> stations;
    std::array<std::vector<Pose>,4> paths;
    bool load(const uint8_t* data,size_t size);
    // Shuttle service area. 'h' distinguishes campus tunnels from the public
    // road directly above them. The map-only overload includes the tunnels.
    bool inCampus(V p,double margin=0)const;
    bool inCampusAt(V p,double h)const;
    bool busFits(V p,double yaw,double h=std::numeric_limits<double>::quiet_NaN())const;
    Floor ground(V p,double oldH=.045,double climb=.55)const;
    bool resolve(V& p,double height,double radius,double tall,double lastH=0)const;
    bool blocked(V p,double h,double r,double tall)const{const V a=p;return resolve(p,h,r,tall,h)&&(p-a).size2()>.0000002;}
    double cameraFraction(Pose from,Pose to,double minD=.1)const;
    Pose rail(double distance,int direction=1)const;
};
enum class Type:int {Sedan=0,Shuttle=1,Scooter=2};
struct Vehicle {
    Type type=Type::Sedan;
    Pose pose,home;
    V vel;
    double spin=0,steer=0,speed=0,vert=0,roll=0,pitch=0,steerYaw=0,slide=0;
    bool braking=false,sunk=false,air=false;
    double halfWidth()const{return type==Type::Scooter?.34:type==Type::Shuttle?.99:.94;}
    double halfLength()const{return type==Type::Scooter?.87:type==Type::Shuttle?2.91:2.31;}
    double height()const{return type==Type::Scooter?1.74:type==Type::Shuttle?2.76:1.45;}
    double axle()const{return type==Type::Scooter?1.158:type==Type::Shuttle?3.49:2.742;}
    double radius()const{return type==Type::Scooter?.245:type==Type::Shuttle?.341:.333;}
    bool overlaps(V& p,double h,double r)const;
};
struct Commands {
    double throttle=0,steer=0,view=0;
    bool sprint=false,brake=false,jump=false;
    double speedLimit=0; // Optional physical cap for walking a scooter.
};
struct Run {
    const City* city=nullptr;
    Pose player{{-1170.5,464.5},.05,-1.39};
    V walking;
    double lift=0,cadence=0,motion=0,metres=0,driven=0,skytime=16*60+32,clockRate=.1;
    double impact=0;
    bool onFloor=true,inWater=false,enteredWater=false,busBoundary=false;
    int driving=-1;
    std::vector<Vehicle> cars;
    explicit Run(const City& town);
    const Pose& focus()const{return driving<0?player:cars[driving].pose;}
    int closestCar(double reach=2.35)const;
    bool interact();
    void place(V target,double yaw,double h=.05);
    void restoreVehicle();
    bool normalizeShuttles();
    void tick(double dt,const Commands& input,double rain=0);
    void drive(double dt,const Commands& input,double rain);
    void walk(double dt,const Commands& input);
};
struct S8 {
    enum Phase {Approaching, DoorsOpening, Waiting, Closing, Departing, Gone};
    Phase phase=Approaching;
    int direction=1,target=0;
    double time=0,duration=23,door=0,speed=0,position=0,start=0,end=0;
    int announcement=0;
    const City* city=nullptr;
    explicit S8(const City& town):city(&town){begin();}
    void begin(bool instant=false,int stop=0,int dir=1);
    void leave();
    void tick(double dt,bool rider);
    Pose car(int index=0)const{return city->rail(position+index*19.84*direction,direction);}
    bool canExit()const{return door>.87&&phase!=Closing;}
    int pathIndex()const{return target*2+(direction<0?1:0);}
};
} // namespace nl

