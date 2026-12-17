// ValidateGameplay runs synchronously on the game thread. Cancel or expire
// real requests here before the viewport draws, without taking a screenshot.
if (bTest && !TestDir.IsEmpty()) {
    const FString photoReviewRoot = TestDir;
    TestDir = photoReviewRoot / TEXT("TemporarySaves") / FGuid::NewGuid().ToString(EGuidFormats::Digits);
    VerificationSlots.Reset();
    bHasSave = false;
    bGameStarted = false;
    Start(true);
    SendTo({-1527.34, 253.46}, -0.14, 0.055);
    PassedGate = 1;
    QuestStep = 2;
    UpdateMission();
    const FString beforePhoto = SaveText();
    const FString photoFixture = Scene.Directory / TEXT("art") / TEXT("interior.png");
    const FString missingPhoto = TestDir / TEXT("missing.png");
    auto photoEntries = [&]() {
        TArray<FString> published;
        IFileManager::Get().FindFiles(published, *(PhotoDirectory() / TEXT("NUIST-*.png")), true, false);
        return published.Num();
    };
    auto photoResult = [&](const FString& path, double age) {
        const FString photoId = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        PhotoFile =
            PhotoDirectory() / (TEXT("NUIST-") + photoId + (bPausedStory ? TEXT("-group.png") : TEXT(".png")));
        PhotoPending = PhotoDirectory() / (TEXT("Pending-") + photoId + TEXT(".png"));
        if (path != missingPhoto)
            IFileManager::Get().Copy(*PhotoPending, *path, false);
        bPhotoDelay = true;
        PhotoRequestTime = FPlatformTime::Seconds() - age;
        FinishPhoto();
    };
    Act(nl::ui::Camera);
    FinishPhoto(EPhotoFinish::SkipImage);
    expectResult(Page == ENLPage::Photo && bPausedStory && !CanSkipPhoto() && QuestStep == 2,
                 TEXT("P opens group camera and skip requires a failed attempt"));
    Capture();
    FinishPhoto();
    expectResult(bPhotoDelay && PhotoProblem.IsEmpty() && !CanSkipPhoto() && PhotoFile.StartsWith(TestDir) &&
                     PhotoPending.StartsWith(TestDir),
                 TEXT("isolated shutter holds the poses while the renderer is pending"));
    PhotoRequestTime -= 6.0;
    FinishPhoto();
    expectResult(!bPhotoDelay && CanSkipPhoto() && PhotoProblem.Contains(TEXT("超时")) && PhotoCount == 0 &&
                     QuestStep == 2,
                 TEXT("stalled renderer times out without advancing the game clock"));
    Capture();
    expectResult(bPhotoDelay && PhotoProblem.IsEmpty(), TEXT("retry releases the previous screenshot request"));
    FinishPhoto(EPhotoFinish::Cancel);
    FinishPhoto();
    expectResult(Page == ENLPage::Play && !bPhotoDelay && !bPausedStory && PhotoProblem.IsEmpty() &&
                     QuestStep == 2 && PhotoCount == 0,
                 TEXT("cancel pending photo leaves the story unchanged"));
    expectResult(PhotoPending.IsEmpty() && photoEntries() == 0,
                 TEXT("timeout and cancel do not publish album entries"));
    Interact();
    photoResult(missingPhoto, 0.0);
    expectResult(bPhotoDelay && PhotoProblem.IsEmpty(), TEXT("delayed photo write has a grace period"));
    PhotoRequestTime -= 2.0;
    FinishPhoto();
    expectResult(CanSkipPhoto() && QuestStep == 2 && PhotoCount == 0 && Page == ENLPage::Photo,
                 TEXT("missing photo stays in viewfinder and offers recovery"));
    FinishPhoto(EPhotoFinish::SkipImage);
    expectResult(Page == ENLPage::Play && QuestStep == 3 && Goal.IsSet && StorySite() == nl::commons::home &&
                     (Goal.Location - nl::teachingSite(nl::commons::home).outside().p).len() < 0.01 &&
                     PhotoCount == 0 && !bHasSave && Toast.Contains(TEXT("F6")) &&
                     Toast.Contains(TEXT("未保存照片")),
                 TEXT("skip completes in memory and reports an unavailable story slot"));
    VerificationSlots = TestDir / TEXT("Slots");
    Act(nl::ui::SaveJourney);
    expectResult(bHasSave && Resume() && QuestStep == 3 && PhotoCount == 0,
                 TEXT("manual save recovers a skipped photo after storage returns"));

    expectResult(LoadText(beforePhoto) && QuestStep == 2, TEXT("restore the pre-photo checkpoint for retry"));
    Act(nl::ui::Camera);
    TArray<uint8> brokenPhoto = {137, 80, 78, 71, 13, 10, 26, 10};
    brokenPhoto.AddZeroed(256);
    const FString partialPhoto = TestDir / TEXT("partial.png");
    const bool partialWritten = FFileHelper::SaveArrayToFile(brokenPhoto, *partialPhoto);
    photoResult(partialPhoto, 2.0);
    expectResult(partialWritten && CanSkipPhoto() && PhotoCount == 0 && QuestStep == 2,
                 TEXT("truncated png with a valid signature does not count"));
    expectResult(PhotoPending.IsEmpty() && photoEntries() == 0,
                 TEXT("skipped and broken images stay out of the album"));
    VerificationSlots.Reset();
    bHasSave = false;
    // The renderer's stand-in is a disposable copy of a packaged PNG.
    photoResult(photoFixture, 2.0);
    expectResult(QuestStep == 3 && PhotoCount == 1 && Page == ENLPage::Play && !bHasSave &&
                     PhotoProblem.IsEmpty() && Toast.Contains(TEXT("照片已保存")) && Toast.Contains(TEXT("F6")),
                 TEXT("photo success and story save failure are distinct"));
    expectResult(photoEntries() == 1 &&
                     IFileManager::Get().FileSize(*PhotoFile) == IFileManager::Get().FileSize(*photoFixture),
                 TEXT("only the complete image reaches the album even if story saving fails"));
    VerificationSlots = TestDir / TEXT("Slots");
    const FString originalGroup = IssuePhoto;
    Pin = {{-1359.0, 365.0}, TEXT("测试目的地"), 0.07, true};
    UpdateMission();
    Act(nl::ui::Camera);
    photoResult(missingPhoto, 2.0);
    FinishPhoto(EPhotoFinish::SkipImage);
    expectResult(Page == ENLPage::Photo && bPausedStory && !CanSkipPhoto() && !PhotoProblem.IsEmpty() &&
                     PhotoCount == 1,
                 TEXT("retake is available but never offers a second completion"));
    photoResult(photoFixture, 2.0);
    FinishPhoto();
    expectResult(QuestStep == 3 && PhotoCount == 2 && bHasSave && Page == ENLPage::Play && Pin.IsSet &&
                     Goal.IsSet && Goal.Label == Pin.Label,
                 TEXT("group retake increments once and preserves navigation"));
    expectResult(Resume() && QuestStep == 3 && PhotoCount == 2 && Pin.IsSet && photoEntries() == 2,
                 TEXT("retaken photo count survives resume"));

    expectResult(!originalGroup.IsEmpty() && IssuePhoto == originalGroup,
                 TEXT("normal retakes keep the original cover"));
    IssuePhoto = TEXT("NUIST-Moved-group.png");
    Act(nl::ui::Camera);
    FinishPhoto(EPhotoFinish::Cancel);
    expectResult(IssuePhoto == TEXT("NUIST-Moved-group.png"), TEXT("cancel cannot claim an unrelated photo"));
    Act(nl::ui::Camera);
    photoResult(photoFixture, 2.0);
    const FString repairedGroup = FPaths::GetCleanFilename(PhotoFile);
    expectResult(repairedGroup.EndsWith(TEXT("-group.png")) && repairedGroup != originalGroup &&
                     IssuePhoto == repairedGroup && Resume() && IssuePhoto == repairedGroup,
                 TEXT("reshooting at the plaza repairs a missing cover after reloading"));
    IssuePhoto.Reset();
    Act(nl::ui::Camera);
    photoResult(photoFixture, 2.0);
    expectResult(!IssuePhoto.IsEmpty() && IssuePhoto != repairedGroup &&
                     IssuePhoto == FPaths::GetCleanFilename(PhotoFile),
                 TEXT("legacy saves can attach a fresh group photo"));
    UE_LOG(LogTemp, Display, TEXT("N219 VERIFY issue photo legacy and moved file"));
    expectResult(LoadText(beforePhoto) && QuestStep == 2,
                 TEXT("restore the pre-photo checkpoint for explicit skip"));
    Interact();
    photoResult(missingPhoto, 2.0);
    FinishPhoto(EPhotoFinish::SkipImage);
    expectResult(QuestStep == 3 && PhotoCount == 0 && Toast.Contains(TEXT("未保存照片")) && Resume() &&
                     QuestStep == 3 && PhotoCount == 0,
                 TEXT("explicit skip persists without inventing an album entry"));
    SendTo({-1359.0, 365.0}, -0.13, 0.055);
    Act(nl::ui::Camera);
    photoResult(missingPhoto, 2.0);
    FinishPhoto(EPhotoFinish::SkipImage);
    expectResult(Page == ENLPage::Photo && !bPausedStory && !CanSkipPhoto() && PhotoCount == 0,
                 TEXT("ordinary photo errors cannot trigger story actions"));
    FinishPhoto(EPhotoFinish::Cancel);
    Sandbox();
    SendTo({-1527.34, 253.46}, -0.14, 0.055);
    Act(nl::ui::Camera);
    photoResult(missingPhoto, 2.0);
    expectResult(bSandbox && !bPausedStory && !CanSkipPhoto(),
                 TEXT("roaming beside the group stays in ordinary camera mode"));
    photoResult(photoFixture, 2.0);
    Sandbox();
    expectResult(!bSandbox && QuestStep == 3 && PhotoCount == 0 && Resume() && QuestStep == 3 &&
                     PhotoCount == 0,
                 TEXT("roaming photos leave both the in-memory and disk story intact"));
    TestDir = photoReviewRoot;
    VerificationSlots.Reset();
    bGameStarted = false;
    bHasSave = false;
    bPhotoDelay = false;
    bPausedStory = false;
    PhotoProblem.Reset();
    PhotoPending.Reset();
    PhotoFile.Reset();
    KeyDelay = 0.0;
}
