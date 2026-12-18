#pragma once
#include "CampusAction.h"

namespace nl {
enum class Gear {
    Empty,
    Pistol,
    Carbine,
    Launcher,
    Tank,
    Heli
};

struct Loadout {
    const char* name;
    int capacity;
    double interval, reload, speed, gravity, power;
};
inline constexpr std::array<Loadout, 6> kits{{
    {"空手", 0, 0, 0, 0, 0, 0},
    {"云雀  ·  手枪", 12, .23, 1.08, 0, 0, 0},
    {"阵风  ·  自动步枪", 30, .094, 1.56, 0, 0, 0},
    {"雷鸣  ·  RPG", 1, .64, 1.94, 66, 2.2, 1.0},
    {"岩隼  ·  坦克", 1, .82, 2.21, 116, 5.6, 1.70},
    {"海燕  ·  直升机", 8, .32, 2.74, 88, 1.75, .89},
}};

struct Rig {
    V velocity;
    double vertical = 0, pitch = 0, roll = 0, yawRate = 0;
    double turret = 0, elevation = 0, left = 0, right = 0, rotor = 0;
    bool landed = false, blocked = false;

    static bool find(const Run& sim, Pose target, bool airborne, Pose& result);
    void step(Run& sim, bool airborne, const Commands& keys, double up, double aim, double dt);
};

struct Round {
    Pose origin{}, at{};
    V velocity;
    double rise = 0, age = 0;
    Gear gear = Gear::Empty;
    bool practice = false;
};

struct Burst {
    enum Kind {
        Trace,
        Spark,
        Fireball,
        Ring,
        Pop
    } kind;
    Pose at, end;
    double age = 0, duration = 0, size = 0;
    int seed = 0;
};

struct Kite {
    Pose anchor;
    double phase = 0, down = 0, amplitude = 0;

    Pose position(double time) const;
};

struct Trigger {
    bool press = false, held = false, aim = false, reload = false;
    double climb = 0;
};

struct KitContact {
    Contact who;
    V direction;
    double impulse;
};

struct Hull {
    Pose at;
    double halfWidth, halfLength, height;
};

struct Chip {
    ShotHit spot;
    double touched;
    int count;
};

// Session-local. Neither the equipment nor its ammunition belongs to a save.
struct FreeKit {
    Gear gear = Gear::Empty;
    Rig rig;
    Trigger input;
    std::array<int, 6> magazines{0, 12, 30, 1, 1, 8};
    std::vector<Round> rounds;
    std::vector<Burst> bursts;
    std::vector<Kite> kites;
    std::vector<Contact> people;
    std::vector<Hull> traffic;
    std::vector<KitContact> touches;
    std::vector<Chip> chips;
    int impacts = 0;
    double confirmation = 0;
    const char* feedback = "";
    double rest = 0, reload = 0, recoil = 0, flash = 0, zoom = 0, shake = 0;
    double hitMarker = 0, clock = 0, contest = 0, summary = 0, range = 0;
    int points = 0, best = 0, fired = 0, strikes = 0, booms = 0, fills = 0;
    bool scope = false, oldFirst = false;
    Pose eye{};
    double pitch = 0;
    ShotHit sight{};

    bool active() const { return gear != Gear::Empty; }
    bool heli() const { return gear == Gear::Heli; }
    bool tank() const { return gear == Gear::Tank; }
    bool mounted() const { return tank() || heli(); }
    const Loadout& spec() const { return kits[int(gear)]; }
    int ammo() const { return magazines[int(gear)]; }
    double fov() const { return mix(mounted() ? 79.0 : 84.0, mounted() ? 38.0 : 57.0, zoom); }
    void select(Gear item, double yaw);
    void camera(const Run& sim, double yaw, double tilt);
    void step(Run& sim, const Commands& cmd, double tilt, double dt);
    void challenge(const Run& sim);
    void clearEffects();

private:
    void shoot(const Run& sim);
    void explode(const Run& sim, const ShotHit& hit, double power, bool practice);
    void traceActors(const Run& sim, Pose start, Pose finish, ShotHit& hit, bool practice) const;
    void contact(int index, V direction, double impulse);
    void mark(const char* text);
    void chip(const City& city, const ShotHit& hit);
    int traceKite(Pose start, Pose finish, ShotHit& hit) const;
    void pop(int index);
    void trail(Burst::Kind type, Pose a, Pose b, double duration, double size);
    void advanceRounds(const Run& sim, double dt);
};
} // namespace nl
