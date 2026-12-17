#pragma once
// Optional extension to version 3. Include next to JourneyLearning.inl.
#include "JourneyLearning.inl"
#include "CampusContacts.h"

namespace nl::contact_save {
inline void Write(FJsonObject& root, const CampusContacts& contacts) {
    TArray<TSharedPtr<FJsonValue>> rows;
    contacts.write([&](const char* key, const CampusContacts::Row& values) {
        auto row = MakeShared<FJsonObject>();
        row->SetStringField(TEXT("key"), UTF8_TO_TCHAR(key));
        TArray<TSharedPtr<FJsonValue>> data;
        data.Reserve(CampusContacts::width);
        for (int value : values)
            data.Add(MakeShared<FJsonValueNumber>(double(value)));
        row->SetArrayField(TEXT("data"), MoveTemp(data));
        rows.Add(MakeShared<FJsonValueObject>(row));
    });
    root.SetArrayField(TEXT("contacts"), MoveTemp(rows));
}

inline void Read(const FJsonObject& root, CampusContacts& contacts) {
    CampusContacts staged;
    study_save::Rows(root, TEXT("contacts"), [&](const FJsonObject& row, std::string_view key) {
        const TArray<TSharedPtr<FJsonValue>>* data = nullptr;
        if (!row.TryGetArrayField(TEXT("data"), data) || !data || data->Num() != CampusContacts::width)
            return;
        std::array<double, CampusContacts::width> values{};
        for (int i = 0; i < CampusContacts::width; ++i) {
            const auto& item = (*data)[i];
            if (!item || item->Type != EJson::Number || !item->TryGetNumber(values[i]) ||
                !FMath::IsFinite(values[i]))
                return;
        }
        staged.restore(key, values.data(), CampusContacts::width);
    });
    contacts = staged;
}

template <class Check> inline void Verify(Check expectResult) {
    CampusContacts original, copy;
    const ContactContext c{1095.0, 0.5, true, false, 6, true};
    for (int i = 0; i < 3; ++i) {
        original.invite(i, i == 2 ? 1 : 0, c);
        original.interact(i, CampusContacts::meeting(i), c);
    }
    original.read(12, c);
    original.shot(false, c);
    original.study(4, c);
    original.interact(2, CampusContacts::meeting(2), c);
    original.track(1);
    auto root = MakeShared<FJsonObject>();
    Write(*root, original);
    FString text;
    TSharedPtr<FJsonObject> parsed;
    if (!expectResult(FJsonSerializer::Serialize(root, TJsonWriterFactory<>::Create(&text)) &&
                          FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(text), parsed) &&
                          parsed.IsValid(),
                      TEXT("roommates optional JSON round trip")))
        return;
    Read(*parsed, copy);
    expectResult(copy.active() == 2 && copy.tracked() == 1 && copy.unlocked() == 1 &&
                     copy.entry(0).pending.detail == 12 && copy.entry(1).pending.minute == 1095 &&
                     copy.entry(2).gifts[1].first.detail == 4 && copy.entry(2).affinity() == 40,
                 TEXT("active invitations, evidence, selected route and keepsakes survive"));
    const FJsonObject legacy{};
    Read(legacy, copy);
    expectResult(copy.active() == 0 && copy.tracked() == -1 && copy.unlocked() == 0,
                 TEXT("old journey clears stale invitations without inventing contacts"));
    auto malformed = MakeShared<FJsonObject>();
    malformed->SetStringField(TEXT("key"), UTF8_TO_TCHAR(CampusContacts::profile(1).key));
    TArray<TSharedPtr<FJsonValue>> strings;
    for (int i = 0; i < CampusContacts::width; ++i)
        strings.Add(MakeShared<FJsonValueString>(FString(TEXT("1"))));
    malformed->SetArrayField(TEXT("data"), MoveTemp(strings));
    TArray<TSharedPtr<FJsonValue>> mixed;
    mixed.Add(MakeShared<FJsonValueNull>());
    mixed.Add(MakeShared<FJsonValueObject>(malformed));
    mixed.Append(parsed->GetArrayField(TEXT("contacts")));
    root->SetArrayField(TEXT("contacts"), MoveTemp(mixed));
    Read(*root, copy);
    expectResult(copy.active() == 2 && copy.unlocked() == 1 && copy.tracked() == 1,
                 TEXT("malformed optional contact rows do not hide valid ones"));
}

// NingTest only. Exercise the real serializer without opening or changing a
// player slot, then restore the original contact bank before the next case.
template <class Mode, class Check> inline void VerifyWorld(Mode& game, Check expectResult) {
    if (!game.bTest || !game.Sim)
        return;
    const auto previous = game.Contacts;
    const bool aboard = game.Line.state.aboard;
    const ContactContext c{1012.0, 0.1, false, false, 2, true};
    game.Contacts.reset();
    for (int id = 0; id < CampusContacts::count; ++id) {
        game.Contacts.invite(id, 1, c);
        const auto actor = game.ContactActor(id, false);
        const auto normal = game.ContactActor(id, true);
        const auto home = CampusContacts::home(id);
        const auto floor = game.City.ground({actor.x, actor.z}, actor.h, 0.45);
        expectResult(!floor.wet && std::abs(floor.h - actor.h) < 0.13 &&
                         !game.City.blocked({actor.x, actor.z}, floor.h, 0.36, 1.84),
                     TEXT("roommate stands clear of geometry"));
        expectResult(normal.x == home.x && normal.z == home.z && normal.h == home.h,
                     TEXT("group shot keeps original roommates"));
    }
    game.Line.state.aboard = true;
    expectResult(!game.ContactContext().onFoot && !game.SideGuideAllowed(),
                 TEXT("E1 owns movement and route while aboard"));
    game.Line.state.aboard = aboard;
    const auto serialized = game.SaveText();
    game.Contacts = previous;
    TSharedPtr<FJsonObject> json;
    if (!expectResult(FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(serialized), json) &&
                          json.IsValid(),
                      TEXT("serialize world with optional contacts")))
        return;
    CampusContacts read;
    Read(*json, read);
    expectResult(read.active() == 3 && read.tracked() == 0 && read.entry(2).branch == 1,
                 TEXT("all three active invitations present in journey"));
}
} // namespace nl::contact_save
