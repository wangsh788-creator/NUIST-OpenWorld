#include "Studies.h"
#include "Finals.h"

#include <algorithm>
#include <bit>

namespace nl::term {
int CourseRecord::visits() const {
    return std::popcount(static_cast<unsigned>(attendance));
}

int CourseRecord::answers() const {
    return submitted() ? 3 : paper >= 10 ? 2 : paper > 0 ? 1 : 0;
}

int CourseRecord::choice(int question) const {
    if (question < 0 || question >= answers())
        return -1;
    int value = paper;
    for (int k = answers() - 1; k > question; --k)
        value /= 10;
    return value % 10 - 1;
}

int CourseRecord::correct(int id) const {
    if (!courseId(id))
        return 0;
    int result = 0;
    for (int q = 0; q < answers(); ++q)
        if (choice(q) == papers[id][q].right)
            ++result;
    return result;
}

int CourseRecord::participation() const {
    return std::min(4, visits()) * 5;
}

int CourseRecord::exercises() const {
    return coursework < 0 ? 0 : (coursework + 2) / 5;
}

int CourseRecord::mark(int id) const {
    return submitted() && courseId(id) ? participation() + exercises() + correct(id) * 20 : 0;
}

bool Report::valid() const {
    return taken >= 0 && taken <= count && passed >= 0 && passed <= taken && attemptedCredits >= taken * 2 &&
           attemptedCredits <= taken * 3 && earnedCredits >= passed * 2 && earnedCredits <= passed * 3 &&
           attemptedCredits - earnedCredits >= (taken - passed) * 2 &&
           attemptedCredits - earnedCredits <= (taken - passed) * 3 && weightedTenths >= earnedCredits * 10 &&
           weightedTenths <= earnedCredits * 40;
}

Studies::Studies() {
    for (int i = 0; i < required; ++i)
        rows[i].enrolled = true;
}

int Studies::conflict(int id) const {
    if (courseId(id))
        for (int i = 0; i < count; ++i)
            if (i != id && rows[i].enrolled && courses[i].weekday == courses[id].weekday &&
                courses[i].slot == courses[id].slot)
                return i;
    return -1;
}

Registration Studies::toggle(int id, Moment now) {
    if (!courseId(id) || !now.valid())
        return Registration::Unknown;
    if (id < required)
        return Registration::Required;
    if (now.finals())
        return Registration::Closed;
    auto& row = rows[id];
    if (row.enrolled) {
        if (row.attendance || row.coursework >= 0)
            return Registration::Started;
        row = {};
        return Registration::Dropped;
    }
    if (conflict(id) != -1)
        return Registration::Conflict;
    row.enrolled = true;
    return Registration::Added;
}

bool Studies::signedIn(int id, Moment now) const {
    return courseId(id) && now.valid() && !now.finals() && (rows[id].attendance & (1 << now.week())) != 0;
}

bool Studies::checkIn(int id, Moment now, int seatedCourse) {
    if (!inSession(id, now) || now.finals() || id != seatedCourse || !rows[id].enrolled || signedIn(id, now))
        return false;
    rows[id].attendance |= 1 << now.week();
    return true;
}

bool Studies::practice(int id, Moment now, int score) {
    if (!courseId(id) || !now.valid() || now.finals() || !rows[id].enrolled ||
        (score != 0 && score != 33 && score != 67 && score != 100) || score <= rows[id].coursework)
        return false;
    rows[id].coursework = score;
    return true;
}

bool Studies::answer(int id, Moment now, int seatedCourse, int question, int option) {
    if (!now.finals() || !inSession(id, now) || id != seatedCourse || !rows[id].enrolled ||
        rows[id].submitted() || rows[id].answers() != question || option < 0 || option > 2)
        return false;
    auto& code = rows[id].paper;
    code = code * 10 + option + 1;
    return true;
}

bool Studies::complete() const {
    for (const auto& row : rows)
        if (row.enrolled && !row.submitted())
            return false;
    return true;
}

int Studies::gradeTenths(int mark) {
    return mark < 60 ? 0 : std::min(40, mark - 50);
}

Report Studies::report() const {
    Report total;
    for (int i = 0; i < count; ++i) {
        if (!rows[i].submitted())
            continue;
        ++total.taken;
        const int credits = courses[i].credits;
        total.attemptedCredits += credits;
        const int grade = gradeTenths(rows[i].mark(i));
        if (grade) {
            ++total.passed;
            total.earnedCredits += credits;
            total.weightedTenths += credits * grade;
        }
    }
    return total;
}

bool Studies::valid(Moment now) const {
    if (!now.valid())
        return false;
    for (int i = 0; i < count; ++i) {
        const auto& row = rows[i];
        if (!row.enrolled) {
            if (i < required || row.attendance != 0 || row.coursework != -1 || row.paper != 0)
                return false;
            continue;
        }
        int available = now.finals() ? teachingWeeks : now.week() + int(now.weekday() >= courses[i].weekday);
        if (conflict(i) >= 0 || row.attendance < 0 || row.attendance >= (1 << available))
            return false;
        if (row.coursework != -1 && row.coursework != 0 && row.coursework != 33 && row.coursework != 67 &&
            row.coursework != 100)
            return false;
        if (row.paper < 0 || row.paper > 333 ||
            (row.paper && (!now.finals() || now.weekday() < courses[i].weekday)))
            return false;
        for (int a = row.paper; a; a /= 10)
            if (a % 10 < 1 || a % 10 > 3)
                return false;
    }
    return true;
}
} // namespace nl::term
