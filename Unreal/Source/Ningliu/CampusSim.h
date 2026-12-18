// SI units throughout the simulation. p.x is east, p.z is south, height is up.
// This module also builds with a stock C++20 compiler for deterministic route tests.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <limits>
#include <span>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include "PostureState.h"

namespace nl {
constexpr double tau = 6.2831853071795864769;
constexpr double halfTurn = tau * 0.5;

inline double clamp(double v, double a, double b) {
    return std::max(a, std::min(v, b));
}

inline double mix(double a, double b, double t) {
    return a + (b - a) * t;
}

inline double ease(double v) {
    v = clamp(v, 0, 1);
    return v * v * (3 - 2 * v);
}

inline double turn(double angle) {
    return std::remainder(angle, tau);
}

inline double approach(double a, double b, double step) {
    return a + clamp(b - a, -step, step);
}

struct V {
    double x = 0, z = 0;

    V operator+(V q) const { return {x + q.x, z + q.z}; }

    V operator-(V q) const { return {x - q.x, z - q.z}; }

    V operator*(double k) const { return {x * k, z * k}; }

    V operator/(double k) const { return {x / k, z / k}; }

    V& operator+=(V q) {
        x += q.x;
        z += q.z;
        return *this;
    }

    V& operator-=(V q) {
        x -= q.x;
        z -= q.z;
        return *this;
    }

    double dot(V q) const { return x * q.x + z * q.z; }

    double size2() const { return x * x + z * z; }

    double len() const { return std::sqrt(size2()); }

    V unit() const { return *this / std::max(0.000001, len()); }

    V cw() const { return {-z, x}; }

    double yaw() const { return std::atan2(x, -z); }
};

inline V front(double a) {
    return {std::sin(a), -std::cos(a)};
}

inline V right(double a) {
    return {std::cos(a), std::sin(a)};
}

struct Pose {
    V p;
    double h = 0, ang = 0;
};

#include "TraversalState.inl"

struct Bounds {
    V low{1e10, 1e10}, high{-1e10, -1e10};

    void expand(V p) {
        low.x = std::min(p.x, low.x);
        low.z = std::min(p.z, low.z);
        high.x = std::max(p.x, high.x);
        high.z = std::max(p.z, high.z);
    }

    bool near(V p, double d = 0) const {
        return p.x >= low.x - d && p.z >= low.z - d && p.x <= high.x + d && p.z <= high.z + d;
    }
};

struct Area {
    std::vector<V> pts;
    Bounds bounds;
    bool contains(V p) const;
    V closest(V p) const;
};

struct Solid {
    Area outline;
    double top = 0, bottom = 0;
};

struct Pole {
    V p;
    double r, top, bottom;
};

#include "TunnelProfile.inl"

struct Deck {
    V start;
    double h0;
    V end;
    double h1, width;
};

struct Step {
    Area area;
    double h;
};

struct Road {
    std::vector<V> points;
    double width = 0;
    std::string name, kind, id;
};

struct Lane {
    V a, b;
    double width;
    int road;
};

struct PointOfInterest {
    std::string name;
    V p;
    double angle;
    std::string kind;
};

struct Floor {
    double h = 0.045;
    int road = -1, tunnel = -1;
    bool wet = false, platform = false, track = false;
};

struct Halt {
    std::string name;
    V p;
    double angle, dist;
};

struct Obstacle {
    int kind, index;
};

struct FenceSpan {
    V a, b;
    bool start = false, end = false;
};

struct Entrance {
    V center;
    double radius;
};

struct GuardPost {
    V center, out, stand;
    double width;
    int gate;
    V bay{}; // centre of the two marked spaces just inside each outside post

    bool internal() const { return gate == 15; }

    bool besideCanal() const { return gate == 2; }

    static constexpr double landingWidth = 3.04, landingLength = 3.12, landingHeight = 0.087;

    V landing() const { return bay - out.cw() * 3.1; }

    bool inBay(V p) const {
        const V d = p - bay;
        return !internal() && std::abs(d.dot(out)) <= 1.72 && std::abs(d.dot(out.cw())) <= 1.66;
    }

    bool markedRoad() const { return gate < 2 || internal(); }

    static constexpr double stopLine = 3.12, cycleLane = 1.74;

    double depth(V p) const { return (p - center).dot(out); }

    double across(V p) const { return (p - center).dot(out.cw()); }

    bool nearby(V p, double reach) const {
        return std::abs(across(p)) < width + 0.35 && std::abs(depth(p)) <= reach;
    }
};

struct TicketBank {
    static constexpr double holdDistance = 1.51, readerRange = 2.16;
    V center, out;
    int station;
    double level;

    double depth(V p) const { return (p - center).dot(out); }

    double across(V p) const { return (p - center).dot(out.cw()); }

    V at(double x, double d) const { return center + out.cw() * x + out * d; }

    static constexpr double laneCenter(int lane) { return lane * 2.386; }

    static constexpr double halfWidth(int lane) { return lane == 0 ? 0.91 : 0.418; }

    static int nearest(double x) { return std::abs(x) < 1.78 ? 0 : x > 0 ? 1 : -1; }

    static bool allowed(int lane, int dir) { return lane == 0 || lane == dir; }
};

#include "BreakState.inl"

class City {
    friend struct TraversalWorld;
    friend struct ImpactSweep; // Reuse the padded spatial grid for continuous collision tests.
    using Hash = std::unordered_map<uint64_t, std::vector<Obstacle>>;
    Hash grid;
    void buildPerimeter();
    void buildTicketBanks();
    void add(V a, V b, double pad, int kind, int idx);
    const std::vector<Obstacle>& query(V p) const;
    int breakImpact(const ImpactContact& event, const Vehicle& car, bool sandbox) const;
    bool addBreak(BreakSite site, const BreakSite* saved) const;
    std::span<const int> fallenNear(V p) const;

public:
    DamageField* damage = nullptr; // Non-owning. Bind the current session after load().
    ShotHit traceShot(Pose from, Pose to) const;
    int blast(const ShotHit& hit, double power) const;
    bool restoreBreak(const BreakSite& saved) const;
    bool repairOverlap(Pose at, double radius, double half, double height) const;
    std::span<const Solid> solidParts(int index) const;
    std::span<const FenceSpan> fenceParts(int index) const;
    std::vector<Solid> blocks;
    std::vector<FenceSpan> fences;
    std::vector<Entrance> entrances;
    std::vector<TicketBank> gates;
    std::vector<GuardPost> guards;
    // Append new posts after these rather than reassigning saved escort IDs.
    // The historic arch is a landmark inside campus. It has no guard,
    // stop line, inspection prompt, collision pole or parking assignment.
    static constexpr V oldArch{-1885.576, 393.448};
    static constexpr int valleyPost = 17;

    // Version-three files reserve number 17 for a former internal desk.
    // Leave that number unused on disk and preserve the external bay as 18.
    static int savedPost(int i) { return i == valleyPost ? 18 : i; }

    static int currentPost(double key) {
        if (key == 18.0)
            return valleyPost;
        return key >= 0.0 && key < 17.0 && key == std::floor(key) ? int(key) : -1;
    }

    int checkpoint(Pose p, double reach = 7.0) const;
    V inspectionAxis(const GuardPost& post, V approach) const;
    std::vector<Pole> poles;
    std::vector<Area> ponds, sports;
    std::vector<Cut> cuts;
    std::vector<Deck> decks;
    std::vector<Step> steps;
    std::vector<Road> roads;
    std::vector<Lane> lanes;
    std::vector<PointOfInterest> labels;
    std::vector<V> line;
    std::vector<double> chain;
    std::vector<Halt> stations;
    std::array<std::vector<Pose>, 4> paths;
    bool load(const uint8_t* data, size_t size);
    // The physical fences and the two campus-only modes share a perimeter.
    // 'h' distinguishes campus tunnels from the public
    // road directly above them. The map-only overload includes the tunnels.
    bool inCampus(V p, double margin = 0) const;
    bool inCampusAt(V p, double h) const;

    bool stairAccess(V p, double h) const {
        for (const auto& c : cuts)
            if (c.stairs() && c.contains(p)) {
                if (h < -0.93 || std::abs(c.local(p).x) >= c.half)
                    return true;
            }
        return false;
    }

    bool busFits(V p, double yaw, double h = std::numeric_limits<double>::quiet_NaN()) const;
    bool scooterFits(V p, double yaw, double h) const;
    bool fenceBetween(V a, V b, double h) const;
    bool nearFence(V p, double radius, double h) const;
    int gateAt(Pose p, double reach = TicketBank::readerRange) const;
    int paidSite(Pose p) const;
    Floor ground(V p, double oldH = 0.045, double climb = 0.55) const;
    Floor footing(V p, double h, double climb = 0.43) const;
    bool resolve(V& p, double height, double radius, double tall, double lastH = 0) const;

    bool blocked(V p, double h, double r, double tall) const {
        const V a = p;
        return resolve(p, h, r, tall, h) && (p - a).size2() > 0.0000002;
    }

    Pose tunnelEye(Pose aim, Pose desired, int passage) const;
    bool covered(Pose p) const;
    double cameraFraction(Pose from, Pose to, double minD = 0.1) const;
    Pose rail(double distance, int direction = 1) const;
};

// Unreal's positive roll tilts the up vector towards the rider's right.
// Use signed lateral acceleration so the lean follows the arc even while
// rolling backwards. Steering at rest turns the fork without tipping the bike.
inline double riderBank(double yawRate, double forwardSpeed) {
    return clamp(std::atan(0.055 * yawRate * forwardSpeed), -0.45, 0.45);
}
enum class Type : int {
    Sedan = 0,
    Shuttle = 1,
    Scooter = 2
};

struct Vehicle {
    Type type = Type::Sedan;
    Pose pose, home;
    V vel;
    double spin = 0, steer = 0, speed = 0, vert = 0, roll = 0, pitch = 0, steerYaw = 0, slide = 0;
    bool braking = false, sunk = false, air = false;

    double halfWidth() const { return type == Type::Scooter ? 0.34 : type == Type::Shuttle ? 0.99 : 0.94; }

    double halfLength() const { return type == Type::Scooter ? 0.87 : type == Type::Shuttle ? 2.91 : 2.31; }

    double height() const { return type == Type::Scooter ? 1.74 : type == Type::Shuttle ? 2.76 : 1.45; }

    double axle() const { return type == Type::Scooter ? 1.158 : type == Type::Shuttle ? 3.49 : 2.742; }

    double radius() const { return type == Type::Scooter ? 0.245 : type == Type::Shuttle ? 0.341 : 0.333; }

    bool overlaps(V& p, double h, double r) const;
};
struct LifeActor;

struct Commands {
    double throttle = 0, steer = 0, view = 0;
    bool sprint = false, brake = false, jump = false;
    double speedLimit = 0;     // Optional physical cap for walking a scooter.
    bool walkRecovery = false; // Unpowered return or a one-checkpoint walk-through.
    bool allowTraversal = false, jumpHeld = false;
    const Vehicle* traversalBus = nullptr; // Borrowed for this tick only.
    std::span<LifeActor> people{},
        stationary{}; // Borrowed until tick returns, before the next population refresh.
};

// An electronic game pass. Validation arms just one lane, while the journey
// is actually registered at the crossing, never just on a button press.
struct MetroPass {
    enum State : int {
        Idle,
        Checking,
        Opening,
        Open,
        Closing
    };

    enum Response : int {
        Away,
        Accepted,
        Busy,
        WrongLane,
        WrongSide,
        Align,
        Insufficient
    };

    enum Event : int {
        None,
        Ready,
        Entered,
        Exited,
        Expired
    };

    // Fictional offline stored value, in whole game yuan. The debit is
    // committed only when passing the centre of the armed exit lane.
    static constexpr int fare = 2, credit = 20, ceiling = 200;
    int balance = credit, arrears = 0, adjustments = 0;

    bool funded() const { return arrears == 0 && balance >= fare; }

    int settle() {
        const int paid = std::min(balance, arrears);
        balance -= paid;
        arrears -= paid;
        return paid;
    }

    // Normal play. An unregistered entry still belongs to the current
    // journey, so do not charge twice when the same player taps out.
    int reconcile(bool exit) {
        if (express)
            return 0;
        adjustments = std::min(999999, adjustments + 1);
        if (exit)
            arrears = std::min(1999998, arrears + fare);
        return settle();
    }

    int topUp() {
        const int amount = std::min(credit, ceiling - balance);
        balance += amount;
        settle();
        return amount;
    }

    int origin = -1, site = -1, journeys = 0, lastOrigin = -1, lastExit = -1;
    int bank = -1, lane = 0, dir = 0, event = None;
    State phase = Idle;
    double time = 0, slide = 0;
    bool crossed = false, blocked = false, express = false; // Transient, never encoded with a journey.
    void observe(const City& city, const Pose& player);

    bool inside() const { return origin >= 0; }

    bool live() const { return phase != Idle; }

    void shut();
    void board(int from = 2);
    Response tap(const City& city, Pose player);
    void tick(const City& city, Pose player, double dt);
    void constrain(const City& city, const Pose& previous, Pose& player);
    bool validFor(const City& city, const Pose& player) const;
};

// Per-post idle animation and skill window. One simulation clock drives
// both the guard's pose and the decision, including at low frame rates.
struct Watch {
    double cycle = 0, away = 0;
    static constexpr double start = 0.672, finish = 0.909;

    bool gap() const { return cycle >= start && cycle <= finish; }
};

struct ImpactContact {
    ImpactKind kind = ImpactKind::None;
    V point, normal; // Surface position and unit normal pointing back toward the mover.
    double height = 0, speed = 0, scrape = 0; // World metres, incoming normal and tangent speeds (m/s).
    int index = -1, broken = -1;              // Original city ID and new DamageField entry, respectively.
};

struct Run {
    // Scale the driver's simulation only. HUD, saved velocity and speed limits
    // stay in instrument units. The odometer counts actual ground distance.
    static constexpr double travelScale = 1.30;
    double lastDrive = 0;
    const City* city = nullptr;
    Pose player{{-1170.5, 464.5}, 0.05, -1.39};
    PostureState posture;
    TraversalState traversal;
    Pose standingAnchor{};
    bool postureFits(const Pose& at, int mode, bool rising = false) const;
    PostureAccess canPosture(int mode) const;
    bool requestPosture(int mode);
    bool finishPosture();
    Pose getSafeSavePose() const;
    bool preparePosture(double dt, const Commands& input);
    V walking;
    double lift = 0, cadence = 0, motion = 0, metres = 0, driven = 0, skytime = 16 * 60 + 32, clockRate = 0.1;
    double impact = 0;
    ImpactContact contact; // Strongest impact of this tick, transient like 'impact'.
    bool onFloor = true, inWater = false, enteredWater = false, stairBoundary = false, busBoundary = false,
         bikeBoundary = false;
    MetroPass metro;
    bool unrestricted = false; // Only the disposable F5 copy opts in.

    void enableRoam() {
        unrestricted = metro.express = true;
        metro.shut();
        metro.blocked = false;
        metro.event = MetroPass::None;
        clearEscort();
    }

    // A temporary escort is bound to one gate and direction, not a permit.
    int guardStop = -1, escort = -1, escortSide = 0;
    // A sandbox handoff is confined to a single, short entrance apron.
    int returnPost = -1, returnBike = -1, breaches = 0;
    bool forcing = false, slipping = false;
    double rushLeft = 0, duty = 0, attention = 0;
    int alerted = -1;

    Watch watch(int post) const {
        const double loop = 7.8 + 0.48 * (post % 4);
        const double t = std::fmod(duty / loop + 0.38196601125 * post, 1.0);
        const bool held = alerted == post && attention > 0.0;
        return {held ? 0.0 : t, held ? 0.0 : ease((t - 0.586) / 0.085) * ease((0.995 - t) / 0.085)};
    }

    void clearEscort() {
        escort = -1;
        escortSide = 0;
        forcing = slipping = false;
        rushLeft = 0;
    }

    int driving = -1;
    std::vector<Vehicle> cars;
    explicit Run(const City& town);

    const Pose& focus() const { return driving < 0 ? player : cars[driving].pose; }

    bool mayRepair() const;
    // Distance to the vehicle capsule, or infinity if it cannot be reached on foot.
    double vehicleGap(int id, double reach = 2.35) const;
    int closestCar(double reach = 2.35) const;
    bool interact();
    bool interact(int id); // Exact target on foot, normal dismount when already driving.
    void place(V target, double yaw, double h = 0.05);
    void restoreVehicle();
    bool normalizeShuttles();
    void tick(double dt, const Commands& input, double rain = 0);
    void drive(double dt, const Commands& input, double rain, double elapsed = 0.0);
    void walk(double dt, const Commands& input);
};

struct S8 {
    enum Phase {
        Approaching,
        DoorsOpening,
        Waiting,
        Closing,
        Departing,
        Gone
    };

    Phase phase = Approaching;
    int direction = 1, target = 0;
    double time = 0, duration = 23, door = 0, speed = 0, position = 0, start = 0, end = 0;
    int announcement = 0;

    // The recorded 到了 syllables are 2.39 s and 1.66 s into the cues.
    double arrivalLead() const { return target == 0 ? 2.39 : 1.66; }

    const City* city = nullptr;

    explicit S8(const City& town) : city(&town) { begin(); }

    void begin(bool instant = false, int stop = 0, int dir = 1);
    void leave();
    void tick(double dt, bool rider);

    Pose car(int index = 0) const { return city->rail(position + index * 19.84 * direction, direction); }

    bool canExit() const { return door > 0.87 && phase != Closing; }

    int pathIndex() const { return target * 2 + (direction < 0 ? 1 : 0); }
};
} // namespace nl
