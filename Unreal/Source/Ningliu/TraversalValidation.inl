// Validate in-memory snapshots only. Never invoke Save, Resume or Sandbox.
{
    for(const TCHAR* sceneName:{TEXT("vaultgate"),TEXT("vaultclimb"),TEXT("vaultdeskgirl")}){
        SetTestShot(sceneName);
        const auto state=Sim->traversal;
        if(!expectResult(state.active()&&state.u>=.48&&state.u<.60,TEXT("traversal snapshot mid-arc")))continue;
        const bool indoors=School.active();
        const auto safe=state.safePose();
        const auto archive=SaveText();
        expectResult(LoadText(archive,true)&&Sim->traversal.active(),TEXT("traversal dry validation preserves phase"));
        UpdateVisuals(.016);UpdateCamera(.016);
        expectResult(!SmoothEye.ContainsNaN(),TEXT("traversal third-person view finite"));
        bFirst=true;bViewSet=false;UpdateVisuals(.016);UpdateCamera(.016);
        expectResult(!SmoothEye.ContainsNaN(),TEXT("traversal first-person view finite"));
        Open(ENLPage::Pause);AdvanceGameplay(.09,{});
        expectResult(std::abs(Sim->traversal.u-state.u)<1.e-8,TEXT("pause preserves traversal"));
        Open(ENLPage::Play);
        for(int i=0;i<160&&Sim->traversal.active();++i)frame(1./60.);
        expectResult(!Sim->traversal.active()&&Sim->onFloor&&(Sim->player.p-state.to.p).len()<.09,
                     TEXT("traversal settles at checked destination"));
        if(state.gate.valid())expectResult(Sim->metro.inside()&&!Sim->traversal.crossing.valid(),
                                         TEXT("story consumes one transit event"));
        if(state.gate.valid()){
            expectResult(Sim->metro.adjustments==1&&Sim->metro.balance==20,TEXT("register missed entry, never double-charge"));
            const auto resolved=SaveText();
            expectResult(LoadText(resolved)&&Sim->metro.adjustments==1&&Sim->metro.inside(),TEXT("adjustment survives resume"));
        }
        if(indoors)expectResult(School.canStand(School.pos),TEXT("room traversal reaches real aisle"));
        if(expectResult(LoadText(archive),TEXT("mid-traversal archive restores"))){
            expectResult(!Sim->traversal.active()&&!Sim->traversal.armed&&Sim->onFloor&&
                         (Sim->player.p-safe.p).len()<.012&&std::abs(Sim->player.h-safe.h)<.05,
                         TEXT("old pose schema restores last supported location"));
            if(indoors)expectResult(School.active()&&School.canStand(School.pos),TEXT("resume at valid indoor start"));
            if(state.gate.valid())expectResult(!Sim->metro.inside()&&!Sim->traversal.crossing.valid(),
                                             TEXT("mid-motion save creates no journey event"));
        }
    }
}
