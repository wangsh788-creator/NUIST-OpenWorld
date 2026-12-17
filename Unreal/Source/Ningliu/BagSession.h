#pragma once
#include "Input/CampusCommands.h"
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

    int primary() const { return pickingSlot ? nl::ui::FirstSlot + slot : nl::ui::Equip; }

    void reset() { *this = BagSession{}; }

    void open(const CampusBag& bag) {
        reset();
        draft = bag.item() ? bag.look() : bag.preset(0);
    }

    static bool quickAction(int code, CampusBag& bag) {
        if (code == nl::ui::QuickStow)
            return bag.toggle();
        if (code == nl::ui::QuickCarry)
            return bag.turn();
        if (code == nl::ui::QuickCycle)
            return bag.cycle();
        if (code >= nl::ui::FirstQuickSlot && code <= nl::ui::LastQuickSlot)
            return bag.recall(code - nl::ui::FirstQuickSlot);
        return false;
    }

    Result act(int code, CampusBag& bag) {
        if (code == nl::ui::Bag) {
            open(bag);
            return Result::Update;
        }
        if (code == nl::ui::CloseBag) {
            reset();
            return Result::Close;
        }
        if (code == nl::ui::BagBack) {
            if (!pickingSlot) {
                reset();
                return Result::Close;
            }
            pickingSlot = false;
            message = Notice::None;
            return Result::Update;
        }
        if (code == nl::ui::ConfirmBag)
            code = primary();
        if (pickingSlot) {
            if (code == nl::ui::PreviousItem || code == nl::ui::NextItem) {
                slot = (slot + (code == nl::ui::PreviousItem ? CampusBag::slots - 1 : 1)) % CampusBag::slots;
                return Result::Update;
            }
            if (code < nl::ui::FirstSlot || code > nl::ui::LastSlot)
                return Result::Ignored;
            slot = code - nl::ui::FirstSlot;
            const int previous = bag.slotOf(draft);
            const bool changed = bag.assign(slot, draft);
            pickingSlot = false;
            message = !changed ? Notice::Already : previous < 0 ? Notice::Assigned : Notice::Swapped;
            return changed ? Result::Save : Result::Update;
        }
        if (code >= nl::ui::FirstItem && code <= nl::ui::LastItem) {
            draft.item = code - nl::ui::FirstItem + 1;
            message = Notice::None;
            return Result::Update;
        }
        if (code == nl::ui::PreviousItem || code == nl::ui::NextItem || code == nl::ui::ItemUp ||
            code == nl::ui::ItemDown || code == nl::ui::ItemLeft || code == nl::ui::ItemRight) {
            // Left/right stay in one row, up/down flip between the two rows.
            int j = draft.item - 1;
            if (code == nl::ui::PreviousItem || code == nl::ui::NextItem)
                j = (j + (code == nl::ui::PreviousItem ? 7 : 1)) % 8;
            else if (code == nl::ui::ItemUp || code == nl::ui::ItemDown)
                j = (j + 4) % 8;
            else
                j = (j / 4) * 4 + (j + (code == nl::ui::ItemLeft ? 3 : 1)) % 4;
            draft.item = j + 1;
            message = Notice::None;
            return Result::Update;
        }
        if (code == nl::ui::Handheld || code == nl::ui::OnBack || code == nl::ui::SwitchCarry) {
            draft.mode = code == nl::ui::SwitchCarry ? 3 - draft.mode : code - nl::ui::Handheld + 1;
            message = Notice::None;
            return Result::Update;
        }
        if (code == nl::ui::Equip) {
            const bool changed = bag.equip(id(), mode());
            message = changed ? Notice::Equipped : Notice::Already;
            return changed ? Result::Save : Result::Update;
        }
        if (code == nl::ui::ToggleItem && bag.item()) {
            const bool shown = bag.showing();
            bag.toggle();
            draft = bag.look();
            message = shown ? Notice::Stowed : Notice::Restored;
            return Result::Save;
        }
        if (code == nl::ui::ChooseSlot) {
            const int current = bag.slotOf(draft);
            slot = current >= 0 ? current : 0;
            message = Notice::None;
            pickingSlot = true;
            return Result::Update;
        }
        if (code >= nl::ui::FirstPreset && code <= nl::ui::LastPreset) {
            const bool changed = bag.recall(code - nl::ui::FirstPreset);
            draft = bag.look();
            message = changed ? Notice::Equipped : Notice::Already;
            return changed ? Result::Save : Result::Update;
        }
        if (code >= nl::ui::QuickStow && code <= nl::ui::LastQuickSlot) {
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
