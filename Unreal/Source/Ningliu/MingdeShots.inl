if(Shot.StartsWith(TEXT("md05"))){
    EnableFreedom();Sim->skytime=Shot.Contains(TEXT("night"))?1212.:852.;
    const bool fp=Shot.Contains(TEXT("fp"));
    if(Shot.Contains(TEXT("door"))){
        const double offset=Shot.Contains(TEXT("far"))?5.42:0.;
        const auto q=Shot.Contains(TEXT("north"))?nl::mingde::outside(offset):nl::teachingSite(1).outside(offset);
        SendTo(q.p,q.ang,City.ground(q.p,q.h).h);
        bFirst=fp;ViewPitch=fp?(offset>.01?.159:.051):.011;
        ToastTime=0.;return;
    }
    SchoolAction(501);
    if(Shot.Contains(TEXT("top")))SchoolAction(526);
    auto position=[&](nl::V q,double yaw,double pitch){
        School.pos=q;School.facing=nl::turn(School.building().yaw+yaw);
        School.smoothHeight=School.ground(q);School.sync(*Sim);
        ViewYaw=School.facing;ViewPitch=pitch;bFirst=fp;bViewSet=false;
    };
    if(Shot.Contains(TEXT("room"))){
        SchoolAction(537);
        if(Shot.Contains(TEXT("seat"))){
            for(int j=0;j<int(School.chairs.size());++j){
                const auto& c=School.chairs[j];
                if(c.room!=nl::mingde::southRooms||c.person>=0)continue;
                nl::V q;if(!School.aisleFor(j,q))continue;
                position(q,-nl::tau*.25,-.04);
                if(School.sit(j)){School.sync(*Sim);SchoolSeatTime=Seconds;break;}
            }
            SchoolAction(513);
        }
    }else if(Shot.Contains(TEXT("start")))position({-11.944,.318},-1.581,.043);
    else if(Shot.Contains(TEXT("link")))position({-18.724,-7.263},.342,-.036);
    else if(Shot.Contains(TEXT("north")))position({-16.338,-19.313},.63,-.051);
    else if(Shot.Contains(TEXT("hall")))position({6.721,-28.091},-1.56,-.024);
    else if(Shot.Contains(TEXT("court")))position({1.232,-31.227},2.731,-.042);
    else if(Shot.Contains(TEXT("arc")))position({22.671,-29.135},.569,-.067);
    else if(Shot.Contains(TEXT("back")))position({-18.648,-24.314},3.126,.033);
    else position({-18.924,.211},-.019,.083);
    if(Shot.Contains(TEXT("plan"))){GuidedRoom=8;SchoolAction(510);}
    ToastTime=0.;return;
}
