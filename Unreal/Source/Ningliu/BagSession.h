#pragma once
#include "CampusBag.h"

namespace nl {
enum class BagAction {
    Ignored,
    Update,
    Save,
    Close
};
enum class BagNotice {
    None,
    Equipped,
    Stowed,
    Restored,
    Assigned,
    Swapped,
    Already
};

// Opening, moving the cursor and previewing a pose never mutate the bag.
// A shortcut is an explicit action, never an effect of looking at a card.
class BagSession {
    using Result = BagAction;
    using Notice = BagNotice;

public:
    int id() const { return draft.item; }

    int mode() const { return draft.mode; }

    BagLook preview() const { return draft; }

    bool assigning() const { return pickingSlot; }

    BagNotice notice() const { return message; }

    int lastSlot() const { return slot; }

    int primary() const { return pickingSlot ? 918 + slot : 912; }

    void reset() { *this = BagSession{}; }

    void open(const CampusBag& bag) {
        reset();
        draft = bag.item() ? bag.look() : bag.preset(0);
    }

    static bool quickAction(int code, CampusBag& bag) {
        if (code == 927)
            return bag.toggle();
        if (code == 928)
            return bag.turn();
        if (code == 929)
            return bag.cycle();
        if (code >= 930 && code <= 932)
            return bag.recall(code - 930);
        return false;
    }

    Result act(int code, CampusBag& bag) {
        if (code == 900) {
            open(bag);
            return Result::Update;
        }
        if (code == 922) {
            reset();
            return Result::Close;
        }
        if (code == 921) {
            if (!pickingSlot) {
                reset();
                return Result::Close;
            }
            pickingSlot = false;
            message = Notice::None;
            return Result::Update;
        }
        if (code == 926)
            code = primary();
        if (pickingSlot) {
            if (code == 923 || code == 924) {
                slot = (slot + (code == 923 ? CampusBag::slots - 1 : 1)) % CampusBag::slots;
                return Result::Update;
            }
            if (code < 918 || code > 920)
                return Result::Ignored;
            slot = code - 918;
            const int previous = bag.slotOf(draft);
            const bool changed = bag.assign(slot, draft);
            pickingSlot = false;
            message = !changed ? Notice::Already : previous < 0 ? Notice::Assigned : Notice::Swapped;
            return changed ? Result::Save : Result::Update;
        }
        if (code >= 901 && code <= 908) {
            draft.item = code - 900;
            message = Notice::None;
            return Result::Update;
        }
        if (code == 923 || code == 924 || code == 933 || code == 934 || code == 935 || code == 936) {
            // Left/right stay in one row, up/down flip between the two rows.
            int j = draft.item - 1;
            if (code == 923 || code == 924)
                j = (j + (code == 923 ? 7 : 1)) % 8;
            else if (code == 933 || code == 934)
                j = (j + 4) % 8;
            else
                j = (j / 4) * 4 + (j + (code == 935 ? 3 : 1)) % 4;
            draft.item = j + 1;
            message = Notice::None;
            return Result::Update;
        }
        if (code == 910 || code == 911 || code == 925) {
            draft.mode = code == 925 ? 3 - draft.mode : code - 909;
            message = Notice::None;
            return Result::Update;
        }
        if (code == 912) {
            const bool changed = bag.equip(id(), mode());
            message = changed ? Notice::Equipped : Notice::Already;
            return changed ? Result::Save : Result::Update;
        }
        if (code == 913 && bag.item()) {
            const bool shown = bag.showing();
            bag.toggle();
            draft = bag.look();
            message = shown ? Notice::Stowed : Notice::Restored;
            return Result::Save;
        }
        if (code == 914) {
            const int current = bag.slotOf(draft);
            slot = current >= 0 ? current : 0;
            message = Notice::None;
            pickingSlot = true;
            return Result::Update;
        }
        if (code >= 915 && code <= 917) {
            const bool changed = bag.recall(code - 915);
            draft = bag.look();
            message = changed ? Notice::Equipped : Notice::Already;
            return changed ? Result::Save : Result::Update;
        }
        if (code >= 927 && code <= 932) {
            const bool changed = quickAction(code, bag);
            draft = bag.look();
            message = !changed ? Notice::Already : bag.showing() ? Notice::Equipped : Notice::Stowed;
            return changed ? Result::Save : Result::Update;
        }
        return Result::Ignored;
    }

private:
    BagLook draft{1, 1};
    bool pickingSlot = false;
    int slot = 0;
    Notice message = Notice::None;
};
} // namespace nl
