// Only reachable via CampusValidation's isolated -NingTest -NingVerify flow.
{
    using GuideFocus = nl::handbook::Focus;
    SetTestShot(TEXT("manual1"));
    expectResult(Page == ENLPage::Help && PageChoice == 0 && Handbook.focus == GuideFocus::Map,
                 TEXT("handbook map chapter"));
    const auto remembered = MapCenter;
    const double worldAtOpen = WorldTime, clockAtOpen = CurrentTime();
    for (int i = 0; i < 5; ++i)
        Act(nl::ui::NextChapter);
    expectResult(PageChoice == 0, TEXT("handbook five chapters wrap"));
    Act(nl::ui::PreviousChapter);
    expectResult(PageChoice == 4, TEXT("handbook previous wraps"));
    Act(nl::ui::SuggestedChapter);
    expectResult(PageChoice == 0, TEXT("handbook returns to relevant tab"));
    Act(nl::ui::ToggleSandbox);
    Act(nl::ui::Camera);
    Act(nl::ui::Bag);
    Act(nl::ui::RideMetro);
    AdvanceGameplay(0.1, {});
    expectResult(Page == ENLPage::Help && !bSandbox && WorldTime == worldAtOpen && CurrentTime() == clockAtOpen,
                 TEXT("manual ignores stale game actions"));
    Act(nl::ui::CloseHandbook);
    expectResult(Page == ENLPage::Map && std::abs(MapSize - 1217.0) < 0.01 &&
                     (remembered - MapCenter).size2() < 0.01,
                 TEXT("manual keeps custom map settings"));
    SetTestShot(TEXT("manual2"));
    Act(nl::ui::CloseHandbook);
    expectResult(Page == ENLPage::Contacts && ContactUI.id() == 0, TEXT("manual returns to same roommate"));
    SetTestShot(TEXT("manual3"));
    expectResult(Page == ENLPage::Help && PageChoice == 2 && bRide, TEXT("manual selects S8 controls"));
    Act(nl::ui::CloseHandbook);
    expectResult(Page == ENLPage::Play && bRide, TEXT("manual returns from S8 without alighting"));
    SetTestShot(TEXT("manual4"));
    const auto frozenReading = FieldUI.reading();
    expectResult(Page == ENLPage::Help && PageChoice == 3 && Handbook.focus == GuideFocus::Measure,
                 TEXT("manual recognizes active gauge"));
    Act(nl::ui::LastChapter);
    Act(nl::ui::CloseHandbook);
    expectResult(Page == ENLPage::Observation && FieldUI.reading() == frozenReading &&
                     FieldUI.view() == nl::ObservationView::Measure,
                 TEXT("manual retains weather sample"));
    SetTestShot(TEXT("manual5"));
    Act(nl::ui::CloseHandbook);
    expectResult(Page == ENLPage::Play && Sports.aiming() && !Sports.holding() && Sports.taken == 0,
                 TEXT("manual safely cancels held shot"));
    SetTestShot(TEXT("manualphoto"));
    expectResult(Page == ENLPage::Help && Handbook.focus == GuideFocus::Portrait,
                 TEXT("manual recognizes group frame"));
    Act(nl::ui::CloseHandbook);
    expectResult(Page == ENLPage::Photo && PortraitFriends.choice == 4 && PortraitFriends.animation == 2 &&
                     Portrait(),
                 TEXT("manual keeps photo companions and pose"));
    SetTestShot(TEXT("manualclass"));
    Act(nl::ui::CloseHandbook);
    expectResult(Page == ENLPage::Lesson && WeatherClass.view() == nl::LessonView::Question && School.seat >= 0,
                 TEXT("manual retains open question and seat"));
    SetTestShot(TEXT("manualbus"));
    expectResult(Page == ENLPage::Help && PageChoice == 2 && Line.state.aboard, TEXT("manual on E1"));
    Act(nl::ui::CloseHandbook);
    expectResult(Page == ENLPage::Play && Line.state.aboard, TEXT("manual preserves E1 passenger"));
    SetTestShot(TEXT("manualdorm"));
    expectResult(Handbook.focus == GuideFocus::Dorm && PageChoice == 3, TEXT("manual finds dorm bed controls"));
    Act(nl::ui::CloseHandbook);
    expectResult(School.site == nl::commons::home && Page == ENLPage::Play, TEXT("manual remains in dorm"));
    SetTestShot(TEXT("manualplan"));
    Act(nl::ui::CloseHandbook);
    expectResult(Page == ENLPage::Directory && School.site == nl::commons::dining,
                 TEXT("manual preserves dining plan"));
    SetTestShot(TEXT("manualreport"));
    expectResult(Page == ENLPage::Help && Handbook.focus == GuideFocus::Report,
                 TEXT("manual explains second trip"));
    const int tripChoice = Edition.route;
    Act(nl::ui::ChangeFieldSite);
    Act(nl::ui::Letters);
    Act(nl::ui::RereadLetters);
    expectResult(Page == ENLPage::Help && Edition.route == tripChoice,
                 TEXT("manual ignores stale story controls"));
    Act(nl::ui::CloseHandbook);
    expectResult(Page == ENLPage::Story && StoryPanel == 0, TEXT("manual restores issue correspondence"));
    SetTestShot(TEXT("manualproof"));
    Act(nl::ui::CloseHandbook);
    expectResult(Page == ENLPage::Story && StoryPanel == 1 && bStoryMistake,
                 TEXT("manual retains proof correction"));
    SetTestShot(TEXT("manualfinal"));
    Act(nl::ui::CloseHandbook);
    expectResult(InFinale() && std::abs(PhaseSeconds - 5.1) < 0.01, TEXT("manual restores exact finale time"));
    SetTestShot(TEXT("manualdue"));
    Act(nl::ui::CloseHandbook);
    expectResult(Page == ENLPage::TransitCard && Sim->metro.arrears == 2, TEXT("manual never charges account"));
    SetTestShot(TEXT("manualvault"));
    const double vaultAtOpen = Sim->traversal.u;
    AdvanceGameplay(0.1, {});
    Act(nl::ui::CloseHandbook);
    expectResult(Page == ENLPage::Play && Sim->traversal.active() && Sim->traversal.u == vaultAtOpen,
                 TEXT("manual freezes airborne state"));
    SetTestShot(TEXT("manualpause"));
    Act(nl::ui::CloseHandbook);
    expectResult(Page == ENLPage::Pause, TEXT("manual leaves pause intact"));
    SetTestShot(TEXT("manualhome"));
    Act(nl::ui::CloseHandbook);
    expectResult(Page == ENLPage::Home && !bGameStarted, TEXT("manual preserves title screen"));
    Start(true);
}
