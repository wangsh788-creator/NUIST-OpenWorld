if (!local) {
    if (beat == Beat::Doors) {
        Train->begin(false);
        Train->tick(22.14, true);
        RailStartWorld = 0.;
        WorldTime = 22.14;
    }
    if (beat == Beat::Dribble)
        FieldAction(0);
    if (beat == Beat::Impact) {
        verifyCut(BeginImpact(1, nl::ImpactKind::Tree, 1, 11.75), TEXT("impact start"));
        bFirst = false;
        bViewSet = false;
    }
    if (beat == Beat::Lean) {
        auto& bike = Sim->cars[1];
        bike.pose.p += nl::right(bike.pose.ang) * 4.6;
        Person.Gender = 1;
        ApplyLook();
    }
    if (beat == Beat::Drive) {
        auto& v = Sim->cars[0];
        const auto& cutroad = City.cuts[3];
        const double at = cutroad.end() - .98;
        v.pose = {cutroad.at(at, -1.83), cutroad.level(at), (cutroad.tangent(at) * -1.).yaw()};
        v.speed = 8.9;
        v.vel = nl::front(v.pose.ang) * v.speed;
        ViewYaw = v.pose.ang;
        ViewIdle = 3.;
        Zoom = .97;
    }
    if (beat == Beat::Street) {
        SendTo({-1510.2, 307.5}, .403, .06);
        NewCar(1);
        ToastTime = 0;
    }
}
switch (beat) {
    case Beat::Profile:
        if (local == 12)
            Profile(1, 1);
        if (local == 29)
            Profile(2, 1);
        break;
    case Beat::Course:
        if (local == 31)
            Act(nl::ui::FirstLessonAnswer + WeatherClass.question().correct);
        break;
    case Beat::Crawl:
    case Beat::Carry:
        cmd.throttle = .57;
        cmd.view = Sim->player.ang;
        ViewYaw = nl::turn(Sim->player.ang + 1.93 + .63 * eased);
        ViewIdle = 0;
        break;
    case Beat::Train:
        RailPan = -.27 + .56 * eased;
        break;
    case Beat::Metro:
        if (local == 7)
            Act(nl::ui::TransitCard);
        if (local == 49)
            Act(nl::ui::TapFare);
        break;
    case Beat::Unlock:
        if (local == 6 || local == 54)
            BikeAction(nl::ui::ScanBike);
        if (local == 35)
            BikeAction(nl::ui::AnotherBike);
        if (local == 83)
            BikeAction(nl::ui::UnlockBike);
        if (local > 83) {
            cmd.throttle = .89;
            cmd.steer = 1.;
        }
        break;
    case Beat::Lean:
        cmd.throttle = .37;
        cmd.steer = ramp(5, 14) * (1 - ramp(43, 61));
        ViewIdle = 0;
        ViewYaw = nl::turn(Sim->cars[1].pose.ang - .14 + .29 * eased);
        ViewPitch = -.13;
        Zoom = .74;
        break;
    case Beat::Lost:
        cmd.throttle = 1.;
        ViewIdle = 0.;
        ViewYaw = nl::turn(Sim->focus().ang + 1.34 - .38 * eased);
        ViewPitch = -.125;
        break;
    case Beat::Chalk:
    case Beat::Hall:
    case Beat::Home:
    case Beat::Dinner:
    case Beat::Passenger:
    case Beat::Rain:
        ViewYaw = nl::turn(ViewYaw + dt * (beat == Beat::Hall ? .114 : -.096));
        break;
    case Beat::Portrait:
        PhotoFov = 64. - 8. * eased;
        bFilmHide = local >= 40;
        break;
    case Beat::Street:
        cmd.throttle = .93;
        cmd.steer = local > 27 ? -.18 : 0.;
        ViewIdle = 2.;
        break;
    case Beat::Drive: {
        const auto& v = Sim->cars[0];
        const auto& route = City.cuts[3];
        const double s = route.local(v.pose.p).x;
        const nl::V ahead = route.at(s - 7.1, -1.83) - v.pose.p;
        const double angle =
            std::atan2(2. * v.axle() * ahead.dot(nl::right(v.pose.ang)), std::max(.1, ahead.size2()));
        cmd.steer = nl::clamp(angle * (1. + std::abs(v.speed) * .058) / .624, -1., 1.);
        cmd.speedLimit = 9.2;
        cmd.throttle = v.speed < 9.05 ? 1. : .19;
        if (local == 52) {
            bFirst = true;
            bViewSet = false;
            bFilmHide = true;
        }
        ViewIdle = 0;
        ViewYaw = nl::turn(v.pose.ang + .37 * nl::turn(ahead.yaw() - v.pose.ang));
        ViewPitch = bFirst ? -.061 : -.167;
        break;
    }
    case Beat::Impact:
        ViewIdle = 0;
        ViewYaw = Sim->focus().ang - 1.04 - .38 * eased;
        ViewPitch = -.139 - .046 * eased;
        Zoom = .8 - .105 * eased;
        break;
    case Beat::Vault:
        cmd.view = Sim->player.ang;
        cmd.jump = local == 0;
        cmd.allowTraversal = cmd.jumpHeld = true;
        cmd.throttle = Sim->traversal.active() ? 0. : 1.;
        if (Sim->traversal.active()) {
            ViewYaw = nl::turn(Sim->player.ang + .91 * ramp(2, 22));
            ViewPitch = -.26;
        }
        if (local == 12)
            verifyCut(Sim->traversal.active(), TEXT("climb"));
        break;
    case Beat::Swim:
        cmd.throttle = 1;
        cmd.view = 1.;
        cmd.sprint = true;
        ViewYaw = 2.35 - .91 * eased;
        ViewPitch = -.145 - .127 * eased;
        cmd.jump = local == 39;
        break;
    case Beat::Air:
        cmd.throttle = .95;
        cmd.steer = .23;
        ViewYaw = -.28 + .244 * eased;
        ViewPitch = -.33 + .131 * eased;
        Flight.ascend = .441;
        break;
    case Beat::Slalom:
        cmd.throttle = 1.;
        cmd.sprint = true;
        cmd.steer = local < 28 ? -.46 : .55;
        break;
    case Beat::Dribble:
        cmd.throttle = .86;
        cmd.view += .24 * eased;
        SportKeys.tap = local == 35;
        SportKeys.held = local >= 35 && local <= 48;
        break;
    case Beat::Lap:
        cmd.throttle = 1.;
        cmd.sprint = true;
        break;
    case Beat::Spar: {
        const auto& opponent = Action.drill;
        const bool ready = opponent.phase == nl::Sparring::Phase::Feint && opponent.timer > .135;
        const bool counter = ready && !Action.striking() && opponent.points != 1;
        Gesture = {counter, counter, opponent.points == 1 && local < 70, ViewYaw};
        ViewIdle = 1.;
        break;
    }
    default:
        break;
}
AdvanceGameplay(dt, cmd);
if (last) {
    if (beat == Beat::Metro)
        verifyCut(Sim->metro.balance == 18 && Sim->metro.journeys == 1 && !Sim->metro.inside(), TEXT("fare"));
    if (beat == Beat::Unlock)
        verifyCut(Sim->driving >= 0, TEXT("scan"));
    if (beat == Beat::Spar)
        verifyCut(Action.drill.points > 0, TEXT("sparring"));
}
