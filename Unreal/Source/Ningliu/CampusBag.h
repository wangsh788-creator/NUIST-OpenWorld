#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <string_view>

namespace nl {

// A cosmetic choice belongs to one journey. Never used by movement, combat,
// scoring, camera physics or inventory economics. Numbers map to prop meshes.
struct BagItem {
    const char* key;
    const char* name;
    const char* collection;
    const char* story;
    const char* detail;
    std::uint32_t color;
};

struct BagLook {
    int item = 0, mode = 0; // 0 stowed, 1 carried, 2 on the back

    bool operator==(const BagLook& other) const { return item == other.item && mode == other.mode; }
};

class CampusBag {
public:
    static constexpr int count = 8, slots = 3, width = 10;
    using Row = std::array<int, width>;

    static constexpr bool valid(int id) { return id > 0 && id <= count; }

    static constexpr bool valid(BagLook look) { return valid(look.item) && (look.mode == 1 || look.mode == 2); }

    static constexpr bool validSlot(int slot) { return slot >= 0 && slot < slots; }

    static constexpr const BagItem& card(int id) { return items[valid(id) ? id : 0]; }

    static constexpr const char* modeName(int carry) {
        return carry == 1 ? "手持" : carry == 2 ? "背负" : "收起";
    }

    static constexpr int find(std::string_view key) {
        for (int i = 0; i <= count; ++i)
            if (key == items[i].key)
                return i;
        return -1;
    }

    int item() const { return chosen.item; }

    int mode() const { return chosen.mode; }

    int rememberedMode() const { return remembered; }

    bool showing() const { return chosen.mode != 0; }

    int visible(bool allowed) const { return allowed && showing() ? chosen.item : 0; }

    BagLook current() const { return chosen; }

    BagLook look() const { return {item(), remembered}; }

    BagLook preset(int slot) const { return validSlot(slot) ? quick[slot] : BagLook{}; }

    int slotOf(BagLook lookValue) const {
        for (int i = 0; i < slots; ++i)
            if (quick[i] == lookValue)
                return i;
        return -1;
    }

    int activeSlot() const { return slotOf(look()); }

    void reset() { *this = CampusBag{}; }

    bool equip(int id, int carry) {
        const BagLook next{id, carry};
        if (!valid(next) || next == chosen)
            return false;
        chosen = next;
        remembered = carry;
        return true;
    }

    bool stow() {
        if (!showing())
            return false;
        chosen.mode = 0;
        return true;
    }

    bool toggle() {
        if (showing())
            return stow();
        return item() ? equip(item(), remembered) : recall(0);
    }

    bool turn() {
        if (!item())
            return recall(0);
        return equip(item(), 3 - remembered);
    }

    bool recall(int slot) {
        if (!validSlot(slot))
            return false;
        return equip(quick[slot].item, quick[slot].mode);
    }

    bool cycle() { return recall((activeSlot() + 1) % slots); }

    // Assigning an already saved pairing swaps the slots. Each shortcut
    // remains useful, including when one prop is kept in two different poses.
    bool assign(int slot, BagLook candidate) {
        if (!validSlot(slot) || !valid(candidate) || quick[slot] == candidate)
            return false;
        const int was = slotOf(candidate);
        if (was >= 0)
            quick[was] = quick[slot];
        quick[slot] = candidate;
        return true;
    }

    // Separate from the original avatar's backpack color ("bag").
    // [version,item,mode,lastVisibleMode,(slotItem,slotMode)*3].
    Row values() const {
        return {1,
                item(),
                mode(),
                remembered,
                quick[0].item,
                quick[0].mode,
                quick[1].item,
                quick[1].mode,
                quick[2].item,
                quick[2].mode};
    }

    template <class Emit> void write(Emit emit) const { emit(values()); }

    template <class Number> bool restore(const Number* src, int n) {
        if (!src || n != width)
            return false;
        Row r{};
        for (int i = 0; i < n; ++i) {
            const double number = double(src[i]);
            if (!(number >= 0.0 && number <= count && number == std::floor(number)))
                return false;
            r[i] = int(number);
        }
        if (r[0] != 1 || r[2] > 2 || (r[3] != 1 && r[3] != 2))
            return false;
        if (r[1] == 0 && (r[2] != 0 || r[3] != 1))
            return false;
        if (r[2] != 0 && r[3] != r[2])
            return false;
        CampusBag staged;
        staged.chosen = {r[1], r[2]};
        staged.remembered = r[3];
        for (int i = 0; i < slots; ++i) {
            const BagLook candidate{r[4 + 2 * i], r[5 + 2 * i]};
            if (!valid(candidate))
                return false;
            for (int j = 0; j < i; ++j)
                if (staged.quick[j] == candidate)
                    return false;
            staged.quick[i] = candidate;
        }
        *this = staged;
        return true;
    }

private:
    inline static constexpr BagItem items[] = {
        {"none", "未携带", "", "", "", 0xbfd3dc},
        {"cloud_star", "流云星剑", "星夜游园", "把晚霞里最亮的那颗星，夹进一卷云。", "青白云纹  ·  金色星光",
         0x83e8ef},
        {"moon_fan", "月牙扇", "星夜游园", "扇面上住着一弯月，摇一摇，三颗星也跟着走。",
         "藏蓝扇面  ·  朱红流苏", 0xffce7e},
        {"ink_brush", "大号毛笔", "纸上校园", "把笔尖蘸进夜色里，给校门外的树添一笔。", "暖竹色  ·  墨蓝笔尖",
         0xefbd84},
        {"blossom", "纸伞", "雨后散步", "白梅开在伞面上。晴天也想带它出门。", "珊瑚红  ·  杏色伞边", 0xff9a88},
        {"pinwheel", "晴雨风车", "雨后散步", "四片叶子，各分到一小块不同颜色的天空。", "四色风叶  ·  金色圆心",
         0x75dec1},
        {"book", "书", "纸上校园", "还差最后两页。书签替你记得上次读到了哪儿。", "孔雀蓝  ·  红色书签",
         0x79d7e1},
        {"sky_balloon", "气球", "雨后散步", "在细绳上打个蝴蝶结，牵着一朵小云回寝室。", "天蓝外衣  ·  杏黄绳结",
         0x88c9ff},
        {"twin_moons", "月牙双刃", "星夜游园", "两弯月共用一颗金星。走到哪里，都是一小片夜空。",
         "靛紫月影  ·  月白星光", 0xc1b3ff}};
    BagLook chosen{};
    int remembered = 1;
    std::array<BagLook, slots> quick{{{1, 1}, {4, 2}, {6, 1}}};
};
} // namespace nl
