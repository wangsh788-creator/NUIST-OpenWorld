#pragma once
// Optional extension to version 3. Include next to JourneyLearning.inl.
#include "JourneyLearning.inl"
#include "ObservationSession.h"

namespace nl::field_save {
inline void Write(FJsonObject& root, const WeatherNotebook& observations) {
    TArray<TSharedPtr<FJsonValue>> rows;
    observations.write([&](const char* key, const WeatherNotebook::Row& values) {
        auto row = MakeShared<FJsonObject>();
        row->SetStringField(TEXT("key"), UTF8_TO_TCHAR(key));
        TArray<TSharedPtr<FJsonValue>> data;
        data.Reserve(WeatherNotebook::width);
        for (int value : values)
            data.Add(MakeShared<FJsonValueNumber>(double(value)));
        row->SetArrayField(TEXT("data"), MoveTemp(data));
        rows.Add(MakeShared<FJsonValueObject>(row));
    });
    root.SetArrayField(TEXT("observations"), MoveTemp(rows));
}

inline void Read(const FJsonObject& root, WeatherNotebook& observations) {
    WeatherNotebook staged;
    study_save::Rows(root, TEXT("observations"), [&](const FJsonObject& row, std::string_view key) {
        const TArray<TSharedPtr<FJsonValue>>* data = nullptr;
        if (!row.TryGetArrayField(TEXT("data"), data) || !data || data->Num() != WeatherNotebook::width)
            return;
        std::array<double, WeatherNotebook::width> values{};
        for (int i = 0; i < WeatherNotebook::width; ++i) {
            const auto& item = (*data)[i];
            if (!item || item->Type != EJson::Number || !item->TryGetNumber(values[i]) ||
                !FMath::IsFinite(values[i]))
                return;
        }
        staged.restore(key, values.data(), WeatherNotebook::width);
    });
    observations = staged;
}

template <class Check> inline void Verify(Check expectResult) {
    WeatherNotebook original, copy;
    WeatherNotebook::Row row{1, 2, 1439, 0, 0, 4, 20, 250, 120, 5, 1439, 0, 17, 240, 100, 3};
    original.restore(WeatherNotebook::site(1).key, row.data(), WeatherNotebook::width);
    original.track(4);
    auto root = MakeShared<FJsonObject>();
    Write(*root, original);
    FString text;
    TSharedPtr<FJsonObject> parsed;
    if (!expectResult(FJsonSerializer::Serialize(root, TJsonWriterFactory<>::Create(&text)) &&
                          FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(text), parsed) &&
                          parsed.IsValid(),
                      TEXT("field notebook JSON round trip")))
        return;
    Read(*parsed, copy);
    expectResult(copy.completed() == 1 && copy.records() == 2 && copy.tracked() == 4 &&
                     copy.entry(1).latest.minute == 0 && copy.entry(1).previous.minute == 1439 &&
                     copy.entry(1).latest.rain100 == 120 && copy.entry(1).previous.cloud8 == 3,
                 TEXT("field records survive across midnight and a new tracked site"));
    const FJsonObject legacy{};
    Read(legacy, copy);
    expectResult(copy.records() == 0 && copy.tracked() == -1,
                 TEXT("old saves clear stale field readings without affecting the journey"));
}

template <class Mode, class Check> inline void VerifyWorld(Mode& game, Check expectResult) {
    if (!game.bTest || !game.Sim)
        return;
    const auto saved = game.FieldBook;
    const bool passenger = game.Line.state.aboard;
    game.Line.state.aboard = true;
    expectResult(!game.ObservationContext().onFoot, TEXT("cannot observe while aboard E1"));
    game.Line.state.aboard = passenger;
    game.FieldBook.reset();
    for (int id = 0; id < WeatherNotebook::count; ++id) {
        const auto& site = WeatherNotebook::site(id);
        const auto p = site.spot;
        const auto floor = game.City.ground(p.p, p.h, 0.45);
        expectResult(!floor.wet && std::abs(floor.h - p.h) < 0.13 &&
                         !game.City.blocked(p.p, floor.h, 0.34, 1.82),
                     TEXT("observation point accessible"));
        const ObservationContext c{site.spot, 1026.0, 0.81, 359.0, 0, true};
        ObservationSession session;
        session.open(game.FieldBook, c);
        session.act(859, game.FieldBook, c);
        const auto r = WeatherReading::freeze(weather::sample(p.p, c.minute, c.weather, c.worldTime), c.minute);
        expectResult(session.id() == id && session.view() == ObservationView::Measure && session.reading() == r,
                     TEXT("station samples the same world clock as the sky without course prerequisites"));
        if (site.instrument == Instrument::Wind)
            session.act(865 + session.answer(), game.FieldBook, c);
        else {
            if (site.instrument == Instrument::Rain)
                session.act(site.duration == 5 ? 873 : 874, game.FieldBook, c);
            for (int n = 0; n < 65 && session.dial() != session.answer(); ++n)
                session.act(session.dial() < session.answer() ? 861 : 860, game.FieldBook, c);
        }
        auto offsite = c;
        offsite.onFoot = false;
        expectResult(session.act(864, game.FieldBook, offsite) == ObservationAction::Update &&
                         !game.FieldBook.entry(id).seen(),
                     TEXT("cannot submit after losing the physical context"));
        expectResult(session.act(864, game.FieldBook, c) == ObservationAction::Save &&
                         game.FieldBook.entry(id).latest == r,
                     TEXT("completed field measurement retained"));
    }
    const auto serialized = game.SaveText();
    game.FieldBook = saved;
    TSharedPtr<FJsonObject> json;
    if (!expectResult(FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(serialized), json) &&
                          json.IsValid(),
                      TEXT("world save includes notebook")))
        return;
    WeatherNotebook decoded;
    Read(*json, decoded);
    expectResult(decoded.completed() == 6 && decoded.completed(0) == 3 && decoded.completed(1) == 3 &&
                     decoded.records() == 6,
                 TEXT("all six sites retained alongside other systems"));
}
} // namespace nl::field_save
