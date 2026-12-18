#include "Input/CampusCommands.h"
#include "ObservationSession.h"
#include "ContactSession.h"
#include "CampusLessons.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

namespace {
#define TEXT(t) t
#define UTF8_TO_TCHAR(t) (t)
using uint32 = std::uint32_t;

struct FString : std::string {
    using std::string::string;

    template <class... Args> static FString Printf(const char* format, Args... args) {
        char buffer[1024]{};
        std::snprintf(buffer, sizeof(buffer), format, args...);
        return FString(buffer);
    }

    static FString FromInt(int value) { return Printf("%d", value); }
};

struct FVector2D {
    double X = 0., Y = 0.;
};

struct FNLScene {
    static nl::Pose World(nl::V p, double h) { return {p, h, 0.}; }
};
enum class ENLPage {
    Play,
    Phone,
    Observation
};
enum class EKeys {
    None,
    One,
    Two,
    Three,
    Four,
    Five,
    Six,
    Seven,
    Eight,
    NumPadOne,
    NumPadTwo,
    NumPadThree,
    NumPadFour,
    NumPadFive,
    NumPadSix,
    NumPadSeven,
    NumPadEight,
    Tab,
    T,
    Y,
    R,
    O,
    Enter,
    Escape,
    Left,
    Right,
    Up,
    Down
};

struct Activity {
    bool value = false;

    bool active() const { return value; }

    bool posing() const { return value; }

    bool pending() const { return value; }
};

int count = 0, errors = 0;

void expect(bool ok, int line) {
    ++count;
    if (!ok && ++errors <= 18)
        std::cerr << "failed line " << line << '\n';
}

#define REQUIRE(x) expect((x), __LINE__)

struct ANingliuMode {
    nl::WeatherNotebook FieldBook;
    nl::ObservationSession FieldUI;
    nl::CampusContacts Contacts;
    nl::CampusLessons WeatherLessons;
    const nl::City& City;
    nl::Run* Sim;
    nl::S8* Train = nullptr;

    explicit ANingliuMode(nl::Run& run) : City(*run.city), Sim(&run) {}

    nl::ObservationContext ObservationContext() const;
    void ObserveAction(int);
    void FieldRoute();
    void FieldTrackContact(int);

    int creditEvents = 0;
    void ClubResult(int club) {
        REQUIRE(club == 2);
        ++creditEvents;
    }

    struct {
        bool flying = false;
    } Flight;

    struct {
        struct {
            bool aboard = false;
        } state;
    } Line;

    struct {
        bool open = false;
    } BusUI;

    struct {
        Activity toss;
    } Bikes;

    Activity School, Record, Court, Sports, Track, Action, Bump;

    struct {
        void Reset() {}
    } Clicks;

    struct {
        void Sound(const char*, double) {}
    } Scene;

    struct {
        nl::V Location;
        FString Label;
        double Height = 0.;
        bool IsSet = false;
    } Goal;

    int Hover = -1, StationPath = -1, calls = 0, JournalAlert = -1;
    double Seconds = 0., WorldTime = 480., Weather = .82, ToastTime = 0., SoundVolume = 1., JournalUntil = 0.;
    bool bGameStarted = true, bRide = false, bSandbox = false, saveOK = true, routeOK = true, bGuide = true;
    FString QuestLine, Toast;
    ENLPage Page = ENLPage::Play;

    double CurrentTime() const { return 990.; }

    bool SideGuideAllowed() const { return routeOK; }

    void Open(ENLPage p) { Page = p; }

    bool Save(bool) {
        ++calls;
        return saveOK;
    }

    void Note(const FString& t, double duration) {
        Toast = t;
        ToastTime = duration;
    }

    bool JournalLive() const { return true; }

    nl::ContactSpot ContactHere() const {
        const auto p = Sim->focus();
        return {p.p.x, p.p.z, p.h, p.ang};
    }

    ANingliuMode* PC() { return this; }

    bool ProjectWorldLocationToScreen(nl::Pose, FVector2D& v, bool) {
        v = {700., 455.};
        return true;
    }

    void key(EKeys k, int wheel = 0) {
        const auto press = [&](EKeys other) {
            return other == k;
        };
        const bool prev = k == EKeys::Left, next = k == EKeys::Right, up = k == EKeys::Up,
                   down = k == EKeys::Down;
        const bool back = k == EKeys::Escape, confirm = k == EKeys::Enter;
        const int scroll = wheel;
#include "Input/FieldKeys.inl"
    }
};

#include "Input/FieldActions.inl"

int render(ANingliuMode* M, bool full) {
    constexpr double W = 1410., H = 847., s = 1., C = W * .5;
    constexpr uint32 Ink = 0x001122, Ice = 0x88ffee, Sky = 0x88ccee, White = 0xffffff, Ivory = 0xffeeee,
                     BlueBlack = 0x081523;
    const double x = 46., y = 99., h = full ? H - 161. : 183., w = full ? 987. : 268.,
                 size = full ? 1775. : 345.;
    const auto pose = M->Sim->focus();
    auto at = [&](nl::V p) {
        return (p - pose.p) * (w / size) + nl::V{x + w * .5, y + h * .5};
    };
    auto inside = [&](nl::V p, double r) {
        return p.x >= x + r && p.x <= x + w - r && p.z >= y + r && p.z <= y + h - r;
    };
    int drawn = 0;
    auto bounds = [&](double u, double v) {
        ++drawn;
        REQUIRE(u >= 0. && u <= W && v >= 0. && v <= H);
    };
    auto rect = [&](double u, double v, double a, double b, uint32, double = 1.) {
        bounds(u, v);
        bounds(u + a, v + b);
    };
    auto line = [&](double u, double v, double a, double b, uint32, double, double = 1.) {
        bounds(u, v);
        bounds(a, b);
    };
    auto word = [&](const FString& text, double u, double v, double, uint32, bool, double, double = 1.,
                    bool = false, double = 0.) {
        REQUIRE(!text.empty());
        bounds(u, v);
    };
    auto diamond = [&](double u, double v, double r, uint32, double = 1.) {
        bounds(u - r, v - r);
        bounds(u + r, v + r);
    };
#include "HUD/FieldMap.inl"
#include "HUD/FieldHint.inl"
    return drawn;
}

void runSuite(nl::Run& sim, bool sandbox) {
    using Book = nl::WeatherNotebook;
    using Panel = nl::ObservationView;
    using Key = EKeys;
    ANingliuMode game(sim);
    game.bSandbox = sandbox;
    if (sandbox)
        sim.enableRoam();
    // Only the original weather courses can supply field observation hints.
    auto complete = [&](int id) {
        const auto& lesson = nl::CampusLessons::lesson(id);
        REQUIRE(game.WeatherLessons.restore(lesson.key, 1, nl::CampusLessons::score(id, 111), 111, 0));
    };
    complete(nl::CampusLessons::optics);
    complete(nl::CampusLessons::chart);
    REQUIRE(game.ObservationContext().lessonMask == 0);
    for (int i = 0; i < nl::CampusLessons::optics; ++i)
        complete(i);
    REQUIRE(game.ObservationContext().lessonMask == (1 << nl::CampusLessons::optics) - 1);
    game.WeatherLessons.reset();
    auto place = [&](int id) {
        const auto p = Book::site(id).spot;
        sim.place(p.p, p.ang, p.h);
    };
    place(2);
    auto& book = game.FieldBook;
    auto& ui = game.FieldUI;
    for (bool* busy : {&game.bRide, &game.Flight.flying, &game.School.value, &game.Line.state.aboard,
                       &game.Track.value, &game.Court.value, &game.Sports.value, &game.Bikes.toss.value,
                       &game.Action.value, &game.Record.value, &game.Bump.value, &sim.inWater}) {
        *busy = true;
        game.Page = ENLPage::Phone;
        game.ObserveAction(850);
        game.ObserveAction(853);
        game.ObserveAction(859);
        REQUIRE(ui.view() == Panel::Route && ui.feedback() == nl::ObservationFeedback::OffSite);
        game.key(Key::O);
        *busy = false;
    }
    game.StationPath = 1;
    REQUIRE(!game.ObservationContext().onFoot);
    game.StationPath = -1;
    sim.driving = 0;
    REQUIRE(!game.ObservationContext().onFoot);
    sim.driving = -1;
    sim.metro.phase = nl::MetroPass::Checking;
    REQUIRE(!game.ObservationContext().onFoot);
    sim.metro.shut();
    game.routeOK = false;
    game.ObserveAction(850);
    game.key(Key::One);
    game.key(Key::Enter);
    REQUIRE(game.Page == ENLPage::Play && book.tracked() == 0);
    game.FieldRoute();
    REQUIRE(!game.Goal.IsSet);
    game.routeOK = true;
    game.FieldRoute();
    REQUIRE(game.Goal.IsSet && (game.Goal.Location - Book::site(0).spot.p).len() < .01);
    nl::ContactSession phone;
    const nl::ContactContext contact{990., .82, true, false, 0, true};
    phone.open(game.Contacts);
    REQUIRE(phone.act(812, game.Contacts, contact) == nl::ContactAction::Save);
    game.FieldTrackContact(812);
    REQUIRE(book.tracked() == 0 && game.Contacts.tracked() == -1 && game.Contacts.active() == 1);
    REQUIRE(phone.act(814, game.Contacts, contact) == nl::ContactAction::Go);
    game.FieldTrackContact(814);
    REQUIRE(game.Contacts.tracked() == 0 && book.tracked() == -1);
    game.ObserveAction(850);
    game.key(Key::One);
    game.key(Key::Enter);
    REQUIRE(game.Contacts.active() == 1 && game.Contacts.tracked() == -1 && book.tracked() == 0);
    for (int i = 0; i < 6; ++i) {
        place(i);
        game.ToastTime = 0.;
        game.Goal = {};
        REQUIRE(render(&game, true) > 0 && render(&game, false) > 0);
        game.ObserveAction(850);
        REQUIRE(ui.id() == i && ui.here(game.ObservationContext()));
        game.key(Key::Tab);
        REQUIRE(ui.view() == Panel::Notes);
        game.key(Key::Tab);
        game.key(Key::Enter);
        REQUIRE(ui.view() == Panel::Measure);
        game.key(Key::T);
        REQUIRE(ui.hints());
        game.key(Key::R);
        REQUIRE(!ui.hints());
        const auto first = ui.reading();
        if (ui.station().instrument == nl::Instrument::Wind)
            game.key(Key(int(Key::One) + ui.answer()));
        else {
            if (ui.station().instrument == nl::Instrument::Rain)
                game.key(ui.station().duration == 5 ? Key::One : Key::Two);
            for (int j = 0; j < 65 && ui.answer() != ui.dial(); ++j)
                game.key(ui.answer() < ui.dial() ? Key::Left : Key::Right);
        }
        REQUIRE(ui.answer() == ui.dial());
        game.Line.state.aboard = true;
        game.key(Key::Enter);
        REQUIRE(ui.view() == Panel::Measure && !book.entry(i).seen());
        REQUIRE(game.creditEvents == book.completed());
        game.Line.state.aboard = false;
        game.WorldTime += 177.;
        game.saveOK = i != 4;
        game.key(Key::Enter);
        REQUIRE(ui.view() == Panel::Receipt && book.entry(i).latest == first);
        REQUIRE(game.creditEvents == book.completed());
        if (i == 4 && !sandbox)
            REQUIRE(game.Toast.find("F6") != std::string::npos);
        REQUIRE(game.Contacts.active() == 1);
        game.key(Key::O);
        REQUIRE(game.Page == ENLPage::Play);
        const auto p = Book::site(i).spot;
        sim.place(p.p + nl::V{11., 0.}, 0., p.h);
        render(&game, false);
        game.BusUI.open = true;
        game.bGuide = false;
        REQUIRE(render(&game, true) == 0);
        game.BusUI.open = false;
        game.bGuide = true;
    }
    REQUIRE(book.completed() == 6 && book.records() == 6);
    REQUIRE((game.calls == 0) == sandbox);
}
}

int main(int argc, char** argv) {
    std::ifstream f(argc > 1 ? argv[1] : "Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(f)), {});
    nl::City city;
    if (data.empty() || !city.load(data.data(), data.size()))
        return 3;
    for (bool roaming : {false, true}) {
        nl::Run sim(city);
        runSuite(sim, roaming);
    }
    std::cout << count << " field integration checks, " << errors << " failures\n";
    return errors ? 1 : 0;
}
