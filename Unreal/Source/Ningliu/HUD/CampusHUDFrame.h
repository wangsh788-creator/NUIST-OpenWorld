#pragma once
#include "NingliuMode.h"

namespace NingliuUI {
constexpr uint32 Ivory = 0xfff8e8, White = 0xffffff, Sun = 0xffac53, Amber = 0xffc779, Ice = 0x9bd5c9,
                 BlueBlack = 0x061826, Deep = 0x0e2d3b, Pale = 0xc1d3da, Ink = 0x0a2232, Sky = 0x84d8ff;

FString Range(double Metres);
const TCHAR* WeatherLabel(int Index);

// 只在 DrawHUD 栈上存在。按钮、地图拾取和文字共用同一套虚拟画布坐标。
class FFrame final {
public:
    FFrame(ANingliuHUD& Owner, UCanvas* Target, ANingliuMode* Mode);
    void draw();
    void drawTourGate();

private:
    ANingliuHUD& Hud;
    UCanvas* const Canvas;
    ANingliuMode* const M;
    const ENLPage page;
    const nl::Pose pose;
    const bool roam;
    const int driving;
    const double s, W, H, C, Y;

    void token(double x, double y, double unit, int seed);
    void rect(double x, double y, double w, double h, uint32 c = BlueBlack, double a = 1.0);
    void line(double x, double y, double u, double v, uint32 c, double d = 1.0, double a = 1.0);
    double word(const FString& t, double x, double y, double px = 18, uint32 c = Ivory, bool bold = false,
                double align = 0.0, double alpha = 1.0, bool shadow = false, double maxW = 0.0);
    bool zone(int code, double x, double y, double w, double h);
    void fade(double x, double y, double w, double h, uint32 c, double from, double to, bool vertical = false);
    void pic(UTexture2D* texture, double x, double y, double w, double h, double u = 0.0, double v = 0.0,
             double uw = 1.0, double vh = 1.0, double a = 1.0);
    void badge(const FString& t, double x, double y, double w, double h, uint32 c, uint32 fg);
    void arrow(double x, double y, bool reverse, uint32 c, double len = 22.0, double thickness = 2.0);
    void button(int code, double x, double y, double w, double h, const FString& label,
                const FString& key = FString(), bool primary = false);
    void diamond(double x, double y, double r, uint32 c, double strength = 1.0);
    FString weather();
    void toast();
    void localMap(double x, double y, double w, double h, nl::V center, double size, bool full);
    bool drawAction();
    void drawHome();
    void drawProfile();
    void drawMap();
    void drawAlbum();
    void drawPhoneOrPause();
    void drawPhoto();
    void drawBikes();
    void drawPlay();
    void drawKit();
    void drawMetro(double margin);
    void drawNavigation(double margin);
    void drawSpeed(double margin);
    void drawSchool();
    void drawCommons();
    void drawJournal();
    void drawLesson();
    void drawBag();
    void drawPostures();
    void drawContacts();
    void drawObservation();
    void drawRepairs();
    void drawInspection();
    void drawRoam();
    void drawStory();
    void drawSemester();
    void drawSemesterHint();
    friend class SemesterPage;
    void drawTransitCard();
    void drawHelp();
};
} // namespace NingliuUI
