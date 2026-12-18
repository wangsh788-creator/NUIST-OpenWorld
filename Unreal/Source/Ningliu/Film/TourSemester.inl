// Reel 8. Menu choices pass through the same dispatcher as a click. The
// starting point of each cut skips travel, just like the other tour reels.
namespace key = nl::desk;
using Stop = nl::term::Stop;
const auto arrive = [&](Stop stop) {
    const auto& p = nl::term::place(stop);
    SendTo({p.x, p.z}, -0.12, p.height);
    Act(key::Open);
};
const auto& card = Semester.card;
switch (beat) {
    case Beat::FairOpen:
        ViewIdle = 0;
        Zoom = 1.38 - 0.29 * eased;
        ViewYaw = .56 - .72 * eased;
        ViewPitch = -.19 + .105 * eased;
        break;
    case Beat::NewMember:
        if (local == 9) {
            Act(key::Open);
            Act(key::FirstFriend + 1);
        }
        if (local == 24)
            Act(key::JoinClub);
        if (local == 39)
            Act(key::Register);
        if (local == 58)
            Act(key::ReplyOne);
        if (last)
            verifyCut(Semester.social.people[1].registered && Semester.social.people[1].reply == 0,
                      TEXT("join running club"));
        break;
    case Beat::ClubLap:
        cmd.throttle = 1.;
        cmd.sprint = true;
        ViewIdle = 0;
        ViewYaw = nl::turn(Sim->player.ang + 1.29 - .64 * eased);
        ViewPitch = -.12;
        break;
    case Beat::RedStar:
    case Beat::CoffeeBar:
        ViewIdle = 0;
        ViewYaw = -.24 + .26 * eased;
        ViewPitch = beat == Beat::RedStar ? .061 : -.014;
        Zoom = beat == Beat::RedStar ? 1.65 - .27 * eased : 1.08 - .22 * eased;
        cmd.view = -.04;
        cmd.throttle = .48;
        break;
    case Beat::Lunch:
        if (!local)
            Act(key::Open);
        if (local == 18)
            Act(key::FirstItem + 1);
        if (last)
            verifyCut(card.balance == 6610, TEXT("lunch bought"));
        break;
    case Beat::Courier:
        if (!local)
            Act(key::Jobs);
        if (local == 13 || local == 33)
            Act(key::FirstOrder);
        if (last)
            verifyCut(card.courier.picked, TEXT("lunch collected"));
        break;
    case Beat::Takeout:
        cmd.throttle = .74;
        ViewIdle = 0;
        ViewYaw = nl::turn(Sim->cars[1].pose.ang + .87 - .61 * eased);
        Zoom = .87;
        break;
    case Beat::Handoff:
        if (!local)
            arrive(Stop::Library);
        if (local == 17)
            Act(key::FirstOrder);
        if (local == 42)
            Act(key::Wallet);
        if (last)
            verifyCut(card.balance == 8610 && card.courier.finished(0), TEXT("delivery plus meal"));
        break;
    case Beat::Latte:
        if (!local)
            arrive(Stop::Coffee);
        if (local == 14)
            Act(key::FirstItem + 3);
        if (last)
            verifyCut(card.balance == 7220, TEXT("latte purchased"));
        break;
    case Beat::Shelving:
        if (!local) {
            arrive(Stop::Library);
            Act(key::Close);
            EnterSchool(nl::librarySite);
            Act(key::Open);
        }
        if (local == 9 || local == 21 || local == 33 || local == 45)
            Act(key::FirstBook + card.shift.nextBook(Semester.day));
        if (local == 64)
            Act(key::Wallet);
        if (last)
            verifyCut(card.shift.complete() && card.balance == 9720, TEXT("shift plus drink"));
        break;
    case Beat::Corridor:
        ViewYaw = nl::turn(ViewYaw + dt * .14);
        break;
    case Beat::SemesterPlan:
        if (!local) {
            Act(key::FirstCourse + 6);
            Act(key::Enrol);
            DeskNote({});
        }
        if (local == 18)
            Act(key::Enrol);
        if (local == 43) {
            Act(key::FirstCourse + 5);
            Act(key::Enrol);
        }
        if (last)
            verifyCut(Semester.studies.rows[6].enrolled && !Semester.studies.rows[5].enrolled && bDeskError,
                      TEXT("elective and schedule conflict"));
        break;
    case Beat::Attend:
        if (local == 21)
            Act(key::Open);
        if (local == 38)
            Act(key::Attend);
        if (last)
            verifyCut(Semester.studies.signedIn(0, AcademicTime()), TEXT("lecture attendance"));
        break;
    case Beat::Exam:
        if (!local)
            Semester.studies.rows[0].attendance = 15; // Four weeks before finals.
        for (int q = 0; q < 3; ++q)
            if (local == 21 + 23 * q)
                Act(key::FirstAnswer + 3 * q + nl::term::papers[0][q].right);
        if (last)
            verifyCut(Semester.studies.rows[0].mark(0) == 100, TEXT("submit three answers"));
        break;
    case Beat::Marks:
        if (last)
            verifyCut(Semester.studies.report().taken == 6, TEXT("six grades"));
        break;
    case Beat::Yearbook:
        PhotoFov = 63. - 7. * eased;
        break;
    default:
        verifyCut(false, TEXT("unhandled semester shot"));
}
AdvanceGameplay(dt, cmd);
if (last)
    UE_LOG(LogTemp, Display, TEXT("N219 SEMESTER CUT %s day=%d balance=%d paper=%d"), cut.scene, Semester.day,
           card.balance, Semester.studies.rows[0].paper);
