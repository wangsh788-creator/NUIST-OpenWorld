#include "Input/CampusCommands.h"
// C++20 standalone HUD/input harness. Compile with City.cpp, Pathfinder.cpp,
// Movement.cpp and BikeFleet.cpp. Run from the repository root.
// Draw callbacks validate design coordinates. This does not emulate UE rendering.
#include "CampusBusUI.h"
#include "BusRecovery.h"
#include "BikeFleet.h"
#include <iostream>
#include <fstream>
#include <iterator>
#include <cwchar>
#include <memory>
using uint32 = uint32_t;
using int32 = int32_t;
using TCHAR = wchar_t;
using Box = nl::busui::Box;
using V = nl::V;
namespace ui = nl::busui;
#define TEXT(x) L##x
static int checks = 0, errors = 0, frames = 0, areas = 0;

static void check(bool ok, const char* description) {
    ++checks;
    if (!ok && ++errors < 18)
        std::cerr << "Failed " << description << "\n";
}

struct FString : std::wstring {
    using std::wstring::wstring;
    FString() = default;

    FString(std::wstring x) : std::wstring(std::move(x)) {}

    const wchar_t* operator*() const { return c_str(); }

    static FString FromInt(int value) { return std::to_wstring(value); }

    template <class... A> static FString Printf(const wchar_t* pattern, A... args) {
        wchar_t buffer[100] = {};
        std::swprintf(buffer, 100, pattern, args...);
        return buffer;
    }
};

static FString UTF8_TO_TCHAR(const char* utf8) {
    FString value;
    for (const char* p = utf8; *p; ++p) {
        const unsigned c = static_cast<unsigned char>(*p);
        if (c < 128)
            value += wchar_t(c);
        else if ((c & 192) != 128)
            value += L'字';
    }
    return value;
}
enum class ENLPage {
    Map,
    Play
};
enum class EKeys {
    L,
    One,
    Two,
    Three,
    Four,
    Five,
    Six,
    F,
    J,
    V,
    I,
    M,
    Tab,
    F1,
    F2,
    F5,
    F6,
    F9,
    P,
    Right,
    Left,
    Up,
    Down,
    Q,
    Z,
    Zero,
    B,
    T,
    LeftControl,
    Comma,
    Period,
    R,
    LeftShift,
    RightShift,
    Other
};
using FKey = EKeys;

struct Flag {
    bool on = false;

    bool active() const { return on; }

    bool pending() const { return on; }
};

struct Runner {
    nl::Run sim;

    explicit Runner(const nl::City& city) : sim(city) {}

    nl::Run* Get() { return &sim; }

    nl::Run* operator->() { return &sim; }

    const nl::Run* operator->() const { return &sim; }

    nl::Run& operator*() { return sim; }

    const nl::Run& operator*() const { return sim; }

    explicit operator bool() const { return true; }
};

struct ANingliuMode {
    const nl::City& City;
    Runner Sim;
    nl::BikeFleet Bikes;
    nl::CampusBus Line;
    nl::BusRecovery BusRelief;
    ui::State BusUI;

    struct {
        void Sound(const wchar_t*, double, double = 1.) const {}
    } Scene;

    struct {
        void reset() {}
    } Foot, Bump;

    int Gesture = 0, RouteMode = -1;
    bool bSportsMap = false;
    double RouteLength = 0.;
    std::vector<V> Route;
    bool bSandbox = false, propagated = false;

    struct {
        bool flying = false;
    } Flight;

    struct {
        Flag drill;

        void stop() { drill.on = false; }
    } Action;

    Flag School, Court, Record;

    struct Goal {
        V Location{};
        FString Label;
        double Height = 0.;
        bool IsSet = false;
    } Pin;

    ENLPage Page = ENLPage::Play;
    bool bFirst = false, bRide = false, bAutoExit = false, bViewSet = false, conflict = false;
    int TrackedBike = -1, StationPath = -1, Hover = -1;
    double ViewPitch = 0, ViewYaw = 0, SoundVolume = 1, MapSize = 1775.;
    V MapCenter{-1920, 414};

    explicit ANingliuMode(const nl::City& c) : City(c), Sim(c) { Bikes.init(*Sim); }

    FString Clock() const { return L"18:30"; }

    int GuardHere() const { return conflict ? 0 : -1; }

    int SchoolDoor() const { return -1; }

    bool CanMeetFriends() const { return false; }

    void Open(ENLPage to) { Page = to; }

    void ClearPin() { Pin = {}; }

    void Note(const FString&, double) {}

    void TurnView(double, double, double) {}

    bool TrackingRecovery() const { return false; }

    bool CanPauseRecovery() const { return false; }

    void TrackRecovery(bool) {}

    void BusAction(int);
    void CancelBus();
    void BusEventResult(nl::CampusBus::Event);

    void input(FKey key, FKey modifier = EKeys::Other) {
        propagated = false;

        struct Device {
            void GetInputMouseDelta(float&, float&) const {}
        } device;

        auto* Controller = &device;
        const auto press = [&](FKey k) {
            return key == k;
        };
        const auto hold = [&](FKey k) {
            return modifier == k;
        };
        const auto axis = [](FKey, FKey) {
            return 0.;
        };
        constexpr bool back = false;
        constexpr double Dt = 1. / 60.;
        nl::Commands Cmd;
#include "Input/BusKeys.inl"
        propagated = true;
        (void)Cmd;
    }
};

#include "Input/BusAction.inl"

struct Screen {
    ANingliuMode* M;
    std::vector<std::pair<int, Box>> zones;
    Box viewport{}, map{};
    bool chart = false, roam = true;

    int hit(V p) const {
        int code = -1;
        for (const auto& z : zones)
            if (z.second.contains(p))
                code = z.first;
        return code;
    }

    void draw(double width, double height) {
        const double s = std::min(width / 1410., height / 847.), W = width / s, H = height / s, margin = 39.;
        viewport = {0, 0, W, H};
        zones.clear();
        ++frames;
        constexpr uint32 BlueBlack = 0x061826, Ink = 0x0a2232, White = 0xffffff, Ivory = 0xf6f4ee,
                         Ice = 0x9bd5c9, Deep = 0x0e2d3b, Pale = 0xc1d3da;
        const auto pose = M->Sim->focus();
        auto test = [&](Box b, const char* hint) {
            check(b.w >= 0. && b.h >= 0. && viewport.contains(b), hint);
            if (chart)
                check(map.contains(b), "mark within map");
        };
        auto zone = [&](int code, double x, double y, double w, double h) {
            test({x, y, w, h}, "hotspot visible");
            ++areas;
            zones.push_back({code, {x, y, w, h}});
            return M->Hover == code;
        };
        auto rect = [&](double x, double y, double w, double h, uint32, double = 1.) {
            test({x, y, w, h}, "rect");
        };
        auto word = [&](const FString& text, double x, double y, double px, uint32, bool = false,
                        double align = 0., double = 1., bool = false, double maxW = 0.) {
            double len = 0.;
            for (auto ch : text)
                len += px * (ch >= 0x3000 ? 1. : ch == L' ' ? .34 : .606);
            if (maxW > 0.)
                len = std::min(maxW, len);
            test({x - align * len, y - px * .5, len, px}, "label");
        };
        auto line = [&](double x, double y, double x2, double y2, uint32, double = 1., double = 1.) {
            test({std::min(x, x2), std::min(y, y2), std::abs(x2 - x), std::abs(y2 - y)}, "stroke");
        };
        auto badge = [&](const FString&, double x, double y, double w, double h, uint32, uint32) {
            test({x, y, w, h}, "badge");
        };
        auto button = [&](int code, double x, double y, double w, double h, const FString&, const FString&,
                          bool = false) {
            zone(code, x, y, w, h);
        };
        auto diamond = [&](double x, double y, double r, uint32) {
            test(Box::around({x, y}, 2 * r, 2 * r), "diamond");
        };
        auto weather = []() {
            return FString(L"阵雨");
        };
        auto toast = []() {
        };
#include "HUD/BusHUDText.inl"
        auto localMap = [&](double x, double y, double w, double h, V center, double size, bool full) {
            map = {x, y, w, h};
            chart = true;
            const double step = w / size;
            const auto at = [&](V p) {
                return (p - center) * step + map.centre();
            };
            const auto play = at(pose.p);
            const auto segmentOnMap = [&](V a, V b, uint32, double pen, double opacity) {
                check(std::isfinite((b - a).len()) && pen > 0 && opacity <= 1., "valid clipped route input");
            };
#include "HUD/BusMapTrail.inl"
            if (full)
                zone(31, x, y, w, h);
#include "HUD/BusMapHUD.inl"
            chart = false;
        };
        if (M->Page == ENLPage::Map) {
            localMap(46., 99., W - 386., H - 161., M->MapCenter, M->MapSize, true);
            return;
        }
#include "HUD/BusPassengerHUD.inl"
    }
};

static void testMap(ANingliuMode& m, Screen& screen) {
    constexpr std::array<V, 14> displays{{{640, 360},
                                          {800, 600},
                                          {1024, 768},
                                          {1280, 720},
                                          {1366, 768},
                                          {1920, 1080},
                                          {3840, 2160},
                                          {2560, 1080},
                                          {3440, 1440},
                                          {5120, 1440},
                                          {7680, 2160},
                                          {1440, 1440},
                                          {1080, 1920},
                                          {920, 1540}}};
    for (V size : displays) {
        m.Page = ENLPage::Map;
        m.BusUI.open = false;
        m.Line.restore({});
        m.Sim->player = m.Line.stops[0].curb;
        m.bSportsMap = true;
        screen.draw(size.x, size.z);
        const auto tab = ui::Drawer(screen.map, false).tab.centre();
        check(screen.hit(tab) == 31 && screen.zones.size() == 1, "no bus hotspots on the sports map");
        screen.roam = false;
        screen.draw(size.x, size.z);
        check(screen.hit(tab) == ui::toggle, "sports do not mask the regular map");
        screen.roam = true;
        m.Line.state.waiting = 0;
        screen.draw(size.x, size.z);
        check(screen.hit(tab) == ui::toggle, "a pending bus keeps its controls");
        m.Line.restore({});
        m.bSportsMap = false;
        screen.draw(size.x, size.z);
        auto layout = ui::Drawer(screen.map, false);
        check(screen.hit(layout.tab.centre()) == ui::toggle, "collapsed route click");
        m.input(EKeys::L);
        check(m.BusUI.open, "open by keyboard");
        screen.draw(size.x, size.z);
        layout = ui::Drawer(screen.map, true);
        check(screen.hit(layout.body.centre()) != 31, "no click through drawer");
        check(screen.hit(layout.centre.centre()) == ui::fit, "recenter bus map");
        for (int i = 0; i < ui::count; ++i) {
            const auto px =
                (m.Line.stops[i].curb.p - m.MapCenter) * (screen.map.w / m.MapSize) + screen.map.centre();
            check(!layout.hides(Box::around(px, 26., 26.)), "line fit keeps station clear");
            const auto choice = screen.hit(layout.rows[i].centre());
            check(choice == ui::stopBase + i, "station row hit");
            m.BusAction(choice);
            check(m.Pin.IsSet && ui::pinned(m.Line, m.Pin.Location) == i, "navigate to correct curb");
        }
        for (double zoom : {225., 480., 1140., 2400., 4050.}) {
            m.MapSize = zoom;
            for (V centre : std::array<V, 5>{{{-3300., -1090.},
                                              {100., 1720.},
                                              m.Line.pose().p,
                                              m.Line.stops[4].curb.p,
                                              {-1440., 264.}}}) {
                m.MapCenter = centre;
                m.Hover = ui::stopBase + 3;
                screen.draw(size.x, size.z);
                check(screen.hit(layout.body.centre()) != 31, "drawer priority retained when panned");
                check(screen.hit(layout.main.centre()) == ui::action, "curb command clickable");
            }
        }
        m.Line.queue(m.Sim->player);
        screen.draw(size.x, size.z);
        check(screen.hit(layout.jump.centre()) == ui::skip, "skip queue hotspot");
        m.Open(ENLPage::Play);
        screen.draw(size.x, size.z);
        check(screen.zones.empty(), "walk HUD no hidden controls");
        const double logicalW = screen.viewport.w, logicalH = screen.viewport.h;
        const ui::RideLayout cabin(logicalW, logicalH);
        check(screen.viewport.contains(cabin.wait) && screen.viewport.contains(cabin.strip) &&
                  screen.viewport.contains(cabin.info) && screen.viewport.contains(cabin.actions),
              "passenger layers visible");
        check(!cabin.map.covers(cabin.strip) && !cabin.map.covers(cabin.actions), "minimap stays clear");
        for (int i = 0; i < ui::count; ++i) {
            const auto& halt = m.Line.stops[i];
            for (double phase : {.05, .46, 2.5, 6.28, 11., 17., 24.}) {
                check(m.Line.restore({halt.arrival + phase, -1, true, true, (i + 3) % ui::count}),
                      "state setup");
                m.Sim->player = m.Line.seat();
                screen.draw(size.x, size.z);
                check(screen.zones.empty(), "passenger mini-map no hidden controls");
                const auto leg = ui::leg(m.Line);
                check(leg.from == i && leg.to == (i + 1) % ui::count && leg.fraction >= 0. &&
                          leg.fraction <= 1.,
                      "next point and leg fraction");
            }
        }
    }
}

static void testKeys(ANingliuMode& m, Screen& screen) {
    m.Page = ENLPage::Play;
    m.Line.restore({});
    m.BusUI.open = false;
    const auto stop = m.Line.stops[2];
    m.Sim->player = stop.curb;
    m.conflict = true;
    m.input(EKeys::F);
    check(m.Line.state.waiting < 0, "preserve higher priority F command");
    m.input(EKeys::J);
    check(m.Line.state.waiting == 2, "fallback wait key");
    m.input(EKeys::F);
    check(m.Line.state.waiting == -1, "cancel queue");
    m.conflict = false;
    m.input(EKeys::F);
    check(m.Line.state.waiting == 2, "normal wait");
    m.input(EKeys::J);
    check(m.Line.state.aboard && m.Line.currentStop() == 2, "manual fast pickup");
    for (auto key : {EKeys::LeftControl, EKeys::Comma, EKeys::Period, EKeys::Q, EKeys::B, EKeys::T, EKeys::Z}) {
        m.input(key);
        check(!m.propagated && m.Line.state.aboard, "passenger swallows on-foot actions");
    }
    for (auto key : {EKeys::P, EKeys::Tab, EKeys::F1, EKeys::F6, EKeys::F9}) {
        m.input(key);
        check(m.propagated, "global shortcut reachable aboard");
    }
    m.bSandbox = true;
    for (auto key :
         {EKeys::Q, EKeys::Z, EKeys::One, EKeys::Two, EKeys::Five, EKeys::Zero, EKeys::B, EKeys::T}) {
        m.input(key);
        check(m.propagated, "roaming shortcut reachable aboard");
    }
    m.bSandbox = false;
    m.input(EKeys::V);
    check(!m.bFirst, "switch view");
    m.input(EKeys::M);
    check(m.Page == ENLPage::Map && m.BusUI.open, "open full line from seat");
    m.input(EKeys::Five);
    check(m.Line.state.exitStop == 4, "reserve on keyboard");
    screen.draw(1280., 720.);
    const ui::Drawer layout(screen.map, true);
    m.BusAction(screen.hit(layout.rows[4].centre()));
    check(!m.Line.state.requested, "toggle booked stop");
    m.BusAction(screen.hit(layout.rows[0].centre()));
    check(m.Line.state.exitStop == 0, "book across seam");
    m.Open(ENLPage::Play);
    check(m.Line.advance(m.Line.eta(0) + .6, m.Sim->player) == nl::CampusBus::Event::Alighted &&
              m.Line.nearStop(m.Sim->player) == 0,
          "arrive at booked stop");
    m.input(EKeys::F);
    check(m.Line.state.aboard, "open-door boarding");
    m.Line.advance(9., m.Sim->player);
    m.input(EKeys::F);
    check(m.Line.state.exitStop == 1, "request next");
    m.input(EKeys::F);
    check(!m.Line.state.requested, "cancel reservation");
    m.Line.advance(m.Line.eta(1) + .6, m.Sim->player);
    m.input(EKeys::F);
    check(!m.Line.state.aboard && m.Line.nearStop(m.Sim->player) == 1, "manual alight");
    m.Sim->driving = 2;
    m.input(EKeys::F);
    check(!m.Line.state.aboard, "hand-driven bus preserved");
    m.Sim->driving = -1;
    m.bRide = true;
    m.input(EKeys::F);
    check(!m.Line.state.aboard, "train keys preserved");
    m.bRide = false;
    m.School.on = true;
    m.input(EKeys::F);
    check(!m.Line.state.aboard, "indoor keys preserved");
    m.School.on = false;
    m.Flight.flying = true;
    m.input(EKeys::F);
    check(!m.Line.state.aboard, "flight keys preserved");
    m.Flight.flying = false;
    m.input(EKeys::R);
    check(m.propagated, "R remains available off the line");
    m.Line.restore({9., -1, true, true, 1, 0.});
    m.Sim->player = m.Line.seat();
    m.input(EKeys::R);
    check(m.Line.state.aboard, "R ignored during short delay");
    for (int i = 0; i < 25; ++i)
        m.BusRelief.tick(m.Line, *m.Sim, .1);
    screen.draw(1280., 720.);
    for (auto key : {EKeys::LeftShift, EKeys::RightShift}) {
        m.input(EKeys::R, key);
        check(m.Line.state.aboard && m.Line.state.requested, "Shift+R never releases");
    }
    m.Page = ENLPage::Map;
    m.input(EKeys::R);
    check(m.Line.state.aboard, "map R never releases");
    m.Page = ENLPage::Play;
    m.Pin = {{-1700, 100}, L"keep", 0., true};
    m.input(EKeys::R);
    check(!m.Line.state.aboard && m.Line.nearStop(m.Sim->player) == 0 && !m.propagated && m.Pin.IsSet &&
              m.Pin.Label == L"keep",
          "delayed rider returns once and keeps navigation");
    m.CancelBus();
    m.Flight.flying = false;
    for (int i = 0; i < ui::count; ++i) {
        const double t = m.Line.stops[i].arrival;
        for (double offset : {0., .01, .2, .46, .53, 5.9, 6.22, 6.48, 9., 14.}) {
            m.Line.restore({t + offset, i});
            check(std::abs(ui::estimate(m.Line, i).board - m.Line.waitTime()) < 1.e-7,
                  "exact boarding estimate");
        }
    }
}

int main() {
    std::ifstream in("Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
    nl::City city;
    if (!city.load(bytes.data(), bytes.size()))
        return 2;
    nl::Pathfinder nav(city);
    ANingliuMode m(city);
    if (!m.Line.build(city, nav))
        return 3;
    Screen screen;
    screen.M = &m;
    testMap(m, screen);
    testKeys(m, screen);
    std::cout << frames << " HUD passes, " << areas << " hotspots, " << checks << " checks, " << errors
              << " failures\n";
    return errors ? 1 : 0;
}
