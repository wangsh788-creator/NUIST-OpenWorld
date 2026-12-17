// Map integration. Feed the packaged routes.dat as argv[1]. No UE startup.
#include "ObservationSession.h"
#include "Pathfinder.h"
#include "TrackTrial.h"
#include "CampusLessons.h"
#include <cstdio>
#include <fstream>
#include <iterator>

namespace {
using Bank = nl::WeatherNotebook;
using Act = nl::ObservationAction;
int tests = 0, failed = 0;

void expect(bool ok, const char* what, int line) {
    ++tests;
    if (!ok && ++failed < 36)
        std::fprintf(stderr, "line %d: %s\n", line, what);
}

#define REQUIRE(x) expect((x), #x, __LINE__)

bool walk(nl::Run& sim, nl::V to, double dt, double tolerance) {
    const double budget = (to - sim.player.p).len() / 1.16 + 3.4;
    for (double t = 0; t < budget; t += dt) {
        const auto v = to - sim.player.p;
        if (v.len() < tolerance)
            return true;
        nl::Commands cmd;
        cmd.view = v.yaw();
        cmd.throttle = nl::clamp(.9 * v.len(), .16, 1.);
        cmd.sprint = v.len() > 3.5;
        sim.tick(dt, cmd);
    }
    return false;
}

void sites(const nl::City& city) {
    for (int i = 0; i < Bank::count; ++i) {
        const auto& s = Bank::site(i);
        const auto& p = s.spot;
        REQUIRE(city.inCampusAt(p.p, p.h));
        REQUIRE(std::abs(city.ground(p.p, p.h).h - p.h) < .02);
        REQUIRE(city.ground(p.p, p.h).road < 0);
        REQUIRE(!city.covered(p) && !nl::TrackTrial::onTrack(p));
        REQUIRE(nl::CampusLessons::valid(s.lesson) && s.lesson < nl::CampusLessons::optics);
        REQUIRE(Bank::nearby(p) == i);
        for (int j = 0; j < 48; ++j)
            for (double radius : {1., 2., 3., 3.98}) {
                const auto d = nl::front(nl::tau * j / 48.);
                const auto q = p.p + d * radius;
                const auto g = city.ground(q, p.h);
                if (g.wet || city.blocked(q, g.h, .45, 1.88))
                    std::fprintf(stderr, "site %d angle %d blocked at %.3f %.3f\n", i, j, q.x, q.z);
                REQUIRE(!g.wet && !city.blocked(q, g.h, .45, 1.88));
                REQUIRE(!city.covered({q, g.h, 0.}));
                REQUIRE(std::abs(g.h - p.h) < .15);
                for (double fps : {5., 30., 144.}) {
                    nl::Run run(city);
                    run.place(q, 0., g.h);
                    REQUIRE(walk(run, p.p, 1. / fps, .36));
                    REQUIRE(Bank::nearby(run.player) == i);
                }
            }
    }
}

void routes(const nl::City& city) {
    const nl::Pathfinder nav(city);
    double total = 0., worst = 0.;
    int paths = 0;
    for (int i = 0; i < Bank::count; ++i)
        for (int j = 0; j < Bank::count; ++j) {
            if (i == j)
                continue;
            const auto& a = Bank::site(i).spot;
            const auto& b = Bank::site(j).spot;
            const auto points = nav.path(a.p, b.p, false, a.h, b.h);
            const double gap = points.empty() ? 9999. : (points.back() - b.p).len();
            worst = std::max(worst, gap);
            total += nl::Pathfinder::length(points);
            ++paths;
            if (gap > .5)
                std::fprintf(stderr, "%d -> %d gap %.2f m\n", i, j, gap);
            REQUIRE(gap < .5);
            REQUIRE(!points.empty() && (points.front() - a.p).len() < .5);
            if (!points.empty()) {
                nl::Run sim(city);
                sim.place(a.p, 0., a.h);
                bool ok = true;
                for (size_t k = 1; k < points.size(); ++k) {
                    if (!walk(sim, points[k], 1. / 60., .27)) {
                        std::fprintf(stderr,
                                     "path %d -> %d stuck at %.3f %.3f@%.3f to waypoint %d/%d %.3f %.3f\n", i,
                                     j, sim.player.p.x, sim.player.p.z, sim.player.h, int(k),
                                     int(points.size()), points[k].x, points[k].z);
                        ok = false;
                        break;
                    }
                }
                REQUIRE(ok && Bank::nearby(sim.player) == j);
            }
        }
    std::printf("%d guided routes, %.1f m in total, worst endpoint gap %.3f m\n", paths, total, worst);
}
}

int main(int argc, char** argv) {
    if (argc != 2)
        return 2;
    std::ifstream in(argv[1], std::ios::binary);
    std::vector<std::uint8_t> data((std::istreambuf_iterator<char>(in)), {});
    nl::City city;
    if (!city.load(data.data(), data.size()))
        return 3;
    sites(city);
    routes(city);
    std::printf("%d map checks, %d failures\n", tests, failed);
    return failed ? 1 : 0;
}
