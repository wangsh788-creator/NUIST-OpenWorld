#include "TestAvatar.h"
#include "RideMotion.h"
#include "RideLenses.h"
#include "RideCabin.h"
static int checks = 0, errors = 0;

void require(bool ok, const char* label) {
    ++checks;
    if (!ok && ++errors < 20)
        std::cerr << "FAIL " << label << "\n";
}

void inspect(bool bus) {
    TestRig rig(bus ? "bus" : "car");
    const auto a = rig.bones.at("wheelFL").ref, b = rig.bones.at("wheelRR").ref;
    require(std::abs((a.x - b.x) * .01 - ride::axle(bus)) < .0001 &&
                std::abs(b.y * .01 - ride::track(bus)) < .0001,
            "authored hub spacing");
    int found = 0;
    for (const auto& p : rig.pieces) {
        if (p.bone != "body" || p.paint != (bus ? "metal" : ""))
            continue;
        const auto& m = p.mesh;
        ride::Lenses lights;
        if (!lights.split(bus, m.xyz.data(), m.color.data(), m.index.data(), int(m.index.size())))
            continue;
        ++found;
        int left = 0, rightCount = 0;
        for (auto i : lights.lit)
            if (m.xyz[3 * i] > 0.)
                ++rightCount;
            else
                ++left;
        require(left == rightCount && left == (bus ? 180 : 60), "two reversing lenses");
        require(lights.lit.size() + lights.rest.size() == m.index.size(), "no lost triangles");
    }
    require(found == 1, "one split per model");
}

void motion(bool bus) {
    City city;
    Run r(city);
    r.enableRoam();
    const int id = bus ? 2 : 0;
    r.driving = id;
    auto& v = r.cars[id];
    v.pose = {{0., 0.}, .055, 0.};
    ride::Fleet ax;
    for (double lockAngle : {-.59, -.31, -.04, .04, .31, .59}) {
        const auto inner = ride::lock(bus, lockAngle, lockAngle > 0 ? 1 : -1);
        const auto outer = ride::lock(bus, lockAngle, lockAngle > 0 ? -1 : 1);
        require(std::abs(inner) > std::abs(lockAngle) && std::abs(outer) < std::abs(lockAngle),
                "Ackermann order");
        require(std::abs(ride::axle(bus) * std::abs(1. / std::tan(inner) - 1. / std::tan(outer)) -
                         2. * ride::track(bus)) < 1.e-8,
                "common turn centre");
    }
    const Pose rest = v.pose;
    Commands key;
    key.steer = 1.;
    for (int i = 0; i < 45; ++i) {
        r.tick(1. / 60., key);
        ax.update(r, rest, key);
    }
    require(v.steer > .5 && v.spin == 0. && !ax.reversing(id) && ax.wheelsFor(id)->extra[0][1] == 0.,
            "steering at rest");
    key.throttle = 1.;
    for (int i = 0; i < 64; ++i) {
        const auto before = v.pose;
        r.tick(1. / 60., key);
        ax.update(r, before, key);
    }
    require(ax.wheelsFor(id)->extra[1][1] < 0. && ax.wheelsFor(id)->extra[1][0] > 0.,
            "right rear wheel rolls less");
    key.steer = 0.;
    key.throttle = -1.;
    auto tick = [&]() {
        auto before = v.pose;
        r.tick(1. / 60., key);
        ax.update(r, before, key);
    };
    tick();
    require(v.braking && !ax.reversing(id), "opposite pedal brakes first");
    for (int j = 0; j < 150; ++j)
        tick();
    require(v.speed < -.4 && ax.reversing(id) && !v.braking, "reverse under power");
    key.brake = true;
    tick();
    require(ax.reversing(id) && v.braking, "braking in reverse");
    const double phase = ax.wheelsFor(id)->extra[1][1];
    r.driving = -1;
    ax.update(r, v.pose, key);
    require(ax.driver < 0 && !ax.wheelsFor(id)->reverse, "dismount clears gear");
    r.driving = id;
    ax.update(r, v.pose, key);
    require(phase == ax.wheelsFor(id)->extra[1][1], "parking retains wheel angle");
    key = {};
    ax = {};
    v.speed = -1.3;
    ax.update(r, v.pose, key);
    require(!ax.reversing(id), "negative recoil is not reverse gear");
}

void hands(bool bus, bool female) {
    TestRig actor(female ? "female" : "male");
    double worst = 0., clearance = 1.e3, nearest = 1.e3;
    for (int j = -12; j <= 12; ++j)
        for (int hit : {-1, 0, 1})
            for (int sway : {-1, 1}) {
                const double steering = j * .05;
                const auto anchor = ride::shoulders(bus, hit, sway);
                const Vec base{anchor.forward, anchor.side, anchor.up - actor.bones.at("upperArmL").ref.z};
                actor.reset();
                actor.Offset("torso", {0., 0., .36 * sway});
                for (int side : {-1, 1}) {
                    const auto grip = ride::grip(bus, steering, side);
                    const Vec target{grip.forward, grip.side, grip.up};
                    const Vec hub{bus ? 50. : 45.5, 0., bus ? -46.8 : -39.6};
                    require(std::abs((target - hub).len() - (bus ? 22.1 : 17.8)) < 1.e-8 &&
                                target.y * side > 8.,
                            "grip stays on own side of rim");
                    actor.Reach(side, target - base, {-.32, .68 * side, -1.});
                    const Vec palm = actor.pose(side < 0 ? "foreArmL" : "foreArmR").at(actor.palm(side)) + base;
                    worst = std::max(worst, (palm - target).len());
                }
                for (const auto& part : actor.pieces)
                    if (part.bone.find("Arm") != std::string::npos) {
                        const auto pose = actor.pose(part.bone);
                        for (int i = 0; i < int(part.mesh.count()); ++i) {
                            const auto pt = pose.at(decode(part.mesh, i)) + base;
                            nearest = std::min(nearest, pt.len());
                            if (pt.z <= (bus ? -39. : -29.1))
                                clearance = std::min(clearance, (bus ? 121.3 : 98.9) * .624 - .45 - pt.x);
                        }
                    }
            }
    std::cout << (bus ? "bus " : "car ") << actor.name << " worst palm error " << worst
              << " cm, dash clearance " << clearance << " cm, eye clearance " << nearest << " cm\n";
    require(worst < .35, "reachable wheel");
    require(clearance > 2. && nearest > 10., "no dash or eye overlap");
}

bool obstructed(const TestRig& car, Vec eye, Vec ray, bool glass) {
    for (const auto& p : car.pieces) {
        if (p.bone != "body" || (p.paint == "glass") != glass)
            continue;
        const auto& m = p.mesh;
        for (size_t j = 0; j < m.index.size(); j += 3) {
            const auto a = decode(m, m.index[j]);
            const auto u = decode(m, m.index[j + 1]) - a, v = decode(m, m.index[j + 2]) - a;
            const auto h = ray.cross(v), diff = eye - a, k = diff.cross(u);
            const double det = u.dot(h);
            if (std::abs(det) < 1.e-9)
                continue;
            const double x = diff.dot(h) / det, y = ray.dot(k) / det, d = v.dot(k) / det;
            if (x >= 0. && y >= 0. && x + y <= 1. && d > 0. && d < 1.)
                return true;
        }
    }
    return false;
}

void cabin(bool bus) {
    TestRig car(bus ? "bus" : "car");
    const Vec eyes = bus ? Vec{169., -41., 183.} : Vec{9., -39., 116.};
    const Vec forward{340., 0., 7.}, side{0., -200., 0.};
    require(obstructed(car, eyes, forward, false) && obstructed(car, eyes, side, false),
            "stock opaque backing");
    int changed = 0;
    for (auto& p : car.pieces) {
        if (p.bone != "body" || (p.paint != "" && p.paint != "coat"))
            continue;
        auto& m = p.mesh;
        ride::Lenses lights;
        if (!bus && p.paint == "" &&
            lights.split(false, m.xyz.data(), m.color.data(), m.index.data(), int(m.index.size())))
            m.index = lights.rest;
        if (!ride::openCabin(m, bus, p.paint == "coat"))
            continue;
        ++changed;
        require(m.index.size() % 3 == 0 && *std::max_element(m.index.begin(), m.index.end()) < m.count(),
                "valid cabin topology");
        require(m.norm.size() == 3 * m.count() && m.uv.size() == 2 * m.count() && m.xyz.size() == 3 * m.count(),
                "aligned cabin attributes");
        require(std::all_of(m.xyz.begin(), m.xyz.end(), [](float f) { return std::isfinite(f); }),
                "finite cabin positions");
        require(!ride::openCabin(m, bus, p.paint == "coat"), "different revisions kept intact");
    }
    require(changed == (bus ? 1 : 2), "one complete occupied model");
    for (auto ray : {forward, side}) {
        require(!obstructed(car, eyes, ray, false), "driver is visible");
        require(obstructed(car, eyes, ray, true), "authored glass still covers opening");
    }
    require(obstructed(car, eyes - Vec{14., 0., 0.}, {0., 0., 200.}, false), "solid roof");
    require(obstructed(car, eyes - Vec{0., 0., 68.}, side, false), "solid driver door");
    for (bool female : {false, true}) {
        TestRig actor(female ? "female" : "male");
        double error = 0., floor = 1.e4, roof = 1.e4, door = 1.e4;
        for (int j = -12; j <= 12; ++j)
            for (int hit : {-1, 0, 1})
                for (int sway : {-1, 1}) {
                    const double steering = j * .05;
                    const auto seat = ride::seat(bus, female, steering, hit, sway);
                    const Vec base{seat.hip.forward, seat.hip.side,
                                   seat.hip.up - actor.bones.at("torso").ref.z};
                    actor.reset();
                    actor.Offset("torso", {0., 0., .36 * sway});
                    actor.Bone("torso", seat.lean, seat.roll, seat.yaw);
                    actor.Bone("head", -seat.lean * .48 - .055 * hit, -seat.roll * .42, steering * .17);
                    for (int s : {-1, 1}) {
                        const std::string suffix = s < 0 ? "L" : "R";
                        actor.Bone("thigh" + suffix, seat.thigh, -.04 * s);
                        actor.Bone("shin" + suffix, seat.shin);
                        actor.Bone("foot" + suffix, seat.ankle);
                        const auto g = seat.hold(s, steering);
                        const Vec target{g.forward, g.side, g.up};
                        actor.Reach(s, target - base, {-.32, .68 * s, -1.});
                        const Vec palm = actor.pose("foreArm" + suffix).at(actor.palm(s)) + base;
                        error = std::max(error, (target - palm).len());
                        require(
                            std::abs((target - Vec{seat.wheel.forward, seat.wheel.side, seat.wheel.up}).len() -
                                     seat.radius) < .0001,
                            "both hands on exterior steering rim");
                    }
                    for (const auto& p : actor.pieces)
                        if (p.bone != "bag") {
                            const auto pose = actor.pose(p.bone);
                            for (int i = 0; i < int(p.mesh.count()); ++i) {
                                const auto pt = pose.at(decode(p.mesh, i)) + base;
                                floor = std::min(floor, pt.z - (bus ? 81. : 25.5));
                                const double top =
                                    bus ? 233. : std::min({139. - .137 * pt.x, 144. - .561 * pt.x, 140.});
                                const double width =
                                    bus ? 94.8 : std::max(64.4, 80. - .39 * std::max(0., pt.z - 82.));
                                roof = std::min(roof, top - pt.z);
                                door = std::min(door, width - std::abs(pt.y));
                            }
                        }
                }
        std::cout << car.name << " " << actor.name << " exterior palm error " << error << " cm, floor " << floor
                  << " cm, roof " << roof << " cm, side " << door << " cm\n";
        require(error < .35, "exterior hands can reach");
        require(roof > 2. && door > 2., "clear of shell");
        require(floor >= 0. && floor < 1.5, "feet above footwell floor");
    }
}

int main() {
    for (bool bus : {false, true}) {
        cabin(bus);
        inspect(bus);
        motion(bus);
        for (bool female : {false, true})
            hands(bus, female);
    }
    std::cout << checks << " checks, " << errors << " failures\n";
    return errors ? 1 : 0;
}
