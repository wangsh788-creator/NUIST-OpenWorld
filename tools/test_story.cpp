#include "CampusStory.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
using namespace nl::story;
long long tests = 0;

void check(bool yes, int row) {
    if (!yes) {
        std::fprintf(stderr, "Story test failed at %d\n", row);
        std::exit(1);
    }
    ++tests;
}

#define ensure(q) check((q), __LINE__)

void cycle(Issue& s) {
    const auto stored = s.save();
    ensure(s.valid());
    Issue t;
    ensure(t.load(stored));
    ensure(stored == t.save());
    s = t;
    ensure(s.task()[0] && s.speaker()[0] && s.text()[0] && s.chapter().guide[0]);
    for (int i : {0, 1, 2, 6, 14, 19, 21}) {
        auto damaged = stored;
        damaged[i] = std::numeric_limits<int>::max();
        ensure(!s.load(damaged));
        ensure(s.save() == stored);
        damaged[i] = std::numeric_limits<int>::min();
        ensure(!s.load(damaged));
        ensure(s.save() == stored);
    }
}

void verify(Issue& s) {
    const auto old = s.beat;
    ensure(s.editing() && old != Beat::Title);
    const auto a = s.option(0), b = s.option(1), c = s.option(2);
    ensure(a != b && b != c && c != a);
    for (int i = 0; i < 3; i++) {
        ensure((s.option(i) == s.keyValue()) == (i == s.correct()));
        if (i != s.correct())
            ensure(!s.choose(i) && s.beat == old);
    }
    cycle(s);
    ensure(s.choose(s.correct()) && s.after(old));
}

int main() {
    Issue untouched;
    cycle(untouched);
    ensure(!untouched.wake(-1) && !untouched.handOut(0) && !untouched.choose(4) && !untouched.choose(-1));
    int total = 0;
    for (int i = 0; i < 4; ++i)
        for (int caption = 0; caption < 3; ++caption)
            for (int food = 0; food < 3; ++food)
                for (int route = 0; route < 2; ++route)
                    for (int title = 0; title < 3; ++title)
                        for (int book = 0; book < 14; ++book) {
                            Issue s;
                            const int n = ++total;
                            const nl::WeatherReading sample = {n % 1440,      n % 8,           (n % 120) + 1,
                                                               n % 191 + 150, (n * 73) % 3601, n % 9};
                            const nl::WeatherReading detail = {
                                (n + 80) % 1440, 7 - (n % 8), 1, 340, (n * 23) % 3601, 0};
                            Evidence e{true, book, sample, detail};
                            ensure(!s.gather(e));
                            ensure(s.choose(i));
                            cycle(s);
                            ensure(s.choose(caption));
                            cycle(s);
                            ensure(s.choose(food));
                            cycle(s);
                            ensure(!s.choose(2) && s.choose(route));
                            cycle(s);
                            ensure(!s.wake((i + 1) % 4) && !s.gather(e) && s.wake(i));
                            cycle(s);
                            if (n % 4) {
                                ensure(!s.gather({false, book, sample, detail}));
                                ensure(s.gather({true, -1, {}, {}}) && s.sampleSite() == 3);
                                cycle(s);
                                ensure(s.gather({true, -1, sample, {}}) && s.beat == Beat::Shelf);
                                cycle(s);
                                ensure(s.gather({false, book, {}, {}}) && s.beat == Beat::Report);
                                cycle(s);
                                ensure(s.changeRoute() && s.station() == 4 + route);
                                ensure(s.changeRoute() && s.station() == 5 - route);
                            }
                            ensure(s.gather(e) && s.beat == Beat::Copy && !s.changeRoute());
                            cycle(s);
                            ensure(!s.gather({true, 2, detail, sample}) && s.heat == sample &&
                                   s.field == detail);
                            ensure(s.keyValue() == sample.air10);
                            verify(s);
                            ensure(s.keyValue() == (route == 1 ? detail.rain10(10) : detail.direction));
                            verify(s);
                            ensure(s.fixes == 4 && s.choose(title) && s.beat == Beat::Reunion);
                            cycle(s);
                            ensure(!s.handOut(-1) && !s.handOut(1440) && s.handOut(n % 1440));
                            cycle(s);
                            ensure(s.done() && s.title == title && s.bed == i && s.meal == food &&
                                   s.caption == caption && s.book == book && s.route == route);
                            ensure(!s.handOut(24) && !s.gather(e) && !s.choose(0) && !s.wake(i));
                        }
    std::printf("Story %d complete playthroughs, %lld checks OK\n", total, tests);
}
