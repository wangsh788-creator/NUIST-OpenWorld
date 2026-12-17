// Included by CampusSim.h after nl::Pose. Coordinates are world metres.
// No traversal progress is serialized. A mid-motion save uses the last
// supported pose before take-off, including when the room is rotated.
enum class TraversalKind : std::uint8_t {
    None,
    Vault,
    Climb
};
enum class TraversalPhase : std::uint8_t {
    Idle,
    Reach,
    Pull,
    Cross,
    Drop,
    Retreat
};
enum class TraversalFailure : std::uint8_t {
    None,
    Headroom,
    Landing,
    TooHigh,
    TooFar,
    Busy,
    Blocked
};

struct TraversalCrossing {
    int station = -1, bank = -1, dir = 0, origin = -1;

    bool valid() const { return station >= 0 && bank >= 0 && (dir == 1 || dir == -1); }
};

struct TraversalPath {
    TraversalKind kind = TraversalKind::None;
    Pose from{}, grip{}, top{}, to{}, anchor{};
    double topLength = 0.0, duration = 0.0, riseTime = 0.0, crossTime = 0.0;
    double before = 0.0, after = 0.0, distance = 0.0, crest = 0.0;
    bool onto = false, wet = false, indoor = false;
    TraversalCrossing gate{};

    // Pose is the feet/root of the existing walker. The shoulders can turn
    // towards the hand plant before the feet cross the leading edge.
    Pose sample(double elapsed) const {
        if (elapsed <= 0.0)
            return from;
        if (elapsed >= duration)
            return to;
        const V dir = front(top.ang);
        double d = 0.0, h = 0.0, yaw = top.ang;
        if (elapsed < riseTime) {
            const double k = elapsed / riseTime;
            d = before * ease(k);
            const double a = kind == TraversalKind::Vault ? k * (2.0 - k) : 0.45 * k + 0.55 * ease(k);
            h = mix(from.h, crest, a);
            yaw = turn(from.ang + turn(top.ang - from.ang) * ease(k * 2.0));
        } else if (elapsed < riseTime + crossTime) {
            const double k = (elapsed - riseTime) / crossTime;
            d = mix(before, after, 0.64 * k + 0.36 * ease(k));
            h = crest + 0.086 * 4.0 * k * (1.0 - k);
        } else {
            const double k = (elapsed - riseTime - crossTime) / (duration - riseTime - crossTime);
            d = mix(after, distance, k * (2.0 - k));
            h = mix(crest, to.h, k * k);
        }
        return {from.p + dir * d, h, yaw};
    }
};

struct TraversalState : TraversalPath {
    static constexpr double shortRise = 1.30, maxRise = 2.22, hold = 0.14;
    TraversalPhase phase = TraversalPhase::Idle;
    TraversalFailure failure = TraversalFailure::None;
    TraversalCrossing crossing{};
    double u = 0.0, elapsed = 0.0, notice = 0.0, held = 0.0;
    double entrySpeed = 0.0, cushion = 0.0, withdraw = 0.0; // Presentation only.
    bool started = false, landed = false, armed = false;
    V approach{};

    bool active() const { return phase != TraversalPhase::Idle; }

    bool visual() const { return active() || armed || cushion > 0.0 || withdraw > 0.0; }

    Pose safePose() const { return anchor; }

    void reset() { *this = {}; }

    void frame(double dt) {
        started = landed = false;
        cushion = std::max(0.0, cushion - dt);
        withdraw = std::max(0.0, withdraw - dt);
        notice = std::max(0.0, notice - dt);
        if (notice <= 0.0)
            failure = TraversalFailure::None;
        // 'crossing' is a mailbox. The parent handles it once, then clears
        // it explicitly. Physics substeps and frame boundaries cannot eat it.
    }

    TraversalCrossing takeCrossing() {
        const auto event = crossing;
        crossing = {};
        return event;
    }

    void warn(TraversalFailure why) {
        if (why == TraversalFailure::None)
            return;
        failure = why;
        notice = 1.55;
    }

    void begin(const TraversalPath& path) {
        static_cast<TraversalPath&>(*this) = path;
        armed = false;
        u = elapsed = held = notice = 0.0;
        failure = TraversalFailure::None;
        phase = TraversalPhase::Reach;
        started = true;
    }
};
