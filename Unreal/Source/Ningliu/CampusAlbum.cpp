#include "NingliuMode.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"

// Keep just the current photo. Scrolling through all 49 aerials must not pin
// several hundred megabytes of texture data until the application exits.
FString ANingliuMode::PhotoDirectory() const {
    return FPaths::ConvertRelativePathToFull((bTest ? TestDir : FPaths::ProjectSavedDir()) / TEXT("Photos"));
}

void ANingliuMode::RefreshAlbum() {
    AlbumFiles.Reset();
    const auto pattern = PhotoDirectory() / TEXT("NUIST-*.png");
    IFileManager::Get().FindFiles(AlbumFiles, *pattern, true, false);
    AlbumFiles.Sort([](const FString& a, const FString& b) { return a > b; });
    SelectPhoto(0);
}

void ANingliuMode::SelectPhoto(int Which) {
    if (Page != ENLPage::Album)
        return;
    AlbumIndex = ((Which % AlbumTotal()) + AlbumTotal()) % AlbumTotal();
    PersonalPhoto = AerialPhoto = nullptr;
    if (!AlbumFiles.IsValidIndex(AlbumIndex)) {
        const int n = AlbumIndex - AlbumFiles.Num();
        const FString file =
            Scene.Directory / TEXT("art") / TEXT("LocalPhotos") / FString::Printf(TEXT("%02d.jpg"), n);
        AerialPhoto = FImageUtils::ImportFileAsTexture2D(file);
        return;
    }
    const FString path = PhotoDirectory() / FPaths::GetCleanFilename(AlbumFiles[AlbumIndex]);
    if (IFileManager::Get().FileSize(*path) > 0)
        PersonalPhoto = FImageUtils::ImportFileAsTexture2D(path);
}

// This journey's group picture only, never a photograph from another save.
// The illustrated cover also works offline after a photo is moved or deleted.
void ANingliuMode::PrepareIssuePhoto() {
    if (PrintPhoto || IssuePhoto.IsEmpty() || !StoryLive() || InFinale())
        return;
    const FString path = PhotoDirectory() / FPaths::GetCleanFilename(IssuePhoto);
    const int64 bytes = IFileManager::Get().FileSize(*path);
    if (bytes > 0 && bytes < 128LL * 1024 * 1024)
        PrintPhoto = FImageUtils::ImportFileAsTexture2D(path);
}
