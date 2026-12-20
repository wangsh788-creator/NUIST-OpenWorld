if (page == ENLPage::Play && M->Court.active()) {
    using EShot = nl::CourtPlay::Phase;
    using EFinish = nl::CourtPlay::Result;
    const auto& game = M->Court;
    constexpr uint32 courtMint = 0x6ce6b3, courtOrange = 0xff934d, courtRed = 0xffab85;
    const double top = margin;
    const bool charging = game.charging(), preparing = charging || game.ready();
    const bool locked = game.aligned && game.playable();
    const bool green = locked && game.timed();
    const uint32 targetColor = locked ? courtMint : Amber;

    // Compact scorer's table. Keep the centre of the image free for the arc.
    rect(margin, top, 322, 82, BlueBlack, 0.91);
    rect(margin, top, 4, 82, courtOrange);
    const auto court = nl::outdoor::position(game.courtId);
    word(game.outdoors() ? FString::Printf(TEXT("%s %02d 场"), UTF8_TO_TCHAR(court.name), court.number)
                         : FString(TEXT("投篮练习")),
         margin + 21, top + 20, 16, courtOrange, true);
    word(FString::Printf(TEXT("%02d"), game.points), margin + 20, top + 52, 37, Ivory, true, 0.0, 1.0, false,
         61.0);
    word(TEXT("分"), margin + 85, top + 58, 15, Pale, true);
    line(margin + 115, top + 16, margin + 115, top + 66, White, 1.0, 0.2);
    word(TEXT("命中 / 出手"), margin + 138, top + 21, 14, Pale);
    word(FString::Printf(TEXT("%d / %d"), game.made, game.attempts), margin + 138, top + 52, 23, White, true,
         0.0, 1.0, false, 91.0);
    word(TEXT("连中"), margin + 253, top + 21, 14, Pale);
    word(FString::Printf(TEXT("%d"), game.streak), margin + 253, top + 52, 24, game.streak ? courtMint : Ivory,
         true, 0.0, 1.0, false, 54.0);
    const double rightEdge = W - margin;
    rect(rightEdge - 230, top, 230, 53, BlueBlack, 0.86);
    word(game.end > 0 ? TEXT("北侧篮筐") : TEXT("南侧篮筐"), rightEdge - 212, top + 26, 17, Ivory, true);
    word(FString::Printf(TEXT("%.1f 米"), game.distance), rightEdge - 104, top + 26, 16, Pale, true, 0.5);
    badge(game.value == 3 ? TEXT("三分") : TEXT("两分"), rightEdge - 60, top + 12, 46, 29,
          game.value == 3 ? courtOrange : Ice, Ink);

    auto projectBall = [&](nl::CourtVector at, FVector2D& pt) {
        if (!M->PC() || !M->PC()->ProjectWorldLocationToScreen(FNLScene::World(game.world(at)), pt, true))
            return false;
        pt /= s;
        return pt.X > 18.0 && pt.X < W - 18.0 && pt.Y > 18.0 && pt.Y < H - 18.0;
    };
    // Preview the real launch, stopping at the near face of the board.
    // Occluding the player, rim or ball with a solid HUD curve hurts aim.
    if (charging && game.playable()) {
        const auto arc = game.plan(pose);
        const uint32 hue = green ? courtMint : Amber;
        for (int j = 2; j < 18; ++j) {
            const auto q = arc.at(arc.time * j / 18.0);
            if (q.h < nl::CourtPlay::deck + nl::CourtPlay::radius ||
                (std::abs(q.x) < 0.97 && q.y * game.end > 12.71 && q.h < 4.11 && q.h > 2.84))
                break;
            FVector2D pt;
            if (!projectBall(q, pt) || pt.Y > H - 130.0 || (pt.X < margin + 327.0 && pt.Y < top + 90.0))
                continue;
            const double radius = 3.15 - 0.082 * j;
            rect(pt.X - radius - 1.0, pt.Y - radius - 1.0, 2.0 * radius + 2.0, 2.0 * radius + 2.0, BlueBlack,
                 0.57);
            rect(pt.X - radius, pt.Y - radius, 2.0 * radius, 2.0 * radius, hue, 0.93);
        }
    }
    if (preparing && game.playable()) {
        FVector2D rim;
        if (projectBall(nl::CourtPlay::hoop(game.end), rim)) {
            const double measure = nl::clamp(367.0 / (game.distance + 3.0), 24.0, 76.0);
            for (const double sign : {-1.0, 1.0}) {
                const double u = rim.X + sign * measure;
                for (const double edge : {-1.0, 1.0}) {
                    line(u, rim.Y, u + sign * 8, rim.Y + edge * 7, BlueBlack, 6.0, 0.75);
                    line(u, rim.Y, u + sign * 8, rim.Y + edge * 7, targetColor, 2.5);
                }
            }
        }
    }
    const double bottom = H - margin;
    const bool resolved = game.result != EFinish::Pending;
    if (preparing) {
        const double x = C - 229.0, w = 458.0, trackW = w - 42.0, base = bottom - 82.0;
        rect(x, base, w, 82, BlueBlack, 0.925);
        const TCHAR* prompt =
            !game.inBounds         ? TEXT("走进白色边线内")
            : game.distance < 1.15 ? TEXT("离篮筐太近，退后几步")
            : !game.aligned ? (game.error > 0.0 ? TEXT("鼠标向左转，对准篮筐") : TEXT("鼠标向右转，对准篮筐"))
            : !charging     ? TEXT("按住鼠标左键蓄力")
            : green         ? TEXT("现在松开左键！")
            : game.power < game.ideal ? TEXT("蓄力中")
                                      : TEXT("等指针回到绿区");
        word(prompt, x + 21, base + 23, 19, green ? courtMint : Ivory, true, 0.0, 1.0, false, 275.0);
        if (charging)
            word(FString::Printf(TEXT("%.0f%%"), game.power * 100.0), x + w - 21, base + 23, 20,
                 green ? courtMint : courtOrange, true, 1.0);
        else if (game.playable())
            word(TEXT("绿区松开"), x + w - 21, base + 23, 16, courtMint, true, 1.0);
        const double left = x + 21, bar = base + 49;
        rect(left, bar, trackW, 12, 0x385263);
        if (game.playable()) {
            const double a = left + trackW * (game.ideal - game.window);
            const double b = left + trackW * (game.ideal + game.window);
            const double tip = left + trackW * game.power;
            if (charging)
                rect(left, bar, tip - left, 12, courtOrange, 0.94);
            rect(a, bar - 1, b - a, 14, courtMint, green ? 1.0 : 0.85);
            line(a, bar - 4, a, bar + 16, courtMint, 1.7);
            line(b, bar - 4, b, bar + 16, courtMint, 1.7);
            if (charging) {
                rect(tip - 3.6, bar - 5, 7.2, 22, BlueBlack);
                rect(tip - 1.95, bar - 6, 3.9, 24, White);
            }
        }
    } else if (resolved) {
        const bool scored = game.award > 0;
        const TCHAR* feedback = game.result == EFinish::Swish   ? TEXT("空心入网")
                                : game.result == EFinish::Bank  ? TEXT("打板命中")
                                : game.result == EFinish::RimIn ? TEXT("颠进篮筐")
                                : game.result == EFinish::Short ? TEXT("力道偏轻")
                                : game.result == EFinish::Long  ? TEXT("力道偏大")
                                : game.result == EFinish::Left  ? TEXT("偏左了")
                                : game.result == EFinish::Right ? TEXT("偏右了")
                                                                : TEXT("弹框而出");
        const double flash = 1.0 - nl::ease(game.resultAge / 0.36);
        const uint32 color = scored ? courtMint : courtRed;
        rect(C - 166, bottom - 73, 332, 73, BlueBlack, 0.91);
        rect(C - 166, bottom - 73, 4, 73, color);
        word(feedback, C - 141, bottom - 38, 24, Ivory, true);
        if (scored)
            word(FString::Printf(TEXT("+%d"), game.award), C + 139, bottom - 39, 39.0 + 6.0 * flash, color,
                 true, 1.0);
        else
            word(TEXT("准备下一球"), C + 142, bottom - 37, 17, color, true, 1.0);
    } else {
        const TCHAR* lineText = game.floorHits                 ? TEXT("左键收球")
                                : game.phase == EShot::Lifting ? TEXT("起跳")
                                : green                        ? TEXT("出手时机正好")
                                                               : TEXT("投篮出手");
        rect(C - 101, bottom - 50, 202, 50, BlueBlack, 0.84);
        word(lineText, C, bottom - 26, 18, green ? courtMint : Ivory, true, 0.5);
    }
    if (M->bGuide) {
        word(TEXT("WASD  移动     鼠标  瞄准"), margin, bottom - 17, 17, White, true, 0.0, 1.0, true);
        word(TEXT("H  结束练习"), rightEdge, bottom - 17, 17, White, true, 1.0, 1.0, true);
    }
    toast();
    return;
}
