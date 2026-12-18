#include "CampusHUDFrame.h"

namespace NingliuUI {
void FFrame::drawKit() {
    const auto& k = M->Kit;
    const auto& rig = k.rig;
    const auto& gun = k.spec();
    const bool cool = k.reload > 0;
    constexpr double margin = 39;
    drawNavigation(margin);
    const uint32 colour = k.hitMarker > 0                                                  ? Sun
                          : k.sight.kind == nl::ImpactKind::Vehicle || k.sight.person >= 0 ? Ice
                                                                                           : Ivory;
    if (k.confirmation > 0 && k.contest <= 0)
        word(UTF8_TO_TCHAR(k.feedback), C, Y - 48, 16, Amber, true, .5, nl::clamp(k.confirmation * 5, 0, 1),
             true);
    const bool ready = !k.tank() || std::abs(nl::turn(M->ViewYaw - rig.turret)) < .09;
    const double gap = (k.mounted() ? 12. : 8.) + k.recoil * 10. - k.zoom * 2;
    rect(C - 2, Y - 2, 4, 4, colour);
    for (double side : {-1., 1.}) {
        for (double axis : {0., 1.}) {
            const double dx = axis * side, dy = (1 - axis) * side;
            for (int pass = 0; pass < 2; ++pass)
                line(C + dx * gap, Y + dy * gap, C + dx * (gap + 12), Y + dy * (gap + 12),
                     pass ? ready ? colour : Sun : Ink, pass ? 2 : 4, pass ? .96 : .55);
        }
        if (k.hitMarker > 0)
            for (double sign : {-1., 1.})
                line(C + side * 9, Y + sign * 9, C + side * 20, Y + sign * 20, Sun, 3);
    }
    if (!ready)
        word(TEXT("炮塔转向中"), C, Y + 44, 15, Sun, true, .5, 1, true);
    else if (k.mounted() || k.zoom > .3)
        word(k.sight.hit() ? FString::Printf(TEXT("%.0f m"), k.range) : TEXT("—"), C, Y + 45, 15, colour, true,
             .5, 1, true);
    if (k.mounted()) {
        const double z = std::fmod(FMath::RadiansToDegrees(M->ViewYaw) + 360, 360);
        fade(C - 172, margin, 172, 56, BlueBlack, 0, .82);
        fade(C, margin, 172, 56, BlueBlack, .82, 0);
        const TCHAR* compass[] = {TEXT("北"), TEXT("东北"), TEXT("东"), TEXT("东南"),
                                  TEXT("南"), TEXT("西南"), TEXT("西"), TEXT("西北")};
        for (int i = -5; i <= 5; ++i) {
            const double yaw = std::round(z / 10) * 10 + i * 10;
            const double x = C + (yaw - z) * 2.54;
            line(x, margin + 4, x, margin + 11, Pale, 1, .65);
        }
        word(FString::Printf(TEXT("%s   %03d°"), compass[int((z + 22.5) / 45) % 8], int(z)), C, margin + 32, 19,
             Ice, true, .5);
        rect(C - 3, margin, 6, 9, Sun);
    }
    const double left = W - margin - 286, bottom = H - margin;
    rect(left, margin, 286, 64, BlueBlack, .87);
    word(M->Clock(), left + 21, margin + 30, 20, Ivory, true);
    word(weather(), left + 121, margin + 30, 17, Ice, true, .5);
    word(TEXT("Q   装备"), left + 264, margin + 30, 17, Sun, true, 1);
    if (k.contest > 0 || k.summary > 0) {
        rect(left, margin + 70, 286, 91, BlueBlack, .91);
        word(k.contest > 0 ? FString::Printf(TEXT("浮靶挑战   %02d s"), int(std::ceil(k.contest)))
                           : TEXT("挑战结束"),
             left + 18, margin + 92, 17, Ice, true);
        word(FString::Printf(TEXT("%04d"), k.points), left + 18, margin + 132, 31, Ivory, true);
        word(FString::Printf(TEXT("最佳   %d"), k.best), left + 268, margin + 134, 15, Amber, true, 1);
        rect(left, margin + 157, 286 * k.contest / 45, 4, Sun);
    }
    if (k.mounted()) {
        rect(left, bottom - 208, 286, 61, BlueBlack, .87);
        word(FString::Printf(TEXT("%03d  km/h"), int(rig.velocity.len() * 3.6)), left + 20, bottom - 179, 22,
             Ivory, true);
        word(rig.blocked  ? TEXT("前方受阻")
             : k.tank()   ? TEXT("履带驱动")
             : rig.landed ? TEXT("已着陆")
                          : FString::Printf(TEXT("高度 %.0f m"), pose.h),
             left + 266, bottom - 178, 16, rig.blocked ? Sun : Ice, true, 1);
    }
    rect(left, bottom - 141, 286, 141, BlueBlack, .92);
    rect(left, bottom - 141, 5, 141, Sun);
    word(UTF8_TO_TCHAR(gun.name), left + 20, bottom - 113, 21, Ivory, true);
    word(FString::Printf(TEXT("%02d"), k.ammo()), left + 19, bottom - 65, 41, cool ? Sun : White, true);
    word(FString::Printf(TEXT("/  %02d"), gun.capacity), left + 87, bottom - 57, 18, Pale, true);
    word(cool ? FString::Printf(TEXT("装填 %.1fs"), k.reload) : TEXT("就绪"), left + 266, bottom - 59, 17,
         cool ? Sun : Ice, true, 1);
    const double rack = 247. / gun.capacity;
    for (int i = 0; i < gun.capacity; ++i) {
        rect(left + 20 + i * rack, bottom - 26, rack - 1.8, 7, Pale, .22);
        const double t = cool           ? nl::clamp((1 - k.reload / gun.reload) * gun.capacity - i, 0, 1)
                         : i < k.ammo() ? 1.
                                        : 0.;
        if (t > 0)
            rect(left + 20 + i * rack, bottom - 26, (rack - 1.8) * t, 7, cool ? Sun : Ice);
    }
    if (M->bGuide) {
        const double width = FMath::Min(674., W - 690);
        rect(C - width * .5, H - 116, width, 77, BlueBlack, .84);
        word(k.mounted() ? TEXT("左键 开火     右键 瞄准     R 换弹     G 浮靶     F 离开")
                         : TEXT("左键 开火     右键 瞄准     R 换弹     G 浮靶     F 收起"),
             C, H - 94, 17, Ivory, true, .5, 1, false, width - 25);
        word(k.heli()   ? TEXT("空格 / Ctrl 升降     A / D 侧飞     Shift 加速     V 切视角")
             : k.tank() ? TEXT("A / D 转向     空格 刹车     Shift 加速     V 切视角")
                        : TEXT("6 手枪     7 步枪     8 RPG     9 坦克     − 直升机     End 修复"),
             C, H - 62, 15, Ice, false, .5, 1, false, width - 23);
    }
    toast();
}
} // namespace NingliuUI
