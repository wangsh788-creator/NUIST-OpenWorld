// After normal modal click dispatch. The profile name key N is handled
// elsewhere and retains its original meaning.
if (Page == ENLPage::Contacts) {
    using Panel = nl::ContactView;
    const auto tab = ContactUI.view();
    if (back) {
        ContactAction(nl::ui::ContactBack);
        return;
    }
    if (press(EKeys::Tab) || press(EKeys::N)) {
        ContactAction(nl::ui::CloseContacts);
        return;
    }
    if (tab == Panel::Confirm) {
        if (press(EKeys::Y))
            ContactAction(nl::ui::ConfirmCancellation);
        else if (confirm)
            ContactAction(nl::ui::ContactBack);
        return;
    }
    if (prev || next) {
        ContactAction(prev ? nl::ui::PreviousContact : nl::ui::NextContact);
        return;
    }
    if (up || down || scroll) {
        ContactAction(up || scroll > 0 ? nl::ui::PreviousTab : nl::ui::NextTab);
        return;
    }
    const int digit = press(EKeys::One) || press(EKeys::NumPadOne)       ? 1
                      : press(EKeys::Two) || press(EKeys::NumPadTwo)     ? 2
                      : press(EKeys::Three) || press(EKeys::NumPadThree) ? 3
                      : press(EKeys::Four) || press(EKeys::NumPadFour)   ? 4
                      : press(EKeys::Five) || press(EKeys::NumPadFive)   ? 5
                                                                         : 0;
    if (tab == Panel::Chat) {
        const bool active = Contacts.entry(ContactUI.id()).active();
        if (digit)
            ContactAction(nl::ui::FirstTopic + (digit - 1));
        else if (active && confirm)
            ContactAction(nl::ui::TrackContact);
        else if (active && press(EKeys::T))
            ContactAction(nl::ui::ToggleContactTracking);
        else if (active && press(EKeys::Delete))
            ContactAction(nl::ui::CancelInvitation);
        else if (!active && press(EKeys::F))
            ContactAction(nl::ui::FirstInvitation);
        else if (!active && press(EKeys::G))
            ContactAction(nl::ui::SecondInvitation);
    } else if (tab == Panel::Gifts) {
        if (digit == 1 || digit == 2)
            ContactAction(nl::ui::FirstGift + (digit - 1));
        else if (confirm)
            ContactAction(Contacts.entry(ContactUI.id()).active() ? nl::ui::ContactBack
                                                                  : nl::ui::FirstInvitation + ContactUI.gift());
    } else if (confirm)
        ContactAction(nl::ui::ContactBack);
    return;
}
