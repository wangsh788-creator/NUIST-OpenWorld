#pragma once
#include "BreakCut.h"
#include "CampusItemDesign.h"
#include "RideMotion.h"

namespace nl::ride {
// The authored glass is transparent. The backing below it is opaque.
// Trim only that backing in a second, occupied version of the model.
// Coordinates here are forward, right and up, in metres.
inline void window(itemart::Mesh& m,const fracture::Aperture& bounds,int rake=0){
    using fracture::Corner;
    std::vector<std::uint32_t> out;
    out.reserve(m.index.size()+512);
    for(size_t k=0;k+2<m.index.size();k+=3){
        const auto a=m.index[k],b=m.index[k+1],c=m.index[k+2];
        auto point=[&](std::uint32_t i,double u,double v){
            const auto* p=&m.xyz[i*3];
            const double x=-p[2],y=p[0],z=p[1];
            const double h=rake==1?z+.50*x:rake==2?(z-.938)/std::max(.10,.335-.45*std::max(0.,x-.07)):z;
            return Corner{x,y,h,u,v};
        };
        auto append=[&](const Corner& p){
            if(p.u==0.&&p.v==0.){out.push_back(a);return;}
            if(p.u==1.){out.push_back(b);return;}
            if(p.v==1.){out.push_back(c);return;}
            const auto id=m.count();
            auto interpolate=[&](std::vector<float>& data,int n){
                for(int j=0;j<n;++j){
                    const double first=data[n*a+j],second=data[n*b+j],last=data[n*c+j];
                    data.push_back(float(first+(second-first)*p.u+(last-first)*p.v));
                }
            };
            interpolate(m.xyz,3);interpolate(m.norm,3);interpolate(m.uv,2);
            // N219 batches use a uniform vertex colour on each triangle.
            for(int j=0;j<4;++j){const auto value=m.color[4*a+j];m.color.push_back(value);}
            out.push_back(id);
        };
        auto emit=[&](const Corner& p,const Corner& q,const Corner& r){append(p);append(q);append(r);};
        double removed=0.;
        const auto p=point(a,0.,0.),q=point(b,1.,0.),r=point(c,0.,1.);
        // The shuttle has narrow vertical bars in front of the side panes.
        if((rake==3&&std::max({p.x,q.x,r.x})-std::min({p.x,q.x,r.x})<.04)||
           !bounds.cut(p,q,r,emit,removed))
            out.insert(out.end(),{a,b,c});
    }
    m.index.swap(out);
}
inline bool slideSeat(itemart::Mesh& m){
    // Move both front seats with their headrests. Avoid moving the
    // separate dashboard, steering rim and rear row.
    std::vector<std::uint8_t> seat(m.count());
    for(std::uint32_t i=0;i<m.count();++i){
        const auto* p=&m.xyz[3*i];
        const auto* c=&m.color[4*i];
        seat[i]=c[0]==37&&c[1]==43&&c[2]==54&&std::abs(p[0])<.62&&std::abs(p[0])>.11&&
            p[1]>.44&&p[1]<1.20&&p[2]<-.06&&p[2]>-.435;
    }
    for(int pass=0;pass<8;++pass){
        bool changed=false;
        for(size_t i=0;i<m.index.size();i+=3){
            const auto a=m.index[i],b=m.index[i+1],c=m.index[i+2];
            const int n=seat[a]+seat[b]+seat[c];
            if(n>0&&n<3){seat[a]=seat[b]=seat[c]=1;changed=true;}
        }
        if(!changed)break;
    }
    if(std::count(seat.begin(),seat.end(),1)!=888)return false;
    for(std::uint32_t i=0;i<m.count();++i)if(seat[i]){
        m.xyz[3*i+2]+=.44f;
        m.xyz[3*i+1]-=m.xyz[3*i+1]<.63f?.251f:.134f;
    }
    return true;
}
inline void shuttleCab(itemart::Mesh& m){
    constexpr std::uint32_t navyBlue=0x233745,seat=0x415c68,black=0x152029;
    // itemart geometry uses right, forward, up in centimetres.
    m.box({0.,0.,79.},{179.,533.,4.},black);
    m.box({0.,250.,115.},{181.,32.,25.},navyBlue);
    m.box({-41.,240.,129.},{55.,41.,6.},black);
    m.tube({-41.,239.,121.},{-41.,211.,145.},4.,black,10);
    m.loop({-41.,211.,145.},{1.,0.,0.},{0.,.629,.777},22.1,1.82,black,32);
    m.tube({-62.,211.,145.},{-20.,211.,145.},2.1,black,8);
    m.box({-41.,211.,145.},{13.,7.,9.},navyBlue);
    auto chair=[&](double x,double y,double z){
        m.panel({x,y,z},itemart::X,itemart::Z,48.,68.,11.,6.,seat,3);
        m.panel({x,y,z+35.},itemart::X,itemart::Z,31.,19.,13.,5.,navyBlue,3);
        m.box({x,y+17.,z-32.},{48.,42.,10.},navyBlue);
    };
    chair(-41.,145.,135.);
    for(double y:{58.,-33.,-124.,-215.})for(double x:{-55.,55.})if(y<55.||x<0.)chair(x,y,125.);
    for(double x:{-26.,26.})m.tube({x,-220.,211.},{x,105.,211.},1.75,0xc3d8dc,8);
}
inline bool openCabin(itemart::Mesh& m,bool bus,bool coat){
    // Reject a different model revision instead of cutting unrelated parts.
    if(bus){
        if(coat||m.count()!=13579||m.index.size()!=42222)return false;
        window(m,{{2.60,-.816,1.264},{3.,.816,2.30}});
        window(m,{{-3.,-.757,1.31},{-2.60,.757,2.26}});
        for(double side:{-.963,.963}){
            window(m,{{1.155,side-.023,1.307},{1.87,side+.023,2.29}},3);
            window(m,{{1.977,side-.023,1.307},{2.37,side+.023,2.29}},3);
        }
        shuttleCab(m);
    }else{
        if(coat?(m.count()!=7706||m.index.size()!=40980):
           (m.count()!=15340||m.index.size()!=50880||!slideSeat(m)))return false;
        if(coat){
            // The opaque bonnet skin continues through the cabin in the
            // parked model. Clear it behind the dash and between the doors.
            window(m,{{-1.448,-.726,.792},{.611,.726,.982}});
        }else{
            m.box({0.,-110.,71.},{142.,21.,49.},0x1e2833);
            m.box({0.,68.,83.},{145.,18.,9.},0x223340);
            m.box({0.,25.,48.},{17.,69.,30.},0x243743);
            m.box({0.,-8.,23.},{138.,232.,5.},0x1d2b38);
        }
        window(m,{{.098,-.556,1.336},{.808,.556,1.60}},1);
        window(m,{{-1.682,-.537,.988},{-.938,.537,1.50}});
        for(double side:{-.739,.739})
            window(m,{{-.266,side-.088,0.},{.524,side+.088,1.}},2);
    }
    return true;
}
struct DriverSeat {
    Hand hip,wheel;
    double radius,tilt,lean,roll,yaw,thigh,shin,ankle;
    Hand hold(int side,double steering)const{
        const double a=side*1.06+.35*std::tanh(wheelTurn(steering)/.35),z=radius*std::cos(a);
        return {wheel.forward+z*std::sin(tilt),wheel.side+radius*std::sin(a),wheel.up+z*std::cos(tilt)};
    }
};
inline DriverSeat seat(bool bus,bool female,double steering,double shock,double sway){
    const Hand hip=bus?Hand{female?167.:164.,-41.,female?114.:111.}:Hand{3.7,-39.,female?48.:45.};
    const Hand wheel=bus?Hand{211.,-41.,145.}:Hand{53.7,-40.5,89.8};
    const double thigh=bus?(female?1.623:1.668):(female?1.684:1.73);
    const double knee=bus?(female?.83:.921):(female?1.082:1.152);
    return {hip,wheel,bus?22.1:15.8,bus?.68:-.359,.024-.091*shock,.048*sway,.09*steering,
            thigh,knee-thigh,(bus?.112:.132)-knee};
}
}
