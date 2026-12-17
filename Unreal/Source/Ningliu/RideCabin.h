#pragma once
#include "BreakCut.h"
#include "CampusItemDesign.h"
#include "RideMotion.h"

namespace nl::ride {
// The authored glass is transparent. The backing below it is opaque.
// Trim only that backing in a second, occupied version of the model.
// Coordinates here are forward, right and up, in metres.
inline void window(itemart::Mesh& m, const fracture::Aperture& bounds, int rake = 0) {
    using fracture::Corner;
    std::vector<std::uint32_t> out;
    out.reserve(m.index.size() + 512);
    for (size_t k = 0; k + 2 < m.index.size(); k += 3) {
        const auto a = m.index[k], b = m.index[k + 1], c = m.index[k + 2];
        auto point = [&](std::uint32_t i, double u, double v) {
            const auto* p = &m.xyz[i * 3];
            const double x = -p[2], y = p[0], z = p[1];
            const double h = rake == 1   ? z + 0.50 * x
                             : rake == 2 ? (z - 0.938) / std::max(0.10, 0.335 - 0.45 * std::max(0.0, x - 0.07))
                                         : z;
            return Corner{x, y, h, u, v};
        };
        auto append = [&](const Corner& p) {
            if (p.u == 0.0 && p.v == 0.0) {
                out.push_back(a);
                return;
            }
            if (p.u == 1.0) {
                out.push_back(b);
                return;
            }
            if (p.v == 1.0) {
                out.push_back(c);
                return;
            }
            const auto id = m.count();
            auto interpolate = [&](std::vector<float>& data, int n) {
                for (int j = 0; j < n; ++j) {
                    const double first = data[n * a + j], second = data[n * b + j], last = data[n * c + j];
                    data.push_back(float(first + (second - first) * p.u + (last - first) * p.v));
                }
            };
            interpolate(m.xyz, 3);
            interpolate(m.norm, 3);
            interpolate(m.uv, 2);
            // N219 batches use a uniform vertex colour on each triangle.
            for (int j = 0; j < 4; ++j) {
                const auto value = m.color[4 * a + j];
                m.color.push_back(value);
            }
            out.push_back(id);
        };
        auto emit = [&](const Corner& p, const Corner& q, const Corner& r) {
            append(p);
            append(q);
            append(r);
        };
        double removed = 0.0;
        const auto p = point(a, 0.0, 0.0), q = point(b, 1.0, 0.0), r = point(c, 0.0, 1.0);
        // The shuttle has narrow vertical bars in front of the side panes.
        if ((rake == 3 && std::max({p.x, q.x, r.x}) - std::min({p.x, q.x, r.x}) < 0.04) ||
            !bounds.cut(p, q, r, emit, removed))
            out.insert(out.end(), {a, b, c});
    }
    m.index.swap(out);
}

inline bool slideSeat(itemart::Mesh& m) {
    // Move both front seats with their headrests. Avoid moving the
    // separate dashboard, steering rim and rear row.
    std::vector<std::uint8_t> seat(m.count());
    for (std::uint32_t i = 0; i < m.count(); ++i) {
        const auto* p = &m.xyz[3 * i];
        const auto* c = &m.color[4 * i];
        seat[i] = c[0] == 37 && c[1] == 43 && c[2] == 54 && std::abs(p[0]) < 0.62 && std::abs(p[0]) > 0.11 &&
                  p[1] > 0.44 && p[1] < 1.20 && p[2] < -0.06 && p[2] > -0.435;
    }
    for (int pass = 0; pass < 8; ++pass) {
        bool changed = false;
        for (size_t i = 0; i < m.index.size(); i += 3) {
            const auto a = m.index[i], b = m.index[i + 1], c = m.index[i + 2];
            const int n = seat[a] + seat[b] + seat[c];
            if (n > 0 && n < 3) {
                seat[a] = seat[b] = seat[c] = 1;
                changed = true;
            }
        }
        if (!changed)
            break;
    }
    if (std::count(seat.begin(), seat.end(), 1) != 888)
        return false;
    for (std::uint32_t i = 0; i < m.count(); ++i)
        if (seat[i]) {
            m.xyz[3 * i + 2] += 0.44f;
            m.xyz[3 * i + 1] -= m.xyz[3 * i + 1] < 0.63f ? 0.251f : 0.134f;
        }
    return true;
}

inline void shuttleCab(itemart::Mesh& m) {
    constexpr std::uint32_t navyBlue = 0x233745, seat = 0x415c68, black = 0x152029;
    // itemart geometry uses right, forward, up in centimetres.
    m.box({0.0, 0.0, 79.0}, {179.0, 533.0, 4.0}, black);
    m.box({0.0, 250.0, 115.0}, {181.0, 32.0, 25.0}, navyBlue);
    m.box({-41.0, 240.0, 129.0}, {55.0, 41.0, 6.0}, black);
    m.tube({-41.0, 239.0, 121.0}, {-41.0, 211.0, 145.0}, 4.0, black, 10);
    m.loop({-41.0, 211.0, 145.0}, {1.0, 0.0, 0.0}, {0.0, 0.629, 0.777}, 22.1, 1.82, black, 32);
    m.tube({-62.0, 211.0, 145.0}, {-20.0, 211.0, 145.0}, 2.1, black, 8);
    m.box({-41.0, 211.0, 145.0}, {13.0, 7.0, 9.0}, navyBlue);
    auto chair = [&](double x, double y, double z) {
        m.panel({x, y, z}, itemart::X, itemart::Z, 48.0, 68.0, 11.0, 6.0, seat, 3);
        m.panel({x, y, z + 35.0}, itemart::X, itemart::Z, 31.0, 19.0, 13.0, 5.0, navyBlue, 3);
        m.box({x, y + 17.0, z - 32.0}, {48.0, 42.0, 10.0}, navyBlue);
    };
    chair(-41.0, 145.0, 135.0);
    for (double y : {58.0, -33.0, -124.0, -215.0})
        for (double x : {-55.0, 55.0})
            if (y < 55.0 || x < 0.0)
                chair(x, y, 125.0);
    for (double x : {-26.0, 26.0})
        m.tube({x, -220.0, 211.0}, {x, 105.0, 211.0}, 1.75, 0xc3d8dc, 8);
}

inline bool openCabin(itemart::Mesh& m, bool bus, bool coat) {
    // Reject a different model revision instead of cutting unrelated parts.
    if (bus) {
        if (coat || m.count() != 13579 || m.index.size() != 42222)
            return false;
        window(m, {{2.60, -0.816, 1.264}, {3.0, 0.816, 2.30}});
        window(m, {{-3.0, -0.757, 1.31}, {-2.60, 0.757, 2.26}});
        for (double side : {-0.963, 0.963}) {
            window(m, {{1.155, side - 0.023, 1.307}, {1.87, side + 0.023, 2.29}}, 3);
            window(m, {{1.977, side - 0.023, 1.307}, {2.37, side + 0.023, 2.29}}, 3);
        }
        shuttleCab(m);
    } else {
        if (coat ? (m.count() != 7706 || m.index.size() != 40980)
                 : (m.count() != 15340 || m.index.size() != 50880 || !slideSeat(m)))
            return false;
        if (coat) {
            // The opaque bonnet skin continues through the cabin in the
            // parked model. Clear it behind the dash and between the doors.
            window(m, {{-1.448, -0.726, 0.792}, {0.611, 0.726, 0.982}});
        } else {
            m.box({0.0, -110.0, 71.0}, {142.0, 21.0, 49.0}, 0x1e2833);
            m.box({0.0, 68.0, 83.0}, {145.0, 18.0, 9.0}, 0x223340);
            m.box({0.0, 25.0, 48.0}, {17.0, 69.0, 30.0}, 0x243743);
            m.box({0.0, -8.0, 23.0}, {138.0, 232.0, 5.0}, 0x1d2b38);
        }
        window(m, {{0.098, -0.556, 1.336}, {0.808, 0.556, 1.60}}, 1);
        window(m, {{-1.682, -0.537, 0.988}, {-0.938, 0.537, 1.50}});
        for (double side : {-0.739, 0.739})
            window(m, {{-0.266, side - 0.088, 0.0}, {0.524, side + 0.088, 1.0}}, 2);
    }
    return true;
}

struct DriverSeat {
    Hand hip, wheel;
    double radius, tilt, lean, roll, yaw, thigh, shin, ankle;

    Hand hold(int side, double steering) const {
        const double a = side * 1.06 + 0.35 * std::tanh(wheelTurn(steering) / 0.35), z = radius * std::cos(a);
        return {wheel.forward + z * std::sin(tilt), wheel.side + radius * std::sin(a),
                wheel.up + z * std::cos(tilt)};
    }
};

inline DriverSeat seat(bool bus, bool female, double steering, double shock, double sway) {
    const Hand hip = bus ? Hand{female ? 167.0 : 164.0, -41.0, female ? 114.0 : 111.0}
                         : Hand{3.7, -39.0, female ? 48.0 : 45.0};
    const Hand wheel = bus ? Hand{211.0, -41.0, 145.0} : Hand{53.7, -40.5, 89.8};
    const double thigh = bus ? (female ? 1.623 : 1.668) : (female ? 1.684 : 1.73);
    const double knee = bus ? (female ? 0.83 : 0.921) : (female ? 1.082 : 1.152);
    return {hip,
            wheel,
            bus ? 22.1 : 15.8,
            bus ? 0.68 : -0.359,
            0.024 - 0.091 * shock,
            0.048 * sway,
            0.09 * steering,
            thigh,
            knee - thigh,
            (bus ? 0.112 : 0.132) - knee};
}
}
