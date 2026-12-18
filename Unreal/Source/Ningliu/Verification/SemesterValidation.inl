// Exercise the in-game phone commands, not a second path for test actions.
{
    namespace key = nl::desk;
    using Stop = nl::term::Stop;
    auto visit = [&](Stop target) {
        const auto& spot = nl::term::place(target);
        SendTo({spot.x, spot.z}, 0, spot.height);
        expectResult(CampusStop() == target && !City.blocked(Sim->player.p, spot.height, 0.34, 1.8),
                     TEXT("semester marker is on a walkable approach"));
    };
    const auto reloadTerm = [&] {
        const FString state = SaveText();
        return Semester.valid(int(CurrentTime())) && LoadText(state, true) && LoadText(state) &&
               Page == ENLPage::Play && Semester.valid(int(CurrentTime()));
    };
    SetTestShot(TEXT("termphone"));
    Act(key::Open);
    expectResult(Page == ENLPage::Semester && Desk.fromPhone, TEXT("semester via phone"));
    Act(key::Back);
    expectResult(Page == ENLPage::Phone, TEXT("semester back returns to phone"));
    for (int i = 0; i < int(Stop::None); ++i)
        visit(Stop(i));

    SetTestShot(TEXT("termconflict"));
    Act(key::FirstCourse + 2);
    Act(key::Attend);
    expectResult(bDeskError && !Semester.studies.rows[2].attendance, TEXT("remote attendance refused"));
    Act(key::Finals);
    Act(key::Back);
    expectResult(!Desk.pending && !Semester.day && Page == ENLPage::Semester, TEXT("skip is cancellable"));
    expectResult(reloadTerm() && Semester.studies.rows[2].enrolled && !Semester.studies.rows[5].enrolled &&
                     Semester.studies.rows[7].enrolled,
                 TEXT("elective and conflict survive save"));
    SetTestShot(TEXT("termpresent"));
    Act(key::Attend);
    Act(key::Close);
    Act(nl::ui::Lesson);
    if (expectResult(SeatedCourse() == 0 && Semester.studies.rows[0].visits() == 1 && Page == ENLPage::Lesson,
                     TEXT("seat check-in and launch lesson"))) {
        for (int i = 0; i < 3; ++i) {
            Act(nl::ui::FirstLessonAnswer + WeatherClass.question().correct);
            if (i < 2)
                Act(nl::ui::AdvanceLesson);
        }
        Act(nl::ui::LeaveLesson);
        expectResult(Semester.studies.rows[0].coursework == 100 && reloadTerm() &&
                         Semester.studies.rows[0].coursework == 100,
                     TEXT("best real exercise persists"));
    }
    SetTestShot(TEXT("termpaper"));
    Act(key::FirstAnswer + 2);
    Act(key::FirstAnswer + 2);
    expectResult(Semester.studies.rows[0].answers() == 1 && reloadTerm() && AcademicTime().finals() &&
                     Semester.studies.rows[0].answers() == 1,
                 TEXT("partial exam and stale click"));
    Act(key::Open);
    Act(key::Attend);
    Act(key::FirstAnswer + 4);
    Act(key::FirstAnswer + 7);
    expectResult(Desk.paper == 0 && Semester.studies.rows[0].submitted() &&
                     Semester.studies.rows[0].mark(0) == 65,
                 TEXT("resume seated exam and submit"));
    Act(key::Back);
    Act(key::Transcript);
    Act(key::Renew);
    expectResult(!Desk.pending && bDeskError, TEXT("missing finals cannot be discarded"));
    SetTestShot(TEXT("termgrades"));
    const auto results = Semester.studies.report();
    Act(key::Renew);
    Act(key::Confirm);
    expectResult(Semester.number == 2 && Semester.previous.taken == 6 && reloadTerm() && Semester.number == 2 &&
                     !Semester.day && Semester.previous.gpa() == results.gpa() &&
                     !Semester.studies.rows[0].submitted(),
                 TEXT("fresh semester retains weighted report"));

    SetTestShot(TEXT("termmealplace"));
    Act(key::Open);
    Act(key::FirstItem + 2);
    expectResult(Semester.card.balance == 7810 && Semester.card.purchases[1] == 2,
                 TEXT("both counters at the red star kiosk"));
    Act(key::Jobs);
    Act(key::FirstOrder + 1);
    Act(key::FirstOrder + 1);
    expectResult(!Semester.card.courier.picked && Semester.card.courier.goal() == Stop::Coffee,
                 TEXT("the cafe delivery belongs to the library branch"));
    SetTestShot(TEXT("termpick"));
    Act(key::Week);
    Act(key::Tomorrow);
    expectResult(!Desk.pending && bDeskError && reloadTerm() && Semester.card.courier.picked &&
                     Semester.card.balance == 6610,
                 TEXT("active order blocks skipping and persists"));
    visit(Stop::Library);
    Act(key::Open);
    Act(key::FirstOrder);
    Act(key::FirstOrder);
    expectResult(Semester.card.balance == 8610 && Semester.card.courier.finished(0) &&
                     !Semester.card.courier.busy(),
                 TEXT("delivery pays once with meal"));
    visit(Stop::Coffee);
    Act(key::Open);
    Act(key::FirstItem + 3);
    Act(key::FirstItem + 3);
    expectResult(Semester.card.balance == 7220 && reloadTerm() && Semester.card.balance == 7220,
                 TEXT("pickup keeps one drink"));
    visit(Stop::Library);
    EnterSchool(nl::librarySite);
    Act(key::Open);
    for (int i = 0; i < 4; ++i)
        Act(key::FirstBook + Semester.card.shift.nextBook(Semester.day));
    Act(key::FirstBook);
    expectResult(Semester.card.balance == 9720 && reloadTerm() && Semester.card.balance == 9720,
                 TEXT("shelving shift pays once with coffee"));
    Act(key::Open);
    Act(key::Week);
    Act(key::Tomorrow);
    Act(key::Confirm);
    expectResult(Semester.day == 1 && Semester.card.balance == 9720 && !Semester.card.courier.done &&
                     !Semester.card.shift.sorted,
                 TEXT("daily jobs reset without losing money"));

    SetTestShot(TEXT("termclubs"));
    Act(key::ReplyTwo);
    expectResult(Semester.social.people[0].extra == 11, TEXT("one reply per day"));
    for (int i = 1; i < 3; ++i) {
        Act(key::FirstFriend + i);
        Act(key::JoinClub);
        Act(key::Register);
        expectResult(Semester.social.people[i].registered, TEXT("in person signup at the fair"));
    }
    visit(Stop::Library);
    EnterSchool(nl::librarySite);
    School.pos = nl::library::destinations[nl::library::Service];
    School.smoothHeight = School.base();
    School.sync(*Sim);
    Interact();
    Act(nl::ui::FirstBook);
    Act(nl::ui::NextPage);
    Act(nl::ui::CloseReader);
    expectResult(Semester.social.people[0].finished && Semester.social.people[0].extra == 26,
                 TEXT("club credited by reader"));
    {
        using Trial = nl::TrackTrial;
        const auto startLine = Trial::at(12.0, 40.0);
        SendTo(startLine.p, startLine.ang, startLine.h);
        Track.start(Sim->player);
        for (int k = 1; k <= 3940; ++k) {
            Sim->player = Trial::at(12.0 + k * Trial::length / 3900.0, 40.0);
            AdvanceTrack(1.0 / 60.0);
        }
        expectResult(Semester.social.people[1].finished, TEXT("club credited by finishing a lap"));
    }
    {
        const auto wind = nl::WeatherNotebook::site(1).spot;
        SendTo(wind.p, wind.ang, wind.h);
        UpdateMission();
        Act(nl::ui::Observation);
        Act(nl::ui::StartReading);
        if (expectResult(Page == ENLPage::Observation && FieldUI.answer() >= 0,
                         TEXT("open club observation"))) {
            Act(nl::ui::FirstDirection + FieldUI.answer());
            Act(nl::ui::ConfirmObservation);
        }
        expectResult(Semester.social.people[2].finished && reloadTerm() && Semester.social.people[0].finished &&
                         Semester.social.people[1].finished && Semester.social.people[2].attendances == 1,
                     TEXT("all three events recorded"));
    }

    SetTestShot(TEXT("termcard"));
    TSharedPtr<FJsonObject> legacy;
    if (expectResult(FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(SaveText()), legacy) &&
                         legacy.IsValid() && legacy->HasField(TEXT("semester")),
                     TEXT("save has semester"))) {
        const auto restore = [&] {
            FString archive;
            return FJsonSerializer::Serialize(legacy, TJsonWriterFactory<>::Create(&archive)) &&
                   LoadText(archive) && Semester.card.balance == 8800 && Semester.number == 1 && QuestStep == 3;
        };
        legacy->GetObjectField(TEXT("semester"))->SetNumberField(TEXT("schema"), -1.0);
        expectResult(restore(), TEXT("invalid semester does not invalidate whole journey"));
        legacy->RemoveField(TEXT("semester"));
        expectResult(restore() && reloadTerm(), TEXT("pre-semester journey can be resaved"));
    }
    if (!TestDir.IsEmpty()) {
        const FString fixture = TestDir / TEXT("PreviousJourney.json");
        if (FPaths::FileExists(fixture)) {
            FString sample;
            expectResult(FFileHelper::LoadFileToString(sample, *fixture) && LoadText(sample, true) &&
                             LoadText(sample) && Semester.card.balance == 8800 && reloadTerm(),
                         TEXT("previous journey fixture migrated"));
            UE_LOG(LogTemp, Display, TEXT("N219 VERIFY offline journey fixture checked"));
        }
    }
    // Exercise the real debit, automatic save and F5 rollback in an isolated slot.
    VerificationSlots = TestDir / TEXT("TemporarySaves") / FGuid::NewGuid().ToString(EGuidFormats::Digits);
    SetTestShot(TEXT("termcard"));
    Act(key::Close);
    Semester = {};
    expectResult(Resume() && Semester.card.balance == 6610 && Semester.card.purchases[0] == 1,
                 TEXT("cash register automatically saved on disk"));
    Sandbox();
    visit(Stop::Coffee);
    Act(key::Open);
    Act(key::FirstItem + 3);
    expectResult(bSandbox && Semester.card.balance == 5220, TEXT("roam purchase in a copy"));
    Act(key::Close);
    StoryBackup.Empty();
    Sandbox();
    expectResult(!bSandbox && Semester.card.balance == 6610 && Semester.card.purchases[1] == -1,
                 TEXT("roam balance never replaces journey"));
    VerificationSlots.Empty();
    Start(true);
    UE_LOG(LogTemp, Display,
           TEXT("N219 VERIFY semester: schedule, exams, shifts, delivery, clubs and migration"));
}
