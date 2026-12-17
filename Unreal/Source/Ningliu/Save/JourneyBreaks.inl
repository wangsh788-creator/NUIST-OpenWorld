#pragma once
#include "CoreMinimal.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "BreakArchive.h"

namespace nl::break_save {
inline bool Write(FJsonObject& root, const DamageField& field) {
    Data data;
    if (!encode(field, data))
        return false;
    if (field.sites.empty()) {
        root.RemoveField(TEXT("worldDamage"));
        return true;
    }
    TArray<TSharedPtr<FJsonValue>> array;
    array.Reserve(int32(data.size()));
    for (double v : data)
        array.Add(MakeShared<FJsonValueNumber>(v));
    root.SetArrayField(TEXT("worldDamage"), MoveTemp(array));
    return true;
}

inline bool Read(const FJsonObject& root, City& city, DamageField& output) {
    if (!root.HasField(TEXT("worldDamage")))
        return decode(city, {}, output, false);
    const TArray<TSharedPtr<FJsonValue>>* array = nullptr;
    if (!root.TryGetArrayField(TEXT("worldDamage"), array) || !array || array->Num() < header ||
        array->Num() > maxValues || (array->Num() - header) % width)
        return false;
    Data data;
    data.reserve(size_t(array->Num()));
    for (const auto& item : *array) {
        double v = 0.0;
        if (!item || item->Type != EJson::Number || !item->TryGetNumber(v) || !std::isfinite(v))
            return false;
        data.push_back(v);
    }
    return decode(city, data, output);
}
} // namespace nl::break_save
