#include "CampusHUDFrame.h"
#include "CampusFont.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"

namespace NingliuUI {
namespace {
class FNLText final : public FCanvasTextItem {
public:
    using FCanvasTextItem::FCanvasTextItem;
    using FCanvasTextItem::GetTextSize;
};
FLinearColor Col(uint32 RGB, double Alpha = 1.0) {
    auto v = FNLScene::Color(RGB);
    v.A = float(nl::clamp(Alpha, 0.0, 1.0));
    return v;
}
}
FString Range(double Metres) {
    return Metres > 999 ? FString::Printf(TEXT("%.2f km"), Metres / 1000.0)
                        : FString::Printf(TEXT("%.0f m"), Metres);
}
const TCHAR* WeatherLabel(int Index) {
    const TCHAR* Names[] = {TEXT("自然"), TEXT("晴天"), TEXT("阴天"), TEXT("阵雨")};
    return Names[FMath::Clamp(Index, 0, 3)];
}
FFrame::FFrame(ANingliuHUD& Owner, UCanvas* Target, ANingliuMode* Mode)
    : Hud(Owner), Canvas(Target), M(Mode), page(M->Page), pose(!M->bReady ? nl::Pose{}
                                                               : M->bRide ? M->Train->car()
                                                                          : M->Sim->focus()),
      roam(M->bSandbox), driving(!M->bReady || M->bRide ? -1 : M->Sim->driving),
      s(std::min(Canvas->SizeX / 1410.0, Canvas->SizeY / 847.0)), W(Canvas->SizeX / s), H(Canvas->SizeY / s),
      C(W * 0.5), Y(H * 0.5) {
}

void FFrame::rect(double x, double y, double w, double h, uint32 c, double a) {
    if (a > 0 && w > 0 && h > 0)
        Hud.DrawRect(Col(c, a), float(x * s), float(y * s), float(w * s), float(h * s));
}

void FFrame::line(double x, double y, double u, double v, uint32 c, double d, double a) {
    Hud.DrawLine(float(x * s), float(y * s), float(u * s), float(v * s), Col(c, a),
                 float(std::max(0.84, d * s)));
}

double FFrame::word(const FString& t, double x, double y, double px, uint32 c, bool bold, double align,
                    double alpha, bool shadow, double maxW) {
    if (t.IsEmpty() || alpha <= 0)
        return 0.0;
    auto font = CampusFont(float(FMath::Max(8.0, FMath::RoundToDouble(0.75 * px * s))), bold);
    FNLText item(FVector2D(0, 0), FText::FromString(t), font, Col(c, alpha));
    // UE 5.9's canvas checks a UFont to select the runtime path, even with a composite Slate face.
    item.Font = Hud.RuntimeFont;
    FVector2D ext = item.GetTextSize(1.0f);
    double ratio = (maxW > 0 && ext.X > s * maxW) ? maxW * s / ext.X : 1.0;
    item.Scale = FVector2D(ratio, ratio);
    item.Position = FVector2D(FMath::RoundToDouble(s * x - ext.X * ratio * align),
                              FMath::RoundToDouble(s * y - ext.Y * ratio * 0.5));
    if (shadow)
        item.EnableShadow(Col(0, 0.82 * alpha), FVector2D(1.0, 1.55) * s);
    Canvas->DrawItem(item);
    return ext.X * ratio / s;
}

bool FFrame::zone(int code, double x, double y, double w, double h) {
    M->Clicks.Add(FNLHotspot{FVector2D(s * x, s * y), FVector2D(s * w, s * h), code});
    return M->Hover == code;
}

void FFrame::fade(double x, double y, double w, double h, uint32 c, double from, double to, bool vertical) {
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
}

void FFrame::pic(UTexture2D* texture, double x, double y, double w, double h, double u, double v, double uw,
                 double vh, double a) {
    if (texture)
        Hud.DrawTexture(texture, float(x * s), float(y * s), float(w * s), float(h * s), float(u), float(v),
                        float(uw), float(vh), Col(White, a));
}

void FFrame::badge(const FString& t, double x, double y, double w, double h, uint32 c, uint32 fg) {
    rect(x, y, w, h, c);
    word(t, x + w * 0.5, y + h * 0.48, h * 0.51, fg, true, 0.5);
}

void FFrame::arrow(double x, double y, bool reverse, uint32 c, double len, double thickness) {
    double f = reverse ? -1.0 : 1.0;
    line(x - f * len * 0.5, y, x + f * len * 0.5, y, c, thickness);
    line(x + f * len * 0.5, y, x + f * len * 0.15, y - 0.35 * len, c, thickness);
    line(x + f * len * 0.5, y, x + f * len * 0.15, y + 0.35 * len, c, thickness);
}

void FFrame::button(int code, double x, double y, double w, double h, const FString& label, const FString& key,
                    bool primary) {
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
}

void FFrame::diamond(double x, double y, double r, uint32 c, double strength) {
    for (int i = 0; i < 4; i++) {
        auto a = nl::front(i * nl::tau * 0.25) * r, b = nl::front((i + 1) * nl::tau * 0.25) * r;
        line(x + a.x, y + a.z, x + b.x, y + b.z, 0x071723, 5, strength * 0.72);
        line(x + a.x, y + a.z, x + b.x, y + b.z, c, 2.8, strength);
    }
    rect(x - 2, y - 2, 4, 4, c, strength);
}

FString FFrame::weather() {
    if (M->Weather > 0.61)
        return TEXT("阵雨");
    if (M->Weather > 0.22)
        return TEXT("阴");
    if (M->CurrentTime() > 1123 || M->CurrentTime() < 355)
        return TEXT("晴夜");
    return M->CurrentTime() > 1050 ? TEXT("晚霞") : TEXT("晴");
}

void FFrame::toast() {
    if (M->ToastTime <= 0 || M->Toast.IsEmpty()) {
        if (page == ENLPage::Play && M->bHUD && M->JournalLive() && M->JournalAlert >= 0 &&
            M->JournalUntil > M->Seconds) {
            const auto& note = nl::CampusJournal::card(M->JournalAlert);
            double alpha = nl::ease((M->JournalUntil - M->Seconds) * 3.0);
            double row = H - 174.0;
            rect(C - 209, row, 418, 51, BlueBlack, alpha * 0.94);
            rect(C - 209, row, 4, 51, Ice, alpha);
            word(FString::Printf(TEXT("新手记   %02d / 16"), M->Journal.unlocked()), C - 188, row + 25, 17, Ice,
                 true, 0, alpha);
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
}

} // namespace NingliuUI
