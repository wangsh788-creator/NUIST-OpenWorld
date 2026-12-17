if (page == ENLPage::Play && !M->bRide && !M->Line.state.aboard && driving < 0 && !M->Flight.flying &&
    !M->School.active() && !M->Bikes.toss.active() && !M->Track.active() && !M->Court.active() &&
    !M->Record.pending() && M->Sim->onFloor && !M->Action.drill.active() && !M->Bump.active() &&
    !M->Sim->inWater && M->Line.state.waiting < 0 && !M->Sim->metro.inside() && !M->Sim->metro.live()) {
    using SportSite = nl::sports::Site;
    const auto site = nl::sports::Field::here(pose);
    if (site != SportSite::Away) {
        const bool sprint = site == SportSite::Straight;
        const double w = 339.0, x = W - margin - w, y = margin + 66.0;
        rect(x, y, w, 81.0, BlueBlack, 0.92);
        rect(x, y, 4.0, 81.0, 0x63e4bf);
        word(site == SportSite::Main ? TEXT("中苑主田径场  ·  足球")
             : sprint                ? TEXT("风云赛场  ·  直跑道")
                                     : TEXT("风云赛场  ·  足球"),
             x + 17.0, y + 19.0, 16, Ice, true);
        badge(TEXT("H"), x + 17.0, y + 40.0, 32.0, 26.0, Sun, BlueBlack);
        word(sprint ? TEXT("百米计时  ·  与最佳配速同跑") : TEXT("带球射门  ·  点球  ·  绕桩"), x + 61.0,
             y + 53.0, 17, Ivory, true, 0.0, 1.0, false, w - 75.0);
    }
}
