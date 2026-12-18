// Three independent runs with a common 5.5 s timeline. Frame the middle
// third of each sensor, keeping the guard, rider and fence easy to follow.
const bool rush = beat == Beat::Rush, over = beat == Beat::Over;
if (!local) {
    TourPanel = rush ? 1 : over ? 2 : 3;
    if (rush)
        Act(nl::ui::GateChallenge);
    if (beat == Beat::Wait)
        Sim->duty = 6.8;
    bFirst = false;
}
if (rush) {
    if (local == 35)
        RushGate();
    if (local >= 108)
        cmd.throttle = .31;
    ViewIdle = 3;
} else if (over) {
    if (local == 11)
        LiftBike(false);
    if (local == 43)
        LiftBike(true);
} else {
    if (local == 43)
        SlipGate();
    if (Bikes.stage == 3)
        cmd.throttle = .31;
}
AdvanceGameplay(dt, cmd);
bBreakFraming = true;
const auto& car = Sim->cars[1].pose;
if (over) {
    const auto& p = Bikes.wallGoal;
    const auto forward = nl::front(p.ang);
    const auto side = forward.cw();
    const double pan = ramp(42, 100), top = ramp(39, 66) - ramp(68, 106);
    const auto centre = p.p + forward * (.44 + 3.64 * pan);
    BreakEye = FNLScene::World(centre - forward * (4.48 - 1.45 * pan) + side * (5.01 + .52 * pan),
                               p.h + 2.31 + 2.08 * pan);
    BreakAim = FNLScene::World(centre, p.h + 1.12 + 1.44 * top);
    CaptureFov = 79.;
} else {
    const auto& post = City.guards[2];
    const auto ahead = nl::front(car.ang);
    const auto side = ahead.cw();
    const auto toward = post.stand - car.p;
    const double exit = rush ? ramp(39, 77) : ramp(43, 89);
    const double bias = (rush ? .21 : .19) * (1. - exit);
    const double offset = rush ? 4.03 - 5.16 * exit : 4.53 - 3.35 * exit;
    BreakEye = FNLScene::World(car.p - ahead * 5.16 + side * offset, car.h + (rush ? 1.46 : 2.3) + .84 * eased);
    BreakAim = FNLScene::World(car.p + ahead * .46 + toward * bias, car.h + .99);
    CaptureFov = rush ? 78. : 73.;
    if (!rush && local < 43) {
        // First show the actual guard look away before following the bike.
        const auto front = (car.p - post.stand).unit();
        BreakEye = FNLScene::World(post.stand + front * (3.49 - .46 * ramp(0, 42)), 1.35);
        BreakAim = FNLScene::World(post.stand, 1.14);
        CaptureFov = 66.;
    }
}
if (last) {
    if (rush)
        verifyCut(Sim->breaches == 1 && Sim->driving == 1 && Sim->returnBike == -1 && Sim->escort == -1,
                  TEXT("rush"));
    else if (over)
        verifyCut(Bikes.stage == 3 && Sim->driving == -1, TEXT("toss"));
    else
        verifyCut(Bikes.stage == 3 && Sim->breaches == 0, TEXT("slip"));
}
