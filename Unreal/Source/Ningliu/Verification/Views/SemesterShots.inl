// Use the same action dispatch as the phone. Only the clock, approach and
// previously completed weeks are staged for the stills.
if (bTest && Shot.StartsWith(TEXT("term"))) {
    using namespace nl::term;
    namespace key = nl::desk;
    const FString requested = Shot;
    auto arrive = [&](Stop target) {
        const auto& p = place(target);
        SendTo({p.x, p.z}, 0.0, p.height);
    };
    auto show = [&](int tab) {
        if (Page != ENLPage::Semester)
            Act(key::Open);
        Act(tab);
    };
    auto require = [&](bool ok) {
        if (!ok)
            UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD semester view %s page=%d"), *requested, int(Page));
    };

    arrive(Stop::Square);
    QuestStep = 3;
    Sim->skytime = 1000;
    if (requested == TEXT("termphone"))
        Open(ENLPage::Phone);
    else if (requested == TEXT("termcampus")) {
        ViewYaw = -0.12;
    } else if (requested == TEXT("termcoffeeplace") || requested == TEXT("termmealplace")) {
        const auto& point = place(requested == TEXT("termcoffeeplace") ? Stop::Coffee : Stop::Dicos);
        SendTo({point.x, point.z + 3.0}, -0.04, point.height);
        ViewPitch = -0.08;
        require(CampusStop() != Stop::None);
    } else if (requested == TEXT("termclubs") || requested == TEXT("termletter")) {
        show(key::Social);
        Act(key::JoinClub);
        Act(key::Register);
        Act(key::ReplyOne);
        require(Semester.social.people[0].registered && Semester.social.people[0].extra == 11);
        if (requested == TEXT("termletter")) {
            Semester.social.people[0].extra = 74;
            Act(key::ReadLetter);
            require(Desk.letter);
        }
    } else if (requested == TEXT("termcard") || requested == TEXT("termcoffee") ||
               requested == TEXT("termpick") || requested == TEXT("termdrop") ||
               requested == TEXT("termbooks") || requested == TEXT("termpaid")) {
        arrive(Stop::Dicos);
        Act(key::Open);
        Act(key::FirstItem + 1);
        require(Semester.card.balance == 6610);
        if (requested != TEXT("termcard")) {
            Act(key::Jobs);
            Act(key::FirstOrder);
            Act(key::FirstOrder);
            require(Semester.card.courier.picked);
            if (requested != TEXT("termpick")) {
                arrive(Stop::Library);
                Act(key::Open);
                Act(key::FirstOrder);
                require(Semester.card.balance == 8610 && !Semester.card.courier.busy());
                if (requested == TEXT("termcoffee")) {
                    arrive(Stop::Coffee);
                    Act(key::Open);
                    Act(key::FirstItem + 3);
                    require(Semester.card.balance == 7220);
                } else if (requested != TEXT("termdrop")) {
                    Act(key::Close);
                    EnterSchool(nl::librarySite);
                    Act(key::Open);
                    for (int i = 0; i < (requested == TEXT("termpaid") ? 4 : 1); ++i)
                        Act(key::FirstBook + Semester.card.shift.nextBook(Semester.day));
                    require(Semester.card.shift.sorted != 0);
                    if (requested == TEXT("termpaid")) {
                        Act(key::Wallet);
                        require(Semester.card.balance == 10610);
                    }
                }
            }
        }
    } else if (requested == TEXT("termseat") || requested == TEXT("termpresent") ||
               requested == TEXT("termpaper") || requested == TEXT("termcheck")) {
        SetTestShot(TEXT("lesson00"));
        Act(nl::ui::LeaveLesson);
        QuestStep = 3;
        Sim->skytime = courses[0].period().start;
        if (requested != TEXT("termseat")) {
            Act(key::Open);
            Act(key::Attend);
            require(Semester.studies.signedIn(0, AcademicTime()));
            if (requested != TEXT("termpresent")) {
                Semester.studies.practice(0, AcademicTime(), 100);
                Act(key::Finals);
                Act(key::Confirm);
                Act(key::Wait);
                Act(key::Attend);
                require(Desk.paper == 0 && AcademicTime().finals());
                if (requested == TEXT("termcheck")) {
                    Act(key::FirstAnswer + 2);
                    Act(key::FirstAnswer + 4);
                    Act(key::FirstAnswer + 7);
                    require(Semester.studies.rows[0].mark(0) == 65);
                }
            }
        }
    } else {
        show(key::Week);
        for (int c : {2, 4, 6, 7}) {
            Act(key::FirstCourse + c);
            Act(key::Enrol);
        }
        if (requested == TEXT("termmap")) {
            Act(key::Route);
            require(Page == ENLPage::Map && Pin.IsSet);
        } else if (requested == TEXT("termconflict")) {
            Act(key::FirstCourse + 5);
            Act(key::Enrol);
            require(bDeskError && !Semester.studies.rows[5].enrolled);
        } else if (requested == TEXT("termprompt")) {
            Act(key::Finals);
            require(Desk.pending == key::Finals);
        } else if (requested == TEXT("termgrades")) {
            Semester.day = termDays - 1;
            for (int i = 0; i < count; ++i) {
                auto& course = Semester.studies.rows[i];
                if (course.enrolled) {
                    course.coursework = i % 2 ? 67 : 100;
                    course.attendance = i % 2 ? 7 : 15;
                    for (int k = 0; k < 3; ++k)
                        Semester.studies.answer(i, AcademicTime(), i, k,
                                                (papers[i][k].right + (k < i % 3 ? 1 : 0)) % 3);
                }
            }
            Act(key::Transcript);
            require(Semester.studies.complete());
        } else {
            Act(key::FirstCourse);
            require(Desk.page == key::Page::Week && Semester.studies.rows[7].enrolled);
        }
    }
    Scenario = requested;
    ToastTime = 0;
    require(Semester.valid(int(CurrentTime())));
    UE_LOG(LogTemp, Display, TEXT("N219 TERM %s day=%d money=%d tab=%d"), *requested, Semester.day,
           Semester.card.balance, int(Desk.page));
    return;
}
