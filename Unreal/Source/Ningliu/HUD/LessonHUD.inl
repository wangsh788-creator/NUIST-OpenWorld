if (page == ENLPage::Lesson) {
    using LessonState = nl::LessonView;
    using Symbol = nl::LessonIcon;
    const auto& lessonUI = M->WeatherClass;
    const double left = C - 630.0, top = Y - 380.0;
    constexpr uint32 sheet = 0x092130, board = 0x103547, slate = 0x193f50, teal = 0x59dac1, faint = 0x91adba,
                     coral = 0xffaa88, paper = 0xf4f0df;
    auto slab = [&](double x, double y, double w, double h, uint32 col, double opacity = 1.0) {
        rect(left + x, top + y, w, h, col, opacity);
    };
    auto stroke = [&](double x, double y, double u, double v, uint32 col, double pen = 1.0,
                      double opacity = 1.0) {
        line(left + x, top + y, left + u, top + v, col, pen, opacity);
    };
    auto label = [&](const FString& text, double x, double y, double size, uint32 col = Ivory,
                     bool heavy = false, double align = 0.0, double maxWidth = 0.0) {
        word(text, left + x, top + y, size, col, heavy, align, 1.0, false, maxWidth);
    };
    auto hit = [&](int code, double x, double y, double w, double h) {
        return zone(code, left + x, top + y, w, h);
    };
    auto textOf = [](const char* utf8) {
        return FString(UTF8_TO_TCHAR(utf8));
    };
    auto ring = [&](double x, double y, double rx, double ry, uint32 col, double pen = 1.5,
                    double opacity = 1.0, double fraction = 1.0) {
        const int steps = rx > 40.0 ? 48 : rx > 13.0 ? 32 : 16;
        double u = x, v = y - ry;
        for (int i = 1; i <= steps; ++i) {
            const double a = nl::tau * fraction * i / steps;
            const double ex = x + std::sin(a) * rx, ey = y - std::cos(a) * ry;
            const double join = pen >= 3.0 ? 0.14 : 0.04;
            stroke(u - (ex - u) * join, v - (ey - v) * join, ex + (ex - u) * join, ey + (ey - v) * join, col,
                   pen, opacity);
            u = ex;
            v = ey;
        }
    };
    auto control = [&](int code, double x, double y, double w, double h, const TCHAR* name, const TCHAR* key,
                       bool primary = false) {
        const bool hover = hit(code, x, y, w, h);
        const uint32 fg = hover || primary ? Ink : Ivory;
        slab(x, y, w, h, hover ? Ivory : primary ? Sun : slate);
        label(name, x + 18, y + h * 0.5, 19, fg, true, 0.0, w - 86.0);
        label(key, x + w - 16, y + h * 0.5, 16, hover || primary ? Ink : Ice, true, 1.0, 52.0);
    };
    rect(0, 0, W, H, BlueBlack, 0.68);
    slab(6, 10, 1260, 760, 0x010c13, 0.45);
    slab(0, 0, 1260, 760, sheet, 0.99);
    slab(0, 0, 1260, 3, Ice, 0.84);
    // A sunrise above two ruled lines is shared by the exercise and summary.
    for (int i = 0; i < 5; ++i) {
        const double a = (i - 2) * nl::tau / 12.0;
        stroke(57 + std::sin(a) * 15.0, 43 - std::cos(a) * 15.0, 57 + std::sin(a) * 20.0,
               43 - std::cos(a) * 20.0, Sun, 2.4);
    }
    ring(57, 43, 10.0, 10.0, Sun, 3.0);
    slab(40, 43, 34, 13, sheet);
    slab(39, 43, 36, 2.5, Ice);
    slab(45, 50, 24, 2.0, Ice);
    label(M->School.changwang() ? TEXT("数据绘图课")
          : M->School.oufang()  ? TEXT("光学演示课")
                                : TEXT("校园天气观察课"),
          88, 39, 22, Ivory, true);
    stroke(268, 27, 268, 51, Pale, 1.0, 0.35);
    if (lessonUI.active())
        label(M->SchoolName(), 290, 39, 20, Ice, true, 0.0, 180.0);
    label(lessonUI.practice() ? TEXT("漫游练习    ·    不计入旅程") : TEXT("课堂示意    ·    旅程记录"), 1021,
          39, 17, lessonUI.practice() ? Amber : Pale, false, 1.0, 370.0);
    control(nl::ui::LeaveLesson, 1044, 17, 176, 44, TEXT("返回座位"), TEXT("Esc"));
    stroke(40, 76, 1220, 76, Pale, 1.0, 0.23);
    if (!lessonUI.active()) {
        label(TEXT("请先入座，再打开观察课。"), 630, 362, 28, Ivory, true, 0.5);
        return;
    }
    const auto& lesson = lessonUI.lesson();
    const auto& result = lessonUI.progress();
    const auto state = lessonUI.view();
    const bool summary = state == LessonState::Summary, review = state == LessonState::Review;
    const bool asking = state == LessonState::Question;
    const int questionId = lessonUI.index();
    stroke(40, 678, 1220, 678, Pale, 1.0, 0.24);
    // Keep save failures visible in the footer, away from the observations.
    const bool notice = M->ToastTime > 0.0 && !M->Toast.IsEmpty();
    if (notice)
        label(M->Toast, 40, 719, 19, Amber, true, 0.0, summary ? 664.0 : 904.0);
    if (summary) {
        label(textOf(lesson.title), 40, 120, 35, Ivory, true, 0.0, 580.0);
        label(TEXT("本轮小结"), 1220, 120, 20, Ice, true, 1.0);
        slab(40, 164, 1180, 159, board);
        slab(40, 164, 5, 159, teal);
        const double portion = double(lessonUI.hits()) / 3.0;
        ring(127, 244, 57, 57, slate, 9.0);
        if (portion > 0.0)
            ring(127, 244, 57, 57, Sun, 8.0, 1.0, portion);
        label(FString::FromInt(lessonUI.score()), 127, 235, 40, Ivory, true, 0.5, 88.0);
        label(TEXT("本轮得分"), 127, 272, 15, Pale, false, 0.5);
        label(FString::Printf(TEXT("答对 %d / 3 题"), lessonUI.hits()), 212, 215, 24, Ivory, true, 0.0, 188.0);
        label(FString::Printf(TEXT("最高 %d 分"), result.best), 212, 253, 19, Amber, true);
        label(FString::Printf(TEXT("已完成 %d 轮"), result.runs), 212, 282, 17, Pale, false, 0.0, 171.0);
        stroke(399, 187, 399, 300, Pale, 1.0, 0.27);
        label(TEXT("课堂笔记"), 430, 205, 19, Ice, true);
        label(textOf(lesson.takeaway), 430, 253, 21, Ivory, false, 0.0, 757.0);
        label(TEXT("逐题回看"), 40, 362, 22, Ivory, true);
        label(TEXT("你的选择"), 388, 362, 17, Pale, true);
        label(TEXT("参考答案"), 744, 362, 17, Pale, true);
        for (int i = 0; i < 3; ++i) {
            const auto& row = lesson.questions[i];
            const int chosen = result.lastChoice(i);
            const bool ok = chosen == row.correct;
            const double y = 389.0 + i * 87.0;
            const bool hover = hit(nl::ui::FirstReview + i, 40, y, 1180, 76);
            const uint32 ink = hover ? Ink : Ivory;
            slab(40, y, 1180, 76, hover ? paper : board);
            slab(40, y, 4, 76, ok ? teal : coral);
            slab(61, y + 18, 40, 40, hover ? Ink : slate);
            label(FString::FromInt(i + 1), 81, y + 38, 20, Ivory, true, 0.5);
            label(textOf(row.title), 126, y + 38, 22, ink, true, 0.0, 239.0);
            if (chosen >= 0 && chosen < 3)
                label(textOf(row.choices[chosen].text), 388, y + 38, 21,
                      hover ? Ink
                      : ok  ? Ivory
                            : coral,
                      true, 0.0, 317.0);
            label(textOf(row.choices[row.correct].text), 744, y + 38, 21, ink, true, 0.0, 301.0);
            label(ok ? TEXT("答对") : TEXT("再看看"), 1127, y + 38, 17,
                  hover ? Ink
                  : ok  ? Ice
                        : coral,
                  true, 1.0);
            arrow(left + 1178, top + y + 38, false, hover ? Ink : Ice, 23.0, 2.0);
        }
        if (!notice)
            label(TEXT("点击题目或按 1 / 2 / 3，回看当时的选择和演示。"), 40, 719, 18, Pale, false, 0.0, 664.0);
        control(nl::ui::RetryLesson, 729, 694, 216, 50, TEXT("再学一轮"), TEXT("R"));
        control(nl::ui::ReplayLesson, 963, 694, 257, 50, TEXT("从头回看"), TEXT("Enter"), true);
        return;
    }
    const auto& question = lessonUI.question();
    label(textOf(lesson.title), 40, 118, 34, Ivory, true, 0.0, 345.0);
    stroke(408, 103, 408, 134, Pale, 1.5, 0.29);
    label(textOf(question.title), 431, 118, 24, Ice, true, 0.0, 350.0);
    label(review ? TEXT("回看") : TEXT("观察"), 955, 118, 17, review ? Amber : Pale, true, 1.0);
    for (int i = 0; i < 3; ++i) {
        const double x = 981.0 + i * 82.0;
        const bool active = questionId == i;
        const bool hover = review && hit(nl::ui::FirstReview + i, x, 97, 74, 42);
        const bool done = review ? result.lastChoice(i) == lesson.questions[i].correct
                                 : i < questionId || (!asking && i == questionId);
        const uint32 accent = review && !done ? coral : Ice;
        slab(x, 97, 74, 42, hover ? paper : active ? Sun : board);
        if (!active && !hover && (review || done))
            slab(x, 136, 74, 3, accent);
        label(FString::Printf(TEXT("0%d"), i + 1), x + 37, 118, 19,
              active || hover ? Ink
              : done          ? Ice
                              : Pale,
              true, 0.5);
    }
    label(textOf(question.scene), 40, 163, 21, Pale, false, 0.0, 1180.0);

    // A plot can cross the three observation columns. Other diagrams are
    // drawn locally, with a plain-language label and the original units.
    const bool dataChart = question.cards[0].icon == Symbol::Chart;
    const bool optics = question.cards[0].icon == Symbol::Ray;
    const bool plot = question.cards[0].icon == Symbol::Trace && questionId != 2;
    const bool gap = question.cards[1].icon == Symbol::Missing;
    if (plot) {
        slab(40, 194, 1180, 202, board);
        for (int j = 0; j < 4; ++j)
            stroke(82, 246 + j * 20.0, 1178, 246 + j * 20.0, Pale, 1.0, 0.14);
        for (int j = 0; j < 3; ++j)
            stroke(230 + 400 * j, 238, 230 + 400 * j, 314, Pale, 1.0, 0.28);
        const auto traceY = [&](int i) {
            return 315.0 - question.cards[i].level * 0.78;
        };
        if (gap) {
            if (!asking) {
                for (int j = 0; j < 40; ++j) {
                    const double dy = (traceY(2) - traceY(0)) / 40.0;
                    stroke(230 + j * 20.0, traceY(0) + j * dy, 242 + j * 20.0, traceY(0) + (j + 0.6) * dy,
                           Amber, 2.6);
                }
            }
        } else
            for (int j = 0; j < 2; ++j)
                stroke(230 + 400 * j, traceY(j), 630 + 400 * j, traceY(j + 1), teal, 3.5);
    }
    auto thermometer = [&](double x, double y, double fraction, uint32 tint) {
        slab(x - 7.0, y - 33.0, 14, 60, Pale);
        slab(x - 4.0, y - 30.0, 8, 56, Ink);
        slab(x - 4.0, y + 21.0 - fraction * 49.0, 8, fraction * 49.0 + 6, tint);
        for (int row = -10; row <= 10; ++row) {
            const double radius = std::sqrt(111.0 - row * row);
            slab(x - radius, y + 27.0 + row, radius * 2.0, 1.0, tint);
        }
        for (int k = 0; k < 6; ++k)
            stroke(x + 11.0, y - 28.0 + k * 9.5, x + (k % 2 ? 18.0 : 24.0), y - 28.0 + k * 9.5, Pale, 1.5,
                   0.74);
    };
    if (dataChart) {
#include "ChartHUD.inl"
    } else if (optics) {
#include "OpticsHUD.inl"
    } else
        for (int i = 0; i < 3; ++i) {
            const auto& observation = question.cards[i];
            const double x = 40.0 + i * 400.0, mx = x + 190.0, my = 276.0;
            const int level = observation.level;
            const double fill = level * 0.01;
            const auto symbol = observation.icon;
            if (!plot)
                slab(x, 194, 380, 202, board);
            label(textOf(observation.label), mx, 216, 18, Ice, true, 0.5, 346.0);
            if (symbol == Symbol::Wind) {
                ring(mx, my, 28, 28, faint, 1.5, 0.64);
                for (int k = 0; k < 8; ++k) {
                    const double a = k * nl::tau / 8.0;
                    stroke(mx + 24.0 * std::sin(a), my - 24.0 * std::cos(a), mx + 28.0 * std::sin(a),
                           my - 28.0 * std::cos(a), Pale, 1.5);
                }
                label(TEXT("西"), mx - 44, my, 15, Pale, true, 0.5);
                label(TEXT("东"), mx + 44, my, 15, Pale, true, 0.5);
                label(TEXT("北"), mx, my - 39, 15, Pale, true, 0.5);
                label(TEXT("南"), mx, my + 39, 15, Pale, true, 0.5);
                const double a = nl::tau * observation.mark / 360.0;
                const double dx = std::sin(a), dy = -std::cos(a);
                const double reach = 11.0 + 13.0 * fill;
                const double tx = mx + reach * dx, ty = my + reach * dy;
                stroke(mx - 18.0 * dx, my - 18.0 * dy, tx, ty, Sun, 4.0);
                for (double side : {-1.0, 1.0})
                    stroke(tx, ty, tx - 10.0 * dx + side * 7.0 * dy, ty - 10.0 * dy - side * 7.0 * dx, Sun,
                           3.5);
                // The ribbon beside each compass always points downwind.
                const double mast = mx - 106.0;
                stroke(mast, my + 30, mast, my - 29, Pale, 2.5);
                stroke(mast - 9, my + 30, mast + 9, my + 30, Pale, 2.0);
                const double ribbon = 12.0 + 25.0 * fill;
                for (int k = 0; k < 6; ++k) {
                    const double u = k / 6.0, v = (k + 1) / 6.0;
                    const double curve = (1.0 - fill) * 7.0;
                    const double from = std::sin(nl::tau * u) * curve, to = std::sin(nl::tau * v) * curve;
                    stroke(mast + u * ribbon * dx - dy * from, my - 12.0 + u * ribbon * dy + dx * from,
                           mast + v * ribbon * dx - dy * to, my - 12.0 + v * ribbon * dy + dx * to, Sun, 5.0);
                }
            } else if (symbol == Symbol::Shelter) {
                if (i == 0) {
                    // A louvered shelter with a roof and airflow through the slats.
                    for (double side : {-1.0, 1.0}) {
                        stroke(mx, my - 34, mx + 53 * side, my - 20, Ivory, 3.0);
                        stroke(mx + 39 * side, my - 19, mx + 39 * side, my + 32, Ivory, 3.0);
                    }
                    for (int j = 0; j < 5; ++j)
                        slab(mx - 35, my - 17 + j * 8.0, 70, 4, Ice);
                    stroke(mx - 46, my + 21, mx + 46, my + 21, Ivory, 3.0);
                    arrow(left + mx - 74, top + my, false, Sky, 34.0, 2.0);
                    arrow(left + mx + 74, top + my, false, Sky, 34.0, 2.0);
                } else {
                    slab(mx - 25, my - 15, 50, 46, Sky, 0.18);
                    for (double side : {-1.0, 1.0}) {
                        stroke(mx + 25 * side, my + 31, mx + 25 * side, my - 15, Ice, 2.0);
                        stroke(mx + 25 * side, my - 15, mx + 13 * side, my - 23, Ice, 2.0);
                        stroke(mx + 13 * side, my - 23, mx + 13 * side, my - 28, Ice, 2.0);
                    }
                    slab(mx - 17, my - 34, 34, 7, Amber);
                    slab(mx - 26, my + 30, 52, 2, Ice);
                    slab(mx - 2, my - 16, 4, 33, coral);
                    slab(mx - 5, my + 13, 10, 9, coral);
                }
            } else if (symbol == Symbol::Thermometer) {
                if (questionId == 2) {
                    // Paired readings follow the text in probe order, including
                    // the swap. Keep the temperature scale identical across cards.
                    const char* digits = observation.value;
                    for (int probe = 0; probe < 2; ++probe) {
                        while (*digits && (*digits < '0' || *digits > '9'))
                            ++digits;
                        int degrees = 0;
                        while (*digits >= '0' && *digits <= '9')
                            degrees = degrees * 10 + (*digits++ - '0');
                        const double bx = mx + (probe ? 44.0 : -44.0);
                        thermometer(bx, my, nl::clamp((degrees - 24.0) / 10.0, 0.0, 1.0), probe ? Ice : Sun);
                        label(probe ? TEXT("乙") : TEXT("甲"), bx - 26, my, 16, Pale, true, 0.5);
                    }
                } else {
                    thermometer(mx - 11, my, fill, level > 70 ? Sun : Ice);
                    if (level > 70) {
                        ring(mx + 62, my - 9, 12.0, 12.0, Sun, 3.0);
                        for (int j = 0; j < 8; ++j) {
                            const double a = j * nl::tau / 8.0, dx = std::sin(a), dy = std::cos(a);
                            stroke(mx + 62 + dx * 18, my - 9 + dy * 18, mx + 62 + dx * 25, my - 9 + dy * 25,
                                   Sun, 2.2);
                        }
                    }
                }
            } else if (symbol == Symbol::Pressure) {
                for (int j = 0; j < 3; ++j)
                    ring(mx, my, 95 - j * 27.0, 35 - j * 11.0, i == j ? Sun : Sky, i == j ? 3.0 : 1.5,
                         i == j ? 1.0 : 0.52);
                slab(mx - 2, my - 2, 4, 4, Pale);
            } else if (symbol == Symbol::Distance) {
                const double start = mx - 128.0, end = start + 256.0 * fill;
                stroke(start, my + 19, mx + 128.0, my + 19, faint, 1.7);
                for (int j = 0; j <= 16; ++j)
                    stroke(start + j * 16.0, my + 19, start + j * 16.0, my + (j % 2 ? 27 : 33), faint, 1.5,
                           0.75);
                for (double edge : {start, end})
                    stroke(edge, my - 25, edge, my + 12, Ice, 2.4);
                stroke(start, my - 6, end, my - 6, Sun, 3.0);
                for (double side : {-1.0, 1.0}) {
                    stroke(start, my - 6, start + 9.0, my - 6 + side * 5.0, Sun, 2.0);
                    stroke(end, my - 6, end - 9.0, my - 6 + side * 5.0, Sun, 2.0);
                }
            } else if (symbol == Symbol::Trace) {
                if (plot) {
                    const double cy = 315.0 - level * 0.78;
                    ring(mx, cy, 9.0, 9.0, Ink, 5.0);
                    ring(mx, cy, 7.0, 7.0, teal, 4.0);
                    slab(mx - 4.0, cy - 4.0, 8.0, 8.0, Ivory);
                } else {
                    for (int j = 0; j < 5; ++j)
                        stroke(mx - 93, my + 30 - j * 15.0, mx + 93, my + 30 - j * 15.0, faint, 1.0, 0.28);
                    slab(mx - 32, my + 30.0 - 62.0 * fill, 64, 62.0 * fill, Ice, 0.69);
                    slab(mx - 32, my + 27.0 - 62.0 * fill, 64, 3.0, Sun);
                }
            } else if (symbol == Symbol::Missing) {
                const double cy = 315.0 - (question.cards[0].level + question.cards[2].level) * 0.39;
                slab(mx - 20, cy - 19, 40, 38, board);
                if (asking)
                    label(TEXT("?"), mx, cy, 31, Amber, true, 0.5);
                else
                    ring(mx, cy, 10.0, 10.0, Sun, 3.0);
            } else if (symbol == Symbol::Radar && questionId == 0) {
                for (int j = 1; j <= 3; ++j)
                    ring(mx, my, j * 12.0, j * 12.0, Ice, 1.5, 0.47);
                stroke(mx - 43, my, mx + 43, my, Ice, 1.0, 0.54);
                stroke(mx, my - 37, mx, my + 37, Ice, 1.0, 0.54);
                slab(mx - 2, my - 2, 4, 4, Ivory);
                const double echoX = mx - 36.0 * fill;
                ring(echoX, my, 9.0, 9.0, Sun, 5.0, 0.33);
                slab(echoX - 5, my - 5, 10, 10, Sun);
                label(TEXT("西"), mx - 67, my, 16, Pale, true, 0.5);
                label(TEXT("东"), mx + 67, my, 16, Pale, true, 0.5);
            } else if (symbol == Symbol::Radar) {
                // A dry rain gauge is distinct from the airborne radar sample.
                for (double side : {-1.0, 1.0}) {
                    stroke(mx + side * 24, my + 33, mx + side * 24, my - 17, Ice, 2.4);
                    stroke(mx + side * 24, my - 17, mx + side * 40, my - 31, Ice, 2.4);
                }
                stroke(mx - 40, my - 31, mx + 40, my - 31, Ice, 2.4);
                stroke(mx - 24, my + 33, mx + 24, my + 33, Ice, 2.4);
                for (int j = 0; j < 6; ++j)
                    stroke(mx - 24, my - 11 + j * 8.0, mx - (j % 2 ? 15 : 9), my - 11 + j * 8.0, Pale, 1.5);
            } else if (symbol == Symbol::Echo) {
                // Fixed-size return patches. Intensity is encoded independently
                // of the footprint, so a strong echo is never drawn as more rain.
                for (int r = -2; r <= 2; ++r)
                    for (int j = -5; j <= 5; ++j) {
                        const double f = 1.0 - std::abs(j) * 0.105 - std::abs(r) * 0.156;
                        if (f < 0.28)
                            continue;
                        const double brightness = fill * f;
                        const uint32 shade = brightness > 0.76   ? coral
                                             : brightness > 0.54 ? Amber
                                             : brightness > 0.33 ? teal
                                                                 : Sky;
                        slab(mx + j * 15 - 6.0, my + r * 14 - 6.0, 13, 12, shade, 0.29 + 0.71 * f);
                    }
            } else if (symbol == Symbol::Time) {
                ring(mx, my, 33, 33, Ice, 2.5);
                for (int j = 0; j < 12; ++j) {
                    const double a = nl::tau * j / 12.0;
                    stroke(mx + 26 * std::sin(a), my - 26 * std::cos(a), mx + 30 * std::sin(a),
                           my - 30 * std::cos(a), Pale, 1.5);
                }
                const double minutes = 44.0 / 60.0 * nl::tau, hours = (4.0 + 44.0 / 60.0) / 12.0 * nl::tau;
                stroke(mx, my, mx + 24 * std::sin(minutes), my - 24 * std::cos(minutes), Ivory, 2.0);
                stroke(mx, my, mx + 15 * std::sin(hours), my - 15 * std::cos(hours), Sun, 3.5);
            } else if (symbol == Symbol::Sky) {
                constexpr int windows[] = {0x03, 0x3c, 0xc0};
                for (int bit = 0; bit < 8; ++bit) {
                    const double bx = mx - 138.0 + bit * 35.0;
                    const bool visible = questionId != 2 || (windows[i] & (1 << bit));
                    const bool cloud = (observation.mark & (1 << bit)) != 0;
                    slab(bx, my - 28, 31, 38, !visible ? slate : cloud ? paper : 0x27658a);
                    if (cloud) {
                        slab(bx + 5, my - 13, 21, 3, 0x6a98aa);
                        slab(bx + 10, my - 18, 10, 3, 0x6a98aa);
                        slab(bx + 9, my - 6, 15, 2, 0x6a98aa);
                    } else if (!visible)
                        stroke(bx + 5, my + 4, bx + 26, my - 22, faint, 1.5, 0.55);
                    label(FString::FromInt(bit + 1), bx + 15.5, my + 25, 15, visible ? Pale : faint, true, 0.5);
                }
            }
            label(textOf(observation.value), mx, 341, 25, Ivory, true, 0.5, 354.0);
            label(textOf(observation.detail), mx, 374, 18, Pale, false, 0.5, 350.0);
        }
    label(textOf(question.prompt), 40, 433, 26, Ivory, true, 0.0, 1000.0);
    if (!asking)
        label(lessonUI.correct() ? TEXT("答对了") : TEXT("再看一眼"), 1220, 433, 20,
              lessonUI.correct() ? teal : coral, true, 1.0);
    for (int i = 0; i < 3; ++i) {
        const double x = 40.0 + i * 400.0;
        const bool hover = asking && hit(nl::ui::FirstLessonAnswer + i, x, 464, 380, 65);
        const bool selected = lessonUI.selected() == i, right = !asking && i == question.correct;
        const uint32 tone = right ? teal : selected ? coral : slate;
        slab(x, 464, 380, 65, hover ? paper : board);
        if (right || selected)
            slab(x, 464, 380, 65, tone, 0.14);
        slab(x, 526, 380, 3, hover ? Sun : tone);
        slab(x + 15, 477, 39, 39, hover ? Ink : right || selected ? tone : slate);
        label(FString::FromInt(i + 1), x + 34.5, 496, 21, right || selected ? Ink : Ivory, true, 0.5);
        label(textOf(question.choices[i].text), x + 70, 496, 21,
              hover                            ? Ink
              : !asking && !selected && !right ? faint
                                               : Ivory,
              true, 0.0, selected || right ? 223.0 : 292.0);
        if (right || selected)
            label(right ? (selected ? TEXT("选对") : TEXT("正确")) : TEXT("你选"), x + 361, 496, 17, tone, true,
                  1.0, 61.0);
    }
    if (asking) {
        // The first prompt sets the scene. Subsequent prompts suggest a way
        // to look at the diagram without revealing the correct choice.
        static constexpr const TCHAR* hints[nl::CampusLessons::count][2] = {
            {TEXT("先从南门指向宿舍，再挑一支和手指同向的箭头。"),
             TEXT("暂时盖住风速，只看三个测点的周围有什么。")},
            {TEXT("先对齐时刻，再从三张卡里选出摆法相同的两张。"),
             TEXT("甲在左，乙在右。把每轮里较高的读数和日照位置连起来。")},
            {TEXT("把每把尺切成同样长的小格，再分配两条线之间的压差。"),
             TEXT("每幅图都有自己的图例。试着让三段距离都缩到 10 公里。")},
            {TEXT("想想空白和数字零有什么区别。直线中点是怎么得到的？"),
             TEXT("先找每组记录的时间间隔，再看哪一个时刻被跳过了。")},
            {TEXT("看清色块下方的数值。图中三团回波占了同样大的格子。"),
             TEXT("把记录按观测地点分开，再看看每个数字后面的单位。")},
            {TEXT("按相同格号上下对齐。先数只盖住一层的，再数重叠的。"),
             TEXT("带斜线的格子在这扇窗外。把三扇窗能看到的格子依次拼起来。")},
            {TEXT("入射角的正弦乘空气折射率，等于折射角的正弦乘玻璃折射率。"),
             TEXT("先确定光从哪种材料出发，再把入射角和临界角比较。")},
            {TEXT("从左向右看。每走一格横轴，向上爬得最多的是哪一段？"),
             TEXT("找到 11 时，再看它前后紧挨着的两点。把这三个数相加再除以三。")}};
        slab(40, 556, 1180, 99, Deep, 0.72);
        slab(40, 556, 3, 99, Ice);
        label(questionId ? TEXT("观察提示") : TEXT("课堂开场"), 64, 583, 17, Ice, true);
        const char* opening = lesson.hook;
        const FString hintText = questionId ? FString(hints[lessonUI.site()][questionId - 1]) : textOf(opening);
        label(hintText, 64, 622, 21, Ivory, false, 0.0, 1128.0);
        if (!notice)
            label(TEXT("按数字键 1 / 2 / 3，或点击上方选项作答。"), 40, 719, 19, Pale, false, 0.0, 840.0);
        label(FString::Printf(TEXT("已答 %d / 3 题"), questionId), 1220, 719, 18, Ice, true, 1.0);
    } else {
        slab(40, 551, 1180, 108, Deep, 0.78);
        slab(40, 551, 3, 108, lessonUI.correct() ? teal : coral);
        label(TEXT("解读"), 63, 579, 18, lessonUI.correct() ? teal : coral, true);
        label(textOf(lessonUI.feedback()), 146, 579, 21, Ivory, true, 0.0, 1051.0);
        stroke(64, 605, 1196, 605, Pale, 1.0, 0.17);
        label(TEXT("演示"), 63, 632, 18, Ice, true);
        label(textOf(question.demo), 146, 632, 20, Pale, false, 0.0, 1051.0);
        if (!notice) {
            if (optics)
                label(TEXT("左右键或滚轮调整入射角    ·    空格还原    ·    试验不改变得分"), 40, 719, 18, Pale,
                      false, 0.0, 860.0);
            else if (dataChart)
                label(TEXT("左右键或滚轮移动时刻    ·    空格还原    ·    试验不改变得分"), 40, 719, 18, Pale,
                      false, 0.0, 860.0);
            else if (review)
                label(TEXT("按 1 / 2 / 3 切换回看题目。回看不改变得分。"), 40, 719, 18, Pale, false, 0.0,
                      865.0);
            else
                label(
                    FString::Printf(TEXT("本轮已答 %d 题    ·    答对 %d 题"), questionId + 1, lessonUI.hits()),
                    40, 719, 19, Pale);
        }
        control(nl::ui::AdvanceLesson, 972, 694, 248, 50,
                questionId == 2 ? (review ? TEXT("返回小结") : TEXT("查看小结"))
                : review        ? TEXT("回看下一题")
                                : TEXT("下一题"),
                TEXT("Enter"), true);
    }
    return;
}
