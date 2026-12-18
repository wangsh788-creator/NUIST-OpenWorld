#pragma once
#include <array>

namespace nl::term {
inline constexpr int teachingWeeks = 16;
inline constexpr int examMonday = teachingWeeks * 7;
inline constexpr int termDays = examMonday + 7;
inline constexpr int maxTerms = 100;
inline constexpr int minutesPerDay = 1440;

struct Moment {
    int day = 0;
    int minute = 0;
    constexpr int week() const { return day / 7; }
    constexpr int weekday() const { return day % 7; }
    constexpr int stamp() const { return day * minutesPerDay + minute; }
    constexpr bool finals() const { return day >= examMonday; }
    constexpr bool valid() const { return day >= 0 && day < termDays && minute >= 0 && minute < minutesPerDay; }
};

inline constexpr const char* weekdays[] = {"周一", "周二", "周三", "周四", "周五", "周六", "周日"};

struct Bell {
    const char* periods;
    int start, end;
};

// Paired periods follow the trial timetable published by NUIST in 2021.
// The subjects, enrolment rules, grades and exams belong to the game.
inline constexpr Bell bells[] = {
    {"1–2", 480, 580}, {"3–4", 610, 710}, {"5–6", 825, 925}, {"7–8", 955, 1055}, {"9–10", 1125, 1225}};

struct Course {
    const char* name;
    const char* hall;
    int site, weekday, slot, credits;
    constexpr const Bell& period() const { return bells[slot]; }
};

// IDs are also the keys of CampusLessons. 6 and 7 are not building IDs.
inline constexpr Course courses[] = {{"风向与风速", "尚贤楼", 0, 0, 4, 3}, {"气温观测", "明德楼", 1, 1, 0, 3},
                                     {"天气图判读", "文德楼", 2, 2, 1, 2}, {"数据质控", "南阶教室", 3, 3, 2, 2},
                                     {"雷达回波", "逸夫楼", 4, 4, 3, 3},   {"云量记录", "滨江楼", 5, 2, 1, 2},
                                     {"光学实验", "藕舫楼", 62, 1, 3, 2},  {"气象制图", "长望楼", 63, 3, 2, 2}};
inline constexpr int count = int(std::size(courses));
inline constexpr int required = 2;
constexpr bool courseId(int i) {
    return i >= 0 && i < count;
}

// A seat is valid from ten minutes before the bell until the class ends.
// During finals the weekend is reserved for students who missed a paper.
constexpr bool inSession(int id, Moment now) {
    if (!courseId(id) || !now.valid())
        return false;
    if (now.finals() && now.weekday() >= 5)
        return true;
    const auto& subject = courses[id];
    const auto& bell = subject.period();
    return now.weekday() == subject.weekday && now.minute >= bell.start - 10 && now.minute < bell.end;
}

constexpr Moment nextSession(int id, Moment now) {
    if (!courseId(id) || !now.valid() || inSession(id, now))
        return now;
    const auto& subject = courses[id];
    int day = now.week() * 7 + subject.weekday;
    Moment next{day, subject.period().start};
    if (next.stamp() < now.stamp()) {
        if (now.finals())
            return {examMonday + 5, 480};
        next.day += 7;
    }
    return next;
}
} // namespace nl::term
