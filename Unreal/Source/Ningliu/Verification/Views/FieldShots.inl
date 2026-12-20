if (Shot.StartsWith(TEXT("pitch"))) {
    using FSite = nl::sports::Site;
    using FPhase = nl::sports::Phase;
    EnableFreedom();
    const bool sprint = Shot.Contains(TEXT("dash"));
    const bool mainField = Shot.Contains(TEXT("main"));
    const auto surface = nl::sports::Field::get(sprint      ? FSite::Straight
                                                : Shot.Contains(TEXT("east")) ? FSite::East
                                                : Shot.Contains(TEXT("west")) ? FSite::West
                                                : mainField ? FSite::Main
                                                            : FSite::Fengyun);
    const int sideGoal = Shot.Contains(TEXT("south")) ? -1 : 1;
    const double heading = surface.heading({0.0, double(sideGoal)});
    SendTo(sprint ? surface.world(-38.37, -59.0) : surface.world(0.0, sideGoal * (surface.length - 14.0)),
           heading, surface.base);
    Sim->skytime = Shot.Contains(TEXT("night")) ? 1189.0 : 879.0;
    Person.Gender = Shot.Contains(TEXT("girl")) ? 1 : 0;
    ApplyLook();
    bHUD = true;
    bFirst = Shot.Contains(TEXT("first"));
    if (Shot.Contains(TEXT("invite"))) {
        ToastTime = 0.0;
        return;
    }
    if (!FieldAction(0))
        return;
    if (sprint) {
        const int frames = Shot.Contains(TEXT("start")) ? 80 : Shot.Contains(TEXT("finish")) ? 1160 : 688;
        for (int j = 0; j < frames && !Sports.finished(); ++j) {
            auto& p = Sim->player;
            if (!Sports.pending())
                p.p += nl::front(heading) * (0.108);
            Sports.tick(1.0 / 60.0, p, heading, {});
        }
        Sim->motion = Sports.finished() || Sports.pending() ? 0.0 : 6.48;
        Sim->cadence = 1.46;
    } else if (Shot.Contains(TEXT("weave"))) {
        FieldAction(1);
        FieldAction(1);
        for (int j = 0; j < 150; ++j)
            Sports.tick(1.0 / 60.0, Sim->player, heading, {});
    } else {
        if (!Shot.Contains(TEXT("free")))
            FieldAction(1);
        const bool keeper = Shot.Contains(TEXT("save"));
        const bool flying = Shot.Contains(TEXT("flight")), goal = Shot.Contains(TEXT("goal"));
        const bool bent = Shot.Contains(TEXT("curve"));
        const double z = surface.length - Sports.feet.z * sideGoal - 0.594;
        ViewYaw = surface.heading({sideGoal * (keeper ? -0.071 : bent ? -3.172 : -2.495), sideGoal * z});
        for (int j = 0; j < 38; ++j)
            Sports.tick(1.0 / 60.0, Sim->player, ViewYaw, {j == 0, true, false, bent && j < 9 ? 1.0 : 0.0});
        if (flying || goal || keeper) {
            for (int j = 0; j < (flying ? 21 : 170) && Sports.phase != FPhase::Settled; ++j)
                Sports.tick(1.0 / 60.0, Sim->player, ViewYaw, {});
        }
    }
    bViewSet = false;
    ToastTime = 0.0;
    return;
}
