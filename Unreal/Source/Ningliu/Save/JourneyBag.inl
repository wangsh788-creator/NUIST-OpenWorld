#pragma once
// Optional extension. The original numeric "bag" remains the avatar's backpack.
#include "CoreMinimal.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "CampusBag.h"

namespace nl::bag_save {
inline void Write(FJsonObject& root, const CampusBag& bag) {
    TArray<TSharedPtr<FJsonValue>> data;
    data.Reserve(CampusBag::width);
    for (int value : bag.values())
        data.Add(MakeShared<FJsonValueNumber>(double(value)));
    root.SetArrayField(TEXT("carriedProps"), MoveTemp(data));
}

inline void Read(const FJsonObject& root, CampusBag& bag) {
    CampusBag staged;
    const TArray<TSharedPtr<FJsonValue>>* data = nullptr;
    if (root.TryGetArrayField(TEXT("carriedProps"), data) && data && data->Num() == CampusBag::width) {
        std::array<double, CampusBag::width> row{};
        bool ok = true;
        for (int i = 0; i < CampusBag::width; ++i) {
            const auto& item = (*data)[i];
            if (!item || item->Type != EJson::Number || !item->TryGetNumber(row[i]) ||
                !FMath::IsFinite(row[i])) {
                ok = false;
                break;
            }
        }
        if (ok)
            staged.restore(row.data(), CampusBag::width);
    }
    bag = staged;
}

template <class Check> inline void Verify(Check expectResult) {
    CampusBag original, restored;
    original.equip(8, 2);
    original.assign(1, original.current());
    original.stow();
    auto root = MakeShared<FJsonObject>();
    root->SetNumberField(TEXT("bag"), 4);
    Write(*root, original);
    FString text;
    TSharedPtr<FJsonObject> parsed;
    if (!expectResult(FJsonSerializer::Serialize(root, TJsonWriterFactory<>::Create(&text)) &&
                          FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(text), parsed) &&
                          parsed.IsValid(),
                      TEXT("cosmetic bag JSON round trip")))
        return;
    Read(*parsed, restored);
    expectResult(original.values() == restored.values() && parsed->GetNumberField(TEXT("bag")) == 4 &&
                     restored.visible(true) == 0 && restored.toggle() && restored.visible(true) == 8 &&
                     restored.mode() == 2 && restored.visible(false) == 0,
                 TEXT("hidden prop keeps its display mode independently of avatar backpack"));
    const FJsonObject legacy{};
    Read(legacy, restored);
    expectResult(restored.values() == CampusBag{}.values(), TEXT("legacy save starts with no visible props"));
    TArray<TSharedPtr<FJsonValue>> strings;
    for (int value : original.values())
        strings.Add(MakeShared<FJsonValueString>(FString::FromInt(value)));
    parsed->SetArrayField(TEXT("carriedProps"), MoveTemp(strings));
    Read(*parsed, restored);
    expectResult(restored.values() == CampusBag{}.values(),
                 TEXT("invalid optional prop data resets only cosmetic state"));
}
} // namespace nl::bag_save
