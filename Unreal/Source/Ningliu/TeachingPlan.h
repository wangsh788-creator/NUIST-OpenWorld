#pragma once
#include "CampusSim.h"
#include "LibraryCard.h"

namespace nl {
// Local coordinates are metres east and south of the selected wing's centre.
// The transform is shared by the collision plan, room signs, cameras and mesh.
struct TeachingSite {
    const char* name;
    V center;
    double yaw, width, depth, base, rise;
    int levels;
    double axis, apron;
    bool east;
    double landingHeight = -1.0, vestibule = 0.0;

    V world(V p) const { return center + right(yaw) * p.x - front(yaw) * p.z; }

    V local(V p) const { return {(p - center).dot(right(yaw)), -(p - center).dot(front(yaw))}; }

    V threshold(double offset = 0.0) const {
        return east ? V{width * 0.5 + offset, axis} : V{axis, depth * 0.5 + vestibule + offset};
    }

    double inward() const { return turn(yaw - (east ? tau * 0.25 : 0.0)); }

    Pose outside(double extra = 0.0) const {
        return {world(threshold(apron + extra)), landingHeight >= 0.0 ? landingHeight : base, inward()};
    }

    double displayLevel(int f) const { return f + (east ? 2 : 1); }

    bool auditorium() const { return levels == 1; }
};

inline constexpr int teachingCount = 6;
inline constexpr int librarySite = teachingCount, interiorCount = librarySite + 1;
// Site numbers are part of a saved journey. Append new teaching buildings
// after the original 55 commons, leaving their names and offsets untouched.
inline constexpr int commonsEnd = interiorCount + 55;
inline constexpr int oufangSite = commonsEnd, changwangSite = oufangSite + 1, planSites = changwangSite + 1;
const TeachingSite& teachingSite(int index);
int schoolEntrance(Pose p, double reach = 2.3);

struct PlanBox {
    V center, half;
    double height;

    bool inside(V p, double pad = 0.0) const {
        return std::abs(p.x - center.x) < half.x + pad && std::abs(p.z - center.z) < half.z + pad;
    }

    void push(V& point, double radius) const;
};
enum class RoomUse : int {
    Classroom,
    Computer,
    Weather,
    Seminar,
    Reading,
    Forum,
    Lounge
};

struct StudyRoom {
    double a, b, n, s;
    int id;
    RoomUse kind;
    double door;

    double center() const { return (n + s) * 0.5; }

    double depth() const { return s - n; }

    double width() const { return b - a; }

    int side() const { return center() > 0.0 ? 1 : -1; }

    double gallery() const { return side() > 0 ? n : s; }

    double outer() const { return side() > 0 ? s : n; }

    V lectern() const {
        return {a + 1.57, center() + side() * (kind == RoomUse::Forum ? 2.93 : depth() * 0.214)};
    }

    bool hasScreen() const { return kind != RoomUse::Reading && kind != RoomUse::Lounge; }

    bool contains(V p) const { return p.x >= a && p.x <= b && p.z >= n && p.z <= s; }

    bool laboratory() const { return kind == RoomUse::Computer || kind == RoomUse::Weather; }
};

struct StudyDesk {
    V middle;
    double width;
    int room, row, group, places;
    double top;
};

struct StudyChair {
    V p;
    int room, desk, slot, person;
};

struct ClassroomState {
    int slide = -1; // -1 is a retracted projector screen.
    bool dim = false;
};

struct TeachingPlan {
    int site = -1, level = 0, between = -1, seat = -1;
    V pos{}, beforeSeat{};
    double speed = 0.0, smoothHeight = 0.0, facing = 0.0;
    std::vector<StudyRoom> rooms;
    std::vector<PlanBox> walls, props;
    std::vector<StudyDesk> desks;
    std::vector<StudyChair> chairs;
    // Each projector and lighting switch remembers the setting when revisited.
    static constexpr int capacity = 16;
    // The 896 original roomControls digits retain their exact positions.
    std::array<ClassroomState, (interiorCount + planSites - commonsEnd) * 8 * capacity> states{};
    ClassroomState commonRoom;
    nl::library::Card card;
    bool northMingde = false;
    static constexpr double hall = 1.64, stairWidth = 4.84, start = 0.86, radius = 0.253;

    bool active() const { return site >= 0 && site < planSites; }

    bool social() const { return site >= interiorCount && site < commonsEnd; }

    bool oufang() const { return site == oufangSite; }

    bool changwang() const { return site == changwangSite; }

    bool elective() const { return oufang() || changwang(); }

    int entranceLevel() const { return elective() ? 1 : 0; }

    bool library() const { return site == librarySite; }

    bool mingde() const { return site == 1; }

    const TeachingSite& building() const { return teachingSite(site); }

    int shownLevel() const { return int(building().displayLevel(level)); }

    double base() const { return building().base + level * building().rise; }

    double innerW() const { return building().width * 0.5 - 0.22; }

    double innerD() const { return building().depth * 0.5 - 0.22; }

    double divider() const { return -innerW() + stairWidth * 0.5; }

    double stairEnd() const { return -innerW() + stairWidth; }

    double landing() const { return std::min(4.92, innerD() - 1.80); }

    V lift() const { return {divider(), -hall}; }

    V stepFoot(int direction) const { return {divider() - (direction > 0 ? 1.08 : -1.08), start - 0.43}; }

    static double tier(const StudyRoom& room, double x);
    double ground(V p) const;
    int roomAt(V p) const;

    int here() const { return roomAt(pos); }

    int closestSeat(double reach = 1.39) const;
    bool byDoor() const;
    bool byLift() const;
    bool byDesk() const;
    double seatedBearing(const StudyChair& chair) const;
    bool sit(int index);
    bool changeSeat(int step);
    bool aisleFor(int index, V& q) const;
    void stand();
    bool canStand(V p) const;
    bool restoreAisle(V& at) const;
    bool postureFits(V p, double heading, int mode, bool changing = false) const;
    PostureAccess canPosture(int mode) const;
    bool requestPosture(Run& sim, int mode);
    bool walkPosture(Run& sim, double dt, const Commands& keys, V input, double amount);

    int controlIndex(int room) const {
        return ((site >= commonsEnd ? interiorCount + site - commonsEnd : site) * 8 + level) * capacity + room;
    }

    ClassroomState& state(int room) { return social() ? commonRoom : states[controlIndex(room)]; }

    const ClassroomState& state(int room) const { return social() ? commonRoom : states[controlIndex(room)]; }

    void enter(int index, int floor = -1);
    void leave();
    void changeLevel(int floor, bool atLift = true);
    void arrange(bool connected = true);
    void sync(Run& sim) const;
    void walk(Run& sim, double dt, const Commands& keys);
    double sight(V from, V to, double startY, double endY) const;

private:
    void move(V delta);
    void furnish(int room);
};
}

#include "Commons.inl"
#include "LibraryPlan.inl"
#include "MingdePlan.inl"
#include "OufangPlan.inl"
#include "ChangwangPlan.inl"
