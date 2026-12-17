// Portable kinematic validation against the authored male/female game meshes.
#include "TestAvatar.h"
#define NL_POSTURE_TEST 1
#include "AvatarPose.inl"
#include "CampusFootwork.h"
#include "TraversalMotion.h"
#include "VaultPose.h"
#include <cstdio>

namespace {
int checks = 0, errors = 0;

void expect(bool ok, const char* title) {
    ++checks;
    if (!ok && ++errors <= 18)
        std::fprintf(stderr, "FAIL %s\n", title);
}

Vec vec(vaultpose::Point p) {
    return {p.f, p.r, p.z};
}

Rotation euler(double p, double r = 0., double y = 0.) {
    return Rotation::Euler(p, r, y);
}

Rotation blend(Rotation a, Rotation b, double amount) {
    if (amount >= .999999)
        return b;
    if (amount <= .000001)
        return a;
    const auto d = a.inverse() * b;
    const double angle = std::acos(clamp((d.x.x + d.y.y + d.z.z - 1.) * .5, -1., 1.));
    const Vec axis{d.y.z - d.z.y, d.z.x - d.x.z, d.x.y - d.y.x};
    if (axis.len() < 1.e-8)
        return amount > .5 ? b : a;
    return a * Rotation::turnAxis(axis.unit(), angle * amount);
}

void apply(TestRig& actor, const TraversalState& state, const vaultpose::Frame& frame, double stride,
           double seconds, double speed = 0.) {
    actor.reset();
    const footwork::Request request{stride, vaultpose::gait(state, speed), seconds, 0., 1, actor.female()};
    const auto body = footwork::solve(request, footwork::targets(request));
    const auto shift =
        Vec{body.forward, body.right, body.drop} * (1. - frame.weight) + vec(frame.shift) * frame.weight;
    auto angle = [](vaultpose::Angles a) {
        return euler(a.pitch, a.roll, a.yaw);
    };
    actor.Offset("torso", shift);
    actor.bones.at("torso").local.rot =
        blend(euler(body.pitch, body.roll, body.yaw), angle(frame.torso), frame.weight);
    actor.bones.at("head").local.rot =
        blend(euler(body.nod, body.tilt, body.look), angle(frame.head), frame.weight);
    for (int n = 0; n < 2; ++n) {
        const int s = n ? 1 : -1;
        const std::string side = n ? "R" : "L";
        const auto& limb = frame.side[n];
        const auto& leg = body.limb[n];
        const auto upper = euler(0., leg.lean) * euler(leg.thigh);
        const auto knee = euler(leg.knee);
        const auto foot = (upper * knee).inverse() * euler(leg.thigh + leg.knee + leg.ankle);
        actor.Offset("thigh" + side, shift);
        actor.bones.at("thigh" + side).local.rot = blend(upper, euler(limb.upper, limb.lean), frame.weight);
        actor.bones.at("shin" + side).local.rot = blend(knee, euler(limb.knee), frame.weight);
        actor.bones.at("foot" + side).local.rot = blend(foot, euler(limb.ankle), frame.weight);
        if (state.cushion > 0. || state.armed || state.withdraw > 0.) {
            const auto sole = actor.pose("foot" + side);
            const auto up = sole.rot.inverse().move(Z);
            const auto lift = avatar::footLift(up.x, up.y, up.z, sole.p.z, actor.female());
            actor.Offset("thigh" + side, shift + Z * lift);
        }
        auto& a = actor.bones.at("upperArm" + side).local.rot;
        auto& b = actor.bones.at("foreArm" + side).local.rot;
        actor.Reach(s, vec(limb.hand), vec(limb.pole));
        a = blend(euler(leg.shoulder, leg.spread), a, frame.hands);
        b = blend(euler(leg.fore), b, frame.hands);
    }
}

TraversalState route(double rise, double width, double range = .625, bool onto = false, bool wet = false,
                     bool indoor = false) {
    const bool high = rise > TraversalState::shortRise;
    Pose origin{{0., range}, high && !indoor ? .628 : 0., 0.};
    Pose anchor{origin.p, 0., 0.};
    traversal::Probe p{origin, anchor, front(0.)};
    p.first = range;
    p.last = range + width;
    p.high = rise;
    Floor destination;
    destination.h = wet ? -1.36 : onto ? rise : 0.;
    destination.wet = wet;
    auto path = traversal::makePath(p, range + (onto ? .553 : width + .553), destination, indoor ? .245 : .286,
                                    onto, indoor);
    TraversalState state;
    state.begin(path);
    return state;
}

struct Range {
    double minZ = 1.e8, wall = 0., head = 0., height = 0., width = 0., lens = 1.e8, hand = 0., worstU = 0.;
    std::string wallPart = "", lowest = "", eyePart = "";
    int contact = 0, frames = 0;
    double normal = 0.;
    double closest = 1.e8, viewJump = 0., palmJump = 0., minEyeZ = 200.;
    vaultpose::Lens previous{};
    Vec lastPalm[2];
    bool have = false;

    void fresh() { have = false; }

    void measure(TestRig& actor, const TraversalState& state, Pose at, double stride,
                 const vaultpose::Frame& frame) {
        ++frames;
        const auto eye = vaultpose::lens(state, at, stride, actor.female());
        const auto body = vaultpose::basis(state, at);
        const Vec lensPoint = vec(vaultpose::local(body, {eye.p, eye.h, 0.}));
        const double wallWidth = state.topLength * 100. * std::cos(normal);
        const double direction = normal - body.ang;
        const double face = -at.p.z * 100., above = at.h * 100., edge = state.top.h * 100.;
        const double eyeX = eye.p.dot(front(normal)) * 100.;
        const double lensWall = std::min({eyeX, wallWidth - eyeX, edge - eye.h * 100.});
        closest = std::min(closest, -lensWall);
        minEyeZ = std::min(minEyeZ, lensPoint.z);
        if (have)
            viewJump = std::max(viewJump, 100. * std::hypot((eye.p - previous.p).len(), eye.h - previous.h));
        previous = eye;
        for (int n = 0; n < 2; ++n) {
            const auto& limb = frame.side[n];
            const auto palm = actor.pose(n ? "foreArmR" : "foreArmL").at(actor.palm(n ? 1 : -1));
            const auto p = euler(0., 0., body.ang).move(palm) + Vec{face, 0., above};
            if (have)
                palmJump = std::max(palmJump, (p - lastPalm[n]).len());
            lastPalm[n] = p;
            if (limb.plant > .997 && frame.hands > .999) {
                const auto actual = actor.pose(n ? "foreArmR" : "foreArmL").at(actor.palm(n ? 1 : -1));
                hand = std::max(hand, (actual - vec(limb.contact)).len());
                ++contact;
            }
            expect(std::abs(limb.knee) < 2.72, "natural knee arc");
        }
        for (const auto& part : actor.pieces) {
            if (part.bone == "bag" || part.bone == "glasses")
                continue;
            const bool arm = part.bone.find("Arm") != std::string::npos;
            const auto world = actor.pose(part.bone);
            for (unsigned i = 0; i < part.mesh.count(); ++i) {
                const auto p = world.at(decode(part.mesh, i));
                const double x = face * std::cos(normal) + p.x * std::cos(direction) +
                                 p.y * std::sin(direction),
                             z = p.z + above;
                const double floor = state.wet && x > state.topLength * 100. ? -136. : 0.;
                if (z - floor < minZ) {
                    minZ = z - floor;
                    lowest = part.bone;
                }
                if (arm) {
                    const auto gap = (p - lensPoint).len();
                    if (gap < lens) {
                        lens = gap;
                        eyePart = part.bone;
                    }
                }
                height = std::max(height, p.z);
                width = std::max(width, std::abs(p.y));
                const double overlap = std::min({x, wallWidth - x, edge - z});
                if (overlap > wall) {
                    wall = overlap;
                    wallPart = part.bone;
                    worstU = state.u;
                }
                if ((part.bone == "head" || part.bone == "hair") && overlap > head)
                    head = overlap;
            }
        }
        have = true;
        expect(std::isfinite(eye.h) && std::isfinite(eye.pitch) && std::isfinite(frame.eye.z), "finite camera");
    }

    void verify(const TraversalState& path) const {
        expect(minZ >= -.06, "feet clear supporting floor");
        expect(wall <= .12, "face, fingers and shoes clear lip within 1.2 mm");
        expect(head < .001, "no head penetration");
        expect(lens > 10.5 && closest > 8. && minEyeZ > 45., "protected first-person viewpoint");
        expect(height < 179. && width < 58., "symmetric rig envelope");
        expect(hand < .085, "palm remains within a millimetre of the hold");
        expect(viewJump < 12. && palmJump < 28., "continuous camera and arm path");
        if (path.top.h > .80)
            expect(contact > 0, "holds the top with a planted palm");
        if (path.top.h < .37)
            expect(contact == 0, "low step leaves hands free");
    }

    void print() const {
        std::printf(
            "  min %.2f %s wall %.2f %s @%.2f high %.2f side %.2f eye %.2f %s grip %.2f/%d near %.1f camera Δ%.1f hands Δ%.1f\n",
            minZ, lowest.c_str(), wall, wallPart.c_str(), worstU, height, width, lens, eyePart.c_str(), hand,
            contact, closest, viewJump, palmJump);
    }
};

// Project the actual palm centres through the first-person lens. A centred
// screenshot alone cannot show whether the hands entered the view on approach.
int palms(TestRig& actor) {
    int frames = 0;
    for (auto path :
         {route(1.04, .076, .577), route(.84, .68, .326, false, false, true), route(1.94, .312, .526),
          route(.735, .556, .326, false, false, true), route(1.165, .224, .68, false, true)}) {
        int both[2] = {}, touch = 0, visible = 0;
        bool middle = false;
        for (int i = 0; i <= 120; ++i) {
            path.u = i / 120.;
            path.elapsed = path.duration * path.u;
            const auto at = path.sample(path.elapsed);
            const auto frame = vaultpose::solve(path, at, .59, actor.female());
            apply(actor, path, frame, .59, path.elapsed);
            const auto view = vaultpose::lens(path, at, .59, actor.female());
            const auto origin = vec(vaultpose::local(at, {view.p, view.h, at.ang}));
            ++frames;
            for (int j = 0; j < 2; ++j) {
                const double pitch = (j ? (path.indoor ? -.29 : -.225) : -.079) + view.pitch;
                const auto cam = euler(pitch).inverse();
                bool inside = true, gripping = true;
                for (int n = 0; n < 2; ++n) {
                    const auto point = actor.pose(n ? "foreArmR" : "foreArmL").at(actor.palm(n ? 1 : -1));
                    const Vec v = cam.move(point - origin);
                    const double halfWidth = v.x * std::tan(42. * tau / 360.);
                    inside &= v.x > 10. && std::abs(v.y) < halfWidth * .965 &&
                              std::abs(v.z) < halfWidth * .965 * 9. / 16.;
                    gripping &= frame.side[n].plant > .76;
                }
                if (inside)
                    ++both[j];
                if (j && gripping) {
                    ++touch;
                    if (inside)
                        ++visible;
                }
                if (j && i == 59)
                    middle = inside;
            }
        }
        expect(both[0] >= 16 && both[1] >= 40, "both hands appear at default and review pitches");
        expect(touch > 0 && visible * 5 >= touch * 4, "palms visible through most of the plant");
        if (path.kind == TraversalKind::Vault)
            expect(middle, "visible on the standard vault and desk review frame");
    }
    return frames;
}

int oblique(TestRig& actor) {
    int frames = 0;
    double worst = 0.;
    for (double lip : {.72, .94, 1.232, 1.36, 1.74, 1.995, 2.22})
        for (int deg : {-60, -45, -30, 30, 45, 60})
            for (double gap : {.288, .385, .53}) {
                const double angle = deg * tau / 360.;
                const double reach = gap / std::cos(angle), width = .215 / std::cos(angle);
                Pose origin{{0., reach}, lip > 1.30 ? .628 : 0., 0.};
                Pose anchor{origin.p, 0., 0.};
                traversal::Probe probe{origin, anchor, front(0.)};
                const auto dir = front(angle), along = right(angle) * 4.;
                const std::array<V, 4> ring = {V{} - along, V{} + along, dir * .215 + along,
                                               dir * .215 - along};
                probe.polygon(ring, -.2, lip);
                Floor dest;
                dest.h = 0.;
                const auto path = traversal::makePath(
                    probe, reach + width + (std::abs(deg) == 60 ? .664 : .553), dest, .286, false, false);
                TraversalState state;
                state.begin(path);
                state.entrySpeed = 5.6;
                Range stats;
                stats.normal = angle;
                expect(std::abs(turn(path.grip.ang - angle)) < 1.e-7 && std::abs(path.top.ang) < 1.e-7,
                       "grip and motion stay independent");
                for (double step : {.59, 4.2}) {
                    stats.fresh();
                    for (int i = 0; i <= 120; ++i) {
                        state.u = i / 120.;
                        state.elapsed = state.u * state.duration;
                        const auto at = state.sample(state.elapsed);
                        const auto frame = vaultpose::solve(state, at, step, actor.female());
                        apply(actor, state, frame, step, state.elapsed);
                        stats.measure(actor, state, at, step, frame);
                    }
                }
                const int before = errors;
                expect(stats.head < .001 && stats.wall < .15, "oblique elbows, fingers and knees stay clear");
                expect(stats.lens > 10. && stats.closest > 8., "oblique arm and lens clearance");
                expect(stats.hand < .09 && (lip < .8 || stats.contact > 0), "stable oblique plant");
                expect(stats.viewJump < 12. && stats.palmJump < 28., "continuous oblique lens and hands");
                if (errors != before) {
                    std::printf(" BAD %s %.2fm gap %.2fm angle %d", actor.name.c_str(), lip, gap, deg);
                    stats.print();
                }
                worst = std::max(worst, stats.wall);
                frames += stats.frames;
            }
    std::printf("%s angled frames %d largest incursion %.3f cm\n", actor.name.c_str(), frames, worst);
    return frames;
}

void panel(Render& sheet, int column, int row, const TestRig& actor, const TraversalState& path, Pose at) {
    constexpr int w = 222, h = 268;
    Render view(w, h, 2.74, {-1., .235, .164}, {0., -at.p.z, path.top.h * .64 + .7});
    Mesh scene;
    const double width = path.topLength * 100., height = path.top.h * 100.;
    scene.box({0., width * .5, height * .5}, {92., width, height}, 0x47626f);
    scene.box({0., width * .5, height - 1.2}, {93., width + .3, 2.4}, 0xf3bb69);
    scene.box({0., 0., -3.}, {322., 700., 6.}, 0x799088);
    view.draw(scene);
    for (const auto& part : actor.pieces) {
        if (part.bone == "bag" || part.bone == "glasses")
            continue;
        view.draw(place(part.mesh, actor.pose(part.bone)), {0., -at.p.z, at.h});
    }
    for (int y = 0; y < h; ++y)
        std::copy_n(view.canvas.data() + y * w, w,
                    sheet.canvas.data() + (row * h + y) * sheet.width + column * w);
}
}

int main(int argc, char** argv) {
    bool preview = false, sweep = false;
    for (int i = 1; i < argc; ++i) {
        preview |= std::string(argv[i]) == "--preview";
        sweep |= std::string(argv[i]) == "--sweep";
    }
    Render sheet(222 * 7, 268 * 4, 1., {1., .0, .0}, {});
    int frames = 0;
    for (bool female : {false, true}) {
        TestRig actor(female ? "female" : "male");
        frames += palms(actor);
        if (sweep)
            frames += oblique(actor);
        auto paths = std::vector{route(1.04, .16),         route(1.94, .312),
                                 route(.899, 1.144, .344), route(1.74, 3.4, .73, true),
                                 route(.316, .218),        route(1.165, .224, .68, false, true),
                                 route(2.22, .28, .288),   route(1.23, .12, .288),
                                 route(1.31, .13, .32),    route(1.16, .21, .98),
                                 route(1.81, .55, .977)};
        if (sweep)
            for (double lip : {.247, .426, .565, .74, .827, 1.02, 1.234, 1.30, 1.355, 1.617, 1.995, 2.216})
                for (double reach : {.25, .33, .515, .684, .826, 1.089})
                    paths.push_back(route(lip, reach < .45 ? .68 : .104, reach, false, false, reach < .45));
        int index = 0;
        for (auto path : paths) {
            Range range;
            for (double step : index < 11 ? std::array{.59, 4.20} : std::array{1.6, 3.86}) {
                path.entrySpeed = index < 11 && index % 2 ? 3.21 : 6.61;
                range.fresh();
                if (path.kind == TraversalKind::Climb) {
                    auto prep = path;
                    prep.phase = TraversalPhase::Idle;
                    prep.armed = true;
                    prep.from = prep.anchor;
                    for (int i = 0; i <= 17; ++i) {
                        const double t = i / 17.;
                        prep.held = t * prep.hold;
                        Pose at = prep.anchor;
                        at.h = path.from.h * t * (1.17 - .17 * t);
                        const auto pose = vaultpose::solve(prep, at, step, female);
                        apply(actor, prep, pose, step, prep.held);
                        range.measure(actor, prep, at, step, pose);
                        auto release = prep;
                        release.armed = false;
                        release.withdraw = prep.held;
                        const auto retreat = vaultpose::solve(release, at, step, female);
                        expect(std::abs(pose.weight - retreat.weight) < 1.e-5, "silent withdrawal");
                    }
                }
                for (int i = 0; i <= 120; ++i) {
                    path.u = i / 120.;
                    path.elapsed = path.duration * path.u;
                    const auto at = path.sample(path.elapsed);
                    const auto pose = vaultpose::solve(path, at, step, female);
                    apply(actor, path, pose, step, path.elapsed);
                    range.measure(actor, path, at, step, pose);
                    auto reverse = path;
                    reverse.phase = TraversalPhase::Retreat;
                    const auto retreat = vaultpose::solve(reverse, at, step, female);
                    expect((pose.shift - retreat.shift).length() < 1.e-8 &&
                               (pose.side[0].hand - retreat.side[0].hand).length() < 1.e-8,
                           "retraces reach");
                    if (preview && index < 2 && step < 1. && i % 18 == 0)
                        panel(sheet, i / 18, index * 2 + int(female), actor, path, at);
                }
                if (!path.wet) {
                    auto land = path;
                    land.phase = TraversalPhase::Idle;
                    land.cushion = .185;
                    for (int i = 0; i < 23; ++i) {
                        const double elapsed = .185 * i / 22.;
                        const double speed = step > .9 ? 6.61 : 0.;
                        const double phase = step + tau * speed * elapsed / 3.28;
                        Pose at = path.to;
                        at.p += front(at.ang) * speed * elapsed;
                        const auto pose = vaultpose::solve(land, at, phase, female);
                        apply(actor, land, pose, phase, path.duration + elapsed, speed);
                        range.measure(actor, land, at, phase, pose);
                        land.frame(.185 / 22.);
                    }
                    expect(!land.visual(), "ordinary gait restored");
                }
            }
            const auto before = errors;
            range.verify(path);
            if (index < 11 || before != errors) {
                std::printf("%s %.2fm / %.2fm %s ", actor.name.c_str(), path.top.h, path.from.p.z,
                            before == errors ? "OK" : "BAD");
                range.print();
            }
            frames += range.frames;
            ++index;
        }
    }
    if (preview)
        sheet.save("vault");
    std::printf("frames %d checks %d failures %d\n", frames, checks, errors);
    return errors ? 1 : 0;
}
