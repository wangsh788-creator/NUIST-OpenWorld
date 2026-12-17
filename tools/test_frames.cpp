// Validate the new postcard camera placements against the shipping binary map.
#include "CampusFrames.h"
#include "FreeTravel.h"
#include <fstream>
#include <iostream>
#include <iterator>

using namespace nl;

int main(int argc, char** argv) {
    std::ifstream in(argc > 1 ? argv[1] : "Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(in)), {});
    City city;
    if (!city.load(data.data(), data.size()))
        return 2;
    Run sim(city);
    sim.enableRoam();
    int failures = 0, checks = 0;
    const auto check = [&](bool ok, const char* what) {
        ++checks;
        if (!ok && ++failures < 16)
            std::cerr << "FAIL " << what << '\n';
    };
    check(!frames::valid(-1) && !frames::valid(int(frames::views.size())), "invalid frame");
    for (int page = 0; page < frames::pages; ++page)
        for (int k = 0; k < frames::perPage; ++k) {
            const int n = frames::slot(page, k);
            check(frames::valid(n) && n / frames::perPage == page && n % frames::perPage == k, "page index");
            check(frames::first + n < 500 && frames::tab + page < 460, "camera command range");
        }
    for (const auto& view : frames::views) {
        check(view.minute >= 0 && view.minute < 1440 && std::abs(view.pitch()) < 1.28 && view.lens >= 20. &&
                  view.lens <= 95.,
              view.name);
        if (view.elevated()) {
            for (double h : {1.535, 1.65})
                check(!city.blocked(view.from, view.eye - h, .29, h), view.name);
        } else {
            const auto floor = city.ground(view.from, view.eye - 1.65);
            Pose spot;
            check(!floor.wet && FreeTravel::spot(sim, {view.from, floor.h, view.yaw()}, -1, spot, .25),
                  view.name);
            check((spot.p - view.from).len() < .26 && std::abs(floor.h - spot.h) < .08, view.name);
            if (view.onStand)
                check(std::abs(floor.h + 1.65 - view.eye) < .01, "upper grandstand");
        }
    }
    for (double side : {-1., 1.}) {
        const V post = {-1840. + side * 1.84 * std::cos(.125), 194. - side * 1.84 * std::sin(.125)};
        check(city.blocked(post, .055, .281, 1.8), "arch pier");
    }
    const double angle = std::atan2(25.88, 14.7);
    auto entrance = [&](double u, double depth) {
        return V{-1771.87, 14.06} + V{std::cos(angle), -std::sin(angle)} * u +
               V{std::sin(angle), std::cos(angle)} * depth;
    };
    auto treeBed = entrance(14.92, 7.29);
    check(city.blocked(entrance(14., 7.29), .055, .28, 1.8), "planter blocks feet");
    check(city.blocked(treeBed, .462, .28, 1.8), "tree trunk on planter");
    check(city.blocked(entrance(0., 5.306), .43, .28, 1.8), "doorpost");
    for (double u : {-4.23, -2.05, -1.02, 1.02, 2.05, 4.23}) {
        double height = .055;
        for (int j = 0; j <= 126; ++j) {
            const auto p = entrance(u, 10.88 - .04 * j);
            const auto next = city.ground(p, height);
            check(!next.wet && next.h >= height - .01 && next.h - height < .16, "canteen risers");
            check(!city.blocked(p, next.h, .305, 1.815), "canteen doorway");
            height = next.h;
        }
        check(std::abs(height - .43) < .005, "can stand under canopy");
    }
    const V center{-1840., 194.}, out{std::sin(.125), std::cos(.125)};
    for (int i = -31; i <= 40; ++i) {
        const V p = center + out * (.04 * i);
        check(!city.blocked(p, city.ground(p).h, .305, 1.815), "garden opening");
    }
    check(city.blocked({-1850., 245.}, .055, .281, 1.7), "pool");
    check(city.blocked({-1850., 245.}, .55, .281, 1.7), "bronze sculpture");
    const V oldShop{-1860.68, 229.71}, shop{-1869.65, 202.25};
    check(!city.blocked(oldShop, .055, .34, 1.8), "former shop footprint is walkable");
    check(city.blocked(shop, .055, .281, 1.7), "shop east of Mingde");
    check(city.blocked(shop + right(-.125) * 5.82 - front(-.125) * 2.93, .055, .281, 1.7), "umbrella table");
    check(!city.blocked(shop - front(-.125) * 6., .055, .34, 1.8), "shop front");
    const V lane[] = {{-1854.8, 221.7}, {-1854.4, 224.2}, {-1851.8, 227.2}, {-1849., 235.5}, {-1849.5, 241.5}};
    V a = lane[0];
    for (const V b : lane) {
        const int n = int(std::ceil((b - a).len() / .08));
        for (int i = 1; i <= n; ++i) {
            const V p = a + (b - a) * (double(i) / n);
            check(!city.blocked(p, city.ground(p).h, .305, 1.76), "north approach to fountain");
        }
        a = b;
    }
    std::cout << "Campus views: " << frames::views.size() << " viewpoints, " << checks << " tests, " << failures
              << " failures\n";
    return failures ? 1 : 0;
}
