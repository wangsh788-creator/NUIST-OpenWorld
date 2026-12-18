// The three starting positions use the same free-travel warp as the map.
// After each cut send keys, pointer motion and menu selections to the game.
// Do not fabricate hits or intervene in the resulting simulation.
void ANingliuMode::KitFilm() {
    if (!bTest || !bFilm || !bKitFilm)
        return;
    constexpr int lead = 56, length = FilmRate * 72;
    constexpr double dt = 1.0 / FilmRate;
    const int n = FilmFrame;
    const nl::Pose square{{-1510.2, 307.5}, .055, -.14};
    ++TestFrame;
    if (n >= length) {
        if (TestFrame == lead + length + 1) {
            UAudioMixerBlueprintLibrary::StopRecordingOutputToAnyPath(this, EAudioRecordingExportType::WavFile,
                                                                      TEXT("mix"), TestDir);
            if (!Kit.heli() || Kit.strikes < 5 || Kit.booms < 9 || Sim->player.h < 45)
                UE_LOG(LogTemp, Error, TEXT("N219 KIT BAD flight or range"));
            UE_LOG(LogTemp, Display,
                   TEXT("N219 KIT FILM COMPLETE %d shots=%d strikes=%d booms=%d reloads=%d height=%.1f"), n,
                   Kit.fired, Kit.strikes, Kit.booms, Kit.fills, Sim->player.h);
        }
        if (TestFrame >= lead + length + 31)
            FPlatformMisc::RequestExit(false);
        return;
    }
    if (TestFrame == 1) {
        Start(false);
        EnableFreedom();
        FreeWarp(square, -1);
        Sim->skytime = 884;
        WeatherMode = 1;
        Weather = TargetWeather = 0;
        bGuide = bHUD = bMusic = true;
        bFirst = bFilmHide = bBreakFraming = false;
        SoundVolume = .86;
        ToastTime = 0;
    }
    if (TestFrame <= lead)
        return;
    if (n == 0)
        UAudioMixerBlueprintLibrary::StartRecordingOutput(this, 73.0f);

    nl::Commands cmd;
    FKey key;
    bool fire = false, rapid = false, aim = false;
    const double t = n * dt;
    auto ramp = [&](double begin, double end) {
        return nl::ease(nl::clamp((t - begin) / (end - begin), 0., 1.));
    };
    auto follow = [&](int index, double leadTime) {
        if (index >= int(Kit.kites.size()))
            return;
        const auto target = Kit.kites[index].position(Kit.clock + leadTime);
        const auto p = Sim->player;
        const auto offset = target.p - p.p;
        ViewYaw = nl::turn(ViewYaw + nl::turn(offset.yaw() - ViewYaw) * .21);
        const double h = p.h + (Kit.tank() ? 2.68 : 1.60);
        ViewPitch = nl::mix(ViewPitch, std::atan2(target.h - h, offset.len()), .21);
    };
    if (n < 18 * FilmRate) {
        if (n < 77) {
            cmd.throttle = 1;
            ViewPitch = -.17 + .14 * ramp(.1, 2.4);
            ViewYaw = -.34 + .35 * ramp(0, 2.42);
        }
        if (n == 77)
            FreeAction(nl::ui::Roam);
        if (n == 130)
            Act(nl::ui::FirstKit + int(nl::Gear::Pistol));
        if (n == 164)
            key = EKeys::G;
        if (n == 306)
            key = EKeys::Seven;
        if (n > 169 && n < 304) {
            follow(n < 214 ? 0 : n < 257 ? 2 : 4, .117);
            aim = n >= 185 && n < 299;
            fire = n == 201 || n == 244 || n == 287;
        }
        if (n > 307 && n < 471) {
            follow(n < 348 ? 2 : n < 385 ? 1 : n < 421 ? 3 : 5, .122);
            aim = n >= 324 && n < 462;
            rapid = (n >= 335 && n <= 344) || (n >= 372 && n <= 380) || (n >= 404 && n <= 416) ||
                    (n >= 446 && n <= 456);
        }
        if (n == 470)
            key = EKeys::R;
        if (n == 530)
            key = EKeys::G;
    } else if (n < 36 * FilmRate) {
        if (n == 540) {
            const nl::V face{-1536.25, 141.765}, outward{.18971, .98184};
            FreeWarp({face + outward * 17.0, .055, (outward * -1).yaw()}, -1);
            key = EKeys::Eight;
        }
        // Look up to the next floor, then across the damaged frontage.
        ViewPitch = .061 + .312 * ramp(20.7, 22.2) - .201 * ramp(23.6, 24.65) + .101 * ramp(26.3, 27.65) -
                    .246 * ramp(28.3, 30.35);
        ViewYaw = nl::V{-.18971, -.98184}.yaw() + .286 * ramp(23.55, 24.8) - .268 * ramp(26.1, 27.52);
        fire = n == 594 || n == 675 || n == 755 || n == 836;
        if (n == 928) {
            if (Damage.sites.size() != 4 || Damage.sites.back().form != nl::BreakSite::Collapse)
                UE_LOG(LogTemp, Error, TEXT("N219 KIT BAD collapse count=%d"), int(Damage.sites.size()));
            key = EKeys::End;
        }
        if (n == 991)
            RepairSite();
        if (n >= 993)
            ViewPitch += .224 * ramp(33.1, 35.8);
        if (n == 1078 && (!Damage.sites.empty() || BreakView.Count()))
            UE_LOG(LogTemp, Error, TEXT("N219 KIT BAD repair"));
    } else if (n < 50 * FilmRate) {
        if (n == 1080) {
            FreeWarp(square, -1);
            key = EKeys::Nine;
        }
        cmd.throttle = n < 1162 ? 1.0 : 0;
        cmd.steer = n < 1107 || n > 1151 ? 0 : .51;
        cmd.brake = n >= 1162 && n < 1193;
        if (n <= 1223) {
            ViewYaw = -.14 + 1.61 * ramp(36.2, 40.1);
            ViewPitch = -.28 + .29 * ramp(38.3, 40.4);
        }
        if (n == 1224 || n == 1410)
            key = EKeys::G;
        if (n == 1240 || n == 1380)
            key = EKeys::V;
        if (n > 1226 && n < 1380)
            follow(n < 1300 ? 0 : 2, .49);
        fire = n == 1276 || n == 1358;
        aim = n >= 1255 && n < 1376;
        if (n >= 1380) {
            ViewYaw = 1.3 - .63 * ramp(46, 49.95);
            ViewPitch = -.10 - .19 * ramp(46, 48.65);
            cmd.throttle = n >= 1414 && n < 1461 ? 1.0 : 0.0;
            cmd.brake = n >= 1461;
        }
    } else {
        if (n == 1500) {
            FreeWarp({square.p, square.h, .72}, -1);
            FreeAction(nl::ui::FirstTime + 4);
            FreeAction(nl::ui::QuarterEarlier);
            FreeAction(nl::ui::QuarterEarlier);
            key = EKeys::Hyphen;
        }
        ViewPitch = -.21 - .25 * ramp(51.9, 55.9) - .33 * ramp(56.1, 58.4) + .50 * ramp(60.45, 64.2) +
                    -.034 * ramp(66.1, 70.2);
        ViewYaw = .72 + .49 * ramp(50.2, 54.3) + .57 * ramp(55, 59) - 4.12 * ramp(60.5, 69.8);
        cmd.throttle = n > 1551 && n < 1701 ? 1.0 : n > 1845 && n < 2120 ? 1.0 : 0.0;
        cmd.sprint = n < 1670 || n > 1900;
        cmd.steer = n > 1804 && n < 1930 ? -1.0 : 0;
        rapid = (n >= 1742 && n < 1766) || (n >= 1786 && n < 1810);
        if (n == 2025)
            key = EKeys::F2;
    }

    Kit.input = {};
    cmd.view = ViewYaw;
    if (Page == ENLPage::Play && (key.IsValid() || Kit.active())) {
        auto press = [&](FKey k) {
            return k == key;
        };
        auto held = [&](FKey k) {
            return (k == EKeys::LeftMouseButton && rapid) || (k == EKeys::RightMouseButton && aim) ||
                   (k == EKeys::SpaceBar && (cmd.brake || (n > 1500 && n < 1685))) ||
                   (k == EKeys::LeftControl && n > 1915 && n <= 1960);
        };
        auto axis = [&](FKey pos, FKey) {
            return pos == EKeys::W ? cmd.throttle : cmd.steer;
        };
        FNLInputFrame input{press, held, axis, cmd.sprint, false, false, false, false, false, false, 0, fire};
        ReadKitKeys(input, cmd);
    }
    ViewIdle = 0;
    AdvanceGameplay(dt, cmd);
    if (n % FilmRate == 0 || fire)
        UE_LOG(LogTemp, Display,
               TEXT("N219 REEL %d gear=%d p=%.1f/%.1f/%.1f shots=%d hits=%d booms=%d cuts=%d block=%d"), n,
               int(Kit.gear), Sim->player.p.x, Sim->player.p.z, Sim->player.h, Kit.fired, Kit.strikes,
               Kit.booms, BreakView.Count(), int(Kit.rig.blocked));
    if (!bFilmProof || n % 15 == 0 || n == length - 1 || fire) {
        const auto dest = TestDir / FString::Printf(TEXT("frame_%05d.png"), n);
        FScreenshotRequest::RequestScreenshot(dest, false, false);
    }
    ++FilmFrame;
}
