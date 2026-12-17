// Furniture shares the plan's exact desk, chair, aisle and platform positions.
void shadow(Geometry& g,double x,double y,double z,double w,double d){
    const double l=x-w*.5,r=x+w*.5,n=y-d*.5,s=y+d*.5;
    g.face({l,n,z+.009},{r,n,z+.009},{r,s,z+.009},{l,s,z+.009},0x100e16,Shade);
}
void planter(Geometry& g,double x,double y,double h,double k=1.){
    shadow(g,x,y,h,1.05*k,1.05*k);
    g.rod({x,y,h},{x,y,h+.437*k},.169*k,0xe6dfd1,Matte,12,.233*k,true);
    g.rod({x,y,h+.41*k},{x,y,h+.45*k},.243*k,0xad9779,Matte,12);
    g.rod({x,y,h+.445*k},{x,y,h+.46*k},.209*k,0x3c301f,Matte,12,-1.,true);
    for(int j=0;j<17;++j){
        const double a=j*2.39,length=(.25+.115*std::sin(j*13.2))*k;
        const FVector d(std::sin(a),std::cos(a),0.),l(d.Y*.069*k,-d.X*.069*k,0.);
        const FVector start(x,y,h+.438*k),tip=start+d*length+FVector(0,0,k*(.34+.038*j));
        const auto mid=(start+tip)*.5+FVector(0,0,.128*k);
        g.face(start,mid-l,tip,mid+l,j%3==0?0x688342:j%3==1?0x325437:0x447053);
        g.rod(start,mid,.005*k,0x546c2e,Matte,4);
    }
}
#include "ChangwangScene.inl"
#include "OufangDisplays.inl"
#include "SchoolFurniture.inl"
void desk(Geometry& g,const nl::TeachingPlan& plan,const nl::StudyDesk& b,int i){
    const auto& room=plan.rooms[b.room];const auto& t=g.theme;
    if(room.kind==nl::RoomUse::Seminar){seminarTable(g,plan,b,i);return;}
    const double x=b.middle.x,y=b.middle.z,z=b.top,w=b.width;
    const bool pc=room.laboratory(),lecture=room.kind==nl::RoomUse::Forum,reading=room.kind==nl::RoomUse::Reading;
    const uint32 top=reading?0xb48759:pc?0xd2d4c8:t.desk;
    shadow(g,x+.21,y,z,1.89,w+.45);
    g.box(x,y,z+.703,.606,w,.057,top);
    g.box(x,y,z+.679,.583,w-.032,.025,t.base);
    g.box(x-.238,y,z+.42,.035,w-.101,.254,pc?0x495e69:lecture?t.door:t.trim);
    if(reading)studyLamp(g,x,y,z,w,i);
    const bool optics=plan.oufang()&&nl::oufang::optical(plan.level,room.id);
    if(optics)oufangMesh::experiment(g,b,plan.level,room.id);
    if(!pc){
        g.box(x,y,z+.513,.469,w-.108,.028,tone(top,.76));
        if(i%6==2)g.box(x+.012,y-.162,z+.541,.221,.326,.035,0x34628b);
    }
    for(double sign:{-1.,1.}){
        const double y0=y+sign*(w*.5-.094);
        g.box(x,y0,z+.032,.095,.074,.651,Charcoal,Steel);
        g.box(x,y0,z+.023,.545,.078,.046,SteelBlue,Steel);
        for(double dx:{-.214,.214})g.box(x+dx,y0,z+.004,.085,.091,.042,0x353134);
        g.box(x,y0,z+.635,.53,.057,.054,SteelBlue,Steel);
    }
    for(int j=0;j<b.places;++j){
        const int index=i*43+j*17+plan.level;
        const double p=y+(j-(b.places-1)*.5)*w/b.places;
        const double seat=std::min(.49,w/b.places-.055),sx=x+.592;
        g.box(sx,p,z+.423,.416,seat,.053,lecture?0x78362d:t.chair);
        g.box(sx+.205,p,z+.615,.058,seat,.291,t.chair);
        g.box(sx+.208,p,z+.855,.061,seat,.055,lecture?t.accent2:t.chair);
        g.box(sx+.207,p,z+.59,.053,seat-.092,.052,tone(t.chair,.74));
        if(lecture){
            g.box(sx,p,z+.052,.093,.099,.374,Charcoal,Steel);
            g.box(sx,p,z+.008,.25,.255,.047,Charcoal,Steel);
            g.box(sx+.247,p,z+.675,.012,.133,.064,t.desk);
        }else for(double k:{-.178,.178}){
            g.box(sx+.171,p+k,z+.046,.029,.03,.726,0x707576,Steel);
            g.box(sx-.166,p+k,z+.026,.031,.03,.401,0x707576,Steel);
            g.box(sx,p+k,z+.015,.372,.043,.037,Charcoal,Steel);
        }
        if(optics)continue;
        if(pc&&plan.changwang()){changwangMesh::station(g,b,j,index);continue;}
        if(pc){
            g.box(x-.135,p,z+.765,.166,.24,.028,Charcoal);
            g.box(x-.173,p,z+.788,.043,.068,.221,Charcoal,Steel);
            g.box(x-.152,p,z+.909,.057,.544,.332,0x1f252b);
            if(index%13!=4){
                if(plan.oufang())g.art(oufangMesh::uv(9),x-.1215,p,z+1.083,.51,.28,1,OufangScreen);
                else g.art(room.kind==nl::RoomUse::Computer?9:8,x-.1215,p,z+1.083,.51,.28,1,Panel);
                g.box(x-.121,p-.211,z+.922,.006,.015,.009,0x61efcf,Luminous);
            }
            g.box(x+.145,p+.032,z+.762,.147,.359,.021,Charcoal);
            g.paper(261,x+.145,p+.032,z+.786,.345,.139);
            g.box(x+.143,p-.207,z+.763,.092,.053,.032,0x363d42);
            if(index%3)g.box(x-.025,p-.212,z+.075,.343,.117,.428,0x41454a);
        }else {
            if(index%3==0||reading){
                g.paper(262+(index%2),x+.044,p,z+.765,.243,.282,White,.082*std::sin(index*1.4));
                g.rod({x-.07,p-.168,z+.782},{x+.106,p-.15,z+.782},.009,0x244361,Matte,5);
            }else if(index%7==4){
                const uint32 binder[]={0x64888b,0xaf6853,0x395677};
                for(int k=0;k<3;++k){
                    g.box(x+.015,p+k*.014,z+.765+k*.037,.27,.194,.032,0xefe5d1);
                    g.box(x+.015,p+k*.014,z+.797+k*.037,.284,.208,.005,binder[(index+k)%3]);
                }
            }else if(index%11==3){
                g.rod({x-.08,p,z+.763},{x-.08,p,z+.955},.037,0x62a8ac,Matte,9,.035,true);
                g.rod({x-.08,p,z+.955},{x-.08,p,z+.984},.026,Charcoal,Steel,8,-1,true);
            }
        }
    }
}
int subject(const nl::TeachingPlan& plan,const nl::StudyRoom& room){
    if(room.kind==nl::RoomUse::Weather||room.kind==nl::RoomUse::Forum)return 0;
    if(room.kind==nl::RoomUse::Computer)return 1;
    return (plan.site+plan.level+room.id-1)%4;
}
#include "StudyDisplay.inl"
void board(Geometry& g,const nl::TeachingPlan& plan,const nl::StudyRoom& r){
    const auto& t=g.theme;const double a=r.a,mid=r.center(),h=plan.building().rise-.194;
    const bool lecture=r.kind==nl::RoomUse::Forum;
    if(r.kind==nl::RoomUse::Lounge){
        const double x=(r.a+r.b)*.5,y=mid+r.side()*1.26;
        shadow(g,x,y,0.,r.width()*.79,1.45);
        g.box(x,y,0.,r.width()*.68,.76,.446,t.accent);
        g.box(x,y+r.side()*.32,.435,r.width()*.68,.141,.525,t.accent);
        for(double sign:{-1.,1.})g.box(x+sign*r.width()*.31,y,.412,.139,.74,.21,t.desk);
        if(plan.oufang())g.art(oufangMesh::uv(19),x,plan.innerD()-.19,1.71,1.57,.785,2,OufangArt);
        else g.art(30+plan.site,x,(plan.innerD()-.19)*r.side(),1.71,2.44,1.22,r.side()>0?2:0);
        return;
    }
    if(r.kind==nl::RoomUse::Reading){
        for(int j:{0,1}){
            const double x=j?r.b-.39:r.a+.44;
            const double w=r.depth()*.775;
            g.box(x,mid,.038,.5,w,2.235,t.door);
            readingShelf(g,r,x,mid,w,j?-1:1);
            for(int n=-1;n<=1;++n){
                double y=mid+w*n/3.;
                g.art(10+(n+j+3)%2,x+(j?-.253:.253),y,1.194,w/3.-.065,1.97,j?3:1);
            }
            for(int k=0;k<4;++k)g.box(x,mid,.158+.658*k,.56,w,.053,t.desk);
            for(int k=0;k<4;++k)g.box(x,mid-w*.5+w*k/3.,.142,.548,.055,2.11,t.desk);
        }
        g.art(68+141,a+.115,mid,2.67,1.28,.32,1);
        return;
    }
    if(r.laboratory()){
        labBench(g,plan,r);
        if(!plan.elective())studyMesh::instruments(g,r);
    }
    const double width=lecture?8.77:std::min(5.17,r.depth()-.84);
    if(lecture){
        for(int column=-24;column<=24;column++)
            g.box(a+.052,mid+column*.27,0.,.123,.224,h,column%3?t.door:0x955d3b);
        g.box(a+1.16,mid,.009,2.11,10.7,.121,Wood);
        g.box(a+2.193,mid,.011,.055,10.71,.125,t.base);
        g.art(68+157,a+.134,mid,5.62,4.9,1.13,1);
    }
    const double z=lecture?.92:.894;
    const double height=lecture?2.68:1.393;
    g.box(a+.163,mid,z-.071,.10,width+.14,height+.128,Charcoal);
    g.box(a+.226,mid,z,.038,width,height,0x23433a);
    studyMesh::chalk(g,plan,r,width,z,height);
    for(double sign:{-1.,1.}){
        g.box(a+.248,mid+width*.487*sign,z,.025,.022,height,Aluminium,Steel);
        g.box(a+.21,mid,z+(sign>0?height:-.048),.131,width+.09,.051,Aluminium,Steel);
    }
    // Leave a clear vertical track for the bottom rail of the screen.
    g.box(a+.229,mid,z-.061,.142,width+.173,.052,0x91836e);
    g.box(a+.263,mid-.796,z-.009,.071,.147,.036,0x895d42);
    g.box(a+.282,mid+.69,z-.009,.029,.091,.018,0xf4f2ce);
    const double mount=lecture?4.66:std::min(h-.32,2.806);
    g.box(a+.36,mid,mount,.144,width*.84,.125,0xf4f4e9);
    for(double s:{-1.,1.})g.box(a+.36,mid+s*width*.398,mount+.103,.097,.066,h-mount-.09,SteelBlue,Steel);
    // Projector body, ceiling bracket, lens and tiny status light.
    const double px=a+(lecture?6.65:3.77);
    g.box(px,mid,mount+.16,.064,.065,h-mount-.08,Aluminium,Steel);
    g.box(px,mid,mount+.032,.35,.45,.163,0xe4e3df);
    g.rod({px-.17,mid+.114,mount+.119},{px-.221,mid+.114,mount+.119},.044,Charcoal,Steel,10,-1,true);
    g.box(px+.182,mid-.164,mount+.094,.012,.027,.024,0x7cd6bb,Luminous);
    // Teacher's station. Paper notes, monitor, keyboard, gooseneck microphone.
    auto podium=r.lectern();const double p=podium.x,q=podium.z,b=lecture?.135:0.;
    shadow(g,p,q,b,1.26,1.91);
    g.box(p,q,b,.684,1.16,.097,t.base);
    g.box(p,q,b+.092,.56,1.051,.89,t.door);
    g.box(p+.281,q,b+.189,.023,.91,.618,t.accent);
    studyMesh::plate(g,plan.site,p,q,b);
    g.box(p,q,b+.949,.724,1.217,.078,t.desk);
    g.box(p+.072,q,b+1.027,.225,.47,.045,0x31393b);
    g.paper(261,p+.072,q,b+1.074,.453,.219,White,nl::halfTurn);
    g.box(p+.216,q,b+1.071,.052,.445,.231,Charcoal);
    if(plan.changwang())g.art(changwangMesh::uv(10),p+.186,q,b+1.19,.41,.21,3,ChangwangScreen);
    else if(plan.oufang())g.art(oufangMesh::uv(nl::oufang::maths(plan.level,r.id)?9:8),p+.186,q,b+1.19,.41,.21,3,OufangScreen);
    else g.art(8,p+.186,q,b+1.19,.41,.21,3,Panel);
    g.rod({p+.15,q+.411,b+1.03},{p+.07,q+.396,b+1.39},.011,Charcoal);
    g.rod({p+.07,q+.396,b+1.39},{p-.044,q+.396,b+1.48},.022,0x232833);
    g.paper(262,p-.083,q-.387,b+1.032,.226,.298);
    // Acoustic speaker cabinets and cable conduit.
    for(int side:{-1,1}){
        const double py=mid+side*(width*.5-.227);
        g.box(a+.196,py,mount-.27,.221,.3,.456,0x30363b);
        g.art(264,a+.31,py,mount-.043,.26,.4,1,Letter,0x51555a);
    }
    if(lecture){
        for(int j=0;j<10;++j){
            const double x=a+3.77+1.82*j;
            g.box((x+r.b)*.5,0.,.178*j,r.b-x,r.depth(),.178,j%2?0xab7851:0xb4825b,Matte,false);
            g.box(x+.036,0.,.178*(j+1),.073,r.depth(),.008,0xe4b875);
            for(double side:{-2.27,2.27})g.box(x-.008,side,.178*j+.069,.027,.194,.038,0xffba6e,Luminous);
        }
    }
}
