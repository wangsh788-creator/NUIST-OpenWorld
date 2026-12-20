// Disposable UE test world. Use the live action handlers and round-trip
// genuine save strings. Earlier suites cover the train and first photograph.
{
    using Beat = nl::story::Beat;
    const auto resumeChapter = [&](Beat expected) {
        const auto before = Edition.save();
        const FString data = SaveText();
        expectResult(StoryLive() && Edition.beat == expected && Edition.valid() && LoadText(data, true) &&
                         LoadText(data) && Edition.save() == before && Page == ENLPage::Play,
                     TEXT("issue checkpoint resumes at the same decision"));
    };
    const auto walkInside = [&](nl::V where) {
        School.pos = where;
        School.smoothHeight = School.ground(where);
        School.sync(*Sim);
        expectResult(School.canStand(where), TEXT("accessible interior action mark"));
    };
    const auto streetEntry = [&](int siteId) {
        const auto siteDoor = nl::teachingSite(siteId).outside();
        SendTo(siteDoor.p, siteDoor.ang, siteDoor.h);
        Open(ENLPage::Play);
        if (!expectResult(SchoolDoor() == siteId, TEXT("entrance corresponds to its emitted portal")))
            return false;
        Interact();
        return expectResult(School.site == siteId && School.seat < 0, TEXT("enter on foot via interact"));
    };
    const auto fieldNote = [&](int siteId) {
        const auto& instrument = nl::WeatherNotebook::site(siteId);
        const auto spot = instrument.spot;
        SendTo(spot.p, spot.ang, spot.h);
        Sim->skytime = 500.0 + siteId * 21.0;
        Weather = TargetWeather = siteId == 4 ? 0.88 : 0.37;
        UpdateMission();
        Act(nl::ui::Observation);
        Act(nl::ui::StartReading);
        if (!expectResult(FieldUI.id() == siteId && Page == ENLPage::Observation && FieldUI.answer() >= 0,
                          TEXT("story instrument opens at handoff")))
            return;
        if (instrument.instrument == nl::Instrument::Wind)
            Act(nl::ui::FirstDirection + FieldUI.answer());
        else {
            if (instrument.instrument == nl::Instrument::Rain)
                Act(instrument.duration == 5 ? nl::ui::FiveMinutes : nl::ui::TenMinutes);
            for (int n = 0; n < 65 && FieldUI.answer() != FieldUI.dial(); ++n)
                Act(FieldUI.answer() > FieldUI.dial() ? nl::ui::DialUp : nl::ui::DialDown);
        }
        Act(nl::ui::SubmitReading);
        StoryTick();
        Open(ENLPage::Play);
        expectResult(FieldBook.entry(siteId).seen(),
                     TEXT("observation recorded by production survey controls"));
    };
    int covered = 0;
    Start(true);
    for (int siteId = 0; siteId < nl::planSites; ++siteId) {
        const auto& site = nl::teachingSite(siteId);
        const auto portal = site.outside();
        const auto marked = std::count_if(City.labels.begin(), City.labels.end(), [&](const auto& pin) {
            return pin.name == site.name && (pin.p - portal.p).len() < .001;
        });
        expectResult(marked == 1, TEXT("interactive label marks the exact door"));
        const auto oldSize = MapSize;
        for (const double size : {225.0, 700.0, 1775.0, 2800.0, 4050.0}) {
            MapSize = size;
            MapCursor = portal.p;
            Act(nl::ui::MarkAtCursor);
            expectResult(Pin.IsSet && Pin.Label == SchoolName(siteId) &&
                             (Pin.Location - portal.p).len() < 0.001,
                         TEXT("map hits exact street entrance at every zoom"));
        }
        MapSize = 660.0;
        for (const auto& mark : City.labels)
            if (FString(UTF8_TO_TCHAR(mark.name.c_str())) == SchoolName(siteId)) {
                MapCursor = mark.p;
                Act(nl::ui::MarkAtCursor);
                expectResult(Pin.IsSet && Pin.Label == SchoolName(siteId) &&
                                 (Pin.Location - portal.p).len() < 0.001,
                             TEXT("map building label resolves to door"));
            }
        MapSize = oldSize;
        ClearPin();
        if (!nl::commons::valid(siteId))
            continue;
        if (!streetEntry(siteId))
            continue;
        Act(nl::ui::ToggleRoomLight);
        Act(nl::ui::Directory);
        expectResult(School.social() && Page == ENLPage::Directory && School.commonRoom.dim,
                     TEXT("lights and indoor map available"));
        Act(nl::ui::ResumePlay);
        if (nl::commons::kitchen(siteId)) {
            walkInside(nl::commons::buy(2));
            Interact();
            expectResult(Tray == 2, TEXT("order off mission at dining hall"));
        }
        if (!nl::commons::dorm(siteId)) {
            for (int n = 0; n < int(School.chairs.size()); ++n) {
                nl::V loc{};
                if (School.chairs[n].person >= 0 || !School.aisleFor(n, loc))
                    continue;
                walkInside(loc);
                Interact();
                if (School.seat >= 0)
                    break;
            }
            expectResult(School.seat >= 0, TEXT("social chair nearby enter"));
        }
        const int chair = School.seat, meal = Tray;
        if (!expectResult(LoadText(SaveText()) && School.site == siteId && School.seat == chair &&
                              Tray == meal && School.commonRoom.dim,
                          TEXT("indoor chair, meal and lights survive resume"))) {
            UE_LOG(LogTemp, Warning, TEXT("Issue door=%d chair=%d"), siteId, chair);
        }
        if (School.seat >= 0) {
            const double beginMinute = CurrentTime();
            Act(nl::ui::RoomActivity);
            expectResult(CurrentTime() != beginMinute && Tray < 0, TEXT("finish a meal or a study period"));
            Act(nl::ui::InteractIndoors);
        }
        Act(nl::ui::LeaveBuilding);
        expectResult(!School.active() && SchoolDoor() == siteId && Sim->player.h < 3.0,
                     TEXT("return to same campus doorway"));
        ++covered;
    }
    {
        // A pre-railing on-foot checkpoint, with no need for a player's files.
        SetTestShot(TEXT("gate"));
        TSharedPtr<FJsonObject> data;
        int checkedBanks = 0;
        if (FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(SaveText()), data) && data.IsValid()) {
            data->RemoveField(TEXT("waterfrontRevision"));
            data->SetNumberField(TEXT("grounded"), 1.0);
            for (const auto& shape : City.blocks) {
                if (shape.outline.pts.size() != 4 || std::abs(shape.top - 1.14) > 0.002 ||
                    std::abs(shape.bottom + 0.49) > 0.002)
                    continue;
                const auto mark = (shape.outline.pts[0] + shape.outline.pts[2]) * 0.5;
                const auto floor = City.ground(mark);
                if (floor.wet || std::abs(floor.h - 0.055) > 0.09)
                    continue;
                auto position = MakeShared<FJsonObject>();
                position->SetNumberField(TEXT("x"), mark.x);
                position->SetNumberField(TEXT("z"), mark.z);
                position->SetNumberField(TEXT("height"), floor.h);
                position->SetNumberField(TEXT("bearing"), 0.33);
                data->SetObjectField(TEXT("player"), position);
                FString archive;
                const bool restored =
                    FJsonSerializer::Serialize(data, TJsonWriterFactory<>::Create(&archive)) &&
                    LoadText(archive);
                const auto foot = Sim->player;
                expectResult(restored && !Sim->inWater && !City.blocked(foot.p, foot.h, 0.286, 1.73) &&
                                 (foot.p - mark).len() < 2.7 && std::abs(foot.ang - 0.33) < 0.001,
                             TEXT("pre-rail save reaches a dry shoulder"));
                const auto migrated = SaveText();
                expectResult(LoadText(migrated) && (Sim->player.p - foot.p).len() < 0.001,
                             TEXT("migrated point is stable"));
                if (++checkedBanks == 5)
                    break;
            }
        }
        expectResult(checkedBanks == 5, TEXT("checked five v0.9 bridge points"));
    }
    {
        // A v1.2.0 player standing on the future shop floor. Simulate the
        // old schema in memory without loading or writing the real journey.
        SetTestShot(TEXT("gate"));
        TSharedPtr<FJsonObject> data;
        if (expectResult(FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(SaveText()), data) &&
                             data.IsValid() && data->HasField(TEXT("mingdeShopRevision")),
                         TEXT("shop revision in checkpoint"))) {
            data->RemoveField(TEXT("mingdeShopRevision"));
            data->SetNumberField(TEXT("grounded"), 1.0);
            auto position = data->GetObjectField(TEXT("player"));
            const nl::V site{-1869.65, 202.25};
            position->SetNumberField(TEXT("x"), site.x);
            position->SetNumberField(TEXT("z"), site.z);
            position->SetNumberField(TEXT("height"), 0.055);
            position->SetNumberField(TEXT("bearing"), -0.125);
            FString archive;
            const bool restored =
                FJsonSerializer::Serialize(data, TJsonWriterFactory<>::Create(&archive)) && LoadText(archive);
            const auto foot = Sim->player;
            expectResult(restored && Sim->onFloor && !Sim->inWater &&
                             !City.blocked(foot.p, foot.h, 0.286, 1.73) && (foot.p - site).len() < 8.0 &&
                             std::abs(foot.ang + 0.125) < 0.001,
                         TEXT("shop clears old checkpoint"));
            expectResult(LoadText(SaveText()) && (Sim->player.p - foot.p).len() < 0.001,
                         TEXT("shop checkpoint stable"));
        }
    }
    for (int branch : {0, 1}) {
        SetTestShot(TEXT("issueletter"));
        Act(nl::ui::ConfirmLetter);
        if (!expectResult(Page == ENLPage::Play && Goal.IsSet && StorySite() == nl::commons::home,
                          TEXT("a letter starts the dorm route")))
            continue;
        resumeChapter(Beat::Keys);
        if (!streetEntry(nl::commons::home))
            continue;
        walkInside(nl::commons::stop(2 + branch));
        Interact();
        expectResult(StoryOptions() == 1 && Edition.bed == -1,
                     TEXT("placement requires player's confirmation"));
        Act(nl::ui::CloseLetters);
        Interact();
        Act(nl::ui::ConfirmLetter);
        if (!expectResult(Edition.bed == 2 + branch && Edition.beat == Beat::Frame,
                          TEXT("remember the chosen bunk")))
            continue;
        resumeChapter(Beat::Frame);
        Interact();
        Act(nl::ui::FirstStoryChoice + branch);
        expectResult(Edition.caption == branch && StorySite() == nl::commons::dining,
                     TEXT("caption links the dorm to dinner"));
        Act(nl::ui::LeaveBuilding);
        if (!streetEntry(nl::commons::dining))
            continue;
        walkInside(nl::commons::buy(1 + branch));
        Interact();
        Act(nl::ui::FirstStoryChoice);
        expectResult(Tray == 1 + branch && Edition.meal == Tray, TEXT("buy at the selected serving window"));
        resumeChapter(Beat::Table);
        Act(nl::ui::LeaveBuilding);
        if (!streetEntry(nl::commons::dining))
            continue;
        walkInside(nl::commons::eat());
        Interact();
        expectResult(StoryOptions() == 2 && School.seat == nl::commons::reserved,
                     TEXT("find the roommates' dinner table"));
        Act(nl::ui::CloseLetters);
        Act(nl::ui::RoomActivity);
        Act(nl::ui::FirstStoryChoice + branch);
        if (!expectResult(Edition.route == branch && Tray == -1, TEXT("share supper before sleep")))
            continue;
        Act(nl::ui::LeaveBuilding);
        if (!streetEntry(nl::commons::home))
            continue;
        walkInside(nl::commons::stop(0));
        Interact();
        expectResult(Page == ENLPage::Play && Edition.beat == Beat::Lights,
                     TEXT("a different bunk cannot advance the morning"));
        walkInside(nl::commons::stop(2 + branch));
        Interact();
        Act(nl::ui::ConfirmLetter);
        expectResult(CurrentTime() == 462.0 && Edition.beat == Beat::Lesson, TEXT("next morning, 07:42"));
        Act(nl::ui::LeaveBuilding);
        if (!streetEntry(nl::mingde::index))
            continue;
        for (int n = 0; n < int(School.chairs.size()); ++n) {
            if (School.chairs[n].person >= 0 || School.chairs[n].room != 0)
                continue;
            if (School.aisleFor(n, School.pos) && School.sit(n))
                break;
        }
        School.sync(*Sim);
        Act(nl::ui::Lesson);
        if (!expectResult(Page == ENLPage::Lesson, TEXT("start the assigned weather class")))
            continue;
        for (int n = 0; n < 3; ++n) {
            Act(nl::ui::FirstLessonAnswer + WeatherClass.question().correct);
            Act(nl::ui::AdvanceLesson);
        }
        StoryTick();
        Act(nl::ui::LeaveLesson);
        Act(nl::ui::LeaveBuilding);
        expectResult(Edition.beat == Beat::Air, TEXT("finish three questions to unlock the screen"));
        fieldNote(3);
        if (!expectResult(Edition.heat.valid() && Edition.beat == Beat::Shelf,
                          TEXT("fix the original temperature")))
            continue;
        if (!streetEntry(nl::librarySite))
            continue;
        Act(nl::ui::RoomActivity);
        Act(nl::ui::FirstBook + branch);
        Act(nl::ui::NextPage);
        StoryTick();
        Act(nl::ui::CloseReader);
        Act(nl::ui::LeaveBuilding);
        expectResult(Edition.book == branch && Edition.beat == Beat::Report,
                     TEXT("record second page and chosen author"));
        FieldBook.track(Edition.station());
        Act(nl::ui::Letters);
        Act(nl::ui::PreviousLetter);
        Act(nl::ui::ChangeFieldSite);
        expectResult(Edition.route == branch && FieldBook.tracked() == Edition.station(),
                     TEXT("reading old letters cannot switch reporting site"));
        Act(nl::ui::NextLetter);
        Act(nl::ui::ChangeFieldSite);
        expectResult(Edition.route == 1 - branch && FieldBook.tracked() < 0, TEXT("change field assignment"));
        resumeChapter(Beat::Report);
        expectResult(FieldBook.tracked() < 0 && !Pin.IsSet && Edition.route == 1 - branch,
                     TEXT("new field assignment retains no old tracking on reload"));
        Act(nl::ui::Letters);
        Act(nl::ui::ChangeFieldSite);
        fieldNote(branch ? 4 : 5);
        if (!expectResult(Edition.field.valid() && Edition.beat == Beat::Copy,
                          TEXT("second sample ready to print")))
            continue;
        resumeChapter(Beat::Copy);
        Act(nl::ui::Letters);
        Act(nl::ui::FirstStoryChoice + (Edition.correct() + 1) % 3);
        expectResult(bStoryMistake && Edition.fixes == 1 && Edition.beat == Beat::Copy,
                     TEXT("one typo, no advance"));
        Act(nl::ui::FirstStoryChoice + Edition.correct());
        Act(nl::ui::FirstStoryChoice + Edition.correct());
        Act(nl::ui::FirstStoryChoice + 2 - branch);
        resumeChapter(Beat::Reunion);
        const auto printed = Edition.save();
        Sandbox();
        StoryAction(nl::ui::Letters);
        StoryTick();
        expectResult(!StoryLive() && bSandbox && Page != ENLPage::Story,
                     TEXT("free travel does not advance the main story"));
        Sandbox();
        expectResult(StoryLive() && Edition.save() == printed, TEXT("free travel restores the same proof"));
        SendTo({-1527.34, 253.46}, -0.14, 0.055);
        Interact();
        Act(nl::ui::ConfirmLetter);
        if (!expectResult(InFinale() && Edition.done() && Edition.valid(), TEXT("reunion starts the ending")))
            continue;
        for (int n = 0; n < 151; ++n) {
            frame(0.1);
            StoryTick();
            UpdateCamera(0.1);
        }
        expectResult(StoryPanel == 2 && Page == ENLPage::Story && !SmoothEye.ContainsNaN(),
                     TEXT("credits finish on the personalized newspaper"));
        Act(nl::ui::ReplayEnding);
        expectResult(InFinale(), TEXT("replay final shot"));
        Act(nl::ui::CloseLetters);
        Act(nl::ui::CloseLetters);
        resumeChapter(Beat::Published);
        TSharedPtr<FJsonObject> journalData;
        if (FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(SaveText()), journalData) &&
            journalData.IsValid()) {
            for (int bad : {0, 1}) {
                if (!bad)
                    journalData->RemoveField(TEXT("firstIssue"));
                else
                    journalData->SetArrayField(TEXT("firstIssue"), {MakeShared<FJsonValueNumber>(9)});
                FString json;
                expectResult(FJsonSerializer::Serialize(journalData, TJsonWriterFactory<>::Create(&json)) &&
                                 LoadText(json) && StoryLive() && Edition.beat == Beat::Keys &&
                                 School.card.finished && WeatherLessons.entry(nl::mingde::index).completed(),
                             TEXT("legacy and invalid issues retain early achievements"));
            }
        }
    }
    UE_LOG(LogTemp, Display, TEXT("N219 VERIFY issue paths=2 commons=%d"), covered);
    Start(true);
}
