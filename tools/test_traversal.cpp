// Deterministic end-to-end walk and room checks. No engine or save data.
#include "TeachingPlan.h"
#include "TraversalMotion.h"
#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>
using namespace nl;
namespace {
int checks=0,errors=0;
void check(bool ok,const char* label,int detail=0){
    ++checks;
    if(!ok&&++errors<36)std::fprintf(stderr,"FAIL %s (%d)\n",label,detail);
}
bool close(double x,double y,double tolerance=1.e-6){return std::abs(x-y)<tolerance;}
bool close(V a,V b,double tolerance=1.e-6){return (a-b).size2()<tolerance*tolerance;}
struct Course {
    std::vector<std::uint8_t> bytes{'N','L','1','2'};
    template<class T>void add(T n){
        const auto* p=reinterpret_cast<const std::uint8_t*>(&n);
        bytes.insert(bytes.end(),p,p+sizeof(T));
    }
    void values(std::initializer_list<float> list){for(float n:list)add(n);}
    void box(float x,float z,float width,float top,float bottom=0.f){
        add(4);values({x,z-2,x+width,z-2,x+width,z+2,x,z+2,top,bottom});
    }
    bool load(City& city){
        add(12);
        box(0,0,.216f,1.08f);
        box(0,8,.245f,2.04f);
        box(0,16,4.f,1.62f);
        box(0,24,.29f,.92f);box(-1.f,24,3.f,2.48f,2.07f);
        box(0,32,.3f,3.6f);
        box(0,40,.204f,.98f);box(.625f,40,2.f,3.7f);
        box(0,48,.002f,.735f);
        box(0,56,.27f,2.654f);
        box(0,72,.217f,1.102f);box(0,80,3.46f,.762f);
        add(1);values({0,62.f,.175f,3.65f,0.f});
        for(int i=0;i<5;++i)add(0);
        add(1);add(2);values({-30,0,30,0,4});
        for(int i=0;i<10;++i)add(0);
        return city.load(bytes.data(),bytes.size());
    }
};
constexpr double east=tau*.25;
Commands action(double yaw,bool held=true){
    Commands c;c.view=yaw;c.throttle=1.;c.jump=true;c.jumpHeld=held;c.allowTraversal=true;return c;
}
struct Trip {
    bool started=false,landed=false,wet=false,retreated=false;
    double highest=-1.e8;
    TraversalFailure failure=TraversalFailure::None;
    TraversalKind kind=TraversalKind::None;
};
Trip travel(Run& s,double yaw,double dt,bool held=true,TeachingPlan* room=nullptr,bool detailed=true){
    Trip result;
    auto cmd=action(yaw,held);
    Pose origin=s.player;
    double prior=0.;
    for(int k=0;k<int(4./dt)+2;++k){
        const auto was=s.player;
        if(room)room->walk(s,dt,cmd);else s.tick(dt,cmd);
        cmd.jump=false;
        auto& t=s.traversal;
        result.highest=std::max(result.highest,s.player.h);
        if(t.failure!=TraversalFailure::None)result.failure=t.failure;
        result.started|=t.started;result.landed|=t.landed;result.wet|=s.enteredWater;
        result.retreated|=t.phase==TraversalPhase::Retreat;
        if(t.started||t.active()||t.landed)result.kind=t.kind;
        if(t.active()){
            cmd.throttle=0.;
            if(detailed){
                check(t.u>=prior&&t.u<=1.,"normalized progress");prior=t.u;
                check(!s.onFloor&&s.driving<0&&!s.inWater,"airborne");
                check(close(s.getSafeSavePose().p,origin.p,.01),"safe origin");
                check(!s.interact(0)&&!s.requestPosture(1),"no mid-air vehicle/posture");
                check((s.player.p-was.p).len()<dt*7.2+.012&&std::abs(s.player.h-was.h)<dt*10.4+.013,"continuous motion");
                check(t.grip.h==t.top.h&&t.topLength>0.&&t.duration>0.,"anchor geometry");
                if(!room)check(!s.city->blocked(s.player.p,s.player.h,.281,1.73),"no wall overlap");
                else check(close(room->building().world(room->pos),s.player.p)&&close(room->smoothHeight,s.player.h),"room synchronised");
            }
        }
        if(t.landed||(!t.active()&&!t.armed&&(!result.started||s.onFloor)))break;
    }
    return result;
}
void simple(City& city){
    for(int fps:{4,24,60,144})for(double x:{-.2873,-.55,-.94}){
        Run s(city);
        for(int z:{0,8,16,48,80}){
            s.place({x,double(z)},east);
            const auto t=travel(s,east,1./fps);
            check(t.started&&t.landed&&s.onFloor,"valid traverse",z);
            check(s.player.p.x>.276,"other side",z);
            check(t.kind==((z==8||z==16)?TraversalKind::Climb:TraversalKind::Vault),"choice",z);
            if(z==16||z==80){
                const double h=z==16?1.62:.762;
                check(close(s.player.h,h,.001),"standing on top",z);
                const Pose saved=s.getSafeSavePose();
                s.place(saved.p,saved.ang,saved.h);
                for(int i=0;i<40;++i)s.tick(.016,{});
                check(s.onFloor&&close(s.player.h,h,.001),"platform persists at rest",z);
                Commands walk;walk.throttle=1.;walk.view=east;
                for(int i=0;i<175;++i)s.tick(.016,walk);
                check(s.player.p.x>4.9&&s.onFloor&&close(s.player.h,.055,.001),"walk off cap",z);
            }
        }
    }
    for(int z:{0,8,16,48,80})for(int degrees:{-60,-45,-30,30,45,60}){
        Run s(city);const double angle=east+degrees*tau/360.;
        s.place({-.385,double(z)},angle);
        const auto t=travel(s,angle,.021);
        check(t.landed&&!t.retreated,"oblique body clearance",degrees);
    }
    for(int z:{24,32,40}){
        Run s(city);s.place({-.53,double(z)},east);
        const auto t=travel(s,east,.016);
        check(!t.started&&s.player.p.x<0.,"unsafe route denied",z);
        const auto why=z==24?TraversalFailure::Headroom:z==32?TraversalFailure::TooHigh:TraversalFailure::Landing;
        check(t.failure==why,"failure described",z);
    }
    Run s(city);s.place({-1.32,0},east);
    check(travel(s,east,.016).failure==TraversalFailure::TooFar,"brief distance hint");
    s.place({-.43,8},east);auto jump=action(east,false);
    s.tick(.016,jump);jump.jump=false;
    check(!s.traversal.active()&&!s.onFloor&&s.lift>0.,"tap keeps ordinary jump");
    for(int i=0;i<90;++i)s.tick(.016,jump);
    check(s.player.p.x<-.285&&s.onFloor&&!s.traversal.active(),"tap does not climb");
    s.place({-.43,8},east);jump=action(east,true);s.tick(.073,jump);
    jump.jump=jump.jumpHeld=false;s.tick(.073,jump);
    check(!s.traversal.armed&&!s.traversal.active()&&!s.onFloor,"release before grab");
    s.place({-.42,0},east);jump=action(east);jump.allowTraversal=false;s.tick(.016,jump);
    check(!s.traversal.active()&&!s.onFloor,"ordinary control priority");
    s.place({-.95,0},east);
    check(s.requestPosture(1),"start crouched");
    for(int i=0;i<46;++i)s.tick(.016,{});
    s.tick(.016,action(east));
    check(!s.traversal.active()&&s.onFloor&&s.posture.goal()==0,"stand before jumping");
    s.place({-12.,0.},east);s.tick(.025,action(east));
    check(s.traversal.failure==TraversalFailure::None&&!s.onFloor&&!s.traversal.armed,"ordinary jump silent");
    s.place({-.4,0},east);s.tick(.024,action(east));s.place({-16.,0.},east);
    check(!s.traversal.active()&&s.traversal.failure==TraversalFailure::None,"place resets transient");
}
void changes(City& city){
    DamageField damage;
    city.damage=&damage;
    const auto& pole=city.poles.front();
    check(city.restoreBreak({ImpactKind::Tree,0,pole.p,{0.,-1.},.055,pole.r*1.76,pole.r*1.76,pole.r*19.6,false,15.}),"fallen log");
    Run s(city);s.place({-.66,63.16},east);
    const auto t=travel(s,east,.017);
    check(t.landed&&t.kind==TraversalKind::Vault,"log crossing");
    check(city.restoreBreak({ImpactKind::Wall,9,{0.,56.},{-1.,0.},.055,2.614,4.20,.305,true,15.}),"open wall");
    s.place({-.65,56.},east);
    s.tick(.017,action(east));
    check(!s.traversal.active()&&s.traversal.failure==TraversalFailure::None,"removed wall silent");
    s.place({-.51,72.},east);
    s.tick(.157,action(east));
    check(s.traversal.active()&&!s.mayRepair(),"defer repair during vault");
    auto& moving=s.cars.front();
    moving.pose={{1.556,72.},.055,0.};
    bool retreat=false;
    for(int k=0;k<190&&s.traversal.active();++k){
        s.tick(.016,{});
        retreat|=s.traversal.phase==TraversalPhase::Retreat;
    }
    check(retreat&&!s.traversal.active()&&s.onFloor&&close(s.player.p,{-.51,72.}),"moving obstacle backs out");
    check(!s.traversal.crossing.valid()&&!s.traversal.landed,"interrupted motion has no event");
    Run bus(city);bus.place({-.51,72.},east);
    auto key=action(east);key.traversalBus=&moving;
    bus.tick(.016,key);
    check(!bus.traversal.active()&&bus.traversal.failure==TraversalFailure::Landing,"reserved bus footprint");
    city.damage=nullptr;
}
void shoreline(const City& city,const char* rails){
    std::ifstream input(rails);
    int tried[3]={},wet[3]={};
    V a,b;int kind=0;
    while(input>>a.x>>a.z>>b.x>>b.z>>kind){
        if(kind<0||kind>2||(b-a).len()<2.4||wet[kind]>=10)continue;
        for(double sign:{-1.,1.}){
            const V d=(b-a).cw().unit()*sign,middle=(a+b)*.5;
            const V start=middle-d*.791;
            if(city.ground(start).wet||!city.ground(middle+d*.695).wet||city.blocked(start,.055,.286,1.73))continue;
            ++tried[kind];
            Run r(city);r.place(start,d.yaw());
            const auto result=travel(r,d.yaw(),.023);
            if(result.landed&&result.wet&&r.inWater){
                ++wet[kind];
                check((r.player.p-middle).dot(d)>.53&&r.player.h<-.5,"wet landing clears rail");
                r.tick(.016,action(d.yaw()));
                check(r.inWater&&!r.traversal.active()&&!r.enteredWater&&r.lift>0.,"swim stroke retains priority");
            }
        }
    }
    for(int i=0;i<3;++i){
        std::printf("Water type %d, %d of %d feasible\n",i,wet[i],tried[i]);
        check(wet[i]>=1,"new waterside fixture",i);
    }
}
void stations(const City& city){
    check(city.gates.size()==4,"station fixtures");
    for(int money=0;money<=MetroPass::ceiling;++money){
        MetroPass pass;pass.balance=money;
        check(!pass.reconcile(false)&&pass.adjustments==1&&pass.balance==money,"entry registration");
        const int paid=pass.reconcile(true);
        check(paid==std::min(money,2)&&pass.balance-pass.arrears==money-2&&pass.adjustments==2,"one fare at exit");
        const int net=pass.balance-pass.arrears;
        const int top=pass.topUp();
        check(pass.arrears==0&&pass.balance==net+top&&pass.funded(),"top-up settles balance");
        pass.express=true;
        check(!pass.reconcile(true)&&!pass.reconcile(false)&&pass.adjustments==2&&pass.balance==net+top,"free travel isolates fares");
    }
    MetroPass outstanding;outstanding.balance=0;
    for(int n=0;n<23;++n)outstanding.reconcile(true);
    check(outstanding.arrears==46&&!outstanding.funded(),"deferred receipts");
    outstanding.topUp();outstanding.topUp();
    check(!outstanding.funded()&&outstanding.arrears==6&&outstanding.balance==0,"partial repayment");
    outstanding.topUp();
    check(outstanding.funded()&&outstanding.balance==14&&!outstanding.arrears,"final repayment");
    for(int i=0;i<int(city.gates.size());++i)for(int dir:{-1,1})for(int lane:{0,-1,1})for(double slice:{.017,.241}){
        const auto& g=city.gates[i];
        Run r(city);
        const auto yaw=(g.out*dir).yaw();
        r.place(g.at(g.laneCenter(lane),-.615*dir),yaw,g.level);
        if(dir>0){r.metro.board(2);r.metro.site=g.station;}
        const int balance=r.metro.balance;
        const auto result=travel(r,yaw,slice);
        if(!result.landed)std::printf("gate %d dir %d lane %d h %.3f fail %d\n",i,dir,lane,r.player.h,int(result.failure));
        check(result.landed&&r.metro.inside()==(dir<0),"transit side",i);
        check(r.metro.balance==balance&&r.metro.event==MetroPass::None,"no additional transactions");
        check(r.traversal.crossing.valid()&&r.traversal.crossing.station==g.station,"arrival event");
        for(int k=0;k<8;++k)r.tick(.031,{});
        const auto c=r.traversal.takeCrossing();
        check(c.valid()&&c.bank==i&&c.dir==dir&&c.origin==(dir==1?2:-1),"event survives outer tick");
        check(!r.traversal.takeCrossing().valid(),"single consume");
        check(r.metro.validFor(city,r.player)&&g.depth(r.player.p)*dir>.34,"valid settled metro");
        check(r.metro.journeys==(dir>0?1:0),"one journey");
    }
    if(city.gates.empty())return;
    const auto& g=city.gates.front();
    Run r(city);
    r.place(g.at(0.,.81),(g.out*-1.).yaw(),g.level);
    check(r.metro.tap(city,r.player)==MetroPass::Accepted,"normal tap valid");
    r.tick(.02,action(r.player.ang));
    check(!r.traversal.active()&&!r.traversal.crossing.valid()&&r.traversal.failure==TraversalFailure::Busy,
          "active trip unchanged");
    r.place(g.at(0.,.61),(g.out*-1.).yaw(),g.level);
    r.enableRoam();
    auto input=action(r.player.ang);
    for(int i=0;i<22;++i){r.tick(.02,input);input.jump=false;}
    check(!r.traversal.crossing.valid()&&!r.traversal.active()&&r.metro.inside(),"roam observes only");
}
void rooms(const City& city){
    int total=0,social=0,socialRooms=0;
    for(int id=0;id<planSites;++id){
        TeachingPlan room;room.enter(id);
        Run r(city);
        int count=0;
        for(const auto& prop:room.props){
            if(prop.height>2.22)continue;
            for(int axis:{0,1})for(double sign:{-1.,1.}){
                const V d=axis?V{0.,sign}:V{sign,0.};
                const double half=axis?prop.half.z:prop.half.x;
                if(half>.67)continue;
                V origin=prop.center;
                auto space=[&](V q){return room.canStand(q-d*(half+.326))&&room.canStand(q+d*(half+.326));};
                if(!space(origin)){
                    const double across=axis?prop.half.x:prop.half.z;
                    const double shift=std::min(.15,across*.67);
                    if(space(origin+d.cw()*shift))origin+=d.cw()*shift;
                    else if(space(origin-d.cw()*shift))origin=origin-d.cw()*shift;
                    else continue;
                }
                const V p=origin-d*(half+.326);
                r.traversal.reset();room.pos=p;room.facing=turn(room.building().yaw+d.yaw());
                room.smoothHeight=room.ground(p);room.sync(r);
                const auto result=travel(r,room.facing,.033,true,&room);
                if(result.landed){
                    ++count;++total;
                    check(room.canStand(room.pos)&&r.onFloor&&r.traversal.indoor,"room landing",id);
                    check((room.pos-prop.center).dot(d)>half+.252,"cross full prop",id);
                }
            }
        }
        if(room.social()){social+=count;socialRooms+=count>0;}
        else{
            std::printf("Interior %d feasible crossings %d\n",id,count);
            check(count>0,"teaching and library props",id);
        }
    }
    std::printf("Social rooms %d of %d, %d crossings\n",socialRooms,planSites-interiorCount,social);
    check(socialRooms==planSites-interiorCount,"shared furniture adapter");
    check(total>40,"varied furniture");
    TeachingPlan room;room.enter(0);
    room.walls.clear();room.chairs.clear();
    room.props={{{0.,0.},{.331,.591},.93}};
    room.pos={-.66,0.};room.smoothHeight=room.base();room.facing=turn(room.building().yaw+east);
    room.chairs.push_back({{0.,0.},0,0,0,1});
    Run r(city);room.sync(r);
    const auto busy=travel(r,room.facing,.019,true,&room);
    check(!busy.started&&room.pos.x<-.58,"occupied seat unavailable");
    room.chairs.front().person=-1;room.sync(r);
    const auto free=travel(r,room.facing,.019,true,&room);
    check(free.landed&&room.pos.x>.61,"vacant position available");
}
void perimeter(const City& city){
    int sample=0;
    for(const auto& span:city.fences){
        if((span.b-span.a).len()<3.)continue;
        const auto d=(span.b-span.a).cw().unit();
        const auto middle=(span.a+span.b)*.5;
        const auto p=middle-d*.80;
        if(city.ground(p).wet||city.blocked(p,.055,.286,1.73))continue;
        Run r(city);r.place(p,d.yaw());
        const auto result=travel(r,d.yaw(),.023);
        if(result.landed&&result.kind==TraversalKind::Climb){
            ++sample;check((r.player.p-middle).dot(d)>.4,"over rail");
            if(sample==12)break;
        }
    }
    std::printf("Perimeter sample %d\n",sample);
    check(sample>=4,"real fence geometry");
}
}
int main(int argc,char** argv){
    City city;Course sample;
    if(!sample.load(city)){std::fprintf(stderr,"synthetic course failed\n");return 2;}
    simple(city);changes(city);
    if(argc>=2){
        std::ifstream in(argv[1],std::ios::binary);
        std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(in),{}};
        if(!city.load(bytes.data(),bytes.size())){std::fprintf(stderr,"map unavailable\n");return 2;}
        stations(city);perimeter(city);rooms(city);
        if(argc>=3)shoreline(city,argv[2]);
    }
    std::printf("%d checks, %d failures.\n",checks,errors);
    return errors?1:0;
}
