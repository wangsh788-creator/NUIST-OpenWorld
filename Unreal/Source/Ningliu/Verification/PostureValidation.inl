// Exercise the real render rig, the map and the journey, in both modes.
{
    auto placeForPose = [&](int gender, bool freeRoam) {
        Start(true);
        if (freeRoam)
            EnableFreedom();
        Person.Gender = gender;
        ApplyLook();
        const nl::V p{-1527.86, 261.85};
        SendTo(p, -2.78, City.ground(p).h);
        bFirst = false;
        UpdateVisuals(0.016);
        UpdateCamera(0.016);
    };
    auto settle = [&]() {
        for (int k = 0; k < 58; ++k)
            frame(1.0 / 30);
    };
    for (int gender : {0, 1})
        for (bool roam : {false, true}) {
            placeForPose(gender, roam);
            Act(nl::ui::Bag);
            Act(nl::ui::FirstItem + 3);
            Act(nl::ui::Handheld);
            Act(nl::ui::Equip);
            Act(nl::ui::CloseBag);
            const auto chosen = Bag.values();
            expectResult(Bag.item() == 4 && BagVisibleAllowed(), TEXT("portrait prop ready"));
            auto& actor = People[gender];
            expectResult(actor.HandPart && actor.PhotoHand && actor.RelaxedHand,
                         TEXT("pose photo fingers in real mesh"));
            for (int mode = 1; mode <= 7; ++mode) {
                Act(nl::ui::Postures);
                expectResult(Page == ENLPage::Postures, TEXT("open gesture palette"));
                Act(nl::ui::FirstPose + mode);
                settle();
                auto& stance = Sim->posture;
                if (!expectResult(Page == ENLPage::Play && stance.settled() && stance.mode() == mode &&
                                      stance.goal() == mode && stance.mobile() == (mode < 3),
                                  TEXT("gesture confirmed and blended")))
                    break;
                UpdateVisuals(0.016);
                UpdateCamera(0.016);
                expectResult(actor.Root->IsVisible() && !BagVisibleAllowed() && !Carry.Root->IsVisible() &&
                                 !ActionsAllowed() && !SmoothEye.ContainsNaN(),
                             TEXT("exclusive full-body pose"));
                if (actor.HandPart)
                    expectResult(actor.HandPart->GetStaticMesh() ==
                                     (mode == 6 ? actor.PhotoHand : actor.RelaxedHand),
                                 TEXT("only V pose uses articulated photo hand"));
                bFirst = true;
                UpdateVisuals(0.016);
                UpdateCamera(0.016);
                const double y = Sim->player.h + stance.eye(gender ? 1.535 : 1.65, gender == 1);
                expectResult(std::abs(SmoothEye.Z * 0.01 - y) < 0.03, TEXT("first person matches pose height"));
                bFirst = false;
                if (mode <= 2) {
                    const auto start = Sim->player.p;
                    nl::Commands walk;
                    walk.throttle = 1.0;
                    walk.view = Sim->player.ang;
                    walk.sprint = true;
                    for (int i = 0; i < 60; ++i)
                        frame(1.0 / 60, walk);
                    const double travel = (Sim->player.p - start).len(), limit = nl::postureShape(mode).pace;
                    expectResult(travel > 0.81 * limit && travel < limit + 0.012,
                                 TEXT("slow movement despite sprint key"));
                    settle();
                }
                Act(nl::ui::Camera);
                UpdateVisuals(0.016);
                UpdateCamera(0.016);
                expectResult(Page == ENLPage::Photo && actor.Root->IsVisible() &&
                                 (roam ? Portrait() : bPausedStory) && !SmoothEye.ContainsNaN(),
                             TEXT("keep portrait or assemble the group"));
                if (!roam && mode == 6 && actor.HandPart)
                    expectResult(actor.HandPart->GetStaticMesh() == actor.PhotoHand,
                                 TEXT("group shot holds V pose"));
                if (roam) {
                    auto old = SmoothEye;
                    const auto facing = ViewYaw;
                    TurnView(67.0, 12.0, 0.016);
                    UpdateCamera(0.016);
                    expectResult(FVector::Dist(SmoothEye, old) > 6.0 && ViewYaw == facing,
                                 TEXT("orbit camera separate from walking direction"));
                    BeginPortrait(false);
                    UpdateVisuals(0.016);
                    UpdateCamera(0.016);
                    expectResult(!Portrait() && !actor.Root->IsVisible(),
                                 TEXT("camera switches back to scenery"));
                }
                FinishPhoto(EPhotoFinish::Cancel);
                expectResult(Page == ENLPage::Play && !bPortrait && stance.mode() == mode,
                             TEXT("portrait cancel preserves action"));
                Act(nl::ui::FirstPose);
                settle();
                UpdateVisuals(0.016);
                const auto actualOffset = [&](const TCHAR* key) {
                    const auto* bone = actor.Bones.FindRef(key);
                    return bone ? bone->GetRelativeLocation() - actor.Pivots.FindRef(key) : FVector(9999, 0, 0);
                };
                const auto targetOffset = actor.StepAnchors ? actualOffset(TEXT("torso")) : FVector::ZeroVector;
                expectResult(actualOffset(TEXT("thighL")).Equals(targetOffset, 0.01) &&
                                 actualOffset(TEXT("thighR")).Equals(targetOffset, 0.01),
                             TEXT("both legs return to the locomotion origin after gestures"));
                expectResult(!stance.active() && Bag.values() == chosen && Carry.Root->IsVisible() &&
                                 !actor.PostureAnchors,
                             TEXT("standing restores full outfit and leg pivots"));
            }
            if (!roam) {
                Act(nl::ui::FirstPose + 2);
                settle();
                const auto savePos = Sim->getSafeSavePose();
                const FString text = SaveText();
                expectResult(LoadText(text) && !Sim->posture.active() &&
                                 (Sim->player.p - savePos.p).len() < 0.04 && Bag.values() == chosen,
                             TEXT("reload low pose upright on a safe floor"));
            }
        }
    for (const int mode : {1, 2, 6}) {
        SetTestShot(FString::Printf(TEXT("pose06school%d"), mode));
        if (expectResult(School.active() && Sim->posture.mode() == mode, TEXT("indoor posture"))) {
            UpdateVisuals(0.016);
            UpdateCamera(0.016);
            expectResult(!SmoothEye.ContainsNaN(), TEXT("indoors chase pose camera"));
            bFirst = true;
            UpdateVisuals(0.016);
            UpdateCamera(0.016);
            const auto desired = School.smoothHeight + Sim->posture.eye(1.652, false);
            expectResult(std::abs(SmoothEye.Z * 0.01 - desired) < 0.03, TEXT("indoor pose eye clears floor"));
            Act(nl::ui::Camera);
            UpdateVisuals(0.016);
            UpdateCamera(0.016);
            expectResult(Portrait() && !SmoothEye.ContainsNaN() && People[0].Root->IsVisible(),
                         TEXT("indoor portrait"));
            FinishPhoto(EPhotoFinish::Cancel);
            const auto loc = School.pos;
            const FString saved = SaveText();
            expectResult(LoadText(saved) && School.active() && !Sim->posture.active() &&
                             (School.pos - loc).size2() < 0.001,
                         TEXT("indoor save restores position"));
        }
    }
    placeForPose(0, true);
    Act(nl::ui::FirstPose + 1);
    settle();
    ToggleFlight();
    expectResult(Flight.flying && !Sim->posture.active() && PostureStatus(2) == nl::PostureAccess::Busy,
                 TEXT("flight supersedes crouch"));
    Start(true);
}
