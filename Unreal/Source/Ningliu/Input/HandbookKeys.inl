// In ReadInput before the global F10, F11, Q, bus and equipment handlers.
if (Page == ENLPage::Help) {
    auto selectManual = [&](int code) {
        if (code == nl::ui::CloseHandbook)
            for (int i = 0; i < keyCount; ++i)
                if (Controller->IsInputKeyDown(returningKeys[i]))
                    Handbook.release |= 1u << i;
        Act(code);
    };
    if (back || confirm || press(EKeys::F1) || press(EKeys::RightMouseButton)) {
        selectManual(nl::ui::CloseHandbook);
        return;
    }
    if (press(EKeys::F11)) {
        ToggleScreen();
        return;
    }
    float mx = 0, my = 0;
    const bool hasPointer = Controller->GetMousePosition(mx, my);
    Hover = -1;
    if (hasPointer) {
        LastCursor = Cursor;
        Cursor = FVector2D(mx, my);
        for (const auto& item : Clicks)
            if (Cursor.X >= item.Pos.X && Cursor.Y >= item.Pos.Y && Cursor.X < item.Pos.X + item.Size.X &&
                Cursor.Y < item.Pos.Y + item.Size.Y)
                Hover = item.Value;
    }
    if (click) {
        if (Hover >= 0)
            selectManual(Hover);
        return;
    }
    const FKey number[] = {EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five};
    const FKey pad[] = {EKeys::NumPadOne, EKeys::NumPadTwo, EKeys::NumPadThree, EKeys::NumPadFour,
                        EKeys::NumPadFive};
    for (int j = 0; j < nl::handbook::count; ++j)
        if (press(number[j]) || press(pad[j])) {
            Act(nl::ui::FirstChapter + j);
            return;
        }
    if (press(EKeys::Home))
        Act(nl::ui::SuggestedChapter);
    else if (press(EKeys::Tab))
        Act(hold(EKeys::LeftShift) || hold(EKeys::RightShift) ? nl::ui::PreviousChapter : nl::ui::NextChapter);
    else if (prev || up || press(EKeys::PageUp) || scroll > 0)
        Act(nl::ui::PreviousChapter);
    else if (next || down || press(EKeys::PageDown) || scroll < 0)
        Act(nl::ui::NextChapter);
    return;
}
if (press(EKeys::F1)) {
    Act(nl::ui::Handbook);
    return;
}
