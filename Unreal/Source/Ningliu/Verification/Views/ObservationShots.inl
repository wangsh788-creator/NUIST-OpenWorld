// Called by SetTestShot only. Use real observe actions, no replay-time save writes.
if (Shot.StartsWith(TEXT("observe"))) {
    using Meter = nl::Instrument;
    EnableFreedom();
    const bool notes = Shot.Contains(TEXT("notes"));
    const bool done = Shot.Contains(TEXT("done")) || notes;
    const int last = Shot.Contains(TEXT("temp"))            ? 2
                     : Shot.Contains(TEXT("rain"))          ? 0
                     : Shot.Contains(TEXT("oval")) || notes ? 5
                                                            : 1;
    for (int site = notes ? 0 : last; site <= last; ++site) {
        const auto& station = nl::WeatherNotebook::site(site);
        const auto at = station.spot;
        SendTo(at.p, at.ang, at.h);
        Sim->skytime = 854.0 + site * 12.0;
        Weather = TargetWeather = station.instrument == Meter::Rain ? 0.86 : 0.39;
        WeatherMode = station.instrument == Meter::Rain ? 3 : 2;
        ToastTime = 0.0;
        if (Shot.Contains(TEXT("hint")))
            return;
        Act(nl::ui::Observation);
        if (Shot.Contains(TEXT("route")))
            return;
        if (Shot.Contains(TEXT("map"))) {
            Act(nl::ui::TrackStation);
            Open(ENLPage::Map);
            return;
        }
        Act(nl::ui::StartReading);
        if (!done) {
            if (Shot.Contains(TEXT("assist"))) {
                Act(nl::ui::SubmitReading);
                Act(nl::ui::SubmitReading);
                Act(nl::ui::AlignDial);
            }
            return;
        }
        if (station.instrument == Meter::Wind)
            Act(nl::ui::FirstDirection + FieldUI.answer());
        else {
            if (station.instrument == Meter::Rain)
                Act(station.duration == 5 ? nl::ui::FiveMinutes : nl::ui::TenMinutes);
            for (int j = 0; j < 65 && FieldUI.answer() != FieldUI.dial(); ++j)
                Act(FieldUI.answer() > FieldUI.dial() ? nl::ui::DialUp : nl::ui::DialDown);
        }
        Act(nl::ui::SubmitReading);
    }
    if (notes)
        Act(nl::ui::ShowNotes);
    return;
}
