// Offline sports mixer tests. Link only FieldSports.cpp, no game saves or engine.
#include "BreakAudio.inl"
#include "FieldAudio.inl"
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>
using namespace nl::fieldaudio;
using namespace nl::sports;
using nl::breakaudio::Rate;
using nl::breakaudio::PCM;

namespace {
constexpr const char* names[] = {"kick", "post",  "turf",  "glove",  "net", "ready",
                                 "tick", "start", "split", "finish", "best"};
constexpr int takes[] = {4, 3, 4, 3, 3, 2, 3, 1, 5, 1, 1};
static_assert(std::size(names) == unsigned(Cue::Size));
static_assert(std::size(takes) == std::size(names));
int checks = 0, errors = 0;

void check(bool ok, const char* label, int n = -1) {
    ++checks;
    if (!ok && ++errors <= 25)
        std::fprintf(stderr, "FAIL %s %d\n", label, n);
}

double rms(const PCM& samples, double start = 0., double stop = 1., bool tilt = false) {
    const int first = int(start * Rate), last = std::min(int(samples.size()), int(stop * Rate));
    double sum = 0.;
    for (int i = first; i < last; ++i) {
        const double v = (samples[i] - (tilt && i ? samples[i - 1] : 0)) / 32768.;
        sum += v * v;
    }
    return std::sqrt(sum / std::max(1, last - first));
}

void wave(const std::string& name, const PCM& samples) {
    std::ofstream file("preview/" + name + ".wav", std::ios::binary);
    auto write = [&](int n, int bytes) {
        for (int i = 0; i < bytes; ++i)
            file.put(char(unsigned(n) >> (i * 8)));
    };
    const int size = int(samples.size() * 2);
    file.write("RIFF", 4);
    write(36 + size, 4);
    file.write("WAVEfmt ", 8);
    write(16, 4);
    write(1, 2);
    write(1, 2);
    write(Rate, 4);
    write(Rate * 2, 4);
    write(2, 2);
    write(16, 2);
    file.write("data", 4);
    write(size, 4);
    for (auto s : samples)
        write(s, 2);
    file.close();
    check(bool(file), "WAV");
}

void inspect(bool preview) {
    using Clock = std::chrono::steady_clock;
    const auto started = Clock::now();
    prepare();
    const auto ms = std::chrono::duration<double, std::milli>(Clock::now() - started).count();
    std::size_t bytes = 0;
    std::ofstream csv;
    if (preview) {
        std::filesystem::create_directories("preview");
        csv.open("preview/levels.csv");
        csv << "cue,take,ms,peak,rms_dbfs,first100ms_dbfs,brightness,dc,end10ms\n";
    }
    check(clip(Cue::Size).empty() && clip(Cue(255)).empty(), "invalid cue");
    for (unsigned i = 0; i < std::size(names); ++i)
        for (int t = 0; t < takes[i]; ++t) {
            const auto cue = Cue(i);
            const auto& s = clip(cue, t);
            bytes += s.size() * 2;
            check(!s.empty() && s.front() == 0 && s.back() == 0, "endpoints", i);
            check(s.size() >= Rate / 12 && s.size() < Rate / 2, "short", i);
            check(&s == &clip(cue, t + takes[i]), "cached variant", i);
            if (takes[i] > 1)
                check(s != clip(cue, t + 1), "different take", i);
            double peak = 0., dc = 0.;
            for (auto q : s) {
                peak = std::max(peak, std::abs(q / 32768.));
                dc += q / 32768.;
            }
            dc /= s.size();
            const double span = double(s.size()) / Rate, all = rms(s), early = rms(s, 0., .10);
            const double tilt = rms(s, 0., span, true) / all, tail = rms(s, span - .01, span);
            if (csv)
                csv << names[i] << ',' << t << ',' << span * 1000 << ',' << peak << ',' << 20 * std::log10(all)
                    << ',' << 20 * std::log10(early) << ',' << tilt << ',' << dc << ',' << tail << '\n';
            if (!t) {
                std::printf("%-7s %3.0f ms peak %.3f, %5.1f dBFS, onset %5.1f, tilt %.3f\n", names[i],
                            span * 1000, peak, 20. * std::log10(all), 20. * std::log10(early), tilt);
                if (preview)
                    wave(names[i], s);
            }
            check(std::abs(dc) < .001, "DC", i);
            check(peak > .14 && peak < .561 && peak * .41 * 1.67 < .39, "peak and two voice headroom", i);
            check(all > .041 && all < .11 && early < .17, "energy", i);
            check(rms(s, 0., .016) > .035, "early response", i);
            check(tail < .014, "gentle ending", i);
            check(tilt < .66, "no excessive treble", i);
            if (cue == Cue::Post)
                check(rms(s, .18, .23) > .012, "post rings", i);
            if (cue == Cue::Net)
                check(tilt > .205 && rms(s, .095, .155) > .022, "net rustle", i);
            if (cue == Cue::Glove)
                check(rms(s, .017, .026) > .108, "padded closure", i);
            if (cue == Cue::Turf)
                check(tilt < .16, "damped turf", i);
        }
    std::printf("Prewarm %.3f ms %zu bytes.\n", ms, bytes);
    check(bytes < 400000, "bank size");
    const Event loud{Cue::Kick, .39};
    check(level(loud, 0., false) == 0. && level(loud, -.02, false) == 0., "mute");
    check(level({}, 1., false) == 0. && level(loud, std::numeric_limits<double>::quiet_NaN(), false) == 0.,
          "nonfinite master");
    check(level({Cue::Post, std::numeric_limits<double>::infinity()}, 1., false) == 0., "nonfinite gain");
    check(level(loud, .5, true) < .061 && level(loud, .5, false) == .195, "announcement room");
}

// Record edges from the real 360 Hz ball simulation, including low frame rates.
struct Tape {
    struct Mark {
        double time;
        Event event;
    };

    double time = 0.;
    std::vector<Mark> marks;

    void hear(Event e) {
        check(e.cue < Cue::Size && level(e, 1., false) > .0, "playable edge");
        marks.push_back({time, e});
    }

    int hits(Cue cue) const {
        int n = 0;
        for (const auto& m : marks)
            if (m.event.cue == cue)
                ++n;
        return n;
    }

    void tick(Match& m, double dt, nl::Pose pose, Input in = {}) {
        const auto old = m.phase;
        time += dt;
        m.tick(dt, pose, pose.ang, in);
        const auto list = events(m, old);
        check(list.count <= 2, "bounded mix");
        for (const auto& e : list)
            hear(e);
        if (m.pulse.finish)
            check(list.count == 1 && list.hits[0].cue == (m.pulse.record ? Cue::Best : Cue::Finish),
                  "one finish tone");
    }

    void append(const Tape& other, double offset) {
        for (const auto& m : other.marks)
            marks.push_back({offset + m.time, m.event});
    }

    void render() const {
        std::ofstream log("preview/timeline.csv");
        log << "time_s,cue,take,gain\n";
        PCM mix;
        for (std::size_t k = 0; k < marks.size(); ++k) {
            const auto& m = marks[k];
            const auto& s = clip(m.event.cue, m.event.take);
            const int first = int(m.time * Rate);
            mix.resize(std::max<std::size_t>(mix.size(), first + s.size()));
            const double gain = level(m.event, 1., false);
            log << m.time << ',' << names[unsigned(m.event.cue)] << ',' << m.event.take << ',' << gain << '\n';
            for (std::size_t i = 0; i < s.size(); ++i) {
                const double t = m.time + double(i) / Rate;
                if (k + 2 < marks.size() && marks[k + 2].time <= t)
                    break;
                const double tail = k + 1 < marks.size() && marks[k + 1].time <= t ? .67 : 1.;
                const int sum = mix[first + i] + int(s[i] * gain * tail);
                if (std::abs(sum) >= 13762)
                    check(false, "preview headroom");
                mix[first + i] = std::int16_t(sum);
            }
        }
        wave("field_mix", mix);
    }
};

Tape shot(Site site, bool penalty, double x, double power, double dt, Call& verdict) {
    Tape tape;
    Match m;
    const auto field = Field::get(site);
    nl::Pose p{field.world(0., field.length - 11.), field.base, field.yaw};
    check(m.start(p, p.ang), "start practice");
    if (penalty)
        check(m.cycle(p, p.ang), "start penalty");
    p = m.startPose();
    p.ang = field.heading({x - .071, field.length - m.feet.z - .594});
    check(opening(m).cue == Cue::Ready, "free and penalty ready");
    tape.tick(m, dt, p, {true, true});
    m.power = power;
    const auto preview = m.preview();
    for (int i = 0; i < int(8. / dt) && m.phase != Phase::Ready; ++i)
        tape.tick(m, dt, p);
    check(m.phase == Phase::Ready, "return to ready");
    verdict = preview.outcome;
    check(tape.hits(Cue::Kick) == 1, "one kick");
    check(tape.hits(Cue::Glove) == int(verdict == Call::Save), "one glove on save");
    check(tape.hits(Cue::Net) == int(verdict == Call::Goal || verdict == Call::Target), "one score");
    if (verdict == Call::Post)
        check(tape.hits(Cue::Post) > 0, "metal contact");
    if (verdict == Call::Save)
        check(tape.hits(Cue::Turf) > 0, "subsequent rebound");
    return tape;
}

Tape dash(double dt, bool record) {
    Tape tape;
    Match m;
    m.records.sprint = record ? 0. : 12.;
    const auto field = Field::get(Site::Straight);
    nl::Pose p{field.world(Match::laneX, Match::startLine), field.base, field.yaw};
    check(m.start(p, p.ang) && m.pending(), "start sprint");
    p = m.startPose();
    tape.hear(opening(m));
    for (int i = 0; i < int(4. / dt) && m.pending(); ++i)
        tape.tick(m, dt, p);
    check(tape.hits(Cue::Tick) == 3 && tape.hits(Cue::Start) == 1, "3-2-1 go");
    for (int i = 0; i < int(20. / dt) && !m.finished() && m.active(); ++i) {
        p.p = field.world(m.runX(), Match::startLine + 6.2 * (i + 1) * dt);
        tape.tick(m, dt, p);
    }
    check(m.finished() && m.passed == 4 && m.personal == record, "valid run");
    for (int i = 0; i < 5; ++i)
        tape.tick(m, dt, p);
    check(tape.hits(Cue::Split) == 3 && tape.hits(record ? Cue::Best : Cue::Finish) == 1,
          "three splits then finish");
    check(tape.marks.size() == 8, "no extra countdown or finish");
    return tape;
}

void play(bool preview) {
    Match m;
    check(events(m, Phase::Idle).count == 0 && opening(m).cue == Cue::Size, "idle");
    m.mode = Mode::Penalty;
    m.phase = Phase::Settled;
    m.call = Call::Save;
    m.pulse.bounce = .65;
    check(events(m, Phase::Flight).hits[0].cue == Cue::Glove, "synthetic save pulse");
    check(events(m, Phase::Settled).hits[0].cue == Cue::Turf, "equal bounce next tick");
    m.pause();
    check(events(m, Phase::Settled).count == 0, "pause silence");
    m.pulse.kick = m.pulse.wood = m.pulse.net = true;
    m.call = Call::Goal;
    auto fused = events(m, Phase::Windup);
    check(fused.count == 2 && fused.hits[0].cue == Cue::Kick && fused.hits[1].cue == Cue::Net,
          "low FPS sequence");
    m.pulse.kick = false;
    fused = events(m, Phase::Flight);
    check(fused.count == 2 && fused.hits[0].cue == Cue::Post && fused.hits[1].cue == Cue::Net,
          "post then goal");
    m.stop();
    check(events(m, Phase::Settled).count == 0, "stop silence");
    Tape reel;
    for (double dt : {1. / 24., 1. / 60., 1. / 144., .2}) {
        for (auto site : {Site::Fengyun, Site::Main}) {
            Call outcome{};
            const auto goal = shot(site, false, 0., .7, dt, outcome);
            check(outcome == Call::Goal, "score");
            const auto save = shot(site, true, 0., .66, dt, outcome);
            check(outcome == Call::Save, "catch");
            const auto weak = shot(site, false, 0., 0., dt, outcome);
            check(weak.hits(Cue::Turf) > 0 && outcome == Call::Short, "ground");
            Tape post;
            for (double x = 3.31; x < 3.62 && outcome != Call::Post; x += .03)
                post = shot(site, false, x, .69, dt, outcome);
            check(outcome == Call::Post, "post");
            if (site == Site::Main && dt == 1. / 60.) {
                reel.append(weak, .14);
                reel.append(save, 2.21);
                reel.append(post, 4.33);
                reel.append(goal, 6.95);
            }
        }
        const auto dashA = dash(dt, false), dashB = dash(dt, true);
        if (dt == 1. / 60.) {
            // Preserve actual start rhythm. Shorten only the quiet spaces
            // between markers and include an alternate record ending.
            for (const auto& hit : dashA.marks) {
                const auto t = hit.time <= 3.1 ? hit.time : 3.1 + (hit.time - 3.1) / 5.;
                reel.marks.push_back({8.94 + t, hit.event});
            }
            if (!dashB.marks.empty())
                reel.marks.push_back({16.15, dashB.marks.back().event});
        }
    }
    if (preview)
        reel.render();
}
}

int main(int argc, char** argv) {
    const bool preview = argc == 2 && std::string(argv[1]) == "--preview";
    inspect(preview);
    play(preview);
    std::printf("%d checks, %d failures.\n", checks, errors);
    return errors ? 1 : 0;
}
