// The journey remains independent of the selected props and scheduled bus.
{
    nl::bag_save::Verify(expectResult);
    for (int gender : {0, 1}) {
        Start(true);
        SendTo({-1526.92, 254.18}, -2.78, 0.055);
        Person.Gender = gender;
        ApplyLook();
        for (int id = 1; id <= 8; ++id)
            for (int mode : {1, 2}) {
                Act(nl::ui::Bag);
                Act(nl::ui::FirstItem + (id - 1));
                Act(nl::ui::Handheld + (mode - 1));
                Act(nl::ui::ConfirmBag);
                Act(nl::ui::CloseBag);
                expectResult(Bag.item() == id && Bag.mode() == mode && BagVisibleAllowed(),
                             TEXT("bag menu equipping each prop"));
                for (bool first : {false, true}) {
                    bFirst = first;
                    UpdateVisuals(1.0 / 60);
                    const bool show = !first || mode == 1;
                    expectResult(
                        Carry.Root && Carry.Root->IsVisible() == show &&
                            (!show || (!Carry.Root->GetComponentTransform().ContainsNaN() &&
                                       FVector::Dist(Carry.Root->GetComponentLocation(),
                                                     People[gender].Root->GetComponentLocation()) < 203.0)),
                        TEXT("prop follows the selected avatar and first-person state"));
                }
            }
        bFirst = false;
        Bag.equip(4, 1);
        Bag.assign(1, {4, 1});
        const auto saved = Bag.values();
        Act(nl::ui::Bag);
        Act(nl::ui::LastItem);
        Act(nl::ui::BagBack);
        expectResult(Bag.values() == saved && Page == ENLPage::Play,
                     TEXT("only applying a preview changes an item"));
        Sandbox();
        Bag.equip(6, 2);
        Sandbox();
        expectResult(!bSandbox && Bag.values() == saved && Person.Gender == gender,
                     TEXT("sandbox prop isolation"));
        Sim->inWater = true;
        UpdateVisuals(1.0 / 60);
        expectResult(!Carry.Root->IsVisible() && Bag.values() == saved, TEXT("water hides and keeps prop"));
        Sim->inWater = false;
        UpdateVisuals(1.0 / 60);
        expectResult(Carry.Root->IsVisible(), TEXT("temporary exclusion ends"));
    }
    Start(true);
    if (expectResult(nl::busui::ready(Line) && BusLook.Coach.Root && BusLook.Driver.Root,
                     TEXT("E1 route and driver ready"))) {
        for (int i = 0; i < 6; ++i) {
            Start(true);
            const auto start = Line.stops[i].curb;
            const int dest = (i + 1) % 6;
            SendTo(start.p, start.ang, start.h);
            Bag.equip(4, 1);
            expectResult(BusLook.Sites[i].stop == i && nl::busui::context(*this).stop == i,
                         TEXT("E1 stop has shelter and safe access"));
            Line.restore({Line.stops[i].arrival + 1.0});
            Act(nl::busui::action);
            frame(1.0 / 60);
            if (!expectResult(Line.state.aboard && bFirst && !BagVisibleAllowed() && !ActionsAllowed() &&
                                  !bRide && (Sim->player.p - Line.seat().p).size2() < 0.001,
                              TEXT("E1 normal pickup and seat")))
                continue;
            UpdateVisuals(1.0 / 60);
            UpdateCamera(1.0 / 60);
            expectResult(!SmoothEye.ContainsNaN() && !Carry.Root->IsVisible(),
                         TEXT("bus eye and temporary prop hide"));
            Act(nl::busui::view);
            UpdateVisuals(1.0 / 60);
            UpdateCamera(1.0 / 60);
            expectResult(!bFirst && People[Person.Gender].Root->IsVisible() && !SmoothEye.ContainsNaN(),
                         TEXT("E1 outside view"));
            Open(ENLPage::Map);
            Act(nl::busui::fit);
            Act(nl::busui::stopBase + dest);
            const auto before = Line.state;
            frame(0.78);
            expectResult(BusUI.open && Line.state.phase == before.phase && before.requested &&
                             before.exitStop == dest,
                         TEXT("map halts bus and requests next stop"));
            Open(ENLPage::Play);
            const auto trip = SaveText();
            Act(nl::busui::action);
            expectResult(!Line.state.aboard && Line.nearStop(Sim->player) == i && BagVisibleAllowed(),
                         TEXT("leave open E1 doors"));
            expectResult(LoadText(trip) && Line.state.aboard && Line.state.requested &&
                             Line.state.exitStop == dest &&
                             std::abs(before.phase - Line.state.phase) < 0.0001 && Bag.item() == 4 && !bFirst,
                         TEXT("restore passenger and reservation"));
            Sandbox();
            FreeWarp({{-1526.92, 254.18}, 0.055, 0.0}, -1);
            expectResult(bSandbox && !Line.state.aboard && !Line.state.requested,
                         TEXT("warp releases a passenger"));
            Sandbox();
            expectResult(!bSandbox && Line.state.aboard && Line.state.exitStop == dest,
                         TEXT("story restores E1 seat after roam"));
            const int fareBeforeRide = Sim->metro.balance;
            Sandbox();
            if (i % 2)
                Act(nl::ui::Roam);
            Act(nl::ui::RideMetro);
            frame(0.05);
            expectResult(bSandbox && Page == ENLPage::Play && bRide && !Line.state.aboard &&
                             !Line.state.requested && Line.state.waiting < 0 && Sim->metro.inside() &&
                             Sim->metro.site == -1,
                         TEXT("both free ride shortcuts transfer E1 rider exclusively to S8"));
            Sandbox();
            expectResult(!bSandbox && !bRide && Line.state.aboard && Line.state.exitStop == dest &&
                             Sim->metro.balance == fareBeforeRide && !Sim->metro.inside(),
                         TEXT("F5 restores seat, fare and booking after S8"));
            const double budget = Line.eta(dest) + 14.0;
            for (int k = 0; k < int(budget * 24.0) && Line.state.aboard; ++k)
                frame(1.0 / 24);
            expectResult(!Line.state.aboard && Line.nearStop(Sim->player) == dest && Sim->onFloor &&
                             BagVisibleAllowed(),
                         TEXT("arrive at reserved platform"));
            Line.restore({Line.stops[i].arrival + 1.0});
            Act(nl::busui::action);
            const FString waiting = SaveText();
            expectResult(Line.state.waiting == dest && LoadText(waiting) && Line.state.waiting == dest,
                         TEXT("queue restored at right platform"));
            Sandbox();
            Act(nl::ui::Roam);
            Act(nl::ui::RideMetro);
            expectResult(bRide && Line.state.waiting < 0 && !Line.state.aboard,
                         TEXT("rail transfer cancels E1 queue immediately"));
            Sandbox();
            expectResult(!bSandbox && !bRide && Line.state.waiting == dest,
                         TEXT("F5 restores queued passenger"));
            Act(nl::busui::skip);
            expectResult(Line.state.aboard && Line.currentStop() == dest, TEXT("skip wait advances only E1"));
            Act(nl::busui::action);
            Line.restore({Line.stops[i].arrival + 1.0});
            Act(nl::busui::action);
            Sim->player.p = start.p;
            frame(0.035);
            expectResult(!Line.state.aboard && Line.state.waiting < 0, TEXT("walking away ends queue"));
        }
        const FString current = SaveText();
        TSharedPtr<FJsonObject> tamper;
        if (FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(current), tamper) && tamper) {
            for (int variant : {0, 1, 2}) {
                TArray<TSharedPtr<FJsonValue>> bad;
                for (double value : {0.1, -1.0, 1.0, 1.0, variant == 0 ? 8.0 : variant == 1 ? 2.5 : -1.0, 1.0})
                    bad.Add(MakeShared<FJsonValueNumber>(value));
                tamper->SetArrayField(TEXT("eastLoop"), bad);
                FString data;
                FJsonSerializer::Serialize(tamper.ToSharedRef(), TJsonWriterFactory<>::Create(&data));
                expectResult(LoadText(data) && !Line.state.aboard && !Line.state.requested,
                             TEXT("invalid optional E1 state rejected"));
            }
        }
    }
    Start(true);
    EnableFreedom();
    const nl::V poseStart{-1527.86, 261.85};
    SendTo(poseStart, -2.78, City.ground(poseStart).h);
    Act(nl::ui::FirstPose + 2);
    frame(0.05);
    expectResult(Sim->posture.active(), TEXT("low stance before roaming panel"));
    Act(nl::ui::Roam);
    Act(nl::ui::RideMetro);
    expectResult(bRide && !Line.state.aboard && !Sim->posture.active(),
                 TEXT("rail transfer clears a low stance"));

    Start(true);
}
