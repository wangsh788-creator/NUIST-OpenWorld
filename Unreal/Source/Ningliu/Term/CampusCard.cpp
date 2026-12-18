#include "CampusCard.h"

#include <algorithm>
#include <limits>

namespace nl::term {
const char* Receipt::label() const {
    if (kind < 0 || kind > libraryPay)
        return "";
    if (kind < menuSize)
        return menu[kind].name;
    return kind == libraryPay ? "图书馆勤工" : orders[kind - menuSize].parcel;
}

Stop Courier::goal() const {
    if (!busy())
        return Stop::None;
    return picked ? orders[active].recipient : orders[active].seller;
}

bool Courier::expire(int minute) {
    if (!busy() || minute < deadline)
        return false;
    cancel();
    return true;
}

void Courier::cancel() {
    active = deadline = -1;
    picked = false;
}

int LibraryShift::shelfNumber(int day, int index) const {
    if (day < 0 || day >= termDays || index < 0 || index > 3)
        return -1;
    // Four distinct Q-class shelf marks, reshuffled for each working day.
    return 100 + (day * 79 + index * (day % 2 ? 173 : 297) + 451) % 800;
}

int LibraryShift::nextBook(int day) const {
    int result = -1, lowest = std::numeric_limits<int>::max();
    for (int i = 0; i < 4; ++i) {
        const int mark = shelfNumber(day, i);
        if (!(sorted & (1 << i)) && mark > 0 && mark < lowest) {
            lowest = mark;
            result = i;
        }
    }
    return result;
}

int CampusCard::bonus(int category) const {
    if (category < 0 || category > 1)
        return 0;
    const int item = purchases[category];
    return item >= 0 && item < menuSize ? menu[item].bonus : 0;
}

bool CampusCard::post(int kind, int cents, Moment now) {
    if (cents < -balance || cents > cap - balance)
        return false;
    balance += cents;
    std::move_backward(history.begin(), history.end() - 1, history.end());
    history.front() = {kind, cents, now.day, now.minute};
    return true;
}

Payment CampusCard::buy(int item, Moment now, Stop here) {
    if (item < 0 || item >= menuSize || !now.valid())
        return Payment::Invalid;
    const auto& dish = menu[item];
    if (!serves(here, dish.store))
        return Payment::WrongStore;
    if (purchases[item / 2] >= 0)
        return Payment::AlreadyBought;
    if (!post(item, -dish.cents, now))
        return Payment::Insufficient;
    purchases[item / 2] = item;
    return Payment::Paid;
}

Delivery CampusCard::deliver(int id, Moment now, Stop here) {
    if (id < 0 || id >= orderCount || !now.valid())
        return Delivery::Invalid;
    if (courier.expire(now.minute))
        return Delivery::Expired;
    if (courier.finished(id))
        return Delivery::Done;
    if (!courier.busy()) {
        if (now.minute + minutesToDeliver >= minutesPerDay)
            return Delivery::TooLate;
        courier.active = id;
        courier.deadline = now.minute + minutesToDeliver;
        return Delivery::Accepted;
    }
    if (id != courier.active)
        return Delivery::Busy;
    if (courier.goal() != here)
        return Delivery::WrongStop;
    if (!courier.picked) {
        courier.picked = true;
        return Delivery::Collected;
    }
    if (!post(menuSize + id, orders[id].pay + bonus(0), now))
        return Delivery::Full;
    purchases[0] = -1;
    courier.done |= 1 << id;
    courier.cancel();
    return Delivery::Delivered;
}

Shelving CampusCard::sort(int book, Moment now, bool inLibrary) {
    if (book < 0 || book > 3 || !now.valid() || (shift.sorted & (1 << book)))
        return Shelving::Invalid;
    if (!inLibrary || shift.complete())
        return Shelving::Closed;
    if (book != shift.nextBook(now.day)) {
        shift.errors = std::min(4, shift.errors + 1);
        return Shelving::Wrong;
    }
    const int after = shift.sorted | (1 << book);
    if (after != 15) {
        shift.sorted = after;
        return Shelving::Sorted;
    }
    if (!post(libraryPay, shift.pay() + bonus(1), now))
        return Shelving::Full;
    shift.sorted = after;
    purchases[1] = -1;
    return Shelving::Finished;
}

void CampusCard::newDay() {
    purchases = {-1, -1};
    courier = {};
    shift = {};
}

bool CampusCard::valid(Moment now) const {
    if (!now.valid() || balance < 0 || balance > cap || shift.errors < 0 || shift.errors > 4 ||
        shift.sorted < 0 || shift.sorted > 15)
        return false;
    LibraryShift replay;
    while (!replay.complete() && replay.sorted != shift.sorted)
        replay.sorted |= 1 << replay.nextBook(now.day);
    if (replay.sorted != shift.sorted)
        return false;
    for (int category = 0; category < 2; ++category) {
        const int item = purchases[category];
        if (item != -1 && (item < 0 || item >= menuSize || item / 2 != category))
            return false;
    }
    if (courier.done < 0 || courier.done >= (1 << orderCount))
        return false;
    if (courier.busy()) {
        if (courier.finished(courier.active) || courier.deadline < minutesToDeliver ||
            courier.deadline >= minutesPerDay || courier.deadline <= now.minute)
            return false;
    } else if (courier.active != -1 || courier.picked || courier.deadline != -1)
        return false;
    int running = balance;
    bool end = false;
    for (const auto& line : history) {
        if (line.kind == -1) {
            if (line.amount || line.minute || line.day)
                return false;
            end = true;
            continue;
        }
        if (end || line.kind < 0 || line.kind > libraryPay || !Moment{line.day, line.minute}.valid())
            return false;
        if (line.kind < menuSize) {
            if (line.amount != -menu[line.kind].cents)
                return false;
        } else if (line.kind == libraryPay) {
            if (line.amount < 1600 || line.amount > 2500 || line.amount % 100 != 0)
                return false;
        } else {
            const int base = orders[line.kind - menuSize].pay;
            if (line.amount != base && line.amount != base + menu[0].bonus &&
                line.amount != base + menu[1].bonus)
                return false;
        }
        running -= line.amount;
        if (running < 0 || running > cap)
            return false;
    }
    return true;
}
} // namespace nl::term
