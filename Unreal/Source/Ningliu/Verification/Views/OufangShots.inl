// Exercise the eighth directory tile before composing a view. These tests
// catch a stale library/commons index even if the exterior still loads.
if (bTest && Shot.StartsWith(TEXT("oufang"))) {
    EnableFreedom();
    Sim->skytime = Shot.Contains(TEXT("night")) ? 1190.0 : 915.0;
    SchoolAction(nl::ui::FirstBuilding + 7);
    if (!School.oufang() || School.shownLevel() != 2) {
        UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD Ou Fang entry %s"), *Shot);
        return;
    }
    auto placeOu = [&](nl::V q, double yaw, double pitch) {
        School.pos = q;
        School.smoothHeight = School.ground(q);
        School.facing = nl::turn(School.building().yaw + yaw);
        School.sync(*Sim);
        ViewYaw = School.facing;
        ViewPitch = pitch;
        bFirst = true;
        bViewSet = false;
    };
    if (Shot.Contains(TEXT("305")) || Shot.Contains(TEXT("205")) || Shot.Contains(TEXT("705"))) {
        if (Shot.Contains(TEXT("305")))
            School.changeLevel(2);
        if (Shot.Contains(TEXT("705")))
            School.changeLevel(6);
        School.state(4).slide = 1;
        placeOu({5.19, 5.745}, -nl::tau * 0.25, -0.018);
    } else if (Shot.Contains(TEXT("201"))) {
        SchoolAction(nl::ui::FirstRoom);
        School.state(0).slide = 1;
        const auto& r = School.rooms[0];
        placeOu({r.a + 5.88, r.center()}, -nl::tau * 0.25, -0.063);
    } else if (Shot.Contains(TEXT("prism"))) {
        placeOu({11.90, 26.65}, 1.534, -0.19);
    } else if (Shot.Contains(TEXT("pendulum"))) {
        placeOu({8.61, 27.61}, -1.322, 0.004);
    } else if (Shot.Contains(TEXT("walk"))) {
        placeOu({9.18, 18.5}, 2.97, -0.015);
    } else if (!Shot.Contains(TEXT("map"))) {
        placeOu({nl::oufang::axis, 39.21}, 0.0, 0.018);
    }
    if (Shot.Contains(TEXT("map")))
        SchoolAction(nl::ui::Directory);
    ToastTime = 0.0;
    return;
}
