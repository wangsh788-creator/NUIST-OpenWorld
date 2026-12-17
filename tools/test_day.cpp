// Standalone Win64 regression for the production Unreal C++ simulation.
// Reads the road data from the Windows delivery. No UI, profile or save files.
#include "BikeFleet.h"
#include "CampusLife.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string_view>
using namespace nl;

namespace {
void check(bool ok, const char* message) {
    if (!ok)
        throw std::runtime_error(message);
}

bool usable(const Pose& p) {
    return std::isfinite(p.p.x) && std::isfinite(p.p.z) && std::isfinite(p.ang) && std::isfinite(p.h) &&
           p.h >= -30. && p.h < 200.;
}

constexpr V visits[] = {{-1171.5, 464.6},   {-1351.07, 405.98}, {-1527.39, 253.4}, {-2373.1, 465.7},
                        {-2550.4, 543.7},   {-2828.7, 793.8},   {-1733., 197.83},  {-1233., 26.5},
                        {-2734.1, 683.4},   {-1912., 231.6},    {-1084.6, 134.2},  {-2326., 473.},
                        {-804.53, -953.67}, {-1894., 408.},     {-1934., 322.},    {-1376.082, 283.438}};
constexpr int rates[] = {5, 30, 12, 60, 10, 20};

struct Trial {
    City& city;
    Run r;
    BikeFleet fleet;
    CampusLife life;
    S8 train;
    int arrivals = 0, scans = 0, unlocks = 0, flat = 0, rentals = 0, returns = 0, restores = 0, water = 0,
        bus = 0, boundary = 0;
    int midnight = 0, frames = 0, segment = 0, ambient = 0;
    double elapsed = 0, previousRental = 0, longestGap = 0;
    std::array<bool, 58> used{};

    explicit Trial(City& c) : city(c), r(c), life(c), train(c) { fleet.init(r); }

    void reloadFleet() {
        const std::string state = fleet.encode();
        // Simulate an independent decoder with new, correct rack coordinates.
        Run scratch(city);
        BikeFleet copy;
        copy.init(scratch);
        check(copy.decode(state, r) && copy.encode() == state, "fleet round-trip differs");
        check(!copy.decode(state.substr(0, state.size() / 2), r) && copy.encode() == state,
              "truncated transfer");
        fleet = std::move(copy);
        ++restores;
    }

    void begin(int kind, double yaw) {
        if (r.driving >= 0) {
            const int old = r.driving;
            if (fleet.valid(old)) {
                r.driving = -1;
                fleet.departed(r, old);
            } else
                r.restoreVehicle();
        }
        fleet.scanned = fleet.pending = -1;
        r.place(visits[(segment * 7) % int(std::size(visits))], yaw, .06);
        life.reset();
        if (kind == 0)
            train.begin(false, (segment / 10) % 2, (segment % 20) == 0 ? 1 : -1);
        if (kind == 1 || kind == 3 || kind == 7) {
            for (int t = 0; t < 5; t++) {
                const auto reply = std::string_view(fleet.choose(r, t == 0 ? 1 : 3, true, yaw));
                if (reply != "needScan")
                    break;
                int id = fleet.pending;
                check(fleet.valid(id) && id != BikeFleet::own && fleet.scanned < 0, "scan not requested");
                check(std::string_view(fleet.scan(r, id, true)) == "needScan" && r.driving < 0,
                      "pre-scan unlock");
                ++scans;
                const auto ans = std::string_view(fleet.scan(r, id, false));
                reloadFleet();
                if (ans == "emptyBike") {
                    ++flat;
                    continue;
                }
                check(ans == "scanned" && std::string_view(fleet.scan(r, id, true)) == "enter", "unlock");
                ++unlocks;
                break;
            }
        } else if (kind == 2 || kind == 4) {
            // Rotate through the existing shuttles and sedans at their stops.
            const int id = kind == 2 ? ((segment / 10) % 2 ? 2 : 7) : ((segment / 10) % 2 ? 0 : 3);
            r.driving = id;
            r.restoreVehicle();
        } else if (kind == 5) {
            r.place({-2393., 223.}, 0, -1.31);
            check(r.inWater, "bad swimming location");
        } else if (kind == 6) {
            r.place({-1172., 462.5}, yaw, .05);
            if (!fleet.onQuest()) {
                check(std::string_view(fleet.choose(r, 0, true, yaw)) == "campusOnly" && r.driving < 0,
                      "summon outside");
                r.place({-1527.39, 253.4}, yaw, .06);
                fleet.choose(r, 0, true, yaw);
            }
        }
    }

    void inspect() {
        check(r.cars.size() == used.size() && usable(r.focus()), "non-finite player");
        for (int i = 0; i < int(r.cars.size()); i++) {
            const auto& v = r.cars[i];
            check(usable(v.pose) && std::isfinite(v.speed) && std::isfinite(v.spin), "vehicle pose");
            if (v.type == Type::Shuttle)
                check(city.busFits(v.pose.p, v.pose.ang, v.pose.h), "bus left campus");
            if (!fleet.valid(i))
                continue;
            if (!fleet.recovering(i))
                check(city.scooterFits(v.pose.p, v.pose.ang, v.pose.h), "scooter left campus");
            check(fleet.charge(i) >= 0. && fleet.charge(i) <= 100., "charge out of range");
            if (fleet.rented(i)) {
                check(i != BikeFleet::own && i != r.driving && i != fleet.scanned, "double rental");
                if (!used[i]) {
                    used[i] = true;
                    ++rentals;
                    longestGap = std::max(longestGap, elapsed - previousRental);
                    previousRental = elapsed;
                }
            } else if (used[i]) {
                used[i] = false;
                ++returns;
            }
        }
        for (const auto& a : life.actors) {
            check(usable(a.pose) && std::isfinite(a.speed) && std::isfinite(a.gait), "actor pose");
            if (a.kind == LifeKind::Rider)
                check(city.scooterFits(a.pose.p, a.pose.ang, a.pose.h), "ambient rider outside");
            if (a.kind == LifeKind::Shuttle) {
                check(city.busFits(a.pose.p, a.pose.ang, a.pose.h), "ambient shuttle left campus");
                ++ambient;
            }
        }
    }

    void run() {
        for (segment = 0; segment < 120; segment++) {
            const int kind = segment % 10, rate = rates[(segment + segment / 10) % int(std::size(rates))];
            const double dt = 1. / rate, yaw = ((segment * 17) % 61) * .1 - 3.;
            begin(kind, yaw);
            reloadFleet();
            for (int frame = 0; frame < rate * 120; frame++) {
                const double sec = frame * dt, phase = std::fmod(sec, 20.);
                const double before = r.skytime;
                if (kind == 0) {
                    const bool hadDoor = train.canExit();
                    train.tick(dt, true);
                    if (!hadDoor && train.canExit())
                        ++arrivals;
                    check(usable(train.car()), "train pose");
                    r.skytime = std::fmod(r.skytime + r.clockRate * dt, 1440.);
                } else {
                    Commands c;
                    c.view = yaw + std::floor(sec / 10.) * .75;
                    c.throttle = phase < 11. ? 1. : phase >= 14. && phase < 17. ? -.6 : 0.;
                    c.steer = phase < 5. ? 0. : std::sin(sec * .57 + segment) * .74;
                    c.brake = r.driving >= 0 && c.throttle == 0.;
                    c.sprint = r.driving < 0 && segment % 2 == 0;
                    c.jump = r.driving < 0 && frame % (rate * 8) == 2;
                    if (kind == 5) {
                        c.view = sec < 20. ? sec * 1.1 : 0.;
                        c.steer = 0.;
                        c.throttle = sec < 20. ? .12 : 1.;
                        c.jump = frame % rate == 0;
                    }
                    if (frame == rate * 52 && r.driving >= 0)
                        r.restoreVehicle();
                    if (frame == rate * 91 && r.driving >= 0) {
                        const int old = r.driving;
                        if (r.interact() && fleet.valid(old))
                            fleet.departed(r, old);
                    }
                    fleet.before(r, c);
                    r.tick(dt, c, (segment % 3) * .5);
                    if (r.driving < 0 && r.inWater)
                        ++water;
                    if (r.driving >= 0 && r.cars[r.driving].type == Type::Shuttle)
                        ++bus;
                    if (r.busBoundary)
                        ++boundary;
                }
                fleet.tick(r, dt, kind == 0);
                life.tick(dt, r);
                elapsed += dt;
                ++frames;
                check(r.skytime >= 0 && r.skytime < 1440., "clock range");
                if (r.skytime < before)
                    ++midnight;
                check(std::abs(std::remainder(r.skytime - 992. - elapsed * .1, 1440.)) < .00001, "clock drift");
                inspect();
                if ((frame + 1) % (rate * 24) == 0)
                    reloadFleet();
            }
            if (segment % 20 == 19)
                std::cout << "Hours simulated: " << (segment + 1) / 30. << " rentals: " << rentals
                          << " frames: " << frames << std::endl;
        }
        longestGap = std::max(longestGap, elapsed - previousRental);
        check(std::abs(elapsed - 14400.) < .00001 && midnight == 1 && std::abs(r.skytime - 992.) < .00001,
              "full day");
        check(rentals > 300 && returns > 300 && longestGap < 300., "rental turnover");
        check(scans >= 20 && unlocks >= 18 && water > 900 && bus > 2000 && ambient > 2000 && arrivals == 12,
              "missing exercise");
        std::cout << "DAY PASS frames=" << frames << " clock=" << r.skytime << " midnight=" << midnight
                  << " trainStops=" << arrivals << " rentals=" << rentals << " returns=" << returns
                  << " scans=" << scans << " flat=" << flat << " unlocks=" << unlocks
                  << " maxGap=" << longestGap << " fleetRestores=" << restores << " swimming=" << water
                  << " bus=" << bus << " boundaries=" << boundary << " ambientBus=" << ambient << '\n';
    }
};
}

int main() {
    std::ifstream in("Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    const std::vector<uint8_t> data((std::istreambuf_iterator<char>(in)), {});
    City town;
    if (!town.load(data.data(), data.size()))
        return 2;
    Trial test(town);
    try {
        test.run();
    } catch (const std::exception& e) {
        std::cerr << "DAY FAIL: " << e.what() << " segment=" << test.segment << " frame=" << test.frames
                  << " at " << test.r.focus().p.x << "," << test.r.focus().p.z << ",h=" << test.r.focus().h
                  << " train=" << test.arrivals << " bus=" << test.bus << " water=" << test.water
                  << " active=" << test.r.driving << "\n";
        return 1;
    }
    return 0;
}
