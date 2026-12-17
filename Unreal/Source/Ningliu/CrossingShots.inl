// Only the offscreen review harness calls this. Use an isolated crossing
// against a real car and road. The paused view never advances an NPC route.
if (Shot.StartsWith(TEXT("crossing"))) {
    const bool rider = Shot == TEXT("crossingrider"), brush = Shot == TEXT("crossingbrush");
    const nl::V origin{-2188.2, 265.275}, f = nl::V{97.65, -9.25}.unit(), r = f.cw();
    EnableFreedom();
    FreeWarp({origin, 0.055, f.yaw()}, 0);
    Sim->skytime = 963.0;
    Weather = TargetWeather = 0.0;
    WeatherMode = 1;
    if (Flight.flying || Sim->driving != 0) {
        UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD crossing setup"));
        return;
    }
    auto& car = Sim->cars[0];
    car.speed = brush ? 2.65 : 23.0;
    car.vel = f * car.speed;
    Life->tick(0.01, *Sim);
    const auto kind = rider ? nl::LifeKind::Rider : nl::LifeKind::Walker;
    const auto found = std::find_if(Life->actors.begin(), Life->actors.end(),
                                    [&](const auto& actor) { return actor.kind == kind; });
    if (found == Life->actors.end()) {
        UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD no crossing actor"));
        return;
    }
    auto& a = *found;
    a.id = 3401;
    a.variant = 3;
    a.motion = {};
    a.speed = 0.0;
    a.pose = {car.pose.p + f * (car.halfLength() + (brush ? 0.62 : 3.6)) + r * 0.21, 0.055, r.yaw()};
    a.pose.h = City.ground(a.pose.p).h;
    if (Shot == TEXT("crossingmovie")) {
        Life->pauseActor(a.id, 2.0);
        bFirst = false;
        bFilmHide = true;
        bViewSet = false;
        return;
    }
    const double offset = Shot == TEXT("crossinglaunch") ? 0.121
                          : Shot == TEXT("crossingdown") ? 1.09
                          : Shot == TEXT("crossingup")   ? 2.12
                          : brush                        ? 0.147
                                                         : 0.442;
    constexpr double dt = 1.0 / 120.0;
    double elapsed = 0.0;
    for (int i = 0; i < 360; ++i) {
        nl::Commands command;
        command.view = f.yaw();
        AdvanceGameplay(dt, command);
        if (a.reaction.active || elapsed > 0.0)
            elapsed += dt;
        if (elapsed >= offset)
            break;
        a.reaction.swept = false;
    }
    UE_LOG(LogTemp, Display,
           TEXT("N219 CROSSING %s elapsed=%.3f lift=%.3f tumble=%.3f stagger=%.3f at %.2f %.2f"), *Shot,
           elapsed, a.lift, a.tumble, a.stumble, a.pose.p.x, a.pose.p.z);
    const nl::V target = car.pose.p + (a.pose.p - car.pose.p) * 0.61;
    const double span = (a.pose.p - car.pose.p).len();
    bFirst = false;
    bBreakFraming = true;
    CaptureFov = 60.0;
    BreakEye = FNLScene::World(target + r * 7.75 + f * 1.02, 2.65 + 0.3 * span);
    BreakAim = FNLScene::World(target, 0.95 + a.lift * 0.5);
    bPausedStory = false;
    ToastTime = 0.0;
    return;
}
