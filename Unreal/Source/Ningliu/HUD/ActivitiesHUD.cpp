#include "CampusHUDFrame.h"
#include "LibraryPages.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "Misc/Paths.h"

namespace NingliuUI {
void FFrame::drawSchool() {
#include "TeachingHUD.inl"
}

void FFrame::drawCommons() {
#include "CommonsHUD.inl"
}

void FFrame::drawLesson() {
#include "LessonHUD.inl"
}

void FFrame::drawObservation() {
#include "WeatherFieldHUD.inl"
}

void FFrame::drawStory() {
#include "StoryHUD.inl"
}

} // namespace NingliuUI
