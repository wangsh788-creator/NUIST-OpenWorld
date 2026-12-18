#pragma once
#include "Calendar.h"

namespace nl::term {
struct CourseRecord {
    bool enrolled = false;
    int attendance = 0;  // One bit per teaching week.
    int coursework = -1; // Best completed in-class exercise.
    int paper = 0;       // One digit (1–3) per answer, in submission order.

    int visits() const;
    int answers() const;
    int choice(int question) const;
    int correct(int id) const;
    bool submitted() const { return paper >= 100; }
    int participation() const;
    int exercises() const;
    int mark(int id) const;
};

struct Report {
    int taken = 0, passed = 0;
    int attemptedCredits = 0, earnedCredits = 0, weightedTenths = 0;
    double gpa() const { return attemptedCredits ? weightedTenths / (10.0 * attemptedCredits) : 0.0; }
    bool valid() const;
};

enum class Registration {
    Added,
    Dropped,
    Required,
    Conflict,
    Started,
    Closed,
    Unknown
};

struct Studies {
    std::array<CourseRecord, count> rows{};
    Studies();
    int conflict(int id) const;
    Registration toggle(int id, Moment now);
    bool signedIn(int id, Moment now) const;
    bool checkIn(int id, Moment now, int seatedCourse);
    bool practice(int id, Moment now, int score);
    bool answer(int id, Moment now, int seatedCourse, int question, int option);
    bool complete() const;
    Report report() const;
    bool valid(Moment now) const;
    static int gradeTenths(int mark);
};
} // namespace nl::term
