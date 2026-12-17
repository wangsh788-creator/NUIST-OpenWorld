#pragma once
#include "CampusContactData.h"
#include <array>
#include <cmath>
#include <string_view>

namespace nl {

enum class ContactStage {
    Idle,
    Invited,
    Doing,
    Return
};
enum class ContactTopic {
    Chat,
    Sky,
    Time,
    Class,
    Plan
};
enum class ContactEvent {
    None,
    Accepted,
    Cancelled,
    Started,
    Recorded,
    Scored,
    Delivered,
    Repeated,
    Busy,
    ConfirmLoss,
    TooFar,
    OnFoot,
    FacePlaza,
    NeedShot,
    NeedClass,
    NeedBook
};

struct ContactContext {
    double minute = 992.0, weather = 0.0;
    bool groupPhoto = false, late = false;
    int lessons = 0;
    bool onFoot = true; // Only gates on-site N. Other events come from their real game systems.
};

struct ContactSpot {
    double x = 0.0, z = 0.0, h = 0.0, yaw = 0.0;
};

struct ContactTarget {
    ContactSpot point;
    const char* label = "";
    const char* hint = "";
    bool valid = false, waypoint = false;
};

struct ContactStamp {
    int minute = -1, sky = -1, detail = -1;

    bool empty() const { return minute == -1 && sky == -1 && detail == -1; }

    const char* skyName() const { return sky >= 0 && sky < 5 ? contact_data::skies[sky] : ""; }
};

struct ContactGift {
    int visits = 0;
    ContactStamp first;

    bool unlocked() const { return visits > 0; }
};

struct ContactEntry {
    ContactStage stage = ContactStage::Idle;
    int branch = -1, last = -1;
    ContactStamp pending;
    std::array<ContactGift, 2> gifts{};

    bool active() const { return stage != ContactStage::Idle; }

    int unlocked() const { return int(gifts[0].unlocked()) + int(gifts[1].unlocked()); }

    int affinity() const {
        const int total = gifts[0].visits + gifts[1].visits, unique = unlocked();
        return unique * 40 + (total - unique > 4 ? 4 : total - unique) * 5;
    }

    const char* level() const {
        return affinity() == 100 ? "默契搭档" : unlocked() == 2 ? "老搭档" : unlocked() ? "熟面孔" : "新室友";
    }
};

// A small value owned by one journey. The caller may keep a second, transient
// value for free roam. Neither instance knows about save slots or story pins.
class CampusContacts {
    using Stage = ContactStage;
    using Event = ContactEvent;

public:
    static constexpr int count = 3, branches = 2, limit = 999999, width = 16;
    static constexpr int books = int(sizeof(contact_data::bookNotes) / sizeof(contact_data::bookNotes[0]));
    using Row = std::array<int, width>;

    static constexpr bool valid(int id) { return id >= 0 && id < count; }

    static constexpr bool valid(int id, int branch) { return valid(id) && branch >= 0 && branch < branches; }

    static constexpr const ContactProfile& profile(int id) { return contact_data::people[valid(id) ? id : 0]; }

    static constexpr const ContactPlan& plan(int id, int branch) {
        return valid(id, branch) ? contact_data::plans[id][branch] : contact_data::plans[0][0];
    }

    static constexpr int find(std::string_view key) {
        for (int i = 0; i < count; ++i)
            if (key == profile(i).key)
                return i;
        return -1;
    }

    const ContactEntry& entry(int id) const { return valid(id) ? rows[id] : blank; }

    void reset() { *this = CampusContacts{}; }

    int unlocked() const {
        int n = 0;
        for (const auto& row : rows)
            n += row.unlocked();
        return n;
    }

    int active() const {
        int n = 0;
        for (const auto& row : rows)
            if (row.active())
                ++n;
        return n;
    }

    int tracked() const { return tracking; }

    bool track(int id) {
        if (id != -1 && !entry(id).active())
            return false;
        tracking = id;
        return true;
    }

    const char* letter(int id) const { return entry(id).unlocked() == branches ? profile(id).letter : ""; }

    const char* finale() const {
        return unlocked() == count * branches
                   ? "寝室留言板 · 书签夹着票根，票根背面是天空。下次去哪儿，留给你写。"
                   : "";
    }

    static bool changed(Event e) {
        return e == Event::Accepted || e == Event::Cancelled || e == Event::Started || e == Event::Recorded ||
               e == Event::Scored || e == Event::Delivered || e == Event::Repeated;
    }

    static int sky(const ContactContext& c) {
        return c.weather > 0.61                        ? 2
               : c.weather > 0.22                      ? 1
               : c.minute > 1123.0 || c.minute < 355.0 ? 4
               : c.minute > 1050.0                     ? 3
                                                       : 0;
    }

    const char* reply(int id, const ContactContext& c, ContactTopic topic = ContactTopic::Chat) const {
        if (!valid(id))
            return "";
        const auto& f = profile(id);
        const auto& e = entry(id);
        switch (topic) {
            case ContactTopic::Sky:
                return f.weather[sky(c)];
            case ContactTopic::Time:
                return f.time[c.minute > 1123.0 || c.minute < 355.0 ? 0
                              : c.minute < 720.0                    ? 1
                              : c.minute <= 1050.0                  ? 2
                                                                    : 3];
            case ContactTopic::Class:
                return f.lesson[c.lessons <= 0 ? 0 : c.lessons >= 6 ? 2 : 1];
            case ContactTopic::Plan:
                if (!e.active())
                    return e.unlocked() ? f.again : f.greeting;
                if (e.stage == Stage::Invited)
                    return plan(id, e.branch).yes;
                if (e.stage == Stage::Doing)
                    return plan(id, e.branch).start;
                if (id == 1 && e.branch == 0 && e.pending.detail == 1)
                    return "进了！刚才那球我看见了。收球后回西看台。";
                if ((id == 0 && e.branch == 0) || id == 2)
                    return detail(id, e.branch, e.pending);
                return plan(id, e.branch).proof;
            case ContactTopic::Chat:
                return c.groupPhoto ? f.afterPhoto : c.late ? f.late : f.greeting;
        }
        return "";
    }

    // Keep the first snapshot forever. On return use pending for the current trip.
    static const char* detail(int id, int branch, ContactStamp stamp) {
        if (!valid(id, branch) || stamp.sky < 0 || stamp.sky >= 5)
            return "";
        if (id == 0 && branch == 0)
            return stamp.detail >= 0 && stamp.detail < books ? contact_data::bookNotes[stamp.detail] : "";
        if (id == 1 && branch == 0)
            return stamp.detail == 1 ? "命中 · 看台上的掌声" : "出手 · 看台上的掌声";
        if (id == 2 && branch == 0)
            return contact_data::captions[stamp.sky];
        if (id == 2 && branch == 1)
            return stamp.detail >= 0 && stamp.detail < 6 ? contact_data::notes[stamp.detail] : "";
        return plan(id, branch).memory;
    }

    // Metres, radians. Matches nl::Pose and Roommates[] order in CampusView.
    static constexpr ContactSpot home(int id) {
        return valid(id) ? ContactSpot{-1528.41 + id * 1.045, 253.49 - 0.178 * id, 0.075, 0.0} : ContactSpot{};
    }

    static constexpr ContactSpot meeting(int id) {
        return id == 0   ? ContactSpot{-2384.334795, 399.850564, 0.683, -0.121352743}
               : id == 1 ? ContactSpot{-1357.3511298423, 5.9235321972, 5.815, 1.4219197416}
                         : home(id);
    }

    static constexpr ContactSpot objective(int id, int branch) {
        if (!valid(id, branch))
            return {};
        if (id == 0)
            return branch == 0 ? meeting(id) : ContactSpot{-2514.7084, 644.74058, 0.055, 0.0};
        // Keep the actual shot inside the 7.5 m sideline, even at the edge of the 3 m trigger.
        if (id == 1)
            return branch == 0 ? ContactSpot{-1334.8527827218, 2.5490875249, 0.062, 0.0}
                               : ContactSpot{-1303.9484597541, -2.0861386732, 5.815, -1.7196729120};
        return branch == 0 ? ContactSpot{-1526.08, 266.16, 0.055, -0.01842}
                           : ContactSpot{-1663.0746, 311.5271, 4.26, 0.0};
    }

    ContactSpot actor(int id, bool groupPhoto = false) const {
        return groupPhoto || !entry(id).active() ? home(id) : meeting(id);
    }

    ContactTarget target(int id) const {
        const auto& e = entry(id);
        if (!e.active())
            return {};
        if (e.stage == Stage::Doing) {
            const auto& t = plan(id, e.branch);
            return {objective(id, e.branch), t.place, t.instruction, true, false};
        }
        return {meeting(id), profile(id).meeting,
                e.stage == Stage::Invited ? "步行靠近室友，按 N 碰面。" : "回到室友身边，按 N 交给对方。", true,
                false};
    }

    // A single campus path to an upper stand may end on the floor underneath.
    // Lead to the right end of the transverse aisle, then up that same aisle.
    ContactTarget guide(int id, ContactSpot player) const {
        const auto t = target(id);
        if (!t.valid || id != 1 || t.point.h < 5.0 || !finite(player))
            return t;
        const bool east = t.point.x > -1331.74;
        const auto edge = court(east);
        const double dx = player.x - edge.x, dz = player.z - edge.z;
        const double along = (dx * 0.9889383350 - dz * 0.1483272383) * (east ? 1.0 : -1.0);
        const double cross = dx * 0.1483272383 + dz * 0.9889383350;
        if (close(player, t.point, 3.0) || close(player, edge, 2.0) ||
            (along >= -2.0 && along <= 20.5 && std::abs(cross) < 2.25))
            return t;
        return {edge, east ? "主球场东侧通道" : "主球场西侧通道",
                east ? "先到球场东侧，沿通道上东看台。" : "先到球场西侧，沿通道上西看台。", true, true};
    }

    // Nearby N never consumes F (story photo, vehicle) or H (basketball).
    int nearby(ContactSpot player) const {
        for (int id = 0; id < count; ++id)
            if (atTarget(id, player))
                return id;
        return -1;
    }

    Event invite(int id, int branch, const ContactContext&) {
        if (!valid(id, branch))
            return Event::None;
        auto& e = rows[id];
        if (e.active())
            return Event::Busy;
        e.branch = branch;
        e.stage = Stage::Invited;
        if (tracking < 0)
            tracking = id;
        return Event::Accepted;
    }

    Event cancel(int id, bool discardProof = false) {
        if (!entry(id).active())
            return Event::None;
        if (entry(id).stage == Stage::Return && !discardProof)
            return Event::ConfirmLoss;
        end(id);
        return Event::Cancelled;
    }

    Event interact(int id, ContactSpot player, const ContactContext& c) {
        if (!entry(id).active() || !good(c))
            return Event::None;
        if (!c.onFoot)
            return Event::OnFoot;
        if (!atTarget(id, player))
            return Event::TooFar;
        auto& e = rows[id];
        if (e.stage == Stage::Invited) {
            e.stage = Stage::Doing;
            return Event::Started;
        }
        if (e.stage == Stage::Return) {
            auto& gift = e.gifts[e.branch];
            const bool first = !gift.unlocked();
            if (first)
                gift.first = e.pending;
            if (gift.visits < limit)
                ++gift.visits;
            e.last = e.branch;
            end(id);
            return first ? Event::Delivered : Event::Repeated;
        }
        if (id == 0 && e.branch == 0)
            return Event::NeedBook;
        if (id == 1 && e.branch == 0)
            return Event::NeedShot;
        if (id == 2 && e.branch == 1)
            return Event::NeedClass;
        if (id == 2 && e.branch == 0) {
            const auto focus = meeting(id);
            const double bearing = std::atan2(focus.x - player.x, player.z - focus.z);
            if (std::cos(player.yaw - bearing) < 0.5)
                return Event::FacePlaza;
        }
        return record(id, c, 0);
    }

    // One release starts a receipt. A later make can stamp it once. A make on
    // its own cannot start a task (e.g. a ball already in flight on arrival).
    Event shot(bool made, const ContactContext& c) {
        auto& e = rows[1];
        if (!good(c) || e.branch != 0)
            return Event::None;
        if (!made && e.stage == Stage::Doing)
            return record(1, c, 0);
        if (made && e.stage == Stage::Return && e.pending.detail == 0) {
            e.pending.detail = 1;
            return Event::Scored;
        }
        return Event::None;
    }

    Event courtStep(int oldAttempts, int oldMakes, int attempts, int makes, const ContactContext& c) {
        if (oldMakes < 0 || oldAttempts < oldMakes || makes < oldMakes || attempts < oldAttempts ||
            attempts < makes)
            return Event::None;
        Event result = attempts > oldAttempts ? shot(false, c) : Event::None;
        if (makes > oldMakes && shot(true, c) == Event::Scored)
            result = Event::Scored;
        return result;
    }

    Event study(int site, const ContactContext& c) {
        if (!good(c) || site < 0 || site >= 6 || rows[2].stage != Stage::Doing || rows[2].branch != 1)
            return Event::None;
        return record(2, c, site);
    }

    Event read(int title, const ContactContext& c) {
        if (!good(c) || title < 0 || title >= books || rows[0].stage != Stage::Doing || rows[0].branch != 0)
            return Event::None;
        return record(0, c, title);
    }

    // Optional save extension. Emit one stable key per used roommate.
    // [schema,stage,branch,last,pending{minute,sky,detail},tracked,
    //  gift0{visits,minute,sky,detail},gift1{visits,minute,sky,detail}]
    template <class Emit> void write(Emit emit) const {
        for (int id = 0; id < count; ++id) {
            const auto& e = rows[id];
            if (!e.active() && !e.unlocked())
                continue;
            Row r{1,
                  int(e.stage),
                  e.branch,
                  e.last,
                  e.pending.minute,
                  e.pending.sky,
                  e.pending.detail,
                  int(tracking == id)};
            for (int b = 0; b < branches; ++b) {
                const auto& g = e.gifts[b];
                const int j = 8 + 4 * b;
                r[j] = g.visits;
                r[j + 1] = g.first.minute;
                r[j + 2] = g.first.sky;
                r[j + 3] = g.first.detail;
            }
            emit(profile(id).key, r);
        }
    }

    // Decode into a fresh bank before committing a validated journey. Unknown
    // keys, duplicate rows, invalid stage combinations and NaNs are inert.
    template <class Number> bool restore(std::string_view key, const Number* values, int length) {
        const int id = find(key);
        if (!valid(id) || !values || length != width || rows[id].active() || rows[id].unlocked())
            return false;
        Row r{};
        for (int i = 0; i < width; ++i) {
            const double n = double(values[i]);
            if (!(n >= -1.0 && n <= limit && std::floor(n) == n))
                return false;
            r[i] = int(n);
        }
        if (r[0] != 1 || r[1] < 0 || r[1] > 3 || r[7] < 0 || r[7] > 1)
            return false;
        ContactEntry e;
        e.stage = Stage(r[1]);
        e.branch = r[2];
        e.last = r[3];
        e.pending = {r[4], r[5], r[6]};
        if (e.active() ? !valid(id, e.branch) : e.branch != -1)
            return false;
        if (e.stage == Stage::Return ? !stampOK(id, e.branch, e.pending) : !e.pending.empty())
            return false;
        if (r[7] && (!e.active() || tracking >= 0))
            return false;
        for (int b = 0; b < branches; ++b) {
            auto& g = e.gifts[b];
            const int j = 8 + 4 * b;
            g.visits = r[j];
            g.first = {r[j + 1], r[j + 2], r[j + 3]};
            if (g.visits < 0 || (g.unlocked() ? !stampOK(id, b, g.first) : !g.first.empty()))
                return false;
        }
        if (!e.active() && !e.unlocked())
            return false;
        if (e.unlocked() ? (!valid(id, e.last) || !e.gifts[e.last].unlocked()) : e.last != -1)
            return false;
        rows[id] = e;
        if (r[7])
            tracking = id;
        return true;
    }

private:
    static bool finite(ContactSpot p) {
        return std::isfinite(p.x) && std::isfinite(p.z) && std::isfinite(p.h) && std::isfinite(p.yaw);
    }

    static bool close(ContactSpot a, ContactSpot b, double radius) {
        const double dx = a.x - b.x, dz = a.z - b.z;
        return finite(a) && dx * dx + dz * dz <= radius * radius && std::abs(a.h - b.h) <= 1.15;
    }

    bool atTarget(int id, ContactSpot player) const {
        const auto t = target(id);
        if (!t.valid)
            return false;
        const bool field = id == 0 && entry(id).stage == Stage::Doing && entry(id).branch == 1;
        return close(player, t.point, field ? 6.0 : 3.0);
    }

    static constexpr ContactSpot court(bool east) {
        return east ? ContactSpot{-1322.7382881185, 0.7320788553, 0.062, 0.0}
                    : ContactSpot{-1338.5613014779, 3.1053146687, 0.062, 0.0};
    }

    static bool good(const ContactContext& c) {
        return c.minute >= 0.0 && c.minute < 1440.0 && std::isfinite(c.weather);
    }

    static bool stampOK(int id, int branch, ContactStamp s) {
        return s.minute >= 0 && s.minute < 1440 && s.sky >= 0 && s.sky < 5 && s.detail >= 0 &&
               s.detail <= (id == 0 && branch == 0   ? books - 1
                            : id == 1 && branch == 0 ? 1
                            : id == 2 && branch == 1 ? 5
                                                     : 0);
    }

    Event record(int id, const ContactContext& c, int detailValue) {
        auto& e = rows[id];
        e.pending = {int(c.minute), sky(c), detailValue};
        e.stage = Stage::Return;
        return Event::Recorded;
    }

    void end(int id) {
        auto& e = rows[id];
        e.stage = Stage::Idle;
        e.branch = -1;
        e.pending = {};
        if (tracking == id)
            tracking = -1;
    }

    inline static constexpr ContactEntry blank{};
    std::array<ContactEntry, count> rows{};
    int tracking = -1;
};

} // namespace nl
