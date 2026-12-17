#pragma once
#include "BreakAudio.h"
#include <array>

namespace nl::sports {
struct Match;
enum class Phase;
}

namespace nl::fieldaudio {
// A cue is a single mono strike. The sample bank is shared by both pitches.
enum class Cue : std::uint8_t {
    Kick,
    Post,
    Turf,
    Glove,
    Net,
    Ready,
    Tick,
    Start,
    Split,
    Finish,
    Best,
    Size
};

struct Event {
    Cue cue = Cue::Size;
    double gain = 0.0;
    unsigned take = 0;
};

struct Events {
    std::array<Event, 2> hits{};
    unsigned count = 0;

    const Event* begin() const { return hits.data(); }

    const Event* end() const { return begin() + count; }
};

void prepare();
const breakaudio::PCM& clip(Cue cue, unsigned take = 0);
Event opening(const sports::Match& match);
Events events(const sports::Match& match, sports::Phase before);
double level(Event event, double volume, bool announcement);
}
