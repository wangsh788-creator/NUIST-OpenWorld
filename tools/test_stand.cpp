// Real movement over the Zhongyuan stand and through the two openings below it.
// Compile with Movement.cpp and City.cpp, as for test_tracktrial.cpp.
#include "TrackTrial.h"
#include <fstream>
#include <iostream>
#include <iterator>

using namespace nl;

namespace {
int checks = 0, failures = 0, walks = 0;
constexpr double frontU = -47.94, low = 1.253, mid = 2.773, high = 4.293, top = 5.455;

V at(double d, double v) {
    return TrackTrial::world({frontU - d, v});
}

void expect(bool ok, const char* what) {
    ++checks;
    if (!ok && ++failures < 18)
        std::cerr << "FAIL " << what << '\n';
}

struct Stop {
    double d, v, h;
};

// Test each corner using actual walking input, without warping between stops.
void traverse(const City& city, int side, std::vector<Stop> stops, bool reverse, int rate, bool free) {
    if (reverse)
        std::reverse(stops.begin(), stops.end());
    Run run(city);
    if (free)
        run.enableRoam();
    const auto first = stops.front();
    run.place(at(first.d, side * first.v), 0., first.h);
    for (const auto& q : stops) {
        const V target = at(q.d, side * q.v);
        const double limit = (target - run.player.p).len() / 1.92 + 2.;
        double elapsed = 0;
        while (elapsed < limit) {
            const auto delta = target - run.player.p;
            if (delta.len() < .085)
                break;
            Commands in;
            in.view = delta.yaw();
            in.sprint = free;
            in.throttle = clamp(delta.len() * .57, .1, 1.);
            run.tick(1. / rate, in);
            elapsed += 1. / rate;
        }
        for (int i = 0; i < rate / 4; ++i)
            run.tick(1. / rate, {});
        const bool ok = (target - run.player.p).len() < .18 && std::abs(q.h - run.player.h) < .015;
        if (!ok && failures < 18) {
            const auto pos = TrackTrial::local(run.player.p);
            std::cerr << "stuck d,v,h " << frontU - pos.x << ',' << pos.z << ',' << run.player.h << " towards "
                      << q.d << ',' << side * q.v << ',' << q.h << " at " << rate << " Hz\n";
        }
        expect(ok, "continuous stand walk");
        if (!ok)
            return;
    }
    ++walks;
}

void circulation(const City& city, int s) {
    // Enter one side, visit the two landings and central balcony, descend
    // on the opposite side. Every floor and turn is tested in both modes.
    const std::vector<Stop> booth{
        {-1.1, 15.9, .126}, {.72, 15.9, .055},   {.72, 10.75, low},  {3.57, 10.75, mid},   {3.57, 0., mid},
        {3.57, 10.75, mid}, {6.37, 10.75, high}, {6.37, 0., high},   {6.37, -10.75, high}, {3.57, -10.75, mid},
        {.72, -10.75, low}, {.72, -15.9, .055},  {-1.1, -15.9, .126}};
    const std::vector<Stop> gallery{{-1.2, 39.25, .126}, {.72, 39.25, .055}, {.72, 47.75, low},
                                    {7.72, 47.75, top},  {7.72, 39.25, top}, {7.72, 30.50, top},
                                    {.72, 30.50, low},   {.72, 39.25, .055}, {11.96, 39.25, .055}};
    const std::vector<Stop> link{{.72, 10.75, low}, {.72, 12.59, low},  {2.02, 12.59, low}, {2.02, 18.80, low},
                                 {7.72, 18.8, top}, {7.72, 67.15, top}, {.72, 67.15, low}};
    for (bool free : {false, true})
        for (bool reverse : {false, true})
            for (int hz : {30, 60, 120}) {
                for (auto& path : {booth, gallery, link})
                    traverse(city, s, path, reverse, hz, free);
            }
    for (int j = 0; j <= 250; ++j) {
        double d = j / 20. - .78;
        for (double v : {38., 39.25, 40.5}) {
            const auto p = at(d, s * v);
            const auto floor = city.ground(p);
            expect(!floor.platform && !floor.wet && std::abs(floor.h - .055) < .002, "passage at grade");
            expect(!city.blocked(p, floor.h, .345, 1.82), "clear beneath gallery");
            if (d > 5.42 && d < 8.11) {
                const auto upper = city.ground(p, top);
                expect(upper.platform && std::abs(upper.h - top) < .002, "upper deck above passage");
                expect(!city.blocked(p, upper.h, .345, 1.82), "clear upper walkway");
            }
        }
    }
    for (double v : {10.17, 10.735, 11.32}) {
        int count = 0;
        double h = low;
        for (int i = 0; i <= 550; ++i) {
            auto p = at(.88 + i * .01, s * v);
            const double y = city.ground(p, h).h;
            if (std::abs(h - y) > .002) {
                expect(std::abs(y - h - .19) < .002, "individual riser");
                ++count;
            }
            expect(!city.blocked(p, y, .34, 1.82), "width between stair rails");
            h = y;
        }
        expect(count == 16 && std::abs(h - high) < .002, "both flights and landing");
    }
    expect(city.blocked(at(.045, s * 30), low, .287, 1.75), "front railing");
    expect(city.blocked(at(8.61, s * 54), top, .287, 1.75), "back railing");
    expect(city.blocked(at(7.26, s * 6.5), high, .287, 1.75), "closed booth");
    expect(city.blocked(at(4.88, s * 6.5), high, .287, 1.75), "balcony railing");
    expect(city.blocked(at(5.1, s * 39.25), 2.95, .287, 1.75), "passage ceiling");
}
}

int main(int argc, char** argv) {
    std::ifstream in(argc > 1 ? argv[1] : "Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(in)), {});
    City city;
    if (!city.load(data.data(), data.size()))
        return 2;
    for (int side : {-1, 1})
        circulation(city, side);
    std::cout << "Zhongyuan stand: " << walks << " continuous walks, " << checks << " checks, " << failures
              << " failures\n";
    return failures ? 1 : 0;
}
