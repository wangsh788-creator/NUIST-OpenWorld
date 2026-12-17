#pragma once
#include "CampusSim.h"

namespace nl {
// Each half turn of the animated gait corresponds to one ground contact.
// Rely on phase, not a second timer, so a hitch cannot cost half a stride.
struct StepClock {
    enum class Mode {
        Rest,
        Walk,
        Wade,
        Push,
        Office,
        Indoor,
        Crawl,
        Crouch
    };
    Mode state = Mode::Rest;
    double previous = 0;

    bool contact(Mode now, double phase) {
        const double old = previous;
        previous = turn(phase);
        if (state != now || now == Mode::Rest) {
            state = now;
            return false;
        }
        const double delta = turn(previous - old);
        if (std::abs(delta) < 1.0e-5 || std::abs(delta) > 2.95)
            return false;
        // Walk plants a heel at +pi/2 and -pi/2. Use the signed interval
        // around the wrap point for both directions of a pushed scooter.
        const auto sector = [](double a) {
            return int(std::floor((a + tau * 0.25) / halfTurn));
        };
        return sector(old) != sector(old + delta);
    }

    void reset() {
        state = Mode::Rest;
        previous = 0.0;
    }
};
} // namespace nl
