#include "CampusSky.h"
#include <chrono>
#include <fstream>
#include <iostream>
using namespace nl;
using namespace nl::weather;
using Clock = std::chrono::steady_clock;

double ms(Clock::time_point a) {
    return std::chrono::duration<double, std::milli>(Clock::now() - a).count();
}

int checks = 0;

void test(bool valid, int line) {
    ++checks;
    if (!valid) {
        std::cerr << "FAIL L" << line << '\n';
        std::exit(1);
    }
}

#define checkAt(q) test((q), __LINE__)

void save(const std::vector<uint32_t>& image, int w, int h, const std::string& name) {
    std::ofstream file(".work/weather-tests/" + name + ".bmp", std::ios::binary);
    auto out = [&](int v, int n = 4) {
        file.write(reinterpret_cast<const char*>(&v), n);
    };
    file.write("BM", 2);
    out(54 + w * h * 4);
    out(0);
    out(54);
    out(40);
    out(w);
    out(-h);
    out(1, 2);
    out(32, 2);
    out(0);
    out(w * h * 4);
    out(3780);
    out(3780);
    out(0);
    out(0);
    file.write(reinterpret_cast<const char*>(image.data()), image.size() * 4);
    checkAt(file.good());
}

int main(int argc, char**) {
    const V center{-1750, 370};
    for (int j = 0; j < 1440; ++j)
        for (int k = -1; k <= 11; ++k) {
            const V p = center + V{j * -2., j * .84};
            const double t = j * 1.177, r = k * .1;
            Sample a = sample(p, j, r, t), b = sample(p, j + 1440., r, t);
            checkAt(a.windFrom >= 0 && a.windFrom < tau && a.windSpeed >= .35 && a.windSpeed <= 12.);
            checkAt(std::abs(a.wind().len() - a.windSpeed) < 1.e-7 && a.wind().dot(front(a.windFrom)) < 0);
            checkAt(a.temperature >= 15. && a.temperature <= 34. && a.humidity >= 40. && a.humidity < 100.);
            checkAt(a.pressure > 1000. && a.pressure < 1020. && a.rainRate >= 0 && a.rainRate <= 36.);
            checkAt((a.rainRate == 0.) == (r <= .50));
            checkAt(a.cloud >= 0. && a.cloud <= 1. && a.solar >= 0. && a.solar <= 1.);
            checkAt(std::abs(a.solar - b.solar) < 1.e-8 && std::abs(a.windFrom - b.windFrom) < 1.e-8);
            auto c = sample(p, j + .016, r, t + .016);
            checkAt(std::abs(turn(a.windFrom - c.windFrom)) < .007 &&
                    std::abs(a.windSpeed - c.windSpeed) < .05);
            checkAt(std::abs(a.temperature - c.temperature) < .005 && std::abs(a.rainRate - c.rainRate) < .05);
        }
    auto start = Clock::now();
    Atlas atlas;
    std::cout << "512^2 periodic cloud field " << ms(start) << " ms\n";
    for (int k = 0; k < 257; ++k) {
        double x = unorm(7 * k) - .5, z = unorm(9 * k);
        checkAt(std::abs(atlas.at(x, z) - atlas.at(x - 1, z + 1)) < 1.e-8);
    }
    constexpr int w = 612, h = 226, cols = 2, rows = 4;
    std::vector<uint32_t> sheet((w + 4) * cols * (h + 4) * rows, 0x121a23);
    const double times[] = {365, 540, 830, 830, 1084, 1107, 1365, 955};
    const double levels[] = {.045, .04, .16, .39, .04, .15, .029, 1.};
    double sum = 0;
    for (int k = 0; k < cols * rows; ++k) {
        SkyFrame a(center, {}, times[k], levels[k], 31.);
        start = Clock::now();
        a.paint(atlas);
        const double duration = ms(start);
        sum += duration;
        std::cout << "t=" << a.minutes << " weather=" << a.rain << " coverage=" << a.air.cloud
                  << " cost=" << duration << " ms\n";
        checkAt(a.data.size() == a.width * a.height);
        int seam = 0;
        for (int j = 0; j < a.height / 2; ++j) {
            for (int bit : {0, 8, 16}) {
                auto c = [&](int x) {
                    return int((a.data[j * a.width + x] >> bit) & 255);
                };
                seam += std::abs(c(0) - c(a.width - 1));
            }
        }
        checkAt(seam < a.height / 2 * 3 * 12);
        const double aim = (a.air.solar < .05 && a.air.twilight < .2 ? a.air.moonAzimuth : a.air.sunAzimuth);
        const double elev = (k == 6 ? .73 : k == 2 ? .58 : .35);
        for (int j = 0; j < h; ++j)
            for (int i = 0; i < w; ++i) {
                const double az = aim + (i - w * .55) * .00472, el = elev - (j - h * .5) * .00472;
                const int x = int(fract((az - .45) / tau + .5) * a.width);
                const int y = int(clamp((.5 - el / halfTurn) * a.height, 0., a.height - 1.));
                sheet[(j + k / 2 * (h + 4)) * ((w + 4) * cols) + i + (k % 2) * (w + 4)] =
                    a.data[y * a.width + x];
            }
        if (argc > 1)
            save(a.data, a.width, a.height, "sky" + std::to_string(k));
    }
    save(sheet, (w + 4) * cols, (h + 4) * rows, "preview");
    std::cout << "mean CPU per sky " << sum / (cols * rows) << " ms, " << checks << " checks passed\n";
}
