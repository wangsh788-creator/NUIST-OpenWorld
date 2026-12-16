{
    Start(true);
    int tested=0;
    for(int id:{-1,0,1,2})for(int kind=1;kind<=5;++kind){
        const auto material=nl::ImpactKind(kind);
        if(!expectResult(BeginImpact(id,material),TEXT("start physical approach")))continue;
        nl::Commands keys;keys.view=ViewYaw;
        if(id<0){keys.throttle=1.;keys.sprint=true;}
        for(int i=0;i<60&&!Bump.active();++i)frame(1./60.,keys);
        if(!expectResult(Bump.active()&&Bump.vehicle==id&&Bump.hit.kind==material&&
            Bump.hit.speed>5.8&&Bump.strength>.62&&Bump.hit.scrape<.1,TEXT("real campus contact")))continue;
        const auto contact=Bump.hit;
        const auto impactPoint=Sim->focus();
        const double radius=id<0?.287:Sim->cars[id].halfLength();
        expectResult((impactPoint.p-contact.point).dot(contact.normal)>radius-.025,TEXT("stays on original side"));
        for(int i=0;i<5;++i)frame(1./60.);
        UpdateVisuals(1./60.);
        expectResult(Bump.compress()>.5&&Bump.Particles&&Bump.Particles->IsVisible(),TEXT("contact reaction at 83ms"));
        for(int i=0;i<180;++i)frame(1./60.);
        UpdateVisuals(1./60.);
        expectResult(!Bump.active()&&Bump.compress()==0.&&(!Bump.Particles||!Bump.Particles->IsVisible())&&
            !Record.count()&&!Sim->impact,TEXT("settled impact without penalty"));
        ++tested;
    }
    BeginImpact(1,nl::ImpactKind::Tree);
    for(int i=0;i<50&&!Bump.active();i++)frame(1./60.);
    ToggleFlight();frame(1./60.);
    expectResult(Flight.flying&&!Bump.active()&&Sim->contact.kind==nl::ImpactKind::None,TEXT("immediate flight clears reaction"));
    bGameStarted=false;
    UE_LOG(LogTemp,Display,TEXT("N219 VERIFY physical contacts=%d"),tested);
}
