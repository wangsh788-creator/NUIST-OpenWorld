#pragma once
#include "CampusSim.h"

namespace nl::break_save {
// Optional numeric array on the existing v2/v3 journey. Fixed IDs are
// independent of ImpactKind's declaration order. A fence has no story ID.
inline constexpr int version = 1, header = 2, width = 12, maxValues = header + width * DamageField::limit;
using Data = std::vector<double>;

class Binding final {
    City* city_;
    DamageField* previous_;

public:
    Binding(City& city, DamageField& field) : city_(&city), previous_(city.damage) { city.damage = &field; }

    Binding(const Binding&) = delete;
    Binding& operator=(const Binding&) = delete;

    ~Binding() { restore(); }

    void restore() {
        if (city_) {
            city_->damage = previous_;
            city_ = nullptr;
        }
    }
};

inline int code(ImpactKind kind) {
    switch (kind) {
        case ImpactKind::Tree:
            return 1;
        case ImpactKind::Wall:
            return 2;
        case ImpactKind::Building:
            return 3;
        default:
            return 0;
    }
}

inline bool parse(std::span<const double> row, BreakSite& s) {
    if (row.size() != width)
        return false;
    for (double v : row)
        if (!std::isfinite(v))
            return false;
    if (row[0] != 1.0 && row[0] != 2.0 && row[0] != 3.0)
        return false;
    if (row[1] < 0.0 || row[1] > double((std::numeric_limits<int>::max)()) || std::floor(row[1]) != row[1])
        return false;
    if (row[10] != 0.0 && row[10] != 1.0)
        return false;
    if (row[7] <= 0.0 || row[8] <= 0.0 || row[9] <= 0.0 || row[11] <= 0.0)
        return false;
    s.kind = row[0] == 1.0 ? ImpactKind::Tree : row[0] == 2.0 ? ImpactKind::Wall : ImpactKind::Building;
    s.index = int(row[1]);
    s.point = {row[2], row[3]};
    s.normal = {row[4], row[5]};
    s.base = row[6];
    s.height = row[7];
    s.width = row[8];
    s.depth = row[9];
    s.through = row[10] != 0.0;
    s.speed = row[11];
    return true;
}

inline bool encode(const DamageField& field, Data& output) {
    if (field.allowFence || field.sites.size() > DamageField::limit)
        return false;
    Data data;
    data.reserve(header + field.sites.size() * width);
    data.push_back(version);
    data.push_back(double(field.sites.size()));
    for (const auto& s : field.sites) {
        const std::array<double, width> row{double(code(s.kind)),
                                            double(s.index),
                                            s.point.x,
                                            s.point.z,
                                            s.normal.x,
                                            s.normal.z,
                                            s.base,
                                            s.height,
                                            s.width,
                                            s.depth,
                                            s.through ? 1.0 : 0.0,
                                            s.speed};
        BreakSite check;
        if (!parse(row, check))
            return false;
        data.insert(data.end(), row.begin(), row.end());
    }
    output = std::move(data);
    return true;
}

// Replay into a private map overlay. Neither the active field nor the output
// may change on a rejected entry, including a failure after many good rows.
// A missing extension is a pre-overlay journey. An explicit [] is damaged.
inline bool decode(City& city, std::span<const double> data, DamageField& output, bool present = true) {
    if (city.damage == &output || (!present && !data.empty()))
        return false;
    DamageField candidate;
    candidate.allowWall = output.allowWall;
    candidate.allowFence = false;
    if (present) {
        if (data.size() < header || data.size() > maxValues || data[0] != version ||
            (data.size() - header) % width || data[1] != double((data.size() - header) / width))
            return false;
        Binding scope(city, candidate);
        for (size_t offset = header; offset < data.size(); offset += width) {
            BreakSite site;
            if (!parse(data.subspan(offset, width), site) || !city.restoreBreak(site))
                return false;
        }
    }
    output = std::move(candidate);
    return true;
}
} // namespace nl::break_save
