#include "TestAvatar.h"
#define NL_POSTURE_TEST 1
#include "AvatarPose.inl"
#include "AvatarHand.h"
using namespace nl::avatar;

static Rotation interpolate(Rotation a, Rotation b, double f) {
    if (f >= .999999)
        return b;
    if (f <= .000001)
        return a;
    const auto d = a.inverse() * b;
    const double angle = std::acos(nl::clamp((d.x.x + d.y.y + d.z.z - 1.) * .5, -1., 1.));
    Vec axis{d.y.z - d.z.y, d.z.x - d.x.z, d.x.y - d.y.x};
    if (axis.len() < 1.e-8)
        return f > .5 ? b : a;
    return a * Rotation::turnAxis(axis.unit(), angle * f);
}

static Vec vectorOf(nl::avatar::P p) {
    return {p.f, p.r, p.z};
}

static bool peace(TestRig& actor) {
    for (auto& piece : actor.pieces)
        if (piece.bone == "foreArmR" && piece.paint == "skin") {
            auto& hand = piece.mesh;
            std::vector<float> p, n;
            if (!photoHand(hand.xyz.data(), hand.norm.data(), int(hand.count()), int(hand.index.size()),
                           actor.female(), p, n))
                return false;
            if (p.size() != hand.xyz.size() || n.size() != p.size())
                return false;
            for (size_t i = 0; i < 74 * 3; ++i)
                if (p[i] != hand.xyz[i])
                    return false;
            for (size_t i = 0; i < n.size(); i += 3) {
                const auto len = Vec{n[i], n[i + 1], n[i + 2]}.len();
                if (!std::isfinite(len) || std::abs(len - 1.) > .0003)
                    return false;
            }
            hand.xyz = std::move(p);
            hand.norm = std::move(n);
            return true;
        }
    return false;
}

static void posture(TestRig& actor, const Posture& p, int mode = 0, double alpha = 1.) {
    const auto rot = [&](const std::string& key, Angles angles, double amount) {
        auto& old = actor.bones.at(key).local.rot;
        old = interpolate(old, Rotation::Euler(angles.pitch, angles.roll, angles.yaw), amount);
    };
    if (p.legs > 0)
        actor.Offset("torso", vectorOf(p.shift));
    rot("torso", p.torso, p.body);
    rot("head", p.head, p.body);
    for (int n = 0; n < 2; ++n) {
        const auto& l = p.limbs[n];
        const std::string side = n ? "R" : "L";
        if (p.legs > 0) {
            actor.Offset("thigh" + side, vectorOf(l.shift));
            rot("thigh" + side, l.thigh, p.legs);
            rot("shin" + side, l.shin, p.legs);
            rot("foot" + side, l.foot, p.legs);
        }
        const auto foot = actor.pose("foot" + side);
        const auto up = foot.rot.inverse().move(Z);
        const auto dz = footLift(up.x, up.y, up.z, foot.p.z, actor.female());
        if (dz > .001)
            actor.Offset("thigh" + side, vectorOf(l.shift) + Z * dz);
        if (l.arm <= 0)
            continue;
        auto& upper = actor.bones.at("upperArm" + side).local.rot;
        auto& lower = actor.bones.at("foreArm" + side).local.rot;
        const auto startA = upper, startB = lower;
        auto target = l.hand;
        double weight = l.arm;
        if (handPath(mode)) {
            const auto old = actor.pose("foreArm" + side).at(actor.palm(n ? 1 : -1));
            target = reachPath({old.x, old.y, old.z}, target, mode, l.arm);
            weight = ease(alpha * 4.);
        }
        actor.Reach(n ? 1 : -1, vectorOf(target), vectorOf(l.pole));
        upper = interpolate(startA, upper, weight);
        lower = interpolate(startB, lower, weight);
    }
}

struct Range {
    double low = 1000., high = -1000., front = -1000., rear = 1000., width = 0., eyemin = 1000.,
           eyemax = -1000.;
    double when = 0.;
    std::string bone, wide;

    void capture(const TestRig& body, double alpha, bool pack) {
        for (const auto& part : body.pieces) {
            if (part.bone == "bag" && !pack)
                continue;
            const auto w = body.pose(part.bone);
            for (unsigned j = 0; j < part.mesh.count(); ++j) {
                Vec p = w.at(decode(part.mesh, j));
                if (p.z < low) {
                    low = p.z;
                    bone = part.bone;
                    when = alpha;
                }
                if (std::abs(p.y) > width) {
                    width = std::abs(p.y);
                    wide = part.bone;
                }
                high = std::max(high, p.z);
                front = std::max(front, p.x);
                rear = std::min(rear, p.x);
            }
        }
        const auto eye = body.pose("head").at(Vec{8., 0., 14.2} * (body.female() ? .937 : 1.));
        eyemin = std::min(eyemin, eye.z);
        eyemax = std::max(eyemax, eye.z);
    }

    void report() const {
        std::cout << " z " << low << ".." << high << " " << bone << "@" << when << " x " << rear << ".."
                  << front << " y " << width << wide << " eye " << eyemin << ".." << eyemax;
    }
};

int main() {
    constexpr int w = 282, h = 248;
    Render sheet(w * 4, h * 2, 1., {.2, 1., .2}, {});
    Render detail(864, 458, 1., {.2, 1., .2}, {});
    std::cout.setf(std::ios::fixed);
    std::cout.precision(2);
    for (bool female : {false, true}) {
        TestRig body(female ? "female" : "male");
        for (int mode = 1; mode <= 7; ++mode) {
            Range end, transit;
            const bool moving = mode <= 2;
            for (int i = 0; i <= 50; ++i) {
                const double t = i / 50.;
                for (double speed : {0., 1.89}) {
                    if (!moving && speed > 0)
                        continue;
                    const double phase = t * tau;
                    body.walk(phase, speed, t * 3.2);
                    posture(body, solve(mode, 1., phase, speed, t * 3.2, t * 3.2, female));
                    end.capture(body, 1., false);
                    body.walk(.87, speed, t * .8);
                    posture(body, solve(mode, t, .87, speed, t * .8, t * .8, female), mode, t);
                    transit.capture(body, t, false);
                }
            }
            std::cout << (female ? "F" : "M") << mode;
            end.report();
            std::cout << " transition " << transit.low << " " << transit.bone << "@" << transit.when << "\n";
            if (mode == 6) {
                TestRig sign(body.name);
                if (!peace(sign))
                    return 3;
                sign.walk(0, 0, 1.33);
                posture(sign, solve(mode, 1., .83, 0., 1.33, 1.33, female));
                Render close(432, 458, .525, {.126, 1., .04}, {.086, 0., female ? 1.468 : 1.58});
                sign.render(close, false);
                for (int y = 0; y < 458; ++y)
                    for (int x = 0; x < 432; ++x)
                        detail.canvas[y * 864 + x + (female ? 432 : 0)] = close.canvas[y * 432 + x];
            }
            if (female && mode != 2)
                continue;
            const int cell = female ? 7 : mode - 1;
            body.walk(1.89, 0., 1.25);
            posture(body, solve(mode, 1., 1.89, female ? 1.86 : 0., 1.33, 1.33, female));
            const Vec view = (mode == 2 || mode == 1 || mode == 4) ? Vec{1., .48, .228} : Vec{.19, 1., .078};
            const double z = mode == 1 ? .615 : mode == 2 ? .334 : mode == 4 ? .59 : .99;
            const double size = mode == 1 ? 1.89 : mode == 2 ? 2.3 : mode == 4 ? 1.7 : 2.57;
            Render frame(w, h, size, view, {0., 0., z});
            if (mode == 6) {
                TestRig sign(body.name);
                if (!peace(sign))
                    return 3;
                sign.bones = body.bones;
                sign.render(frame, false);
            } else
                body.render(frame, false);
            for (int y = 0; y < h; ++y)
                for (int x = 0; x < w; ++x) {
                    const auto pixel = frame.canvas[y * w + x];
                    sheet.canvas[(y + cell / 4 * h) * sheet.width + x + cell % 4 * w] =
                        x < 1 || y < 1 ? 0x526575 : pixel;
                }
        }
    }
    sheet.save("poses");
    detail.save("photo");
    constexpr int fw = 159, fh = 181;
    Render strip(fw * 7, fh * 3, 1., {1., 0., 0.}, {});
    for (int row = 0; row < 3; ++row) {
        TestRig actor(row == 1 ? "female" : "male");
        const int mode = row == 0 ? 1 : row == 1 ? 2 : 4;
        for (int i = 0; i < 7; ++i) {
            const double t = i / 6.;
            actor.walk(.73, 0., t);
            posture(actor, solve(mode, t, .73, 0., t, t, actor.female()), mode, t);
            Render frame(fw, fh, 2.14, {1., 0., 0.}, {0., 0., 1.00});
            actor.render(frame, false);
            const int ground = int(frame.project({}).y);
            for (int y = 0; y < fh; ++y)
                for (int x = 0; x < fw; ++x) {
                    strip.canvas[(y + row * fh) * strip.width + x + i * fw] =
                        x < 1 || y < 1 || y == ground ? 0x526575 : frame.canvas[y * fw + x];
                }
        }
    }
    strip.save("transitions");
    return 0;
}
