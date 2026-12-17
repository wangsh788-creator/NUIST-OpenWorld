// Optional. Include in ANingliuMode::SetTestShot after Start(false).
// Example: lesson31wrong = building 3, observation 1, incorrect feedback.
if (bTest && Shot.StartsWith(TEXT("lesson"))) {
    if (Shot.Len() < 8 || Shot[6] < '0' || Shot[6] > '7' || Shot[7] < '0' || Shot[7] > '2') {
        UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD lesson shot name %s"), *Shot);
        return;
    }
    const int course = int(Shot[6] - '0'), lessonIndex = int(Shot[7] - '0');
    const int lessonSite = course == nl::CampusLessons::chart    ? nl::changwangSite
                           : course == nl::CampusLessons::optics ? nl::oufangSite
                                                                 : course;
    const bool practiceShot = Shot.Contains(TEXT("roam"));
    const auto doorPose = nl::teachingSite(lessonSite).outside();
    SendTo(doorPose.p, doorPose.ang, doorPose.h);
    if (practiceShot)
        EnableFreedom();
    EnterSchool(lessonSite);
    if (School.site != lessonSite) {
        UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD lesson building %d"), lessonSite);
        return;
    }
    for (int chair = 0; chair < int(School.chairs.size()); ++chair) {
        const auto& candidate = School.chairs[chair];
        if (candidate.person >= 0 || candidate.room != (School.changwang() ? 1 : 0))
            continue;
        if (School.aisleFor(chair, School.pos) && School.sit(chair))
            break;
    }
    if (School.seat < 0) {
        UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD lesson seating %d"), lessonSite);
        return;
    }
    School.sync(*Sim);
    ViewYaw = School.facing;
    ViewPitch = -0.07;
    bFirst = false;
    WeatherLessons.reset();
    WeatherClass.close();
    Act(nl::ui::Lesson);
    if (Page != ENLPage::Lesson || WeatherClass.view() != nl::LessonView::Question) {
        UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD lesson open %s"), *Shot);
        return;
    }
    const bool showReview = Shot.Contains(TEXT("review")), showRetry = Shot.Contains(TEXT("retry"));
    const bool finishLesson = showReview || showRetry || Shot.Contains(TEXT("summary"));
    const bool feedbackShot =
        Shot.Contains(TEXT("right")) || Shot.Contains(TEXT("wrong")) || Shot.Contains(TEXT("resume"));
    const int answered = finishLesson ? 3 : lessonIndex + int(feedbackShot);
    for (int j = 0; j < answered; ++j) {
        const bool miss =
            Shot.Contains(TEXT("zero")) || (finishLesson ? j == 1 && !Shot.Contains(TEXT("perfect"))
                                                         : (j == lessonIndex && Shot.Contains(TEXT("wrong"))));
        Act(nl::ui::FirstLessonAnswer + (WeatherClass.question().correct + int(miss)) % 3);
        if (WeatherClass.view() != nl::LessonView::Feedback) {
            UE_LOG(LogTemp, Error, TEXT("N219 VERIFY BAD lesson answer %s step %d"), *Shot, j);
            return;
        }
        if (finishLesson || j < lessonIndex)
            Act(nl::ui::AdvanceLesson);
    }
    if (showReview)
        Act(nl::ui::FirstReview + lessonIndex);
    if (showRetry)
        Act(nl::ui::RetryLesson);
    if (Shot.Contains(TEXT("shift")))
        Act(nl::ui::NextSample);
    if (Shot.Contains(TEXT("resume")) && !practiceShot && lessonIndex < 2) {
        Act(nl::ui::LeaveLesson);
        Act(nl::ui::Lesson);
    }
    if (Shot.Contains(TEXT("closed")))
        WeatherClass.close();
    Hover = Shot.Contains(TEXT("hover")) ? 702 : -1;
    ToastTime = 0.0;
    AnnouncementTime = 0.0;
    if (Shot.Contains(TEXT("notice")))
        Note(TEXT("旅程存档失败，进度暂时保留在本次游戏中。请返回座位后按 F6 重试。"), 20.0);
    return;
}
