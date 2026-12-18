// Normal roam entry points and live rounds. Keep this separate from the
// legacy break reel, which always exercises car impacts at ground height.
if (Shot.StartsWith(TEXT("kit"))) {
    EnableFreedom();
    FreeWarp({{-1510.2, 307.5}, .055, -.14}, -1);
    Sim->skytime = 884;
    WeatherMode = 1;
    if (Shot == TEXT("kitmenu")) {
        FreeAction(nl::ui::Roam);
        return;
    }
    const bool tank = Shot.Contains(TEXT("tank"));
    const bool heli = Shot.Contains(TEXT("heli"));
    const bool range = Shot.Contains(TEXT("target"));
    const bool wall = Shot.Contains(TEXT("wall")) || Shot.Contains(TEXT("collapse")) ||
                      Shot.Contains(TEXT("restore")) || Shot.Contains(TEXT("breach"));
    const auto item = tank                                    ? nl::Gear::Tank
                      : heli                                  ? nl::Gear::Heli
                      : Shot.Contains(TEXT("pistol"))         ? nl::Gear::Pistol
                      : wall || Shot.Contains(TEXT("rocket")) ? nl::Gear::Launcher
                                                              : nl::Gear::Carbine;
    const nl::V face{-1536.25, 141.765}, outward{.18971, .98184};
    if (wall)
        FreeWarp({face + outward * 17.0, .055, (outward * -1).yaw()}, -1);
    FreeAction(nl::ui::Roam);
    if (Shot == TEXT("kitwall") || Shot == TEXT("kitcarbineaim") || Shot.Contains(TEXT("fire"))) {
        Act(nl::ui::FirstKit + int(item));
    } else {
        const FKey selectors[] = {EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine, EKeys::Hyphen};
        auto press = [&](FKey k) { return k == selectors[int(item) - 1]; };
        auto hold = [](FKey) { return false; };
        auto axis = [](FKey, FKey) { return 0.0; };
        FNLInputFrame input{press, hold, axis, false, false, false, false, false, false, false, 0, false};
        ReadRoamKeys(input);
    }
    if (Page != ENLPage::Play || Kit.gear != item || Flight.flying || Sim->driving >= 0)
        UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD kit entry %s"), *Shot);
    nl::Commands key;
    if (wall)
        ViewPitch = .061;
    else if (heli) {
        ViewPitch = -.32;
        key.throttle = 1;
        key.steer = .49;
        Kit.input.climb = 1;
    } else if (tank) {
        key.throttle = .9;
        ViewPitch = -.23;
    } else
        ViewPitch = -.018;
    auto tick = [&](int count) {
        for (int j = 0; j < count; ++j) {
            key.view = ViewYaw;
            AdvanceGameplay(1. / 60., key);
        }
    };
    tick(heli ? 158 : tank ? 46 : 8);
    if (tank) {
        ViewYaw += .57;
        key.throttle = 0;
        tick(17);
    }
    Kit.scope = Shot.Contains(TEXT("scope"));
    if (range) {
        Kit.challenge(*Sim);
        if (Kit.kites.empty())
            UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD empty targets"));
    }
    Kit.input.aim = Shot.Contains(TEXT("aim"));
    if (Kit.input.aim)
        tick(21);
    if (wall) {
        const bool collapse = Shot.Contains(TEXT("collapse")) || Shot.Contains(TEXT("restore"));
        const int n = collapse ? 4 : 1;
        for (int shot = 0; shot < n; ++shot) {
            Kit.input.press = true;
            const int old = Kit.booms;
            for (int j = 0; j < 45 && Kit.booms == old; ++j)
                tick(1);
            if (shot + 1 < n)
                tick(122);
        }
        tick(Shot.Contains(TEXT("wall")) ? 8 : Shot.Contains(TEXT("falling")) ? 39 : 203);
        if (!BreakView.Count() || !BreakView.Modified(0) || !BreakView.Area(0) ||
            (collapse && Damage.sites.back().form != nl::BreakSite::Collapse))
            UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD live wall %s, cuts=%d"), *Shot, BreakView.Count());
        if (Shot.Contains(TEXT("restore"))) {
            RepairSite();
            RepairSite();
            if (BreakView.Count() || !Damage.sites.empty())
                UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD repair after launcher"));
        }
    } else if (Shot.Contains(TEXT("fire")) || range) {
        Kit.input.press = true;
        tick(heli ? 9 : tank ? 5 : 2);
        if (Kit.fired != 1)
            UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD fire %s"), *Shot);
    }
    UE_LOG(LogTemp, Display, TEXT("N219 PLAY %s gear=%d shots=%d impacts=%d targets=%d breaks=%d"), *Shot,
           int(Kit.gear), Kit.fired, Kit.booms, int(Kit.kites.size()), BreakView.Count());
    ToastTime = 0;
    return;
}
