if (Shot.StartsWith(TEXT("room219")) || Shot.StartsWith(TEXT("noodle")) || Shot.StartsWith(TEXT("parlour"))) {
    Start(true);
    EnableFreedom();
    const bool dormView = Shot.StartsWith(TEXT("room219"));
    const int spot = dormView                          ? nl::commons::home
                     : Shot.StartsWith(TEXT("noodle")) ? nl::commons::dining
                                                       : nl::interiorCount + 5;
    const auto door = nl::teachingSite(spot).outside();
    SendTo(door.p, door.ang, door.h);
    bFirst = false;
    if (!Shot.Contains(TEXT("outside"))) {
        EnterSchool(spot);
        auto turnInRoom = [&](nl::V pos, double localYaw, double pitch) {
            School.pos = pos;
            School.facing = School.building().yaw + localYaw;
            School.smoothHeight = School.ground(pos);
            School.sync(*Sim);
            ViewYaw = School.facing;
            ViewPitch = pitch;
        };
        if (dormView)
            turnInRoom({0.0, 2.84}, 0.0, -0.064);
        else
            turnInRoom({0.02, spot == nl::commons::dining ? 5.38 : 2.59}, 0.0, -0.054);
        if (Shot.Contains(TEXT("side"))) {
            if (dormView)
                turnInRoom({0.55, -0.12}, -1.034, -0.12);
            else if (spot == nl::commons::dining)
                turnInRoom({7.48, 2.53}, -1.287, -0.043);
            else
                turnInRoom({1.11, 0.66}, -1.241, -0.118);
        }
        if (Shot.Contains(TEXT("window")))
            turnInRoom({-0.38, -2.41}, 0.0, 0.048);
        if (Shot.Contains(TEXT("meal"))) {
            turnInRoom(nl::commons::eat(), 0.0, -0.12);
            Tray = 1;
            School.sit(nl::commons::reserved);
            School.sync(*Sim);
            ViewYaw = School.facing;
            ViewPitch = -0.114;
        }
        if (Shot.Contains(TEXT("plan")))
            SchoolAction(nl::ui::Directory);
        bFirst = Shot.Contains(TEXT("first"));
    }
    Sim->skytime = Shot.Contains(TEXT("night")) ? 1252.0 : Shot.Contains(TEXT("glow")) ? 1069.0 : 801.0;
    bViewSet = false;
    ToastTime = 0.0;
    Scenario = Shot;
    return;
}
