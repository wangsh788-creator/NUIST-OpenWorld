// The same fixed-step simulation and mesh description used by DrawCourt.
#include "CourtScore.h"
#include <cstdio>
#include <cstdlib>

namespace {
using Play = nl::CourtPlay;
using State = nl::score::State;
using Quad = nl::score::Quad;
int checks = 0, events = 0;

void check(bool ok, const char* reason) {
    ++checks;
    if (!ok) {
        std::fprintf(stderr, "FAILED (%d) %s\n", checks, reason);
        std::exit(1);
    }
}

nl::Pose mark(int end, double depth) {
    const auto p = nl::hall::court(0., depth * end);
    return {p, Play::deck, Play::heading({0., end * 1.})};
}

int glyph(const Quad& q) {
    return int(q.v0 * 512.) / 128 * 4 + (int(q.u0 * 1024.) - 768) / 64;
}

void verifyLayout(const State& s, const char* snapshot = nullptr) {
    std::vector<Quad> faces;
    nl::score::compose(s, [&](Quad q) { faces.push_back(q); });
    check(faces.size() <= 64, "fixed upper bound for digits and LED quads");
    std::vector<Quad> north, south;
    for (const auto& q : faces) {
        check(q.u0 >= 0. && q.u0 < q.u1 && q.u1 <= 1. && q.v0 >= 0. && q.v0 < q.v1 && q.v1 <= 1.,
              "atlas bounds");
        check(q.w > .0 && q.h > .0, "positive extents");
        if (!q.end) {
            check(std::abs(q.x) + .5 * q.w <= 7.261 && q.z - .5 * q.h >= 6.309 && q.z + .5 * q.h <= 11.281,
                  "frame below school name");
            check(q.y > 27.44 && q.y < 27.471, "wall in front of every static character");
        } else {
            check(std::abs(q.x) + .5 * q.w < .34 && q.z - .5 * q.h > 4.06 && q.z + .5 * q.h < 4.534,
                  "clock fits basket housing");
            check(std::abs(q.y) < 12.781 && std::abs(q.y) > 12.76, "clock in front of old text");
            (q.end > 0 ? north : south).push_back(q);
        }
        if (snapshot)
            std::printf("%s,%d,%.8f,%.8f,%.8f,%.8f,%.8f,%.9f,%.9f,%.9f,%.9f,%06x\n", snapshot, q.end, q.x, q.y,
                        q.z, q.w, q.h, q.u0, q.v0, q.u1, q.v1, unsigned(q.tint));
    }
    for (size_t i = 0; i < faces.size(); ++i)
        for (size_t j = 0; j < i; ++j) {
            auto a = faces[i], b = faces[j];
            if (a.y == b.y)
                check(std::abs(a.x - b.x) + 1.e-8 >= .5 * (a.w + b.w) ||
                          std::abs(a.z - b.z) + 1.e-8 >= .5 * (a.h + b.h),
                      "no coplanar overlap");
        }
    check(north.size() == south.size() && north.size() == (s.active() ? 3u : 6u), "both clocks populated");
    for (size_t i = 0; i < north.size(); ++i) {
        auto a = north[i], b = south[i];
        check(a.x == -b.x && a.y == -b.y && a.z == b.z && a.u0 == b.u0 && a.v0 == b.v0 && a.tint == b.tint,
              "same clock, opposite reading axes");
    }
    if (s.active()) {
        check(glyph(north[1]) == (s.feedback > 0   ? nl::score::Plus
                                  : s.feedback < 0 ? nl::score::Dash
                                                   : s.clock / 10),
              "clock tens or result sign");
        check(glyph(north[2]) == (s.feedback > 0   ? s.feedback
                                  : s.feedback < 0 ? nl::score::Dash
                                                   : s.clock % 10),
              "clock units or award");
    } else {
        check(glyph(north[1]) * 10 + glyph(north[2]) == s.minute / 60 && glyph(north[3]) == nl::score::Colon &&
                  glyph(north[4]) * 10 + glyph(north[5]) == s.minute % 60,
              "clock agrees with campus minutes");
    }
    const auto number = [&](size_t first, size_t last) {
        int n = 0;
        for (size_t k = first; k < last; ++k) {
            int digit = glyph(faces[k]);
            check(digit >= 0 && digit <= 9, "numeric field");
            n = n * 10 + digit;
        }
        return n;
    };
    check(number(1, 3) * 60 + number(4, 6) == s.minute && glyph(faces[3]) == nl::score::Colon,
          "wall time HH:MM");
    if (s.active()) {
        size_t k = 6;
        while (k < faces.size() && faces[k].x < 0.)
            ++k;
        check(number(6, k) == s.points, "points match HUD");
        size_t start = k;
        while (k < faces.size() && glyph(faces[k]) != nl::score::Slash)
            ++k;
        check(k < faces.size() && number(start, k) == s.made, "made before slash");
        start = ++k;
        while (k < faces.size() && faces[k].x > 2.5)
            ++k;
        check(number(start, k) == s.attempts, "attempts after slash");
        start = k;
        while (k < faces.size() && glyph(faces[k]) != nl::score::White)
            ++k;
        check(number(start, k) == s.streak, "streak is not limited by the LED bars");
        for (int i = 0; i < 5; ++i)
            check((faces[k + i].tint == nl::score::mint) == (i < s.streak), "streak bars");
    }
}

void clockTest() {
    Play c;
    auto idle = nl::score::read(c, 1439.95);
    check(!idle.active() && idle.minute == 1439, "idle campus day");
    check(idle == nl::score::read(c, 1439.99), "no update within a campus minute");
    check(nl::score::read(c, 1440.).minute == 0, "midnight wraps");
    for (int t = 0; t < 1440; ++t)
        verifyLayout(nl::score::read(c, t + .8));
    for (int fps : {30, 60, 120, 144}) {
        auto p = mark(-1, 6.);
        c.begin(p, p.ang, false);
        auto previous = nl::score::read(c, 945.);
        int updates = 0;
        for (int frame = 1; frame <= fps * 26; ++frame) {
            c.step(1. / fps, p, p.ang, false, false);
            auto current = nl::score::read(c, 945.);
            check(current.clock == std::max(0, 24 - frame / fps), "24 s independent of rendering rate");
            if (!(current == previous)) {
                ++updates;
                verifyLayout(current);
                previous = current;
            }
        }
        check(updates == 24 && c.ready() && !c.attempts, "clock expiry leaves free practice available");
        c.step(.48, p, p.ang, true, true);
        c.cancel();
        check(c.shotSeconds() == 0 && !c.attempts, "cancel does not manufacture a possession");
    }
}

void sequence(int end, bool female, int fps) {
    Play c;
    auto p = mark(end, 6.);
    c.begin(p, p.ang, female);
    int makes = 0, points = 0, streak = 0;
    for (int n = 1; n <= 14; ++n) {
        const bool miss = n == 3 || n == 4;
        p = mark(end, (n % 2) ? 6. : 4.);
        c.step(.05, p, p.ang, false, false);
        check(c.shotSeconds() == 24 && c.ready(), "new possession starts on catch");
        c.step(miss ? .01 : Play::ramp * c.ideal, p, p.ang, true, true);
        c.step(Play::riseTime, p, p.ang, false, false);
        auto old = nl::score::read(c, 1191.);
        check(c.phase == Play::Phase::Flight && old.attempts == n && old.points == points && !old.feedback,
              "shot counted exactly at release");
        verifyLayout(old);
        bool resolved = false;
        for (int step = 0; step < fps * 9 && !c.ready(); ++step) {
            c.step(1. / fps, p, p.ang, false, false);
            const auto current = nl::score::read(c, 1191.);
            if (current == old)
                continue;
            ++events;
            verifyLayout(current);
            if (current.feedback) {
                check(!resolved, "one result per attempt");
                resolved = true;
                const int award = (n % 2) ? 2 : 3;
                if (miss) {
                    streak = 0;
                    check(current.feedback == -1, "miss indicator");
                } else {
                    ++makes;
                    ++streak;
                    points += award;
                    check(current.feedback == award, "confirmed award");
                }
                check(current.points == points && current.made == makes && current.streak == streak,
                      "live stats on the scoring step");
            }
            old = current;
        }
        check(resolved && c.ready() && old.clock == 24 && !old.feedback, "feedback clears at next possession");
    }
    c.stop();
    check(nl::score::read(c, 23.) == nl::score::read(Play{}, 23.), "stop discards displayed results");
    c.begin(p, p.ang, female);
    check(c.points == 0 && c.attempts == 0 && c.shotSeconds() == 24, "H to restart clears every count");
    c.step(.1, mark(end, 22.), p.ang, false, false);
    check(!nl::score::read(c, 0.).active(), "leaving the court returns to idle");
}
}

int main(int argc, char**) {
    if (argc > 1) {
        verifyLayout({1191}, "idle");
        verifyLayout({850, 0, 0, 0, 0, 24, 0}, "begin");
        verifyLayout({1191, 2, 1, 1, 1, 23, 2}, "make");
        verifyLayout({772, 26, 12, 14, 8, 4, 0}, "hot");
        verifyLayout({851, 7, 3, 5, 0, 20, -1}, "miss");
        return 0;
    }
    clockTest();
    for (int end : {-1, 1})
        for (bool female : {false, true})
            for (int fps : {30, 60, 120, 144})
                sequence(end, female, fps);
    for (int value : {0, 9, 10, 99, 100, 999, 1000, 123456, 2147483647})
        verifyLayout({854, value, value, value, value, 24, 0});
    std::printf("PASS: %d scoreboard checks, %d state changes, 224 attempts, 1440 campus minutes\n", checks,
                events);
}
