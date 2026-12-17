// These shots use the live game state, including contact timing and gate actors.
if (Shot.StartsWith(TEXT("score"))) {
    // Use a real shooting position off the backboard axis. Replaying
    // seven attempts gives different points, makes, attempts and streak.
    EnableFreedom();
    const auto at = nl::hall::court(6.0, 7.0);
    const auto facing = (nl::hall::court(0.0, nl::CourtPlay::goalY) - at).yaw();
    SendTo(at, facing, nl::CourtPlay::deck);
    Sim->skytime = Shot.Contains(TEXT("night")) ? 1191.0 : 850.0;
    if (!Shot.Contains(TEXT("idle"))) {
        Court.begin(Sim->player, facing, false);
        for (int n = 0; n < 7; ++n) {
            Court.step(n == 2 ? 0.01 : Court.ramp * Court.ideal, Sim->player, facing, true, true);
            Court.step(Court.riseTime, Sim->player, facing, false, false);
            for (int j = 0; j < 480 && !Court.ready(); ++j)
                Court.step(1.0 / 60.0, Sim->player, facing, false, false);
        }
        if (Shot.Contains(TEXT("reset")))
            ToggleCourt();
    }
    const auto display = nl::hall::court(0.0, nl::score::wallY) - at;
    ViewYaw = display.yaw();
    ViewPitch = std::atan2(8.995 - 1.712, display.len());
    Open(ENLPage::Photo);
    PhotoFov = 51.0;
    ToastTime = 0.0;
    return;
}
if (Shot.StartsWith(TEXT("basket"))) {
    EnableFreedom();
    const bool north = Shot.Contains(TEXT("north"));
    const double facing = nl::turn((north ? 0.0 : nl::halfTurn) - nl::hall::angle);
    SendTo(nl::hall::court(0.0, north ? 6.0 : -6.0), facing, 0.062);
    Sim->skytime = Shot.Contains(TEXT("night")) ? 1191.0 : 850.0;
    Person.Gender = Shot.Contains(TEXT("girl")) ? 1 : 0;
    ApplyLook();
    Court.review(Sim->player, ViewYaw, Person.Gender == 1, FCString::Atoi(*Shot.Right(1)));
    if (Shot.Contains(TEXT("late")))
        for (int j = 0; j < 20; ++j)
            Court.step(1.0, Sim->player, ViewYaw, false, false);
    bViewSet = false;
    ToastTime = 0.0;
    return;
}
if (Shot.StartsWith(TEXT("spar"))) {
    EnableFreedom();
    SendTo(nl::hall::court(0.0, -1.48), -nl::hall::angle, 0.062);
    Person.Gender = Shot.Contains(TEXT("girl")) ? 1 : 0;
    ApplyLook();
    Sim->skytime = Shot.Contains(TEXT("night")) ? 1197.0 : 969.0;
    Practice(true);
    const bool win = Shot.Contains(TEXT("win")), guard = Shot.Contains(TEXT("guard"));
    const bool hit = Shot.Contains(TEXT("hit")), dodge = Shot.Contains(TEXT("dodge"));
    const bool lose = Shot.Contains(TEXT("lose"));
    int extra = -1;
    for (int i = 0; i < 2400 && !Action.drill.over(); i++) {
        UpdateVisuals(1.0 / 60.0);
        nl::Commands cmd;
        cmd.view = ViewYaw;
        const auto& d = Action.drill;
        bool alert = d.phase == nl::Sparring::Phase::Feint;
        bool go = alert && d.timer > 0.135;
        bool swing = (win || hit) && !Action.striking() && go;
        bool duck = dodge && alert && d.timer > 0.55;
        Gesture = {swing, swing, guard || duck, ViewYaw};
        if (duck) {
            cmd.jump = true;
            cmd.steer = 1.0;
        }
        AdvanceGameplay(1.0 / 60.0, cmd);
        if (hit && Action.landed)
            extra = 5;
        if (guard && d.blocked > 0.0 && extra < 0)
            extra = 3;
        if (duck && extra < 0)
            extra = 10;
        if (!dodge && !guard && !hit && !win && !lose && go)
            break;
        if (extra == 0)
            break;
        if (extra > 0)
            --extra;
    }
    if (hit || dodge || win || lose)
        Zoom = 0.91;
    if (Shot.Contains(TEXT("first"))) {
        bFirst = true;
        ViewYaw = Sim->player.ang;
        ViewPitch = -0.24;
    }
    bViewSet = false;
    ToastTime = 0.0;
    return;
}
if (Shot.StartsWith(TEXT("holdwarn")) || Shot.StartsWith(TEXT("strike")) ||
    Shot.StartsWith(TEXT("teacherdesk")) || Shot.StartsWith(TEXT("teachernote")) ||
    Shot.StartsWith(TEXT("policedesk")) || Shot.StartsWith(TEXT("policenote")) ||
    Shot.StartsWith(TEXT("policearrive")) || Shot.StartsWith(TEXT("conduct")) ||
    Shot.StartsWith(TEXT("stopped"))) {
    const bool police = Shot.StartsWith(TEXT("police")) || Shot == TEXT("conduct");
    const bool free = Shot.StartsWith(TEXT("strike"));
    if (free)
        EnableFreedom();
    if (police) {
        const auto& guard = City.guards[2];
        const auto front = guard.center - guard.stand;
        SendTo(guard.stand + front.unit() * 0.92, (front * -1.0).yaw(), City.ground(guard.stand).h);
    } else
        SendTo({-1528.41, 254.47}, 0.0, 0.075);
    Person.Gender = Shot.Contains(TEXT("girl")) || Shot.StartsWith(TEXT("teacher")) ? 1 : 0;
    ApplyLook();
    Sim->skytime = 999.7333;
    int end = Shot.Contains(TEXT("warn"))                                        ? 28
              : Shot.Contains(TEXT("arrive")) || Shot.Contains(TEXT("approach")) ? 607
              : Shot.Contains(TEXT("stopped"))                                   ? 79
              : Shot.Contains(TEXT("stumble"))                                   ? 92
              : free                                                             ? 15
                                                                                 : 608;
    for (int i = 0; i < end; ++i) {
        UpdateVisuals(1.0 / 60.0);
        bool click = i == 0 || i == 18 || i == 43;
        if (!free)
            click = i == 0;
        Gesture = {click, !free || click, false, ViewYaw};
        AdvanceGameplay(1.0 / 60.0, {});
        auto* response = Response.last();
        if (response && Shot.Contains(TEXT("arrive")) && response->age >= response->duration + 0.31)
            break;
        if (response && Shot.Contains(TEXT("approach")) && response->age >= 0.76 * response->duration)
            break;
        if (Record.inside())
            break;
    }
    if (!free && end == 608 && !Shot.Contains(TEXT("arrive")) && !Shot.Contains(TEXT("approach")) &&
        !Record.inside())
        UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD incident %s"), *Shot);
    if (Record.inside() && (Shot.Contains(TEXT("note")) || Shot == TEXT("conduct"))) {
        MeetInput(true, 0.016);
        for (int i = 0; i < 141; ++i)
            AdvanceGameplay(1.0 / 60.0, {});
        if (police || Shot.Contains(TEXT("signed"))) {
            MeetInput(true, 0.016);
            for (int i = 0; i < 46; ++i)
                AdvanceGameplay(1.0 / 60.0, {});
        }
        if (Shot == TEXT("conduct")) {
            MeetInput(true, 0.016);
            Open(ENLPage::Phone);
        }
    }
    if (free) {
        ViewYaw += 1.02;
        ViewPitch = -0.061;
        Zoom = 0.7;
    }
    bViewSet = false;
    ToastTime = 0.0;
    return;
}
if (Shot.StartsWith(TEXT("aerial"))) {
    SendTo({-1528.41, 254.47}, 0.0, 0.075);
    Open(ENLPage::Album);
    SelectPhoto(AlbumFiles.Num() + FCString::Atoi(*Shot.Right(2)));
    ToastTime = 0.0;
    return;
}
