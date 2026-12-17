#include "BusRecovery.h"
#include "CampusBusUI.h"
#include "BikeFleet.h"
#include <fstream>
#include <iterator>
#include <iostream>
#include <limits>

using namespace nl;
static int checks = 0, errors = 0;

static void check(bool ok, const char* desc, int stop, int id) {
    ++checks;
    if (!ok && ++errors < 27)
        std::cerr << "station " << stop << " vehicle " << id << " failed " << desc << "\n";
}

static bool same(const Pose& a, const Pose& b) {
    return (a.p - b.p).size2() < 1.e-9 && a.h == b.h && a.ang == b.ang;
}

int main(int argc, char** argv) {
    std::ifstream in(argc > 1 ? argv[1] : "Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
    City city;
    if (bytes.empty() || !city.load(bytes.data(), bytes.size()))
        return 2;
    Pathfinder nav(city);
    Run init(city);
    BikeFleet fleet;
    fleet.init(init);
    CampusBus line;
    if (!line.build(city, nav) || line.stops.size() != 6)
        return 3;
    int scenarios = 0;
    for (int stop = 0; stop < 6; ++stop)
        for (int id : {0, 1, 2}) {
            const auto expect = [&](bool ok, const char* desc) {
                check(ok, desc, stop, id);
            };
            const int next = (stop + 1) % 6, after = (stop + 2) % 6;
            Run sim = init;
            auto bikes = fleet;
            auto& parked = sim.cars[id];
            const auto seat = line.stops[stop];
            if (!line.restore({seat.arrival + 11.55}))
                return 4;
            parked.pose = line.pose();
            parked.home = parked.pose;
            parked.speed = 0.;
            parked.vel = {};
            parked.braking = true;
            const Pose obstacle = parked.pose;
            expect(!city.blocked(obstacle.p, obstacle.h, parked.halfWidth(), parked.height()), "parkable road");
            if (id == 1)
                expect(city.scooterFits(obstacle.p, obstacle.ang, obstacle.h), "scooter fits");
            sim.driving = id;
            if (!sim.interact())
                return 5;
            if (bikes.valid(id))
                bikes.departed(sim, id);
            const auto path = nav.path(sim.player.p, seat.curb.p, false, sim.player.h, seat.curb.h);
            if (path.empty() || (path.back() - seat.curb.p).len() > 1.5)
                return 6;
            sim.place(seat.curb.p, seat.curb.ang, seat.curb.h);
            sim.metro.balance = 14;
            sim.metro.journeys = 3;
            if (!line.restore({seat.arrival + 1.}) || !line.board(sim.player) || !line.requestExit())
                return 7;
            for (int tick = 0; tick < 600; ++tick) {
                line.advance(.1, sim.player, false, &sim);
                bikes.tick(sim, .1, line.state.aboard);
            }
            const auto saved = line.state;
            if (saved.pace != 0. || !saved.aboard || line.currentStop() >= 0)
                return 8;
            ++scenarios;
            BusRecovery relief;
            auto rewind = [&]() {
                relief.reset();
                expect(line.restore(saved), "valid existing six-field state");
                sim.player = line.seat();
            };
            auto advance = [&](double dt, int frames) {
                for (int i = 0; i < frames; ++i) {
                    if (line.state.aboard || line.state.waiting >= 0)
                        line.advance(dt, sim.player, false, &sim);
                    else
                        line.tick(dt, false, &sim);
                    const auto result = relief.tick(line, sim, dt);
                    if (result.site >= 0)
                        return result;
                }
                return BusRecovery::Result{};
            };
            rewind();
            expect(advance(.1, 24).site < 0 && !relief.offered(line) && relief.release(line, sim) < 0,
                   "no premature R");
            expect(relief.tick(line, sim, 0.).site < 0 && relief.tick(line, sim, -1.).site < 0 &&
                       relief.tick(line, sim, std::numeric_limits<double>::quiet_NaN()).site < 0 &&
                       !relief.offered(line),
                   "pause and invalid delta");
            advance(.1, 1);
            expect(relief.offered(line) && relief.secondsLeft() == 13, "R offered after 2.5 seconds");
            const auto phase = line.state.phase;
            expect(relief.release(line, sim) == stop && line.nearStop(sim.player) == stop,
                   "return to previous curb");
            expect(!line.state.aboard && !line.state.requested && line.state.exitStop < 0 &&
                       line.state.phase == phase,
                   "manual release preserves timetable");
            expect(sim.metro.balance == 14 && sim.metro.journeys == 3 && !sim.metro.inside() && sim.onFloor &&
                       !sim.inWater,
                   "safe free landing");
            expect(same(obstacle, parked.pose) && relief.release(line, sim) < 0,
                   "vehicle untouched and R idempotent");
            const auto foot = sim.player;
            expect(advance(.1, 226).site == next && same(sim.player, foot),
                   "empty line continues after manual release");
            rewind();
            advance(.1, 149);
            expect(relief.offered(line) && relief.secondsLeft() == 1, "countdown");
            rewind();
            expect(!relief.offered(line) && advance(.1, 149).site < 0, "F5 and load reset elapsed");
            const auto arrival = advance(.1, 1);
            expect(arrival.site == next && arrival.event == CampusBus::Event::Alighted && !arrival.skipped,
                   "automatic booked landing");
            expect(!line.state.aboard && line.nearStop(sim.player) == next && line.doors() >= .999,
                   "correct curb including wrap");
            rewind();
            line.cancel();
            expect(advance(.05, 300).site == next && line.state.aboard && same(sim.player, line.seat()),
                   "optional rider remains seated");
            expect(line.alight(sim.player, &sim) && line.nearStop(sim.player) == next,
                   "ordinary F exit at new stop");
            rewind();
            busui::chooseExit(line, after);
            expect(advance(.1, 150).site == next && line.state.exitStop == after && line.state.aboard,
                   "future booking preserved");
            expect(line.advance(line.eta(after) + .65, sim.player, false, &sim) == CampusBus::Event::Alighted &&
                       line.nearStop(sim.player) == after,
                   "future reservation honored");
            rewind();
            line.state.aboard = false;
            line.cancel();
            sim.player = line.stops[next].curb;
            expect(line.queue(sim.player), "queue at next stop");
            line.advance(line.waitTime() + .035, sim.player, false, &sim);
            expect(!relief.offered(line) && line.state.waiting == next, "J cannot shortcut timer");
            expect(advance(.1, 150).event == CampusBus::Event::Boarded && line.state.aboard,
                   "queued pickup after incident");
            rewind();
            advance(.1, 100);
            parked.pose = init.cars[id].home;
            expect(advance(.1, 65).site < 0 && !relief.offered(line) && line.state.phase != saved.phase,
                   "transient obstruction clears normally");
            parked.pose = obstacle;
            rewind();
            line.state.aboard = false;
            line.cancel();
            sim.player = obstacle;
            expect(advance(.1, 249).site < 0, "extra grace period for nearby driver");
            expect(advance(.1, 1).site == next && same(sim.player, obstacle),
                   "nearby observer cannot freeze service");
            rewind();
            const auto count = sim.cars.size();
            auto block = [&](Pose where) {
                auto v = init.cars[2];
                v.pose = where;
                sim.cars.push_back(v);
            };
            block(line.stops[next].at);
            const auto skip = advance(.1, 150);
            expect(skip.site == after && skip.skipped && line.state.aboard && !line.state.requested,
                   "blocked station never silently alights at another stop");
            expect(line.alight(sim.player, &sim) && line.nearStop(sim.player) == after,
                   "explicit F at replacement station");
            rewind();
            line.state.aboard = false;
            line.cancel();
            sim.player = line.stops[next].curb;
            expect(line.queue(sim.player), "queue at blocked station");
            const auto left = advance(.1, 150);
            expect(left.skipped && left.event == CampusBus::Event::LeftQueue && !line.state.aboard &&
                       line.state.waiting < 0 && line.nearStop(sim.player) == next,
                   "explicitly cancel unreachable queue");
            rewind();
            for (int i = 0; i < 6; ++i)
                if (i != next)
                    block(line.stops[i].at);
            expect(advance(.1, 220).site < 0 && line.state.aboard && relief.offered(line),
                   "all bays blocked with manual recovery");
            expect(relief.release(line, sim) >= 0, "curb still reachable when every bay is occupied");
            rewind();
            for (int i = 0; i < 6; ++i) {
                auto p = line.stops[i].curb;
                p.ang = line.stops[i].at.ang;
                block(p);
            }
            expect(advance(.1, 159).site < 0 && relief.release(line, sim) < 0 && line.state.aboard &&
                       line.state.phase == saved.phase && line.state.requested,
                   "no invalid forced landing");
            sim.cars.resize(count);
            expect(advance(.1, 42).event == CampusBus::Event::Alighted, "periodic retry once available");
            expect(same(sim.cars[id].pose, obstacle) && sim.metro.balance == 14 && sim.metro.journeys == 3,
                   "preserve original car and fare across cases");
            rewind();
            line.state.aboard = false;
            line.cancel();
            sim.player = seat.curb;
            int resumed = 0;
            unsigned visited = 0;
            for (int i = 0; i < 7600; ++i) {
                if (advance(.1, 1).site >= 0)
                    ++resumed;
                if (line.currentStop() >= 0)
                    visited |= 1u << line.currentStop();
            }
            expect(resumed >= 3 && visited == 63u && same(sim.cars[id].pose, obstacle),
                   "unattended car remains while all six stations cycle");
            sim.cars[id].pose = seat.at;
            sim.player = seat.curb;
            relief.reset();
            line.restore({seat.arrival + 5.55});
            line.tick(.1, false, &sim);
            expect(line.state.pace == 0. && line.doors() > .999 && advance(.1, 252).site == next,
                   "recover even when blocked with doors open");
        }
    std::cout << scenarios << " station x vehicle cases, " << checks << " checks, " << errors << " failures\n";
    return scenarios == 18 && errors == 0 ? 0 : 1;
}
