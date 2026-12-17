if (Shot.StartsWith(TEXT("pose06"))) {
    const bool indoors = Shot.Contains(TEXT("school"));
    const bool group = Shot.Contains(TEXT("group"));
    if (!group)
        EnableFreedom();
    const auto courtyard = nl::V{-1527.86, 261.85};
    SendTo(courtyard, -2.78, City.ground(courtyard).h);
    if (indoors) {
        SchoolAction(nl::ui::FirstBuilding + 1);
        School.pos = {-11.944, 0.318};
        School.facing = nl::turn(School.building().yaw - 1.581);
        School.smoothHeight = School.ground(School.pos);
        School.sync(*Sim);
        ViewYaw = School.facing;
    }
    Person.Gender = Shot.Contains(TEXT("girl")) ? 1 : 0;
    ApplyLook();
    Sim->skytime = 978.0;
    WorldTime = 45.77;
    int mode = 0;
    for (int j = 6; j < Shot.Len(); ++j)
        if (Shot[j] >= TEXT('1') && Shot[j] <= TEXT('7')) {
            mode = Shot[j] - TEXT('0');
            break;
        }
    bFirst = Shot.Contains(TEXT("fp"));
    if (Shot.Contains(TEXT("help"))) {
        if (!bStageOverlay) {
            Act(nl::ui::Handbook);
            if (Shot.Contains(TEXT("more")))
                Act(nl::ui::FirstChapter + 1);
        }
    } else if (Shot.Contains(TEXT("phone")))
        Open(ENLPage::Phone);
    else if (Shot.Contains(TEXT("menu"))) {
        Act(nl::ui::Postures);
        PoseMenu.open(mode);
    } else if (mode) {
        Act(nl::ui::FirstPose + mode);
        for (int i = 0; i < 69; ++i)
            AdvanceGameplay(1.0 / 60, {});
        if (Shot.Contains(TEXT("walk"))) {
            nl::Commands move;
            move.view = Sim->player.ang;
            move.throttle = 1.0;
            for (int i = 0; i < 37; ++i)
                AdvanceGameplay(1.0 / 60, move);
        }
        if (Sim->posture.mode() != mode)
            UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD pose shot %s mode not available"), *Shot);
        ViewYaw = nl::turn(Sim->player.ang + (bFirst ? 0.0 : indoors ? 0.056 : mode == 2 ? 1.73 : 2.53));
        ViewPitch = bFirst ? -0.058 : mode == 2 ? -0.145 : -0.095;
        Zoom = mode == 2 ? 0.73 : mode == 4 || mode == 1 ? 0.776 : 0.965;
    }
    if (Shot.Contains(TEXT("item")))
        Bag.equip(4, 1);
    if (group || Shot.Contains(TEXT("pic"))) {
        Act(nl::ui::Camera);
        if (!group)
            BeginPortrait(true);
        if (Shot.Contains(TEXT("zoom")))
            PhotoFov = 36.0;
    }
    ToastTime = 0.0;
    UpdateMission();
    return;
}
