// Included inside nl. A session owns its changes. The map arrays, obstacle
// IDs and their shared broad-phase grid stay immutable.
enum class ImpactKind {
    None,
    Tree,
    Pole,
    Wall,
    Building,
    Fence,
    Vehicle
};
struct ImpactContact;
struct Vehicle;

struct BreakSite {
    ImpactKind kind = ImpactKind::None;
    int index = -1;
    V point, normal; // Front of opening or trunk base. Inward/fall direction is -normal.
    double base = 0, height = 0, width = 0, depth = 0;
    bool through = false;
    double speed = 0;

    V across() const { return normal.cw(); }

    V end() const { return point - normal * depth; }
};

struct DamageField {
    static constexpr int limit = 256;
    std::vector<BreakSite> sites; // Append only. Restore through City::restoreBreak.
    bool allowFence = false;
    std::function<bool(const BreakSite&)> allowWall;

    void clear() {
        sites.clear();
        pieces.clear();
        rails.clear();
        fallen.clear();
        logs.clear();
    }

    bool down(int pole) const { return fallen.find(pole) != fallen.end(); }

private:
    friend class City;
    std::unordered_map<int, std::vector<Solid>> pieces;
    std::unordered_map<int, std::vector<FenceSpan>> rails;
    std::unordered_map<int, int> fallen;
    std::unordered_map<uint64_t, std::vector<int>> logs;
};
