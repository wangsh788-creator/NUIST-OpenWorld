// Included by CampusAtmosphere.cpp. All synthesis runs once during preload.
// Match ticks only select cached 24 kHz mono PCM on the game thread.
#include "FieldAudio.h"
#include "FieldSports.h"
#include <algorithm>
#include <cmath>

namespace nl::fieldaudio {
namespace {
using breakaudio::PCM;
using breakaudio::Rate;
constexpr double step = 6.283185307179586 / Rate;

struct Shape {
    int ms;
    unsigned takes;
    double rms;
};

constexpr Shape shapes[] = {{204, 4, 0.094}, {386, 3, 0.077}, {174, 4, 0.091}, {223, 3, 0.092},
                            {330, 3, 0.086}, {153, 2, 0.085}, {104, 3, 0.104}, {187, 1, 0.099},
                            {113, 5, 0.093}, {325, 1, 0.085}, {435, 1, 0.081}};
static_assert(std::size(shapes) == unsigned(Cue::Size));

struct Voice {
    std::vector<double> air;
    std::uint32_t rng;

    Voice(int ms, std::uint32_t seed) : air(ms * Rate / 1000), rng(seed) {}

    double pick(double lo, double hi) {
        rng = 1664525u * rng + 1013904223u;
        return lo + (hi - lo) * (double(rng >> 8) / 16777216.0);
    }

    // An acoustic mode with an optional short bend as the ball springs back.
    void mode(double at, double hz, double strength, double decay, double bend = 0.0, double attack = 0.0013) {
        const double rise = std::exp(-1.0 / (attack * Rate)), fall = std::exp(-1.0 / (decay * Rate));
        const double relax = std::exp(-1.0 / (0.010 * Rate));
        double phase = 0.0, edge = 1.0;
        const int first = int(at * Rate), last = std::min(int(air.size()), first + int(decay * Rate * 7.0));
        for (int i = first; i < last; ++i) {
            air[i] += strength * (1.0 - edge) * std::sin(phase);
            phase += step * hz * (1.0 + bend);
            bend *= relax;
            strength *= fall;
            edge *= rise;
        }
    }

    // Band-limited bursts for fabric, blades of grass and the goal net.
    void brush(double at, double lo, double hi, double strength, double decay, double attack = 0.0009) {
        const double l = 1.0 - std::exp(-step * lo), h = 1.0 - std::exp(-step * hi);
        const double rise = std::exp(-1.0 / (attack * Rate)), fall = std::exp(-1.0 / (decay * Rate));
        double edge = 1.0, x = 0.0, y = 0.0, z = 0.0;
        const int first = int(at * Rate), last = std::min(int(air.size()), first + int(decay * Rate * 7.0));
        for (int i = first; i < last; ++i) {
            x += h * (pick(-1.0, 1.0) - x);
            y += h * (x - y);
            z += l * (y - z);
            air[i] += strength * (1.0 - edge) * (y - z);
            strength *= fall;
            edge *= rise;
        }
    }

    void note(double at, double hz, double strength, double decay) {
        mode(at, hz, strength, decay, 0.013, 0.004);
        mode(at + 0.001, hz * 2.006, strength * 0.17, decay * 0.57, 0.002, 0.002);
        mode(at + 0.002, hz * 3.024, strength * 0.054, decay * 0.38);
        brush(at, 720.0, 2680.0, strength * 0.18, 0.011);
    }

    void play(Cue cue, unsigned take) {
        const double pitch = pick(0.966, 1.035);
        switch (cue) {
            case Cue::Kick:
                // Boot scuff ahead of a brief, taut skin slap and dropping cavity tone.
                brush(0.0, 420.0, 2480.0, 0.54, 0.013, 0.003);
                mode(0.005, 98.0 * pitch, 1.04, 0.043, 0.92);
                mode(0.004, 216.0 * pitch, 0.61, 0.037, 0.34);
                mode(0.005, 333.0 * pitch, 0.33, 0.024, 0.24);
                mode(0.005, 547.0 * pitch, 0.19, 0.014, 0.11);
                brush(0.004, 240.0, 3770.0, 1.43, 0.010);
                brush(0.013, 960.0, 3150.0, 0.34, 0.027);
                break;
            case Cue::Post:
                // Short contact followed by beating modes of the hollow frame.
                mode(0.0, 124.0 * pitch, 0.97, 0.032, 0.58);
                brush(0.0, 285.0, 3890.0, 1.17, 0.014);
                mode(0.002, 292.0 * pitch, 0.59, 0.086);
                mode(0.001, 561.0 * pitch, 0.52, 0.101);
                mode(0.003, 567.0 * pitch, 0.24, 0.090);
                mode(0.001, 919.0 * pitch, 0.31, 0.075);
                mode(0.001, 1427.0 * pitch, 0.16, 0.055);
                mode(0.0, 2240.0 * pitch, 0.075, 0.023);
                break;
            case Cue::Turf:
                mode(0.0, 81.0 * pitch, 1.09, 0.032, 0.49);
                mode(0.001, 164.0 * pitch, 0.47, 0.022, 0.32);
                mode(0.001, 284.0 * pitch, 0.22, 0.021, 0.14);
                brush(0.0, 140.0, 1240.0, 0.85, 0.024);
                brush(0.005, 970.0, 3450.0, 0.57, 0.017);
                brush(0.021, 670.0, 1990.0, 0.34, 0.026, 0.007);
                break;
            case Cue::Glove: {
                // Two soft pads close slightly out of phase, then fabric folds.
                const double second = pick(0.014, 0.020);
                mode(0.0, 172.0 * pitch, 0.75, 0.026, 0.36);
                mode(0.001, 363.0 * pitch, 0.42, 0.021, 0.2);
                brush(0.0, 315.0, 3450.0, 1.84, 0.013);
                mode(second, 137.0 * pitch, 0.55, 0.035, 0.22);
                mode(second, 296.0 * pitch, 0.32, 0.019, 0.17);
                brush(second, 285.0, 2470.0, 2.06, 0.017);
                brush(second + 0.011, 490.0, 1510.0, 0.86, 0.043, 0.009);
                break;
            }
            case Cue::Net:
                // Cloth-like pull, then short ripples along the tensioned cords.
                mode(0.003, 183.0 * pitch, 0.35, 0.039, 0.64);
                brush(0.0, 150.0, 1920.0, 1.56, 0.071, 0.007);
                brush(0.008, 680.0, 3900.0, 0.83, 0.041, 0.004);
                for (int k = 0; k < 13; ++k) {
                    const double at = 0.009 + 0.014 * k + pick(-0.004, 0.004), weight = 1.0 - 0.058 * k;
                    mode(at, pick(288.0, 690.0), pick(0.08, 0.18) * weight, 0.019, 0.15);
                    brush(at, 770.0, 3410.0, 0.91 * weight, 0.011);
                }
                brush(0.082, 270.0, 1510.0, 0.76, 0.048, 0.016);
                break;
            case Cue::Ready:
                // A soft roll when placing the ball. No whistle on free play.
                brush(0.0, 160.0, 1410.0, 1.26, 0.031, 0.004);
                mode(0.008, 133.0 * pitch, 0.46, 0.028, 0.25);
                mode(0.011, 221.0 * pitch, 0.25, 0.023, 0.22);
                brush(0.038, 610.0, 2020.0, 0.41, 0.029, 0.006);
                break;
            case Cue::Tick:
                note(0.0, 392.0 + take * 24.0, 0.82, 0.025);
                mode(0.001, 972.0, 0.2, 0.011);
                break;
            case Cue::Start:
                // A single pitched electronic start signal, above the count-in.
                mode(0.0, 881.0, 0.78, 0.063, -0.22, 0.003);
                mode(0.001, 1762.0, 0.105, 0.042, -0.22, 0.002);
                brush(0.0, 480.0, 2130.0, 0.24, 0.009);
                break;
            case Cue::Split: {
                constexpr double pitches[] = {493.88, 587.33, 659.26, 739.99, 880.0};
                note(0.0, pitches[take], 0.85, 0.029);
                break;
            }
            case Cue::Finish:
                note(0.0, 523.25, 0.72, 0.069);
                note(0.100, 659.26, 0.86, 0.078);
                break;
            case Cue::Best:
                note(0.0, 523.25, 0.71, 0.066);
                note(0.083, 659.26, 0.76, 0.068);
                note(0.165, 783.99, 0.84, 0.092);
                break;
            case Cue::Size:
                break;
        }
    }

    PCM finish(double target) {
        // Gentle low-pass, DC removal and short endpoint ramps. Limit peak
        // independently from RMS so two voices leave room for steps and speech.
        double dc = 0.0, smooth = 0.0, sum = 0.0, peak = 0.0;
        for (std::size_t i = 0; i < air.size(); ++i) {
            smooth += 0.68 * (air[i] - smooth);
            dc += 0.006 * (smooth - dc);
            const double fade = std::min({1.0, double(i) / 32.0, double(air.size() - 1 - i) / 522.0});
            air[i] = (smooth - dc) * fade;
            peak = std::max(peak, std::abs(air[i]));
            sum += air[i] * air[i];
        }
        const double scale =
            std::min(0.56 / std::max(peak, 1.0e-7), target / std::sqrt(std::max(sum, 1.0e-9) / air.size()));
        PCM out(air.size());
        for (std::size_t i = 0; i < out.size(); ++i)
            out[i] = std::int16_t(air[i] * scale * 32767.0);
        return out;
    }
};

using Bank = std::array<std::array<PCM, 5>, unsigned(Cue::Size)>;

const Bank& bank() {
    static const Bank clips = []() {
        Bank result;
        for (unsigned index = 0; index < result.size(); ++index) {
            const auto shape = shapes[index];
            for (unsigned take = 0; take < shape.takes; ++take) {
                Voice layer(shape.ms, 0x48ed131u + index * 0x57ad49u + take * 0x18b95d53u);
                layer.play(Cue(index), take);
                result[index][take] = layer.finish(shape.rms);
            }
        }
        return result;
    }();
    return clips;
}

Event countIn(double wait) {
    const unsigned beat = wait > 2.0 ? 0u : wait > 1.0 ? 1u : 2u;
    return {Cue::Tick, 0.237, beat};
}
}

void prepare() {
    (void)bank();
}

const breakaudio::PCM& clip(Cue cue, unsigned take) {
    static const breakaudio::PCM silent;
    if (cue >= Cue::Size)
        return silent;
    return bank()[unsigned(cue)][take % shapes[unsigned(cue)].takes];
}

Event opening(const sports::Match& match) {
    if (!match.active())
        return {};
    return match.pending() ? countIn(match.wait) : Event{Cue::Ready, 0.218, unsigned(match.venue())};
}

Events events(const sports::Match& match, sports::Phase before) {
    Events out;
    if (!match.active())
        return out;
    const auto& p = match.pulse;
    auto push = [&](Event e) {
        if (out.count < out.hits.size())
            out.hits[out.count++] = e;
    };
    if (p.finish) {
        push({p.record ? Cue::Best : Cue::Finish, 0.325});
        return out;
    }
    if (p.step) {
        push(match.pending() ? countIn(match.wait) : Event{Cue::Start, 0.316});
        return out;
    }
    if (p.point && !p.kick)
        push({Cue::Split, 0.211, unsigned(std::max(match.passed, 1) - 1)});
    if (!match.soccer())
        return out;

    const unsigned take = unsigned(match.taken) + unsigned(match.venue());
    const double power = std::clamp(match.power, 0.0, 1.0);
    if (p.kick)
        push({Cue::Kick, 0.225 + 0.165 * power, take});
    // Save uses a synthetic bounce on the first settled frame. Preserve
    // actual rebounds in subsequent frames even while the verdict stays Save.
    const bool caught = before != sports::Phase::Settled && match.phase == sports::Phase::Settled &&
                        match.call == sports::Call::Save;
    // A low frame rate can merge a kick, a deflection and a goal. Keep
    // the verdict audible when there is room for only one more strike.
    if (p.wood && (!p.kick || (!p.net && !caught)))
        push({Cue::Post, 0.364, take});
    if (caught)
        push({Cue::Glove, 0.381, take});
    else if (p.net)
        push({Cue::Net, 0.403, take});
    else if (!p.wood && p.bounce > 0.0 && std::isfinite(p.bounce)) {
        const double hit = std::min(p.bounce, 1.0);
        push({Cue::Turf, 0.088 + 0.211 * hit, take + unsigned(11.0 * hit)});
    }
    return out;
}

double level(Event event, double volume, bool announcement) {
    if (event.cue >= Cue::Size || !std::isfinite(volume) || !std::isfinite(event.gain) || event.gain <= 0.0)
        return 0.0;
    return std::clamp(volume, 0.0, 1.0) * std::min(event.gain, 0.41) * (announcement ? 0.30 : 1.0);
}
}
