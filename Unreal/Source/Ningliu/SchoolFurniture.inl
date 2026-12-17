// Seminar suites have one boardroom table. Meeting seats face their partners
// across a central cable trench rather than all facing the blackboard.
void seminarTable(Geometry& g,const nl::TeachingPlan& plan,const nl::StudyDesk& d,int id){
    const auto& t=g.theme;
    const double x=d.middle.x,y=d.middle.z,w=d.width;
    shadow(g,x,y,0.,w+2.6,3.86);
    // Inlaid wood top, a dark central strip and a pair of recessed power bays.
    g.box(x,y,.689,w,1.46,.058,0x885939);
    g.box(x,y,.744,w-.02,1.431,.027,0xb77d50);
    g.box(x,y,.772,w-.469,.141,.015,0x443c30,Steel);
    const int count=d.places/2;
    for(int i=0;i<count;++i){
        const double cx=x+w*((i+.5)/count-.5);
        if(i%2==1)for(double dx:{-.08,.08}){
            g.box(cx+dx,y,.787,.14,.078,.009,0x9c9991,Steel);
            g.box(cx+dx,y,.796,.059,.034,.007,0x272a2d);
        }
        if(i)g.box(cx-w*.5/count,y,.77,.008,1.423,.003,0x96633f);
    }
    for(double dx:{-.401,0.,.401}){
        g.box(x+w*dx,y,.044,.201,.704,.658,0x75543f);
        g.box(x+w*dx,y,.006,.284,.87,.05,Charcoal,Steel);
    }
    if(plan.oufang()&&nl::oufang::topic(plan.level,plan.rooms[d.room].id)==nl::oufang::modelling)
        oufangMesh::surface(g,x,y,.791,.146);
    for(const auto& seat:plan.chairs){
        if(seat.desk!=id)continue;
        const int k=std::abs(seat.slot)-1;
        const double s=seat.slot>0?1.:-1.,u=seat.p.x,v=seat.p.z;
        shadow(g,u,v,.002,.839,.937);
        g.rod({u,v,.096},{u,v,.427},.042,Charcoal,Steel,8);
        for(int n=0;n<5;++n){
            const double a=nl::tau*n/5.;
            const FVector end(u+.232*std::sin(a),v+.232*std::cos(a),.073);
            g.rod({u,v,.116},end,.017,Aluminium,Steel,6);
            g.rod(end-FVector(0,0,.061),end,.035,Charcoal,Matte,6,-1,true);
        }
        g.box(u,v,.399,.477,.445,.082,t.chair);
        g.box(u,v+s*.213,.452,.417,.053,.467,Charcoal);
        g.box(u,v+s*.228,.699,.49,.076,.301,t.chair);
        g.box(u,v+s*.268,.771,.355,.015,.058,SteelBlue);
        for(double edge:{-.26,.26}){
            g.box(u+edge,v,.403,.033,.055,.238,Aluminium,Steel);
            g.box(u+edge,v,.632,.049,.315,.031,Charcoal);
        }
        const double lap=y+s*.331;
        if((k+(s>0?1:0))%3==1){
            g.box(u,lap,.777,.415,.294,.021,0x67717a,Steel);
            g.paper(261,u,lap+.033*s,.799,.318,.175,White,s>0?nl::tau*.25:-nl::tau*.25);
            g.box(u,lap-s*.14,.792,.415,.015,.259,0x263439,Steel);
            if(plan.changwang())g.art(changwangMesh::uv(11),u,lap-s*.126,.927,.382,.219,s>0?0:2,ChangwangScreen);
            else if(plan.oufang())g.art(oufangMesh::uv(9),u,lap-s*.126,.927,.382,.219,s>0?0:2,OufangScreen);
            else g.art((k%2==0?8:9),u,lap-s*.126,.927,.382,.219,s>0?0:2,Panel);
            g.box(u,lap-s*.151,.901,.057,.005,.047,0xbdc8cb,Steel);
        }else{
            g.paper(k%2?263:262,u,lap+.126*s,.779,.251,.31,White,s*nl::tau*.25+.091*std::cos(k));
            g.rod({u+.18,lap,.794},{u+.198,lap+.184*s,.794},.006,0x1c4366);
        }
        if(k%2==0){
            double q=u-s*.292;
            g.rod({q,lap,.775},{q,lap,.912},.036,0xb2cdca,Matte,9,.042,true);
            g.rod({q,lap,.912},{q,lap,.917},.033,0x65412a,Matte,9,.033,true);
            g.box(q+.052,lap,.809,.055,.021,.07,0x96b9bd);
        }
    }
}
void studyLamp(Geometry& g,double x,double y,double z,double width,int i){
    // Low reading divider and a double-shade desk lamp with warm diffusers.
    g.box(x-.271,y,z+.759,.042,width-.011,.305,0x41695f);
    g.box(x-.271,y,z+1.054,.051,width,.034,0xb19358,Steel);
    const double side=i%2==0?1.:-1.,u=x-.164,v=y+side*width*.374;
    g.rod({u,v,z+.765},{u,v,z+.796},.096,0x80714d,Steel,9,-1,true);
    g.rod({u,v,z+.793},{u,v,z+1.187},.019,0xb89d6a,Steel,7);
    g.rod({u,v,z+1.18},{u,v-side*.132,z+1.213},.017,0xb89d6a,Steel,7);
    g.box(u,v-.132*side,z+1.176,.19,.369,.081,0x29584d);
    g.box(u,v-.132*side,z+1.159,.145,.304,.017,0xffe5a1,Luminous);
    g.box(u,v-.132*side,z+1.251,.114,.301,.021,0x457362);
}
void readingShelf(Geometry& g,const nl::StudyRoom& r,double x,double mid,double w,int side){
    // Alternating books pull forward out of the backing map, so spines and
    // shadows remain visible when walking along the shelves.
    for(int row=0;row<3;++row){
        for(int part=-1;part<=1;++part){
            const double left=mid+(part-.5)*w/3.+.071;
            for(int k=0;k<7;++k){
                const int seed=r.id*11+row*35+k*11+part*8;
                const double py=left+(k+.58)*(w/3.-.15)/7.;
                const double h=.19+(seed%6)*.018;
                const double z=.209+row*.658;
                const uint32 covers[]={0x274050,0x456052,0x8f5439,0xac914f,0x9c6749,0x305573};
                if(seed%4==3)continue;
                for(int p=0;p<2;++p){
                    double top=z+(p==1?.313:0.),u=x+side*(.253+.011*(seed%4));
                    g.box(u,py,top,.108,.078,h,covers[(seed+p)%6]);
                    g.box(u+side*.055,py,top+.041,.011,.065,.04,0xe4d8b6);
                    g.box(u+side*.055,py,top+h*.749,.015,.05,.011,0xe9daa6);
                }
            }
        }
    }
}
void labBench(Geometry& g,const nl::TeachingPlan& p,const nl::StudyRoom& r){
    const auto& t=g.theme;
    const double y=r.center(),x=r.b-.333,w=r.depth()*.658;
    g.box(x,y,.081,.472,w,.811,0x61737a);
    g.box(x,y,.009,.423,w*.94,.081,Charcoal);
    g.box(x,y,.89,.519,w+.046,.062,0xc3cabf);
    const int count=int(std::round(w/.598));
    for(int j=0;j<count;j++){
        const double u=y+w*((j+.5)/count-.5);
        g.box(x-.243,u,.152,.027,w/count-.019,.694,t.trim);
        g.box(x-.275,u,.712,.044,.159,.027,Charcoal,Steel);
    }
    if(p.changwang()){changwangMesh::racks(g,r);return;}
    if(p.oufang()){
        oufangMesh::lab(g,x,y,w,nl::oufang::optical(p.level,r.id));
        return;
    }
    if(r.kind==nl::RoomUse::Computer){
        // Patch cabinets, switch stack and status lights.
        for(double s:{-1.,1.}){
            const double u=y+.241*s*w;
            g.box(x,u,.951,.44,.649,1.406,0x293b43);
            for(int j=0;j<9;++j){
                double h=.999+j*.144;
                g.box(x-.229,u,h,.05,.589,.12,0x475361);
                g.art(264,x-.26,u,h+.059,.475,.113,3,Letter,0x3c4752);
                g.box(x-.262,u-.242,h+.037,.009,.028,.042,(j%4==1?0xf3af59:0x4fdea6),Luminous);
            }
            for(double k:{-.299,.299})g.box(x-.255,u+k,.991,.062,.034,1.334,Charcoal,Steel);
        }
        g.art(68+169,r.b-.107,y,1.733,.854,.219,3);
        return;
    }
    // Meteorological demonstration bench: a louvred instrument shelter,
    // funnel gauge, display module and laminated weather chart.
    const double q=y+w*.285;
    for(double a:{-.183,.183})for(double c:{-.242,.242})g.box(x+a,q+c,.953,.036,.036,.736,0xeee8da);
    g.box(x,q,1.208,.419,.524,.039,0xcbd5d9);
    g.box(x,q,1.665,.506,.611,.056,0xf1eedf);
    g.box(x,q,1.717,.452,.554,.036,0xc7d9e1);
    for(int k=0;k<8;++k){
        double u=1.263+k*.051;
        g.box(x,q,u,.449,.541,.026,k%2?0xd3dfe2:0xe6e5df);
    }
    double gauge=y-.286*w;
    g.rod({x,gauge,.952},{x,gauge,1.407},.102,Aluminium,Steel,16);
    g.rod({x,gauge,1.407},{x,gauge,1.529},.095,0xbacbce,Steel,16,.181,true);
    g.rod({x,gauge,1.529},{x,gauge,1.538},.162,0x445b6a,Matte,16,-1,true);
    g.box(x,y,.953,.23,.41,.238,0xe9e4d4);
    g.art(8,x-.117,y,1.076,.301,.163,3,Panel);
    g.box(r.b-.119,y,1.64,.076,1.087,1.086,SteelBlue);
    g.art(266+(p.level%2),r.b-.161,y,2.182,1.038,1.042,3,Letter);
}
