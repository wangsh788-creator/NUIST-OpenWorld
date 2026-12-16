// Access furniture shares the simulation's metre coordinates, collision
// openings and materials. Repeated sections use hardware instancing.
namespace {
struct FAccessGeometry {
    TArray<float> V,N,T;
    TArray<uint8> C;
    TArray<uint32> I;
    void Face(FVector a,FVector b,FVector c,FVector d,uint32 color){
        const FVector normal=FVector::CrossProduct(b-a,c-a).GetSafeNormal();
        const uint32 base=C.Num()/4;
        int corner=0;
        const float w=float((a-b).Size()*.65),h=float((b-c).Size()*.65);
        for(const auto& p:{a,b,c,d}){
            V.Append({float(p.X),float(p.Y),float(p.Z)});
            N.Append({float(normal.X),float(normal.Y),float(normal.Z)});
            T.Add(corner==1||corner==2?w:0.f);T.Add(corner>1?h:0.f);++corner;
            C.Append({uint8(color>>16),uint8(color>>8),uint8(color),uint8(255)});
        }
        I.Append({base,base+1,base+2,base,base+2,base+3});
    }
    void Box(double x,double y,double z,double w,double h,double d,uint32 color,double tilt=0.){
        const double cs=std::cos(tilt),sn=std::sin(tilt);
        FVector lo[4],hi[4];
        for(int j=0;j<4;++j){
            const double X=(j==1||j==2?.5:-.5)*w,Z=z+(j>1?.5:-.5)*d;
            lo[j]=FVector(x+cs*X+sn*h*.5,y+sn*X-cs*h*.5,Z);
            hi[j]=FVector(x+cs*X-sn*h*.5,y+sn*X+cs*h*.5,Z);
        }
        Face(lo[0],lo[1],lo[2],lo[3],color);
        Face(hi[3],hi[2],hi[1],hi[0],color);
        for(int j=0;j<4;++j){int k=(j+1)%4;Face(lo[j],hi[j],hi[k],lo[k],color);}
    }
    void Band(double x,double z,double h0,double h1,double r0,double d0,double r1,double d1,uint32 color,int sides=16){
        const auto arc=[&](double i,double h,double r,double d){
            const auto a=i*nl::tau/sides;
            return FVector(x+r*std::sin(a),h,z-d*std::cos(a));
        };
        for(int j=0;j<sides;++j)
            Face(arc(j,h0,r0,d0),arc(j,h1,r1,d1),arc(j+1,h1,r1,d1),arc(j+1,h0,r0,d0),color);
    }
    UStaticMesh* Finish(FNLScene& scene,UMaterialInterface* mat)const{
        return MakeMesh(scene,{V.GetData(),N.GetData(),T.GetData(),C.GetData(),I.GetData(),C.Num()/4,I.Num(),false},mat);
    }
};
UStaticMeshComponent* AttachAccess(FNLScene& scene,UStaticMesh* mesh,USceneComponent* parent,
                                   const FTransform& transform,UMaterialInterface* mat=nullptr,bool shadow=true){
    auto* c=NewObject<UStaticMeshComponent>(scene.Host);
    SetupComponent(c,parent);
    c->SetStaticMesh(mesh);c->SetRelativeTransform(transform);
    if(mat)c->SetMaterial(0,mat);
    c->SetCastShadow(shadow);c->SetCullDistance(23000.f);
    c->RegisterComponent();
    return c;
}
UInstancedStaticMeshComponent* RepeatAccess(FNLScene& scene,const FAccessGeometry& model,const TCHAR* kind,const TArray<FTransform>& transforms,int cutoff){
    if(transforms.Num()==0)return nullptr;
    auto* mat=scene.Material(kind);
    auto* c=NewObject<UInstancedStaticMeshComponent>(scene.Host);
    SetupComponent(c,scene.Host->GetRootComponent());c->SetStaticMesh(model.Finish(scene,mat));c->SetMaterial(0,mat);
    c->SetCullDistances(int(cutoff*.91),cutoff);c->SetCastShadow(true);
    c->AddInstances(transforms,false,false,false);
    c->RegisterComponent();return c;
}
void AccessFence(FNLScene& scene,const nl::City& city){
    // Masonry plinth and granite cap, blue-green pickets, gate-side inlays.
    FAccessGeometry base,panel,pier,terminal,foundation;
    // Only extend the foot into water or earth. Tunnel caps are .45 m
    // thick and should have smooth ceilings throughout the clearance.
    base.Box(0,.039,0,3.003,.598,.263,0xe2ebf4);
    foundation.Box(0,-.821,0,3.003,1.122,.263,0xe2ebf4);
    base.Box(0,.10,0,3.004,.054,.283,0xbdc9dc);
    panel.Box(0,.33,0,3.005,.034,.284,0x505c61);
    panel.Box(0,.383,0,3.008,.075,.31,0xc1bdb0);
    for(double h:{.54,1.61,1.836})panel.Box(0,h,0,3.01,.062,.08,0x234449);
    panel.Box(0,1.884,0,3.01,.038,.102,0x416364);
    for(int j=-8;j<=8;++j){
        const double x=j*(3./18.);
        panel.Box(x,1.139,0,.033,1.43,.034,0x25454b);
        if(j%3==0){
            panel.Box(x,1.729,0,.069,.078,.065,0xb69759);
            panel.Box(x,.601,0,.06,.047,.059,0x446661);
        }
    }
    pier.Box(0,.7395,0,.308,1.999,.313,0xbeb9aa);
    pier.Box(0,1.781,0,.342,.12,.342,0xd3cfc0);
    pier.Box(0,1.879,0,.318,.081,.316,0x455d64);
    pier.Box(0,1.951,0,.4,.083,.402,0xe2d9c7);
    pier.Box(0,.27,0,.37,.312,.37,0x848889);
    pier.Box(0,.447,0,.36,.043,.36,0xcecabd);
    for(int side:{-1,1}){
        pier.Box(0,1.095,side*.158,.197,1.105,.012,0x80837e);
        pier.Box(0,1.091,side*.166,.164,1.073,.009,0xa6a59e);
        pier.Box(0,1.518,side*.175,.072,.072,.013,0xffcd77);
    }
    terminal.Box(0,1.02,0,.352,1.987,.348,0xd2c5b3);
    terminal.Box(0,1.786,0,.38,.044,.381,0x7b6b56);
    terminal.Box(0,1.948,0,.451,.14,.444,0xe0d6c4);
    terminal.Box(0,1.13,0,.364,1.14,.361,0x224453);
    terminal.Box(0,1.61,0,.373,.044,.372,0xe4bf78);
    TArray<FTransform> sections,piers,ends,footings;
    for(const auto& f:city.fences){
        const auto axis=f.b-f.a;
        const double length=axis.len();
        const FRotator rot(0.,FMath::RadiansToDegrees(std::atan2(axis.z,axis.x)),0.);
        const int count=FMath::Max(1,FMath::RoundToInt(length/3.1));
        for(int j=0;j<count;++j){
            const auto p=f.a+axis*((j+.5)/count);
            sections.Emplace(rot,scene.World(p,0.),FVector(1.,length/(3.*count),1.));
            bool slab=false;
            for(const nl::Cut& cut:city.cuts)if(cut.contains(p,-2.)){slab=true;break;}
            if(!slab)footings.Add(sections.Last());
            if(j>0||!f.start)piers.Emplace(rot,scene.World(f.a+axis*(double(j)/count),0.));
        }
        if(f.start)ends.Emplace(rot,scene.World(f.a,0.));
        if(f.end)ends.Emplace(rot,scene.World(f.b,0.));
    }
    scene.Rails.Add(RepeatAccess(scene,base,TEXT("slabs"),sections,66000));
    scene.Rails.Add(RepeatAccess(scene,foundation,TEXT("slabs"),footings,52000));
    scene.Rails.Add(RepeatAccess(scene,panel,TEXT("solid"),sections,39000));
    scene.Rails.Add(RepeatAccess(scene,pier,TEXT("solid"),piers,54000));
    scene.Rails.Add(RepeatAccess(scene,terminal,TEXT("solid"),ends,58000));
}

void AccessTurnstiles(FNLScene& scene,const nl::City& city){
    FAccessGeometry cases,arrows,frame,glass,rim,signal;
    constexpr uint32 ink=0x132a38,chrome=0xc9d8d9;
    for(int side:{-1,1}){
        const double x=1.287*side;
        cases.Box(x,.088,0,.74,.176,1.738,0x334a59);
        cases.Box(x,.544,0,.685,.798,1.684,0xa5b6bc);
        cases.Box(x,.936,0,.747,.186,1.749,ink);
        cases.Box(x,1.039,0,.754,.068,1.781,chrome);
        cases.Box(x,1.082,0,.70,.036,1.732,0x193442);
        for(int k:{-1,1}){
            cases.Box(x+.343*k,.727,0,.018,.045,1.69,0xf88730);
            cases.Box(x+.348*k,.544,0,.062,.823,.128,0x3b5668);
            cases.Box(x,.522,k*.848,.582,.624,.022,0x5a707b);
            cases.Box(x,.506,k*.862,.548,.587,.023,0x95acb4);
            cases.Box(x,.752,k*.884,.431,.318,.053,ink);
            cases.Box(x,.712,k*.911,.379,.218,.013,0x0a1c27);
            for(int i=0;i<4;++i)cases.Box(x,.302+i*.047,k*.88,.263,.018,.018,0x385361);
            // Arrow on the end panel and an outlined reader target on top.
            arrows.Box(x,.704,k*.924,.04,.121,.014,0x5dffbf);
            for(int s:{-1,1}){
                arrows.Box(x+.038*s,.729,k*.924,.043,.133,.014,0x5dffbf,s*.79);
                arrows.Box(x+.161*s,1.126,k*.591,.016,.012,.296,0x68cce1);
                arrows.Box(x,1.126,k*.591+s*.144,.322,.012,.015,0x68cce1);
            }
            cases.Box(x,1.104,k*.586,.46,.035,.409,0x07151e);
            arrows.Box(x,1.128,k*.58,.15,.016,.083,0x8ed7db);
            arrows.Box(x,1.136,k*.58,.096,.01,.041,ink);
        }
    }
    // Extend from the hinge to the centre. A separate translucent panel and
    // opaque gasket keep the closed gate readable against the backlit lobby.
    frame.Box(.016,.589,0,.048,.888,.113,ink);
    frame.Box(.493,.238,0,.962,.089,.092,0x527883);
    frame.Box(.485,.95,0,.95,.067,.083,0x39616d);
    frame.Box(.954,.59,0,.068,.777,.077,0x315b6a);
    frame.Box(.485,.52,0,.903,.055,.064,0xa3d6d9);
    frame.Box(.486,.61,0,.91,.016,.064,0xe9f3f0);
    glass.Box(.489,.592,0,.927,.707,.043,0x66bdd1);
    rim.Box(.487,.995,0,.963,.046,.091,0xffffff);
    rim.Box(.965,.588,0,.049,.797,.083,0xffffff);
    for(int s:{-1,1}){
        signal.Box(0.,1.012,.91*s,.265,.043,.092,0xffffff);
        signal.Box(0.,1.136,.302*s,.186,.025,.044,0xffffff);
    }
    auto* solid=scene.Material(TEXT("solid"));
    auto* lit=scene.Material(TEXT("light"));
    auto* clear=scene.Material(TEXT("glass"),true);
    clear->SetScalarParameterValue(TEXT("Alpha"),.57f);
    auto* boxes=cases.Finish(scene,solid);
    auto* chevrons=arrows.Finish(scene,lit);
    auto* shutter=frame.Finish(scene,solid);
    auto* inserts=glass.Finish(scene,clear);
    auto* strips=rim.Finish(scene,lit);
    auto* status=signal.Finish(scene,lit);
    auto* root=scene.Host->GetRootComponent();
    for(const auto& gate:city.gates){
        const FRotator direction(0.,FMath::RadiansToDegrees(gate.out.yaw()),0.);
        const FTransform origin(direction,scene.World(gate.center,gate.level));
        AttachAccess(scene,boxes,root,origin);
        AttachAccess(scene,chevrons,root,origin,nullptr,false);
        for(int lane=-1;lane<=1;++lane){
            auto& part=scene.FareLanes.AddDefaulted_GetRef();
            part.Width=gate.halfWidth(lane);
            auto* lamp=scene.Material(TEXT("light"),true);
            lamp->SetScalarParameterValue(TEXT("Emit"),1.18f);
            part.Signal=lamp;
            const double u=gate.laneCenter(lane);
            for(int j=0;j<2;++j){
                const double k=j?1.:-1.;
                const double x=u+part.Width*k;
                auto a=direction;if(j)a.Yaw+=180.;
                auto transform=FTransform(a,scene.World(gate.at(x,0.),gate.level),FVector(1.,part.Width,1.));
                auto* leaf=AttachAccess(scene,shutter,root,transform);
                part.Wings[j]=leaf;
                AttachAccess(scene,inserts,leaf,FTransform::Identity,clear,false);
                AttachAccess(scene,strips,leaf,FTransform::Identity,lamp,false);
                const auto marker=gate.at(lane?x+k*.15:1.287*k,0.);
                AttachAccess(scene,status,root,FTransform(direction,scene.World(marker,gate.level)),lamp,false);
            }
        }
    }
}

// Pavement markings only on the broad, paved approaches. The outer stroke
// lies at the front tyre when the rider's centre reaches the stop distance.
void AccessCycleBays(FNLScene& scene,const nl::City& city){
    FAccessGeometry paint;
    constexpr uint32 chalk=0xece9d2,amber=0xffbd3c;
    auto stroke=[&](double x0,double z0,double x1,double z1,double width,uint32 color){
        const double scale=width/(2.*std::hypot(x1-x0,z1-z0));
        const FVector a(x0,0.,z0),b(x1,0.,z1);
        const FVector n((z0-z1)*scale,0.,(x1-x0)*scale);
        paint.Face(a+n,b+n,b-n,a-n,color);
    };
    stroke(-1.39,-.93,1.39,-.93,.155,amber);
    stroke(-1.39,-.733,1.39,-.733,.043,amber);
    for(double side:{-1.,1.}){
        stroke(1.36*side,-.75,1.36*side,-.11,.064,amber);
        for(int k=0;k<3;++k)stroke(1.36*side,.19+.62*k,1.36*side,.50+.62*k,.057,chalk);
    }
    // Bicycle stencil on the approach side of each line.
    constexpr double r=.248,centre=.82;
    for(double x:{-.528,.528})for(int j=0;j<24;++j){
        const double a=j*(nl::tau/24.),b=a+nl::tau/24.;
        stroke(x+std::cos(a)*r,centre+std::sin(a)*r,x+std::cos(b)*r,centre+std::sin(b)*r,.061,chalk);
    }
    stroke(-.53,centre,-.219,.34,.071,chalk);
    stroke(-.53,centre,.016,centre,.066,chalk);
    stroke(.014,centre,-.24,.232,.068,chalk);
    stroke(-.365,.236,-.125,.236,.081,chalk);
    stroke(.019,centre,.349,.35,.072,chalk);
    stroke(-.197,.35,.357,.35,.072,chalk);
    stroke(.532,centre,.275,.145,.076,chalk);
    stroke(.254,.15,.487,.15,.068,chalk);
    TArray<FTransform> pads;
    for(const auto& post:city.guards)if(post.markedRoad()){
        for(double k:{1.,-1.}){
            const nl::V heading=post.out*k;
            const nl::V p=post.center-heading*post.stopLine+heading.cw()*post.cycleLane;
            const auto f=city.ground(p);
            if(f.tunnel>=0||f.wet||f.road<0||f.h>.14)continue;
            pads.Emplace(FRotator(0.,FMath::RadiansToDegrees(heading.yaw()),0.),scene.World(p,f.h+.014));
        }
    }
    RepeatAccess(scene,paint,TEXT("solid"),pads,12000);
}
void AccessOfficers(FNLScene& scene,const nl::City& city){
    // Bone-local uniform fittings: service cap, badge, reflective vest,
    // shoulder microphone, belt and armband. No change to student outfits.
    constexpr uint32 navy=0x192e49,black=0x13232c,reflective=0xe4f0e7,lime=0xc5db43,brass=0xe1be72;
    FAccessGeometry cap,vest,sleeve,pad;
    cap.Band(0,.001,.145,.205,.106,.122,.112,.13,navy,24);
    cap.Band(0,.001,.18,.19,.109,.126,.111,.129,brass,24);
    cap.Band(0,.001,.199,.25,.113,.132,.127,.149,navy,24);
    cap.Band(0,.001,.25,.276,.127,.149,.112,.133,0x294766,24);
    cap.Band(0,.001,.276,.292,.112,.133,.001,.001,navy,24);
    cap.Band(0,-.098,.147,.161,.096,.103,.098,.104,black,20);
    cap.Band(0,-.098,.161,.164,.098,.104,.001,.001,black,20);
    cap.Band(0,-.098,.146,.147,.001,.001,.096,.103,black,20);
    cap.Box(0,.219,-.145,.035,.037,.013,brass,.78);
    cap.Box(0,.22,-.152,.024,.024,.006,0xc1d2dd);
    for(int k:{-1,1})cap.Box(.053*k,.172,-.115,.035,.007,.01,brass,k*.64);
    vest.Band(0,.006,.063,.138,.181,.121,.171,.111,lime);
    vest.Band(0,.006,.137,.254,.171,.111,.177,.119,lime);
    vest.Band(0,.006,.254,.366,.177,.119,.196,.127,lime);
    vest.Band(0,.006,.366,.451,.196,.127,.205,.12,navy);
    vest.Band(0,.006,.129,.164,.175,.116,.176,.117,reflective);
    vest.Band(0,.006,.263,.294,.184,.125,.189,.127,reflective);
    vest.Band(0,.006,.017,.068,.192,.131,.185,.126,black);
    vest.Box(0,.04,-.124,.068,.037,.016,brass);
    vest.Box(0,.231,-.118,.018,.367,.018,navy);
    for(int k:{-1,1}){
        vest.Box(k*.127,.392,0,.058,.23,.179,lime,.081*k);
        vest.Box(k*.122,.392,0,.025,.215,.191,reflective,.081*k);
        vest.Box(k*.123,.219,-.104,.081,.077,.035,navy);
        vest.Box(k*.123,.236,-.123,.084,.014,.01,0x4a5e6c);
        vest.Box(k*.173,.066,.024,.054,.103,.105,black);
        vest.Box(k*.152,.496,.009,.085,.038,.137,navy);
        vest.Box(k*.149,.516,.002,.013,.006,.093,brass);
    }
    vest.Box(-.075,.363,-.114,.072,.086,.028,black);
    vest.Box(-.093,.424,-.113,.012,.092,.013,black);
    for(int j=0;j<4;++j)vest.Box(-.075,.352+j*.009,-.129,.051,.004,.008,0x83a6a5);
    vest.Box(.067,.336,-.122,.064,.073,.009,0x163454);
    vest.Box(.067,.337,-.129,.049,.045,.008,brass);
    vest.Box(.067,.327,-.134,.046,.012,.003,reflective);
    vest.Box(0,.36,.13,.184,.075,.011,navy);
    for(int i:{-1,1})vest.Box(i*.044,.36,.137,.025,.026,.01,reflective,.78);
    sleeve.Band(-.026,0,-.202,-.142,.076,.081,.079,.081,0xa32d25);
    sleeve.Band(-.026,0,-.166,-.159,.077,.083,.079,.083,brass);
    auto* solid=scene.Material(TEXT("solid"));
    auto* hat=cap.Finish(scene,solid);
    auto* highVis=vest.Finish(scene,solid);
    auto* red=sleeve.Finish(scene,solid);
    for(int i=0;i<4;++i){
        auto& r=scene.Officers.Add_GetRef(scene.Rig(TEXT("male")));
        scene.Outfit(r,0,0,0,5,false);
        r.Color(TEXT("jacket"),scene.Color(navy));r.Color(TEXT("pants"),scene.Color(0x1c3046));
        r.Color(TEXT("shoes"),scene.Color(0x19232b));r.Color(TEXT("hair"),scene.Color(black));
        AttachAccess(scene,hat,r.Bones.FindRef(TEXT("head")),FTransform::Identity);
        AttachAccess(scene,highVis,r.Bones.FindRef(TEXT("torso")),FTransform::Identity);
        AttachAccess(scene,red,r.Bones.FindRef(TEXT("upperArmL")),FTransform::Identity);
        r.Show(false);
    }
    // Scene responders use their own pool so a call never empties a gate.
    FAccessGeometry jacket;
    jacket.Band(0,.006,.017,.068,.192,.131,.185,.126,black);
    jacket.Box(0,.04,-.124,.068,.037,.018,brass);
    jacket.Box(0,.231,-.115,.015,.362,.018,navy);
    for(int s:{-1,1}){
        jacket.Box(s*.152,.496,.009,.085,.038,.137,navy);
        for(int j=0;j<2;++j)jacket.Box(s*.149,.516,-.03+.029*j,.064,.006,.01,reflective);
        jacket.Box(s*.087,.342,-.111,.074,.037,.027,navy);
        jacket.Box(s*.087,.347,-.126,.06,.008,.005,reflective);
    }
    jacket.Box(0,.444,-.123,.064,.082,.012,navy);
    auto* blue=jacket.Finish(scene,solid);
    for(int i=0;i<6;++i){
        const bool police=i>=3;
        auto& r=scene.Responders.Add_GetRef(scene.Rig(TEXT("male")));
        scene.Outfit(r,0,0,0,5,false);
        r.Color(TEXT("jacket"),scene.Color(police?0x598dbb:navy));
        r.Color(TEXT("pants"),scene.Color(0x172b43));
        r.Color(TEXT("shoes"),scene.Color(black));r.Color(TEXT("hair"),scene.Color(black));
        AttachAccess(scene,hat,r.Bones.FindRef(TEXT("head")),FTransform::Identity);
        AttachAccess(scene,police?blue:highVis,r.Bones.FindRef(TEXT("torso")),FTransform::Identity);
        if(!police)AttachAccess(scene,red,r.Bones.FindRef(TEXT("upperArmL")),FTransform::Identity);
        r.Show(false);
    }
    // Paint the duty box on clear ground without adding collision geometry.
    pad.Box(0,.003,0,.938,.012,.943,0x566469);
    for(int s:{-1,1}){
        pad.Box(s*.437,.014,0,.035,.011,.905,0xfad570);
        pad.Box(0,.014,s*.437,.89,.011,.038,0xfad570);
    }
    for(int j=0;j<4;++j)pad.Box(-.3+.2*j,.014,.361,.121,.011,.052,reflective);
    TArray<FTransform> posts;
    for(const auto& guard:city.guards)
        posts.Emplace(FRotator(0.,FMath::RadiansToDegrees(guard.out.yaw()),0.),scene.World(guard.stand,city.ground(guard.stand).h+.008));
    RepeatAccess(scene,pad,TEXT("solid"),posts,19000);
}
}
void FNLScene::BuildAccess(const nl::City& City){
    AccessFence(*this,City);AccessTurnstiles(*this,City);AccessOfficers(*this,City);
    AccessCycleBays(*this,City);
    UE_LOG(LogTemp,Display,TEXT("N219 ACCESS %d fence spans %d posts %d fare lanes"),
        int(City.fences.size()),int(City.guards.size()),FareLanes.Num());
}
void FNLScene::AnimateAccess(const nl::Run& Sim,nl::Pose Focus,double Time,bool ShowGuards,int Inspection,int Timing){
    const auto& pass=Sim.metro;
    for(int i=0;i<FareLanes.Num();++i){
        auto& part=FareLanes[i];
        const bool on=pass.bank==i/3&&pass.lane==i%3-1;
        const auto& bank=Sim.city->gates[i/3];
        const double near=std::max(std::abs(bank.depth(Focus.p)),std::max(std::abs(bank.across(Focus.p))-2.4,std::abs(Focus.h-bank.level)));
        const double open=pass.express?nl::ease((5.2-near)/3.7):on?pass.slide:0.;
        if(std::abs(open-part.Openness)>.0001){
            for(auto* wing:part.Wings)wing->SetRelativeScale3D(FVector(1.,part.Width*(1.-.961*open),1.));
            part.Openness=open;
        }
        const uint32 lamp=pass.express?(on&&pass.phase==nl::MetroPass::Checking?0xffcf39:0x31ffac):!on||pass.phase==nl::MetroPass::Closing?0xff5644:
            pass.phase==nl::MetroPass::Open?0x31ffac:0xffcf39;
        if(part.LastColor!=lamp){
            part.Signal->SetVectorParameterValue(TEXT("Tint"),Color(lamp));
            part.LastColor=lamp;
        }
    }
    const auto& city=*Sim.city;
    int used=0;
    OfficerIds.Reset();
    if(ShowGuards)for(int index=0;index<int(city.guards.size())&&used<Officers.Num();++index){
        const auto& post=city.guards[index];
        const auto delta=Focus.p-post.stand;
        if(delta.size2()>102.*102.)continue;
        OfficerIds.Add(index);auto& r=Officers[used++];
        r.Show(true);r.TogglePart(TEXT("bag"),false);r.TogglePart(TEXT("glasses"),false);
        const bool close=delta.size2()<18.*18.&&std::abs(Focus.h)<2.;
        const bool timing=index==Timing&&Inspection!=index;
        const auto watch=Sim.watch(index);
        const double distract=timing?watch.away:0.;
        const double awaySign=post.across(post.stand)<0.?-1.:1.;
        const double angle=Inspection==index?city.inspectionAxis(post,Focus.p).yaw():
                           close?delta.yaw():(post.center-post.stand).yaw();
        r.Pose({post.stand,city.ground(post.stand).h+.026,angle+awaySign*2.39*distract});
        r.Walk(0.,0.,Time+.43*index);
        const bool cycle=Sim.driving>=0&&Sim.cars[Sim.driving].type==nl::Type::Scooter;
        if(close&&cycle&&(city.checkpoint(Focus,9.)==index||Sim.escort==index)){
            if(timing&&distract>.01){
                r.Bone(TEXT("torso"),-.096*distract,0.,.241*distract*awaySign);
                r.Bone(TEXT("head"),-.218*distract,0.,.395*distract*awaySign);
                r.Bone(TEXT("upperArmR"),nl::mix(1.36,.583,distract),.22,.053);
                r.Bone(TEXT("foreArmR"),nl::mix(1.32,1.91,distract),.074,.53*distract);
                r.Bone(TEXT("upperArmL"),.39,-.135,.04);
                r.Bone(TEXT("foreArmL"),1.48,-.13,.31);
            }else if(Sim.escort==index&&!Sim.forcing&&!Sim.slipping){
                r.Bone(TEXT("upperArmL"),.38,-1.23,.21);r.Bone(TEXT("foreArmL"),.48,-.15);
            }else if(!Sim.slipping){
                r.Bone(TEXT("upperArmR"),1.36,.23,-.06);
                r.Bone(TEXT("foreArmR"),1.32,.03,Sim.forcing?.23*std::sin(Time*12.):-.08);
                r.Bone(TEXT("upperArmL"),.3,-.25,.03);r.Bone(TEXT("foreArmL"),1.63,.02,.57);
            }
        }
    }
    while(used<Officers.Num())Officers[used++].Show(false);
}

