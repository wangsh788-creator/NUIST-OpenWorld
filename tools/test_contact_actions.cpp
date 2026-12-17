#include "Input/CampusCommands.h"
#include "ContactSession.h"
#include "CampusSim.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

namespace {
#define TEXT(x) x
#define UTF8_TO_TCHAR(x) (x)

struct FString : std::string {
    using std::string::string;

    template <class... Args> static FString Printf(const char* format, Args... args) {
        char buffer[1024]{};
        std::snprintf(buffer, sizeof(buffer), format, args...);
        return FString(buffer);
    }
};
enum class ENLPage {
    Play,
    Phone,
    Contacts,
    Photo
};
enum class EKeys {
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
    Tab,
    N,
    Y,
    F,
    G,
    T,
    Delete,
    Enter,
    Escape,
    Up,
    Down,
    Right,
    Left,
    None
};

struct State {
    bool on = false;

    bool active() const { return on; }

    bool pending() const { return on; }

    bool posing() const { return on; }
};

struct ANingliuMode {
    nl::CampusContacts Contacts;
    nl::ContactSession ContactUI;
    double ContactFarewell[3] = {};
    nl::ContactContext ContactContext() const;
    nl::ContactSpot ContactHere() const;
    nl::ContactSpot ContactActor(int Id, bool Group) const;
    bool SideGuideAllowed() const;
    void ResetContactUI();
    void ContactAction(int Code);
    int lastRouteCode = -1;

    void FieldTrackContact(int code) { lastRouteCode = code; }

    void ContactMeet();
    void ContactRoute();
    void ContactSave();
    void ContactEventNotice(int Who, nl::ContactEvent Event);
    const nl::City& City;
    nl::Run* Sim;

    struct {
        bool flying = false;
    } Flight;

    struct {
        struct {
            bool aboard = false;
            int waiting = -1;
        } state;
    } Line;

    struct {
        State toss;
    } Bikes;

    struct {
        int completed() const { return 2; }
    } WeatherLessons;

    struct {
        void Reset() {}
    } Clicks;

    struct {
        void Sound(const char*, double) {}
    } Scene;

    struct Destination {
        nl::V Location;
        FString Label;
        double Height = 0.;
        bool IsSet = false;
    };

    Destination Pin, Goal, AfterParking;
    FString QuestLine, Toast;
    State School, Record, Court, Sports, Track, Action, Bump;
    double Seconds = 10., Weather = .5, ViewYaw = 0., ToastTime = 0., SoundVolume = 1.;
    int Hover = -1, QuestStep = 3, StationPath = -1, TrackedBike = -1, calls = 0;
    bool bGameStarted = true, bRide = false, bSandbox = false, canSave = true, tracking = false;
    ENLPage Page = ENLPage::Play;

    explicit ANingliuMode(nl::Run& r) : City(*r.city), Sim(&r) {}

    bool LateForPhoto() const { return false; }

    double CurrentTime() const { return 990.; }

    int GuardHere() const { return -1; }

    bool TrackingRecovery() const { return tracking; }

    bool Save(bool) {
        ++calls;
        return canSave;
    }

    void Note(const FString& note, double) { Toast = note; }

    void Open(ENLPage p) { Page = p; }

    void key(EKeys k) {
        auto press = [&](EKeys other) {
            return k == other;
        };
        bool back = press(EKeys::Escape), confirm = press(EKeys::Enter);
        bool prev = press(EKeys::Left), next = press(EKeys::Right), up = press(EKeys::Up),
             down = press(EKeys::Down);
        int scroll = 0;
#include "Input/ContactKeys.inl"
    }
};

#include "Input/ContactActions.inl"
int count = 0, errors = 0;

void expect(bool ok, int line) {
    ++count;
    if (!ok && ++errors <= 18)
        std::cerr << "failed line " << line << '\n';
}

#define REQUIRE(x) expect((x), __LINE__)

void scenario(nl::Run& run, bool sandbox) {
    using Key = EKeys;
    using Bank = nl::CampusContacts;
    using Stage = nl::ContactStage;
    ANingliuMode m(run);
    m.bSandbox = sandbox;
    auto place = [&](nl::ContactSpot p) {
        run.place({p.x, p.z}, p.yaw, p.h);
    };
    place(Bank::home(2));
    m.Page = ENLPage::Phone;
    m.ContactAction(800);
    REQUIRE(m.Page == ENLPage::Contacts);
    for (int who = 0; who < 3; ++who) {
        m.ContactAction(801 + who);
        m.key(Key::G);
        REQUIRE(m.Contacts.entry(who).active());
        REQUIRE(m.lastRouteCode == 812 || m.lastRouteCode == 813);
        const auto actor = m.ContactActor(who, false);
        const nl::V p{actor.x, actor.z};
        const auto g = m.City.ground(p, actor.h, .45);
        REQUIRE(!g.wet && !m.City.blocked(p, g.h, .36, 1.84));
        REQUIRE(std::abs(g.h - actor.h) < .13);
        REQUIRE(m.ContactActor(who, true).x == Bank::home(who).x);
    }
    m.ContactAction(801);
    m.key(Key::Delete);
    m.key(Key::Enter);
    REQUIRE(m.Contacts.entry(0).active());
    m.key(Key::Delete);
    m.key(Key::Escape);
    REQUIRE(m.Contacts.entry(0).active());
    m.key(Key::Enter);
    REQUIRE(m.Page == ENLPage::Play && m.Contacts.tracked() == 0);
    REQUIRE(m.lastRouteCode == 814 || m.lastRouteCode == 815);
    m.ContactRoute();
    REQUIRE(m.Goal.IsSet && std::abs(m.Goal.Location.x - Bank::meeting(0).x) < .001);
    for (bool* b :
         {&m.bRide, &m.Line.state.aboard, &m.School.on, &m.Flight.flying, &m.Pin.IsSet, &m.AfterParking.IsSet,
          &m.tracking, &m.Bikes.toss.on, &m.Record.on, &m.Action.on, &m.Court.on, &m.Sports.on, &m.Track.on}) {
        *b = true;
        m.Goal = {};
        m.ContactRoute();
        REQUIRE(!m.Goal.IsSet);
        *b = false;
    }
    m.Line.state.waiting = 1;
    REQUIRE(!m.SideGuideAllowed());
    m.Line.state.waiting = -1;
    run.metro.phase = nl::MetroPass::Checking;
    REQUIRE(!m.SideGuideAllowed());
    run.metro.shut();
    m.StationPath = 1;
    REQUIRE(!m.SideGuideAllowed());
    m.StationPath = -1;
    m.QuestStep = 1;
    REQUIRE(m.SideGuideAllowed() == sandbox);
    m.QuestStep = 3;
    for (int id = 0; id < 3; ++id) {
        const auto& entry = m.Contacts.entry(id);
        place(Bank::meeting(id));
        m.Line.state.aboard = true;
        m.ContactMeet();
        REQUIRE(entry.stage == Stage::Invited);
        m.Line.state.aboard = false;
        m.ContactMeet();
        REQUIRE(entry.stage == Stage::Doing);
        if (id == 2) {
            const auto event = m.Contacts.study(1, m.ContactContext());
            m.ContactEventNotice(id, event);
        } else {
            place(Bank::objective(id, 1));
            m.ContactMeet();
        }
        REQUIRE(entry.stage == Stage::Return);
        place(Bank::meeting(id));
        m.ContactMeet();
        REQUIRE(entry.stage == Stage::Idle && entry.gifts[1].unlocked() && m.ContactUI.id() == id);
        REQUIRE(m.Page == ENLPage::Contacts && m.ContactUI.view() == nl::ContactView::Gifts);
        REQUIRE(m.ContactActor(id, false).x == Bank::home(id).x || m.ContactFarewell[id] > m.Seconds);
        m.Seconds += 11.;
        REQUIRE(m.ContactActor(id, false).x == Bank::home(id).x);
        m.key(Key::Tab);
        m.Page = ENLPage::Play;
    }
    REQUIRE(m.Contacts.unlocked() == 3 && ((m.calls == 0) == sandbox));
    m.ContactAction(800);
    m.ContactAction(801);
    m.canSave = false;
    m.key(Key::F);
    if (!sandbox)
        REQUIRE(m.Toast.find("F6") != std::string::npos);
    m.key(Key::Delete);
    m.key(Key::Y);
    REQUIRE(!m.Contacts.entry(0).active());
    m.ResetContactUI();
    REQUIRE(m.ContactFarewell[1] == 0.);
}
}

int main(int argc, char** argv) {
    std::ifstream in(argc > 1 ? argv[1] : "Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
    nl::City city;
    if (bytes.empty() || !city.load(bytes.data(), bytes.size()))
        return 3;
    for (bool free : {false, true}) {
        nl::Run sim(city);
        if (free)
            sim.enableRoam();
        scenario(sim, free);
    }
    std::cout << count << " contact integration checks, " << errors << " failures\n";
    return errors ? 1 : 0;
}
