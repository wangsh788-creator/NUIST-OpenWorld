// The library shares existing chair poses, the lift, the stair flights and
// the nine pooled lights. Only the current storey has furniture or readers.
namespace libraryMesh {
constexpr uint32 walnut=0x754527,oak=0xb57949,paper=0xf3e9d4,brass=0xd1a454,
                 teal=0x1c504b,ink=0x20343d,stone=0xe7decb;
UVRect print(int id){
    int w=512,h=128,x=0,y=0;
    if(id<16){x=(id%4)*512;y=(id/4)*128;}
    else if(id<32){w=128;h=256;x=(id-16)*128;y=512;}
    else if(id<40){x=(id-32)%4*512;y=768+(id-32)/4*128;}
    else{w=h=84;x=1792+84*((id-40)%3);y=512+84*((id-40)/3);}
    return {(x+3.)/2048.,(y+3.)/1024.,(x+w-3.)/2048.,(y+h-3.)/1024.};
}
void plaque(Geometry& g,int id,double x,double y,double z,double w,int side,bool hanging=false){
    const double h=w*.242;
    g.box(x,y,z-h*.5-.022,w+.052,.098,h+.044,brass,Steel);
    g.art(print(id),x,y+side*.053,z,w,h,side>0?0:2,LibraryArt);
    if(hanging)g.art(print(id),x,y-side*.053,z,w,h,side>0?2:0,LibraryArt);
}
void headers(Geometry& g){
    // Front of each sign clears the horizontal frame on the original door.
    for(int s:{-1,1}){
        const double plane=s>0?17.62+.429+.026:-(22.27+.34+.026);
        g.box(0.,plane+s*.059,2.19,2.381,.135,.618,ink);
        plaque(g,s>0?0:1,0.,plane+s*.146,2.504,2.295,s);
        g.box(0.,plane+s*.102,2.172,1.911,.035,.022,0xffe3a2,Luminous);
    }
}
void door(Geometry& g,double y,int s){
    g.box(0.,y,0.,5.52,.126,3.352,ink);
    for(int k=0;k<6;++k){
        const double x=(k-2.5)*.897;
        g.box(x,y+.079*s,.091,.849,.041,2.956,k%2?0x476675:0x3a5969);
        g.box(x,y+.109*s,1.096,.855,.021,.08,brass);
        g.box(x,y+.108*s,2.045,.849,.024,.034,Aluminium,Steel);
    }
    for(double sign:{-1.,1.}){
        g.box(sign*.131,y+.165*s,.85,.041,.086,.737,brass,Steel);
        g.box(sign*2.809,y,0.,.211,.276,3.384,stone);
    }
    plaque(g,15,0.,y+.164*s,2.713,2.26,s);
}
void window(Geometry& g,double x,double y,int side,bool arched){
    const double r=1.335,z=arched?2.277:3.038;
    g.box(x,y,.734,2*r+.21,.105,z-.687,walnut);
    g.box(x,y+side*.092,.799,2*r,.071,z-.791,0x7196a9);
    g.box(x,y+side*.14,1.018,2*r,.023,.651,0x527686);
    if(arched){
        const FVector center(x,y+side*.121,z);
        for(int k=0;k<16;++k){
            auto point=[&](int i,double radius){
                double a=i*nl::halfTurn/16.;
                return center+FVector(-side*radius*std::cos(a),0.,radius*std::sin(a));
            };
            g.face(point(k,r),point(k+1,r),center,center,0x8ab1c6);
            g.face(point(k,r+.118),point(k+1,r+.118),point(k+1,r),point(k,r),0xc5a878);
            if(k%4==0&&k)g.rod(center,point(k,r),.021,brass,Steel,5);
        }
    }
    for(int j:{-1,0,1})g.box(x+j*.667,y+.159*side,.79,.051,.061,z-.767,ink,Steel);
    for(double h:{.785,1.637,z})g.box(x,y+.17*side,h,2.72,.051,.058,ink);
    g.box(x,y+side*.114,.678,2.969,.326,.086,stone);
    for(int s:{-1,1}){
        g.box(x+s*1.416,y+side*.127,.732,.106,.139,z-.687,stone);
        for(int k=0;k<3;++k)
            g.box(x+s*(1.287-.073*k),y+side*(.201+.017*(k%2)),.75,.079,.072,z-.71,
                  k==1?0xb4a181:0xcdbd9c);
    }
}
void shell(Geometry& g,const nl::TeachingPlan& p){
    const double w=p.innerW(),d=p.innerD(),h=p.building().rise-.176,cut=p.stairEnd();
    const double north=-16.962;
    const auto colour=nl::library::hues[p.level];
    auto slab=[&](double l,double r,double n,double s){
        double x=(l+r)*.5,y=(n+s)*.5;
        g.box(x,y,-.152,r-l,s-n,.152,0xddd1bc,Flooring);
        g.box(x,y,h,r-l,s-n,.17,0xf6f1e6);
        for(double j=std::ceil(l/1.57)*1.57;j<r;j+=1.57)
            g.box(j,y,.001,.012,s-n,.002,0xbcb29e,Flooring,false);
        for(double j=std::ceil(n/1.57)*1.57;j<s;j+=1.57)
            g.box(x,j,.001,r-l,.012,.003,0xbcb29e,Flooring,false);
    };
    slab(cut,w,-d,d);slab(-w,cut,-d,p.start);
    if(!p.level)g.box(p.divider(),(p.start+d)*.5,-.16,p.stairWidth,d-p.start,.16,0xddd1bc);
    if(p.level+1==p.building().levels)g.box(p.divider(),(p.start+d)*.5,h,p.stairWidth,d-p.start,.168,stone);
    for(const auto& wall:p.walls){
        const auto q=wall.center;
        g.box(q.x,q.z,0.,wall.half.x*2.,wall.half.z*2.,h,stone);
    }
    for(double s:{-1.,1.})g.box(s*(w+.086),0.,0.,.172,d*2.,h,stone);
    g.box(0.,d+.086,0.,w*2.,.172,h,stone);
    for(int s:{-1,1}){
        const double y=s>0?north:d;
        for(int j=-2;j<4;++j){
            if(j==0&&!p.level)continue;
            window(g,j*4.08,y,s,p.level==3||p.level==6);
        }
        if(!p.level)door(g,y,s);
        g.box((w+cut)*.5,y+.018*s,.042,w-cut,.081,.206,walnut);
        // A warm floor inlay runs to each portal and a second one to the lift.
        for(double x:{2.091,2.222})
            g.box(x*s,0.,.005,x>2.2?.038:.121,31.66,.003,x>2.2?brass:colour,Flooring,false);
        g.box((w+cut)*.5,1.541*s,.0055,w-cut,.082,.004,brass,Flooring,false);
        g.box((w+cut)*.5,1.76*s,h-.146,w-cut,.327,.146,stone);
        g.box((w+cut)*.5,1.76*s,h-.18,w-cut,.054,.035,brass);
    }
    for(const auto q:nl::library::columns){
        g.rod({q.x,q.z,0.},{q.x,q.z,h},.221,stone,Matte,16);
        for(double z:{0.,h-.225}){
            g.rod({q.x,q.z,z},{q.x,q.z,z+.207},.291,0xc8bba3,Matte,16,-1.,true);
            g.rod({q.x,q.z,z+.084},{q.x,q.z,z+.119},.296,brass,Steel,16);
        }
        for(int k=0;k<12;++k){
            const double x=q.x+.211*std::cos(k*nl::tau/12.),y=q.z+.211*std::sin(k*nl::tau/12.);
            g.rod({x,y,.182},{x,y,h-.19},.019,0xf2ebd9,Matte,5);
        }
    }
    for(const auto q:nl::library::greens)planter(g,q.x,q.z,0.,1.18);
    for(double y:{-13.2,-8.74,-4.27,.03,4.23,8.06,12.49,16.68}){
        g.box((cut+w)*.5,y,h-.108,w-cut,.184,.108,0xc2ac8e);
        g.box((cut+w)*.5,y,h-.117,w-cut,.059,.011,0xb38652);
    }
    for(int i=0;i<4;++i){
        const double y=-6.51+i*4.354;
        g.box(0.,y,h-.161,4.24,3.704,.146,0xbeb69b);
        for(int j=0;j<5;++j)for(int k=0;k<4;++k)
            g.box((j-2)*.796,y+(k-1.5)*.864,h-.178,.757,.817,.018,
                  p.level==6?0xc6e7ef:0xffebbd,Luminous);
    }
    staircase(g,p);lift(g,p);
    for(int delta:{-1,1})if(p.level+delta>=0&&p.level+delta<p.building().levels)
        g.box(p.divider(),7.28,p.building().rise*delta,p.stairWidth,.18,p.building().rise,stone);
    plaque(g,8+p.level,p.divider(),7.148,3.31,2.17,-1);
    g.box(cut+.091,-6.39,.204,.169,7.94,2.876,colour);
    for(int i=0;i<4;++i)
        g.art(print(16+p.level*2+i%2),cut+.181,-9.31+i*1.941,1.764,1.101,2.202,1,LibraryArt);
    for(int i=0;i<7;++i){
        const double y=i*2.04-6.12;
        g.box(w-.042,y,.271,.085,1.886,2.85,walnut);
        g.art(print(16+i*2+p.level%2),w-.09,y,1.694,1.259,2.514,3,LibraryArt);
    }
}

// Six long runs of book spines per side and a few books pulled forward.
// The entire stack shares the two solid passes and the single printed atlas.
void stack(Geometry& g,int level,int i){
    using namespace nl::library;
    const double x=banks[i],n=bookY-rackDepth*.5,bay=rackDepth/5.;
    const int title=level*2+int(x>0.);
    shadow(g,x,bookY,.009,1.436,rackDepth+.697);
    g.box(x,bookY,.032,rackWidth-.106,rackDepth-.038,2.19,0x4d3529);
    g.box(x,bookY,.006,rackWidth-.043,rackDepth,.139,walnut);
    for(int k=0;k<7;++k)
        g.box(x,bookY,.14+k*.348,rackWidth,rackDepth,k==6?.051:.028,oak);
    for(int j=0;j<=5;++j)
        g.box(x,n+.025+j*(rackDepth-.05)/5.,.129,rackWidth-.008,.048,2.107,walnut);
    for(int s:{-1,1}){
        const double end=bookY+s*rackDepth*.5;
        g.box(x,end-s*.017,.171,rackWidth-.057,.038,2.029,hues[level]);
        g.art(print(16+title),x,end+s*.008,1.374,.606,1.212,s>0?0:2,LibraryArt);
        g.box(x,end+s*.011,.719,.624,.056,.047,brass,Steel);
        for(int j=0;j<5;++j)for(int k=0;k<6;++k){
            const int v=11*i+level*5+7*k+3*j+13+s;
            const double z=.171+k*.348,u=n+bay*(j+.5),edge=x+s*.316;
            g.art(print(32+v%8),edge,u,z+.156,bay-.068,.313,s>0?1:3,LibraryArt);
            if(v%4==0){
                const double t=u-.498+.149*((v/4)%7);
                g.box(edge+s*.011,t,z,.046,.077,.289,v%3?0x8d4a35:teal);
                g.box(edge+s*.035,t,z+.046,.008,.072,.026,paper);
            }
        }
    }
}
void table(Geometry& g,const nl::TeachingPlan& p,int id){
    const auto& d=p.desks[id];const double x=d.middle.x,y=d.middle.z,w=d.width;
    shadow(g,x,y,.009,w+1.16,3.576);
    g.box(x,y,.683,w,1.442,.066,walnut);
    g.box(x,y,.749,w-.022,1.428,.021,0xce9961);
    g.box(x,y,.77,w-.052,.191,.026,walnut);
    for(int j=0;j<=4;++j){
        const double u=x+w*(j/4.-.5);
        if(j&&j<4)g.box(u,y,.769,.012,1.412,.005,walnut);
        if(j%2==0){
            const double v=u+(2-j)*.069;
            g.box(v,y,.031,.117,1.043,.669,walnut);
            g.box(v,y,.006,.181,1.143,.067,ink);
        }
    }
    for(int k=0;k<4;++k){
        const double u=x+w*((k+.5)/4.-.5);
        g.box(u,y,.796,.31,.149,.021,ink,Steel);
        for(double dx:{-.078,.078})g.box(u+dx,y,.816,.084,.067,.009,brass,Steel);
        // Shaded green reading lamps stand below a seated eye line.
        for(double dx:{-.287,.287})
            g.rod({u+dx,y,.792},{u+dx,y,1.046},.015,brass,Steel,6);
        g.box(u,y,1.027,.641,.233,.081,teal);
        g.box(u,y,1.017,.653,.24,.018,brass,Steel);
    }
    for(const auto& c:p.chairs){
        if(c.desk!=id)continue;
        const double u=c.p.x,v=c.p.z,s=c.slot>0?1.:-1.;
        const auto accent=nl::library::hues[p.level];
        shadow(g,u,v,.012,.782,.735);
        for(double dx:{-.195,.195})for(double dy:{-.188,.188})
            g.box(u+dx,v+dy,.009,.048,.048,.425,walnut);
        g.box(u,v,.381,.488,.48,.062,oak);
        g.box(u,v,.44,.472,.433,.04,accent);
        for(double dx:{-.198,.198})g.box(u+dx,v+s*.223,.395,.05,.044,.627,walnut);
        g.box(u,v+s*.243,.674,.457,.065,.321,oak);
        g.box(u,v+s*.21,.706,.371,.025,.254,accent);
        g.box(u,v+s*.235,.986,.469,.085,.042,walnut);
        const int seed=id*19+c.slot+37;
        const double onDesk=y+s*.41;
        if(c.person>=0||seed%5<3){
            g.box(u,onDesk,.772,.422,.303,.021,paper);
            g.paper(262,u-.101,onDesk,.794,.192,.285,White,s*nl::tau*.25);
            g.paper(263,u+.101,onDesk,.794,.192,.285,White,s*nl::tau*.25);
            g.rod({u+.25,onDesk,.785},{u+.272,onDesk+.157*s,.785},.006,ink);
        }
        if(seed%7==0){
            g.rod({u-.347,onDesk,.772},{u-.347,onDesk,.997},.041,teal,Matte,8,.042,true);
            g.rod({u-.347,onDesk,.991},{u-.347,onDesk,1.02},.042,brass,Steel,8,.035,true);
        }
    }
}
void suspended(Geometry& g,int id,double x,double y,double z,double w){
    for(double s:{-1.,1.})g.rod({x+s*w*.36,y,z+.09},{x+s*w*.36,y,3.772},.016,brass,Steel);
    plaque(g,id,x,y,z,w,1,true);
}
void counter(Geometry& g,int level){
    const double y=nl::library::helpDesk.z+.78;
    shadow(g,0.,y-.66,.009,6.499,3.037);
    g.box(0.,y,0.,5.228,.552,1.035,teal);
    for(int k=-25;k<=25;++k)
        g.box(k*.101,y+.281,.077,.073,.054,.951,k%2?oak:walnut);
    g.box(0.,y,1.02,5.468,.747,.084,walnut);
    g.box(0.,y+.369,1.04,5.386,.025,.028,brass,Steel);
    plaque(g,2,0.,y+.365,.546,2.597,1);
    for(double s:{-1.,1.}){
        g.box(2.489*s,y-.724,.009,.373,1.776,1.021,walnut);
        g.box(2.489*s,y-.839,1.02,.474,1.668,.082,oak);
        g.box(1.391*s,y-.018,1.104,.371,.202,.022,ink,Steel);
        g.box(1.391*s,y-.018,1.126,.111,.097,.193,ink,Steel);
        g.box(1.391*s,y-.061,1.279,.716,.078,.43,ink);
        g.art(print(47),1.391*s,y-.105,1.494,.661,.369,2,LibraryArt);
        g.box(1.391*s,y-.009,1.441,.111,.031,.08,brass,Steel);
        for(int k=0;k<4;++k)
            g.box(s*(2.126+k%2*.037),y,1.105+k*.057,.278,.349,.055,k%2?paper:teal);
    }
    suspended(g,8+level,0.,y,2.942,3.206);
    suspended(g,4,-6.08,-4.251,2.764,2.293);
    suspended(g,5,6.08,-4.251,2.764,2.293);
    suspended(g,7,0.,-12.774,2.902,2.659);
    suspended(g,6,-6.85,1.036,2.801,2.278);
    suspended(g,6,6.56,1.036,2.801,2.278);
}
void interior(Geometry& g,const nl::TeachingPlan& p){
    shell(g,p);counter(g,p.level);
    for(int i=0;i<8;++i)stack(g,p.level,i);
    for(int i=0;i<int(p.desks.size());++i)table(g,p,i);
}
void lamps(Geometry& g,const nl::TeachingPlan& p,TArray<Bulb>& bulbs){
    using namespace nl::library;
    for(const auto& desk:p.desks){
        const bool on=!p.state(desk.room).dim;
        const auto q=desk.middle;
        if(on)bulbs.Add(Bulb{q,.98,.728,desk.room});
        for(int k=0;k<4;++k){
            const double x=q.x+desk.width*((k+.5)/4.-.5);
            g.box(x,q.z,.984,.573,.193,.033,on?0xffdf96:0x827e76,on?Luminous:Matte);
        }
    }
    for(double x:{-13.123,-7.46,-4.70,0.,4.70,7.46,10.22,12.98}){
        for(double y:{-14.01,-10.42,-6.66,-2.11,1.779,5.22,9.4,14.78}){
            if(x< -12.&&y!=1.779)continue;
            int zone=-1;
            if(y< -13.)zone=Quiet;
            else if(y< -3.&&x!=0.)zone=x<0.?WestStacks:EastStacks;
            else if(y>3.)zone=x==0.?Service:(x<0.?WestDesks:EastDesks);
            bulbs.Add(Bulb{{x,y},3.166,x==0.?1.31:.971,zone});
            if(x!=0.){
                g.box(x,y,3.648,.109,.557,.161,brass,Steel);
                g.box(x,y,3.548,.248,1.636,.113,oak);
                g.box(x,y,3.522,.194,1.558,.028,0xffefcf,Luminous);
            }
        }
    }
}
}
