// In ReadInput after the Photo branch and F5, before K/C and auto exit.
if (!Flight.flying && !bRide && !Line.state.aboard && Sim->driving < 0 && !Court.active() && !Sports.active() &&
    !Action.drill.active() && !Track.active()) {
    if (press(EKeys::Period) || press(EKeys::MiddleMouseButton)) {
        PostureAction(nl::ui::Postures);
        return;
    }
    if (School.seat < 0) {
        const int target = press(EKeys::LeftControl) || press(EKeys::RightControl) ? 1
                           : press(EKeys::Comma)                                   ? 2
                                                                                   : 0;
        if (target) {
            PostureAction(nl::ui::FirstPose + nl::PostureMenu::toggle(Sim->posture.goal(), target));
            return;
        }
    }
    if (Sim->posture.active()) {
        if (press(EKeys::SpaceBar)) {
            PostureAction(nl::ui::FirstPose);
            return;
        }
        const bool friendPhoto = (press(EKeys::F) || press(EKeys::E)) && CanMeetFriends();
        // P and the group photo stay available with the current gesture.
        if (!friendPhoto &&
            (press(EKeys::E) || press(EKeys::F) || press(EKeys::H) || press(EKeys::U) || press(EKeys::G) ||
             press(EKeys::X) || press(EKeys::Y) || press(EKeys::J) || press(EKeys::K) || press(EKeys::C) ||
             click || hold(EKeys::RightMouseButton) ||
             (bSandbox && (press(EKeys::Z) || press(EKeys::One) || press(EKeys::Two) || press(EKeys::Three) ||
                           press(EKeys::Four) || press(EKeys::Five)))) &&
            !LeavePosture())
            return;
    }
}
