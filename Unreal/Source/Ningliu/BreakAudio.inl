// Mono PCM. Build the modal resonances and debris patterns once, off the
// mixer thread. A hit only interpolates the two velocity layers.
#include "BreakAudio.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace nl::breakaudio {
namespace {
constexpr double step = 6.283185307179586 / Rate;

struct Pair {
    PCM light, heavy;
};

struct Synth {
    std::uint32_t rng;
    std::vector<double> body, detail;

    explicit Synth(int count, std::uint32_t seed) : rng(seed), body(count), detail(count) {}

    double pick(double lo, double hi) {
        rng = rng * 1664525u + 1013904223u;
        return lo + (hi - lo) * double(rng >> 8) * (1.0 / 16777216.0);
    }

    // Damped inharmonic modes. The two-pole recurrence keeps the inner
    // loop free of trig calls even for a shower of bouncing fragments.
    void ring(double at, double hz, double gain, double decay, bool fine = false) {
        auto& out = fine ? detail : body;
        const double r = std::exp(-1.0 / (decay * Rate)), a = 2 * r * std::cos(step * hz), b = r * r;
        double y = 0.0, last = -gain * std::sin(step * hz) / r;
        int i = int(at * Rate), end = std::min(int(out.size()), i + int(6 * decay * Rate));
        for (; i < end; ++i) {
            out[i] += y;
            const double v = a * y - b * last;
            last = y;
            y = v;
        }
    }

    void grit(double at, double lo, double hi, double gain, double decay, double attack = 0.0006) {
        const double l = 1.0 - std::exp(-step * lo), h = 1.0 - std::exp(-step * hi);
        const double fall = std::exp(-1.0 / (decay * Rate)), rise = std::exp(-1.0 / (attack * Rate));
        double x = 0.0, z = 0.0, y = 0.0, edge = 1.0;
        int i = int(at * Rate), end = std::min(int(detail.size()), i + int(6 * decay * Rate));
        for (; i < end; ++i) {
            x += h * (pick(-1.0, 1.0) - x);
            z += h * (x - z);
            y += l * (z - y);
            detail[i] += gain * (1.0 - edge) * (z - y);
            gain *= fall;
            edge *= rise;
        }
    }

    void thud(double at, double hz, double gain) {
        const double r = std::exp(-1.0 / (0.072 * Rate)), relax = std::exp(-1.0 / (0.014 * Rate));
        double phase = 0.0, bend = 0.43, amp = gain;
        for (int i = int(at * Rate); i < int(body.size()) && amp > 0.001; ++i) {
            body[i] += amp * std::sin(phase);
            phase += step * hz * (1.0 + bend);
            bend *= relax;
            amp *= r;
        }
        ring(at + 0.004, hz * 1.67, gain * 0.56, 0.041);
        ring(at, hz * 2.29, gain * 0.47, 0.021);
        grit(at, 76, 760, gain * 2.1, 0.071);
        grit(at, 140, 2510, gain * 2.1, 0.037);
    }

    void timber() {
        thud(0.0, 107.0, 0.89);
        ring(0.009, 313.0, 0.56, 0.04);
        ring(0.013, 715.0, 0.37, 0.023);
        // Fibres tearing under load, then foliage sweeping down to the
        // ground. The second, lower impact matches the 0.8 s tree fall.
        for (int j = 0; j < 58; ++j) {
            const double u = pick(0.0, 1.0), t = 0.01 + 0.67 * u * u, g = 0.44 - 0.26 * u;
            grit(t, 330, 5500, g * 2.6, 0.007);
            ring(t, pick(225.0, 1690.0), g * 0.65, 0.004, true);
        }
        grit(0.126, 61, 450, 1.32, 0.16, 0.02);
        grit(0.28, 130, 1740, 1.95, 0.35, 0.32);
        thud(0.79, 64.0, 0.84);
        thud(0.856, 93.0, 0.37);
        for (int j = 0; j < 89; ++j) {
            const double u = pick(0.0, 1.0), t = 0.75 + 0.93 * u * u;
            grit(t, 690, 5640, 0.27 * (1.0 - 0.78 * u), 0.028, 0.005);
            if (j % 6 == 0)
                ring(t, pick(223.0, 866.0), 0.13 * (1.0 - u), 0.01, true);
        }
    }

    void glass() {
        thud(0.0, 91.0, 0.76);
        ring(0.004, 593.0, 0.29, 0.059);
        grit(0.008, 890, 9600, 1.4, 0.066);
        for (int j = 0; j < 112; ++j) {
            // Initial sheet fracture, then separate fragments landing.
            const double u = pick(0.0, 1.0), hz = pick(1580.0, 4880.0);
            double t = j < 31 ? 0.004 + 0.129 * u : 0.134 + 1.047 * u * u;
            double gap = pick(0.065, 0.219), g = pick(0.05, 0.154) * (1.0 - 0.52 * t);
            for (int k = 0; k < (j < 31 ? 1 : 3); ++k) {
                ring(t, hz, g, 0.024, true);
                ring(t, hz * 1.64, 0.53 * g, 0.014, true);
                grit(t, 1430, 8090, g * 2.7, 0.008);
                t += gap;
                gap *= 0.57;
                g *= 0.48;
            }
        }
    }

    void masonry() {
        thud(0.0, 66.0, 1.0);
        thud(0.061, 89.0, 0.53);
        thud(0.193, 55.0, 0.46);
        grit(0.018, 42, 491, 3.4, 0.28, 0.022);
        grit(0.04, 360, 3250, 0.72, 0.14, 0.015);
        thud(0.339, 74.0, 0.37);
        thud(0.493, 118.0, 0.27);
        thud(0.548, 83.0, 0.18);
        for (int j = 0; j < 38; ++j) {
            const double u = pick(0.0, 1.0), hz = pick(107.0, 412.0);
            double t = 0.103 + 1.18 * u * u, g = pick(0.19, 0.48) * (1.0 - 0.59 * u), gap = pick(0.074, 0.208);
            // Each stone has its own resonance and increasingly short
            // bounces. Grit continues as the smaller stones roll to rest.
            for (int k = 0; k < 6; ++k) {
                ring(t, hz, g, 0.011, true);
                ring(t, hz * 2.37, g * 0.46, 0.007, true);
                grit(t, 107, 2070, 2.6 * g, 0.022);
                grit(t, 980, 3820, 0.78 * g, 0.009);
                t += gap;
                gap *= 0.63;
                g *= 0.66;
            }
        }
    }

    void metal() {
        thud(0.0, 94.0, 0.94);
        ring(0.0, 285.0, 0.22, 0.17);
        ring(0.004, 751.0, 0.13, 0.22);
        ring(0.009, 294.0, 0.12, 0.29);
        ring(0.038, 768.0, 0.09, 0.16);
        ring(0.007, 1831.0, 0.13, 0.14, true);
        grit(0.002, 1200, 6270, 0.91, 0.038);
        for (int j = 0; j < 29; ++j) {
            const double t = pick(0.043, 1.18), g = (1.29 - t) * 0.14;
            ring(t, pick(180.0, 402.0), g, 0.036, true);
            ring(t, pick(830.0, 1450.0), g * 0.58, 0.062, true);
            grit(t, 440, 5180, g * 4.0, 0.018);
        }
    }

    Pair finish() {
        const int n = int(body.size());
        double energy = 0.0;
        for (int i = 0; i < n; ++i) {
            const double x = body[i] + detail[i];
            energy += x * x;
        }
        const double gain = 0.103 * std::sqrt(n / energy);
        auto master = [&](double mass, double texture) {
            PCM out(n);
            double dc = 0.0, reflection = 0.0;
            for (int i = 0; i < n; ++i) {
                const double dry = gain * (body[i] * mass + detail[i] * texture);
                const double echo =
                    ((i >= 487 ? out[i - 487] * 0.23 : 0.0) + (i >= 1219 ? out[i - 1219] * 0.13 : 0.0)) /
                    32768.0;
                reflection += 0.42 * (echo - reflection);
                const double v = dry + reflection;
                dc += 0.0052 * (v - dc);
                const double fade = std::min({1.0, i / 26.0, (n - 1 - i) / 940.0});
                const double x = (v - dc) * fade;
                out[i] = std::int16_t(32767.0 * x / std::sqrt(1.0 + 2.56 * x * x));
            }
            return out;
        };
        return {master(0.58, 0.27), master(1.0, 1.0)};
    }
};

constexpr unsigned takes = 4;
using Bank = std::array<Pair, 4 * takes>;

const Bank& bank() {
    static const Bank sounds = []() {
        Bank result;
        for (unsigned i = 0; i < result.size(); ++i) {
            const auto cue = BreakCue(i / takes);
            Synth s(Rate *
                        (cue == BreakCue::Metal   ? 16
                         : cue == BreakCue::Glass ? 17
                                                  : 20) /
                        10,
                    0x1a9f21u + i * 0xb5297a4du);
            switch (cue) {
                case BreakCue::Timber:
                    s.timber();
                    break;
                case BreakCue::Glass:
                    s.glass();
                    break;
                case BreakCue::Masonry:
                    s.masonry();
                    break;
                case BreakCue::Metal:
                    s.metal();
                    break;
            }
            result[i] = s.finish();
        }
        return result;
    }();
    return sounds;
}
}

void prepare() {
    (void)bank();
}

PCM render(BreakCue cue, double speed, std::uint32_t seed) {
    if (!std::isfinite(speed) || speed <= 0.0 || cue > BreakCue::Metal)
        return {};
    const Pair& p = bank()[unsigned(cue) * takes + (seed ^ (seed >> 16)) % takes];
    const int w = int(std::clamp((speed - 7.0) / 13.0, 0.0, 1.0) * 256.0 + 0.5);
    PCM out(p.light.size());
    for (std::size_t i = 0; i < out.size(); ++i)
        out[i] = std::int16_t((p.light[i] * (256 - w) + p.heavy[i] * w) / 256);
    return out;
}
}
