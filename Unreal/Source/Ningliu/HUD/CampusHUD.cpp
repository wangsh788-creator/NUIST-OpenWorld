#include "NingliuMode.h"
#include "CampusFrames.h"
#include "LibraryPages.h"
#include "CampusFont.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/Paths.h"
#include "Misc/ConfigCacheIni.h"

namespace {
class FNLText final : public FCanvasTextItem {
public:
    using FCanvasTextItem::FCanvasTextItem;
    using FCanvasTextItem::GetTextSize;
};

constexpr uint32 Ivory = 0xfff8e8, White = 0xffffff, Sun = 0xffac53, Amber = 0xffc779, Ice = 0x9bd5c9,
                 BlueBlack = 0x061826, Deep = 0x0e2d3b, Pale = 0xc1d3da, Ink = 0x0a2232, Sky = 0x84d8ff;

FLinearColor Col(uint32 RGB, double Alpha = 1.0) {
    auto v = FNLScene::Color(RGB);
    v.A = float(nl::clamp(Alpha, 0.0, 1.0));
    return v;
}

FString Range(double Metres) {
    return Metres > 999 ? FString::Printf(TEXT("%.2f km"), Metres / 1000.0)
                        : FString::Printf(TEXT("%.0f m"), Metres);
}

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

const TCHAR* WeatherLabel(int Index) {
    const TCHAR* Names[] = {TEXT("自然"), TEXT("晴天"), TEXT("阴天"), TEXT("阵雨")};
    return Names[FMath::Clamp(Index, 0, 3)];
}

const TCHAR* QualityLabel(int Index) {
    const TCHAR* Names[] = {TEXT("流畅"), TEXT("均衡"), TEXT("精细")};
    return Names[FMath::Clamp(Index, 0, 2)];
}
}

void ANingliuHUD::DrawHUD() {
    Super::DrawHUD();
    auto* M = GetWorld()->GetAuthGameMode<ANingliuMode>();
    if (!M || !Canvas || Canvas->SizeX < 128 || Canvas->SizeY < 100)
        return;
    M->Clicks.Reset();
    if ((M->bPhotoDelay && !M->ViewingIssue()) || (M->bFilm && M->bFilmHide))
        return;
    if (!RuntimeFont) {
        RuntimeFont = NewObject<UFont>(this);
        RuntimeFont->FontCacheType = EFontCacheType::Runtime;
    }
    double s = std::min(Canvas->SizeX / 1410.0, Canvas->SizeY / 847.0);
    double W = Canvas->SizeX / s, H = Canvas->SizeY / s, C = W * 0.5, Y = H * 0.5;
    auto rect = [&](double x, double y, double w, double h, uint32 c = BlueBlack, double a = 1.0) {
        if (a > 0 && w > 0 && h > 0)
            DrawRect(Col(c, a), float(x * s), float(y * s), float(w * s), float(h * s));
    };
    auto line = [&](double x, double y, double u, double v, uint32 c, double d = 1.0, double a = 1.0) {
        DrawLine(float(x * s), float(y * s), float(u * s), float(v * s), Col(c, a),
                 float(std::max(0.84, d * s)));
    };
    auto word = [&](const FString& t, double x, double y, double px = 18, uint32 c = Ivory, bool bold = false,
                    double align = 0.0, double alpha = 1.0, bool shadow = false, double maxW = 0.0) {
        if (t.IsEmpty() || alpha <= 0)
            return 0.0;
        auto font = CampusFont(float(FMath::Max(8.0, FMath::RoundToDouble(0.75 * px * s))), bold);
        FNLText item(FVector2D(0, 0), FText::FromString(t), font, Col(c, alpha));
        // UE 5.9's canvas checks a UFont to select the runtime path, even with a composite Slate face.
        item.Font = RuntimeFont;
        FVector2D ext = item.GetTextSize(1.0f);
        double ratio = (maxW > 0 && ext.X > s * maxW) ? maxW * s / ext.X : 1.0;
        item.Scale = FVector2D(ratio, ratio);
        item.Position = FVector2D(FMath::RoundToDouble(s * x - ext.X * ratio * align),
                                  FMath::RoundToDouble(s * y - ext.Y * ratio * 0.5));
        if (shadow)
            item.EnableShadow(Col(0, 0.82 * alpha), FVector2D(1.0, 1.55) * s);
        Canvas->DrawItem(item);
        return ext.X * ratio / s;
    };
    auto zone = [&](int code, double x, double y, double w, double h) {
        M->Clicks.Add(FNLHotspot{FVector2D(s * x, s * y), FVector2D(s * w, s * h), code});
        return M->Hover == code;
    };
    auto fade = [&](double x, double y, double w, double h, uint32 c, double from, double to,
                    bool vertical = false) {
        constexpr int steps = 184;
        const double start = vertical ? y : x, extent = vertical ? h : w;
        double prev = FMath::RoundToDouble(start * s) / s;
        for (int i = 0; i < steps; i++) {
            double t = (i + 0.5) / steps, a = nl::mix(from, to, nl::ease(t));
            double end = FMath::RoundToDouble((start + (i + 1) * extent / steps) * s) / s;
            if (vertical)
                rect(x, prev, w, end - prev, c, a);
            else
                rect(prev, y, end - prev, h, c, a);
            prev = end;
        }
    };
    auto pic = [&](UTexture2D* texture, double x, double y, double w, double h, double u = 0.0, double v = 0.0,
                   double uw = 1.0, double vh = 1.0, double a = 1.0) {
        if (texture)
            DrawTexture(texture, float(x * s), float(y * s), float(w * s), float(h * s), float(u), float(v),
                        float(uw), float(vh), Col(White, a));
    };
    auto badge = [&](const FString& t, double x, double y, double w, double h, uint32 c, uint32 fg) {
        rect(x, y, w, h, c);
        word(t, x + w * 0.5, y + h * 0.48, h * 0.51, fg, true, 0.5);
    };
    auto arrow = [&](double x, double y, bool reverse, uint32 c, double len = 22.0, double thickness = 2.0) {
        double f = reverse ? -1.0 : 1.0;
        line(x - f * len * 0.5, y, x + f * len * 0.5, y, c, thickness);
        line(x + f * len * 0.5, y, x + f * len * 0.15, y - 0.35 * len, c, thickness);
        line(x + f * len * 0.5, y, x + f * len * 0.15, y + 0.35 * len, c, thickness);
    };
    auto button = [&](int code, double x, double y, double w, double h, const FString& label,
                      const FString& key = FString(), bool primary = false) {
        bool sel = zone(code, x, y, w, h);
        bool bright = primary || sel;
        uint32 bg = sel ? Ivory : primary ? Sun : Deep, fg = bright ? BlueBlack : Ivory;
        rect(x, y, w, h, bg, bright ? 1.0 : 0.9);
        if (!bright)
            rect(x, y + h - 1, w, 1, White, 0.12);
        word(label, x + 19, y + h * 0.48, h >= 49 ? 19 : 17, fg, bright, 0, 1, false,
             w - (key.IsEmpty() ? 31 : 72));
        if (!key.IsEmpty())
            word(key, x + w - 17, y + h * 0.48, 14, bright ? Ink : Pale, true, 1);
        else if (w > 240 && primary)
            arrow(x + w - 36, y + h * 0.5, false, fg);
    };
    auto diamond = [&](double x, double y, double r, uint32 c, double strength = 1.0) {
        for (int i = 0; i < 4; i++) {
            auto a = nl::front(i * nl::tau * 0.25) * r, b = nl::front((i + 1) * nl::tau * 0.25) * r;
            line(x + a.x, y + a.z, x + b.x, y + b.z, 0x071723, 5, strength * 0.72);
            line(x + a.x, y + a.z, x + b.x, y + b.z, c, 2.8, strength);
        }
        rect(x - 2, y - 2, 4, 4, c, strength);
    };
    if (!M->bReady) {
        rect(0, 0, W, H, BlueBlack);
        word(M->Status.IsEmpty() ? FString(TEXT("正在准备校园…")) : M->Status, C, Y, 25, Ivory, true, 0.5);
        return;
    }
    const auto page = M->Page;
    const auto pose = M->bRide ? M->Train->car() : M->Sim->focus();
    bool roam = M->bSandbox;
    int driving = M->bRide ? -1 : M->Sim->driving;
    auto weather = [&]() -> FString {
        if (M->Weather > 0.61)
            return TEXT("阵雨");
        if (M->Weather > 0.22)
            return TEXT("阴");
        if (M->CurrentTime() > 1123 || M->CurrentTime() < 355)
            return TEXT("晴夜");
        return M->CurrentTime() > 1050 ? TEXT("晚霞") : TEXT("晴");
    };
    if (page == ENLPage::Home) {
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
            word(p.Value, left + (active ? 60.0 : 78.0), top + 27.5, 20, active || over ? BlueBlack : Ivory,
                 true, 0.5);
            if (active)
                arrow(left + 123, top + 28.5, false, Ink, 20, 2.2);
        }
        const bool showError = M->ToastTime > 0 && M->Toast.Contains(TEXT("读取"));
        word(showError ? M->Toast : TEXT("方向键   选择        Enter   确认"), x, H - 42, showError ? 16 : 14,
             showError ? Sun : Pale);
        word(TitleCredit(), W - x, H - 42, 15, Pale, false, 1.0, 1.0, true);
        return;
    }
    if (page == ENLPage::Profile) {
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
        return;
    }
#include "BusHUDText.inl"
    auto localMap = [&](double x, double y, double w, double h, nl::V center, double size, bool full) {
        double step = w / size;
        nl::V tl = center - nl::V{w * 0.5, h * 0.5} * (1.0 / step);
        auto at = [&](nl::V p) {
            return (p - tl) * step + nl::V{x, y};
        };
        auto inside = [&](nl::V q, double margin) {
            return q.x > x + margin && q.x < x + w - margin && q.z > y + margin && q.z < y + h - margin;
        };
        auto marker = [&](nl::V p, double margin) {
            nl::V v = p - nl::V{x + w / 2, y + h / 2};
            return nl::V{x + w / 2, y + h / 2} +
                   v / std::max({1.0, std::abs(v.x) / (w * 0.5 - margin), std::abs(v.z) / (h * 0.5 - margin)});
        };
        rect(x, y, w, h, 0x102638);
        double u0 = nl::clamp((tl.x + 3620.0) / 4096.0, 0, 1), v0 = nl::clamp((tl.z + 1200.0) / 3072.0, 0, 1);
        double u1 = nl::clamp((tl.x + 3620.0 + size) / 4096.0, 0, 1),
               v1 = nl::clamp((tl.z + 1200.0 + h / step) / 3072.0, 0, 1);
        double xx = x + std::max(0.0, (-3620.0 - tl.x) * step), yy = y + std::max(0.0, (-1200.0 - tl.z) * step);
        if (u1 > u0 && v1 > v0)
            pic(M->Scene.Texture(TEXT("map.png")), xx, yy, step * 4096 * (u1 - u0), step * 3072 * (v1 - v0), u0,
                v0, u1 - u0, v1 - v0);
        nl::V play = at(pose.p);
        const double pad = full ? 4.0 : 3.0;
        const auto segmentOnMap = [&](nl::V p, nl::V q, uint32 color, double pen, double alpha) {
            double lo = 0, hi = 1;
            const auto delta = q - p;
            auto axis = [&](double pos, double d, double mn, double mx) {
                if (std::abs(d) < 0.000001)
                    return pos >= mn && pos <= mx;
                const double t0 = (mn - pos) / d, t1 = (mx - pos) / d;
                lo = std::max(lo, std::min(t0, t1));
                hi = std::min(hi, std::max(t0, t1));
                return lo < hi;
            };
            if (!axis(p.x, delta.x, x + pad, x + w - pad) || !axis(p.z, delta.z, y + pad, y + h - pad))
                return;
            const auto a = p + delta * lo, b = p + delta * hi;
            if ((b - a).size2() > 0.0001)
                line(a.x, a.z, b.x, b.z, color, pen, alpha);
        };
#include "BusMapTrail.inl"
        if (!M->bRide && (full || M->Bikes.onQuest() || M->Bikes.valid(driving) || M->GuardHere() >= 0)) {
            for (const auto& span : M->City.fences)
                segmentOnMap(at(span.a), at(span.b), 0x9ad4c6, full ? 1.9 : 1.45, full ? 0.79 : 0.69);
            if (size < 1850.0)
                for (const auto& post : M->City.guards) {
                    auto q = at(post.center);
                    if (!inside(q, 10.0))
                        continue;
                    const double r = full ? 4.0 : 2.5;
                    rect(q.x - r - 1, q.z - r - 1, 2 * r + 2, 2 * r + 2, BlueBlack);
                    rect(q.x - r, q.z - r, r * 2, r * 2, 0xf1cf73);
                    if (full && size < 630.0) {
                        rect(q.x - 8, q.z - 9, 16, 18, Deep);
                        word(TEXT("岗"), q.x, q.z - 0.5, 13, Amber, true, 0.5);
                    }
                }
        }
        if (full) {
            zone(nl::ui::MarkAtCursor, x, y, w, h);
            M->MapCursor = tl + nl::V{M->Cursor.X / s - x, M->Cursor.Y / s - y} * (1.0 / step);
            TArray<FVector2D> used;
            nl::V picked = M->MapCursor;
            const FString Main = TEXT(
                "|信息工程大学站|图书馆|东苑大门|东苑南门|气象楼|卸甲甸站|逸夫楼|滨江楼|明德楼|东中苑通道|西苑操场|西苑南门|东苑田径场|风云赛场|中苑主田径场|樱花大道|中苑老校门|老校门|体育馆南广场|中国气象谷|文畅隧道|文畅人行通道|尚贤楼|行政楼|行政楼车库|");
            for (int tier = 0; tier < 2; tier++)
                for (const auto& a : M->City.labels) {
                    if (a.kind == "commons" && size > 920.0)
                        continue;
                    nl::V q = at(a.p);
                    if (!inside(q, 23.0))
                        continue;
                    FString name = UTF8_TO_TCHAR(a.name.c_str());
                    bool important = Main.Contains(TEXT("|") + name + TEXT("|")) ||
                                     (size <= 920.0 && (name == TEXT("南气园") || name == TEXT("往昔园") ||
                                                        name == TEXT("滨江楼南广场")));
                    if ((tier == 0) != important || (!important && size > 1670))
                        continue;
                    bool nearCursor = (M->MapCursor - a.p).len() < size * 0.019;
                    double width = name.Len() * 16.0 + 22.0;
                    double l = nl::clamp(q.x - width * 0.5, x + 5, x + w - width - 5);
                    double row = q.z < y + 56 ? q.z + 27.0 : q.z - 24.0;
                    bool overlap = false;
                    for (const auto& r : used)
                        if (std::abs(q.x - r.X) < width * 0.97 && std::abs(row - r.Y) < 29)
                            overlap = true;
                    if (overlap && !nearCursor)
                        continue;
                    if (M->Cursor.X / s >= l && M->Cursor.X / s < l + width &&
                        std::abs(M->Cursor.Y / s - row) < 13.0) {
                        picked = a.p;
                        nearCursor = true;
                    }
                    used.Add(FVector2D(q.x, row));
                    bool station = name.Contains(TEXT("站"));
                    uint32 hue = station ? Sun : important ? Ivory : Pale;
                    rect(q.x - 4, q.z - 4, 8, 8, BlueBlack);
                    rect(q.x - 2.5, q.z - 2.5, 5, 5, hue);
                    rect(l, row - 13, width, 26, nearCursor ? Sun : BlueBlack, nearCursor ? 1 : 0.88);
                    word(name, l + width * 0.5, row - 1, 15, nearCursor ? Ink : hue, important, 0.5);
                }
            M->MapCursor = picked;
            int metres = size > 1900 ? 250 : size > 800 ? 100 : 50;
            double len = metres * step;
            rect(x + w - len - 44, y + h - 66, len + 28, 52, BlueBlack, 0.87);
            word(FString::Printf(TEXT("%d m"), metres), x + w - 30 - len * 0.5, y + h - 48, 15, Ivory, true,
                 0.5);
            line(x + w - 30 - len, y + h - 27, x + w - 30, y + h - 27, Ivory, 2.0);
            for (double p : {x + w - 30 - len, x + w - 30})
                line(p, y + h - 34, p, y + h - 26, Ivory, 2.0);
        }
        // Show the same coloured glyph for all available shared vehicles,
        // including a flat one. The phone is the only way to read its charge.
        if (!M->bRide) {
            if (full && size < 925) {
                const auto bay = [&](nl::V position) {
                    const auto pt = at(position);
                    if (!inside(pt, 17.0))
                        return;
                    rect(pt.x - 9, pt.z - 10, 18, 20, 0x135477, 0.92);
                    word(TEXT("P"), pt.x, pt.z - 1, 14, White, true, 0.5);
                };
                for (auto p : M->Bikes.racks)
                    bay(p);
                for (const auto& g : M->City.guards)
                    if (!g.internal())
                        bay(g.bay);
            }
            for (int i = 0; i < int(M->Sim->cars.size()); ++i) {
                if (!M->Bikes.valid(i) || i == driving || M->Bikes.rented(i))
                    continue;
                bool mine = i == nl::BikeFleet::own;
                if (!mine && ((full && size > 1170.0) || (!full && size > 520.0)))
                    continue;
                const auto pos = at(M->Sim->cars[i].pose.p);
                if (!inside(pos, 10.0) || (play - pos).size2() < 150.0)
                    continue;
                const double dot = mine ? 5.0 : 3.3;
                rect(pos.x - dot - 1, pos.z - dot - 1, 2 * dot + 2, 2 * dot + 2, BlueBlack);
                rect(pos.x - dot, pos.z - dot, 2 * dot, 2 * dot, mine ? Sun : 0x46dbc1);
            }
        }
        const auto& goal = M->Goal;
        if (M->HasTransfer()) {
            const auto& trail = M->Transfer.walk;
            for (int j = 0; j < 2; j++)
                for (size_t i = 1; i < trail.size(); ++i)
                    segmentOnMap(at(trail[i - 1]), at(trail[i]), j ? Ice : BlueBlack,
                                 j ? (full ? 3.4 : 2.3) : (full ? 6.4 : 4.3), j ? 1.0 : 0.8);
            const auto last = at(M->RouteGoal);
            if (inside(last, 9.0))
                diamond(last.x, last.z, full ? 10.0 : 7.0, Ice);
        } else if (M->AfterParking.IsSet && M->Goal.ParkingPost >= 0) {
            const auto last = at(M->AfterParking.Location);
            if (inside(last, 9.0))
                diamond(last.x, last.z, full ? 10.0 : 7.0, Ice);
        }
        if (goal.IsSet && !(M->bFoundBike && M->TrackedBike >= 0 && !full)) {
            const nl::V g = at(goal.Location), r = marker(g, 11.0);
            for (int j = 0; j < 2; j++)
                for (size_t i = 1; i < M->Route.size(); ++i)
                    segmentOnMap(at(M->Route[i - 1]), at(M->Route[i]), j ? Sun : BlueBlack,
                                 j ? (full ? 3.9 : 2.6) : (full ? 7.0 : 5.0), j ? 1.0 : 0.89);
            diamond(r.x, r.z, full ? 11 : 8, Sun);
        }
        if (page != ENLPage::Repairs) {
#include "FieldMap.inl"
#include "ContactMap.inl"
        }
        if (inside(play, 0)) {
            auto p = marker(play, 15.0);
            double a = M->bRide ? pose.ang : driving >= 0 ? pose.ang : M->ViewYaw;
            auto f = nl::front(a), r = f.cw();
            for (int i = 0; i < 2; i++) {
                nl::V top = p + f * 13.0, u = p - f * 8.0 + r * 8.0, v = p - f * 8.0 - r * 8.0;
                auto segment = [&](nl::V a1, nl::V b1) {
                    line(a1.x, a1.z, b1.x, b1.z, i ? White : BlueBlack, i ? 3.7 : 7.5);
                };
                segment(top, u);
                segment(top, v);
                segment(u, p);
                segment(v, p);
                if (i)
                    segment(p, top);
            }
        }
#include "BusMapHUD.inl"
        rect(x + 9, y + 9, 26, 25, BlueBlack, 0.83);
        word(TEXT("N"), x + 22, y + 21, 14, Ivory, true, 0.5);
        rect(x, y + h - 19, full ? 466 : 191, 19, BlueBlack, 0.85);
        word(
            full
                ? TEXT(
                      "© OpenStreetMap contributors     ·     ODbL 1.0     ·     www.openstreetmap.org/copyright")
                : TEXT("© OpenStreetMap contributors"),
            x + 7, y + h - 10, full ? 12.0 : 11.5, Pale, false, 0, 1.0, false, full ? 451.0 : 180.0);
    };
    auto toast = [&]() {
        if (M->ToastTime <= 0 || M->Toast.IsEmpty()) {
            if (page == ENLPage::Play && M->bHUD && M->JournalLive() && M->JournalAlert >= 0 &&
                M->JournalUntil > M->Seconds) {
                const auto& note = nl::CampusJournal::card(M->JournalAlert);
                double alpha = nl::ease((M->JournalUntil - M->Seconds) * 3.0);
                double row = H - 174.0;
                rect(C - 209, row, 418, 51, BlueBlack, alpha * 0.94);
                rect(C - 209, row, 4, 51, Ice, alpha);
                word(FString::Printf(TEXT("新手记   %02d / 16"), M->Journal.unlocked()), C - 188, row + 25, 17,
                     Ice, true, 0, alpha);
                word(UTF8_TO_TCHAR(note.title), C - 47, row + 25, 19, Ivory, true, 0, alpha, false, 177.0);
                word(TEXT("I   翻阅"), C + 189, row + 25, 16, Sun, true, 1, alpha);
            }
            return;
        }
        double alpha = nl::ease(M->ToastTime * 3.5);
        double wid = std::min(875.0, std::max(270.0, M->Toast.Len() * 18.7 + 43.0));
        rect(C - wid / 2, H - 168, wid, 47, BlueBlack, 0.93 * alpha);
        rect(C - wid / 2, H - 168, 3, 47, Sun, alpha);
        word(M->Toast, C, H - 145, 18, Ivory, true, 0.5, alpha, false, wid - 35.0);
    };
#include "JournalHUD.inl"
#include "LessonHUD.inl"
#include "BagHUD.inl"
#include "PostureHUD.inl"
#include "ContactHUD.inl"
#include "WeatherFieldHUD.inl"
#include "RepairHUD.inl"
    if (page == ENLPage::Map) {
        rect(0, 0, W, H, BlueBlack);
        word(TEXT("校园地图"), 48, 49, 34, Ivory, true);
        word(M->AreaName(), 246, 53, 19, Ice, true);
        word(TEXT("滚轮   缩放      WASD   平移      空格   回到当前位置"), W - 233, 50, 16, Pale, false, 1.0);
        button(nl::ui::ResumePlay, W - 193, 26, 147, 48, TEXT("返回"), TEXT("M"));
        double mapW = W - 386;
        localMap(46, 99, mapW, H - 161, M->MapCenter, M->MapSize, true);
        double x = W - 311;
        word(roam ? FString(TEXT("自由漫游")) : M->StoryLabel(), x, 118, 25, Sun, true, 0, 1, false, 263.0);
        word(M->Clock() + TEXT("     /     ") + weather(), x, 161, 19, Ivory);
        line(x, 190, W - 46, 190, Pale, 1, 0.25);
        const auto& target = M->Goal;
        const bool via = M->HasTransfer() && driving >= 0,
                   manual = M->AfterParking.IsSet && target.ParkingPost >= 0;
        word(via      ? TEXT("橙线到站   /   蓝线步行")
             : manual ? TEXT("停车后步行前往")
                      : TEXT("目的地"),
             x, 224, 15, via || manual ? Ice : Pale);
        word(via            ? M->Pin.IsSet ? M->Pin.Label : TEXT("取车点")
             : manual       ? M->AfterParking.Label
             : target.IsSet ? target.Label
                            : TEXT("点击地图标记"),
             x, 263, 23, Ivory, true, 0, 1, false, 257);
        if (via) {
            const bool bus = M->Sim->cars[driving].type == nl::Type::Shuttle;
            word((bus ? TEXT("行车 ") : TEXT("骑行 ")) + Range(M->RouteLength), x, 304, 16, Sun, true, 0, 1,
                 false, 123.0);
            word(TEXT("步行 ") + Range(M->Transfer.walkLength), x + 131, 304, 16, Ice, true, 0, 1, false,
                 128.0);
        } else
            word(target.IsSet ? (M->Route.size() > 1
                                     ? (manual ? TEXT("距车位    ") : TEXT("沿路    ")) + Range(M->RouteLength)
                                     : TEXT("直线距离    ") + Range((target.Location - pose.p).len()))
                              : TEXT("右键可取消标记"),
                 x, 304, 17, Pale);
        if (roam)
            button(nl::ui::TeleportToMarker, x, 340, 265, 52, TEXT("传送至标记"), TEXT("Enter"), true);
        else
            button(nl::ui::ToggleSandbox, x, 340, 265, 52, TEXT("切换至自由漫游"), TEXT("F5"));
        button(nl::ui::ClearMarker, x, 404, 265, 49, TEXT("清除标记"), TEXT("右键"));
        if (roam) {
            word(TEXT("快速到达"), x, 479, 20, Ice, true);
            const TCHAR* names[] = {
                TEXT("地铁口"),     TEXT("九柱门"),   TEXT("气象楼"),       TEXT("图书馆"),
                TEXT("逸夫楼"),     TEXT("滨江楼"),   TEXT("文达东口"),     TEXT("东苑田径场"),
                TEXT("西苑"),       TEXT("明德楼"),   TEXT("老校门"),       TEXT("尚贤楼"),
                TEXT("行政楼车库"), TEXT("门前花坛"), TEXT("东苑体育馆"),   TEXT("中国气象谷"),
                TEXT("文畅楼梯"),   TEXT("文畅车道"), TEXT("中苑主田径场"), TEXT("风云投篮"),
                TEXT("风云足球"),   TEXT("风云百米")};
            for (int i = 0; i < UE_ARRAY_COUNT(names); i++)
                button(nl::ui::FirstDestination + i, x + 136 * (i % 2), 497 + (i / 2) * 27.75, 128, 25,
                       names[i]);
        } else {
            if (M->StoryLive()) {
                word(TEXT("给明天的风"), x, 508, 19, Ice, true);
                word(M->StoryTask(), x, 557, 18, Ivory, true, 0, 1.0, false, 262.0);
                button(nl::ui::Letters, x, 605, 265, 51,
                       M->Edition.done()      ? TEXT("翻阅创刊号")
                       : M->Edition.editing() ? TEXT("继续校对")
                                              : TEXT("室友来信"),
                       TEXT("B"), true);
            } else {
                word(TEXT("今天的约定"), x, 510, 20, Ice, true);
                word(TEXT("17:30   气象楼南广场"), x, 555, 19, Ivory, true);
                word(M->LateForPhoto() ? TEXT("室友还在广场等你。") : TEXT("和三位室友拍张合照。"), x, 595, 17,
                     Pale);
            }
        }
        word(via ? TEXT("橙线   行车路线       蓝线   步行路线       P   门内停车位       ◆   目的地")
                 : TEXT("橙线   建议路线       橙点   自有车       绿点   共享车       P   电动车位"),
             46, H - 32, 15, Pale);
        word(TEXT("南京信息工程大学     /     东苑  ·  中苑  ·  西苑"), W - 46, H - 32, 15, Pale, false, 1.0);
        toast();
        return;
    }
    if (page == ENLPage::Album) {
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
        word(FString::Printf(TEXT("%02d    /    %02d"), i + 1, M->AlbumTotal()), C, H - 44, 21, Ivory, true,
             0.5);
        word(TEXT("←  →   切换相片"), 54, H - 44, 16, Pale);
        return;
    }
#include "InspectionHUD.inl"
#include "RoamHUD.inl"
#include "ActionHUD.inl"
    if (page == ENLPage::Story) {
        auto drawIssue = [&]() {
#include "StoryHUD.inl"
        };
        drawIssue();
        return;
    }
    if (page == ENLPage::Directory || (page == ENLPage::Play && M->bHUD && M->School.active())) {
        auto drawCommons = [&]() {
#include "CommonsHUD.inl"
        };
        auto drawSchool = [&]() {
#include "TeachingHUD.inl"
        };
        if (M->School.social())
            drawCommons();
        else
            drawSchool();
        return;
    }
#include "TransitCardHUD.inl"
#include "HandbookHUD.inl"
    if (page == ENLPage::Bikes || page == ENLPage::Scan) {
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
            button(nl::ui::BackToBikes, known && pct > 0.0 ? x + 210 : x, y + 615,
                   known && pct > 0.0 ? 198 : 408, 53, TEXT("返回选车"), TEXT("Esc"));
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
            word(own ? TEXT("无通行证") : TEXT("校内运营车"), x + 392, y + 365, 16, own ? 0xff9b75 : Ice, true,
                 1);
            const bool recovering = own && fleet.onQuest();
            FString state = own ? (recovering                     ? TEXT("偷渡回校")
                                   : live                         ? TEXT("骑行中")
                                   : roam || fleet.legal(*M->Sim) ? TEXT("已停放")
                                                                  : TEXT("有被拖走的风险"))
                                : FString::Printf(TEXT("共享电动车   /   %d 辆空闲"),
                                                  FMath::Max(0, fleet.count(false) -
                                                                    (driving >= 0 && fleet.valid(driving) &&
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
            const bool locate =
                M->bRide || M->Sim->metro.inside() || (!close && (!roam || recovering || outside));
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
        return;
    }
    if (page == ENLPage::Phone || page == ENLPage::Pause) {
        bool phone = page == ENLPage::Phone;
        rect(0, 0, W, H, BlueBlack, 0.31);
        fade(W - 800, 0, 341, H, BlueBlack, 0, 0.86);
        rect(W - 460, 0, 460, H, BlueBlack, 0.95);
        double x = W - 418, y = Y - 348;
        if (phone) {
            word(M->Clock(), x, y + 11, 42, Ivory, true);
            word(weather() + TEXT("    /    ") + M->AreaName(), W - 42, y + 22, 17, Ice, true, 1, 1, false,
                 234);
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
                    word(M->LateForPhoto() ? TEXT("别急，我们等你到了再拍。")
                                           : TEXT("17:30 之前到，等你拍合影！"),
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
            if (!roam && M->Record.count()) {
                word(FString::Printf(TEXT("警告处分 %d 次   ·   派出所笔录 %d 次   ·   最近 %02d:%02d"),
                                     M->Record.school, M->Record.visits, int(M->Record.when) / 60,
                                     int(M->Record.when) % 60),
                     x, y + 602, 16, Amber, true, 0, 1.0, false, 376.0);
            }
            button(nl::ui::TransitCard, x, y + 640, 106, 56, TEXT("交通卡"));
            button(nl::ui::Bag, x + 117, y + 640, 147, 56, TEXT("随身物品"), TEXT("F3"));
            button(nl::ui::ResumePlay, x + 275, y + 640, 101, 56, TEXT("收起"));
        } else {
            word(TEXT("暂停"), x, y + 9, 44, Ivory, true);
            word(M->Clock() + TEXT("    /    ") + M->AreaName(), W - 42, y + 19, 17, Ice, true, 1.0, 1.0, false,
                 243.0);
            word(roam ? TEXT("自由漫游    /    不会覆盖主线存档") : M->QuestLine, x, y + 78, 18, Pale, false, 0,
                 1, false, 373);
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
            button(nl::ui::NextQuality, x, y + 381, 181, 48,
                   TEXT("画质   ") + FString(QualityLabel(M->Quality)));
            button(nl::ui::ToggleFullscreen, x + 195, y + 381, 181, 48, TEXT("全屏"), TEXT("F11"));
            button(nl::ui::NextVolume, x, y + 441, 181, 48,
                   FString::Printf(TEXT("音量   %.0f%%"), 100 * M->SoundVolume));
            button(nl::ui::ToggleMusic, x + 195, y + 441, 181, 48,
                   M->bMusic ? TEXT("音乐    开") : TEXT("音乐    关"));
            button(nl::ui::ToggleGuide, x, y + 501, 181, 48,
                   M->bGuide ? TEXT("引导    开") : TEXT("引导    关"));
            button(nl::ui::ToggleHUD, x + 195, y + 501, 181, 48,
                   M->bHUD ? TEXT("界面    开") : TEXT("界面    关"));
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
        return;
    }
    if (page == ENLPage::Photo) {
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
            word(M->bQuietPhoto ? TEXT("C    显示路人与车流") : TEXT("C    隐藏路人与车流"), d + 107.5, d + 74,
                 16, Ice, true, 0.5);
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
                              TEXT(
                                  "0  单人      1  阿砚      2  小岑      3  阿沐      4  全员      G  动作 · %s"),
                              look[session.animation])
                        : FString(
                              TEXT("邀请入镜        1  阿砚         2  小岑         3  阿沐         4  全员"));
                rect(C - 349, H - 137, 698, 44, BlueBlack, 0.81);
                word(alert ? M->PortraitHint : together, C, H - 115, 17, alert ? Sun : 0x98e1ce, true, 0.5, 1.0,
                     false, 661.0);
            }
            rect(C - 349, H - 91, 698, 47, BlueBlack, 0.85);
            const FString control = canPortrait ? (M->Portrait() ? TEXT("V   风景      鼠标   环绕      ")
                                                                 : TEXT("V   人像      鼠标   取景      "))
                                                : TEXT("");
            word(control + TEXT("滚轮   变焦      回车 / 左键 / 空格   拍照      Esc   返回"), C, H - 68, 17,
                 Ivory, true, 0.5, 1.0, false, 661.0);
        }
        return;
    }
    if (!M->bHUD || M->bPhotoDelay)
        return;
    double margin = 39.0;
#include "CourtHUD.inl"
#include "FieldSportsHUD.inl"
#include "BusPassengerHUD.inl"
    if (M->bRide) {
        rect(margin, margin, 449, 98, BlueBlack, 0.84);
        rect(margin, margin, 5, 98, Sun);
        badge(TEXT("S8"), margin + 24, margin + 15, 45, 27, Sun, BlueBlack);
        word(TEXT("宁天线    /    ") +
                 FString(M->Train->direction > 0 ? TEXT("往金牛湖") : TEXT("往长江大桥北")),
             margin + 84, margin + 28, 16, Ivory, true);
        word(M->RouteHint(), margin + 24, margin + 68, 24, Ivory, true, 0, 1, false, 402);
        double x = margin + 31, y = H - 108;
        rect(margin, H - 153, 440, 112, BlueBlack, 0.87);
        bool later = M->Train->target == 1;
        line(x + 22, y, x + 354, y, Pale, 2.0, 0.51);
        double a = M->Train->phase == nl::S8::Approaching
                       ? nl::clamp(M->Train->time / M->Train->duration, 0.0, 1.0)
                       : 1.0;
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
    } else {
        double x = margin, y = margin;
        rect(x, y, 395, 94, BlueBlack, 0.84);
        rect(x, y, 4, 94, roam ? Ice : Sun);
        word(M->TrackingRecovery() ? TEXT("支线   /   偷渡回校")
             : roam                ? TEXT("自由漫游")
             : M->StoryLive()      ? TEXT("B  来信    /    ") + M->StoryLabel()
                                   : FString(TEXT("九月五日   /   新生报到")),
             x + 21, y + 24, 16, roam ? Ice : Sun, true);
        const int park = M->Goal.ParkingPost;
        const bool parking = M->Goal.IsSet && park >= 0 && park < int(M->City.guards.size()) &&
                             (M->Bikes.valid(driving) || M->HasTransfer());
        const bool atBay = parking && M->AtStop();
        word(parking ? atBay              ? TEXT("已到换乘点，停稳后按 F 步行")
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
            const bool around = M->Bikes.stage == 3 && driving < 0 && !M->City.inCampusAt(pose.p, pose.h) &&
                                M->Route.size() > 2;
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
                    word(FString::Printf(TEXT("%.0f%%"), std::ceil(pct)), anchor + 174, H - 177, 15, Ivory,
                         true, 1);
                } else
                    word(TEXT("电机关闭"), anchor + 174, H - 177, 14, Pale, false, 1);
            }
            rect(anchor, H - 157, 192, 117, BlueBlack, 0.82);
            word(FString::Printf(TEXT("%03d"), int(std::round(std::abs(car.speed) * 3.6))), anchor + 16,
                 H - 109, 54, Ivory, true);
            word(TEXT("km/h"), anchor + 174, H - 96, 15, Pale, true, 1);
            line(anchor + 17, H - 74, anchor + 175, H - 74, White, 2.0, 0.4);
            line(anchor + 17, H - 74, anchor + 17 + 158 * nl::clamp(std::abs(car.speed) / 33.0, 0.0, 1.0),
                 H - 74, Sun, 3.0);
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
    rect(W - margin - 239, margin, 239, 51, BlueBlack, 0.83);
    word(M->Clock(), W - margin - 218, margin + 24, 22, Ivory, true);
    word(weather(), W - margin - 112, margin + 24, 17, Pale, true, 0.5);
    line(W - margin - 75, margin + 13, W - margin - 75, margin + 38, Pale, 1, 0.4);
    word(TEXT("Tab"), W - margin - 38, margin + 24, 16, Ivory, true, 0.5);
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
