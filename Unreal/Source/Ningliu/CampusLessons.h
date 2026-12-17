#pragma once
#include "CampusLessonData.h"
#include <array>
#include <cmath>
#include <string_view>

namespace nl {
enum class LessonView {
    Closed,
    Question,
    Feedback,
    Summary,
    Review
};

// Choices are stored as one decimal digit each, using 1..3. For example,
// 231 means the second option, then the third, then the first. Zero is empty.
struct LessonProgress {
    int runs = 0, best = 0, last = 0, draft = 0;

    bool completed() const { return runs > 0; }

    bool started() const { return completed() || draft != 0; }

    int answered() const { return draft >= 10 ? 2 : draft > 0 ? 1 : 0; }

    int lastChoice(int i) const {
        if (!completed() || i < 0 || i >= 3)
            return -1;
        return (last / (i == 0 ? 100 : i == 1 ? 10 : 1)) % 10 - 1;
    }

    int draftChoice(int i) const {
        if (i < 0 || i >= answered())
            return -1;
        return (draft / (i == 0 && draft >= 10 ? 10 : 1)) % 10 - 1;
    }

    bool operator==(const LessonProgress& p) const {
        return runs == p.runs && best == p.best && last == p.last && draft == p.draft;
    }
};

// Journey data only. The existing seat, light and slide fields stay separate.
class CampusLessons {
public:
    static constexpr int count = int(sizeof(lesson_data::lessons) / sizeof(WeatherLesson));
    static constexpr int rounds = 3, options = 3, limit = 999999;
    // Both electives keep independent records. The original six weather credits are unchanged.
    static constexpr int optics = 6, chart = 7;

    static constexpr bool valid(int site) { return site >= 0 && site < count; }

    static constexpr const WeatherLesson& lesson(int site) {
        return lesson_data::lessons[valid(site) ? site : 0];
    }

    static constexpr int find(std::string_view key) {
        for (int i = 0; i < count; ++i)
            if (lesson(i).key == key)
                return i;
        return -1;
    }

    const LessonProgress& entry(int site) const { return valid(site) ? rows[site] : blank; }

    int completed() const {
        int total = 0;
        for (int i = 0; i < optics; ++i)
            if (rows[i].completed())
                ++total;
        return total;
    }

    static int hits(int site, int code) {
        if (!valid(site) || code < 1 || code > 333)
            return 0;
        int result = 0;
        for (int i = code >= 100 ? 2 : code >= 10 ? 1 : 0; i >= 0; --i) {
            if (code % 10 - 1 == lesson(site).questions[i].correct)
                ++result;
            code /= 10;
        }
        return result;
    }

    static int score(int site, int code) { return (100 * hits(site, code) + 1) / rounds; }

    void reset() { *this = CampusLessons{}; }

    // Persist only started lessons. Missing fields in an older journey leave
    // this bank empty. Bad or unsupported rows never invalidate the journey.
    template <class Emit> void write(Emit emit) const {
        for (int site = 0; site < count; ++site) {
            const auto& p = rows[site];
            if (p.started())
                emit(lesson(site).key, p.runs, p.best, p.last, p.draft);
        }
    }

    bool restore(std::string_view key, double runs, double best, double last, double draft) {
        const int site = find(key);
        if (!valid(site) || rows[site].started() || !whole(runs, limit) || !whole(best, 100) ||
            !whole(last, 333) || !whole(draft, 33))
            return false;
        const LessonProgress p{int(runs), int(best), int(last), int(draft)};
        if (!p.started() || !digits(p.draft))
            return false;
        if (!p.completed()) {
            if (p.last != 0 || p.best != 0)
                return false;
        } else {
            if (p.last < 111 || !digits(p.last))
                return false;
            const int previous = score(site, p.last);
            if ((p.best != 0 && p.best != 33 && p.best != 67 && p.best != 100) || p.best < previous ||
                (p.runs == 1 && p.best != previous))
                return false;
        }
        rows[site] = p;
        return true;
    }

private:
    friend class LessonSession;

    static bool whole(double v, int maximum) { return v >= 0.0 && v <= maximum && v == std::floor(v); }

    static bool digits(int code) {
        for (; code; code /= 10)
            if (code % 10 < 1 || code % 10 > options)
                return false;
        return true;
    }

    inline static constexpr LessonProgress blank{};
    std::array<LessonProgress, count> rows{};
};

// A view owns a snapshot so practice can use local scores in free roam.
// Close the view on seat, journey or mode change. The book contains no UI state.
class LessonSession {
public:
    bool open(const CampusLessons& bank, int site, bool seated, bool story) {
        close();
        if (!seated || !CampusLessons::valid(site))
            return false;
        place = site;
        persist = story;
        if (story)
            progressData = bank.entry(site);
        if (progressData.draft) {
            at = progressData.answered() - 1;
            page = LessonView::Feedback;
        } else
            page = progressData.completed() ? LessonView::Summary : LessonView::Question;
        return true;
    }

    void close() { *this = LessonSession{}; }

    LessonView view() const { return page; }

    bool active() const { return page != LessonView::Closed; }

    bool practice() const { return active() && !persist; }

    int site() const { return place; }

    int index() const { return at; }

    const LessonProgress& progress() const { return progressData; }

    const WeatherLesson& lesson() const { return CampusLessons::lesson(place); }

    const LessonQuestion& question() const { return lesson().questions[at]; }

    int selected() const {
        if (page == LessonView::Review)
            return progressData.lastChoice(at);
        if (page != LessonView::Feedback)
            return -1;
        return at == 2 ? progressData.lastChoice(at) : progressData.draftChoice(at);
    }

    bool correct() const { return selected() >= 0 && selected() == question().correct; }

    const char* feedback() const {
        const int choice = selected();
        return choice >= 0 ? question().choices[choice].feedback : "";
    }

    int hits() const { return CampusLessons::hits(place, code()); }

    int score() const { return CampusLessons::score(place, code()); }

    // Accepted once per card. A third answer commits the completed attempt
    // immediately, even if the player leaves before opening the summary.
    bool choose(CampusLessons& bank, int option) {
        if (page != LessonView::Question || option < 0 || option >= CampusLessons::options)
            return false;
        if (persist && !(bank.entry(place) == progressData))
            return false;
        const int next = progressData.draft * 10 + option + 1;
        if (at == 2) {
            progressData.last = next;
            progressData.draft = 0;
            if (progressData.runs < CampusLessons::limit)
                ++progressData.runs;
            const int result = CampusLessons::score(place, next);
            if (result > progressData.best)
                progressData.best = result;
        } else
            progressData.draft = next;
        if (persist)
            bank.rows[place] = progressData;
        page = LessonView::Feedback;
        return true;
    }

    bool advance() {
        if (page != LessonView::Feedback && page != LessonView::Review)
            return false;
        if (at == 2) {
            page = LessonView::Summary;
            return true;
        }
        ++at;
        if (page == LessonView::Feedback)
            page = LessonView::Question;
        return true;
    }

    bool review(int index = 0) {
        if ((page != LessonView::Summary && page != LessonView::Review) || index < 0 || index >= 3)
            return false;
        at = index;
        page = LessonView::Review;
        return true;
    }

    bool retry() {
        if (page != LessonView::Summary)
            return false;
        at = 0;
        page = LessonView::Question;
        return true;
    }

private:
    int code() const {
        if (page == LessonView::Summary || page == LessonView::Review ||
            (page == LessonView::Feedback && at == 2))
            return progressData.last;
        return progressData.draft;
    }

    LessonProgress progressData{};
    LessonView page = LessonView::Closed;
    int place = -1, at = 0;
    bool persist = false;
};
}
