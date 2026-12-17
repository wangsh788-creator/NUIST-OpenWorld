// Include in ANingliuHUD::DrawHUD before TeachingHUD.inl. All coordinates
// come from the active TeachingPlan. The doorway is at the foot of the plan.
if (M->School.social() && (page == ENLPage::Directory || (page == ENLPage::Play && M->bHUD))) {
    const auto& room = M->School;
    const auto& issue = M->Edition;
    using Beat = nl::story::Beat;
    const bool dorm = nl::commons::dorm(room.site), hall = nl::commons::kitchen(room.site);
    const bool friends = room.site == nl::commons::dining;
    const bool story = M->StoryLive(), active = story && M->StorySite() == room.site;
    const bool choosing = active && issue.beat == Beat::Keys;
    const bool tableGoal = active && issue.beat == Beat::Table;
    const bool carrying = M->Tray >= 0 && M->Tray < 3;
    const bool collect = tableGoal && (!carrying || M->Tray != issue.meal);
    const bool doors = story && !active && !issue.done() && !issue.editing();
    const int mine = story && dorm ? issue.bed : -1;
    const bool ownBed = mine >= 0 && mine < 4;
    const int atBed = dorm ? nl::commons::byBed(room.pos) : -1;
    const int atWindow = hall ? nl::commons::byWindow(room.pos) : -1;
    const bool seated = room.seat >= 0;
    const bool full = page == ENLPage::Directory;
    const FString title = M->SchoolName(), place = M->RoomLabel(0);
    const auto bedName = [](int k) {
        return FString(UTF8_TO_TCHAR(nl::story::beds[k]));
    };
    const auto mealName = [](int k) {
        return FString(UTF8_TO_TCHAR(nl::story::dishes[k]));
    };
    const auto task = !story    ? FString()
                      : collect ? FString(TEXT("到取餐窗口重新领取餐盘"))
                      : tableGoal && room.seat == nl::commons::reserved
                          ? FString(TEXT("和室友商量明天的外勤路线"))
                          : M->StoryTask();
    int empty = 0;
    for (int i = 0; i < int(room.chairs.size()); ++i)
        if (room.chairs[i].person < 0 && i != room.seat)
            ++empty;
    const auto state = dorm ? (ownBed       ? FString(TEXT("我的床位  ·  ")) + bedName(mine)
                               : choosing   ? FString(TEXT("床位未选"))
                               : atBed >= 0 ? bedName(atBed)
                                            : FString(TEXT("靠近床位可以休息")))
                       : hall && carrying
                           ? FString(TEXT("餐盘  ·  ")) + mealName(M->Tray)
                           : FString::Printf(TEXT("空座  %d / %d"), empty, int(room.chairs.size()));
    constexpr uint32 Sea = 0x83dfc4, Occupied = 0x678390, Rim = 0x62828d;
    auto outline = [&](double x, double y, double w, double h, uint32 color, double thick) {
        rect(x, y, w, thick, color);
        rect(x, y + h - thick, w, thick, color);
        rect(x, y + thick, thick, h - 2 * thick, color);
        rect(x + w - thick, y + thick, thick, h - 2 * thick, color);
    };
    auto pointer = [&](double x, double y, double yaw, double size) {
        const auto a = nl::front(yaw), b = a.cw();
        auto ray = [&](double f, double u, double v, double q, uint32 color, double thick) {
            const auto from = (a * f + b * u) * size, to = (a * v + b * q) * size;
            line(x + from.x, y + from.z, x + to.x, y + to.z, color, thick);
        };
        for (int k = 0; k < 2; ++k) {
            const uint32 col = k ? White : BlueBlack;
            const double pen = size * (k ? 0.29 : 0.61);
            ray(-0.43, 0.0, 0.91, 0.0, col, pen);
            for (double side : {-1.0, 1.0}) {
                ray(1.0, 0.0, -0.55, 0.56 * side, col, pen);
                ray(-0.55, 0.56 * side, -0.31, 0.0, col, pen);
            }
        }
    };
    auto drawRoom = [&](double x, double y, double w, double h) {
        const double a = room.innerW(), b = room.innerD(), k = std::min(w / (2 * a), h / (2 * b));
        const double cx = x + w * 0.5, cy = y + h * 0.5;
        auto X = [&](double u) {
            return cx + u * k;
        };
        auto Z = [&](double v) {
            return cy + v * k;
        };
        auto box = [&](double u, double v, double dx, double dz, uint32 color) {
            rect(X(u - 0.5 * dx), Z(v - 0.5 * dz), k * dx, k * dz, color);
        };
        auto target = [&](double u, double v, double dx, double dz) {
            const double e = full ? 5.0 : 2.0;
            outline(X(u - 0.5 * dx) - e, Z(v - 0.5 * dz) - e, k * dx + 2 * e, k * dz + 2 * e, Sun,
                    full ? 3.5 : 1.8);
        };
        box(0, 0, 2 * a, 2 * b, 0x163b48);
        outline(X(-a) - 2, Z(-b) - 2, 2 * a * k + 4, 2 * b * k + 4, Rim, full ? 3.0 : 1.5);
        if (dorm) {
            box(0.0, -4.31, 3.17, 0.51, 0x355662);
            line(X(-2.08), Z(-b), X(2.08), Z(-b), Sky, full ? 5.0 : 2.0);
            if (full)
                word(TEXT("窗台"), cx, Z(-4.31), 15, Ivory, true, 0.5);
            for (double u : {-2.43, 2.43}) {
                box(u, 3.72, 2.22, 0.92, 0x416171);
                if (full)
                    word(TEXT("衣柜"), X(u), Z(3.72), 16, Pale, false, 0.5);
            }
            constexpr uint32 quilts[] = {0x82a9c2, 0xd6ab80, 0x91b09a, 0xb3a1bf};
            for (int i = 0; i < 4; ++i) {
                const auto q = nl::commons::bunk[i];
                const double side = q.x < 0.0 ? -1.0 : 1.0;
                box(q.x, q.z, 1.48, 2.38, quilts[i]);
                box(q.x, q.z - 0.91, 0.96, 0.326, Ivory);
                box(q.x, q.z - 0.605, 1.48, 0.087, Deep);
                box(side * 1.86, q.z - 0.34, 0.41, 0.45, 0x527482);
                if (full) {
                    box(side * 1.91, q.z + 0.75, 0.23, 0.505, Rim);
                    word(FString::Printf(TEXT("%02d"), i + 1), X(q.x), Z(q.z - 0.122), 22, Ink, true, 0.5);
                    word(bedName(i), X(q.x), Z(q.z + 0.36), 16, Ink, true, 0.5, 1.0, false, 1.37 * k);
                }
                if (i == mine)
                    box(q.x, q.z + 0.96, 1.48, 0.31, Sea);
                if (active && (choosing || i == mine))
                    target(q.x, q.z, 1.48, 2.38);
                else if (i == atBed || i == mine)
                    outline(X(q.x - 0.74), Z(q.z - 1.19), 1.48 * k, 2.38 * k, Sea, full ? 3.0 : 2.0);
            }
        } else {
            for (int side : {-1, 1}) {
                if (!hall)
                    box(side * (a - 0.43), 0.57, 0.83, 7.5, 0x305563);
                for (int i = 0; i < (hall ? 3 : 2); ++i) {
                    const double mid = hall ? -0.51 + (i - 1) * 5.69 : -2.08 + i * 4.26,
                                 half = hall ? 2.37 : 1.685;
                    line(X(side * a), Z(mid - half), X(side * a), Z(mid + half), Sky, full ? 4.0 : 1.7);
                }
            }
            if (hall) {
                box(0.0, -6.85, 2 * a, 3.72, 0x0d303a);
                constexpr uint32 kitchens[] = {0x9e4430, 0x156358, 0x255684};
                for (int i = 0; i < 3; ++i) {
                    const auto q = nl::commons::counter[i];
                    const double u = q.x, v = q.z - 1.526;
                    box(u, v, 5.417, 2.64, kitchens[i]);
                    if (active && (issue.beat == Beat::Dinner || collect))
                        target(u, v, 5.417, 2.64);
                    if (full) {
                        word(FString::Printf(TEXT("%02d  号窗口"), i + 1), X(u), Z(v - 0.596), 15, 0xffdb9f,
                             true, 0.5);
                        word(mealName(i), X(u), Z(v + 0.395), 19, Ivory, true, 0.5, 1.0, false, 5.07 * k);
                    } else
                        word(FString::FromInt(i + 1), X(u), Z(v), 14, White, true, 0.5);
                    box(u, q.z + 0.21, 1.637, 0.166, i == atWindow ? Ivory : Ice);
                }
            } else {
                box(0.0, -4.62, 10.56, 0.92, 0x40616e);
                if (full)
                    word(TEXT("储物柜"), cx, Z(-4.62), 17, Ivory, true, 0.5);
            }
            for (int i = 0; i < int(room.desks.size()); ++i) {
                const auto& desk = room.desks[i];
                const auto q = desk.middle;
                const bool shared = friends && i == nl::commons::sharedTable;
                const bool mark = shared && tableGoal && !collect;
                box(q.x, q.z, desk.width, 0.98, mark ? Sun : shared ? Amber : hall ? 0xad9171 : 0xc8a078);
                if (full) {
                    const auto text = shared ? FString(TEXT("室友桌")) : FString::Printf(TEXT("%02d"), i + 1);
                    word(text, X(q.x), Z(q.z), hall ? 15 : 20, Ink, true, 0.5, 1.0, false,
                         (desk.width - 0.12) * k);
                }
                if (mark)
                    target(q.x, q.z, desk.width + 0.11, 2.173);
            }
            for (int i = 0; i < int(room.chairs.size()); ++i) {
                const auto& seat = room.chairs[i];
                const auto q = seat.p;
                const bool mark = tableGoal && !collect && i == nl::commons::reserved;
                const double side = std::max(full ? 12.0 : 4.0, 0.44 * k);
                const double left = X(q.x) - 0.5 * side, top = Z(q.z) - 0.5 * side;
                rect(left, top, side, side,
                     mark              ? Sun
                     : i == room.seat  ? White
                     : seat.person < 0 ? Sea
                                       : Occupied);
                if (full && seat.person >= 0)
                    line(left + 2, top + side - 2, left + side - 2, top + 2, Deep, 1.7);
                if (mark && full && i != room.seat)
                    diamond(X(q.x), Z(q.z), 7.0, Sun);
            }
        }
        const double exit = dorm ? 0.584 : 0.944;
        line(X(-exit), Z(b), X(exit), Z(b), doors ? Sun : Sea, full ? 7.0 : 3.0);
        if (full)
            word(TEXT("出口"), cx, Z(b) + 20, 16, doors ? Sun : Sea, true, 0.5);
        const double size = seated && hall ? (full ? 9.5 : 5.6) : (full ? 15.0 : 9.0);
        pointer(X(room.pos.x), Z(room.pos.z), M->ViewYaw - room.building().yaw, size);
    };
    if (full) {
        const double mapW = dorm ? 564.0 : hall ? 790.0 : 696.0;
        const double wide = mapW + 386.0, left = C - wide * 0.5, top = Y - 356.0, rightEdge = left + wide;
        const double side = left + mapW + 42.0;
        rect(0.0, 0.0, W, H, BlueBlack, 0.935);
        word(title, left, top + 27, 36, Ivory, true, 0.0, 1.0, false, 304.0);
        word(place, left + 320, top + 32, 19, Ice, true);
        word(M->Clock(), rightEdge - 181, top + 29, 21, Ivory, true, 1.0);
        button(nl::ui::ResumePlay, rightEdge - 149, top, 149, 52, TEXT("返回"), TEXT("Esc"));
        line(left, top + 78, rightEdge, top + 78, Pale, 1.0, 0.38);
        rect(left, top + 103, mapW, 519, Ink);
        drawRoom(left + 24, top + 128, mapW - 48, 452.0);
        word(active  ? TEXT("当前目标")
             : doors ? TEXT("下一站")
                     : TEXT("当前位置"),
             side, top + 125, 17, active ? Sun : Ice, true);
        word(story && !issue.done() && !issue.editing() ? task : place, side, top + 166, 23, Ivory, true, 0.0,
             1.0, false, 339.0);
        word(state, side, top + 207, 18, Pale, false, 0.0, 1.0, false, 337.0);
        line(side, top + 244, rightEdge, top + 244, Pale, 1.0, 0.27);
        pointer(side + 12, top + 287, 0.0, 13.0);
        word(TEXT("你的位置与朝向"), side + 40, top + 286, 18, Ivory);
        if (dorm) {
            rect(side + 2, top + 329, 19, 5, Sky);
            word(TEXT("窗台"), side + 40, top + 331, 18, Ivory);
            if (ownBed) {
                outline(side + 3, top + 367, 17, 17, Sea, 3.0);
                word(TEXT("我的床位"), side + 40, top + 376, 18, Ivory);
            }
        } else {
            rect(side + 4, top + 323, 16, 16, Sea);
            word(TEXT("空座"), side + 40, top + 331, 18, Ivory);
            rect(side + 171, top + 323, 16, 16, Occupied);
            line(side + 173, top + 337, side + 185, top + 325, Deep, 2.0);
            word(TEXT("有人"), side + 207, top + 331, 18, Ivory);
            if (friends) {
                rect(side + 1, top + 370, 22, 12, Amber);
                word(TEXT("室友桌"), side + 40, top + 376, 18, Ivory);
            }
        }
        if (active || doors) {
            outline(side + 2, top + 412, 20, 18, Sun, 3.0);
            word(doors ? TEXT("出门前往下一站") : TEXT("主线目标"), side + 40, top + 421, 18, Sun, true);
        }
        line(side, top + 460, rightEdge, top + 460, Pale, 1.0, 0.27);
        word(room.commonRoom.dim ? TEXT("夜灯模式") : TEXT("灯光已开"), side, top + 501, 17, Pale);
        word(TEXT("返回后按 L 切换灯光"), rightEdge, top + 501, 16, Ice, true, 1.0);
        button(nl::ui::LeaveBuilding, side, top + 555, 344, 54, TEXT("离开本楼"), TEXT("R"));
        line(left, top + 647, rightEdge, top + 647, Pale, 1.0, 0.36);
        const auto tip = dorm    ? (active   ? TEXT("走到亮框标出的床边，按 F 互动。")
                                    : ownBed ? TEXT("回到自己的床边，按 G 小睡一小时。")
                                             : TEXT("靠近任一床位，按 G 小睡一小时。"))
                         : !hall ? TEXT("靠近空座按 F 入座，坐下后按 G 自习半小时。")
                         : tableGoal && !collect
                             ? (room.seat == nl::commons::reserved ? TEXT("返回后按 G，和室友一起商量。")
                                                                   : TEXT("靠近室友桌亮色的空座，按 F 入座。"))
                         : carrying ? TEXT("按 F 入座，坐下后按 G 用餐。")
                                    : TEXT("靠近窗口按 F 取餐，走到空座旁按 F 入座。");
        word(tip, left, top + 685, 18, Ivory);
        word(TEXT("Y   关闭导览"), rightEdge, top + 685, 17, Ice, true, 1.0);
        toast();
        return;
    }
    const bool lead = M->bGuide && story;
    const double head = lead ? 119.0 : 82.0;
    rect(36.0, 36.0, 334.0, head, BlueBlack, 0.886);
    rect(36.0, 36.0, 4.0, head, active ? Sun : Ice);
    const auto used = word(title, 55.0, 60.0, 20, Ivory, true, 0.0, 1.0, false, 184.0);
    word(place, 55.0 + used + 16.0, 61.0, 16, Ice, true, 0.0, 1.0, false, 278.0 - used);
    const bool shortcut = lead && !issue.done() && !issue.editing();
    word(state, 55.0, 94.0, 17, Pale, false, 0.0, 1.0, false, shortcut ? 207.0 : 298.0);
    if (lead) {
        if (shortcut)
            badge(TEXT("B   主线"), 278.0, 81.0, 75.0, 26.0, Deep, Ice);
        word(task, 55.0, 129.0, 16, Amber, true, 0.0, 1.0, false, 298.0);
    }
    rect(W - 192.0, 36.0, 156.0, 46.0, BlueBlack, 0.84);
    word(M->Clock(), W - 172.0, 59.0, 20, Ivory, true);
    word(weather(), W - 52.0, 59.0, 15, Ice, false, 1.0);
    if (M->bGuide) {
        const double wide = dorm ? 191.0 : hall ? 264.0 : 229.0, height = hall ? 218.0 : 234.0;
        const double y = H - height - 36.0;
        rect(36.0, y, wide, height, BlueBlack, 0.89);
        word(TEXT("室内导览"), 51.0, y + 21.0, 15, Ivory, true);
        word(TEXT("Y"), 36.0 + wide - 15.0, y + 21.0, 16, Ice, true, 1.0);
        drawRoom(51.0, y + 42.0, wide - 30.0, height - 59.0);
        const auto hint =
            collect && (atWindow >= 0 || room.seat == nl::commons::reserved)
                ? FString(seated ? TEXT("F 起身    到窗口领取餐盘") : TEXT("F 补领餐盘    Y 查看室友桌"))
                : M->SocialHint();
        const double width = nl::clamp(hint.Len() * 14.0 + 55.0, 322.0, 665.0);
        rect(C - 0.5 * width, H - 91.0, width, 50.0, BlueBlack, 0.885);
        word(hint, C, H - 66.0, 18, Ivory, true, 0.5, 1.0, false, width - 29.0);
    }
    toast();
    return;
}
