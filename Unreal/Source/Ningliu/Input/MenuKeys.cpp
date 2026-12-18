#include "NingliuMode.h"
#include "FrameInput.h"
#include "CampusFrames.h"

void ANingliuMode::ReadMenuKeys(const FNLInputFrame& Keys, double Dt) {
    switch (Page) {
        case ENLPage::Semester:
            return ReadSemesterKeys(Keys);
        case ENLPage::Bag:
            return ReadBagKeys(Keys);
        case ENLPage::Lesson:
            return ReadLessonKeys(Keys);
        case ENLPage::Journal:
            return ReadJournalKeys(Keys);
        case ENLPage::Directory:
            return ReadDirectoryKeys(Keys);
        case ENLPage::Roam:
            return ReadRoamKeys(Keys);
        case ENLPage::Home:
            return ReadHomeKeys(Keys);
        case ENLPage::Profile:
            return ReadProfileKeys(Keys);
        case ENLPage::TransitCard:
            return ReadTransitCardKeys(Keys);
        case ENLPage::Inspection:
            return ReadInspectionKeys(Keys);
        case ENLPage::Scan:
        case ENLPage::Bikes:
            return ReadBikesKeys(Keys);
        case ENLPage::Album:
            return ReadAlbumKeys(Keys);
        case ENLPage::Pause:
            return ReadPauseKeys(Keys);
        case ENLPage::Phone:
            return ReadPhoneKeys(Keys);
        case ENLPage::Map:
            return ReadMapKeys(Keys, Dt);
        default:
            return;
    }
}

void ANingliuMode::ReadStoryKeys(const FNLInputFrame& Keys) {
    if (Keys.back || Keys.press(EKeys::B))
        StoryAction(nl::ui::CloseLetters);
    else if (Keys.confirm || Keys.press(EKeys::F) || Keys.press(EKeys::SpaceBar))
        StoryAction(nl::ui::ConfirmLetter);
    else if (Keys.press(EKeys::R))
        StoryAction(nl::ui::ReplayEnding);
    else if (Keys.press(EKeys::P))
        StoryAction(nl::ui::SaveIssue);
    else if (Keys.press(EKeys::T))
        StoryAction(nl::ui::ChangeFieldSite);
    else if (Keys.press(EKeys::I) && !InFinale())
        StoryAction(nl::ui::RereadLetters);
    else if (Keys.prev || Keys.up || Keys.scroll > 0)
        StoryAction(nl::ui::PreviousLetter);
    else if (Keys.next || Keys.down || Keys.scroll < 0)
        StoryAction(nl::ui::NextLetter);
    else if (Keys.press(EKeys::One))
        StoryAction(nl::ui::FirstStoryChoice);
    else if (Keys.press(EKeys::Two))
        StoryAction(nl::ui::FirstStoryChoice + 1);
    else if (Keys.press(EKeys::Three))
        StoryAction(nl::ui::FirstStoryChoice + 2);
}

void ANingliuMode::ReadRepairKeys(const FNLInputFrame& Keys) {
    if (Keys.back)
        Act(nl::ui::CloseRepairs);
    else if (Keys.confirm || Keys.press(EKeys::End))
        Act(nl::ui::RepairAll);
    else if (Keys.prev || Keys.up || Keys.scroll > 0)
        Act(nl::ui::PreviousRepair);
    else if (Keys.next || Keys.down || Keys.scroll < 0)
        Act(nl::ui::NextRepair);
    else if (Keys.press(EKeys::M))
        Act(nl::ui::LocateRepair);
    else if (Keys.press(EKeys::K))
        Act(nl::ui::ShowObstruction);
    else if (Keys.press(EKeys::F5))
        Sandbox();
}

void ANingliuMode::ReadBagKeys(const FNLInputFrame& Keys) {
    if (Keys.press(EKeys::F3) || Keys.back) {
        Act(Keys.back ? nl::ui::BagBack : nl::ui::CloseBag);
        return;
    }
    if (Keys.confirm) {
        Act(nl::ui::ConfirmBag);
        return;
    }
    if (Keys.prev || Keys.next || Keys.scroll) {
        Act(Keys.prev || Keys.scroll > 0 ? nl::ui::PreviousItem : nl::ui::NextItem);
        return;
    }
    if (Keys.up || Keys.down) {
        Act(Keys.up ? nl::ui::ItemUp : nl::ui::ItemDown);
        return;
    }
    if (Keys.press(EKeys::Tab)) {
        Act(nl::ui::SwitchCarry);
        return;
    }
    if (const int shortcut = Keys.bagShortcut(); shortcut >= 0)
        return Act(shortcut);
    const FKey digits[] = {EKeys::One,  EKeys::Two, EKeys::Three, EKeys::Four,
                           EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight};
    for (int i = 0; i < (BagUI.assigning() ? 3 : 8); ++i)
        if (Keys.press(digits[i])) {
            Act((BagUI.assigning() ? nl::ui::FirstSlot : nl::ui::FirstItem) + i);
            return;
        }
}

void ANingliuMode::ReadLessonKeys(const FNLInputFrame& Keys) {
    const int option = Keys.press(EKeys::One) || Keys.press(EKeys::NumPadOne)       ? 1
                       : Keys.press(EKeys::Two) || Keys.press(EKeys::NumPadTwo)     ? 2
                       : Keys.press(EKeys::Three) || Keys.press(EKeys::NumPadThree) ? 3
                                                                                    : 0;
    if (Keys.back || Keys.press(EKeys::O))
        LessonAction(nl::ui::LeaveLesson);
    else if (Keys.confirm)
        LessonAction(WeatherClass.view() == nl::LessonView::Summary ? nl::ui::ReplayLesson
                                                                    : nl::ui::AdvanceLesson);
    else if (Keys.press(EKeys::R))
        LessonAction(nl::ui::RetryLesson);
    else if (School.elective() && (Keys.prev || Keys.next || Keys.scroll != 0))
        LessonAction(Keys.prev || Keys.scroll < 0 ? nl::ui::PreviousSample : nl::ui::NextSample);
    else if (School.elective() && Keys.press(EKeys::SpaceBar))
        LessonAction(nl::ui::ResetSample);
    else if (option > 0) {
        const int first =
            WeatherClass.view() == nl::LessonView::Question ? nl::ui::FirstLessonAnswer : nl::ui::FirstReview;
        LessonAction(first + (option - 1));
    }
}

void ANingliuMode::ReadJournalKeys(const FNLInputFrame& Keys) {
    if (Keys.back || Keys.press(EKeys::I))
        JournalAction(nl::ui::CloseJournal);
    else if (Keys.confirm)
        JournalAction(nl::ui::TrackJournal);
    else if (Keys.press(EKeys::G))
        JournalAction(nl::ui::JournalPhoto);
    else if (const int amount = Keys.twoColumnStep(JournalIndex); amount != 0) {
        JournalAction(nl::ui::FirstStamp +
                      (JournalIndex + amount + nl::CampusJournal::count) % nl::CampusJournal::count);
    }
}

void ANingliuMode::ReadDirectoryKeys(const FNLInputFrame& Keys) {
    if (School.social()) {
        if (Keys.back || Keys.confirm || Keys.press(EKeys::Y))
            Open(ENLPage::Play);
        else if (Keys.press(EKeys::R))
            LeaveSchool();
        else if (StoryLive() && Keys.press(EKeys::B))
            StoryAction(nl::ui::Letters);
        return;
    }
    if (School.library() && School.card.panel != nl::library::Panel::Plan) {
        auto& card = School.card;
        if (Keys.back || Keys.press(EKeys::G)) {
            SchoolAction(nl::ui::CloseReader);
            return;
        }
        if (Keys.press(EKeys::Y)) {
            SchoolAction(nl::ui::LibraryGuide);
            return;
        }
        if (Keys.press(EKeys::F5)) {
            Sandbox();
            return;
        }
        if (Keys.press(EKeys::F6)) {
            Save(true);
            return;
        }
        if (Keys.press(EKeys::R)) {
            LeaveSchool();
            return;
        }
        if (card.panel == nl::library::Panel::Reader) {
            if (Keys.press(EKeys::F) || Keys.press(EKeys::C))
                SchoolAction(nl::ui::LibraryCatalogue);
            else if (Keys.prev || Keys.up || Keys.scroll > 0)
                SchoolAction(nl::ui::PreviousPage);
            else if (Keys.next || Keys.down || Keys.scroll < 0 || Keys.confirm)
                SchoolAction(nl::ui::NextPage);
        } else if (Keys.confirm || Keys.press(EKeys::F)) {
            SchoolAction(nl::ui::FirstBook + card.cursor);
        } else if (const int amount = Keys.twoColumnStep(card.cursor); amount != 0) {
            card.moveCursor(amount);
        }
        return;
    }
    if (School.library() && Keys.press(EKeys::G)) {
        SchoolAction(nl::ui::LibraryCatalogue);
        return;
    }
    if (Keys.back || Keys.press(EKeys::Y)) {
        Open(ENLPage::Play);
        return;
    }
    if (Keys.press(EKeys::F5)) {
        Sandbox();
        return;
    }
    const FKey digits[] = {EKeys::One, EKeys::Two,   EKeys::Three, EKeys::Four, EKeys::Five,
                           EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine};
    for (int i = 0; i < 9; ++i)
        if (Keys.press(digits[i])) {
            if (School.active()) {
                const int level = i + 1 - int(School.building().displayLevel(0));
                if (level >= 0 && level < School.building().levels)
                    SchoolAction(nl::ui::FirstFloor + level);
            } else if (i < nl::directory::count)
                SchoolAction((bSandbox ? nl::ui::FirstBuilding : nl::ui::FirstEntrance) + i);
            return;
        }
    if (School.active() && Keys.press(EKeys::R)) {
        LeaveSchool();
        return;
    }
    if (Keys.confirm && Hover >= 0)
        Act(Hover);
}

void ANingliuMode::ReadRoamKeys(const FNLInputFrame& Keys) {
    if (Keys.press(EKeys::P) || (Keys.back && bFramePicker))
        FreeAction(nl::ui::Viewfinder);
    else if (Keys.back || Keys.confirm)
        Open(ENLPage::Play);
    else if (Keys.press(EKeys::F5))
        Sandbox();
    else if (bFramePicker) {
        if (Keys.prev || Keys.next || Keys.press(EKeys::Tab) || Keys.scroll) {
            const int delta = (Keys.prev || Keys.scroll > 0) ? -1 : 1;
            FreeAction(nl::frames::tab + (FramePage + delta + nl::frames::pages) % nl::frames::pages);
            return;
        }
        const FKey keys[] = {EKeys::One,  EKeys::Two,  EKeys::Three,  EKeys::Four,
                             EKeys::Five, EKeys::Six,  EKeys::Seven,  EKeys::Eight,
                             EKeys::Nine, EKeys::Zero, EKeys::Hyphen, EKeys::Equals};
        static_assert(UE_ARRAY_COUNT(keys) == nl::frames::perPage);
        for (int j = 0; j < nl::frames::perPage; ++j)
            if (Keys.press(keys[j])) {
                FreeAction(nl::frames::first + nl::frames::slot(FramePage, j));
                return;
            }
    } else if (const int code = Keys.kitShortcut(); code >= 0)
        FreeAction(code);
    else if (Keys.press(EKeys::Y))
        SchoolAction(nl::ui::Directory);
    else if (Keys.press(EKeys::K))
        BikeAction(nl::ui::Bikes);
    else if (Keys.press(EKeys::M))
        Open(ENLPage::Map);
    else if (Keys.press(EKeys::Z))
        ToggleFlight();
    else if (Keys.press(EKeys::T))
        Act(Keys.shiftHeld ? nl::ui::TwoHoursEarlier : nl::ui::TwoHoursLater);
    else if (Keys.press(EKeys::Zero))
        Act(nl::ui::PauseClock);
    else if (Keys.press(EKeys::B))
        Act(nl::ui::NextWeather);
    else if (Keys.press(EKeys::One))
        NewCar(0);
    else if (Keys.press(EKeys::Two))
        NewCar(1);
    else if (Keys.press(EKeys::Three))
        NewCar(2);
    else if (Keys.press(EKeys::Five))
        NewCar(3);
    else if (Keys.press(EKeys::Four))
        FreeAction(nl::ui::RideMetro);
    else if (Keys.press(EKeys::H))
        FreeAction(nl::ui::Basketball);
    else if (Keys.press(EKeys::U))
        FreeAction(nl::ui::Sparring);
}

void ANingliuMode::ReadHomeKeys(const FNLInputFrame& Keys) {
    if (Keys.press(EKeys::F5)) {
        Act(nl::ui::StartRoaming);
        return;
    }
    TArray<int> Options{nl::ui::NewProfile};
    if (bHasSave)
        Options.Insert(nl::ui::ContinueJourney, 0);
    Options.Append({nl::ui::StartRoaming, nl::ui::Handbook, nl::ui::QuitGame});
    int i = Options.IndexOfByKey(PageChoice);
    if (Keys.down || Keys.next)
        PageChoice = Options[(i + 1) % Options.Num()];
    if (Keys.up || Keys.prev)
        PageChoice = Options[(i + Options.Num() - 1) % Options.Num()];
    if ((Cursor - LastCursor).SizeSquared() > 3 && Options.Contains(Hover))
        PageChoice = Hover;
    if (Keys.confirm || Keys.press(EKeys::SpaceBar))
        Act(PageChoice);
}

void ANingliuMode::ReadProfileKeys(const FNLInputFrame& Keys) {
    if (bConfirmJourney) {
        if (Keys.back) {
            Act(nl::ui::CancelRestart);
            return;
        }
        if (Keys.prev || Keys.next || Keys.up || Keys.down)
            PageChoice = PageChoice == nl::ui::CancelRestart ? nl::ui::ConfirmRestart : nl::ui::CancelRestart;
        if (Keys.confirm)
            Act(PageChoice);
        return;
    }
    if (Keys.back) {
        Open(ENLPage::Home);
        return;
    }
    if (Keys.up)
        Section = (Section + 7) % 8;
    if (Keys.down)
        Section = (Section + 1) % 8;
    if (Keys.prev || Keys.next)
        Profile(Section, Keys.prev ? -1 : 1);
    if (Keys.press(EKeys::N)) {
        EditName(true);
        return;
    }
    if (Keys.confirm || Keys.press(EKeys::SpaceBar))
        Act(nl::ui::BeginJourney);
}

void ANingliuMode::ReadTransitCardKeys(const FNLInputFrame& Keys) {
    if (Keys.press(EKeys::R)) {
        Act(nl::ui::TopUp);
        return;
    }
    if (Keys.press(EKeys::F) || Keys.confirm) {
        Act(nl::ui::TapFare);
        return;
    }
    if (Keys.back && Previous == ENLPage::Phone)
        Open(ENLPage::Phone);
    else if (Keys.back || Keys.press(EKeys::C) || Keys.press(EKeys::Tab))
        Open(ENLPage::Play);
}

void ANingliuMode::ReadInspectionKeys(const FNLInputFrame& Keys) {
    if (Keys.back)
        Open(ENLPage::Play);
    else if (Keys.press(EKeys::X))
        Act(nl::ui::RushGate);
    else if (Keys.press(EKeys::G))
        Act(nl::ui::ParkByGate);
    else if (Keys.confirm || Keys.press(EKeys::E))
        Act(nl::ui::ConfirmInspection);
}

void ANingliuMode::ReadBikesKeys(const FNLInputFrame& Keys) {
    if (Keys.press(EKeys::K) || Keys.press(EKeys::Tab)) {
        ScanEnd = 0;
        Open(ENLPage::Play);
        return;
    }
    if (Keys.back) {
        if (Page == ENLPage::Scan)
            BikeAction(nl::ui::BackToBikes);
        else
            Open(ENLPage::Play);
        return;
    }
    if (Keys.press(EKeys::M)) {
        Open(ENLPage::Map);
        return;
    }
    if (Page == ENLPage::Bikes) {
        if (Keys.prev || Keys.next)
            BikeSelect = 1 - BikeSelect;
        if (Keys.press(EKeys::X) && bSandbox) {
            Act(nl::ui::GateChallenge);
            return;
        }
        if (Keys.press(EKeys::R) && (bSandbox || Bikes.onQuest()) && BikeSelect == 0) {
            BikeAction(nl::ui::ToggleRecovery);
            return;
        }
        if (Keys.confirm || Keys.press(EKeys::F)) {
            const auto id = BikeSelect ? SharedChoice() : nl::BikeFleet::own;
            BikeAction(Sim->driving >= 0 && (!bSandbox || Sim->driving == id) ? nl::ui::Dismount
                                                                              : nl::ui::RideBike);
        }
        if (Keys.press(EKeys::G))
            BikeAction(nl::ui::LocateBike);
    } else if (Keys.confirm) {
        if (ScanEnd > 0)
            return;
        if (Bikes.rented(ScanId) || (Bikes.scanned == ScanId && Bikes.charge(ScanId) <= 0))
            BikeAction(nl::ui::AnotherBike);
        else
            BikeAction(Bikes.scanned == ScanId ? nl::ui::UnlockBike : nl::ui::ScanBike);
    }
}

void ANingliuMode::ReadAlbumKeys(const FNLInputFrame& Keys) {
    if (Keys.back || Keys.press(EKeys::Tab)) {
        Act(nl::ui::CloseAlbum);
        return;
    }
    if (Keys.next || Keys.down || Keys.scroll < 0)
        Act(nl::ui::NextPhoto);
    if (Keys.prev || Keys.up || Keys.scroll > 0)
        Act(nl::ui::PreviousPhoto);
}

void ANingliuMode::ReadPauseKeys(const FNLInputFrame& Keys) {
    if (Keys.prev || Keys.press(EKeys::Hyphen) || Keys.press(EKeys::Subtract)) {
        Act(nl::ui::LookSlower, Keys.shiftHeld);
        return;
    }
    if (Keys.next || Keys.press(EKeys::Equals) || Keys.press(EKeys::Add)) {
        Act(nl::ui::LookFaster, Keys.shiftHeld);
        return;
    }
    if (Keys.press(EKeys::End)) {
        Act(nl::ui::Repairs);
        return;
    }
    if (Keys.press(EKeys::Home)) {
        AdjustLook(0);
        return;
    }
    if (Keys.back || Keys.press(EKeys::P) || Keys.confirm)
        Open(ENLPage::Play);
    if (Keys.press(EKeys::M))
        Open(ENLPage::Map);
    if (Keys.press(EKeys::F5))
        Sandbox();
}

void ANingliuMode::ReadPhoneKeys(const FNLInputFrame& Keys) {
    if (Keys.press(EKeys::N)) {
        ContactAction(nl::ui::Contacts);
        return;
    }
    if (Keys.press(EKeys::O)) {
        ObserveAction(nl::ui::Observation);
        return;
    }
    if (Keys.press(EKeys::Period) || Keys.press(EKeys::MiddleMouseButton)) {
        PostureAction(nl::ui::Postures);
        return;
    }
    if (Keys.press(EKeys::I)) {
        JournalAction(nl::ui::Journal);
        return;
    }
    if (Keys.press(EKeys::F6)) {
        Act(nl::ui::SaveJourney);
        return;
    }
    if (Keys.press(EKeys::C)) {
        Act(nl::ui::TransitCard);
        return;
    }
    if (Keys.press(EKeys::K)) {
        BikeAction(nl::ui::Bikes);
        return;
    }
    if (Keys.press(EKeys::P)) {
        Act(nl::ui::Camera);
        return;
    }
    if (bSandbox && Keys.press(EKeys::Zero))
        Act(nl::ui::PauseClock);
    if (Keys.back || Keys.press(EKeys::Tab))
        Open(ENLPage::Play);
    if (Keys.press(EKeys::M))
        Open(ENLPage::Map);
    if (Keys.press(EKeys::G))
        Open(ENLPage::Album);
    if (Keys.press(EKeys::F5))
        Sandbox();
    if (bSandbox && Keys.press(EKeys::T))
        Act(Keys.shiftHeld ? nl::ui::TwoHoursEarlier : nl::ui::TwoHoursLater);
    if (bSandbox && Keys.press(EKeys::B))
        Act(nl::ui::NextWeather);
}

void ANingliuMode::ReadMapKeys(const FNLInputFrame& Keys, double Dt) {
    if (Keys.back || Keys.press(EKeys::M)) {
        Open(ENLPage::Play);
        return;
    }
    if (Keys.press(EKeys::RightMouseButton))
        ClearPin();
    if (Keys.scroll || Keys.press(EKeys::Equals) || Keys.press(EKeys::Hyphen))
        MapSize =
            nl::clamp(MapSize * ((Keys.scroll > 0 || Keys.press(EKeys::Equals)) ? 0.78 : 1.28), 225, 4050);
    MapCenter += nl::V{Keys.axis(EKeys::D, EKeys::A), Keys.axis(EKeys::S, EKeys::W)} * (Dt * MapSize * 0.54);
    MapCenter.x = nl::clamp(MapCenter.x, -3300, 100);
    MapCenter.z = nl::clamp(MapCenter.z, -1090, 1720);
    if (Keys.press(EKeys::SpaceBar)) {
        MapCenter = bRide ? Train->car().p : Sim->focus().p;
        MapSize = 1750;
    }
    if (Keys.press(EKeys::F5))
        Sandbox();
    if (Keys.confirm && bSandbox)
        Act(nl::ui::TeleportToMarker);
}
