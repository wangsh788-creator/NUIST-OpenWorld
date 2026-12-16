// Included after the teaching mesh builder. Metres east, south and up.
// Keep the entire walk rectangle in Conduct::step clear of furniture.
namespace {
namespace meeting {
using namespace teaching;
constexpr nl::TeachingSite Site{"Meeting",{-1400.,0.},0.,7.4,9.8,180.,3.34,1,0.,0.,false};
constexpr double Top=.776,Sheet=Top+.019,Front=-.578,DeskY=Front-.399;
constexpr uint32 Navy=0x17375b,Blue=0x245e94,Pine=0x1f5650,Oak=0xb57845,
    Walnut=0x69442e,Brass=0xc6a164,Pearl=0xe8e3d6,Black=0x232c34;
FVector world(double x,double y,double h){
    return FNLScene::World(Site.world({x,y}),Site.base+h);
}
// The two wide wall signs share tiles 268 and 269. The four shorter
// legends read down tile 270, with a gutter to keep the type crisp.
void legend(Geometry& g,int row,double x,double y,double z,double width,double height){
    const bool large=row<2;
    const double u=large?2048.:2560.,v=3840.+(large?row*128.:(row-2)*64.);
    const UVRect uv{(u+3)/4096.,(v+3)/4096.,(u+(large?509.:253.))/4096.,(v+(large?125.:61.))/4096.};
    const FVector p(x,y,z),r(width*.5,0,0),h(0,0,height*.5);
    g.face(p-r+h,p+r+h,p+r-h,p-r-h,White,Panel,uv);
}
void shell(Geometry& g,bool blue,bool daylight){
    const auto wall=blue?0xdbe4eb:0xf2e5cb,trim=blue?0x69879a:0x684934,base=blue?0xb1c3ce:0x865d40;
    g.box(0,1.3,-.177,7.68,10.,.167,base);
    if(blue){
        for(int i=-5;i<=5;++i)for(int j=-5;j<=8;++j)
            g.box(i*.7,j*.7,-.011,.695,.695,.011,(i+j)%2?0xd3dce0:0xcdd8df,Flooring,false);
    }else{
        constexpr uint32 grain[]={0xc7945c,0xc08955,0xb37d4e,0xc8915f,0xbd8551};
        for(int j=-18;j<31;++j)for(int i=-3;i<3;++i)
            g.box((i+.5+j%3*.29)*1.79,j*.213,-.011,1.787,.211,.011,
                  grain[(i*23+j*7+215)%5],Flooring,false);
    }
    g.box(0,1.3,3.34,7.64,9.94,.18,blue?0xe1e7ec:0xf1e6d1);
    for(double y:{-3.6,6.2}){
        g.box(0,y,0.,7.68,.2,3.34,wall);
        g.box(0,y,0.,7.6,.248,.134,trim);
        g.box(0,y,3.18,7.6,.28,.159,base);
    }
    for(double s:{-1.,1.}){
        g.box(3.8*s,1.3,0.,.2,9.8,3.34,wall);
        g.box(3.8*s,1.3,0.,.246,9.8,.137,trim);
        g.box(3.8*s,1.3,.13,.228,9.8,.802,blue?0xb6cdda:0xc7ac88);
        g.box(3.8*s,1.3,.925,.255,9.8,.048,trim);
        g.box(3.8*s,1.3,3.18,.345,9.8,.162,base);
        // Deep sills, slats and mullions in front of diffusing glass.
        for(double center:{-1.76,1.94}){
            g.box(s*3.657,center,1.04,.092,2.83,1.91,trim);
            g.box(s*3.599,center,1.108,.027,2.694,1.78,daylight?0xc4dded:0x293b56,daylight?Luminous:Matte);
            for(int k=0;k<16;++k)
                g.box(s*3.574,center,1.13+.111*k,.047,2.7,.031,blue?0xbdcdd6:0xe3d3b4);
            for(double off:{-.674,0.,.674})g.box(s*3.54,center+off,1.087,.068,.032,1.81,Pearl);
            g.box(s*3.574,center,1.033,.279,2.96,.069,Pearl);
        }
    }
    for(int i=-4;i<=4;++i)g.box(i*.842,1.3,3.325,.021,9.62,.014,trim);
    for(int j=-3;j<8;++j)g.box(0,j*.842,3.323,7.42,.016,.017,trim);
    for(double x:{-2.,0.,2.})for(double y:{-1.98,.84,3.62}){
        g.box(x,y,3.261,1.295,.405,.075,Aluminium,Steel);
        g.box(x,y,3.249,1.22,.356,.015,blue?0xe5f6ff:0xffe5be,Luminous);
    }
    // The visual queue line lies at the actual prompt boundary.
    if(blue){
        for(double x:{-1.186,1.186})g.box(x,1.64,.002,.055,4.15,.003,Blue);
        g.box(0,.38,.002,1.76,.063,.003,0xe5a137);
        for(double y:{.8,1.63})for(double s:{-1.,1.}){
            FVector a(0,y,.005),b(s*.218,y+.157,.005);
            if(s<0)std::swap(a,b);
            g.face(a,b,b+FVector(0,.067,0),a+FVector(0,.067,0),Blue);
        }
    }else{
        g.box(0,.056,.001,1.82,1.144,.004,Walnut);
        g.box(0,.056,.005,1.759,1.08,.001,0xc9a673);
        g.box(0,.056,.006,1.713,1.034,.001,0x43645b);
        for(int i=-9;i<=9;++i)for(double s:{-.42,.42})
            g.box(.085*i,.056+s,.007,.041,.018,.001,0xb89666);
    }
}
void binders(Geometry& g,double x,double y,double z,int n,bool blue){
    constexpr uint32 books[]={0x41635a,0xb96844,0x916e4b,0x304c62,0xdbb269,0x754341};
    for(int j=0;j<n;++j){
        double a=x+.076*j,b=y+.009*(j*3%5),h=.30+.009*((j*5)%8);
        g.box(a,b,z,.071,.241,h,blue?(j/3%2?Blue:0x7695a5):books[(j*5)%6]);
        g.box(a,b+.124,z+h-.136,.051,.006,.107,Pearl);
        g.box(a,b+.128,z+h-.075,.037,.003,.007,Charcoal);
        g.rod({a,b+.12,z+.051},{a,b+.126,z+.051},.013,Black,Steel,8,-1.,true);
    }
}
void files(Geometry& g,double x,double y,double z,double w,bool blue){
    const uint32 frame=blue?SteelBlue:Walnut,panel=blue?0xc1cbd1:0xa7774e;
    shadow(g,x,y,z,w+.9,1.08);
    g.box(x,y,z+.042,w,.464,.794,frame);
    g.box(x,y,z+.836,w+.05,.502,.036,blue?0x8499a9:Oak);
    const int count=int(w/.46)+1;
    for(int j=0;j<count;++j){
        double a=x+w*((j+.5)/count-.5);
        g.box(a,y+.238,z+.072,w/count-.011,.035,.749,panel);
        g.box(a,y+.266,z+.663,.129,.036,.023,blue?SteelBlue:Brass,Steel);
    }
}
void timepiece(Geometry& g,double x,double y,double z,double time,bool blue){
    g.rod({x,y-.048,z},{x,y,z},.243,blue?SteelBlue:Walnut,Matte,36,-1.,true);
    g.rod({x,y,z},{x,y+.009,z},.224,Pearl,Matte,36,-1.,true);
    // Clip the square atlas face to the circular bezel.
    const auto uv=tile(260);
    const FVector center(x,y+.013,z);
    for(int j=0;j<32;++j){
        auto point=[](int k){double a=nl::tau*k/32.;return FVector(std::sin(a),0.,std::cos(a));};
        const FVector a=point(j),b=point(j+1);
        auto& section=g.sets[Letter];
        const int start=section.ProcVertexBuffer.Num();
        g.face(center+a*.222,center+b*.222,center,center,White,Letter,uv);
        for(int k=0;k<4;++k){
            auto& v=section.ProcVertexBuffer[start+k];
            const auto d=k==0?a:k==1?b:FVector::ZeroVector;
            v.UV0={nl::mix(uv.l,uv.r,.5+.5*d.X),nl::mix(uv.t,uv.b,.5-.5*d.Z)};
        }
    }
    for(int j=0;j<2;++j){
        double a=time*nl::tau/(j?60.:720.),r=j?.165:.107;
        g.rod({x,y+.017,z},{x+r*std::sin(a),y+.017,z+r*std::cos(a)},j?.006:.009,Charcoal);
    }
    g.rod({x,y+.018,z},{x,y+.027,z},.015,0xb84b3a,Matte,9,-1.,true);
}
void waitingSeats(Geometry& g,double side,bool blue){
    const double x=side*3.207;
    const uint32 frame=blue?SteelBlue:Walnut,cushion=blue?0x3c719d:0x527067;
    shadow(g,x,1.54,0.,1.35,3.71);
    for(double y:{.644,2.436}){
        g.box(x,y,.017,.598,.099,.042,frame,Steel);
        g.box(x,y,.041,.099,.096,.334,frame,Steel);
        g.box(x,y,.398,.588,.072,.263,frame);
    }
    g.box(x,1.54,.334,.135,2.01,.076,frame,Steel);
    for(int k=-1;k<=1;++k){
        const double y=1.54+k*.594;
        g.box(x,y,.402,.567,.575,.097,cushion);
        g.box(x+side*.252,y,.474,.11,.575,.483,cushion);
        if(blue)g.art(264,x+side*.19,y,.745,.49,.337,side<0?1:3,Letter,0x5e90b3);
        else g.box(x+side*.199,y,.687,.019,.507,.019,0xb6ab7a);
    }
}

void backdrop(Geometry& g,bool blue,double time){
    const uint32 metal=blue?Aluminium:Brass;
    const double w=blue?3.41:2.51;
    if(blue){
        g.box(0,-3.454,.0,7.36,.088,1.07,Blue);
        g.box(0,-3.394,1.067,7.36,.059,.043,Aluminium,Steel);
        for(int j=-3;j<=3;++j){
            g.box(j*1.047,-3.44,1.11,1.041,.109,2.055,0xc6d5df);
            g.box(j*1.047,-3.376,3.08,.992,.031,.031,0x9cd7fa,Luminous);
        }
        files(g,-2.61,-3.048,0.,1.54,true);
        files(g,2.61,-3.048,0.,1.54,true);
        binders(g,2.028,-3.01,.872,8,true);
        binders(g,-2.466,-3.04,.872,6,true);
        g.box(-2.73,-3.344,1.431,.883,.063,1.208,Blue);
        g.art(271,-2.73,-3.31,2.033,.84,1.16,0);
        timepiece(g,2.573,-3.329,2.175,time,true);
        // A brochure ledge and floor planter beside the queue.
        files(g,-2.466,-1.017,0.,1.763,true);
        for(int j=0;j<3;++j){
            const double x=-2.936+j*.343;
            g.box(x,-1.11,.876,.271,.016,.371,0x96afba,Steel);
            g.art(j==1?271:273,x,-1.093,1.062,.237,.34,0);
            g.box(x,-1.048,.877,.279,.136,.096,Blue);
            g.box(x,-1.047,.969,.275,.139,.009,Aluminium,Steel);
        }
        planter(g,-1.808,-1.029,.872,.413);
        planter(g,-3.356,-.343,0.,.97);
    }else{
        g.box(0,-3.43,.0,2.963,.136,3.16,Walnut);
        for(int k=-12;k<=12;++k)g.box(k*.117,-3.332,.02,.096,.064,3.137,k%3?Oak:0xa96f41);
        files(g,.0,-2.974,0.,2.924,false);
        g.box(.04,-3.029,.873,.943,.066,.628,Walnut);
        g.box(.04,-2.989,.89,.899,.023,.59,Pearl);
        g.art(275,.04,-2.974,1.188,.811,.525,0);
        planter(g,.98,-2.979,.872,.483);
        binders(g,-1.33,-2.941,.872,7,false);
        // Wide bookcase with raised spines and a pin board opposite.
        files(g,-2.46,-3.001,.0,1.726,false);
        g.box(-2.46,-3.165,.872,1.726,.161,1.665,Walnut);
        g.art(11,-2.46,-3.08,1.69,1.663,1.601,0,Letter);
        for(double k:{-3.297,-2.46,-1.623})g.box(k,-3.004,.871,.058,.483,1.657,Oak);
        for(int k=0;k<4;++k)g.box(-2.46,-2.988,.871+k*.537,1.748,.52,.045,Oak);
        for(int k=0;k<3;++k)
            binders(g,k==1?-3.193:-2.351,-2.941,.916+k*.537,8,false);
        g.box(2.529,-3.454,1.185,1.835,.084,1.379,Walnut);
        g.box(2.529,-3.398,1.237,1.722,.038,1.276,0xb88d62);
        for(int j=0;j<3;++j){
            double x=1.982+.54*j,z=1.837+(j%2)*.117;
            g.art(j==0?39:j==1?272:46,x,-3.372,z,.482,.667,0);
            g.rod({x,-3.37,z+.292},{x,-3.343,z+.292},.021,j==2?0xda883c:Pine,Matte,8,-1.,true);
        }
        files(g,2.525,-3.003,.0,1.818,false);
        timepiece(g,-2.212,-3.382,2.867,time,false);
        planter(g,1.973,-1.384,0.,1.38);
        planter(g,-1.862,-.986,0.,.982);
    }
    const double sign=blue?2.212:2.33;
    g.box(0,-3.265,sign-.03-w*.126,w+.125,.109,w*.252+.06,metal,Steel);
    g.box(0,-3.21,sign-w*.124,w+.044,.041,w*.248,blue?Navy:Pine);
    legend(g,blue?0:1,0,-3.184,sign,w,w*.241);
    waitingSeats(g,blue?-1.:1.,blue);
    if(blue)waitingSeats(g,1.,true);
    else{
        // Low sideboard below the frosted windows.
        g.box(-3.308,1.61,.044,.563,2.374,.745,Walnut);
        g.box(-3.308,1.61,.787,.632,2.418,.045,Oak);
        for(int j=0;j<5;++j){
            double y=.67+j*.467;
            g.box(-3.029,y,.092,.036,.456,.657,Oak);
            g.box(-3.005,y,.61,.022,.114,.022,Brass,Steel);
        }
        planter(g,-3.29,.835,.832,.662);
        g.box(-3.304,1.973,.834,.374,.529,.239,Aluminium);
        g.box(-3.121,1.973,.926,.051,.395,.068,Charcoal);
        g.box(-3.293,1.973,1.073,.369,.519,.035,Charcoal);
        g.box(-3.293,1.973,1.107,.369,.519,.035,White);
    }
}
void swivel(Geometry& g,double x,bool blue){
    const auto hue=blue?SteelBlue:Pine;
    const double y=-1.656;
    shadow(g,x,y,.0,.915,.908);
    for(int k=0;k<5;++k){
        double a=nl::tau*k/5.;
        FVector foot(x+.269*std::sin(a),y+.269*std::cos(a),.073);
        g.rod({x,y,.121},foot,.018,Aluminium,Steel);
        g.rod(foot-FVector(0,0,.062),foot,.035,Black,Matte,9,-1.,true);
    }
    g.rod({x,y,.09},{x,y,.426},.043,Charcoal,Steel,8);
    g.box(x,y,.386,.499,.483,.077,hue);
    g.box(x,y-.22,.424,.478,.063,.665,Black);
    g.box(x,y-.191,.581,.46,.054,.491,hue);
    for(double s:{-1.,1.}){
        g.box(x+.262*s,y-.06,.416,.029,.059,.228,Aluminium,Steel);
        g.box(x+.262*s,y,.633,.046,.308,.035,Charcoal);
    }
}
void terminal(Geometry& g,double x){
    g.box(x,-1.056,Top,.278,.199,.022,SteelBlue,Steel);
    g.box(x,-1.044,Top+.022,.072,.04,.234,Charcoal,Steel);
    g.box(x,-1.037,Top+.146,.521,.035,.312,Black);
    g.box(x,-1.012,Top+.168,.341,.026,.203,Charcoal);
    for(int j=0;j<9;++j)g.box(x+.024*(j-4),-.995,Top+.324,.012,.011,.023,Black);
    g.box(x,-1.056,Top+.164,.489,.007,.275,0x7399ac,Panel);
    g.box(x,-1.267,Top,.379,.141,.019,Black);
    g.paper(261,x,-1.267,Top+.023,.36,.13,White,-nl::tau*.25);
    g.box(x+.247,-1.291,Top,.062,.091,.026,Charcoal);
    g.rod({x,-1.004,Top+.182},{x+.054,-.969,Top+.007},.006,Black);
}
void counter(Geometry& g,bool blue){
    const uint32 surface=blue?0xe3ebec:0xc68f5c,apron=blue?Blue:Walnut;
    const double w=blue?4.85:2.668,x=blue?1.204:0.;
    shadow(g,x,DeskY,.003,w+.963,1.971);
    g.box(x,DeskY,Top-.09,w,.795,.044,blue?SteelBlue:Walnut);
    g.box(x,DeskY,Top-.047,w+.018,.798,.047,surface,Flooring);
    g.box(x,Front-.083,.108,w-.099,.078,.578,apron);
    for(double side:{-1.,1.}){
        const double q=x+side*(w*.5-.158);
        g.box(q,DeskY,.012,.172,.694,Top-.1,apron);
        g.box(q,DeskY,.006,.216,.715,.076,blue?SteelBlue:Walnut);
    }
    if(blue){
        g.box(x,Front-.035,.185,w-.117,.049,.041,Aluminium,Steel);
        g.box(x,Front-.031,.578,w-.123,.047,.017,0x9cdcff,Luminous);
        g.box(x,Front-.061,.034,w-.105,.077,.096,SteelBlue);
        g.box(1.185,DeskY,.013,.081,.682,.679,SteelBlue);
        // Glazed dividers at the sides leave a completely open sightline.
        for(double u:{-1.153,1.185,3.531}){
            g.box(u,DeskY,Top,.045,.766,.961,0x99cedf,Window);
            g.box(u,DeskY,Top,.025,.773,.057,Aluminium,Steel);
            g.box(u,DeskY,Top+.947,.023,.779,.017,Aluminium,Steel);
            g.box(u,DeskY,Top+.572,.048,.763,.046,Blue);
            for(double y:{-1.344,-.6})g.box(u,y,Top,.032,.027,.96,Aluminium,Steel);
        }
        for(int i=0;i<2;++i){
            const double u=i?2.241:.0;
            for(double side:{-1.,1.})
                g.rod({u+.489*side,-1.04,2.963},{u+.489*side,-1.04,3.34},.013,Aluminium,Steel);
            g.box(u,-1.04,2.614,1.417,.116,.379,Navy);
            legend(g,i+2,u,-.976,2.799,1.355,.327);
            g.box(u,-.979,2.619,1.331,.014,.014,i?0xb0bdc6:0x58ecc9,Luminous);
        }
        terminal(g,-.679);
        terminal(g,2.253);
        binders(g,2.816,-1.099,Top,6,true);
        swivel(g,2.251,true);
    }else{
        for(int j=-16;j<=16;++j)g.box(.075*j,Front-.041,.119,.052,.017,.537,0x95613a);
        for(double h:{.125,.628})g.box(0,Front-.025,h,2.483,.023,.014,Brass,Steel);
        // Banker's lamp, with a pulled chain and a warm lower diffuser.
        g.rod({-.98,-1.09,Top},{-.98,-1.09,Top+.035},.13,Brass,Steel,16,.104,true);
        g.rod({-.98,-1.09,Top+.035},{-.98,-1.09,1.174},.021,Brass,Steel,12);
        g.rod({-.98,-1.09,1.17},{-.98,-.935,1.267},.015,Brass,Steel,10);
        g.box(-.98,-.914,1.187,.33,.164,.085,Pine);
        g.box(-.98,-.914,1.269,.304,.13,.025,0x417467);
        g.box(-.98,-.914,1.172,.29,.14,.016,0xffd786,Luminous);
        g.rod({-.891,-.915,1.177},{-.891,-.915,1.074},.002,Brass,Steel);
        g.rod({-.891,-.915,1.072},{-.891,-.915,1.051},.007,Brass,Steel);
    }
    swivel(g,.049,blue);
    // Files, mug and pen cup. Keep all tall objects outside the sightline
    // from the over-shoulder camera through the record to the staff member.
    for(int k=0;k<4;++k){
        const double a=.958+.009*k,b=-1.127+.016*(k%3),h=Top+.036*k;
        g.box(a,b,h,.297,.237,.03,Pearl);
        g.box(a,b,h+.03,.319,.249,.006,k%2?0xbd7849:apron);
        g.box(a,b+.121,h,.314,.008,.035,k%2?0xbd7849:apron);
        g.box(a,b+.129,h+.009,.135,.005,.017,Pearl);
    }
    g.paper(262,.979,-1.113,Top+.147,.274,.215,White,.071);
    const double cup=blue?.504:-.51;
    g.rod({cup,-1.224,Top},{cup,-1.224,Top+.129},.04,blue?Navy:Pine,Matte,16,.055,true);
    g.rod({cup,-1.224,Top+.128},{cup,-1.224,Top+.131},.049,0x6c4126,Matte,16,-1.,true);
    g.box(cup+.065,-1.224,Top+.033,.044,.019,.065,blue?Navy:Pine);
    g.rod({-.592,-.743,Top},{-.592,-.743,Top+.117},.046,blue?SteelBlue:Walnut,Matte,14,-1.,true);
    for(int i=-2;i<=2;++i)
        g.rod({-.592,-.743,Top+.009},{-.592+.024*i,-.738+.016*std::cos(i*6.73),Top+.213+.014*std::sin(i*5.11)},
              .0055,i%2?0xe3a244:Blue,Matte,6,-1.,true);
    g.box(.566,-.906,Top,.419,.111,.012,blue?Aluminium:Brass,Steel);
    g.box(.566,-.898,Top+.012,.413,.035,.106,blue?Navy:Pine);
    legend(g,blue?4:5,.566,-.878,Top+.064,.402,.1);
    g.box(.056,-1.239,Top,.338,.226,.004,blue?Blue:Pine);
    g.paper(262,.056,-1.239,Top+.006,.298,.199,White,-nl::tau*.25);
    // The signable page faces south. Leave the last row for the live pen.
    g.box(.0,-.813,Top,.316,.401,.012,blue?Navy:0x704331);
    g.box(.0,-.813,Top+.012,.291,.371,.005,Pearl);
    g.paper(blue?273:274,.0,-.813,Sheet,.281,.366,White,nl::tau*.25);
    g.box(.0,-.99,Sheet,.103,.033,.009,Aluminium,Steel);
}

// Small bone-local fittings distinguish staff from students in the same
// rig. The cap, lapels and pass follow the head and breathing animation.
void wardrobe(FNLScene& scene,FNLRig& body,const TArray<UMaterialInstanceDynamic*>& paints,bool blue){
    auto mount=[&](Geometry& g,const TCHAR* bone){
        auto* item=mesh(scene,false);
        g.finish(item,paints,Site,Site.base);
        item->AttachToComponent(body.Bones.FindChecked(bone),FAttachmentTransformRules::SnapToTargetIncludingScale);
    };
    Geometry coat(0);
    // Fit a collared shirt or cardigan over the stock student windbreaker.
    // The lanyard follows these same chest depths as the wearer leans in.
    const uint32 cloth=blue?0x5985ad:0x87453b;
    struct Cut {double z,x,y;};
    const Cut cut[]={{.143,.171,.115},{.244,.183,.128},{.322,.188,.134},
                     {.39,.196,.128},{.458,.209,.113},{.492,.199,.096},{.537,.095,.081}};
    auto tailor=[&](FVector p){return blue?p:FVector(p.X*.945,p.Y*.965,p.Z*.937);};
    auto shape=[&](Cut u,double angle){
        auto roundCorner=[](double s){return std::copysign(std::pow(std::abs(s),.81),s);};
        return tailor({u.x*roundCorner(std::sin(angle)),.006-u.y*roundCorner(std::cos(angle)),u.z});
    };
    for(int j=1;j<7;++j){
        for(int k=0;k<24;++k){
            const double a=k*nl::tau/24.,b=(k+1)*nl::tau/24.;
            coat.face(shape(cut[j-1],a),shape(cut[j-1],b),shape(cut[j],b),shape(cut[j],a),cloth);
        }
        if(j>=4){
            auto blouse=[&](Cut r,double s){return tailor({s*(r.z-.32)*.338,-r.y-.003,r.z});};
            coat.face(blouse(cut[j-1],-1.),blouse(cut[j-1],1.),blouse(cut[j],1.),blouse(cut[j],-1.),Pearl);
        }
    }
    for(double s:{-1.,1.}){
        Geometry sleeve(0);
        // Cover both trim bands on the original sleeve and taper the
        // shoulder into the arm instead of ending in an exposed cylinder.
        const Cut cuff[]={{-.159,.028,.055},{-.117,.021,.075},{-.083,.018,.081},
                          {-.046,.013,.081},{-.013,.004,.074},{.023,-.009,.049}};
        auto sleevePoint=[&](Cut r,int k){
            const double a=k*nl::tau/20.;
            return tailor({s*r.x+r.y*.938*std::sin(a),.005-r.y*std::cos(a),r.z});
        };
        for(int i=1;i<6;++i)for(int k=0;k<20;++k)
            sleeve.face(sleevePoint(cuff[i-1],k),sleevePoint(cuff[i-1],k+1),
                        sleevePoint(cuff[i],k+1),sleevePoint(cuff[i],k),cloth);
        mount(sleeve,s>0?TEXT("upperArmR"):TEXT("upperArmL"));
        const auto a=tailor({s*.042,-.113,.456}),b=tailor({s*.076,-.078,.544});
        const auto c=tailor({s*.118,-.097,.481}),d=tailor({s*.09,-.119,.419});
        if(s<0)coat.face(a,b,c,d,blue?Navy:0xb5664a);
        else coat.face(d,c,b,a,blue?Navy:0xb5664a);
    }
    if(blue){
        Geometry cap(0);
        const auto band=[&](double a,double b,double r,double top,uint32 c){
            cap.rod({0,0,a},{0,0,b},r,c,Matte,24,top,true);
        };
        band(.151,.205,.12,.125,Navy);
        band(.173,.182,.124,.125,Aluminium);
        band(.205,.252,.125,.148,0x244464);
        band(.252,.277,.148,.126,Navy);
        band(.277,.289,.126,.008,Navy);
        cap.rod({0,-.108,.148},{0,-.108,.16},.094,Black,Matte,24,.096,true);
        cap.rod({0,-.124,.223},{0,-.146,.223},.025,Brass,Steel,6,-1.,true);
        cap.rod({0,-.147,.223},{0,-.149,.223},.013,Aluminium,Steel,6,-1.,true);
        mount(cap,TEXT("head"));
        for(double s:{-1.,1.}){
            coat.box(.157*s,.0,.495,.081,.118,.022,Navy);
            for(int k=0;k<2;++k)coat.box(s*(.163+k*.016),0,.516,.006,.097,.005,Aluminium,Steel);
            coat.box(s*.087,-.117,.257,.102,.027,.085,0x527fa6);
            coat.box(s*.087,-.133,.325,.106,.013,.021,0x34608a);
            coat.box(s*.081,-.126,.359,.084,.012,.026,Navy);
            for(int k=-2;k<=2;++k)coat.box(s*.081+.012*k,-.134,.368,.006,.005,.009,White);
        }
        coat.rod({0,-.14,.265},{0,-.136,.399},.029,Navy,Matte,4,.023,true);
        coat.rod({0,-.136,.399},{0,-.11,.49},.023,Navy,Matte,4,.017,true);
        coat.rod({0,-.11,.489},{0,-.094,.537},.017,Navy,Matte,4,.027,true);
    }else{
        for(double s:{-1.,1.}){
            coat.rod({s*.066,-.084,.503},{s*.038,-.126,.409},.006,0xe3ad63);
            coat.rod({s*.038,-.126,.409},{0,-.138,.328},.006,0xe3ad63);
        }
        coat.box(0,-.134,.224,.082,.013,.112,Pine);
        coat.box(0,-.142,.233,.071,.006,.077,Pearl);
        coat.box(-.014,-.146,.264,.03,.003,.036,0x6896ae);
        coat.box(0,-.146,.245,.052,.003,.008,Pine);
        coat.box(0,-.144,.323,.022,.007,.02,Brass,Steel);
    }
    mount(coat,TEXT("torso"));
}
void lights(FNLMeetingScene& set,FNLScene& scene,bool blue){
    const FLinearColor white=blue?FLinearColor(.843f,.929f,1.f):FLinearColor(1.f,.843f,.637f);
    int n=0;
    auto place=[&](double x,double y,double z,float intensity,float radius,FLinearColor color){
        if(set.Lamps.Num()==n)set.Lamps.Add(scene.Host->GetWorld()->SpawnActor<APointLight>());
        auto* host=set.Lamps[n++];
        auto* lamp=CastChecked<UPointLightComponent>(host->GetLightComponent());
        lamp->SetMobility(EComponentMobility::Movable);lamp->SetCastShadows(false);
        lamp->SetSourceRadius(radius*.076f);lamp->SetSoftSourceRadius(radius*.106f);
        lamp->SetAttenuationRadius(radius);lamp->SetLightColor(color);
        host->SetActorLocation(world(x,y,z));lamp->SetIntensity(intensity);
    };
    place(1.48,.134,2.434,486.f,541.f,white);
    place(-1.808,-.312,2.575,362.f,498.f,FLinearColor(.752f,.889f,1.f));
    place(.05,-2.097,2.861,235.f,427.f,white);
    place(0.,2.818,2.718,498.f,587.f,white);
    place(-.982,-.921,1.115,blue?0.f:21.f,117.f,FLinearColor(1.f,.674f,.35f));
}
FVector nib(double t){
    // An abstract flourish with two loops and an underline. The pen and
    // the deposited ink use the same samples, including on slow frames.
    if(t>.79)return FVector(.082-.354*(t-.79),-.675+.041*(t-.79),Sheet+.002);
    const double u=t/.79;
    return FVector(-.014+u*.096+.008*std::sin(4.*nl::tau*u),
                   -.675-.009*std::sin(5.*nl::tau*u)-.006*std::sin(3.*nl::tau*u),Sheet+.002);
}
void writingTools(FNLMeetingScene& set,FNLScene& scene,const TArray<UMaterialInstanceDynamic*>& paints){
    set.Footing=mesh(scene,false);set.Pen=mesh(scene,false);set.Ink=mesh(scene,false);
    Geometry pen(0),feet(0);
    shadow(feet,0.,.02,.002,.831,.719);
    feet.finish(set.Footing,paints,Site,Site.base);
    const FVector end(.122,.016,.132);
    pen.rod(FVector::ZeroVector,end*.15,.001,Aluminium,Steel,8,.007,true);
    pen.rod(end*.15,end,.007,0x164472,Matte,10,-1.,true);
    pen.rod(end*.64,end*.9,.0074,0xebb44c,Matte,10,-1.,true);
    for(double s:{.24,.62,.93})pen.rod(end*s,end*(s+.035),.0078,Aluminium,Steel,9);
    pen.finish(set.Pen,paints,Site,Site.base);
}
void positions(FNLMeetingScene& set,const nl::Conduct& record,double now,const TArray<UMaterialInstanceDynamic*>& paints){
    const bool approaching=record.stage==nl::Conduct::Stage::Approach;
    const bool signing=record.stage==nl::Conduct::Stage::Signed;
    constexpr int samples=64;
    const int step=signing?int(samples*nl::ease(record.elapsed/.305)):0;
    const double stroke=double(step)/samples;
    const double end=signing?nl::ease((record.elapsed-.306)/.537):0.;
    // Cut to a consistent mark at the desk regardless of the side used to
    // approach it. The player's saved location outside the room never moves.
    const nl::V at=approaching?record.local:nl::V{-.165,-.326};
    auto& visitor=set.Visitor[set.Gender];
    visitor.Pose({Site.world(at),Site.base+.008,approaching?record.yaw:0.});
    visitor.Walk(approaching?record.gait:0.,approaching?record.speed:0.,now);
    set.Footing->SetRelativeLocation(world(at.x,at.z,.0));
    set.Pen->SetVisibility(!approaching);
    if(step!=set.InkStep){
        if(step){
            Geometry ink(0);
            for(int i=0;i<step;++i){
                const FVector a=nib(double(i)/samples),b=nib(double(i+1)/samples);
                const FVector edge=FVector(a.Y-b.Y,b.X-a.X,0).GetSafeNormal()*.0016;
                ink.face(a-edge,b-edge,b+edge,a+edge,Navy);
            }
            ink.finish(set.Ink,paints,Site,Site.base);
        }else set.Ink->SetVisibility(false);
        set.InkStep=step;
    }
    if(!approaching){
        const double down=signing?1.-end:nl::ease(record.elapsed/.445)*.66;
        visitor.Bone(TEXT("torso"),-.167-.203*down,-.03,.015);
        visitor.Bone(TEXT("head"),-.087-.31*down+.018*std::sin(2.2*now),.021,.107);
        const auto tip=nib(stroke)+FVector(.038*end,.015*end,(signing?.048*end:.031));
        const FVector hand=tip+FVector(.037,.019,.067);
        visitor.Reach(1,FVector(at.z-hand.Y,hand.X-at.x,hand.Z-.008)*100.,FVector(-.67,1,-.45));
        visitor.Bone(TEXT("upperArmL"),.13+.203*down,.063);
        visitor.Bone(TEXT("foreArmL"),.19+.035*std::sin(now*1.8));
        set.Pen->SetRelativeLocation(world(tip.X,tip.Y,tip.Z));
    }
    auto& staff=set.Staff[set.Shown];
    const nl::V seat{.049,-1.656};
    FNLSchoolScene::Sit(staff,{Site.world(seat),Site.base,nl::halfTurn},now,false);
    const double glance=nl::clamp(nl::turn((at-seat).yaw()-nl::halfTurn),-.717,.717);
    const double listen=signing?.61*(1.-end):.0;
    const double gesture=approaching?.0:nl::ease(record.elapsed/.45)*(1.-nl::ease((record.elapsed-.53)/.72));
    staff.Bone(TEXT("torso"),-.112-.054*listen,0.,.21*glance);
    staff.Bone(TEXT("head"),.223-.459*listen+.029*std::sin(2.8*now),-.016,.79*glance);
    staff.Reach(1,FVector(45.7,13.1,100.*(Top+.061-(.552-(set.Shown?.916:.858)))),FVector(-.23,.96,-.52));
    staff.Reach(-1,FVector(44.1+7.*gesture,-16.4+4.*gesture,
        100.*(Top+.06-(.552-(set.Shown?.916:.858)))+10.2*gesture),FVector(-.21,-.93,-.62));
}
}
}

void FNLMeetingScene::Draw(ANingliuMode& game,bool visible){
    using namespace meeting;
    const auto& record=game.Record;
    const int choice=visible&&record.inside()?int(record.police):-1;
    const int gender=game.Person.Gender==1?1:0;
    if(choice<0&&Shown<0)return;
    if(choice!=Shown||gender!=Gender){
        if(Shown>=0){
            Staff[Shown].Show(false);Visitor[Gender].Show(false);
        }
        Shown=choice;Gender=gender;InkStep=-1;
        if(choice<0){
            for(auto* piece:{Room,Footing,Pen,Ink})piece->SetVisibility(false);
            for(auto* light:Lamps)light->GetLightComponent()->SetIntensity(0.f);
            return;
        }
        auto& scene=game.Scene;
        const auto& paints=game.Lessons.Paints;
        if(!Room){
            Room=teaching::mesh(scene);
            writingTools(*this,scene,paints);
        }
        if(RoomKind!=choice||ClockMinute!=int(game.CurrentTime())){
            teaching::Geometry furniture(choice);
            shell(furniture,record.police,scene.Solar>.36);
            backdrop(furniture,record.police,game.CurrentTime());
            counter(furniture,record.police);
            furniture.finish(Room,paints,Site,Site.base);
            RoomKind=choice;ClockMinute=int(game.CurrentTime());
        }
        Room->SetVisibility(true);Footing->SetVisibility(true);
        lights(*this,scene,record.police);
        auto& member=Staff[choice];
        if(!member.Root){
            member=scene.Rig(choice?TEXT("male"):TEXT("female"));
            wardrobe(scene,member,paints,record.police);
        }
        member.Show(true);
        scene.Outfit(member,0,0,choice?0:1,5,!choice);
        member.Color(TEXT("jacket"),scene.Color(choice?0x598dbb:0x974e3f));
        member.Color(TEXT("shoes"),scene.Color(Black));
        auto& student=Visitor[gender];
        if(!student.Root)student=scene.Rig(gender?TEXT("female"):TEXT("male"));
        student.Show(true);
        const auto& p=game.Person;
        scene.Outfit(student,p.Jacket,p.Pants,p.Hair,p.Bag,p.Glasses);
    }
    positions(*this,record,game.Seconds,game.Lessons.Paints);
}
void FNLMeetingScene::Camera(ANingliuMode& game,double /*Dt*/){
    using namespace meeting;
    const auto& r=game.Record;
    if(!r.inside())return;
    if(r.stage==nl::Conduct::Stage::Approach){
        const auto p=r.local;
        game.Scene.View(world(.73+p.x*.667,p.z+2.87,2.131+p.z*.049),
                        world(.05+p.x*.39,p.z*.45-.968,1.006),68.);
    }else{
        // Over the writing shoulder. The pen and the staff member stay above
        // the dialogue panel, even as the camera eases in for the signature.
        const bool signedPage=r.stage==nl::Conduct::Stage::Signed;
        const double push=signedPage?1.:nl::ease(r.elapsed/.534);
        const double read=signedPage?nl::ease(r.elapsed/.614):.0;
        const double margin=game.Person.Gender?.0:.126;
        game.Scene.View(world(1.818+margin-.08*push+.041*read,1.321+margin-.112*push-.062*read,1.708+.132*read),
                        world(.024,-.962,1.086+margin*.26-.024*read),57.5-1.32*push-.25*read);
    }
}
