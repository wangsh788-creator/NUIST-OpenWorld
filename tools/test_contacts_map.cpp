// Optional integration test. Uses production route geometry, court simulation,
// library reader and weather classes. No game startup and no save directory.
#include "CampusContacts.h"
#include "CampusDirectory.h"
#include "CourtPlay.h"
#include "LibraryPages.h"
#include "Pathfinder.h"
#include <cstdio>
#include <fstream>
#include <iterator>

namespace {
using Bank = nl::CampusContacts;
using Spot = nl::ContactSpot;
using Ctx = nl::ContactContext;
using Event = nl::ContactEvent;
int tests = 0, failed = 0;

void expect(bool ok, const char* expression, int line) {
    ++tests;
    if (!ok && ++failed <= 32)
        std::fprintf(stderr, "line %d: %s\n", line, expression);
}

#define REQUIRE(x) expect((x), #x, __LINE__)

nl::Pose pose(Spot p) {
    return {{p.x, p.z}, p.h, p.yaw};
}

Spot spot(nl::Pose p) {
    return {p.p.x, p.p.z, p.h, p.ang};
}

double distance(Spot a, Spot b) {
    return (pose(a).p - pose(b).p).len();
}

bool follow(nl::Run& r, Spot goal, double dt) {
    const double budget = (pose(goal).p - r.player.p).len() / 1.26 + 3.2;
    for (double time = 0; time < budget; time += dt) {
        const auto d = pose(goal).p - r.player.p;
        if (d.len() < .24 && std::abs(r.player.h - goal.h) < .5)
            return true;
        nl::Commands cmd;
        cmd.view = d.yaw();
        cmd.throttle = nl::clamp(d.len() * .95, .17, 1.);
        cmd.sprint = true;
        r.tick(dt, cmd);
    }
    std::fprintf(stderr, "stuck %.3f %.3f@%.3f -> %.3f %.3f@%.3f\n", r.player.p.x, r.player.p.z, r.player.h,
                 goal.x, goal.z, goal.h);
    return false;
}

void graph(const nl::Pathfinder& nav, Spot a, Spot b) {
    const auto path = nav.path(pose(a).p, pose(b).p, false, a.h, b.h);
    const double gap = path.empty() ? 9999. : (path.back() - pose(b).p).len();
    if (gap > 1.5)
        std::fprintf(stderr, "route %.3f %.3f@%.3f -> %.3f %.3f@%.3f gap %.2f\n", a.x, a.z, a.h, b.x, b.z, b.h,
                     gap);
    REQUIRE(gap <= 1.5);
}

void spots(const nl::City& city, const nl::Pathfinder& nav) {
    static_assert(nl::library::books == Bank::books && nl::teachingCount == nl::CampusLessons::optics);
    static_assert(nl::CampusLessons::count == nl::teachingCount + 2);
    static_assert(nl::directory::site(8) == nl::changwangSite && nl::directory::site(9) == -1);
    static_assert(nl::directory::course(nl::changwangSite) == nl::CampusLessons::chart);
    static_assert(nl::directory::site(6) == nl::librarySite && nl::directory::site(7) == nl::oufangSite);
    static_assert(nl::directory::course(nl::librarySite) == -1 &&
                  nl::directory::course(nl::commons::dining) == -1);
    static_assert(nl::directory::course(nl::oufangSite) == nl::CampusLessons::optics);
    REQUIRE(distance(Bank::meeting(0), spot(nl::library::outside())) < .001);
    REQUIRE(std::abs(Bank::meeting(0).h - nl::library::outside().h) < .001);
    REQUIRE(std::abs(Bank::meeting(0).yaw - nl::library::outside().ang) < .001);
    REQUIRE(nl::schoolEntrance(pose(Bank::meeting(0))) == nl::librarySite);
    REQUIRE(distance(Bank::objective(2, 1), spot(nl::teachingSite(2).outside())) < .001);
    REQUIRE(nl::schoolEntrance(pose(Bank::objective(2, 1))) == 2);
    REQUIRE(nl::hall::floor(pose(Bank::objective(1, 0))));
    REQUIRE(nl::hall::section(pose(Bank::meeting(1))) == 1);
    REQUIRE(nl::hall::section(pose(Bank::objective(1, 1))) == 1);
    REQUIRE((pose(Bank::meeting(1)).p - nl::hall::world(-27., -7.35)).len() < .001);
    REQUIRE((pose(Bank::objective(1, 1)).p - nl::hall::world(27., -7.35)).len() < .001);
    for (int id = 0; id < 3; ++id)
        for (auto p : {Bank::home(id), Bank::meeting(id), Bank::objective(id, 0), Bank::objective(id, 1)}) {
            const auto pos = pose(p);
            const auto g = city.ground(pos.p, p.h);
            if (std::abs(g.h - p.h) > .12 || city.blocked(pos.p, g.h, .4, 1.88) || g.wet)
                std::fprintf(stderr, "bad site %d %.4f %.4f@%.3f, ground %.3f\n", id, p.x, p.z, p.h, g.h);
            REQUIRE(std::abs(g.h - p.h) <= .12);
            REQUIRE(!city.blocked(pos.p, g.h, .4, 1.88));
            REQUIRE(!g.wet && city.inCampusAt(pos.p, g.h));
        }
    const auto plaza = Bank::meeting(2), library = Bank::meeting(0), field = Bank::objective(0, 1);
    graph(nav, plaza, library);
    graph(nav, library, field);
    graph(nav, field, library);
    graph(nav, plaza, Bank::objective(2, 0));
    graph(nav, Bank::objective(2, 0), plaza);
    graph(nav, plaza, Bank::objective(2, 1));
    graph(nav, Bank::objective(2, 1), plaza);
    for (int row = 0; row < nl::directory::count; ++row) {
        const int id = nl::directory::site(row);
        const auto p = nl::teachingSite(id).outside();
        REQUIRE(nl::schoolEntrance(p) == id);
        if (row < nl::teachingCount)
            REQUIRE(id == row && nl::directory::course(id) == row);
    }
    const auto porch = spot(nl::teachingSite(nl::oufangSite).outside());
    graph(nav, plaza, porch);
    graph(nav, porch, plaza);
    const auto landing = spot(nl::teachingSite(nl::changwangSite).outside());
    graph(nav, plaza, landing);
    graph(nav, landing, plaza);
    Bank b;
    Ctx c;
    const auto west = Bank::meeting(1), east = Bank::objective(1, 1), shot = Bank::objective(1, 0);
    REQUIRE(b.invite(1, 1, c) == Event::Accepted);
    const auto approach = b.guide(1, plaza);
    REQUIRE(approach.waypoint && nl::hall::floor(pose(approach.point)));
    graph(nav, plaza, approach.point);
    graph(nav, approach.point, west);
    REQUIRE(!b.guide(1, approach.point).waypoint);
    REQUIRE(b.interact(1, west, c) == Event::Started);
    const auto crossing = b.guide(1, west);
    REQUIRE(crossing.waypoint && nl::hall::floor(pose(crossing.point)));
    graph(nav, west, crossing.point);
    graph(nav, crossing.point, east);
    REQUIRE(!b.guide(1, crossing.point).waypoint);
    REQUIRE(b.interact(1, east, c) == Event::Recorded);
    REQUIRE(b.guide(1, east).waypoint);
    graph(nav, east, approach.point);
    graph(nav, west, shot);
    graph(nav, shot, approach.point);
}

void paths(const nl::City& city) {
    const auto west = Bank::meeting(1), east = Bank::objective(1, 1), shot = Bank::objective(1, 0);
    const auto plaza = Bank::meeting(2), camera = Bank::objective(2, 0);
    for (double fps : {5., 15., 30., 60., 144.}) {
        nl::Run sim(city);
        sim.place(pose(shot).p, 0., shot.h);
        Ctx c;
        Bank b;
        REQUIRE(b.invite(1, 1, c) == Event::Accepted);
        const auto approach = b.guide(1, spot(sim.player));
        REQUIRE(follow(sim, approach.point, 1. / fps));
        REQUIRE(follow(sim, west, 1. / fps));
        REQUIRE(b.interact(1, spot(sim.player), c) == Event::Started);
        const auto cross = b.guide(1, spot(sim.player));
        REQUIRE(follow(sim, cross.point, 1. / fps));
        REQUIRE(follow(sim, east, 1. / fps));
        REQUIRE(b.interact(1, spot(sim.player), c) == Event::Recorded);
        const auto reverse = b.guide(1, spot(sim.player));
        REQUIRE(follow(sim, reverse.point, 1. / fps));
        REQUIRE(follow(sim, west, 1. / fps));
        REQUIRE(b.interact(1, spot(sim.player), c) == Event::Delivered);
        REQUIRE(follow(sim, shot, 1. / fps) && nl::hall::floor(sim.player));
        sim.place(pose(plaza).p, 0., plaza.h);
        REQUIRE(b.invite(2, 0, c) == Event::Accepted);
        REQUIRE(b.interact(2, spot(sim.player), c) == Event::Started);
        REQUIRE(follow(sim, camera, 1. / fps));
        auto gaze = spot(sim.player);
        REQUIRE(b.interact(2, gaze, c) == Event::FacePlaza);
        gaze.yaw = (pose(plaza).p - sim.player.p).yaw();
        REQUIRE(b.interact(2, gaze, c) == Event::Recorded);
        REQUIRE(follow(sim, plaza, 1. / fps));
        REQUIRE(b.interact(2, spot(sim.player), c) == Event::Delivered);
    }
}

void shooting() {
    const auto at = pose(Bank::objective(1, 0));
    for (int i = 0; i < 36; ++i) {
        const auto p = at.p + nl::front(nl::tau * i / 36.) * 3.;
        nl::CourtPlay court;
        court.begin({p, at.h, 0.}, 0., false);
        REQUIRE(court.playable());
    }
    for (bool female : {false, true})
        for (bool aim : {false, true}) {
            Bank b;
            Ctx c;
            REQUIRE(b.invite(1, 0, c) == Event::Accepted);
            REQUIRE(b.interact(1, Bank::meeting(1), c) == Event::Started);
            c.onFoot = false;
            nl::CourtPlay court;
            const double yaw = nl::CourtPlay::faceBasket(at, 0.);
            court.begin(at, yaw, female);
            REQUIRE(court.playable() && court.aligned);
            int recorded = 0, made = 0;
            for (int i = 0; i < 600; ++i) {
                const int oldAttempts = court.attempts, oldMakes = court.made;
                const bool held = aim && double(i) / 120. < court.ideal * nl::CourtPlay::ramp;
                court.step(1. / 120., at, yaw, held, i == 0);
                const auto result = b.courtStep(oldAttempts, oldMakes, court.attempts, court.made, c);
                if (result == Event::Recorded)
                    ++recorded;
                if (result == Event::Scored)
                    ++made;
            }
            REQUIRE(court.attempts == 1 && recorded == 1 && made == court.made);
            REQUIRE(court.made == int(aim));
            REQUIRE(b.entry(1).pending.detail == court.made);
            c.onFoot = true;
            REQUIRE(b.interact(1, Bank::meeting(1), c) == Event::Delivered);
            REQUIRE(b.entry(1).gifts[0].first.detail == court.made);
        }
}

void indoors() {
    Bank b;
    Ctx c;
    nl::TeachingPlan p;
    for (int pass = 0; pass < 2; ++pass)
        for (int title = 0; title < nl::library::books; ++title) {
            REQUIRE(b.invite(0, 0, c) == Event::Accepted);
            REQUIRE(b.interact(0, spot(nl::library::outside()), c) == Event::Started);
            p.enter(nl::librarySite, title / 2);
            REQUIRE(p.library());
            auto& card = p.card;
            card.open(title);
            if (pass)
                REQUIRE(card.turnPage(-1) && card.page() == 0);
            REQUIRE(card.turnPage(1) && card.page() == 1);
            REQUIRE(b.read(card.title, c) == Event::Recorded);
            REQUIRE(!card.turnPage(1) && card.valid());
            REQUIRE(b.entry(0).pending.detail == title);
            p.leave();
            REQUIRE(b.interact(0, spot(nl::library::outside()), c) ==
                    (pass == 0 && title == 0 ? Event::Delivered : Event::Repeated));
        }
    REQUIRE(p.card.finished == nl::library::all);
    nl::CampusLessons lessons;
    // The eighth directory row opens an elective in a teaching room. Its
    // course ID must never be treated as a library visit or weather credit.
    Bank extra;
    REQUIRE(extra.invite(2, 1, c) == Event::Accepted &&
            extra.interact(2, Bank::meeting(2), c) == Event::Started);
    p.enter(nl::directory::site(7));
    REQUIRE(p.oufang() && p.shownLevel() == 2);
    for (int i = 0; i < int(p.chairs.size()); ++i) {
        if (p.chairs[i].room == 0 && p.chairs[i].person < 0 && p.aisleFor(i, p.pos) && p.sit(i))
            break;
    }
    nl::LessonSession elective;
    REQUIRE(elective.open(lessons, nl::directory::course(p.site), p.seat >= 0, true));
    for (int i = 0; i < 3; ++i) {
        REQUIRE(elective.choose(lessons, elective.question().correct));
        REQUIRE(elective.advance());
    }
    REQUIRE(lessons.entry(nl::CampusLessons::optics).completed() && lessons.completed() == 0);
    REQUIRE(extra.study(elective.site(), c) == Event::None && extra.entry(2).stage == nl::ContactStage::Doing);
    REQUIRE(p.card.finished == nl::library::all);
    p.leave();
    for (int pass = 0; pass < 3; ++pass)
        for (int site = 0; site < nl::teachingCount; ++site) {
            REQUIRE(b.invite(2, 1, c) == Event::Accepted &&
                    b.interact(2, Bank::meeting(2), c) == Event::Started);
            nl::LessonSession ui;
            REQUIRE(ui.open(lessons, nl::directory::course(site), true, pass != 2));
            if (pass == 1)
                REQUIRE(ui.retry());
            for (int i = 0; i < 3; ++i) {
                const int option = (ui.question().correct + (pass == 1 ? 0 : 1)) % 3;
                REQUIRE(ui.choose(lessons, option));
                if (ui.index() == 2)
                    REQUIRE(b.study(ui.site(), c) == Event::Recorded);
                else
                    REQUIRE(b.entry(2).stage == nl::ContactStage::Doing);
                REQUIRE(ui.advance());
            }
            REQUIRE(ui.score() == (pass == 1 ? 100 : 0));
            REQUIRE(b.entry(2).pending.detail == site);
            REQUIRE(b.interact(2, Bank::meeting(2), c) ==
                    (pass == 0 && site == 0 ? Event::Delivered : Event::Repeated));
        }
    REQUIRE(lessons.completed() == nl::teachingCount);
}
}

int main(int argc, char** argv) {
    if (argc > 2)
        return 2;
    std::ifstream in(argc > 1 ? argv[1] : "Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<std::uint8_t> data((std::istreambuf_iterator<char>(in)), {});
    nl::City city;
    if (!city.load(data.data(), data.size()))
        return 3;
    const nl::Pathfinder nav(city);
    spots(city, nav);
    paths(city);
    shooting();
    indoors();
    std::printf("%d game-system contact checks, %d failures\n", tests, failed);
    return failed ? 1 : 0;
}
