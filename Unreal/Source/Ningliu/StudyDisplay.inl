// One static mesh section for all course prints on the active floor.
// Layout is shared with tools/study_atlas.py, with inset edges for mipmaps.
namespace studyMesh {
UVRect print(int id){
    const int w=id<8?1024:512,h=id<8?320:id<16?256:128;
    const int slot=id%8,x=(slot%(2048/w))*w;
    const int y=(id<8?0:id<16?1280:1792)+slot/(2048/w)*h;
    constexpr double rim=3.5;
    return {(x+rim)/2048.,(y+rim)/2048.,(x+w-rim)/2048.,(y+h-rim)/2048.};
}
int lesson(const nl::TeachingPlan& plan,const nl::StudyRoom& room){
    const int page=subject(plan,room);
    // Two different lessons per projector subject, including the extra
    // classrooms in Mingde's north wing. The auditorium hosts a radar talk.
    const bool next=room.kind==nl::RoomUse::Forum||((plan.level+plan.site/2+(room.id-1)/4)&1);
    return page+(next?4:0);
}
void plate(Geometry& g,int site,double p,double q,double b){
    constexpr uint32 brass=0xe5b86c;
    // All of the front joinery stays behind the existing lectern footprint.
    g.box(p+.302,q,b+.306,.029,.984,.371,0x473b33);
    g.box(p+.319,q,b+.337,.013,.935,.309,brass,Steel);
    if(site==nl::changwangSite)g.art(changwangMesh::uv(14),p+.329,q,b+.491,.898,.242,1,ChangwangArt);
    else if(site==nl::oufangSite){
        auto label=oufangMesh::uv(6);
        label.r=label.l+(label.r-label.l)*.783; // exclude the 2F lobby suffix
        g.art(label,p+.329,q,b+.491,.803,.249,1,OufangArt);
    }
    else g.art(print(16+site),p+.329,q,b+.491,.898,.242,1,StudyArt);
    for(double side:{-1.,1.}){
        g.box(p+.289,q+side*.492,b+.111,.067,.052,.831,g.theme.desk);
        g.box(p+.325,q+side*.492,b+.131,.01,.014,.791,brass,Steel);
    }
    for(int j=0;j<3;++j)
        g.box(p+.299,q,b+.722+j*.057,.022,.922,.024,j==1?brass:g.theme.desk);
    g.box(p+.327,q,b+.916,.03,1.126,.029,brass,Steel);
    // Metal cable cover and a row of vents on the rear of the monitor.
    g.box(p+.249,q,b+1.071,.018,.113,.141,SteelBlue,Steel);
    for(double s:{-1.,1.})for(int j=0;j<3;++j)
        g.box(p+.246,q+.141*s,b+1.126+j*.028,.011,.109,.009,0x809299);
}
void wall(Geometry& g,int course,double x,double y,int sign,double w){
    const double h=.5*w,z=1.665;
    const auto& t=g.theme;
    g.box(x,y+sign*.093,z-h*.5-.044,w+.086,.039,h+.088,t.base);
    g.box(x,y+sign*.119,z-h*.5-.024,w+.047,.019,h+.048,t.accent2,Steel);
    g.art(print(8+course),x,y+sign*.133,z,w,h,sign>0?0:2,StudyArt);
    for(double side:{-1.,1.})
        g.box(x+side*w*.483,y+sign*.139,z+h*.5-.006,.034,.014,.029,Aluminium,Steel);
}
void panels(Geometry& g,const nl::TeachingPlan& p,const nl::StudyRoom& r){
    if(p.elective())return; // Both sides of these partitions use the lab atlas.
    const int id=lesson(p,r);
    if(r.kind==nl::RoomUse::Forum){
        for(int side:{-1,1}){
            const double y=r.center()+side*5.49;
            g.box(r.a+.15,y,1.854,.07,1.713,.902,g.theme.base);
            g.art(print(8+(side<0?0:4)),r.a+.19,y,2.305,1.621,.811,1,StudyArt);
        }
        return;
    }
    if(r.kind==nl::RoomUse::Lounge)return;
    // Keep the inner strip below the transom and between both door jambs.
    const double middle=r.a+r.width()*.565;
    wall(g,id,middle,r.gallery(),r.side(),std::min(2.26,r.width()*.225));
    if(r.kind==nl::RoomUse::Reading){
        const double w=std::min(r.depth()*.51,2.51);
        g.box(r.b-.091,r.center(),2.41,.037,w+.16,.689,g.theme.accent);
        g.art(print(16+p.site),r.b-.116,r.center(),2.753,w,.25*w,3,StudyArt);
    }
}
void chalk(Geometry& g,const nl::TeachingPlan& p,const nl::StudyRoom& r,double w,double z,double h){
    const double mid=r.center(),x=r.a+.252;
    const double width=std::min(w-.196,(h-.051)*3.36);
    const double height=std::min(h-.051,width/3.08);
    if(p.changwang())changwangMesh::chalk(g,p,r,w,z,h);
    else if(p.oufang())g.art(oufangMesh::uv(nl::oufang::maths(p.level,r.id)?5:4),x,mid,z+h*.5,
                        w-.18,std::min(h-.044,(w-.18)*.25),1,OufangArt);
    else g.art(print(lesson(p,r)),x,mid,z+h*.5,width,height,1,StudyArt);
    // Retaining clips, magnetic markers and chalk sit behind the retracting
    // screen. The sliding weight passes in front of them at x = a + .3065.
    for(double side:{-1.,1.}){
        g.box(x+.006,mid+side*(w*.5-.091),z+.068,.012,.017,h-.136,g.theme.accent2,Steel);
        g.rod({x+.004,mid+side*(w*.5-.14),z+.137},{x+.022,mid+side*(w*.5-.14),z+.137},
            .036,side>0?0xcb6150:0xe1bb67,Matte,8,-1.,true);
    }
    for(int j=0;j<3;++j)g.box(x+.026,mid+.41+j*.087,z-.009,.02,.066,.015,
        j==0?0xf2b981:j==1?0x99d2ea:0xeee5bd);
}
void electronics(Geometry& g,double x,double y,double w){
    // A two-channel demonstration scope between the existing server racks.
    const double a=x-.162;
    const double span=std::min(.738,.482*w-.721);
    if(span<.496)return;
    g.box(x+.022,y,.952,.368,span,.432,0xeee9d7);
    g.box(a-.013,y,.982,.029,span-.033,.369,SteelBlue,Steel);
    for(int i=0;i<2;++i){
        const double z=1.096+i*.148;
        g.art(print(22+i),a-.031,y-.064,z,span-.201,.128,3,StudyArt);
        const auto knob=FVector(a-.023,y+span*.5-.092,z);
        g.rod(knob,knob-FVector(.049,0.,0.),.045,0x263942,Steel,8,-1.,true);
        g.box(a-.075,knob.Y,z-.003,.009,.035,.006,0xede1bd);
    }
    for(int i=0;i<5;++i)
        g.box(a-.033,y+(i-2)*.049-.055,.993,.015,.032,.021,i==0?0xf89c4c:0x78cdb2,Luminous);
    // Leads run over the top to two coloured binding posts on the case.
    for(int j:{-1,1}){
        const uint32 col=j>0?0xd34c3b:0x313f4a;
        const double u=y+j*span*.298;
        const FVector p1(x-.11,u,1.406),p2(x+.024,u+.058*j,1.499),p3(x+.156,u,1.399);
        g.rod({p1.X,u,1.381},p1,.019,col,Matte,6,-1,true);
        g.rod(p1,p2,.008,col,Matte,5);g.rod(p2,p3,.008,col,Matte,5);
        g.rod({p3.X,u,1.381},p3,.019,col,Matte,6,-1,true);
    }
}
void radar(Geometry& g,double x,double y,double w){
    // A parabolic reflector and feed horn fit between the rain collector
    // and the readout. The full rim lies within the existing worktop.
    y-=w*.143;
    const double size=std::min(.211,w*.143-.224);
    if(size<.101)return;
    g.rod({x+.047,y,.952},{x+.047,y,1.026},.137,Charcoal,Steel,10,.107,true);
    g.rod({x+.101,y,1.022},{x+.101,y,1.338},.029,Aluminium,Steel,7);
    const FVector axis(-.76,0.,.65),centre(x+.031,y,1.412);
    const FVector u(.65,0.,.76),v(0.,1.,0.);
    const auto tip=centre+axis*(size*.885);
    g.rod({x+.101,y,1.309},centre-axis*.011,.038,SteelBlue,Steel,6);
    auto rim=[&](double t){return (u*std::sin(t)+v*std::cos(t))*size;};
    for(int k=0;k<12;++k){
        const auto a=rim(k*nl::tau/12.),b=rim((k+1)*nl::tau/12.);
        const auto inner=centre+axis*(size*.111),outer=centre+axis*(size*.384);
        g.face(inner+b*.54,inner+a*.54,centre,centre,0xbac9ce,Steel);
        g.face(inner+b*.54,outer+b,outer+a,inner+a*.54,k%2?0xf2eee4:0xe1e5dc);
        if(k%4==0)g.rod(outer+a,tip,.005,Charcoal,Steel,4);
    }
    g.rod(tip,tip+axis*.036,.024,0xcc733e,Matte,7,.017,true);
}
void instruments(Geometry& g,const nl::StudyRoom& r){
    if(r.kind==nl::RoomUse::Computer)electronics(g,r.b-.333,r.center(),r.depth()*.658);
    else radar(g,r.b-.333,r.center(),r.depth()*.658);
}
} // namespace studyMesh
