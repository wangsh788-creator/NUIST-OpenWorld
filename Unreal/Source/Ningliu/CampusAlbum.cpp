#include "NingliuMode.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"

// Only the selected game screenshot is referenced by the GC. The aerial
// collection uses the ordinary art texture cache. Never look in user photo folders.
FString ANingliuMode::PhotoDirectory()const{
    return FPaths::ConvertRelativePathToFull((bTest?TestDir:FPaths::ProjectSavedDir())/TEXT("Photos"));
}
void ANingliuMode::RefreshAlbum(){
    AlbumFiles.Reset();
    const auto pattern=PhotoDirectory()/TEXT("NUIST-*.png");
    IFileManager::Get().FindFiles(AlbumFiles,*pattern,true,false);
    AlbumFiles.Sort([](const FString& a,const FString& b){return a>b;});
    SelectPhoto(0);
}
void ANingliuMode::SelectPhoto(int Which){
    if(Page!=ENLPage::Album)return;
    AlbumIndex=((Which%AlbumTotal())+AlbumTotal())%AlbumTotal();
    PersonalPhoto=nullptr;
    if(!AlbumFiles.IsValidIndex(AlbumIndex))return;
    const FString path=PhotoDirectory()/FPaths::GetCleanFilename(AlbumFiles[AlbumIndex]);
    if(IFileManager::Get().FileSize(*path)>0)PersonalPhoto=FImageUtils::ImportFileAsTexture2D(path);
}
