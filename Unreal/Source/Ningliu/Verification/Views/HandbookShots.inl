// QA only. Reuse the original in-game setups so the handbook resolves its
// own focus and can be closed back into the actual activity.
if (Shot.StartsWith(TEXT("manual"))) {
    if (Shot == TEXT("manual1")) {
        Open(ENLPage::Map);
        MapSize = 1217.0;
        MapCenter = {-1872.0, 337.0};
    } else if (Shot == TEXT("manual2")) {
        Open(ENLPage::Phone);
        Act(nl::ui::Contacts);
        Act(nl::ui::FirstContact);
    } else if (Shot == TEXT("manual4"))
        SetTestShot(TEXT("observewind"));
    else if (Shot == TEXT("manual5"))
        SetTestShot(TEXT("pitchfree"));
    else if (Shot == TEXT("manualphoto"))
        SetTestShot(TEXT("group074wave"));
    else if (Shot == TEXT("manualclass"))
        SetTestShot(TEXT("lesson00"));
    else if (Shot == TEXT("manualbus"))
        SetTestShot(TEXT("delay07"));
    else if (Shot == TEXT("manualletter"))
        SetTestShot(TEXT("issueletter"));
    else if (Shot == TEXT("manualdorm"))
        SetTestShot(TEXT("issuekeys"));
    else if (Shot == TEXT("manualtable"))
        SetTestShot(TEXT("issuetable"));
    else if (Shot == TEXT("manualmeal"))
        SetTestShot(TEXT("noodlemeal"));
    else if (Shot == TEXT("manualstudy"))
        SetTestShot(TEXT("parlour"));
    else if (Shot == TEXT("manualplan"))
        SetTestShot(TEXT("issuetableplan"));
    else if (Shot == TEXT("manualreport"))
        SetTestShot(TEXT("issuereport"));
    else if (Shot == TEXT("manualproof"))
        SetTestShot(TEXT("issueproofwrong"));
    else if (Shot == TEXT("manualfinal"))
        SetTestShot(TEXT("issuefinalnear"));
    else if (Shot == TEXT("manualvault"))
        SetTestShot(TEXT("vault"));
    else if (Shot == TEXT("manualclimb"))
        SetTestShot(TEXT("vaultclimb"));
    else if (Shot == TEXT("manualdue")) {
        Sim->metro.balance = 0;
        Sim->metro.arrears = 2;
        Open(ENLPage::TransitCard);
    } else if (Shot == TEXT("manualhome")) {
        bGameStarted = false;
        Open(ENLPage::Home);
    } else if (Shot == TEXT("manualpause"))
        Open(ENLPage::Pause);
    // manual3 and manualaway use Start(false)'s S8 journey.
    Scenario = Shot;
    // Frame captures stage F1 after the underlying sky has settled.
    // In synchronous simulations F1 must open at this exact instant.
    if (!bStageOverlay) {
        Act(nl::ui::Handbook);
        if (Shot == TEXT("manualaway"))
            Act(nl::ui::FirstChapter + 3);
    }
    return;
}
