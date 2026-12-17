// After normal modal click dispatch. The profile name key N is handled
// elsewhere and retains its original meaning.
if (Page == ENLPage::Contacts) {
    using Panel = nl::ContactView;
    const auto tab = ContactUI.view();
    if (back) {
        ContactAction(820);
        return;
    }
    if (press(EKeys::Tab) || press(EKeys::N)) {
        ContactAction(821);
        return;
    }
    if (tab == Panel::Confirm) {
        if (press(EKeys::Y))
            ContactAction(817);
        else if (confirm)
            ContactAction(820);
        return;
    }
    if (prev || next) {
        ContactAction(prev ? 822 : 823);
        return;
    }
    if (up || down || scroll) {
        ContactAction(up || scroll > 0 ? 824 : 825);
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
            ContactAction(806 + digit);
        else if (active && confirm)
            ContactAction(814);
        else if (active && press(EKeys::T))
            ContactAction(815);
        else if (active && press(EKeys::Delete))
            ContactAction(816);
        else if (!active && press(EKeys::F))
            ContactAction(812);
        else if (!active && press(EKeys::G))
            ContactAction(813);
    } else if (tab == Panel::Gifts) {
        if (digit == 1 || digit == 2)
            ContactAction(817 + digit);
        else if (confirm)
            ContactAction(Contacts.entry(ContactUI.id()).active() ? 820 : 812 + ContactUI.gift());
    } else if (confirm)
        ContactAction(820);
    return;
}
