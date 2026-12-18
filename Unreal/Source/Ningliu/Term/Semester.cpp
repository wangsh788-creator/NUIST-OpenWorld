#include "Semester.h"

namespace nl::term {
bool Semester::canRenew() const {
    return day >= examMonday && studies.complete() && number < maxTerms && !card.courier.busy();
}

bool Semester::renew() {
    if (!canRenew())
        return false;
    previous = studies.report();
    studies = {};
    day = 0;
    ++number;
    social.newDay();
    card.newDay();
    // Week labels in the ledger are relative to the current term.
    card.history = {};
    return true;
}

bool Semester::advance(int minute, Moment destination) {
    const Moment current = at(minute);
    if (!destination.valid() || !current.valid() || destination.stamp() <= current.stamp())
        return false;
    if (destination.day != day) {
        day = destination.day;
        card.newDay();
        social.newDay();
    } else {
        card.courier.expire(destination.minute);
    }
    return true;
}

bool Semester::valid(int minute) const {
    if (number < 1 || number > maxTerms || !previous.valid() ||
        (number == 1 ? previous.taken != 0 : previous.taken < required))
        return false;
    auto now = at(minute);
    if (!studies.valid(now) || !card.valid(now) || !social.valid())
        return false;
    const int elapsed = (number - 1) * termDays + day + 1;
    for (const auto& f : social.people)
        if (f.attendances > elapsed)
            return false;
    for (const auto& transaction : card.history)
        if (transaction.day > day)
            return false;
    return true;
}
} // namespace nl::term
