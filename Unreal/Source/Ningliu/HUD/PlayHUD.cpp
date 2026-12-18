#include "CampusHUDFrame.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"

namespace NingliuUI {
bool FFrame::drawAction() {
#include "ActionHUD.inl"
}

void FFrame::drawPlay() {
    constexpr double margin = 39.0;
    if (roam && M->Kit.active())
        return drawKit();
#include "CourtHUD.inl"
#include "FieldSportsHUD.inl"
#include "BusHUDText.inl"
#include "BusPassengerHUD.inl"
    if (M->bRide) {
        drawMetro(margin);
    } else {
        drawNavigation(margin);
        drawSpeed(margin);
    }
    rect(W - margin - 239, margin, 239, 51, BlueBlack, 0.83);
    word(M->Clock(), W - margin - 218, margin + 24, 22, Ivory, true);
    word(weather(), W - margin - 112, margin + 24, 17, Pale, true, 0.5);
    line(W - margin - 75, margin + 13, W - margin - 75, margin + 38, Pale, 1, 0.4);
    word(TEXT("Tab"), W - margin - 38, margin + 24, 16, Ivory, true, 0.5);
    drawSemesterHint();
#include "PassHUD.inl"
#include "TrackHUD.inl"
#include "FieldInvite.inl"
#include "PostureHint.inl"
#include "ContactHint.inl"
#include "FieldHint.inl"
    if (M->bGuide) {
        FString hint = M->Hint();
        double width = nl::clamp(16.0 * hint.Len() + 32.0, 163.0, 598.0);
        double cx = M->bRide ? C + 95.0 : C;
        rect(cx - width * 0.5, H - 91, width, 50, BlueBlack, 0.86);
        word(hint, cx, H - 67, 17, Ivory, true, 0.5, 1.0, false, width - 28.0);
    }
    toast();
}

void FFrame::drawMetro(double margin) {
    rect(margin, margin, 449, 98, BlueBlack, 0.84);
    rect(margin, margin, 5, 98, Sun);
    badge(TEXT("S8"), margin + 24, margin + 15, 45, 27, Sun, BlueBlack);
    word(TEXT("宁天线    /    ") + FString(M->Train->direction > 0 ? TEXT("往金牛湖") : TEXT("往长江大桥北")),
         margin + 84, margin + 28, 16, Ivory, true);
    word(M->RouteHint(), margin + 24, margin + 68, 24, Ivory, true, 0, 1, false, 402);
    double x = margin + 31, y = H - 108;
    rect(margin, H - 153, 440, 112, BlueBlack, 0.87);
    bool later = M->Train->target == 1;
    line(x + 22, y, x + 354, y, Pale, 2.0, 0.51);
    double a =
        M->Train->phase == nl::S8::Approaching ? nl::clamp(M->Train->time / M->Train->duration, 0.0, 1.0) : 1.0;
    double part = later ? 1.0 + a : a;
    if (M->Train->direction < 0)
        part = later ? 2.0 : 2.0 - a;
    if (M->Train->phase == nl::S8::Closing || M->Train->phase == nl::S8::Departing)
        part = later ? 2.0 : 1.0;
    line(x + 22, y, x + 22 + 166 * part, y, Sun, 3.0);
    const TCHAR* stations[] = {TEXT("高新开发区"), TEXT("信息工程大学"), TEXT("卸甲甸")};
    for (int j = 0; j < 3; j++) {
        double u = x + 22 + 166 * j;
        bool highlight = j == (later ? 2 : 1);
        rect(u - 5, y - 5, 10, 10, highlight ? Sun : Pale);
        word(stations[j], u, y + 32, 17, highlight ? Sun : Ivory, highlight, 0.5);
    }
    diamond(x + 22 + 166 * part, y, 10, Sun);
}

void FFrame::drawNavigation(double margin) {
    double x = margin, y = margin;
    rect(x, y, 395, 94, BlueBlack, 0.84);
    rect(x, y, 4, 94, roam ? Ice : Sun);
    const bool geared = roam && M->Kit.active();
    word(geared ? TEXT("自由漫游     /     沙盒")
         : M->TrackingRecovery() ? TEXT("支线   /   偷渡回校")
         : roam                ? TEXT("自由漫游     /     Q 装备与出行")
         : M->StoryLive()      ? TEXT("B  来信    /    ") + M->StoryLabel()
                               : FString(TEXT("九月五日   /   新生报到")),
         x + 21, y + 24, 16, roam ? Ice : Sun, true);
    const int park = M->Goal.ParkingPost;
    const bool parking = M->Goal.IsSet && park >= 0 && park < int(M->City.guards.size()) &&
                         (M->Bikes.valid(driving) || M->HasTransfer());
    const bool atBay = parking && M->AtStop();
    word(geared && !M->Goal.IsSet ? (M->Kit.contest > 0 ? TEXT("击中浮靶  ·  每枚 100 分")
                                  : M->Kit.mounted() ? TEXT("鼠标转向瞄准   ·   V 切换视角")
                                  : M->Damage.sites.empty() ? TEXT("G  开始浮靶挑战")
                                  : TEXT("End  查看损坏并修复"))
         : parking ? atBay              ? TEXT("已到换乘点，停稳后按 F 步行")
                   : M->HasTransfer() ? TEXT("沿橙线停车，再沿蓝线步行")
                                      : TEXT("沿橙线到门内蓝色 P 区")
                 : M->QuestLine,
         x + 21, y + 61, 21, Ivory, true, 0, 1, false, 351.0);
    double mw = 268.0, mh = 183.0, my = H - margin - mh;
    rect(x - 3, my - 41, mw + 6, mh + 44, BlueBlack, 0.91);
    word(M->AreaName(), x + 11, my - 21, 17, Ivory, true, 0, 1, false, mw - 62);
    word(TEXT("M"), x + mw - 12, my - 21, 15, Sun, true, 1);
    localMap(x, my, mw, mh, pose.p,
             M->TrackingRecovery() ? nl::clamp(M->RouteLength * 1.79, 53.0, 440.0)
             : parking             ? nl::clamp(M->RouteLength * 3.2, 58.0, 460.0)
             : driving >= 0        ? 660.0
             : M->StationPath >= 0 ? 133.0
                                   : 345.0,
             false);
    const bool nearReader = driving < 0 && M->City.gateAt(pose, 3.85) >= 0;
    if (M->bGuide && !M->Bikes.toss.active() && M->Goal.IsSet && !M->bFoundBike && !nearReader && !atBay &&
        M->Sim->returnBike < 0) {
        auto& goal = M->Goal;
        double dist = M->Route.size() > 1 ? M->RouteLength : (goal.Location - pose.p).len();
        FVector2D pos = FVector2D::ZeroVector;
        // On the outside, point at the walk round the fence instead of inviting
        // the player to reach through it to the bike on the other side.
        const bool around =
            M->Bikes.stage == 3 && driving < 0 && !M->City.inCampusAt(pose.p, pose.h) && M->Route.size() > 2;
        nl::V destination = goal.Location;
        if (around)
            for (size_t j = 1; j < M->Route.size(); ++j) {
                destination = M->Route[j];
                dist = (destination - pose.p).len();
                if (dist > 2.1)
                    break;
            }
        bool projected = M->PC() && M->PC()->ProjectWorldLocationToScreen(
                                        FNLScene::World(destination, goal.Height + 2.23), pos, true);
        double u = pos.X / s, v = pos.Y / s;
        if (!projected) {
            double a = nl::turn((destination - pose.p).yaw() - M->ViewYaw);
            u = a > 0 ? W - 114.0 : 114.0;
            v = Y;
        }
        u = nl::clamp(u, 123.0, W - 123.0);
        v = nl::clamp(v, 198.0, H - 282.0);
        diamond(u, v, 11.0, Sun);
        FString label = (around ? FString(TEXT("绕行校门")) : goal.Label) + TEXT("   ") + Range(dist);
        double w = FMath::Clamp(label.Len() * 15.8, 126.0, 239.0);
        rect(u - w / 2, v - 57, w, 32, BlueBlack, 0.87);
        word(label, u, v - 42, 16, Ivory, true, 0.5, 1.0, false, w - 12.0);
    }
}

void FFrame::drawSpeed(double margin) {
    if (M->Flight.flying) {
        double a = W - margin - 208.0;
        rect(a, H - 174, 208, 134, BlueBlack, 0.91);
        word(TEXT("飞行高度"), a + 16, H - 149, 16, Ice, true);
        word(FString::Printf(TEXT("%.1f m"), pose.h), a + 16, H - 111, 29, Ivory, true);
        line(a + 16, H - 87, a + 192, H - 87, Ice, 1.0, 0.55);
        word(FString::Printf(TEXT("巡航 %.1f m/s"), M->Flight.speed), a + 16, H - 64, 16, Ice, true);
    } else if (driving >= 0) {
        auto& car = M->Sim->cars[driving];
        double anchor = W - margin - 192.0;
        if (M->Bikes.valid(driving)) {
            bool mine = driving == nl::BikeFleet::own;
            bool pushing = M->Bikes.pushing(*M->Sim);
            const double pct = M->Bikes.charge(driving);
            const uint32 tint = pct <= 8.0 ? 0xff946b : mine ? Sun : Ice;
            rect(anchor, H - 194, 192, 36, BlueBlack, 0.92);
            word(pushing ? TEXT("推行中")
                 : mine  ? TEXT("自有车")
                         : TEXT("共享车"),
                 anchor + 17, H - 177, 15, tint, true);
            if (roam && !pushing)
                word(TEXT("无限续航"), anchor + 174, H - 177, 15, Ice, true, 1);
            else if (!pushing) {
                rect(anchor + 86, H - 180, 39, 8, Pale, 0.2);
                rect(anchor + 86, H - 180, 39 * pct / 100.0, 8, tint);
                word(FString::Printf(TEXT("%.0f%%"), std::ceil(pct)), anchor + 174, H - 177, 15, Ivory, true,
                     1);
            } else
                word(TEXT("电机关闭"), anchor + 174, H - 177, 14, Pale, false, 1);
        }
        rect(anchor, H - 157, 192, 117, BlueBlack, 0.82);
        word(FString::Printf(TEXT("%03d"), int(std::round(std::abs(car.speed) * 3.6))), anchor + 16, H - 109,
             54, Ivory, true);
        word(TEXT("km/h"), anchor + 174, H - 96, 15, Pale, true, 1);
        line(anchor + 17, H - 74, anchor + 175, H - 74, White, 2.0, 0.4);
        line(anchor + 17, H - 74, anchor + 17 + 158 * nl::clamp(std::abs(car.speed) / 33.0, 0.0, 1.0), H - 74,
             Sun, 3.0);
        word(car.sunk           ? TEXT("落水")
             : car.air          ? TEXT("腾空")
             : car.speed < -0.2 ? TEXT("倒车中")
             : car.braking      ? TEXT("制动")
             : car.speed > 0.1  ? TEXT("前进中")
                                : TEXT("已停稳"),
             anchor + 17, H - 55, 14, Sun, true);
        word(car.type == nl::Type::Sedan     ? TEXT("轿车")
             : car.type == nl::Type::Scooter ? TEXT("电动车")
                                             : TEXT("小公交"),
             anchor + 174, H - 55, 14, Pale, false, 1.0);
    }
}

} // namespace NingliuUI
