{
    using FMode = nl::sports::Mode;
    using FCall = nl::sports::Call;
    SetTestShot(TEXT("pitchgoal"));
    expectResult(Sports.mode == FMode::Penalty && Sports.goals == 1 && Sports.score == 2,
                 TEXT("Fengyun corner reward"));
    SportView.Draw(*this);
    expectResult(SportView.Ball && SportView.Ball->IsVisible() && SportView.Rival.Root &&
                     SportView.Rival.Root->IsVisible(),
                 TEXT("football and keeper live"));
    for (const auto tag : {TEXT("pitcheastgoal"), TEXT("pitcheastsouthgoal"),
                           TEXT("pitchwestgoal"), TEXT("pitchwestsouthgoal")}) {
        SetTestShot(tag);
        const auto site = FString(tag).Contains(TEXT("east")) ? nl::sports::Site::East : nl::sports::Site::West;
        expectResult(Sports.field.site == site && Sports.mode == FMode::Penalty && Sports.goals == 1 &&
                         Sports.score == 2 && Sports.end == (FString(tag).Contains(TEXT("south")) ? -1 : 1),
                     TEXT("east and west goals both ways"));
    }
    SetTestShot(TEXT("pitchmainsouthsave"));
    expectResult(Sports.call == FCall::Save && Sports.goals == 0, TEXT("main pitch keeper save"));
    SetTestShot(TEXT("pitchweave"));
    SportView.Draw(*this);
    expectResult(Sports.mode == FMode::Weave && SportView.Cones[9] && SportView.Cones[9]->IsVisible(),
                 TEXT("all slalom cones visible"));
    SetTestShot(TEXT("pitchdashfinish"));
    SportView.Draw(*this);
    expectResult(Sports.finished() && Sports.passed == 4 && Sports.records.sprint > 15.0 &&
                     Sports.records.sprint < 16.0,
                 TEXT("sprint completed"));
    expectResult(SportView.Ball && !SportView.Ball->IsVisible() && SportView.Cones[0] &&
                     !SportView.Cones[0]->IsVisible(),
                 TEXT("old props hidden"));
    FieldAction(0);
    SportView.Draw(*this);
    expectResult(!Sports.active() && SportView.Rival.Root && !SportView.Rival.Root->IsVisible(),
                 TEXT("sport exit hides character"));
    Start(true);
    SendTo(nl::feng::origin, -nl::feng::siteAngle, nl::feng::deck);
    const FString emptyField = SaveText();
    expectResult(FieldAction(0) && Sports.mode == FMode::Free && !Court.active() && !Track.active(),
                 TEXT("on foot field entry"));
    SportKeys = {true, true, false, 0.0};
    frame(1.0 / 60.0);
    expectResult(Sports.holding(), TEXT("held kick"));
    Open(ENLPage::Pause);
    Open(ENLPage::Play);
    frame(1.0 / 60.0);
    expectResult(Sports.aiming() && !Sports.holding() && !Sports.taken, TEXT("menu release does not kick"));
    expectResult(!ActionsAllowed() && !BagVisibleAllowed() && !CanPortrait() && !SideGuideAllowed() &&
                     PostureStatus(2) == nl::PostureAccess::Busy,
                 TEXT("field controls own the player"));
    FieldBook.track(4);
    Sports.records = nl::sports::Records::fromArchive(7.0, 9.0, 10.8, 12.36, 15.48, 2.0, 4.0, 17.2, 19.0);
    const FString withSport = SaveText();
    Sports.records = {};
    FieldBook.reset();
    expectResult(LoadText(withSport, true) && Sports.records.sprint == 0.0 && Sports.active() &&
                     FieldBook.tracked() == -1,
                 TEXT("validation leaves live sport untouched"));
    expectResult(LoadText(withSport) && !Sports.active() && Sports.records.penalty[1] == 9 &&
                     Sports.records.penalty[2] == 2 && Sports.records.penalty[3] == 4 &&
                     std::abs(Sports.records.weave[2] - 17.2) < .0001 && Sports.records.weave[3] == 19.0 &&
                     FieldBook.tracked() == 4 && std::abs(Sports.records.weave[0] - 10.8) < 0.0001 &&
                     std::abs(Sports.records.sprint - 15.48) < 0.0001,
                 TEXT("restore field records only"));
    TSharedPtr<FJsonObject> fieldJson;
    if (expectResult(FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(withSport), fieldJson) &&
                         fieldJson.IsValid(),
                     TEXT("field sample parses"))) {
        fieldJson->SetNumberField(TEXT("fengSprintPB"), 4.0);
        FString brokenScore;
        expectResult(FJsonSerializer::Serialize(fieldJson, TJsonWriterFactory<>::Create(&brokenScore)) &&
                         LoadText(brokenScore) && Sports.records.sprint == 0.0 &&
                         Sports.records.penalty[0] == 7 && Sports.records.penalty[1] == 9 &&
                         Sports.records.weave[1] > 12.0 && FieldBook.tracked() == 4,
                     TEXT("invalid dash does not discard healthy records"));
    }
    expectResult(LoadText(emptyField) && Sports.records.sprint == 0.0 && Sports.records.penalty[0] == 0 &&
                     FieldBook.tracked() == -1,
                 TEXT("existing save without sport fields"));
    const auto windSite = nl::WeatherNotebook::site(5).spot;
    SendTo(windSite.p, windSite.ang, windSite.h);
    expectResult(FieldAction(0) && Sports.mode == FMode::Free && Sports.field.site == nl::sports::Site::Main,
                 TEXT("main field shares a weather station"));
    Open(ENLPage::Phone);
    Act(nl::ui::Observation);
    Act(nl::ui::LastStation);
    Act(nl::ui::StartReading);
    expectResult(Page == ENLPage::Observation && FieldUI.view() == nl::ObservationView::Route &&
                     !FieldBook.records() && !ObservationContext().onFoot,
                 TEXT("browse but do not collect during play"));
    Act(nl::ui::CloseObservation);
    FieldAction(0);
    Act(nl::ui::Observation);
    Act(nl::ui::StartReading);
    expectResult(FieldUI.view() == nl::ObservationView::Measure && FieldUI.id() == 5,
                 TEXT("wind meter available after H"));
    if (FieldUI.view() == nl::ObservationView::Measure) {
        Act(nl::ui::FirstDirection + FieldUI.answer());
        Act(nl::ui::SubmitReading);
    }
    expectResult(FieldBook.records() == 1 && FieldUI.view() == nl::ObservationView::Receipt,
                 TEXT("field observation submitted"));
    Act(nl::ui::CloseObservation);
    Sports.records.restore(8.0, 7.0, 11.0, 13.0, 15.0);
    if (VerificationSlots.IsEmpty() && FieldAction(0)) {
        Sandbox();
        expectResult(bSandbox && !Sports.active() && Sports.records.sprint == 0.0,
                     TEXT("F5 interrupts drill without stats leaking"));
        if (bSandbox) {
            FieldBook.reset();
            Sports.records.restore(1.0, 3.0, 9.0, 11.0, 17.0);
            Sandbox();
            expectResult(!bSandbox && !Sports.active() && Sports.records.sprint == 15.0 &&
                             FieldBook.records() == 1 && FieldBook.entry(5).seen(),
                         TEXT("F5 restores both side activities"));
        }
    }
    EnableFreedom();
    Sports.records.restore(5.0, 4.0, 11.0, 12.0, 16.0);
    expectResult(!SaveText().Contains(TEXT("fengSprintPB")), TEXT("roam scores stay isolated"));
    Open(ENLPage::Map);
    const nl::V previousCenter = MapCenter;
    const double previousSize = MapSize;
    Act(nl::ui::MapSports);
    expectResult(Page == ENLPage::Map && bSportsMap && MapSize > 2100, TEXT("sports map tab"));
    for (int code : {nl::ui::EastBasket, nl::ui::WenBasket, nl::ui::WestBasket, nl::ui::FengBasket,
                     nl::ui::GymBasket, nl::ui::EastPitch, nl::ui::WestPitch, nl::ui::MainPitch, nl::ui::FengFootball}) {
        const auto delta = Destination(code - nl::ui::FirstDestination).p - MapCenter;
        expectResult(std::abs(delta.x) < MapSize * 0.46 && std::abs(delta.z) < MapSize * 0.265,
                     TEXT("all venues in view"));
    }
    Act(nl::ui::MapCampus);
    expectResult(!bSportsMap && MapSize == previousSize && (MapCenter - previousCenter).size2() < .01,
                 TEXT("restored map centre and zoom"));
    for (int code : {nl::ui::EastBasket, nl::ui::WenBasket, nl::ui::WestBasket, nl::ui::FengBasket,
                     nl::ui::GymBasket}) {
        Act(nl::ui::MapSports);
        Act(code);
        expectResult(Page == ENLPage::Play && !Flight.flying && nl::CourtPlay::available(Sim->player),
                     TEXT("basketball map target on a playable floor"));
        FreeAction(nl::ui::Basketball);
        expectResult(Court.active(), TEXT("map to shooting practice"));
        if (Court.active())
            FreeAction(nl::ui::Basketball);
        Open(ENLPage::Map);
    }
    for (int code : {nl::ui::EastPitch, nl::ui::WestPitch, nl::ui::MainPitch}) {
        Act(nl::ui::MapSports);
        Act(code);
        const auto site = nl::sports::Field::here(Sim->player);
        expectResult(Page == ENLPage::Play && !Flight.flying && FieldAction(0) && Sports.mode == FMode::Free &&
                         Sports.field.site == site && site != nl::sports::Site::Away,
                     TEXT("map to football practice"));
        if (Sports.active())
            FieldAction(0);
        Open(ENLPage::Map);
    }
    Act(nl::ui::MapCampus);
    expectResult(!bSportsMap, TEXT("campus map tab"));
    for (int code : {nl::ui::Garden, nl::ui::Pool, nl::ui::Theatre}) {
        Act(code);
        expectResult(!Flight.flying && Sim->onFloor && !Sim->inWater, TEXT("map landmark on pavement"));
    }
    Act(nl::ui::FengFootball);
    expectResult(FieldAction(0) && Sports.mode == FMode::Free, TEXT("map football shortcut"));
    FreeAction(nl::ui::RideMetro);
    expectResult(bRide && !Sports.active() && Sports.records.sprint == 16.0,
                 TEXT("S8 ends sport without losing local records"));
    Act(nl::ui::FengSprint);
    expectResult(FieldAction(0) && Sports.mode == FMode::Sprint && !bRide, TEXT("map sprint shortcut from S8"));
    EnterSchool(0);
    expectResult(!Sports.active() && School.active(), TEXT("direct classroom entry clears running state"));
    SetTestShot(TEXT("observenotes"));
    expectResult(FieldBook.completed() == 6 && Page == ENLPage::Observation &&
                     FieldUI.view() == nl::ObservationView::Notes,
                 TEXT("complete notebook replay after switching out of sport"));
    UE_LOG(LogTemp, Display, TEXT("N219 VERIFY sports=football+sprint observations=%d errors=%d"),
           int(FieldBook.completed()), Errors);
    Start(true);
}
