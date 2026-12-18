#include "Term/Semester.h"
#include "Term/Finals.h"
#include "CampusDirectory.h"
#include "CampusContacts.h"

#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string_view>

namespace {
using namespace nl::term;
int tests = 0, failures = 0;
void expect(bool result, const char* description) {
    ++tests;
    if (!result && ++failures < 16)
        std::cerr << "FAIL: " << description << '\n';
}

void campus() {
    std::ifstream input("Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> data{std::istreambuf_iterator<char>(input), {}};
    nl::City city;
    if (!city.load(data.data(), data.size())) {
        expect(false, "load campus");
        return;
    }
    for (int i = 0; i < int(Stop::None); ++i) {
        const Stop s = Stop(i);
        const auto& p = place(s);
        expect(!city.blocked({p.x, p.z}, p.height, .34, 1.8), p.name);
        expect(std::abs(city.ground({p.x, p.z}).h - p.height) < .10, "floor");
        expect(nearby(p.x, p.z, p.height) == s && nearby(p.x, p.z, p.height + 4) == Stop::None,
               "indoors and rooftops cannot use pickup");
    }
    static_assert(count == nl::CampusLessons::count && friendCount == nl::CampusContacts::count);
    for (int i = 0; i < count; ++i) {
        const auto& subject = courses[i];
        expect(nl::directory::course(subject.site) == i, "classroom");
        const auto& entry = nl::teachingSite(subject.site);
        auto p = entry.outside(.84);
        expect(std::string_view(entry.name) == subject.hall && !city.blocked(p.p, p.h, .34, 1.8),
               "walkable school");
    }
}

void calendar() {
    Studies book;
    const auto reg = [&](int i) {
        return book.toggle(i, {0, 992});
    };
    expect(reg(-1) == Registration::Unknown && reg(8) == Registration::Unknown, "bad id");
    expect(reg(0) == Registration::Required, "required");
    expect(reg(2) == Registration::Added && reg(5) == Registration::Conflict, "double booked");
    expect(reg(2) == Registration::Dropped && reg(5) == Registration::Added, "change elective");
    expect(book.practice(5, {0, 0}, 67) && reg(5) == Registration::Started,
           "completed coursework locks enrolment");
    expect(book.toggle(4, {examMonday, 600}) == Registration::Closed, "finals lock enrolment");
    for (int i = 0; i < count; ++i) {
        const auto& c = courses[i];
        for (int week = 0; week <= teachingWeeks; ++week) {
            const int day = week * 7 + c.weekday;
            expect(!inSession(i, {day, c.period().start - 11}) && inSession(i, {day, c.period().start - 10}),
                   "start");
            expect(!inSession(i, {day, c.period().end}) && inSession(i, {day, c.period().end - 1}), "end");
            for (int m : {0, c.period().start, c.period().end, 1439}) {
                const Moment point{day, m};
                auto next = nextSession(i, point);
                expect(next.stamp() >= point.stamp() && inSession(i, next), "next slot");
            }
        }
        expect(inSession(i, {termDays - 1, 1439}) && !inSession(i, {termDays, 0}), "makeup session");
        for (int code = 0; code < 27; ++code) {
            Semester term;
            auto& studies = term.studies;
            term.day = c.weekday;
            auto now = term.at(c.period().start);
            if (i >= required)
                expect(studies.toggle(i, now) == Registration::Added, "add");
            expect(!studies.checkIn(i, now, -1) && !studies.checkIn(i, now, (i + 1) % count),
                   "no remote attendance");
            for (int week = 0; week < teachingWeeks; ++week) {
                term.day = week * 7 + c.weekday;
                now = term.at(c.period().start);
                expect(studies.checkIn(i, now, i) && !studies.checkIn(i, now, i), "one attendance per week");
                expect(studies.rows[i].visits() == week + 1 && term.valid(now.minute), "weekly state");
            }
            expect(studies.practice(i, now, 100) && !studies.practice(i, now, 33), "best exercise");
            expect(!studies.answer(i, now, i, 0, 2), "no early submission");
            term.day = examMonday + c.weekday;
            now = term.at(c.period().start);
            expect(!studies.practice(i, now, 100) && !studies.checkIn(i, now, i), "finals are distinct");
            expect(!studies.answer(i, now, -1, 0, 2), "require a seat at the right school");
            int right = 0, rest = code;
            for (int q = 0; q < 3; ++q) {
                const int pick = rest % 3;
                rest /= 3;
                right += int(pick == papers[i][q].right);
                expect(studies.answer(i, now, i, q, pick) && !studies.answer(i, now, i, q, pick),
                       "once per question");
                expect(studies.rows[i].choice(q) == pick && term.valid(now.minute),
                       "partial exam can be restored");
                if (q < 2)
                    expect(!studies.report().taken && !studies.rows[i].mark(i), "no tentative GPA");
            }
            expect(studies.rows[i].mark(i) == 40 + 20 * right && !studies.answer(i, now, i, 3, 0),
                   "submitted mark");
            expect(studies.report().valid() && studies.report().taken == 1, "grades");
        }
    }
    expect(Studies::gradeTenths(59) == 0 && Studies::gradeTenths(60) == 10 && Studies::gradeTenths(80) == 30 &&
               Studies::gradeTenths(100) == 40,
           "grade bands");
}

void terms() {
    Semester game;
    expect(game.valid(992) && !game.renew(), "fresh journey");
    expect(game.studies.toggle(6, game.at(992)) == Registration::Added, "optics");
    const Moment makeup{termDays - 1, 923};
    expect(game.advance(992, makeup) && !game.advance(923, {0, 10}), "skip forward only");
    for (int i : {0, 1, 6}) {
        if (i != 0) {
            game.studies.rows[i].coursework = 100;
            game.studies.rows[i].attendance = 15;
        }
        for (int q = 0; q < 3; ++q) {
            const int chosen = (papers[i][q].right + (i == 0 || (i == 6 && q == 2) ? 1 : 0)) % 3;
            expect(game.studies.answer(i, makeup, i, q, chosen), "makeup");
        }
    }
    const auto report = game.studies.report();
    expect(report.earnedCredits == 5 && report.attemptedCredits == 8 && report.passed == 2 &&
               std::abs(report.gpa() - 2.25) < 1e-6,
           "weighted GPA counts failed credits");
    expect(game.renew() && game.number == 2 && game.day == 0 && game.previous.taken == 3 &&
               game.studies.report().taken == 0 && game.valid(450),
           "new semester retains previous transcript");
}

void campusCard() {
    Semester game;
    auto& card = game.card;
    const auto now = game.at(420);
    CampusCard kiosk;
    expect(kiosk.buy(2, now, Stop::Dicos) == Payment::Paid && kiosk.balance == 7810,
           "coffee at the shared kiosk");
    expect(kiosk.deliver(1, now, Stop::Dicos) == Delivery::Accepted &&
               kiosk.deliver(1, now, Stop::Dicos) == Delivery::WrongStop &&
               kiosk.deliver(1, now, Stop::Coffee) == Delivery::Collected,
           "delivery collection is branch-specific");
    expect(card.buy(1, now, Stop::Coffee) == Payment::WrongStore && card.balance == 8800, "physical shop");
    expect(card.buy(1, now, Stop::Dicos) == Payment::Paid && card.balance == 6610, "debit once");
    expect(card.buy(0, now, Stop::Dicos) == Payment::AlreadyBought, "do not spend twice");
    for (int i = 0; i < orderCount; ++i) {
        const auto& order = orders[i];
        expect(card.deliver(i, now, order.seller) == Delivery::Accepted, "accept from anywhere");
        expect(card.deliver((i + 1) % orderCount, now, order.seller) != Delivery::Accepted, "one parcel");
        expect(game.valid(420) && card.courier.goal() == order.seller, "pickup route");
        expect(card.deliver(i, now, order.recipient) == Delivery::WrongStop, "cannot skip pickup");
        expect(card.deliver(i, now, order.seller) == Delivery::Collected &&
                   card.courier.goal() == order.recipient,
               "correct parcel");
        auto resumed = game;
        expect(resumed.valid(420) &&
                   resumed.card.deliver(i, game.at(465), order.recipient) == Delivery::Expired &&
                   !resumed.card.courier.busy() && resumed.card.balance == card.balance,
               "end of window cannot pay");
        const int before = card.balance;
        expect(card.deliver(i, now, order.recipient) == Delivery::Delivered &&
                   card.deliver(i, now, order.recipient) == Delivery::Done &&
                   card.balance - before == order.pay + (i == 0 ? 600 : 0) && game.valid(420),
               "receipt once");
    }
    expect(card.balance == 11110, "exact ledger");
    expect(!game.advance(420, {0, 419}) && game.advance(420, {1, 450}), "new day");
    expect(card.deliver(1, game.at(1395), Stop::None) == Delivery::TooLate, "order ends today");
    expect(card.deliver(1, game.at(450), Stop::None) == Delivery::Accepted && game.advance(450, {1, 495}) &&
               !card.courier.busy(),
           "skip expires delivery");
    expect(card.deliver(0, game.at(496), Stop::None) == Delivery::Accepted && game.advance(496, {2, 420}) &&
               !card.courier.busy(),
           "new day clears orders");
    for (int day = 2; day < termDays; ++day) {
        if (day > 2)
            game.advance(420, {day, 420});
        auto& desk = card.shift;
        const int before = card.balance;
        expect(card.buy(3, game.at(420), Stop::Coffee) == Payment::Paid, "latte");
        const int first = desk.nextBook(day);
        expect(card.sort(first, game.at(420), false) == Shelving::Closed, "not in library");
        expect(card.sort((first + 1) % 4, game.at(420), true) == Shelving::Wrong && desk.errors == 1,
               "incorrect book");
        for (int k = 0; k < 4; ++k) {
            const int book = desk.nextBook(day);
            expect(card.sort(book, game.at(420), true) == (k < 3 ? Shelving::Sorted : Shelving::Finished) &&
                       game.valid(420),
                   "book, saved progress and payment");
            expect(card.sort(book, game.at(420), true) == Shelving::Invalid, "no repeats");
        }
        expect(card.balance == before - 1390 + 1900 + 500 && desk.nextBook(day) == -1, "daily pay");
    }
    CampusCard empty;
    empty.balance = 100;
    expect(empty.buy(3, now, Stop::Coffee) == Payment::Insufficient && empty.balance == 100, "balance floor");
    empty.balance = CampusCard::cap;
    for (int step = 0; step < 3; ++step)
        empty.sort(empty.shift.nextBook(0), now, true);
    expect(empty.sort(empty.shift.nextBook(0), now, true) == Shelving::Full && !empty.shift.complete(),
           "atomic pay");
}

void clubsAndFriends() {
    Semester game;
    auto& social = game.social;
    for (int i = 0; i < friendCount; ++i) {
        auto& f = social.people[i];
        expect(!social.finish(i) && !social.signUp(i) && !social.join(i, Stop::Track), "recruitment venue");
        expect(social.join(i, Stop::Square) && !social.join(i, Stop::Square) && f.extra == 5, "join once");
        expect(social.chat(i, 0, social.message(i, 0).favorite) && !social.chat(i, 0, 1) && f.extra == 11,
               "reply");
        const int item = clubs[i].favorite;
        expect(game.card.buy(item, {0, 450}, menu[item].store) == Payment::Paid &&
                   social.share(i, item / 2, game.card) && !social.share(i, item / 2, game.card) &&
                   f.extra == 23,
               "gift");
        expect(social.signUp(i) && !social.signUp(i) && social.finish(i) && !social.finish(i) &&
                   !social.signUp(i) && f.extra == 38 && f.affinity(80) == 100,
               "one event per person per day");
        expect(game.valid(450), "social state");
    }
    expect(game.advance(450, {1, 462}) && social.people[0].member && social.people[0].attendances == 1 &&
               social.signUp(0) && !social.people[0].shared && social.people[0].reply == -1,
           "daily reset");
}

void corruptProgress() {
    Semester term;
    auto broken = term;
    broken.studies.rows[0].attendance = 1 << 3;
    expect(!broken.valid(600), "future sign-in");
    broken = term;
    broken.studies.rows[0].paper = 101;
    expect(!broken.valid(600), "early answers");
    broken = term;
    broken.card.shift.sorted = 16;
    expect(!broken.valid(600), "bad shift");
    broken = term;
    broken.card.history[0] = {9, -10000, 0, 0};
    expect(!broken.valid(600), "bad receipt");
    broken = term;
    broken.social.people[0].registered = true;
    expect(!broken.valid(600), "activity without membership");
}
} // namespace

int main() {
    campus();
    calendar();
    terms();
    campusCard();
    clubsAndFriends();
    corruptProgress();
    std::cout << tests << " semester checks, " << failures << " failures\n";
    return failures ? 1 : 0;
}
