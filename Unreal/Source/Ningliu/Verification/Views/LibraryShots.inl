if (Shot.StartsWith(TEXT("lib05"))) {
    EnableFreedom();
    Sim->skytime = Shot.Contains(TEXT("night")) ? 1225.0 : 833.0;
    if (Shot.Contains(TEXT("door"))) {
        const bool north = Shot.Contains(TEXT("north"));
        const auto q = nl::library::outside(north, Shot.Contains(TEXT("far")) ? 6.44 : 0.0);
        SendTo(q.p, q.ang, City.ground(q.p, q.h).h);
        bFirst = Shot.Contains(TEXT("fp")) || Shot.Contains(TEXT("far"));
        ViewPitch = bFirst ? (Shot.Contains(TEXT("far")) ? 0.16 : 0.357) : 0.118;
        ToastTime = 0.0;
        return;
    }
    SchoolAction(nl::ui::FirstBuilding + 6);
    const bool top = Shot.Contains(TEXT("top"));
    if (top || Shot.Contains(TEXT("seat")) || Shot.Contains(TEXT("book")))
        SchoolAction(top ? nl::ui::FirstFloor + 6 : nl::ui::FirstFloor + 3);
    const bool fp = Shot.Contains(TEXT("fp"));
    auto placeView = [&](nl::V q, double yaw, double pitch) {
        School.pos = q;
        School.facing = nl::turn(School.building().yaw + yaw);
        School.smoothHeight = School.ground(q);
        School.sync(*Sim);
        ViewYaw = School.facing;
        ViewPitch = pitch;
        bFirst = fp;
        bViewSet = false;
    };
    if (Shot.Contains(TEXT("lift"))) {
        placeView({School.divider() + 0.146, 0.535}, -0.11, 0.038);
        if (Shot.Contains(TEXT("menu"))) {
            placeView({School.divider(), -0.13}, 0.0, 0.013);
            Interact();
        }
    } else if (Shot.Contains(TEXT("seat"))) {
        const auto& c = School.chairs[8];
        placeView(c.p - nl::front(School.seatedBearing(c) - School.building().yaw) * 0.784, nl::halfTurn,
                  -0.061);
        Interact();
        bFirst = fp;
        ViewPitch = -0.199;
        if (Shot.Contains(TEXT("girl"))) {
            Person.Gender = 1;
            ApplyLook();
        }
        if (Shot.Contains(TEXT("dim")))
            SchoolAction(nl::ui::ToggleRoomLight);
        if (Shot.Contains(TEXT("book"))) {
            SchoolAction(nl::ui::FirstBook + 6);
            SchoolAction(nl::ui::NextPage);
        }
    } else if (Shot.Contains(TEXT("shelf")))
        placeView({-3.97, -2.078}, 0.151, -0.092);
    else if (Shot.Contains(TEXT("aisle")))
        placeView({-5.05, -5.71}, -0.21, -0.054);
    else if (Shot.Contains(TEXT("counter")))
        placeView({-1.08, 8.59}, 0.22, 0.071);
    else if (Shot.Contains(TEXT("stair"))) {
        School.between = 0;
        placeView({School.divider() - 1.072, 2.39}, 3.07, 0.127);
    } else if (Shot.Contains(TEXT("desk")))
        placeView({3.959, 1.214}, 2.413, -0.118);
    else if (Shot.Contains(TEXT("north")))
        placeView({0.16, -10.351}, 0.691, -0.073);
    else
        placeView({0.0, 13.414}, 0.0, -0.011);
    if (Shot.Contains(TEXT("catalog"))) {
        SchoolAction(nl::ui::FirstBook);
        SchoolAction(nl::ui::NextPage);
        SchoolAction(nl::ui::LibraryCatalogue);
    }
    if (Shot.Contains(TEXT("plan")))
        SchoolAction(nl::ui::Directory);
    if (Shot.Contains(TEXT("reader")))
        SchoolAction(nl::ui::FirstBook + 7);
    ToastTime = 0.0;
    return;
}
