// Included at file scope in CampusInput.cpp. The manual temporarily covers
// the current page. Do not run Open()'s menu teardown or reset Previous.
nl::handbook::Focus ANingliuMode::ManualFocus() const {
    using Tip = nl::handbook::Focus;
    using Beat = nl::story::Beat;
    const bool story = StoryLive();
    const bool settled = story && Edition.done();
    switch (Page) {
        case ENLPage::Home:
            return Tip::Welcome;
        case ENLPage::Profile:
            return Tip::Profile;
        case ENLPage::Pause:
            return Tip::Pause;
        case ENLPage::Story:
            if (InFinale())
                return Tip::Finale;
            if (StoryPanel == 2)
                return Tip::Finished;
            if (StoryPanel == 1)
                return Edition.editing() ? Tip::Proof : Tip::Choice;
            if (Edition.beat == Beat::Report)
                return Tip::Report;
            return Tip::Letter;
        case ENLPage::Phone:
            return Tip::Phone;
        case ENLPage::Map:
            return BusUI.open ? Tip::BusMap : Tip::Map;
        case ENLPage::Journal:
            return Tip::Journal;
        case ENLPage::Repairs:
            return Tip::Repair;
        case ENLPage::Photo:
            return CanSkipPhoto()           ? Tip::PhotoError
                   : bPausedStory           ? Tip::Group
                   : PortraitFriends.choice ? Tip::Portrait
                                            : Tip::Photo;
        case ENLPage::Album:
            return Tip::Photo;
        case ENLPage::Contacts:
            return Tip::Contact;
        case ENLPage::Bag:
            return Tip::Bag;
        case ENLPage::Postures:
            return Tip::Pose;
        case ENLPage::Directory:
            if (School.social())
                return bSandbox ? Tip::FreePlan : Tip::RoomPlan;
            return School.active() && School.library() ? Tip::Library : Tip::School;
        case ENLPage::Lesson:
            return Tip::Lesson;
        case ENLPage::Observation:
            return FieldUI.view() == nl::ObservationView::Measure ? Tip::Measure : Tip::Weather;
        case ENLPage::Inspection:
            return Tip::Gate;
        case ENLPage::TransitCard:
            return Sim && Sim->metro.arrears > 0 ? Tip::Due : Tip::Transit;
        case ENLPage::Scan:
            return Tip::Scan;
        case ENLPage::Bikes:
            return Bikes.onQuest() && !BikeSelect ? Tip::Recover : Tip::Bikes;
        case ENLPage::Roam:
            return Tip::Roam;
        default:
            break;
    }
    if (!bGameStarted || !Sim)
        return Tip::Welcome;
    if (Record.pending())
        return Tip::Checkpoint;
    if (Sim->traversal.active() || Sim->traversal.armed)
        return Sim->traversal.armed || Sim->traversal.kind == nl::TraversalKind::Climb ? Tip::Climb
                                                                                       : Tip::Vault;
    if (bRide)
        return Train && Train->canExit() ? (Train->target == 0 ? Tip::TrainHere : Tip::TrainFar) : Tip::Train;
    if (Line.state.aboard)
        return BusRelief.offered(Line) ? Tip::Blocked : Tip::Bus;
    if (Line.state.waiting >= 0)
        return Tip::Wait;
    if (Flight.flying)
        return Tip::Air;
    if (Sports.active())
        return Sports.soccer() ? Tip::Pitch : Tip::Dash;
    if (Track.active())
        return Tip::Run;
    if (Action.drill.active())
        return Tip::Drill;
    if (Court.active())
        return Tip::Court;
    if (School.social()) {
        if (nl::commons::dorm(School.site)) {
            if (story && Edition.beat == Beat::Lights)
                return Tip::Lights;
            return story && (Edition.beat == Beat::Keys || Edition.beat == Beat::Frame) ? Tip::Dorm : Tip::Bunk;
        }
        if (nl::commons::kitchen(School.site))
            return School.site == nl::commons::dining && story && Edition.beat == Beat::Table ? Tip::Table
                                                                                              : Tip::Meal;
        return Tip::Study;
    }
    if (School.active())
        return School.library() ? Tip::Library : School.seat >= 0 ? Tip::Seat : Tip::School;
    if (GuardHere() >= 0)
        return Tip::Gate;
    if (Sim->driving >= 0)
        return Bikes.valid(Sim->driving) ? Tip::Bikes : Tip::Driver;
    if (!bSandbox && Sim->metro.arrears > 0)
        return Tip::Due;
    if (!bSandbox && City.gateAt(Sim->player, 1.68) >= 0)
        return Tip::GateTrip;
    if (StationPath >= 0 || Sim->metro.inside())
        return Tip::Station;
    if (Sim->posture.active())
        return Tip::Pose;
    if (story && Edition.beat == Beat::Reunion)
        return Tip::Deliver;
    if (story && Edition.editing())
        return Tip::Edit;
    if (story && Edition.beat == Beat::Keys)
        return Tip::AfterPhoto;
    if (CanMeetFriends())
        return Tip::Group;
    if (Contacts.nearby(ContactHere()) >= 0)
        return Tip::Contact;
    if (nl::busui::context(*this).stop >= 0)
        return Tip::Stop;
    if (nl::WeatherNotebook::nearby(Sim->player) >= 0 && ObservationContext().onFoot)
        return Tip::CloseStation;
    if (nl::TrackTrial::onTrack(Sim->player))
        return Tip::Stadium;
    const auto place = nl::sports::Field::here(Sim->player);
    if (place == nl::sports::Site::Straight)
        return Tip::Stadium;
    if (place != nl::sports::Site::Away || nl::CourtPlay::available(Sim->player))
        return Tip::Field;
    if (TrackingRecovery())
        return Tip::Recover;
    if (Bikes.interactionTarget(*Sim, TrackedBike) >= 0)
        return Tip::Bikes;
    if (bSandbox)
        return Tip::Roam;
    if (settled)
        return Tip::Finished;
    if (story)
        return Edition.beat == Beat::Report ? Tip::Report : Tip::Continue;
    return Tip::Campus;
}

void ANingliuMode::ManualAction(int code) {
    using namespace nl::handbook;
    if (Page != ENLPage::Help) {
        if (code != nl::ui::Handbook || bPhotoDelay || bInputName)
            return;
        if (Page == ENLPage::Play && Bikes.toss.active() && !Bikes.toss.released) {
            Note(TEXT("先按 Esc 放下车，再按 F1 查阅手册。"), 2.0);
            return;
        }
        Handbook.from = Page;
        Handbook.focus = ManualFocus();
        Handbook.choice = PageChoice;
        Handbook.phase = PhaseSeconds;
        if (Page == ENLPage::Play) {
            Sports.pause();
            SportKeys = {};
            Court.cancel();
            bCourtHeld = bCourtTap = false;
            Gesture = {};
            Action.confirm = 0.0;
            Action.arming = Action.buffer = false;
        }
        Page = ENLPage::Help;
        PageChoice = tip(Handbook.focus).page;
        PhaseSeconds = 0.0;
        MenuPointer();
    } else if (code == nl::ui::CloseHandbook) {
        Page = Handbook.from;
        PageChoice = Handbook.choice;
        PhaseSeconds = Handbook.phase;
        MenuPointer();
    } else {
        const int target = turnPage(PageChoice, code, Handbook.focus);
        if (target == PageChoice)
            return;
        PageChoice = target;
        PhaseSeconds = 0.0;
    }
    Hover = -1;
    Clicks.Reset();
}
