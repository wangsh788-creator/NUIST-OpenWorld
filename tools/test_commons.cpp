#include "TeachingPlan.h"
#include <cstdio>
#include <queue>
#include <fstream>
#include <cstdlib>
#include <set>
using namespace nl;

namespace {
long long checks = 0;
int current = 0;

void check(bool ok, int n) {
    ++checks;
    if (!ok) {
        std::fprintf(stderr, "%s, line %d\n", teachingSite(current).name, n);
        std::exit(1);
    }
}

#define ensure(q) check((q), __LINE__)
}

int main() {
    std::ifstream file("Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(file)), {});
    City city;
    ensure(city.load(bytes.data(), bytes.size()));
    Run sim(city);
    std::set<std::string> unique;
    int available = 0, rooms = 0, halls = 0;
    for (current = interiorCount; current < commonsEnd; current++) {
        const auto& building = teachingSite(current);
        auto at = building.outside();
        ensure(unique.emplace(commons::address(current).osm).second);
        ensure(schoolEntrance(at) == current);
        ensure((at.p - commons::address(current).landing).len() < .0001);
        ensure(!city.blocked(at.p, at.h, .341, 1.77));
        ensure(std::abs(city.ground(at.p).h - at.h) < .15);
        TeachingPlan p;
        p.enter(current);
        p.sync(sim);
        ensure(p.byDoor() && p.social() && p.canStand(p.pos) && p.here() == 0);
        ensure(sim.onFloor && p.rooms.size() == 1);
        ensure(sim.player.h == building.base);
        ensure((building.local(sim.player.p) - p.pos).len() < .0001);
        Commands input;
        input.throttle = 1.;
        input.view = p.facing;
        const auto start = p.pos;
        for (int i = 0; i < 15; i++) {
            p.walk(sim, 1. / 30., input);
            ensure(p.canStand(p.pos));
        }
        ensure((p.pos - start).len() > 1.);
        constexpr double cell = .1;
        constexpr int width = 268, height = 204;
        std::vector<bool> accessible(width * height, false);
        auto position = [&](int k) {
            return V{(k % width - width / 2) * cell, (k / width - height / 2) * cell};
        };
        auto index = [&](V u) {
            return int(std::round(u.x / cell)) + width / 2 + (int(std::round(u.z / cell)) + height / 2) * width;
        };
        std::queue<int> open;
        open.push(index(start));
        accessible[open.front()] = true;
        while (!open.empty()) {
            const int k = open.front();
            open.pop();
            auto pos = position(k);
            ensure(p.canStand(pos) && p.roomAt(pos) == 0 && p.ground(pos) == p.base());
            for (int to : {k + 1, k - 1, k + width, k - width}) {
                if (!accessible[to] && p.canStand(position(to))) {
                    open.push(to);
                    accessible[to] = true;
                }
            }
        }
        if (commons::kitchen(current)) {
            ++halls;
            for (int j = 0; j < 3; ++j) {
                V u = commons::buy(j);
                ensure(p.canStand(u) && accessible[index(u)] && commons::byWindow(u) == j);
            }
            ensure(accessible[index(commons::eat())] && p.canStand(commons::eat()));
            if (current == commons::dining) {
                p.pos = commons::eat();
                ensure(p.closestSeat() == commons::reserved && p.sit(commons::reserved));
                p.stand();
                ensure(p.canStand(p.pos));
            }
        } else if (commons::dorm(current)) {
            ++rooms;
            for (int j = 0; j < 4; ++j) {
                V u = commons::stop(j);
                ensure(p.canStand(u) && accessible[index(u)] && commons::byBed(u) == j);
            }
        }
        for (int j = 0; j < int(p.chairs.size()); ++j) {
            if (p.chairs[j].person >= 0)
                continue;
            V best;
            bool reached = false;
            for (int i = 0; i < int(accessible.size()); ++i)
                if (accessible[i] && (position(i) - p.chairs[j].p).size2() < 1.35 * 1.35) {
                    best = position(i);
                    reached = true;
                    break;
                }
            ensure(reached);
            p.pos = best;
            ensure(p.sit(j));
            p.sync(sim);
            ensure(p.seat == j);
            ensure(p.sight(p.pos, p.pos + V{0., -5.}, p.base() + 1., p.base() + 2.) >= 0.);
            p.stand();
            ensure(p.canStand(p.pos));
            ++available;
        }
        p.leave();
        ensure(!p.active());
    }
    ensure(rooms == 1 && halls == 6);
    std::printf("%d addresses, %d canteens, %d free seats, %lld checks passed\n", commons::count, halls,
                available, checks);
}
