if (page == ENLPage::Bag) {
    using Kit = nl::CampusBag;
    using Notice = nl::BagNotice;
    const auto& bag = M->Bag;
    const auto& ui = M->BagUI;
    const auto& selected = Kit::card(ui.id());
    const bool modal = ui.assigning();
    const bool temporarilyHidden = bag.showing() && !M->BagVisibleAllowed();
    const bool match = ui.preview() == bag.current();
    const double left = C - 630.0, top = Y - 380.0;
    constexpr uint32 sheet = 0x092130, board = 0x103547, slate = 0x193f50, under = 0x061b2b, quiet = 0x96b3c0,
                     light = 0xc1d9de, base = 0x102f42, selectedTile = 0x1b4557;
    const uint32 accent = selected.color;
    auto slab = [&](double x, double y, double w, double h, uint32 color, double alpha = 1.0) {
        if (w > 0.0 && h > 0.0)
            rect(left + x, top + y, w, h, color, alpha);
    };
    auto stroke = [&](double x, double y, double u, double v, uint32 color, double pen = 1.0,
                      double alpha = 1.0) {
        line(left + x, top + y, left + u, top + v, color, pen, alpha);
    };
    auto label = [&](const FString& text, double x, double y, double px, uint32 color = Ivory,
                     bool bold = false, double align = 0.0, double maxW = 0.0) {
        word(text, left + x, top + y, px, color, bold, align, 1.0, false, maxW);
    };
    auto hit = [&](int code, double x, double y, double w, double h) {
        return zone(code, left + x, top + y, w, h);
    };
    auto tx = [](const char* utf8) {
        return FString(UTF8_TO_TCHAR(utf8));
    };
    auto control = [&](int code, double x, double y, double w, double h, const FString& name,
                       bool primary = false) {
        const bool over = hit(code, x, y, w, h);
        slab(x, y, w, h, over ? Ivory : primary ? accent : slate);
        label(name, x + w * 0.5, y + h * 0.5, 19, over || primary ? Ink : Ivory, true, 0.5, w - 20.0);
    };
#include "BagArtwork.inl"
    rect(0, 0, W, H, BlueBlack, 0.68);
    slab(6, 10, 1260, 760, 0x010c13, 0.48);
    slab(0, 0, 1260, 760, sheet);
    slab(0, 0, 1260, 3, accent);
    // Canvas tote mark.
    slab(33, 31, 35, 28, Ice);
    slab(36, 34, 29, 22, sheet);
    slab(42, 22, 17, 12, Ice);
    slab(45, 25, 11, 9, sheet);
    slab(36, 31, 29, 3, Ice);
    slab(40, 43, 21, 2, Ice);
    slab(48, 41, 5, 6, Ice);
    label(TEXT("随身装饰"), 86, 41, 25, Ivory, true);
    stroke(222, 26, 222, 55, quiet, 1.0, 0.41);
    label(roam ? TEXT("自由漫游   /   临时搭配") : TEXT("新生旅程   /   我的收藏"), 246, 41, 18,
          roam ? Amber : Ice);
    label(TEXT("外观装饰    ·    不影响活动和成绩"), 1002, 41, 17, light, false, 1.0, 372.0);
    if (modal)
        control(nl::ui::BagBack, 1030, 18, 199, 44, TEXT("放弃更改    Esc"));
    else
        control(nl::ui::CloseBag, 1030, 18, 199, 44, TEXT("收起菜单    F3"));
    stroke(30, 79, 1228, 79, quiet, 1.0, 0.21);

    if (!modal) {
        label(TEXT("全部物品"), 30, 118, 22, Ivory, true);
        label(TEXT("08"), 134, 118, 19, quiet, true);
        if (bag.item()) {
            label(tx(Kit::card(bag.item()).name), 645, 118, 19, Kit::card(bag.item()).color, true, 1.0, 221.0);
            label(temporarilyHidden ? FString(TEXT("暂时隐藏")) : tx(Kit::modeName(bag.mode())), 750, 118, 17,
                  light, true, 1.0, 97.0);
        } else
            label(TEXT("当前未携带"), 750, 118, 17, quiet, true, 1.0);
        for (int j = 0; j < Kit::count; ++j) {
            const int id = j + 1;
            const double x = 30.0 + (j % 4) * 183.0, y = 151.0 + (j / 4) * 175.0;
            const auto& item = Kit::card(id);
            const bool active = id == ui.id();
            const bool over = hit(nl::ui::FirstItem + j, x, y, 171, 163);
            const uint32 back = over ? 0x245269 : active ? selectedTile : base;
            slab(x, y, 171, 163, back);
            if (active) {
                slab(x, y, 171, 3, item.color);
                slab(x, y + 161, 171, 2, item.color, 0.68);
                slab(x, y, 2, 163, item.color, 0.55);
                slab(x + 169, y, 2, 163, item.color, 0.55);
            }
            label(FString::Printf(TEXT("%02d"), id), x + 13, y + 20, 15, active ? item.color : quiet, true);
            if (id == bag.item())
                label(bag.showing() ? TEXT("在用") : TEXT("已收起"), x + 158, y + 20, 15, item.color, true,
                      1.0);
            art(id, x + 85.5, y + 75.0, 100.0, back);
            label(tx(item.name), x + 85.5, y + 139, 19, active ? item.color : Ivory, true, 0.5, 147.0);
        }
        label(TEXT("快捷搭配"), 30, 532, 21, Ivory, true);
        label(TEXT("点按切换    /    F8 依次切换"), 750, 532, 17, quiet, false, 1.0);
        for (int j = 0; j < Kit::slots; ++j) {
            const auto look = bag.preset(j);
            const auto& card = Kit::card(look.item);
            const double x = 30.0 + 244.0 * j;
            const bool over = hit(nl::ui::FirstPreset + j, x, 565, 232, 85);
            const bool worn = bag.current() == look;
            const uint32 back = over ? selectedTile : worn ? slate : board;
            slab(x, 565, 232, 85, back);
            if (worn)
                slab(x, 565, 4, 85, card.color);
            art(look.item, x + 44, 607, 63.0, back);
            label(tx(card.name), x + 86, 592, 18, Ivory, true, 0.0, 132.0);
            label(tx(Kit::modeName(look.mode)), x + 86, 622, 16, card.color);
            label(FString::Printf(TEXT("0%d"), j + 1), x + 214, 622, 16, quiet, true, 1.0);
        }
    } else {
        label(TEXT("存到哪个快捷位？"), 30, 127, 27, Ivory, true);
        label(TEXT("左右键选择     Enter 确认"), 750, 128, 17, light, false, 1.0);
        const int source = bag.slotOf(ui.preview());
        for (int j = 0; j < Kit::slots; ++j) {
            const auto look = bag.preset(j);
            const auto& card = Kit::card(look.item);
            const double y = 174.0 + j * 136.0;
            const bool over = hit(nl::ui::FirstSlot + j, 30, y, 720, 119);
            const bool focus = ui.lastSlot() == j;
            const uint32 back = over ? 0x245269 : focus ? selectedTile : board;
            slab(30, y, 720, 119, back);
            if (focus)
                slab(30, y, 4, 119, accent);
            label(FString::Printf(TEXT("0%d"), j + 1), 59, y + 59, 21, focus ? accent : quiet, true);
            art(look.item, 161.0, y + 59.0, 97.0, back);
            label(tx(card.name), 240, y + 41, 23, Ivory, true);
            label(tx(Kit::modeName(look.mode)), 240, y + 80, 18, card.color, true);
            const bool same = source == j;
            slab(522, y + 34, 201, 51, over ? Ivory : focus ? accent : slate);
            label(same          ? TEXT("保持原样")
                  : source >= 0 ? TEXT("互换位置")
                                : TEXT("存到这里"),
                  623, y + 59, 19, over || focus ? Ink : Ivory, true, 0.5);
        }
        label(source >= 0 ? TEXT("这个搭配已在快捷栏里。换一个位置，两组搭配会互换。")
                          : TEXT("只会替换这一个快捷位。原物品仍在收藏里。"),
              30, 612, 18, light, false, 0.0, 708.0);
    }

    // Spotlight illustration. Concentric rings sit outside the item artwork.
    slab(779, 106, 450, 544, under);
    slab(779, 106, 450, 3, accent, 0.64);
    label(tx(selected.collection), 802, 136, 17, accent, true);
    label(FString::Printf(TEXT("No.  %02d"), ui.id()), 1205, 136, 17, quiet, true, 1.0);
    for (double r : {105.0, 116.0}) {
        const int count = 68;
        for (int j = 0; j < count; ++j) {
            if (r > 110.0 && j % 2)
                continue;
            const double a = nl::tau * j / count, d = nl::tau * (j + 1) / count;
            stroke(1004.0 + std::sin(a) * r, 257.0 - std::cos(a) * r, 1004.0 + std::sin(d) * r,
                   257.0 - std::cos(d) * r, accent, 1.2, r > 110.0 ? 0.22 : 0.36);
        }
    }
    for (int j = 0; j < 4; ++j) {
        const double x = 1004.0 + (j % 2 ? -1.0 : 1.0) * (j < 2 ? 142.0 : 161.0);
        const double y = 257.0 + (j < 2 ? -1.0 : 1.0) * (j % 2 ? 45.0 : 37.0);
        const double r = j == 0 || j == 3 ? 4.3 : 7.2;
        stroke(x - r, y, x + r, y, accent, 1.7, 0.76);
        stroke(x, y - r, x, y + r, accent, 1.7, 0.76);
    }
    art(ui.id(), 1004, 257, 210.0, under);
    label(tx(selected.name), 1004, 398, 28, Ivory, true, 0.5, 403.0);
    label(tx(selected.detail), 1004, 434, 17, accent, false, 0.5, 403.0);
    const auto story = tx(selected.story);
    int split = 0;
    while (split < story.Len() && story[split] != TEXT('。') && story[split] != TEXT('，'))
        ++split;
    if (split < story.Len())
        ++split;
    if (split >= story.Len())
        label(story, 1004, 487, 18, light, false, 0.5, 403.0);
    else {
        label(story.Left(split), 1004, 473, 18, light, false, 0.5, 403.0);
        label(story.Mid(split), 1004, 499, 18, light, false, 0.5, 403.0);
    }
    if (modal) {
        slab(800, 534, 407, 93, board);
        label(TEXT("准备存入"), 821, 561, 17, quiet);
        label(tx(selected.name), 821, 598, 21, Ivory, true);
        label(tx(Kit::modeName(ui.mode())), 1185, 598, 20, accent, true, 1.0);
    } else {
        control(nl::ui::Handheld, 799, 527, 198, 46, TEXT("手持"), ui.mode() == 1);
        control(nl::ui::OnBack, 1009, 527, 199, 46, TEXT("背负"), ui.mode() == 2);
        control(nl::ui::Equip, 799, 587, 198, 48, match ? TEXT("已穿戴") : TEXT("穿戴    Enter"), !match);
        control(nl::ui::ChooseSlot, 1009, 587, 199, 48, TEXT("存为搭配"));
    }

    stroke(30, 676, 1229, 676, quiet, 1.0, 0.26);
    if (M->ToastTime > 0.0 && !M->Toast.IsEmpty())
        label(M->Toast, 31, 718, 18, Amber, true, 0.0, modal ? 1190.0 : 933.0);
    else if (modal)
        label(TEXT("存入快捷位不会改变当前穿戴。"), 31, 718, 18, Ice);
    else {
        FString info;
        switch (ui.notice()) {
            case Notice::Equipped:
                info = TEXT("已穿戴。");
                break;
            case Notice::Stowed:
                info = TEXT("已收起，保留上次的携带方式。");
                break;
            case Notice::Restored:
                info = TEXT("已恢复上次的搭配。");
                break;
            case Notice::Assigned:
                info = FString::Printf(TEXT("已存到快捷位 %d。"), ui.lastSlot() + 1);
                break;
            case Notice::Swapped:
                info = TEXT("快捷位已互换。");
                break;
            case Notice::Already:
                info = TEXT("当前已经是这组搭配。");
                break;
            case Notice::None:
                break;
        }
        if (temporarilyHidden)
            info = TEXT("当前活动中外观暂时隐藏，结束后自动恢复。");
        if (info.IsEmpty())
            info = TEXT("方向键选物品    Tab 切换预览    F7 切换携带方式    Esc 返回");
        label(info, 31, 718, 18, temporarilyHidden ? Amber : Ice, true, 0.0, 921.0);
    }
    if (!modal && bag.item())
        control(nl::ui::ToggleItem, 994, 694, 235, 48,
                bag.showing() ? TEXT("收起装饰    F4") : TEXT("恢复装饰    F4"));
    return;
}
