#pragma once
#include "Semester.h"

namespace nl::desk {
enum class Page {
    Week,
    Card,
    Work,
    Friends,
    Results
};

// Clicks include the visible exam question number. A delayed double-click
// on the old page cannot submit an answer to the next question.
enum Command : int {
    Open = 1800,
    Close,
    Week,
    Wallet,
    Jobs,
    Social,
    Transcript,
    FirstCourse = 1810,
    Enrol = 1820,
    Route,
    Wait,
    Attend,
    Tomorrow,
    Finals,
    Renew,
    Confirm,
    Back,
    FirstAnswer = 1830,
    FirstItem = 1840,
    Dicos = FirstItem + term::menuSize,
    Coffee,
    FirstOrder = 1850,
    ShowOrder = 1853,
    CancelOrder,
    Library,
    FirstBook = 1860,
    FirstFriend = 1870,
    ReplyOne = 1873,
    ReplyTwo,
    ShareMeal,
    ShareDrink,
    JoinClub,
    Register,
    Fair,
    Activity,
    ReadLetter,
    Review,
    Last
};
static_assert(term::count <= Enrol - FirstCourse && term::menuSize == 4 && term::friendCount == 3 &&
              term::orderCount == ShowOrder - FirstOrder);

struct View {
    Page page = Page::Week;
    int course = 0;
    int roommate = 0;
    int pending = 0;
    term::Moment target{};
    int paper = -1;
    bool letter = false;
    bool fromPhone = false;

    void select(Page next) {
        page = next;
        pending = 0;
        paper = -1;
        letter = false;
    }
};
} // namespace nl::desk
