// Test the actual campus runtime on the model-specific routes in verify_sites.py.
// This program is separate from Unreal's source tree and never writes game data.
#include "CampusSim.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
using namespace nl;

struct Result {
    bool ok;
    V end;
    double peak;
    const char* reason;
};

Result follow(const City& city, const std::vector<V>& route, double peak, int fps, bool sprint) {
    Run run(city);
    run.place(route.front(), (route[1] - route[0]).yaw());
    double highest = run.player.h;
    for (size_t i = 1; i < route.size(); ++i) {
        const V target = route[i];
        const double length = (target - route[i - 1]).len();
        int remaining = int((length / 2.3 + 2.0) * fps);
        for (;;) {
            const V delta = target - run.player.p;
            if (delta.len() < .065)
                break;
            if (--remaining < 0)
                return {false, run.player.p, highest, "blocked"};
            Commands cmd;
            cmd.sprint = sprint;
            cmd.throttle = clamp(delta.len() / .66, .11, 1.);
            cmd.view = delta.yaw();
            const auto old = run.player;
            run.tick(1. / fps, cmd);
            highest = std::max(highest, run.player.h);
            if (run.inWater)
                return {false, run.player.p, highest, "water on route"};
            if (std::abs(old.h - run.player.h) > .39)
                return {false, run.player.p, highest, "large step"};
        }
    }
    if (std::abs(highest - peak) > .014)
        return {false, run.player.p, highest, "unexpected height"};
    return {true, run.player.p, highest, "OK"};
}

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Expected routes.dat path\n";
        return 2;
    }
    std::ifstream is(argv[1], std::ios::binary);
    if (!is) {
        std::cerr << "Cannot read " << argv[1] << "\n";
        return 2;
    }
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(is)), {});
    City city;
    if (!city.load(data.data(), data.size())) {
        std::cerr << "Cannot parse routes.dat\n";
        return 2;
    }
    size_t needed = 0;
    if (!(std::cin >> needed) || city.steps.size() < needed) {
        std::cerr << "Rebuild campus and routes.dat first. Have " << city.steps.size()
                  << " ground patches, require at least " << needed << ".\n";
        return 2;
    }
    std::cout << std::fixed << std::setprecision(3);
    int count = 0, failures = 0, trials = 0;
    std::string name;
    double peak = 0;
    size_t n = 0;
    while (std::cin >> name >> peak >> n) {
        if (n < 2 || n > 100)
            return 2;
        std::vector<V> route(n);
        for (auto& p : route)
            if (!(std::cin >> p.x >> p.z))
                return 2;
        int failed = 0;
        ++count;
        for (int side : {0, 1}) {
            if (side)
                std::reverse(route.begin(), route.end());
            for (int fps : {30, 60, 144})
                for (bool running : {false, true}) {
                    const auto test = follow(city, route, peak, fps, running);
                    ++trials;
                    if (!test.ok) {
                        ++failures;
                        if (failed++ < 2)
                            std::cout << "  " << name << " " << test.reason << " x=" << test.end.x
                                      << " z=" << test.end.z << " peak=" << test.peak << " expected=" << peak
                                      << " reverse=" << side << " fps=" << fps << " sprint=" << running << "\n";
                    }
                }
        }
        std::cout << (failed ? "[FAIL] " : "[ OK ] ") << count << " " << name << " " << 12 - failed << "/12\n";
    }
    std::cout << "Campus runtime " << count << " paths, " << trials << " traversals, " << failures
              << " failures\n";
    return failures > 0 || count == 0 ? 1 : 0;
}
