if (page == ENLPage::Contacts) {
    using Friends = nl::CampusContacts;
    using Panel = nl::ContactView;
    using Stage = nl::ContactStage;
    const auto& ui = M->ContactUI;
    const auto& friends = M->Contacts;
    const auto ctx = M->ContactContext();
    const int who = ui.id();
    const auto& person = Friends::profile(who);
    const auto& progress = friends.entry(who);
    const auto tab = ui.view();
    const bool modal = tab == Panel::Confirm;
    const double left = C - 630.0, top = Y - 380.0;
    constexpr uint32 sheet = 0x092130, board = 0x103547, slate = 0x193f50, muted = 0x91adba, paper = 0xfff4df,
                     print = 0x183948, red = 0xff9878;
    constexpr uint32 accents[] = {0x8addc9, 0xffb678, 0xa4cdff};
    const uint32 accent = accents[who];
    auto slab = [&](double x, double y, double w, double h, uint32 color, double alpha = 1.0) {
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
    auto tx = [](const char* message) {
        return FString(UTF8_TO_TCHAR(message));
    };
    auto control = [&](int code, double x, double y, double w, double h, const FString& name,
                       bool primary = false, bool danger = false) {
        const bool over = hit(code, x, y, w, h);
        slab(x, y, w, h, over ? Ivory : primary ? accent : danger ? 0x4c3435 : slate);
        label(name, x + w * 0.5, y + h * 0.5, 19,
              over || primary ? Ink
              : danger        ? red
                              : Ivory,
              true, 0.5, w - 24.0);
    };
    auto choice = [&](int code, double x, double y, double w, double h, const FString& name, bool current) {
        const bool over = hit(code, x, y, w, h);
        slab(x, y, w, h, over ? Ivory : current ? accent : board);
        label(name, x + w * 0.5, y + h * 0.5, 18, over || current ? Ink : Pale, current, 0.5, w - 18.0);
    };
    // Original line drawings double as small contact avatars and keepsake stamps.
    auto emblem = [&](int glyph, double x, double y, double size, uint32 color) {
        const double k = size / 48.0;
        const double width = nl::clamp(2.35 * k, 1.55, 3.8);
        auto mark = [&](double a, double b, double d, double e) {
            stroke(x + a * k, y + b * k, x + d * k, y + e * k, color, width);
        };
        auto arc = [&](double a, double b, double rx, double ry, double begin = 0.0, double end = 1.0) {
            const int n = int((size > 64.0 ? 44 : 24) * (end - begin)) + 3;
            double u = a + std::sin(nl::tau * begin) * rx, v = b - std::cos(nl::tau * begin) * ry;
            for (int j = 1; j <= n; ++j) {
                const double t = nl::tau * (begin + (end - begin) * j / n);
                const double m = a + std::sin(t) * rx, l = b - std::cos(t) * ry;
                mark(u - (m - u) * 0.08, v - (l - v) * 0.08, m + (m - u) * 0.08, l + (l - v) * 0.08);
                u = m;
                v = l;
            }
        };
        switch (glyph) {
            case 0: // Open book and a ribbon with a split tail.
                for (double dir : {-1.0, 1.0}) {
                    mark(0, -11, 20 * dir, -16);
                    mark(20 * dir, -16, 20 * dir, 12);
                    mark(20 * dir, 12, 0, 17);
                }
                mark(0, -11, 0, 17);
                mark(-15, -8, -5, -5.5);
                mark(-15, -2, -5, 0.5);
                mark(6, -12, 6, 3);
                mark(6, 3, 10, -0.5);
                mark(10, -0.5, 14, 3);
                mark(14, 3, 14, -14);
                break;
            case 1: // Twin lanes, staggered starts.
                for (double r : {14.0, 8.0}) {
                    arc(-8.0, 0.0, r, r, 0.5, 1.0);
                    arc(8.0, 0.0, r, r, 0.0, 0.5);
                    mark(-8, -r, 8, -r);
                    mark(-8, r, 8, r);
                }
                mark(-4, -14, -4, -8);
                mark(3, 8, 3, 14);
                mark(-6, 0, 6, 0);
                mark(2, -4, 6, 0);
                break;
            case 2: // Ball seams.
                arc(0, 0, 20, 20);
                mark(0, -20, 0, 20);
                mark(-20, 0, 20, 0);
                arc(-24, 0, 16, 16, 0.059, 0.441);
                arc(24, 0, 16, 16, 0.559, 0.941);
                break;
            case 3: // Paired seat tickets.
                mark(-19, -9, 16, -9);
                mark(16, -9, 16, 16);
                mark(16, 16, -19, 16);
                mark(-19, 16, -19, -9);
                mark(-13, -13, -13, -16);
                mark(-13, -16, 22, -16);
                mark(22, -16, 22, 9);
                mark(22, 9, 20, 9);
                for (int j = 0; j < 3; ++j)
                    mark(6, -7 + 8 * j, 6, -3 + 8 * j);
                mark(-14, -1, 0, -1);
                mark(-14, 6, -5, 6);
                break;
            case 4: // A radar sphere above the roofline.
                arc(0, -7, 13, 13);
                arc(0, -7, 6, 13);
                mark(-13, -7, 13, -7);
                mark(-7, 4, -10, 13);
                mark(7, 4, 10, 13);
                mark(-20, 13, 20, 13);
                for (int j = -2; j <= 2; ++j)
                    mark(j * 7, 17, j * 7, 21);
                break;
            case 5: // Observation notebook.
                mark(-15, -18, 17, -18);
                mark(17, -18, 17, 18);
                mark(17, 18, -15, 18);
                mark(-15, 18, -15, -18);
                for (int j = -1; j <= 1; ++j)
                    mark(-20, 10 * j, -10, 10 * j);
                arc(3, -6, 6, 6);
                mark(-6, 6, 11, 6);
                mark(-6, 12, 5, 12);
                break;
            default: // A folded letter.
                mark(-21, -15, 21, -15);
                mark(21, -15, 21, 15);
                mark(21, 15, -21, 15);
                mark(-21, 15, -21, -15);
                mark(-21, -15, 0, 3);
                mark(0, 3, 21, -15);
                mark(-21, 15, -6, -2);
                mark(21, 15, 6, -2);
                break;
        }
    };
    rect(0, 0, W, H, BlueBlack, 0.69);
    slab(6, 10, 1260, 760, 0x010c13, 0.51);
    slab(0, 0, 1260, 760, sheet);
    slab(0, 0, 1260, 3, accent);
    slab(0, 79, 324, 681, BlueBlack, 0.85);
    emblem(6, 49, 40, 35, Ice);
    label(TEXT("室友消息"), 85, 40, 25, Ivory, true);
    stroke(215, 26, 215, 54, Pale, 1.0, 0.36);
    label(FString::Printf(TEXT("寝室  /  4 人        %d 份约定进行中"), friends.active()), 239, 40, 18, Pale);
    label(roam ? TEXT("自由漫游  ·  临时记录") : TEXT("新生旅程  ·  单机消息"), 1020, 40, 17,
          roam ? Amber : Ice, false, 1.0, 320.0);
    if (!modal)
        control(nl::ui::CloseContacts, 1045, 18, 180, 44, TEXT("返回手机"));
    stroke(0, 78, 1260, 78, Pale, 1.0, 0.2);

    label(TEXT("室友"), 30, 114, 20, Ivory, true);
    label(TEXT("好感度"), 294, 114, 16, muted, false, 1.0);
    for (int i = 0; i < Friends::count; ++i) {
        const auto& f = Friends::profile(i);
        const auto& e = friends.entry(i);
        const bool sel = who == i;
        const double y = 144.0 + i * 119.0;
        const bool over = !modal && hit(nl::ui::FirstContact + i, 18, y, 288, 106);
        slab(18, y, 288, 106, over ? slate : sel ? board : sheet);
        if (sel)
            slab(18, y, 4, 106, accents[i]);
        emblem(i * 2, 56, y + 37, 42, accents[i]);
        label(tx(f.name), 95, y + 27, 21, Ivory, true);
        label(FString::FromInt(e.affinity()), 283, y + 27, 21, accents[i], true, 1.0);
        slab(96, y + 48, 187, 4, muted, 0.28);
        if (e.affinity() > 0)
            slab(96, y + 48, 187.0 * e.affinity() / 100.0, 4, accents[i]);
        if (e.active()) {
            const auto* status = e.stage == Stage::Invited ? TEXT("待碰面")
                                 : e.stage == Stage::Doing ? TEXT("进行中")
                                                           : TEXT("待交付");
            label(status, 38, y + 80, 16, accents[i], true);
            label(tx(Friends::plan(i, e.branch).title), 104, y + 80, 16, Pale, false, 0.0, 135.0);
            if (friends.tracked() == i)
                label(TEXT("追踪"), 287, y + 80, 15, Sun, true, 1.0);
        } else {
            label(tx(e.level()), 38, y + 80, 16, accents[i], true);
            label(e.unlocked() == 2 ? TEXT("有一封回信") : TEXT("可以发起邀约"), 284, y + 80, 16, Pale, false,
                  1.0);
        }
    }
    stroke(29, 522, 295, 522, muted, 1.0, 0.36);
    label(TEXT("寝室留言板"), 30, 556, 20, Ivory, true);
    label(FString::Printf(TEXT("%d / 6"), friends.unlocked()), 291, 556, 20, Sun, true, 1.0);
    for (int i = 0; i < 6; ++i) {
        const bool has = friends.entry(i / 2).gifts[i % 2].unlocked();
        slab(30.0 + 45.0 * i, 588, 38, 42, has ? board : sheet);
        emblem(i, 49.0 + 45.0 * i, 609, 29, has ? accents[i / 2] : 0x506676);
    }
    if (friends.unlocked() == 6) {
        label(TEXT("书签夹着票根，票根背面"), 30, 661, 18, Ice);
        label(TEXT("是天空。下次去哪儿，"), 30, 690, 18, Ice);
        label(TEXT("留给你写。"), 30, 719, 18, Ice, true);
    } else {
        label(TEXT("收齐六件纪念物，"), 30, 668, 18, Pale);
        label(TEXT("看看大家写了什么。"), 30, 697, 18, Pale);
    }
    label(tx(person.name), 354, 121, 27, accent, true);
    label(tx(person.signature), 436, 122, 18, Pale, false, 0.0, 318.0);
    if (!modal) {
        choice(nl::ui::Chat, 788, 100, 134, 44, TEXT("聊天"), tab == Panel::Chat);
        choice(nl::ui::Gifts, 931, 100, 158, 44, FString::Printf(TEXT("纪念物  %d / 2"), progress.unlocked()),
               tab == Panel::Gifts);
        choice(nl::ui::Letter, 1098, 100, 128, 44, TEXT("回信"), tab == Panel::Letter);
    }
    stroke(354, 161, 1226, 161, Pale, 1.0, 0.22);
    stroke(354, 690, 1226, 690, Pale, 1.0, 0.22);
    if (M->ToastTime > 0.0 && !M->Toast.IsEmpty())
        label(M->Toast, 354, 725, 18, Amber, true, 0.0, 871.0);
    else if (modal)
        label(TEXT("Esc    保留当前约定"), 354, 725, 17, Pale);
    else {
        label(TEXT("步行到约定地点，按 N 和室友碰面或交付。"), 354, 725, 17, Pale);
        label(tab == Panel::Chat ? TEXT("Esc    返回手机") : TEXT("Esc    返回聊天"), 1225, 725, 17, Ice, true,
              1.0);
    }
    if (modal) {
        slab(354, 203, 872, 447, board);
        slab(354, 203, 872, 4, red);
        emblem(6, 417, 273, 62, red);
        label(TEXT("这次先不去了？"), 481, 260, 28, Ivory, true);
        if (progress.active())
            label(tx(Friends::plan(who, progress.branch).title), 481, 300, 20, accent, true);
        stroke(390, 339, 1190, 339, muted, 1.0, 0.35);
        if (progress.stage == Stage::Return) {
            label(TEXT("已经完成了现场任务，回到室友身边就能交付。"), 390, 388, 22, Ivory);
            label(TEXT("取消后，这次带回来的记录会丢失。"), 390, 437, 22, red, true);
        } else
            label(TEXT("这次的进度会清空，之后可以再约。"), 390, 410, 23, Ivory);
        label(TEXT("以前的纪念物和好感度都会保留。"), 390, 491, 19, Pale);
        control(nl::ui::ContactBack, 390, 554, 384, 58, TEXT("保留约定"), true);
        control(nl::ui::ConfirmCancellation, 795, 554, 395, 58, TEXT("确认取消"), false, true);
        return;
    }
    if (tab == Panel::Chat) {
        const TCHAR* prompts[] = {TEXT("打个招呼"), TEXT("外面怎么样？"), TEXT("这会儿呢？"),
                                  TEXT("天气课呢？"), TEXT("我们的约定")};
        const int n = progress.active() ? 5 : 4;
        const double stride = 882.0 / n;
        for (int i = 0; i < n; ++i)
            choice(nl::ui::FirstTopic + i, 354 + i * stride, 181, stride - 10.0, 44, prompts[i],
                   ui.topicCode() == nl::ui::FirstTopic + i);
        slab(354, 244, 872, 99, board);
        slab(354, 244, 4, 99, accent);
        label(tx(person.name), 379, 271, 17, accent, true);
        const int tm = int(ctx.minute);
        label(FString::Printf(TEXT("%02d:%02d"), tm / 60, tm % 60), 446, 271, 16, muted);
        label(tx(nl::contact_data::skies[Friends::sky(ctx)]), 1203, 271, 17, Pale, false, 1.0);
        label(tx(friends.reply(who, ctx, ui.topic())), 379, 310, 21, Ivory, false, 0.0, 817.0);
        if (!progress.active()) {
            label(TEXT("一起去哪里？"), 354, 379, 22, Ivory, true);
            label(TEXT("不限时    ·    三位室友都能约"), 1225, 379, 17, muted, false, 1.0);
            for (int j = 0; j < 2; ++j) {
                const auto& plan = Friends::plan(who, j);
                const bool visited = progress.gifts[j].unlocked();
                const double x = 354.0 + j * 446.0;
                slab(x, 409, 426, 253, board);
                slab(x, 409, 426, 3, accent, 0.78);
                emblem(2 * who + j, x + 52, 461, 54, accent);
                label(tx(plan.title), x + 99, 446, 23, Ivory, true, 0.0, 303.0);
                label(tx(plan.place), x + 99, 479, 17, Pale, false, 0.0, 301.0);
                stroke(x + 23, 507, x + 403, 507, muted, 1.0, 0.3);
                label(tx(plan.ask), x + 23, 539, 20, Ivory, false, 0.0, 380.0);
                label(visited ? TEXT("已获纪念物") : TEXT("纪念物"), x + 23, 572, 16, muted);
                label(tx(plan.gift), x + 403, 572, 17, accent, true, 1.0);
                control(nl::ui::FirstInvitation + j, x + 23, 598, 380, 46,
                        visited ? TEXT("再约一次") : TEXT("发出邀约"), !visited);
            }
        } else {
            const auto& plan = Friends::plan(who, progress.branch);
            const nl::ContactSpot here{pose.p.x, pose.p.z, pose.h, pose.ang};
            const auto destination = friends.guide(who, here);
            const double dx = here.x - destination.point.x, dz = here.z - destination.point.z;
            const double remaining = std::sqrt(dx * dx + dz * dz);
            const bool tracked = friends.tracked() == who;
            const int step = int(progress.stage) - 1;
            const TCHAR* stages[] = {TEXT("约定碰面"), TEXT("一起行动"), TEXT("带回纪念")};
            slab(354, 371, 872, 291, board);
            for (int j = 0; j < 3; ++j) {
                const double x = 379.0 + j * 282.0;
                slab(x, 394, 256, 4, j <= step ? accent : muted, j <= step ? 1.0 : 0.27);
                label(FString::Printf(TEXT("0%d"), j + 1), x, 423, 16, j <= step ? accent : muted, true);
                label(stages[j], x + 39, 423, 18, j == step ? Ivory : muted, j == step);
                if (j == step)
                    label(TEXT("当前"), x + 254, 423, 16, accent, true, 1.0);
            }
            emblem(2 * who + progress.branch, 409, 500, 53, accent);
            label(tx(plan.title), 462, 479, 24, Ivory, true, 0.0, 413.0);
            label(tx(destination.label), 462, 517, 20, accent, false, 0.0, 488.0);
            label(tracked ? TEXT("正在追踪") : TEXT("未追踪"), 1200, 479, 17, tracked ? Sun : muted, true, 1.0);
            label(Range(remaining), 1200, 517, 20, Ivory, true, 1.0, 178.0);
            label(tx(destination.hint), 379, 562, 19, Ivory, false, 0.0, 820.0);
            control(nl::ui::TrackContact, 379, 600, 312, 46, TEXT("追踪并出发"), true);
            control(nl::ui::ToggleContactTracking, 705, 600, 250, 46,
                    tracked ? TEXT("暂停追踪") : TEXT("设为追踪"));
            control(nl::ui::CancelInvitation, 969, 600, 231, 46, TEXT("取消约定"), false, true);
        }
        return;
    }
    if (tab == Panel::Gifts) {
        const int index = ui.gift();
        const auto& plan = Friends::plan(who, index);
        const auto& gift = progress.gifts[index];
        const bool opened = gift.unlocked();
        for (int j = 0; j < 2; ++j) {
            const auto& other = Friends::plan(who, j);
            choice(nl::ui::FirstGift + j, 354.0 + j * 446.0, 181, 426.0, 46.0, tx(other.gift), index == j);
        }
        slab(354, 247, 872, 338, opened ? paper : board);
        const uint32 ink = opened ? print : Ivory, secondary = opened ? 0x456168 : Pale;
        const uint32 inks[] = {0x247866, 0xa64d24, 0x38678c};
        const uint32 stamp = opened ? inks[who] : accent;
        for (int j = 0; j < 14; ++j)
            slab(536, 267 + j * 13.7, 2, 6, stamp, 0.46);
        emblem(2 * who + index, 446, 346, 109, stamp);
        label(FString::Printf(TEXT("No.  0%d"), 2 * who + index + 1), 446, 432, 19, stamp, true, 0.5);
        label(tx(plan.gift), 568, 299, 32, ink, true, 0.0, 407.0);
        label(opened ? TEXT("已收藏") : TEXT("待解锁"), 1193, 299, 19, stamp, true, 1.0);
        if (opened) {
            const auto& note = gift.first;
            label(FString::Printf(TEXT("首次记录    %02d:%02d"), note.minute / 60, note.minute % 60), 568, 354,
                  20, secondary);
            label(tx(note.skyName()), 783, 354, 20, secondary);
            label(FString::Printf(TEXT("完成 %d 次"), gift.visits), 1193, 354, 19, secondary, true, 1.0, 230.0);
            if (who == 0 && index == 0 && note.detail >= 0 && note.detail < nl::library::books)
                label(tx(nl::library::catalogue[note.detail].title), 568, 404, 20, stamp, true, 0.0, 619.0);
            else
                label(tx(plan.title), 568, 404, 20, stamp, true, 0.0, 619.0);
            label(tx(Friends::detail(who, index, note)), 568, 441, 19, ink, false, 0.0, 620.0);
        } else {
            label(tx(plan.title), 568, 353, 22, stamp, true, 0.0, 600.0);
            label(tx(plan.instruction), 568, 404, 19, ink, false, 0.0, 620.0);
        }
        stroke(382, 476, 1195, 476, secondary, 1.0, 0.34);
        label(tx(person.name), 383, 508, 17, stamp, true);
        if (opened)
            label(tx(gift.visits > 1 ? plan.repeat : plan.thanks), 383, 550, 21, ink, false, 0.0, 809.0);
        else
            label(tx(plan.yes), 383, 550, 21, ink, false, 0.0, 809.0);
        label(opened ? TEXT("重玩保留第一次记录。") : TEXT("回到室友身边交付后解锁。"), 354, 637, 18, Pale);
        if (progress.active())
            control(nl::ui::ContactBack, 936, 612, 290, 50, TEXT("查看当前约定"), true);
        else
            control(nl::ui::FirstInvitation + index, 936, 612, 290, 50,
                    opened ? TEXT("再约一次") : TEXT("发出邀约"), true);
        return;
    }
    // A personal letter remains available once both keepsakes have been earned.
    const bool opened = progress.unlocked() == 2;
    slab(354, 181, 872, 475, opened ? paper : board);
    const uint32 ink = opened ? print : Ivory, secondary = opened ? 0x426262 : accent;
    slab(354, 181, 872, 5, accent);
    emblem(6, 1133, 262, 90, secondary);
    label(opened ? TEXT("写给我的室友") : TEXT("还有一封信没拆"), 396, 250, 30, ink, true);
    label(tx(person.name), 396, 302, 21, secondary, true);
    stroke(396, 334, 1184, 334, secondary, 1.0, 0.32);
    if (opened) {
        const auto letter = tx(friends.letter(who));
        int split = 0;
        while (split < letter.Len() && letter[split] != TEXT('。'))
            ++split;
        if (split < letter.Len())
            ++split;
        label(letter.Left(split), 396, 400, 24, ink, false, 0.0, 783.0);
        label(letter.Mid(split), 396, 459, 24, ink, false, 0.0, 783.0);
        stroke(396, 498, 1184, 498, secondary, 1.0, 0.3);
        label(TEXT("附在信里的纪念物"), 396, 564, 18, secondary);
        for (int j = 0; j < 2; ++j) {
            emblem(2 * who + j, 623.0 + 281.0 * j, 564, 56, secondary);
            label(tx(Friends::plan(who, j).gift), 673.0 + 281.0 * j, 564, 21, ink, true);
        }
    } else {
        label(TEXT("和这位室友完成两种不同的约定，就能拆开这封信。"), 396, 397, 22, ink);
        for (int j = 0; j < 2; ++j) {
            const double x = 396.0 + 393.0 * j;
            const bool has = progress.gifts[j].unlocked();
            emblem(2 * who + j, x + 26, 481, 50, has ? accent : muted);
            label(tx(Friends::plan(who, j).title), x + 75, 469, 20, Ivory, true, 0.0, 280.0);
            label(has ? TEXT("已完成") : TEXT("待完成"), x + 75, 500, 17, has ? accent : muted);
        }
        control(nl::ui::ContactBack, 396, 559, 307, 54, TEXT("回去聊聊"), true);
    }
    return;
}
