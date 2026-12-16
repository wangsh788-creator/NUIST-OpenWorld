// TrailerFilm body, after the caller has started a clean test journey.
// Every output frame runs the ordinary input -> movement -> sports path once.
if(sportTake>=1&&sportTake<=3){
    const bool penaltyTake=sportTake==1;
    const bool basketTake=sportTake==2;
    constexpr int fengBasket=2;
    if(local==0){
        Person.Gender=basketTake?1:0;
        ApplyLook();
        if(basketTake){
            SendTo(nl::feng::court(fengBasket,1.04,3.51),-nl::feng::angle(fengBasket),nl::feng::deck);
            ToggleCourt();
        }else{
            const auto venue=nl::sports::Field::get(penaltyTake?nl::sports::Site::Main:nl::sports::Site::Straight);
            SendTo(penaltyTake?venue.world(0.,venue.length-14.):venue.world(-38.37,-59.),venue.yaw,venue.base);
            FieldAction(0);
            if(penaltyTake)FieldAction(1);
            else{
                // Join the real three-second starter with twelve frames to go.
                // Only the stationary countdown is pre-rolled. No race time or movement.
                for(int lead=0;lead<78&&Sports.pending();++lead)
                    Sports.tick(dt,Sim->player,ViewYaw,{});
            }
        }
        Sim->skytime=penaltyTake?968.:basketTake?934.:529.;
        ToastTime=0.;bFirst=false;bViewSet=false;
    }
    SportKeys={};bCourtHeld=bCourtTap=false;
    if(penaltyTake){
        ViewYaw=Sports.field.heading({2.34*nl::ease(local/11.),10.406});
        SportKeys.tap=local==14;
        SportKeys.held=local>=14&&local<35;
    }else if(basketTake){
        cmd.throttle=local<19?1.:0.;
        bCourtTap=local==22;
        bCourtHeld=local>=22&&local<45;
    }else{
        cmd.throttle=1.;cmd.sprint=true;
    }
    cmd.view=ViewYaw;
    AdvanceGameplay(dt,cmd);
    bBreakFraming=true;
    if(penaltyTake){
        // Stay off the kicking shoulder. Open the right side of the goal
        // before the keeper dives, then travel down the shooting lane.
        const auto& turf=Sports.field;
        const double push=nl::ease((local-35.)/50.);
        const double pan=nl::ease((local-37.)/24.);
        const double sideline=3.18+.55*u-.93*push;
        const double depth=turf.length-11.-2.86+.99*u+7.04*push;
        const double focus=nl::mix(.28,1.76,pan);
        BreakEye=FNLScene::World(turf.world(sideline,depth),turf.base+1.04+.76*push);
        BreakAim=FNLScene::World(turf.world(focus,turf.length-8.64+8.75*pan),turf.base+1.04+.27*pan-.18*push);
        CaptureFov=72.-21.*push;
    }else if(basketTake){
        // Parallel movement on the shooter's right, rising through the arc.
        const double glide=nl::ease((local-35.)/69.);
        const double follow=nl::ease((local-43.)/47.);
        const double rise=nl::ease((local-44.)/24.);
        const double drop=nl::ease((local-77.)/28.);
        BreakEye=FNLScene::World(nl::feng::court(fengBasket,5.62+1.08*u-.62*glide,2.31+3.91*u+4.04*glide),
                                  nl::feng::deck+1.04+1.86*glide);
        BreakAim=FNLScene::World(nl::feng::court(fengBasket,.66-.61*follow,5.87+2.52*u+4.35*follow),
                                  nl::feng::deck+1.32+2.27*rise-1.96*drop+.55*nl::ease((local-101.)/18.));
        CaptureFov=74.-16.*glide;
    }else{
        // Two runners in adjacent lanes. Track actual acceleration, not a clock.
        const auto& lanes=Sports.field;
        const double lane=Sports.runX(),progress=Sports.feet.z;
        const double swing=nl::ease(u);
        BreakEye=FNLScene::World(lanes.world(lane+3.08-1.37*swing,progress+2.53+1.06*swing),
                                  lanes.base+.57+.74*u);
        BreakAim=FNLScene::World(lanes.world(lane-.56,progress+.3-.68*u),lanes.base+.92);
        CaptureFov=63.+2.*swing;
    }
}
