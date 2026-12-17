#pragma once
#include "CourtPlay.h"

// Engine-independent layout in the same east/north/up frame as CourtPlay.
// All three displays share one opaque, emissive atlas and one mesh section.
namespace nl::score {
struct State {
    int minute = -1, points = 0, made = 0, attempts = 0, streak = 0;
    int clock = -1, feedback = 0;

    bool active() const { return clock >= 0; }

    bool operator==(const State&) const = default;
};

inline State read(const CourtPlay& court, double campusMinutes) {
    State s;
    s.minute = (int(campusMinutes) % 1440 + 1440) % 1440;
    if (!court.active())
        return s;
    s.points = court.points;
    s.made = court.made;
    s.attempts = court.attempts;
    s.streak = court.streak;
    s.clock = court.shotSeconds();
    if (!court.inHands() && court.result != CourtPlay::Result::Pending)
        s.feedback = court.award > 0 ? court.award : -1;
    return s;
}

// The plate sits in front of the legacy fixed numerals, which permits
// using earlier terrain packages while migrating the procedural model.
struct Quad {
    int end; // 0 north wall, +1 north basket, -1 south basket
    double x, y, z, w, h;
    double u0, v0, u1, v1;
    uint32_t tint;
};

enum Glyph : int {
    Colon = 10,
    Slash,
    Plus,
    Dash,
    White,
    Black
};

inline constexpr uint32_t neutral = 0xffffff, amber = 0xffad42, mint = 0x64f8bf, cool = 0xc6f1ff,
                          red = 0xff6244;
constexpr double wallY = 16.51 - hall::center - 0.449;
constexpr double hoopY = 12.777;

template <class Send> void compose(const State& s, Send send) {
    // Left 768x512 contains the two screen faces. The 4x4 grid on the
    // right contains digits, punctuation, and plain white / black cells.
    const double top = s.active() ? 0.0 : 256.0;
    send(Quad{0, 0.0, wallY, 8.795, 14.52, 4.97, 3.0 / 1024.0, (top + 3.0) / 512.0, 765.0 / 1024.0,
              (top + 253.0) / 512.0, neutral});
    auto sprite = [&](int side, int glyph, double x, double z, double w, double h, uint32_t tint) {
        const double u = 768.0 + 64 * (glyph % 4), v = 128.0 * (glyph / 4);
        const int facing = side < 0 ? -1 : 1;
        const double y = side ? side * (hoopY - (glyph == Black ? 0.0 : 0.004)) : wallY - 0.008;
        send(Quad{side, x * facing, y, z, w, h, (u + 3.0) / 1024.0, (v + 3.0) / 512.0, (u + 61.0) / 1024.0,
                  (v + 125.0) / 512.0, tint});
    };
    // Nominal positions use the original 768 by 256 design grid.
    auto mapX = [](double u) {
        return (u - 384.0) * 14.52 / 762.0;
    };
    auto mapZ = [](double v) {
        return 8.795 + (128.0 - v) * 4.97 / 250.0;
    };
    auto time = [&](int side, double z, double pitch, double height, uint32_t tint) {
        const int hr = s.minute / 60, m = s.minute % 60;
        const int glyphs[] = {hr / 10, hr % 10, Colon, m / 10, m % 10};
        for (int i = 0; i < 5; ++i) {
            const double pos = (i - 2) * pitch;
            sprite(side, glyphs[i], pos, z, pitch * (i == 2 ? 0.68 : 0.86), height, tint);
        }
    };
    time(0, mapZ(s.active() ? 100.0 : 195.0), 0.852, s.active() ? 1.54 : 1.29, cool);
    if (s.active()) {
        // Fit whole values, including runs beyond the original two digits.
        auto counter = [&](int number, int denominator, double x, double z, double width, double height,
                           uint32_t tint) {
            int buf[21], n = 0;
            auto append = [&](int v, int places) {
                const int start = n;
                do {
                    buf[n++] = v % 10;
                    v /= 10;
                } while (v || n - start < places);
            };
            if (denominator >= 0) {
                append(denominator, 1);
                buf[n++] = Slash;
            }
            append(number, denominator >= 0 ? 1 : 2);
            const double pitch = std::min(width / n, 0.623 * height);
            const double h = std::min(height, 2.18 * pitch);
            for (int i = 0; i < n; ++i)
                sprite(0, buf[n - 1 - i], x + (i - (n - 1) * 0.5) * pitch, z, pitch * 0.84, h, tint);
        };
        counter(s.points, -1, mapX(131.0), mapZ(146.0), 3.95, 2.38, amber);
        counter(s.made, s.attempts, mapX(637.0), mapZ(146.0), 4.08, 2.16, amber);
        counter(s.streak, -1, mapX(439.0), mapZ(187.5), 2.16, 1.00, mint);
        // LED strip shows the first five steps of the current run. The
        // numeric counter continues past five.
        for (int i = 0; i < 5; ++i)
            sprite(0, White, (i - 2) * 0.83, mapZ(234.0), 0.687, 0.104, i < s.streak ? mint : 0x284251);
    }
    for (int side : {-1, 1}) {
        sprite(side, Black, 0.0, 4.297, 0.659, 0.451, neutral);
        if (!s.active()) {
            time(side, 4.297, 0.122, 0.208, amber);
            continue;
        }
        const int left = s.feedback > 0 ? Plus : s.feedback < 0 ? Dash : s.clock / 10;
        const int right = s.feedback > 0 ? s.feedback : s.feedback < 0 ? Dash : s.clock % 10;
        const uint32_t colour = s.feedback > 0 ? mint : s.feedback < 0 || s.clock <= 5 ? red : amber;
        sprite(side, left, -0.132, 4.297, 0.203, 0.372, colour);
        sprite(side, right, 0.132, 4.297, 0.203, 0.372, colour);
    }
}
} // namespace nl::score
