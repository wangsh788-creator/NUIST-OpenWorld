#include "BreakArchive.h"
#include <charconv>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <string>
using namespace nl;
namespace save = nl::break_save;

namespace {
int checks = 0, errors = 0;

void check(bool ok, const char* name) {
    ++checks;
    if (!ok && ++errors < 25)
        std::cerr << "FAILED " << name << '\n';
}

// Recorded in the offline campus simulator. The production map and its
// canonical dimensions are checked again by City::restoreBreak on replay.
const save::Data fixtures{1,
                          3,
                          1,
                          8253,
                          -1579.3499755859375,
                          258.10000610351562,
                          -.13657201993378038,
                          .99063014459040521,
                          .055,
                          .45759998321533202,
                          .45759998321533202,
                          5.0959998130798345,
                          0,
                          21.94297242589402,
                          2,
                          1635,
                          -1644.0199585078763,
                          269.3800048847981,
                          .16617944037645099,
                          .98609552965023106,
                          .055,
                          3.10,
                          4.2,
                          3.65,
                          0,
                          21.94297242589187,
                          3,
                          3425,
                          -1536.1276902246946,
                          142.39829761304392,
                          .1897669047339966,
                          .98182917142834902,
                          .055,
                          3.10,
                          4.2,
                          3.65,
                          0,
                          21.942972389081273};
const save::Data fence{
    1,    1,   4,    0, -1533.9916200150044, 414.07585947324895, -.042438009748913867, .99909910185554229, .055,
    1.94, 4.2, .312, 1, 22.013565581494319};

bool same(const save::Data& a, const save::Data& b) {
    if (a.size() != b.size())
        return false;
    for (size_t i = 0; i < a.size(); ++i)
        if (std::abs(a[i] - b[i]) > 1.e-7)
            return false;
    return true;
}

save::Data numbers(const save::Data& a) {
    save::Data b;
    for (auto v : a) {
        char buffer[96];
        auto token = std::to_chars(buffer, buffer + sizeof(buffer), v);
        double d = 0.;
        const auto read = std::from_chars(buffer, token.ptr, d);
        if (token.ec != std::errc{} || read.ec != std::errc{} || read.ptr != token.ptr)
            return {};
        b.push_back(d);
    }
    return b;
}

void checkBinding(City& city) {
    check(city.damage == nullptr, "initial damage pointer");
    DamageField live, candidate;
    city.damage = &live;
    live.allowFence = true;
    int vetoChecks = 0;
    candidate.allowWall = [&](const BreakSite& s) {
        ++vetoChecks;
        check(city.damage && city.damage != &live && !city.damage->allowFence, "callback sees staged world");
        return s.kind != ImpactKind::Building;
    };
    check(!save::decode(city, fixtures, candidate) && vetoChecks == 2 && candidate.sites.empty() &&
              city.damage == &live && live.sites.empty() && live.allowFence,
          "renderer veto after two successful rows is atomic");
    candidate.allowWall = [](const BreakSite&) {
        return true;
    };
    check(save::decode(city, fixtures, candidate) && candidate.sites.size() == 3 && city.damage == &live &&
              !candidate.allowFence && candidate.allowWall,
          "decode leaves old world active");
    if (candidate.sites.size() != 3) {
        city.damage = nullptr;
        return;
    }
    save::Data encoded;
    check(save::encode(candidate, encoded) && same(fixtures, numbers(encoded)), "numeric round trip");
    const auto tree = candidate.sites[0], wall = candidate.sites[1], building = candidate.sites[2];
    const auto intact = [&]() {
        return city.blocked(tree.point, 1., .1, .5) && city.blocked(wall.point, .055, .28, 1.7) &&
               city.blocked(building.point, .055, .28, 1.7);
    };
    const auto restored = [&]() {
        return !city.blocked(tree.point, 1., .1, .5) &&
               city.blocked((tree.point + tree.end()) * .5, .055, .1, 1.7) &&
               !city.blocked(wall.point, .055, .28, 1.7) && !city.blocked(building.point, .055, .28, 1.7);
    };
    check(intact(), "old collision untouched before commit");
    auto probe = [&]() {
        save::Binding binding(city, candidate);
        check(restored(), "candidate geometry visible while checking position");
        Run avatar(city);
        avatar.place(wall.point, wall.normal.yaw(), wall.base);
        check(avatar.postureFits(avatar.player, 0), "load into an existing opening");
        save::Binding nested(city, live);
        check(intact(), "nested check uses prior geometry");
        nested.restore();
        nested.restore();
        check(restored() && city.damage == &candidate, "manual restoration idempotent");
        return false;
    };
    check(!probe() && city.damage == &live && intact(), "early return after other validation restores pointer");
    {
        save::Binding binding(city, candidate);
        check(!save::decode(city, fixtures, candidate) && restored(), "never decode over active owner");
        binding.restore();
        check(intact(), "old geometry visible before visual clear");
        live = std::move(candidate);
        city.damage = &live;
    }
    check(restored() && !live.allowFence && live.allowWall && city.damage == &live,
          "commit restores collision and callback");
    save::Data story;
    check(save::encode(live, story), "F5 retains story overlay");
    live.allowFence = true;
    BreakSite rail{
        ImpactKind::Fence, 0, {fence[4], fence[5]}, {fence[6], fence[7]}, .055, 1.94, 4.2, .312, true,
        fence.back()};
    check(city.restoreBreak(rail) && live.sites.size() == 4, "sandbox-only fixture is physically valid");
    save::Data skipped{42.};
    check(!save::encode(live, skipped) && skipped == save::Data{42.}, "cannot serialize sandbox");
    live.allowFence = false;
    check(!save::encode(live, skipped) && skipped == save::Data{42.}, "fence has no archive ID");
    live.allowFence = true;
    candidate.allowWall = live.allowWall;
    check(save::decode(city, story, candidate) && candidate.sites.size() == 3 && !candidate.allowFence &&
              live.sites.size() == 4,
          "F5 validation keeps both versions separate");
    live = std::move(candidate);
    check(restored() && city.nearFence(rail.point, .31, .055) && city.damage == &live,
          "F5 restores story and fence");
    for (int version : {2, 3}) {
        candidate.allowWall = [](const BreakSite&) {
            return true;
        };
        check(save::decode(city, story, candidate), "old journey test starts from a changed scene");
        candidate.allowFence = true;
        check(save::decode(city, {}, candidate, false) && candidate.sites.empty() && !candidate.allowFence &&
                  candidate.allowWall && restored() && city.damage == &live,
              version == 2 ? "pre-overlay v2" : "pre-overlay v3");
        save::Binding bind(city, candidate);
        check(intact(), "legacy load sees original walkable map");
    }
    check(save::decode(city, save::Data{1, 0}, candidate) && candidate.sites.empty(),
          "explicit empty v1 extension");
    city.damage = nullptr;
    check(save::decode(city, story, candidate) && city.damage == nullptr, "null incoming pointer restored");
}

void corrupt(City& city) {
    DamageField live, candidate;
    city.damage = &live;
    live.allowFence = true;
    if (!save::decode(city, fixtures, candidate)) {
        check(false, "seed corruption suite");
        city.damage = nullptr;
        return;
    }
    save::Data preserved;
    save::encode(candidate, preserved);
    auto reject = [&](const save::Data& bad) {
        check(!save::decode(city, bad, candidate), "reject malformed extension");
        save::Data now;
        check(city.damage == &live && live.allowFence && live.sites.empty() && save::encode(candidate, now) &&
                  now == preserved && candidate.down(8253),
              "failed decode is atomic");
    };
    reject({});
    reject({1.});
    reject({1., 1.});
    reject({2., 0.});
    reject(fence);
    reject(save::Data(save::maxValues + save::width, 0.));
    for (size_t i = 0; i < fixtures.size(); ++i) {
        for (double value : {std::numeric_limits<double>::infinity(), -std::numeric_limits<double>::infinity(),
                             std::numeric_limits<double>::quiet_NaN()}) {
            auto data = fixtures;
            data[i] = value;
            reject(data);
        }
        auto data = fixtures;
        data.erase(data.begin() + i);
        reject(data);
    }
    for (double value : {-1., 0., 1.2, 2.5, 4., 257., 1.e12}) {
        auto d = fixtures;
        d[1] = value;
        reject(d);
        d = fixtures;
        d[2] = value;
        reject(d);
    }
    for (double value : {-1., 1.25, 2147483648., 1.e100}) {
        auto d = fixtures;
        d[3] = value;
        reject(d);
    }
    for (int i = 0; i < 3; ++i) {
        const int start = save::header + i * save::width;
        for (int col = 2; col <= 9; ++col) {
            auto d = fixtures;
            d[start + col] += 12.;
            reject(d);
        }
        for (double value : {-1., .5, 1., 2.}) {
            auto d = fixtures;
            d[start + 10] = value;
            reject(d);
        }
        for (double value : {-1., 0., .1, 1000.}) {
            auto d = fixtures;
            d[start + 11] = value;
            reject(d);
        }
        auto duplicate = fixtures;
        duplicate[1] = 4.;
        duplicate.insert(duplicate.end(), fixtures.begin() + start, fixtures.begin() + start + save::width);
        reject(duplicate);
    }
    city.damage = nullptr;
}

void capacity(City& city) {
    DamageField active, preview;
    city.damage = &active;
    for (int i = 0; i < int(city.poles.size()) && active.sites.size() < DamageField::limit; ++i) {
        const auto& pole = city.poles[i];
        if (std::abs(pole.top - 3.65) > .00001 || pole.bottom != 0. || pole.r <= 0. || pole.r > .65)
            continue;
        const V n = front(i * .62);
        const double width = pole.r * 1.76;
        city.restoreBreak({ImpactKind::Tree, i, pole.p, n, city.ground(pole.p + n * .4).h, width, width,
                           clamp(pole.r * 19.6, 1.6, 7.6), false, 10.});
    }
    save::Data data;
    check(active.sites.size() == DamageField::limit && save::encode(active, data) &&
              data.size() == save::maxValues,
          "maximum legal state");
    check(save::decode(city, numbers(data), preview) && city.damage == &active &&
              preview.sites.size() == DamageField::limit,
          "maximum-size decode");
    for (const auto& s : active.sites)
        check(preview.down(s.index), "all original IDs restored");
    data.push_back(1.);
    check(!save::decode(city, data, preview) && preview.sites.size() == DamageField::limit,
          "no overlong array");
    city.damage = nullptr;
}
}

int main(int argc, char** argv) {
    std::ifstream input(argc > 1 ? argv[1] : "Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(input)), {});
    City city;
    if (bytes.empty() || !city.load(bytes.data(), bytes.size()))
        return 2;
    checkBinding(city);
    corrupt(city);
    capacity(city);
    std::cout << checks << " overlay archive checks, " << errors << " failures\n";
    return errors ? 1 : 0;
}
