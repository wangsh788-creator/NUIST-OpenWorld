// CampusInput.cpp, file scope. The notebook can be browsed while travelling,
// but the instrument rechecks the actual location before measuring and saving.
nl::ObservationContext ANingliuMode::ObservationContext() const {
    int lessons = 0;
    for (int id = 0; id < nl::CampusLessons::optics; ++id)
        if (WeatherLessons.entry(id).completed())
            lessons |= 1 << id;
    const bool walk = bGameStarted && Sim && !bRide && !Line.state.aboard && !Flight.flying &&
                      !School.active() && Sim->driving < 0 && Sim->onFloor && !Sim->inWater &&
                      !Bikes.toss.active() && !Record.pending() && !Court.active() && !Sports.active() &&
                      !Track.active() && !Action.posing() && !Bump.active() && StationPath < 0 &&
                      !Sim->metro.inside() && !Sim->metro.live();
    const auto position = bRide && Train ? Train->car() : Sim ? Sim->focus() : nl::Pose{};
    return {position, CurrentTime(), Weather, WorldTime, lessons, walk};
}

void ANingliuMode::FieldRoute() {
    const int id = FieldBook.tracked();
    if (!nl::WeatherNotebook::valid(id) || Contacts.tracked() >= 0 || !SideGuideAllowed())
        return;
    const auto& station = nl::WeatherNotebook::site(id);
    Goal = {station.spot.p, FString(UTF8_TO_TCHAR(station.name)), station.spot.h, true};
    QuestLine = FString::Printf(TEXT("%s观测  ·  %s"), UTF8_TO_TCHAR(nl::WeatherNotebook::instrument(id)),
                                UTF8_TO_TCHAR(station.name));
}

void ANingliuMode::FieldTrackContact(int code) {
    // Explicit choices win. An automatic first-invitation tracker should
    // leave the current instrument route intact.
    if ((code == nl::ui::TrackContact || code == nl::ui::ToggleContactTracking) && Contacts.tracked() >= 0)
        FieldBook.track(-1);
    else if ((code == nl::ui::FirstInvitation || code == nl::ui::SecondInvitation) && FieldBook.tracked() >= 0)
        Contacts.track(-1);
}

void ANingliuMode::ObserveAction(int code) {
    using Result = nl::ObservationAction;
    if (!Sim || !bGameStarted)
        return;
    if (code == nl::ui::Observation) {
        if (Page != ENLPage::Play && Page != ENLPage::Phone)
            return;
        FieldUI.open(FieldBook, ObservationContext());
        ToastTime = 0.0;
        Open(ENLPage::Observation);
        return;
    }
    if (Page != ENLPage::Observation || code < nl::ui::FirstStation || code > nl::ui::ObservationEnd)
        return;
    const auto result = FieldUI.act(code, FieldBook, ObservationContext());
    if (result == Result::Ignored)
        return;
    Hover = -1;
    Clicks.Reset();
    if (result == Result::Go) {
        Contacts.track(-1);
        Open(ENLPage::Play);
        if (!SideGuideAllowed())
            Note(TEXT("已标出观测点，原导航优先。按 M 查看蓝色站号。"), 3.7);
    } else if (result == Result::Close) {
        Open(ENLPage::Play);
        return;
    }
    // Enter and the submit button share the receipt transition, not a command id.
    if (result == Result::Save && FieldUI.view() == nl::ObservationView::Receipt)
        ClubResult(2);
    if (result == Result::Save || result == Result::Go) {
        Scene.Sound(TEXT("stamp"), 0.27 * SoundVolume);
        if (!bSandbox && !Save(false))
            Note(TEXT("笔记暂留在本次游戏，旅程写入失败。请按 F6 重试。"), 5.0);
    }
}
