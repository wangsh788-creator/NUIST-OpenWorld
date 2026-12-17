// Recreate historical wall contacts, then run deterministic indoor movement
// across every floor. Uses the built-in map only. Never opens save files.
#include "TeachingPlan.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <random>
using namespace nl;
static int checks = 0, failures = 0;

static void expect(bool ok, const char* label, const TeachingPlan& p, V from = {}) {
    ++checks;
    if (!ok && ++failures <= 20)
        std::cerr << label << " " << p.site << " floor " << p.level << " stair " << p.between << " seat "
                  << p.seat << " from " << from.x << ',' << from.z << " to " << p.pos.x << ',' << p.pos.z
                  << '\n';
}

static bool accepted(const TeachingPlan& p, const Run& sim) {
    if (!p.active() || (p.building().world(p.pos) - sim.player.p).size2() > .0001)
        return false;
    if (p.between >= 0 &&
        (p.between + 1 >= p.building().levels || (p.between != p.level && p.between + 1 != p.level) ||
         p.seat >= 0 || p.pos.z <= p.start || p.pos.x >= p.stairEnd()))
        return false;
    if (p.seat < 0)
        return p.canStand(p.pos);
    TeachingPlan scratch;
    scratch.enter(p.site, p.level);
    scratch.pos = p.beforeSeat;
    return scratch.canStand(scratch.pos) && scratch.sit(p.seat) && (scratch.pos - p.pos).size2() <= .0001;
}

static void legacyContacts(Run& sim) {
    struct Fixture {
        int site, level;
        V start, old;
        double angle;
        bool sprint;
    };

    const Fixture cases[] = {{0, 0, {-22.8021, -1.9656}, {-22.43335074, -1.9194}, 1.283558424, true},
                             {1, 0, {-19.82743406, 1.9656}, {-19.94901391, 1.9567}, 5.773040821, true},
                             {1, 1, {3.472920792, -2.069186822}, {3.352787119, -1.9567}, 3.324136367, true},
                             {1, 2, {-17.0419, -2.043042064}, {-17.09761926, -1.9567}, 3.334682485, false},
                             {6, 0, {15.357, 15.29186257}, {15.3601, 15.38745789}, 1.709909209, true},
                             {6, 1, {15.357, -16.48246607}, {15.3601, -16.40698809}, 1.654206532, true},
                             {6, 4, {15.357, 16.77985303}, {15.3601, 16.41270606}, .02655704239, true}};
    for (const auto& sample : cases) {
        TeachingPlan p;
        p.enter(sample.site, sample.level);
        p.pos = sample.start;
        p.sync(sim);
        expect(accepted(p, sim), "valid corner approach", p);
        Commands c;
        c.view = sample.angle;
        c.throttle = 1.;
        c.sprint = sample.sprint;
        p.walk(sim, .08, c);
        expect(accepted(p, sim), "one-frame wall contact", p, sample.start);
        V q = sample.old;
        const int room = p.roomAt(q);
        expect(!p.canStand(q), "fixture must intersect shell or wall", p);
        expect(p.restoreAisle(q) && p.canStand(q) && p.roomAt(q) == room && (q - sample.old).size2() < 1.,
               "restore same room at adjacent furniture edge", p, sample.old);
        const V fixed = q;
        expect(p.restoreAisle(q) && (q - fixed).size2() == 0.,
               "restoring twice does not move an ordinary frame", p);
        // Room zero was narrowed when the connector was added. Only the
        // unchanged rooms share identical furniture contacts across layouts.
        if (p.mingde() && room > 0) {
            TeachingPlan old;
            old.enter(sample.site, sample.level);
            expect(mingde::migrate(old, sample.old, {}, -1) && old.canStand(old.pos) && old.here() == room,
                   "pre-connector save at an old wall contact", p);
        }
        q = sample.old;
        if (p.library())
            q.x += .02;
        else
            q.z += .04;
        const V invalid = q;
        expect(!p.restoreAisle(q) && (q - invalid).size2() == 0., "reject unrelated overlapping point", p);
        q = sample.old;
        p.between = 0;
        expect(!p.restoreAisle(q), "do not repair an invalid stair position", p);
    }
}

int main(int argc, char** argv) {
    std::ifstream in(argc > 1 ? argv[1] : "Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
    City city;
    if (bytes.empty() || !city.load(bytes.data(), bytes.size()))
        return 2;
    Run sim(city);
    int levels = 0, seats = 0;
    legacyContacts(sim);
    std::mt19937 rnd(20261217);
    for (int site = 0; site < planSites; ++site) {
        if (commons::valid(site))
            continue;
        for (int floor = 0; floor < teachingSite(site).levels; ++floor) {
            TeachingPlan p;
            p.enter(site, floor);
            p.sync(sim);
            ++levels;
            expect(accepted(p, sim), "entry", p);
            p.changeLevel(floor);
            p.sync(sim);
            expect(accepted(p, sim), "lift", p);
            std::vector<V> positions = {p.pos};
            if (!p.building().auditorium()) {
                positions.push_back(p.stepFoot(1));
                positions.push_back(p.stepFoot(-1));
            }
            for (int j = 0; j < int(p.chairs.size()); ++j) {
                V at;
                if (p.chairs[j].person >= 0 || !p.aisleFor(j, at))
                    continue;
                p.pos = at;
                if (!p.sit(j))
                    continue;
                ++seats;
                p.sync(sim);
                expect(accepted(p, sim), "seat", p);
                if (p.changeSeat(1)) {
                    p.sync(sim);
                    expect(accepted(p, sim), "swap", p);
                }
                p.stand();
                p.sync(sim);
                expect(accepted(p, sim), "stand", p);
                if (j % 7 == 0)
                    positions.push_back(at);
            }
            for (auto start : positions) {
                p.enter(site, floor);
                p.pos = start;
                p.between = -1;
                p.sync(sim);
                sim.posture.reset();
                if (!accepted(p, sim))
                    continue;
                for (int h = 0; h < 22; ++h) {
                    Commands c;
                    c.view = double(rnd() % 65536) * tau / 65536.;
                    c.throttle = 1.;
                    c.sprint = (rnd() % 2) == 1;
                    if (h % 7 == 6)
                        p.requestPosture(sim, int(rnd() % 3));
                    for (int j = 0; j < 12; ++j) {
                        const auto before = p.pos;
                        p.walk(sim, .08, c);
                        const bool ok = accepted(p, sim);
                        expect(ok, "walk", p, before);
                        if (!ok)
                            break;
                    }
                    if (!accepted(p, sim))
                        break;
                }
            }
        }
    }
    if (levels < 40 || seats < 5000 || checks < 220000)
        return 3;
    std::cout << levels << " floors, " << seats << " chairs, " << checks << " save conditions, " << failures
              << " fails\n";
    return failures == 0 ? 0 : 1;
}
