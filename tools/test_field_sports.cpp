// Deterministic tests for all generated fields and the Fengyun straight.
// Link with FieldSports.cpp and the production City, Movement and BikeFleet.
#include "FieldSports.h"
#include "FieldSportsGeometry.h"
#include <map>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <vector>
using namespace nl;
using namespace nl::sports;

namespace {
int checks = 0, errors = 0, flights = 0, runs = 0;

void expect(bool ok, const char* label, int id = -1) {
    ++checks;
    if (!ok && ++errors < 28)
        std::cerr << "FAIL " << label << " " << id << '\n';
}

bool nearValue(double a, double b, double tolerance = 1.e-6) {
    return std::abs(a - b) < tolerance;
}

Pose at(const Field& f, double x, double z, int side = 1) {
    return {f.world(x, z), f.base, f.heading({0., double(side)})};
}

void fieldLayout(const City& c) {
    for (const Site s : {Site::Fengyun, Site::Main, Site::East, Site::West}) {
        const auto f = Field::get(s);
        for (int i = -26; i <= 26; i += 2)
            for (int j = -34; j <= 34; j += 2) {
                auto p = at(f, i, j);
                auto q = f.local(p.p);
                expect(Field::here(p) == s && nearValue(q.x, i) && nearValue(q.z, j), "layout");
                expect(nearValue(c.ground(p.p).h, p.h, .002), "field height");
                expect(!TrackTrial::onTrack(p) && !feng::floor(p), "H on grass");
            }
        for (int sign : {-1, 1}) {
            const double z = f.length * sign;
            for (double side : {-1., 1.})
                expect(c.blocked(f.world(side * 3.66, z), f.base, .11, 1.75), "goal post");
            expect(c.blocked(f.world(0., z), f.base + f.bar - .025, .06, .22), "goal crossbar");
            expect(!c.blocked(f.world(0., z), f.base, .33, 1.76), "net mouth");
            expect(!c.blocked(f.world(0., z - sign * 11.), f.base, .36, 1.76), "penalty spot");
        }
        auto high = at(f, 0., 0.);
        high.h += 3.;
        expect(Field::here(high) == Site::Away, "wrong altitude");
    }
    for (int i = 0; i < feng::count; ++i)
        expect(Field::here(feng::spawn(i)) == Site::Away, "basketball preserved");
    for (int i = 0; i < 400; ++i)
        expect(Field::here(TrackTrial::at(i)) == Site::Away, "oval preserved");
}

Call shot(Match& t, Pose p, double horizontal, double strength, double dt, bool chip = false,
          double bend = 0.) {
    const auto a = t.field.heading(
        {horizontal * t.end - .071 * t.end, (t.field.length - t.feet.z * t.end - .594) * t.end});
    t.tick(dt, p, a, {true, true, chip, 0.});
    expect(t.holding(), "charging");
    t.power = strength;
    t.curve = bend;
    const auto projected = t.preview();
    const int old = t.taken;
    t.tick(dt, p, a, {});
    bool kicked = false;
    for (int j = 0; j < int(std::ceil(5. / dt)); ++j) {
        if (t.phase == Phase::Settled || t.finished())
            break;
        t.tick(dt, p, a, {});
        kicked |= t.pulse.kick;
        expect(t.ball.height >= Ball::radius - 1.e-7 && std::isfinite(t.ball.spin), "ball height");
    }
    expect(kicked && t.taken == old + 1, "one kick");
    expect(t.phase == Phase::Settled, "shot resolved");
    expect(projected.count > 0 && t.call == projected.outcome, "projection equals shot");
    ++flights;
    return t.call;
}

void settle(Match& t, Pose p, double dt) {
    int count = 0;
    for (; count < int(2. / dt) && t.phase == Phase::Settled; ++count)
        t.tick(dt, p, p.ang, {});
    expect(t.finished() || t.phase == Phase::Ready, "ready or done");
}

void physics() {
    for (Site s : {Site::Fengyun, Site::Main, Site::East, Site::West})
        for (int side : {-1, 1}) {
            auto f = Field::get(s);
            auto p = at(f, 0., side * (f.length - 11.), side);
            for (double dt : {1. / 24., 1. / 60., 1. / 144.}) {
                Match game;
                expect(game.start(p, p.ang), "start free");
                expect(shot(game, p, 0., .7, dt) == Call::Goal, "free goal");
                expect(game.goals == 1 && game.maxCombo == 1, "one goal");
                settle(game, p, dt);
                expect(game.goals == 1, "no net double");
                expect(shot(game, p, 0., .93, dt, true) == Call::High, "over top");
                settle(game, p, dt);
                expect(game.combo == 0, "streak cleared");
                expect(shot(game, p, 5.7, .74, dt) == Call::Wide, "wide");
                settle(game, p, dt);
                expect(shot(game, p, 0., 0., dt) == Call::Short, "weak kick");
                settle(game, p, dt);
                expect(shot(game, p, 0., .76, dt, false, .6) == Call::Goal, "curl");
                expect(std::abs(game.ball.p.x) > .48, "curl displacement");
                settle(game, p, dt);
                bool wood = false;
                for (double x = 3.31; x < 3.61 && !wood; x += .03) {
                    Match aim = game;
                    auto call = shot(aim, p, x, .69, dt);
                    wood = call == Call::Post;
                }
                expect(wood, "upright");
                Match assist;
                assist.start(p, p.ang);
                assist.cycle(p, p.ang);
                p = assist.startPose();
                expect(shot(assist, p, 0., .66, dt) == Call::Save, "keeper save");
                settle(assist, p, dt);
                expect(assist.score == 0 && assist.taken == 1, "save counted once");
                assist.restart(p, p.ang);
                for (int j = 0; j < 5; ++j) {
                    const auto target = assist.target();
                    const auto result = shot(assist, p, target.x * side * (target.z > .9 ? 1.064 : .945),
                                             target.z > .9 ? .873 : .58, dt);
                    expect(result == Call::Target, "bonus corner", j);
                    settle(assist, p, dt);
                }
                expect(assist.finished() && assist.taken == 5 && assist.score == 10 && assist.goals == 5,
                       "five shots");
                expect(assist.personal && assist.records.penalty[assist.venue()] == 10, "penalty record");
                for (int other = 0; other < int(assist.records.penalty.size()); ++other)
                    if (other != assist.venue())
                        expect(assist.records.penalty[other] == 0, "separate venues");
                assist.tick(dt, p, p.ang, {true, true, false, 0.});
                expect(assist.finished() && assist.taken == 5 && !assist.pulse.finish, "finished once");
            }
        }
}

void athletics(const City& city) {
    const auto f = Field::get(Site::Straight);
    for (int i = 0; i < 8; ++i)
        for (bool sandbox : {false, true})
            for (double dt : {1. / 24., 1. / 60., 1. / 144.}) {
                const auto start = at(f, Match::laneX + (i - 3.5) * 1.22, -4.);
                Match game;
                expect(game.start(start, start.ang) && game.mode == Mode::Sprint && game.lane == i, "lane", i);
                const auto p = game.startPose();
                Run r(city);
                r.unrestricted = sandbox;
                r.place(p.p, p.ang, p.h);
                for (int t = 0; t < int(28. / dt) && !game.finished() && game.active(); ++t) {
                    Commands in;
                    in.view = p.ang;
                    in.throttle = 1.;
                    in.sprint = true;
                    game.prepare(in);
                    if (game.planted())
                        r.walking = {};
                    r.tick(dt, in);
                    game.tick(dt, r.player, in.view, {}, true, r.onFloor);
                }
                expect(game.finished() && game.passed == 4 && game.personal, "sprint all lanes", i);
                expect(game.elapsed > (sandbox ? 10.8 : 15.) && game.elapsed < (sandbox ? 11.6 : 16.),
                       "speed class", i);
                expect(nearValue(game.elapsed, game.splits[3]) && game.splits[0] < game.splits[1] &&
                           game.splits[1] < game.splits[2] && game.splits[2] < game.splits[3],
                       "splits");
                expect(game.records.sprint == game.elapsed, "sprint best");
                ++runs;
            }
    auto p = at(f, Match::laneX, 0.);
    Match slow;
    slow.start(p, p.ang);
    p = slow.startPose();
    for (int i = 0; i < 200; ++i)
        slow.tick(1. / 60., p, p.ang, {});
    auto teleport = slow;
    teleport.tick(1. / 60., at(f, slow.runX(), 40.), p.ang, {});
    expect(!teleport.active() && teleport.records.sprint == 0., "no warp");
    auto exit = slow;
    for (int i = 0; i < 60 && exit.active(); ++i)
        exit.tick(1. / 60., at(f, slow.runX() + .099 * i, -60.), p.ang, {});
    expect(!exit.active() && exit.records.sprint == 0., "out of lane");
    slow.tick(1. / 60., p, p.ang, {}, false);
    expect(!slow.active(), "mounted interruption");
}

void dribble(const City& city) {
    for (Site s : {Site::Fengyun, Site::Main, Site::East, Site::West})
        for (int side : {-1, 1})
            for (double dt : {1. / 24., 1. / 60., 1. / 120.}) {
                auto f = Field::get(s);
                auto p = at(f, 0., side * 5., side);
                Match game;
                game.start(p, p.ang);
                game.cycle(p, p.ang);
                game.cycle(game.startPose(), p.ang);
                p = game.startPose();
                expect(game.mode == Mode::Weave && game.pending(), "slalom starts");
                Run r(city);
                r.place(p.p, p.ang, p.h);
                while (game.pending())
                    game.tick(dt, r.player, p.ang, {});
                game.tick(dt, p, p.ang, {true, true, false, 0.});
                expect(!game.holding() && !game.canKick(), "gates required");
                auto skipped = game;
                for (int k = 1; k < 77; ++k)
                    skipped.tick(dt, at(f, 0., side * (f.length - 38. + k * .071)), p.ang, {});
                expect(skipped.passed == 0 && skipped.missedGate, "missed gate");
                for (int g = 0; g < Match::gates; ++g) {
                    const auto dest = game.gate(g) + V{0., side * .52};
                    for (int k = 0; k < int(3.2 / dt) && game.passed == g && game.active(); ++k) {
                        Commands in;
                        in.view = (f.world(dest.x, dest.z) - r.player.p).yaw();
                        in.throttle = 1.;
                        in.sprint = true;
                        game.prepare(in);
                        r.tick(dt, in);
                        game.tick(dt, r.player, in.view, {}, true, r.onFloor);
                    }
                    expect(game.passed == g + 1, "gate passed", g);
                }
                expect(game.canKick(), "finish allowed");
                p = r.player;
                expect(shot(game, p, 0., .014, dt) == Call::Short, "slalom missed");
                settle(game, p, dt);
                expect(nearValue(game.penalty, 3.), "three seconds");
                expect(shot(game, p, -game.feet.x * side, .8, dt) == Call::Goal, "slalom scores");
                const double atLine = game.total();
                settle(game, p, dt);
                expect(game.finished() && game.personal && nearValue(atLine, game.bestTime()), "slalom record");
                expect(game.cycle(p, p.ang) && game.mode == Mode::Free, "return to free");
                ++runs;
            }
}

void shells() {
    using Point = nl::sports::geometry::Point;
    using Key = std::array<int, 3>;
    auto key = [](Point p) {
        return Key{int(std::round(p.x * 1.e6)), int(std::round(p.y * 1.e6)), int(std::round(p.z * 1.e6))};
    };
    int triangles = 0;
    std::map<std::pair<Key, Key>, int> edges;
    nl::sports::geometry::football([&](Point a, Point b, Point c, uint32_t) {
        ++triangles;
        expect((b - a).cross(c - a).dot(a) > 1.e-8, "panel winding");
        for (auto p : {a, b, c})
            expect(p.norm2() > .96 && p.norm2() < 1.0001, "ball radius");
        auto edge = [&](Point p, Point q) {
            auto x = key(p), y = key(q);
            if (y < x)
                std::swap(x, y);
            ++edges[{x, y}];
        };
        edge(a, b);
        edge(b, c);
        edge(c, a);
    });
    expect(triangles == 4860, "shell footprint");
    for (const auto& item : edges)
        expect(item.second == 2, "watertight seams", item.second);
    triangles = 0;
    nl::sports::geometry::cone([&](Point a, Point b, Point c, uint32_t) {
        ++triangles;
        expect((b - a).cross(c - a).norm2() > 1.e-10 && a.z >= 0. && a.z <= .428, "cone triangle");
    });
    expect(triangles == 272, "cone footprint");
}

void liveInputs() {
    for (Site s : {Site::Fengyun, Site::Main, Site::East, Site::West})
        for (int end : {-1, 1}) {
            const auto f = Field::get(s);
            for (bool save : {false, true}) {
                auto p = at(f, 0., end * (f.length - 14.), end);
                Match m;
                m.start(p, p.ang);
                m.cycle(p, p.ang);
                p = m.startPose();
                const auto a = f.heading({end * (save ? -.071 : -2.495), end * 10.406});
                for (int i = 0; i < 38; ++i)
                    m.tick(1. / 60., p, a, {i == 0, true, false, 0.});
                const auto projection = m.preview();
                expect(m.holding() && nearValue(m.power, 38. / (60. * 1.07)), "real charge");
                for (int i = 0; i < 170 && m.phase != Phase::Settled; ++i)
                    m.tick(1. / 60., p, a, {});
                expect(m.call == (save ? Call::Save : Call::Target) && projection.outcome == m.call,
                       "UE shot fixture");
                ++flights;
            }
        }
}

void persistence() {
    Records record;
    expect(record.restore(0., 0., 0., 0., 0.), "legacy save");
    expect(record.restore(5., 10., 14., 11., 17.), "restore both");
    const double nan = std::numeric_limits<double>::quiet_NaN();
    expect(!record.restore(11., 0., 14., 12., 11.) && !record.restore(5.2, 2., 14., 12., 11.) &&
               !record.restore(4., 8., .5, 12., 11.) && !record.restore(4., 8., 14., 12., 9.) &&
               !record.restore(3., 5., 10., nan, 14.),
           "invalid records");
    expect(record.penalty[0] == 5 && record.penalty[1] == 10 && record.sprint == 17., "transactional restore");
    const auto partial = Records::fromArchive(8., 10.1, nan, 14., 16.);
    expect(partial.penalty[0] == 8 && partial.penalty[1] == 0 && partial.weave[0] == 0. &&
               partial.weave[1] == 14. && partial.sprint == 16.,
           "keep valid scores alongside damaged fields");
    const auto legacy = Records::fromArchive(0., 0., 0., 0., 0.);
    expect(legacy.penalty[0] == 0 && legacy.weave[1] == 0. && legacy.sprint == 0., "archive defaults");
    expect(legacy.penalty[2] == 0 && legacy.weave[3] == 0., "older saves keep new fields empty");
    const auto extra = Records::fromArchive(8., 10., 12., 14., 16., 5., 3., 11., 14.8);
    expect(extra.penalty[2] == 5 && extra.penalty[3] == 3 && extra.weave[2] == 11. && extra.weave[3] == 14.8,
           "east and west records");
    const auto mixed = Records::fromArchive(-1., 9., 12., 86400., 9.9);
    expect(mixed.penalty[0] == 0 && mixed.penalty[1] == 9 && mixed.weave[0] == 12. && mixed.weave[1] == 0. &&
               mixed.sprint == 0.,
           "bad first venue and impossible times");
    auto f = Field::get(Site::Fengyun);
    auto p = at(f, 0., 5.);
    Match game;
    game.records = record;
    game.start(p, p.ang);
    game.tick(.02, p, p.ang, {true, true, false, 0.});
    expect(game.holding(), "paused shot started");
    game.pause();
    game.tick(.02, p, p.ang, {});
    expect(game.aiming() && game.taken == 0, "pause clears charge");
    game.tick(.02, p, p.ang, {}, true, false);
    expect(!game.active() && game.records.penalty[1] == 10, "interruption keeps best");
    expect(!game.start(p, nan), "invalid view");
}
}

int main(int argc, char** argv) {
    std::ifstream in(argc > 1 ? argv[1] : "Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
    City city;
    if (!city.load(bytes.data(), bytes.size()))
        return 2;
    shells();
    liveInputs();
    fieldLayout(city);
    physics();
    athletics(city);
    dribble(city);
    persistence();
    std::cout << checks << " checks, " << flights << " shots, " << runs << " races, " << errors
              << " failures\n";
    return errors ? 1 : 0;
}
