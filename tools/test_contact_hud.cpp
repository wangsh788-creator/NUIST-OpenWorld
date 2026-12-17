// Windows-only layout harness for ContactHUD.inl. The tests reuse the actual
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
#include "ContactSession.h"
#include "LibraryPages.h"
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
    Contacts
};
constexpr uint32 Ivory = 0xfff8e8, White = 0xffffff, Sun = 0xffac53, Amber = 0xffc779, Ice = 0x9bd5c9,
                 BlueBlack = 0x061826, Deep = 0x0e2d3b, Pale = 0xc1d3da, Ink = 0x0a2232, Sky = 0x84d8ff;
using Act = nl::ContactAction;
using View = nl::ContactView;
using Event = nl::ContactEvent;
using Bank = nl::CampusContacts;

struct Model {
    nl::ContactSession ContactUI;
    nl::CampusContacts Contacts;
    nl::ContactContext Context{};
    nl::Pose player{{-1526.32, 253.134}, .075, 0.};
    bool bSandbox = false;
    int Hover = -1;
    double ToastTime = 0.;
    FString Toast = L"旅程存档失败，进度仍在本次游戏中。请返回校园后按 F6 重试。";

    nl::ContactContext ContactContext() const { return Context; }

    Act click(int code) { return ContactUI.act(code, Contacts, Context); }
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
        const auto pose = M->player;
        const bool roam = M->bSandbox;
        ++pages;
        const auto page = ENLPage::Contacts;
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
            expect(code >= 801 && code <= 825 && actions.insert(code).second, "duplicate or invalid action");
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
#include "HUD/ContactHUD.inl"
        };
        drawPage();
        const auto& ui = M->ContactUI;
        const auto& entry = M->Contacts.entry(ui.id());
        std::set<int> expected{801, 802, 803, 804, 805, 806, 821};
        switch (ui.view()) {
            case View::Chat:
                expected.insert({807, 808, 809, 810});
                if (entry.active())
                    expected.insert({811, 814, 815, 816});
                else
                    expected.insert({812, 813});
                break;
            case View::Gifts:
                expected.insert({818, 819, entry.active() ? 820 : 812 + ui.gift()});
                break;
            case View::Letter:
                if (entry.unlocked() < 2)
                    expected.insert(820);
                break;
            case View::Confirm:
                expected = {817, 820};
                break;
        }
        expect(actions == expected, "wrong controls for this screen");
        for (int code : actions) {
            auto copy = *M;
            const auto result = copy.click(code);
            expect(result != Act::Ignored, "displayed control has no action");
            if (code == 817)
                expect(result == Act::Save && !copy.Contacts.entry(ui.id()).active(), "cancel confirmation");
            if (code == 814)
                expect(result == Act::Go && copy.Contacts.tracked() == ui.id(), "start walking");
            if (code == 821)
                expect(result == Act::Close, "close phone");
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
        auto& contacts = m.Contacts;
        auto& ctx = m.Context;
        auto& ui = m.ContactUI;
        expect(m.click(800) == Act::Update, "open");
        screens(m, L"chat.png");
        for (int i = 0; i < 3; ++i) {
            m.click(801 + i);
            for (int variant = 0; variant < 5; ++variant) {
                ctx.minute = variant == 4 ? 1439. : variant == 3 ? 1060. : variant == 1 ? 610. : 992.;
                ctx.weather = variant == 2 ? .98 : variant == 1 ? .41 : 0.;
                ctx.lessons = variant == 4 ? 6 : variant;
                ctx.late = variant == 3;
                ctx.groupPhoto = variant == 4;
                m.bSandbox = variant == 1;
                for (int code = 807; code <= 810; ++code) {
                    m.Hover = code;
                    expect(m.click(code) == Act::Update, "reply");
                    screens(m);
                }
            }
            m.Hover = -1;
            m.click(806);
            screens(m, i == 1 ? L"locked-letter.png" : L"");
            m.click(805);
            for (int j = 0; j < 2; ++j) {
                m.click(818 + j);
                screens(m);
            }
            m.click(804);
        }
        m.bSandbox = false;
        ctx = {};
        for (int branch = 0; branch < 2; ++branch) {
            for (int i = 0; i < 3; ++i) {
                m.click(801 + i);
                expect(m.click(812 + branch) == Act::Save, "invite");
                screens(m);
            }
            for (int i = 0; i < 3; ++i) {
                m.click(801 + i);
                m.Hover = -1;
                for (int step = 0; step < 3; ++step) {
                    m.click(811);
                    screens(m, i == 1 && branch == 1 && step == 1 ? L"active.png" : L"");
                    expect(m.click(815) == Act::Save, "toggle tracker");
                    screens(m);
                    m.click(815);
                    m.click(805);
                    screens(m);
                    m.click(804);
                    for (int code = 807; code <= 811; ++code) {
                        m.Hover = code;
                        m.click(code);
                        screens(m);
                    }
                    m.Hover = -1;
                    expect(m.click(816) == Act::Update, "cancel prompt");
                    m.ToastTime = step == 2 && i == 1 ? 1. : 0.;
                    screens(m, step == 2 && i == 1 && branch == 0 ? L"confirm.png" : L"");
                    m.ToastTime = 0.;
                    expect(m.click(820) == Act::Update && contacts.entry(i).active(), "keep");
                    if (step == 0)
                        expect(contacts.interact(i, Bank::meeting(i), ctx) == Event::Started, "meet");
                    if (step == 1) {
                        Event event;
                        if (i == 0 && branch == 0)
                            event = contacts.read(11, ctx);
                        else if (i == 1 && branch == 0)
                            event = contacts.courtStep(0, 0, 1, 1, ctx);
                        else if (i == 2 && branch == 1)
                            event = contacts.study(3, ctx);
                        else
                            event = contacts.interact(i, Bank::objective(i, branch), ctx);
                        expect(event == Event::Recorded || event == Event::Scored, "proof");
                    }
                    if (step == 2)
                        expect(contacts.interact(i, Bank::meeting(i), ctx) == Event::Delivered, "deliver");
                }
                ui.reward(i, contacts);
                screens(m, FString::Printf(L"gift-%d-%d.png", i, branch));
                m.click(806);
                screens(m, i == 2 && branch == 1 ? L"letter.png" : L"");
                m.click(820);
                screens(m);
            }
        }
        for (int i = 0; i < 3; ++i)
            for (int branch = 0; branch < 2; ++branch) {
                const int details = i == 0 && branch == 0   ? Bank::books
                                    : i == 2 && branch == 1 ? 6
                                    : i == 1 && branch == 0 ? 2
                                                            : 1;
                for (int d = 0; d < details; ++d) {
                    contacts.reset();
                    Bank::Row row{1, 0, -1, branch, -1, -1, -1, 0, 0, -1, -1, -1, 0, -1, -1, -1};
                    row[8 + branch * 4] = Bank::limit;
                    row[9 + branch * 4] = 1439;
                    row[10 + branch * 4] = d % 5;
                    row[11 + branch * 4] = d;
                    expect(contacts.restore(Bank::profile(i).key, row.data(), Bank::width), "gift load");
                    ui.reward(i, contacts);
                    screens(m);
                }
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
    std::printf("Contact HUD: %d frames, %d labels, %d zones, min text scale %.3f, %d failures\n", pages,
                totalLabels, totalZones, smallest, bad);
    return bad ? 1 : 0;
}
