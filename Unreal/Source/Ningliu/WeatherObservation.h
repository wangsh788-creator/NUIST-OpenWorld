#pragma once
#include "CampusWeather.h"
#include <array>
#include <cmath>
#include <string_view>

namespace nl {

// Each observation is a frozen sample of the same fictional world as the sky.
// A rain gauge shows an extrapolation at that rate, never a past accumulation.
enum class Instrument {
    Wind,
    Temperature,
    Rain
};
enum class ObservationView {
    Route,
    Notes,
    Measure,
    Receipt
};
enum class ObservationAction {
    Ignored,
    Update,
    Save,
    Go,
    Close
};
enum class ObservationFeedback {
    Clear,
    OffSite,
    Unavailable,
    ChooseWind,
    Reverse,
    WrongWind,
    Span,
    High,
    Low,
    Aligned
};

struct ObservationContext {
    Pose player{};
    double minute = 992.0, weather = 0.0, worldTime = 0.0;
    int lessonMask = 0;
    bool onFoot = false;
};

struct ObservationSite {
    const char* key;
    const char* name;
    const char* landmark;
    const char* sketch;
    Pose spot;
    Instrument instrument;
    int duration; // Projected minutes. Only set on rain gauges.
    int lesson;
    const char* lessonName;
    const char* aside;
};

struct WeatherReading {
    int minute = -1;
    int direction = -1; // 0=N ... 7=NW. Source, not destination.
    int speed10 = -1;   // tenths of m/s
    int air10 = -1;     // tenths of a degree C
    int rain100 = -1;   // hundredths of mm/h
    int cloud8 = -1;    // same eighths as the sky lesson

    bool empty() const {
        return minute == -1 && direction == -1 && speed10 == -1 && air10 == -1 && rain100 == -1 && cloud8 == -1;
    }

    bool valid() const {
        return minute >= 0 && minute < 1440 && direction >= 0 && direction < 8 && speed10 >= 1 &&
               speed10 <= 120 && air10 >= 150 && air10 <= 340 && rain100 >= 0 && rain100 <= 3600 &&
               cloud8 >= 0 && cloud8 <= 8;
    }

    int rain10(int duration) const {
        if ((duration != 5 && duration != 10) || rain100 < 0 || rain100 > 3600)
            return 0;
        return (rain100 * duration + 300) / 600;
    }

    bool operator==(const WeatherReading& other) const {
        return minute == other.minute && direction == other.direction && speed10 == other.speed10 &&
               air10 == other.air10 && rain100 == other.rain100 && cloud8 == other.cloud8;
    }

    static WeatherReading freeze(const weather::Sample& source, double minute) {
        if (!(minute >= 0.0 && minute < 1440.0 && std::isfinite(source.windFrom) && source.windSpeed >= 0.35 &&
              source.windSpeed <= 12.0 && source.temperature >= 15.0 && source.temperature <= 34.0 &&
              source.rainRate >= 0.0 && source.rainRate <= 36.0 && source.cloud >= 0.0 && source.cloud <= 1.0))
            return {};
        const int wind = int(std::floor(weather::circle(source.windFrom) * 8.0 / tau + 0.5)) % 8;
        const int rate = int(std::round(source.rainRate * 100.0));
        return {int(minute),
                wind,
                int(std::round(source.windSpeed * 10.0)),
                int(std::round(source.temperature * 10.0)),
                rate == 0 && source.rainRate > 0.0 ? 1 : rate,
                int(std::round(source.cloud * 8.0))};
    }
};

struct WeatherEntry {
    int visits = 0, firstMinute = -1;
    WeatherReading latest, previous;

    bool seen() const { return visits > 0; }
};

class WeatherNotebook {
    using Kind = Instrument;

public:
    static constexpr int count = 6, routeSize = 3, width = 16, limit = 999999;
    static constexpr double radius = 4.0;
    using Row = std::array<int, width>;

    static constexpr bool valid(int i) { return i >= 0 && i < count; }

    static constexpr const ObservationSite& site(int i) { return stations[valid(i) ? i : 0]; }

    static constexpr const char* region(int siteIndex) { return siteIndex < routeSize ? "东苑" : "中苑"; }

    static constexpr const char* direction(int i) { return i >= 0 && i < 8 ? names[i] : "未选择"; }

    static constexpr const char* instrument(int i) {
        return site(i).instrument == Kind::Wind          ? "风向"
               : site(i).instrument == Kind::Temperature ? "气温"
                                                         : "雨量推演";
    }

    static constexpr int find(std::string_view key) {
        for (int i = 0; i < count; ++i)
            if (key == site(i).key)
                return i;
        return -1;
    }

    static bool finite(Pose p) { return std::isfinite(p.p.x) && std::isfinite(p.p.z) && std::isfinite(p.h); }

    static int nearby(Pose p) {
        if (!finite(p))
            return -1;
        for (int i = 0; i < count; ++i) {
            const auto& q = site(i).spot;
            if ((q.p - p.p).size2() <= radius * radius && std::abs(p.h - q.h) <= 0.75)
                return i;
        }
        return -1;
    }

    static bool present(int i, const ObservationContext& c) {
        return valid(i) && c.onFoot && nearby(c.player) == i;
    }

    static WeatherReading sample(int i, const ObservationContext& c) {
        if (!valid(i) || !std::isfinite(c.minute) || !std::isfinite(c.weather) || !std::isfinite(c.worldTime))
            return {};
        return WeatherReading::freeze(weather::sample(site(i).spot.p, c.minute, c.weather, c.worldTime),
                                      c.minute);
    }

    const WeatherEntry& entry(int i) const { return valid(i) ? rows[i] : blank; }

    void reset() { *this = WeatherNotebook{}; }

    int tracked() const { return tracking; }

    bool track(int i) {
        if (i != -1 && !valid(i))
            return false;
        tracking = i;
        return true;
    }

    int completed(int route = -1) const {
        if (route < -1 || route >= count / routeSize)
            return 0;
        int n = 0;
        for (int i = 0; i < count; ++i)
            if ((route < 0 || i / routeSize == route) && rows[i].seen())
                ++n;
        return n;
    }

    int records() const {
        int n = 0;
        for (const auto& e : rows)
            n += e.visits;
        return n;
    }

    const char* title() const {
        if (completed() == count)
            return "两苑观测员";
        if (completed(0) == routeSize)
            return "东苑巡测员";
        if (completed(1) == routeSize)
            return "中苑巡测员";
        return completed() ? "见习观测员" : "新生观测员";
    }

    int next(int i) const {
        if (!valid(i))
            return -1;
        const int first = i / routeSize * routeSize;
        for (int step = 1; step < routeSize; ++step) {
            const int j = first + (i + step) % routeSize;
            if (!rows[j].seen())
                return j;
        }
        return -1;
    }

    // Optional v3 save rows. A tracked unvisited station is allowed. The
    // transient instrument, hints and unsent guesses are deliberately absent.
    // [schema,visits,first,tracked,latest[6],previous[6]]
    template <class Emit> void write(Emit emit) const {
        for (int i = 0; i < count; ++i) {
            const auto& e = rows[i];
            if (!e.seen() && tracking != i)
                continue;
            Row row{1, e.visits, e.firstMinute, int(tracking == i)};
            auto put = [&](int j, const WeatherReading& a) {
                row[j] = a.minute;
                row[j + 1] = a.direction;
                row[j + 2] = a.speed10;
                row[j + 3] = a.air10;
                row[j + 4] = a.rain100;
                row[j + 5] = a.cloud8;
            };
            put(4, e.latest);
            put(10, e.previous);
            emit(site(i).key, row);
        }
    }

    template <class Number> bool restore(std::string_view key, const Number* values, int n) {
        const int i = find(key);
        if (!valid(i) || rows[i].seen() || tracking == i || n != width || !values)
            return false;
        Row r{};
        for (int j = 0; j < width; ++j) {
            const double v = double(values[j]);
            if (!(v >= -1.0 && v <= limit && v == std::floor(v)))
                return false;
            r[j] = int(v);
        }
        if (r[0] != 1 || r[1] < 0 || r[3] < 0 || r[3] > 1 || (r[3] && tracking != -1))
            return false;
        const WeatherEntry e{
            r[1], r[2], {r[4], r[5], r[6], r[7], r[8], r[9]}, {r[10], r[11], r[12], r[13], r[14], r[15]}};
        if (!e.seen()) {
            if (!r[3] || e.firstMinute != -1 || !e.latest.empty() || !e.previous.empty())
                return false;
        } else {
            if (e.firstMinute < 0 || e.firstMinute >= 1440 || !e.latest.valid())
                return false;
            if (e.visits == 1) {
                if (!e.previous.empty() || e.firstMinute != e.latest.minute)
                    return false;
            } else if (!e.previous.valid() || e.previous == e.latest ||
                       (e.visits == 2 && e.firstMinute != e.previous.minute))
                return false;
        }
        rows[i] = e;
        if (r[3])
            tracking = i;
        return true;
    }

private:
    friend class ObservationSession;

    bool record(int i, const WeatherReading& a) {
        if (!valid(i) || !a.valid())
            return false;
        auto& item = rows[i];
        if (item.latest == a)
            return false;
        if (!item.seen())
            item.firstMinute = a.minute;
        item.previous = item.latest;
        item.latest = a;
        if (item.visits < limit)
            ++item.visits;
        if (tracking == i)
            tracking = next(i);
        return true;
    }

    inline static constexpr WeatherEntry blank{};
    inline static constexpr const char* names[] = {"北", "东北", "东", "东南", "南", "西南", "西", "西北"};
    inline static constexpr ObservationSite stations[] = {{"hall_rain_v1",
                                                           "体育馆南广场",
                                                           "正门大台阶下方，靠东一侧。",
                                                           "球场边的第一滴",
                                                           {{-1308.6991, 94.3351}, 0.055, 0.0},
                                                           Kind::Rain,
                                                           5,
                                                           4,
                                                           "逸夫楼 · 回波接力",
                                                           "楼下的筒里有多少水，和屏幕上的回波是两份记录。"},
                                                          {"radar_wind_v1",
                                                           "气象楼南广场",
                                                           "站在楼前，往合影点西南侧走。",
                                                           "飘带替我指路",
                                                           {{-1554.0, 273.0}, 0.055, 0.0},
                                                           Kind::Wind,
                                                           0,
                                                           0,
                                                           "尚贤楼 · 旗尾指向哪儿",
                                                           "认出飘带的尾端，再沿着它反方向找风的来处。"},
                                                          {"wende_air_v1",
                                                           "文德楼东侧",
                                                           "东边台阶下，靠南的空地。",
                                                           "写给窗边的温度",
                                                           {{-1631.9965, 315.4197}, 0.055, 0.0},
                                                           Kind::Temperature,
                                                           0,
                                                           1,
                                                           "明德楼 · 谁晒热了温度计",
                                                           "把探头放进遮阳、通风的百叶箱，等读数稳定。"},
                                                          {"mingde_air_v1",
                                                           "明德楼南侧",
                                                           "从明德楼门口往南走，过路后到空地。",
                                                           "给下一节课留个数",
                                                           {{-1909.5, 239.0}, 0.055, 0.0},
                                                           Kind::Temperature,
                                                           0,
                                                           3,
                                                           "南阶 · 丢掉的一帧",
                                                           "比较两次记录，先把两次的时刻写在读数旁边。"},
                                                          {"library_rain_v1",
                                                           "图书馆东南侧",
                                                           "主入口下台阶，向东走到广场边。",
                                                           "书签上的雨点",
                                                           {{-2359.5913, 421.0109}, 0.055, 0.0},
                                                           Kind::Rain,
                                                           10,
                                                           4,
                                                           "逸夫楼 · 回波接力",
                                                           "同样一场雨，别忘记给每个读数标上各自的时段。"},
                                                          {"oval_wind_v1",
                                                           "中苑主田径场",
                                                           "进到跑道内场，中心点往东北。",
                                                           "跟着跑道追一阵风",
                                                           {{-2500.9730, 626.7596}, 0.126, 0.0},
                                                           Kind::Wind,
                                                           0,
                                                           0,
                                                           "尚贤楼 · 旗尾指向哪儿",
                                                           "同一阵风到了操场和墙边，飘带的样子可能不一样。"}};
    std::array<WeatherEntry, count> rows{};
    int tracking = -1;
};
} // namespace nl
