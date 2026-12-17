if (page == ENLPage::Journal) {
    // A two-page field book. Keep the picture undistorted on any display.
    constexpr uint32 paper = 0xfff7e5, stamp = 0x126959, teal = 0x58d0b1, smoke = 0x51636b;
    const auto& notes = M->Journal;
    const int index = M->JournalIndex, count = notes.unlocked();
    const auto& card = nl::CampusJournal::card(index);
    const auto& entry = notes.entry(index);
    const bool found = entry.unlocked();
    const double left = C - 640.0, top = Y - 369.0, mid = C - 25.0, right = C + 640.0;
    rect(0, 0, W, H, BlueBlack, 0.91);
    rect(left + 9, top + 12, 1280, 735, 0x01070b, 0.4);
    rect(left, top, 615, 738, 0x0d2a39, 0.99);
    rect(mid, top, 665, 738, paper);
    rect(mid, top, 2, 738, 0xa3a093);
    rect(left, top, 615, 4, teal);
    rect(mid, top, 665, 4, Sun);
    word(TEXT("校园手记"), left + 36, top + 60, 36, Ivory, true);
    word(M->bSandbox ? TEXT("自由漫游   ·   仅翻阅") : M->Person.Name + TEXT("   /   南信大"), left + 580,
         top + 61, 18, Ice, true, 1, 1.0, false, 306.0);
    for (int i = 0; i < 16; ++i)
        rect(left + 36 + i * 34, top + 113, 30, 5, i < count ? teal : 0x345362);
    word(FString::Printf(TEXT("足迹    %02d / 16"), count), left + 36, top + 147, 17, Ice, true);
    word(count == 16 ? TEXT("十六枚印章都齐了") : TEXT("选一页，看看下一站去哪儿"), left + 578, top + 147, 16,
         Pale, false, 1.0);
    for (int i = 0; i < 16; ++i) {
        const double a = left + 36 + (i % 2) * 277.0, b = top + 183 + (i / 2) * 57.0;
        const bool selected = i == index, seen = notes.entry(i).unlocked(),
                   hot = zone(nl::ui::FirstStamp + i, a, b, 266, 49);
        const uint32 ink = selected ? BlueBlack : seen ? Ivory : Pale;
        rect(a, b, 266, 49, selected ? Sun : hot ? 0x30596a : seen ? 0x164454 : 0x123545);
        word(FString::Printf(TEXT("%02d"), i + 1), a + 17, b + 24, 16,
             selected ? Ink
             : seen   ? teal
                      : 0x88a6ae,
             true);
        word(UTF8_TO_TCHAR(nl::CampusJournal::card(i).title), a + 61, b + 24, 19, ink, selected || seen, 0, 1.0,
             false, 155.0);
        if (seen) {
            const uint32 pen = selected ? BlueBlack : teal;
            line(a + 229, b + 24, a + 235, b + 30, pen, 2.6);
            line(a + 235, b + 30, a + 248, b + 17, pen, 2.6);
        } else if (selected || hot)
            arrow(a + 237, b + 24, false, ink, 16.0);
        else
            rect(a + 234, b + 22, 5, 5, Pale, 0.4);
    }
    word(TEXT("方向键 / 滚轮   翻页"), left + 37, top + 684, 17, Pale);
    button(nl::ui::CloseJournal, left + 395, top + 659, 183, 48, TEXT("合上手记"), TEXT("Esc"));
    const double px = mid + 34.0, py = top + 87.0, pw = 597.0, ph = 310.0;
    word(FString::Printf(TEXT("宁六路 219 号     /     第 %02d 页"), index + 1), px, top + 48, 18, smoke, true);
    word(FString::Printf(TEXT("校园实拍    %02d"), M->JournalImage() + 1), right - 34, top + 48, 17, smoke,
         false, 1.0);
    rect(px, py, pw, ph, 0xdacfb9);
    auto* photo = M->AerialPhoto.Get();
    if (photo && photo->GetSizeY() > 0 && photo->GetSizeX() > 0) {
        const double ratio = double(photo->GetSizeX()) / photo->GetSizeY();
        const double du = std::min(1.0, pw / (ph * ratio)), dv = std::min(1.0, ph * ratio / pw);
        pic(photo, px, py, pw, ph, (1.0 - du) * 0.5, (1.0 - dv) * 0.5, du, dv);
    } else
        word(TEXT("相片暂时无法读取"), px + pw * 0.5, py + ph * 0.5, 18, smoke, false, 0.5);
    if (zone(nl::ui::OpenJournalPhoto, px, py, pw, ph))
        badge(TEXT("G   看原图"), px + pw - 137.0, py + ph - 52.0, 119, 35, Deep, Ivory);
    if (found) {
        // Double-ring ink stamp with a tiny radar dome.
        const double sx = right - 96.0, sy = top + 408.0;
        auto ring = [&](double radius, double from, double to, int n, double thick, uint32 pen) {
            for (int i = 0; i < n; ++i) {
                const double a = from + (to - from) * (double(i) / n),
                             b = from + (to - from) * (double(i + 1) / n);
                line(sx + radius * std::cos(a), sy + radius * std::sin(a), sx + radius * std::cos(b),
                     sy + radius * std::sin(b), pen, thick);
            }
        };
        ring(29.0, 0.0, nl::tau, 70, 54.0, paper);
        ring(51.0, 0.0, nl::tau, 64, 2.8, stamp);
        ring(45.0, 0.0, nl::tau, 64, 1.0, stamp);
        ring(22.0, nl::tau * 0.5, nl::tau, 32, 2.5, stamp);
        line(sx - 28, sy, sx + 28, sy, stamp, 2.0);
        line(sx, sy - 22, sx, sy, stamp, 1.3);
        line(sx - 19, sy - 11, sx + 19, sy - 11, stamp, 1.3);
        line(sx - 11, sy - 18, sx - 11, sy, stamp, 1.3);
        line(sx + 11, sy - 18, sx + 11, sy, stamp, 1.3);
        word(TEXT("已到访"), sx, sy + 18, 17, stamp, true, 0.5);
    }
    word(UTF8_TO_TCHAR(card.title), px, top + 451, 35, Ink, true, 0, 1.0, false, 417.0);
    if (found) {
        const FString first =
            entry.firstMinute < 0
                ? TEXT("旧旅程")
                : FString::Printf(TEXT("初次    %02d:%02d"), entry.firstMinute / 60, entry.firstMinute % 60);
        word(first + FString::Printf(TEXT("     /     共 %d 次"), entry.visits), px, top + 502, 18, stamp,
             true);
    } else
        word(TEXT("还没有收集这枚印章"), px, top + 502, 18, smoke, true);
    line(px, top + 528, px + pw, top + 528, smoke, 1.0, 0.29);
    word(UTF8_TO_TCHAR(found ? card.memory : card.hint), px, top + 564, 21, Ink, true, 0, 1.0, false, pw);
    word(found         ? UTF8_TO_TCHAR(card.hint)
         : M->bSandbox ? TEXT("切回主线旅程，完成后即可盖章。")
                       : TEXT("亲自走一趟，手记就会记住那一刻。"),
         px, top + 607, 17, smoke, false, 0, 1.0, false, pw);
    const FString action = index == 15   ? (M->Bikes.onQuest() ? TEXT("查看取车路线") : TEXT("查看我的车"))
                           : index == 14 ? (M->Sim->driving >= 0 ? TEXT("回到车上") : TEXT("找共享车"))
                                         : TEXT("在地图上标记");
    button(nl::ui::JournalPhoto, px, top + 652, 236, 55, TEXT("翻看实拍"), TEXT("G"));
    button(nl::ui::TrackJournal, px + 250, top + 652, pw - 250, 55, action, TEXT("Enter"), true);
    if (M->ToastTime > 0.0 && !M->Toast.IsEmpty()) {
        rect(C - 475, top - 49, 950, 40, Deep, 0.99);
        word(M->Toast, C, top - 29, 18, Ivory, true, 0.5, 1.0, false, 925.0);
    }
    return;
}
