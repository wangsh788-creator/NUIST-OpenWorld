#include "NingliuMode.h"
#include "CampusHUDFrame.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/World.h"

void ANingliuHUD::DrawHUD() {
    Super::DrawHUD();
    auto* M = GetWorld()->GetAuthGameMode<ANingliuMode>();
    if (!M || !Canvas || Canvas->SizeX < 128 || Canvas->SizeY < 100)
        return;
    M->Clicks.Reset();
    if ((M->bPhotoDelay && !M->ViewingIssue()) || (M->bFilm && M->bFilmHide && !M->TourPanel))
        return;
    if (!RuntimeFont) {
        RuntimeFont = NewObject<UFont>(this);
        RuntimeFont->FontCacheType = EFontCacheType::Runtime;
    }
    NingliuUI::FFrame frame(*this, Canvas, M);
    if (M->TourPanel)
        return frame.drawTourGate();
    frame.draw();
}

namespace NingliuUI {
#include "TourGate.inl"
void FFrame::draw() {
    if (!M->bReady) {
        rect(0, 0, W, H, BlueBlack);
        word(M->Status.IsEmpty() ? FString(TEXT("正在准备校园…")) : M->Status, C, Y, 25, Ivory, true, 0.5);
        return;
    }
    switch (page) {
        case ENLPage::Home:
            return drawHome();
        case ENLPage::Profile:
            return drawProfile();
        case ENLPage::Map:
            return drawMap();
        case ENLPage::Album:
            return drawAlbum();
        case ENLPage::Photo:
            return drawPhoto();
        case ENLPage::Phone:
        case ENLPage::Pause:
            return drawPhoneOrPause();
        case ENLPage::Scan:
        case ENLPage::Bikes:
            return drawBikes();
        case ENLPage::Journal:
            return drawJournal();
        case ENLPage::Lesson:
            return drawLesson();
        case ENLPage::Bag:
            return drawBag();
        case ENLPage::Postures:
            return drawPostures();
        case ENLPage::Contacts:
            return drawContacts();
        case ENLPage::Observation:
            return drawObservation();
        case ENLPage::Inspection:
            return drawInspection();
        case ENLPage::Story:
            return drawStory();
        case ENLPage::Semester:
            return drawSemester();
        case ENLPage::TransitCard:
            return drawTransitCard();
        case ENLPage::Help:
            return drawHelp();

        case ENLPage::Roam:
            if (roam)
                return drawRoam();
            break;
        case ENLPage::Repairs:
            if (!M->Damage.sites.empty())
                return drawRepairs();
            break;
        case ENLPage::Play:
        case ENLPage::Directory:
            break;
    }

    // 追捕倒计时叠在普通界面上。谈话和对练会占用整个操作区。
    if (page == ENLPage::Play && M->bHUD && drawAction())
        return;
    if (page == ENLPage::Directory || (page == ENLPage::Play && M->bHUD && M->School.active())) {
        if (M->School.social())
            return drawCommons();
        return drawSchool();
    }
    if (M->bHUD && !M->bPhotoDelay)
        drawPlay();
}

} // namespace NingliuUI
