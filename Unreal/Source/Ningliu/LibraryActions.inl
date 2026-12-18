// Included inside SchoolAction. F still prioritises an occupied chair, the
// entrance and the lift. G can resume a book anywhere on the same journey.
if (School.library()) {
    using namespace nl::library;
    auto& card = School.card;
    const bool seated = School.seat >= 0;
    const int bookAt = seated ? -1 : shelf(School.pos, School.level);
    const bool desk = atCounter(School.pos);
    if (code == 512 && !seated && !School.byDoor() && !School.byLift()) {
        if (desk)
            code = 584;
        else if (bookAt >= 0 && School.closestSeat() < 0)
            code = 570 + bookAt;
        else if (School.closestSeat() < 0) {
            Note(TEXT("到书架前按 F 选书，或按 G 随时阅读。"), 2.2);
            return;
        }
    }
    if (code == 513) {
        if (bookAt >= 0 && School.closestSeat() < 0)
            code = 570 + bookAt;
        else if (card.title >= 0)
            code = 570 + card.title;
        else
            code = 584;
    }
    if (code == 514) {
        if (!isSeatArea(room)) {
            Note(TEXT("请在阅览区或北窗静读区调节台灯。"), 1.9);
            return;
        }
        auto& state = School.state(room);
        state.dim = !state.dim;
        Lessons.Dirty = true;
        Note(state.dim ? TEXT("本区台灯已熄灭") : TEXT("本区台灯已点亮"), 1.4);
        Scene.Sound(TEXT("message"), 0.073 * SoundVolume);
        return;
    }
    if (code >= nl::ui::FirstBook && code < nl::ui::FirstBook + books) {
        card.open(code - nl::ui::FirstBook);
        bElevator = false;
        if (Page != ENLPage::Directory)
            Open(ENLPage::Directory);
        ToastTime = 0.0;
        Scene.Sound(TEXT("step_alt"), 0.063 * SoundVolume);
        return;
    }
    if (code == nl::ui::LibraryCatalogue || code == nl::ui::LibraryGuide) {
        card.panel = code == nl::ui::LibraryCatalogue ? Panel::Catalog : Panel::Plan;
        if (code == nl::ui::LibraryCatalogue)
            card.cursor = card.title >= 0 ? card.title : School.level * 2;
        bElevator = false;
        if (Page != ENLPage::Directory)
            Open(ENLPage::Directory);
        ToastTime = 0.0;
        return;
    }
    if (code == nl::ui::PreviousPage || code == nl::ui::NextPage) {
        if (card.turnPage(code == nl::ui::PreviousPage ? -1 : 1)) {
            Scene.Sound(TEXT("step_alt"), 0.067 * SoundVolume);
            if (card.page() == 1)
                ClubResult(0);
            const auto event =
                card.page() == 1 ? Contacts.read(card.title, ContactContext()) : nl::ContactEvent::None;
            if (nl::CampusContacts::changed(event)) {
                ContactEventNotice(0, event);
                ContactSave();
            } else if (!bSandbox)
                Save(false);
        }
        return;
    }
    if (code == nl::ui::CloseReader) {
        card.panel = Panel::Plan;
        Open(ENLPage::Play);
        ToastTime = 0.0;
        return;
    }
    if (code == 512 && School.byLift())
        card.panel = Panel::Plan;
    if (code >= 530 && code < 530 + Zones && bSandbox) {
        const int id = code - 530;
        School.stand();
        School.between = -1;
        GuidedRoom = -1;
        School.pos = destinations[id];
        School.facing = nl::turn(b.yaw + (id == Quiet ? -nl::tau * 0.25 : 0.0));
        School.smoothHeight = School.base();
        School.speed = 0.0;
        School.sync(*Sim);
        ViewYaw = School.facing;
        ViewPitch = id == Service ? 0.061 : -0.099;
        bViewSet = false;
        Open(ENLPage::Play);
        ToastTime = 0.0;
        Scene.Sound(TEXT("step_alt"), 0.109 * SoundVolume);
        return;
    }
}
