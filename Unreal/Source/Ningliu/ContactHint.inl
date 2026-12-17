// After TrackHUD, outside the ordinary interaction hint. Leave room for
// autosave errors, journal notices, the local map and the bottom action tag.
if (M->bGuide && M->Contacts.active() && M->ContactContext().onFoot && M->ToastTime <= 0.0 &&
    !(M->JournalLive() && M->JournalAlert >= 0 && M->JournalUntil > M->Seconds)) {
    const int who = M->Contacts.nearby(M->ContactHere());
    if (who >= 0) {
        const auto& entry = M->Contacts.entry(who);
        const auto& person = nl::CampusContacts::profile(who);
        const FString action = entry.stage == nl::ContactStage::Invited  ? TEXT("碰面")
                               : entry.stage == nl::ContactStage::Return ? TEXT("交付纪念")
                               : entry.branch == 0 && who == 0           ? TEXT("进馆翻书")
                               : entry.branch == 0 && who == 1           ? TEXT("场内投篮")
                               : entry.branch == 1 && who == 2           ? TEXT("进楼上课")
                               : who == 1                                ? TEXT("向对面挥手")
                               : who == 2                                ? TEXT("面向气象楼记录")
                                                                         : TEXT("记录天色");
        rect(C - 188.0, H - 164.0, 376.0, 44.0, BlueBlack, 0.94);
        rect(C - 178.0, H - 157.0, 36.0, 30.0, 0xbea7ff);
        word(TEXT("N"), C - 160.0, H - 142.0, 18.0, Ink, true, 0.5);
        word(FString(UTF8_TO_TCHAR(person.name)) + TEXT("  ·  ") + action, C - 124.0, H - 142.0, 18.0, Ivory,
             true, 0.0, 1.0, false, 298.0);
    }
}
