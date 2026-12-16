if(Shot.StartsWith(TEXT("lib05"))){
    EnableFreedom();
    Sim->skytime=Shot.Contains(TEXT("night"))?1225.:833.;
    if(Shot.Contains(TEXT("door"))){
        const bool north=Shot.Contains(TEXT("north"));
        const auto q=nl::library::outside(north,Shot.Contains(TEXT("far"))?6.44:0.);
        SendTo(q.p,q.ang,City.ground(q.p,q.h).h);
        bFirst=Shot.Contains(TEXT("fp"))||Shot.Contains(TEXT("far"));
        ViewPitch=bFirst?(Shot.Contains(TEXT("far"))?.16:.357):.118;
        ToastTime=0.;return;
    }
    SchoolAction(506);
    const bool top=Shot.Contains(TEXT("top"));
    if(top||Shot.Contains(TEXT("seat"))||Shot.Contains(TEXT("book")))SchoolAction(top?526:523);
    const bool fp=Shot.Contains(TEXT("fp"));
    auto placeView=[&](nl::V q,double yaw,double pitch){
        School.pos=q;School.facing=nl::turn(School.building().yaw+yaw);
        School.smoothHeight=School.ground(q);School.sync(*Sim);
        ViewYaw=School.facing;ViewPitch=pitch;bFirst=fp;bViewSet=false;
    };
    if(Shot.Contains(TEXT("lift"))){
        placeView({School.divider()+.146,.535},-.11,.038);
        if(Shot.Contains(TEXT("menu"))){placeView({School.divider(),-.13},0.,.013);Interact();}
    }else if(Shot.Contains(TEXT("seat"))){
        const auto& c=School.chairs[8];
        placeView(c.p-nl::front(School.seatedBearing(c)-School.building().yaw)*.784,nl::halfTurn,-.061);
        Interact();bFirst=fp;ViewPitch=-.199;
        if(Shot.Contains(TEXT("girl"))){Person.Gender=1;ApplyLook();}
        if(Shot.Contains(TEXT("dim")))SchoolAction(514);
        if(Shot.Contains(TEXT("book"))){SchoolAction(576);SchoolAction(586);}
    }else if(Shot.Contains(TEXT("shelf")))placeView({-3.97,-2.078},.151,-.092);
    else if(Shot.Contains(TEXT("aisle")))placeView({-5.05,-5.71},-.21,-.054);
    else if(Shot.Contains(TEXT("counter")))placeView({-1.08,8.59},.22,.071);
    else if(Shot.Contains(TEXT("stair"))){
        School.between=0;placeView({School.divider()-1.072,2.39},3.07,.127);
    }else if(Shot.Contains(TEXT("desk")))placeView({3.959,1.214},2.413,-.118);
    else if(Shot.Contains(TEXT("north")))placeView({.16,-10.351},.691,-.073);
    else placeView({.0,13.414},.0,-.011);
    if(Shot.Contains(TEXT("catalog"))){SchoolAction(570);SchoolAction(586);SchoolAction(584);}
    if(Shot.Contains(TEXT("plan")))SchoolAction(510);
    if(Shot.Contains(TEXT("reader")))SchoolAction(577);
    ToastTime=0.;return;
}
