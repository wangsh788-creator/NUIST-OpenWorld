#pragma once
#include "SportsHall.h"
#include "OutdoorCourt.h"

// All courts use one local solver. Only the pose, view angle and
// projection to the avatar, ball and shadow depend on the court's site.
namespace nl {
struct CourtVector {
    double x = 0, y = 0, h = 0;

    V xy() const { return {x, y}; }

    CourtVector operator+(CourtVector d) const { return {x + d.x, y + d.y, h + d.h}; }

    CourtVector operator-(CourtVector d) const { return {x - d.x, y - d.y, h - d.h}; }

    CourtVector operator*(double k) const { return {x * k, y * k, h * k}; }

    double dot(CourtVector d) const { return x * d.x + y * d.y + h * d.h; }

    CourtVector cross(CourtVector d) const { return {y * d.h - h * d.y, h * d.x - x * d.h, x * d.y - y * d.x}; }

    double len() const { return std::sqrt(dot(*this)); }

    Pose world() const { return {hall::court(x, y), h, 0.0}; }
};

struct CourtBallState {
    CourtVector p, v, spin;
    CourtVector rotation;
    double scalar = 1.0; // Quaternion in the court frame, integrated from spin.
    void rotate(double dt);
};

struct CourtPlay {
    enum class Phase {
        Off,
        Ready,
        Charging,
        Lifting,
        Flight,
        Pass
    };
    enum class Result {
        Pending,
        Swish,
        Bank,
        RimIn,
        Short,
        Long,
        Left,
        Right,
        RimOut
    };
    enum class Contact {
        Floor,
        Board,
        Rim,
        Frame
    };
    // sports.py uses a 21 mm wide, 23 mm high ring with its base at G+3.035.
    static constexpr double radius = 0.1195, gravity = 9.81, deck = 0.062;
    static constexpr double goalY = 12.425, goalH = 0.055 + 3.035 + 0.023 * 0.5;
    static constexpr double ringR = 0.243 - 0.021 * 0.5, wire = 0.0115;
    static constexpr double interval = 1.0 / 480.0, riseTime = 80.0 * interval, ramp = 1.2;
    // A practice pace clock, with no shot penalty. It advances only while
    // the player holds the ball, on the same fixed ticks as the shot.
    static constexpr int ticksPerSecond = int(1.0 / interval + 0.5);
    int heldTicks = 0;

    int shotSeconds() const { return 24 - heldTicks / ticksPerSecond; }

    static CourtVector hoop(int side) { return {0.0, side * goalY, goalH}; }

    static int worth(V pos, int side);
    int courtId = -1; // -1 is the sports hall

    bool outdoors() const { return courtId >= 0; }

    static bool available(Pose p) { return hall::floor(p) || outdoor::index(p) >= 0; }

    bool within(Pose p) const { return outdoors() ? outdoor::index(p) == courtId : hall::floor(p); }

    double angle() const { return outdoors() ? outdoor::position(courtId).angle : hall::angle; }

    double offsetH() const { return outdoors() ? outdoor::position(courtId).deck - deck : 0.0; }

    V relative(V p) const { return outdoors() ? outdoor::relative(courtId, p) : hall::relative(p); }

    Pose world(CourtVector at) const {
        if (!outdoors())
            return at.world();
        return {outdoor::court(courtId, at.x, at.y), at.h + offsetH(), 0.0};
    }

    static double heading(V dir, double a = hall::angle) { return turn(std::atan2(dir.x, dir.z) - a); }

    static double faceBasket(Pose at, double yaw);
    static CourtVector hand(double set, double extension, bool female);

    struct Delivery {
        CourtVector start, velocity;
        double time = 0;

        CourtVector at(double t) const {
            return start + velocity * t - CourtVector{0.0, 0.0, gravity * t * t * 0.5};
        }
    };

    struct Sound {
        double level = 0, pitch = 1.0;
        bool swish = false;
    };

    Phase phase = Phase::Off;
    Result result = Result::Pending;
    CourtBallState ball;
    Sound sound;
    Delivery release;
    int points = 0, attempts = 0, made = 0, streak = 0, best = 0;
    int end = 1, value = 2, award = 0, floorHits = 0, rimHits = 0, boardHits = 0;
    double yaw = 0, held = 0, power = 0, ideal = 0, window = 0, distance = 0, error = 0;
    double phaseTime = 0, age = 0, resultAge = 0;
    double dribble = 0;
    bool female = false, aligned = false, inBounds = false;

    bool active() const { return phase != Phase::Off; }

    bool ready() const { return phase == Phase::Ready; }

    bool charging() const { return phase == Phase::Charging; }

    bool inHands() const { return ready() || charging() || phase == Phase::Lifting; }

    bool planted() const {
        return charging() || phase == Phase::Lifting || (phase == Phase::Flight && age < 0.35);
    }

    bool timed() const { return std::abs(power - ideal) <= window; }

    bool playable() const { return inBounds && distance >= 1.15; }

    double scale() const { return female ? 0.937 : 1.0; }

    double set() const;
    double extension() const;
    double bend() const;
    double lift() const;
    double tracking() const;
    CourtVector carry() const;
    Delivery plan(Pose player) const;
    void begin(Pose player, double view, bool isFemale);

    void stop() {
        phase = Phase::Off;
        sound = {};
    }

    void cancel();
    void step(double dt, Pose player, double view, bool heldNow, bool tap, double speed = 0.0);
    void review(Pose player, double view, bool isFemale, int stage);

private:
    V feet{};
    double remainder = 0, lastBounce = -100.0, onGround = 0, passTime = 0, startSet = 0;
    double dribbleTime = 0, drop = 0;
    bool waitRelease = false;
    CourtVector passFrom;
    void aim(Pose player, double view);
    void handle(double dt, double speed);
    CourtVector origin(Pose player, CourtVector offset, double up) const;
    void launch();
    void physics();
    bool hit(CourtVector closest, double skin, Contact kind);
    void frame(int side);
    void finish(Result what, int side = 0);
    void returnPass(Pose player);
};
} // namespace nl
