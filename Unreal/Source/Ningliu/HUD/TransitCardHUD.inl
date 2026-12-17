// Purely decorative local codes. There is no URI, account ID, encoded
// payload, camera access or network request behind these marks.
auto token = [&](double x, double y, double unit, int seed) {
    rect(x - 1.5 * unit, y - 1.5 * unit, 24 * unit, 24 * unit, White);
    auto corner = [](int i, int j) {
        return i == 0 || i == 6 || j == 0 || j == 6 || (i >= 2 && i <= 4 && j >= 2 && j <= 4);
    };
    for (int row = 0; row < 21; row++)
        for (int col = 0; col < 21; col++) {
            bool on = false;
            if (row < 8 && col < 8)
                on = row < 7 && col < 7 && corner(row, col);
            else if (row < 8 && col > 12)
                on = row < 7 && col > 13 && corner(row, col - 14);
            else if (row > 12 && col < 8)
                on = row > 13 && col < 7 && corner(row - 14, col);
            else
                on = ((col * 71 + row * 39 + col * row * 7 + seed * 19 + col * col + row * row * 3) % 53) < 25;
            if (on)
                rect(x + unit * col, y + unit * row, unit + 0.23, unit + 0.23, BlueBlack);
        }
};
if (page == ENLPage::TransitCard) {
    const auto& pass = M->Sim->metro;
    const bool here = !M->bRide && driving < 0 && M->City.gateAt(pose) >= 0;
    const double x = W - 456.0, y = Y - 356.0;
    rect(0, 0, W, H, BlueBlack, 0.23);
    fade(W - 800, 0, 305, H, BlueBlack, 0.0, 0.85);
    rect(W - 498, 0, 498, H, BlueBlack, 0.982);
    word(M->Clock(), x, y + 13, 19, Ivory, true);
    word(TEXT("校园出行    /    地铁"), x + 412, y + 13, 17, Ice, true, 1.0);
    line(x, y + 45, x + 412, y + 45, Pale, 1, 0.28);
    word(TEXT("乘车码"), x, y + 87, 36, Ivory, true);
    badge(pass.inside() ? TEXT("行程中") : TEXT("待进站"), x + 316, y + 72, 96, 34, pass.inside() ? Ice : Sun,
          BlueBlack);
    rect(x, y + 135, 412, 226, Deep, 0.99);
    rect(x, y + 135, 412, 4, Sun);
    badge(TEXT("S8"), x + 21, y + 166, 46, 28, Sun, BlueBlack);
    word(TEXT("交通卡"), x + 77, y + 179, 18, Ivory, true);
    word(TEXT("游戏余额  /  元"), x + 21, y + 223, 15, Pale);
    word(FString::Printf(TEXT("%d.00"), pass.balance), x + 18, y + 269, 40, pass.funded() ? White : 0xff8d79,
         true, 0, 1, false, 182);
    word(roam               ? FString(TEXT("漫游免票  ·  自动开闸"))
         : pass.arrears > 0 ? FString::Printf(TEXT("待补票款  %d 元"), pass.arrears)
                            : FString::Printf(TEXT("每程 %d 元  ·  出站扣费"), pass.fare),
         x + 21, y + 329, 15, Pale, false, 0, 1, false, 186.0);
    token(x + 237, y + 172, 7.0, (pass.journeys + 8) % 51);
    word(TEXT("仅限游戏内使用"), x + 310, y + 337, 14, Ice, true, 0.5);
    word(pass.inside() ? TEXT("当前行程") : TEXT("最近行程"), x, y + 402, 19, Ivory, true);
    word(FString::Printf(TEXT("已完成 %d 次"), pass.journeys), x + 412, y + 402, 16, Pale, false, 1.0);
    const auto route = pass.inside() ? M->TripStation(pass.origin) + TEXT("    →    待出站")
                       : pass.journeys
                           ? M->TripStation(pass.lastOrigin) + TEXT("    →    ") + M->TripStation(pass.lastExit)
                           : FString(TEXT("暂无乘车记录"));
    word(route, x, y + 443, 20, Ice, true, 0, 1.0, false, 412.0);
    line(x, y + 477, x + 412, y + 477, Pale, 1.0, 0.23);
    word(roam             ? TEXT("所有通道自动开放，可选刷码体验。")
         : pass.arrears   ? TEXT("按 R 模拟充值，优先抵扣待补票款。")
         : !pass.funded() ? TEXT("余额不足，请先模拟充值。")
         : here           ? TEXT("站在闸机前，按 F 刷码。")
         : M->bRide       ? TEXT("换乘保留本次行程，出站时再刷码。")
                          : TEXT("靠近站厅闸机可直接按 F 刷码。"),
         x, y + 508, 17, pass.funded() ? Pale : 0xff927f, false, 0, 1.0, false, 412.0);
    if (here && (roam || pass.funded()) && !pass.live()) {
        button(nl::ui::TapFare, x, y + 542, 200, 53, pass.inside() ? TEXT("刷码出站") : TEXT("刷码进站"),
               TEXT("F"), true);
        button(nl::ui::TopUp, x + 212, y + 542, 200, 53, TEXT("充值 20 元"), TEXT("R"));
    } else
        button(nl::ui::TopUp, x, y + 542, 412, 53, TEXT("模拟充值    +20 元"), TEXT("R"), !pass.funded());
    word(TEXT("金额均为游戏数值，不涉及真实支付。"), x, y + 624, 15, Pale);
    button(nl::ui::ResumePlay, x, y + 655, 412, 53, TEXT("收起手机"), TEXT("C"));
    toast();
    return;
}
