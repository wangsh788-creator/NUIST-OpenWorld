// Use the same directory, room and seat actions as the player.
if (bTest && Shot.StartsWith(TEXT("changwang"))) {
    EnableFreedom();
    Sim->skytime = Shot.Contains(TEXT("night")) ? 1185.0 : 950.0;
    SchoolAction(nl::ui::FirstBuilding + 8);
    if (!School.changwang() || School.shownLevel() != 2 || School.rooms.size() != 6) {
        UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD Changwang entry %s"), *Shot);
        return;
    }
    bFirst = true;
    bViewSet = false;
    ViewPitch = -0.022;
    if (Shot.Contains(TEXT("map"))) {
        SchoolAction(nl::ui::Directory);
    } else if (Shot.Contains(TEXT("hall"))) {
        ViewPitch = 0.014;
        if (Shot.Contains(TEXT("tower")) || Shot.Contains(TEXT("door"))) {
            const bool tower = Shot.Contains(TEXT("tower"));
            School.pos = tower ? nl::V{1.04, 4.85} : nl::V{0.0, 1.37};
            const nl::V direction = (tower ? nl::V{-2.61, 4.11} : nl::V{0.065, 9.18}) - School.pos;
            School.facing = nl::turn(School.building().yaw + direction.yaw());
            School.smoothHeight = School.ground(School.pos);
            School.sync(*Sim);
            ViewYaw = School.facing;
            ViewPitch = tower ? -0.079 : 0.025;
        }
    } else {
        const int room = Shot.Contains(TEXT("204"))   ? 3
                         : Shot.Contains(TEXT("203")) ? 2
                         : Shot.Contains(TEXT("201")) ? 0
                         : Shot.Contains(TEXT("206")) ? 5
                                                      : 1;
        SchoolAction(nl::ui::FirstRoom + room);
        School.state(room).slide = Shot.Contains(TEXT("avg")) ? 2 : room == 3 ? 3 : 0;
        if (room == 1 || room == 3) {
            const bool rack = Shot.Contains(TEXT("rack"));
            const nl::V eye = rack ? nl::V{6.33, -5.81} : room == 1 ? nl::V{7.64, -5.765} : nl::V{-4.5, 6.17};
            if (School.canStand(eye) && School.roomAt(eye) == room) {
                const nl::V aim = rack        ? nl::V{9.0, -5.716}
                                  : room == 1 ? nl::V{-4.0, -5.765}
                                              : nl::V{-17.31, 5.82};
                School.pos = eye;
                School.smoothHeight = School.ground(eye);
                School.facing = nl::turn(School.building().yaw + (aim - eye).yaw());
                School.sync(*Sim);
                ViewYaw = School.facing;
                ViewPitch = rack ? -0.064 : room == 1 ? -0.014 : -0.025;
            }
        }
        School.state(room).dim = Shot.Contains(TEXT("dim"));
        if (Shot.Contains(TEXT("seat"))) {
            for (int chair = int(School.chairs.size()) - 1; chair >= 0; --chair) {
                const auto& item = School.chairs[chair];
                if (item.room == room && item.person < 0 && School.aisleFor(chair, School.pos) &&
                    School.sit(chair))
                    break;
            }
            if (School.seat < 0)
                UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD Changwang seating"));
            School.sync(*Sim);
            ViewYaw = School.facing;
            ViewPitch = -0.207;
        }
        if (School.here() != room || (!School.canStand(School.pos) && School.seat < 0))
            UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD Changwang room %d"), room);
    }
    ToastTime = 0.0;
    AnnouncementTime = 0.0;
    return;
}
