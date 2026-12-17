#define main avatarPoseSheet
#include "test_pose.cpp"
#undef main
#include "PostureState.h"

int main() {
    int issues = 0, frames = 0, checks = 0;
    std::cout.setf(std::ios::fixed);
    std::cout.precision(3);
    for (int mode = 1; mode <= 7; ++mode) {
        Range total, steady;
        double largest = 0., when = 0., swing = 0., heightExcess = -999., pitch = 0.;
        std::string where;
        for (bool female : {false, true}) {
            TestRig body(female ? "female" : "male");
            TestRig gesture = body;
            if (!peace(gesture))
                return 3;
            for (double speed : {0., .51, 1.89}) {
                if (mode != 1 && mode != 2 && speed > .01)
                    continue;
                for (int k = 0; k < 16; ++k) {
                    std::unordered_map<std::string, Vec> previous;
                    double phase = k * tau / 16.;
                    for (int i = 1; i <= 88; ++i) {
                        const double a = std::min(1., i / 80.);
                        const double time = i * .009 + .1 * k;
                        const double step = phase + time * speed * 1.7;
                        auto& actor = mode == 6 && a > .65 ? gesture : body;
                        actor.walk(step, speed, time);
                        auto goal = solve(mode, a, step, speed, time, time, female);
                        posture(actor, goal, mode, a);
                        ++frames;
                        Range range;
                        range.capture(actor, a, false);
                        total.capture(actor, a, false);
                        if (i >= 80)
                            steady.capture(actor, a, false);
                        if (mode == 2) {
                            const double gap = mix(female ? 168. : 180., 56., ease(a));
                            const double extra = range.high - gap;
                            if (extra > heightExcess) {
                                heightExcess = extra;
                                pitch = a;
                            }
                        }
                        auto testState = [&](const Vec& p, const std::string& key) {
                            if (previous.contains(key)) {
                                const double delta = (p - previous.at(key)).len();
                                if (delta > largest) {
                                    largest = delta;
                                    when = a;
                                    where = key;
                                    swing = phase;
                                }
                            }
                            previous[key] = p;
                            ++checks;
                            if (!std::isfinite(p.z + p.x + p.y))
                                ++issues;
                        };
                        for (const auto& bone : actor.bones)
                            testState(actor.pose(bone.first).p, bone.first);
                        for (const int side : {-1, 1}) {
                            const auto hand =
                                actor.pose(side < 0 ? "foreArmL" : "foreArmR").at(actor.palm(side));
                            testState(hand, side < 0 ? "palmL" : "palmR");
                        }
                    }
                }
            }
        }
        std::cout << mode << " min " << total.low << " " << total.bone << "@" << total.when << " reach "
                  << total.rear << ".." << total.front << " half width " << total.width << " " << total.wide
                  << " zMax " << total.high << " peak delta " << largest << " " << where << "@" << when
                  << " phase " << swing << " end height " << steady.high;
        if (mode == 2)
            std::cout << " height excess " << heightExcess << " @" << pitch;
        std::cout << "\n";
        const auto shape = nl::postureShape(mode);
        checks += 8;
        if (total.low < -.01 || largest > 9. || steady.high > 100. * shape.height ||
            steady.front > 100. * shape.fore || -steady.rear > 100. * shape.aft ||
            total.width > 100. * shape.side ||
            (mode != 1 && (total.front > 100. * shape.fore || -total.rear > 100. * shape.aft)) ||
            (mode == 1 && std::max(total.front, -total.rear) > 62.) || (mode == 2 && heightExcess > 0.))
            ++issues;
    }
    std::cout << checks << " checks across " << frames << " frames, " << issues << " failures\n";
    return issues ? 1 : 0;
}
