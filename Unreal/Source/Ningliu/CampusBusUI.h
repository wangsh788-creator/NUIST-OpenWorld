#pragma once
#include "CampusBus.h"

namespace nl::busui {
constexpr int stopBase=760,toggle=766,action=767,skip=768,view=769,fit=770,background=771;
constexpr int count=6;
constexpr bool valid(int i){return i>=0&&i<count;}
constexpr bool code(int c){return c>=stopBase&&c<=background;}
inline bool ready(const CampusBus& line){return line.ready()&&line.stops.size()==count;}
struct State {
    bool open=false;
    double mapWidth=1024.,mapHeight=686.;
};
struct Box {
    double x=0,y=0,w=0,h=0;
    double right()const{return x+w;}
    double bottom()const{return y+h;}
    V centre()const{return {x+w*.5,y+h*.5};}
    bool contains(V p)const{return p.x>=x&&p.x<=right()&&p.z>=y&&p.z<=bottom();}
    bool contains(Box b)const{return b.x>=x&&b.y>=y&&b.right()<=right()&&b.bottom()<=bottom();}
    bool covers(Box b,double gap=0.)const{
        return x<b.right()+gap&&right()+gap>b.x&&y<b.bottom()+gap&&bottom()+gap>b.y;
    }
    static Box around(V p,double w,double h){return {p.x-w*.5,p.z-h*.5,w,h};}
};
struct Drawer {
    Box map,tab,body,centre,main,jump;
    std::array<Box,count> rows{};
    bool open=false;
    Drawer(Box area,bool show):map(area),open(show&&area.w>=510.&&area.h>=475.){
        tab={area.x+44.,area.y+8.,166.,34.};
        if(!open)return;
        body={area.x+12.,area.y+49.,284.,388.};
        centre={body.right()-89.,body.y+9.,79.,32.};
        for(int i=0;i<count;++i)rows[i]={body.x+8.,body.y+52.+i*44.,body.w-16.,42.};
        main={body.x+10.,body.bottom()-57.,body.w-20.,44.};
        jump={main.right()-110.,main.y,110.,main.h};
    }
    bool hides(Box b)const{
        return !map.contains(b)||tab.covers(b,3.)||(open&&body.covers(b,3.))||
            Box{map.x,map.y,42.,42.}.covers(b,3.)||
            Box{map.x,map.bottom()-20.,466.,20.}.covers(b,3.);
    }
};
struct Overview {V centre;double span=0;};
inline Overview overview(const CampusBus& line,double width,double height){
    if(!ready(line)||!(width>=510.&&height>=475.))return {{-1442,275},850.};
    Bounds bounds;
    for(V p:line.path)bounds.expand(p);
    for(const auto& stop:line.stops)bounds.expand(stop.curb.p);
    const V size=bounds.high-bounds.low;
    // Leave the left column to the route list and the bottom edge to the
    // existing map credits and scale. Span is the full viewport width in m.
    const double left=340.,rightEdge=54.,top=61.,bottom=98.;
    const double units=std::max(size.x/(width-left-rightEdge),size.z/(height-top-bottom));
    const double span=clamp(units*width,365.,4050.);
    const V shift{(left-rightEdge)*.5,(top-bottom)*.5};
    return {(bounds.low+bounds.high)*.5-shift*(span/width),span};
}
struct RideLayout {
    Box info,map,strip,actions,wait;
    std::array<V,count> stations{};
    RideLayout(double width,double height,double margin=39.){
        info={margin,margin,428.,130.};
        map={margin,height-margin-183.,268.,183.};
        wait={width-margin-328.,margin+67.,328.,137.};
        const double left=map.right()+28.;
        const double w=std::min(842.,width-left-margin);
        const double x=clamp((width-w)*.5,left,width-margin-w);
        strip={x,height-margin-170.,w,117.};
        actions={x,strip.bottom()+5.,w,48.};
        for(int i=0;i<count;++i)stations[i]={x+w*(i+.5)/count,strip.y+49.};
    }
};
struct Estimate {
    enum class Phase {EnRoute,Opening,Open,Closing,Waiting};
    Phase phase=Phase::EnRoute;
    double arrive=0.,board=0.,depart=0.;
};
inline Estimate estimate(const CampusBus& line,int id){
    Estimate e;
    if(!ready(line)||!valid(id))return e;
    e.arrive=line.eta(id);
    e.board=e.arrive+CampusBus::opening;
    e.depart=e.arrive+CampusBus::dwell;
    if(id==line.currentStop()){
        const double since=line.state.phase-line.stops[id].arrival;
        e.depart=line.departure();
        if(e.depart<CampusBus::opening){
            e.phase=Estimate::Phase::Closing;
            e.board=line.period()-since+CampusBus::opening;
        }else if(since<CampusBus::opening){
            e.phase=Estimate::Phase::Opening;
            e.board=CampusBus::opening-since;
        }else{
            e.phase=Estimate::Phase::Open;e.board=0.;
        }
    }else if(line.yielding())e.phase=Estimate::Phase::Waiting;
    return e;
}
struct Leg {int from=0,to=1;double fraction=0.;};
inline Leg leg(const CampusBus& line){
    if(!ready(line))return {};
    const int next=line.nextStop(),previous=(next+count-1)%count;
    double duration=line.stops[next].arrival-line.stops[previous].arrival-CampusBus::dwell;
    if(duration<0.)duration+=line.period();
    return {previous,next,line.currentStop()>=0?0.:clamp(1.-line.eta(next)/duration,0.,1.)};
}
inline int pinned(const CampusBus& line,V point){
    for(int i=0;i<int(line.stops.size());++i)if((point-line.stops[i].curb.p).size2()<.16)return i;
    return -1;
}
enum class Action {None,Queue,CancelQueue,Board,Reserve,CancelExit,Alight};
inline Action primary(const CampusBus& line,int nearId){
    if(!ready(line))return Action::None;
    const auto& state=line.state;
    const bool open=line.currentStop()>=0&&line.doors()>=.999;
    if(state.aboard){
        if(open)return Action::Alight;
        return state.requested?Action::CancelExit:Action::Reserve;
    }
    if(valid(state.waiting))return Action::CancelQueue;
    if(!valid(nearId))return Action::None;
    if(open&&line.currentStop()==nearId)return Action::Board;
    return Action::Queue;
}
inline bool chooseExit(CampusBus& line,int id){
    if(!ready(line)||!line.state.aboard||!valid(id))return false;
    if(line.state.exitStop==id)line.cancel();
    else {line.state.requested=true;line.state.exitStop=id;}
    return true;
}
struct Context {
    int stop=-1;
    bool competing=false;
    bool fallback()const{return valid(stop)&&competing;}
};
template<class Mode>
Context context(const Mode& m){
    if(!m.Sim||!ready(m.Line)||m.Line.state.aboard||m.bRide||m.Flight.flying||m.School.active()||
       m.Sim->driving>=0||m.Sim->inWater||!m.Sim->onFloor||m.Record.pending()||m.Bikes.toss.active()||
       m.Court.active()||m.Action.drill.active()||m.StationPath>=0||m.Bikes.returning(*m.Sim))return {};
    const int id=m.Line.nearStop(m.Sim->player);
    if(id<0)return {};
    const bool busy=m.GuardHere()>=0||m.SchoolDoor()>=0||m.CanMeetFriends()||
        m.City.gateAt(m.Sim->player)>=0||m.Bikes.interactionTarget(*m.Sim,m.TrackedBike)>=0;
    return {id,busy&&m.Line.state.waiting<0};
}
// Return zero for an unrelated input: keep existing proximity actions alive.
inline int playKey(const CampusBus& line,Context ctx,bool primaryDown,bool waitDown,bool viewDown){
    if(!ready(line))return 0;
    if(line.state.aboard)return viewDown?view:primaryDown?action:0;
    if(!valid(ctx.stop))return 0;
    if(waitDown&&line.state.waiting>=0)return skip;
    return ctx.fallback()?(waitDown?action:0):(primaryDown?action:0);
}
} // namespace nl::busui
