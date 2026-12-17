// Printed material, optical rails and computing displays. The dimensions
// below match the cut-outs in tools/oufang_art.py, including the gutter.
namespace oufangMesh {
UVRect uv(int id){
    const int w=id<8?1024:id<12?512:256;
    const int h=id<4?512:id<12?256:128;
    const int l=((id<12?id:id-12)%(2048/w))*w;
    const int t=id<4?(id/2)*512:id<8?1024+(id-4)/2*256:id<12?1536:1792+(id-12)/8*128;
    constexpr double edge=3.5;
    return {(l+edge)/2048.,(t+edge)/2048.,(l+w-edge)/2048.,(t+h-edge)/2048.};
}
constexpr uint32 graphite=0x273841,brass=0xca9247,teal=0x17727a,beam=0xff5136;
void chart(Geometry& g,int id,double x,double y,double z,double w,int direction){
    const int sign=direction==0||direction==1?1:-1;
    const bool along=direction%2==0;
    const double h=w*(id>=4&&id<8?.25:.5);
    g.box(x,y,z-.5*h-.036,along?w+.072:.067,along?.067:w+.072,h+.072,graphite,Steel);
    const double dx=along?0.:sign*.038,dy=along?sign*.038:0.;
    g.art(uv(id),x+dx,y+dy,z,w,h,direction,OufangArt);
}
// A circular classroom ray table. The three beams meet at the boundary
// of a semicircular acrylic insert. Angles are measured from the normal.
void rayTable(Geometry& g,double x,double y,double z,double a){
    g.box(x,y,z,.253,.445,.033,graphite);
    g.box(x-.039,y,z+.03,.052,.127,.264,Aluminium,Steel);
    const double h=z+.274;
    g.rod({x-.041,y,h},{x,y,h},.222,teal,Steel,32,-1.,true);
    g.rod({x,y,h},{x+.006,y,h},.208,0xe2ece8,Matte,32,-1.,true);
    const FVector center(x+.009,y,h);
    auto radial=[](double t){return FVector(0.,std::sin(t),std::cos(t));};
    for(int i=0;i<36;++i){
        const double t=nl::tau*i/36.;
        const auto v=radial(t);
        g.rod(center+v*.202,center+v*(i%3?.188:.17),.0027,SteelBlue,Matte,4);
        if(i>=9&&i<27)
            g.face(center,center+radial(t+nl::tau/36.)*.159,center+v*.159,center+v*.159,0x5aa9b6);
    }
    g.box(x+.012,y,h-.188,.005,.004,.376,SteelBlue);
    g.box(x+.014,y,h-.002,.005,.368,.004,graphite);
    const double b=std::asin(std::sin(a)/1.5);
    for(double t:{a,-a,nl::halfTurn+b}){
        const FVector pivot(x+.02,y,h);
        g.rod(pivot,pivot+radial(t)*.193,.0048,t==a?beam:0xee5737,Luminous,6,-1.,true);
    }
}
void rail(Geometry& g,double x,double y,double z,double length){
    const double left=y-length*.5;
    for(double s:{-1.,1.}){
        g.box(x,y+length*.422*s,z,.258,.069,.044,graphite);
        g.box(x+.048*s,y,z+.044,.048,length,.04,Aluminium,Steel);
    }
    for(int k=1;k<22;++k)
        g.box(x+.057,left+length*k/22.,z+.084,k%5?.019:.03,.005,.004,graphite);
    const double h=z+.28;
    for(int i=0;i<4;++i){
        const double p=left+length*(i==0?.084:i==1?.365:i==2?.592:.927);
        g.box(x,p,z+.084,.159,.085,.033,i==1?brass:graphite);
        g.rod({x,p,z+.116},{x,p,h},.014,Aluminium,Steel,6);
        g.rod({x+.074,p,z+.098},{x+.095,p,z+.098},.022,graphite,Steel,8,-1.,true);
        if(!i){
            g.rod({x,p-.074,h},{x,p+.071,h},.046,0x943d32,Steel,10,-1.,true);
            g.rod({x,p+.071,h},{x,p+.086,h},.029,graphite,Steel,10,-1.,true);
        }else if(i<3){
            // Concentric hollow lens mount and the lightly tinted glass.
            for(int j=0;j<12;++j){
                const double a=nl::tau*j/12.,b=nl::tau*(j+1)/12.;
                g.rod({x+.089*std::cos(a),p,h+.089*std::sin(a)},
                      {x+.089*std::cos(b),p,h+.089*std::sin(b)},.01,graphite,Steel,5);
            }
            g.rod({x,p-.006,h},{x,p+.006,h},.084,0x68cadd,Window,12,-1.,true);
        }else{
            g.box(x,p,h-.112,.222,.018,.224,0xf5f2d9);
            g.box(x,p-.012,h-.113,.004,.006,.223,0x526162);
            g.box(x,p-.012,h-.002,.223,.006,.004,0x526162);
            g.rod({x,p-.021,h},{x,p-.015,h},.013,beam,Luminous,8,-1.,true);
        }
    }
    g.rod({x,left+length*.084+.087,h},{x,left+length*.927-.02,h},.0038,beam,Luminous,5);
}
void scope(Geometry& g,double x,double y,double base,double side){
    // Operator side faces the chairs on student benches and the central
    // aisle on the larger measuring stations at the back of each lab.
    const double u=x+side*.128;
    g.box(x,y,base,.228,.524,.03,graphite);
    g.box(x,y,base+.028,.25,.553,.278,0xdadcd3);
    g.box(u,y+.067,base+.063,.019,.377,.211,graphite);
    g.art(uv(8),u+side*.012,y+.067,base+.17,.353,.18,side>0?1:3,OufangScreen);
    for(int j=0;j<2;++j)for(int k=0;k<3;++k){
        const double v=y-.155-j*.071,h=base+.095+k*.075;
        g.rod({u,v,h},{u+side*.037,v,h},.024,k?SteelBlue:j?teal:brass,Steel,8,-1.,true);
        g.box(u+side*.039,v,h+.005,.005,.005,.015,White);
    }
    for(int j=0;j<4;++j)g.box(u+side*.012,y+.196-.074*j,base+.042,.014,.04,.012,
                                j?Charcoal:0x7ae7bc,j?Matte:Luminous);
}
void experiment(Geometry& g,const nl::StudyDesk& b,int level,int id){
    const auto pos=b.middle;
    const double x=pos.x-.054,y=pos.z,z=b.top+.763;
    const bool demo=nl::oufang::topic(level,id)==nl::oufang::demonstration;
    // Graduated benches alternate with an optical rail and a two-channel
    // readout. Everything stays below the 1.27 m collision envelope.
    if(demo?(b.row+b.group)%2==0:b.group!=0){
        rayTable(g,x,y-.481,z,nl::tau*(3+b.row%3)/36.);
        scope(g,x,y+.484,z,1.);
    }else rail(g,x,y,z,std::min(1.821,b.width-.149));
    g.paper(262,x+.247,y-.374,z+.001,.306,.172,White);
    g.rod({x+.244,y+.079,z+.013},{x+.263,y+.226,z+.013},.006,teal,Matte,5);
}
// A wire grid of the saddle z = x² - y², used on the modelling tables
// and along the west gallery. The two families share all intersections.
void surface(Geometry& g,double x,double y,double z,double scale){
    auto point=[=](double u,double v){
        return FVector(x+u*scale,y+v*scale,z+(.65+.47*(u*u-v*v))*scale);
    };
    g.box(x,y,z,2.21*scale,2.21*scale,.066*scale,graphite,Steel);
    for(int i=-5;i<=5;++i)for(int j=-5;j<5;++j){
        const double a=i/5.,b=j/5.,c=(j+1)/5.;
        g.rod(point(a,b),point(a,c),.014*scale,i?brass:White,Steel,5);
        g.rod(point(b,a),point(c,a),.014*scale,i?teal:White,Steel,5);
    }
    for(double side:{-1.,1.})g.rod({x,y+side*scale,z},point(0.,side),.024*scale,Aluminium,Steel,6);
}
void lab(Geometry& g,double x,double y,double w,bool optics){
    const double u=x+.183;
    if(optics){
        chart(g,10,u,y,1.979,2.27,3);
        chart(g,25,u,y-1.888,2.01,.948,3);
        chart(g,26,u,y+1.888,2.01,.948,3);
        rail(g,x,y,.954,1.994);
        for(double s:{-1.,1.}){
            const double p=y+s*(w*.338);
            scope(g,x,p,.954,-1.);
            for(int j=0;j<2;++j){
                const auto v=p+.128-j*.25;
                const auto a=FVector(x-.154,v,1.018),b=FVector(x-.225,v,1.235);
                const auto top=FVector(x-.071,v+.024,1.336);
                g.rod(a,b,.008,j?graphite:beam,Matte,5);
                g.rod(b,top,.008,j?graphite:beam,Matte,5);
                g.rod(top,{x,v,1.259},.008,j?graphite:beam,Matte,5);
            }
        }
        return;
    }
    chart(g,11,u,y,1.952,2.402,3);
    for(double s:{-1.,1.}){
        const double p=y+s*(w*.351);
        g.box(x,p,.954,.402,.768,1.458,graphite,Steel);
        for(int j=0;j<7;++j){
            const double h=1.032+j*.182;
            g.box(x-.211,p,h,.038,.681,.161,0x526472,Steel);
            g.art(264,x-.232,p,h+.082,.569,.143,3,Letter,0x454d55);
            g.box(x-.236,p-.28,h+.072,.01,.021,.024,j==4?brass:0x49e2bb,Luminous);
        }
    }
    surface(g,x,y,.954,.195);
}
}
