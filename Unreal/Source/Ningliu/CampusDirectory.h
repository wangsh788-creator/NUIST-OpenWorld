#pragma once
#include "TeachingPlan.h"
#include "CampusLessons.h"

namespace nl::directory {
// These are display slots, not persisted site IDs. In particular 7 is a
// canteen in older saves, and the library isn't a teaching course.
inline constexpr std::array<int, 9> display = {0, 1, 2, 3, 4, 5, librarySite, oufangSite, changwangSite};
inline constexpr int count = int(display.size());

inline constexpr int site(int row) {
    return row >= 0 && row < count ? display[row] : -1;
}

inline constexpr int course(int id) {
    if (id == changwangSite)
        return CampusLessons::chart;
    return id == oufangSite ? CampusLessons::optics : id >= 0 && id < teachingCount ? id : -1;
}

static_assert(librarySite == 6 && interiorCount == 7 && oufangSite == 62 && changwangSite == 63);
static_assert(count <= 10 && course(librarySite) < 0 && course(commonsEnd - 1) < 0);
static_assert(CampusLessons::optics == teachingCount);
}
