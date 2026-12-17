#pragma once
#include "CampusItemDesign.h"
#include <fstream>
#include <iostream>
using namespace nl;
using namespace nl::itemart;

struct Render {
    struct Vertex {
        double x, y, d;
    };

    int width, height;
    double scale;
    std::vector<uint32_t> canvas;
    std::vector<double> depth;
    P centre, r, u, w;

    Render(int nx, int ny, double size, P eye, P at)
        : width(nx), height(ny), scale(nx / size), canvas(nx * ny, 0x233747), depth(nx * ny, -1.e8),
          centre(at) {
        w = eye.unit();
        r = Z.cross(w).unit();
        u = w.cross(r);
    }

    Vertex project(P p) const {
        const auto q = p - centre;
        return {width * .5 + scale * q.dot(r), height * .5 - scale * q.dot(u), q.dot(w)};
    }

    static uint32_t blend(uint32_t color, uint32_t base, double light, double alpha) {
        uint32_t rgb = 0;
        for (int shift : {0, 8, 16}) {
            const double value =
                ((color >> shift) & 255) * light * alpha + ((base >> shift) & 255) * (1. - alpha);
            rgb |= uint32_t(clamp(value, 0, 255)) << shift;
        }
        return rgb;
    }

    void draw(const Mesh& m, P pos = {}, double alpha = 1., bool flat = false) {
        for (size_t k = 0; k < m.index.size(); k += 3) {
            const auto id = m.index[k];
            auto p = [&](uint32_t i) {
                return P{m.xyz[i * 3], -m.xyz[i * 3 + 2], m.xyz[i * 3 + 1]} + pos;
            };
            const auto a = p(id), b = p(m.index[k + 1]), c = p(m.index[k + 2]);
            const auto normal = (b - a).cross(c - a).unit();
            const double lum = flat ? 1. : .66 + .34 * std::abs(normal.dot(P{.25, .56, .785}.unit()));
            const auto v0 = project(a), v1 = project(b), v2 = project(c);
            const double ax = v1.x - v0.x, ay = v1.y - v0.y, bx = v2.x - v0.x, by = v2.y - v0.y,
                         det = ax * by - ay * bx;
            if (std::abs(det) < 1.e-7)
                continue;
            const uint32_t rgb = (m.color[id * 4] << 16) + (m.color[id * 4 + 1] << 8) + m.color[id * 4 + 2];
            const int i0 = std::max(0, int(std::min({v0.x, v1.x, v2.x})));
            const int i1 = std::min(width - 1, int(std::max({v0.x, v1.x, v2.x})));
            const int j0 = std::max(0, int(std::min({v0.y, v1.y, v2.y})));
            const int j1 = std::min(height - 1, int(std::max({v0.y, v1.y, v2.y})));
            for (int j = j0; j <= j1; ++j)
                for (int i = i0; i <= i1; ++i) {
                    const double x = i + .5 - v0.x, y = j + .5 - v0.y;
                    const double s = (x * by - y * bx) / det, t = (y * ax - x * ay) / det;
                    if (s < 0 || t < 0 || s + t > 1.)
                        continue;
                    const double d = v0.d + s * (v1.d - v0.d) + t * (v2.d - v0.d);
                    const auto z = j * width + i;
                    if (d < depth[z] - 1.e-5)
                        continue;
                    if (alpha == 1.)
                        depth[z] = d;
                    canvas[z] = blend(rgb, canvas[z], lum, alpha);
                }
        }
    }

    void save(const char* name) {
        std::ofstream file(std::string(".work/carry-tests/") + name + ".bmp", std::ios::binary);
        auto out = [&](uint32_t i, int sz = 4) {
            file.write(reinterpret_cast<const char*>(&i), sz);
        };
        file << "BM";
        out(54 + width * height * 4);
        out(0);
        out(54);
        out(40);
        out(width);
        out(-height);
        out(1, 2);
        out(32, 2);
        out(0);
        out(width * height * 4);
        out(3780);
        out(3780);
        out(0);
        out(0);
        file.write(reinterpret_cast<const char*>(canvas.data()), canvas.size() * 4);
    }
};

using Vec = nl::itemart::P;

struct Rotation {
    Vec x = X, y = Y, z = Z;

    Vec move(Vec p) const { return x * p.x + y * p.y + z * p.z; }

    Rotation operator*(const Rotation& b) const { return {move(b.x), move(b.y), move(b.z)}; }

    Rotation inverse() const { return {{x.x, y.x, z.x}, {x.y, y.y, z.y}, {x.z, y.z, z.z}}; }

    static Rotation turnAxis(Vec axis, double a) {
        const double c = std::cos(a), s = std::sin(a);
        auto rotate = [&](Vec p) {
            return p * c + axis.cross(p) * s + axis * (axis.dot(p) * (1. - c));
        };
        return {rotate(X), rotate(Y), rotate(Z)};
    }

    static Rotation Euler(double pitch, double roll, double yaw) {
        return turnAxis(Z, yaw) * turnAxis(Y, -pitch) * turnAxis(X, -roll);
    }

    static Rotation aim(Vec a, Vec b) {
        a = a.unit();
        b = b.unit();
        const auto axis = a.cross(b);
        if (axis.len() < 1.e-8)
            return {};
        return turnAxis(axis.unit(), std::acos(clamp(a.dot(b), -1., 1.)));
    }
};

struct Transform {
    Rotation rot{};
    Vec p{};

    Vec at(Vec q) const { return p + rot.move(q); }

    Transform child(const Transform& b) const { return {rot * b.rot, at(b.p)}; }
};

struct TestJoint {
    std::string parent;
    Vec ref{}, rest{};
    Transform local{};
};

struct TestPart {
    std::string bone, paint;
    Mesh mesh;
};

inline Vec decode(const Mesh& m, int i) {
    return {-100. * m.xyz[i * 3 + 2], 100. * m.xyz[i * 3], 100. * m.xyz[i * 3 + 1]};
}

inline Mesh place(Mesh m, const Transform& w, double scale = 1.) {
    for (uint32_t i = 0; i < m.count(); ++i) {
        const auto p = w.at(decode(m, i) * scale);
        m.xyz[i * 3] = float(.01 * p.y);
        m.xyz[i * 3 + 1] = float(.01 * p.z);
        m.xyz[i * 3 + 2] = float(-.01 * p.x);
    }
    return m;
}

struct TestRig {
    std::unordered_map<std::string, TestJoint> bones;
    std::vector<TestPart> pieces;
    std::string name;

    TestRig(const std::string& key) : name(key) {
        std::ifstream asset("Unreal/Content/Campus/assets/" + name + ".bin", std::ios::binary);
        auto joint = [&](const std::string& id, const std::string& up, Vec ref) {
            auto& b = bones[id];
            b.parent = up;
            b.ref = ref;
            b.rest = b.local.p = ref - (up.empty() ? Vec{} : bones.at(up).ref);
        };
        auto part = [&](const std::string& id, const std::string& paint, int offset, int count, int indices) {
            pieces.push_back({id, paint, {}});
            auto& m = pieces.back().mesh;
            auto load = [&](auto& list, int n) {
                list.resize(n);
                asset.read(reinterpret_cast<char*>(list.data()), n * sizeof(list[0]));
            };
            asset.seekg(offset);
            load(m.xyz, count * 3);
            load(m.norm, count * 3);
            load(m.uv, count * 2);
            load(m.color, count * 4);
            load(m.index, indices);
            const uint32_t color = paint == "bag"      ? 0xbd6339
                                   : paint == "jacket" ? 0x318792
                                   : paint == "skin"   ? 0xdca680
                                   : paint == "hair"   ? 0x231e22
                                   : paint == "pants"  ? 0x273343
                                   : paint == "shoes"  ? 0xe6efeb
                                                       : 0;
            if (color)
                for (int j = 0; j < count; ++j) {
                    m.color[4 * j] = uint8_t(color >> 16);
                    m.color[4 * j + 1] = uint8_t(color >> 8);
                    m.color[4 * j + 2] = uint8_t(color);
                }
        };
#include "fixture.inl"
        if (!asset || pieces.empty())
            std::exit(2);
    }

    bool female() const { return name == "female"; }

    void reset() {
        for (auto& entry : bones) {
            auto& b = entry.second;
            b.local = {{}, b.rest};
        }
    }

    void Bone(const std::string& id, double pitch, double roll = 0., double yaw = 0.) {
        bones.at(id).local.rot = Rotation::Euler(pitch, roll, yaw);
    }

    void Offset(const std::string& id, Vec delta) {
        auto& b = bones.at(id);
        b.local.p = b.rest + delta;
    }

    Transform pose(const std::string& id) const {
        const auto& b = bones.at(id);
        return b.parent.empty() ? b.local : pose(b.parent).child(b.local);
    }

    Vec palm(int s = 1) const { return female() ? Vec{7.04, s * 1.93, -31.18} : Vec{7.29, s * 1.51, -33.3}; }

    void Reach(int s, Vec target, Vec pole) {
        auto& upper = bones.at(s > 0 ? "upperArmR" : "upperArmL");
        auto& fore = bones.at(s > 0 ? "foreArmR" : "foreArmL");
        const auto parent = pose(upper.parent);
        const Vec shoulder = parent.at(upper.local.p), segment = fore.local.p;
        const double a = segment.len(), b = palm(s).len();
        const Vec axis = (target - shoulder).unit();
        const double d = clamp((target - shoulder).len(), std::abs(a - b) + .04, a + b - .025);
        const double u = (a * a + d * d - b * b) / (2. * d), h = std::sqrt(std::max(0., a * a - u * u));
        const Vec elbow = axis * u + (pole - axis * axis.dot(pole)).unit() * h;
        const auto aim = Rotation::aim(segment, elbow);
        upper.local.rot = parent.rot.inverse() * aim;
        fore.local.rot = Rotation::aim(palm(s), aim.inverse().move(axis * d - elbow));
    }

    void walk(double phase, double speed, double time) {
        reset();
        const double weight = clamp(speed / .92, 0., 1.), sprint = ease((speed - 3.) / 3.3),
                     sway = std::cos(phase) * weight;
        const double bounce = (-.014 + .021 * std::abs(std::sin(phase))) * weight;
        Bone("torso", -.022 - weight * (.043 + .135 * sprint), sway * .039, sway * .092);
        Bone("head", .027 + .042 * sprint + .017 * std::sin(time * 2.72), -.017 * sway,
             -.055 * sway + .097 * std::sin(time * .93) * (1 - weight));
        Offset("torso", {0, 0, bounce * 100 + .36 * std::sin(time * 2.4)});
        for (int s : {-1, 1}) {
            const auto side = s < 0 ? "L" : "R";
            const double a = phase + (s < 0 ? 0. : halfTurn);
            const double k = std::sin(a), c = std::cos(a), hip = k * mix(.54, .87, sprint) * weight;
            const double knee =
                -(.08 + .47 * std::max(0., -c) + sprint * (.44 + .88 * std::max(0., -c))) * weight;
            Bone(std::string("thigh") + side, hip, -.008 * s);
            Bone(std::string("shin") + side, knee);
            Bone(std::string("foot") + side, -(hip + knee) * (.73 - .27 * sprint) + .078 * k);
            Bone(std::string("upperArm") + side,
                 -k * weight * mix(.53, .96, sprint) + .023 * std::sin(time * 2.4), -.064 * s);
            Bone(std::string("foreArm") + side, .115 + weight * (.27 + .85 * sprint + .13 * c));
        }
    }

    void render(Render& out, bool pack = true, bool arms = false) const {
        for (const auto& part : pieces) {
            if ((part.bone == "bag" && !pack) || part.bone == "glasses")
                continue;
            if (arms && part.bone.find("Arm") == std::string::npos)
                continue;
            out.draw(place(part.mesh, pose(part.bone)));
        }
    }
};
