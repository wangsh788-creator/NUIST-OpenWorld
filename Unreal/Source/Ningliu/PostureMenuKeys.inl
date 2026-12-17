// In ReadInput's modal branch, immediately after click dispatch.
if (Page == ENLPage::Postures) {
    if (Cursor.X != LastCursor.X || Cursor.Y != LastCursor.Y)
        PoseMenu.hover(Hover);
    const int option = press(EKeys::Zero) || press(EKeys::NumPadZero)     ? 0
                       : press(EKeys::One) || press(EKeys::NumPadOne)     ? 1
                       : press(EKeys::Two) || press(EKeys::NumPadTwo)     ? 2
                       : press(EKeys::Three) || press(EKeys::NumPadThree) ? 3
                       : press(EKeys::Four) || press(EKeys::NumPadFour)   ? 4
                       : press(EKeys::Five) || press(EKeys::NumPadFive)   ? 5
                       : press(EKeys::Six) || press(EKeys::NumPadSix)     ? 6
                       : press(EKeys::Seven) || press(EKeys::NumPadSeven) ? 7
                                                                          : -1;
    if (back || press(EKeys::Period) || press(EKeys::MiddleMouseButton))
        PostureAction(949);
    else if (option >= 0)
        PostureAction(941 + option);
    else if (press(EKeys::SpaceBar))
        PostureAction(941);
    else if (confirm)
        PostureAction(950);
    else if (prev)
        PostureAction(951);
    else if (next)
        PostureAction(952);
    else if (up || scroll > 0)
        PostureAction(953);
    else if (down || scroll < 0)
        PostureAction(954);
    return;
}
