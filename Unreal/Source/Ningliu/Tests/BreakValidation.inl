// Exercise every type on the cooked campus, then restore a solid wall with
// a vehicle parked under its old outline. Only the isolated test map is used.
{
    const auto framesBefore = Frames;
    for (const TCHAR* which :
         {TEXT("breakthin"), TEXT("breakthin1"), TEXT("breakwall"), TEXT("breakshop"), TEXT("breaktree"),
          TEXT("breakfence"), TEXT("breakbuswall"), TEXT("breakbustree")}) {
        Start(true);
        const FString name = which;
        const bool tree = name.Contains(TEXT("tree"));
        const bool glass = name.Contains(TEXT("thin"));
        const bool rail = name.Contains(TEXT("fence"));
        if (!expectResult(DriveImpact(name, &Frames), TEXT("impact through gameplay path")))
            continue;
        const auto s = Damage.sites[0];
        expectResult(BreakView.Count() == 1 && BreakView.Modified(0) > 0 && BreakView.Debris() > 0,
                     TEXT("same-frame mesh and collision update"));
        expectResult(BreakView.Glass(0) == glass, TEXT("only actual panes scatter glass"));
        if (glass)
            expectResult(s.through && BreakView.Area(0) > 8.0 &&
                             !City.blocked(s.point - s.normal * (0.5 * s.depth), s.base, 0.31, 1.7),
                         TEXT("clear window opening"));
        if (tree) {
            expectResult(BreakView.TreeTilt(0) < 7.0 && BreakView.Modified(0) >= 3,
                         TEXT("tree begins upright, including far LOD"));
            for (int i = 0; i < 21; ++i)
                frame(1.0 / 60.0);
            expectResult(BreakView.TreeTilt(0) > 16.0 && BreakView.TreeTilt(0) < 68.0,
                         TEXT("fall in progress"));
        }
        // The fence gives way. The same car reaches a tree behind it,
        // and a fresh debris clock starts at the second point of contact.
        if (rail) {
            for (int i = 0; i < 132; ++i)
                frame(1.0 / 60.0);
            expectResult(BreakView.Count() == 2 && Damage.sites[1].kind == nl::ImpactKind::Tree &&
                             BreakView.TreeTilt(1) > 12.0 && BreakView.Modified(0) > 0,
                         TEXT("fence to tree double impact"));
        }
        for (int i = 0; i < 199; ++i)
            frame(1.0 / 60.0);
        expectResult(!BreakView.Debris() && BreakView.Modified(0) > 0, TEXT("shards settle, opening persists"));
        if (tree)
            expectResult(BreakView.TreeTilt(0) > 84.0 &&
                             City.blocked(s.point - s.normal * (0.5 * s.depth), s.base, 0.2, 1.7),
                         TEXT("fallen tree obstructs traversable height"));
        if (rail)
            expectResult(!City.fenceBetween(s.point + s.normal, s.end() - s.normal, 0.05),
                         TEXT("gate-free local breach"));
        if (!rail && !glass && !tree) {
            Act(nl::ui::Repairs);
            Act(nl::ui::RepairAll);
            expectResult(Page == ENLPage::Repairs && !Damage.sites.empty() && RepairVehicle() == Sim->driving,
                         TEXT("cannot restore wall onto parked vehicle"));
            Act(nl::ui::ShowObstruction);
            expectResult(Page == ENLPage::Map && Pin.IsSet && (Pin.Location - Sim->focus().p).len() < 0.05,
                         TEXT("vehicle can be located"));
            ClearPin();
            Open(ENLPage::Play);
        }
        FreeWarp({{-1527.42, 260.34}, 0.07, -2.72}, Sim->driving);
        Act(nl::ui::Repairs);
        expectResult(Page == ENLPage::Repairs && MayRepair(), TEXT("repair available after moving away"));
        Act(nl::ui::CloseRepairs);
        expectResult(Page == ENLPage::Play && BreakView.Count() > 0, TEXT("cancel keeps all changes"));
        Act(nl::ui::Repairs);
        Act(nl::ui::LocateRepair);
        expectResult(Page == ENLPage::Map && Pin.IsSet &&
                         (MapCenter - Damage.sites[RepairIndex].point).len() < 0.05,
                     TEXT("repair target in map"));
        Open(ENLPage::Play);
        Act(nl::ui::Repairs);
        Act(nl::ui::RepairAll);
        expectResult(Page == ENLPage::Play && Damage.sites.empty() && BreakView.Count() == 0 && !Pin.IsSet,
                     TEXT("repair clears all damage and repair map pin"));
        if (tree)
            expectResult(City.blocked(s.point, 1.0, 0.101, 1.0), TEXT("trunk restored at original location"));
        else if (rail)
            expectResult(City.fenceBetween(s.point + s.normal, s.end() - s.normal, 0.05),
                         TEXT("repaired fence blocks passage"));
        else
            expectResult(City.blocked(s.point - s.normal * 0.04, s.base, 0.31, 1.7),
                         TEXT("restored wall blocks aperture"));
    }
    Start(true);
    if (expectResult(DriveImpact(TEXT("breakstorywall"), &Frames), TEXT("normal mode rupture"))) {
        const int modified = BreakView.Modified(0);
        const double area = BreakView.Area(0);
        const nl::BreakSite site = Damage.sites[0];
        expectResult(!bSandbox && CurrentTime() >= 898.0 && !Damage.allowFence,
                     TEXT("story time and perimeter policy"));
        const auto archive = SaveText();
        expectResult(LoadText(archive, true) && BreakView.Modified(0) == modified && BreakView.Area(0) == area,
                     TEXT("validation leaves previously cut triangles alone"));
        expectResult(LoadText(archive) && BreakView.Count() == 1 && BreakView.Modified(0) == modified &&
                         FMath::Abs(BreakView.Area(0) - area) < 0.005 && !BreakView.Debris(),
                     TEXT("normal save restores cut without replaying debris or sounds"));
        Sandbox();
        if (expectResult(bSandbox && BreakView.Count() == 1, TEXT("F5 carries starting scene"))) {
            FreeWarp({{-1527.42, 260.34}, 0.07, -2.72}, 0);
            Act(nl::ui::Repairs);
            Act(nl::ui::RepairAll);
            expectResult(BreakView.Count() == 0, TEXT("free mode can repair its copy"));
            Sandbox();
            expectResult(!bSandbox && BreakView.Count() == 1 && Damage.sites[0].index == site.index,
                         TEXT("free repairs cannot overwrite story wall"));
        }
    }
    Start(true);
    expectResult(BreakView.Count() == 0 && Damage.sites.empty() && City.damage == &Damage,
                 TEXT("new game geometry clean"));
    UE_LOG(LogTemp, Display,
           TEXT("N219 VERIFY breaks eight approaches, restore, repair, parked car and F5 %d frames"),
           Frames - framesBefore);
}
