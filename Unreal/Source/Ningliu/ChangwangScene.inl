// Included after the shared planter and shadow helpers in SchoolRooms.inl.
// Declarations only; the ordinary stairs, lift and windows live in SchoolHall.
void staircase(Geometry&,const nl::TeachingPlan&);
void lift(Geometry&,const nl::TeachingPlan&);
void facade(Geometry&,const nl::TeachingPlan&,int,double,double,bool,double);

namespace changwangMesh {
constexpr uint32 ink=0x152d3c,frame=0x263540,brass=0xe8b359,cyan=0x71e2c4,
                 shell=0xb2c2c2,walnut=0x774837;
UVRect uv(int id){
    // Six source pixels separate neighbouring panels. The edge colour is
    // extruded into the gutter before the texture is filtered.
    const int first=id<4?0:id<12?4:id<14?12:id<18?14:18;
    const int w=id<4?1024:id<12?512:id<14?1024:id<18?512:256;
    const int h=id<4?512:id<14?256:id<18?128:64;
    const int row=id<4?0:id<12?1024:id<14?1536:id<18?1792:1920;
    const int x=(id-first)%(2048/w)*w,y=row+(id-first)/(2048/w)*h;
    return {(x+3.5)/2048.,(y+3.5)/2048.,(x+w-3.5)/2048.,(y+h-3.5)/2048.};
}
void label(Geometry& g,const nl::TeachingPlan& p,const nl::StudyRoom& room,double x,double y,
           double h,int direction){
    g.art(uv(nl::changwang::topic(p.level,room.id)),x,y,h,.862,.222,direction,ChangwangArt);
}
void chalk(Geometry& g,const nl::TeachingPlan& p,const nl::StudyRoom& r,double w,double z,double h){
    const int id=12+((p.level+r.id+1)%2);
    g.art(uv(id),r.a+.252,r.center(),z+h*.5,w-.19,(w-.19)*.25,1,ChangwangArt);
}
void keys(Geometry& g,double x,double y,double z){
    g.box(x,y,z,.152,.392,.019,ink,Steel);
    g.face({x-.07,y+.191,z+.021},{x-.07,y-.191,z+.021},
           {x+.07,y-.191,z+.021},{x+.07,y+.191,z+.021},White,ChangwangArt,uv(33));
}
void station(Geometry& g,const nl::StudyDesk& desk,int place,int index){
    // The display faces its owner's chair. The spine, vents and cable trough
    // are modelled on the reverse so the view from the lectern is complete.
    const double x=desk.middle.x,z=desk.top;
    const double y=desk.middle.z+(place-(desk.places-1)*.5)*desk.width/desk.places;
    const bool live=index%17!=3;
    const uint32 led=live?cyan:brass;
    g.box(x-.139,y,z+.763,.177,.224,.025,frame,Steel);
    g.box(x-.199,y,z+.778,.049,.059,.264,SteelBlue,Steel);
    g.box(x-.158,y,z+.902,.055,.586,.358,0x15202a);
    g.box(x-.194,y,z+.973,.036,.339,.182,frame);
    g.box(x-.215,y,z+1.07,.009,.077,.034,shell,Steel);
    g.art(uv(32),x-.188,y,z+1.203,.389,.051,3,ChangwangArt);
    g.box(x-.125,y,z+.914,.008,.562,.333,0x080f18);
    if(live)g.art(uv(8+index%4),x-.119,y,z+1.091,.552,.291,1,ChangwangScreen);
    g.box(x-.116,y-.241,z+.909,.009,.018,.006,led,Luminous);
    keys(g,x+.137,y+.036,z+.765);
    g.box(x+.126,y-.252,z+.762,.217,.156,.006,0x293741);
    g.box(x+.129,y-.245,z+.769,.094,.059,.024,Charcoal);
    g.box(x+.113,y-.245,z+.792,.017,.009,.006,Aluminium,Steel);
    // Front panel and air intake of the small-form-factor workstation.
    g.box(x-.043,y+.328,z+.083,.329,.143,.412,frame);
    g.box(x+.124,y+.328,z+.118,.011,.121,.324,0x0e202a);
    g.art(uv(32),x+.131,y+.328,z+.211,.098,.137,1,ChangwangArt);
    g.box(x+.131,y+.351,z+.388,.008,.017,.017,led,Luminous);
    g.box(x+.134,y+.328,z+.336,.009,.073,.012,shell,Steel);
    // Data and power leads feed the continuous raceway under the back edge.
    g.box(x-.281,y,z+.564,.044,desk.width/desk.places-.004,.072,ink,Steel);
    const FVector bend(x-.273,y+.081,z+.779);
    g.rod({x-.207,y+.082,z+.988},bend,.006,ink,Matte,4);
    g.rod(bend,{x-.292,y+.146,z+.584},.006,ink,Matte,4);
}
void patch(Geometry& g,double x,double y,double z,double width,double height,int direction,int sequence){
    const double sign=direction==1?1.:-1.;
    g.box(x,y,z,.377,width,height,0x162532,Steel);
    for(double s:{-1.,1.}){
        g.box(x+.201*sign,y+s*(width*.5-.028),z+.027,.059,.041,height-.054,frame,Steel);
        g.box(x+.237*sign,y+s*(width*.5-.028),z+.244,.026,.017,.245,Aluminium,Steel);
    }
    const double pitch=(height-.149)/8.;
    for(int j=0;j<8;++j){
        const double h=z+.085+pitch*(j+.5);
        g.box(x+.196*sign,y,h-pitch*.427,.039,width-.089,pitch*.848,j%2?Charcoal:SteelBlue,Steel);
        g.art(uv(j%3?31:32),x+.218*sign,y,h,width-.144,pitch*.694,direction,ChangwangArt);
        g.box(x+.221*sign,y-width*.5+.056,h-.018,.012,.019,.033,(j+sequence)%5?cyan:brass,Luminous);
    }
    // Short hanging patch leads, with a slack loop below the two plugs.
    constexpr uint32 colours[]={0xe5a52a,0x4498c6,0x63ab96,0xd05b46};
    for(int j=0;j<5;++j){
        const uint32 col=colours[(j+sequence)%4];
        const double u=y+width*(j-2)*.118;
        const double h=z+.081+pitch*(4.5+(j+sequence)%3);
        const double delta=width*(j%2==0?.168:-.143);
        for(int end=0;end<=1;++end)
            g.box(x+sign*.229,u+delta*end,h-2*pitch*end-.017,.04,.034,.036,col,Steel);
        FVector prev(x+sign*.247,u,h);
        for(int k=1;k<=7;++k){
            const double t=k/7.,wave=std::sin(nl::halfTurn*t);
            const FVector point(x+sign*(.247+.027*wave),u+delta*t,h-2*pitch*t-.203*wave);
            g.rod(prev,point,.009,col,Matte,4);
            prev=point;
        }
    }
}
void racks(Geometry& g,const nl::StudyRoom& room){
    const double x=room.b-.333,y=room.center();
    // The preceding labBench has already installed the cabinets and worktop.
    for(int s:{-1,1}){
        patch(g,x,y+s*2.186,.954,.748,1.706,3,room.id+s);
        patch(g,x,y+s*1.441,.954,.718,1.481,3,room.id-s);
        g.box(x,y+s*1.441,2.453,.311,.626,.087,Charcoal,Steel);
        g.box(x-.153,y+s*1.437,2.476,.029,.299,.032,cyan,Luminous);
    }
    g.box(x+.094,y,1.28,.207,2.068,1.13,ink,Steel);
    g.art(uv(room.id%2?11:9),x-.017,y,1.851,1.96,1.006,3,ChangwangScreen);
    g.box(x+.068,y,2.433,.192,1.017,.221,frame);
    g.art(uv(17),x-.032,y,2.544,.86,.211,3,ChangwangArt);
    g.box(x+.126,y,1.006,.083,1.972,.092,Charcoal);
    for(int j=0;j<4;++j){
        const double offset=y+(j-1.5)*.451;
        g.box(x-.034,offset,.958,.293,.399,.167,shell,Steel);
        g.art(uv(31),x-.188,offset,1.051,.353,.096,3,ChangwangArt);
    }
}

void print(Geometry& g,int id,double x,double y,double h,double width,int face,bool light=false){
    const double s=(face<2?1.:-1.);
    const bool along=face%2!=0;
    const double height=width*(id<12?.5:.25);
    g.box(x,y,h-height*.5-.043,along?.072:width+.086,along?width+.086:.072,
          height+.086,frame,Steel);
    g.art(uv(id),x+(along?s*.042:0.),y+(along?0.:s*.042),h,width,height,face,
          light?ChangwangScreen:ChangwangArt);
}
void auditorium(Geometry& g,const nl::StudyRoom& r,double h){
    const double y=r.center();
    // Alternating acoustic slats and narrow downlights enclose the board.
    for(int side:{-1,1}){
        for(int j=0;j<9;++j){
            const double v=y+side*(2.723+j*.151);
            g.box(r.a+.151,v,.058,.128,.104,h-.193,j%3?walnut:0x995937);
            if(j%5==0)g.box(r.a+.217,v,.184,.011,.016,h-.419,brass,Luminous);
        }
        print(g,side<0?7:6,r.b-.147,y+2.079*side,1.719,2.611,3);
        for(int j=0;j<6;++j){
            const double x=r.a+1.128+2.451*j;
            g.box(x,y+side*3.167,h-.252,.294,1.683,.241,walnut);
            g.box(x,y+side*3.167,h-.278,.114,1.458,.027,0xffdfad,Luminous);
        }
        // Repeat the wood fascia at the sides of the rear wall. Keep the
        // centre clear for the shared animated clock and its two hands.
        for(int k=0;k<21;++k){
            const double z=y+side*(.521+.166*k);
            g.box(r.b-.093,z,.041,.041,.128,h-.243,k%3?0x905938:walnut);
        }
    }
    // Offset the title from the centreline so that the projector never
    // obscures it when viewed from the rear of the hall.
    const double title=y+1.508;
    g.box(r.a+.186,title,2.996,.156,2.073,.463,ink);
    g.art(uv(16),r.a+.271,title,3.229,1.834,.41,1,ChangwangArt);
    for(double s:{-.91,.91})g.box(r.a+.15,title+s,3.424,.081,.073,h-3.424,SteelBlue,Steel);
}
void room(Geometry& g,const nl::TeachingPlan& p,const nl::StudyRoom& r){
    const int side=r.side(),dir=side<0?0:2;
    const double y=r.gallery(),x=r.a+.56*r.width(),h=p.building().rise-.176;
    const int topic=nl::changwang::topic(p.level,r.id);
    const bool talk=topic==nl::changwang::lecture;
    const bool weather=topic==nl::changwang::weather;
    const int panel=talk?7:weather?5:topic==nl::changwang::network?6:4;
    // The printed panel and the observation strip face different parts of
    // the room. Both keep clear of the parked sliding leaves and thresholds.
    print(g,panel,x,y-side*.121,1.614,2.398,dir,true);
    print(g,talk?4:weather?10:topic==nl::changwang::network?11:6,
          x,y+side*.124,1.594,2.18,side>0?0:2);
    g.box(x,y+side*.128,2.346,3.111,.075,.544,g.theme.base);
    g.box(x,y+side*.178,2.395,3.02,.039,.442,0x9ab6ba,Steel);
    for(int k=-1;k<=1;++k)g.box(x+k*.76,y+side*.21,2.357,.044,.038,.506,frame);
    g.art(68+156,r.door,y+side*.142,2.78,.87,.217,side>0?0:2,Panel);
    if(weather){
        print(g,15,x,y-side*.13,2.759,2.261,dir,true);
        for(int s:{-1,1})g.box(x+1.378*s,y-side*.136,.973,.039,.048,1.345,cyan,Luminous);
    }
    if(talk)auditorium(g,r,h);
    if(r.laboratory()){
        // A suspended cable ladder follows the line of workstations without
        // cutting across the retracting screen or the ceiling projector.
        for(double s:{-1.,1.}){
            const double v=r.center()+s*3.29;
            for(double k:{-.106,.106})g.box((r.a+r.b)*.5,v+k,h-.34,r.width()-.683,.029,.106,frame,Steel);
            for(double u=r.a+.51;u<r.b-.4;u+=.632)
                g.box(u,v,h-.342,.036,.215,.019,Aluminium,Steel);
            for(int i=-1;i<=1;++i){
                const double u=v+i*.054;
                g.rod({r.a+.329,u,h-.298},{r.b-.351,u,h-.298},.024,
                      i<0?brass:i?SteelBlue:g.theme.accent,Matte,6);
            }
            for(double u=r.a+.65;u<r.b-.23;u+=2.53)
                g.box(u,v,h-.313,.027,.033,.312,Aluminium,Steel);
        }
    }
}
void tower(Geometry& g,double x,double y){
    // A scale model of the mast on the far side of the north wing. Keep
    // the cabin, both overhanging decks and the jointed cover distinctive.
    g.box(x,y,.65,.526,.798,.078,shell);
    for(int i=0;i<5;++i)g.box(x,y-.245-i*.046,.719,.28,.055,.072-.011*i,shell);
    g.box(x,y,.721,.226,.226,.891,0xf4eeda);
    g.box(x+.115,y,.847,.016,.055,.709,ink);
    for(int j=0;j<12;++j)g.box(x+.123,y,.857+.058*j,.008,.061,.006,Aluminium,Steel);
    for(double z:{1.596,1.707,1.831})g.box(x,y,z,.364,.364,.022,Aluminium,Steel);
    g.box(x,y,1.613,.297,.297,.094,shell);
    g.box(x,y,1.728,.276,.276,.111,SteelBlue);
    for(double s:{-1.,1.})for(int j=-2;j<=2;++j){
        g.box(x+.139*s,y+.062*j,1.723,.014,.012,.111,Aluminium,Steel);
        g.box(x+.062*j,y+.139*s,1.723,.012,.014,.111,Aluminium,Steel);
    }
    // Frustum rings approximate the small physical sphere without pole seams.
    for(int i=-6;i<6;++i){
        const double a=i*nl::tau/24.,b=(i+1)*nl::tau/24.;
        g.rod({x,y,1.988+.189*std::sin(a)},{x,y,1.988+.189*std::sin(b)},
              std::max(.002,.189*std::cos(a)),i%3?0xe4e7e7:0xcad5d2,Matte,20,
              std::max(.002,.189*std::cos(b)));
    }
}
void exhibit(Geometry& g,const nl::TeachingPlan& p,int side){
    const auto q=nl::changwang::cabinet;
    const double x=side*q.x,y=q.z;
    const int dir=side<0?1:3;
    shadow(g,x,y,0.,1.067,2.693);
    g.box(x,y,.015,.564,2.018,.149,ink,Steel);
    g.box(x,y,.162,.636,2.135,.431,g.theme.door);
    g.box(x,y,.578,.667,2.168,.074,shell,Steel);
    g.box(x+.269*side,y,.627,.082,2.123,1.64,ink);
    g.box(x,y,2.202,.654,2.149,.123,frame,Steel);
    g.box(x-side*.05,y,2.194,.123,2.027,.02,0xf3d6aa,Luminous);
    for(double s:{-1.,1.}){
        g.box(x,y+s*1.046,.607,.623,.036,1.668,frame,Steel);
        g.box(x-side*.251,y+s*1.041,.664,.025,.049,1.545,brass,Steel);
    }
    if(side<0){
        tower(g,x,y-.496);
        print(g,p.level%2?4:5,x-.188,y+.467,1.524,.916,dir,true);
        for(int k=0;k<7;++k){
            constexpr int readings[]={8,10,14,17,14,13,11};
            const double h=readings[k]*.031;
            g.box(x+.046,y+.139+k*.111,.655,.131,.082,h,k==3?brass:0x4baba8);
        }
    }else{
        patch(g,x,y-.476,.676,.926,1.462,dir,2);
        patch(g,x,y+.476,.676,.926,1.462,dir,3);
    }
    g.box(x-side*.302,y,.654,.012,2.034,1.538,0x9ed3d7,Window);
    g.art(uv(side<0?28:29),x-side*.321,y,.347,1.202,.293,dir,ChangwangArt);
}

void terminal(Geometry& g,int side){
    const auto q=nl::changwang::terminal;
    const double x=side*q.x,y=q.z;
    shadow(g,x,y,.007,.97,1.54);
    g.box(x,y,.013,.552,.896,.114,ink,Steel);
    g.box(x+.067*side,y,.118,.391,.768,.837,g.theme.accent);
    g.box(x-side*.154,y,.182,.032,.658,.718,frame);
    for(int i=0;i<4;++i)g.box(x-side*.172,y,.246+.06*i,.017,.445,.018,shell);
    g.box(x,y,.95,.653,1.02,.075,shell);
    g.box(x+.098*side,y,1.022,.081,.187,.509,Aluminium,Steel);
    print(g,side<0?10:11,x+.015*side,y,1.472,.906,side<0?1:3,true);
    keys(g,x-.192*side,y,1.026);
    g.box(x+.072*side,y+.459,1.021,.137,.084,.075,Charcoal);
    g.box(x+.072*side,y+.459,1.093,.079,.049,.009,cyan,Luminous);
}
void exitDoor(Geometry& g,const nl::TeachingPlan& p){
    const double d=p.innerD(),h=p.building().rise;
    const auto& t=g.theme;
    for(int s:{-1,1}){
        g.box(s*2.469,d+.112,.0,1.49,.223,h,t.wall);
        g.box(s*2.469,d+.009,.001,1.493,.042,.124,t.base);
        for(int j=0;j<9;++j)
            g.box(s*(1.846+.143*j),d-.033,.127,.062,.062,h-.192,j%3?walnut:t.door);
    }
    // The door is aligned with the 3.48 m glass entrance baked into the
    // upper landing. Use a short glazed recess so the reverse view has depth.
    g.box(0.,d+.115,2.856,3.501,.231,h-2.856,t.wall);
    g.box(0.,d+.111,.056,3.445,.025,2.796,0xa0c4d1,Window);
    g.box(0.,d+1.142,-.15,3.446,2.348,.141,t.floor,Flooring);
    g.box(0.,d+2.295,.0,3.49,.048,2.961,0xaac8cf);
    for(int s:{-1,1})g.box(s*1.761,d+1.199,.0,.096,2.258,2.909,t.trim);
    g.box(0.,d+1.172,2.834,3.476,2.24,.12,t.trim);
    for(int j=-7;j<=7;++j)g.box(j*.221,d+1.61,.011,.026,.027,1.055,Aluminium,Steel);
    for(double z:{.184,.898,1.056})g.box(0.,d+1.61,z,3.446,.054,.049,Aluminium,Steel);
    for(int j=-2;j<=2;++j)g.box(j*.85,d+.068,.0,.071,.165,2.861,Charcoal,Steel);
    for(double z:{.045,1.131,2.213,2.791})g.box(0.,d+.076,z,3.49,.174,.063,Charcoal,Steel);
    for(double s:{-1.,1.})g.box(s*.131,d-.076,.816,.041,.085,.654,Aluminium,Steel);
    print(g,27,0.,d-.046,2.511,1.248,2,true);
    g.box(0.,d-.597,.011,3.469,1.136,.016,t.accent,Flooring);
    for(int j=0;j<11;++j)g.box(0.,d-.103-.101*j,.026,3.411,.012,.004,0x57787b,Flooring);
}
void hanging(Geometry& g,double x,double y,double z,double width,int front,int reverse,bool across){
    const auto& t=g.theme;
    const double h=width*.25;
    const int dir=across?0:1;
    for(int s:{-1,1}){
        const double a=x+(across?.404*s*width:0.),b=y+(across?0.:.404*s*width);
        g.box(a,b,z+h*.5,.033,.034,3.56-z-h*.5,Aluminium,Steel);
    }
    g.box(x,y,z-.5*h-.036,across?width+.079:.106,across?.106:width+.079,h+.072,t.base,Steel);
    for(int s:{-1,1})
        g.art(uv(s>0?front:reverse),x+(across?0.:.056*s),y+(across?.056*s:0.),
              z,width,h,dir+(s>0?0:2),ChangwangScreen);
}
void wing(Geometry& g,const nl::TeachingPlan& p){
    const double w=p.innerW(),d=p.innerD(),h=p.building().rise;
    const bool entry=p.level==p.entranceLevel();
    const auto& t=g.theme;
    facade(g,p,-1,-w,w,false,0.);
    g.box(0.,-d-.253,0.,2*w,.052,h,0xb4cdd2);
    facade(g,p,1,-w,p.stairEnd(),true,0.);
    if(entry){
        facade(g,p,1,p.stairEnd(),-3.21,false,0.);
        facade(g,p,1,3.21,w,false,0.);
        exitDoor(g,p);
        for(int s:{-1,1})
            g.box((w+3.21)*.5*s,d+.264,.0,w-3.21,.062,h,0xb4cdd2);
    }else{
        facade(g,p,1,p.stairEnd(),w,false,0.);
        g.box(0.,d+.269,0.,2*w,.065,h,0xb4cdd2);
    }
    for(int side:{-1,1}){
        g.box(side*(w+.113),0.,0.,.226,2.*d,h,t.wall);
        if(side>0)print(g,4,w-.091,0.,1.747,2.827,3,true);
        exhibit(g,p,side);
        terminal(g,side);
        if(entry){
            const double x=2.54*side,y=d*.615;
            g.box(x,y,0.,.385,.384,h,t.wall);
            g.box(x,y,.008,.408,.411,1.081,t.accent);
            g.box(x,y,1.081,.426,.428,.049,brass,Steel);
            g.box(x,y,h-.521,.462,.473,.368,t.base,Steel);
            for(int s:{-1,1})g.art(53,x,y+s*.201,1.832,.33,.496,s>0?0:2);
        }
        // Continuous twin inlays leave the clear path to the cross-corridor
        // visible from the entrance, the corridor and both kiosk positions.
        g.box(side*1.583,d*.51,.005,.066,d-.23,.004,t.accent,Flooring);
        g.box(side*1.656,d*.51,.005,.014,d-.24,.004,brass,Steel);
        for(int j=0;j<8;++j)
            g.box(side*(1.586+.174*j),d*.585,h-.298,.097,d*.83,.119,j%3?t.door:walnut);
        g.box(side*1.421,d*.585,h-.302,.057,d*.823,.028,0xffe6b2,Luminous);
    }
    // A suspended wayfinding board is readable in both directions. The front
    // face is readable when arriving and the reverse on the way to the door.
    hanging(g,0.,2.224,2.876,2.572,14,entry?27:17,true);
    hanging(g,-11.05,.0,2.924,1.902,26,entry?27:30,false);
    hanging(g,11.781,.0,2.924,1.902,26,17,false);
    lift(g,p);
    staircase(g,p);
}
} // namespace changwangMesh
