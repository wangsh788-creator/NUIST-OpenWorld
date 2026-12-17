// West gallery and the full-height east wing. Only the second level spans
// the low courtyard roof. All below-ceiling fittings share OufangPlan.inl.
namespace oufangMesh {
constexpr double length=3.16,amplitude=.272;
void bob(Geometry& g){
    // Model the cable and brass bob relative to the ceiling pivot, so the
    // transform alone can animate the whole assembly at its natural period.
    g.rod({0.,0.,0.},{0.,0.,-length},.012,graphite,Steel,8);
    g.rod({0.,0.,.01},{0.,0.,-.265},.025,brass,Steel,10);
    g.rod({0.,0.,-length+.146},{0.,0.,-length+.215},.037,brass,Steel,10,-1.,true);
    constexpr double r=.168;
    for(int i=-6;i<6;++i){
        const double a=i*nl::tau/24.,b=(i+1)*nl::tau/24.;
        const double z0=-length+r*std::sin(a),z1=-length+r*std::sin(b);
        // Both poles meet the cable or pointer. End their rings inside
        // those fittings so the normals remain defined at the join.
        g.rod({0.,0.,z0},{0.,0.,z1},std::max(.005,r*std::cos(a)),i==0?0x825121:0xeab563,
              Steel,24,std::max(.005,r*std::cos(b)));
    }
    g.rod({0.,0.,-length-r+.012},{0.,0.,-length-r-.116},.023,brass,Steel,10,.003,true);
}
void pendulumStand(Geometry& g,double h){
    const auto q=nl::oufang::pendulum;
    const double x=q.x,y=q.z;
    shadow(g,x,y,.002,3.94,3.94);
    g.rod({x,y,.01},{x,y,.107},1.52,graphite,Steel,36,-1.,true);
    g.rod({x,y,.108},{x,y,.161},1.445,brass,Steel,36,-1.,true);
    g.rod({x,y,.161},{x,y,.203},1.341,0xe6ddc8,Matte,36,-1.,true);
    g.rod({x,y,.204},{x,y,.214},1.027,teal,Matte,36,-1.,true);
    g.rod({x,y,.215},{x,y,.226},.989,0x303f4d,Matte,36,-1.,true);
    for(int i=0;i<72;++i){
        auto point=[=](int j,double r,double z){
            const auto a=nl::tau*j/72.;
            return FVector(x+r*std::cos(a),y+r*std::sin(a),z);
        };
        g.rod(point(i,1.298,.218),point(i,i%3?1.201:1.084,.218),i%3?.007:.014,SteelBlue,Matte,5);
        if(i%6)continue;
        g.rod(point(i,1.436,.077),point(i,1.436,.967),.029,graphite,Steel,8);
        g.rod(point(i,1.436,.967),point(i+6,1.436,.967),.035,brass,Steel,10,-1.,true);
        g.face(point(i,1.431,.157),point(i+6,1.431,.157),point(i+6,1.431,.927),
               point(i,1.431,.927),0x87bac7,Window);
    }
    g.box(x,y,.227,.024,1.88,.006,brass);
    g.box(x,y,.228,1.88,.024,.007,brass);
    g.rod({x,y,h-.013},{x,y,h-.116},.567,graphite,Steel,24,.509,true);
    g.rod({x,y,h-.118},{x,y,h-.136},.379,0xffe7c2,Luminous,24,-1.,true);
    g.rod({x,y,h-.139},{x,y,h-.181},.097,graphite,Steel,16,-1.,true);
}
void prismStand(Geometry& g){
    const auto q=nl::oufang::prism;
    const double x=q.x,y=q.z;
    shadow(g,x,y,.001,3.31,3.87);
    g.box(x,y,.009,2.309,2.944,.117,graphite,Steel);
    g.box(x,y,.126,2.21,2.82,.477,g.theme.door);
    g.box(x,y,.606,2.45,3.018,.064,brass,Steel);
    g.box(x,y,.672,2.441,3.011,.045,graphite);
    chart(g,25,x-1.133,y,.374,.778,3);
    for(double s:{-1.,1.}){
        g.box(x+s*1.197,y,.717,.018,2.967,1.071,0xabc9cc,Window);
        g.box(x,y+s*1.486,.717,2.401,.018,1.071,0xabc9cc,Window);
        for(double t:{-1.,1.})g.box(x+s*1.194,y+t*1.484,.717,.037,.036,1.087,brass,Steel);
    }
    g.box(x,y,1.784,2.442,3.011,.023,0xc3ebea,Window);
    g.box(x+.796,y,.72,.047,2.786,.992,0x1e3441);
    g.box(x,y,.718,.554,.947,.326,SteelBlue,Steel);
    const double top=1.711,r=.38,z=top-std::sqrt(3.)*r;
    g.box(x,y,1.044,.604,.973,z-1.044,0xe6ece7);
    auto corner=[=](double end,int k){
        return FVector(x+end*.237,y+k*r,k?z:top);
    };
    for(double side:{-1.,1.}){
        auto a=corner(side,-1),b=corner(side,1),c=corner(side,0);
        if(side<0)std::swap(a,b);
        g.face(a,b,c,c,0x7fc7de,Window);
    }
    for(int k=-1;k<=1;++k){
        const auto a=corner(-1.,k),b=corner(1.,k),c=corner(1.,k==1?-1:k+1);
        const auto d=corner(-1.,k==1?-1:k+1);
        g.face(a,b,c,d,0x79b1ca,Window);
        g.rod(a,b,.009,0xc9edef,Matte,6);
        g.rod(a,d,.011,0x8fdfe6,Steel,6,-1.,true);
        g.rod(b,c,.011,0x8fdfe6,Steel,6,-1.,true);
    }
    // The same 60-degree prism is traced for each colour, using Snell's
    // law on both faces. The spectrum lands on the matte viewing screen.
    const auto t=nl::tau/12.;
    const auto incoming=nl::tau/24.;
    const double enterY=-.19,enterZ=top+std::sqrt(3.)*enterY;
    const double sourceZ=enterZ-(1.09+enterY)*std::tan(incoming);
    const FVector start(x,y-1.09,sourceZ),entry(x,y+enterY,enterZ);
    g.box(x,y-1.21,.721,.288,.301,sourceZ-.722,SteelBlue,Steel);
    g.rod({x,y-1.344,sourceZ-.069},start,.079,graphite,Steel,12,-1.,true);
    g.rod(start,entry,.017,White,Luminous,8,-1.,true);
    g.box(x,y+1.214,.722,.798,.056,.901,0xe4e1d3);
    constexpr uint32 spectrum[]={0xff473d,0xff892b,0xffd829,0x58e665,0x47ddf7,0x476dfa,0xae52ff};
    for(int i=0;i<7;++i){
        const double n=1.492+i*.012;
        const double inside=std::asin(std::sin(incoming+t)/n)-t;
        const double emergent=t-std::asin(n*std::sin(t-inside));
        const double exitY=(top-enterZ+std::tan(inside)*enterY)/(std::sqrt(3.)+std::tan(inside));
        const double exitZ=top-std::sqrt(3.)*exitY;
        const FVector exitPoint(x,y+exitY,exitZ);
        const FVector image(x,y+1.183,exitZ+(1.183-exitY)*std::tan(emergent));
        g.rod(entry,exitPoint,.007,spectrum[i],Luminous,6);
        g.rod(exitPoint,image,.008,spectrum[i],Luminous,6);
        g.box(x,image.Y,image.Z-.009,.191,.009,.019,spectrum[i],Luminous);
    }
}
void glazing(Geometry& g,double left,double right,double y,double h,int count,bool exterior){
    // The outer leaves mirror the glass track on the west landing. Behind
    // them a frosted diffuser keeps street and indoor elevations separate.
    if(exterior)g.box((left+right)*.5,y+.116,0.,right-left,.083,h,0x77a5be);
    for(int j=0;j<count;++j){
        const double w=(right-left)/count,x=left+(j+.5)*w;
        g.box(x,y,0.,w,.021,h,0xa7c9d5,Window);
        g.box(x-w*.5,y,0.,.061,.121,h,graphite,Steel);
        g.box(x,y,1.017,w-.041,.033,.121,teal);
        g.box(x,y,2.451,w,.091,.083,graphite,Steel);
        g.box(x,y,.012,w,.089,.083,SteelBlue,Steel);
        if(exterior)g.box(x,y+.088,2.543,w,.044,h-2.544,0xb7d0d4);
    }
    g.box(right,y,0.,.061,.123,h,graphite,Steel);
}
void gallery(Geometry& g,const nl::TeachingPlan& p){
    using namespace nl::oufang;
    const double edge=door-.22,h=p.building().rise-.176;
    const double w=rightEdge-left,d=edge-join,x=(left+rightEdge)*.5,y=(join+edge)*.5;
    g.box(x,y,-.171,w,d,.171,g.theme.floor,Flooring);
    for(double u=axis-8.1;u<rightEdge;u+=.90)g.box(u,y,.001,.009,d,.002,g.theme.tile,Flooring);
    for(double v=join+.91;v<edge;v+=.91)g.box(x,v,.001,w,.008,.0028,g.theme.tile,Flooring);
    for(double s:{-1.,1.}){
        g.box(axis+s*1.818,y,.005,.133,d,.006,g.theme.accent,Flooring);
        g.box(axis+s*1.917,y,.005,.034,d,.006,brass,Steel);
        const double u=s<0?left:rightEdge;
        g.box(u+s*.118,y,0.,.236,d+.181,h,g.theme.wall);
        g.box(u-s*.018,y,.002,.044,d,.162,g.theme.base);
        g.box(u-s*.037,y,h-.383,.074,d,.38,g.theme.trim);
        for(double v=join+.23;v<edge-.5;v+=1.52)
            g.box(u-s*.006,v,.168,.015,.013,h-.55,0xbeb9aa);
        const int dir=s<0?1:3;
        for(double v:{16.93,36.76})chart(g,v<20.?6:7,u-s*.078,v,2.043,4.78,dir);
        for(int j=0;j<3;++j){
            constexpr int maths[]={11,3,9};
            chart(g,s<0?maths[j]:j,u-s*.082,23.77+2.78*j,1.777,2.38,dir);
        }
    }
    // The two-by-four rooflight array is registered to garden_roof().
    auto soffit=[&](double a,double b,double n,double s){
        g.box((a+b)*.5,(n+s)*.5,h,b-a,s-n,.167,0xf6f1e6);
    };
    soffit(left,rightEdge,join,36.24);soffit(left,rightEdge,39.92,edge);
    soffit(left,5.39,36.24,39.92);soffit(12.75,rightEdge,36.24,39.92);
    for(int j=0;j<4;++j)for(int k=0;k<2;++k){
        const double u=6.31+1.84*j,v=39.-1.84*k;
        const FVector apex(u,v,h+.807);
        const FVector corners[]={{u-.92,v+.92,h},{u+.92,v+.92,h},{u+.92,v-.92,h},{u-.92,v-.92,h}};
        for(int i=0;i<4;++i){
            const auto a=corners[i],b=corners[(i+1)%4];
            g.face(a,b,apex,apex,i%2?0x9fc9d5:0xe1f4fa,Luminous);
            g.rod(a,apex,.031,SteelBlue,Steel,6);
            if(i<2||(!j&&i==3)||((k==1)&&i==2))g.rod(a,b,.067,graphite,Steel,6);
        }
    }
    for(double u:{3.08,15.99}){
        for(int j=-7;j<=7;++j)g.box(u+j*.161,y,h-.11,.074,d,.111,g.theme.door);
        for(double side:{-1.,1.})g.box(u+side*1.193,y,h-.161,.023,d,.077,brass,Steel);
    }
    for(double v:{12.03,17.11,22.19,27.27,32.35,40.91})
        g.box(x,v,h-.207,w,.262,.205,g.theme.trim);
    for(auto q:piers){
        g.box(q.x,q.z,0.,.61,.51,h,0xf2eadb);
        g.box(q.x,q.z,.004,.646,.546,.212,g.theme.base);
        g.box(q.x,q.z,1.086,.622,.522,.043,brass,Steel);
        g.box(q.x,q.z,h-.23,.699,.599,.23,g.theme.trim);
        for(double sign:{-1.,1.})g.box(q.x+.219*sign,q.z,.225,.016,.52,h-.456,0xbdb7a6);
    }
    for(auto q:plants)planter(g,q.x,q.z,.009,1.12);
    for(auto q:benches){
        const double s=q.x<axis?-1.:1.;
        shadow(g,q.x,q.z,.008,1.06,3.88);
        for(double side:{-1.,1.}){
            g.box(q.x,q.z+side*1.14,.011,.61,.086,.422,graphite,Steel);
            g.box(q.x,q.z+side*1.442,.399,.661,.062,.262,graphite,Steel);
        }
        for(int j=0;j<6;++j){
            const auto col=j%2?0xae7643:0xc18c55;
            g.box(q.x+(j-2.5)*.115,q.z,.407,.107,3.004,.068,col);
            g.box(q.x+s*.322,q.z,.497+j*.074,.062,2.953,.066,col);
        }
    }
    pendulumStand(g,h);prismStand(g);
    glazing(g,left,axis-2.72,court,h,5,false);
    glazing(g,axis+2.72,rightEdge,court,h,5,false);
    g.box(axis,court,2.755,5.55,.144,h-2.755,g.theme.trim);
    chart(g,7,axis,court+.11,3.311,3.989,0);
    chart(g,6,axis,court-.11,3.311,3.989,2);
    glazing(g,left,axis-2.11,edge,h,5,true);
    glazing(g,axis-2.11,axis+2.11,edge,h,4,true);
    glazing(g,axis+2.11,rightEdge,edge,h,6,true);
    g.box(axis,edge-.107,2.433,4.52,.128,.162,0xaaa599,Steel);
    chart(g,20,axis,edge-.138,3.132,1.919,2);
    for(double k:{-1.,1.})g.box(axis+.14*k,edge-.109,.859,.042,.079,.659,Aluminium,Steel);
    g.box(axis,43.57,.009,4.15,2.331,.012,0x375869,Flooring);
    for(int i=-7;i<=7;++i)g.box(axis,43.57+i*.143,.021,4.127,.012,.003,0x647888,Flooring);
    // Suspended entrance sign at the joint with the eight-storey wing.
    chart(g,6,axis,join+.059,3.147,5.121,0);
    chart(g,20,axis,join-.059,3.146,1.469,2);
    for(double s:{-1.,1.}){
        g.box(axis+s*2.21,join+.052,3.752,.026,.031,h-3.752,Aluminium,Steel);
        const double u=axis+s*2.54;
        g.box(u,join*.615,.001,.388,.388,h,g.theme.wall);
        g.box(u,join*.615,.006,.409,.409,.238,g.theme.base);
        g.art(53,u,join*.615+.201,1.774,.32,.48,0);
    }
}
void wing(Geometry& g,const nl::TeachingPlan& p){
    const double w=p.innerW(),d=p.innerD(),h=p.building().rise;
    for(double s:{-1.,1.}){
        g.box(s*(w+.113),0.,0.,.226,2.*d,h,g.theme.wall);
        if(s>0)chart(g,7,w-.064,0.,1.939,3.097,3);
    }
    // Frosted backing plates keep the separately lit volume self-contained.
    facade(g,p,-1,-w,w);
    g.box(0.,-d-.261,0.,2.*w,.067,h,0xacc9d6);
    const bool entry=p.level==p.entranceLevel();
    const double end=entry?nl::oufang::left:w;
    facade(g,p,1,-w,p.stairEnd(),true);
    facade(g,p,1,p.stairEnd(),end);
    g.box((end-w)*.5,d+.261,0.,end+w,.067,h,0xb7cdd5);
    if(entry){
        for(double side:{-1.,1.}){
            const double l=side<0?end:w,r=nl::oufang::axis+side*nl::oufang::halfOpening;
            g.box((l+r)*.5,d+.108,0.,std::abs(l-r),.216,h,g.theme.wall);
        }
        gallery(g,p);
    }
    lift(g,p);staircase(g,p);
    for(double x:{-8.11,8.88}){
        for(double v:{-.478,.478})g.box(x,v,3.267,.061,.042,.693,SteelBlue,Steel);
        chart(g,21,x-.036,0.,3.232,1.302,3);
        chart(g,21,x+.036,0.,3.232,1.302,1);
    }
}
template<class Lamp>void lighting(double h,Lamp& lamp){
    for(double x:{6.36,12.68})for(double z:{11.22,15.69,20.16,24.63,29.1,33.57,40.61,43.64})
        lamp(x,z,h-.132,1.84,-1,true);
}
} // namespace oufangMesh
