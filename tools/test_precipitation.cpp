#include "CampusPrecipitation.h"
#include <chrono>
#include <iostream>
#include <fstream>
using namespace nl;
using namespace nl::weather;
using Clock = std::chrono::steady_clock;

double ms(Clock::time_point a) {
    return std::chrono::duration<double, std::milli>(Clock::now() - a).count();
}

static int checks = 0, errors = 0;

static void test(bool valid, int line) {
    ++checks;
    if (!valid && ++errors < 10)
        std::cerr << "FAIL L" << line << '\n';
}

#define testAt(q) test((q), __LINE__)

static void inspect(const Surface& s) {
    testAt(s.faces.size() % 3 == 0);
    for (int index : s.faces)
        testAt(index >= 0 && size_t(index) < s.points.size());
    for (const auto& v : s.points)
        testAt(std::isfinite(v.p.x) && std::isfinite(v.p.z) && std::isfinite(v.h) && v.alpha >= 0 &&
               v.alpha <= 1.);
}

int main() {
    std::ifstream in("Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
    City city;
    if (!city.load(bytes.data(), bytes.size()))
        return 2;
    std::cout << city.lanes.size() << " lanes, " << city.cuts.size() << " tunnels\n";
    const V p = City::oldArch;
    const Pose eye{p, 1.78, .72}, focus{p, .055, .72};
    const auto storm = sample(p, 912., 1., 19.);
    const auto clear = sample(p, 912., .39, 19.);
    Motion weather;
    weather.tick(clear, 0.);
    testAt(weather.wetness == 0.);
    for (int i = 1; i <= 120; ++i)
        weather.tick(storm, i * .05);
    testAt(weather.wetness > .99);
    const auto prev = weather;
    weather.tick(storm, 6.);
    testAt((weather.drops - prev.drops).len() == 0. && weather.wetness == prev.wetness);
    for (int i = 1; i <= 300; ++i)
        weather.tick(clear, 6. + i * .25);
    testAt(weather.wetness < .011);
    weather.tick(storm, 1.);
    testAt(weather.wetness == 1. && weather.clouds.len() == 0.);
    auto lamp = Gleam::reflect(eye, {p + V{8., 0.}, 6.}, 1.);
    testAt(lamp.amount(lamp.p) > .999 && lamp.amount(lamp.p + V{0., 2.}) < .05);
    testAt(std::abs((lamp.p - p).len() - (eye.h - Pool::height) * 8. / (eye.h + 6. - Pool::height * 2.)) <
           1.e-6);
    for (const auto& cut : city.cuts) {
        const V q = cut.center;
        testAt(city.covered({q, cut.level(0.) + .026}));
    }
    Atlas atlas;
    SkyFrame picture(p, {}, 912., 1., 19.);
    picture.paint(atlas);
    Puddles patches;
    std::vector<Pool> examples;
    double elapsed = 0., worst = 0.;
    int positions = 0, samples = 0, failures = 0;
    for (size_t i = 0; i < city.lanes.size(); ++i) {
        const auto& lane = city.lanes[i];
        const V at = (lane.a + lane.b) * .5;
        if (lane.width < 3.24)
            continue;
        const auto begin = Clock::now();
        if (!patches.locate(city, at, 2))
            continue;
        const double cost = ms(begin);
        elapsed += cost;
        worst = std::max(worst, cost);
        ++positions;
        if (examples.size() < patches.pools.size())
            examples = patches.pools;
        for (const auto& a : patches.pools) {
            ++samples;
            testAt(a.clear(city));
            for (int k = 0; k < 32; ++k)
                if (!a.valid(city, a.p + a.outline(k / 32.)))
                    ++failures;
        }
    }
    std::cout << positions << " road samples, " << samples << " pools, " << failures
              << " invalid edges, mean / max locate " << elapsed / std::max(1, positions) << " / " << worst
              << "ms\n";
    testAt(positions >= 20 && samples > 100 && failures == 0);
    for (int quality = 0; quality <= 2; ++quality) {
        Shower shower;
        double poolCost = 0., rainCost = 0.;
        constexpr int frames = 360;
        const Pose e{examples.empty() ? p : examples[0].p, 1.8, 0};
        patches.locate(city, e.p, quality);
        patches.lights.clear();
        for (int j = 0; j < 8; ++j)
            patches.lights.push_back(Gleam::reflect(e, {e.p + front(j * .86) * 24., 7.35}, 1.));
        for (int k = 0; k < frames; ++k) {
            double now = 1. + k / 60.;
            weather.tick(storm, now);
            auto start = Clock::now();
            const bool changed = shower.rebuild(city, eye, focus, true, quality, storm, weather, now);
            rainCost += ms(start);
            testAt(changed == (k == 0));
            start = Clock::now();
            const bool poolChange = patches.rebuild(e, storm, weather.wetness, now, &picture);
            poolCost += ms(start);
            testAt(poolChange == (k == 0));
            if (k % 60 == 0) {
                inspect(shower.mesh);
                inspect(patches.mesh);
            }
            if (k % 10 == 0) {
                int shown = 0;
                for (size_t i = 0; i < shower.mesh.points.size(); i += 4) {
                    const auto& tip = shower.mesh.points[i];
                    if (tip.alpha < .004)
                        continue;
                    ++shown;
                    testAt(!insideCabin((tip.p + shower.mesh.points[i + 1].p) * .5, tip.h, focus));
                    const V offset = tip.p - shower.mesh.points[i + 3].p;
                    testAt(offset.dot(storm.wind()) > 0 && tip.h < shower.mesh.points[i + 3].h);
                }
                testAt(shown > 40);
            }
        }
        std::cout << "quality " << quality << ", " << shower.drops << " streaks " << rainCost / frames
                  << " ms, " << patches.pools.size() << " pools " << poolCost / frames << " ms, "
                  << (shower.mesh.faces.size() + patches.mesh.faces.size()) / 3 << " triangles\n";
    }
    std::cout << checks << " checks, " << errors << " errors\n";
    return errors ? 1 : 0;
}
