#pragma once
#include <algorithm>
#include <array>

namespace nl::chart {
// A classroom series, independent of real forecasts and the game's clock.
// Indices 0..6 are 08:00..14:00. The average uses a centred 3-hour window.
inline constexpr std::array<int, 7> temp{{8, 10, 14, 17, 14, 13, 11}};
inline constexpr int firstHour = 8;

inline constexpr int lo(int task) {
    return task == 0 ? 0 : 1;
}

inline constexpr int hi(int task) {
    return int(temp.size()) - 1 - (task == 2 ? 1 : 0);
}

inline constexpr int initial(int task) {
    return task == 1 ? 2 : 3;
}

inline constexpr int select(int task, int index) {
    return std::clamp(index, lo(task), hi(task));
}

inline constexpr int value(int index) {
    return temp[std::clamp(index, 0, int(temp.size()) - 1)];
}

inline constexpr int delta(int index) {
    int i = select(1, index);
    return temp[i] - temp[i - 1];
}

inline constexpr double mean(int index) {
    int i = select(2, index);
    return (temp[i - 1] + temp[i] + temp[i + 1]) / 3.0;
}

inline constexpr bool covers(int task, int index, int sample) {
    return task == 2   ? (sample >= index - 1 && sample <= index + 1)
           : task == 1 ? (sample == index - 1 || sample == index)
                       : sample == index;
}

static_assert(value(initial(0)) == 17 && delta(initial(1)) == 4 && mean(initial(2)) == 15.0);
} // namespace nl::chart
