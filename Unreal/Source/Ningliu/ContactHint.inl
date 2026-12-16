// After TrackHUD, outside the ordinary interaction hint. Leave room for
// autosave errors, journal notices, the local map and the bottom action tag.
if(M->bGuide&&M->Contacts.active()&&M->ContactContext().onFoot&&M->ToastTime<=0.&&
   !(M->JournalLive()&&M->JournalAlert>=0&&M->JournalUntil>M->Seconds)){
    const int who=M->Contacts.nearby(M->ContactHere());
    if(who>=0){
        const auto& entry=M->Contacts.entry(who);
        const auto& person=nl::CampusContacts::profile(who);
        const FString action=entry.stage==nl::ContactStage::Invited?TEXT("碰面"):
            entry.stage==nl::ContactStage::Return?TEXT("交付纪念"):
            entry.branch==0&&who==0?TEXT("进馆翻书"):
            entry.branch==0&&who==1?TEXT("场内投篮"):entry.branch==1&&who==2?TEXT("进楼上课"):
            who==1?TEXT("向对面挥手"):who==2?TEXT("面向气象楼记录"):TEXT("记录天色");
        rect(C-188.,H-164.,376.,44.,BlueBlack,.94);
        rect(C-178.,H-157.,36.,30.,0xbea7ff);
        word(TEXT("N"),C-160.,H-142.,18.,Ink,true,.5);
        word(FString(UTF8_TO_TCHAR(person.name))+TEXT("  ·  ")+action,C-124.,H-142.,18.,Ivory,true,0.,1.,false,298.);
    }
}
