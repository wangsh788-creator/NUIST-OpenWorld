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
        ObserveAction(nl::ui::ObservationBack);
    else if (press(EKeys::O))
        ObserveAction(nl::ui::CloseObservation);
    else if (confirm)
        ObserveAction(nl::ui::ConfirmObservation);
    else if (measuring) {
        const auto kind = FieldUI.station().instrument;
        if (number && kind == nl::Instrument::Wind)
            ObserveAction(nl::ui::FirstDirection + (number - 1));
        else if (number && number <= 2 && kind == nl::Instrument::Rain)
            ObserveAction(nl::ui::FiveMinutes + (number - 1));
        else if (prev || next || scroll)
            ObserveAction(prev || scroll < 0 ? nl::ui::DialDown : nl::ui::DialUp);
        else if (up || down)
            ObserveAction(up ? nl::ui::CoarseUp : nl::ui::CoarseDown);
        else if (press(EKeys::R))
            ObserveAction(nl::ui::RestartReading);
        else if (press(EKeys::T))
            ObserveAction(nl::ui::ToggleReadingHint);
        else if (press(EKeys::Y))
            ObserveAction(nl::ui::AlignDial);
    } else if (press(EKeys::Tab))
        ObserveAction(panel == nl::ObservationView::Notes ? nl::ui::ShowRoute : nl::ui::ShowNotes);
    else if (receipt && press(EKeys::R))
        ObserveAction(nl::ui::StartReading);
    else if (!receipt && number && number <= 6)
        ObserveAction(nl::ui::FirstStation + (number - 1));
    else if (!receipt && press(EKeys::T))
        ObserveAction(nl::ui::UntrackStation);
    else if (!receipt && (prev || up || next || down || scroll))
        ObserveAction(prev || up || scroll > 0 ? nl::ui::PreviousStation : nl::ui::NextStation);
    return;
}
