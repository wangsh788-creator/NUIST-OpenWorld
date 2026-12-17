#include "Input/CampusCommands.h"
#include "TeachingPlan.h"
#include "PostureMenu.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#define UTF8_TO_TCHAR(x) (x)

namespace {
enum class ENLPage {
    Play,
    Phone,
    Postures,
    Photo
};
enum class EKeys {
    Zero,
    One,
    Two,
    Three,
    Four,
    Five,
    Six,
    Seven,
    NumPadZero,
    NumPadOne,
    NumPadTwo,
    NumPadThree,
    NumPadFour,
    NumPadFive,
    NumPadSix,
    NumPadSeven,
    Period,
    MiddleMouseButton,
    SpaceBar,
    LeftControl,
    RightControl,
    Comma,
    E,
    F,
    H,
    U,
    G,
    X,
    Y,
    J,
    K,
    C,
    RightMouseButton,
    Z,
    Escape,
    Enter,
    Left,
    Up,
    Right,
    Down,
    Click,
    P,
    None
};

struct Mode {
    bool value = false;

    bool active() const { return value; }

    bool posing() const { return value || drill.active(); }

    bool pending() const { return value; }

    struct {
        bool value = false;

        bool active() const { return value; }
    } drill;
};

struct ANingliuMode {
    ENLPage Page = ENLPage::Play;
    nl::Run* Sim;
    nl::TeachingPlan School;
    nl::PostureMenu PoseMenu;
    bool bGameStarted = true, bRide = false, bAutoExit = true, bSandbox = false, nearFriends = false;
    Mode Record, Track, Court, Sports, Action, Bump;

    struct {
        bool flying = false;
    } Flight;

    struct {
        struct {
            bool aboard = false;
        } state;
    } Line;

    struct {
        Mode toss;
    } Bikes;

    struct Mouse {
        int X = 0, Y = 0;
    };

    Mouse Cursor, LastCursor;
    int Hover = -1;
    std::string message;
    bool passthrough = false;

    explicit ANingliuMode(nl::Run& sim) : Sim(&sim) {}

    void Open(ENLPage page) { Page = page; }

    void Note(const char* text, double) { message = text; }

    bool CanMeetFriends() const { return nearFriends; }

    nl::PostureAccess PostureStatus(int) const;
    bool LeavePosture();
    void PostureAction(int);

    void read(EKeys key, int wheel = 0) {
        passthrough = false;
        message.clear();
        auto press = [&](EKeys input) {
            return input == key;
        };
        auto hold = press;
        const bool click = press(EKeys::Click), back = press(EKeys::Escape), confirm = press(EKeys::Enter);
        const bool prev = press(EKeys::Left), next = press(EKeys::Right), up = press(EKeys::Up),
                   down = press(EKeys::Down);
        const int scroll = wheel;
        if (Page == ENLPage::Postures && click && Hover >= 0) {
            PostureAction(Hover);
            return;
        }
#include "Input/PostureMenuKeys.inl"
        if (Page != ENLPage::Play) {
            passthrough = true;
            return;
        }
#include "Input/PosturePlayKeys.inl"
        passthrough = true;
    }
};

#include "Input/JourneyPostures.inl"
int checks = 0, failures = 0;

void test(bool ok, const char* message) {
    ++checks;
    if (!ok && ++failures < 25)
        std::cerr << "FAIL " << message << '\n';
}

void testMode(nl::Run& sim, bool sandbox) {
    ANingliuMode m(sim);
    m.bSandbox = sandbox;
    if (sandbox)
        sim.enableRoam();
    sim.place({-1765., 560.}, 0.);
    // Find room using the real campus loader, independently of the spawn point.
    for (int i = 0; i < 80 && sim.canPosture(2) != nl::PostureAccess::Ready; ++i)
        sim.place({-1765. + i * 3., 560.}, 0.);
    using Key = EKeys;
    for (int i = 0; i < 8; ++i)
        for (int alt = 0; alt < 3; ++alt) {
            m.read(alt ? Key::MiddleMouseButton : Key::Period);
            test(m.Page == ENLPage::Postures && !m.passthrough, "open via keyboard or mouse");
            if (alt == 2) {
                m.Hover = 941 + i;
                m.read(Key::Click);
                m.Hover = -1;
            } else
                m.read(Key(i + int(alt ? Key::NumPadZero : Key::Zero)));
            test(m.Page == ENLPage::Play && sim.posture.goal() == i && !m.passthrough,
                 "menu commits direct choices");
            sim.posture.advance(2.1);
            if (i) {
                test(sim.posture.settled() && !m.bAutoExit, "pose wins over automatic exit");
                m.read(Key::SpaceBar);
                test(!m.passthrough && !sim.posture.goal(), "space consumed once for posture");
                sim.posture.advance(1.);
            }
            m.read(Key::SpaceBar);
            test(m.passthrough, "normal jump key preserved");
        }
    m.read(Key::Period);
    m.read(Key::Up);
    test(m.PoseMenu.cursor == 6, "wrap up");
    m.read(Key::Left);
    test(m.PoseMenu.cursor == 7, "wrap left");
    m.read(Key::None, -1);
    test(m.PoseMenu.cursor == 1, "wheel follows grid");
    m.read(Key::Right);
    m.read(Key::Down);
    test(m.PoseMenu.cursor == 2, "keyboard preview");
    m.Cursor.X = 6;
    m.Hover = 947;
    m.read(Key::None);
    m.LastCursor = m.Cursor;
    test(m.PoseMenu.cursor == 6, "mouse hover");
    m.read(Key::Left);
    m.read(Key::None);
    test(m.PoseMenu.cursor == 7, "stationary pointer cannot undo navigation");
    m.read(Key::Escape);
    test(!sim.posture.active() && m.Page == ENLPage::Play, "preview cancels");
    m.read(Key::RightControl);
    test(sim.posture.goal() == 1, "right Ctrl crouches");
    sim.posture.advance(1.);
    m.read(Key::Comma);
    test(sim.posture.goal() == 2 && sim.posture.mode() == 1, "change pose through neutral");
    sim.posture.advance(2.);
    m.read(Key::Comma);
    sim.posture.advance(2.);
    test(!sim.posture.active(), "prone toggle");
    m.read(Key::LeftControl);
    m.read(Key::LeftControl);
    sim.posture.advance(2.);
    test(!sim.posture.active(), "quick toggle");
    for (int i : {3, 6}) {
        m.read(Key::Period);
        m.PostureAction(941 + i);
        sim.posture.advance(1.);
        m.nearFriends = true;
        for (Key k : {Key::P, Key::F, Key::E}) {
            m.read(k);
            test(m.passthrough && sim.posture.mode() == i, "photo gesture preserved");
        }
        m.Page = ENLPage::Photo;
        m.read(Key::SpaceBar);
        test(m.passthrough && sim.posture.mode() == i, "photo shutter owns space");
        m.nearFriends = false;
        m.Page = ENLPage::Play;
        m.read(Key::H);
        test(m.passthrough && !sim.posture.active(), "court stows previous gesture");
    }
    for (Key key : {Key::F, Key::E, Key::H, Key::X, Key::Y, Key::G, Key::U, Key::J, Key::K, Key::C, Key::Click,
                    Key::RightMouseButton}) {
        m.read(Key::LeftControl);
        sim.posture.advance(2.);
        m.read(key);
        test(m.passthrough && !sim.posture.active(), "ordinary interaction resumes");
    }
    for (bool* busy : {&m.bRide, &m.Flight.flying, &m.Line.state.aboard, &m.Track.value, &m.Court.value,
                       &m.Sports.value, &m.Action.drill.value}) {
        *busy = true;
        for (Key key : {Key::LeftControl, Key::Comma, Key::Period}) {
            m.read(key);
            test(m.passthrough && !sim.posture.active() && m.Page == ENLPage::Play,
                 "reserved controls left alone");
        }
        *busy = false;
    }
    for (bool* busy : {&m.Action.value, &m.Record.value, &m.Bikes.toss.value, &m.Bump.value}) {
        *busy = true;
        m.PostureAction(940);
        test(m.Page == ENLPage::Play && !m.message.empty(), "activity rejects menu");
        *busy = false;
    }
    m.School.enter(0);
    m.School.sync(sim);
    m.School.seat = 0;
    m.read(Key::SpaceBar);
    test(m.passthrough, "classroom retains seat controls");
    m.read(Key::Period);
    test(m.Page == ENLPage::Play && !m.message.empty(), "no sitting twice");
    m.School.seat = -1;
    m.School.between = 0;
    m.read(Key::Period);
    test(m.Page == ENLPage::Play && !m.message.empty(), "stairs have a clear explanation");
    m.School.between = -1;
    for (int i = 0; i < 80; ++i) {
        m.School.pos = {-6. + i * .17, 0.};
        if (m.School.canPosture(1) == nl::PostureAccess::Ready)
            break;
    }
    m.School.sync(sim);
    m.read(Key::LeftControl);
    test(sim.posture.goal() == 1, "indoor local collision used");
    m.read(Key::F);
    test(!sim.posture.active(), "indoor interaction stows pose");
    m.read(Key::Period);
    m.PostureAction(954);
    m.PostureAction(953);
    m.read(Key::Enter);
    test(m.Page == ENLPage::Play, "Enter on current pose closes menu");
}
}

int main(int argc, char** argv) {
    std::ifstream map(argc > 1 ? argv[1] : "Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(map)), {});
    nl::City city;
    if (bytes.empty() || !city.load(bytes.data(), bytes.size()))
        return 3;
    for (bool sandbox : {false, true}) {
        nl::Run sim(city);
        testMode(sim, sandbox);
    }
    std::cout << checks << " input checks, " << failures << " failures\n";
    return failures ? 1 : 0;
}
