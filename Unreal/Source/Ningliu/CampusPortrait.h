#pragma once
#include "CampusSim.h"
#include "CampusContacts.h"

namespace nl {
// A temporary composition for the camera page. Never move the simulation,
// change a contact's actual appointment, or put staging in a saved journey.
class CompanionFrame {
public:
    enum class Result {
        Ok,
        Locked,
        Occupied,
        Unavailable
    };
    int choice = 0, animation = 0;
    Pose guest[3]{};
    V offset{};

    bool includes(int id) const { return id >= 0 && id < 3 && (choice == 4 || choice == id + 1); }

    static bool allowed(int pick, const CampusContacts& contacts, bool sandbox) {
        if (pick < 0 || pick > 4)
            return false;
        if (sandbox || pick == 0)
            return true;
        if (pick < 4)
            return contacts.entry(pick - 1).unlocked() > 0;
        for (int i = 0; i < 3; ++i)
            if (!contacts.entry(i).unlocked())
                return false;
        return true;
    }

    int gesture(int id) const {
        if (!includes(id))
            return 0;
        // The poses alternate to keep shoulders free, with room for one raised arm.
        if (animation == 1)
            return 0;
        if (animation == 2)
            return 3;
        if (animation == 3)
            return 6;
        return id == 0 ? 6 : id == 1 ? 3 : 0;
    }

    void clear() { *this = CompanionFrame{}; }

    static constexpr double separation = 1.08;

    Result arrange(int pick, const Run& run, const CampusContacts& contacts, bool sandbox) {
        if (!allowed(pick, contacts, sandbox))
            return Result::Locked;
        if (!pick) {
            clear();
            return Result::Ok;
        }
        if (!run.city || !run.onFloor || run.driving >= 0 || run.inWater ||
            !std::isfinite(run.player.ang + run.player.h + run.player.p.x + run.player.p.z) ||
            run.metro.inside() || run.metro.live())
            return Result::Unavailable;
        const auto& subject = run.player;
        const auto& city = *run.city;
        const auto lateral = right(subject.ang), fwd = front(subject.ang);
        const double stride = run.posture.mode() == 2 ? 1.27 : separation;
        // Try both sides of the subject, then step a little back. Every foot
        // placement needs solid terrain, standing room, and an unobstructed line.
        for (double retreat : {0.04, 0.29, -0.17})
            for (double side : {1.0, -1.0}) {
                CompanionFrame next;
                next.choice = pick;
                next.animation = animation;
                bool ok = true;
                for (int j = 0; j < 3; ++j) {
                    if (!next.includes(j))
                        continue;
                    const double column = pick == 4 ? (j == 0 ? -1.0 : double(j)) : 1.0;
                    const double lateralDistance = side * column * stride;
                    const V spot = subject.p + lateral * lateralDistance -
                                   fwd * (retreat - 0.112 * (std::abs(column) - 1.0));
                    const auto ground = city.ground(spot, subject.h, 0.35);
                    const double angle = turn(subject.ang - 0.072 * lateralDistance);
                    const Pose at{spot, ground.h, angle};
                    if (ground.wet || std::abs(ground.h - subject.h) > 0.16 || !run.postureFits(at, 3, true) ||
                        !run.postureFits(at, 6, true) || city.fenceBetween(subject.p, spot, subject.h) ||
                        city.cameraFraction({subject.p, subject.h + 1.1, 0.0}, {at.p, at.h + 1.1, 0.0}, 0.0) <
                            0.995) {
                        ok = false;
                        break;
                    }
                    next.guest[j] = at;
                    next.offset += (spot - subject.p) / (pick == 4 ? 4.0 : 2.0);
                }
                if (!ok)
                    continue;
                // Do not squeeze the camera through a wall when centering the group.
                const auto center = subject.p + next.offset;
                const auto defaultEye = center + fwd * (pick == 4 ? 4.93 : 3.94);
                if (city.cameraFraction({center, subject.h + 1.15, 0.0}, {defaultEye, subject.h + 1.53, 0.0},
                                        0.14) < 0.61)
                    continue;
                *this = next;
                return Result::Ok;
            }
        return Result::Occupied;
    }
};
} // namespace nl
