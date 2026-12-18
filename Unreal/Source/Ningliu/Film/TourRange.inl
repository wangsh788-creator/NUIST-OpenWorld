// Stage at open points on the map. Every projectile, impact and repair
// goes through the normal sandbox input and the live collision solver.
const nl::V square{-1510.2, 307.5}, plaza{-1528.41, 253.49};
const nl::V face{-1536.25, 141.765}, outward{.18971, .98184};
if (!local) {
    EnableFreedom();
    Sim->skytime = 999.7333;
    WeatherMode = 1;
    Weather = TargetWeather = 0.;
    if (beat == Beat::Pistol || beat == Beat::Armor) {
        const bool tank = beat == Beat::Armor;
        FreeWarp({plaza + nl::V{0., tank ? 18. : 6.}, .055, 0.}, -1);
        Equip(tank ? nl::Gear::Tank : nl::Gear::Pistol);
    } else if (beat == Beat::Facade) {
        FreeWarp({face + outward * 11., .055, (outward * -1).yaw()}, -1);
        Equip(nl::Gear::Carbine);
    } else if (beat == Beat::Rocket) {
        FreeWarp({face + outward * 17., .055, (outward * -1).yaw()}, -1);
        Equip(nl::Gear::Launcher);
        // Start the take with the lower storey already opened. Keep the
        // loading cycles and the actual first two hits in the simulation.
        for (int j = 0; j < 142; ++j) {
            ViewPitch = j < 70 ? .061 : .373;
            Kit.input = {j == 0 || j == 71};
            cmd.view = ViewYaw;
            AdvanceGameplay(dt, cmd);
        }
    } else if (beat == Beat::Trunk) {
        nl::Pose spot{};
        double best = 1.e6;
        for (const auto& pole : City.poles) {
            if (std::abs(pole.top - 3.65) > .00001 || pole.bottom != 0. || pole.r > .65 || pole.r < .13)
                continue;
            const auto offset = pole.p - square;
            if (offset.size2() >= best || offset.len() < 4.)
                continue;
            const auto p = pole.p - offset.unit() * 7.8;
            const auto floor = City.ground(p);
            if (floor.wet || City.blocked(p, floor.h, .42, 2.))
                continue;
            const auto line = City.traceShot({p, floor.h + 1.6}, {pole.p, 1.4});
            if (line.kind != nl::ImpactKind::Tree || (line.at.p - pole.p).len() > .66)
                continue;
            spot = {p, floor.h, offset.yaw()};
            best = offset.size2();
        }
        verifyCut(best < 1.e6, TEXT("tree location"));
        FreeWarp(spot, -1);
        Equip(nl::Gear::Carbine);
    } else {
        FreeWarp({square, .055, beat == Beat::Fly ? .72 : -.14}, -1);
        if (beat == Beat::Fly) {
            FreeAction(nl::ui::FirstTime + 4);
            FreeAction(nl::ui::QuarterEarlier);
            FreeAction(nl::ui::QuarterEarlier);
            Equip(nl::Gear::Heli);
        } else {
            Equip(nl::Gear::Carbine);
            Kit.challenge(*Sim);
        }
    }
    ToastTime = 0.;
}
Kit.input = {};
if (beat == Beat::Armor || beat == Beat::Pistol) {
    const bool tank = beat == Beat::Armor;
    if (tank) {
        Kit.scope = local >= 37 && local < 92;
        cmd.throttle = local < 18 || local >= 100 ? .55 : 0.;
        cmd.brake = local >= 19 && local < 50;
    }
    auto person = plaza;
    double best = 4.;
    for (const auto& who : Kit.people) {
        const double d = (who.at.p - plaza).size2();
        if (d < best) {
            best = d;
            person = who.at.p;
        }
    }
    const auto offset = person - Sim->player.p;
    ViewYaw = offset.yaw();
    ViewPitch =
        tank && !Kit.scope ? -.123 : std::atan2(1.09 - (tank ? 2.68 : 1.60), offset.len() - (tank ? .91 : 0.));
    Kit.input.aim = tank ? local >= 31 && local < 90 : local >= 5 && local < 41;
    Kit.input.press = local == (tank ? 57 : 21);
} else if (beat == Beat::Trunk) {
    ViewPitch = -.035 + .24 * ramp(36, 74);
    Kit.input.held = local >= 14 && local < 30;
    Kit.input.aim = local < 29;
} else if (beat == Beat::Range) {
    const int slot = local < 38 ? 0 : 2;
    if (int(Kit.kites.size()) > slot) {
        const auto q = Kit.kites[slot].position(Kit.clock + .08);
        const auto offset = q.p - Sim->player.p;
        ViewYaw = nl::turn(ViewYaw + nl::turn(offset.yaw() - ViewYaw) * .33);
        ViewPitch = nl::mix(ViewPitch, std::atan2(q.h - Sim->player.h - 1.6, offset.len()), .33);
    }
    Kit.input.aim = local >= 10 && local < 66;
    Kit.input.held = (local >= 20 && local < 29) || (local >= 55 && local < 65);
    Kit.input.reload = local == 67;
} else if (beat == Beat::Facade) {
    ViewPitch = .083;
    Kit.input.held = local >= 8 && local < 42;
    Kit.input.aim = local < 38;
} else if (beat == Beat::Rocket) {
    ViewPitch = .172 + .10 * ramp(27, 70) - .246 * ramp(86, 134);
    ViewYaw = (outward * -1).yaw() + .286 - .268 * ramp(26, 70);
    Kit.input.press = local == 9 || local == 84;
    if (local == 140) {
        verifyCut(!Damage.sites.empty() && Damage.sites.back().form == nl::BreakSite::Collapse,
                  TEXT("collapse"));
        RepairSite();
    }
    if (local == 149)
        RepairSite();
} else if (beat == Beat::Fly) {
    cmd.sprint = true;
    cmd.throttle = ramp(22, 41);
    Kit.input.climb = local < 126 ? 1. : 0.;
    ViewPitch = -.23 - .36 * ramp(23, 106) + .39 * ramp(112, 163);
    ViewYaw = .72 + .61 * ramp(0, 89) - 1.90 * ramp(92, 172);
    Kit.input.held = local >= 78 && local < 105;
    if (local == 113)
        bHUD = false;
}
ViewIdle = 0;
cmd.view = ViewYaw;
const bool shot = Kit.input.press;
AdvanceGameplay(dt, cmd);
if (shot || local % 30 == 0)
    UE_LOG(
        LogTemp, Display,
        TEXT(
            "N219 TOUR KIT %d t=%d gear=%d persons=%d at=%.1f/%.1f view=%.3f hit=%d kind=%d range=%.2f fired=%d hits=%d cuts=%d %s"),
        int(beat), local, int(Kit.gear), int(Kit.people.size()), Sim->player.p.x, Sim->player.p.z, ViewYaw,
        Kit.sight.person, int(Kit.sight.kind), Kit.range, Kit.fired, Kit.impacts, int(Damage.sites.size()),
        UTF8_TO_TCHAR(Kit.feedback));
if (last) {
    if (beat == Beat::Pistol || beat == Beat::Armor)
        verifyCut(Kit.impacts > 0 && Response.current(), TEXT("NPC hit and dispatch"));
    if (beat == Beat::Range)
        verifyCut(Kit.strikes > 0, TEXT("range hit"));
    if (beat == Beat::Trunk)
        verifyCut(!Damage.sites.empty() && Damage.sites.back().kind == nl::ImpactKind::Tree, TEXT("tree"));
    if (beat == Beat::Rocket)
        verifyCut(Damage.sites.empty() && !BreakView.Count(), TEXT("repair"));
    if (beat == Beat::Facade)
        verifyCut(!Damage.sites.empty(), TEXT("carbine wall"));
    if (beat == Beat::Fly)
        verifyCut(Kit.heli() && Sim->player.h > 15, TEXT("takeoff"));
}
