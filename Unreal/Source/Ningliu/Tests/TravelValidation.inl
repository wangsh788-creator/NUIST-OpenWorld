// Exercise the route as a player would, including access checks, F5,
// a parked vehicle and a pre-existing map destination on the other side.
{
    SetTestShot(TEXT("waymap"));
    const FNLGoal outer = Pin;
    const auto outward = SaveText();
    const auto sameDestination = [&]() {
        return Pin.IsSet && Pin.Label == outer.Label && (Pin.Location - outer.Location).len() < 0.001 &&
               std::abs(Pin.Height - outer.Height) < 0.001 && Pin.ParkingPost < 0;
    };
    if (expectResult(HasTransfer() && sameDestination() && Route.size() >= 2 && Transfer.walk.size() >= 2 &&
                         Transfer.walkLength > 4 && Transfer.post == 2,
                     TEXT("two real legs lead across a gate"))) {
        const auto& post = City.guards[Transfer.post];
        expectResult(post.inBay(Goal.Location) && (Transfer.walk.front() - Goal.Location).len() < 0.4 &&
                         (Route.back() - Goal.Location).len() < 0.4,
                     TEXT("two legs meet in the same bay"));
        const auto picked = Transfer.post;
        UpdateMission();
        RouteUpdate();
        expectResult(Transfer.post == picked && sameDestination(),
                     TEXT("HUD goal does not replace final destination"));
        Sandbox();
        UpdateMission();
        RouteUpdate();
        expectResult(bSandbox && sameDestination() && !HasTransfer(),
                     TEXT("F5 takes only final map marker into roam"));
        Act(nl::ui::ClearMarker);
        Sandbox();
        UpdateMission();
        RouteUpdate();
        expectResult(!bSandbox && sameDestination() && HasTransfer(),
                     TEXT("roam edits do not erase story transfer"));
        Sim->cars[Sim->driving].pose = {post.bay + post.out.cw() * 0.71, 0.055, post.out.yaw()};
        Seconds += 0.44;
        UpdateMission();
        RouteUpdate();
        expectResult(AtStop() && sameDestination(), TEXT("bike arrives in gate paint"));
        Open(ENLPage::Play);
        Interact();
        UpdateMission();
        RouteUpdate();
        expectResult(Sim->driving < 0 && !HasTransfer() && sameDestination() && Route.size() >= 2 &&
                         (Goal.Location - outer.Location).len() < 0.1,
                     TEXT("F resumes walking without reselecting endpoint"));
        expectResult(LoadText(outward) && sameDestination() && Sim->driving == 4,
                     TEXT("restore original transfer request"));
        Inspect(false);
        Act(nl::ui::ParkByGate);
        expectResult(Pin.ParkingPost == 2 && AfterParking.IsSet && AfterParking.Label == outer.Label,
                     TEXT("G preserves the manually selected onward leg"));
        const auto viaBay = SaveText();
        expectResult(LoadText(viaBay) && Pin.ParkingPost == 2 && AfterParking.IsSet,
                     TEXT("reload manual transfer"));
        Sandbox();
        expectResult(sameDestination() && !AfterParking.IsSet, TEXT("freedom skips forced parking"));
        Sandbox();
        Sim->cars[4].pose = {post.bay + post.out.cw() * 0.71, 0.055, post.out.yaw()};
        Interact();
        UpdateMission();
        RouteUpdate();
        expectResult(Sim->driving < 0 && sameDestination() && !AfterParking.IsSet,
                     TEXT("unparked goal resumes after manual G"));
        if (LoadText(viaBay)) {
            Act(nl::ui::ClearMarker);
            UpdateMission();
            RouteUpdate();
            expectResult(!AfterParking.IsSet && !Pin.IsSet && !HasTransfer(),
                         TEXT("clear waypoint clears both legs"));
        }
    }
    SetTestShot(TEXT("waylater"));
    expectResult(Bikes.stage == 1 && bReturnLater && !TrackingRecovery() && !bSandbox,
                 TEXT("K postpones a real recovery"));
    const auto parkedOutside = Sim->cars[nl::BikeFleet::own].pose;
    const auto later = SaveText();
    expectResult(LoadText(later) && CanPauseRecovery() && bReturnLater && !TrackingRecovery() &&
                     Bikes.stage == 1,
                 TEXT("paused recovery reloads"));
    Sandbox();
    expectResult(!bReturnLater && !Bikes.onQuest(), TEXT("roam leaves the vehicle quest behind"));
    Sandbox();
    expectResult(bReturnLater && Bikes.stage == 1 && !bSandbox, TEXT("return from roam still postponed"));
    SendTo({-1527.34, 253.46}, -0.14, 0.055);
    UpdateMission();
    Interact();
    expectResult(Page == ENLPage::Photo && bPausedStory && Bikes.stage == 1,
                 TEXT("group photo allowed during recovery"));
    Open(ENLPage::Play);
    BikeAction(nl::ui::Bikes);
    BikeAction(nl::ui::OwnBike);
    BikeAction(nl::ui::ToggleRecovery);
    UpdateMission();
    expectResult(TrackingRecovery() && Goal.IsSet && (Goal.Location - parkedOutside.p).len() < 0.1,
                 TEXT("K resumes the original retrieval destination"));
    SendTo(parkedOutside.p - nl::front(parkedOutside.ang) * 1.54, parkedOutside.ang, parkedOutside.h);
    Interact();
    BikeAction(nl::ui::ToggleRecovery);
    expectResult(Sim->driving == nl::BikeFleet::own && Bikes.stage == 2 && TrackingRecovery() &&
                     !CanPauseRecovery(),
                 TEXT("cannot lose instructions while pushing"));
    Interact();
    UpdateMission();
    BikeAction(nl::ui::ToggleRecovery);
    expectResult(Sim->driving < 0 && bReturnLater && Bikes.onQuest(),
                 TEXT("may postpone again after putting the bike down"));
    SetTestShot(TEXT("waypair"));
    expectResult(Page == ENLPage::Scan && ScanId == 12 && SharedChoice() == 12 && TrackedBike == 12,
                 TEXT("an indicated bike remains selected at the rack"));
    BikeResult(Bikes.scan(*Sim, ScanId, false));
    BikeAction(nl::ui::UnlockBike);
    expectResult(Sim->driving == 12 && TrackedBike < 0 && !bFoundBike && Page == ENLPage::Play,
                 TEXT("scan and ride the indicated bicycle even beside other vehicles"));
    Start(true);
    const auto rack = Sim->cars[12].pose;
    SendTo(rack.p + nl::front(rack.ang) * 1.42, nl::turn(rack.ang + nl::halfTurn), rack.h);
    MarkBike(12);
    Open(ENLPage::Play);
    UpdateMission();
    expectResult(TrackedBike == 12 && bFoundBike && Pin.IsSet,
                 TEXT("reach marker without forgetting its exact id"));
    Bikes.slots[12].borrowed = 10.0;
    UpdateMission();
    expectResult(!Pin.IsSet && TrackedBike < 0 && !bFoundBike && SharedChoice() != 12,
                 TEXT("reassign after a marked bike leaves"));
    Start(true);
    SendTo({-1359.0, 365.0}, -0.13, 0.055);
    PassedGate = 1;
    Pin = {Sim->player.p, TEXT("其他楼层"), Sim->player.h + 5.0, true};
    UpdateMission();
    RouteUpdate();
    expectResult(Pin.IsSet, TEXT("same map coordinate on a different floor is not arrival"));
    ClearPin();
}
