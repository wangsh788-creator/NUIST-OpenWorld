    {
        using JMark=nl::Footprint;
        Start(true);VerificationSlots=TestDir/TEXT("TemporarySaves")/FGuid::NewGuid().ToString(EGuidFormats::Digits);
        ReadLookSetting();
        expectResult(LookPercent==100,TEXT("new neutral is the previous maximum"));
        // Mouse deltas are per frame and have no extra DeltaTime term.
        for(const int fps:{30,60,120,240}){
            RailPan=RailPitch=0.;
            for(int i=0;i<fps;i++)TurnView(144./fps,112./fps,1./fps);
            expectResult(std::abs(RailPan-1.1016)<1.e-7&&std::abs(RailPitch-.8568)<1.e-7,TEXT("rail view gain independent of frame rate"));
        }
        SendTo({-1359.,365.},0.,.055);
        for(const int gain:{50,95,100,125,175,300}){
            Open(ENLPage::Pause);AdjustLook(0);
            if(gain!=100)AdjustLook(gain-100);
            LookPercent=0;ReadLookSetting();
            expectResult(LookPercent==gain,TEXT("camera preference on disk survives fresh load"));
            Open(ENLPage::Play);
            for(const int fps:{30,60,120,240}){
                ViewYaw=ViewPitch=0.;
                for(int i=0;i<fps;++i)TurnView(90./fps,-45./fps,1./fps);
                expectResult(std::abs(ViewYaw-.6885*gain*.01)<1.e-7&&std::abs(ViewPitch+.34425*gain*.01)<1.e-7,
                    TEXT("walking view proportional in both axes"));
            }
            Open(ENLPage::Photo);ViewYaw=ViewPitch=0.;TurnView(60.,60.,.016);
            expectResult(std::abs(ViewYaw-.459*.62*gain*.01)<1.e-7&&std::abs(ViewPitch-ViewYaw)<1.e-7,TEXT("photo fine aim ratio retained"));
        }
        Open(ENLPage::Pause);Act(62);
        expectResult(LookPercent==300,TEXT("sensitivity high stop"));
        for(int i=0;i<14;++i)Act(61);
        expectResult(LookPercent==50,TEXT("sensitivity low stop"));
        Act(63);expectResult(LookPercent==100,TEXT("restore default camera"));
        const FString lookFile=VerificationSlots/TEXT("NingliuLook.txt");
        const bool oldMax=FFileHelper::SaveStringToFile(TEXT("300"),*lookFile);
        ReadLookSetting();ViewYaw=ViewPitch=0.;TurnView(100.,0.,.016);
        expectResult(oldMax&&LookPercent==100&&std::abs(ViewYaw-.765)<1.e-7,TEXT("legacy max equals neutral"));
        for(const TCHAR* junk:{TEXT("v2/-100"),TEXT("v2/305"),TEXT("v2/120x"),TEXT("150x"),TEXT("400"),TEXT("123"),TEXT("-1"),TEXT("0")}){
            const bool wrote=FFileHelper::SaveStringToFile(junk,*lookFile);LookPercent=200;ReadLookSetting();
            expectResult(wrote&&LookPercent==100,TEXT("corrupt preference falls back safely"));
        }
        VerificationSlots.Reset();
        Open(ENLPage::Play);Act(600);
        expectResult(Page==ENLPage::Journal&&Journal.unlocked()==0&&JournalIndex==0&&AerialPhoto,TEXT("open journal at first page"));
        for(int i=0;i<16;++i){
            Act(610+i);
            expectResult(JournalIndex==i&&AerialPhoto&&JournalImage()>=0&&JournalImage()<AerialCount,TEXT("all journal interludes exist"));
        }
        Act(611);Act(603);
        expectResult(Page==ENLPage::Album&&AlbumIndex==AlbumFiles.Num()+6&&AerialPhoto,TEXT("journal opens exact aerial"));
        Act(27);Act(38);
        expectResult(Page==ENLPage::Journal&&JournalIndex==1&&AerialPhoto,TEXT("Esc in linked album returns to journal"));
        Act(601);
        expectResult(Page==ENLPage::Play&&!AerialPhoto,TEXT("closing journal releases photo reference"));
        Open(ENLPage::Phone);Act(600);Act(601);
        expectResult(Page==ENLPage::Phone,TEXT("journal preserves phone navigation"));
        Open(ENLPage::Play);
        for(int i=0;i<14;++i){
            Act(600);Act(610+i);Act(602);UpdateMission();RouteUpdate();
            expectResult(Page==ENLPage::Map&&Pin.IsSet&&Pin.Location.size2()>100.,TEXT("journal marker is a real campus place"));
            if(i==12)expectResult(!City.inCampusAt(Pin.Location,Pin.Height),TEXT("valley is beyond both gates"));
            if(i>=2&&i<=7)expectResult((Pin.Location-nl::teachingSite(i-2).outside().p).len()<.01,TEXT("journal guides to real school entrances"));
            ClearPin();Open(ENLPage::Play);
        }
        Act(600);Act(624);Act(602);
        expectResult(Page==ENLPage::Map&&TrackedBike>=0&&Bikes.hasPermit(TrackedBike),TEXT("journal links directly to a shared bicycle"));
        ClearPin();Open(ENLPage::Play);Act(600);Act(625);Act(602);
        expectResult(Page==ENLPage::Bikes&&BikeSelect==0,TEXT("recovery page shows own vehicle without triggering an incident"));
        Start(true);SendTo({-1359.,365.},.3,.055);
        Sim->skytime=997.6;
        RecordVisit(JMark::Library);RecordVisit(JMark::Library);RecordVisit(JMark::Mingde);
        ToastTime=3.;JournalStep();expectResult(JournalAlert<0&&Journal.pending()==2,TEXT("do not overwrite other hints"));
        ToastTime=0.;JournalStep();
        expectResult(JournalAlert==int(JMark::Library)&&Journal.pending()==1,TEXT("first discovery queue"));
        Act(600);expectResult(JournalIndex==int(JMark::Library)&&Journal.pending()==0,TEXT("open stamp from notice"));
        Act(601);
        const FString notesSave=SaveText();
        Start(true);
        expectResult(Journal.unlocked()==0&&LoadText(notesSave)&&Journal.unlocked()==2&&Journal.pending()==0&&
            Journal.entry(JMark::Library).firstMinute==997&&Journal.entry(JMark::Library).visits==2&&
            Journal.discovered(1)==JMark::Mingde,TEXT("new journey clears notes and F9 recovers first times and counts"));
        Sandbox();RecordVisit(JMark::Binjiang);RecordVisit(JMark::Library);AdjustLook(50);
        expectResult(bSandbox&&Journal.unlocked()==2&&Journal.entry(JMark::Library).visits==2,TEXT("sandbox cannot add story observations"));
        Sandbox();expectResult(!bSandbox&&LookPercent==150&&Journal.unlocked()==2,TEXT("camera independent of journey restoration"));
        AdjustLook(0);
        TSharedPtr<FJsonObject> parsed;
        if(expectResult(FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(notesSave),parsed)&&parsed.IsValid(),TEXT("journal test JSON"))){
            auto encodeNotes=[&](){
                FString json;FJsonSerializer::Serialize(parsed.ToSharedRef(),TJsonWriterFactory<>::Create(&json));return json;
            };
            auto rows=parsed->GetArrayField(TEXT("journal"));
            rows.Insert(MakeShared<FJsonValueBoolean>(false),0);
            const auto duplicateNote=rows[1];rows.Add(duplicateNote);rows[2]->AsObject()->SetNumberField(TEXT("visits"),-8);
            parsed->SetArrayField(TEXT("journal"),rows);
            expectResult(LoadText(encodeNotes())&&Journal.unlocked()==1&&Journal.entry(JMark::Library).visits==2,TEXT("salvage entries individually"));
            parsed->RemoveField(TEXT("journal"));parsed->SetNumberField(TEXT("journeys"),3);
            expectResult(LoadText(encodeNotes())&&Journal.entry(JMark::MetroExit).visits==3&&Journal.entry(JMark::MetroExit).firstMinute==-1&&
                Journal.pending()==0,TEXT("older journeys migrated without inventing a time"));
        }
        SetTestShot(TEXT("waypair"));BikeResult(Bikes.scan(*Sim,ScanId,false));BikeAction(46);
        ViewYaw=ViewPitch=0.;TurnView(60.,-30.,1./60.);
        expectResult(Sim->driving==12&&LookPercent==100&&std::abs(ViewYaw-.459)<1.e-7&&std::abs(ViewPitch+.2295)<1.e-7,
            TEXT("rider uses same camera sensitivity"));
        Interact();expectResult(Sim->driving<0&&Journal.entry(JMark::SharedReturn).unlocked(),TEXT("returning a rental unlocks the page"));
        Start(true);
    }
