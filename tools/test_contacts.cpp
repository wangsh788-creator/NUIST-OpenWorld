// Offline, deterministic. No UE headers, player data or I/O except stdout.
#include "ContactSession.h"
#include <cstdio>
#include <cstring>
#include <limits>
#include <set>
#include <string>
#include <vector>

namespace {
using Bank = nl::CampusContacts;
using Ctx = nl::ContactContext;
using Stage = nl::ContactStage;
using Event = nl::ContactEvent;
using Topic = nl::ContactTopic;
using Spot = nl::ContactSpot;
using Image = std::vector<std::pair<std::string, Bank::Row>>;
int tests = 0, failed = 0;

void expect(bool condition, const char* expression, int line) {
    ++tests;
    if (!condition && ++failed <= 30)
        std::fprintf(stderr, "line %d: %s\n", line, expression);
}

#define REQUIRE(x) expect((x), #x, __LINE__)

bool text(const char* s) {
    return s && *s;
}

Image encode(const Bank& b) {
    Image image;
    b.write([&](const char* key, const Bank::Row& row) { image.emplace_back(key, row); });
    return image;
}

Bank roundtrip(const Bank& b) {
    const auto image = encode(b);
    Bank decoded;
    for (auto p = image.rbegin(); p != image.rend(); ++p) {
        const auto& key = p->first;
        const auto& row = p->second;
        std::array<double, Bank::width> v{};
        for (int i = 0; i < Bank::width; ++i)
            v[i] = row[i];
        REQUIRE(decoded.restore(key, v.data(), int(v.size())));
        REQUIRE(!decoded.restore(key, row.data(), int(row.size())));
    }
    REQUIRE(image == encode(decoded));
    REQUIRE(b.tracked() == decoded.tracked());
    REQUIRE(b.active() == decoded.active());
    REQUIRE(b.unlocked() == decoded.unlocked());
    return decoded;
}

void contents() {
    Bank b;
    REQUIRE(Bank::count == 3 && Bank::branches == 2 && Bank::books == 14);
    REQUIRE(b.tracked() == -1 && b.active() == 0 && b.unlocked() == 0);
    REQUIRE(encode(b).empty() && !text(b.finale()));
    REQUIRE(Bank::find("") == -1 && Bank::find("unknown") == -1);
    std::set<std::string> gifts, plans, names, bookNotes;
    for (int id = 0; id < Bank::count; ++id) {
        const auto& p = Bank::profile(id);
        REQUIRE(Bank::find(p.key) == id && names.insert(p.name).second);
        REQUIRE(text(p.signature) && text(p.meeting) && text(p.greeting) && text(p.letter));
        for (const auto* line : p.weather)
            REQUIRE(text(line));
        for (const auto* line : p.lesson)
            REQUIRE(text(line));
        for (const auto* line : p.time)
            REQUIRE(text(line));
        for (int j = 0; j < Bank::branches; ++j) {
            const auto& t = b.plan(id, j);
            REQUIRE(plans.insert(t.title).second && gifts.insert(t.gift).second);
            REQUIRE(text(t.ask) && text(t.yes) && text(t.start) && text(t.place) && text(t.instruction));
            REQUIRE(text(t.proof) && text(t.thanks) && text(t.memory) && text(t.repeat));
        }
        Ctx c;
        REQUIRE(b.reply(id, c) == p.greeting);
        c.late = true;
        REQUIRE(b.reply(id, c) == p.late);
        c.groupPhoto = true;
        REQUIRE(b.reply(id, c) == p.afterPhoto);
        for (int i = 0; i <= 6; ++i) {
            c.lessons = i;
            REQUIRE(b.reply(id, c, Topic::Class) == p.lesson[i == 0 ? 0 : i == 6 ? 2 : 1]);
        }
        for (double t : {0., 354.99, 355., 719.99, 720., 1050., 1050.01, 1123., 1123.01, 1439.99}) {
            c.minute = t;
            REQUIRE(b.reply(id, c, Topic::Time) == p.time[t < 355. || t > 1123. ? 0
                                                          : t < 720.            ? 1
                                                          : t <= 1050.          ? 2
                                                                                : 3]);
            for (double weather : {0., .22, .220001, .61, .610001, 1.}) {
                c.weather = weather;
                const int expected = weather > .61           ? 2
                                     : weather > .22         ? 1
                                     : t < 355. || t > 1123. ? 4
                                     : t > 1050.             ? 3
                                                             : 0;
                REQUIRE(Bank::sky(c) == expected);
                REQUIRE(b.reply(id, c, Topic::Sky) == p.weather[expected]);
            }
        }
    }
    for (int i = 0; i < Bank::books; ++i) {
        const auto* note = Bank::detail(0, 0, {0, 0, i});
        REQUIRE(text(note) && bookNotes.insert(note).second);
    }
    REQUIRE(!text(Bank::detail(0, 0, {0, 0, 14})));
    REQUIRE(!text(Bank::detail(2, 1, {0, 0, 6})));
    REQUIRE(encode(b).empty());
}

Event proof(Bank& b, int id, int branch, const Ctx& c, int detail) {
    if (id == 0 && branch == 0)
        return b.read(detail, c);
    if (id == 1 && branch == 0) {
        const auto result = b.shot(false, c);
        if (detail)
            REQUIRE(b.shot(true, c) == Event::Scored);
        return result;
    }
    if (id == 2 && branch == 1)
        return b.study(detail, c);
    return b.interact(id, Bank::objective(id, branch), c);
}

void complete(Bank& b, int id, int branch, int detail, const Ctx& c) {
    const auto previous = b.entry(id).gifts[branch];
    const auto& p = Bank::plan(id, branch);
    REQUIRE(b.invite(id, branch, c) == Event::Accepted);
    REQUIRE(b.entry(id).branch == branch && b.entry(id).stage == Stage::Invited);
    REQUIRE(b.reply(id, c, Topic::Plan) == p.yes);
    REQUIRE(b.target(id).valid && b.nearby(Bank::meeting(id)) == id);
    REQUIRE(b.actor(id).x == Bank::meeting(id).x && b.actor(id, true).x == Bank::home(id).x);
    REQUIRE(b.invite(id, 1 - branch, c) == Event::Busy);
    b = roundtrip(b);
    const auto where = Bank::meeting(id);
    Spot wrong = where;
    wrong.h -= 1.16;
    REQUIRE(b.interact(id, wrong, c) == Event::TooFar && b.nearby(wrong) == -1);
    Ctx riding = c;
    riding.onFoot = false;
    REQUIRE(b.interact(id, where, riding) == Event::OnFoot);
    REQUIRE(b.interact(id, where, c) == Event::Started);
    REQUIRE(b.entry(id).stage == Stage::Doing && b.reply(id, c, Topic::Plan) == p.start);
    REQUIRE(b.target(id).point.x == Bank::objective(id, branch).x);
    b = roundtrip(b);
    const auto at = b.target(id).point;
    REQUIRE(b.nearby(at) == id);
    if (id == 0 && branch == 0)
        REQUIRE(b.interact(id, at, c) == Event::NeedBook);
    if (id == 1 && branch == 0)
        REQUIRE(b.interact(id, at, c) == Event::NeedShot);
    if (id == 2 && branch == 1)
        REQUIRE(b.interact(id, at, c) == Event::NeedClass);
    if (id == 2 && branch == 0) {
        auto reverse = at;
        reverse.yaw += 3.14159;
        REQUIRE(b.interact(id, reverse, c) == Event::FacePlaza);
    }
    REQUIRE(proof(b, id, branch, c, detail) == Event::Recorded);
    REQUIRE(b.entry(id).stage == Stage::Return && b.entry(id).pending.detail == detail);
    REQUIRE(b.entry(id).pending.minute == int(c.minute) && b.entry(id).pending.sky == Bank::sky(c));
    REQUIRE(b.entry(id).gifts[branch].visits == previous.visits);
    REQUIRE(text(b.reply(id, c, Topic::Plan)));
    REQUIRE(text(Bank::detail(id, branch, b.entry(id).pending)));
    const auto before = encode(b);
    REQUIRE(b.cancel(id) == Event::ConfirmLoss);
    REQUIRE(encode(b) == before);
    b = roundtrip(b);
    Ctx later = c;
    later.minute = 0.;
    later.weather = .89;
    REQUIRE(b.interact(id, where, later) == (previous.unlocked() ? Event::Repeated : Event::Delivered));
    REQUIRE(b.entry(id).last == branch && b.entry(id).stage == Stage::Idle);
    REQUIRE(!b.target(id).valid && b.entry(id).pending.empty());
    REQUIRE(b.actor(id).x == Bank::home(id).x);
    REQUIRE(b.interact(id, where, c) == Event::None);
    const auto& g = b.entry(id).gifts[branch];
    REQUIRE(g.visits == (previous.visits == Bank::limit ? Bank::limit : previous.visits + 1));
    REQUIRE(g.first.minute == (previous.unlocked() ? previous.first.minute : int(c.minute)));
    REQUIRE(g.first.sky == (previous.unlocked() ? previous.first.sky : Bank::sky(c)));
    REQUIRE(g.first.detail == (previous.unlocked() ? previous.first.detail : detail));
    b = roundtrip(b);
}

void journeys() {
    Bank story;
    Ctx c;
    for (int id = 0; id < 3; ++id) {
        const int first = id == 0 ? 13 : id == 1 ? 1 : 0;
        complete(story, id, 0, first, c);
        REQUIRE(story.entry(id).affinity() == 40 && !text(story.letter(id)));
        REQUIRE(!text(story.finale()));
        c.minute = 1439.98;
        c.weather = .27;
        complete(story, id, 1, id == 2 ? 5 : 0, c);
        REQUIRE(story.entry(id).affinity() == 80 && text(story.letter(id)));
        REQUIRE(story.unlocked() == 2 * (id + 1));
        REQUIRE(text(story.finale()) == (id == 2));
        c.minute = 1080.98;
        c.weather = .03;
        for (int j = 0; j < 6; ++j) {
            complete(story, id, j % 2, 0, c);
            REQUIRE(story.entry(id).affinity() == (j >= 3 ? 100 : 85 + j * 5));
        }
    }
    REQUIRE(story.unlocked() == 6 && story.active() == 0);
    const auto beforeRoam = encode(story);
    Bank roam = story;
    roam.reset();
    REQUIRE(encode(roam).empty() && roam.tracked() == -1);
    complete(roam, 1, 0, 0, c);
    REQUIRE(encode(story) == beforeRoam);
    for (int i = 0; i < Bank::books; ++i) {
        Bank fresh;
        complete(fresh, 0, 0, i, c);
    }
    for (int site = 0; site < 6; ++site) {
        Bank fresh;
        complete(fresh, 2, 1, site, c);
    }
}

void concurrent() {
    Bank b;
    Ctx c;
    REQUIRE(!b.track(0) && b.track(-1));
    for (int i = 0; i < 3; ++i)
        REQUIRE(b.invite(i, i == 2 ? 1 : 0, c) == Event::Accepted);
    REQUIRE(b.active() == 3 && b.tracked() == 0 && b.track(1) && b.tracked() == 1);
    REQUIRE(b.courtStep(0, 0, 1, 1, c) == Event::None);
    REQUIRE(b.study(3, c) == Event::None && b.read(3, c) == Event::None);
    b = roundtrip(b);
    for (int i = 0; i < 3; ++i)
        REQUIRE(b.interact(i, Bank::meeting(i), c) == Event::Started);
    REQUIRE(b.shot(true, c) == Event::None);
    REQUIRE(b.courtStep(1, 0, 0, 0, c) == Event::None);
    REQUIRE(b.courtStep(0, 0, 0, 1, c) == Event::None);
    REQUIRE(b.courtStep(2, 0, 2, 0, c) == Event::None);
    REQUIRE(b.courtStep(2, 0, 3, 0, c) == Event::Recorded);
    REQUIRE(b.courtStep(3, 0, 3, 1, c) == Event::Scored);
    REQUIRE(b.courtStep(3, 1, 4, 2, c) == Event::None);
    REQUIRE(b.entry(1).pending.detail == 1);
    REQUIRE(b.read(-1, c) == Event::None && b.read(14, c) == Event::None);
    REQUIRE(b.study(-1, c) == Event::None && b.study(6, c) == Event::None);
    REQUIRE(b.read(5, c) == Event::Recorded && b.study(4, c) == Event::Recorded);
    REQUIRE(b.read(6, c) == Event::None && b.study(5, c) == Event::None);
    REQUIRE(b.entry(0).pending.detail == 5 && b.entry(2).pending.detail == 4);
    b = roundtrip(b);
    REQUIRE(b.cancel(2, true) == Event::Cancelled && b.tracked() == 1);
    REQUIRE(b.entry(2).affinity() == 0 && b.active() == 2);
    REQUIRE(b.interact(0, Bank::meeting(0), c) == Event::Delivered && b.tracked() == 1);
    REQUIRE(b.interact(1, Bank::meeting(1), c) == Event::Delivered && b.tracked() == -1);
    REQUIRE(b.unlocked() == 2 && b.active() == 0);
    REQUIRE(b.invite(1, 0, c) == Event::Accepted && b.cancel(1) == Event::Cancelled);
    REQUIRE(b.entry(1).affinity() == 40);
    REQUIRE(b.invite(1, 0, c) == Event::Accepted && b.track(-1));
    REQUIRE(b.interact(1, Bank::meeting(1), c) == Event::Started);
    b = roundtrip(b);
    REQUIRE(b.tracked() == -1);
    REQUIRE(b.courtStep(0, 0, 1, 1, c) == Event::Scored);
    REQUIRE(b.entry(1).pending.detail == 1);
    REQUIRE(b.cancel(1, true) == Event::Cancelled && b.entry(1).affinity() == 40);
    REQUIRE(b.invite(1, 1, c) == Event::Accepted && b.interact(1, Bank::meeting(1), c) == Event::Started);
    REQUIRE(b.cancel(1) == Event::Cancelled);
    REQUIRE(b.entry(1).last == 0 && b.entry(1).gifts[0].visits == 1);
}

void phone() {
    using Act = nl::ContactAction;
    using View = nl::ContactView;
    Bank b;
    Ctx c;
    nl::ContactSession ui;
    auto click = [&](int code) {
        return ui.act(code, b, c);
    };
    REQUIRE(click(800) == Act::Update && ui.id() == 0);
    REQUIRE(click(822) == Act::Update && ui.id() == 2);
    REQUIRE(click(823) == Act::Update && ui.id() == 0);
    REQUIRE(click(824) == Act::Update && ui.view() == View::Letter);
    REQUIRE(click(825) == Act::Update && ui.view() == View::Chat);
    REQUIRE(click(820) == Act::Close);
    for (int i = 0; i < 3; ++i) {
        REQUIRE(click(801 + i) == Act::Update && ui.id() == i);
        for (int j = 0; j < 4; ++j)
            REQUIRE(click(807 + j) == Act::Update && ui.topicCode() == 807 + j);
        for (int code : {811, 814, 815, 816, 817, 818, 819, 799, 899})
            REQUIRE(click(code) == Act::Ignored);
        REQUIRE(click(806) == Act::Update && ui.view() == View::Letter);
        REQUIRE(click(812) == Act::Ignored && click(820) == Act::Update);
        REQUIRE(click(805) == Act::Update && ui.view() == View::Gifts);
        REQUIRE(click(819) == Act::Update && ui.gift() == 1);
        REQUIRE(click(812) == Act::Ignored);
        REQUIRE(click(813) == Act::Save && b.entry(i).branch == 1 && ui.topicCode() == 811);
        REQUIRE(click(812) == Act::Ignored && click(817) == Act::Ignored);
        REQUIRE(click(815) == Act::Save);
        REQUIRE(click(814) == Act::Go && b.tracked() == i);
        REQUIRE(click(800) == Act::Update && ui.id() == i);
        REQUIRE(click(816) == Act::Update && ui.view() == View::Confirm);
        for (int code : {801, 804, 805, 806, 810, 811, 812, 813, 814, 815, 816, 818, 819, 822, 823, 824, 825})
            REQUIRE(click(code) == Act::Ignored);
        REQUIRE(click(820) == Act::Update && b.entry(i).active());
        REQUIRE(click(816) == Act::Update);
        REQUIRE(b.interact(i, Bank::meeting(i), c) == Event::Started);
        REQUIRE(click(817) == Act::Update && b.entry(i).stage == Stage::Doing);
        REQUIRE(click(816) == Act::Update);
        REQUIRE(proof(b, i, 1, c, 0) == Event::Recorded);
        REQUIRE(click(817) == Act::Update && b.entry(i).stage == Stage::Return);
        REQUIRE(click(816) == Act::Update && click(817) == Act::Save && !b.entry(i).active());
    }
    REQUIRE(encode(b).empty());
    complete(b, 1, 0, 1, c);
    ui.reward(1, b);
    REQUIRE(ui.id() == 1 && ui.gift() == 0 && ui.view() == View::Gifts);
    REQUIRE(click(821) == Act::Close);
    ui.reset();
    REQUIRE(ui.id() == 0 && ui.view() == View::Chat);
}

void badRows() {
    Bank b;
    const Ctx c;
    for (int id : {-100, -1, 3, 4, 100}) {
        REQUIRE(b.invite(id, 0, c) == Event::None && b.cancel(id) == Event::None);
        REQUIRE(b.interact(id, {}, c) == Event::None && !b.track(id == -1 ? 3 : id));
        REQUIRE(!b.target(id).valid && !text(b.reply(id, c)));
    }
    REQUIRE(b.invite(0, -1, c) == Event::None && b.invite(0, 2, c) == Event::None);
    REQUIRE(b.invite(0, 0, c) == Event::Accepted);
    const double nan = std::numeric_limits<double>::quiet_NaN(), inf = std::numeric_limits<double>::infinity();
    const auto meet = Bank::meeting(0);
    for (double minute : {-1., 1440., nan, inf}) {
        Ctx bad = c;
        bad.minute = minute;
        REQUIRE(b.interact(0, meet, bad) == Event::None);
    }
    Ctx bad = c;
    bad.weather = nan;
    REQUIRE(b.interact(0, meet, bad) == Event::None);
    Spot badPoint = meet;
    badPoint.yaw = inf;
    REQUIRE(b.interact(0, badPoint, c) == Event::TooFar);
    const auto original = encode(b).front();
    const auto& key = original.first;
    auto row = original.second;
    Bank fresh;
    REQUIRE(!fresh.restore("old", row.data(), 16) && !fresh.restore(key, row.data(), 15));
    REQUIRE(!fresh.restore<double>(key, nullptr, 16));
    for (int i = 0; i < Bank::width; ++i) {
        std::array<double, Bank::width> v{};
        for (int j = 0; j < Bank::width; ++j)
            v[j] = row[j];
        for (double invalid : {nan, inf, -inf, -2., .5, 1000000.}) {
            v[i] = invalid;
            REQUIRE(!fresh.restore(key, v.data(), 16) && encode(fresh).empty());
        }
    }
    auto reject = [&](Bank::Row r) {
        REQUIRE(!fresh.restore(key, r.data(), 16));
        REQUIRE(encode(fresh).empty() && fresh.tracked() == -1);
    };
    for (auto [index, value] : std::vector<std::pair<int, int>>{
             {0, 0}, {0, 2}, {1, -1}, {1, 0}, {1, 3},  {1, 4},  {2, -1}, {2, 2},  {3, 1},  {4, 22}, {5, 1},
             {6, 1}, {7, 2}, {8, -1}, {8, 1}, {9, 22}, {10, 0}, {11, 0}, {12, 1}, {13, 1}, {14, 2}, {15, 3}}) {
        auto r = row;
        r[index] = value;
        reject(r);
    }
    row = {1, 0, -1, 0, -1, -1, -1, 0, 1, 12, 3, 10, 0, -1, -1, -1};
    for (auto [index, value] : std::vector<std::pair<int, int>>{
             {2, 0}, {3, 1}, {3, -1}, {7, 1}, {9, 1440}, {10, 5}, {11, 14}, {11, -1}}) {
        auto r = row;
        r[index] = value;
        reject(r);
    }
    row[8] = Bank::limit;
    REQUIRE(fresh.restore(key, row.data(), 16));
    complete(fresh, 0, 0, 4, c);
    const auto tracked = original.second;
    REQUIRE(!fresh.restore(key, tracked.data(), 16));
    REQUIRE(fresh.restore(Bank::profile(1).key, tracked.data(), 16));
    REQUIRE(!fresh.restore(Bank::profile(2).key, tracked.data(), 16) && fresh.tracked() == 1);
    auto returned = tracked;
    returned[1] = 3;
    returned[4] = 34;
    returned[5] = 2;
    returned[6] = 2;
    returned[7] = 0;
    REQUIRE(!fresh.restore(Bank::profile(2).key, returned.data(), 16));
    returned[2] = 1;
    REQUIRE(fresh.restore(Bank::profile(2).key, returned.data(), 16));
    roundtrip(fresh);
}
}

int main() {
    contents();
    journeys();
    concurrent();
    badRows();
    phone();
    std::printf("%d contact checks, %d failures\n", tests, failed);
    return failed ? 1 : 0;
}
