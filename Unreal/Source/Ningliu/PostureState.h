#pragma once
#include <algorithm>
#include <cmath>

namespace nl {
// Transient simulation state. These values are not save IDs.
// 0 stand, 1 crouch, 2 crawl, 3 wave, 4 sit, 5 stretch, 6 photo, 7 look up.
enum class PostureAccess : unsigned char {
    Ready,
    NoSpace,
    NoHeadroom,
    Busy,
    Uneven
};

struct PostureShape {
    double height, fore, aft, side, seconds, pace, stride, male, female;
};

inline constexpr PostureShape postureShape(int mode) {
    switch (mode) {
        case 1:
            return {1.27, 0.51, 0.33, 0.46, 0.38, 1.54, 1.31, 1.11, 1.04};
        case 2:
            return {0.56, 1.10, 1.09, 0.54, 0.83, 0.86, 1.08, 0.35, 0.33};
        case 3:
            return {1.97, 0.48, 0.37, 0.60, 0.32, 0.0, 0.0, 0.0, 0.0};
        case 4:
            return {1.04, 0.95, 0.36, 0.40, 0.70, 0.0, 0.0, 0.84, 0.78};
        case 5:
            return {2.16, 0.51, 0.41, 0.55, 0.50, 0.0, 0.0, 0.0, 0.0};
        case 6:
            return {1.84, 0.50, 0.34, 0.55, 0.35, 0.0, 0.0, 0.0, 0.0};
        case 7:
            return {1.86, 0.42, 0.42, 0.54, 0.40, 0.0, 0.0, 0.0, 0.0};
        default:
            return {1.73, 0.287, 0.287, 0.287, 0.0, 0.0, 0.0, 0.0, 0.0};
    }
}

inline constexpr bool mobilePosture(int mode) {
    return mode == 1 || mode == 2;
}

inline constexpr bool lowPosture(int mode) {
    return mobilePosture(mode) || mode == 4;
}

// Probe the entire elongated body, including the hips and the feet. A second
// short crossbar covers shoulders and arms while waving and stretching.
template <class Check>
inline bool postureFootprint(int mode, double radius, Check&& probe, bool changing = false) {
    auto shape = postureShape(mode);
    if (mode == 1 && changing)
        shape.fore = shape.aft = 0.62;
    if (!probe(0.0, 0.0))
        return false;
    if (mode == 2 && (!probe(0.38, shape.side - radius) || !probe(0.38, radius - shape.side)))
        return false;
    auto along = [&](double span, double sign, bool lateral) {
        if (span <= radius)
            return true;
        const int steps = std::max(1, int(std::ceil((span - radius) / 0.15)));
        for (int i = 1; i <= steps; ++i) {
            const double d = sign * (span - radius) * i / steps;
            if (!(lateral ? probe(0.0, d) : probe(d, 0.0)))
                return false;
        }
        return true;
    };
    return along(shape.fore, 1.0, false) && along(shape.aft, -1.0, false) && along(shape.side, 1.0, true) &&
           along(shape.side, -1.0, true);
}

class PostureState {
    int current_ = 0, target_ = 0;
    double blend_ = 0.0, age_ = 0.0, warning_ = 0.0;

public:
    int mode() const { return current_; }

    int goal() const { return target_; }

    bool active() const { return current_ != 0; }

    bool settled() const { return current_ == target_ && (!active() || blend_ >= 1.0); }

    bool mobile() const { return settled() && mobilePosture(current_); }

    bool blocked() const { return warning_ > 0.0; }

    double alpha() const { return blend_; } // Linear. The rig and eye each smooth once.

    double elapsed() const { return age_; }

    double height() const { return settled() ? postureShape(current_).height : 1.73; }

    double eye(double normal, bool female) const {
        if (!lowPosture(current_))
            return normal;
        const auto shape = postureShape(current_);
        return normal +
               ((female ? shape.female : shape.male) - normal) * blend_ * blend_ * (3.0 - 2.0 * blend_);
    }

    void reset() { *this = {}; }

    void warn() { warning_ = 1.9; }

    void select(int target) {
        if (target < 0 || target > 7)
            return;
        target_ = target;
        warning_ = 0.0;
        if (!active()) {
            current_ = target;
            age_ = blend_ = 0.0;
        }
    }

    // A second gesture begins only after the outgoing one has fully faded.
    // Consume time left in a long frame so that blends match at low FPS.
    void advance(double seconds) {
        if (!std::isfinite(seconds) || seconds < 0.0)
            return;
        warning_ = std::max(0.0, warning_ - seconds);
        if (!active())
            return;
        if (current_ != target_) {
            const double duration = postureShape(current_).seconds;
            const double left = blend_ * duration;
            if (seconds + 1e-10 < left) {
                blend_ = std::max(0.0, blend_ - seconds / duration);
                age_ += seconds;
                return;
            }
            seconds = std::max(0.0, seconds - left);
            current_ = target_;
            age_ = blend_ = 0.0;
            if (!active())
                return;
        }
        age_ += seconds;
        blend_ = std::min(1.0, blend_ + seconds / postureShape(current_).seconds);
        if (blend_ > 1.0 - 1e-10)
            blend_ = 1.0;
    }
};
} // namespace nl
