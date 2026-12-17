#pragma once
#include "CampusResponse.h"
#include "Dom/JsonObject.h"

namespace nl::pursuit_save {
using Values = TArray<TSharedPtr<FJsonValue>>;

inline void Append(Values& values, Pose pose) {
    for (double n : {pose.p.x, pose.p.z, pose.h, pose.ang})
        values.Add(MakeShared<FJsonValueNumber>(n));
}

inline void Write(FJsonObject& root, const Arrival& a) {
    auto data = MakeShared<FJsonObject>();
    data->SetNumberField(TEXT("role"), int(a.whom));
    data->SetBoolField(TEXT("campus"), a.campus);
    data->SetNumberField(TEXT("when"), a.when);
    data->SetNumberField(TEXT("age"), a.age);
    data->SetNumberField(TEXT("building"), a.building);
    data->SetNumberField(TEXT("floor"), a.floor);
    Values poses, path, trail;
    Append(poses, a.site);
    Append(poses, a.officer);
    data->SetArrayField(TEXT("poses"), MoveTemp(poses));
    // 到场以后只用民警的当前位置，不能再把他放回事发点。
    if (!a.here()) {
        for (const auto& point : a.path)
            Append(path, point);
        data->SetArrayField(TEXT("path"), MoveTemp(path));
    }
    for (const auto& point : a.trail) {
        Append(trail, point.at);
        trail.Add(MakeShared<FJsonValueNumber>(point.building));
        trail.Add(MakeShared<FJsonValueNumber>(point.floor));
    }
    data->SetArrayField(TEXT("trail"), MoveTemp(trail));
    root.SetObjectField(TEXT("pursuit"), MoveTemp(data));
}

inline bool ValidFloor(double building, double floor) {
    if (!(building >= -1 && building < planSites && building == std::floor(building) && floor >= 0 &&
          floor == std::floor(floor)))
        return false;
    return building == -1 ? floor == 0 : floor < teachingSite(int(building)).levels;
}

inline bool ReadPose(const Values& values, int i, Pose& pose) {
    pose = {{values[i]->AsNumber(), values[i + 1]->AsNumber()},
            values[i + 2]->AsNumber(),
            values[i + 3]->AsNumber()};
    return pose.p.x >= -6200. && pose.p.x <= 2600. && pose.p.z >= -3800. && pose.p.z <= 4800. &&
           pose.h >= -12. && pose.h <= 100. && std::abs(pose.ang) <= 1000.;
}

inline bool ReadList(const FJsonObject& data, const TCHAR* key, int width, int limit, const Values*& values) {
    if (!data.TryGetArrayField(key, values) || !values || values->Num() % width ||
        values->Num() > width * limit)
        return false;
    for (const auto& v : *values)
        if (!v || v->Type != EJson::Number || !std::isfinite(v->AsNumber()))
            return false;
    return true;
}

inline bool Read(const FJsonObject& root, const Conduct& record, CampusResponse& response) {
    if (!root.HasField(TEXT("pursuit")))
        return true;
    const TSharedPtr<FJsonObject>* obj = nullptr;
    if (record.inside() || !root.TryGetObjectField(TEXT("pursuit"), obj) || !obj || !*obj)
        return false;
    const auto& data = **obj;
    Arrival a;
    double role, building, floor;
    if (!data.TryGetNumberField(TEXT("role"), role) ||
        !(role >= 1 && role < int(Role::Partner) && role == std::floor(role)) ||
        !data.TryGetBoolField(TEXT("campus"), a.campus) || !data.TryGetNumberField(TEXT("when"), a.when) ||
        !(a.when >= 0 && a.when < 1440) || !data.TryGetNumberField(TEXT("age"), a.age) ||
        !(a.age >= 0 && a.age <= Arrival::duration) || !data.TryGetNumberField(TEXT("building"), building) ||
        !data.TryGetNumberField(TEXT("floor"), floor) || !ValidFloor(building, floor))
        return false;
    a.whom = Role(int(role));
    a.building = int(building);
    a.floor = int(floor);
    if (record.pending() && (!a.here() || a.whom != record.whom || a.when != record.when))
        return false;

    const Values* values = nullptr;
    if (!ReadList(data, TEXT("poses"), 4, 2, values) || values->Num() != 8 || !ReadPose(*values, 0, a.site) ||
        !ReadPose(*values, 4, a.officer))
        return false;
    if (!a.here()) {
        if (!ReadList(data, TEXT("path"), 4, 112, values) || values->IsEmpty())
            return false;
        for (int i = 0; i < values->Num(); i += 4) {
            Pose point;
            if (!ReadPose(*values, i, point) || (point.p - a.site.p).len() > 20.0 ||
                (!a.path.empty() && (point.p - a.path.back().p).len() > 0.2))
                return false;
            a.path.push_back(point);
        }
        a.startApproach(a.age);
    }
    if (!ReadList(data, TEXT("trail"), 6, int(Arrival::trailLimit), values))
        return false;
    for (int i = 0; i < values->Num(); i += 6) {
        const double site = (*values)[i + 4]->AsNumber();
        const double level = (*values)[i + 5]->AsNumber();
        Pose pose;
        if (!ReadPose(*values, i, pose) || !ValidFloor(site, level))
            return false;
        a.trail.push_back({pose, int(site), int(level)});
    }
    response.call = MoveTemp(a);
    return true;
}
} // namespace nl::pursuit_save
