// Same building coordinates for the overview, the small live map, clickable
// destinations, collision and actual furniture. North is up on both maps.
if (plan.library()) {
    const auto& card = plan.card;
    const int here = plan.here();
    const auto collection = [](int i) {
        return FString(UTF8_TO_TCHAR(nl::library::collections[i]));
    };
    auto titleOf = [](int i) {
        return FString(UTF8_TO_TCHAR(nl::library::catalogue[i].title));
    };
    auto drawLibrary = [&](double x, double y, double w, double h, bool large) {
        const double sx = w / plan.building().width, sy = h / plan.building().depth;
        auto U = [&](double u) {
            return x + w * 0.5 + sx * u;
        };
        auto Vp = [&](double v) {
            return y + h * 0.5 + sy * v;
        };
        auto box = [&](double u, double v, double a, double b, uint32 tint, double alpha = 1.0) {
            rect(U(u - a * 0.5), Vp(v - b * 0.5), a * sx, b * sy, tint, alpha);
        };
        rect(x, y, w, h, 0x345666);
        box(plan.divider(), 0.0, plan.stairWidth, 34.8, 0x162d38);
        box(plan.divider(), 3.04, 4.63, 8.18, 0x385a66);
        box(plan.divider(), -1.321, 3.811, 0.76, Sun);
        for (int n = 0; n < 8; ++n)
            box(plan.divider(), 1.28 + n * 0.602, 3.846, 0.143, Pale, 0.71);
        if (large) {
            word(TEXT("电梯"), U(plan.divider()), Vp(-2.709), 16, Sun, true, 0.5);
            badge(TEXT("楼梯"), U(plan.divider()) - 26, Vp(3.56) - 13, 52, 26, Ink, Ivory);
        }
        for (int k = 0; k < nl::library::Zones; ++k) {
            const auto& r = plan.rooms[k];
            const double l = U(r.a), top = Vp(r.n), width = r.width() * sx, depth = r.depth() * sy;
            const bool hot = large && zone(nl::ui::FirstRoom + k, l, top, width, depth);
            const uint32 fill = hot                          ? Ivory
                                : M->GuidedRoom == k         ? Sun
                                : here == k                  ? Ice
                                : nl::library::isSeatArea(k) ? 0x28564e
                                                             : 0x223f4a;
            rect(l, top, width, depth, fill, 0.96);
        }
        for (double u : nl::library::banks)
            box(u, nl::library::bookY, 0.72, nl::library::rackDepth, 0xc99b61);
        for (const auto& d : plan.desks)
            box(d.middle.x, d.middle.z, d.width, 1.42, 0xc99b61);
        for (const auto q : nl::library::columns)
            box(q.x, q.z, 0.569, 0.569, Pale);
        box(0.0, 4.889, 5.29, 0.74, Sun);
        if (large) {
            for (const auto& c : plan.chairs)
                box(c.p.x, c.p.z, 0.41, 0.366, c.person < 0 ? 0xf8edd4 : 0x22353c);
            for (int i = 0; i < nl::library::Zones; ++i) {
                const auto& r = plan.rooms[i];
                const double cx = U((r.a + r.b) * 0.5), cy = Vp(r.center());
                badge(M->RoomLabel(i), cx - 42, cy - 14, 84, 28, Ink, M->GuidedRoom == i ? Sun : Ivory);
            }
        }
        if (!plan.level)
            for (int side : {-1, 1}) {
                const double yy = Vp(17.29 * side);
                line(U(-2.39), yy, U(2.39), yy, Sun, large ? 6.0 : 3.0);
                if (large)
                    word(side > 0 ? TEXT("南门") : TEXT("北门"), U(0.0), yy + side * 17, 15, Sun, true, 0.5);
            }
        const double xx = U(plan.pos.x), yy = Vp(plan.pos.z);
        const auto dir = nl::front(M->ViewYaw - plan.building().yaw) * (large ? 19.0 : 12.0);
        line(xx, yy, xx + dir.x, yy + dir.z, BlueBlack, large ? 6.0 : 4.0);
        line(xx, yy, xx + dir.x, yy + dir.z, Ivory, large ? 3.0 : 2.0);
        diamond(xx, yy, large ? 9.0 : 5.0, Sun);
    };
    if (page == ENLPage::Directory) {
        const double L = C - 593, T = Y - 358;
        rect(0, 0, W, H, BlueBlack, 0.925);
        auto* prints = M->Scene.Texture(TEXT("library_print.png"));
        auto cover = [&](int id, double x, double y, double w, double h) {
            pic(prints, x, y, w, h, (id * 128.0 + 3.0) / 2048.0, 515.0 / 1024.0, 122.0 / 2048.0,
                250.0 / 1024.0);
        };
        const bool reading = card.panel == nl::library::Panel::Reader && card.title >= 0;
        const bool list = card.panel == nl::library::Panel::Catalog;
        line(L, T + 72, L + 1186, T + 72, Pale, 1, 0.36);
        word(TEXT("图书馆"), L, T + 24, 38, Ivory, true);
        word(reading        ? TEXT("阅览")
             : list         ? TEXT("馆藏目录")
             : M->bElevator ? TEXT("电梯选层")
                            : TEXT("楼层导览"),
             L + 166, T + 28, 21, Ice, true);
        word(clockText, L + 662, T + 28, 18, Pale, true, 1.0);
        if (reading || list)
            button(nl::ui::LibraryGuide, L + 696, T, 157, 52, TEXT("导览"), TEXT("Y"));
        else
            button(nl::ui::LeaveBuilding, L + 696, T, 157, 52, TEXT("离馆"), TEXT("R"));
        if (!list)
            button(nl::ui::LibraryCatalogue, L + 865, T, 154, 52, TEXT("目录"),
                   reading ? TEXT("F") : TEXT("G"));
        else
            button(nl::ui::LeaveBuilding, L + 865, T, 154, 52, TEXT("离馆"), TEXT("R"));
        button(nl::ui::CloseReader, L + 1031, T, 155, 52, TEXT("返回"), TEXT("Esc"));
        if (reading) {
            const int id = card.title, leaf = card.page();
            const double left = L + 349;
            rect(L, T + 96, 323, 522, 0x183c43);
            rect(L + 51, T + 131, 239, 456, 0x0b2429, 0.82);
            rect(L + 46, T + 126, 231, 459, 0xd4c49f);
            cover(id, L + 41, T + 120, 231, 459);
            rect(left, T + 96, 837, 522, 0xf5ecdb);
            rect(left, T + 96, 7, 522, 0xc69651);
            line(left + 58, T + 179, L + 1122, T + 179, 0x907958, 1, 0.59);
            word(FString::Printf(TEXT("%d F      /      %s"), id / 2 + 1, *collection(id / 2)), left + 58,
                 T + 140, 18, 0x675939, true);
            word(TEXT("宁六路 219 号     ·     校园短读"), L + 1122, T + 140, 17, 0x675939, false, 1.0);
            word(titleOf(id), left + 58, T + 246, 35, 0x214643, true);
            const FString prose = UTF8_TO_TCHAR(nl::library::catalogue[id].pages[leaf]);
            for (int k = 0, row = 0; k < prose.Len(); ++row) {
                int count = std::min(25, prose.Len() - k);
                while (k + count < prose.Len() && FCString::Strchr(TEXT("，。！？、》”）"), prose[k + count]))
                    ++count;
                word(prose.Mid(k, count), left + 58, T + 323 + row * 48, 25, 0x233a3d, false, 0.0, 1.0, false,
                     705.0);
                k += count;
            }
            line(left + 58, T + 536, L + 1122, T + 536, 0x907958, 1, 0.49);
            word(leaf ? TEXT("已读完") : TEXT("书签随旅程保存"), left + 58, T + 571, 16, 0x856943, true);
            word(leaf ? TEXT("02    /    02") : TEXT("01    /    02"), L + 1122, T + 571, 18, 0x856943, true,
                 1.0);
            word(TEXT("方向键或滚轮翻页      /      F 目录      /      G 收起读物"), L, T + 683, 17, Pale);
            if (leaf)
                button(nl::ui::PreviousPage, L + 809, T + 653, 181, 54, TEXT("上一页"), TEXT("A"));
            if (!leaf)
                button(nl::ui::NextPage, L + 1005, T + 653, 181, 54, TEXT("下一页"), TEXT("D"), true);
            else
                button(nl::ui::LibraryCatalogue, L + 1005, T + 653, 181, 54, TEXT("再选一本"), TEXT("F"), true);
        } else if (list) {
            int read = 0;
            for (int j = 0; j < nl::library::books; ++j) {
                const double x = L + (j % 2) * 605, y = T + 93 + (j / 2) * 76;
                const bool hot = zone(nl::ui::FirstBook + j, x, y, 581, 69), chosen = card.cursor == j;
                const bool finished = (card.finished & (1 << j)) != 0;
                read += int(finished);
                rect(x, y, 581, 69, hot ? 0x41605f : chosen ? 0x214953 : Ink);
                if (chosen)
                    rect(x, y, 4, 69, Sun);
                cover(j, x + 18, y + 5, 30, 59);
                word(titleOf(j), x + 66, y + 24, 20, Ivory, true, 0.0, 1.0, false, 371.0);
                word(FString::Printf(TEXT("%d F   /   %s    ·    %s"), j / 2 + 1, *collection(j / 2),
                                     j % 2 ? TEXT("东区") : TEXT("西区")),
                     x + 66, y + 49, 14, Pale);
                word(j == card.title ? TEXT("上次阅读")
                     : finished      ? TEXT("已读")
                                     : TEXT("翻阅"),
                     x + 552, y + 35, 16, chosen || hot ? Sun : Ice, true, 1.0);
            }
            line(L, T + 640, L + 1186, T + 640, Pale, 1, 0.36);
            word(TEXT("方向键选书      /      F 或回车翻阅      /      G 返回"), L, T + 682, 18, Ivory);
            word(FString::Printf(TEXT("已读   %02d   /   %02d"), read, nl::library::books), L + 1186, T + 682,
                 20, Sun, true, 1.0);
        } else {
            drawLibrary(L, T + 111, 472, 525, true);
            const bool liftHere = plan.byLift() || roam;
            const double left = L + 534;
            word(FString::Printf(TEXT("%d F    %s"), plan.shownLevel(), *collection(plan.level)), left, T + 134,
                 30, Ivory, true);
            word(liftHere ? TEXT("数字键选层") : TEXT("到西侧电梯前按 F"), L + 1186, T + 137, 16, Ice, true,
                 1.0);
            for (int i = 0; i < nl::library::floors; ++i) {
                const auto label = FString::Printf(TEXT("%d F"), i + 1);
                if (liftHere)
                    button(nl::ui::FirstFloor + i, left + i * 94, T + 180, 85, 46, label, FString(),
                           i == plan.level);
                else
                    badge(label, left + i * 94, T + 180, 85, 46, i == plan.level ? Sun : Deep,
                          i == plan.level ? Ink : Pale);
            }
            word(TEXT("本层推荐"), left, T + 276, 18, Pale, true);
            for (int col = 0; col < 2; ++col) {
                const int id = plan.level * 2 + col;
                const double x = left + col * 334, y = T + 306;
                const bool hot = zone(nl::ui::FirstBook + id, x, y, 319, 137);
                rect(x, y, 319, 137, hot ? 0x32575b : Ink);
                cover(id, x + 12, y + 10, 59, 117);
                word(titleOf(id), x + 88, y + 35, 20, Ivory, true, 0.0, 1.0, false, 221.0);
                word(col ? TEXT("东区书架") : TEXT("西区书架"), x + 88, y + 73, 16, Pale);
                word(id == card.title ? TEXT("继续阅读") : TEXT("翻开读物"), x + 88, y + 107, 16,
                     hot ? Sun : Ice, true);
            }
            line(left, T + 485, L + 1186, T + 485, Pale, 1, 0.33);
            int vacant = 0;
            for (int j = 0; j < int(plan.chairs.size()); ++j)
                if (plan.chairs[j].person < 0 && plan.seat != j)
                    ++vacant;
            word(FString::Printf(TEXT("本层还有 %d 个空座"), vacant), left, T + 529, 20, Ivory, true);
            word(TEXT("到书架前按 F 选书，到桌边按 F 入座，按 L 开关台灯。"), left, T + 579, 17, Pale);
            word(roam ? TEXT("点击区域可直达，按 R 离馆。") : TEXT("点击区域标记位置。楼梯和电梯位于西侧。"),
                 left, T + 615, 17, Pale);
            diamond(L + 9, T + 692, 8, Sun);
            word(plan.between >= 0 ? TEXT("楼梯间") : M->RoomLabel(here), L + 31, T + 692, 17, Ivory, true);
            word(TEXT("室内布局和馆藏为游戏创作"), L + 1186, T + 692, 15, Pale, false, 1.0);
        }
        toast();
        return;
    }
    const double x = 36.0, y = 36.0;
    rect(x, y, 309, 87, BlueBlack, 0.87);
    rect(x, y, 4, 87, Accent);
    word(FString::Printf(TEXT("图书馆   /   %d F    %s"), plan.shownLevel(), *collection(plan.level)), x + 20,
         y + 22, 16, Accent, true);
    word(plan.between >= 0 ? TEXT("楼梯间") : M->RoomLabel(here), x + 20, y + 57, 21, Ivory, true, 0, 1, false,
         274.0);
    rect(W - x - 156, y, 156, 46, BlueBlack, 0.84);
    word(clockText, W - x - 136, y + 23, 20, Ivory, true);
    word(weather(), W - x - 16, y + 23, 15, Ice, false, 1.0);
    drawSemesterHint();
    if (M->bGuide) {
        const double my = H - 318;
        rect(x, my, 214, 280, BlueBlack, 0.853);
        word(TEXT("楼层导览"), x + 15, my + 21, 16, Ivory, true);
        word(TEXT("Y"), x + 197, my + 21, 16, Accent, true, 1.0);
        drawLibrary(x + 15, my + 42, 184, 205, false);
        const FString detail = M->GuidedRoom >= 0 ? FString(TEXT("前往   ")) + M->RoomLabel(M->GuidedRoom)
                               : card.title >= 0  ? FString(TEXT("G   ")) + titleOf(card.title)
                                                  : FString(TEXT("G 阅读    R 离馆"));
        word(detail, x + 15, my + 262, 15, Ice, true, 0.0, 1.0, false, 188.0);
        const auto hint = M->SchoolHint();
        const double ww = nl::clamp(hint.Len() * 13.0 + 49.0, 306.0, 613.0);
        rect(C - ww * 0.5, H - 91, ww, 50, BlueBlack, 0.85);
        word(hint, C, H - 67, 18, Ivory, true, 0.5, 1.0, false, ww - 29.0);
    }
    toast();
    return;
}
