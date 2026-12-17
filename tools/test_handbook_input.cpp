#include "Input/CampusCommands.h"
// Compile the actual input and overlay actions without starting the engine.
// The small stubs stand in for UI services and branch states. Detection of
// sites, track lanes, actual bus stops and player poses uses production code.
#include "CampusHandbook.h"
#include "CampusStory.h"
#include "TeachingPlan.h"
#include "CampusBusUI.h"
#include "FieldSports.h"
#include "ObservationSession.h"
#include "CourtPlay.h"
#include "CampusAction.h"
#include <fstream>
#include <iterator>
#include <iostream>
#include <set>
#include <string_view>
#include <vector>

#define TEXT(x) x
enum class ENLPage {
    Home,
    Profile,
    Play,
    Map,
    Phone,
    Pause,
    Photo,
    Album,
    Help,
    Bikes,
    Scan,
    Inspection,
    TransitCard,
    Roam,
    Directory,
    Journal,
    Lesson,
    Bag,
    Repairs,
    Postures,
    Contacts,
    Observation,
    Story
};
enum class EKeys {
    None,
    One,
    Two,
    Three,
    Four,
    Five,
    NumPadOne,
    NumPadTwo,
    NumPadThree,
    NumPadFour,
    NumPadFive,
    W,
    A,
    S,
    D,
    Left,
    Right,
    Up,
    Down,
    PageUp,
    PageDown,
    MouseScrollUp,
    MouseScrollDown,
    Tab,
    Home,
    F1,
    F2,
    F3,
    F5,
    F6,
    F9,
    F10,
    F11,
    End,
    LeftShift,
    RightShift,
    LeftControl,
    RightControl,
    SpaceBar,
    Enter,
    BackSpace,
    Escape,
    LeftMouseButton,
    RightMouseButton,
    MiddleMouseButton,
    Q,
    R,
    P,
    T,
    C,
    K,
    N,
    O,
    G,
    H,
    Y,
    I,
    X,
    B,
    F,
    Z,
    V,
    L
};
using FKey = EKeys;

struct FVector2D {
    double X = 0., Y = 0.;
};

struct Zone {
    FVector2D Pos, Size;
    int Value = 0;
};

struct Hotspots : std::vector<Zone> {
    void Reset() { clear(); }
};

struct Active {
    bool on = false, released = false;

    bool active() const { return on; }

    bool pending() const { return on; }

    void cancel() {}
};

struct ANingliuMode {
    nl::handbook::Bookmark<ENLPage> Handbook;
    ENLPage Page = ENLPage::Play, Previous = ENLPage::Home;
    const nl::City& City;
    nl::Run* Sim;
    nl::S8* Train;
    nl::CampusBus& Line;
    int StationPath = -1, TrackedBike = -1, QuestStep = 1, BikeSelect = 0, Hover = -1, PageChoice = 0;
    int pointers = 0, unsafe = 0, screen = 0, guard = -1, notes = 0;
    bool bSandbox = false, bRide = false, bPhotoDelay = false, bGameStarted = true, bInputName = false,
         bPausedStory = false;
    bool bCourtHeld = false, bCourtTap = false, maySkip = false, group = false, route = false, observe = true;
    double PhaseSeconds = 1.25;

    struct {
        bool flying = false;
    } Flight;

    struct {
        bool open = false;
    } BusUI;

    struct {
        bool busy = false;

        bool offered(const nl::CampusBus&) const { return busy; }
    } BusRelief;

    struct {
        int choice = 0;
    } PortraitFriends;

    struct : Active {
        bool inside = false;
        int seat = -1, site = -1;

        bool library() const { return inside; }

        bool social() const { return nl::commons::valid(site); }
    } School;

    int StoryPanel = 0;
    nl::story::Issue Edition;

    bool StoryLive() const { return bGameStarted && !bSandbox && QuestStep >= 3; }

    bool InFinale() const { return Page == ENLPage::Story && StoryPanel == 3; }

    struct {
        Active toss;
        bool quest = false;
        int target = -1;

        bool onQuest() const { return quest; }

        bool valid(int id) const { return id == 1; }

        int interactionTarget(const nl::Run&, int) const { return target; }

        bool returning(const nl::Run&) const { return false; }
    } Bikes;

    struct {
        int neighbor = -1;

        int nearby(int) const { return neighbor; }
    } Contacts;

    struct {
        nl::ObservationView state = nl::ObservationView::Route;

        nl::ObservationView view() const { return state; }
    } FieldUI;

    struct PoseCheck {
        bool onFoot = true;
    };

    PoseCheck ObservationContext() const { return {observe}; }

    Active Record, Court, Track;

    struct {
        double confirm = 0.;
        bool arming = false, buffer = false;
        Active drill;
    } Action;

    nl::ActionInput Gesture;
    nl::sports::Match Sports;
    nl::sports::Input SportKeys;

    bool CanSkipPhoto() const { return maySkip; }

    bool CanMeetFriends() const { return group; }

    int GuardHere() const { return guard; }

    int SchoolDoor() const { return -1; }

    int ContactHere() const { return 0; }

    bool TrackingRecovery() const { return route; }

    void Note(const char*, double) { ++notes; }

    void MenuPointer() { ++pointers; }

    void ToggleScreen() { ++screen; }

    Hotspots Clicks;
    FVector2D Cursor{}, LastCursor{};
    bool pointer = true;
    float px = 0., py = 0.;
    std::set<FKey> downKeys, pressed, observed;

    bool GetMousePosition(float& u, float& v) const {
        u = px;
        v = py;
        return pointer;
    }

    bool IsInputKeyDown(FKey key) const { return downKeys.count(key) != 0; }

    bool WasInputKeyJustPressed(FKey key) const { return pressed.count(key) != 0; }

    nl::handbook::Focus ManualFocus() const;
    void ManualAction(int code);

    void Act(int code) {
        if (code == 2 || Page == ENLPage::Help) {
            ManualAction(code);
            return;
        }
        ++unsafe;
    }

    void input(std::initializer_list<FKey> tapped = {}, std::initializer_list<FKey> held = {}) {
        pressed = tapped;
        downKeys = held;
        observed.clear();
        auto* Controller = this;
#include "Input/HandbookRelease.inl"
        const bool confirm = press(EKeys::Enter), back = press(EKeys::Escape) || press(EKeys::BackSpace);
        const bool up = press(EKeys::Up) || press(EKeys::W), down = press(EKeys::Down) || press(EKeys::S);
        const bool prev = press(EKeys::Left) || press(EKeys::A), next = press(EKeys::Right) || press(EKeys::D);
        const int scroll = (press(EKeys::MouseScrollUp) ? 1 : 0) - (press(EKeys::MouseScrollDown) ? 1 : 0);
        const bool click = press(EKeys::LeftMouseButton);
#include "Input/HandbookKeys.inl"
        for (auto key : downKeys)
            if (hold(key))
                observed.insert(key);
        for (auto key : pressed)
            if (press(key))
                ++unsafe;
    }

    ANingliuMode(nl::Run& sim, nl::S8& rail, nl::CampusBus& bus)
        : City(*sim.city), Sim(&sim), Train(&rail), Line(bus) {}
};

#include "Input/HandbookActions.inl"

namespace {
int n = 0, bad = 0;

void check(bool ok, int line) {
    ++n;
    if (!ok && ++bad < 21)
        std::cerr << "failed line " << line << '\n';
}

#define CHECK(x) check((x), __LINE__)
using P = ENLPage;
using K = EKeys;
using F = nl::handbook::Focus;

void chapters() {
    std::set<int> icons;
    for (int page = 0; page < 5; ++page) {
        const auto& c = nl::handbook::guide[page];
        CHECK(!std::string_view(c.tab).empty());
        for (const auto& section : c.columns) {
            CHECK(icons.insert(int(section.icon)).second);
            CHECK(!std::string_view(section.title).empty());
            for (const auto& action : section.items)
                CHECK(action.key && action.text && !std::string_view(action.key).empty() &&
                      !std::string_view(action.text).empty());
        }
    }
    for (int i = 0; i < int(F::Count); ++i) {
        auto t = nl::handbook::tip(F(i));
        CHECK(t.page >= 0 && t.page < 5 && t.column >= 0 && t.column < 3 && t.row >= 0 && t.row < 10);
        CHECK(!std::string_view(t.line).empty() && !std::string_view(t.place).empty());
        for (int p = -3; p <= 7; ++p) {
            CHECK(nl::handbook::turnPage(p, 97, F(i)) == t.page);
            bool valid = true;
            for (int code = 0; code <= 1719; ++code) {
                const int page = nl::handbook::turnPage(p, code, F(i));
                if (page < 0 || page >= 5)
                    valid = false;
                if ((code < 90 || code > 97) && page != nl::handbook::clampPage(p))
                    valid = false;
            }
            CHECK(valid);
        }
    }
}

void contexts(ANingliuMode& m) {
    std::set<F> visited;
    auto expect = [&](F kind) {
        auto seen = m.ManualFocus();
        visited.insert(seen);
        if (seen != kind)
            std::cerr << "expected context " << int(kind) << " got " << int(seen) << '\n';
        CHECK(seen == kind);
        const auto source = m.Page, prior = m.Previous;
        m.PageChoice = 53;
        m.PhaseSeconds = 9.25;
        m.input({K::F1});
        CHECK(m.Page == P::Help && m.Handbook.focus == kind && m.PageChoice == nl::handbook::tip(kind).page);
        m.input({K::Tab});
        m.input({K::Home});
        CHECK(m.PageChoice == nl::handbook::tip(kind).page);
        m.input({K::Escape});
        CHECK(m.Page == source && m.Previous == prior && m.PageChoice == 53 && m.PhaseSeconds == 9.25);
    };
    for (const auto& [page, kind] : std::initializer_list<std::pair<P, F>>{{P::Home, F::Welcome},
                                                                           {P::Profile, F::Profile},
                                                                           {P::Pause, F::Pause},
                                                                           {P::Map, F::Map},
                                                                           {P::Journal, F::Journal},
                                                                           {P::Repairs, F::Repair},
                                                                           {P::Phone, F::Phone},
                                                                           {P::Contacts, F::Contact},
                                                                           {P::Photo, F::Photo},
                                                                           {P::Album, F::Photo},
                                                                           {P::Bag, F::Bag},
                                                                           {P::Postures, F::Pose},
                                                                           {P::Directory, F::School},
                                                                           {P::Lesson, F::Lesson},
                                                                           {P::Observation, F::Weather},
                                                                           {P::Inspection, F::Gate},
                                                                           {P::TransitCard, F::Transit},
                                                                           {P::Scan, F::Scan},
                                                                           {P::Bikes, F::Bikes},
                                                                           {P::Roam, F::Roam}}) {
        m.Page = page;
        expect(kind);
    }
    m.Page = P::Map;
    m.BusUI.open = true;
    expect(F::BusMap);
    m.BusUI.open = false;
    m.Page = P::Photo;
    m.PortraitFriends.choice = 3;
    expect(F::Portrait);
    m.PortraitFriends.choice = 0;
    m.maySkip = true;
    expect(F::PhotoError);
    m.maySkip = false;
    m.Page = P::Observation;
    m.FieldUI.state = nl::ObservationView::Measure;
    expect(F::Measure);
    m.Page = P::Play;
    m.Record.on = true;
    expect(F::Checkpoint);
    m.Record.on = false;
    m.bRide = true;
    m.Train->phase = nl::S8::Approaching;
    m.Train->door = 0.;
    expect(F::Train);
    m.Train->door = 1.;
    m.Train->target = 0;
    expect(F::TrainHere);
    m.Train->target = 1;
    expect(F::TrainFar);
    m.bRide = false;
    m.Line.state.aboard = true;
    expect(F::Bus);
    m.BusRelief.busy = true;
    expect(F::Blocked);
    m.Line.state.aboard = false;
    m.Line.state.waiting = 1;
    expect(F::Wait);
    m.Line.state.waiting = -1;
    m.Flight.flying = true;
    expect(F::Air);
    m.Flight.flying = false;
    m.Sports.mode = nl::sports::Mode::Free;
    expect(F::Pitch);
    m.Sports.mode = nl::sports::Mode::Sprint;
    expect(F::Dash);
    m.Sports.stop();
    m.Track.on = true;
    expect(F::Run);
    m.Track.on = false;
    m.Action.drill.on = true;
    expect(F::Drill);
    m.Action.drill.on = false;
    m.Court.on = true;
    expect(F::Court);
    m.Court.on = false;
    m.School.on = true;
    expect(F::School);
    m.School.seat = 0;
    expect(F::Seat);
    m.School.inside = true;
    expect(F::Library);
    m.School.on = false;
    m.School.inside = false;
    m.guard = 0;
    expect(F::Gate);
    m.guard = -1;
    m.Sim->driving = 0;
    expect(F::Driver);
    m.Sim->driving = 1;
    expect(F::Bikes);
    m.Sim->driving = -1;
    m.StationPath = 0;
    expect(F::Station);
    m.StationPath = -1;
    m.group = true;
    expect(F::Group);
    m.group = false;
    auto place = [&](nl::Pose p) {
        m.Sim->place(p.p, p.ang, p.h);
    };
    place(m.Line.stops[0].curb);
    expect(F::Stop);
    place(nl::WeatherNotebook::site(5).spot);
    expect(F::CloseStation);
    m.observe = false;
    expect(F::Field);
    m.observe = true;
    place(nl::TrackTrial::at(12., 40.));
    expect(F::Stadium);
    place(nl::feng::spawn());
    expect(F::Field);
    place({{-1526.86, 266.45}, .055, 0.});
    expect(F::Campus);
    m.route = true;
    expect(F::Recover);
    m.route = false;
    m.bSandbox = true;
    expect(F::Roam);
    m.bSandbox = false;
    m.Sim->traversal.armed = true;
    expect(F::Climb);
    m.Sim->traversal.armed = false;
    m.Sim->traversal.phase = nl::TraversalPhase::Reach;
    expect(F::Vault);
    m.Sim->traversal.kind = nl::TraversalKind::Climb;
    expect(F::Climb);
    m.Sim->traversal.reset();
    m.Sim->metro.arrears = 2;
    expect(F::Due);
    m.Page = P::TransitCard;
    expect(F::Due);
    m.Sim->metro.arrears = 0;
    m.Page = P::Play;
    CHECK(!m.City.gates.empty());
    if (!m.City.gates.empty()) {
        const auto& gate = m.City.gates.front();
        m.Sim->player = {gate.at(0., .615), gate.level, (gate.out * -1.).yaw()};
        expect(F::GateTrip);
    }
    place({{-1526.86, 266.45}, .055, 0.});
    using Step = nl::story::Beat;
    m.QuestStep = 3;
    m.group = true;
    expect(F::AfterPhoto);
    m.bSandbox = true;
    m.group = false;
    expect(F::Roam);
    m.bSandbox = false;
    m.School.on = true;
    m.School.site = nl::commons::home;
    expect(F::Dorm);
    m.Page = P::Directory;
    expect(F::RoomPlan);
    m.bSandbox = true;
    expect(F::FreePlan);
    m.bSandbox = false;
    m.Page = P::Play;
    m.Edition.beat = Step::Lights;
    expect(F::Lights);
    m.Edition.beat = Step::Lesson;
    expect(F::Bunk);
    m.School.site = nl::commons::dining;
    expect(F::Meal);
    m.Edition.beat = Step::Table;
    expect(F::Table);
    m.School.site = nl::interiorCount + 5;
    expect(F::Study);
    m.School.on = false;
    m.School.site = -1;
    m.School.seat = -1;
    expect(F::Continue);
    m.Page = P::Story;
    expect(F::Letter);
    m.Edition.beat = Step::Report;
    expect(F::Report);
    m.StoryPanel = 1;
    expect(F::Choice);
    m.Edition.beat = Step::Copy;
    expect(F::Proof);
    m.Page = P::Play;
    expect(F::Edit);
    m.Edition.beat = Step::Reunion;
    expect(F::Deliver);
    m.Edition.beat = Step::Published;
    expect(F::Finished);
    m.Page = P::Story;
    m.StoryPanel = 2;
    expect(F::Finished);
    m.StoryPanel = 3;
    expect(F::Finale);
    m.StoryPanel = 0;
    m.Page = P::Play;
    CHECK(visited.size() == size_t(F::Count));
}

void preventLeak(ANingliuMode& m) {
    m.Page = P::Play;
    m.Bikes.toss.on = true;
    m.input({K::F1});
    CHECK(m.notes == 1 && m.Page == P::Play);
    m.Bikes.toss.on = false;
    m.bPhotoDelay = true;
    m.input({K::F1});
    CHECK(m.Page == P::Play);
    m.bPhotoDelay = false;
    m.bInputName = true;
    m.input({K::F1});
    CHECK(m.Page == P::Play);
    m.bInputName = false;
    m.Sports.mode = nl::sports::Mode::Free;
    m.Sports.phase = nl::sports::Phase::Charging;
    m.SportKeys = {true, true, false, .72};
    m.bCourtHeld = m.bCourtTap = true;
    m.Action.confirm = 1.;
    m.Action.arming = m.Action.buffer = true;
    m.input({K::F1, K::F10, K::Q});
    CHECK(m.Page == P::Help && m.Sports.aiming());
    CHECK(!m.bCourtHeld && !m.bCourtTap && !m.SportKeys.tap && !m.SportKeys.held && !m.Action.arming &&
          !m.Action.buffer && m.Action.confirm == 0.);
    const int current = m.PageChoice;
    for (auto key : {K::F2,      K::F3,
                     K::F5,      K::F6,
                     K::F9,      K::F10,
                     K::End,     K::Q,
                     K::R,       K::P,
                     K::T,       K::C,
                     K::K,       K::N,
                     K::O,       K::G,
                     K::H,       K::Y,
                     K::I,       K::X,
                     K::B,       K::F,
                     K::Z,       K::V,
                     K::L,       K::MiddleMouseButton,
                     K::SpaceBar}) {
        m.input({key});
        CHECK(m.Page == P::Help && m.PageChoice == current && !m.unsafe);
    }
    for (int action :
         {0, 1, 2, 3, 4, 5, 8, 10, 11, 12, 29, 414, 700, 850, 900, 1461, 1700, 1705, 1707, 1708, 1712}) {
        m.Act(action);
        CHECK(m.Page == P::Help && m.PageChoice == current && !m.unsafe);
    }
    m.input({K::Enter}, {K::F, K::G, K::Y, K::B, K::L, K::R, K::I, K::T, K::O, K::C, K::SpaceBar});
    CHECK(m.Page == P::Play);
    m.input({K::F, K::G, K::Y, K::B, K::L, K::R, K::I, K::T, K::O, K::C, K::SpaceBar},
            {K::F, K::G, K::Y, K::B, K::L, K::R, K::I, K::T, K::O, K::C, K::SpaceBar});
    CHECK(m.observed.empty() && !m.unsafe);
    m.input();
    CHECK(!m.Handbook.release);
    m.input({K::F1});
    m.input({K::F11});
    CHECK(m.screen == 1 && m.Page == P::Help);
    for (auto key : {K::Tab, K::PageDown, K::Down, K::Right, K::D, K::S, K::MouseScrollDown}) {
        m.PageChoice = 4;
        m.input({key});
        CHECK(m.PageChoice == 0 && m.Page == P::Help);
    }
    for (auto key : {K::PageUp, K::Up, K::Left, K::A, K::W, K::MouseScrollUp}) {
        m.PageChoice = 0;
        m.input({key});
        CHECK(m.PageChoice == 4 && m.Page == P::Help);
    }
    m.input({K::Tab}, {K::LeftShift});
    CHECK(m.PageChoice == 3);
    m.input({K::Tab}, {K::RightShift});
    CHECK(m.PageChoice == 2);
    int digit = 0;
    for (auto key : {K::One, K::Two, K::Three, K::Four, K::Five, K::NumPadOne, K::NumPadTwo, K::NumPadThree,
                     K::NumPadFour, K::NumPadFive}) {
        m.input({key});
        CHECK(m.PageChoice == (digit++) % 5);
    }
    m.input({K::Home});
    CHECK(m.PageChoice == current);
    for (int code = 90; code <= 97; ++code) {
        const int before = m.PageChoice;
        m.Clicks.Reset();
        m.Clicks.push_back({{35., 45.}, {165., 46.}, code});
        m.px = 35;
        m.py = 45;
        m.input({K::LeftMouseButton});
        CHECK(m.PageChoice == nl::handbook::turnPage(before, code, m.Handbook.focus));
    }
    m.Clicks.Reset();
    m.Clicks.push_back({{35., 45.}, {165., 46.}, 21});
    m.px = 200;
    m.py = 70;
    m.input({K::LeftMouseButton});
    CHECK(m.Page == P::Help);
    m.px = 123;
    m.pointer = false;
    m.input({K::LeftMouseButton});
    CHECK(m.Page == P::Help);
    m.pointer = true;
    m.input({K::LeftMouseButton}, {K::LeftMouseButton, K::W, K::A, K::LeftShift});
    CHECK(m.Page == P::Play && !m.unsafe);
    m.input({}, {K::LeftMouseButton, K::W, K::A, K::LeftShift, K::D});
    CHECK(m.observed == std::set<K>{K::D});
    m.input({K::LeftMouseButton}, {K::LeftMouseButton, K::W, K::A, K::LeftShift});
    CHECK(!m.unsafe);
    m.input();
    m.input({}, {K::LeftMouseButton, K::W, K::A, K::LeftShift});
    CHECK(m.observed.size() == 4 && !m.Handbook.release);
    for (auto key : {K::F1, K::Enter, K::Escape, K::BackSpace, K::RightMouseButton}) {
        m.input({K::F1});
        m.input({key}, {K::RightMouseButton, K::D, key});
        CHECK(m.Page == P::Play && !m.unsafe);
        m.input({key}, {K::RightMouseButton, K::D, key});
        CHECK(m.observed.empty() && !m.unsafe && m.Page == P::Play);
        m.input();
        CHECK(!m.Handbook.release);
    }
}
}

int main(int argc, char** argv) {
    if (argc != 2)
        return 2;
    std::ifstream file(argv[1], std::ios::binary);
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(file)), {});
    nl::City city;
    if (data.empty() || !city.load(data.data(), data.size()))
        return 3;
    nl::Run sim(city);
    nl::S8 train(city);
    nl::CampusBus bus;
    nl::Pathfinder nav(city);
    if (!bus.build(city, nav))
        return 4;
    ANingliuMode mode(sim, train, bus);
    chapters();
    contexts(mode);
    preventLeak(mode);
    std::cout << "handbook input " << n << " checks, " << bad << " failures\n";
    return bad ? 1 : 0;
}
