#include "CampusSim.h"
#include <fstream>
#include <iostream>
using namespace nl;

int main() {
    std::ifstream file("Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(file)), {});
    City city;
    if (!city.load(bytes.data(), bytes.size()))
        return 1;
    int checked = 0, failed = 0;
    auto check = [&](bool ok, const char* msg) {
        ++checked;
        if (!ok && failed++ < 20)
            std::cerr << "FAIL " << msg << '\n';
    };
    for (int id : {0, 1, 2})
        for (int hz : {4, 15, 30, 59, 60, 90, 120, 240})
            for (double sign : {1., -1.}) {
                Run r(city);
                r.enableRoam();
                r.driving = id;
                auto& v = r.cars[id];
                const V start = {-700., -870.};
                v.pose = {start, city.ground(start).h, 0};
                const double indicated = sign > 0 ? 25. / 3.6 : -3.;
                v.speed = indicated;
                v.vel = front(0) * v.speed;
                Commands cmd;
                cmd.throttle = sign;
                cmd.speedLimit = std::abs(indicated);
                double travelled = 0;
                for (int i = 0; i < hz; ++i) {
                    r.tick(1. / hz, cmd);
                    travelled += r.lastDrive;
                    check(std::abs(v.speed - indicated) < 1e-5, "speedometer");
                }
                const double distance = std::abs(1.30 * indicated);
                check(std::abs((v.pose.p - start).len() - distance) < .0001, "actual distance");
                check(std::abs(travelled - distance) < .0001, "trip meter");
                check(std::abs(turn(v.spin - 1.30 * indicated / v.radius())) < .0001, "wheel rotation");
                check(std::abs(r.duty - 1.) < 1e-6, "world time");
                check(std::abs(r.skytime - (992. + r.clockRate)) < 1e-6, "day length");
                if (hz == 60 && sign > 0)
                    std::cout << "vehicle " << id << " displayed=" << v.speed * 3.6
                              << " world m/s=" << travelled << '\n';
                if (id == 1) {
                    v.speed = sign * 1.85;
                    v.vel = front(0) * v.speed;
                    cmd.walkRecovery = true;
                    const double previous = r.driven;
                    for (int i = 0; i < hz; ++i)
                        r.tick(1. / hz, cmd);
                    check(std::abs(r.driven - previous - 1.85) < 1e-5, "pushing remains on foot");
                }
            }
    std::cout << "Pace: " << checked << " checks, " << failed << " failures\n";
    return failed ? 1 : 0;
}
