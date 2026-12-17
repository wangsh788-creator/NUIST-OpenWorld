#pragma once
#include "CampusSim.h"

// All timers advance in played seconds. The game does not inspect the wall
// clock, device identifiers or network. The local phone simulates a scan.
namespace nl {
#include "ReturnTrip.inl"

struct BikeStatus {
    double battery = 100, borrowed = 0, rest = 0, ride = 0;
    bool active = false;
    bool knownFlat = false; // Session-only observations. The v1 save format stays unchanged.
};

struct BikeFleet {
    static constexpr int own = 1;
    static constexpr V pickup{-1348.1, 430.2}, gate{-1353.2, 400.4}, rack{-1365.0, 390.0};
    FenceToss toss;
    bool wallRoute = false;
    Pose wallGoal{};
    int stage = 0, scanned = -1, pending = -1, event = 0, previous = -1;
    double risk = 0, nextCheck = 75, nextRental = 22, grace = 0;
    unsigned random = 219367;
    std::vector<BikeStatus> slots;
    std::vector<V> racks;
    void init(Run& sim);
    int normalizeCampus(Run& sim);

    bool recovering(int id) const { return id == own && (stage == 1 || stage == 2); }

    bool allowed(const Run& sim, int id) const;
    void tick(Run& sim, double dt, bool away = false);
    void before(Run& sim, Commands& keys);
    void departed(Run& sim, int id);
    const char* interact(Run& sim, int id);
    const char* choose(Run& sim, int kind, bool summon, double yaw, int preferred = -1);
    const char* scan(Run& sim, int id, bool unlock);

    bool valid(int id) const { return id >= 0 && id < int(slots.size()) && slots[id].active; }

    bool rented(int id) const { return valid(id) && id != own && slots[id].borrowed > 0; }

    bool onQuest() const { return stage > 0 && stage < 4; }

    bool crossing(const Run& sim) const {
        return valid(sim.driving) && (sim.escort >= 0 || (sim.driving == own && stage == 2) ||
                                      (!sim.unrestricted && sim.driving == sim.returnBike));
    }

    bool pushing(const Run& sim) const { return crossing(sim) && !sim.forcing; }

    bool returning(const Run& sim) const { return sim.driving == own && stage == 2; }

    int timingPost(const Run& sim) const;
    enum class Slip {
        Unavailable,
        Align,
        Caught,
        Moving
    };
    Slip trySlip(Run& sim);
    bool mayToss(const Run& sim) const;
    bool routeToFence(const Run& sim);
    bool beginToss(Run& sim);
    bool releaseToss(Run& sim);
    void advanceToss(Run& sim, double dt);
    bool canRush(const Run& sim, int post, bool sandbox) const;
    bool forceEntry(Run& sim, int post, bool sandbox);
    int startEntry(Run& sim, int post, bool shared, bool sandbox);
    void cancelEntry(Run& sim);

    bool hasPermit(int id) const { return valid(id) && id != own; }

    bool canRegister(const Run& sim, int post) const;
    bool registerWalk(Run& sim, int post);
    bool legal(const Run& sim) const;

    bool knownEmpty(int id) const {
        return valid(id) && id != own && (scanned == id || slots[id].knownFlat) && charge(id) <= 0.0;
    }

    bool selectable(const Run& sim, int id) const;  // Can be marked on the map, even from afar.
    bool canInteract(const Run& sim, int id) const; // An available bike physically in reach.
    int interactionTarget(const Run& sim, int preferred = -1) const; // Bikes, sedans and shuttles.
    int nearest(const Run& sim, int except = -1, int preferred = -1) const;
    V goal(const Run& sim) const;

    double charge(int id) const { return valid(id) ? slots[id].battery : 0.0; }

    int count(bool used) const;
    std::string encode() const;
    bool decode(const std::string& str, const Run& sim);

private:
    bool findToss(const Run& sim, int id, Pose start, FenceToss& plan, bool seek) const;
    Vehicle original;
    std::vector<Pose> docks;
    void replenish(Run& sim);
    double rand01();
    bool tow(Run& sim);
    bool canStand(const Run& sim, int ignore, V pos, double ang, double h, bool recovery = false) const;
    bool bring(Run& sim, int id, double yaw);
    const char* mount(Run& sim, int id);
    bool inRange(const Run& sim, int id) const;
};
}
