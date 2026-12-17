#include "TestAvatar.h"
#include "CampusCarryPose.h"
int checks = 0, errors = 0;

void test(bool pass, int line, int id = 0) {
    ++checks;
    if (!pass && ++errors <= 10)
        std::cerr << "FAIL line " << line << " item " << id << "\n";
}

#define runCheck(q) test((q), __LINE__, id)

int main() {
    constexpr int w = 226, h = 290;
    Render sheet(w * 4, h * 4, 1., {.2, 1., .2}, {});
    auto render = [&](const Mesh& m, const Transform& t, double scale, Render* viewport) {
        if (viewport)
            viewport->draw(place(m, t, scale));
    };
    double maxGrip = 0., floor = 999., head = 999.;
    nl::carry::Wheel wheel;
    test(wheel.tick(.5, 3.) == wheel.tick(.5, 4.), __LINE__);
    const auto angle = wheel.tick(.6, 2.);
    test(angle > 0. && angle == wheel.tick(.6, 4.), __LINE__);
    test(wheel.tick(.3, 4.) == angle, __LINE__);
    for (int id = -1; id < 10; ++id)
        for (int mode = -1; mode <= 3; ++mode)
            for (bool first : {false, true}) {
                const bool allowed = id >= 1 && id <= 8 && (mode == 1 || (!first && mode == 2));
                runCheck(nl::carry::enabled(id, mode, first) == allowed);
            }
    for (bool female : {false, true}) {
        TestRig actor(female ? "female" : "male");
        for (int id = 1; id <= 8; ++id)
            for (int mode : {1, 2}) {
                const bool back = mode == 2;
                Model model;
                model.build(id, back);
                for (bool first : {false, true})
                    for (bool pack : {false, true})
                        for (double speed : {0., 1.64, 6.5}) {
                            if (first && back)
                                continue;
                            for (int k = 0; k < 24; ++k) {
                                const double stride = tau * k / 24., seconds = 1.92 + stride * .64;
                                actor.walk(stride, speed, seconds);
                                const auto mount = nl::carry::placement(id, mode, female, pack, first, stride,
                                                                        speed, seconds, 22. * k);
                                const Vec target{mount.forward, mount.right, mount.up};
                                if (!back)
                                    actor.Reach(1, target, {-.43, .66, -1.});
                                const auto anchor = actor.pose(back ? "torso" : "foreArmR");
                                const auto pos = anchor.at(back ? target : actor.palm());
                                const auto basis = back ? anchor.rot : Rotation{};
                                constexpr double deg = tau / 360.;
                                const Transform root{basis * Rotation::Euler(deg * mount.pitch,
                                                                             deg * mount.roll, deg * mount.yaw),
                                                     pos};
                                const auto motion =
                                    Rotation::Euler(deg * mount.mobilePitch, deg * mount.mobileRoll, 0.);
                                const auto q = model.pivot * mount.scale;
                                const Transform mobile{mount.worldHanging ? motion : root.rot * motion,
                                                       root.at({q.y, q.x, q.z})};
                                if (!back) {
                                    maxGrip = std::max(maxGrip, (pos - target).len());
                                    runCheck((pos - target).len() < .15);
                                }
                                const bool show =
                                    !first && pack && k == 0 && speed == 0. && female == bool(id % 2);
                                const auto eye = back ? P{.422, -1., .183} : P{.62, 1., .217};
                                Render viewport(show ? w : 1, show ? h : 1, 1.96, eye, {0., 0., 1.09});
                                if (show)
                                    actor.render(viewport);
                                int inFrame = 0;
                                for (const auto* m : {&model.body, &model.trim, &model.light, &model.mobile}) {
                                    const auto& t = m == &model.mobile ? mobile : root;
                                    if (show)
                                        render(*m, t, mount.scale, &viewport);
                                    for (uint32_t i = 0; i < m->count(); ++i) {
                                        const auto at = t.at(decode(*m, i) * mount.scale);
                                        floor = std::min(floor, at.z);
                                        if (first) {
                                            const auto toEye = at - Vec{0., 0., female ? 153.5 : 165.};
                                            runCheck(toEye.len() > 12.);
                                            const auto line =
                                                Rotation::Euler(-.173, 0., 0.).inverse().move(toEye);
                                            if (std::abs(line.y) < line.x * .9 &&
                                                std::abs(line.z) < line.x * .505)
                                                ++inFrame;
                                        }
                                        if (id == 4 && !back && at.z - pos.z > 50.)
                                            head = std::min(head, at.z - (female ? 163.8 : 174.8));
                                    }
                                }
                                if (first)
                                    runCheck(inFrame > 0);
                                if (show) {
                                    const int cell = id - 1 + 8 * (mode - 1);
                                    for (int y = 0; y < h; ++y)
                                        for (int x = 0; x < w; ++x)
                                            sheet.canvas[(y + cell / 4 * h) * sheet.width + x + cell % 4 * w] =
                                                x < 1 || y < 1 ? 0x536979 : viewport.canvas[y * w + x];
                                }
                            }
                        }
            }
    }
    test(floor > 28. && head > 0., __LINE__);
    std::cout << checks << " checks, " << errors << " errors, grip=" << maxGrip
              << "cm, ground clearance=" << floor << "cm, umbrella clearance=" << head << "cm\n";
    sheet.save("carrying");
    return errors ? 1 : 0;
}
