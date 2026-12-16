if(Shot.StartsWith(TEXT("delay07"))){
    EnableFreedom();
    const auto& platform07=Line.stops[1];
    SendTo(platform07.curb.p,platform07.curb.ang,platform07.curb.h);
    WorldTime=18.63;Sim->skytime=962.;ToastTime=0.;
    auto& car07=Sim->cars[0];Line.restore({platform07.arrival+11.55});
    car07.pose=Line.pose();car07.speed=0.;car07.vel={};car07.braking=true;
    Line.restore({platform07.arrival+1.});BusAction(nl::busui::action);Line.requestExit();
    for(int k=0;k<600&&Line.state.aboard;++k){
        Line.advance(.05,Sim->player,false,Sim.Get());
        const auto r=BusRelief.tick(Line,*Sim,.05);
        if(BusRelief.offered(Line)&&!Shot.Contains(TEXT("resume")))break;
        if(r.site>=0){BusEventResult(r.event);break;}
    }
    if(Line.state.aboard){ViewYaw=Line.pose().ang+(Shot.Contains(TEXT("out"))?.57:0.);ViewPitch=-.109;bFirst=!Shot.Contains(TEXT("out"));}
    else{bFirst=false;if(Shot.Contains(TEXT("back")))ViewYaw=Sim->player.ang;}
    return;
}
if(Shot.StartsWith(TEXT("meet07"))){
    using Buddies=nl::CampusContacts;
    using Point07=nl::ContactSpot;
    const int id=Shot.Len()>=7?FMath::Clamp(int(Shot[6]-TEXT('0')),0,2):0;
    const int branch=Shot.Contains(TEXT("second"))?1:0;
    const auto at=Buddies::meeting(id);
    EnableFreedom();SendTo({-1527.86,261.85},-2.78,.055);
    Sim->skytime=Shot.Contains(TEXT("night"))?1130.:1023.;Weather=Shot.Contains(TEXT("rain"))?.72:.108;
    WorldTime=18.63;ToastTime=0.;
    auto context=ContactContext();context.onFoot=true;
    auto finishOne=[&](int who,int slot){
        const Point07 here=Buddies::meeting(who);
        Contacts.invite(who,slot,context);Contacts.interact(who,here,context);
        if(who==0&&slot==0)Contacts.read(5,context);
        else if(who==1&&slot==0)Contacts.courtStep(0,0,1,1,context);
        else if(who==2&&slot==1)Contacts.study(4,context);
        else Contacts.interact(who,Buddies::objective(who,slot),context);
        Contacts.interact(who,here,context);
    };
    if(Shot.Contains(TEXT("phone"))){Open(ENLPage::Phone);return;}
    if(Shot.Contains(TEXT("gift"))||Shot.Contains(TEXT("letter"))){
        for(int j=0;j<3;++j)for(int k=0;k<2;++k)finishOne(j,k);
        ContactAction(800);ContactAction(801+id);
        ContactAction(Shot.Contains(TEXT("letter"))?806:805);
        if(Shot.Contains(TEXT("gift")))ContactAction(818+branch);
        return;
    }
    if(Shot.Contains(TEXT("chat"))||Shot.Contains(TEXT("lock"))){
        ContactAction(800);ContactAction(801+id);
        if(Shot.Contains(TEXT("lock")))ContactAction(806);
        if(Shot.Contains(TEXT("rain")))ContactAction(808);
        return;
    }
    if(Shot.Contains(TEXT("map"))){
        for(int j=0;j<3;++j)Contacts.invite(j,j%2,context);
        Contacts.track(id);ContactRoute();RouteUpdate();Open(ENLPage::Map);
        MapCenter={-1890.,241.};MapSize=1515.;return;
    }
    Contacts.invite(id,branch,context);
    if(Shot.Contains(TEXT("active"))||Shot.Contains(TEXT("cancel"))){
        ContactAction(800);if(Shot.Contains(TEXT("cancel")))ContactAction(816);
        return;
    }
    auto stand=ContactActor(id,false);
    const auto target=nl::V{stand.x,stand.z};
    // On the upper west concourse, the approach follows the aisle, not the back wall.
    const auto p=id==1 ? target+nl::right(at.yaw)*2.09+nl::front(at.yaw)*.24 :
                         target-nl::front(at.yaw)*2.05-nl::right(at.yaw)*.73;
    const double yaw=(target-p).yaw();
    SendTo(p,yaw,City.ground(p,stand.h,.52).h);
    if(Shot.Contains(TEXT("done"))){
        Contacts.interact(id,at,context);
        if(id==0)Contacts.read(5,context);else if(id==1)Contacts.shot(false,context);else Contacts.study(2,context);
    }
    if(Shot.Contains(TEXT("out")))ContactMeet();
    ContactRoute();RouteUpdate();ViewYaw=yaw;ViewPitch=-.13;
    bFirst=Shot.Contains(TEXT("face"));ToastTime=0.;return;
}
