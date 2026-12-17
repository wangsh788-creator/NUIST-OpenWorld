// Insert after the meeting and bike-toss modal blocks in ReadInput, before Q.
// Mouse hotspots still go through the existing Act/Hover path.
if (nl::busui::ready(Line)) {
    if (Page == ENLPage::Map) {
        if (press(EKeys::L)) {
            BusAction(nl::busui::toggle);
            return;
        }
        if (BusUI.open) {
            const FKey stationKeys[] = {EKeys::One,  EKeys::Two,  EKeys::Three,
                                        EKeys::Four, EKeys::Five, EKeys::Six};
            for (int station = 0; station < nl::busui::count; ++station) {
                if (press(stationKeys[station])) {
                    BusAction(nl::busui::stopBase + station);
                    return;
                }
            }
            const auto busContext = nl::busui::context(*this);
            const int busCommand =
                nl::busui::playKey(Line, busContext, press(EKeys::F), press(EKeys::J), false);
            if (busCommand) {
                BusAction(busCommand);
                return;
            }
        }
    } else if (Page == ENLPage::Play) {
        const auto busContext = nl::busui::context(*this);
        const int busCommand =
            nl::busui::playKey(Line, busContext, press(EKeys::F), press(EKeys::J), press(EKeys::V));
        if (busCommand) {
            BusAction(busCommand);
            return;
        }
        if (Line.state.aboard) {
            if (press(EKeys::R) && !hold(EKeys::LeftShift) && !hold(EKeys::RightShift) &&
                BusRelief.offered(Line)) {
                const int curbId = BusRelief.release(Line, *Sim);
                if (curbId >= 0) {
                    BusEventResult(nl::CampusBus::Event::Alighted);
                    Note(FString(TEXT("已回到站台  ·  ")) + UTF8_TO_TCHAR(Line.stops[curbId].name), 2.5);
                } else
                    Note(TEXT("站台暂时被占用，稍后将再次尝试调度。"), 2.5);
                Cmd = {};
                return;
            }
            if (press(EKeys::M)) {
                Open(ENLPage::Map);
                BusAction(nl::busui::fit);
                return;
            }
            // Keep pause, help, journal, phone, saves, camera, sandbox switch
            // and global shortcuts. Do not also dispatch driving, combat or flight.
            const bool freeShortcut =
                bSandbox && (press(EKeys::Q) || press(EKeys::Z) || press(EKeys::One) || press(EKeys::Two) ||
                             press(EKeys::Three) || press(EKeys::Four) || press(EKeys::Five) ||
                             press(EKeys::Zero) || press(EKeys::B) || press(EKeys::T));
            if (!(freeShortcut || back || press(EKeys::I) || press(EKeys::Tab) || press(EKeys::F1) ||
                  press(EKeys::F5) || press(EKeys::F6) || press(EKeys::F9) || press(EKeys::F2) ||
                  press(EKeys::P))) {
                float busDX = 0, busDY = 0;
                Controller->GetInputMouseDelta(busDX, busDY);
                busDX += float(axis(EKeys::Right, EKeys::Left) * Dt * 710);
                busDY += float(axis(EKeys::Up, EKeys::Down) * Dt * 560);
                TurnView(busDX, busDY, Dt);
                Cmd = {};
                return;
            }
        }
    }
}
