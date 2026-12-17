#include "CampusHUDFrame.h"
#include "CampusFrames.h"
#include "LibraryPages.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "Misc/Paths.h"

namespace NingliuUI {
void FFrame::drawJournal() {
#include "JournalHUD.inl"
}

void FFrame::drawBag() {
#include "BagHUD.inl"
}

void FFrame::drawPostures() {
#include "PostureHUD.inl"
}

void FFrame::drawContacts() {
#include "ContactHUD.inl"
}

void FFrame::drawInspection() {
#include "InspectionHUD.inl"
}

void FFrame::drawRepairs() {
#include "RepairHUD.inl"
}

void FFrame::drawRoam() {
#include "RoamHUD.inl"
}

void FFrame::drawHelp() {
#include "HandbookHUD.inl"
}

} // namespace NingliuUI
