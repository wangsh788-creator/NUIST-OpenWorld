// Include at file scope in CampusInput.cpp after ANingliuMode declarations.
nl::PostureAccess ANingliuMode::PostureStatus(int mode) const {
    if (!Sim || !bGameStarted || bRide || Line.state.aboard || Flight.flying || Bump.active() ||
        Sim->driving >= 0 || Bikes.toss.active() || Court.active() || Sports.active() || Track.active() ||
        Record.pending() || Action.posing())
        return nl::PostureAccess::Busy;
    if (School.active())
        return School.canPosture(mode);
    return Sim->canPosture(mode);
}

bool ANingliuMode::LeavePosture() {
    if (!Sim || !Sim->posture.active())
        return true;
    if (School.active()) {
        Sim->posture.reset();
        return true;
    }
    if (Sim->finishPosture())
        return true;
    Note(UTF8_TO_TCHAR(nl::postureReason(nl::PostureAccess::NoHeadroom)), 1.85);
    return false;
}

void ANingliuMode::PostureAction(int code) {
    if (!Sim)
        return;
    if (code == nl::ui::Postures) {
        if (Page != ENLPage::Play && Page != ENLPage::Phone)
            return;
        const auto status = PostureStatus(0);
        if (status == nl::PostureAccess::Busy || status == nl::PostureAccess::Uneven) {
            Note(UTF8_TO_TCHAR(nl::postureReason(status)), 1.86);
            return;
        }
        PoseMenu.open(Sim->posture.goal());
        Open(ENLPage::Postures);
        return;
    }
    const bool menu = Page == ENLPage::Postures;
    if (menu && code == nl::ui::ClosePostures) {
        Open(ENLPage::Play);
        return;
    }
    if (menu && code >= nl::ui::PoseLeft && code <= nl::ui::PoseDown) {
        PoseMenu.navigate(code);
        return;
    }
    if (!menu && Page != ENLPage::Play)
        return;
    const int mode = menu && code == nl::ui::ConfirmPose ? PoseMenu.cursor : nl::PostureMenu::option(code);
    if (mode < 0)
        return;
    PoseMenu.open(mode);
    if (mode == Sim->posture.goal()) {
        if (menu)
            Open(ENLPage::Play);
        return;
    }
    const auto status = PostureStatus(mode);
    if (status != nl::PostureAccess::Ready) {
        if (status == nl::PostureAccess::NoHeadroom)
            Sim->posture.warn();
        if (!menu)
            Note(UTF8_TO_TCHAR(nl::postureReason(status)), 1.85);
        return;
    }
    if (!(School.active() ? School.requestPosture(*Sim, mode) : Sim->requestPosture(mode)))
        return;
    bAutoExit = false;
    if (menu)
        Open(ENLPage::Play);
}
