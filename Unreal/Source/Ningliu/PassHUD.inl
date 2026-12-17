// A single contextual panel under the clock. Fade when leaving a reader.
if (!M->bRide && !M->Flight.flying) {
    using Pass = nl::MetroPass;
    const auto& sim = *M->Sim;
    const auto& pass = sim.metro;
    const int reader = driving < 0 ? M->City.gateAt(pose, 3.85) : -1;
    const int post = M->GuardHere();
    if (M->Bikes.toss.active()) {
        const auto& toss = M->Bikes.toss;
        const double x = W - margin - 318.0, y = margin + 67.0;
        const bool ready = toss.power() >= 1.0;
        const uint32 hue = ready ? 0x66f4bd : Sun;
        rect(x, y, 318, 120, BlueBlack, 0.94);
        rect(x, y, 4, 120, hue);
        word(TEXT("越过围墙"), x + 20, y + 24, 17, Ivory, true);
        word(toss.released ? TEXT("已出手") : TEXT("蓄力"), x + 298, y + 24, 15, Pale, false, 1);
        word(toss.released ? TEXT("落地后去另一侧取车")
             : ready       ? TEXT("松开 G 抛车")
                           : TEXT("按住 G 抬车"),
             x + 20, y + 62, 23, hue, true);
        rect(x + 20, y + 92, 278, 7, 0x415867);
        rect(x + 20, y + 92, 278 * (toss.released ? toss.time() : toss.power()), 7, hue);
        const auto mark = [&](nl::V p, double z, double size, uint32 color) {
            FVector2D v;
            if (M->PC() && M->PC()->ProjectWorldLocationToScreen(FNLScene::World(p, z), v, true))
                diamond(v.X / s, v.Y / s, size, color, 0.89);
        };
        if (!toss.released) {
            for (int j = 2; j < 26; ++j) {
                const auto q = toss.midair(double(j) / 26.0);
                mark(q.p, q.h + 0.28, j % 3 == 0 ? 3.1 : 1.8, hue);
            }
        }
        if (toss.time() < 0.79)
            mark(toss.end.p, toss.end.h + 0.2, 7.0, Ice);
    } else if (M->Bikes.timingPost(sim) >= 0 || sim.slipping) {
        const int index = sim.slipping ? sim.escort : M->Bikes.timingPost(sim);
        const auto watch = sim.watch(index);
        const bool caught = sim.attention > 0.0 && sim.alerted == index;
        const bool open = watch.gap();
        const double x = W - margin - 346.0, y = margin + 67.0;
        const uint32 hue = caught ? 0xff906e : open || sim.slipping ? 0x63f3b9 : Sun;
        rect(x, y, 346, 152, BlueBlack, 0.95);
        rect(x, y, 4, 152, hue);
        word(M->GateName(index), x + 20, y + 25, 17, Ivory, true);
        word(TEXT("无通行证"), x + 326, y + 25, 15, Pale, false, 1);
        word(sim.slipping ? TEXT("趁现在，推过去！")
             : caught     ? TEXT("被发现了")
             : open       ? TEXT("保安转身了")
                          : TEXT("保安正在看你"),
             x + 20, y + 64, 24, hue, true);
        if (!sim.slipping && !caught)
            badge(roam ? TEXT("Shift + X") : TEXT("X"), x + 244, y + 48, 82, 31, hue, Ink);
        rect(x + 21, y + 94, 304, 7, 0x486274);
        rect(x + 21 + 304 * watch.start, y + 94, 304 * (watch.finish - watch.start), 7, 0x47e4a6);
        rect(x + 19 + 304 * watch.cycle, y + 90, 4, 15, Ivory);
        word(sim.slipping ? TEXT("保持方向，进校后恢复动力")
             : caught     ? TEXT("等他移开视线再试")
             : roam       ? TEXT("绿色时按 Shift + X，或直接按 X")
                          : TEXT("光标进入绿色区域时按 X"),
             x + 20, y + 127, 16, Ivory, false, 0, 1.0, false, 304.0);
    } else if (reader >= 0 && roam) {
        const double x = W - margin - 312.0, y = margin + 67.0;
        rect(x, y, 312, 108, BlueBlack, 0.93);
        rect(x, y, 4, 108, Ice);
        badge(TEXT("S8"), x + 19, y + 16, 39, 24, Ice, Ink);
        word(TEXT("漫游免票    /    双向通行"), x + 74, y + 28, 17, Ivory, true);
        word(pass.live() ? TEXT("乘车码已识别，直接通过") : TEXT("自动开闸    ·    F 体验刷码"), x + 19, y + 73,
             19, Ice, true);
    } else if (reader >= 0) {
        const auto& bank = M->City.gates[reader];
        const auto depth = bank.depth(pose.p);
        const double u = bank.across(pose.p);
        const int lane = bank.nearest(u);
        const bool correct = bank.allowed(lane, pass.inside() ? 1 : -1);
        const bool centered = std::abs(u - bank.laneCenter(lane)) <= bank.halfWidth(lane) + 0.035;
        const bool active = pass.live() && pass.bank == reader;
        const bool opened = active && pass.phase == Pass::Open;
        const bool close = std::abs(depth) <= nl::TicketBank::readerRange;
        const double x = W - margin - 325.0, y = margin + 67.0;
        const uint32 hue = active          ? pass.crossed || opened ? 0x70f5be : Sun
                           : !correct      ? 0xff9376
                           : pass.inside() ? Amber
                                           : Ice;
        rect(x, y, 325, 148, BlueBlack, 0.941);
        rect(x, y, 4, 148, hue);
        badge(TEXT("S8"), x + 19, y + 16, 39, 24, hue, Ink);
        word(TEXT("乘车码"), x + 69, y + 28, 16, Ivory, true);
        word(M->TripStation(bank.station) + TEXT("站"), x + 307, y + 28, 15, Pale, false, 1);
        FString status, hint;
        if (active) {
            if (pass.crossed) {
                status = pass.dir > 0 ? TEXT("已出站") : TEXT("已进站");
                hint = TEXT("请继续前行");
            } else if (pass.phase == Pass::Checking) {
                status = TEXT("正在验码");
                hint = TEXT("请稍候");
            } else if (pass.phase == Pass::Opening) {
                status = TEXT("正在开闸");
                hint = TEXT("绿灯亮起后通行");
            } else if (opened) {
                status = TEXT("请通过");
                hint = M->bAutoExit ? TEXT("自动出站已继续") : TEXT("按 W 向前走");
            } else {
                status = TEXT("闸门关闭中");
                hint = TEXT("请重新刷码");
            }
        } else if (!correct) {
            status = TEXT("此通道反向");
            hint = TEXT("请改走中间通道");
        } else if (!pass.funded()) {
            status = TEXT("余额不足");
            hint = TEXT("C  打开交通卡");
        } else if (!centered) {
            status = TEXT("请对准通道");
            hint = TEXT("靠近中间的宽闸机");
        } else {
            status = close ? pass.inside() ? TEXT("刷码出站") : TEXT("刷码进站") : TEXT("请靠近闸机");
            hint = lane ? lane > 0 ? TEXT("出站通道") : TEXT("进站通道") : TEXT("双向通道");
        }
        if (!active && pass.funded() && correct && centered && close)
            badge(TEXT("F"), x + 20, y + 59, 39, 36, hue, Ink);
        word(status, x + (!active && pass.funded() && correct && centered && close ? 73.0 : 20.0), y + 76, 24,
             hue, true, 0, 1, false, 169.0);
        word(hint, x + 306, y + 77, 15, Pale, false, 1, 1.0, false, 121.0);
        const bool last = active && pass.crossed && pass.dir > 0;
        const FString detail =
            last            ? M->TripStation(pass.lastOrigin) + TEXT("  →  ") + M->TripStation(pass.lastExit)
            : pass.inside() ? TEXT("进站记录   /   ") + M->TripStation(pass.origin)
                            : TEXT("刷码后可前往站台乘车");
        word(detail, x + 20, y + 120, 15, Ivory, false, 0, 1, false, 206.0);
        word(FString::Printf(TEXT("余额 %d 元"), pass.balance), x + 306, y + 120, 14, Pale, false, 1);
        if (active) {
            double progress = pass.phase == Pass::Checking  ? 0.45 * pass.time / 0.39
                              : pass.phase == Pass::Opening ? 0.45 + 0.55 * pass.slide
                              : pass.phase == Pass::Closing ? pass.slide
                              : pass.crossed                ? 1.0
                                                            : 1.0 - pass.time / 5.5;
            rect(x + 4, y + 144, 321 * nl::clamp(progress, 0.0, 1.0), 4, hue);
        }
    } else if (post >= 0) {
        const bool mounted = M->Bikes.valid(driving);
        const bool permit = M->Bikes.hasPermit(driving);
        const bool rush = M->Bikes.canRush(sim, post, roam);
        const bool local = M->City.guards[post].internal();
        const bool approved = sim.escort >= 0 && !sim.forcing;
        const uint32 hue = sim.forcing ? 0xff8b6a : approved || permit || !mounted ? Ice : Sun;
        const double x = W - margin - 306.0, y = margin + 66.0;
        rect(x, y, 306, 112, BlueBlack, 0.92);
        rect(x, y, 4, 112, hue);
        word(M->GateName(post), x + 20, y + 23, 17, Ivory, true);
        word(TEXT("保安执勤"), x + 286, y + 23, 15, Pale, false, 1);
        word(sim.forcing ? TEXT("强行通过中")
             : approved  ? TEXT("单次推行已登记")
             : !mounted  ? TEXT("步行可通过")
             : roam      ? TEXT("自由漫游   /   双向通行")
             : permit    ? TEXT("共享车   /   限校内")
                         : TEXT("自有车   /   无通行证"),
             x + 20, y + 56, 21, hue, true);
        word(!mounted          ? TEXT("E   咨询保安")
             : sim.forcing     ? TEXT("A / D   控制方向")
             : approved        ? TEXT("W   推行通过")
             : rush            ? TEXT("E   正常查验         X   闯卡")
             : local && permit ? TEXT("车辆已核验，请通行")
                               : TEXT("E   查验通行证       F   下车"),
             x + 20, y + 91, 16, Ivory);
    }
}
