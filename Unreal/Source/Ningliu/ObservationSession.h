#pragma once
#include "Input/CampusCommands.h"
#include "WeatherObservation.h"

namespace nl {
class ObservationSession {
    using Bank = WeatherNotebook;
    using Kind = Instrument;
    using View = ObservationView;
    using Event = ObservationAction;
    using Feedback = ObservationFeedback;

public:
    int id() const { return selected; }

    const ObservationSite& station() const { return Bank::site(selected); }

    View view() const { return page; }

    Feedback feedback() const { return message; }

    int dial() const { return cursor; }

    int duration() const { return span; }

    int attempts() const { return misses; }

    bool hints() const { return hint; }

    bool duplicate() const { return same; }

    bool openedRoute() const { return completedRoute; }

    bool openedAll() const { return completedAll; }

    const WeatherReading& reading() const { return frame; }

    int answer() const {
        switch (station().instrument) {
            case Kind::Wind:
                return frame.direction;
            case Kind::Temperature:
                return frame.air10;
            case Kind::Rain:
                return frame.rain10(station().duration);
        }
        return -1;
    }

    int lower() const {
        if (station().instrument == Kind::Temperature)
            return frame.air10 / 10 * 10 - 10;
        return 0;
    }

    int upper() const {
        switch (station().instrument) {
            case Kind::Wind:
                return 7;
            case Kind::Temperature:
                return lower() + 30;
            case Kind::Rain:
                return 60;
        }
        return 0;
    }

    int coarse() const { return station().instrument == Kind::Rain ? 10 : 5; }

    int displayValue() const {
        if (station().instrument == Kind::Rain)
            return frame.rain10(span);
        return answer();
    }

    bool lesson(const ObservationContext& c) const { return (c.lessonMask & (1 << station().lesson)) != 0; }

    bool here(const ObservationContext& c) const { return Bank::present(selected, c); }

    void reset() { *this = ObservationSession{}; }

    void open(const Bank& book, const ObservationContext& c) {
        const int nearby = Bank::nearby(c.player);
        int focus = book.tracked();
        if (nearby >= 0 && c.onFoot)
            focus = nearby;
        else if (focus < 0 && Bank::finite(c.player)) {
            double best = 1.0e90;
            const bool all = book.completed() == Bank::count;
            for (int i = 0; i < Bank::count; ++i) {
                if (!all && book.entry(i).seen())
                    continue;
                const double d = (Bank::site(i).spot.p - c.player.p).size2();
                if (d < best) {
                    best = d;
                    focus = i;
                }
            }
        }
        select(Bank::valid(focus) ? focus : 0, View::Route);
    }

    // Keyboard shortcuts re-use the same state guards as mouse controls.
    int primary(const Bank& book, const ObservationContext& c) const {
        if (page == View::Measure)
            return nl::ui::SubmitReading;
        if (page == View::Receipt)
            return book.next(selected) >= 0 ? nl::ui::TrackNextStation : nl::ui::ShowNotes;
        return here(c) ? nl::ui::StartReading : nl::ui::TrackStation;
    }

    Event act(int code, Bank& book, const ObservationContext& c) {
        if (code == nl::ui::Observation) {
            open(book, c);
            return Event::Update;
        }
        if (code == nl::ui::CloseObservation) {
            reset();
            return Event::Close;
        }
        if (code == nl::ui::ObservationBack) {
            if (page == View::Route) {
                reset();
                return Event::Close;
            }
            select(selected, View::Route);
            return Event::Update;
        }
        if (code == nl::ui::ConfirmObservation)
            code = primary(book, c);
        if (page == View::Measure) {
            const auto kind = station().instrument;
            if (code == nl::ui::ToggleReadingHint) {
                hint = !hint;
                return Event::Update;
            }
            if (code == nl::ui::RestartReading)
                return begin(c);
            if (code == nl::ui::SubmitReading)
                return submit(book, c);
            if (code == nl::ui::AlignDial && misses >= 2) {
                if (kind == Kind::Rain)
                    span = station().duration;
                cursor = answer();
                message = Feedback::Aligned;
                return Event::Update;
            }
            if (code >= nl::ui::FirstDirection && code <= nl::ui::LastDirection && kind == Kind::Wind)
                cursor = code - nl::ui::FirstDirection;
            else if ((code == nl::ui::FiveMinutes || code == nl::ui::TenMinutes) && kind == Kind::Rain)
                span = code == nl::ui::FiveMinutes ? 5 : 10;
            else if (code == nl::ui::DialDown || code == nl::ui::DialUp) {
                const int delta = code == nl::ui::DialDown ? -1 : 1;
                if (kind == Kind::Wind)
                    cursor = cursor < 0 ? (delta < 0 ? 7 : 0) : (cursor + delta + 8) % 8;
                else
                    cursor = std::clamp(cursor + delta, lower(), upper());
            } else if ((code == nl::ui::CoarseDown || code == nl::ui::CoarseUp) && kind != Kind::Wind) {
                cursor =
                    std::clamp(cursor + (code == nl::ui::CoarseDown ? -coarse() : coarse()), lower(), upper());
            } else
                return Event::Ignored;
            message = Feedback::Clear;
            return Event::Update;
        }
        if (code == nl::ui::ShowRoute || code == nl::ui::ShowNotes) {
            select(selected, code == nl::ui::ShowRoute ? View::Route : View::Notes);
            return Event::Update;
        }
        if (code == nl::ui::TrackNextStation && page == View::Receipt) {
            const int next = book.next(selected);
            if (next < 0)
                return Event::Ignored;
            select(next, View::Route);
            book.track(next);
            return Event::Go;
        }
        if (code == nl::ui::StartReading)
            return begin(c);
        if (page == View::Receipt)
            return Event::Ignored;
        if (code >= nl::ui::FirstStation && code <= nl::ui::LastStation) {
            select(code - nl::ui::FirstStation, page);
            return Event::Update;
        }
        if (code == nl::ui::PreviousStation || code == nl::ui::NextStation) {
            select((selected + (code == nl::ui::PreviousStation ? Bank::count - 1 : 1)) % Bank::count, page);
            return Event::Update;
        }
        if (code == nl::ui::TrackStation) {
            book.track(selected);
            return Event::Go;
        }
        if (code == nl::ui::UntrackStation && book.tracked() >= 0) {
            book.track(-1);
            return Event::Save;
        }
        return Event::Ignored;
    }

private:
    void select(int i, View view) {
        reset();
        selected = i;
        page = view;
    }

    Event begin(const ObservationContext& c) {
        if (!here(c)) {
            message = Feedback::OffSite;
            return Event::Update;
        }
        const auto instant = Bank::sample(selected, c);
        if (!instant.valid()) {
            message = Feedback::Unavailable;
            return Event::Update;
        }
        select(selected, View::Measure);
        frame = instant;
        switch (station().instrument) {
            case Kind::Wind:
                cursor = -1;
                break;
            case Kind::Temperature: {
                const int offset = 4 + (frame.minute + selected) % 4;
                cursor = frame.air10 + ((frame.minute + selected) % 2 == 0 ? offset : -offset);
                break;
            }
            case Kind::Rain:
                span = 0;
                cursor = 0;
                break;
        }
        return Event::Update;
    }

    Event miss(Feedback reason) {
        if (misses < 99)
            ++misses;
        message = reason;
        return Event::Update;
    }

    Event submit(Bank& book, const ObservationContext& c) {
        // Recheck the pose and the physical state. Keep the original weather
        // and time, so looking at the gauge never changes the right answer.
        if (!here(c)) {
            message = Feedback::OffSite;
            return Event::Update;
        }
        if (!frame.valid()) {
            message = Feedback::Unavailable;
            return Event::Update;
        }
        const auto kind = station().instrument;
        if (kind == Kind::Rain && span != station().duration)
            return miss(Feedback::Span);
        if (kind == Kind::Wind) {
            if (cursor < 0)
                return miss(Feedback::ChooseWind);
            if (cursor != answer())
                return miss((cursor + 4) % 8 == answer() ? Feedback::Reverse : Feedback::WrongWind);
        } else if (cursor != answer())
            return miss(cursor > answer() ? Feedback::High : Feedback::Low);
        const bool first = !book.entry(selected).seen();
        same = !book.record(selected, frame);
        completedRoute = first && book.completed(selected / Bank::routeSize) == Bank::routeSize;
        completedAll = first && book.completed() == Bank::count;
        page = View::Receipt;
        message = Feedback::Clear;
        return same ? Event::Update : Event::Save;
    }

    View page = View::Route;
    Feedback message = Feedback::Clear;
    WeatherReading frame{};
    int selected = 0, cursor = -1, misses = 0, span = 0;
    bool hint = false, same = false, completedRoute = false, completedAll = false;
};
} // namespace nl
