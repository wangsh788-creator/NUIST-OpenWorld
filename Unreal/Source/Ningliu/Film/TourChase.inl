constexpr double road = nl::tau * 148. / 360.;
if (beat == Beat::Brawl) {
    if (!local) {
        EnableFreedom();
        SendTo({-1528.41, 254.47}, 0., .075);
        Sim->skytime = 999.7333;
        bFirst = false;
        Person.Gender = 0;
        ApplyLook();
        auto& bike = Sim->cars[1];
        auto p = Sim->player.p + nl::front(road) * 1.47;
        bike.pose = {p, City.ground(p).h, road};
        bike.sunk = bike.air = false;
        bike.vel = {};
        bike.speed = 0.;
    }
    const bool click = local == 10 || local == 20 || local == 32;
    ViewYaw = 0;
    Gesture = {click, click, false, ViewYaw};
    cmd.view = ViewYaw;
    AdvanceGameplay(dt, cmd);
    bBreakFraming = true;
    const auto p = Sim->player.p;
    BreakEye = FNLScene::World(p + nl::V{3.93 - .44 * eased, 1.29 - 1.74 * eased}, 1.39 + .52 * u);
    BreakAim = FNLScene::World(p + nl::V{0., -.56}, 1.33 - .19 * ramp(30, 68));
    CaptureFov = 65 + 4 * eased;
    if (last)
        verifyCut(Response.current() != nullptr, TEXT("fight"));
} else if (beat == Beat::Escape) {
    if (!local) {
        // Cut the wait. The engine still advances all AI and physics ticks.
        for (int tick = 0; tick < 15 * FilmRate && Response.current() && Response.current()->remaining() > 2.6;
             ++tick)
            AdvanceGameplay(dt, {});
        verifyCut(Sim->interact(1), TEXT("mount"));
        bFirst = false;
    }
    const auto* before = Response.current();
    const double gap = before ? before->distanceTo(ResponseTarget()) : 0.;
    const bool moving = before && before->here();
    ViewYaw =
        nl::turn(road + (local < 100 ? nl::halfTurn + .33 - .22 * ramp(15, 88) : -.14 + .14 * ramp(110, 173)));
    ViewPitch = local < 100 ? -.079 : -.19;
    ViewIdle = 0.;
    if (local == 100)
        bViewSet = false;
    Zoom = local < 100 ? 1.04 : .89;
    cmd.throttle = local >= 42 ? 1. : 0.;
    cmd.sprint = true;
    if (local >= 199) {
        cmd.brake = true;
        cmd.throttle = 0;
    }
    cmd.view = road;
    AdvanceGameplay(dt, cmd);
    const auto* response = Response.current();
    bBreakFraming = response && local < 125;
    if (bBreakFraming) {
        const auto officer = response->officer;
        auto chase = (Sim->focus().p - officer.p).unit();
        const double angle = ramp(30, 85);
        BreakEye = FNLScene::World(
            officer.p - chase * (3.06 + 1.87 * angle) + chase.cw() * (2.27 - .51 * angle), 2.02 + 1.22 * angle);
        BreakAim = FNLScene::World(officer.p + chase * std::min(gap * .38, 6.), 1.09);
        CaptureFov = 73. - 9. * angle;
    } else if (local == 125)
        bViewSet = false;
    if (local % 15 == 0 || (moving && !response))
        UE_LOG(LogTemp, Display, TEXT("N219 CHASE t=%d here=%d gap=%.2f drive=%d speed=%.2f %s"), local,
               int(moving), gap, Sim->driving, Sim->cars[1].speed, *Toast);
    if (local == 95)
        verifyCut(response && response->here(), TEXT("officer not pursuing"));
    if (last)
        verifyCut(!response && Sim->driving == 1 && Toast.Contains(TEXT("已甩开")), TEXT("escape"));
} else {
    AdvanceGameplay(dt, cmd);
}
