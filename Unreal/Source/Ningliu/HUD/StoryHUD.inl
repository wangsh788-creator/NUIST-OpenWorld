// A warm offset-print desk over the campus. Every copy is assembled from the
// selected photo, title, two fixed readings and the player's own bookshelf.
if (page == ENLPage::Story) {
    const auto& issue = M->Edition;
    using Beat = nl::story::Beat;
    constexpr uint32 cream = 0xfff3d7, news = 0xede1c3, forest = 0x0b4948, carbon = 0x132d32, brick = 0xb13c29,
                     moss = 0x35605c, ochre = 0xeab963;
    auto txt = [](const char* text) {
        return FString(UTF8_TO_TCHAR(text));
    };
    auto clockText = [](int minute) {
        return FString::Printf(TEXT("%02d:%02d"), minute / 60, minute % 60);
    };
    const FString caption = issue.caption >= 0 ? txt(nl::story::captions[issue.caption])
                                               : FString(TEXT("气象楼南广场   /   报到日"));
    const FString mast = issue.title >= 0 ? txt(nl::story::titles[issue.title]) : FString(TEXT("给明天的风"));
    const FString stationName = issue.rain() ? TEXT("图书馆东南") : TEXT("中苑主田径场");
    const FString draft = issue.rain()
                              ? FString::Printf(TEXT("%.1f mm"), issue.field.rain10(10) * 0.1)
                              : txt(nl::WeatherNotebook::direction(issue.field.direction)) + TEXT("风");
    auto inkLines = [&](FString msg, double left, double top, int cols, double step, double point, uint32 color,
                        bool bold = false) {
        int row = 0;
        while (!msg.IsEmpty() && row < 5) {
            int n = std::min(cols, msg.Len());
            if (n < msg.Len() && FString(TEXT("？，。：！”、》」）…")).Contains(msg.Mid(n, 1)))
                ++n;
            word(msg.Left(n), left, top + row * step, point, color, bold, 0, 1.0, false, cols * point + 6.0);
            msg.RightChopInline(n, EAllowShrinking::No);
            ++row;
        }
    };
    auto snapshot = [&](double left, double top, double width, double height) {
        if (auto* personal = M->PrintPhoto.Get()) {
            const double ratio = double(personal->GetSizeX()) * height / (personal->GetSizeY() * width);
            const double u = std::min(1.0, 1.0 / ratio), v = std::min(1.0, ratio);
            pic(personal, left, top, width, height, (1.0 - u) * 0.5, (1.0 - v) * 0.55, u, v);
        } else
            pic(M->Scene.Texture(TEXT("commons.png")), left, top, width, height, 4.012 / 6.0, 1.023 / 16.0,
                0.976 / 6.0, 0.954 / 16.0);
    };
    auto rose = [&](double x, double y, double rad, uint32 pigment, int pole) {
        for (int i = 0; i < 64; ++i) {
            const double a = nl::tau * i / 64.0, b = nl::tau * (i + 1.0) / 64.0;
            line(x + rad * std::sin(a), y - rad * std::cos(a), x + rad * std::sin(b), y - rad * std::cos(b),
                 pigment, 1.6, 0.85);
            if (i % 2 == 0) {
                const double mark = rad * (i % 8 == 0 ? 0.66 : 0.89);
                line(x + rad * std::sin(a), y - rad * std::cos(a), x + mark * std::sin(a),
                     y - mark * std::cos(a), pigment, i % 8 == 0 ? 2.4 : 1.0, 0.9);
            }
        }
        const double dir = pole * nl::tau / 8.0;
        const double dx = std::sin(dir) * rad, dz = -std::cos(dir) * rad;
        for (int i = -1; i <= 1; i += 2) {
            line(x + dx * 0.81, y + dz * 0.81, x - dx * 0.22 + i * dz * 0.17, y - dz * 0.22 - i * dx * 0.17,
                 brick, 2.5);
            line(x - dx * 0.59, y - dz * 0.59, x - dx * 0.22 + i * dz * 0.17, y - dz * 0.22 - i * dx * 0.17,
                 pigment, 2.0);
        }
        line(x + dx * 0.78, y + dz * 0.78, x, y, brick, 3.4);
        word(TEXT("N"), x, y - rad - 11, 14, pigment, true, 0.5);
    };
    if (M->InFinale()) {
        const double t = M->PhaseSeconds;
        const int lineNo = t < 3.5 ? 0 : t < 7.0 ? 1 : t < 10.5 ? 2 : 3;
        const double edge = nl::ease(t * 2.0) * 0.074 * H;
        rect(0.0, 0.0, W, edge, 0x06151c);
        rect(0.0, H - edge, W, edge, 0x06151c);
        fade(0.0, H * 0.61, W, H * 0.39, BlueBlack, 0.0, 0.78, true);
        const FString lines[] = {issue.rain() ? TEXT("阿砚    /    雨量那一栏，是你在图书馆旁亲手填的。")
                                              : TEXT("小岑    /    这阵风从跑道吹过来，吹到了咱们这张纸上。"),
                                 TEXT("阿沐    /    “") + caption + TEXT("。”  这句题字也印上了。"),
                                 TEXT("小岑    /    一人一份。明天这个时候，还在这儿碰头？")};
        if (lineNo < 3) {
            const double period = t - lineNo * 3.5;
            word(lines[lineNo], C, H - edge - 59, 25, Ivory, true, 0.5,
                 nl::ease(period * 3.0) * nl::ease((3.5 - period) * 4.0), true, W * 0.79);
        } else {
            const double alpha = nl::ease((t - 10.5) * 1.7);
            fade(0.0, 0.0, W, H, BlueBlack, 0.55 * alpha, 0.08 * alpha);
            word(TEXT("宁六路 219 号     /     第 001 期"), W * 0.095, H * 0.36, 19, Sun, true, 0, alpha, true);
            word(mast, W * 0.095, H * 0.465, 63, Ivory, true, 0, alpha, true);
            word(TEXT("采写    ") + M->Person.Name + TEXT("   小岑   阿沐   阿砚"), W * 0.095, H * 0.56, 20,
                 Ivory, true, 0, alpha, true, W * 0.56);
            word(TEXT("谢谢你陪我们走完这两天。"), W * 0.095, H * 0.67, 24, Ice, true, 0, alpha, true);
        }
        zone(nl::ui::ConfirmLetter, W - 258, H - 65, 232, 60);
        word(TEXT("翻阅创刊号     Enter"), W - 48, H - 32, 16, Pale, true, 1.0);
        return;
    }
    const bool printing = M->bPhotoDelay && M->ViewingIssue();
    rect(0.0, 0.0, W, H, BlueBlack, printing ? 1.0 : 0.86);
    const double l = C - 624.0, t = Y - (printing ? 328.5 : 363.0);
    auto stamp = [&](double x, double y, double w, double h, const FString& label) {
        line(x, y, x + w, y, brick, 2.0);
        line(x, y + h, x + w, y + h, brick, 2.0);
        line(x, y, x, y + h, brick, 2.0);
        line(x + w, y, x + w, y + h, brick, 2.0);
        word(label, x + w * 0.5, y + h * 0.475, 17, brick, true, 0.5, 1.0, false, w - 12.0);
    };

    if (M->StoryPanel == 2 && issue.done()) {
        rect(l + 12, t + 14, 1248, 657, 0x010e15, 0.56);
        rect(l, t, 1248, 657, cream);
        rect(l, t, 1248, 9, forest);
        rect(l + 34, t + 56, 1180, 1.6, forest);
        word(TEXT("宁六路 219 号     /     南京信息工程大学   ·   校园小报"), l + 36, t + 32, 16, moss, true);
        word(TEXT("模拟观测     /     采写四人组      1 / 4"), l + 1211, t + 32, 16, moss, true, 1.0);
        rose(l + 95, t + 125, 37.0, forest, issue.field.direction);
        word(mast, C, t + 119, 66, carbon, true, 0.5);
        stamp(l + 1032, t + 92, 178, 50, TEXT("创  刊  号    001"));
        rect(l + 34, t + 183, 1180, 4.0, carbon);
        rect(l + 34, t + 192, 1180, 1.2, carbon);
        const auto& hot = issue.heat;
        const auto& out = issue.field;
        word(TEXT("天气手记"), l + 36, t + 227, 24, forest, true);
        word(TEXT("01   /   明德楼南"), l + 37, t + 280, 17, brick, true);
        word(FString::Printf(TEXT("%.1f °C"), hot.air10 * 0.1), l + 35, t + 329, 41, carbon, true);
        word(clockText(hot.minute) + TEXT("   百叶箱读数"), l + 37, t + 371, 17, moss);
        rect(l + 37, t + 401, 241, 1.0, forest, 0.36);
        word(TEXT("02   /   ") + stationName, l + 37, t + 438, 17, brick, true);
        word(draft, l + 35, t + 484, 38, carbon, true);
        word(clockText(out.minute) + (issue.rain() ? TEXT("   十分钟推算雨量") : TEXT("   测得来风方向")),
             l + 37, t + 534, 17, moss);
        word(issue.rain() ? FString::Printf(TEXT("雨强   %.2f mm/h"), out.rain100 * 0.01)
                          : FString::Printf(TEXT("风速   %.1f m/s"), out.speed10 * 0.1),
             l + 37, t + 571, 17, moss);
        rect(l + 297, t + 217, 1.3, 370, forest, 0.44);
        snapshot(l + 318, t + 219, 602, 302);
        word(TEXT("“") + caption + TEXT("”"), l + 619, t + 550, 22, carbon, true, 0.5);
        word(M->PrintPhoto ? TEXT("气象楼前   /   开学第一天的合影") : TEXT("气象楼前   /   阿沐画的四个人"),
             l + 619, t + 581, 15, moss, false, 0.5);
        rect(l + 941, t + 217, 1.3, 370, forest, 0.44);
        word(TEXT("借书单背面"), l + 968, t + 227, 24, forest, true);
        word(TEXT("《") + txt(nl::library::catalogue[issue.book].title) + TEXT("》"), l + 966, t + 270, 17,
             brick, true, 0, 1.0, false, 243.0);
        const auto excerpt = txt(nl::library::catalogue[issue.book].pages[1]);
        inkLines(excerpt.Left(53) + (excerpt.Len() > 53 ? TEXT("…") : TEXT("")), l + 968, t + 311, 12, 28.0,
                 18.0, carbon);
        rect(l + 967, t + 455, 241, 1.0, forest, 0.36);
        word(TEXT("第一顿晚饭"), l + 968, t + 492, 18, forest, true);
        word(txt(nl::story::dishes[issue.meal]), l + 968, t + 532, 24, carbon, true);
        word(TEXT("中苑老食堂    /    靠窗那桌"), l + 968, t + 572, 16, moss);
        rect(l + 34, t + 607, 1180, 1.5, forest);
        word(TEXT("主编    ") + M->Person.Name + TEXT("      /      外勤    ") +
                 (issue.rain() ? TEXT("阿砚") : TEXT("小岑")) +
                 TEXT("      /      插画    阿沐      /      发行    四人宿舍"),
             l + 36, t + 630, 16, forest, true, 0, 1.0, false, 865.0);
        word(TEXT("气象楼南广场      ") + clockText(issue.publishedAt) + TEXT("   印毕"), l + 1211, t + 630, 16,
             forest, true, 1.0);
        if (printing)
            return;
        if (!M->PhotoProblem.IsEmpty())
            word(M->PhotoProblem, C, t - 32, 17, Sun, true, 0.5, 1.0, true, 950.0);
        button(nl::ui::SaveIssue, l + 454, t + 675, 248, 51, TEXT("存入校园相册"), TEXT("P"));
        button(nl::ui::RereadLetters, l, t + 675, 205, 51, TEXT("重读来信"), TEXT("I"));
        button(nl::ui::ReplayEnding, l + 221, t + 675, 214, 51, TEXT("重看片尾"), TEXT("R"));
        button(nl::ui::CloseLetters, l + 958, t + 675, 290, 51, TEXT("继续校园生活"), TEXT("Enter"), true);
        toast();
        return;
    }
    const bool choosing = M->StoryPanel == 1;
    const int current = int(issue.beat),
              selected = choosing ? current : FMath::Clamp(M->HistoryPage, 0, current);
    const auto& note = nl::story::chapters[selected];
    const bool latest = selected == current;
    auto letter = issue;
    letter.beat = Beat(selected);
    const bool proof = choosing && issue.editing();
    rect(l + 12, t + 14, 1248, 726, 0x000d17, 0.45);
    rect(l, t, 1248, 726, Deep);
    rect(l, t, 532, 726, cream);
    rect(l, t, 532, 9, forest);
    rect(l + 532, t, 716, 9, Ice);
    word(TEXT("219     /     校园编辑部"), l + 38, t + 52, 20, forest, true);
    word(TEXT("创刊计划    001"), l + 492, t + 52, 15, moss, true, 1.0);
    rect(l + 38, t + 82, 456, 2, forest);
    word(proof ? TEXT("观测底稿") : TEXT("给明天的风"), l + 37, t + 141, 43, carbon, true);
    if (proof) {
        stamp(l + 361, t + 118, 130, 44, issue.beat == Beat::Title ? TEXT("已校对") : TEXT("校对中"));
        rect(l + 38, t + 195, 456, 158, news);
        rect(l + 38, t + 195, 5, 158, brick);
        rect(l + 38, t + 371, 456, 158, news);
        rect(l + 38, t + 371, 5, 158, forest);
        word(TEXT("01    明德楼南   /   气温"), l + 63, t + 224, 18, moss, true);
        word(clockText(issue.heat.minute), l + 468, t + 224, 18, moss, true, 1.0);
        word(FString::Printf(TEXT("%.1f °C"), issue.heat.air10 * 0.1), l + 61, t + 291, 41, carbon, true);
        word(TEXT("百叶箱"), l + 468, t + 293, 17, moss, false, 1.0);
        word(TEXT("02    ") + stationName + (issue.rain() ? TEXT("   /   雨量") : TEXT("   /   风向")), l + 63,
             t + 402, 18, moss, true);
        word(clockText(issue.field.minute), l + 468, t + 402, 18, moss, true, 1.0);
        word(draft, l + 61, t + 467, 41, carbon, true);
        if (issue.rain())
            word(TEXT("十分钟推算"), l + 468, t + 467, 17, moss, false, 1.0);
        else
            rose(l + 422, t + 470, 32.0, forest, issue.field.direction);
        inkLines(issue.rain() ? TEXT("雨量按观测时的雨强不变推算，记十分钟的积水量。")
                              : TEXT("记得用风吹来的方向给风命名。那天的数字已经留在这两张纸上。"),
                 l + 39, t + 568, 22, 28.0, 18.0, moss);
    } else {
        snapshot(l + 38, t + 201, 456, 228);
        word(caption, l + 266, t + 461, 20, forest, true, 0.5);
        rect(l + 38, t + 502, 456, 1.3, forest, 0.54);
        word(TEXT("今日的约定"), l + 38, t + 540, 17, brick, true);
        word(M->StoryTask(), l + 38, t + 588, 24, carbon, true, 0, 1.0, false, 455.0);
        const auto goal = M->StoryGoal();
        word(goal.IsSet     ? TEXT("目的地    /    ") + goal.Label
             : issue.done() ? TEXT("创刊号已送达，随时可以翻阅。")
                            : TEXT("拿出笔，随时随地都可以校对。"),
             l + 38, t + 632, 17, moss, false, 0, 1.0, false, 454.0);
    }
    for (int i = 0; i < nl::story::steps; ++i)
        rect(l + 38.0 + i * 32.9, t + 678.0, 26.0, 6.0,
             i == selected  ? brick
             : i <= current ? forest
                            : 0xd3c9af);
    const double a = l + 580.0;
    word(choosing ? TEXT("下一笔") : TEXT("室友来信"), a, t + 53, 20, Ice, true);
    word(FString::Printf(TEXT("%02d    /    %02d"), selected + 1, nl::story::steps), a + 126, t + 54, 16, Pale,
         true);
    button(nl::ui::CloseLetters, l + 1056, t + 33, 148, 42, TEXT("收起"), TEXT("Esc"));
    word(txt(note.title), a, t + 142, 39, Ivory, true, 0, 1.0, false, 594.0);
    word(txt(letter.speaker()) + TEXT("     /     四人小群"), a, t + 210, 18, Sun, true);
    inkLines(txt(letter.text()), a, t + 260, 26, 36.0, 22.0, Ivory);
    rect(a, t + 354, 620, 1, Ice, 0.34);

    if (choosing) {
        const int count = M->StoryOptions();
        if (M->bStoryMistake)
            word(TEXT("和左侧原稿没对上，再看一眼单位和读数。"), a, t + 396, 19, Sun, true);
        else
            word(count == 1 ? TEXT("按回车确认，或先收起来。")
                 : proof && issue.beat != Beat::Title
                     ? (issue.beat == Beat::Copy ? TEXT("第一栏应该填哪个气温？")
                        : issue.rain()           ? TEXT("十分钟推算雨量是多少？")
                                                 : TEXT("跑道上吹来什么风？"))
                     : TEXT("选一项，写进你的旅程。"),
                 a, t + 396, 19, Ice, true);
        for (int i = 0; i < count; ++i) {
            const double y = t + 443.0 + i * 69.0;
            const bool hot = zone(nl::ui::FirstStoryChoice + i, a, y, 616.0, 56.0) || i == M->StoryCursor;
            rect(a, y, 616.0, 56.0, hot ? Sun : 0x153d4b);
            word(FString::FromInt(i + 1), a + 26, y + 27, 17, hot ? Ink : Ice, true, 0.5);
            word(M->StoryChoice(i), a + 63, y + 27, 21, hot ? Ink : Ivory, true, 0, 1.0, false, 497.0);
            if (hot)
                arrow(a + 576, y + 27, false, Ink, 23.0);
        }
        word(TEXT("↑ ↓    选择      Enter    确认      I    查看来信"), a, t + 671, 16, Pale);
    } else {
        word(latest ? TEXT("接下来") : TEXT("当时的约定"), a, t + 398, 18, Ice, true);
        inkLines(txt(note.guide), a, t + 450, 28, 34.0, 20.0, Ivory);
        if (issue.beat == Beat::Report && latest)
            button(nl::ui::ChangeFieldSite, a, t + 535, 337, 45,
                   issue.rain() ? TEXT("改去主田径场测风") : TEXT("改去图书馆记雨"), TEXT("T"));
        if (current > 0) {
            button(nl::ui::PreviousLetter, a, t + 608, 150, 53, TEXT("上一封"), TEXT("←"));
            button(nl::ui::NextLetter, a + 160, t + 608, 150, 53, TEXT("下一封"), TEXT("→"));
        }
        button(nl::ui::ReadIssue, a + 340, t + 608, 276, 53,
               issue.done()      ? TEXT("翻阅创刊号")
               : issue.editing() ? TEXT("回到排字台")
                                 : TEXT("跟随主线"),
               TEXT("Enter"), true);
        word(issue.done() ? TEXT("你的创刊号已经随旅程保存。")
                          : TEXT("跟随主线会清除地图临时标记，支线进度保留。"),
             a, t + 692, 15, Pale);
    }
    return;
}
