if (Shot.StartsWith(TEXT("delay07"))) {
    EnableFreedom();
    const auto& platform07 = Line.stops[1];
    SendTo(platform07.curb.p, platform07.curb.ang, platform07.curb.h);
    WorldTime = 18.63;
    Sim->skytime = 962.0;
    ToastTime = 0.0;
    auto& car07 = Sim->cars[0];
    Line.restore({platform07.arrival + 11.55});
    car07.pose = Line.pose();
    car07.speed = 0.0;
    car07.vel = {};
    car07.braking = true;
    Line.restore({platform07.arrival + 1.0});
    BusAction(nl::busui::action);
    Line.requestExit();
    for (int k = 0; k < 600 && Line.state.aboard; ++k) {
        Line.advance(0.05, Sim->player, false, Sim.Get());
        const auto r = BusRelief.tick(Line, *Sim, 0.05);
        if (BusRelief.offered(Line) && !Shot.Contains(TEXT("resume")))
            break;
        if (r.site >= 0) {
            BusEventResult(r.event);
            break;
        }
    }
    if (Line.state.aboard) {
        ViewYaw = Line.pose().ang + (Shot.Contains(TEXT("out")) ? 0.57 : 0.0);
        ViewPitch = -0.109;
        bFirst = !Shot.Contains(TEXT("out"));
    } else {
        bFirst = false;
        if (Shot.Contains(TEXT("back")))
            ViewYaw = Sim->player.ang;
    }
    return;
}
if (Shot.StartsWith(TEXT("meet07"))) {
    using Buddies = nl::CampusContacts;
    using Point07 = nl::ContactSpot;
    const int id = Shot.Len() >= 7 ? FMath::Clamp(int(Shot[6] - TEXT('0')), 0, 2) : 0;
    const int branch = Shot.Contains(TEXT("second")) ? 1 : 0;
    const auto at = Buddies::meeting(id);
    EnableFreedom();
    SendTo({-1527.86, 261.85}, -2.78, 0.055);
    Sim->skytime = Shot.Contains(TEXT("night")) ? 1130.0 : 1023.0;
    Weather = Shot.Contains(TEXT("rain")) ? 0.72 : 0.108;
    WorldTime = 18.63;
    ToastTime = 0.0;
    auto context = ContactContext();
    context.onFoot = true;
    auto finishOne = [&](int who, int slot) {
        const Point07 here = Buddies::meeting(who);
        Contacts.invite(who, slot, context);
        Contacts.interact(who, here, context);
        if (who == 0 && slot == 0)
            Contacts.read(5, context);
        else if (who == 1 && slot == 0)
            Contacts.courtStep(0, 0, 1, 1, context);
        else if (who == 2 && slot == 1)
            Contacts.study(4, context);
        else
            Contacts.interact(who, Buddies::objective(who, slot), context);
        Contacts.interact(who, here, context);
    };
    if (Shot.Contains(TEXT("phone"))) {
        Open(ENLPage::Phone);
        return;
    }
    if (Shot.Contains(TEXT("gift")) || Shot.Contains(TEXT("letter"))) {
        for (int j = 0; j < 3; ++j)
            for (int k = 0; k < 2; ++k)
                finishOne(j, k);
        ContactAction(nl::ui::Contacts);
        ContactAction(nl::ui::FirstContact + id);
        ContactAction(Shot.Contains(TEXT("letter")) ? nl::ui::Letter : nl::ui::Gifts);
        if (Shot.Contains(TEXT("gift")))
            ContactAction(nl::ui::FirstGift + branch);
        return;
    }
    if (Shot.Contains(TEXT("chat")) || Shot.Contains(TEXT("lock"))) {
        ContactAction(nl::ui::Contacts);
        ContactAction(nl::ui::FirstContact + id);
        if (Shot.Contains(TEXT("lock")))
            ContactAction(nl::ui::Letter);
        if (Shot.Contains(TEXT("rain")))
            ContactAction(nl::ui::FirstTopic + 1);
        return;
    }
    if (Shot.Contains(TEXT("map"))) {
        for (int j = 0; j < 3; ++j)
            Contacts.invite(j, j % 2, context);
        Contacts.track(id);
        ContactRoute();
        RouteUpdate();
        Open(ENLPage::Map);
        MapCenter = {-1890.0, 241.0};
        MapSize = 1515.0;
        return;
    }
    Contacts.invite(id, branch, context);
    if (Shot.Contains(TEXT("active")) || Shot.Contains(TEXT("cancel"))) {
        ContactAction(nl::ui::Contacts);
        if (Shot.Contains(TEXT("cancel")))
            ContactAction(nl::ui::CancelInvitation);
        return;
    }
    auto stand = ContactActor(id, false);
    const auto target = nl::V{stand.x, stand.z};
    // On the upper west concourse, the approach follows the aisle, not the back wall.
    const auto p = id == 1 ? target + nl::right(at.yaw) * 2.09 + nl::front(at.yaw) * 0.24
                           : target - nl::front(at.yaw) * 2.05 - nl::right(at.yaw) * 0.73;
    const double yaw = (target - p).yaw();
    SendTo(p, yaw, City.ground(p, stand.h, 0.52).h);
    if (Shot.Contains(TEXT("done"))) {
        Contacts.interact(id, at, context);
        if (id == 0)
            Contacts.read(5, context);
        else if (id == 1)
            Contacts.shot(false, context);
        else
            Contacts.study(2, context);
    }
    if (Shot.Contains(TEXT("out")))
        ContactMeet();
    ContactRoute();
    RouteUpdate();
    ViewYaw = yaw;
    ViewPitch = -0.13;
    bFirst = Shot.Contains(TEXT("face"));
    ToastTime = 0.0;
    return;
}
