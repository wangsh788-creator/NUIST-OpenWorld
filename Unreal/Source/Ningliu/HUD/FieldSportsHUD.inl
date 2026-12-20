// Active challenge takes over only the play HUD. Menus and the camera use
// the original canvas. All positions use the enclosing canvas scale s.
if (page == ENLPage::Play && M->Sports.active()) {
    using SportMode = nl::sports::Mode;
    using SportPhase = nl::sports::Phase;
    using SportCall = nl::sports::Call;
    const auto& play = M->Sports;
    const auto& venue = play.field;
    const bool dash = play.mode == SportMode::Sprint, pen = play.mode == SportMode::Penalty;
    const bool weave = play.mode == SportMode::Weave, timed = dash || weave;
    const bool small = W * s < 1190.0 || W < 1.48 * H;
    const double pad = small ? 25.0 : margin;
    const double unit = small ? 1.165 : 1.0;
    const double leftW = 358.0 * unit, rightW = 291.0 * unit;
    const double side = W - pad - rightW, panH = 113.0 * unit;
    const double footer = H - pad - 95.0 * unit;
    constexpr uint32 mint = 0x70e5c1, coral = 0xff9767, navy = 0x113b4b;
    const auto stamp = [](double sec) {
        if (sec <= 0.0)
            return FString(TEXT("—"));
        return FString::Printf(TEXT("%.2f 秒"), sec);
    };
    const auto project = [&](nl::V world, double h, FVector2D& screen) {
        if (!M->PC() || !M->PC()->ProjectWorldLocationToScreen(FNLScene::World(world, h), screen, true))
            return false;
        screen /= s;
        if (screen.X < pad || screen.X > W - pad || screen.Y < pad || screen.Y > footer - 10.0)
            return false;
        return screen.Y > pad + panH + 16.0 || (screen.X > pad + leftW + 8.0 && screen.X < side - 8.0);
    };
    const auto projectedRing = [&](FVector2D q, double radius, uint32 colour) {
        for (int k = 0; k < 24; ++k) {
            const double a = k * nl::tau / 24.0, b = (k + 1) * nl::tau / 24.0;
            line(q.X + radius * std::cos(a), q.Y + radius * std::sin(a), q.X + radius * std::cos(b),
                 q.Y + radius * std::sin(b), colour, 2.55, 0.93);
        }
    };
    // These marks share the actual sports simulation and field transform.
    if (dash && !play.finished()) {
        const auto p = venue.world(play.paceX(), play.startLine + play.paceDistance());
        FVector2D q;
        if (project(p, venue.base + 2.23, q) && q.Y > pad + panH + 33.0 && q.X > pad + 56.0 &&
            q.X < W - pad - 56.0)
            badge(play.prior > 0.0 ? TEXT("最佳配速") : TEXT("领跑同学"), q.X - 52.0, q.Y - 16.0, 104.0, 32.0,
                  Sun, BlueBlack);
    }
    if (weave && !play.finished() && play.passed < play.gates) {
        const auto g = play.gate(play.passed);
        FVector2D a, b, t;
        if (project(venue.world(g.x - play.gateHalf, g.z), venue.base + 0.16, a) &&
            project(venue.world(g.x + play.gateHalf, g.z), venue.base + 0.16, b))
            line(a.X, a.Y, b.X, b.Y, mint, 4.1, 0.91);
        if (project(venue.world(g.x, g.z), venue.base + 1.16, t) && t.X > pad + 58.0 && t.X < W - pad - 58.0) {
            const FString id = FString::Printf(TEXT("%d  /  5"), play.passed + 1);
            badge(id, t.X - 39.0, t.Y - 14.0, 78.0, 28.0, mint, BlueBlack);
        }
    }
    if (pen && play.aiming()) {
        const auto bonus = play.target();
        FVector2D t, e;
        if (project(venue.world(bonus.x, play.end * venue.length), venue.base + bonus.z, t) &&
            project(venue.world(bonus.x + play.bonusRadius, play.end * venue.length), venue.base + bonus.z,
                    e)) {
            const double rad = nl::clamp((t - e).Size(), 14.0, 82.0);
            projectedRing(t, rad, Sun);
            word(TEXT("+2"), t.X, t.Y, 17.0, Sun, true, 0.5, 0.98, true);
        }
    }
    if (play.holding()) {
        const auto path = play.preview();
        const bool goal = path.outcome == SportCall::Goal || path.outcome == SportCall::Target;
        const uint32 colour = goal ? mint : Sun;
        for (int j = 1; j < path.count; ++j) {
            const auto& ball = path.samples[j];
            FVector2D q;
            if (!project(venue.world(ball.p.x, ball.p.z), venue.base + ball.height, q))
                continue;
            const double r = 3.45 - j * 0.046;
            rect(q.X - r - 1.0, q.Y - r - 1.0, 2 * r + 2.0, 2 * r + 2.0, BlueBlack, 0.57);
            rect(q.X - r, q.Y - r, 2 * r, 2 * r, colour, 0.93);
        }
    }
    const TCHAR* gameTitle = dash    ? TEXT("百米计时")
                             : weave ? TEXT("绕桩射门")
                             : pen   ? TEXT("五球点球赛")
                                     : TEXT("自由射门");
    const FString pitchName = UTF8_TO_TCHAR(nl::sports::Field::name(venue.site));
    const TCHAR* location = *pitchName;
    rect(pad, pad, leftW, panH, BlueBlack, 0.93);
    rect(pad, pad, 5.0, panH, mint);
    rect(side, pad, rightW, panH, BlueBlack, 0.93);
    rect(side, pad, rightW, 4.0, Sun);
    word(gameTitle, pad + 19.0 * unit, pad + 21.0 * unit, 17.0 * unit, mint, true);
    word(location, pad + leftW - 18.0 * unit, pad + 21.0 * unit, 15.0 * unit, Ice, false, 1.0);
    const FString stat = timed ? FString::Printf(TEXT("%.2f"), play.total())
                         : pen ? FString::Printf(TEXT("%d / 10"), play.score)
                               : FString::Printf(TEXT("%d / %d"), play.goals, play.taken);
    word(stat, pad + 18.0 * unit, pad + 57.0 * unit, 34.0 * unit, Ivory, true, 0.0, 1.0, false, 137.0 * unit);
    word(timed ? TEXT("秒")
         : pen ? TEXT("积分")
               : TEXT("进球 / 射门"),
         pad + leftW - 19.0 * unit, pad + 58.0 * unit, 16.0 * unit, Pale, false, 1.0);
    const double meterX = pad + 19.0 * unit, meterY = pad + 89.0 * unit, meterW = leftW - 38.0 * unit;
    if (dash) {
        rect(meterX, meterY, meterW, 7.0 * unit, 0x385968);
        rect(meterX, meterY, meterW * play.distance / 100.0, 7.0 * unit, mint);
        for (int j = 1; j < 4; ++j)
            rect(meterX + meterW * j / 4.0, meterY - 1.0, 2.0, 7.0 * unit + 2, Ivory, 0.8);
    } else if (pen || weave) {
        for (int j = 0; j < 5; ++j) {
            const auto result = play.shots[j];
            const uint32 col = weave                         ? (j < play.passed ? mint : 0x415f6f)
                               : result == SportCall::Target ? Sun
                               : result == SportCall::Goal   ? mint
                               : result == SportCall::Open   ? 0x415f6f
                                                             : coral;
            const double x = meterX + j * meterW / 5.0;
            rect(x, meterY, meterW / 5.0 - 4.0, 7.0 * unit, col);
            if (j == (weave ? play.passed : play.taken) && !play.finished())
                rect(x, meterY + 9.0 * unit, meterW / 5.0 - 4.0, 2.0, Ivory);
        }
    } else {
        word(FString::Printf(TEXT("连进 %d 球     最长 %d 球"), play.combo, play.maxCombo), meterX,
             meterY + 4.0 * unit, 15.0 * unit, Pale);
    }
    const double xR = side + 17.0 * unit, endR = W - pad - 17.0 * unit;
    const auto row = [&](double y, const FString& label, const FString& value, uint32 colour) {
        word(label, xR, pad + y * unit, 15.0 * unit, Pale, false, 0.0, 1.0, false, 113.0 * unit);
        word(value, endR, pad + y * unit, 17.0 * unit, colour, true, 1.0, 1.0, false, 140.0 * unit);
    };
    if (dash) {
        row(25.0, TEXT("剩余距离"), FString::Printf(TEXT("%.1f 米"), 100.0 - play.distance), Ivory);
        row(56.0, TEXT("当前速度"), FString::Printf(TEXT("%.1f 米/秒"), M->Sim->motion), Ice);
        row(87.0, TEXT("最佳成绩"), stamp(play.bestTime()), Sun);
    } else if (weave) {
        row(25.0, TEXT("通过标志门"), FString::Printf(TEXT("%d / 5"), play.passed), Ivory);
        row(56.0, TEXT("失球罚时"), FString::Printf(TEXT("+ %.0f 秒"), play.penalty), Ice);
        row(87.0, TEXT("最佳成绩"), stamp(play.bestTime()), Sun);
    } else if (pen) {
        row(25.0, TEXT("射门次数"), FString::Printf(TEXT("%d / 5"), play.taken), Ivory);
        row(56.0, TEXT("进球"), FString::Printf(TEXT("%d 球"), play.goals), Ice);
        row(87.0, TEXT("场地最佳"), FString::Printf(TEXT("%d 分"), play.records.penalty[play.venue()]), Sun);
    } else {
        const auto goal = nl::V{0.0, play.end * venue.length};
        row(25.0, TEXT("目标"), play.end > 0 ? TEXT("北侧球门") : TEXT("南侧球门"), Ivory);
        row(56.0, TEXT("球门距离"), FString::Printf(TEXT("%.1f 米"), (goal - play.feet).len()), Ice);
        row(87.0, TEXT("命中率"),
            play.taken ? FString::Printf(TEXT("%.0f%%"), 100.0 * play.goals / play.taken) : FString(TEXT("—")),
            Sun);
    }
    if (weave && !play.finished() && play.passed < play.gates) {
        // A small oriented route diagram remains useful after walking past a gate.
        const double sx = pad + 67.0 * unit, sy = pad + panH + 21.0 * unit;
        rect(pad, sy, 134.0 * unit, 203.0 * unit, BlueBlack, 0.83);
        for (int j = 0; j < play.gates; ++j) {
            const auto g = play.gate(j);
            const double xx = sx + 9.0 * unit * g.x * play.end, y = sy + (152.0 - j * 28.0) * unit;
            const auto colour = j < play.passed ? 0x658d96u : j == play.passed ? mint : Ice;
            line(xx - 15.0 * unit, y, xx + 15.0 * unit, y, colour, 2.1, 0.93);
            for (int edge : {-1, 1})
                rect(xx + edge * 15.0 * unit - 2.5, y - 4.0, 5.0, 8.0, colour);
        }
        const double px = sx + nl::clamp(play.feet.x * play.end * 9.0, -59.0, 59.0) * unit;
        const double py =
            sy + nl::clamp(152.0 - (play.feet.z * play.end - venue.length + 33.0) * 5.6, 12.0, 193.0) * unit;
        rect(px - 4.0, py - 4.0, 8.0, 8.0, Sun);
        word(TEXT("球门"), sx, sy + 14.0 * unit, 14.0 * unit, Ice, true, 0.5);
    }
    if (dash && play.passed > 0 && !play.finished()) {
        for (int j = 0; j < play.passed; ++j) {
            const double y = pad + panH + (10.0 + 35.0 * j) * unit;
            rect(pad, y, 188.0 * unit, 34.0 * unit, BlueBlack, 0.87);
            word(FString::Printf(TEXT("%d 米"), 25 * (j + 1)), pad + 15.0 * unit, y + 17.0 * unit, 15.0 * unit,
                 Ice);
            word(stamp(play.splits[j]), pad + 175.0 * unit, y + 17.0 * unit, 16.0 * unit, Ivory, true, 1.0);
        }
    }
    const auto resultName = [&]() -> const TCHAR* {
        switch (play.call) {
            case SportCall::Goal:
                return TEXT("进球");
            case SportCall::Target:
                return TEXT("命中奖励区    +2");
            case SportCall::Save:
                return TEXT("守门员扑出");
            case SportCall::Post:
                return TEXT("击中门框");
            case SportCall::High:
                return TEXT("高出横梁");
            case SportCall::Wide:
                return TEXT("偏出球门");
            case SportCall::Short:
                return TEXT("力度不足");
            default:
                return TEXT("");
        }
    };
    if (play.pending()) {
        const auto value = int(std::ceil(play.wait - 0.00001));
        rect(C - 90.0 * unit, H * 0.317 - 49.0 * unit, 180.0 * unit, 98.0 * unit, BlueBlack, 0.85);
        word(FString::Printf(TEXT("%d"), std::max(1, value)), C, H * 0.317, 58.0 * unit, Sun, true, 0.5);
    } else if (play.phase == SportPhase::Settled ||
               (play.phase == SportPhase::Flight && play.call == SportCall::Post)) {
        const bool got = play.call == SportCall::Goal || play.call == SportCall::Target;
        const double y = pad + panH + 40.0 * unit;
        rect(C - 131.0 * unit, y - 23.0 * unit, 262.0 * unit, 46.0 * unit, BlueBlack, 0.93);
        word(resultName(), C, y, 21.0 * unit, got ? mint : coral, true, 0.5);
    } else if (timed && play.flash > 0.0 && play.passed == 0 && !play.finished()) {
        word(TEXT("出发"), C, H * 0.29, 38.0 * unit, mint, true, 0.5, 1.0, true);
    }
    if (play.finished()) {
        const double y = H * 0.57, hw = 263.0 * unit;
        rect(C - hw, y - 98.0 * unit, 2 * hw, 196.0 * unit, BlueBlack, 0.947);
        rect(C - hw, y - 98.0 * unit, 2 * hw, 4.0 * unit, play.personal ? Sun : mint);
        word(play.personal ? TEXT("刷新最佳成绩") : TEXT("挑战完成"), C, y - 61.0 * unit, 24.0 * unit,
             play.personal ? Sun : mint, true, 0.5);
        word(pen ? FString::Printf(TEXT("%d 分    ·    进球 %d 个"), play.score, play.goals)
                 : stamp(play.total()),
             C, y - 10.0 * unit, 35.0 * unit, Ivory, true, 0.5);
        if (dash) {
            for (int j = 0; j < 4; ++j) {
                const double x = C + (j - 1.5) * 113.0 * unit;
                word(FString::Printf(TEXT("%d 米"), (j + 1) * 25), x, y + 35.0 * unit, 14.0 * unit, Ice, true,
                     0.5);
                word(stamp(play.splits[j]), x, y + 61.0 * unit, 17.0 * unit, Ivory, true, 0.5);
            }
        } else {
            const auto detail =
                pen ? FString::Printf(TEXT("命中奖励区 %d 次     最佳 %d 分"), play.score - play.goals,
                                      play.records.penalty[play.venue()])
                    : FString::Printf(TEXT("绕桩和射门 %.2f 秒     罚时 %.0f 秒"), play.elapsed, play.penalty);
            word(detail, C, y + 52.0 * unit, 18.0 * unit, Ice, false, 0.5);
        }
    }
    const double bottomW = std::min(W - 2.0 * pad, (small ? 815.0 : 840.0) * unit);
    const double bx = C - bottomW * 0.5;
    rect(bx, footer, bottomW, 95.0 * unit, BlueBlack, 0.941);
    FString primary, secondary;
    if (play.finished()) {
        primary = dash ? TEXT("R  再跑一次          H  离开跑道")
                       : TEXT("R  再来一次         E  切换项目         H  结束练习");
        secondary = M->bSandbox ? TEXT("自由漫游的成绩只保留到本次漫游结束") : TEXT("本场最佳成绩会随旅程保存");
    } else if (dash) {
        primary = play.pending() ? TEXT("准备起跑     按住 Shift 和 W，倒数结束后出发")
                                 : TEXT("Shift + W  冲刺     A / D  调整方向     留在白线内");
        secondary = FString::Printf(
            TEXT("第 %d 道       黄衣同学作配速参考       R  重新起跑       V  视角       H  结束"),
            8 - play.lane);
    } else {
        if (play.pending())
            primary = TEXT("通过五道锥桶门，再向前方球门射门");
        else if (weave && play.passed < play.gates) {
            primary = play.missedGate ? TEXT("漏过标志门，向后退几步再穿过高亮区域")
                                      : TEXT("WASD  带球穿过高亮标志门     Shift  加速     每次射偏加 3 秒");
        } else if (play.holding()) {
            primary = FString::Printf(TEXT("松开左键射门     %s     力度 %d%%     A / D 调弧线 %+.0f%%"),
                                      play.loft ? TEXT("挑射") : TEXT("正脚背"), int(play.power * 100.0 + 0.5),
                                      play.curve * 100.0);
            const double w = bottomW - 54.0 * unit, y = footer + 44.0 * unit;
            rect(bx + 27.0 * unit, y, w, 7.0 * unit, navy);
            rect(bx + 27.0 * unit, y, w * play.power, 7.0 * unit, mint);
        } else if (!play.aiming())
            primary = TEXT("观察球路    落球后自动回到脚下");
        else if (!play.canKick())
            primary = TEXT("球在边线外，往场内走几步再射门");
        else
            primary = FString::Printf(TEXT("鼠标瞄准     左键蓄力，松开射门     右键切换%s     %s"),
                                      play.loft ? TEXT("正脚背") : TEXT("挑射"),
                                      pen ? TEXT("进球 1 分，金圈 2 分") : TEXT("WASD 带球"));
        secondary = FString::Printf(TEXT("E  切换到%s        R  %s        V  视角        H  结束练习"),
                                    pen     ? TEXT("绕桩射门")
                                    : weave ? TEXT("自由射门")
                                            : TEXT("五球点球赛"),
                                    pen || weave ? TEXT("重新挑战") : TEXT("取回足球"));
    }
    word(primary, C, footer + 24.0 * unit, 19.0 * unit, Ivory, true, 0.5, 1.0, false, bottomW - 36.0);
    word(secondary, C, footer + 70.0 * unit, 16.0 * unit, Ice, false, 0.5, 1.0, false, bottomW - 36.0);
    if (M->ToastTime > 0.0)
        word(M->Toast, C, footer - 27.0, 17.0 * unit, Sun, true, 0.5, 1.0, true, bottomW - 38.0);
    return;
}
