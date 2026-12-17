// Pure C++20. All tests use synthetic values only.
#include "BagSession.h"
#if defined(NL_CARRY_INTEGRATION)
#include "CampusCarryPose.h"
#endif
#include <cstdio>
#include <limits>
#include <set>
#include <string>
#include <vector>

namespace {
using Bag = nl::CampusBag;
using Look = nl::BagLook;
using Action = nl::BagAction;
using Note = nl::BagNotice;
using Menu = nl::BagSession;
int checks = 0, failed = 0;

void expect(bool value, const char* expression, int line) {
    ++checks;
    if (!value && ++failed < 30)
        std::fprintf(stderr, "line %d: %s\n", line, expression);
}

#define REQUIRE(...) expect((__VA_ARGS__), #__VA_ARGS__, __LINE__)

Bag roundtrip(const Bag& bag) {
    Bag result;
    int calls = 0;
    bag.write([&](const Bag::Row& r) {
        ++calls;
        std::array<double, Bag::width> numbers{};
        for (int j = 0; j < Bag::width; ++j)
            numbers[j] = r[j];
        REQUIRE(result.restore(numbers.data(), int(numbers.size())));
    });
    REQUIRE(calls == 1 && result.values() == bag.values());
    return result;
}

void basics() {
    Bag b;
    REQUIRE(b.item() == 0 && b.mode() == 0 && b.activeSlot() == -1 && !b.showing());
    REQUIRE(!b.stow() && b.visible(true) == 0 && b.visible(false) == 0);
    REQUIRE(Bag::find("newer_prop") == -1);
    REQUIRE(Bag::card(-1).name == Bag::card(0).name);
    REQUIRE(Bag::card(9).name == Bag::card(0).name);
    std::set<std::string> keys, names;
    for (int i = 1; i <= Bag::count; ++i) {
        const auto& card = Bag::card(i);
        REQUIRE(keys.insert(card.key).second);
        REQUIRE(names.insert(card.name).second);
        REQUIRE(Bag::find(card.key) == i && *card.story && *card.collection && *card.detail);
        REQUIRE(card.color >= 0x100000 && card.color <= 0xffffff);
    }
    REQUIRE(keys.size() == 8 && names.size() == 8);
    REQUIRE(b.preset(0) == Look{1, 1} && b.preset(1) == Look{4, 2} && b.preset(2) == Look{6, 1});
    REQUIRE(!b.equip(0, 1) && !b.equip(1, 0) && !b.equip(9, 1) && !b.equip(1, 3));
    REQUIRE(!b.recall(-1) && !b.recall(3) && !b.assign(-1, {1, 1}) && !b.assign(3, {2, 2}));
    REQUIRE(!b.assign(1, {0, 1}) && !b.assign(1, {1, 3}));
    REQUIRE(b.values() == Bag{}.values());
    REQUIRE(b.toggle() && b.item() == 1 && b.mode() == 1 && b.activeSlot() == 0);
    REQUIRE(b.turn() && b.item() == 1 && b.mode() == 2);
    REQUIRE(b.stow() && b.mode() == 0 && b.visible(true) == 0);
    REQUIRE(b.look() == Look{1, 2} && b.toggle() && b.mode() == 2);
    REQUIRE(b.cycle() && b.activeSlot() == 0);
    for (int i = 1; i <= 12; ++i)
        REQUIRE(b.cycle() && b.activeSlot() == i % 3);
    b.reset();
    REQUIRE(b.turn() && b.activeSlot() == 0);
    b.reset();
    REQUIRE(b.cycle() && b.activeSlot() == 0);
    roundtrip(b);
}

void matrix() {
    for (int id = 1; id <= 8; ++id)
        for (int mode : {1, 2})
            for (bool stowed : {false, true}) {
                Bag b;
                REQUIRE(b.equip(id, mode));
                if (stowed)
                    REQUIRE(b.stow());
                const auto before = b.values();
                for (int pass = 0; pass < 10; ++pass) {
                    REQUIRE(b.visible(false) == 0 && b.visible(true) == (stowed ? 0 : id));
                    REQUIRE(b.values() == before);
                }
                b = roundtrip(b);
                REQUIRE(b.rememberedMode() == mode && b.showing() == !stowed);
                REQUIRE(b.look() == Look{id, mode});
#if defined(NL_CARRY_INTEGRATION)
                for (bool allowed : {false, true})
                    for (bool first : {false, true}) {
                        REQUIRE(nl::carry::enabled(b.visible(allowed), b.mode(), first) ==
                                (allowed && !stowed && (!first || mode == 1)));
                        REQUIRE(b.values() == before);
                    }
#endif
                Bag hidden = b;
                hidden.stow();
                hidden = roundtrip(hidden);
                REQUIRE(hidden.toggle() && hidden.current() == Look{id, mode});
                REQUIRE(hidden.turn() && hidden.current() == Look{id, 3 - mode});
                for (int other = 1; other <= 8; ++other)
                    for (int posture : {1, 2}) {
                        const Look candidate{other, posture};
                        Bag swapped = b;
                        REQUIRE(swapped.equip(other, posture) == (stowed || !(candidate == b.current())));
                        REQUIRE(swapped.current() == candidate);
                        roundtrip(swapped);
                        for (int slot = 0; slot < 3; ++slot) {
                            Bag variant = b;
                            const int existing = b.slotOf(candidate);
                            REQUIRE(variant.assign(slot, candidate) == (existing != slot));
                            REQUIRE(variant.preset(slot) == candidate && variant.current() == b.current());
                            REQUIRE(variant.rememberedMode() == b.rememberedMode());
                            if (existing >= 0 && existing != slot)
                                REQUIRE(variant.preset(existing) == b.preset(slot));
                            for (int j = 0; j < 3; ++j) {
                                REQUIRE(variant.slotOf(variant.preset(j)) == j);
                                REQUIRE(Bag::valid(variant.preset(j)));
                            }
                            variant = roundtrip(variant);
                            const auto was = variant.current();
                            REQUIRE(variant.recall(slot) == !(was == candidate));
                            REQUIRE(variant.activeSlot() == slot && variant.current() == candidate);
                            REQUIRE(variant.cycle() && variant.activeSlot() == (slot + 1) % 3);
                        }
                    }
            }
}

void controller() {
    Bag b;
    Menu ui;
    auto click = [&](int code) {
        return ui.act(code, b);
    };
    REQUIRE(click(900) == Action::Update && ui.id() == 1 && ui.mode() == 1);
    const auto legacy = b.values();
    for (int j = 0; j < 8; ++j) {
        REQUIRE(click(901 + j) == Action::Update && ui.id() == j + 1);
        for (int pose : {1, 2}) {
            REQUIRE(click(909 + pose) == Action::Update && ui.mode() == pose);
            REQUIRE(b.values() == legacy);
        }
    }
    REQUIRE(click(921) == Action::Close && b.values() == legacy);
    click(900);
    REQUIRE(click(923) == Action::Update && ui.id() == 8);
    REQUIRE(click(924) == Action::Update && ui.id() == 1);
    REQUIRE(click(933) == Action::Update && ui.id() == 5);
    REQUIRE(click(934) == Action::Update && ui.id() == 1);
    REQUIRE(click(935) == Action::Update && ui.id() == 4);
    REQUIRE(click(936) == Action::Update && ui.id() == 1);
    REQUIRE(click(925) == Action::Update && ui.mode() == 2);
    REQUIRE(click(926) == Action::Save && b.current() == Look{1, 2});
    REQUIRE(click(912) == Action::Update && ui.notice() == Note::Already);
    REQUIRE(click(913) == Action::Save && b.item() == 1 && !b.showing() && ui.notice() == Note::Stowed);
    REQUIRE(click(913) == Action::Save && b.current() == Look{1, 2} && ui.notice() == Note::Restored);
    REQUIRE(click(914) == Action::Update && ui.assigning());
    for (int action : {901, 908, 910, 911, 912, 913, 914, 915, 917, 925, 927, 928, 929, 930, 933, 934})
        REQUIRE(click(action) == Action::Ignored);
    REQUIRE(click(923) == Action::Update && ui.lastSlot() == 2);
    REQUIRE(click(926) == Action::Save && !ui.assigning() && ui.notice() == Note::Assigned);
    REQUIRE(b.preset(2) == Look{1, 2} && b.preset(0) == Look{1, 1});
    click(914);
    click(918);
    REQUIRE(ui.notice() == Note::Swapped && b.preset(0) == Look{1, 2} && b.preset(2) == Look{1, 1});
    click(914);
    REQUIRE(click(918) == Action::Update && ui.notice() == Note::Already);
    const auto main = b.values();
    click(903);
    click(914);
    REQUIRE(click(921) == Action::Update && !ui.assigning() && b.values() == main);
    REQUIRE(click(922) == Action::Close && b.values() == main);
    REQUIRE(click(900) == Action::Update && ui.preview() == b.look());
    REQUIRE(click(916) == Action::Save && ui.preview() == b.preset(1));
    REQUIRE(click(927) == Action::Save && !b.showing());
    REQUIRE(click(928) == Action::Save && b.showing() && b.current() == Look{4, 1});
    REQUIRE(click(929) == Action::Save && b.activeSlot() == 0);
    for (int code : {930, 931, 932}) {
        click(code);
        REQUIRE(b.activeSlot() == code - 930 && b.current() == ui.preview());
    }
    for (int code : {-10, 899, 909, 918, 919, 920, 937, 939, 1400})
        REQUIRE(click(code) == Action::Ignored);
    REQUIRE(!Menu::quickAction(912, b));
    auto free = b;
    const auto saved = b.values();
    REQUIRE(Menu::quickAction(927, free) && !free.showing() && b.values() == saved);
    free.reset();
    REQUIRE(free.values() == legacy && b.values() == saved);
}

void corrupted() {
    Bag b;
    b.equip(7, 2);
    const auto original = b.values();
    REQUIRE(!b.restore<int>(nullptr, Bag::width));
    REQUIRE(!b.restore(original.data(), Bag::width - 1) && !b.restore(original.data(), Bag::width + 1));
    for (int i = 0; i < Bag::width; ++i) {
        std::array<double, Bag::width> row{};
        for (int j = 0; j < Bag::width; ++j)
            row[j] = original[j];
        for (double bad : {-1., 1.5, 9., std::numeric_limits<double>::quiet_NaN(),
                           std::numeric_limits<double>::infinity()}) {
            row[i] = bad;
            REQUIRE(!b.restore(row.data(), Bag::width) && b.values() == original);
        }
    }
    for (auto [field, value] : std::vector<std::pair<int, int>>{{0, 0},
                                                                {0, 2},
                                                                {1, 0},
                                                                {2, 1},
                                                                {2, 3},
                                                                {3, 0},
                                                                {3, 1},
                                                                {3, 3},
                                                                {4, 0},
                                                                {5, 0},
                                                                {6, 0},
                                                                {7, 3},
                                                                {8, 1},
                                                                {9, 0}}) {
        auto r = original;
        r[field] = value;
        REQUIRE(!b.restore(r.data(), Bag::width) && b.values() == original);
    }
    auto bad = original;
    bad[6] = bad[4];
    bad[7] = bad[5];
    REQUIRE(!b.restore(bad.data(), Bag::width) && b.values() == original);
    bad = original;
    bad[1] = 0;
    bad[2] = 0;
    REQUIRE(!b.restore(bad.data(), Bag::width) && b.values() == original);
}
}

int main() {
    basics();
    matrix();
    controller();
    corrupted();
    std::printf("%d cosmetic bag checks, %d failures\n", checks, failed);
    return failed ? 1 : 0;
}
