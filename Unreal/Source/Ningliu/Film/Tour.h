#pragma once

namespace nl::tour {
// Each section is a separate pass through the packaged game. The three
// gate passes have the same duration and share one slot in the edit.
enum Beat {
    Welcome,
    Profile,
    Train,
    Doors,
    Metro,
    Navigate,
    Unlock,
    Lean,
    Park,
    Lost,
    Rush,
    Over,
    Wait,
    Letter,
    Home,
    Dinner,
    Hall,
    Chalk,
    Course,
    Reader,
    Observe,
    Compare,
    Edition,
    Roommate,
    PoseBook,
    Pack,
    Carry,
    Crawl,
    Portrait,
    Gallery,
    Journal,
    Queue,
    Passenger,
    Street,
    Drive,
    Impact,
    Vault,
    Swim,
    Air,
    Rain,
    Dash,
    Lap,
    Dribble,
    Slalom,
    Penalty,
    Basket,
    Spar,
    Brawl,
    Consequence,
    Escape,
    Loadout,
    Pistol,
    Range,
    Trunk,
    Facade,
    Rocket,
    Armor,
    Fly,
    // Semester update
    FairOpen,
    NewMember,
    ClubLap,
    RedStar,
    Lunch,
    Courier,
    Takeout,
    Handoff,
    CoffeeBar,
    Latte,
    Shelving,
    Corridor,
    SemesterPlan,
    Attend,
    Exam,
    Marks,
    Yearbook
};
struct Cut {
    int reel;
    Beat beat;
    int frames;
    const TCHAR* scene;
    bool clean = false;
};

constexpr Cut list[] = {{1, Welcome, 61, TEXT("title")},
                        {1, Profile, 47, TEXT("student")},
                        {1, Train, 49, TEXT("cabin")},
                        {1, Doors, 57, TEXT("doors")},
                        {1, Metro, 116, TEXT("turnauto")},
                        {1, Navigate, 54, TEXT("maproute")},
                        {1, Unlock, 117, TEXT("scan")},
                        {1, Lean, 61, TEXT("leanstraight"), true},
                        {1, Park, 48, TEXT("parkedbike")},
                        {1, Lost, 56, TEXT("pushside")},
                        {2, Rush, 165, TEXT("challengemenu"), true},
                        {2, Over, 165, TEXT("throwedgegirl"), true},
                        {2, Wait, 165, TEXT("slipwait"), true},
                        {3, Letter, 47, TEXT("issueletter")},
                        {3, Home, 54, TEXT("room219first"), true},
                        {3, Dinner, 56, TEXT("noodlemealsidefirst"), true},
                        {3, Hall, 49, TEXT("md05linkfp"), true},
                        {3, Chalk, 51, TEXT("study3roomslide"), true},
                        {3, Course, 68, TEXT("lesson00")},
                        {3, Reader, 63, TEXT("lib05seatbook")},
                        {3, Observe, 60, TEXT("observewind")},
                        {3, Compare, 42, TEXT("observenotes")},
                        {3, Edition, 50, TEXT("issuecover")},
                        {3, Roommate, 60, TEXT("meet071chat")},
                        {3, PoseBook, 45, TEXT("pose06menu6")},
                        {3, Crawl, 43, TEXT("pose062walk"), true},
                        {3, Pack, 50, TEXT("bag06use")},
                        {3, Carry, 44, TEXT("bag06wear4girl"), true},
                        {3, Portrait, 71, TEXT("group074girl-vee")},
                        {3, Gallery, 47, TEXT("aerial27")},
                        {3, Journal, 51, TEXT("journalall")},
                        {4, Queue, 48, TEXT("line06door")},
                        {4, Passenger, 67, TEXT("line06inside")},
                        {4, Street, 60, TEXT("bus")},
                        {4, Drive, 90, TEXT("wcdrivechase")},
                        {4, Impact, 79, TEXT("impacttree1"), true},
                        {4, Vault, 67, TEXT("vaultclimbgirlstart")},
                        {4, Swim, 64, TEXT("swimside")},
                        {4, Air, 69, TEXT("takeoff")},
                        {4, Rain, 53, TEXT("rain"), true},
                        {5, Dash, 63, TEXT("trackdusk")},
                        {5, Lap, 43, TEXT("tracklap")},
                        {5, Dribble, 60, TEXT("pitchinvite")},
                        {5, Slalom, 58, TEXT("pitchweave")},
                        {5, Penalty, 90, TEXT("trackdusk")},
                        {5, Basket, 114, TEXT("gym")},
                        {5, Spar, 105, TEXT("spar")},
                        {6, Consequence, 56, TEXT("policenote")},
                        {6, Brawl, 84, TEXT("gate")},
                        {6, Escape, 241, TEXT("gate")},
                        {7, Loadout, 44, TEXT("kitmenu")},
                        {7, Pistol, 58, TEXT("gate")},
                        {7, Range, 80, TEXT("gate")},
                        {7, Trunk, 80, TEXT("gate")},
                        {7, Facade, 73, TEXT("gate")},
                        {7, Rocket, 170, TEXT("gate")},
                        {7, Armor, 115, TEXT("gate")},
                        {7, Fly, 167, TEXT("gate")},
                        {8, FairOpen, 60, TEXT("termcampus"), true},
                        {8, NewMember, 90, TEXT("termphone")},
                        {8, ClubLap, 45, TEXT("tracklap"), true},
                        {8, RedStar, 45, TEXT("termmealplace"), true},
                        {8, Lunch, 60, TEXT("termmealplace")},
                        {8, Courier, 60, TEXT("termcard")},
                        {8, Takeout, 45, TEXT("leanstraight"), true},
                        {8, Handoff, 75, TEXT("termpick")},
                        {8, CoffeeBar, 45, TEXT("termcoffeeplace"), true},
                        {8, Latte, 45, TEXT("termdrop")},
                        {8, Shelving, 90, TEXT("termcoffee")},
                        {8, Corridor, 45, TEXT("md05linkfp"), true},
                        {8, SemesterPlan, 75, TEXT("termweek")},
                        {8, Attend, 75, TEXT("termseat")},
                        {8, Exam, 105, TEXT("termpaper")},
                        {8, Marks, 60, TEXT("termgrades")},
                        {8, Yearbook, 60, TEXT("group074vee"), true}};

constexpr int frames(int reel) {
    int total = 0;
    for (const auto& c : list)
        if (c.reel == reel)
            total += c.frames;
    return total;
}

inline const Cut* find(int reel, int n, int& local) {
    local = n;
    for (const auto& c : list)
        if (c.reel == reel) {
            if (local < c.frames)
                return &c;
            local -= c.frames;
        }
    return nullptr;
}
}
