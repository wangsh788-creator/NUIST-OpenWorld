#include "BreakAudio.inl"
#include <chrono>
#include <cstdio>
#include <limits>

using namespace nl;
using namespace nl::breakaudio;
using Clock = std::chrono::steady_clock;

double rms(const PCM& pcm, double start = 0., double end = 3., bool diff = false) {
    int i = int(start * Rate), last = std::min(int(end * Rate), int(pcm.size()));
    double energy = 0.;
    for (int j = i; j < last; ++j) {
        const double v = (pcm[j] - (diff && j ? pcm[j - 1] : 0)) / 32768.;
        energy += v * v;
    }
    return std::sqrt(energy / (last - i));
}

int main() {
    int checks = 0, errors = 0;
    auto expect = [&](bool ok, const char* label) {
        ++checks;
        if (!ok) {
            ++errors;
            std::printf("FAIL %s\n", label);
        }
    };
    auto start = Clock::now();
    prepare();
    const double startup = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    expect(render(BreakCue::Glass, 0., 0).empty(), "no speed");
    expect(render(BreakCue::Timber, std::numeric_limits<double>::quiet_NaN(), 0).empty(), "invalid speed");
    expect(render(BreakCue(255), 18., 0).empty(), "invalid cue");
    for (auto cue : {BreakCue::Timber, BreakCue::Glass, BreakCue::Masonry, BreakCue::Metal}) {
        for (unsigned seed = 0; seed < 4; ++seed) {
            const auto hard = render(cue, 22., seed), light = render(cue, 6., seed);
            expect(hard == render(cue, 22., seed), "repeat");
            expect(hard != render(cue, 22., seed + 1), "variation");
            expect(hard.size() >= Rate * 3 / 2 && hard.size() <= 2 * Rate, "duration");
            expect(hard.front() == 0 && hard.back() == 0, "endpoint");
            double peak = 0., dc = 0.;
            for (auto sample : hard) {
                dc += sample / 32768.;
                peak = std::max(peak, std::abs(sample / 32768.));
            }
            const double full = rms(hard), quiet = rms(light), middle = rms(render(cue, 14., seed));
            const double color = rms(hard, .18, 1.3, true) / rms(hard, .18, 1.3);
            const double late = rms(hard, .79, .925), tail = rms(hard, 1., 1.24);
            std::printf("cue %u take %u %4.1f -> %4.1f dBFS, peak %.3f, tilt %.3f, landing %.3f, tail %.3f\n",
                        unsigned(cue), seed, 20. * std::log10(quiet), 20. * std::log10(full), peak, color, late,
                        tail);
            expect(std::abs(dc / hard.size()) < .001, "DC");
            expect(peak > .29 && peak * 1.22 < .8, "overlap headroom");
            expect(rms(hard, 0., .012) > .06 && tail > .001, "attack and tail");
            expect(quiet < middle && middle < full && full > 1.55 * quiet, "velocity");
            if (cue == BreakCue::Timber)
                expect(late > 2. * rms(hard, .6, .74), "tree landing");
            if (cue == BreakCue::Glass)
                expect(color > .72, "bright glass");
            if (cue == BreakCue::Masonry)
                expect(color < .5, "stone");
            if (cue == BreakCue::Metal)
                expect(rms(hard, .31, .56) > .011, "ring");
        }
    }
    start = Clock::now();
    std::int64_t checksum = 0;
    for (unsigned i = 0; i < 512; ++i) {
        const auto pcm = render(BreakCue(i % 4), 7. + i % 16, i / 4);
        checksum += pcm[37 * i];
    }
    const double us = std::chrono::duration<double, std::micro>(Clock::now() - start).count() / 512.;
    std::printf("%d checks, %d failures. Preload %.2f ms, mix %.2f us, checksum %lld\n", checks, errors,
                startup, us, checksum);
    return errors ? 1 : 0;
}
