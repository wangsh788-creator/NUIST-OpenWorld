#pragma once
#include <cstdint>
#include <vector>

namespace nl {
enum class BreakCue : std::uint8_t {
    Timber,
    Glass,
    Masonry,
    Metal
};

namespace breakaudio {
constexpr int Rate = 24000;
using PCM = std::vector<std::int16_t>;
void prepare();
PCM render(BreakCue cue, double speed, std::uint32_t seed);
}
}
