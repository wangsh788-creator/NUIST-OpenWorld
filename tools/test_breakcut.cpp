#include "BreakCut.h"
#include <random>
#include <cstdio>

namespace {
using namespace nl::fracture;
const Aperture box{{-2.12, .03, -.75}, {2.12, 3.10, 3.72}};
long long tests = 0;
int errors = 0, cutFaces = 0;

void check(bool pass, int line) {
    ++tests;
    if (!pass && ++errors < 20)
        std::printf("bad cut at line %d\n", line);
}

#define CHECK(x) check((x), __LINE__)

double validate(Corner a, Corner b, Corner c) {
    const double total = .5 * std::sqrt(area2(a, b, c));
    double outside = 0., removed = 0.;
    a.u = 0.;
    a.v = 0.;
    b.u = 1.;
    b.v = 0.;
    c.u = 0.;
    c.v = 1.;
    auto emit = [&](const Corner& p, const Corner& q, const Corner& r) {
        ++cutFaces;
        const double area = .5 * std::sqrt(area2(p, q, r));
        outside += area;
        CHECK(area > 0.);
        // No reversed triangles. Barycentric interpolation reconstructs the corners.
        CHECK((q.u - p.u) * (r.v - p.v) - (q.v - p.v) * (r.u - p.u) >= -1.e-10);
        for (const auto& k : {p, q, r}) {
            CHECK(k.u >= -1.e-9 && k.v >= -1.e-9 && k.u + k.v < 1.00000001);
            for (int n = 0; n < 3; ++n)
                CHECK(std::abs(k.axis(n) - (a.axis(n) * (1. - k.u - k.v) + b.axis(n) * k.u + c.axis(n) * k.v)) <
                      2.e-10);
        }
        bool apart = false;
        for (int n = 0; n < 3; ++n) {
            const double mid = (p.axis(n) + q.axis(n) + r.axis(n)) / 3.;
            apart |= mid <= box.lo[n] + 1.e-8 || mid >= box.hi[n] - 1.e-8;
        }
        CHECK(apart);
    };
    const bool hit = box.cut(a, b, c, emit, removed);
    if (hit)
        CHECK(std::abs(total - removed - outside) < 1.e-7);
    else
        CHECK(outside == 0. && removed < 1.e-8);
    return hit ? removed : 0.;
}
}

int main() {
    const Corner a{-20, -7, 0, 0, 0}, b{20, -7, 0, 0, 0}, c{20, 7, 0, 0, 0}, d{-20, 7, 0, 0, 0};
    CHECK(std::abs(validate(a, b, c) + validate(c, d, a) - 4.24 * 3.07) < 1.e-7);
    CHECK(validate(a, b, b) == 0.);
    CHECK(validate({2.12, 0, 0, 0, 0}, {2.12, 3., 0, 0, 0}, {4.5, 4., 0, 0, 0}) == 0.);
    std::mt19937_64 rng(29107);
    std::uniform_real_distribution<double> value(-34., 34.);
    auto corner = [&](int seed) {
        Corner p{value(rng), value(rng) / 3., value(rng), 0., 0.};
        if (seed % 3 == 0)
            p.z = 0.;
        if (seed % 5 == 0)
            p.y = box.hi[1];
        if (seed % 7 == 0)
            p.x = box.lo[0];
        return p;
    };
    for (int i = 0; i < 80000; ++i) {
        const auto p = corner(i), q = corner(i + 5), r = corner(i + 21);
        validate(p, q, r);
    }
    std::printf("%lld clipping checks, %d output triangles, %d failures\n", tests, cutFaces, errors);
    return errors ? 1 : 0;
}
