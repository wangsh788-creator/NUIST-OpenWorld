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
            Act(857);
            Open(ENLPage::Map);
            return;
        }
        Act(859);
        if (!done) {
            if (Shot.Contains(TEXT("assist"))) {
                Act(864);
                Act(864);
                Act(885);
            }
            return;
        }
        if (station.instrument == Meter::Wind)
            Act(865 + FieldUI.answer());
        else {
            if (station.instrument == Meter::Rain)
                Act(station.duration == 5 ? 873 : 874);
            for (int j = 0; j < 65 && FieldUI.answer() != FieldUI.dial(); ++j)
                Act(FieldUI.answer() > FieldUI.dial() ? 861 : 860);
        }
        Act(864);
    }
    if (notes)
        Act(879);
    return;
}
