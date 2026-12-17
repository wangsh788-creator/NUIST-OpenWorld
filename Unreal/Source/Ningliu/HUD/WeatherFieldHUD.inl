if (page == ENLPage::Observation) {
    using Notebook = nl::WeatherNotebook;
    using PageMode = nl::ObservationView;
    using Gauge = nl::Instrument;
    using Feedback = nl::ObservationFeedback;
    const auto& field = M->FieldBook;
    const auto& ui = M->FieldUI;
    const auto ctx = M->ObservationContext();
    const int selected = ui.id();
    const auto& station = ui.station();
    const auto& history = field.entry(selected);
    const auto& reading = ui.reading();
    const auto type = station.instrument;
    const bool wind = type == Gauge::Wind, rain = type == Gauge::Rain;
    const bool receipt = ui.view() == PageMode::Receipt;
    const bool measuring = ui.view() == PageMode::Measure;
    const bool notes = ui.view() == PageMode::Notes;
    const bool instrument = receipt || measuring;
    const double left = C - 630.0, top = Y - 380.0;
    constexpr uint32 sheet = 0x08202f, board = 0x103346, panel = 0x153c4e, under = 0x071927, pale = 0xb8d3dc,
                     muted = 0x96b1bc, fieldGreen = 0x77dfba, thermal = 0xff9771, water = 0x70ceff,
                     flag = 0xffbf68, pointer = 0x79f2d3, grid = 0x426579;
    auto tint = [](Gauge which) -> uint32 {
        return which == Gauge::Wind ? 0xffbf68 : which == Gauge::Rain ? 0x70ceff : 0xff9771;
    };
    const uint32 accent = tint(type);
    auto slab = [&](double x, double y, double w, double h, uint32 color, double opacity = 1.0) {
        if (w > 0.0 && h > 0.0)
            rect(left + x, top + y, w, h, color, opacity);
    };
    auto stroke = [&](double x, double y, double u, double v, uint32 color, double pen = 1.0,
                      double opacity = 1.0) {
        line(left + x, top + y, left + u, top + v, color, pen, opacity);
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
    auto clockText = [](int minute) {
        return FString::Printf(TEXT("%02d:%02d"), minute / 60, minute % 60);
    };
    auto number = [](int tenths, bool air) {
        return air ? FString::Printf(TEXT("%d.%d °C"), tenths / 10, tenths % 10)
                   : FString::Printf(TEXT("%d.%d mm"), tenths / 10, tenths % 10);
    };
    auto rainRate = [](int hundredths) {
        return FString::Printf(TEXT("%d.%02d mm/h"), hundredths / 100, hundredths % 100);
    };
    auto windSpeed = [](int tenths) {
        return FString::Printf(TEXT("%d.%d m/s"), tenths / 10, tenths % 10);
    };
    auto value = [&](const nl::WeatherReading& observation) {
        if (wind)
            return FString::Printf(TEXT("%s风   %s"), *tx(Notebook::direction(observation.direction)),
                                   *windSpeed(observation.speed10));
        return rain ? number(observation.rain10(station.duration), false) : number(observation.air10, true);
    };
    auto control = [&](int code, double x, double y, double w, double h, const FString& text,
                       bool primary = false) {
        const bool over = hit(code, x, y, w, h);
        slab(x, y, w, h, over ? Ivory : primary ? accent : panel);
        label(text, x + w * 0.5, y + h * 0.5, 18, over || primary ? Ink : Ivory, true, 0.5, w - 16.0);
    };
    auto arc = [&](double x, double y, double rx, double ry, uint32 color, double pen = 1.5, double from = 0.0,
                   double to = 1.0, double opacity = 1.0) {
        const int count = int((rx > 100.0 ? 72 : rx > 20.0 ? 36 : 20) * (to - from)) + 3;
        double u = x + std::sin(nl::tau * from) * rx, v = y - std::cos(nl::tau * from) * ry;
        for (int j = 1; j <= count; ++j) {
            const double a = nl::tau * (from + (to - from) * j / count);
            const double m = x + std::sin(a) * rx, n = y - std::cos(a) * ry;
            stroke(u - 0.08 * (m - u), v - 0.08 * (n - v), m + 0.08 * (m - u), n + 0.08 * (n - v), color, pen,
                   opacity);
            u = m;
            v = n;
        }
    };
    auto icon = [&](Gauge kind, double x, double y, double k, uint32 color) {
        auto mark = [&](double a, double b, double d, double e) {
            stroke(x + a * k, y + b * k, x + d * k, y + e * k, color, 2.2 * k);
        };
        if (kind == Gauge::Wind) {
            mark(-14, -6, 4, -6);
            mark(-16, 1, 15, 1);
            mark(-9, 8, 7, 8);
            arc(x + 4 * k, y - 11 * k, 5 * k, 5 * k, color, 2.1 * k, -0.21, 0.5);
            arc(x + 7 * k, y + 12 * k, 4 * k, 4 * k, color, 2.1 * k, 0.0, 0.68);
        } else if (kind == Gauge::Temperature) {
            arc(x, y + 9 * k, 7 * k, 7 * k, color, 2.1 * k, 0.1, 0.9);
            mark(-4, 4, -4, -12);
            mark(4, 4, 4, -12);
            arc(x, y - 12 * k, 4 * k, 4 * k, color, 2.1 * k, -0.25, 0.25);
            mark(0, -5, 0, 10);
            mark(8, -10, 14, -10);
            mark(8, -4, 12, -4);
            mark(8, 2, 14, 2);
        } else {
            mark(0, -16, -10, 0);
            mark(0, -16, 10, 0);
            arc(x, y + 5 * k, 11 * k, 11 * k, color, 2.1 * k, 0.18, 0.82);
            mark(-7, 5, -3, 10);
            mark(-3, 10, 1, 10);
        }
    };
    auto receiptBadge = [&](double x, double y, uint32 color) {
        arc(x, y, 12, 12, color, 2.0);
        stroke(x - 5, y, x - 1, y + 4, color, 2.4);
        stroke(x - 1, y + 4, x + 6, y - 5, color, 2.4);
    };
    rect(0, 0, W, H, under, 0.7);
    slab(6, 10, 1260, 760, 0x010c13, 0.48);
    slab(0, 0, 1260, 760, sheet);
    slab(0, 0, 1260, 3, accent);
    // The same rooftop radar dome appears in the campus skyline and the title.
    arc(48, 36, 14, 14, Ice, 2.0);
    arc(48, 36, 6, 14, Ice, 1.6);
    stroke(34, 36, 62, 36, Ice, 1.8);
    stroke(42, 49, 39, 57, Ice, 2.0);
    stroke(54, 49, 57, 57, Ice, 2.0);
    stroke(29, 57, 67, 57, Ice, 2.0);
    label(TEXT("校园气象笔记"), 85, 40, 25, Ivory, true);
    stroke(266, 26, 266, 54, muted, 1.0, 0.4);
    label(instrument ? tx(station.name) : tx(field.title()), 290, 40, 20, accent, true, 0.0, 305.0);
    label(roam ? TEXT("游戏模拟    /    漫游临时记录") : TEXT("游戏模拟    /    新生旅程"), 1007, 40, 17,
          roam ? Amber : pale, false, 1.0, 377.0);
    if (instrument)
        control(nl::ui::ObservationBack, 1034, 18, 193, 44, TEXT("返回路线   Esc"));
    else
        control(nl::ui::CloseObservation, 1034, 18, 193, 44, notes ? TEXT("收起笔记") : TEXT("收起笔记   Esc"));
    stroke(0, 79, 1260, 79, muted, 1.0, 0.28);
    const bool issue = M->ToastTime > 0.0 && !M->Toast.IsEmpty();
    const bool unavailable = ui.feedback() == Feedback::OffSite || ui.feedback() == Feedback::Unavailable;
    if (!instrument) {
        slab(0, 80, 396, 680, under);
        for (int route = 0; route < 2; ++route) {
            const double base = 112.0 + route * 298.0;
            const int complete = field.completed(route);
            label(route ? TEXT("中苑巡测线") : TEXT("东苑巡测线"), 28, base, 21, Ivory, true);
            if (complete == 3)
                receiptBadge(278, base, fieldGreen);
            label(FString::Printf(TEXT("%d / 3"), complete), 367, base, 19, complete == 3 ? fieldGreen : muted,
                  true, 1.0);
            for (int j = 0; j < 3; ++j) {
                const int id = route * 3 + j;
                const auto& spot = Notebook::site(id);
                const uint32 color = tint(spot.instrument);
                const double y = base + 27.0 + 81.0 * j;
                const bool over = hit(nl::ui::FirstStation + id, 22, y, 352, 72);
                slab(22, y, 352, 72, over ? panel : id == selected ? board : sheet);
                if (id == selected)
                    slab(22, y, 4, 72, color);
                icon(spot.instrument, 58, y + 35, 1.02, color);
                label(tx(spot.name), 93, y + 22, 19, Ivory, true, 0.0, 192.0);
                label(tx(Notebook::instrument(id)), 93, y + 50, 16, color);
                if (field.tracked() == id)
                    label(TEXT("追踪"), 188, y + 50, 16, Sun, true);
                const bool seen = field.entry(id).seen();
                label(seen ? TEXT("已记录") : TEXT("未记录"), 355, y + 22, 16, seen ? fieldGreen : muted, false,
                      1.0);
                const double d = Notebook::finite(ctx.player) ? (ctx.player.p - spot.spot.p).len() : 0.0;
                label(Notebook::present(id, ctx) ? FString(TEXT("在现场")) : Range(d), 355, y + 50, 16, pale,
                      false, 1.0);
            }
        }
        label(FString::Printf(TEXT("已到访 %d / 6 站"), field.completed()), 28, 719, 18, fieldGreen, true);
        label(FString::Printf(TEXT("共 %d 笔"), field.records()), 367, 719, 17, pale, false, 1.0, 142.0);
        control(nl::ui::ShowRoute, 423, 100, 181, 46, TEXT("巡测路线"), !notes);
        control(nl::ui::ShowNotes, 615, 100, 181, 46, TEXT("观测记录"), notes);
        label(tx(station.sketch), 1226, 124, 19, accent, true, 1.0, 387.0);
        if (!notes) {
            // Original station vignette. The pictures identify landmarks,
            // not a map or a depiction of live conditions at a remote site.
            slab(423, 167, 804, 227, board);
            slab(423, 167, 4, 227, accent);
            slab(450, 192, 253, 176, under);
            auto art = [&](double x, double y, double u, double v, double pen = 2.0, double alpha = 1.0) {
                stroke(450 + x, 192 + y, 450 + u, 192 + v, accent, pen, alpha);
            };
            for (int j = 1; j < 5; ++j)
                art(12, 30.0 * j, 241, 30.0 * j, 1.0, 0.11);
            for (int j = 1; j < 8; ++j)
                art(31.0 * j, 10, 31.0 * j, 163, 1.0, 0.11);
            if (selected == 5) {
                for (double d : {0.0, 7.0, 14.0}) {
                    arc(539, 279, 65 - d, 57 - d, accent, 2.0, 0.5, 1.0);
                    arc(614, 279, 65 - d, 57 - d, accent, 2.0, 0.0, 0.5);
                    art(89, 30 + d, 164, 30 + d);
                    art(89, 144 - d, 164, 144 - d);
                }
                art(101, 30, 101, 44);
                art(150, 130, 150, 144);
                art(60, 64, 194, 64);
                art(60, 110, 194, 110);
                art(60, 64, 60, 110);
                art(194, 64, 194, 110);
                art(127, 64, 127, 110);
                arc(577, 279, 15, 15, accent, 1.6);
            } else {
                art(16, 144, 237, 144, 2.7);
                art(32, 149, 220, 149, 1.0, 0.54);
                const int floors = selected == 0 ? 1 : selected == 1 ? 3 : selected == 4 ? 4 : 5;
                const double roof = 136.0 - 14.0 * floors;
                art(37, roof, 216, roof, 3.0);
                art(37, roof, 37, 144);
                art(216, roof, 216, 144);
                for (int j = 0; j < floors; ++j)
                    for (int k = 0; k < 9; ++k) {
                        if (j >= floors - 2 && k == 4)
                            continue;
                        slab(496.0 + k * 19.0, 200.0 + roof + j * 14.0, 10, 6, accent,
                             (j + k) % 3 == 0 ? 0.9 : 0.4);
                    }
                art(117, 122, 117, 144);
                art(136, 122, 136, 144);
                art(117, 122, 136, 122);
                if (selected == 0) {
                    arc(576.5, 314, 89.5, 58, accent, 3.0, -0.25, 0.25);
                    arc(576.5, 314, 72.0, 48, accent, 2.0, -0.25, 0.25);
                    for (int k = 0; k < 7; ++k) {
                        const double a = (k - 3) * nl::tau / 16.0;
                        art(126.5 + 89.5 * std::sin(a), 122 - 58 * std::cos(a), 126.5 + 72.0 * std::sin(a),
                            122 - 48 * std::cos(a), 1.5);
                    }
                } else if (selected == 1) {
                    art(91, 94, 91, 78);
                    art(162, 94, 162, 78);
                    art(91, 78, 162, 78);
                    arc(576.5, 244, 26, 26, accent, 2.5);
                    arc(576.5, 244, 12, 26, accent, 1.6);
                    art(100.5, 52, 152.5, 52);
                    art(126.5, 26, 126.5, 78, 1.6);
                } else if (selected == 4) {
                    art(28, 80, 126.5, 45, 3.0);
                    art(126.5, 45, 225, 80, 3.0);
                    arc(576.5, 257, 8, 8, accent, 1.6);
                    art(63, 81, 63, 144);
                    art(190, 81, 190, 144);
                } else {
                    const double pivot = selected == 2 ? 69.0 : 184.0;
                    art(pivot - 24, 66, pivot - 24, 46);
                    art(pivot + 24, 66, pivot + 24, 46);
                    art(pivot - 24, 46, pivot + 24, 46);
                    art(pivot, 46, pivot, 26);
                    art(pivot, 26, pivot + 23, 30);
                    art(pivot + 23, 30, pivot, 35);
                }
            }
            label(tx(station.name), 730, 215, 28, Ivory, true, 0.0, 471.0);
            label(tx(station.landmark), 730, 263, 18, pale, false, 0.0, 478.0);
            label(tx(Notebook::instrument(selected)), 730, 316, 20, accent, true);
            label(ui.here(ctx)                  ? TEXT("已到现场")
                  : field.tracked() == selected ? TEXT("追踪中")
                                                : TEXT("可设为目的地"),
                  1199, 316, 18, ui.here(ctx) ? fieldGreen : muted, true, 1.0);
            label(rain   ? FString::Printf(TEXT("按当前雨强推演 %d 分钟的水深。"), station.duration)
                  : wind ? FString(TEXT("看飘带尾端，找风吹来的方向。"))
                         : FString(TEXT("把游标对准百叶箱里温度计的液面。")),
                  730, 353, 18, Ivory, false, 0.0, 474.0);
            label(TEXT("本线三站"), 425, 435, 21, Ivory, true);
            label(TEXT("顺序自由    ·    进度按站保留"), 1226, 435, 17, pale, false, 1.0);
            const int first = selected / 3 * 3;
            for (int j = 0; j < 3; ++j) {
                const int id = first + j;
                const double x = 547.0 + 278.0 * j;
                const bool done = field.entry(id).seen();
                if (j < 2) {
                    stroke(x + 33, 493, x + 245, 493, grid, 2.0);
                    stroke(x + 126, 486, x + 135, 493, muted, 1.8);
                    stroke(x + 126, 500, x + 135, 493, muted, 1.8);
                }
                if (done)
                    receiptBadge(x, 493, fieldGreen);
                else {
                    arc(x, 493, 18, 18, id == selected ? accent : grid, 2.0);
                    label(FString::FromInt(j + 1), x, 493, 17, id == selected ? accent : pale, true, 0.5);
                }
                label(tx(Notebook::site(id).name), x, 541, 18, id == selected ? accent : pale, id == selected,
                      0.5, 229.0);
            }
        } else {
            label(tx(station.name), 425, 193, 25, Ivory, true);
            label(FString::Printf(TEXT("本站 %d 笔"), history.visits), 1225, 193, 19, accent, true, 1.0);
            if (history.seen()) {
                slab(423, 226, 804, 109, board);
                icon(type, 468, 281, 1.38, accent);
                label(TEXT("最近读数"), 514, 254, 16, pale);
                label(value(history.latest), 514, 297, 26, accent, true, 0.0, 366.0);
                label(rain ? FString::Printf(TEXT("%d 分钟推演"), station.duration)
                           : tx(Notebook::instrument(selected)),
                      1198, 254, 17, pale, false, 1.0);
                label(FString::Printf(TEXT("首次  %02d:%02d"), history.firstMinute / 60,
                                      history.firstMinute % 60),
                      1198, 295, 18, Ivory, true, 1.0);
                const double col[] = {445.0, 576.0, 788.0, 932.0, 1101.0};
                const TCHAR* titles[] = {TEXT("时刻"), TEXT("风向与风速"), TEXT("气温"), TEXT("即时雨强"),
                                         TEXT("云量")};
                for (int i = 0; i < 5; ++i)
                    label(titles[i], col[i], 375, 17, muted, true);
                for (int j = 0; j < 2; ++j) {
                    const auto& note = j == 0 ? history.latest : history.previous;
                    const double y = 426.0 + 59.0 * j;
                    stroke(425, y - 29, 1225, y - 29, grid, 1.0, 0.62);
                    if (!note.valid()) {
                        label(TEXT("再来本站观测一次，就能对照两次记录。"), 445, y, 18, muted);
                        continue;
                    }
                    label(clockText(note.minute), col[0], y, 18, j ? muted : Ivory, true);
                    label(FString::Printf(TEXT("%s风  %s"), *tx(Notebook::direction(note.direction)),
                                          *windSpeed(note.speed10)),
                          col[1], y, 17, wind ? accent : pale, false, 0.0, 197.0);
                    label(number(note.air10, true), col[2], y, 18, !wind && !rain ? accent : pale);
                    label(rainRate(note.rain100), col[3], y, 17, rain ? accent : pale, false, 0.0, 150.0);
                    label(FString::Printf(TEXT("%d / 8"), note.cloud8), col[4], y, 17, pale);
                }
                label(TEXT("上行为最近一笔，下行为前一笔。其他项目由现场模拟附记。"), 426, 552, 17, pale, false,
                      0.0, 794.0);
            } else {
                slab(423, 226, 804, 339, board);
                icon(type, 825, 308, 2.15, accent);
                label(TEXT("还没在这里留下读数"), 825, 392, 26, Ivory, true, 0.5);
                label(tx(station.landmark), 825, 451, 20, pale, false, 0.5, 720.0);
                label(TEXT("步行到现场，按 O 打开笔记并开始观测。"), 825, 495, 18, pale, false, 0.5);
            }
        }
        if (ui.here(ctx))
            control(nl::ui::StartReading, 424, 592, 378, 56, TEXT("开始观测     Enter"), true);
        else
            control(nl::ui::TrackStation, 424, 592, 378, 56, TEXT("追踪并出发     Enter"), true);
        if (field.tracked() >= 0)
            control(nl::ui::UntrackStation, 818, 592, 185, 56, TEXT("暂停追踪"));
        if (notes)
            control(nl::ui::ObservationBack, 1018, 592, 209, 56, TEXT("返回路线    Esc"));
        else
            control(nl::ui::NextStation, 1018, 592, 209, 56, TEXT("切换下一站"));
        stroke(423, 676, 1227, 676, grid, 1.0);
        if (issue)
            label(M->Toast, 424, 719, 18, Amber, true, 0.0, 799.0);
        else if (unavailable)
            label(TEXT("请步行到站点附近，落地后再试。"), 424, 719, 18, Amber, true, 0.0, 799.0);
        else {
            label(TEXT("室外按 O 查看。靠近站点后可操作仪器。"), 424, 719, 17, pale);
            label(TEXT("左右键    切换站点"), 1226, 719, 17, Ice, true, 1.0);
        }
        return;
    }
    slab(30, 103, 581, 556, under);
    label(wind   ? TEXT("八方风向盘")
          : rain ? TEXT("雨量筒  /  推演")
                 : TEXT("百叶箱  /  读温度"),
          53, 133, 19, accent, true);
    label(FString::Printf(TEXT("已锁定  %s"), *clockText(reading.minute)), 586, 133, 17, pale, true, 1.0);
    if (wind) {
        const double cx = 320.0, cy = 387.0;
        for (double r : {69.0, 121.0, 154.0})
            arc(cx, cy, r, r, grid, 1.3);
        for (int j = 0; j < 32; ++j) {
            const auto d = nl::front(nl::tau * j / 32.0);
            if (j % 4 == 0)
                stroke(cx, cy, cx + d.x * 140.0, cy + d.z * 140.0, grid, 1.0, 0.49);
            const double inner = j % 4 == 0 ? 139.0 : 147.0;
            stroke(cx + d.x * inner, cy + d.z * inner, cx + d.x * 154.0, cy + d.z * 154.0,
                   j % 4 == 0 ? pale : muted, j % 4 == 0 ? 2.5 : 1.0, 0.87);
        }
        const auto tail = nl::front(nl::tau * (reading.direction + 4) / 8.0);
        const auto across = tail.cw();
        auto braid = [&](double along, double side, double end, double aim, uint32 color, double thickness) {
            const auto a = tail * along + across * side, b = tail * end + across * aim;
            stroke(cx + a.x, cy + a.z, cx + b.x, cy + b.z, color, thickness);
        };
        // Air moves along the cloth from its anchor toward the split end.
        for (double y : {-1.0, 1.0}) {
            braid(1.0, y * 7.0, 43.0, y * 9.0 - 6.0, flag, 4.0);
            braid(43.0, y * 9.0 - 6.0, 85.0, y * 9.0 + 4.0, flag, 4.0);
            braid(85.0, y * 9.0 + 4.0, 124.0, y * 12.0 - 3.0, flag, 4.0);
            braid(124.0, y * 12.0 - 3.0, 108.0, -1.0, flag, 3.0);
        }
        braid(1.0, -9.0, 1.0, 9.0, flag, 4.0);
        braid(43.0, -14.0, 43.0, 2.0, flag, 2.0);
        braid(85.0, -5.0, 85.0, 13.0, flag, 2.0);
        if (ui.dial() >= 0) {
            const auto chosen = nl::front(nl::tau * ui.dial() / 8.0);
            const auto side = chosen.cw();
            auto needle = [&](double a, double b, double d, double e) {
                const auto p = chosen * a + side * b, q = chosen * d + side * e;
                stroke(cx + p.x, cy + p.z, cx + q.x, cy + q.z, pointer, 3.8);
            };
            needle(0, 0, 136, 0);
            needle(136, 0, 122, -8);
            needle(136, 0, 122, 8);
        }
        slab(cx - 5, cy - 5, 10, 10, Ivory);
        for (int i = 0; i < 8; ++i) {
            const auto d = nl::front(nl::tau * i / 8.0);
            const double x = cx + 222.0 * d.x, y = cy + 199.0 * d.z;
            const bool chosen = ui.dial() == i;
            const bool over = measuring && hit(nl::ui::FirstDirection + i, x - 42.0, y - 21.0, 84.0, 42.0);
            slab(x - 42.0, y - 21.0, 84.0, 42.0, over ? Ivory : chosen ? pointer : panel);
            label(tx(Notebook::direction(i)), x, y, 18, over || chosen ? Ink : Ivory, true, 0.5);
        }
        slab(116, 629, 22, 4, flag);
        label(TEXT("飘带尾端"), 151, 631, 16, flag, true);
        slab(337, 629, 22, 4, pointer);
        label(TEXT("你标出的来向"), 372, 631, 16, pointer, true);
    } else {
        const double low = 559.0, high = 195.0, height = low - high;
        const int bottom = ui.lower(), count = ui.upper() - bottom;
        const double unit = height / count;
        auto at = [&](int n) {
            return low - unit * (n - bottom);
        };
        const double level = at(ui.displayValue()), index = at(ui.dial());
        const double tube = rain ? 154.0 : 63.0, right = 358.0, x = right - tube;
        // A hundredth of a mm/h is retained in the notebook. The dial
        // deliberately reads one decimal place for both instruments.
        slab(x, high - 13.0, tube, height + 26.0, panel);
        slab(x + 6.0, level, tube - 12.0, low - level, rain ? water : thermal, 0.68);
        slab(x + 4.0, level - 1.5, tube - 8.0, 3.0, accent);
        stroke(x, high - 13, x, low + 13, pale, 2.0);
        stroke(right, high - 13, right, low + 13, pale, 2.0);
        stroke(x, low + 13, right, low + 13, pale, 2.0);
        if (rain) {
            stroke(x - 17, high - 26, x, high - 13, pale, 2.0);
            stroke(right + 17, high - 26, right, high - 13, pale, 2.0);
            icon(type, 124, 313, 2.07, water);
            label(TEXT("当前雨强"), 124, 382, 16, pale, false, 0.5);
            label(rainRate(reading.rain100), 124, 424, 18, water, true, 0.5, 141.0);
            label(ui.duration() ? FString::Printf(TEXT("%d 分钟"), ui.duration()) : FString(TEXT("未选时长")),
                  124, 470, 17, pale, false, 0.5);
            if (!ui.duration())
                label(TEXT("待推演"), x + tube * 0.5, 367, 20, pale, false, 0.5);
        } else {
            arc((x + right) * 0.5, high - 13.0, tube * 0.5, 13.0, pale, 2.0, -0.25, 0.25);
            for (int j = 0; j < 7; ++j) {
                const double y = 303.0 + j * 17.0;
                stroke(92, y, 215, y, muted, 2.2);
                stroke(92, y, 101, y + 7.0, pale, 2.0);
                stroke(101, y + 7.0, 224, y + 7.0, grid, 2.0);
            }
            stroke(83, 282, 228, 282, pale, 3.0);
            stroke(92, 282, 92, 420, pale, 2.0);
            stroke(224, 282, 224, 420, pale, 2.0);
            stroke(92, 420, 224, 420, pale, 2.0);
            stroke(105, 420, 105, 456, pale, 2.0);
            stroke(211, 420, 211, 456, pale, 2.0);
            stroke(87, 456, 229, 456, grid, 2.0);
            label(TEXT("百叶箱"), 158, 492, 18, pale, true, 0.5);
        }
        for (int j = 0; j <= count; ++j) {
            const bool major = j % (rain ? 10 : 5) == 0;
            const double y = at(bottom + j);
            stroke(right + 7.0, y,
                   right + (major        ? 43.0
                            : j % 5 == 0 ? 32.0
                                         : 22.0),
                   y, major ? Ivory : muted, major ? 2.2 : 1.1);
            if (major)
                label(FString::Printf(TEXT("%.1f"), (bottom + j) * 0.1), 419, y, 17, Ivory, true);
        }
        label(rain ? TEXT("mm") : TEXT("°C"), 515, high, 17, muted, true);
        stroke(x - 17.0, index, right + 42.0, index, pointer, 2.5);
        stroke(x - 17.0, index, x - 30.0, index - 8.0, pointer, 2.5);
        stroke(x - 17.0, index, x - 30.0, index + 8.0, pointer, 2.5);
        slab(71, 621, 22, 4, accent);
        label(TEXT("液面"), 106, 623, 16, accent, true);
        slab(218, 621, 22, 4, pointer);
        label(TEXT("游标"), 253, 623, 16, pointer, true);
        label(rain ? TEXT("每小格 0.1 mm") : TEXT("每小格 0.1 °C"), 582, 623, 17, pale, false, 1.0);
    }

    stroke(30, 686, 1227, 686, grid, 1.0);
    if (issue)
        label(M->Toast, 32, 723, 18, Amber, true, 0.0, 1191.0);
    else if (unavailable)
        label(TEXT("现场位置或天气已改变。请回到观测点，站稳后重新开始。"), 32, 723, 18, Amber, true);
    else {
        label(ui.lesson(ctx) ? TEXT("课堂回想") : TEXT("相关课堂"), 32, 723, 17,
              ui.lesson(ctx) ? fieldGreen : muted, true);
        label(tx(station.lessonName), 136, 723, 17, Ice, false, 0.0, 296.0);
        label(tx(station.aside), 1226, 723, 17, pale, false, 1.0, 766.0);
    }
    if (receipt) {
        const auto* status = ui.duplicate()     ? TEXT("这笔读数刚刚记过")
                             : ui.openedAll()   ? TEXT("六站巡测完成")
                             : ui.openedRoute() ? TEXT("本线三站完成")
                                                : TEXT("已记入气象笔记");
        receiptBadge(663, 136, fieldGreen);
        label(status, 693, 136, 26, Ivory, true, 0.0, 523.0);
        slab(646, 184, 580, 123, board);
        label(tx(station.sketch), 672, 216, 18, pale);
        label(value(reading), 672, 266, 31, accent, true, 0.0, 394.0);
        label(clockText(reading.minute), 1202, 266, 19, Ice, true, 1.0);
        if (rain)
            label(
                FString::Printf(TEXT("以 %s 保持 %d 分钟推演。"), *rainRate(reading.rain100), station.duration),
                648, 345, 19, pale, false, 0.0, 568.0);
        else if (wind)
            label(FString::Printf(TEXT("飘带指向%s，风从%s边来。"),
                                  *tx(Notebook::direction((reading.direction + 4) % 8)),
                                  *tx(Notebook::direction(reading.direction))),
                  648, 345, 19, pale, false, 0.0, 568.0);
        else
            label(TEXT("百叶箱中的模拟气温，读到小数点后一位。"), 648, 345, 19, pale);
        label(ui.duplicate() ? TEXT("同一分钟、读数相同，保留原记录。")
              : roam         ? TEXT("本次漫游中可回看。")
                             : TEXT("本子里保留本站最近两笔，随时能翻看。"),
              648, 392, 18, pale, false, 0.0, 572.0);
        stroke(648, 429, 1225, 429, grid, 1.0);
        label(tx(field.title()), 648, 470, 22, fieldGreen, true);
        label(FString::Printf(TEXT("已到访  %d / 6 站"), field.completed()), 1225, 470, 18, Ivory, true, 1.0);
        const int next = field.next(selected);
        if (next >= 0) {
            label(tx(Notebook::site(next).name), 648, 528, 19, pale, false, 0.0, 334.0);
            label(TEXT("本线下一站"), 1225, 528, 17, muted, false, 1.0);
            control(nl::ui::TrackNextStation, 647, 568, 577, 48, TEXT("追踪下一站    Enter"), true);
            control(nl::ui::ShowNotes, 647, 626, 283, 44, TEXT("查看观测记录"));
        } else {
            label(ui.openedAll() ? TEXT("风写在跑道边，雨夹在书里。两苑的天，都在这一本。")
                                 : TEXT("这条路线已完成，可以改天再来比较读数。"),
                  648, 527, 19, pale, false, 0.0, 573.0);
            control(nl::ui::ShowNotes, 647, 568, 577, 48, TEXT("查看观测记录    Enter"), true);
            control(nl::ui::ShowRoute, 647, 626, 283, 44, TEXT("查看其他站点"));
        }
        control(nl::ui::StartReading, 942, 626, 282, 44, TEXT("再测一次"));
        return;
    }
    label(wind   ? TEXT("风从哪边来？")
          : rain ? TEXT("给雨量筒定个时段")
                 : TEXT("把游标移到液面"),
          647, 130, 27, Ivory, true);
    label(wind   ? TEXT("点选风的来向，盘面上北下南。")
          : rain ? FString::Printf(TEXT("假设当前雨强不变，推演 %d 分钟的水深。"), station.duration)
                 : FString(TEXT("用加减键移动游标，每小格代表 0.1 °C。")),
          648, 176, 19, pale, false, 0.0, 571.0);
    slab(647, 211, 578, 89, board);
    label(wind ? TEXT("你的来向") : TEXT("你的读数"), 668, 255, 18, pale);
    label(wind ? tx(Notebook::direction(ui.dial())) : number(ui.dial(), !rain), 1202, 253, 29, pointer, true,
          1.0, 365.0);
    if (rain) {
        control(nl::ui::FiveMinutes, 647, 313, 283, 44, TEXT("5 分钟"), ui.duration() == 5);
        control(nl::ui::TenMinutes, 942, 313, 282, 44, TEXT("10 分钟"), ui.duration() == 10);
    } else if (wind) {
        label(TEXT("风速"), 647, 334, 18, muted);
        label(windSpeed(reading.speed10), 1225, 334, 19, accent, true, 1.0);
    } else {
        label(TEXT("左右键微调   /   上下键大步调整"), 647, 334, 17, muted);
    }
    if (wind) {
        control(nl::ui::DialDown, 647, 371, 283, 46, TEXT("逆时针一格"));
        control(nl::ui::DialUp, 942, 371, 282, 46, TEXT("顺时针一格"));
    } else {
        control(nl::ui::CoarseDown, 647, 371, 138, 46, rain ? TEXT("− 1.0") : TEXT("− 0.5"));
        control(nl::ui::DialDown, 794, 371, 138, 46, TEXT("− 0.1"));
        control(nl::ui::DialUp, 941, 371, 138, 46, TEXT("+ 0.1"));
        control(nl::ui::CoarseUp, 1088, 371, 137, 46, rain ? TEXT("+ 1.0") : TEXT("+ 0.5"));
    }
    const auto feedback = ui.feedback();
    FString message;
    switch (feedback) {
        case Feedback::ChooseWind:
            message = TEXT("先在盘面上选一个来向。");
            break;
        case Feedback::Reverse:
            message = TEXT("你选的是飘带尾端。试试正对面。");
            break;
        case Feedback::WrongWind:
            message = TEXT("还差一点。沿着飘带向中心看，再往前。");
            break;
        case Feedback::High:
            message = TEXT("游标偏高了。往下调一点。");
            break;
        case Feedback::Low:
            message = TEXT("游标偏低了。往上调一点。");
            break;
        case Feedback::Span:
            message = FString::Printf(TEXT("这次需要推演 %d 分钟，请先选择时段。"), station.duration);
            break;
        case Feedback::Aligned:
            message = TEXT("已对齐。检查后按 Enter 记入笔记。");
            break;
        case Feedback::OffSite:
        case Feedback::Unavailable:
            message = TEXT("离开现场后不能记录。");
            break;
        case Feedback::Clear:
            message = wind   ? TEXT("橙色飘带指向风吹去的一侧。")
                      : rain ? ui.duration() == 0     ? TEXT("选时段后，左侧量筒会显示推演水深。")
                               : reading.rain100 == 0 ? TEXT("没有雨，零也是有效记录。")
                                                      : TEXT("将青色游标与蓝色水面对齐。")
                             : TEXT("观察橙色液面的上缘。");
            break;
    }
    label(message, 648, 457, 19,
          feedback == Feedback::Clear     ? pale
          : feedback == Feedback::Aligned ? fieldGreen
                                          : Amber,
          true, 0.0, 570.0);
    if (ui.hints())
        label(wind   ? TEXT("从飘带尾端穿过圆心，对面就是来向。")
              : rain ? TEXT("推演水深 = 雨强 × 分钟数 ÷ 60。")
                     : TEXT("相邻数字差 0.5 °C，中间有五小格。"),
              648, 503, 18, Ice, false, 0.0, 571.0);
    else if (ui.attempts() >= 2)
        label(TEXT("想先看示范，可以用「辅助对齐」。"), 648, 503, 18, Ice);
    else
        label(TEXT("本次采样已固定，可以慢慢看。"), 648, 503, 18, muted);
    control(nl::ui::ToggleReadingHint, 647, 541, 183, 47, ui.hints() ? TEXT("收起提示") : TEXT("操作提示"));
    control(nl::ui::RestartReading, 841, 541, 183, 47, TEXT("重新采样"));
    if (ui.attempts() >= 2)
        control(nl::ui::AlignDial, 1035, 541, 190, 47, TEXT("辅助对齐"));
    control(nl::ui::SubmitReading, 647, 606, 578, 54, TEXT("核对并记录    Enter"), true);
    return;
}
