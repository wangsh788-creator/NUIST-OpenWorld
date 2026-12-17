#pragma once
#include "CampusSim.h"

namespace nl::avatar {
// The imported right hand consists of the palm, four five-ring fingers
// and a five-ring thumb. Reuse the original vertices, vertex colours,
// topology and wrist. Move only the distal rings for the photo gesture.
struct FingerPoint {
    double x = 0, y = 0, z = 0;

    FingerPoint operator+(FingerPoint p) const { return {x + p.x, y + p.y, z + p.z}; }

    FingerPoint operator-(FingerPoint p) const { return {x - p.x, y - p.y, z - p.z}; }

    FingerPoint operator*(double f) const { return {x * f, y * f, z * f}; }

    double dot(FingerPoint p) const { return x * p.x + y * p.y + z * p.z; }

    FingerPoint unit() const { return *this * (1.0 / std::sqrt(std::max(1.0e-15, dot(*this)))); }

    FingerPoint cross(FingerPoint p) const { return {y * p.z - z * p.y, z * p.x - x * p.z, x * p.y - y * p.x}; }
};

inline bool photoHand(const float* xyz, const float* normals, int count, int indices, bool female,
                      std::vector<float>& out, std::vector<float>& shading) {
    if (count != 264 || indices != 1512 || !xyz || !normals)
        return false;
    using Point = FingerPoint;
    auto read = [](const float* data, int i) {
        return Point{-data[i * 3 + 2], data[i * 3], data[i * 3 + 1]};
    };
    auto store = [](float* data, int i, Point p) {
        data[i * 3] = float(p.y);
        data[i * 3 + 1] = float(p.z);
        data[i * 3 + 2] = float(-p.x);
    };
    out.assign(xyz, xyz + count * 3);
    shading.assign(normals, normals + count * 3);
    const double scale = female ? 0.00937 : 0.01;
    // Centreline offsets in the forearm's forward / right / up frame.
    static constexpr Point path[][5] = {
        {{}, {0.12, 0.43, -2.76}, {0.61, 1.16, -5.09}, {0.79, 1.95, -6.92}, {0.98, 2.36, -7.76}},
        {{}, {-1.05, 0.58, -2.62}, {-2.11, 1.49, -4.79}, {-3.56, 2.67, -6.12}, {-4.31, 3.33, -6.86}},
        {{}, {-0.11, -0.33, -2.62}, {-0.24, -1.94, -4.16}, {-0.33, -3.68, -3.69}, {-0.26, -4.05, -2.54}},
        {{}, {-0.27, -0.54, -2.45}, {-0.37, -1.88, -3.54}, {-0.49, -3.23, -3.19}, {-0.45, -3.78, -2.17}},
        {{}, {1.17, -1.08, -1.48}, {0.47, -2.02, -3.18}, {-1.11, -2.58, -4.55}, {-2.27, -2.66, -4.81}}};
    for (int finger = 0; finger < 5; ++finger) {
        const int first = 74 + 37 * finger, sides = finger == 4 ? 8 : 7;
        Point rest[5]{}, shape[5]{};
        for (int j = 0; j < 5; ++j) {
            for (int k = 0; k < sides; ++k)
                rest[j] = rest[j] + read(xyz, first + sides * j + k) * (1.0 / sides);
            shape[j] = rest[0] + path[finger][j] * scale;
        }
        // Skip safely if an alternate rig uses a different layout.
        if (std::abs(rest[0].z) > 0.48 || rest[0].z > -0.23 || rest[4].z >= rest[0].z)
            return false;
        for (int j = 0; j < 5; ++j) {
            const int a = std::max(0, j - 1), b = std::min(4, j + 1);
            const Point u = (rest[b] - rest[a]).unit(), v = (shape[b] - shape[a]).unit();
            const Point axis = u.cross(v);
            const auto rotate = [&](Point p) {
                return p + axis.cross(p) + axis.cross(axis.cross(p)) * (1.0 / std::max(0.001, 1.0 + u.dot(v)));
            };
            auto map = [&](int id) {
                store(out.data(), id, shape[j] + rotate(read(xyz, id) - rest[j]));
                store(shading.data(), id, rotate(read(normals, id)).unit());
            };
            for (int k = 0; k < sides; ++k)
                map(first + sides * j + k);
            if (j == 0 || j == 4)
                map(first + 5 * sides + (j == 4 ? 1 : 0));
        }
    }
    return true;
}
} // namespace nl::avatar
