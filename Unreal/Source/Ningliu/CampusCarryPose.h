#pragma once
#include "CampusSim.h"

namespace nl::carry {
// All offsets use the rig's forward / right / up frame in centimetres.
// Angles are degrees, matching FRotator. Animations are presentation only.
struct Mount {
    double forward = 0, right = 0, up = 0, pitch = 0, yaw = 0, roll = 0, scale = 1.0;
    double mobilePitch = 0, mobileRoll = 0;
    bool worldHanging = false;
};

inline bool enabled(int item, int mode, bool arms) {
    return item >= 1 && item <= 8 && (mode == 1 || mode == 2) && !(arms && mode == 2);
}

inline Mount placement(int item, int mode, bool female, bool pack, bool first, double stride, double speed,
                       double time, double spin) {
    const double fit = female ? 0.937 : 1.0;
    const double gait = ease(speed / 3.9), phase = std::sin(stride), sway = std::cos(stride);
    const double breath = 0.64 * std::sin(time * 2.23);
    Mount a;
    if (mode == 2) {
        a.forward = pack ? -33.3 : -19.7;
        a.right = 1.0;
        a.up = 11.0;
        a.scale = 0.84;
        switch (item) {
            case 1:
                a.right = -11.0;
                a.up = -1.0;
                a.roll = 24.0;
                break;
            case 2:
                a.right = 1.0;
                a.up = 7.0;
                a.roll = 9.0;
                break;
            case 3:
                a.right = -6.0;
                a.up = 21.0;
                a.roll = 24.0;
                break;
            case 4:
                a.right = -12.0;
                a.up = -6.0;
                a.roll = 19.0;
                break;
            case 5:
                a.right = 7.0;
                a.up = 4.0;
                a.roll = -14.0;
                a.yaw = 180.0;
                a.forward -= 1.1;
                break;
            case 6:
                a.right = 4.3;
                a.up = 17.0;
                a.roll = 3.0;
                a.scale = 1.0;
                break;
            case 7:
                a.right = 13.0;
                a.up = 25.0;
                a.forward -= 3.0;
                a.scale = 0.84;
                a.roll = 26.0;
                break;
            case 8:
                a.right = -4.0;
                a.up = 4.0;
                a.roll = 9.0;
                break;
            default:
                break;
        }
        a.up *= fit;
        a.roll += breath + gait * sway * 2.31;
    } else {
        a.forward = first ? 45.3 : 33.4;
        a.right = first ? 23.1 : 33.2;
        a.up = first ? 115.0 : 108.0;
        a.pitch = first ? -5.0 : -14.0;
        a.yaw = first ? -4.0 : -17.0;
        a.roll = first ? 4.0 : 10.0;
        switch (item) {
            case 1:
                a.pitch = first ? -11.0 : -16.0;
                a.roll = first ? 7.0 : 23.0;
                a.yaw = first ? -4.0 : 5.0;
                break;
            case 2:
                a.pitch = -8.0;
                a.up = first ? 119.0 : 112.0;
                a.yaw = first ? 14.0 : 16.0;
                break;
            case 3:
                a.roll = first ? 9.0 : 19.0;
                a.pitch = first ? -14.0 : -21.0;
                break;
            case 4:
                a.up = 130.0;
                a.forward = first ? 35.2 : 21.0;
                a.right = first ? 24.6 : 23.0;
                a.pitch = first ? 5.0 : 9.0;
                a.roll = first ? -1.0 : -9.0;
                a.yaw = 0.0;
                break;
            case 5:
                a.yaw = first ? 170.0 : 13.0;
                a.pitch = first ? 7.0 : -8.0;
                a.roll = first ? -8.0 : 23.0;
                break;
            case 6:
                a.forward = first ? 48.6 : 31.0;
                a.right = first ? 27.0 : 32.7;
                a.up = first ? 133.0 : 104.0;
                a.pitch = first ? -14.0 : -4.0;
                a.roll = first ? 12.0 : 6.0;
                a.yaw = first ? -8.0 : 14.0;
                break;
            case 7:
                a.up = first ? 121.0 : 107.0;
                a.pitch = 0.0;
                a.roll = 3.0;
                a.yaw = 0.0;
                break;
            case 8:
                a.up = first ? 115.0 : 111.0;
                a.pitch = -12.0;
                a.roll = first ? 11.0 : 16.0;
                break;
            default:
                break;
        }
        const double bob = first ? 0.54 : 1.0;
        a.forward = (a.forward + phase * gait * bob * 3.9) * fit;
        a.right = (a.right + sway * gait * bob * 1.7) * fit;
        a.up = (a.up + (breath + gait * std::sin(2.0 * stride) * 1.67) * bob) * fit;
        a.pitch += bob * (breath + gait * sway * 2.64);
        a.roll += bob * (0.96 * std::sin(time * 1.71) + phase * gait * 2.12);
    }
    if (item == 5)
        a.mobileRoll = spin;
    if (item == 7) {
        a.mobilePitch = 4.32 * std::sin(time * 1.54) + (mode == 2 ? 4.8 : 1.0) + gait * 9.3;
        a.mobileRoll = 4.86 * std::sin(time * 1.18) + gait * phase * 1.7;
    }
    if (item == 2 || item == 3 || item == 4 || item == 8) {
        a.worldHanging = true;
        a.mobilePitch = -2.6 * std::cos(time * 1.52) - gait * (10.4 + phase * 5.1);
        a.mobileRoll = 2.3 * std::sin(time * 2.11) + gait * sway * 5.2;
    }
    return a;
}

struct Wheel {
    double last = -1.0, angle = 0;

    double tick(double time, double speed) {
        if (last >= 0.0 && time >= last) {
            const double rate = 89.0 + 39.0 * std::sin(1.37 * time) + 28.0 * clamp(speed, 0.0, 8.0);
            angle = std::fmod(angle + std::min(0.125, time - last) * rate, 360.0);
        }
        last = time;
        return angle;
    }
};
} // namespace nl::carry
