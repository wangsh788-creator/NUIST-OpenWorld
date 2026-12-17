// Pure C++20 tests for the live weather bridge, instruments and notebook.
#include "ObservationSession.h"
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

namespace {
using Act = nl::ObservationAction;
using View = nl::ObservationView;
using Feed = nl::ObservationFeedback;
using Kind = nl::Instrument;
using Book = nl::WeatherNotebook;
using Session = nl::ObservationSession;
using Ctx = nl::ObservationContext;
using Snap = nl::WeatherReading;
int tests = 0, failures = 0;

void expect(bool ok, const char* what, int line) {
    ++tests;
    if (!ok && ++failures < 30)
        std::fprintf(stderr, "line %d: %s\n", line, what);
}

#define REQUIRE(e) expect((e), #e, __LINE__)
using Encoded = std::vector<std::pair<std::string, Book::Row>>;

Encoded save(const Book& book) {
    Encoded r;
    book.write([&](const char* key, const Book::Row& values) { r.emplace_back(key, values); });
    return r;
}

Book load(const Book& book) {
    const auto data = save(book);
    Book restored;
    for (auto it = data.rbegin(); it != data.rend(); ++it) {
        std::array<double, Book::width> v{};
        for (int i = 0; i < Book::width; ++i)
            v[i] = it->second[i];
        REQUIRE(restored.restore(it->first, v.data(), int(v.size())));
        REQUIRE(!restored.restore(it->first, v.data(), int(v.size())));
    }
    REQUIRE(save(restored) == data);
    REQUIRE(restored.records() == book.records() && restored.tracked() == book.tracked());
    REQUIRE(restored.completed() == book.completed());
    return restored;
}

Ctx at(int id, double minute = 992., double weather = .3) {
    return {Book::site(id).spot, minute, weather, 50., 0, true};
}

void data() {
    REQUIRE(Book::count == 6 && Book::routeSize == 3);
    REQUIRE(Book::find("not_a_station") == -1);
    std::array<int, 2> masks{};
    for (int i = 0; i < Book::count; ++i) {
        const auto& s = Book::site(i);
        REQUIRE(s.key && *s.name && *s.landmark && *s.aside && *s.lessonName);
        REQUIRE(Book::find(s.key) == i && Book::nearby(s.spot) == i);
        REQUIRE(s.lesson >= 0 && s.lesson < 6);
        masks[i / 3] |= 1 << int(s.instrument);
        for (int minutes = 0; minutes < 1440; minutes += 30)
            for (double rainfall : {0., .39, .50, .500001, .75, 1.}) {
                Ctx c = at(i, double(minutes), rainfall);
                c.worldTime = minutes * 2.31;
                const auto raw = nl::weather::sample(s.spot.p, c.minute, c.weather, c.worldTime);
                const auto f = Book::sample(i, c);
                REQUIRE(f.valid() && f.minute == minutes);
                REQUIRE(std::abs(f.speed10 * .1 - raw.windSpeed) < .051);
                REQUIRE(std::abs(f.air10 * .1 - raw.temperature) < .051);
                REQUIRE(std::abs(f.rain100 * .01 - raw.rainRate) < .0101);
                REQUIRE(std::abs(f.cloud8 * .125 - raw.cloud) < .063);
                REQUIRE((f.rain100 == 0) == (rainfall <= .50));
                REQUIRE(std::abs(nl::turn(nl::tau * f.direction / 8. - raw.windFrom)) <= nl::tau / 16. + 1.e-8);
                REQUIRE(std::abs(nl::turn(nl::tau * f.direction / 8. + nl::halfTurn - raw.wind().yaw())) <=
                        nl::tau / 16. + 1.e-8);
                for (int duration : {5, 10}) {
                    const double projected = raw.rainRate * duration / 60.;
                    REQUIRE(std::abs(f.rain10(duration) * .1 - projected) < .052);
                    REQUIRE(f.rain10(duration) >= 0 && f.rain10(duration) <= 60);
                }
            }
    }
    REQUIRE(masks[0] == 7 && masks[1] == 7);
    nl::weather::Sample s;
    s.temperature = 34.;
    s.windSpeed = .35;
    s.rainRate = 36.;
    s.cloud = 1.;
    for (int i = 0; i < 8; ++i)
        for (double offset : {-.49, 0., .49}) {
            s.windFrom = (i + offset) * nl::tau / 8.;
            const auto a = Snap::freeze(s, 1439.9);
            REQUIRE(a.valid() && a.direction == i && a.minute == 1439);
            REQUIRE(a.rain10(5) == 30 && a.rain10(10) == 60 && a.rain10(0) == 0);
        }
    s.windSpeed = 12.1;
    REQUIRE(Snap::freeze(s, 0.).empty());
    s.windSpeed = 12.;
    s.rainRate = -1.;
    REQUIRE(Snap::freeze(s, 0.).empty());
    s.rainRate = 0.;
    s.temperature = 15.;
    REQUIRE(Snap::freeze(s, 0.).valid() && Snap::freeze(s, -1.).empty() && Snap::freeze(s, 1440.).empty());
}

void measure(Book& book, int i, Ctx c, bool assist, bool duplicate = false) {
    Session ui;
    auto click = [&](int code) {
        return ui.act(code, book, c);
    };
    REQUIRE(click(850) == Act::Update && ui.id() == i && ui.view() == View::Route);
    REQUIRE(ui.here(c) && ui.primary(book, c) == 859);
    REQUIRE(!ui.lesson(c));
    c.lessonMask = 1 << ui.station().lesson;
    REQUIRE(ui.lesson(c));
    const auto prior = save(book);
    const auto old = book.entry(i);
    const auto expected = Book::sample(i, c);
    REQUIRE(click(859) == Act::Update && ui.view() == View::Measure && ui.reading() == expected);
    REQUIRE(ui.primary(book, c) == 864);
    REQUIRE(click(857) == Act::Ignored && click(885) == Act::Ignored);
    REQUIRE(click(875) == Act::Update && ui.hints());
    REQUIRE(click(875) == Act::Update && !ui.hints());
    c.minute = 1200.;
    c.weather = 1. - c.weather;
    c.worldTime += 300.;
    REQUIRE(ui.reading() == expected);
    c.player.h += .8;
    REQUIRE(click(864) == Act::Update && ui.feedback() == Feed::OffSite);
    c.player.h -= .8;
    c.onFoot = false;
    REQUIRE(click(864) == Act::Update && ui.feedback() == Feed::OffSite);
    c.onFoot = true;
    REQUIRE(ui.attempts() == 0);
    const auto kind = ui.station().instrument;
    if (kind == Kind::Wind) {
        REQUIRE(ui.dial() == -1 && ui.answer() == expected.direction);
        REQUIRE(click(864) == Act::Update && ui.feedback() == Feed::ChooseWind);
        REQUIRE(click(865 + (ui.answer() + 4) % 8) == Act::Update);
        REQUIRE(click(864) == Act::Update && ui.feedback() == Feed::Reverse);
        REQUIRE(click(865 + (ui.answer() + 1) % 8) == Act::Update);
        REQUIRE(click(864) == Act::Update && ui.feedback() == Feed::WrongWind);
        REQUIRE(click(862) == Act::Ignored && click(873) == Act::Ignored);
        click(865);
        click(860);
        REQUIRE(ui.dial() == 7);
        click(861);
        REQUIRE(ui.dial() == 0);
        if (!assist)
            REQUIRE(click(865 + ui.answer()) == Act::Update);
    } else {
        if (kind == Kind::Rain) {
            REQUIRE(ui.duration() == 0 && ui.displayValue() == 0);
            REQUIRE(click(864) == Act::Update && ui.feedback() == Feed::Span);
            click(ui.station().duration == 5 ? 874 : 873);
            REQUIRE(click(864) == Act::Update && ui.feedback() == Feed::Span);
            if (!assist) {
                click(ui.station().duration == 5 ? 873 : 874);
                REQUIRE(ui.displayValue() == ui.answer() && ui.answer() == expected.rain10(ui.duration()));
            }
        } else {
            REQUIRE(ui.answer() == expected.air10 && ui.dial() != ui.answer());
            REQUIRE(click(873) == Act::Ignored);
        }
        REQUIRE(click(868) == Act::Ignored);
        if (kind == Kind::Temperature || !assist) {
            for (int k = 0; k < 12; ++k)
                click(863);
            REQUIRE(ui.dial() == ui.upper());
            if (ui.answer() != ui.upper())
                REQUIRE(click(864) == Act::Update && ui.feedback() == Feed::High);
            for (int k = 0; k < 12; ++k)
                click(862);
            REQUIRE(ui.dial() == ui.lower());
            if (ui.answer() != ui.lower())
                REQUIRE(click(864) == Act::Update && ui.feedback() == Feed::Low);
        }
        if (!assist) {
            for (int k = 0; k < 60 && ui.dial() != ui.answer(); ++k) {
                const int delta = ui.answer() - ui.dial();
                click(delta >= ui.coarse() ? 863 : 861);
            }
        }
    }
    REQUIRE(save(book) == prior);
    if (assist)
        REQUIRE(click(885) == Act::Update && ui.feedback() == Feed::Aligned);
    REQUIRE(ui.dial() == ui.answer());
    REQUIRE(click(884) == (duplicate ? Act::Update : Act::Save));
    REQUIRE(ui.view() == View::Receipt && ui.duplicate() == duplicate);
    REQUIRE(ui.openedRoute() == (!old.seen() && book.completed(i / 3) == 3));
    REQUIRE(ui.openedAll() == (!old.seen() && book.completed() == 6));
    const auto& entry = book.entry(i);
    REQUIRE(entry.latest == expected);
    REQUIRE(entry.previous == (duplicate ? old.previous : old.latest));
    REQUIRE(entry.firstMinute == (old.seen() ? old.firstMinute : expected.minute));
    REQUIRE(entry.visits == (duplicate || old.visits == Book::limit ? old.visits : old.visits + 1));
    REQUIRE(click(864) == Act::Ignored && click(885) == Act::Ignored);
    REQUIRE(ui.primary(book, c) == (book.next(i) >= 0 ? 881 : 879));
    REQUIRE(click(879) == Act::Update && ui.view() == View::Notes);
    REQUIRE(click(876) == Act::Update && ui.view() == View::Route);
    REQUIRE(click(876) == Act::Close);
    book = load(book);
}

void journey() {
    Book b;
    REQUIRE(b.completed() == 0 && b.records() == 0 && b.tracked() == -1);
    REQUIRE(b.track(1) && !b.track(6) && !b.track(-2));
    b = load(b);
    for (int i : {1, 2, 0, 4, 3, 5}) {
        Ctx c = at(i, 1439.8, i % 2 ? .39 : .87);
        measure(b, i, c, false);
        REQUIRE(b.tracked() != i);
        measure(b, i, c, true, true);
        measure(b, i, at(i, 0., 0.), true);
        measure(b, i, at(i, 90., 1.), false);
    }
    REQUIRE(b.completed(0) == 3 && b.completed(1) == 3 && b.completed() == 6 && b.records() == 18);
    const auto saved = save(b);
    Book free = b;
    free.reset();
    measure(free, 0, at(0), true);
    REQUIRE(save(b) == saved && free.records() == 1);
    REQUIRE(load(b).records() == 18);
}

void menu() {
    Book b;
    Session ui;
    Ctx c = at(0);
    auto click = [&](int code) {
        return ui.act(code, b, c);
    };
    REQUIRE(click(850) == Act::Update && ui.id() == 0);
    REQUIRE(click(882) == Act::Update && ui.id() == 5);
    REQUIRE(click(883) == Act::Update && ui.id() == 0);
    REQUIRE(click(852) == Act::Update && ui.id() == 1);
    REQUIRE(click(859) == Act::Update && ui.feedback() == Feed::OffSite);
    REQUIRE(click(884) == Act::Go && b.tracked() == 1);
    REQUIRE(click(850) == Act::Update && ui.id() == 0);
    c.onFoot = false;
    REQUIRE(click(850) == Act::Update && ui.id() == 1);
    REQUIRE(click(858) == Act::Save && b.tracked() == -1);
    REQUIRE(click(858) == Act::Ignored);
    REQUIRE(click(850) == Act::Update && ui.id() == 0);
    REQUIRE(click(859) == Act::Update && ui.view() == View::Route);
    c.onFoot = true;
    c.minute = std::numeric_limits<double>::quiet_NaN();
    REQUIRE(click(859) == Act::Update && ui.feedback() == Feed::Unavailable);
    c = at(0);
    REQUIRE(click(859) == Act::Update && ui.view() == View::Measure);
    REQUIRE(click(851) == Act::Ignored && click(879) == Act::Ignored);
    const auto original = ui.reading();
    c.minute += 1.;
    REQUIRE(click(880) == Act::Update && !(ui.reading() == original));
    REQUIRE(click(876) == Act::Update && ui.view() == View::Route && b.records() == 0);
    REQUIRE(click(859) == Act::Update && click(873) == Act::Update && click(864) == Act::Save);
    REQUIRE(click(881) == Act::Go && b.tracked() == 1);
    REQUIRE(click(877) == Act::Close && ui.view() == View::Route);
    REQUIRE(click(848) == Act::Ignored && click(999) == Act::Ignored);
    c.player.p.x = std::numeric_limits<double>::infinity();
    REQUIRE(Book::nearby(c.player) == -1);
}

void restore() {
    Book b;
    auto reject = [&](const Book::Row& r) {
        REQUIRE(!b.restore(Book::site(2).key, r.data(), Book::width));
        REQUIRE(save(b).empty());
    };
    const Book::Row good{1, 2, 1439, 1, 0, 4, 20, 250, 120, 5, 1439, 0, 17, 240, 100, 3};
    for (auto [j, value] : std::vector<std::pair<int, int>>{
             {0, 0},    {0, 2},  {1, -1},    {1, 0},   {1, 1},  {2, -1},  {2, 1440}, {2, 0},
             {3, 2},    {4, -1}, {4, 1440},  {5, 8},   {6, 0},  {6, 121}, {7, 149},  {7, 341},
             {8, 3601}, {9, 9},  {10, 1440}, {11, -1}, {12, 0}, {13, -1}, {14, -1},  {15, 9}}) {
        auto r = good;
        r[j] = value;
        reject(r);
    }
    for (int i = 0; i < Book::width; ++i) {
        double v[Book::width]{};
        for (int j = 0; j < Book::width; ++j)
            v[j] = good[j];
        for (double value : {-2., 1.5, 1000000., std::numeric_limits<double>::quiet_NaN(),
                             std::numeric_limits<double>::infinity()}) {
            v[i] = value;
            REQUIRE(!b.restore(Book::site(2).key, v, Book::width));
        }
    }
    REQUIRE(!b.restore("unsupported", good.data(), Book::width));
    REQUIRE(!b.restore(Book::site(2).key, good.data(), Book::width - 1));
    REQUIRE(!b.restore<int>(Book::site(2).key, nullptr, Book::width));
    auto largest = good;
    largest[1] = Book::limit;
    REQUIRE(b.restore(Book::site(2).key, largest.data(), Book::width));
    REQUIRE(!b.restore(Book::site(1).key, good.data(), Book::width));
    measure(b, 2, at(2), true);
    REQUIRE(b.entry(2).visits == Book::limit);
}
}

int main() {
    data();
    journey();
    menu();
    restore();
    std::printf("%d field observation checks, %d failures\n", tests, failures);
    return failures ? 1 : 0;
}
