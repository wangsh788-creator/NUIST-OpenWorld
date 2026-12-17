if (Page == ENLPage::Observation) {
    const auto panel = FieldUI.view();
    const bool measuring = panel == nl::ObservationView::Measure;
    const bool receipt = panel == nl::ObservationView::Receipt;
    const int number = press(EKeys::One) || press(EKeys::NumPadOne)       ? 1
                       : press(EKeys::Two) || press(EKeys::NumPadTwo)     ? 2
                       : press(EKeys::Three) || press(EKeys::NumPadThree) ? 3
                       : press(EKeys::Four) || press(EKeys::NumPadFour)   ? 4
                       : press(EKeys::Five) || press(EKeys::NumPadFive)   ? 5
                       : press(EKeys::Six) || press(EKeys::NumPadSix)     ? 6
                       : press(EKeys::Seven) || press(EKeys::NumPadSeven) ? 7
                       : press(EKeys::Eight) || press(EKeys::NumPadEight) ? 8
                                                                          : 0;
    if (back)
        ObserveAction(876);
    else if (press(EKeys::O))
        ObserveAction(877);
    else if (confirm)
        ObserveAction(884);
    else if (measuring) {
        const auto kind = FieldUI.station().instrument;
        if (number && kind == nl::Instrument::Wind)
            ObserveAction(864 + number);
        else if (number && number <= 2 && kind == nl::Instrument::Rain)
            ObserveAction(872 + number);
        else if (prev || next || scroll)
            ObserveAction(prev || scroll < 0 ? 860 : 861);
        else if (up || down)
            ObserveAction(up ? 863 : 862);
        else if (press(EKeys::R))
            ObserveAction(880);
        else if (press(EKeys::T))
            ObserveAction(875);
        else if (press(EKeys::Y))
            ObserveAction(885);
    } else if (press(EKeys::Tab))
        ObserveAction(panel == nl::ObservationView::Notes ? 878 : 879);
    else if (receipt && press(EKeys::R))
        ObserveAction(859);
    else if (!receipt && number && number <= 6)
        ObserveAction(nl::ui::Observation + number);
    else if (!receipt && press(EKeys::T))
        ObserveAction(858);
    else if (!receipt && (prev || up || next || down || scroll))
        ObserveAction(prev || up || scroll > 0 ? 882 : 883);
    return;
}
