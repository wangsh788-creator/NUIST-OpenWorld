#include "CampusJournal.h"
#include "NingliuMode.h"
#include "SportsHall.h"
#include "Misc/Paths.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"

void ANingliuMode::RecordVisit(nl::Footprint Entry) {
    Journal.record(Entry, CurrentTime(), JournalLive());
}

void ANingliuMode::JournalStep() {
    if (JournalUntil <= Seconds)
        JournalAlert = -1;
    if (!JournalLive() || JournalAlert >= 0 || !Journal.pending() || !bHUD || ToastTime > 0.0 ||
        Page != ENLPage::Play || bRide || Line.state.aboard || Court.active() || Sports.active() ||
        Record.pending() || Bikes.toss.active() || bPhotoDelay || Record.inside())
        return;
    JournalAlert = int(Journal.nextNotice());
    JournalUntil = Seconds + 3.35;
    Scene.Sound(TEXT("message"), 0.21 * SoundVolume, 1.17);
}

int ANingliuMode::JournalImage() const {
    // Photographic interludes are an index into the author's existing album.
    static constexpr int pictures[] = {8, 6, 35, 22, 27, 43, 32, 16, 1, 15, 21, 12, 41, 38, 20, 25};
    static_assert(UE_ARRAY_COUNT(pictures) == nl::CampusJournal::count);
    return pictures[FMath::Clamp(JournalIndex, 0, nl::CampusJournal::count - 1)];
}

void ANingliuMode::JournalAction(int Code) {
    using F = nl::Footprint;
    if (!bGameStarted || !Sim)
        return;
    if (Code == nl::ui::Journal) {
        if (Page != ENLPage::Play && Page != ENLPage::Phone && !(Page == ENLPage::Album && bJournalAlbum))
            return;
        if (Page != ENLPage::Album) {
            bJournalPhone = Page == ENLPage::Phone;
            if (JournalAlert >= 0)
                JournalIndex = JournalAlert;
            else if (Journal.pending() > 0)
                JournalIndex = int(Journal.discovered(Journal.unlocked() - 1));
            Journal.dismissNotices();
            JournalAlert = -1;
            JournalUntil = 0.0;
        }
        bJournalAlbum = false;
        Open(ENLPage::Journal);
        ToastTime = 0.0;
        Code = nl::ui::FirstStamp + JournalIndex;
    }
    if (Page != ENLPage::Journal)
        return;
    if (Code == nl::ui::CloseJournal) {
        Open(bJournalPhone ? ENLPage::Phone : ENLPage::Play);
        return;
    }
    if (Code == nl::ui::JournalPhoto || Code == nl::ui::OpenJournalPhoto) {
        bJournalAlbum = true;
        Open(ENLPage::Album);
        SelectPhoto(AlbumFiles.Num() + JournalImage());
        return;
    }
    if (nl::CampusJournal::valid(Code - nl::ui::FirstStamp)) {
        const int i = Code - nl::ui::FirstStamp;
        if (JournalIndex == i && AerialPhoto)
            return;
        JournalIndex = i;
        const FString file = Scene.Directory / TEXT("art") / TEXT("LocalPhotos") /
                             FString::Printf(TEXT("%02d.jpg"), JournalImage());
        AerialPhoto = FImageUtils::ImportFileAsTexture2D(file);
        return;
    }
    if (Code != nl::ui::TrackJournal || !nl::CampusJournal::valid(JournalIndex))
        return;
    const F mark = F(JournalIndex);
    if (mark == F::BikeRecovered) {
        if (Bikes.onQuest())
            BikeAction(nl::ui::RecoveryMap);
        else {
            BikeAction(nl::ui::Bikes);
            BikeSelect = 0;
        }
        return;
    }
    if (mark == F::SharedReturn) {
        if (Sim->driving >= 0) {
            Open(ENLPage::Play);
            Note(Bikes.hasPermit(Sim->driving) ? TEXT("在校内停稳后按 F 归还共享车。")
                                               : TEXT("先停车下车，再按 K 选共享电动车。"),
                 4.0);
        } else
            MarkBike(SharedChoice());
        return;
    }
    if (TrackingRecovery()) {
        if (!CanPauseRecovery()) {
            Note(TEXT("先把自有车带回校内停好，再改目的地。"));
            return;
        }
        TrackRecovery(false);
    }
    nl::V dest{};
    double height = 0.055;
    FString name = UTF8_TO_TCHAR(nl::CampusJournal::card(JournalIndex).title);
    if (mark >= F::Shangxian && mark <= F::Binjiang) {
        const auto door = nl::teachingSite(JournalIndex - 2).outside();
        dest = door.p;
        height = door.h;
    } else if (mark == F::MetroExit) {
        if (City.gates.empty())
            return;
        const auto& fare = Sim->metro;
        const int bank = StationPath >= 0     ? StationPath
                         : fare.inside()      ? fare.site * 2
                         : fare.lastExit == 1 ? 2
                                              : 0;
        const auto& g = City.gates[FMath::Clamp(bank, 0, int(City.gates.size()) - 1)];
        dest = g.at(0.0, 1.9);
        height = g.level;
        name = TEXT("S8 站厅");
    } else if (mark == F::GroupPhoto) {
        dest = {-1527.34, 253.46};
        name = TEXT("室友合影");
    } else if (mark == F::ValleyWalk) {
        dest = {-1876.5, 457.7};
        name = TEXT("中国气象谷");
    } else if (mark == F::Library) {
        const auto door = nl::library::outside();
        dest = door.p;
        height = door.h;
        name = TEXT("图书馆");
    } else if (mark == F::CourtShot || mark == F::CourtBasket) {
        dest = nl::hall::world(0, -65.0);
        name = TEXT("东苑体育馆");
    } else if (mark == F::WenchangWalk || mark == F::WenchangDrive) {
        const bool drive = mark == F::WenchangDrive;
        bool found = false;
        for (const auto& cut : City.cuts) {
            if (!(drive ? cut.bent() : cut.stairs()))
                continue;
            const double distance = cut.end() + 2.5;
            const auto a = cut.at(-distance), b = cut.at(distance), from = Sim->focus().p;
            dest = (a - from).size2() < (b - from).size2() ? a : b;
            name = drive ? TEXT("文畅隧道 · 车道口") : TEXT("文畅通道 · 楼梯口");
            found = true;
            break;
        }
        if (!found) {
            Note(TEXT("暂时找不到通道口。"));
            return;
        }
    } else
        return;
    ClearPin();
    Pin = {dest, name, height, true};
    RouteMode = -1;
    Open(ENLPage::Map);
    const auto from = bRide ? Train->car().p : Sim->focus().p;
    MapCenter = (from + dest) * 0.5;
    MapSize = nl::clamp((from - dest).len() * 2.2, 225.0, 3900.0);
    if (School.active())
        Note(TEXT("已标记目的地。按 R 回到楼外后继续。"));
    else if (bRide || StationPath >= 0 || Sim->metro.inside())
        Note(TEXT("已标记目的地，先沿站内指引出站。"));
    else
        Note(TEXT("目的地  ·  ") + name, 2.0);
}
