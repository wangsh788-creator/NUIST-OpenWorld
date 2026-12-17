#include "CampusHUDFrame.h"

namespace NingliuUI {
// Purely decorative local codes. There is no URI, account ID, encoded
// payload, camera access or network request behind these marks.
void FFrame::token(double x, double y, double unit, int seed) {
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
}

void FFrame::drawBikes() {
    const auto& fleet = M->Bikes;
    const bool scan = page == ENLPage::Scan;
    const bool own = !scan && M->BikeSelect == 0;
    const int id = scan ? M->ScanId : own ? nl::BikeFleet::own : M->SharedChoice();
    const bool valid = fleet.valid(id);
    const bool live = driving >= 0 && driving == id;
    const bool away = valid && fleet.rented(id);
    const bool known = valid && !away && (own || fleet.scanned == id || live);
    const double pct = known ? fleet.charge(id) : -1.0;
    const double length = valid ? (M->Sim->cars[id].pose.p - pose.p).len() : 0.0;
    const bool close = valid && !M->bRide && fleet.canInteract(*M->Sim, id);
    const uint32 hue = own ? Sun : 0x66e4ce;
    const double x = W - 452, y = Y - 350, c = x + 204;
    const auto serial = valid ? FString::Printf(TEXT("NUIST   /   %03d"), id) : FString(TEXT("NUIST"));
    rect(0, 0, W, H, BlueBlack, 0.23);
    fade(W - 792, 0, 296, H, BlueBlack, 0, 0.85);
    rect(W - 496, 0, 496, H, BlueBlack, 0.978);
    word(M->Clock(), x, y + 7, 20, Ivory, true);
    word(TEXT("校园出行"), x + 408, y + 7, 17, hue, true, 1);
    line(x, y + 37, x + 408, y + 37, Pale, 1, 0.23);
    word(scan ? TEXT("扫码用车") : TEXT("电动车"), x - 1, y + 84, 39, Ivory, true);
    word(scan ? serial : M->AreaName(), x + 408, y + 89, 16, Pale, false, 1, 1, false, 219);
    if (scan) {
        const bool busy = M->ScanEnd > 0 && M->ScanEnd > M->Seconds;
        rect(x, y + 137, 408, 258, Deep, 0.93);
        if (!known && !away && valid) {
            // An intentionally non-decodable game token. No camera, links
            // or external services are involved.
            double p = c - 73.5, q = y + 191;
            word(busy ? TEXT("正在读取车锁…") : TEXT("对准车锁上的图案"), c, y + 163, 16, Pale, true, 0.5);
            token(p, q, 7.0, id);
            for (int i = 0; i < 4; i++) {
                double u = p - 18 + (i % 2) * 183.0, v = q - 18 + (i / 2) * 183.0;
                line(u, v, u + (i % 2 ? -1 : 1) * 19, v, hue, 2.0);
                line(u, v, u, v + (i > 1 ? -1 : 1) * 19, hue, 2.0);
            }
            if (busy) {
                const double sl = q + 147.0 * nl::clamp(1.0 - (M->ScanEnd - M->Seconds) / 0.73, 0.0, 1.0);
                rect(p - 14, sl - 4, 175, 10, hue, 0.38);
                rect(p - 14, sl, 175, 3, 0x1ab298);
            }
            word(TEXT("游戏内模拟扫码"), c, y + 372, 14, Ice, false, 0.5);
        } else if (away || !valid) {
            word(TEXT("有人骑走了"), c, y + 249, 33, Ivory, true, 0.5);
            word(TEXT("车锁已被其他同学打开"), c, y + 305, 18, Ice, false, 0.5);
        } else {
            uint32 accent = pct <= 8.0 ? 0xff9369 : hue;
            word(TEXT("剩余电量"), c, y + 185, 19, Pale, false, 0.5);
            word(FString::Printf(TEXT("%.0f%%"), std::ceil(pct)), c, y + 257, 76, accent, true, 0.5);
            rect(x + 62, y + 329, 284, 12, White, 0.2);
            if (pct > 0.0)
                rect(x + 62, y + 329, 284 * pct / 100.0, 12, accent);
        }
        const bool next = away || !valid || (known && pct <= 0.0);
        word(away || !valid ? TEXT("换一辆车试试")
             : !known       ? TEXT("共享电动车")
             : pct <= 0.0   ? TEXT("这辆车没电了")
             : pct <= 8.0   ? TEXT("电量偏低，建议短途骑行")
                            : TEXT("可以出发了"),
             x, y + 444, 23, Ivory, true);
        word(away || !valid ? TEXT("点击下方按钮重新找车。")
             : !known       ? TEXT("扫码后查看电量，再决定是否解锁。")
             : pct <= 0.0   ? TEXT("无法解锁，换一辆重新扫码吧。")
                            : TEXT("停车后按 F 下车，车辆将归还。"),
             x, y + 486, 17, Pale);
        if (busy && !away)
            badge(TEXT("扫码中…"), x, y + 546, 408, 58, Deep, Ice);
        else
            button(next    ? nl::ui::AnotherBike
                   : known ? nl::ui::UnlockBike
                           : nl::ui::ScanBike,
                   x, y + 546, 408, 58,
                   next    ? TEXT("换一辆车")
                   : known ? TEXT("解锁骑行")
                           : TEXT("手机扫码"),
                   TEXT("Enter"), true);
        if (known && pct > 0.0)
            button(nl::ui::AnotherBike, x, y + 615, 196, 53, TEXT("再换一辆"));
        button(nl::ui::BackToBikes, known && pct > 0.0 ? x + 210 : x, y + 615, known && pct > 0.0 ? 198 : 408,
               53, TEXT("返回选车"), TEXT("Esc"));
    } else {
        for (int k = 0; k < 2; k++) {
            const double left = x + k * 210;
            const bool active = k == M->BikeSelect;
            bool over = zone(nl::ui::OwnBike + k, left, y + 140, 198, 52);
            rect(left, y + 140, 198, 52, active ? hue : over ? 0x234758 : Deep);
            word(k == 0 ? TEXT("自有电动车") : TEXT("共享电动车"), left + 99, y + 165, 18,
                 active ? BlueBlack : Ivory, true, 0.5);
        }
        rect(x, y + 208, 408, 178, Deep, 0.97);
        // Side elevation, with identical geometry for every shared bike.
        auto wheel = [&](double u) {
            double v = y + 322;
            for (int j = 0; j < 32; j++) {
                auto a = nl::front(j * nl::tau / 32.0), b = nl::front((j + 1) * nl::tau / 32.0);
                line(u + a.x * 25, v + a.z * 25, u + b.x * 25, v + b.z * 25, Pale, 5.0);
            }
            rect(u - 4, v - 4, 8, 8, Ivory);
        };
        wheel(c - 68);
        wheel(c + 68);
        line(c - 68, y + 322, c - 23, y + 322, hue, 9);
        line(c - 33, y + 322, c - 45, y + 277, hue, 11);
        line(c - 31, y + 322, c + 22, y + 322, hue, 8);
        line(c + 22, y + 322, c + 48, y + 286, hue, 10);
        line(c + 68, y + 322, c + 36, y + 253, hue, 5);
        line(c + 36, y + 253, c + 14, y + 253, Ivory, 5);
        rect(c - 74, y + 271, 47, 10, Ink);
        rect(c - 75, y + 270, 50, 6, Ivory);
        rect(c - 77, y + 284, 46, 24, hue);
        rect(c + 45, y + 265, 11, 8, Ivory);
        line(c - 84, y + 284, c - 78, y + 284, 0xff7968, 5);
        word(serial, x + 16, y + 231, 14, Pale, true);
        word(!valid ? TEXT("暂无空闲车辆")
             : live ? TEXT("使用中")
                    : Range(length),
             x + 391, y + 231, 15, Ivory, true, 1);
        word(roam    ? TEXT("无限续航")
             : known ? FString::Printf(TEXT("电量  %.0f%%"), std::ceil(pct))
                     : TEXT("扫码后查看电量"),
             x + 16, y + 365, 16, hue, true);
        word(own ? TEXT("无通行证") : TEXT("校内运营车"), x + 392, y + 365, 16, own ? 0xff9b75 : Ice, true, 1);
        const bool recovering = own && fleet.onQuest();
        FString state =
            own ? (recovering                     ? TEXT("偷渡回校")
                   : live                         ? TEXT("骑行中")
                   : roam || fleet.legal(*M->Sim) ? TEXT("已停放")
                                                  : TEXT("有被拖走的风险"))
                : FString::Printf(TEXT("共享电动车   /   %d 辆空闲"),
                                  FMath::Max(0, fleet.count(false) - (driving >= 0 && fleet.valid(driving) &&
                                                                              driving != nl::BikeFleet::own
                                                                          ? 1
                                                                          : 0)));
        word(state, x, y + 426, 23, Ivory, true, 0, 1.0, false, 408.0);
        const bool outside = !M->City.inCampusAt(pose.p, pose.h) && M->Sim->returnBike != id;
        const bool challenge = roam;
        word(recovering ? M->bReturnLater ? FString(TEXT("已暂停。按 R 恢复寻车导航。")) : M->QuestLine
             : roam     ? TEXT("免扫码，可在校内外骑行。按 Z 带车飞行。")
             : outside  ? TEXT("电动车仅限校内骑行，请步行进校取车。")
             : own      ? TEXT("仅限校内，停在 P 标记处或行政楼车库。")
                        : TEXT("仅限校内，扫码后才能查看电量。"),
             x, y + 464, 17, Pale, false, 0, 1.0, false, 408.0);
        const bool locate = M->bRide || M->Sim->metro.inside() || (!close && (!roam || recovering || outside));
        const bool dismount = driving >= 0 && (!roam || driving == id);
        const FString action = dismount              ? TEXT("停车下车")
                               : roam && !recovering ? own ? TEXT("骑上自有车") : TEXT("骑上共享车")
                               : locate              ? recovering ? TEXT("查看取车路线")
                                                       : outside  ? TEXT("导航进校找车")
                                                                  : TEXT("导航找车")
                               : own                 ? close ? TEXT("使用自有车") : TEXT("调来我的车")
                               : known && pct > 0.0  ? TEXT("解锁骑行")
                               : close               ? TEXT("打开扫码页")
                                                     : TEXT("调来共享车并打开扫码页");
        button(dismount ? nl::ui::Dismount : nl::ui::RideBike, x, y + 503, 408, 54, action, TEXT("Enter"),
               true);
        button(recovering ? nl::ui::RecoveryMap : nl::ui::LocateBike, x, y + 568, 196, 50,
               recovering ? TEXT("任务地图") : TEXT("查看位置"), TEXT("G"));
        if (roam && own)
            button(nl::ui::ToggleRecovery, x + 210, y + 568, 198, 50,
                   recovering ? TEXT("结束取车体验") : TEXT("偷渡回校"), TEXT("R"));
        else if (recovering && M->CanPauseRecovery())
            button(nl::ui::ToggleRecovery, x + 210, y + 568, 198, 50,
                   M->bReturnLater ? TEXT("继续取车") : TEXT("稍后取车"), TEXT("R"));
        else
            word(TEXT("←   →    切换车辆"), x + 408, y + 593, 16, Ice, false, 1);
        if (challenge) {
            button(nl::ui::GateChallenge, x, y + 634, 196, 50, TEXT("校门挑战"), TEXT("X"));
            button(nl::ui::ResumePlay, x + 210, y + 634, 198, 50, TEXT("收起手机"), TEXT("K"));
            word(TEXT("挑战从门外交接点开始，可按 X 强行入校。"), x, y + 711, 15, Ice, false, 0, 1, false,
                 408.0);
        } else
            button(nl::ui::ResumePlay, x, y + 640, 408, 52, TEXT("收起手机"), TEXT("K"));
    }
    if (M->ToastTime > 0 && !M->Toast.IsEmpty()) {
        const double width = std::min(W - 590.0, std::max(260.0, M->Toast.Len() * 18.5 + 56.0));
        rect(45, H - 105, width, 56, BlueBlack, 0.91);
        word(M->Toast, 66, H - 78, 17, Ivory, true, 0, 1, false, width - 42.0);
    }
}

void FFrame::drawTransitCard() {
#include "TransitCardHUD.inl"
}

} // namespace NingliuUI
