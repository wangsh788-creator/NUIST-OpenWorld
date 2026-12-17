// Windows-only layout harness for WeatherFieldHUD.inl. The tests reuse the actual
// drawing code, exercise all screen states, and never link Unreal or access saves.
// Define the working directory before using --preview to write test PNGs.
#define UNICODE
#define _UNICODE
#define NOMINMAX
#pragma warning(push, 0)
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#pragma warning(pop)
#pragma comment(lib, "gdiplus.lib")
#undef near
#undef far
#include "ObservationSession.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>

namespace {
using uint32 = std::uint32_t;

struct FString : std::wstring {
    using std::wstring::wstring;

    const wchar_t* operator*() const { return c_str(); }

    bool IsEmpty() const { return empty(); }

    int Len() const { return int(size()); }

    FString Left(int n) const { return FString(substr(0, n).c_str()); }

    FString Mid(int n) const { return FString(substr(n).c_str()); }

    template <class... T> static FString Printf(const wchar_t* fmt, T... args) {
        wchar_t b[256] = {};
        swprintf_s(b, fmt, args...);
        return FString(b);
    }

    static FString FromInt(int v) { return Printf(L"%d", v); }
};

FString UTF8_TO_TCHAR(const char* utf8) {
    wchar_t b[1024] = {};
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8, -1, b, 1024);
    return FString(b);
}

FString Range(double meters) {
    return meters > 999. ? FString::Printf(L"%.2f km", meters / 1000.) : FString::Printf(L"%.0f m", meters);
}
enum class ENLPage {
    Observation
};
constexpr uint32 Ivory = 0xfff8e8, White = 0xffffff, Sun = 0xffac53, Amber = 0xffc779, Ice = 0x9bd5c9,
                 BlueBlack = 0x061826, Deep = 0x0e2d3b, Pale = 0xc1d3da, Ink = 0x0a2232, Sky = 0x84d8ff;
using Act = nl::ObservationAction;
using View = nl::ObservationView;
using Kind = nl::Instrument;
using Bank = nl::WeatherNotebook;

struct Model {
    nl::ObservationSession FieldUI;
    Bank FieldBook;
    nl::ObservationContext Context{{{-1526.32, 253.134}, .075, 0.}, 992., .37, 69., 0, true};
    bool bSandbox = false;
    int Hover = -1;
    double ToastTime = 0.;
    FString Toast = L"旅程存档失败，进度仍在本次游戏中。请返回校园后按 F6 重试。";

    nl::ObservationContext ObservationContext() const { return Context; }

    Act click(int code) { return FieldUI.act(code, FieldBook, Context); }
};

int pages = 0, bad = 0, totalZones = 0, totalLabels = 0;
double smallest = 1.;

void expect(bool ok, const char* what) {
    if (!ok && ++bad < 16)
        std::fprintf(stderr, "Page %d: %s\n", pages, what);
}

struct Box {
    double x, y, w, h;

    bool overlaps(const Box& b) const {
        return x + w > b.x + .5 && b.x + b.w > x + .5 && y + h > b.y + .5 && b.y + b.h > y + .5;
    }
};

Gdiplus::Color rgba(uint32 c, double opacity) {
    const auto a = uint32(nl::clamp(opacity, 0., 1.) * 255. + .5);
    return Gdiplus::Color((a << 24) | c);
}

struct Fixture {
    Gdiplus::Bitmap pageImage{1410, 847, PixelFormat32bppARGB};
    Gdiplus::Graphics paint{&pageImage};
    std::map<std::tuple<FString, double, bool>, double> widths;
    bool previews = false;

    Fixture() {
        paint.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        paint.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
    }

    void render(Model* M, double physicalW, double physicalH, const FString& name = L"") {
        const double scale = std::min(physicalW / 1410., physicalH / 847.);
        const double W = physicalW / scale, H = physicalH / scale;
        const bool roam = M->bSandbox;
        ++pages;
        const auto page = ENLPage::Observation;
        const double C = W * .5, Y = H * .5;
        const bool draw = previews && !name.empty() && W == 1410. && H == 847.;
        if (draw)
            paint.Clear(Gdiplus::Color(0xff805c44));
        std::vector<Box> zones, labels;
        std::set<int> actions;
        auto bounds = [&](const Box& b) {
            expect(b.w >= 0 && b.h >= 0 && b.x >= -.01 && b.y >= -.01 && b.x + b.w <= W + .01 &&
                       b.y + b.h <= H + .01,
                   "out of view");
        };
        auto rect = [&](double x, double y, double w, double h, uint32 c, double a = 1.) {
            bounds({x, y, w, h});
            if (draw) {
                Gdiplus::SolidBrush fill(rgba(c, a));
                paint.FillRectangle(&fill, float(x), float(y), float(w), float(h));
            }
        };
        auto line = [&](double x, double y, double u, double v, uint32 c, double d = 1., double a = 1.) {
            bounds({x, y, 0, 0});
            bounds({u, v, 0, 0});
            if (draw) {
                Gdiplus::Pen pen(rgba(c, a), float(d));
                paint.DrawLine(&pen, float(x), float(y), float(u), float(v));
            }
        };
        auto zone = [&](int code, double x, double y, double w, double h) {
            const Box b{x, y, w, h};
            bounds(b);
            expect(code >= 851 && code <= 889 && actions.insert(code).second, "duplicate or invalid action");
            expect(w >= 60 && h >= 40, "small hit target");
            for (const auto& prev : zones)
                expect(!b.overlaps(prev), "overlapping click targets");
            zones.push_back(b);
            ++totalZones;
            return M->Hover == code;
        };
        auto word = [&](const FString& t, double x, double y, double px, uint32 c, bool bold, double align,
                        double a, bool, double maxW) {
            expect(!t.empty(), "missing label");
            px = std::max(8., std::round(.75 * px * scale)) * 4. / (3. * scale);
            auto& width = widths[{t, px, bold}];
            const int weight = bold ? Gdiplus::FontStyleBold : Gdiplus::FontStyleRegular;
            if (width == 0.) {
                Gdiplus::Font face(L"Microsoft YaHei", float(px), weight, Gdiplus::UnitPixel);
                Gdiplus::RectF ext;
                paint.MeasureString(t.c_str(), -1, &face, Gdiplus::PointF(0, 0),
                                    Gdiplus::StringFormat::GenericTypographic(), &ext);
                width = ext.Width;
            }
            expect(width > 0., "empty font measurement");
            const double ratio = maxW > 0. ? std::min(1., maxW / width) : 1.;
            smallest = std::min(smallest, ratio);
            if ((px * ratio < 14. || ratio < .84) && bad < 10)
                std::fprintf(stderr, "text px %.1f ratio %.2f width %.1f max %.1f at %.1f %.1f\n", px, ratio,
                             width, maxW, x, y);
            expect(px * ratio >= 14. && ratio >= .84, "text squeezed under readability limit");
            const Box b{x - width * ratio * align, y - .5 * px * ratio, width * ratio, px * ratio};
            bounds(b);
            for (const auto& prev : labels)
                if (b.overlaps(prev)) {
                    if (bad < 10)
                        std::fprintf(stderr, "overlap label at %.1f %.1f with %.1f %.1f\n", b.x, b.y, prev.x,
                                     prev.y);
                    expect(false, "overlapping labels");
                }
            labels.push_back(b);
            ++totalLabels;
            if (draw) {
                Gdiplus::Font face(L"Microsoft YaHei", float(px * ratio), weight, Gdiplus::UnitPixel);
                Gdiplus::SolidBrush ink(rgba(c, a));
                paint.DrawString(t.c_str(), -1, &face, Gdiplus::PointF(float(b.x), float(y - .66 * px * ratio)),
                                 Gdiplus::StringFormat::GenericTypographic(), &ink);
            }
            return b.w;
        };
        auto drawPage = [&]() {
#include "HUD/WeatherFieldHUD.inl"
        };
        drawPage();
        const auto& ui = M->FieldUI;
        const auto& book = M->FieldBook;
        std::set<int> expected{ui.view() == View::Route ? 883 : 876};
        switch (ui.view()) {
            case View::Route:
            case View::Notes:
                expected.insert({851, 852, 853, 854, 855, 856, 877, 878, 879});
                expected.insert(ui.here(M->Context) ? 859 : 857);
                if (book.tracked() >= 0)
                    expected.insert(858);
                break;
            case View::Measure:
                expected.insert({860, 861, 864, 875, 880});
                if (ui.station().instrument == Kind::Wind)
                    expected.insert({865, 866, 867, 868, 869, 870, 871, 872});
                else {
                    expected.insert({862, 863});
                    if (ui.station().instrument == Kind::Rain)
                        expected.insert({873, 874});
                }
                if (ui.attempts() >= 2)
                    expected.insert(885);
                break;
            case View::Receipt:
                expected.insert({859, 879, book.next(ui.id()) >= 0 ? 881 : 878});
                break;
        }
        expect(actions == expected, "wrong controls for this screen");
        for (int code : actions) {
            auto copy = *M;
            const auto result = copy.click(code);
            expect(result != Act::Ignored, "displayed control has no action");
            if (code == 857)
                expect(result == Act::Go && copy.FieldBook.tracked() == ui.id(), "route");
            if (code == 858)
                expect(result == Act::Save && copy.FieldBook.tracked() < 0, "pause");
            if (code == 877)
                expect(result == Act::Close, "close");
        }
        if (draw) {
            const CLSID png = {0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e}};
            expect(pageImage.Save(name.c_str(), &png, nullptr) == Gdiplus::Ok, "write preview");
        }
    }

    void screens(Model& model, const FString& name = L"") {
        render(&model, 1410, 847, name);
        render(&model, 960, 540);
        render(&model, 1024, 768);
        render(&model, 1280, 720);
        render(&model, 1366, 768);
        render(&model, 1440, 900);
        render(&model, 1920, 1080);
        render(&model, 2560, 1080);
        render(&model, 3440, 1440);
        render(&model, 3840, 2160);
        render(&model, 900, 900);
    }

    void run() {
        Model m;
        auto& ui = m.FieldUI;
        auto& book = m.FieldBook;
        auto& ctx = m.Context;
        m.click(850);
        screens(m, L"route.png");
        for (int i = 0; i < 6; ++i) {
            m.click(851 + i);
            m.Hover = 851 + i;
            screens(m);
            m.click(879);
            screens(m);
            m.click(857);
            m.click(878);
            screens(m);
        }
        m.Hover = -1;
        for (int pass = 0; pass < 3; ++pass)
            for (int i = 0; i < 6; ++i) {
                ctx.player = Bank::site(i).spot;
                ctx.minute = pass == 0 ? 992. : pass == 1 ? 1439. : 0.;
                ctx.weather = pass == 0 ? .87 : pass == 1 ? .05 : 1.;
                ctx.lessonMask = pass == 0 ? 0 : 63;
                m.bSandbox = pass == 2;
                m.click(850);
                expect(ui.id() == i, "open nearby station");
                screens(m, pass == 0 ? FString::Printf(L"site-%d.png", i) : FString{});
                m.click(859);
                const auto kind = ui.station().instrument;
                screens(m);
                m.Hover = 864;
                m.click(864);
                screens(m);
                m.Hover = -1;
                if (kind == Kind::Wind) {
                    for (int j = 0; j < 8; ++j) {
                        m.click(865 + j);
                        screens(m);
                    }
                    m.click(865 + (ui.answer() + 4) % 8);
                    m.click(864);
                    screens(m);
                    m.click(865 + (ui.answer() + 1) % 8);
                    m.click(864);
                    screens(m);
                    m.click(865 + ui.answer());
                } else {
                    if (kind == Kind::Rain) {
                        m.click(873);
                        screens(m);
                        m.click(874);
                        screens(m);
                        m.click(ui.station().duration == 5 ? 873 : 874);
                    }
                    for (int k = 0; k < 10; ++k)
                        m.click(863);
                    if (ui.answer() != ui.upper()) {
                        m.click(864);
                        screens(m);
                    }
                    for (int k = 0; k < 10; ++k)
                        m.click(862);
                    if (ui.answer() != ui.lower()) {
                        m.click(864);
                        screens(m);
                    }
                    while (ui.dial() < ui.answer())
                        m.click(861);
                }
                m.click(875);
                screens(m, pass == 0 ? FString::Printf(L"gauge-%d.png", i) : FString{});
                m.click(885);
                screens(m);
                ctx.onFoot = false;
                m.click(864);
                screens(m);
                ctx.onFoot = true;
                expect(m.click(864) == Act::Save && ui.view() == View::Receipt, "record");
                m.ToastTime = pass == 2 ? 1. : 0.;
                screens(m, pass == 0 ? FString::Printf(L"receipt-%d.png", i) : FString{});
                m.ToastTime = 0.;
                m.click(879);
                screens(m, pass == 1 ? FString::Printf(L"notes-%d.png", i) : FString{});
                m.click(859);
                m.click(864);
                m.click(864);
                if (ui.view() == View::Measure) {
                    m.click(885);
                    m.click(864);
                }
                expect(ui.view() == View::Receipt && ui.duplicate(), "same minute duplicate");
                screens(m);
            }
        book.reset();
        for (int i = 0; i < 6; ++i) {
            Bank::Row row{1, Bank::limit, 1439, int(i == 0), 1439, 7, 120, 340, 3600, 8, 0, 3, 32, 150, 0, 0};
            expect(book.restore(Bank::site(i).key, row.data(), Bank::width), "maximum record counts");
        }
        m.click(850);
        screens(m);
        m.click(879);
        for (int i = 0; i < 6; ++i) {
            m.click(851 + i);
            screens(m);
        }
    }
};
}

int main(int argc, char** argv) {
    Gdiplus::GdiplusStartupInput input;
    ULONG_PTR token{};
    if (Gdiplus::GdiplusStartup(&token, &input, nullptr) != Gdiplus::Ok)
        return 2;
    {
        Fixture fixture;
        fixture.previews = argc == 2 && std::string_view(argv[1]) == "--preview";
        fixture.run();
    }
    Gdiplus::GdiplusShutdown(token);
    std::printf("Observation HUD: %d frames, %d labels, %d zones, min text scale %.3f, %d failures\n", pages,
                totalLabels, totalZones, smallest, bad);
    return bad ? 1 : 0;
}
