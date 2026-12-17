#include "CampusHUDFrame.h"
#include "Engine/Texture2D.h"
#include "Misc/ConfigCacheIni.h"

namespace NingliuUI {
namespace {
const FString& TitleCredit() {
    static const FString label = [] {
        FString version;
        GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"),
                           version, GGameIni);
        const FString credit = TEXT("航拍手记     /     华灯初上");
        return version.IsEmpty() ? credit : credit + TEXT("     ·     v") + version;
    }();
    return label;
}
}
void FFrame::drawHome() {
    rect(0, 0, W, H, BlueBlack);
    if (auto* cover = M->Scene.Texture(TEXT("LocalPhotos/27.jpg"))) {
        double aspect = double(cover->GetSizeX()) / cover->GetSizeY();
        double k = 1.0 + 0.024 * (1.0 - std::cos(M->Seconds * 0.115));
        double uw = std::min(1.0, (W / H) / aspect) / k, uh = std::min(1.0, aspect / (W / H)) / k;
        pic(cover, 0, 0, W, H, (1.0 - uw) * 0.41, (1.0 - uh) * 0.48, uw, uh);
    }
    fade(0, 0, W * 0.61, H, 0x01101d, 0.89, 0.0);
    fade(0, H * 0.46, W, H * 0.54, 0x03111b, 0, 0.84, true);
    const double x = std::max(81.0, W * 0.076), y = Y - 247;
    badge(TEXT("S8"), x, 53, 49, 31, Sun, Ink);
    word(TEXT("南 京    /    江 北 新 区"), x + 69, 68, 17, Ivory, true);
    word(TEXT("2026    09.05"), W - x, 68, 18, Ivory, true, 1.0);
    line(x, 108, W - x, 108, White, 1.0, 0.27);
    word(TEXT("宁 六 路"), x - 3, y + 42, 77, Ivory, true);
    word(TEXT("219"), x - 9, y + 155, 175, Sun, true);
    word(TEXT("号"), x + 326, y + 190, 60, Ivory, true);
    line(x, y + 274, x + 47, y + 274, Sun, 3.0);
    word(TEXT("南京信息工程大学"), x + 65, y + 274, 23, Ivory, true);
    word(TEXT("NANJING     /     NUIST"), x + 65, y + 307, 13, Pale, true);
    TArray<TPair<int, FString>> opts;
    if (M->bHasSave)
        opts.Emplace(nl::ui::ContinueJourney, TEXT("继续旅程"));
    opts.Emplace(nl::ui::NewProfile, TEXT("新生报到"));
    opts.Emplace(nl::ui::StartRoaming, TEXT("自由漫游"));
    opts.Emplace(nl::ui::Handbook, TEXT("手册  F1"));
    opts.Emplace(nl::ui::QuitGame, TEXT("退出"));
    double top = H - 133;
    for (int i = 0; i < opts.Num(); i++) {
        double left = x + i * 167.0;
        auto& p = opts[i];
        bool active = M->PageChoice == p.Key;
        bool over = zone(p.Key, left, top, 156, 57);
        rect(left, top, 156, 57, active ? Sun : over ? Ivory : Ink, active || over ? 1.0 : 0.77);
        if (!active && !over)
            rect(left, top + 56, 156, 1, White, 0.24);
        word(p.Value, left + (active ? 60.0 : 78.0), top + 27.5, 20, active || over ? BlueBlack : Ivory, true,
             0.5);
        if (active)
            arrow(left + 123, top + 28.5, false, Ink, 20, 2.2);
    }
    const bool showError = M->ToastTime > 0 && M->Toast.Contains(TEXT("读取"));
    word(showError ? M->Toast : TEXT("方向键   选择        Enter   确认"), x, H - 42, showError ? 16 : 14,
         showError ? Sun : Pale);
    word(TitleCredit(), W - x, H - 42, 15, Pale, false, 1.0, 1.0, true);
}

void FFrame::drawProfile() {
    double x = std::max(70.0, W * 0.054), panel = x + 454.0, y = Y - 363.0;
    rect(0, 0, panel, H, BlueBlack, 0.955);
    fade(panel, 0, 180, H, BlueBlack, 0.955, 0.0);
    badge(TEXT("S8"), x, y + 1, 51, 31, Sun, BlueBlack);
    word(TEXT("2026 级     /     报到登记"), x + 72, y + 16, 17, Ice, true);
    word(TEXT("你的新学期"), x - 1, y + 80, 48, Ivory, true);
    word(TEXT("从高新开发区出发，下一站是信息工程大学。"), x, y + 133, 17, Pale);
    const TCHAR* keys[] = {TEXT("姓名"), TEXT("人物"), TEXT("外套"), TEXT("长裤"),
                           TEXT("发色"), TEXT("背包"), TEXT("眼镜"), TEXT("学院")};
    const TCHAR* jackets[] = {TEXT("深海蓝"), TEXT("赭红"), TEXT("薄荷绿"), TEXT("杏黄"),
                              TEXT("浅银灰"), TEXT("炭黑"), TEXT("湖蓝"),   TEXT("丁香紫")};
    const TCHAR* pants[] = {TEXT("靛蓝"), TEXT("岩灰"), TEXT("墨绿"), TEXT("卡其")};
    const TCHAR* hair[] = {TEXT("自然黑"), TEXT("深咖"), TEXT("蓝黑"), TEXT("栗棕")};
    const TCHAR* bags[] = {TEXT("焦糖棕"), TEXT("树绿"), TEXT("藏青"),
                           TEXT("麦黄"),   TEXT("蓝灰"), TEXT("不背包")};
    const auto& p = M->Person;
    FString values[] = {p.Name,
                        p.Gender == 1 ? TEXT("女生") : TEXT("男生"),
                        jackets[p.Jacket],
                        pants[p.Pants],
                        hair[p.Hair],
                        bags[p.Bag],
                        p.Glasses ? TEXT("佩戴") : TEXT("不戴"),
                        M->CollegeName()};
    for (int i = 0; i < 8; i++) {
        double v = y + 175 + i * 54;
        bool a = i == M->Section;
        if (a) {
            rect(x - 15, v, 439, 50, Deep, 0.96);
            rect(x - 15, v, 3, 50, Sun);
        }
        line(x, v + 51, x + 408, v + 51, White, 1, 0.14);
        word(keys[i], x + 3, v + 24, 18, a ? Ivory : Pale, a);
        word(values[i], x + 243, v + 24, 19, Ivory, true, 0.5, 1.0, false, 218.0);
        if (i) {
            for (int j = 0; j < 2; j++) {
                int action = (j == 0 ? nl::ui::ProfilePrevious : nl::ui::ProfileNext) + i;
                double pos = x + (j ? 389.0 : 95.0);
                bool over = zone(action, pos - 24, v, 48, 50);
                if (over)
                    rect(pos - 21, v + 4, 42, 42, Sun);
                double u = j ? 1.0 : -1.0;
                uint32 col = over ? Ink : a ? Sun : Pale;
                line(pos - 4 * u, v + 17, pos + 3 * u, v + 24, col, 2.0);
                line(pos + 3 * u, v + 24, pos - 4 * u, v + 31, col, 2.0);
            }
            zone(nl::ui::ProfileNext + i, x + 120, v, 242, 50);
        } else {
            bool over = zone(nl::ui::ProfileNext, x + 78, v, 332, 50);
            word(TEXT("N"), x + 388, v + 24, 16, over ? White : Sun, true, 0.5);
        }
    }
    button(nl::ui::Title, x - 13, y + 644, 123, 58, TEXT("返回"), TEXT("Esc"));
    button(nl::ui::BeginJourney, x + 122, y + 644, 301, 58, TEXT("搭乘 S8 出发"), TEXT("Enter"), true);
    word(TEXT("↑ ↓   切换项目      ← →   选择      N   修改姓名"), x, y + 733, 15, Pale);
    if (M->bConfirmJourney) {
        M->Clicks.Reset();
        rect(0, 0, W, H, BlueBlack, 0.77);
        rect(C - 312, Y - 133, 624, 266, Deep);
        rect(C - 312, Y - 133, 624, 4, Sun);
        word(TEXT("重新开始报到？"), C - 271, Y - 78, 30, Ivory, true);
        word(M->ConfirmMessage.IsEmpty() ? FString(TEXT("上次旅程将备份到本机，已拍的照片仍会保留。"))
                                         : M->ConfirmMessage,
             C - 271, Y - 12, 19, Pale, false, 0, 1, false, 542.0);
        button(nl::ui::CancelRestart, C - 271, Y + 43, 258, 56, TEXT("返回登记"), TEXT("Esc"),
               M->PageChoice == nl::ui::CancelRestart);
        button(nl::ui::ConfirmRestart, C + 13, Y + 43, 258, 56, TEXT("开始新旅程"),
               M->PageChoice == nl::ui::ConfirmRestart ? FString(TEXT("Enter")) : FString(),
               M->PageChoice == nl::ui::ConfirmRestart);
    }
}

} // namespace NingliuUI
