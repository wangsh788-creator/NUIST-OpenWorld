// Independent of the engine and of save data. Use tools\test-court.cmd.
#include "CourtPlay.h"
#include <cstdio>
#include <cstdlib>

namespace {
using Game = nl::CourtPlay;
using Point = nl::CourtVector;
int assertions = 0;

void require(bool ok, const char* message) {
    ++assertions;
    if (!ok) {
        std::fprintf(stderr, "FAIL at check %d: %s\n", assertions, message);
        std::exit(1);
    }
}

nl::Pose station(double x, double y, int side) {
    return {nl::hall::court(x, y), Game::deck, Game::heading({-x, side * Game::goalY - y})};
}

void shoot(Game& game, nl::Pose at, double power, double viewOffset = 0.) {
    const auto yaw = nl::turn(at.ang + viewOffset);
    game.step(power * Game::ramp, at, yaw, true, true);
    require(game.charging(), "hold to gather");
    game.step(Game::riseTime, at, yaw, false, false);
    require(game.phase == Game::Phase::Flight, "release launches on the last lift tick");
    require((game.ball.p - game.release.start).len() < 1.e-7, "wrist and physics share release position");
}

void recover(Game& game, nl::Pose at) {
    for (int frame = 0; frame < 480 && !game.ready(); ++frame)
        game.step(1. / 60., at, at.ang, false, false);
    require(game.ready(), "ball comes back");
    require(game.result != Game::Result::Pending, "each shot resolves");
}

void zones() {
    for (const int s : {-1, 1}) {
        require(Game::worth({0., s * (Game::goalY - 6.75)}, s) == 2, "arc paint");
        require(Game::worth({0., s * (Game::goalY - 6.79)}, s) == 3, "past arc");
        require(Game::worth({6.6, s * 13.7}, s) == 2, "corner paint");
        require(Game::worth({-6.66, s * 13.7}, s) == 3, "corner three");
        require(Game::worth({0., 0.}, s) == 3, "midcourt shot");
        Game game;
        const auto pos = station(.55, s * 6., s);
        game.begin(pos, pos.ang, false);
        require(game.end == s && game.aligned && game.inBounds, "pick the directed rim");
        const auto opposite = station(.55, s * 6., -s);
        game.step(0., pos, opposite.ang, false, false);
        require(game.end == -s && game.aligned, "look across the halfway line");
        require(std::abs(nl::turn(Game::faceBasket(pos, pos.ang + .18) - pos.ang)) < 1.e-8, "snap on entry");
    }
    Game g;
    const auto a = station(9., 2., 1), b = station(0., 11.68, 1), c = station(0., 1., 1);
    g.begin(a, a.ang, false);
    g.step(.66, a, a.ang, true, true);
    require(g.active() && !g.playable() && !g.charging(), "sideline prompt");
    g.step(.12, b, b.ang, true, true);
    require(g.active() && !g.playable() && !g.charging(), "under hoop prompt");
    g.step(.17, c, c.ang, true, true);
    require(g.charging() && g.held > .16, "move back onto court");
    g.cancel();
    g.step(.23, c, c.ang, true, false);
    require(g.ready() && g.attempts == 0, "overlay cannot fire a cancelled hold");
    g.step(.016, c, c.ang, false, false);
    g.step(.27, c, c.ang, true, true);
    require(g.charging(), "charge after cancellation");
    g.step(.016, station(20., 0., 1), c.ang, false, false);
    require(!g.active() && g.attempts == 0, "leave the gym without a ghost shot");
}

void locked() {
    int run = 0;
    for (const int side : {-1, 1})
        for (const bool female : {false, true}) {
            for (const double across : {-6.94, -3.1, 0., 2.4, 6.75}) {
                for (const double depth : {-12., -3., 0., 5.49, 6., 8.2, 10.95}) {
                    const auto p = station(across, depth * side, side);
                    const auto pos = nl::hall::relative(p.p);
                    for (const double offset : {-.95, 0., .95}) {
                        Game game;
                        game.begin(p, p.ang, female);
                        const double desired = game.ideal + game.window * offset;
                        shoot(game, p, desired, .014);
                        require(game.timed() && game.aligned, "green release");
                        const auto first = game.ball.p;
                        require(first.h > 1.94 && first.h < 2.2, "release above head");
                        recover(game, p);
                        const bool success = game.made == 1 && game.points == Game::worth(pos, side);
                        if (!success)
                            std::printf("x=%.2f d=%.2f end=%d set=%.3f rim=%d glass=%d result=%d\n", across,
                                        depth, side, desired, game.rimHits, game.boardHits, int(game.result));
                        require(success, "assisted timing range should score from all open spots");
                        require(game.floorHits > 0, "actual rebound after net");
                        require(game.attempts == 1 && game.streak == 1 && game.best == 1, "one score per trip");
                        ++run;
                    }
                }
            }
        }
    std::printf("Both rims, both avatars: %d assisted shots\n", run);
}

void outdoorCourts() {
    for (int id = 0; id < nl::outdoor::count; ++id) {
        const auto loc = nl::outdoor::position(id);
        for (const int side : {-1, 1})
            for (const bool female : {false, true}) {
                nl::Pose at{nl::outdoor::court(id, 0., side * 6.), loc.deck,
                            nl::turn((side > 0 ? 0. : nl::halfTurn) - loc.angle)};
                Game game;
                game.begin(at, at.ang, female);
                require(game.courtId == id && game.end == side && game.playable(), "correct outdoor rim");
                shoot(game, at, game.ideal);
                recover(game, at);
                require(game.made == 1 && game.points == 2, "outdoor basket");
                at.p = nl::outdoor::court(id, 8.1, 6.);
                game.step(.02, at, at.ang, false, false);
                require(!game.active(), "sideline releases control");
            }
    }
    std::printf("Scored at all %d outdoor rims with both avatars\n", nl::outdoor::count * 2);
}

void contacts() {
    Game g;
    const auto p = station(0., -6., -1);
    for (const int side : {-1, 1}) {
        g.review(p, p.ang, false, 2);
        g.ball.p = {0., 12.63 * side, 3.64};
        g.ball.v = {0., 5. * side, .22};
        g.step(.024, p, p.ang, false, false);
        require(g.boardHits == 1 && g.ball.v.y * side < 0., "backboard reflects");
        g.review(p, p.ang, false, 2);
        g.ball.p = {1.11, 12.63 * side, 3.64};
        g.ball.v = {0., 5. * side, 0.};
        g.step(.12, p, p.ang, false, false);
        require(!g.boardHits && g.ball.v.y * side > 0., "finite backboard width");
        g.review(p, p.ang, false, 2);
        g.ball.p = {Game::ringR, Game::goalY * side, Game::goalH + .16};
        g.ball.v = {0., 0., -4.};
        g.step(.016, p, p.ang, false, false);
        require(g.rimHits == 1 && g.ball.v.h > 0. && !g.made, "rim collision is not a basket");
        g.review(p, p.ang, false, 2);
        g.ball.p = {0., Game::goalY * side, Game::goalH - .055};
        g.ball.v = {0., 0., 3.};
        g.step(.055, p, p.ang, false, false);
        require(!g.made && !g.points, "upward crossing rejected");
        g.ball.v = {0., 0., -4.};
        g.step(.055, p, p.ang, false, false);
        require(g.made == 1 && g.sound.swish, "downward crossing scores");
        g.ball.p.h = Game::goalH + .057;
        g.step(.06, p, p.ang, false, false);
        require(g.made == 1 && !g.sound.swish, "no double counting");
        g.review(p, p.ang, false, 2);
        g.ball.p = {.47, Game::goalY * side, Game::goalH + .055};
        g.ball.v = {0., 0., -4.};
        g.step(.055, p, p.ang, false, false);
        require(!g.made, "near miss rejected");
    }
    g.review(p, p.ang, false, 2);
    g.ball.p = {.7, 0., Game::radius + Game::deck + .02};
    g.ball.v = {.6, .3, -4.1};
    const auto spin = g.ball.spin;
    g.step(.012, p, p.ang, false, false);
    require(g.ball.v.h > 0. && g.ball.v.h < 4.1 && g.sound.level > 0., "floor restitution");
    require((spin - g.ball.spin).len() > .25, "angular momentum coupled to court");
    g.ball.p = {0., Game::goalY, Game::goalH + .035};
    g.ball.v = {0., 0., -3.};
    g.step(.022, p, p.ang, false, false);
    require(!g.made, "never award from a dead-ball bounce");
    g.step(.015, p, p.ang, false, true);
    require(g.phase == Game::Phase::Pass, "click collects a rebound");
    recover(g, p);
}

void results() {
    Game g;
    const auto p = station(0., -6., -1);
    const auto q = station(4., -5., -1);
    g.begin(p, p.ang, false);
    shoot(g, p, g.ideal);
    recover(g, q);
    require(g.made == 1 && g.points == 2, "moving after release cannot turn a two into a three");
    shoot(g, q, g.ideal);
    recover(g, p);
    require(g.made == 2 && g.points == 5 && g.streak == 2, "streak across shooting positions");
    shoot(g, p, .1);
    recover(g, p);
    require(g.streak == 0 && g.best == 2 && g.points == 5 && g.result == Game::Result::Short,
            "short misses cut streak");
    shoot(g, p, g.ideal, .38);
    recover(g, p);
    require(g.points == 5 && g.attempts == 4, "timing cannot override bad aim");
    int banks = 0, rattles = 0, longMisses = 0;
    for (int n = 0; n <= 72; ++n) {
        g.begin(p, p.ang, false);
        shoot(g, p, .63 + n * .005);
        recover(g, p);
        if (g.result == Game::Result::Bank)
            ++banks;
        if (g.result == Game::Result::RimIn)
            ++rattles;
        if (!g.made)
            ++longMisses;
    }
    std::printf("Power sweep: %d bank shots, %d rim-ins, %d misses\n", banks, rattles, longMisses);
    require(banks > 0 && rattles > 0 && longMisses > 0,
            "bank shots, rim-ins and misses all emerge from contacts");
    g.begin(p, p.ang, true);
    g.step(.016, p, p.ang, false, true);
    recover(g, p);
    require(g.attempts == 1 && !g.made, "a fast tap still makes one short throw");
}

void dribble() {
    const auto p = station(0., -6., -1);
    for (const bool female : {false, true})
        for (int t : {76, 104, 183, 282}) {
            Game g;
            g.begin(p, p.ang, female);
            int bounces = 0;
            double low = 1.e6;
            for (int i = 0; i < 960 + t; ++i) {
                g.step(Game::interval, p, p.ang, false, false, 2.7);
                low = std::min(low, g.ball.p.h);
                if (g.sound.level > 0.)
                    ++bounces;
            }
            require(low >= Game::radius + Game::deck - 1.e-7 && low < Game::radius + Game::deck + .008,
                    "dribble contacts hardwood");
            require(g.dribble == 1. && g.ready() && !g.attempts && bounces >= 3,
                    "moving bounces never count as shots");
            const auto before = g.ball.p;
            g.step(Game::interval, p, p.ang, true, true, 2.7);
            require((g.ball.p - before).len() < .025, "gather begins at the dribble height");
            g.step(Game::ramp * g.ideal - Game::interval, p, p.ang, true, false);
            require(g.dribble == 0. && g.timed(), "gather finishes before shot");
            g.step(Game::riseTime, p, p.ang, false, false);
            recover(g, p);
            require(g.made == 1 && g.points == 2, "clean make after field movement");
            g.step(.21, p, p.ang, false, false, 2.8);
            for (int i = 0; i < 60; ++i)
                g.step(1. / 60., p, p.ang, false, false);
            require(g.dribble == 0. && g.ready(), "stop dribbling and recover on halt");
        }
}

void edges() {
    // Replays are deliberately independent of both Unreal's RNG and the
    // default standard-library distribution used by the host compiler.
    std::uint32_t seed = 219;
    auto unit = [&]() {
        seed = seed * 1664525u + 1013904223u;
        return double(seed >> 8) * (1. / 16777216.);
    };
    int plays = 0, contacts = 0;
    for (int trial = 0; trial < 1800; ++trial) {
        const int side = trial % 2 ? 1 : -1;
        const auto p = station((unit() - .5) * 14.94, (unit() - .5) * 27.88, side);
        const double view = nl::turn(p.ang + (unit() - .5) * (trial % 4 ? 1.12 : 6.28));
        Game game;
        game.begin(p, view, (trial & 2) != 0);
        if (!game.playable())
            continue;
        const double duration = unit() * Game::ramp * 3.75;
        game.step(duration, p, view, true, true);
        bool sane = game.power >= 0. && game.power <= 1.;
        const double dt = 1. / (10. + unit() * 179.);
        int goals = 0;
        for (int k = 0; k < 1600 && !game.ready(); ++k) {
            game.step(dt, p, view, false, false);
            const auto& ball = game.ball;
            if (game.sound.swish)
                ++goals;
            if (!(std::isfinite(ball.p.len()) && std::isfinite(ball.v.len()) &&
                  std::isfinite(ball.spin.len()) && ball.p.h >= Game::deck + Game::radius - 1.e-6 &&
                  ball.p.h < 24. && ball.v.len() < 32. &&
                  std::abs(ball.scalar * ball.scalar + ball.rotation.dot(ball.rotation) - 1.) < 1.e-8))
                sane = false;
        }
        require(sane, "finite trajectory, non-penetrating floor and normalized rotation");
        require(game.ready() && game.attempts == 1, "all off-axis rebounds return without extra clicks");
        require(game.made == goals && goals <= 1 && game.points == (goals ? game.award : 0),
                "exactly one cue per basket");
        if (game.rimHits || game.boardHits)
            ++contacts;
        ++plays;
    }
    std::printf("Off-axis and variable frame duration: %d trials, %d rim/board contacts\n", plays, contacts);
    require(plays > 1700 && contacts > 0, "edge coverage");
}

void frames() {
    const auto p = station(0., -6., -1);
    Point reference{};
    for (const int fps : {30, 60, 90, 120, 240}) {
        Game g;
        g.begin(p, p.ang, false);
        int released = -1, made = -1, bounce = -1, ready = -1;
        for (int n = 0; n < fps * 6; ++n) {
            g.step(1. / fps, p, p.ang, n >= fps / 3 && n < 32 * fps / 30, n == fps / 3);
            if (g.attempts && released < 0)
                released = n;
            if (g.sound.swish)
                made = n;
            if (g.floorHits && bounce < 0)
                bounce = n;
            if (n + 1 == fps * 2) {
                if (fps == 30)
                    reference = g.ball.p;
                require((reference - g.ball.p).len() < 1.e-8, "same motion at matched elapsed time");
                require(std::abs(g.ball.rotation.dot(g.ball.rotation) + g.ball.scalar * g.ball.scalar - 1.) <
                            1.e-9,
                        "unit spin quaternion");
            }
            if (g.attempts && g.ready()) {
                ready = n;
                break;
            }
        }
        require(g.attempts == 1 && g.points == 2 && released < made && made < bounce && bounce < ready,
                "film input sequence");
        std::printf("%d fps: launch %d, score %d, floor %d, ready %d\n", fps, released, made, bounce, ready);
    }
    for (const bool female : {false, true})
        for (int n = 0; n <= 5; ++n) {
            Game g;
            g.review(p, p.ang, female, n);
            require(n == 0   ? g.ready()
                    : n == 1 ? g.charging() && g.timed()
                    : n == 5 ? g.points == 2
                             : g.attempts == 1 && !g.made,
                    "review states are actual simulation snapshots");
        }
}
}

int main() {
    zones();
    frames();
    locked();
    outdoorCourts();
    contacts();
    results();
    dribble();
    edges();
    std::printf("PASS: %d court checks\n", assertions);
}
