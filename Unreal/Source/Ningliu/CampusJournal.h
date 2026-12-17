#pragma once
#include <array>
#include <cmath>
#include <string_view>

namespace nl {
// Stable wire keys live in cards, never in numeric enum values.
enum class Footprint {
    MetroExit,
    GroupPhoto,
    Shangxian,
    Mingde,
    Wende,
    Nanjie,
    Yifu,
    Binjiang,
    CourtShot,
    CourtBasket,
    WenchangWalk,
    WenchangDrive,
    ValleyWalk,
    Library,
    SharedReturn,
    BikeRecovered,
    Count
};

struct JournalCard {
    const char* key;
    const char* title;
    const char* hint;
    const char* memory;
};

struct JournalEntry {
    int firstMinute = -1; // Local game clock [0,1439]. Older saves may lack a time.
    int visits = 0;

    bool unlocked() const { return visits > 0; }
};

// A value owned by one journey. There is no shared profile, I/O, clock or HUD.
// Pass the story guard explicitly at every event, including the camera callback.
class CampusJournal {
    using F = Footprint;

public:
    static constexpr int count = int(F::Count);
    static constexpr int limit = 999999;

    static constexpr bool valid(int i) { return i >= 0 && i < count; }

    static constexpr const JournalCard& card(int i) { return valid(i) ? cards[i] : blank; }

    static constexpr const JournalCard& card(F id) { return card(int(id)); }

    static constexpr F find(std::string_view key) {
        for (int i = 0; i < count; ++i)
            if (key == cards[i].key)
                return F(i);
        return F::Count;
    }

    const JournalEntry& entry(int i) const { return valid(i) ? entries[i] : empty; }

    const JournalEntry& entry(F id) const { return entry(int(id)); }

    int unlocked() const { return used; }

    F discovered(int index) const { return index >= 0 && index < used ? order[index] : F::Count; }

    // Only first discoveries appear here. Multiple unlocks survive the same tick.
    F nextNotice() { return read < used ? order[read++] : F::Count; }

    int pending() const { return used - read; }

    void dismissNotices() { read = used; }

    void reset() { *this = CampusJournal{}; }

    bool record(F id, double minute, bool story) {
        if (!story || !valid(int(id)) || !clockValid(minute))
            return false;
        auto& e = entries[int(id)];
        if (e.visits == limit)
            return false;
        if (e.visits == 0) {
            e.firstMinute = int(minute);
            order[used++] = id;
        }
        ++e.visits;
        return true;
    }

    // TeachingPlan::site order. Call only on successful sit, never changeSeat.
    bool attend(int site, double minute, bool story) {
        if (site < 0 || site >= 6)
            return false;
        return record(F(int(F::Shangxian) + site), minute, story);
    }

    // Call around one CourtPlay::step. A release and its score can be separate.
    void court(int oldShots, int oldMakes, int shots, int makes, double minute, bool story) {
        if (!story || oldMakes < 0 || oldShots < oldMakes || shots < oldShots || makes < oldMakes ||
            makes > shots)
            return;
        if (shots > oldShots)
            record(F::CourtShot, minute, true);
        if (makes > oldMakes)
            record(F::CourtBasket, minute, true);
    }

    // The optional journal array uses {key,first,visits} in discovery order.
    // Load rows into a new temporary journal. Invalid rows do not affect others.
    template <class Emit> void write(Emit emit) const {
        for (int i = 0; i < used; ++i) {
            const auto id = order[i];
            const auto& e = entry(id);
            emit(card(id).key, e.firstMinute, e.visits);
        }
    }

    bool restore(std::string_view key, double first, double visits) {
        const F id = find(key);
        if (id == F::Count || entry(id).unlocked() || pending() != 0 || !integer(first, -1, 1439) ||
            !integer(visits, 1, limit))
            return false;
        entries[int(id)] = {int(first), int(visits)};
        order[used++] = id;
        read = used;
        return true;
    }

    // Only facts backed by the old journey, without inventing a clock time,
    // treating ordinary photos as group shots or emitting a burst of toasts.
    void seedLegacy(bool metFriends, int journeys) {
        if (journeys > 0)
            restore(card(F::MetroExit).key, -1, journeys);
        if (metFriends)
            restore(card(F::GroupPhoto).key, -1, 1);
    }

    // Call immediately around the outdoor movement tick, with focus() on both
    // sides. This is intentionally independent of Unreal and its build flags.
    // Only actual movement advances the counters. Warps and save restoration
    // cannot complete a passage by joining two disconnected samples.
    template <class Map, class Pose>
    void travel(const Map& city, const Pose& before, const Pose& after, bool driving, double minute,
                bool story) {
        if (!story || !clockValid(minute))
            return;
        const double x = after.p.x, z = after.p.z;
        const double step2 = square(x - before.p.x) + square(z - before.p.z);
        if (!std::isfinite(step2) || !std::isfinite(after.h) || !std::isfinite(before.h) ||
            step2 > (driving ? 100.0 : 9.0) || std::abs(after.h - before.h) > 2.0) {
            interruptTravel();
            return;
        }
        if (tracking && (square(lastX - before.p.x) + square(lastZ - before.p.z) > 0.25 ||
                         std::abs(lastH - before.h) > 0.65 || wasDriving != driving)) {
            // Mounting or dismounting interrupts movement but preserves a
            // genuine visit boundary, including a return trip by bicycle.
            approach = 0;
            below = false;
            valley.walked = 0.0;
            library.walked = 0.0;
        }
        if (step2 <= 1.0e-10)
            return;
        tracking = true;
        lastX = x;
        lastZ = z;
        lastH = after.h;
        wasDriving = driving;
        const double metres = std::sqrt(step2);
        // The two marked walks in the valley join at the fork south of the
        // old gate. The public road north of it runs outside this rectangle.
        const bool onFoot = !driving && std::abs(after.h) < 1.5;
        const bool insideValley =
            x >= -2072.0 && x <= -1780.0 && z >= 446.0 && z <= 540.0 && !city.inCampusAt(after.p, after.h);
        const bool nearValley = x >= -2082.0 && x <= -1770.0 && z >= 436.0 && z <= 550.0;
        visit(valley, F::ValleyWalk, insideValley, nearValley, onFoot, metres, 12.0, minute);
        const double library2 = square(x + 2373.1) + square(z - 465.7);
        visit(library, F::Library, library2 <= square(22.0), library2 <= square(32.0), onFoot, metres, 3.0,
              minute);

        for (const auto& cut : city.cuts) {
            if (!(driving ? cut.bent() : cut.stairs()))
                continue;
            if (square(x - cut.center.x) + square(z - cut.center.z) > square(cut.end() + 20.0))
                continue;
            const auto q = cut.local(after.p);
            const double edge = cut.end(), u = q.x;
            if (std::abs(q.z) > cut.w + 0.45 || std::abs(u) > edge + 10.0)
                continue;
            const int side = u < 0.0 ? -1 : 1;
            // Crossing the road deck above the tunnel cannot satisfy the
            // middle checkpoint, even at the same horizontal coordinates.
            if (std::abs(u) <= edge * 0.25 && after.h < -1.5 && approach != 0)
                below = true;
            if (std::abs(u) >= edge - 0.25) {
                if (below && side == -approach)
                    record(driving ? F::WenchangDrive : F::WenchangWalk, minute, true);
                approach = side;
                below = false;
            }
            return;
        }
        approach = 0;
        below = false;
    }

    void interruptTravel() {
        tracking = false;
        approach = 0;
        below = false;
        valley = {};
        library = {};
    }

private:
    inline static constexpr JournalCard blank = {"", "", "", ""};
    inline static constexpr JournalEntry empty{};
    inline static constexpr std::array<JournalCard, count> cards = {
        {{"s8_exit", "出站那一声", "在 S8 站厅刷码，走过出站闸机。",
          "闸门在身后合上。路上的下一段，得自己走了。"},
         {"roommates", "四个人到齐", "步行到气象楼南广场，和室友完成合影。",
          "雷达球下，终于把群里的三个名字和人对上了。"},
         {"seat_shangxian", "尚贤楼", "进尚贤楼，找个空座坐下。", "在尚贤楼坐下，顺手记住了来的路。"},
         {"seat_mingde", "明德楼", "进明德楼，找个空座坐下。", "沿着走廊挑了一间教室。明德楼，来过了。"},
         {"seat_wende", "文德楼", "进文德楼，找个空座坐下。", "文德楼的座位记下了，下次试试从南侧楼梯走。"},
         {"seat_nanjie", "南阶教室", "走进南阶教室，在阶梯席间入座。",
          "一排排座位往上升，讲台正好落在视线里。"},
         {"seat_yifu", "逸夫楼", "进逸夫楼，找个空座坐下。", "到了逸夫楼，才发现这张校园地图比想象中大。"},
         {"seat_binjiang", "滨江楼", "进滨江楼，找个空座坐下。", "这一路走到滨江楼，终于可以坐下来歇一会儿。"},
         {"court_shot", "第一次出手", "在东苑体育馆主馆按 H 开始练习，投出篮球。",
          "球离开指尖，在篮筐上方画出一道弧线。"},
         {"court_basket", "球进了", "在主馆投中一球。", "篮球穿过球网，落地又弹了起来。"},
         {"wenchang_walk", "一级一级", "步行从文畅人行通道的一头走到另一头。",
          "下完一侧楼梯，头顶是车流。再上二十四级，回到地面。"},
         {"wenchang_drive", "地下的 S 弯", "骑车或开车穿过文畅隧道，驶出另一端。",
          "沿着弯道下坡，转过第二道弯，前面又亮了起来。"},
         {"valley_walk", "气象谷散步", "过中苑老校门和外门，到气象谷楼间步道走一段。",
          "穿过校门，沿着六栋楼之间的路慢慢走。"},
         {"library", "图书馆", "走过馆前广场，或从南门、北门进馆。",
          "图书馆有七层。下次来，找个靠窗的位置慢慢读。"},
         {"shared_return", "把车留给下一位", "骑上共享电动车，停稳后按 F 归还。",
          "刚才还在手里的车把，等下一位同学来接。"},
         {"bike_recovered", "车回来了", "找回被拖走的自有车，骑到标记处停好。",
          "终于把自己的车停回了车位。这次记住位置了。"}}};

    static bool clockValid(double m) { return m >= 0.0 && m < 1440.0; }

    static bool integer(double n, int low, int high) { return n >= low && n <= high && std::floor(n) == n; }

    static double square(double n) { return n * n; }

    struct Visit {
        bool known = false, blocked = false;
        double walked = 0.0;
    };

    void visit(Visit& v, F id, bool inside, bool nearSite, bool onFoot, double step, double threshold,
               double minute) {
        if (!v.known) {
            v.known = true;
            v.blocked = nearSite && entry(id).unlocked();
        }
        if (!nearSite) {
            v.blocked = false;
            v.walked = 0.0;
            return;
        }
        if (!onFoot) {
            v.walked = 0.0;
            return;
        }
        if (!inside || v.blocked)
            return;
        v.walked += step;
        if (v.walked >= threshold) {
            record(id, minute, true);
            v.blocked = true;
        }
    }

    std::array<JournalEntry, count> entries{};
    std::array<F, count> order{};
    int used = 0, read = 0;
    Visit valley, library;
    bool tracking = false, wasDriving = false, below = false;
    int approach = 0;
    double lastX = 0.0, lastZ = 0.0, lastH = 0.0;
};
}
