// The raw series stays visible throughout. Learners can explore other
// samples after submitting an answer without changing the stored response.
slab(40, 194, 1180, 202, board);
const auto timeX = [](int sample) {
    return 124.0 + sample * 106.0;
};
const auto tempY = [](double celsius) {
    return 334.0 - (celsius - 8.0) * 10.8;
};
const int cursor = nl::chart::select(questionId, M->ChartPoint);
const bool smoothing = !asking && questionId == 2;
const int begin = cursor - (questionId > 0 ? 1 : 0), end = cursor + (questionId == 2 ? 1 : 0);
stroke(816.0, 210.0, 816.0, 379.0, Pale, 1.0, 0.2);
if (!asking) {
    slab(timeX(begin) - 22.0, 202.0, timeX(end) - timeX(begin) + 44.0, 148.0, Sun, 0.082);
    stroke(timeX(cursor), 207.0, timeX(cursor), 349.0, Sun, 1.5, 0.8);
}
for (int c = 8; c <= 16; c += 4) {
    label(FString::FromInt(c), 85.0, tempY(c), 16.0, faint, false, 1.0);
    stroke(100.0, tempY(c), 786.0, tempY(c), Pale, 1.0, 0.24);
}
label(TEXT("℃"), 85.0, 217.0, 17.0, faint, true, 1.0);
for (int j = 0; j < 7; ++j) {
    const double x = timeX(j), y = tempY(nl::chart::value(j));
    const bool marked = !asking && nl::chart::covers(questionId, cursor, j);
    const uint32 tone = marked ? Sun : teal;
    stroke(x, y + 9.0, x, 348.0, Pale, 1.0, 0.15);
    if (j < 6) {
        const bool segment = marked && j < end && !smoothing;
        stroke(x, y, timeX(j + 1), tempY(nl::chart::value(j + 1)), segment ? Sun : teal, segment ? 4.0 : 3.0,
               0.92);
    }
    label(FString::Printf(TEXT("%02d:00"), nl::chart::firstHour + j), x, 371.0, 17.0, marked ? Sun : Pale,
          marked, 0.5);
    label(FString::FromInt(nl::chart::value(j)), x, y - (smoothing && j >= 1 && j <= 5 ? 28.0 : 20.0), 18.0,
          marked ? Sun : Ivory, true, 0.5);
    ring(x, y, 4.0, 4.0, tone, 4.0);
    if (marked)
        ring(x, y, 9.0, 9.0, tone, 1.5);
}
if (smoothing) {
    for (int j = 1; j <= 5; ++j) {
        const double x = timeX(j), y = tempY(nl::chart::mean(j));
        if (j < 5)
            stroke(x, y, timeX(j + 1), tempY(nl::chart::mean(j + 1)), coral, 2.8);
        slab(x - 4.0, y - 4.0, 8.0, 8.0, coral);
        if (j == cursor)
            ring(x, y, 8.0, 8.0, coral, 2.0);
    }
}
if (asking) {
    for (int j = 0; j < 3; ++j) {
        const auto& item = question.cards[j];
        label(textOf(item.label), 842.0, 233.0 + 61.0 * j, 17.0, faint, false, 0.0, 86.0);
        label(textOf(item.value), 934.0, 233.0 + 61.0 * j, 19.0, paper, true, 0.0, 110.0);
        label(textOf(item.detail), 1198.0, 233.0 + 61.0 * j, 16.0, teal, false, 1.0, 149.0);
        if (j < 2)
            stroke(842.0, 263.0 + 61.0 * j, 1196.0, 263.0 + 61.0 * j, Pale, 1.0, 0.15);
    }
} else {
    const int hour = nl::chart::firstHour + cursor;
    const int measured = nl::chart::value(cursor);
    const auto stamp = questionId == 0   ? FString::Printf(TEXT("%02d:00   气温"), hour)
                       : questionId == 1 ? FString::Printf(TEXT("%02d 时至 %02d 时   温差"), hour - 1, hour)
                                         : FString::Printf(TEXT("%02d:00   三点平均"), hour);
    const auto reading = questionId == 0   ? FString::Printf(TEXT("%d ℃"), measured)
                         : questionId == 1 ? FString::Printf(TEXT("%+d ℃"), nl::chart::delta(cursor))
                                           : FString::Printf(TEXT("%.1f ℃"), nl::chart::mean(cursor));
    label(stamp, 843.0, 225.0, 18.0, Pale, true, 0.0, 209.0);
    label(reading, 1197.0, 225.0, 27.0, smoothing ? coral : Sun, true, 1.0, 132.0);
    if (smoothing) {
        label(FString::Printf(TEXT("(%d + %d + %d) / 3"), nl::chart::value(begin), measured,
                              nl::chart::value(end)),
              842.0, 265.0, 20.0, Ivory, true);
        stroke(843.0, 298.0, 865.0, 298.0, teal, 3.0);
        label(TEXT("原始气温"), 877.0, 298.0, 16.0, Pale);
        stroke(987.0, 298.0, 1009.0, 298.0, coral, 3.0);
        label(TEXT("滑动平均"), 1021.0, 298.0, 16.0, Pale);
    } else if (questionId == 1) {
        label(FString::Printf(TEXT("%d ℃  −  %d ℃"), measured, nl::chart::value(begin)), 842.0, 268.0, 22.0,
              Ivory, true);
        label(nl::chart::delta(cursor) > 0 ? TEXT("折线向上，气温升高") : TEXT("折线向下，气温降低"), 842.0,
              300.0, 17.0, teal);
    } else {
        label(FString::Printf(TEXT("第 %d 次观测    /    共 7 次"), cursor + 1), 842.0, 268.0, 21.0, Ivory,
              true);
        label(TEXT("沿竖线读出这一时刻的气温"), 842.0, 300.0, 17.0, teal);
    }
    for (int j = 0; j < 3; ++j) {
        const double x = 842.0 + j * 122.0;
        const bool enabled =
            j == 2 || (j == 0 ? cursor > nl::chart::lo(questionId) : cursor < nl::chart::hi(questionId));
        const bool hot = enabled && hit(nl::ui::PreviousSample + j, x, 326.0, 110.0, 48.0);
        slab(x, 326.0, 110.0, 48.0, hot ? Ice : slate, enabled ? 1.0 : 0.52);
        label(j == 0   ? TEXT("前一时刻")
              : j == 1 ? TEXT("后一时刻")
                       : TEXT("还原"),
              x + 55.0, 350.0, 17.0,
              hot       ? Ink
              : enabled ? Ivory
                        : faint,
              true, 0.5);
    }
}
