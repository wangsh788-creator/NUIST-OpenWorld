// Optional C++20 verification. Link City, Pathfinder, Movement and BikeFleet.
#include "CampusBusDesign.h"
#include "BikeFleet.h"
#include <iostream>
#include <iomanip>
#include <fstream>
#include <iterator>
using namespace nl;
using namespace nl::busart;
static int errors = 0;

static void require(bool condition, const char* name) {
    if (!condition) {
        if (errors < 14)
            std::cerr << "FAILED " << name << "\n";
        ++errors;
    }
}

static int vertices = 0, faces = 0;

static P point(const std::vector<float>& data, size_t id) {
    return {data[id * 3], -data[id * 3 + 2], data[id * 3 + 1]};
}

static bool blocks(const Mesh& m, P from, P to, P translation = {}) {
    const P ray = to - from;
    for (size_t i = 0; i < m.index.size(); i += 3) {
        const P a = point(m.xyz, m.index[i]);
        const P u = point(m.xyz, m.index[i + 1]) - a, v = point(m.xyz, m.index[i + 2]) - a;
        const P cross = ray.cross(v), rel = from - translation - a;
        const double det = u.dot(cross);
        if (std::abs(det) < 1.e-10)
            continue;
        const double s = rel.dot(cross) / det;
        if (s < 0 || s > 1)
            continue;
        const P q = rel.cross(u);
        const double t = ray.dot(q) / det, d = v.dot(q) / det;
        if (t >= 0 && s + t <= 1. && d > .0001 && d < .9999)
            return true;
    }
    return false;
}

static void sightlines(const Coach& body, CampusBus& line) {
    const Pose at = line.pose(), view = eye(line);
    const V d = view.p - at.p;
    const P viewer{d.dot(right(at.ang)), d.dot(front(at.ang)), view.h - at.h};
    for (P towards : std::array<P, 3>{{{.506, 3., 1.56}, {1.7, -.54, 1.59}, {1.9, .636, 1.50}}}) {
        for (const auto* mesh : {&body.cabin, &body.trim, &body.shell})
            require(!blocks(*mesh, viewer, towards), "clear passenger sightline");
        require(blocks(body.glass, viewer, towards), "window in passenger sightline");
    }
    for (int i = 0; i <= 100; ++i) {
        const auto a = doorCentre(0, i * .01), b = doorCentre(1, i * .01);
        require(a.x >= .97 && a.x < 1.05 && b.y - a.y >= .507, "doors stay separated");
        if (i > 24)
            require(a.x - .064 > .971, "door clears flank");
    }
    for (double h : {.51, .82, 1.24, 1.6, 1.95}) {
        const P entry{.776, .636, h}, exit{2.2, .636, h};
        for (int side : {0, 1}) {
            require(!blocks(body.door[side], entry, exit, doorCentre(side, 1.)), "open leaf clear");
            require(!blocks(body.panes[side], entry, exit, doorCentre(side, 1.)), "open window clear");
        }
        for (const auto* m : {&body.cabin, &body.trim, &body.shell, &body.glass})
            require(!blocks(*m, entry, exit), "stepwell clear");
    }
    int left = 0, rightCount = 0, early = 0;
    for (int i = 0; i < 2400; ++i) {
        line.tick(.1);
        if (line.currentStop() >= 0)
            continue;
        const auto signal = lamps(line, .1, .9);
        if (signal.left)
            ++left;
        if (signal.right)
            ++rightCount;
        if ((signal.left || signal.right) && std::abs(line.vehicle().steer) < .061)
            ++early;
    }
    require(left > 0 && rightCount > 0 && early > 0, "signals on both bends and in advance");
}

static void validate(const Mesh& m) {
    const auto n = m.count();
    vertices += int(n);
    faces += int(m.index.size() / 3);
    require(n > 0 && m.xyz.size() == n * 3 && m.norm.size() == n * 3 && m.uv.size() == n * 2 &&
                m.index.size() % 3 == 0,
            "buffers");
    for (size_t i = 0; i < n; ++i)
        require(std::abs(point(m.norm, i).len() - 1.) < 1.e-4, "unit normal");
    for (size_t i = 0; i < m.index.size(); i += 3) {
        const auto a = m.index[i], b = m.index[i + 1], c = m.index[i + 2];
        if (a >= n || b >= n || c >= n) {
            require(false, "index range");
            continue;
        }
        const P normal = (point(m.xyz, b) - point(m.xyz, a)).cross(point(m.xyz, c) - point(m.xyz, a));
        require(normal.len() > 1.e-10 && normal.unit().dot(point(m.norm, a)) > .68, "triangle orientation");
    }
}

int main() {
    std::ifstream in("Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
    City city;
    if (!city.load(bytes.data(), bytes.size()))
        return 2;
    Pathfinder nav(city);
    CampusBus line;
    if (!line.build(city, nav))
        return 3;
    Run sim(city);
    BikeFleet fleet;
    fleet.init(sim);
    Coach bus;
    bus.build();
    Shelter stop;
    stop.build(line);
    sightlines(bus, line);
    require(Shelter::duration(line.period()) == u"03:48" &&
                Shelter::duration(line.stops[3].arrival) == u"02:10",
            "actual timetable");
    for (auto* mesh :
         {&bus.shell, &bus.glass, &bus.cabin, &bus.trim, &bus.wheel, &bus.head, &bus.tail, &bus.signal[0],
          &bus.signal[1], &bus.door[0], &bus.door[1], &bus.panes[0], &bus.panes[1], &bus.ticker, &bus.lighting})
        validate(*mesh);
    for (auto& mesh : bus.arrivals)
        validate(mesh);
    std::cout << "Bus " << vertices << " vertices " << faces << " triangles\n";
    for (auto* mesh : {&stop.frame, &stop.glass, &stop.light, &stop.route, &stop.pad})
        validate(*mesh);
    for (auto& mesh : stop.names)
        validate(mesh);
    for (int id = 0; id < int(line.stops.size()); ++id) {
        const auto& s = line.stops[id];
        const Placement p = locate(city, s, id, &sim);
        std::cout << "stop " << id << " site=" << p.stop << " p " << p.at.p.x << "," << p.at.p.z << " ";
        std::cout << " offset " << (p.at.p - s.curb.p).dot(right(s.at.ang)) << " / "
                  << (p.at.p - s.curb.p).dot(front(s.at.ang)) << "\n";
        require(p.stop == id, "shelter clearance");
        if (p.stop < 0)
            continue;
        Pose player = s.curb;
        require(!p.resolve(player) && line.nearStop(player) == id, "waiting zone unblocked");
        for (const auto& block : Placement::pieces) {
            player.p = p.world(block.middle.x, block.middle.z);
            require(p.resolve(player) && !p.resolve(player), "correct interior overlap");
        }
        line.restore({s.arrival + 1.});
        const auto on = lamps(line, .15, .1), off = lamps(line, .75, .8);
        require(on.left && on.right && on.brake && on.dark && !off.left && !off.right && !off.dark &&
                    on.display == id,
                "lights and station");
        require(std::abs((line.doorway().p - s.curb.p).dot(front(s.at.ang))) < .005, "door alignment");
    }
    std::cout << "Total unique meshes " << vertices << " vertices " << faces << " triangles " << errors
              << " errors\n";
    return errors ? 1 : 0;
}
