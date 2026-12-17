#pragma once
#include "CampusSim.h"
#include <iostream>

// Drive through the actual lane, under normal integration and steering
// limits. A straight test remains a straight run. For Wenchang track
// two separated right-hand lanes with a pure pursuit controller.
namespace passage_test {
using namespace nl;

inline void begin(const Cut& cut, Vehicle& v, double dir, double offset = .4, double advance = 1.25) {
    const double start = -dir * (cut.end() + advance);
    v.pose = {cut.at(start, dir * (cut.bent() ? 1.83 : offset)), .055, (cut.tangent(start) * dir).yaw()};
}

inline double station(const Cut& cut, const Vehicle& v, double sign) {
    return cut.local(v.pose.p).x * sign;
}

inline void steer(const Cut& cut, const Vehicle& v, double dir, Commands& cmd) {
    if (!cut.bent())
        return;
    const double ahead = clamp(2.35 + v.axle() * .68 + std::abs(v.speed) * .324, 3.5, 7.);
    V q = cut.local(v.pose.p);
    V delta = cut.at(q.x + dir * ahead, dir * 1.83) - v.pose.p;
    double target = std::atan2(2. * v.axle() * delta.dot(right(v.pose.ang)), std::max(.1, delta.size2()));
    cmd.steer = clamp(target * (1. + std::abs(v.speed) * .058) / .624, -1., 1.);
    cmd.speedLimit = 6.4;
    cmd.throttle = v.speed < 6.2 ? 1. : .24;
}

inline bool stairsRefuse(const City& city, const Cut& cut, int car, double sign) {
    Run r(city);
    r.driving = car;
    auto& v = r.cars[car];
    begin(cut, v, sign, .2, v.halfLength() + .74);
    bool stopped = false;
    for (int i = 0; i < 130; ++i) {
        Commands keys;
        keys.throttle = 1.;
        r.tick(1. / 60., keys);
        stopped |= r.stairBoundary;
    }
    double halt = station(cut, v, sign);
    for (int i = 0; i < 90; ++i) {
        Commands keys;
        keys.throttle = -1.;
        r.tick(1. / 60., keys);
    }
    return stopped && halt < -cut.end() && station(cut, v, sign) < halt - .43;
}

inline void diagnostic(const Cut& c, const Vehicle& v, int id, double sign) {
    auto q = c.local(v.pose.p);
    std::cerr << "passage " << c.form << " driver " << id << " sign " << sign << " at " << q.x << " offset "
              << q.z << " h " << v.pose.h << " direction " << v.pose.ang << " speed " << v.speed << "\n";
}
}
