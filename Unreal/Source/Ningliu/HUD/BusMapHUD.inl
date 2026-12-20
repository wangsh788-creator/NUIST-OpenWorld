// Inside localMap, after the player arrow, before the north marker and credit.
// Full-map controls register after the generic zone(nl::ui::MarkAtCursor) so clicks go to the
// visible station or drawer. The minimap never registers a hotspot.
if (hasLine && !sportFocus) {
    using LoopBox = nl::busui::Box;
    const nl::busui::Drawer drawer({x, y, w, h}, full && M->BusUI.open);
    const auto& service = campusLine.state;
    const int linePoint = linePassenger          ? service.exitStop
                          : service.waiting >= 0 ? service.waiting
                          : M->Pin.IsSet         ? nl::busui::pinned(campusLine, M->Pin.Location)
                                                 : -1;
    const double ruler = (size > 1900 ? 250.0 : size > 800 ? 100.0 : 50.0) * step;
    const LoopBox scaleBlock{x + w - ruler - 44.0, y + h - 66.0, ruler + 28.0, 52.0};
    const auto showMark = [&](const LoopBox& b) {
        if (full)
            return !drawer.hides(b) && !b.covers(scaleBlock, 2.0);
        return drawer.map.contains(b) && b.bottom() < y + h - 20.0 && !b.covers({x + 7.0, y + 7.0, 31.0, 31.0});
    };
    const auto panelZone = [&](int id, const LoopBox& b) {
        return zone(id, b.x, b.y, b.w, b.h);
    };
    const auto busPos = at(campusLine.pose().p);
    const auto icon = LoopBox::around(busPos, full ? 34.0 : 23.0, full ? 25.0 : 16.0);
    const bool vehicleVisible = showMark(icon) && (full || linePassenger || (busPos - play).size2() > 225.0);
    const bool numbered = full && (drawer.open || size < 1660.0);
    for (int station = 0; station < nl::busui::count; ++station) {
        const auto q = at(campusLine.stops[station].curb.p);
        const bool important = station == linePoint;
        const double d = numbered ? 26.0 : full ? 13.0 : important ? 11.0 : 7.0;
        auto mark = LoopBox::around(q, d, d);
        if (!showMark(mark))
            continue;
        if ((vehicleVisible && mark.covers(icon, 3.0)) || (!linePassenger && (q - play).size2() < 280.0)) {
            if (!numbered)
                continue;
            bool moved = false;
            for (double offset : {-32.0, 32.0}) {
                const auto alternative = LoopBox::around(q + nl::V{0.0, offset}, d, d);
                if (!showMark(alternative) || alternative.covers(icon, 3.0))
                    continue;
                line(q.x, q.z, q.x, q.z + offset, lineDark, 3.0);
                line(q.x, q.z, q.x, q.z + offset, lineTeal, 1.5);
                mark = alternative;
                moved = true;
                break;
            }
            if (!moved)
                continue;
        }
        const bool highlighted = numbered && panelZone(nl::busui::stopBase + station, mark);
        const uint32 hue = highlighted ? Ivory : important ? lineGold : lineTeal;
        rect(mark.x - 1.0, mark.y - 1.0, d + 2.0, d + 2.0, BlueBlack, 0.96);
        rect(mark.x + 1.0, mark.y + 1.0, d - 2.0, d - 2.0, hue);
        if (numbered)
            word(FString::FromInt(station + 1), mark.centre().x, mark.centre().z - 0.8, 15, lineDark, true,
                 0.5);
    }
    if (vehicleVisible) {
        rect(icon.x - 2.0, icon.y - 2.0, icon.w + 4.0, icon.h + 4.0, lineDark);
        const bool hot = full && panelZone(nl::busui::fit, icon);
        badge(TEXT("E1"), icon.x, icon.y, icon.w, icon.h, hot ? Ivory : lineGold, Ink);
        const auto nose = busPos + nl::front(campusLine.pose().ang) * (full ? 23.0 : 17.0);
        if (showMark(LoopBox::around(nose, 7.0, 7.0))) {
            rect(nose.x - 3.0, nose.z - 3.0, 6.0, 6.0, BlueBlack);
            rect(nose.x - 2.0, nose.z - 2.0, 4.0, 4.0, lineGold);
        }
    }
    if (full) {
        M->BusUI.mapWidth = w;
        M->BusUI.mapHeight = h;
        const auto& tab = drawer.tab;
        const bool active = panelZone(nl::busui::toggle, tab);
        rect(tab.x, tab.y, tab.w, tab.h, active ? Ivory : lineDark, 0.98);
        badge(TEXT("E1"), tab.x + 4.0, tab.y + 4.0, 37.0, 26.0, lineTeal, Ink);
        word(drawer.open ? TEXT("收起环线") : TEXT("东苑环线"), tab.x + 51.0, tab.y + 16.0, 16,
             active ? Ink : Ivory, true);
        word(TEXT("L"), tab.right() - 12.0, tab.y + 16.0, 15, active ? Ink : Ice, true, 1.0);
        if (drawer.open) {
            const auto& card = drawer.body;
            panelZone(nl::busui::background, card);
            rect(card.x, card.y, card.w, card.h, lineDark, 0.975);
            rect(card.x, card.y, 3.0, card.h, lineTeal);
            word(linePassenger ? TEXT("选下车站   1–6") : TEXT("去候车区   1–6"), card.x + 17.0, card.y + 25.0,
                 17, Ivory, true);
            const auto& centre = drawer.centre;
            const bool centreHot = panelZone(nl::busui::fit, centre);
            rect(centre.x, centre.y, centre.w, centre.h, centreHot ? Ivory : Deep);
            word(TEXT("全线"), centre.centre().x, centre.centre().z, 15, centreHot ? Ink : Ice, true, 0.5);
            for (int station = 0; station < nl::busui::count; ++station) {
                const auto& rowBox = drawer.rows[station];
                const auto mid = rowBox.centre();
                const bool hot = panelZone(nl::busui::stopBase + station, rowBox);
                const bool selected = linePoint == station;
                const bool live = campusLine.currentStop() == station;
                const auto bg = hot ? Ivory : selected ? 0x225356 : live ? 0x214960 : Deep;
                rect(rowBox.x, rowBox.y, rowBox.w, rowBox.h, bg, hot || selected ? 1.0 : 0.66);
                const uint32 hue = selected ? lineGold : lineTeal;
                badge(FString::FromInt(station + 1), rowBox.x + 8.0, mid.z - 12.0, 24.0, 24.0, hue, Ink);
                word(loopName(station), rowBox.x + 41.0, mid.z, 16, hot ? Ink : Ivory, true, 0, 1.0, false,
                     118.0);
                const FString status = selected && linePassenger                ? TEXT("预约下车")
                                       : selected && service.waiting == station ? TEXT("正在候车")
                                                                                : loopEta(station);
                word(status, rowBox.right() - 10.0, mid.z, 14,
                     hot        ? Ink
                     : selected ? lineGold
                                : Ice,
                     true, 1.0, 1.0, false, 92.0);
            }
            const auto& bar = drawer.main;
            if (loopAction != nl::busui::Action::None) {
                const bool queued = service.waiting >= 0;
                const double buttonWidth = queued ? bar.w - drawer.jump.w - 5.0 : bar.w;
                button(nl::busui::action, bar.x, bar.y, buttonWidth, bar.h, loopVerb(loopAction),
                       loopContext.fallback() ? TEXT("J") : TEXT("F"), true);
                if (queued)
                    button(nl::busui::skip, drawer.jump.x, bar.y, drawer.jump.w, bar.h, TEXT("快进"),
                           TEXT("J"));
            } else {
                rect(bar.x, bar.y, bar.w, bar.h, Deep);
                word(TEXT("点击站名  /  数字 1–6"), bar.centre().x, bar.centre().z, 15, Ice, true, 0.5);
            }
        }
    }
}
