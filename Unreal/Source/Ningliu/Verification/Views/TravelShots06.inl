if (Shot.StartsWith(TEXT("line06")) && Line.ready()) {
    const bool atStop =
        Shot.Contains(TEXT("stop")) || Shot.Contains(TEXT("door")) || Shot.Contains(TEXT("queue"));
    int index = 0;
    if (Shot.StartsWith(TEXT("line06stop")) && Shot.Len() > 10)
        index = FMath::Clamp(int(Shot[10] - TEXT('0')), 0, 5);
    const auto& station = Line.stops[index];
    const auto q = station.curb;
    SendTo(q.p, q.ang, q.h);
    Sim->skytime = Shot.Contains(TEXT("night")) ? 1178.0 : 913.0;
    Line.restore({station.arrival + 1.4});
    WorldTime = 18.63;
    if (atStop) {
        ViewYaw = nl::turn((Line.doorway().p - q.p).yaw() - 0.27);
        ViewPitch = -0.136;
        if (Shot.Contains(TEXT("queue"))) {
            Line.restore({station.arrival + 13.1});
            BusAction(nl::busui::action);
        }
        if (Shot.Contains(TEXT("door"))) {
            bFirst = true;
            ViewYaw += 0.46;
            ViewPitch = -0.112;
        }
        if (Shot.Contains(TEXT("stop"))) {
            const auto p = station.at.p - nl::front(station.at.ang) * 6.43 + nl::right(station.at.ang) * 0.54;
            SendTo(p, (q.p - p).yaw(), City.ground(p).h);
            ViewPitch = -0.12;
            Zoom = 1.24;
        }
    } else if (Shot.Contains(TEXT("map")) || Shot.Contains(TEXT("fit"))) {
        Open(ENLPage::Map);
        BusAction(nl::busui::fit);
        BusAction(nl::busui::stopBase + 4);
        if (Shot.Contains(TEXT("map")))
            BusAction(nl::busui::toggle);
    } else {
        BusAction(nl::busui::action);
        Line.advance(12.5, Sim->player, false, Sim.Get());
        bFirst = !Shot.Contains(TEXT("out"));
        ViewYaw = Line.pose().ang + (bFirst ? -0.185 : 0.793);
        ViewPitch = bFirst ? -0.134 : -0.075;
        Open(ENLPage::Map);
        BusAction(nl::busui::fit);
        BusAction(nl::busui::stopBase + 3);
        if (!Shot.Contains(TEXT("select")))
            Open(ENLPage::Play);
    }
    UpdateMission();
    ToastTime = 0.0;
    return;
}
if (Shot.StartsWith(TEXT("bag06"))) {
    EnableFreedom();
    SendTo({-1527.86, 261.85}, -2.78, 0.055);
    Sim->skytime = 969.0;
    WorldTime = 81.77;
    Person.Gender = Shot.Contains(TEXT("girl")) ? 1 : 0;
    ApplyLook();
    if (!Shot.Contains(TEXT("wear"))) {
        Act(nl::ui::Bag);
        Act(nl::ui::FirstItem + 3);
        if (Shot.Contains(TEXT("assign"))) {
            Act(nl::ui::ChooseSlot);
            Act(nl::ui::NextItem);
        }
        if (Shot.Contains(TEXT("slots"))) {
            Act(nl::ui::ChooseSlot);
            Act(nl::ui::FirstSlot);
        }
        if (Shot.Contains(TEXT("use")))
            Act(nl::ui::Equip);
    } else {
        const int id = FMath::Clamp(int(Shot[9] - TEXT('0')), 1, 8);
        const bool back = Shot.Contains(TEXT("back"));
        Bag.equip(id, back ? 2 : 1);
        bFirst = Shot.Contains(TEXT("fp"));
        ViewYaw = nl::turn(Sim->player.ang + (bFirst ? 0.0 : back ? 0.393 : 2.58));
        ViewPitch = bFirst ? -0.226 : -0.097;
        Zoom = 0.957;
    }
    UpdateMission();
    ToastTime = 0.0;
    return;
}
