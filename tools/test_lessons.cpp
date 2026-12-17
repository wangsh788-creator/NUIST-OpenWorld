// Standalone with MSVC /std:c++20 /utf-8 /W4 /WX /I. No Unreal, files or UI.
#include "CampusLessons.h"
#include "OpticsBench.h"
#include "ChartBench.h"
#include <cstdio>
#include <limits>
#include <string_view>

namespace {
using Bank = nl::CampusLessons;
using Session = nl::LessonSession;
using View = nl::LessonView;
using Icon = nl::LessonIcon;
int checked = 0, failed = 0;

void expect(bool ok, const char* what) {
    ++checked;
    if (!ok && ++failed <= 15)
        std::fprintf(stderr, "FAIL %s\n", what);
}

int length(const char* utf8) {
    int count = 0;
    for (const auto* p = reinterpret_cast<const unsigned char*>(utf8); *p; ++p)
        if ((*p & 192) != 128)
            ++count;
    return count;
}

bool fits(const char* text, int maximum) {
    return text && *text && length(text) <= maximum;
}

Bank roundTrip(const Bank& source) {
    Bank copy;
    source.write([&](const char* key, int runs, int best, int last, int draft) {
        expect(copy.restore(key, runs, best, last, draft), "serialized row accepted");
    });
    return copy;
}

void content() {
    static_assert(Bank::count == 8 && Bank::optics == 6 && Bank::chart == 7 && Bank::rounds == 3 &&
                  Bank::options == 3);
    int answerBins[3] = {};
    for (int site = 0; site < Bank::count; ++site) {
        const auto& l = Bank::lesson(site);
        expect(Bank::find(l.key) == site && fits(l.key, 24), "stable unique course key");
        expect(fits(l.title, 12) && fits(l.hook, 50) && fits(l.takeaway, 54) && l.slide >= -1 && l.slide < 4,
               "lesson header and optional projector page");
        for (const auto& q : l.questions) {
            expect(fits(q.title, 12) && fits(q.scene, 46) && fits(q.prompt, 36) && fits(q.demo, 54),
                   "scenario and demonstration lengths");
            expect(q.correct >= 0 && q.correct < 3, "answer within row");
            if (q.correct < 0 || q.correct >= 3)
                continue;
            ++answerBins[q.correct];
            for (int i = 0; i < 3; ++i) {
                const auto& c = q.cards[i];
                const auto& answer = q.choices[i];
                expect(fits(c.label, 12) && fits(c.value, 12) && fits(c.detail, 14) && c.level >= 0 &&
                           c.level <= 100,
                       "visible measurement, unit and HUD level");
                expect(fits(answer.text, 12) && fits(answer.feedback, 45),
                       "short option and immediate feedback");
                for (int k = 0; k < i; ++k) {
                    expect(std::string_view(answer.text) != q.choices[k].text &&
                               std::string_view(answer.feedback) != q.choices[k].feedback,
                           "distinct answers and explanations");
                }
                if (c.icon == Icon::Wind)
                    expect(c.mark >= 0 && c.mark < 360 && c.mark % 90 == 0, "wind arrow orientation");
                if (c.icon == Icon::Sky) {
                    int n = 0;
                    for (int bit = 0; bit < 8; ++bit)
                        if (c.mark & (1 << bit))
                            ++n;
                    expect(c.mark >= 0 && c.mark <= 255 && c.level == (n * 100 + 4) / 8,
                           "sky fill matches the eight cells");
                }
            }
        }
    }
    expect(answerBins[0] == Bank::count && answerBins[1] == Bank::count && answerBins[2] == Bank::count,
           "balanced answer positions");
    const auto& clouds = Bank::lesson(5).questions[1];
    expect((clouds.cards[0].mark & clouds.cards[1].mark) == clouds.cards[2].mark &&
               (clouds.cards[0].mark | clouds.cards[1].mark) == 63 && clouds.correct == 0,
           "two transparent layers overlap in two cells");
    const auto& windows = Bank::lesson(5).questions[2];
    expect((windows.cards[0].mark | windows.cards[1].mark | windows.cards[2].mark) == 131 &&
               windows.correct == 1,
           "windows combine to three of eight cells");
    const auto& wind = Bank::lesson(0).questions[1];
    expect(wind.cards[wind.correct].mark == 0, "south wind carries paper north");
    const auto& chart = Bank::lesson(2).questions[1];
    expect(chart.cards[chart.correct].level == 25, "shortest equal pressure interval");
    const auto& radar = Bank::lesson(4).questions[1];
    expect(radar.cards[radar.correct].level == 84, "strongest return highlighted");
}

void bench() {
    constexpr int hourly[] = {8, 10, 14, 17, 14, 13, 11};
    constexpr int differences[] = {2, 4, 3, -3, -1, -2};
    constexpr int sums[] = {32, 41, 45, 44, 38};
    for (int j = 0; j < 7; ++j) {
        expect(nl::chart::value(j) == hourly[j], "hour matches teaching plot");
        if (j > 0)
            expect(nl::chart::delta(j) == differences[j - 1], "signed one-hour change");
        if (j > 0 && j < 6)
            expect(nl::chart::mean(j) == sums[j - 1] / 3., "centred mean on interior point");
    }
    for (int task = 0; task < 3; ++task) {
        const int left = task ? 1 : 0, right = task == 2 ? 5 : 6;
        expect(nl::chart::select(task, -10) == left && nl::chart::select(task, 25) == right,
               "bound chart cursor");
        for (int j = left; j <= right; ++j) {
            int points = 0;
            for (int k = 0; k < 7; ++k)
                if (nl::chart::covers(task, j, k))
                    ++points;
            expect(points == task + 1 && nl::chart::covers(task, j, j), "number of active samples");
        }
        expect(Bank::lesson(Bank::chart).questions[task].cards[0].icon == Icon::Chart, "diagram kind");
    }
    using namespace nl::optics;
    expect(std::abs(trace(1, 30).theta - 19.4712206) < .00001, "air/glass classroom example");
    expect(trace(2, 42).total && !trace(2, 41).total, "critical angle lies between 41 and 42");
    for (int a = 0; a <= 85; ++a) {
        const auto m = trace(0, a), g = trace(1, a), b = trace(2, a);
        expect(m.reflected && !m.total && m.theta == a, "mirror symmetry");
        expect(g.theta >= 0. && g.theta <= a && !g.total &&
                   std::abs(std::sin(g.theta * rad) * glass - std::sin(a * rad)) < 1.e-10,
               "Snell air to glass");
        expect(b.total == (a > 41) && b.total == b.reflected &&
                   (b.total ? b.theta == a
                            : std::abs(std::sin(b.theta * rad) - glass * std::sin(a * rad)) < 1.e-10),
               "glass to air");
    }
    expect(change(85, 1) == 85 && change(0, -1) == 0 && initial(2) == 52, "experiment controls");
}

void allPaths() {
    constexpr int scores[4] = {0, 33, 67, 100};
    for (int site = 0; site < Bank::count; ++site)
        for (int path = 0; path < 27; ++path) {
            Bank b;
            Session ui;
            int answers[3] = {path / 9, (path / 3) % 3, path % 3};
            int right = 0, digits = 0;
            expect(ui.open(b, site, true, true) && ui.site() == site && ui.view() == View::Question,
                   "open seated at correct teaching site");
            for (int step = 0; step < 3; ++step) {
                const int chosen = answers[step];
                const auto& q = Bank::lesson(site).questions[step];
                expect(ui.index() == step && ui.selected() == -1 && !*ui.feedback() && !ui.advance() &&
                           !ui.review() && !ui.retry() && !ui.choose(b, -1) && !ui.choose(b, 3),
                       "no early reveal or accidental skip");
                expect(ui.choose(b, chosen) && ui.view() == View::Feedback && !ui.choose(b, (chosen + 1) % 3),
                       "one answer per observation");
                digits = digits * 10 + chosen + 1;
                if (chosen == q.correct)
                    ++right;
                expect(ui.selected() == chosen && ui.correct() == (chosen == q.correct) &&
                           std::string_view(ui.feedback()) == q.choices[chosen].feedback,
                       "feedback follows the selected option");
                expect(ui.hits() == right && ui.score() == scores[right], "live points");
                expect(b.entry(site).runs == (step == 2 ? 1 : 0) &&
                           b.entry(site).draft == (step == 2 ? 0 : digits),
                       "progress committed per answer");
                b = roundTrip(b);
                ui.close();
                expect(ui.open(b, site, true, true), "reopen after save");
                if (step < 2) {
                    expect(ui.view() == View::Feedback && ui.selected() == chosen && ui.index() == step &&
                               !ui.choose(b, 0),
                           "interrupted feedback survives reload without double credit");
                    expect(ui.advance() && ui.view() == View::Question, "continue only after feedback");
                }
            }
            expect(ui.view() == View::Summary && ui.score() == scores[right] &&
                       b.entry(site).best == scores[right] && b.entry(site).last == digits &&
                       b.completed() == (site >= Bank::optics ? 0 : 1),
                   "closing on final feedback cannot lose the score");
            const auto immutable = b.entry(site);
            expect(ui.review(0) && !ui.review(-1) && !ui.review(3), "review bounds");
            for (int i = 0; i < 3; ++i) {
                expect(ui.view() == View::Review && ui.index() == i && ui.selected() == answers[i] &&
                           !ui.choose(b, 0) && !ui.retry() && ui.advance(),
                       "read-only review preserves the actual answer");
            }
            expect(ui.view() == View::Summary && b.entry(site) == immutable && ui.retry() && ui.hits() == 0,
                   "retry has its own score");
            for (int i = 0; i < 3; ++i) {
                expect(ui.choose(b, ui.question().correct) && ui.advance(), "perfect retry");
                if (i < 2)
                    expect(b.entry(site).last == digits && b.entry(site).runs == 1,
                           "draft does not replace last complete attempt");
            }
            expect(ui.score() == 100 && ui.progress().best == 100 && ui.progress().runs == 2,
                   "best can improve");
            expect(ui.retry(), "start imperfect retry");
            for (int i = 0; i < 3; ++i)
                expect(ui.choose(b, (ui.question().correct + 1) % 3) && ui.advance(),
                       "three misses still complete a lesson");
            b = roundTrip(b);
            expect(ui.score() == 0 && b.entry(site).best == 100 && b.entry(site).runs == 3,
                   "later mistakes preserve personal best");
        }
}

void isolation() {
    Session ui;
    Bank book;
    expect(!ui.open(book, 0, false, true) && !ui.open(book, -1, true, true) &&
               !ui.open(book, Bank::count, true, true) && !ui.active() && !ui.choose(book, 0) && !ui.advance(),
           "must be seated in a known building");
    for (int site = 0; site < 6; ++site) {
        ui.open(book, site, true, true);
        for (int i = 0; i < 3; ++i)
            expect(ui.choose(book, ui.question().correct) && ui.advance(), "complete an independent site");
    }
    book = roundTrip(book);
    expect(book.completed() == 6 && book.entry(0).best == 100 && book.entry(5).runs == 1,
           "all six survive a round trip");
    expect(ui.open(book, Bank::optics, true, true), "elective can be taken after all weather courses");
    for (int n = 0; n < 3; ++n)
        expect(ui.choose(book, ui.question().correct) && ui.advance(), "optics after all six");
    book = roundTrip(book);
    expect(book.completed() == 6 && book.entry(Bank::optics).best == 100,
           "independent elective survives round trip");
    expect(ui.open(book, Bank::chart, true, true), "second elective");
    for (int n = 0; n < 3; ++n)
        expect(ui.choose(book, ui.question().correct) && ui.advance(), "plot after optics");
    book = roundTrip(book);
    expect(book.completed() == 6 && book.entry(Bank::chart).best == 100 && book.entry(Bank::optics).runs == 1,
           "distinct elective credits");
    ui.open(book, 1, true, true);
    ui.retry();
    ui.choose(book, 0);
    const auto before = book.entry(1);
    ui.open(book, 1, true, false);
    expect(ui.practice() && ui.view() == View::Question && !ui.progress().started(),
           "roaming opens a fresh exercise");
    for (int i = 0; i < 3; ++i)
        expect(ui.choose(book, ui.question().correct) && ui.advance(), "roaming feedback available");
    expect(ui.score() == 100 && book.entry(1) == before,
           "roaming does not overwrite story or unfinished attempt");
    ui.open(book, 1, true, true);
    expect(ui.view() == View::Feedback && ui.selected() == 0 && ui.progress() == before,
           "return to exact story draft");
    Session stale = ui;
    ui.advance();
    ui.choose(book, 1);
    stale.advance();
    expect(!stale.choose(book, 2) && book.entry(1).draft == 12, "stale view cannot overwrite a newer answer");
    ui.close();
    book.reset();
    expect(!book.completed() && !book.entry(1).started() && !ui.active() && ui.selected() == -1,
           "new journey reset");
    int emitted = 0;
    book.write([&](const char*, int, int, int, int) { ++emitted; });
    expect(emitted == 0 && !book.entry(-1).started() && !book.entry(99).started(),
           "legacy journey has no invented lessons");
}

void corruptRows() {
    Bank b;
    const char* key = Bank::lesson(0).key;
    expect(!b.restore("future_v2", 1, 100, 213, 0) && !b.restore(key, 0, 0, 0, 0), "unknown and empty rows");
    for (double bad : {-1., 1.25, 1000000., std::numeric_limits<double>::infinity(),
                       std::numeric_limits<double>::quiet_NaN()})
        expect(!b.restore(key, bad, 100, 213, 0), "invalid count");
    for (double bad : {-1., 1., 66., 101., 1000000000.})
        expect(!b.restore(key, 2, bad, 213, 0), "invalid best grade");
    for (double bad : {-1., 1., 33., 101., 120., 141., 212.5, 340.})
        expect(!b.restore(key, 1, 100, bad, 0), "invalid last response code");
    for (double bad : {-1., 4., 10., 14., 20., 34., 111., 1.5})
        expect(!b.restore(key, 0, 0, 0, bad), "invalid interrupted response code");
    expect(!b.restore(key, 1, 67, 213, 0) && !b.restore(key, 1, 100, 111, 0) && !b.restore(key, 0, 33, 0, 1),
           "inconsistent best and attempts rejected");
    expect(b.restore(key, 0, 0, 0, 13) && !b.restore(key, 1, 100, 213, 0) && b.entry(0).draft == 13,
           "first valid row wins");
    expect(b.restore(Bank::lesson(1).key, Bank::limit, 100, 123, 0), "saturated valid record");
    Session ui;
    ui.open(b, 1, true, true);
    ui.retry();
    for (int i = 0; i < 3; ++i) {
        ui.choose(b, 0);
        ui.advance();
    }
    expect(b.entry(1).runs == Bank::limit && b.entry(1).last == 111 && b.entry(0).draft == 13,
           "counter saturates without losing the next result");
}
}

int main() {
    content();
    bench();
    allPaths();
    isolation();
    corruptRows();
    std::printf(
        "Classes: 6 weather courses, optics and charts, 24 scenes, 216 answer paths, %d checks, %d failures\n",
        checked, failed);
    return failed ? 1 : 0;
}
