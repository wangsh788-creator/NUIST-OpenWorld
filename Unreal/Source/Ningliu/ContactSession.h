#pragma once
#include "Input/CampusCommands.h"
#include "CampusContacts.h"

namespace nl {
enum class ContactView {
    Chat,
    Gifts,
    Letter,
    Confirm
};
enum class ContactAction {
    Ignored,
    Update,
    Save,
    Go,
    Close
};

// Transient phone state only. Never save the active page or a cancel dialog.
// call act(800,...) on phone entry. Only Save and Go mutate the journey.
class ContactSession {
    using View = ContactView;
    using Topic = ContactTopic;
    using Action = ContactAction;

public:
    int id() const { return selected; }

    int gift() const { return chosen; }

    View view() const { return page; }

    Topic topic() const { return subject; }

    int topicCode() const { return nl::ui::FirstTopic + int(subject); }

    void reset() { *this = ContactSession{}; }

    void open(const CampusContacts& bank) {
        if (CampusContacts::valid(bank.tracked()))
            selected = bank.tracked();
        select(bank, selected);
    }

    // Optional: show the latest unlocked material when opening the phone directly.
    void reward(int idValue, const CampusContacts& bank) {
        if (!CampusContacts::valid(idValue, bank.entry(idValue).last))
            return;
        select(bank, idValue);
        page = View::Gifts;
    }

    Action act(int code, CampusContacts& bank, const ContactContext& context) {
        if (code == nl::ui::Contacts) {
            open(bank);
            return Action::Update;
        }
        if (code == nl::ui::CloseContacts) {
            page = View::Chat;
            return Action::Close;
        }
        if (code == nl::ui::ContactBack) {
            if (page == View::Chat)
                return Action::Close;
            if (bank.entry(selected).active())
                subject = Topic::Plan;
            page = View::Chat;
            return Action::Update;
        }
        const auto& e = bank.entry(selected);
        if (page == View::Confirm) {
            if (code != nl::ui::ConfirmCancellation)
                return Action::Ignored;
            page = View::Chat;
            // A stale click must not discard proof that arrived after the prompt.
            if (e.branch != cancelBranch || e.stage != cancelStage)
                return Action::Update;
            if (bank.cancel(selected, true) != ContactEvent::Cancelled)
                return Action::Update;
            select(bank, selected);
            return Action::Save;
        }
        if (code >= nl::ui::FirstContact && code <= nl::ui::LastContact) {
            select(bank, code - nl::ui::FirstContact);
            return Action::Update;
        }
        if (code == nl::ui::PreviousContact || code == nl::ui::NextContact) {
            select(bank, (selected + (code == nl::ui::PreviousContact ? 2 : 1)) % CampusContacts::count);
            return Action::Update;
        }
        if (code == nl::ui::PreviousTab || code == nl::ui::NextTab)
            code = nl::ui::Chat + (int(page) + (code == nl::ui::PreviousTab ? 2 : 1)) % 3;
        if (code >= nl::ui::Chat && code <= nl::ui::Letter) {
            page = View(code - nl::ui::Chat);
            if (page == View::Chat && e.active())
                subject = Topic::Plan;
            return Action::Update;
        }
        if (code >= nl::ui::FirstGift && code <= nl::ui::LastGift && page == View::Gifts) {
            chosen = code - nl::ui::FirstGift;
            return Action::Update;
        }
        if (code >= nl::ui::FirstInvitation && code <= nl::ui::SecondInvitation &&
            (page == View::Chat || page == View::Gifts)) {
            const int branch = code - nl::ui::FirstInvitation;
            if ((page == View::Gifts && branch != chosen) || e.active())
                return Action::Ignored;
            if (bank.invite(selected, branch, context) != ContactEvent::Accepted)
                return Action::Ignored;
            chosen = branch;
            subject = Topic::Plan;
            page = View::Chat;
            return Action::Save;
        }
        if (page != View::Chat)
            return Action::Ignored;
        if (code >= nl::ui::FirstTopic && code <= (e.active() ? nl::ui::PlanTopic : nl::ui::ClassTopic)) {
            subject = Topic(code - nl::ui::FirstTopic);
            return Action::Update;
        }
        if (!e.active())
            return Action::Ignored;
        if (code == nl::ui::TrackContact && bank.track(selected))
            return Action::Go;
        if (code == nl::ui::ToggleContactTracking && bank.track(bank.tracked() == selected ? -1 : selected))
            return Action::Save;
        if (code == nl::ui::CancelInvitation) {
            cancelStage = e.stage;
            cancelBranch = e.branch;
            page = View::Confirm;
            return Action::Update;
        }
        return Action::Ignored;
    }

private:
    void select(const CampusContacts& bank, int target) {
        selected = target;
        page = View::Chat;
        const auto& e = bank.entry(selected);
        subject = e.active() ? Topic::Plan : Topic::Chat;
        chosen = e.last >= 0 ? e.last : e.active() ? e.branch : 0;
    }

    int selected = 0, chosen = 0, cancelBranch = -1;
    View page = View::Chat;
    Topic subject = Topic::Chat;
    ContactStage cancelStage = ContactStage::Idle;
};
} // namespace nl
