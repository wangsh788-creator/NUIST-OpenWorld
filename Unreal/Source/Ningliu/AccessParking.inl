// Static, flush parking markings. Use the actual initial cycle positions
// (including any rows adjusted for trees), never the live rental positions.
void FNLScene::BuildParking(const nl::Run& Sim){
    const auto tile=[](FAccessGeometry& model,double x,double z,double w,double d,double h,uint32 tint){
        model.Face({x-w*.5,h,z+d*.5},{x+w*.5,h,z+d*.5},{x+w*.5,h,z-d*.5},{x-w*.5,h,z-d*.5},tint);
    };
    const auto markP=[&](FAccessGeometry& paint,double x,double z,double size){
        constexpr uint32 white=0xf2f0df;
        const auto mark=[&](double u,double v,double w,double d){
            tile(paint,x+u*size,z+v*size,w*size,d*size,.012,white);
        };
        mark(-.264,.0,.161,1.);
        mark(-.037,-.421,.33,.158);
        mark(-.037,.025,.33,.147);
        const auto pt=[&](double a,double r){
            return FVector(x+(.123+r*std::cos(a))*size,.012,z+(-.199+r*std::sin(a))*size);
        };
        for(int i=0;i<12;++i){
            const double a=(i-6)*(nl::halfTurn/12.),b=(i-5)*(nl::halfTurn/12.);
            paint.Face(pt(a,.145),pt(b,.145),pt(b,.301),pt(a,.301),white);
        }
    };
    constexpr uint32 white=0xececdc,blue=0x0b355d;
    FAccessGeometry apron,slot,personal;
    apron.Box(0.,-.048,0.,3.10,.098,3.14,0x768288);
    tile(apron,0.,.0,3.02,3.065,.003,0x425664);
    tile(apron,0.,.0,2.94,2.987,.004,0x89959c);
    // The two blue P symbols face the approach from inside campus. A pale
    // perimeter and amber corners keep both spaces distinct after dark.
    for(int i:{-1,1}){
        tile(apron,1.43*i,.0,.062,2.95,.008,white);
        tile(apron,0.,1.444*i,2.89,.069,.008,white);
        tile(apron,.714*i,0.,1.337,2.802,.006,blue);
        markP(apron,.699*i,.08,.89);
        for(int j=0;j<5;++j)tile(apron,.708*i+(j-2)*.219,-1.19,.14,.173,.011,0xffc956);
        tile(apron,.71*i,1.214,.674,.047,.011,0x95eae0);
        tile(apron,.71*i,1.126,.674,.037,.011,0x95eae0);
    }
    tile(apron,0.,.0,.064,2.90,.008,white);
    FAccessGeometry landing;
    using Post=nl::GuardPost;
    landing.Box(0.,-.105,0.,Post::landingWidth,.21,Post::landingLength,0x647075);
    for(int i=0;i<6;++i)for(int j=0;j<6;++j){
        const double w=Post::landingWidth/6.,d=Post::landingLength/6.;
        tile(landing,(i-2.5)*w,(j-2.5)*d,w-.012,d-.01,.002,(i+j)%2?0x8d9089:0x97988e);
    }
    for(int i:{-1,1})tile(landing,0.,i*(Post::landingLength*.5-.073),Post::landingWidth,.07,.009,0xecd2a3);
    TArray<FTransform> gates,sharedRows,ownRows,bridges;
    const auto transform=[](nl::Pose pose){
        return FTransform(FRotator(0.,FMath::RadiansToDegrees(pose.ang),0.),FNLScene::World(pose.p,pose.h));
    };
    for(const auto& g:Sim.city->guards)if(!g.internal()){
        gates.Add(transform({g.bay,Sim.city->ground(g.bay).h,g.out.yaw()}));
        if(g.besideCanal())bridges.Add(transform({g.landing(),g.landingHeight,g.out.yaw()}));
    }
    for(auto* paint:{&slot,&personal}){
        const auto color=paint==&slot?0x117775:0xa55320;
        paint->Box(.0,-.043,0.,1.155,.086,2.63,0x74838a);
        tile(*paint,.0,.0,1.108,2.565,.002,0x45575e);
        tile(*paint,.0,-1.009,1.009,.49,.004,color);
        markP(*paint,0.,-1.006,-.346);
        for(int side:{-1,1}){
            tile(*paint,side*.518,0.,.042,2.533,.008,white);
            tile(*paint,0.,1.248*side,1.064,.051,.008,white);
            tile(*paint,.359*side,1.162,.29,.103,.011,0xf3bc56);
        }
    }
    for(int i=0;i<int(Sim.cars.size());++i){
        if(Sim.cars[i].type!=nl::Type::Scooter)continue;
        (i==nl::BikeFleet::own?ownRows:sharedRows).Add(transform(Sim.cars[i].pose));
    }
    ownRows.Add(transform({nl::BikeFleet::rack,Sim.city->ground(nl::BikeFleet::rack).h,-.13}));
    RepeatAccess(*this,landing,TEXT("solid"),bridges,17000);
    RepeatAccess(*this,apron,TEXT("solid"),gates,16000);
    RepeatAccess(*this,personal,TEXT("solid"),ownRows,13500);
    RepeatAccess(*this,slot,TEXT("solid"),sharedRows,13500);
    UE_LOG(LogTemp,Display,TEXT("N219 PARKING posts=%d bays=%d shared=%d private=%d"),gates.Num(),2*gates.Num(),sharedRows.Num(),ownRows.Num());
}
