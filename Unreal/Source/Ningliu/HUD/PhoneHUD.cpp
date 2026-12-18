#include "CampusHUDFrame.h"
#include "CampusFrames.h"
#include "Engine/Texture2D.h"
#include "Misc/Paths.h"

namespace NingliuUI {
namespace {
const TCHAR* QualityLabel(int Index) {
    const TCHAR* Names[] = {TEXT("流畅"), TEXT("均衡"), TEXT("精细")};
    return Names[FMath::Clamp(Index, 0, 2)];
}
}
void FFrame::drawPhoneOrPause() {
    bool phone = page == ENLPage::Phone;
    rect(0, 0, W, H, BlueBlack, 0.31);
    fade(W - 800, 0, 341, H, BlueBlack, 0, 0.86);
    rect(W - 460, 0, 460, H, BlueBlack, 0.95);
    double x = W - 418, y = Y - 348;
    if (phone) {
        word(M->Clock(), x, y + 11, 42, Ivory, true);
        word(weather() + TEXT("    /    ") + M->AreaName(), W - 42, y + 22, 17, Ice, true, 1, 1, false, 234);
        word(M->Person.Name + TEXT("     ·     ") + M->CollegeName(), x, y + 75, 18, Pale);
        line(x, y + 108, W - 42, y + 108, Pale, 1, 0.34);
        button(nl::ui::Contacts, x, y + 128, 181, 44, TEXT("室友邀约"), TEXT("N"), true);
        if (!M->bRide && !M->Line.state.aboard && !M->Flight.flying && M->Sim->driving < 0)
            button(nl::ui::Postures, x + 195, y + 128, 181, 44, TEXT("日常动作"), TEXT("中键"));
        if (roam) {
            word(TEXT("主线进度保留，随时可以回去。"), x, y + 197, 18, Ivory);
            button(nl::ui::Journal, x, y + 220, 181, 44, TEXT("校园手记"), TEXT("I"));
            button(nl::ui::Observation, x + 195, y + 220, 181, 44, TEXT("气象笔记"), TEXT("O"));
        } else {
            if (M->StoryLive()) {
                word(M->StoryTask(), x, y + 188, 17, Ivory, true, 0, 1.0, false, 376.0);
                button(nl::ui::Letters, x, y + 212, 376, 45, M->StoryLabel(), TEXT("B"), true);
            } else {
                word(TEXT("到哪啦？我们在气象楼南边的广场。"), x, y + 198, 18, Ivory);
                word(M->LateForPhoto() ? TEXT("别急，我们等你到了再拍。") : TEXT("17:30 之前到，等你拍合影！"),
                     x, y + 234, 18, Pale);
            }
        }
        button(nl::ui::OpenMap, x, y + 279, 181, 54, TEXT("地图"), TEXT("M"), true);
        button(nl::ui::Camera, x + 195, y + 279, 181, 54, TEXT("相机"), TEXT("P"));
        button(nl::ui::Album, x, y + 345, 181, 54, TEXT("校园相册"), TEXT("G"));
        button(nl::ui::ToggleSandbox, x + 195, y + 345, 181, 54, roam ? TEXT("返回旅程") : TEXT("自由漫游"),
               TEXT("F5"));
        if (roam) {
            button(nl::ui::NextWeather, x, y + 421, 181, 48,
                   TEXT("天气   ") + FString(WeatherLabel(M->WeatherMode)), TEXT("B"));
            button(nl::ui::PauseClock, x + 195, y + 421, 181, 48,
                   M->Sim->clockRate > 0 ? TEXT("暂停时间") : TEXT("恢复时间"), TEXT("0"));
            button(nl::ui::TwoHoursEarlier, x, y + 481, 181, 48, TEXT("减两小时"));
            button(nl::ui::TwoHoursLater, x + 195, y + 481, 181, 48, TEXT("加两小时"), TEXT("T"));
            for (int j = 0; j < 3; j++)
                button(nl::ui::SpawnCar + j, x + 128 * j, y + 541, 120, 49,
                       j == 0   ? TEXT("轿车")
                       : j == 1 ? TEXT("小公交")
                                : TEXT("电动车"));
        } else {
            button(nl::ui::Bikes, x, y + 419, 181, 55, TEXT("电动车"), TEXT("K"));
            button(nl::ui::SaveJourney, x + 195, y + 419, 181, 55, TEXT("保存旅程"), TEXT("F6"));
            button(nl::ui::Journal, x, y + 486, 181, 49,
                   FString::Printf(TEXT("手记 %02d/16"), M->Journal.unlocked()), TEXT("I"));
            button(nl::ui::Observation, x + 195, y + 486, 181, 49, TEXT("气象笔记"), TEXT("O"));
            const auto& pass = M->Sim->metro;
            word(pass.inside()       ? TEXT("S8   /   已进站     ") + M->TripStation(pass.origin)
                 : pass.journeys > 0 ? TEXT("S8   /   ") + M->TripStation(pass.lastOrigin) + TEXT("  →  ") +
                                           M->TripStation(pass.lastExit)
                                     : FString::Printf(TEXT("今天已拍 %d 张照片"), M->PhotoCount),
                 x, y + 561, 17, Pale, false, 0, 1.0, false, 376.0);
        }
        button(nl::desk::Open, x + 195, y + 596, 181, 37, TEXT("我的学期"), TEXT("="), true);
        if (!roam && M->Record.count()) {
            word(FString::Printf(TEXT("警告 %d 次    笔录 %d 次"), M->Record.school, M->Record.visits), x,
                 y + 604, 15, Amber, true, 0, 1.0, false, 181.0);
            word(FString::Printf(TEXT("最近一次    %02d:%02d"), int(M->Record.when) / 60,
                                 int(M->Record.when) % 60),
                 x, y + 623, 14, Pale);
        } else {
            word(FString::Printf(TEXT("校园卡  ¥%.2f"), M->Semester.card.balance / 100.0), x, y + 615, 17, Ice,
                 true, 0, 1.0, false, 181.0);
        }
        button(nl::ui::TransitCard, x, y + 640, 106, 56, TEXT("交通卡"));
        button(nl::ui::Bag, x + 117, y + 640, 147, 56, TEXT("随身物品"), TEXT("F3"));
        button(nl::ui::ResumePlay, x + 275, y + 640, 101, 56, TEXT("收起"));
    } else {
        word(TEXT("暂停"), x, y + 9, 44, Ivory, true);
        word(M->Clock() + TEXT("    /    ") + M->AreaName(), W - 42, y + 19, 17, Ice, true, 1.0, 1.0, false,
             243.0);
        word(roam ? TEXT("自由漫游    /    不会覆盖主线存档") : M->QuestLine, x, y + 78, 18, Pale, false, 0, 1,
             false, 373);
        button(nl::ui::ResumePlay, x, y + 122, 376, 55, TEXT("继续"), TEXT("Esc"), true);
        button(nl::ui::OpenMap, x, y + 189, 181, 49, TEXT("地图"), TEXT("M"));
        button(nl::ui::Handbook, x + 195, y + 189, 181, 49, TEXT("操作手册"), TEXT("F1"));
        button(nl::ui::ToggleSandbox, x, y + 250, 181, 49, roam ? TEXT("返回旅程") : TEXT("自由漫游"),
               TEXT("F5"));
        button(roam ? nl::ui::Roam : nl::ui::SaveJourney, x + 195, y + 250, 181, 49,
               roam ? TEXT("漫游选项") : TEXT("存档"));
        word(TEXT("画面、声音与视角"), x, y + 347, 21, Ice, true);
        if (!M->Damage.sites.empty())
            button(nl::ui::Repairs, x + 195, y + 321, 181, 47,
                   FString::Printf(TEXT("报修  ·  %d 处"), int(M->Damage.sites.size())), TEXT("End"));
        button(nl::ui::NextQuality, x, y + 381, 181, 48, TEXT("画质   ") + FString(QualityLabel(M->Quality)));
        button(nl::ui::ToggleFullscreen, x + 195, y + 381, 181, 48, TEXT("全屏"), TEXT("F11"));
        button(nl::ui::NextVolume, x, y + 441, 181, 48,
               FString::Printf(TEXT("音量   %.0f%%"), 100 * M->SoundVolume));
        button(nl::ui::ToggleMusic, x + 195, y + 441, 181, 48,
               M->bMusic ? TEXT("音乐    开") : TEXT("音乐    关"));
        button(nl::ui::ToggleGuide, x, y + 501, 181, 48, M->bGuide ? TEXT("引导    开") : TEXT("引导    关"));
        button(nl::ui::ToggleHUD, x + 195, y + 501, 181, 48, M->bHUD ? TEXT("界面    开") : TEXT("界面    关"));
        button(nl::ui::LookSlower, x, y + 561, 52, 48, TEXT("－"));
        button(nl::ui::LookFaster, x + 324, y + 561, 52, 48, TEXT("＋"));
        const bool resetHot = zone(nl::ui::ResetLook, x + 60, y + 561, 256, 48);
        rect(x + 60, y + 561, 256, 48, resetHot ? Ivory : Deep);
        word(FString::Printf(TEXT("视角灵敏度    %d%%"), M->LookPercent), x + 188, y + 582, 17,
             resetHot ? Ink : Ivory, true, 0.5);
        rect(x + 60, y + 605, 256, 4, Ink);
        rect(x + 60, y + 605, 256 * (M->LookPercent - 50) / 250.0, 4, Sun);
        word(TEXT("← → 调整    Shift 微调    点击数值恢复 100%"), x + 188, y + 625, 14, Pale, false, 0.5);
        button(nl::ui::SaveAndGoHome, x, y + 644, 181, 52, TEXT("回到标题"));
        button(nl::ui::QuitGame, x + 195, y + 644, 181, 52, TEXT("退出"), TEXT("F10"));
    }
    toast();
}

void FFrame::drawAlbum() {
    rect(0, 0, W, H, BlueBlack);
    const auto i = M->AlbumIndex;
    const int jPhoto = i - M->AlbumFiles.Num();
    const bool personal = M->AlbumFiles.IsValidIndex(i);
    auto* photo = personal ? M->PersonalPhoto.Get() : M->AerialPhoto.Get();
    if (photo) {
        double aspect = double(photo->GetSizeX()) / photo->GetSizeY(),
               w = std::min(W - 230, (H - 175) * aspect), h = w / aspect;
        pic(photo, C - w / 2, Y - h / 2 + 5, w, h);
    }
    const bool group = personal && M->AlbumFiles[i].EndsWith(TEXT("-group.png"));
    const bool newsPhoto = personal && M->AlbumFiles[i].EndsWith(TEXT("-issue.png"));
    const bool friendsPhoto = personal && M->AlbumFiles[i].EndsWith(TEXT("-friends.png"));
    if (!photo)
        word(TEXT("无法读取这张相片，按左右键继续浏览。"), C, Y, 22, Pale, false, 0.5);
    word(personal ? TEXT("我的照片") : TEXT("航拍手记"), 56, 49, 29, Ivory, true);
    word(personal ? (newsPhoto      ? TEXT("校园小报     /     创刊号")
                     : friendsPhoto ? TEXT("南信大     /     好友同框")
                     : group        ? TEXT("气象楼南广场     /     室友合影")
                                    : TEXT("南信大     /     旅途随拍"))
                  : FString::Printf(TEXT("南信大     /     校园实拍     ·     %02d   /   %02d"), jPhoto + 1,
                                    M->AerialCount),
         236, 52, 17, Pale);
    button(nl::ui::CloseAlbum, W - 207, 24, 154, 50, TEXT("返回"), TEXT("Esc"));
    for (int j = 0; j < 2; j++) {
        double u = j ? W - 68 : 68;
        bool a = zone(j ? nl::ui::NextPhoto : nl::ui::PreviousPhoto, u - 35, Y - 100, 70, 200);
        arrow(u, Y, j == 0, a ? Sun : Ivory, 37, 3.0);
    }
    word(FString::Printf(TEXT("%02d    /    %02d"), i + 1, M->AlbumTotal()), C, H - 44, 21, Ivory, true, 0.5);
    word(TEXT("←  →   切换相片"), 54, H - 44, 16, Pale);
}

void FFrame::drawPhoto() {
    if (M->bTest && !M->bHUD)
        return;
    double d = 64.0, k = 42.0;
    for (int i = 0; i < 4; i++) {
        double dx = (i % 2) ? -1.0 : 1.0, dy = i > 1 ? -1.0 : 1.0;
        double x = dx < 0 ? W - d : d, y = dy < 0 ? H - d : d;
        line(x, y, x + dx * k, y, Ivory, 2, 0.92);
        line(x, y, x, y + dy * k, Ivory, 2, 0.92);
    }
    line(C - 11, Y, C + 11, Y, Ivory, 1.3, 0.63);
    line(C, Y - 11, C, Y + 11, Ivory, 1.3, 0.63);
    word(M->Portrait()       ? TEXT("校园相机    /    人像")
         : !M->bPausedStory  ? TEXT("校园相机")
         : M->QuestStep >= 3 ? TEXT("室友合影    /    重拍")
                             : TEXT("新生合影    /    气象楼"),
         d + 15, d + 30, 22, Ivory, true, 0, 1, true);
    if (M->CanPhotoStreet()) {
        rect(d + 15, d + 57, 185, 34, BlueBlack, 0.78);
        word(M->bQuietPhoto ? TEXT("C    显示路人与车流") : TEXT("C    隐藏路人与车流"), d + 107.5, d + 74, 16,
             Ice, true, 0.5);
    }
    word(FString::Printf(TEXT("%.0f°    /    %s"), M->PhotoFov, *M->Clock()), W - d - 15, d + 30, 18, Ivory,
         true, 1, 1, true);
    if (!M->PhotoProblem.IsEmpty()) {
        rect(C - 362, H - 136, 724, 92, BlueBlack, 0.94);
        word(M->PhotoProblem, C, H - 109, 20, Sun, true, 0.5, 1.0, false, 686.0);
        word(M->CanSkipPhoto()
                 ? TEXT("回车 / 左键 / 空格    重试        Y    不保存照片，完成合影        Esc    返回")
                 : TEXT("回车 / 左键 / 空格    重试          Esc    返回"),
             C, H - 70, 17, Ivory, true, 0.5, 1.0, false, 686.0);
    } else {
        const bool canPortrait = M->CanPortrait();
        if (M->CanFrameFriends()) {
            const auto& session = M->PortraitFriends;
            const TCHAR* look[] = {TEXT("自然"), TEXT("站好"), TEXT("挥手"), TEXT("比耶")};
            const bool alert = !M->PortraitHint.IsEmpty();
            const FString together =
                session.choice
                    ? FString::Printf(
                          TEXT("0  单人      1  阿砚      2  小岑      3  阿沐      4  全员      G  动作 · %s"),
                          look[session.animation])
                    : FString(TEXT("邀请入镜        1  阿砚         2  小岑         3  阿沐         4  全员"));
            rect(C - 349, H - 137, 698, 44, BlueBlack, 0.81);
            word(alert ? M->PortraitHint : together, C, H - 115, 17, alert ? Sun : 0x98e1ce, true, 0.5, 1.0,
                 false, 661.0);
        }
        rect(C - 349, H - 91, 698, 47, BlueBlack, 0.85);
        const FString control = canPortrait ? (M->Portrait() ? TEXT("V   风景      鼠标   环绕      ")
                                                             : TEXT("V   人像      鼠标   取景      "))
                                            : TEXT("");
        word(control + TEXT("滚轮   变焦      回车 / 左键 / 空格   拍照      Esc   返回"), C, H - 68, 17, Ivory,
             true, 0.5, 1.0, false, 661.0);
    }
}

} // namespace NingliuUI
