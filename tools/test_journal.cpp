// Default test needs only CampusJournal.h. Define NINGLIU_JOURNAL_MAP and
// link City.cpp + Movement.cpp to also walk and drive the production map.
#include "CampusJournal.h"
#include <array>
#include <cstdio>
#include <limits>
#include <string_view>
#ifdef NINGLIU_JOURNAL_MAP
#include "drive_tunnel.h"
#include "TeachingPlan.h"
#include <fstream>
#include <iterator>
#include <vector>
#endif

namespace {
using Book = nl::CampusJournal;
using F = nl::Footprint;
int checks = 0, failures = 0;

void check(bool ok, const char* name) {
    ++checks;
    if (!ok) {
        ++failures;
        std::fprintf(stderr, "FAIL %s\n", name);
    }
}

void events() {
    Book b;
    check(b.unlocked() == 0 && b.nextNotice() == F::Count, "new journey empty");
    check(!b.entry(-1).unlocked() && !b.entry(F::Count).unlocked() && !b.card(999).title[0],
          "bad HUD indices safe");
    check(!b.record(F::GroupPhoto, 992., false) && !b.attend(1, 992., false), "sandbox events ignored");
    b.court(0, 0, 1, 1, 992., false);
    check(!b.unlocked(), "sandbox practice ignored");
    for (double bad :
         {-1., 1440., std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN()})
        check(!b.record(F::MetroExit, bad, true), "invalid clock rejected");
    check(!b.record(F::Count, 992., true) && !b.attend(-1, 992., true) && !b.attend(6, 992., true),
          "invalid ids rejected");
    check(b.record(F::MetroExit, 1439.79, true) && b.record(F::GroupPhoto, .2, true), "across midnight");
    check(b.record(F::MetroExit, 4., true) && b.entry(F::MetroExit).firstMinute == 1439 &&
              b.entry(F::MetroExit).visits == 2,
          "first time immutable on repeat");
    check(b.entry(F::GroupPhoto).firstMinute == 0 && b.pending() == 2, "midnight differs from unknown");
    check(b.nextNotice() == F::MetroExit && b.nextNotice() == F::GroupPhoto && b.nextNotice() == F::Count,
          "FIFO, no repeated notice");
    for (int site = 0; site < 6; ++site)
        check(b.attend(site, 40. + site, true), "attendance for each teaching site");
    check(b.entry(F::Wende).firstMinute == 42 && b.entry(F::Binjiang).firstMinute == 45, "site ordering");
    b.court(0, 0, 1, 0, 80., true);
    b.court(1, 0, 1, 0, 81., true);
    b.court(1, 0, 1, 1, 82., true);
    b.court(1, 1, 0, 0, 83., true);
    check(b.entry(F::CourtShot).visits == 1 && b.entry(F::CourtBasket).visits == 1 &&
              b.entry(F::CourtBasket).firstMinute == 82,
          "release vs score vs practice reset");
    b.court(0, 0, 1, 1, 84., true);
    check(b.entry(F::CourtShot).visits == 2 && b.entry(F::CourtBasket).visits == 2 && b.pending() == 8,
          "new practice counts");
    b.dismissNotices();
    check(!b.pending() && b.unlocked() == 10, "dismiss preserves entries");
    b.reset();
    check(b.unlocked() == 0 && !b.pending() && b.discovered(0) == F::Count, "fresh story owns a fresh book");
}

void persistence() {
    Book b, copy;
    for (int i = Book::count - 1; i >= 0; --i) {
        const auto& card = Book::card(i);
        check(Book::find(card.key) == F(i) && *card.title && *card.hint && *card.memory,
              "unique stable key and full story card");
        b.record(F(i), i == 1 ? 1439. : 30. + i, true);
        b.record(F(i), 3., true);
    }
    check(b.pending() == Book::count && b.unlocked() == Book::count,
          "notification capacity covers all entries");
    b.write([&](const char* key, int first, int visits) {
        check(copy.restore(key, first, visits), "row accepted");
    });
    check(copy.unlocked() == Book::count && copy.nextNotice() == F::Count, "load silent");
    for (int i = 0; i < Book::count; ++i)
        check(copy.discovered(i) == b.nextNotice() && copy.entry(i).firstMinute == b.entry(i).firstMinute &&
                  copy.entry(i).visits == 2,
              "round trip order and counters");
    Book old;
    old.seedLegacy(true, 3);
    old.seedLegacy(true, 3);
    check(old.unlocked() == 2 && old.entry(F::MetroExit).visits == 3 &&
              old.entry(F::GroupPhoto).firstMinute == -1 && !old.pending(),
          "known legacy facts, no fabricated time or double import");
    old.record(F::GroupPhoto, 900., true);
    check(old.entry(F::GroupPhoto).visits == 2 && old.entry(F::GroupPhoto).firstMinute == -1 &&
              old.nextNotice() == F::Count,
          "repeat on imported entry");
    Book damaged;
    check(!damaged.restore("future_key", 45, 1) && !damaged.restore("library", 45.25, 2) &&
              !damaged.restore("library", 1440, 1) && !damaged.restore("library", -2, 1),
          "unknown and invalid times ignored");
    for (double bad : {0., -1., 1.2, 1000000., std::numeric_limits<double>::quiet_NaN(),
                       std::numeric_limits<double>::infinity()})
        check(!damaged.restore("library", 4, bad), "unsafe counter rejected");
    check(damaged.restore("library", 7, Book::limit) && !damaged.restore("library", 9, 5) &&
              !damaged.record(F::Library, 8., true) && damaged.entry(F::Library).visits == Book::limit,
          "duplicate ignored and counter saturates");
    check(damaged.record(F::BikeRecovered, 21., true) && damaged.nextNotice() == F::BikeRecovered,
          "load does not mute later discoveries");
}

struct Point {
    double x, z;
};

struct Position {
    Point p;
    double h = .055;
};

struct Passage {
    Point center{0., 0.};
    double w = 3.;
    bool road = false;

    bool bent() const { return road; }

    bool stairs() const { return !road; }

    double end() const { return 20.; }

    Point local(Point p) const { return p; }
};

struct Map {
    std::array<Passage, 1> cuts;

    bool inCampusAt(Point, double) const { return false; }
};

void samples() {
    Book b;
    Map map{};
    auto line = [&](int start, int end, bool drive, bool underground, bool story) {
        const int d = end > start ? 1 : -1;
        auto at = [&](int x) {
            return Position{{double(x), 0.}, underground ? -4. + .2 * std::abs(x) : .055};
        };
        for (int x = start; x != end; x += d)
            b.travel(map, at(x), at(x + d), drive, 68., story);
    };
    line(-22, 22, false, false, true);
    line(-22, 22, false, true, false);
    line(-22, 0, false, true, true);
    line(0, -22, false, true, true);
    check(b.unlocked() == 0, "surface road, sandbox and turn-back do not count");
    line(-22, -14, false, true, true);
    line(-3, 22, false, true, true);
    check(!b.unlocked(), "warp to centre cannot join two partial routes");
    line(-22, 22, false, true, true);
    line(22, -22, false, true, true);
    check(b.entry(F::WenchangWalk).visits == 2 && b.pending() == 1, "two full walking crossings");
    map.cuts[0].road = true;
    line(-22, 22, false, true, true);
    line(-22, 22, true, true, true);
    check(b.entry(F::WenchangDrive).visits == 1, "road requires a vehicle");
    auto stroll = [&](Book& book, int start, int finish, bool drive = false) {
        const int d = finish > start ? 1 : -1;
        for (int x = start; x != finish; x += d)
            book.travel(map, Position{{double(x), 466.}}, Position{{double(x + d), 466.}}, drive, 109., true);
    };
    stroll(b, -2415, -2374, true);
    check(!b.entry(F::Library).unlocked(), "driving past library is not a walk");
    stroll(b, -2374, -2366);
    stroll(b, -2366, -2388);
    stroll(b, -2388, -2370);
    check(b.entry(F::Library).visits == 1, "standing and movement in one visit count once");
    Book loaded;
    b.write([&](const char* key, int first, int visits) { loaded.restore(key, first, visits); });
    stroll(loaded, -2370, -2362);
    check(loaded.entry(F::Library).visits == 1, "loading inside a visited landmark cannot farm visits");
    stroll(loaded, -2362, -2315);
    stroll(loaded, -2315, -2370);
    check(loaded.entry(F::Library).visits == 2 && loaded.pending() == 0,
          "leave and return unlocks repeat only");
    stroll(loaded, -2370, -2328, true);
    stroll(loaded, -2328, -2370, true);
    stroll(loaded, -2370, -2376);
    check(loaded.entry(F::Library).visits == 3, "returning by bike and dismounting permits a new walk");
    stroll(loaded, -2376, -2369, true);
    stroll(loaded, -2369, -2376);
    check(loaded.entry(F::Library).visits == 3, "mounting inside the same visit does not unlock another");
    const Position still{{-1874., 467.}};
    for (int i = 0; i < 300; ++i)
        loaded.travel(map, still, still, false, 110., true);
    check(!loaded.entry(F::ValleyWalk).unlocked(), "standing and teleporting do not count");
    stroll(loaded, -1874, -1870);
    check(!loaded.entry(F::ValleyWalk).unlocked(), "short brush past the valley");
    stroll(loaded, -1870, -1854);
    check(loaded.entry(F::ValleyWalk).visits == 1, "continuous valley walk");
}
#ifdef NINGLIU_JOURNAL_MAP
bool walk(nl::Run& run, Book& book, nl::V target, double dt) {
    const double budget = (target - run.player.p).len() / 1.2 + 4.;
    for (double t = 0.; t < budget; t += dt) {
        const auto diff = target - run.player.p;
        if (diff.len() < .34)
            return true;
        nl::Commands input;
        input.view = diff.yaw();
        input.throttle = nl::clamp(diff.len() * .95, .17, 1.);
        input.sprint = true;
        const auto prev = run.focus();
        run.tick(dt, input);
        book.travel(*run.city, prev, run.focus(), false, run.skytime, true);
    }
    return false;
}

void production(const char* path) {
    std::ifstream in(path, std::ios::binary);
    std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
    nl::City city;
    const bool loaded = city.load(bytes.data(), bytes.size()) && city.cuts.size() >= 4;
    check(loaded, "production map available");
    if (!loaded)
        return;
    const auto& stairs = city.cuts[2];
    const auto& road = city.cuts[3];
    static_assert(nl::teachingCount == 6);
    Book northern;
    for (int x = -2059; x < -2038; ++x) {
        const nl::Pose a{{double(x), 449.}, .055, 0.}, z{{double(x + 1), 449.}, .055, 0.};
        northern.travel(city, a, z, false, 995., true);
    }
    check(city.inCampusAt({-2049., 449.}, .055) && !northern.unlocked(),
          "campus side of the fence is not the valley");
    for (double dt : {1. / 144., 1. / 60., .1, .2})
        for (double dir : {1., -1.}) {
            Book b;
            nl::Run run(city);
            run.place(stairs.at(-dir * (stairs.end() + 1.84)), (stairs.tangent(0.) * dir).yaw());
            check(walk(run, b, stairs.at(dir * (stairs.end() + 1.84)), dt) &&
                      b.entry(F::WenchangWalk).visits == 1,
                  "production stairs, both directions and frame rates");
            for (int id : {0, 1, 2, 4}) {
                nl::Run car(city);
                Book drive;
                car.driving = id;
                auto& vehicle = car.cars[id];
                passage_test::begin(road, vehicle, dir, .6, 4.2);
                for (double t = 0.; t < 31.; t += dt) {
                    nl::Commands input;
                    passage_test::steer(road, vehicle, dir, input);
                    const auto prev = car.focus();
                    car.tick(dt, input, .7);
                    drive.travel(city, prev, car.focus(), true, car.skytime, true);
                    if (road.local(vehicle.pose.p).x * dir > road.end() + 2.)
                        break;
                }
                check(drive.entry(F::WenchangDrive).visits == 1 && drive.unlocked() == 1,
                      "production vehicle on S bend");
            }
        }
    for (double dt : {1. / 60., .1}) {
        Book b;
        nl::Run run(city);
        run.place({-1876.5, 457.7}, 0.);
        check(walk(run, b, {-1874.7, 467.9}, dt) && walk(run, b, {-1901.6, 490.6}, dt) &&
                  b.entry(F::ValleyWalk).visits == 1,
              "production valley walkway");
        run.place({-2372., 481.5}, 0.);
        check(walk(run, b, {-2373.1, 465.7}, dt) && b.entry(F::Library).visits == 1,
              "production library approach");
    }
}
#endif
}

int main(int argc, char** argv) {
    events();
    persistence();
    samples();
#ifdef NINGLIU_JOURNAL_MAP
    production(argc > 1 ? argv[1] : "Unreal/Content/Campus/assets/routes.dat");
#else
    (void)argc;
    (void)argv;
#endif
    std::printf("Journal: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
