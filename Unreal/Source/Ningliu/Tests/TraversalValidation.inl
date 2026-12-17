// Validate in-memory snapshots only. Never invoke Save, Resume or Sandbox.
{
    for (const TCHAR* sceneName : {TEXT("vaultgate"), TEXT("vaultclimb"), TEXT("vaultdeskgirl")}) {
        SetTestShot(sceneName);
        const auto state = Sim->traversal;
        if (!expectResult(state.active() && state.u >= 0.48 && state.u < 0.60,
                          TEXT("traversal snapshot mid-arc")))
            continue;
        const bool indoors = School.active();
        const auto safe = state.safePose();
        const auto archive = SaveText();
        expectResult(LoadText(archive, true) && Sim->traversal.active(),
                     TEXT("traversal dry validation preserves phase"));
        UpdateVisuals(0.016);
        UpdateCamera(0.016);
        expectResult(!SmoothEye.ContainsNaN(), TEXT("traversal third-person view finite"));
        bFirst = true;
        bViewSet = false;
        UpdateVisuals(0.016);
        UpdateCamera(0.016);
        expectResult(!SmoothEye.ContainsNaN(), TEXT("traversal first-person view finite"));
        Open(ENLPage::Pause);
        AdvanceGameplay(0.09, {});
        expectResult(std::abs(Sim->traversal.u - state.u) < 1.0e-8, TEXT("pause preserves traversal"));
        Open(ENLPage::Play);
        for (int i = 0; i < 160 && Sim->traversal.active(); ++i)
            frame(1.0 / 60.0);
        expectResult(!Sim->traversal.active() && Sim->onFloor && (Sim->player.p - state.to.p).len() < 0.09,
                     TEXT("traversal settles at checked destination"));
        if (state.gate.valid())
            expectResult(Sim->metro.inside() && !Sim->traversal.crossing.valid(),
                         TEXT("story consumes one transit event"));
        if (state.gate.valid()) {
            expectResult(Sim->metro.adjustments == 1 && Sim->metro.balance == 20,
                         TEXT("register missed entry, never double-charge"));
            const auto resolved = SaveText();
            expectResult(LoadText(resolved) && Sim->metro.adjustments == 1 && Sim->metro.inside(),
                         TEXT("adjustment survives resume"));
        }
        if (indoors)
            expectResult(School.canStand(School.pos), TEXT("room traversal reaches real aisle"));
        if (expectResult(LoadText(archive), TEXT("mid-traversal archive restores"))) {
            expectResult(!Sim->traversal.active() && !Sim->traversal.armed && Sim->onFloor &&
                             (Sim->player.p - safe.p).len() < 0.012 && std::abs(Sim->player.h - safe.h) < 0.05,
                         TEXT("old pose schema restores last supported location"));
            if (indoors)
                expectResult(School.active() && School.canStand(School.pos),
                             TEXT("resume at valid indoor start"));
            if (state.gate.valid())
                expectResult(!Sim->metro.inside() && !Sim->traversal.crossing.valid(),
                             TEXT("mid-motion save creates no journey event"));
        }
    }
}
// The physical camera must stay behind the player through contact,
// descent, foot plant and the transition to an ordinary running stride.
{
    for (const int hz : {30, 60, 120}) {
        SetTestShot(TEXT("vaultclimbgirlstart"));
        bBreakFraming = false;
        bViewSet = false;
        const double frameStep = 1.0 / hz;
        FVector previousEye = FVector::ZeroVector;
        double closest = 10.0, largestStep = 0.0;
        bool cleared = false;
        for (int n = 0; n < hz * 2; ++n) {
            nl::Commands walk;
            const double q = n / (hz * 2.0 - 1.0);
            const int launchFrame = 4 * hz / 30;
            walk.view = Sim->player.ang;
            walk.jump = n == launchFrame;
            walk.jumpHeld = n >= launchFrame;
            walk.allowTraversal = true;
            walk.throttle = n >= launchFrame ? 1.0 : 0.0;
            ViewYaw = nl::turn(walk.view + 1.39 - 0.77 * (0.58 * nl::ease(q) + 0.42 * q));
            ViewPitch = -0.178;
            Zoom = 0.895;
            frame(frameStep, walk);
            UpdateCamera(frameStep);
            const auto feet = FNLScene::World(Sim->player.p, Sim->player.h);
            closest = std::min(closest, std::hypot(SmoothEye.X - feet.X, SmoothEye.Y - feet.Y) * 0.01);
            if (n > 0)
                largestStep = std::max(largestStep, FVector::Distance(SmoothEye, previousEye) * 0.01);
            cleared |= Sim->traversal.landed;
            previousEye = SmoothEye;
        }
        UE_LOG(LogTemp, Display, TEXT("N219 VERIFY rail landing %d fps minArm=%.3f m maxStep=%.3f m"), hz,
               closest, largestStep);
        expectResult(cleared && closest > 2.15 && largestStep < 13.0 / hz,
                     TEXT("no abrupt fence landing zoom"));
    }
}
