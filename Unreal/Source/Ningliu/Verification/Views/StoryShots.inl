// Render each page through the same act, camera and world adapters as the player.
if (Shot.StartsWith(TEXT("issue"))) {
    SendTo({-1527.34, 253.46}, -0.14, 0.055);
    PassedGate = 1;
    QuestStep = 3;
    bHUD = true;
    RecordVisit(nl::Footprint::GroupPhoto);
    Sim->skytime = 1058.0;
    WeatherMode = 1;
    Weather = TargetWeather = 0.03;
    ToastTime = 0.0;
    const bool rainRun = Shot.Contains(TEXT("rain"));
    auto enter = [&](int place, nl::V location, double angle = 0.0) {
        const auto at = nl::teachingSite(place).outside();
        SendTo(at.p, at.ang, at.h);
        EnterSchool(place);
        if (School.site != place) {
            UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD issue missing door %d"), place);
            return;
        }
        School.pos = location;
        School.smoothHeight = School.ground(location);
        ViewYaw = School.facing = nl::turn(School.building().yaw + angle);
        ViewPitch = -0.119;
        School.sync(*Sim);
        bFirst = Shot.Contains(TEXT("first"));
        ToastTime = 0.0;
    };
    if (Shot == TEXT("issuephone")) {
        Open(ENLPage::Phone);
        return;
    }
    if (Shot == TEXT("issuemap")) {
        UpdateMission();
        Open(ENLPage::Map);
        return;
    }
    if (Shot == TEXT("issueletter")) {
        Act(nl::ui::Letters);
        return;
    }
    if (Shot.Contains(TEXT("keys"))) {
        enter(nl::commons::home, nl::commons::stop(1), 1.27);
        if (Shot.Contains(TEXT("plan")))
            Act(nl::ui::Directory);
        else if (Shot.Contains(TEXT("offer")))
            Interact();
        return;
    }
    Edition.choose(1);
    if (Shot.Contains(TEXT("frame"))) {
        enter(nl::commons::home, nl::commons::stop(1), 1.33);
        Interact();
        return;
    }
    Edition.choose(1);
    if (Shot.Contains(TEXT("dish"))) {
        enter(nl::commons::dining, nl::commons::buy(2), 0.01);
        if (Shot.Contains(TEXT("plan")))
            Act(nl::ui::Directory);
        else
            Interact();
        return;
    }
    Edition.choose(2);
    if (Shot.Contains(TEXT("table"))) {
        enter(nl::commons::dining, nl::commons::eat(), -0.13);
        if (Shot.Contains(TEXT("plan")))
            Act(nl::ui::Directory);
        if (Shot.Contains(TEXT("sit")))
            Interact();
        return;
    }
    Edition.choose(int(rainRun));
    if (Shot.Contains(TEXT("lights"))) {
        Sim->skytime = 1326.0;
        enter(nl::commons::home, nl::commons::stop(1), 1.284);
        if (Shot.Contains(TEXT("dim")))
            SchoolAction(nl::ui::ToggleRoomLight);
        if (Shot.Contains(TEXT("plan")))
            Act(nl::ui::Directory);
        if (Shot.Contains(TEXT("confirm")))
            Interact();
        return;
    }
    Edition.wake(1);
    Sim->skytime = 537.0;
    const auto temp = nl::WeatherReading{511, 1, 19, 242, 0, 3};
    const auto field = bTrailer && FilmReading.valid() && !rainRun
                           ? FilmReading
                           : nl::WeatherReading{556, 7, 36, 249, rainRun ? 1254 : 0, rainRun ? 8 : 4};
    Edition.gather({true, 4, temp, {}});
    if (Shot == TEXT("issuesurvey")) {
        const auto at = nl::WeatherNotebook::site(Edition.station()).spot;
        SendTo(at.p, at.ang, at.h);
        Sim->skytime = 591.0;
        Weather = TargetWeather = 0.39;
        WeatherMode = 2;
        UpdateMission();
        Act(nl::ui::Observation);
        Act(nl::ui::StartReading);
        return;
    }
    if (Shot.Contains(TEXT("report"))) {
        Act(nl::ui::Letters);
        return;
    }
    Edition.gather({true, 4, temp, field});
    if (Shot.Contains(TEXT("copy"))) {
        Act(nl::ui::Letters);
        return;
    }
    Edition.choose(Edition.correct());
    if (Shot.Contains(TEXT("proof"))) {
        Act(nl::ui::Letters);
        if (Shot.Contains(TEXT("wrong")))
            Act(nl::ui::FirstStoryChoice + (Edition.correct() + 1) % 3);
        return;
    }
    Edition.choose(Edition.correct());
    if (Shot == TEXT("issuetitle")) {
        Act(nl::ui::Letters);
        return;
    }
    Edition.choose(rainRun ? 1 : 0);
    Sim->skytime = 1049.0;
    if (Shot.Contains(TEXT("reunion"))) {
        Interact();
        return;
    }
    Edition.handOut(1049);
    if (Shot.Contains(TEXT("final"))) {
        PlayFinale(false);
        PhaseSeconds = Shot.Contains(TEXT("wide")) ? 12.4 : Shot.Contains(TEXT("near")) ? 5.1 : 1.0;
    } else if (Shot.Contains(TEXT("print"))) {
        enter(nl::commons::home, {0.278, -1.31}, 0.92);
        ViewPitch = -0.282;
    } else if (Shot.Contains(TEXT("archive"))) {
        Act(nl::ui::RereadLetters);
        Act(nl::ui::PreviousLetter);
    } else
        Act(nl::ui::Letters);
    return;
}
