#include "NingliuMode.h"
#include "FrameInput.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"

bool ANingliuMode::CanPortrait() const {
    return bGameStarted && Sim && !bPausedStory && !bRide && !Line.state.aboard && Sim->driving < 0 &&
           !Flight.flying && !Record.pending() && !Bikes.toss.active() && !Sim->inWater &&
           !Action.drill.active() && !Sports.active() && Sim->onFloor &&
           (!School.active() || (School.seat < 0 && School.between < 0));
}

void ANingliuMode::BeginPortrait(bool Enabled) {
    PortraitFriends.clear();
    PortraitHint.Reset();
    bPortrait = Enabled && CanPortrait();
    if (bPortrait) {
        PortraitYaw = nl::turn(Sim->player.ang + nl::halfTurn - 0.27);
        PortraitPitch = -0.084;
    }
    bViewSet = false;
}

bool ANingliuMode::CanPhotoStreet() const {
    return Page == ENLPage::Photo && Sim && Life && !bPausedStory && !bRide && !School.active() &&
           !Line.state.aboard && !Sim->metro.inside() && !Record.inside();
}

void ANingliuMode::TogglePhotoStreet() {
    if (CanPhotoStreet() && !bPhotoDelay)
        bQuietPhoto = !bQuietPhoto;
}

bool ANingliuMode::CanFrameFriends() const {
    return Page == ENLPage::Photo && !bPhotoDelay && CanPortrait() && !School.active() &&
           !Sim->metro.inside() && !Sim->metro.live() && !Court.active() && !Track.active() && !Record.inside();
}

void ANingliuMode::SelectCompany(int pick) {
    if (!CanFrameFriends() || pick < 0 || pick > 4)
        return;
    const auto next = PortraitFriends.choice == pick ? 0 : pick;
    const auto result = PortraitFriends.arrange(next, *Sim, Contacts, bSandbox);
    PortraitHint.Reset();
    using Result07 = nl::CompanionFrame::Result;
    if (result == Result07::Locked) {
        PortraitHint = pick == 4 ? TEXT("每位室友各完成一次邀约，就能拍四人照。")
                                 : FString::Printf(TEXT("先和%s完成一次邀约，或在自由漫游里合拍。"),
                                                   UTF8_TO_TCHAR(nl::CampusContacts::profile(pick - 1).name));
        return;
    }
    if (result != Result07::Ok) {
        PortraitHint = TEXT("这里站不下，去开阔的平地再试。");
        return;
    }
    bPortrait = true;
    bViewSet = false;
    PortraitYaw = nl::turn(Sim->player.ang + nl::halfTurn - 0.055);
    PortraitPitch = -0.066;
    PhotoFov = next == 4 ? 64.0 : 59.0;
}

void ANingliuMode::ReadPhotoKeys(const FNLInputFrame& Keys) {
    if (Keys.back || Keys.press(EKeys::P) || Keys.press(EKeys::RightMouseButton)) {
        FinishPhoto(EPhotoFinish::Cancel);
        return;
    }
    if (Keys.press(EKeys::Y) && CanSkipPhoto()) {
        FinishPhoto(EPhotoFinish::SkipImage);
        return;
    }
    if (Keys.press(EKeys::C) && CanPhotoStreet()) {
        TogglePhotoStreet();
        return;
    }
    if (Keys.press(EKeys::V) && CanPortrait()) {
        BeginPortrait(!bPortrait);
        return;
    }
    if (CanFrameFriends()) {
        const FKey frameKeys[] = {EKeys::Zero, EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four};
        const FKey framePad[] = {EKeys::NumPadZero, EKeys::NumPadOne, EKeys::NumPadTwo, EKeys::NumPadThree,
                                 EKeys::NumPadFour};
        for (int i = 0; i < 5; ++i)
            if (Keys.press(frameKeys[i]) || Keys.press(framePad[i])) {
                SelectCompany(i);
                return;
            }
        if (Keys.press(EKeys::G) && PortraitFriends.choice) {
            PortraitFriends.animation = (PortraitFriends.animation + 1) % 4;
            PortraitHint.Reset();
            return;
        }
    }
    if (Keys.scroll)
        PhotoFov = nl::clamp(PhotoFov - Keys.scroll * 5.0, 20.0, 95.0);
    if (Keys.confirm || Keys.click || Keys.press(EKeys::SpaceBar))
        Capture();
}

void ANingliuMode::Capture() {
    if ((Page != ENLPage::Photo && !ViewingIssue()) || bPhotoDelay)
        return;
    PhotoProblem.Reset();
    PhotoFile.Reset();
    if (FScreenshotRequest::IsScreenshotRequested()) {
        PhotoProblem = TEXT("相机正忙，请稍后重试。");
        return;
    }
    const FString Dir = PhotoDirectory();
    auto& files = IFileManager::Get();
    if (!files.DirectoryExists(*Dir) && !files.MakeDirectory(*Dir, true)) {
        PhotoProblem = TEXT("无法创建相册，请检查存储空间和文件夹写入权限。");
        return;
    }
    const FString stem = Dir / (TEXT("NUIST-") + FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S-%s")));
    const TCHAR* suffix = ViewingIssue()                         ? TEXT("-issue.png")
                          : bPausedStory                         ? TEXT("-group.png")
                          : Portrait() && PortraitFriends.choice ? TEXT("-friends.png")
                                                                 : TEXT(".png");
    PhotoFile = stem + suffix;
    if (files.FileExists(*PhotoFile))
        PhotoFile = stem + TEXT("-") + FGuid::NewGuid().ToString(EGuidFormats::Digits) + suffix;
    // Only publish a verified image under the album's NUIST-*.png pattern.
    PhotoPending = Dir / (TEXT("Pending-") + FGuid::NewGuid().ToString(EGuidFormats::Digits) + TEXT(".png"));
    bPhotoDelay = true;
    PhotoRequestTime = FPlatformTime::Seconds();
    FScreenshotRequest::RequestScreenshot(PhotoPending, false, false);
    Scene.Sound(TEXT("shutter"), SoundVolume * 0.75);
}

void ANingliuMode::FinishPhoto(EPhotoFinish How) {
    const bool skip = How == EPhotoFinish::SkipImage;
    if (skip && !CanSkipPhoto())
        return;
    if (How == EPhotoFinish::Poll && !bPhotoDelay)
        return;
    const bool proof = ViewingIssue() && PhotoFile.EndsWith(TEXT("-issue.png"));
    const bool cancel = How == EPhotoFinish::Cancel || (Page != ENLPage::Photo && !proof);
    const double elapsed = FPlatformTime::Seconds() - PhotoRequestTime;
    auto discardPending = [&]() {
        if (!PhotoPending.IsEmpty())
            IFileManager::Get().Delete(*PhotoPending, false, false, true);
        PhotoPending.Reset();
    };
    // The renderer shares this global request with other screenshot clients.
    // A stalled request must time out even when the game clock is paused.
    if (bPhotoDelay && FScreenshotRequest::IsScreenshotRequested() &&
        FScreenshotRequest::GetFilename() == PhotoPending) {
        if (!cancel && elapsed < 5.0)
            return;
        FScreenshotRequest::Reset();
        GAreScreenMessagesEnabled = GScreenMessagesRestoreState;
        if (!cancel) {
            discardPending();
            bPhotoDelay = false;
            PhotoProblem = TEXT("拍照超时，请重试。");
            return;
        }
    }
    if (cancel) {
        if (bPhotoDelay)
            Note(TEXT("已取消本次拍照。"));
        discardPending();
        bPhotoDelay = false;
        bPausedStory = false;
        PhotoProblem.Reset();
        PhotoFile.Reset();
        if (Page == ENLPage::Photo)
            Open(ENLPage::Play);
        return;
    }
    if (!skip) {
        // A full disk can leave a large but truncated file. Check the PNG
        // signature and final IEND chunk without loading the full screenshot.
        auto completePng = [&]() {
            if (PhotoPending.IsEmpty() || IFileManager::Get().FileSize(*PhotoPending) < 128)
                return false;
            TUniquePtr<FArchive> file(IFileManager::Get().CreateFileReader(*PhotoPending, FILEREAD_Silent));
            if (!file || file->TotalSize() < 128)
                return false;
            constexpr uint8 signature[] = {137, 80, 78, 71, 13, 10, 26, 10};
            constexpr uint8 endChunk[] = {0, 0, 0, 0, 73, 69, 78, 68, 174, 66, 96, 130};
            uint8 first[sizeof(signature)] = {}, last[sizeof(endChunk)] = {};
            file->Serialize(first, sizeof(first));
            file->Seek(file->TotalSize() - int64(sizeof(last)));
            file->Serialize(last, sizeof(last));
            return !file->IsError() && !FMemory::Memcmp(first, signature, sizeof(first)) &&
                   !FMemory::Memcmp(last, endChunk, sizeof(last));
        };
        if (!completePng()) {
            if (elapsed < 1.35)
                return;
            discardPending();
            bPhotoDelay = false;
            PhotoProblem = TEXT("照片未能完整写入，请检查存储空间和写入权限。");
            return;
        }
        if (!IFileManager::Get().Move(*PhotoFile, *PhotoPending, false, false, false, true)) {
            discardPending();
            bPhotoDelay = false;
            PhotoProblem = TEXT("无法保存到相册，请检查写入权限后重试。");
            return;
        }
        PhotoPending.Reset();
        PhotoCount = FMath::Min(PhotoCount + 1, 99999);
        UE_LOG(LogTemp, Display, TEXT("N219 PHOTO saved=%s group=%d"), *FPaths::GetCleanFilename(PhotoFile),
               bPausedStory ? 1 : 0);
    }
    if (proof) {
        bPhotoDelay = false;
        PhotoProblem.Reset();
        Note(TEXT("已存入相册  ·  Esc 收起小报，Tab 打开手机，G 查看"), 3.6);
        Save(false);
        return;
    }
    const bool group = bPausedStory && CanMeetFriends();
    const bool firstGroup = group && QuestStep < 3;
    bPhotoDelay = false;
    bPausedStory = false;
    PhotoProblem.Reset();
    Open(ENLPage::Play);
    if (!group) {
        Note(TEXT("照片已保存  ·  Tab 打开手机，G 查看相册"), 3.4);
        return;
    }
    // Keep the first group shot unless this journey has no printable file.
    // An old album may contain other saves' group photos. Never scan it to
    // guess a match. Only a successful new group photo can repair the link.
    if (!skip &&
        (firstGroup || IssuePhoto.IsEmpty() ||
         IFileManager::Get().FileSize(*(PhotoDirectory() / FPaths::GetCleanFilename(IssuePhoto))) < 128)) {
        IssuePhoto = FPaths::GetCleanFilename(PhotoFile);
        PrintPhoto = nullptr;
    }
    if (firstGroup) {
        QuestStep = 3;
        if (TrackedBike < 0 && Pin.IsSet && (Pin.Location - Sim->player.p).len() < 13.0) {
            Pin = {};
            RouteMode = -1;
        }
    }
    RecordVisit(nl::Footprint::GroupPhoto);
    UpdateMission();
    if (!Save(false)) {
        Note(skip ? TEXT("合影已完成，未保存照片。旅程存档失败，请按 F6 重试。")
                  : TEXT("合影照片已保存。旅程存档失败，请按 F6 重试。"),
             8.0);
    } else if (skip)
        Note(TEXT("合影已完成，未保存照片。按 P 可以重拍，按 B 查看室友来信。"), 7.0);
    else if (!firstGroup)
        Note(TEXT("室友合影已重拍  ·  Tab 打开手机，G 查看相册"), 4.0);
    else
        Note(TEXT("合影已保存   ·   小岑在沁园 22 栋等你，按 B 看室友来信。"), 7.0);
}
