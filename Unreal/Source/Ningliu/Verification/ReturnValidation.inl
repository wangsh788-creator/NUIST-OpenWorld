// Check both entry paths in exactly the same game loop that handles input,
// including resumes mid-crossing and while the throw is in flight.
{
    SetTestShot(TEXT("slipwait"));
    expectResult(!bSandbox && Bikes.timingPost(*Sim) == 2 && !Sim->watch(2).gap(), TEXT("watching the player"));
    Inspect(false);
    expectResult(Page == ENLPage::Inspection, TEXT("inspect towed vehicle"));
    Act(nl::ui::ConfirmInspection);
    expectResult(Page == ENLPage::Play && Sim->escort < 0 && !Bikes.canRegister(*Sim, 2),
                 TEXT("no registration for impound"));
    SlipGate();
    expectResult(Sim->attention > 0.0 && Sim->alerted == 2 && Sim->escort < 0, TEXT("mistimed gate"));
    const FString caught = SaveText();
    expectResult(LoadText(caught) && Sim->attention > 0.0 && Sim->alerted == 2 && !Sim->watch(2).gap(),
                 TEXT("caught cooldown restored"));
    for (int n = 0; n < 900 && !Sim->watch(2).gap(); ++n)
        frame(1.0 / 60.0);
    expectResult(Sim->watch(2).gap(), TEXT("next guard window"));
    SlipGate();
    expectResult(Sim->slipping && Sim->escort == 2, TEXT("timed crossing accepted"));
    for (int i = 0; i < 24; ++i)
        frame(1.0 / 60.0);
    const FString crossingNow = SaveText();
    expectResult(LoadText(crossingNow) && Sim->slipping && Sim->escort == 2 && Bikes.stage == 2,
                 TEXT("timing accepted on resume"));
    for (int i = 0; i < 450 && Bikes.stage == 2; ++i)
        frame(1.0 / 60.0);
    expectResult(Bikes.stage == 3 && Sim->escort < 0 && !Sim->slipping && Sim->breaches == 0 &&
                     Sim->driving == 1 && !Bikes.hasPermit(1),
                 TEXT("one quiet passage without a permit"));
    SetTestShot(TEXT("throwroute"));
    UpdateMission();
    RouteUpdate();
    const auto point = Bikes.wallGoal;
    const auto wallSave = SaveText();
    expectResult(Bikes.wallRoute && Route.size() > 1 && LoadText(wallSave) && Bikes.wallRoute &&
                     (point.p - Bikes.wallGoal.p).len() < 0.01,
                 TEXT("map and restored wall destination"));
    SetTestShot(TEXT("throwedge"));
    LiftBike(false);
    frame(0.08);
    LiftBike(true);
    expectResult(!Bikes.toss.active() && Bikes.stage == 2 && Sim->driving == 1,
                 TEXT("early release leaves the bike"));
    LiftBike(false);
    for (int i = 0; i < 65; ++i)
        frame(1.0 / 60.0);
    LiftBike(true);
    for (int i = 0; i < 49; ++i)
        frame(1.0 / 60.0);
    const FString during = SaveText();
    const auto plan = Bikes.toss;
    double pitch = 0.0, roll = 0.0;
    expectResult(plan.released && plan.visual(pitch, roll).h > 3.1 &&
                     City.fenceBetween(plan.start.p, plan.end.p, 0.06),
                 TEXT("bike above top rail"));
    for (int i = 0; i < 105; ++i)
        frame(1.0 / 60.0);
    UpdateMission();
    RouteUpdate();
    expectResult(Bikes.stage == 3 && !Bikes.toss.active() && Sim->driving < 0 && Sim->cars.size() == 58 &&
                     !City.inCampusAt(Sim->player.p, Sim->player.h) &&
                     City.scooterFits(Sim->cars[1].pose.p, Sim->cars[1].pose.ang, Sim->cars[1].pose.h) &&
                     (Sim->cars[1].pose.p - plan.end.p).len() < 0.02 && RouteLength > 8.0 && Route.size() > 2,
                 TEXT("walk around fence to retrieve"));
    const auto landed = SaveText();
    expectResult(LoadText(during) && Bikes.stage == 2 && !Bikes.toss.active() && Sim->driving == 1 &&
                     (Sim->focus().p - plan.start.p).len() < 0.03,
                 TEXT("midair save resumes before throw"));
    expectResult(LoadText(landed) && Bikes.stage == 3 && Sim->driving < 0 && !Bikes.hasPermit(1) &&
                     (Sim->cars[1].pose.p - plan.end.p).len() < 0.04,
                 TEXT("landed save keeps correct bike"));
    UpdateMission();
    RouteUpdate();
    auto footPath = Route;
    for (const auto dst : footPath) {
        for (int n = 0; n < 600; n++) {
            const auto delta = dst - Sim->player.p;
            if (delta.len() < 0.26 || (Sim->player.p - plan.end.p).len() < 1.87)
                break;
            nl::Commands walk;
            walk.view = delta.yaw();
            walk.sprint = delta.len() > 2.0;
            walk.throttle = nl::clamp(delta.len() / 0.76, 0.1, 1.0);
            frame(1.0 / 60.0, walk);
        }
    }
    Interact();
    expectResult(Sim->driving == 1 && Bikes.stage == 3 && !Bikes.pushing(*Sim),
                 TEXT("retrieved after completing walk"));
    Sandbox();
    BikeAction(nl::ui::Bikes);
    BikeSelect = 0;
    BikeAction(nl::ui::ToggleRecovery);
    expectResult(bSandbox && Bikes.stage == 1 && Sim->closestCar() == 1, TEXT("roam has direct pickup"));
    Interact();
    BikeAction(nl::ui::ToggleRecovery);
    expectResult(!Bikes.toss.active() && !Bikes.onQuest() && !Bikes.wallRoute,
                 TEXT("return to unrestricted roam"));
    Sandbox();
    expectResult(!bSandbox && Bikes.stage == 3 && Sim->driving == 1, TEXT("sandbox preserves recovery"));
}
