#include "SoundClock.h"
#include "CourtPlay.h"
#include <fstream>
#include <iostream>
using namespace nl;

int main() {
    std::ifstream file("Unreal/Content/Campus/assets/routes.dat", std::ios::binary);
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(file)), {});
    City city;
    if (!city.load(data.data(), data.size()))
        return 2;
    int checks = 0, failed = 0;
    auto expect = [&](bool ok, const char* name) {
        ++checks;
        if (!ok && failed++ < 16)
            std::cerr << "FAIL " << name << '\n';
    };
    int footsteps = 0, shots = 0;
    using Step = StepClock::Mode;
    for (int fps : {10, 15, 20, 24, 30, 60, 90, 144, 240}) {
        for (double rate : {-1.49, 1.8, 2.1, 6.59, 2.32}) {
            StepClock sound;
            const auto type = rate < 0. ? Step::Push : Step::Walk;
            double a = 0.;
            int count = 0;
            sound.contact(type, 0.);
            const double stride = rate < 0. ? 1.55 : (rate > 4. ? 3.28 : 2.04);
            for (int j = 0; j < fps * 90; j++) {
                const double dt = std::min(.1, (1. + .32 * std::sin(.35 * j)) / fps);
                a += tau * dt * rate / stride;
                count += sound.contact(type, turn(a));
                expect(count == int(std::floor(std::abs(a) / halfTurn + .5)), "phase-locked stride");
            }
            footsteps += count;
            expect(!sound.contact(type, turn(a)), "still frame");
            expect(!sound.contact(Step::Rest, .2) && !sound.contact(Step::Office, 2.7), "pause or warp");
        }
        for (int stop : {0, 1}) {
            S8 train(city);
            train.begin(false, stop, stop ? -1 : 1);
            int names = 0, motors = 0;
            double speak = -1., motor = -1.;
            for (int j = 0; j < 27 * fps; ++j) {
                train.tick(1. / fps, true);
                if (train.announcement == (stop ? 4 : 2)) {
                    names++;
                    speak = double(j) / fps;
                }
                if (train.announcement == 6) {
                    motors++;
                    motor = double(j) / fps;
                }
            }
            expect(motors == 1 && names == 1 && train.canExit(), "one station, one motor");
            expect(std::abs(motor - speak - train.arrivalLead()) < 1.001 / fps, "arrival word at stop");
        }
        for (int i = 0; i < feng::count; ++i)
            for (int side : {-1, 1})
                for (double x : {-4., 0., 4.})
                    for (bool female : {false, true}) {
                        CourtPlay game;
                        const Pose p = {feng::court(i, x, side * 6.), feng::deck,
                                        turn((side < 0 ? halfTurn : 0.) - feng::angle(i))};
                        const double heading = CourtPlay::faceBasket(p, p.ang);
                        game.begin(p, heading, female);
                        expect(game.active() && game.end == side && game.courtId == i && game.aligned,
                               "outdoor aim");
                        game.step(game.ramp * game.ideal, p, heading, true, true);
                        int swish = 0, bounce = 0;
                        for (int j = 0; j < fps * 7 && !game.ready(); ++j) {
                            game.step(1. / fps, p, heading, false, false);
                            if (game.sound.swish) {
                                ++swish;
                                expect(game.made == 1, "swish on score");
                            }
                            if (game.sound.level > 0.)
                                ++bounce;
                        }
                        expect(game.made == 1 && game.ready() && game.attempts == 1 && swish == 1 &&
                                   bounce >= 1,
                               "basket, bounce and return");
                        expect(!game.within(feng::spawn((i + 1) % feng::count)), "adjacent court separate");
                        ++shots;
                    }
    }
    std::cout << "Audio: " << footsteps << " steps, " << shots << " outdoor attempts, " << checks << " checks, "
              << failed << " failures\n";
    return failed ? 1 : 0;
}
