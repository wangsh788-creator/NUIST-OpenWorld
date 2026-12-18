#pragma once
#include "CoreMinimal.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Term/Semester.h"
#include <type_traits>

namespace nl::term_save {
// Share the field list on both paths. Never populate the live session until
// the entire optional section has been decoded and validated.
template <typename T, typename Visit> bool fields(T& s, Visit field) {
    auto& r = s.previous;
    auto& c = s.card;
    auto& d = c.courier;
    if (!field(TEXT("number"), s.number) || !field(TEXT("day"), s.day) ||
        !field(TEXT("previous"), r.taken, r.passed, r.attemptedCredits, r.earnedCredits, r.weightedTenths) ||
        !field(TEXT("balance"), c.balance) || !field(TEXT("purchases"), c.purchases[0], c.purchases[1]) ||
        !field(TEXT("order"), d.active, d.deadline, d.done, d.picked) ||
        !field(TEXT("library"), c.shift.sorted, c.shift.errors))
        return false;
    for (int i = 0; i < term::count; ++i) {
        auto& row = s.studies.rows[i];
        if (!field(FString::Printf(TEXT("course%d"), i), row.enrolled, row.attendance, row.coursework,
                   row.paper))
            return false;
    }
    for (int i = 0; i < int(c.history.size()); ++i) {
        auto& line = c.history[i];
        if (!field(FString::Printf(TEXT("receipt%d"), i), line.kind, line.amount, line.day, line.minute))
            return false;
    }
    for (int i = 0; i < term::friendCount; ++i) {
        auto& f = s.social.people[i];
        if (!field(FString::Printf(TEXT("roommate%d"), i), f.extra, f.attendances, f.reply, f.member,
                   f.registered, f.finished, f.shared))
            return false;
    }
    return true;
}

inline void Write(FJsonObject& root, const term::Semester& s) {
    auto body = MakeShared<FJsonObject>();
    body->SetNumberField(TEXT("schema"), 1);
    fields(s, [&](const FString& key, auto... value) {
        TArray<TSharedPtr<FJsonValue>> items;
        (items.Add(MakeShared<FJsonValueNumber>(double(value))), ...);
        body->SetArrayField(key, MoveTemp(items));
        return true;
    });
    root.SetObjectField(TEXT("semester"), body);
}

inline bool Read(const FJsonObject& root, int minute, term::Semester& target) {
    target = {};
    if (!root.HasField(TEXT("semester")))
        return true;
    const TSharedPtr<FJsonObject>* body = nullptr;
    double version = 0;
    if (!root.TryGetObjectField(TEXT("semester"), body) || !body || !body->IsValid() ||
        !(*body)->HasTypedField<EJson::Number>(TEXT("schema")) ||
        !(*body)->TryGetNumberField(TEXT("schema"), version) || version != 1)
        return false;

    term::Semester candidate;
    bool ok = fields(candidate, [&](const FString& key, auto&... value) {
        const TArray<TSharedPtr<FJsonValue>>* items = nullptr;
        if (!(*body)->TryGetArrayField(key, items) || !items || items->Num() != int(sizeof...(value)))
            return false;
        int at = 0;
        auto one = [&](auto& out) {
            const auto& node = (*items)[at++];
            double n = 0;
            if (!node || node->Type != EJson::Number || !node->TryGetNumber(n) || !std::isfinite(n) ||
                n != std::floor(n) || std::abs(n) > term::CampusCard::cap)
                return false;
            if constexpr (std::is_same_v<decltype(out), bool&>) {
                if (n != 0 && n != 1)
                    return false;
                out = n == 1;
            } else
                out = int(n);
            return true;
        };
        return (one(value) && ...);
    });
    if (!ok || !candidate.valid(minute))
        return false;
    target = candidate;
    return true;
}
} // namespace nl::term_save
