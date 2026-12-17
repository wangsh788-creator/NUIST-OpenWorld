// Contact unlocks, position selection and portrait isolation on the shipped city.
#include "CampusPortrait.h"
#include <fstream>
#include <cstdio>
#include <iterator>
#include <limits>

namespace {
int checks = 0, failures = 0;

void check(bool ok, int line) {
    ++checks;
    if (!ok && ++failures < 16)
        std::fprintf(stderr, "failed line %d\n", line);
}

#define EXPECT(x) check((x), __LINE__)
using namespace nl;
using F = CompanionFrame;
using Result = F::Result;

void unlock(CampusContacts& c, int i) {
    ContactContext ctx;
    const auto site = c.meeting(i);
    c.invite(i, 0, ctx);
    c.interact(i, site, ctx);
    if (i == 0)
        c.read(1, ctx);
    else if (i == 1)
        c.shot(false, ctx);
    else
        c.interact(i, c.objective(2, 0), ctx);
    EXPECT(c.interact(i, site, ctx) == ContactEvent::Delivered);
}

void permissions() {
    CampusContacts c;
    EXPECT(!F::allowed(-1, c, true) && !F::allowed(5, c, true));
    for (int i = 0; i <= 3; ++i) {
        EXPECT(F::allowed(0, c, false) && F::allowed(4, c, true));
        for (int j = 0; j < 3; ++j)
            EXPECT(F::allowed(j + 1, c, false) == (j < i));
        EXPECT(F::allowed(4, c, false) == (i == 3));
        if (i < 3)
            unlock(c, i);
    }
}

void sweep(City& c) {
    Run run(c);
    CampusContacts contacts;
    F frame;
    int composed = 0, clear = 0;
    for (const auto p :
         {V{-1526.86, 266.45}, V{-2514.7084, 644.74}, V{-1331.74, 5.8}, V{-2384.334795, 399.850564},
          V{-1171.5, 464.6}, V{-1247., 79.3}, V{-1934, 322}, V{-1536., 262.}}) {
        for (int i = 0; i < 72; ++i) {
            run.place(p, i * tau / 72., c.ground(p).h);
            if (!run.onFloor || run.inWater || !run.postureFits(run.player, 0))
                continue;
            ++clear;
            const Pose start = run.player;
            for (int n = 1; n <= 4; ++n) {
                const int previous = frame.choice;
                const auto result = frame.arrange(n, run, contacts, true);
                EXPECT((run.player.p - start.p).size2() == 0. && start.h == run.player.h &&
                       start.ang == run.player.ang);
                if (result != Result::Ok) {
                    EXPECT(frame.choice == previous && result == Result::Occupied);
                    continue;
                }
                ++composed;
                EXPECT(frame.choice == n && frame.offset.len() <= .83);
                V centroid;
                for (int j = 0; j < 3; ++j) {
                    EXPECT(frame.includes(j) == (n == 4 || j == n - 1));
                    if (!frame.includes(j))
                        continue;
                    const auto& at = frame.guest[j];
                    centroid += at.p - run.player.p;
                    EXPECT((at.p - p).len() > 1.03 && std::abs(at.h - start.h) <= .16);
                    EXPECT(run.postureFits(at, 3, true) && run.postureFits(at, 6, true));
                    EXPECT(!c.fenceBetween(p, at.p, start.h) && !c.ground(at.p, at.h, .5).wet);
                    for (int k = 0; k < j; ++k)
                        if (frame.includes(k))
                            EXPECT((at.p - frame.guest[k].p).len() > 1.02);
                    for (int a = 0; a < 4; ++a) {
                        frame.animation = a;
                        const auto g = frame.gesture(j);
                        EXPECT(g == 0 || g == 3 || g == 6);
                    }
                }
                EXPECT((frame.offset - centroid / (n == 4 ? 4. : 2.)).len() < 1.e-7);
                EXPECT(frame.arrange(n, run, contacts, false) == Result::Locked && frame.choice == n);
            }
        }
    }
    std::printf("%d compositions, %d source orientations\n", composed, clear);
    EXPECT(clear >= 200 && composed > clear * 2);
    EXPECT(frame.arrange(0, run, contacts, false) == Result::Ok && frame.choice == 0);
    run.player.ang = std::numeric_limits<double>::quiet_NaN();
    EXPECT(frame.arrange(1, run, contacts, true) == Result::Unavailable);
    run.player.ang = 0.;
    run.driving = 0;
    EXPECT(frame.arrange(4, run, contacts, true) == Result::Unavailable);
    run.driving = -1;
    run.inWater = true;
    EXPECT(frame.arrange(2, run, contacts, true) == Result::Unavailable);
    run.inWater = false;
    run.onFloor = false;
    EXPECT(frame.arrange(3, run, contacts, true) == Result::Unavailable);
}
}

int main() {
    std::ifstream f("Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<std::uint8_t> data((std::istreambuf_iterator<char>(f)), {});
    nl::City c;
    if (!c.load(data.data(), data.size()))
        return 2;
    permissions();
    sweep(c);
    std::printf("Portraits: %d checks, %d failures\n", checks, failures);
    return failures != 0;
}
