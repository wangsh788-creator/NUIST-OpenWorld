{
    using JMark = nl::Footprint;
    Start(true);
    VerificationSlots = TestDir / TEXT("TemporarySaves") / FGuid::NewGuid().ToString(EGuidFormats::Digits);
    ReadLookSetting();
    expectResult(LookPercent == 100, TEXT("new neutral is the previous maximum"));
    // Mouse deltas are per frame and have no extra DeltaTime term.
    for (const int fps : {30, 60, 120, 240}) {
        RailPan = RailPitch = 0.0;
        for (int i = 0; i < fps; i++)
            TurnView(144.0 / fps, 112.0 / fps, 1.0 / fps);
        expectResult(std::abs(RailPan - 1.1016) < 1.0e-7 && std::abs(RailPitch - 0.8568) < 1.0e-7,
                     TEXT("rail view gain independent of frame rate"));
    }
    {
        Start(false);
        TurnView(0.0, 0.0, 1.0 / 60);
        expectResult(RailFlyby() && !bRailManual, TEXT("no input leaves the opening shot alone"));
        TurnView(1.0, 0.0, 1.0 / 60);
        TurnView(-1.0, 0.0, 1.0 / 60);
        expectResult(bRailManual && !RailFlyby() && std::abs(CabinPan()) < 1.0e-8,
                     TEXT("centering during the flyby cannot restart it"));
        Start(false);
        Train->tick(8.65, true);
        WorldTime = 8.65;
        const double openingPan = CabinPan();
        expectResult(!RailFlyby() && openingPan < -0.45 && openingPan > -0.84,
                     TEXT("default cabin pans toward doors"));
        const FString cabinSnapshot = SaveText();
        Open(ENLPage::Pause);
        frame(1.0 / 30);
        Open(ENLPage::Play);
        expectResult(!bRailManual && std::abs(CabinPan() - openingPan) < 1.0e-8,
                     TEXT("pausing freezes rail pan"));
        TurnView(0.0, -1.0, 1.0 / 60);
        expectResult(bRailManual && std::abs(CabinPan() - openingPan) < 1.0e-8,
                     TEXT("vertical look adopts cabin yaw without a snap"));
        expectResult(LoadText(cabinSnapshot) && !bRailManual && std::abs(CabinPan() - openingPan) < 1.0e-7,
                     TEXT("automatic pan resumes from the correct exposure"));
        TurnView(1.0, 0.0, 1.0 / 60);
        expectResult(bRailManual && std::abs(CabinPan() - (openingPan + 0.00765)) < 1.0e-7,
                     TEXT("first horizontal motion starts on the visible angle"));
        for (const int railFps : {30, 60, 120, 240}) {
            bool continuous = true;
            RailPan = -0.14;
            for (int i = 0; i < railFps * 2; ++i) {
                const double expectedDx = (i < railFps ? 0.28 : -0.28) / railFps;
                const double was = CabinPan();
                TurnView(expectedDx / 0.00765, 0.0, 1.0 / railFps);
                continuous = continuous && std::abs(CabinPan() - was - expectedDx) < 1.0e-7 && !RailFlyby();
            }
            expectResult(continuous && std::abs(CabinPan() + 0.14) < 1.0e-7,
                         TEXT("both cabin sweeps through -0.05, zero and +0.05 are continuous"));
        }
        for (const double rideFov : {88.0, 67.0, 85.0}) {
            auto matchesRailFov = [&](double degrees) {
                UpdateCamera(1.0 / 60.0);
                return Scene.Camera &&
                       std::abs(Scene.Camera->GetCameraComponent()->FieldOfView - degrees) < 0.01;
            };
            Act(nl::ui::Camera);
            for (const double zoom : {20.0, 24.0, 89.0, 95.0}) {
                PhotoFov = zoom;
                expectResult(Page == ENLPage::Photo && matchesRailFov(zoom),
                             TEXT("all S8 cameras apply the photo zoom"));
            }
            FinishPhoto(EPhotoFinish::Cancel);
            expectResult(Page == ENLPage::Play && matchesRailFov(rideFov),
                         TEXT("leaving photo mode restores rail lens"));
            NextRailCamera();
        }
        expectResult(CameraStyle == 0 && bRailManual && std::abs(CabinPan()) < 1.0e-8,
                     TEXT("V cycle stays in manual mode"));
        const bool storedRail = Save(false);
        TurnView(52.0, 0.0, 1.0 / 60);
        expectResult(storedRail && Resume() && bRide && bRailManual && std::abs(CabinPan()) < 1.0e-7,
                     TEXT("manual pan zero survives disk save and load"));
        Sandbox();
        Sandbox();
        expectResult(!bSandbox && bRide && bRailManual && std::abs(CabinPan()) < 1.0e-7,
                     TEXT("free play return keeps centered manual view"));
        TSharedPtr<FJsonObject> oldCabin;
        if (expectResult(FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(cabinSnapshot), oldCabin) &&
                             oldCabin.IsValid(),
                         TEXT("read legacy rail fixture"))) {
            oldCabin->RemoveField(TEXT("railManual"));
            for (const double oldPan : {0.0, -0.18, 0.2}) {
                oldCabin->SetNumberField(TEXT("railPan"), oldPan);
                FString oldCabinText;
                FJsonSerializer::Serialize(oldCabin.ToSharedRef(), TJsonWriterFactory<>::Create(&oldCabinText));
                const bool moved = oldPan != 0.0;
                expectResult(LoadText(oldCabinText) && bRailManual == moved &&
                                 std::abs(CabinPan() - (moved ? oldPan : openingPan)) < 1.0e-7,
                             TEXT("old ride without a mode flag keeps its direction"));
            }
        }
        TurnView(2.0, 0.0, 1.0 / 60);
        const double beforeSkip = CabinPan();
        Interact();
        expectResult(bRide && bRailManual && !RailFlyby() && std::abs(CabinPan() - beforeSkip) < 1.0e-7,
                     TEXT("arrival skip never revives opening pan"));
        Start(true);
        expectResult(bRailManual && !RailFlyby() && std::abs(CabinPan()) < 1.0e-7,
                     TEXT("instant ride faces the platform"));
        UE_LOG(LogTemp, Display,
               TEXT("N219 VERIFY S8 manual view 30-240 fps, V, F5, disk, legacy, skip, photo zoom"));
    }
    SendTo({-1359.0, 365.0}, 0.0, 0.055);
    for (const int gain : {50, 95, 100, 125, 175, 300}) {
        Open(ENLPage::Pause);
        AdjustLook(0);
        if (gain != 100)
            AdjustLook(gain - 100);
        LookPercent = 0;
        ReadLookSetting();
        expectResult(LookPercent == gain, TEXT("camera preference on disk survives fresh load"));
        Open(ENLPage::Play);
        for (const int fps : {30, 60, 120, 240}) {
            ViewYaw = ViewPitch = 0.0;
            for (int i = 0; i < fps; ++i)
                TurnView(90.0 / fps, -45.0 / fps, 1.0 / fps);
            expectResult(std::abs(ViewYaw - 0.6885 * gain * 0.01) < 1.0e-7 &&
                             std::abs(ViewPitch + 0.34425 * gain * 0.01) < 1.0e-7,
                         TEXT("walking view proportional in both axes"));
        }
        Open(ENLPage::Photo);
        ViewYaw = ViewPitch = 0.0;
        TurnView(60.0, 60.0, 0.016);
        expectResult(std::abs(ViewYaw - 0.459 * 0.62 * gain * 0.01) < 1.0e-7 &&
                         std::abs(ViewPitch - ViewYaw) < 1.0e-7,
                     TEXT("photo fine aim ratio retained"));
    }
    Open(ENLPage::Pause);
    Act(nl::ui::LookFaster);
    expectResult(LookPercent == 300, TEXT("sensitivity high stop"));
    for (int i = 0; i < 14; ++i)
        Act(nl::ui::LookSlower);
    expectResult(LookPercent == 50, TEXT("sensitivity low stop"));
    Act(nl::ui::ResetLook);
    expectResult(LookPercent == 100, TEXT("restore default camera"));
    Act(nl::ui::LookFaster, true);
    expectResult(LookPercent == 105, TEXT("shift plus moves by five points"));
    Act(nl::ui::LookSlower, true);
    expectResult(LookPercent == 100, TEXT("shift minus moves by five points"));
    const FString lookFile = VerificationSlots / TEXT("NingliuLook.txt");
    const bool oldMax = FFileHelper::SaveStringToFile(TEXT("300"), *lookFile);
    ReadLookSetting();
    ViewYaw = ViewPitch = 0.0;
    TurnView(100.0, 0.0, 0.016);
    expectResult(oldMax && LookPercent == 100 && std::abs(ViewYaw - 0.765) < 1.0e-7,
                 TEXT("legacy max equals neutral"));
    for (const TCHAR* junk : {TEXT("v2/-100"), TEXT("v2/305"), TEXT("v2/120x"), TEXT("150x"), TEXT("400"),
                              TEXT("123"), TEXT("-1"), TEXT("0")}) {
        const bool wrote = FFileHelper::SaveStringToFile(junk, *lookFile);
        LookPercent = 200;
        ReadLookSetting();
        expectResult(wrote && LookPercent == 100, TEXT("corrupt preference falls back safely"));
    }
    VerificationSlots.Reset();
    Open(ENLPage::Play);
    Act(nl::ui::Journal);
    expectResult(Page == ENLPage::Journal && Journal.unlocked() == 0 && JournalIndex == 0 && AerialPhoto,
                 TEXT("open journal at first page"));
    for (int i = 0; i < 16; ++i) {
        Act(nl::ui::FirstStamp + i);
        expectResult(JournalIndex == i && AerialPhoto && JournalImage() >= 0 && JournalImage() < AerialCount,
                     TEXT("all journal interludes exist"));
    }
    Act(nl::ui::FirstStamp + 1);
    Act(nl::ui::JournalPhoto);
    expectResult(Page == ENLPage::Album && AlbumIndex == AlbumFiles.Num() + 6 && AerialPhoto,
                 TEXT("journal opens exact aerial"));
    Act(nl::ui::NextPhoto);
    Act(nl::ui::CloseAlbum);
    expectResult(Page == ENLPage::Journal && JournalIndex == 1 && AerialPhoto,
                 TEXT("Esc in linked album returns to journal"));
    Act(nl::ui::CloseJournal);
    expectResult(Page == ENLPage::Play && !AerialPhoto, TEXT("closing journal releases photo reference"));
    Open(ENLPage::Phone);
    Act(nl::ui::Journal);
    Act(nl::ui::CloseJournal);
    expectResult(Page == ENLPage::Phone, TEXT("journal preserves phone navigation"));
    Open(ENLPage::Play);
    for (int i = 0; i < 14; ++i) {
        Act(nl::ui::Journal);
        Act(nl::ui::FirstStamp + i);
        Act(nl::ui::TrackJournal);
        UpdateMission();
        RouteUpdate();
        expectResult(Page == ENLPage::Map && Pin.IsSet && Pin.Location.size2() > 100.0,
                     TEXT("journal marker is a real campus place"));
        if (i == 12)
            expectResult(!City.inCampusAt(Pin.Location, Pin.Height), TEXT("valley is beyond both gates"));
        if (i >= 2 && i <= 7)
            expectResult((Pin.Location - nl::teachingSite(i - 2).outside().p).len() < 0.01,
                         TEXT("journal guides to real school entrances"));
        ClearPin();
        Open(ENLPage::Play);
    }
    Act(nl::ui::Journal);
    Act(nl::ui::FirstStamp + 14);
    Act(nl::ui::TrackJournal);
    expectResult(Page == ENLPage::Map && TrackedBike >= 0 && Bikes.hasPermit(TrackedBike),
                 TEXT("journal links directly to a shared bicycle"));
    ClearPin();
    Open(ENLPage::Play);
    Act(nl::ui::Journal);
    Act(nl::ui::FirstStamp + 15);
    Act(nl::ui::TrackJournal);
    expectResult(Page == ENLPage::Bikes && BikeSelect == 0,
                 TEXT("recovery page shows own vehicle without triggering an incident"));
    Start(true);
    SendTo({-1359.0, 365.0}, 0.3, 0.055);
    Sim->skytime = 997.6;
    RecordVisit(JMark::Library);
    RecordVisit(JMark::Library);
    RecordVisit(JMark::Mingde);
    ToastTime = 3.0;
    JournalStep();
    expectResult(JournalAlert < 0 && Journal.pending() == 2, TEXT("do not overwrite other hints"));
    ToastTime = 0.0;
    JournalStep();
    expectResult(JournalAlert == int(JMark::Library) && Journal.pending() == 1, TEXT("first discovery queue"));
    Act(nl::ui::Journal);
    expectResult(JournalIndex == int(JMark::Library) && Journal.pending() == 0, TEXT("open stamp from notice"));
    Act(nl::ui::CloseJournal);
    const FString notesSave = SaveText();
    Start(true);
    expectResult(Journal.unlocked() == 0 && LoadText(notesSave) && Journal.unlocked() == 2 &&
                     Journal.pending() == 0 && Journal.entry(JMark::Library).firstMinute == 997 &&
                     Journal.entry(JMark::Library).visits == 2 && Journal.discovered(1) == JMark::Mingde,
                 TEXT("new journey clears notes and F9 recovers first times and counts"));
    Sandbox();
    RecordVisit(JMark::Binjiang);
    RecordVisit(JMark::Library);
    AdjustLook(50);
    expectResult(bSandbox && Journal.unlocked() == 2 && Journal.entry(JMark::Library).visits == 2,
                 TEXT("sandbox cannot add story observations"));
    Sandbox();
    expectResult(!bSandbox && LookPercent == 150 && Journal.unlocked() == 2,
                 TEXT("camera independent of journey restoration"));
    AdjustLook(0);
    TSharedPtr<FJsonObject> parsed;
    if (expectResult(FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(notesSave), parsed) &&
                         parsed.IsValid(),
                     TEXT("journal test JSON"))) {
        auto encodeNotes = [&]() {
            FString json;
            FJsonSerializer::Serialize(parsed.ToSharedRef(), TJsonWriterFactory<>::Create(&json));
            return json;
        };
        auto rows = parsed->GetArrayField(TEXT("journal"));
        rows.Insert(MakeShared<FJsonValueBoolean>(false), 0);
        const auto duplicateNote = rows[1];
        rows.Add(duplicateNote);
        rows[2]->AsObject()->SetNumberField(TEXT("visits"), -8);
        parsed->SetArrayField(TEXT("journal"), rows);
        expectResult(LoadText(encodeNotes()) && Journal.unlocked() == 1 &&
                         Journal.entry(JMark::Library).visits == 2,
                     TEXT("salvage entries individually"));
        parsed->RemoveField(TEXT("journal"));
        parsed->SetNumberField(TEXT("journeys"), 3);
        expectResult(LoadText(encodeNotes()) && Journal.entry(JMark::MetroExit).visits == 3 &&
                         Journal.entry(JMark::MetroExit).firstMinute == -1 && Journal.pending() == 0,
                     TEXT("older journeys migrated without inventing a time"));
    }
    SetTestShot(TEXT("waypair"));
    BikeResult(Bikes.scan(*Sim, ScanId, false));
    BikeAction(nl::ui::UnlockBike);
    ViewYaw = ViewPitch = 0.0;
    TurnView(60.0, -30.0, 1.0 / 60.0);
    expectResult(Sim->driving == 12 && LookPercent == 100 && std::abs(ViewYaw - 0.459) < 1.0e-7 &&
                     std::abs(ViewPitch + 0.2295) < 1.0e-7,
                 TEXT("rider uses same camera sensitivity"));
    Interact();
    expectResult(Sim->driving < 0 && Journal.entry(JMark::SharedReturn).unlocked(),
                 TEXT("returning a rental unlocks the page"));
    Start(true);
}
