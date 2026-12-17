// Architecture in metres. The inner faces, door openings, stair geometry
// and the collision plan use the same limits. No full-building mesh swap
// is required when the student changes rooms.
void handrail(Geometry& g,double x,double y0,double y1,double h0,double h1,uint32 top){
    const int n=std::max(2,int(std::ceil(std::abs(y1-y0)/.445)));
    for(int j=0;j<=n;++j){
        double f=double(j)/n,y=nl::mix(y0,y1,f),h=nl::mix(h0,h1,f);
        g.rod({x,y,h-.059},{x,y,h+.911},j%3?.014:.024,Aluminium,Steel,6);
    }
    for(double delta:{.167,.62,.927}){
        g.rod({x,y0,h0+delta},{x,y1,h1+delta},delta>.9?.045:.016,delta>.9?top:Aluminium,delta>.9?Matte:Steel,9,-1,true);
    }
}
void staircase(Geometry& g,const nl::TeachingPlan& p){
    const auto& b=p.building();const auto& t=g.theme;
    const double rise=b.rise,m=p.divider(),w=nl::TeachingPlan::stairWidth*.5;
    const double land=p.landing(),y0=p.start,depth=p.innerD()-land,run=land-y0;
    const int count=11;
    const double pitch=run/count,dh=rise*.5/count;
    // Include the flight below as well: from the landing above, one sees the
    // return flight and the corridor one level down through the same opening.
    const int current=p.between<0?p.level:p.between;
    for(int f=std::max(0,current-1);f<=std::min(b.levels-1,current+2);++f){
        const double z=(f-p.level)*rise;
        const double height=rise-.18;
        if(f!=p.level){
            g.box(m,(y0-p.hall)*.5,z-.18,w*2.,y0+p.hall,.18,t.floor,Flooring);
            g.box(m,-p.hall,z,w*2.,.145,height,t.wall);
            g.box(m,-p.hall+.079,z,2.,.035,2.36,0x757e81,Steel);
            g.box(m,-p.hall+.101,z,.029,.016,2.36,0x31353a);
            g.box(m-w-.11,(p.innerD()-p.hall)*.5,z,.22,p.innerD()+p.hall,rise,t.wall);
            g.box(m+w,(p.innerD()+y0)*.5,z,.17,p.innerD()-y0,rise,t.wall);
            g.box(m,p.innerD()+.09,z,2*w,.18,rise,t.wall);
            g.box(m+w+.13,(y0-p.hall)*.5,z,.22,y0+p.hall,rise,t.trim);
        }
        // A floor marker can be read in either direction on the stairwell.
        g.art(52+int(b.displayLevel(f))-1,m-w+.019,.12,z+1.52,.65,.975,1);
        if(f==b.levels-1||f==0){
            const double x=m+(f==0?.5:-.5)*w;
            for(double a:{-.43,0.,.43})g.box(x+w*a,y0+.04,z,.041,.072,.988,SteelBlue,Steel);
            g.box(x,y0+.04,z+.24,w-.095,.075,.53,t.trim);
            g.box(x,y0+.04,z+.949,w-.085,.094,.069,t.door);
            g.art(68+(f?151:150),x,y0-.013,z+.51,.89,.221,2);
        }
        if(f>=b.levels-1)continue;
        const double half=z+.5*rise;
        g.box(m,land+depth*.5,half-.193,2.*w,depth,.193,t.floor,Flooring);
        g.box(m,land+depth*.5,half,.011,depth,.003,t.tile);
        g.box(m,land+.077,half,2.*w,.064,.006,t.accent2);
        for(double s:{-1.,1.}){
            double x=m+s*w*.5;
            const double first=z+(s>0?rise:0.);
            for(int j=0;j<count;j++){
                const double y=y0+pitch*(j+.5);
                const double h=first-s*dh*(j+.5);
                g.box(x,y,h-dh-.118,w-.022,pitch+.001,dh+.118,t.trim);
                g.box(x,y,h-.028,w-.019,pitch+.022,.03,t.floor,Flooring);
                g.box(x,y+s*(pitch*.5-.032),h+.003,w-.043,.034,.005,t.base);
            }
            handrail(g,m+s*.064,y0,land,first,half,t.door);
            handrail(g,m+s*(w-.178),y0,land,first,half,t.door);
            handrail(g,m+s*(w-.178),land,land+depth-.19,half,half,t.door);
        }
        g.box(m,land,z+rise*.5+.39,.148,.138,.11,t.accent2);
        g.box(m,land+depth*.5,half+rise-.46,1.26,.216,.054,0xffefce,Luminous);
        g.art(60+(f+p.site)%8,m-w+.011,land+.66,half+1.51,.771,1.15,1);
    }
}
void lift(Geometry& g,const nl::TeachingPlan& p){
    const double x=p.divider(),y=-p.hall+.101;
    g.box(x,y,0.,2.41,.117,2.618,Charcoal,Steel);
    for(double s:{-1.,1.}){
        g.box(x+.475*s,y+.076,.044,.938,.038,2.312,0xb8c2c1,Steel);
        g.box(x+.925*s,y+.099,.039,.036,.018,2.307,Aluminium,Steel);
        g.box(x+1.071*s,y+.066,.013,.187,.133,2.4,0x697a80,Steel);
    }
    g.box(x,y+.161,.001,2.363,.193,.023,0xa4adaf,Steel);
    g.box(x,y+.137,2.394,1.074,.034,.196,0x24343b);
    g.art(68+139,x,y+.166,2.49,.753,.189,0,Panel);
    g.box(x+1.424,y+.063,.88,.206,.064,.618,SteelBlue,Steel);
    for(double h:{1.026,1.176}){
        g.rod({x+1.424,y+.078,h},{x+1.424,y+.116,h},.055,0x86eddb,Luminous,12,-1,true);
        g.rod({x+1.424,y+.116,h},{x+1.424,y+.121,h},.041,Charcoal,Steel,12,-1,true);
    }
    g.art(52+p.shownLevel()-1,x+1.424,y+.099,1.37,.141,.216,0,Panel);
    g.art(52+p.shownLevel()-1,x-1.743,y-.008,1.57,.794,1.191,0);
    g.art(68+138,x+1.65,y-.005,2.057,.864,.216,0);
}
void passage(Geometry& g,const nl::TeachingPlan& p,const nl::StudyRoom& r,double x,double width,bool rear){
    const double y=r.gallery(),sign=r.side(),top=p.building().rise-.172;
    const int direction=sign>0?2:0;const auto& t=g.theme;
    for(double s:{-1.,1.}){
        g.box(x+s*width*.5,y,0.,.09,.217,2.487,t.door);
        g.box(x+s*(width*.5+.041),y-.104*sign,0.,.029,.024,2.484,t.base);
    }
    g.box(x,y,2.234,width,.174,.09,t.door);
    g.box(x,y,2.312,width,.029,.179,0x9bb4bc,Window);
    g.box(x,y,2.314,.056,.143,.179,t.door);
    g.box(x,y,2.486,width+.08,.202,.079,t.door);
    g.box(x,y,2.561,width,.144,top-2.56,t.wall);
    g.box(x,y,.002,width,.205,.011,t.base,Flooring);
    g.box(x,y-.103*sign,2.618,1.316,.083,.401,t.accent);
    const int signId=68+(p.shownLevel()-1)*16+r.id-1;
    g.art(signId,x,y-.149*sign,2.817,1.268,.337,direction,Panel);
    // The sliding leaf is parked against the room wall. The actual aperture
    // remains clear from either side even at the narrow end of a corridor.
    double dx=rear?-1.:1.,c=x+dx*(width*.5+.464);
    g.box(c,y+.167*sign,.04,.823,.073,2.185,t.door);
    g.box(c,y+.21*sign,.91,.49,.023,.935,t.base);
    g.box(c,y+.225*sign,.943,.441,.021,.861,0x93a9a3,Steel);
    g.box(c-.339*dx,y+.239*sign,.846,.036,.064,.503,Aluminium,Steel);
    g.box(c,y+.162*sign,2.223,2.03,.121,.054,t.base);
    g.art(68+(rear?143:142),c,y+.218*sign,2.027,.59,.152,sign<0?2:0);
    g.box(c,y-.102*sign,1.472,.915,.067,.286,t.base);
    if(p.changwang())changwangMesh::label(g,p,r,c,y-.145*sign,1.615,direction);
    else if(p.oufang())oufangMesh::chart(g,nl::oufang::topic(p.level,r.id),c,y-.145*sign,1.615,.856,direction);
    else g.art(68+int(r.kind)+128,c,y-.139*sign,1.615,.872,.239,direction);
    for(double h:{.98,1.133}){
        g.box(c,y-.085*sign,h,.109,.033,.092,0xf5f3e8);
        g.box(c,y-.106*sign,h+.009,.061,.021,.053,Aluminium);
    }
}
void notice(Geometry& g,double x,double y,int direction,int panel,double width=2.01,double z=1.51){
    const auto& t=g.theme;
    const double depth=width*.5,sign=direction==0?1.:-1.;
    g.box(x,y,z-depth*.5-.04,width+.091,.077,depth+.08,t.base);
    g.box(x,y+sign*.046,z-depth*.5-.025,width+.04,.025,depth+.05,t.accent2);
    g.art(panel,x,y+sign*.064,z,width,depth,direction);
}
void panels(Geometry& g,const nl::TeachingPlan& p,const nl::StudyRoom& r){
    studyMesh::panels(g,p,r);
    if(r.kind==nl::RoomUse::Lounge||r.kind==nl::RoomUse::Forum)return;
    const int s=r.side(),dir=s>0?2:0;
    passage(g,p,r,r.door,1.608,false);
    if(r.width()>13.55)passage(g,p,r,r.b-1.418,1.464,true);
    if(p.changwang()){changwangMesh::room(g,p,r);return;}
    const double y=r.gallery()-s*.117;
    if(r.width()>=9.){
        const double mid=r.a+r.width()*.565;
        const int index=(r.id+p.site+p.level)%3;
        if(p.oufang()){
            const bool maths=nl::oufang::maths(p.level,r.id);
            oufangMesh::chart(g,maths?11:10,mid,y,1.569,2.19,dir);
            oufangMesh::chart(g,maths?27:r.laboratory()?23:24,mid,r.gallery()+s*.136,1.582,1.817,s>0?0:2);
        }else if(!index)notice(g,mid,y,dir,24+p.site,2.17);
        else if(index==1)studyMesh::wall(g,(studyMesh::lesson(p,r)+4)%8,mid,r.gallery(),-s,2.42);
        else for(int j=-1;j<=1;++j){
            double x=mid+j*.855;
            g.box(x,y,.975,.727,.042,1.128,g.theme.base);
            g.art(36+(r.id*5+j+p.site*3+p.level)%16,x,y-s*.028,1.535,.689,1.059,dir);
        }
        if(!p.oufang()&&!r.laboratory()&&r.kind!=nl::RoomUse::Reading){
            g.art(60+(p.level+r.id)%8,r.b-.098,r.center()+.657,1.773,.722,1.083,3);
            g.art(36+(p.site+r.id)%16,r.b-.098,r.center()-.657,1.773,.722,1.083,3);
        }
        const double y1=r.gallery()+s*.122;
        g.box(mid,y1,2.336,3.212,.095,.573,g.theme.base);
        g.box(mid,y1+.051*s,2.381,3.109,.017,.469,0xa4bfc5,Steel);
        for(int i=-1;i<=1;i++)g.box(mid+i*.79,y1+s*.072,2.36,.037,.038,.505,g.theme.door);
        g.art(68+156,r.door,y1+.014*s,2.812,.87,.217,s>0?0:2,Panel);
    }
}

// A bay can face north/south or, for Wende, east. Full-height glazing at
// entrances uses the same meter grid as the reachable threshold.
namespace mingdeMesh {UVRect uv(int i);}
void entrance(Geometry& g,const nl::TeachingPlan& p,bool outside,bool north=false){
    const auto& b=p.building();const auto& t=g.theme;
    const double w=b.auditorium()?2.49:b.east?3.22:5.91;
    // Distance from TeachingSite::threshold to the glazing in terrain.bin,
    // or to the matching door centre for the two locally built portals.
    static constexpr double skins[nl::teachingCount]={1.491,.026,.026,.304,.456,.472};
    const double x=north?nl::mingde::doorX:b.axis;
    const double d=north?(outside?-21.21+skins[p.site]:nl::mingde::court+.073):
        outside?(b.east?b.width:b.depth)*.5+skins[p.site]:(b.east?p.innerW():p.innerD())+.073;
    const double h=std::min(3.17,b.rise-.494);
    const int direction=outside?(b.east?1:0):(b.east?3:2);
    auto rect=[&](double u,double v,double z,double width,double depth,double height,uint32 c,Finish mat=Matte){
        if(b.east)g.box(d+v,u,z,depth,width,height,c,mat);
        else g.box(u,d+v,z,width,depth,height,c,mat);
    };
    auto sign=[&](auto id,double u,double v,double z,double width,double height,Finish mat){
        if(b.east)g.art(id,d+v,u,z,width,height,direction,mat);
        else g.art(id,u,d+v,z,width,height,direction,mat);
    };
    const int count=w>4.?6:4;
    const bool replace=outside&&(p.site==3||p.site==5);
    if(!outside||replace){
        if(!outside)rect(x,0,h,w,.205,b.rise-h,t.wall);
        rect(x,0,0.,w,.036,h,replace?0x2b4148:0x99b6b6,replace?Steel:Window);
        for(int i=0;i<=count;i++)rect(x+w*(double(i)/count-.5),0.,0.,.073,.147,h,Charcoal,Steel);
        for(double z:{.063,.947,2.302,h-.067})rect(x,0.,z,w,.114,.066,Charcoal,Steel);
        rect(x,0.,1.11,w,.093,.074,t.accent);
        for(double s:{-1.,1.})rect(x+s*.111,(outside?1:-1)*.086,.75,.038,.097,.694,Aluminium,Steel);
    }
    if(outside){
        if(replace){
            rect(x,-.078,-.044,w+.063,.104,h+.04,0x263847);
            rect(x,-.036,h-.02,w+.52,1.461,.164,t.base);
            rect(x,.542,h-.043,w+.33,.097,.036,0xffdf9e,Luminous);
            rect(x,.13,-.032,w+.65,1.359,.054,t.tile,Flooring);
            rect(x,1.065,-.036,w+.86,1.448,.038,0xaaa39a,Flooring);
            rect(x,2.511,-.036,w+.86,1.428,.038,0x9c978f,Flooring);
            for(int i:{-1,1})rect(x+(w*.5+.109)*i,-.154,-.053,.226,.56,h+.054,0x595756);
        }
        // One inset sign spans the centre pair of doors. Its case seats on
        // the glazing and projects past the metal transom on the older wings.
        const auto uv=tile(18+p.site);
        const double midU=.5*(uv.l+uv.r),midV=.5*(uv.t+uv.b),gap=3.5/4096.;
        // At Yifu the landing is only 36 cm from the glass. Both the header
        // and the decals need to fit a narrower field of view at the door.
        const bool close=p.site==4;
        const double width=close?1.70:1.93,height=width*.24,bottom=2.425-height*.5-.022;
        rect(x,.065,bottom,width+.044,.14,height+.044,Charcoal);
        if(p.mingde())sign(mingdeMesh::uv(north?0:1),x,.139,2.425,width,height,MingdeArt);
        else sign(UVRect{uv.l,uv.t,uv.r,midV-gap},x,.139,2.425,width,height,Panel);
        rect(x,.112,bottom-.017,width*.85,.031,.018,0xffdf9e,Luminous);

        // At eye level the header is out of frame in first person. Apply
        // one decal to each leaf, clear of the centre stile and pull handles.
        const double pane=(replace?.018:0.)+.003;
        const double z=close?1.572:1.666,sw=close?.136:.215,sh=close?.066:.102;
        const double right=(b.east?-1.:1.)*(close?.127:.165);
        sign(UVRect{uv.l,midV+gap,midU-gap,uv.b},x-right,pane,z,sw,sh,Panel);
        sign(UVRect{midU+gap,midV+gap,uv.r,uv.b},x+right,pane,z,sw,sh,Panel);
        return;
    }
    rect(x,-.22,.009,w*.83,1.167,.017,t.accent);
    for(int j=-16;j<=16;++j)rect(x+w*.023*j,-.61,.025,.031,.187,.004,t.trim);
    rect(x,-.107,2.398,1.04,.111,.31,Charcoal,Steel);
    if(north)sign(mingdeMesh::uv(7),x,-.168,2.552,.991,.265,MingdeArt);
    else sign(68+156,x,-.168,2.552,.991,.265,Panel);
    sign(68+144+p.site,x,-.071,2.95,1.33,.323,Letter);
}
void facade(Geometry& g,const nl::TeachingPlan& p,int side,double a,double b,bool stair=false,double plane=0.){
    const auto& t=g.theme;const auto& building=p.building();
    const int count=std::max(1,int(std::round((b-a)/(building.auditorium()?3.5:3.238))));
    const double w=(b-a)/count,y=plane==0.?p.innerD()*side:plane,h=building.rise;
    if(w<=0.)return;
    const int direction=side>0?2:0;
    const bool lecture=building.auditorium();
    for(int j=0;j<count;++j){
        const double x=a+w*(j+.5);
        // Take the highest tread of the bay as the bottom of its window.
        const double z=stair?(p.level==0?2.28:.39):lecture?nl::TeachingPlan::tier(p.rooms[0],x+w*.5)+1.25:.816;
        const double top=lecture?h-1.14:h-.695;
        const double width=w-.407;
        if(w<1.39||top-z<.41){
            g.box(x,y+side*.114,0.,w,.222,h,t.wall);
            continue;
        }
        g.box(x,y+side*.114,0,w,.222,z,lecture?t.door:t.wall);
        g.box(x,y+side*.114,top,w,.222,h-top,t.wall);
        for(double k:{-.5,.5}){
            g.box(x+k*(w-.201),y+side*.114,z,.204,.225,top-z,t.wall);
            g.box(x+k*width,y+side*.064,z,.067,.116,top-z,Charcoal,Steel);
        }
        g.box(x,y+side*.094,z+.025,width,.019,top-z-.048,0xa2bfd2,Window);
        g.box(x,y+side*.005,z-.037,width+.164,.339,.072,0xdbd8c9,Flooring);
        for(double up:{z+.029,top-.487,top-.061})
            g.box(x,y+side*.075,up,width,.109,.058,Charcoal,Steel);
        for(double dx:{-.171,.171})g.box(x+width*dx,y+side*.076,z,.053,.11,top-z,Charcoal,Steel);
        g.box(x,y+side*.017,z+.092,width,.071,.061,Charcoal,Steel);
        g.box(x+width*.132,y-side*.014,(top+z)*.5-.254,.04,.078,.191,0xe9ede1,Steel);
        if(!stair){
            g.box(x,y-.061*side,top-.09,width+.316,.12,.104,t.trim);
            // Stacked pleats and thin, partly lowered blinds keep daylight in.
            const double blind=std::min((top-z)*.48,.237+.127*((j+p.level+side+2)%4));
            g.art(265,x,y-side*.027,top-blind*.5-.032,width,blind,direction,Letter,0xe5e0d7);
            for(int k=0;k<5;++k){
                const double dx=width*.5+.085-.062*k;
                g.box(x+dx,y-side*(k%2?.12:.165),z-.108,.077,.079,top-z+.076,
                      k%2?tone(t.accent,.82):t.accent);
            }
        }
    }
}
#include "MingdeScene.inl"
#include "OufangScene.inl"
void lobby(Geometry& g,const nl::TeachingPlan& p){
    if(p.changwang()){changwangMesh::wing(g,p);return;}
    if(p.oufang()){oufangMesh::wing(g,p);return;}
    const auto& b=p.building();const auto& t=g.theme;
    const double h=b.rise-.17,w=p.innerW(),d=p.innerD();
    if(b.auditorium()){
        facade(g,p,1,-w,b.axis-1.245);
        facade(g,p,1,b.axis+1.245,w);
        facade(g,p,-1,-w,w);
        entrance(g,p,false);
        for(double sign:{-1.,1.}){
            g.box(sign*(w+.117),0,0,.234,d*2.,b.rise,t.door);
            for(int i=0;i<7;i++){
                const double y=(i-3)*1.833;
                g.art(264,sign*(w-.013),y,4.746,1.596,3.467,sign>0?3:1,Letter,0xba8f69);
            }
        }
        g.art(30+p.site,w-.046,0.,4.743,4.26,2.13,3);
        g.box(w-.063,0.,6.101, .164,2.,.46,t.accent);
        g.art(68+144+p.site,w-.149,0.,6.325,1.74,.424,3,Panel);
        return;
    }
    g.box(-w-.11,0.,0.,.224,d*2.,b.rise,t.wall);
    const bool front=b.east&&!p.level;
    if(front){
        for(double side:{-1.,1.})g.box(w+.11,side*(d+1.61)*.5,0.,.224,d-1.61,b.rise,t.wall);
        entrance(g,p,false);
    }else{
        g.box(w+.11,0.,0.,.224,d*2.,b.rise,t.wall);
        g.box(w-.037,0.,.037,.077,3.22,2.96,t.trim);
        g.art(12+p.site,w-.086,.0,1.734,2.48,1.24,3);
        g.art(68+138,w-.091,.0,.769,1.19,.298,3);
        planter(g,w-.357,-1.198,0.,.807);
    }
    if(p.mingde())mingdeMesh::wing(g,p);else facade(g,p,-1,-w,w);
    facade(g,p,1,-w,p.stairEnd(),true);
    if(!p.level&&!b.east){
        facade(g,p,1,p.stairEnd(),b.axis-2.955);
        facade(g,p,1,b.axis+2.955,w);
        entrance(g,p,false);
    }else facade(g,p,1,p.stairEnd(),w);
    // The lift lobby opens at the west end. Slabs are cut to the walking
    // volume, so there is always headroom at the turn on either flight.
    lift(g,p);staircase(g,p);
    if(!b.east){
        const double x=b.axis,y=d*.608;
        for(double side:{-1.,1.}){
            if(!p.level){
                const double cx=x+2.54*side,cy=d*.615;
                g.box(cx,cy,0.,.395,.395,h,t.wall);
                g.box(cx,cy,0.,.463,.461,1.07,t.trim);
                g.box(cx,cy,0.,.479,.477,.125,t.base);
                g.box(cx,cy,1.067,.481,.48,.049,t.accent2);
                g.box(cx,cy,h-.201,.544,.56,.201,t.base);
                g.art(52+p.shownLevel()-1,cx,cy+.203,1.734,.336,.515,0);
            }
            planter(g,x+side*2.886,d-.494,0.,.888);
            const double u=x+side*3.081;
            g.box(u,y,1.,.114,2.854,1.403,t.base);
            g.art((side<0?12:24)+p.site,u-side*.062,y,1.701,2.761,1.331,side<0?1:3);
            g.art(68+(side<0?155:154),u-side*.063,y,2.653,1.22,.313,side<0?1:3);
        }
        for(double k:{-1.,1.}){
            g.box(x+k*1.071,2.042,h-.578,.022,.022,.581,Aluminium,Steel);
            g.box(x+k*2.132,d*.5,.004,.049,d-.166,.004,t.accent);
        }
        g.box(x,2.042,h-.932,2.51,.103,.553,Charcoal,Steel);
        g.art(68+144+p.site,x,2.099,h-.661,1.99,.481,0,Panel);
        g.art(p.level?68+138:68+156,x,1.982,h-.661,1.99,.481,2,Panel);
    }
    const int signs=std::max(1,int(std::round(w/10.)));
    for(int j=0;j<signs;++j){
        const double x=p.stairEnd()+2.*(w-p.stairWidth*.5)*(j+.32)/signs;
        g.box(x,0.,h-.754,.109,1.79,.439,t.accent);
        for(double side:{-1.,1.}){
            g.box(x,side*.688,h-.331,.022,.023,.349,Aluminium,Steel);
            if(p.mingde()&&!j)g.art(mingdeMesh::uv(side>0?11:10),x+side*.064,0.,h-.541,1.558,.389,side>0?1:3,MingdeArt);
            else g.art(68+(side>0?138:b.east?156:158),x+side*.064,0.,h-.541,1.558,.389,side>0?1:3,Panel);
        }
    }
}

void architecture(Geometry& g,const nl::TeachingPlan& p){
    const auto& t=g.theme;
    const auto& b=p.building();
    const double w=p.innerW(),d=p.innerD(),h=b.rise-.176;
    auto slab=[&](double l,double r,double n,double s){
        g.box((l+r)*.5,(n+s)*.5,-.17,r-l,s-n,.17,t.floor,Flooring);
        g.box((l+r)*.5,(n+s)*.5,h,r-l,s-n,.176,0xf4f2e7);
        // Inlaid grout rather than a tiled texture swimming at door thresholds.
        const double unit=b.auditorium()?1.2:.91;
        for(double u=std::ceil(l/unit)*unit;u<r;u+=unit){
            g.box(u,(n+s)*.5,.0,.009,s-n,.003,t.tile,Flooring,false);
            g.box(u,(n+s)*.5,h-.009,.014,s-n,.01,0xc8c8c2,Matte,false);
        }
        for(double u=std::ceil(n/unit)*unit;u<s;u+=unit){
            g.box((l+r)*.5,u,.0,r-l,.008,.0027,t.tile,Flooring,false);
            g.box((l+r)*.5,u,h-.008,r-l,.011,.009,0xc8c8c2,Matte,false);
        }
    };
    if(b.auditorium())slab(-w,w,-d,d);
    else{
        slab(-w,p.stairEnd(),-d,p.start);
        slab(p.stairEnd(),w,-d,d);
        if(p.level==0)g.box(p.divider(),(p.start+d)*.5,-.174,p.stairWidth,d-p.start,.174,t.floor,Flooring);
        if(p.level==b.levels-1)g.box(p.divider(),(p.start+d)*.5,h,p.stairWidth,d-p.start,.175,t.wall);
        // Long terrazzo border in the main gallery.
        for(double side:{-1.,1.}){
            const double l=side>0?p.stairEnd():-w;
            g.box((l+w)*.5,side*1.259,.004,w-l,.091,.005,t.accent,Flooring);
            g.box((l+w)*.5,side*1.166,.004,w-l,.019,.005,t.accent2,Flooring);
            g.box((l+w)*.5,side*1.275,h-.122,w-l,.366,.121,t.trim);
            g.box((l+w)*.5,side*1.124,h-.089,w-l,.038,.039,0xffdeaf,Luminous);
        }
    }
    for(const auto& wall:p.walls){
        const double x=wall.center.x,y=wall.center.z,width=wall.half.x*2.,depth=wall.half.z*2.;
        g.box(x,y,.001,width,depth,h,t.wall);
        g.box(x,y,0.,width+.015,depth+.015,1.012,t.trim);
        g.box(x,y,1.012,width+.022,depth+.022,.035,t.base);
        g.box(x,y,.004,width+.025,depth+.025,.131,t.base);
        if(depth<.2)g.box(x,y,h-.274,width,depth+.08,.277,t.trim);
    }
    lobby(g,p);
    for(const auto& r:p.rooms){
        panels(g,p,r);board(g,p,r);
        if(b.auditorium()){
            for(int j=0;j<6;++j){
                const double x=r.a+2.28+3.74*j;
                g.box(x,0.,h-.484,.362,2.*d,.484,t.door);
                for(int k=-6;k<=6;k+=2)
                    g.box(x,k,h-.52,.341,1.511,.042,0xfde6b6,Luminous);
            }
        }else if(r.width()>7.64){
            for(double x:{r.a+.296,r.b-.315}){
                g.box(x,r.center(),h-.191,.382,r.depth(),.191,t.trim);
            }
            if(r.kind!=nl::RoomUse::Reading&&!r.laboratory()){
                g.box(r.b-.145,r.center(),1.583,.118,.493,.486,Charcoal);
                g.art(260,r.b-.213,r.center(),1.827,.456,.452,3);
            }
        }
        if(r.kind==nl::RoomUse::Weather){
            // A small weather-instrument stand with three anemometer cups.
            const double x=r.b-.403,y=r.outer()-r.side()*.405;
            shadow(g,x,y,0.,.75,.75);
            g.rod({x,y,0.},{x,y,.091},.245,SteelBlue,Steel,12,-1.,true);
            g.rod({x,y,.09},{x,y,1.891},.037,Aluminium,Steel);
            for(int k=0;k<3;++k){
                double ang=k*nl::tau/3.;
                const FVector u(std::sin(ang),std::cos(ang),0.);
                const auto tip=FVector(x,y,1.795)+u*.244;
                g.rod({x,y,1.795},tip,.014,Charcoal);
                g.rod(tip,tip+FVector(-u.Y,u.X,0.)*.087,.014,Charcoal,Matte,8,.075,true);
            }
            for(int k=0;k<6;++k)g.rod({x,y,1.+k*.059},{x,y,1.032+k*.059},.132,0xf5f3ec,Matte,10,.079,true);
        }
    }
    for(int j=0;j<int(p.desks.size());++j)desk(g,p,p.desks[j],j);
}
struct Bulb {nl::V p;double h;double brightness;int room;};
void equipment(Geometry& g,const nl::TeachingPlan& p,TArray<Bulb>& bulbs){
    const double w=p.innerW(),h=p.building().rise-.176;
    const auto& t=g.theme;
    bulbs.Reset();
    auto lamp=[&](double x,double y,double z,double width,int room,bool on){
        g.box(x,y,z,width,.287,.088,0x9a9b96,Steel);
        g.box(x,y,z-.024,width-.081,.239,.025,on?0xfffae8:0x919997,on?Luminous:Matte);
        if(z<h-.13)for(double s:{-1.,1.})g.box(x+s*width*.366,y,z+.088,.019,.019,h-z-.085,Aluminium,Steel);
        if(on)bulbs.Add({{x,y},z-.239,room>=0?1.:.72,room});
    };
    if(!p.building().auditorium()){
        if(p.mingde())mingdeMesh::lighting(p,lamp);
        if(p.oufang()&&p.level==p.entranceLevel())oufangMesh::lighting(h,lamp);
        for(double x=-w+1.56;x<w-.315;x+=3.38)lamp(x,0.,h-.108,1.582,-1,true);
        if(!p.building().east)for(double y:{3.406,p.innerD()-1.488})lamp(p.building().axis,y,h-.12,1.591,-1,true);
    }
    for(int i=0;i<int(p.rooms.size());++i){
        const auto& r=p.rooms[i];const auto& state=p.state(i);
        bool lecture=r.kind==nl::RoomUse::Forum;
        double z=h-(lecture?.728:.211);
        int n=std::max(1,int(std::round(r.width()/(lecture?3.89:3.69)))),m=lecture?3:r.width()<7.?1:2;
        for(int c=0;c<n;++c)for(int v=0;v<m;++v){
            double x=r.a+(c+.53)*r.width()/n;
            double y=r.n+(v+.5)*r.depth()/m;
            lamp(x,y,z,lecture?2.492:1.371,i,!state.dim);
        }
        if(r.hasScreen()){
            const auto pod=r.lectern();const bool on=state.slide>=0;
            g.box(pod.x+.127,pod.z-.357,1.032+(lecture?.135:0.),.149,.109,.036,on?0x75deac:t.base,on?Luminous:Matte);
            if(on)bulbs.Add({{r.a+1.138,r.center()},lecture?2.74:1.96,.52,i});
        }
    }
}
void devices(Geometry& g,const nl::TeachingPlan& p,double time,int moving,double open,int image){
    for(int i=0;i<int(p.rooms.size());++i){
        const auto& r=p.rooms[i];const auto& state=p.state(i);
        const bool lecture=r.kind==nl::RoomUse::Forum;
        const bool target=moving==i;
        const int slide=target?image:state.slide;
        const double amount=target?open:1.;
        if(slide>=0&&amount>.002&&r.hasScreen()){
            const double w=.83*(lecture?8.77:std::min(5.17,r.depth()-.84));
            const double top=lecture?4.66:std::min(p.building().rise-.514,2.806);
            const double height=std::min(lecture?3.618:2.027,w*.513);
            g.box(r.a+.348,r.center(),top-height*amount,.053,w+.024,height*amount,Charcoal);
            if(p.changwang())g.art(changwangMesh::uv(slide),r.a+.381,r.center(),top-height*.5,w-.038,
                                   height,1,ChangwangScreen,White,amount);
            else if(p.oufang())g.art(oufangMesh::uv(slide),r.a+.381,r.center(),top-height*.5,w-.038,
                                height,1,OufangScreen,White,amount);
            else g.art(4+slide,r.a+.381,r.center(),top-height*.5,w-.038,height,1,Panel,White,amount);
            g.box(r.a+.353,r.center(),top-height*amount-.038,.093,w+.058,.04,Aluminium,Steel);
            const double x=r.a+(lecture?6.65:3.77);
            g.rod({x-.221,r.center()+.114,top+.119},{x-.227,r.center()+.114,top+.119},.032,0xcdedff,Luminous,10,-1,true);
        }
        if(!lecture&&r.width()>7.64&&r.kind!=nl::RoomUse::Reading&&!r.laboratory()){
            const double x=r.b-.22,y=r.center(),z=1.827;
            for(int j=0;j<2;++j){
                const double angle=time*nl::tau/(j?60.:720.),l=j?.177:.106;
                g.rod({x,y,z},{x,y+l*std::sin(angle),z+l*std::cos(angle)},j?.005:.009,Charcoal,Matte,5);
            }
        }
    }
}
