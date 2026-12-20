#pragma once
#include "FengCourt.h"
#include "TrackTrial.h"

// Deterministic sport simulation. Local x points across the field and z
// towards the north goal. Heights here are measured from the playing turf.
namespace nl::sports {
enum class Site {
    Away,
    Fengyun,
    Main,
    Straight,
    East,
    West
};
enum class Mode {
    Off,
    Free,
    Penalty,
    Weave,
    Sprint
};
enum class Phase {
    Idle,
    Countdown,
    Ready,
    Charging,
    Windup,
    Flight,
    Settled,
    Finished
};
enum class Call {
    Open,
    Goal,
    Target,
    Save,
    Post,
    Wide,
    High,
    Short,
    OffField,
    Interrupted,
    Record,
    Time
};

struct Field {
    Site site = Site::Away;
    V origin{};
    double yaw = 0.0, base = 0.0, width = 0.0, length = 0.0, bar = 0.0, post = 0.0, net = 0.0;

    V world(double x, double north) const { return origin + right(yaw) * x + front(yaw) * north; }

    V local(V p) const {
        const auto q = p - origin;
        return {q.dot(right(yaw)), q.dot(front(yaw))};
    }

    V direction(double bearing) const { return {std::sin(bearing - yaw), std::cos(bearing - yaw)}; }

    double heading(V q) const { return turn(yaw + std::atan2(q.x, q.z)); }

    bool contains(Pose p, double margin = 0.0) const;
    static Field get(Site site);
    static Site here(Pose p);
    static const char* name(Site site);
};

struct Ball {
    V p{}, velocity{};
    double height = 0.11, up = 0.0, curl = 0.0, spin = 0.0;
    static constexpr double radius = 0.11;
};

struct Keeper {
    double x = 0.0, start = 0.0, reach = 0.0, lean = 0.0, jump = 0.0, aim = 0.0;
};

struct Records {
    std::array<int, 4> penalty{};
    std::array<double, 4> weave{};
    double sprint = 0.0;
    bool restore(double first, double second, double drill1, double drill2, double dash);
    static Records fromArchive(double first, double second, double drill1, double drill2, double dash,
                               double east = 0., double west = 0., double eastDrill = 0., double westDrill = 0.);
};

struct Input {
    bool tap = false, held = false, chip = false;
    double steer = 0.0;
};

struct Pulse {
    bool kick = false, wood = false, net = false, point = false, step = false, finish = false, record = false;
    double bounce = 0.0;
};

struct Preview {
    std::array<Ball, 28> samples{};
    int count = 0;
    Call outcome = Call::Open;
};

struct Match {
    static constexpr int gates = 5, attempts = 5;
    static constexpr double interval = 1.0 / 360.0, windup = 0.097, chargeTime = 1.07;
    static constexpr double goalHalf = 3.66, gateHalf = 1.61, bonusRadius = 0.67;
    static constexpr double laneX = -38.95, startLine = -60.0, finishLine = 40.0;
    Field field{};
    Records records{};
    Mode mode = Mode::Off;
    Phase phase = Phase::Idle;
    Call call = Call::Open;
    V feet{};
    Ball ball{};
    Keeper keeper{};
    Pulse pulse{};
    std::array<double, 4> splits{};
    std::array<Call, attempts> shots{};
    int end = 1, taken = 0, goals = 0, score = 0, combo = 0, maxCombo = 0, passed = 0, lane = 0;
    double yaw = 0.0, power = 0.0, curve = 0.0, elapsed = 0.0, penalty = 0.0, clock = 0.0, wait = 0.0;
    double age = 0.0, strikeAge = 12.0, flash = 0.0, distance = 0.0, prior = 0.0;
    bool loft = false, personal = false, missedGate = false;

    bool active() const { return mode != Mode::Off; }

    bool soccer() const { return active() && mode != Mode::Sprint; }

    bool finished() const { return phase == Phase::Finished; }

    bool pending() const { return phase == Phase::Countdown; }

    bool aiming() const { return phase == Phase::Ready || phase == Phase::Charging; }

    bool planted() const;
    bool canKick() const;

    bool holding() const { return phase == Phase::Charging; }

    int venue() const {
        switch (field.site) {
        case Site::Main: return 1;
        case Site::East: return 2;
        case Site::West: return 3;
        default: return 0;
        }
    }

    double total() const { return elapsed + penalty; }

    double bestTime() const { return mode == Mode::Sprint ? records.sprint : records.weave[venue()]; }

    double runX() const { return laneX + (double(lane) - 3.5) * 1.22; }

    double paceX() const { return runX() + (lane < 4 ? 1.22 : -1.22); }

    double paceDistance() const { return clamp(elapsed * 100.0 / (prior > 0.0 ? prior : 16.35), 0.0, 100.0); }

    V gate(int i) const;
    V target() const;
    Pose startPose() const;

    Pose ballPose() const { return {field.world(ball.p.x, ball.p.z), field.base + ball.height, yaw}; }

    bool start(Pose player, double view);
    bool cycle(Pose player, double view);
    bool restart(Pose player, double view);
    void stop(Call reason = Call::Open);
    void pause();
    void prepare(Commands& commands) const;
    void tick(double dt, Pose player, double view, Input in, bool legal = true, bool grounded = true);
    Preview preview() const;

private:
    V anchor_{}, previous_{};
    double remainder_ = 0.0, budget_ = 0.0, launchYaw_ = 0.0;
    bool reset(Mode choice, Pose player, double view, int side);
    void takeBall();
    void carry(double motion);
    void updateGates(V old, V now);
    void runTrial(V old, V now, double dt);
    void launch();
    void fixed(double dt);
    void scoreShot(Call what);
    void settle();
    void finish();
    void keeperStep(double dt);
};
} // namespace nl::sports
