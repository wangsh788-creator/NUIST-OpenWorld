// A near-field instrument beacon. Use the map while another activity or
// closer interaction owns the screen. No world meshes or save data needed.
if (M->bGuide && M->ObservationContext().onFoot && M->Contacts.nearby(M->ContactHere()) < 0) {
    using Sites = nl::WeatherNotebook;
    const int here = Sites::nearby(pose);
    if (here >= 0 && M->ToastTime <= 0.0 &&
        !(M->JournalLive() && M->JournalAlert >= 0 && M->JournalUntil > M->Seconds)) {
        const auto& station = Sites::site(here);
        rect(C - 224.0, H - 164.0, 448.0, 44.0, BlueBlack, 0.94);
        rect(C - 215.0, H - 157.0, 36.0, 30.0, Sky);
        word(TEXT("O"), C - 197.0, H - 142.0, 18.0, Ink, true, 0.5);
        word(FString::Printf(TEXT("%s  ·  %s观测"), UTF8_TO_TCHAR(station.name),
                             UTF8_TO_TCHAR(Sites::instrument(here))),
             C - 161.0, H - 142.0, 18.0, Ivory, true, 0.0, 1.0, false, 364.0);
    } else if (here < 0 && M->PC()) {
        for (int site = 0; site < Sites::count; ++site) {
            const auto& station = Sites::site(site);
            const auto& p = station.spot;
            const double d = (pose.p - p.p).len();
            if (d > 41.0 || std::abs(pose.h - p.h) > 3.5 ||
                (M->Goal.IsSet && (M->Goal.Location - p.p).size2() < 2.0))
                continue;
            if (M->City.cameraFraction({pose.p, pose.h + 1.34, 0.0}, {p.p, p.h + 1.35, 0.0}, 0.03) < 1.0)
                continue;
            FVector2D pos;
            if (!M->PC()->ProjectWorldLocationToScreen(FNLScene::World(p.p, p.h + 1.44), pos, true))
                continue;
            const double px = pos.X / s, py = pos.Y / s;
            if (px < 118.0 || px > W - 118.0 || py < 215.0 || py > H - 274.0)
                continue;
            const double fadeByRange = 0.64 + 0.36 * nl::ease((41.0 - d) / 20.0);
            const uint32 accent = M->FieldBook.entry(site).seen() ? Ice : Sky;
            line(px, py + 12.0, px, py + 34.0, accent, 2.4, fadeByRange);
            diamond(px, py + 36.0, 5.0, accent, fadeByRange);
            rect(px - 97.0, py - 18.0, 194.0, 36.0, BlueBlack, 0.89 * fadeByRange);
            rect(px - 97.0, py - 18.0, 5.0, 36.0, accent, fadeByRange);
            word(FString::Printf(TEXT("%d  %s   %.0f m"), site + 1, UTF8_TO_TCHAR(Sites::instrument(site)), d),
                 px + 2.0, py, 17.0, Ivory, true, 0.5, fadeByRange, false, 176.0);
        }
    }
}
