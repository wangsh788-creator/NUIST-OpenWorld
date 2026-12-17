#pragma once
// Optional per-entry fields in the same version 3 journey.
#include "CoreMinimal.h"
#include "Containers/StringConv.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "CampusJournal.h"
#include "CampusLessons.h"

namespace nl::study_save {
inline void Write(FJsonObject& root, const CampusJournal& journal, const CampusLessons& lessons) {
    TArray<TSharedPtr<FJsonValue>> footprints, courses;
    journal.write([&](const char* key, int first, int visits) {
        auto row = MakeShared<FJsonObject>();
        row->SetStringField(TEXT("key"), UTF8_TO_TCHAR(key));
        row->SetNumberField(TEXT("first"), first);
        row->SetNumberField(TEXT("visits"), visits);
        footprints.Add(MakeShared<FJsonValueObject>(row));
    });
    lessons.write([&](const char* key, int runs, int best, int last, int draft) {
        auto row = MakeShared<FJsonObject>();
        row->SetStringField(TEXT("key"), UTF8_TO_TCHAR(key));
        row->SetNumberField(TEXT("runs"), runs);
        row->SetNumberField(TEXT("best"), best);
        row->SetNumberField(TEXT("last"), last);
        row->SetNumberField(TEXT("draft"), draft);
        courses.Add(MakeShared<FJsonValueObject>(row));
    });
    root.SetArrayField(TEXT("journal"), MoveTemp(footprints));
    root.SetArrayField(TEXT("lessons"), MoveTemp(courses));
}

inline bool Number(const FJsonObject& row, const TCHAR* name, double& out) {
    return row.HasTypedField<EJson::Number>(name) && row.TryGetNumberField(name, out) && FMath::IsFinite(out);
}

template <class Visit> inline void Rows(const FJsonObject& root, const TCHAR* name, Visit visit) {
    const TArray<TSharedPtr<FJsonValue>>* array = nullptr;
    if (!root.TryGetArrayField(name, array) || !array)
        return;
    const int size = FMath::Min(64, array->Num());
    for (int i = 0; i < size; ++i) {
        const auto& item = (*array)[i];
        const TSharedPtr<FJsonObject>* row = nullptr;
        if (!item || !item->TryGetObject(row) || !row || !row->IsValid())
            continue;
        FString key;
        if (!(*row)->HasTypedField<EJson::String>(TEXT("key")) ||
            !(*row)->TryGetStringField(TEXT("key"), key) || key.IsEmpty() || key.Len() > 40)
            continue;
        const FTCHARToUTF8 utf8(*key, key.Len());
        visit(**row, std::string_view(utf8.Get(), size_t(utf8.Length())));
    }
}

inline void Read(const FJsonObject& root, bool metFriends, int journeys, CampusJournal& journal,
                 CampusLessons& lessons) {
    CampusJournal stagedJournal;
    CampusLessons stagedLessons;
    if (!root.HasField(TEXT("journal")))
        stagedJournal.seedLegacy(metFriends, journeys);
    Rows(root, TEXT("journal"), [&](const FJsonObject& row, std::string_view key) {
        double first = 0.0, visits = 0.0;
        if (Number(row, TEXT("first"), first) && Number(row, TEXT("visits"), visits))
            stagedJournal.restore(key, first, visits);
    });
    Rows(root, TEXT("lessons"), [&](const FJsonObject& row, std::string_view key) {
        double runs = 0.0, best = 0.0, last = 0.0, draft = 0.0;
        if (Number(row, TEXT("runs"), runs) && Number(row, TEXT("best"), best) &&
            Number(row, TEXT("last"), last) && Number(row, TEXT("draft"), draft))
            stagedLessons.restore(key, runs, best, last, draft);
    });
    journal = stagedJournal;
    lessons = stagedLessons;
}

// Synthetic JSON and value objects only. No player, screenshot, file or live game.
template <class Check> inline void Verify(Check expectResult) {
    using F = Footprint;
    CampusJournal journal, copy;
    CampusLessons lessons, restored;
    LessonSession ui;
    auto root = MakeShared<FJsonObject>();
    journal.record(F::Library, 1439.99, true);
    journal.record(F::MetroExit, 0.0, true);
    journal.record(F::Library, 12.0, true);
    ui.open(lessons, 0, true, true);
    for (int i = 0; i < 3; ++i) {
        ui.choose(lessons, ui.question().correct);
        ui.advance();
    }
    ui.retry();
    ui.choose(lessons, 2);
    ui.advance();
    ui.choose(lessons, 0);
    ui.open(lessons, 4, true, true);
    ui.choose(lessons, 1);
    Write(*root, journal, lessons);
    FString text;
    TSharedPtr<FJsonObject> parsed;
    if (!expectResult(FJsonSerializer::Serialize(root, TJsonWriterFactory<>::Create(&text)) &&
                          FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(text), parsed) &&
                          parsed.IsValid(),
                      TEXT("journal and lessons JSON round trip")))
        return;
    Read(*parsed, false, 0, copy, restored);
    expectResult(copy.unlocked() == 2 && copy.discovered(0) == F::Library &&
                     copy.entry(F::Library).visits == 2 && copy.entry(F::Library).firstMinute == 1439 &&
                     copy.entry(F::MetroExit).firstMinute == 0 && !copy.pending(),
                 TEXT("journal discovery order and midnight survive without notifications"));
    expectResult(restored.entry(0) == lessons.entry(0) && restored.entry(4) == lessons.entry(4) &&
                     restored.completed() == 1,
                 TEXT("independent drafts, last attempt and best score survive"));
    expectResult(ui.open(restored, 0, true, true) && ui.view() == LessonView::Feedback && ui.selected() == 0 &&
                     ui.index() == 1 && ui.advance() && ui.choose(restored, 2) && ui.progress().best == 100 &&
                     ui.progress().runs == 2,
                 TEXT("resumed course finishes once and preserves best score"));
    ui.open(restored, 4, true, false);
    ui.choose(restored, 0);
    expectResult(restored.entry(4) == lessons.entry(4),
                 TEXT("roaming answers leave the story draft unchanged"));
    const FJsonObject legacy{};
    Read(legacy, true, 3, copy, restored);
    expectResult(copy.entry(F::MetroExit).visits == 3 && copy.entry(F::GroupPhoto).firstMinute == -1 &&
                     copy.unlocked() == 2 && !copy.pending() && !restored.completed() &&
                     !restored.entry(4).started(),
                 TEXT("legacy slots import proven facts only and clear unrelated lessons"));
    Write(*root, CampusJournal{}, CampusLessons{});
    Read(*root, true, 3, copy, restored);
    expectResult(!copy.unlocked() && !restored.completed(),
                 TEXT("explicit empty arrays are distinct from an older save"));
    TArray<TSharedPtr<FJsonValue>> mixed;
    mixed.Add(MakeShared<FJsonValueNull>());
    mixed.Add(MakeShared<FJsonValueString>(FString(TEXT("unsupported"))));
    auto invalid = MakeShared<FJsonObject>();
    invalid->SetStringField(TEXT("key"), TEXT("library"));
    invalid->SetStringField(TEXT("first"), TEXT("10"));
    invalid->SetNumberField(TEXT("visits"), 1);
    mixed.Add(MakeShared<FJsonValueObject>(invalid));
    auto course = MakeShared<FJsonObject>();
    course->SetStringField(TEXT("key"), UTF8_TO_TCHAR(CampusLessons::lesson(2).key));
    course->SetNumberField(TEXT("runs"), 0);
    course->SetNumberField(TEXT("best"), 0);
    course->SetNumberField(TEXT("last"), 0);
    course->SetNumberField(TEXT("draft"), 12);
    mixed.Add(MakeShared<FJsonValueObject>(course));
    root->SetArrayField(TEXT("journal"), mixed);
    root->SetArrayField(TEXT("lessons"), mixed);
    Read(*root, false, 0, copy, restored);
    expectResult(copy.unlocked() == 0 && restored.entry(2).draft == 12 && !restored.completed(),
                 TEXT("bad optional rows and numeric strings do not hide valid course rows"));
}
}
