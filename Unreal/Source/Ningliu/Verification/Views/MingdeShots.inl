if (Shot.StartsWith(TEXT("md05"))) {
    EnableFreedom();
    Sim->skytime = Shot.Contains(TEXT("night")) ? 1212.0 : 852.0;
    const bool fp = Shot.Contains(TEXT("fp"));
    if (Shot.Contains(TEXT("door"))) {
        const double offset = Shot.Contains(TEXT("far")) ? 5.42 : 0.0;
        const auto q =
            Shot.Contains(TEXT("north")) ? nl::mingde::outside(offset) : nl::teachingSite(1).outside(offset);
        SendTo(q.p, q.ang, City.ground(q.p, q.h).h);
        bFirst = fp;
        ViewPitch = fp ? (offset > 0.01 ? 0.159 : 0.051) : 0.011;
        ToastTime = 0.0;
        return;
    }
    SchoolAction(nl::ui::FirstBuilding + 1);
    if (Shot.Contains(TEXT("top")))
        SchoolAction(nl::ui::FirstFloor + 6);
    auto position = [&](nl::V q, double yaw, double pitch) {
        School.pos = q;
        School.facing = nl::turn(School.building().yaw + yaw);
        School.smoothHeight = School.ground(q);
        School.sync(*Sim);
        ViewYaw = School.facing;
        ViewPitch = pitch;
        bFirst = fp;
        bViewSet = false;
    };
    if (Shot.Contains(TEXT("room"))) {
        SchoolAction(nl::ui::FirstRoom + 7);
        if (Shot.Contains(TEXT("seat"))) {
            for (int j = 0; j < int(School.chairs.size()); ++j) {
                const auto& c = School.chairs[j];
                if (c.room != nl::mingde::southRooms || c.person >= 0)
                    continue;
                nl::V q;
                if (!School.aisleFor(j, q))
                    continue;
                position(q, -nl::tau * 0.25, -0.04);
                if (School.sit(j)) {
                    School.sync(*Sim);
                    SchoolSeatTime = Seconds;
                    break;
                }
            }
            SchoolAction(nl::ui::RoomActivity);
        }
    } else if (Shot.Contains(TEXT("start")))
        position({-11.944, 0.318}, -1.581, 0.043);
    else if (Shot.Contains(TEXT("link")))
        position({-18.724, -7.263}, 0.342, -0.036);
    else if (Shot.Contains(TEXT("north")))
        position({-16.338, -19.313}, 0.63, -0.051);
    else if (Shot.Contains(TEXT("hall")))
        position({6.721, -28.091}, -1.56, -0.024);
    else if (Shot.Contains(TEXT("court")))
        position({1.232, -31.227}, 2.731, -0.042);
    else if (Shot.Contains(TEXT("arc")))
        position({22.671, -29.135}, 0.569, -0.067);
    else if (Shot.Contains(TEXT("back")))
        position({-18.648, -24.314}, 3.126, 0.033);
    else
        position({-18.924, 0.211}, -0.019, 0.083);
    if (Shot.Contains(TEXT("plan"))) {
        GuidedRoom = 8;
        SchoolAction(nl::ui::Directory);
    }
    ToastTime = 0.0;
    return;
}
