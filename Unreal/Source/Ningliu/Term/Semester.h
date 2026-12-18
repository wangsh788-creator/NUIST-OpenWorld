#pragma once
#include "Societies.h"
#include "Studies.h"

namespace nl::term {
// All persistent state belongs to this journey. Minutes are owned by the
// simulation, both in a classroom and outside, so we only store the day.
struct Semester {
    int number = 1;
    int day = 0;
    Studies studies;
    Report previous;
    CampusCard card;
    Societies social;

    Moment at(int minute) const { return {day, minute}; }
    bool canRenew() const;
    bool renew();
    bool advance(int minute, Moment destination);
    bool valid(int minute) const;
};
} // namespace nl::term
