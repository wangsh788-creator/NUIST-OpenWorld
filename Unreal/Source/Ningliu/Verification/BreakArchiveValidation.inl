// Insert in ValidateGameplay before the throwaway on-disk verification slots.
// Every fixture is generated in memory by an isolated -NingTest game.
{
    Start(true);
    SendTo({-1526.92, 254.18}, -2.78, 0.055);
    const FString beforeBreak = SaveText();
    const auto parseOverlay = [](const FString& source) {
        TSharedPtr<FJsonObject> result;
        if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(source), result))
            result.Reset();
        return result;
    };
    const auto packOverlay = [](const TSharedPtr<FJsonObject>& object) {
        FString result;
        if (object)
            FJsonSerializer::Serialize(object.ToSharedRef(), TJsonWriterFactory<>::Create(&result));
        return result;
    };
    const auto cleanOverlay = parseOverlay(beforeBreak);
    const nl::BreakSite fallenFixture{nl::ImpactKind::Tree,
                                      8253,
                                      {-1579.3499755859375, 258.10000610351562},
                                      {-0.13657201993378038, 0.99063014459040521},
                                      0.055,
                                      0.45759998321533202,
                                      0.45759998321533202,
                                      5.0959998130798345,
                                      false,
                                      21.94297242589402};
    const auto intactTree = [&]() {
        return City.damage == &Damage && !Damage.allowFence && Damage.sites.empty() &&
               City.blocked(fallenFixture.point, 1.0, 0.1, 0.5);
    };
    const auto changedTree = [&]() {
        return City.damage == &Damage && !Damage.allowFence && Damage.sites.size() == 1 &&
               Damage.down(fallenFixture.index) && !City.blocked(fallenFixture.point, 1.0, 0.1, 0.5) &&
               City.blocked((fallenFixture.point + fallenFixture.end()) * 0.5, 0.055, 0.1, 1.7);
    };
    if (expectResult(cleanOverlay && !cleanOverlay->HasField(TEXT("worldDamage")) && intactTree() &&
                         City.restoreBreak(fallenFixture) && changedTree(),
                     TEXT("overlay in clean story and changed tree collision"))) {
        BreakView.Sync(*this, 0.0, true);
        const auto changedArchive = SaveText();
        auto brokenOverlay = parseOverlay(changedArchive);
        const TArray<TSharedPtr<FJsonValue>>* overlayValues = nullptr;
        if (expectResult(brokenOverlay && brokenOverlay->TryGetArrayField(TEXT("worldDamage"), overlayValues) &&
                             overlayValues && overlayValues->Num() == 14 && LoadText(changedArchive, true) &&
                             LoadText(beforeBreak, true) && changedTree(),
                         TEXT("staging blank and changed saves preserves live collision"))) {
            const auto originalValues = *overlayValues;
            auto badValues = originalValues;
            badValues[0] = MakeShared<FJsonValueString>(TEXT("1"));
            brokenOverlay->SetArrayField(TEXT("worldDamage"), badValues);
            expectResult(!LoadText(packOverlay(brokenOverlay)) && changedTree(),
                         TEXT("numeric strings cannot replace overlay numbers"));
            badValues = originalValues;
            badValues[2] = MakeShared<FJsonValueNumber>(4.0);
            brokenOverlay->SetArrayField(TEXT("worldDamage"), badValues);
            expectResult(!LoadText(packOverlay(brokenOverlay)) && changedTree(),
                         TEXT("fence IDs are never story geometry"));
            badValues = originalValues;
            badValues[1] = MakeShared<FJsonValueNumber>(2.0);
            for (int j = 2; j < originalValues.Num(); ++j)
                badValues.Add(originalValues[j]);
            brokenOverlay->SetArrayField(TEXT("worldDamage"), badValues);
            expectResult(!LoadText(packOverlay(brokenOverlay)) && changedTree(),
                         TEXT("duplicate after valid row rejects whole overlay"));
            brokenOverlay->SetStringField(TEXT("worldDamage"), TEXT("unknown"));
            expectResult(!LoadText(packOverlay(brokenOverlay)) && changedTree(),
                         TEXT("bad extension type is not a legacy save"));
            brokenOverlay->RemoveField(TEXT("worldDamage"));
            brokenOverlay->SetStringField(TEXT("bikeFleet"), TEXT("invalid synthetic fleet"));
            expectResult(!LoadText(packOverlay(brokenOverlay), true) && !LoadText(packOverlay(brokenOverlay)) &&
                             changedTree(),
                         TEXT("late fleet error restores map pointer and all changes"));
        }
        Sandbox();
        expectResult(bSandbox && City.damage == &Damage && Damage.allowFence,
                     TEXT("F5 enables only transient fence edits"));
        if (bSandbox) {
            BreakView.Clear(*this);
            Damage.clear();
            const auto freeArchive = parseOverlay(SaveText());
            expectResult(freeArchive && !freeArchive->HasField(TEXT("worldDamage")) && !Save(false),
                         TEXT("free map cannot be serialized as story damage"));
            Sandbox();
        }
        expectResult(!bSandbox && changedTree(), TEXT("F5 restores tree and original story policy"));
        expectResult(LoadText(beforeBreak) && intactTree(), TEXT("pre-extension v3 restores an intact map"));
        expectResult(LoadText(changedArchive) && changedTree(),
                     TEXT("changed map survives a full second load"));
        auto olderVehicles = cleanOverlay->GetArrayField(TEXT("vehicles"));
        if (olderVehicles.Num() >= 10) {
            olderVehicles.SetNum(10);
            cleanOverlay->SetArrayField(TEXT("vehicles"), olderVehicles);
            cleanOverlay->SetNumberField(TEXT("version"), 2.0);
            cleanOverlay->RemoveField(TEXT("bikeFleet"));
            expectResult(LoadText(packOverlay(cleanOverlay)) && intactTree(),
                         TEXT("pre-extension v2 restores an intact map"));
        } else
            expectResult(false, TEXT("v2 vehicle seed"));
    }
    Start(true);
    expectResult(intactTree(), TEXT("new trip never inherits overlay"));
}
