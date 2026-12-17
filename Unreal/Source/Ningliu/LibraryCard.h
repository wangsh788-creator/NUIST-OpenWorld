#pragma once
#include "CampusSim.h"

// The catalogue lives alongside the classroom controls so it can follow a
// seated player through saves and the reversible F5 sandbox transition.
namespace nl::library {
inline constexpr int floors = 7, books = floors * 2, all = (1 << books) - 1;
enum class Panel {
    Plan,
    Catalog,
    Reader
};

struct Card {
    int title = -1, pages = 0, finished = 0, cursor = 0;
    Panel panel = Panel::Plan;
    bool north = false;

    bool valid() const {
        return title >= -1 && title < books && pages >= 0 && pages <= all && finished >= 0 && finished <= all &&
               !(pages & ~finished) && cursor >= 0 && cursor < books;
    }

    int page() const { return title >= 0 && title < books ? ((pages >> title) & 1) : 0; }

    void open(int id) {
        if (id < 0 || id >= books)
            return;
        cursor = title = id;
        panel = Panel::Reader;
    }

    void moveCursor(int delta) { cursor = ((cursor + delta) % books + books) % books; }

    bool turnPage(int direction) {
        if (panel != Panel::Reader || title < 0 || title >= books || !direction)
            return false;
        if ((direction > 0) == bool(page()))
            return false;
        pages ^= 1 << title;
        if (page())
            finished |= 1 << title;
        return true;
    }
};

enum Zone : int {
    Service,
    WestStacks,
    EastStacks,
    WestDesks,
    EastDesks,
    Quiet,
    Zones
};

inline constexpr double banks[] = {-8.84, -6.08, -3.32, 3.32, 6.08, 8.84, 11.60, 14.36};
inline constexpr double bookY = -8.58, rackDepth = 7.38, rackWidth = 0.72;
inline constexpr V columns[] = {{-3.04, 8.06}, {3.04, 8.06},   {-3.04, 14.77},
                                {3.04, 14.77}, {-3.04, -2.58}, {3.04, -2.58}};
inline constexpr V greens[] = {{-9.91, 15.98}, {14.76, 15.98}, {-9.91, -15.86}, {14.76, -15.86}};
inline constexpr V helpDesk{0.0, 4.23};
inline constexpr V destinations[] = {{0.0, 6.36},   {-3.32, -3.89}, {3.32, -3.89},
                                     {-6.85, 6.43}, {6.56, 6.43},   {0.0, -14.73}};
inline constexpr uint32_t hues[] = {0x19514f, 0x6c3546, 0x25567c, 0x2a5769, 0x553c76, 0x654634, 0x185058};

inline int shelf(V p, int level) {
    if (std::abs(p.z - bookY) > rackDepth * 0.5 + 1.04)
        return -1;
    for (double x : banks) {
        const double dx = std::max(0.0, std::abs(p.x - x) - rackWidth * 0.5);
        const double dy = std::max(0.0, std::abs(p.z - bookY) - rackDepth * 0.5);
        if (dx * dx + dy * dy < 1.11 * 1.11)
            return 2 * level + int(x > 0.0);
    }
    return -1;
}

inline bool atCounter(V p) {
    return std::abs(p.x) < 2.89 && p.z > helpDesk.z + 1.09 && p.z < helpDesk.z + 2.57;
}

inline bool isSeatArea(int zone) {
    return zone >= WestDesks && zone <= Quiet;
}
}
