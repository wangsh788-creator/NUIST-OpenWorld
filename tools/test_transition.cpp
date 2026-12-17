// Stand-in objects for running the actual sky dispatch + fade function.
#include "CampusSky.h"
#include <memory>
#include <future>
#include <iostream>
using uint8 = uint8_t;
using uint32 = uint32_t;
enum class ESPMode {
    ThreadSafe
};
template <class T, ESPMode Mode> using TSharedPtr = std::shared_ptr<T>;

template <class T, ESPMode Mode, class... Args> auto MakeShared(Args... args) {
    return std::make_shared<T>(args...);
}
enum class EAsyncExecution {
    ThreadPool
};

struct FUpdateTextureRegion2D {
    int x, y, u, v, width, height;
};

enum {
    PF_B8G8R8A8,
    TF_Bilinear,
    TA_Wrap,
    TA_Clamp,
    LOCK_READ_WRITE
};

struct FMemory {
    static void Memcpy(void* a, void* b, size_t n) { std::memcpy(a, b, n); }

    static void Memcpy(void* a, const void* b, size_t n) { std::memcpy(a, b, n); }
};

struct Linear {
    static constexpr int White = 1;
};

using FLinearColor = Linear;
#define TEXT(q) q
int checks = 0;

static void test(bool ok, int line) {
    ++checks;
    if (!ok) {
        std::cerr << "FAIL " << line << "\n";
        std::exit(1);
    }
}

#define okAt(q) test((q), __LINE__)

struct UTexture2D {
    int AddressX = 0, AddressY = 0, Filter = 0;
    bool SRGB = false, NeverStream = false;

    struct Level {
        struct Storage {
            std::vector<uint32_t> pixels;

            void* Lock(int) { return pixels.data(); }

            void Unlock() {}
        } BulkData;
    } Mips[1];

    static UTexture2D* CreateTransient(int w, int h, int) {
        auto* t = new UTexture2D;
        t->Mips[0].BulkData.pixels.resize(w * h);
        return t;
    }

    UTexture2D* GetPlatformData() { return this; }

    void UpdateResource() {}

    template <class F>
    void UpdateTextureRegions(int, int, FUpdateTextureRegion2D* r, int pitch, int bpp, uint8_t* data,
                              F callback) {
        okAt(pitch == r->width * 4 && bpp == 4);
        auto& p = Mips[0].BulkData.pixels;
        okAt(int(p.size()) == r->width * r->height);
        std::memcpy(p.data(), data, p.size() * 4);
        callback(data, r);
    }
};

struct Material {
    double fade = 0;

    void SetTextureParameterValue(const char*, UTexture2D*) {}

    void SetVectorParameterValue(const char*, int) {}

    void SetScalarParameterValue(const char* key, float value) {
        if (std::string(key) == "Dusk") {
            okAt(value >= 0 && value <= 1);
            fade = value;
        }
    }
};

struct FNLScene {
    Material mat;
    Material* SkyMat = &mat;
    std::vector<std::unique_ptr<UTexture2D>> textures;

    UTexture2D* Pin(UTexture2D* t) {
        textures.emplace_back(t);
        return t;
    }
};
struct FNLSkyImage;
using FSkyPtr = std::shared_ptr<FNLSkyImage>;

struct Pending {
    std::future<FSkyPtr> job;

    bool IsValid() const { return job.valid(); }

    bool IsReady() const { return job.wait_for(std::chrono::milliseconds(0)) == std::future_status::ready; }

    void Wait() { job.wait(); }

    FSkyPtr Consume() { return job.get(); }
};

template <class Call> Pending Async(EAsyncExecution, Call f) {
    return {std::async(std::launch::async, f)};
}

struct FNLClimate {
    FSkyPtr Front;
    Pending Work;
    UTexture2D* Textures[2]{};

    struct {
        nl::V clouds;
    } Movement;

    nl::V RequestedPoint{};
    double RequestedClock = -1., RequestedTime = -1., RequestedRain = -1., Transition = 0., Duration = .5,
           PreviousBlend = -1.;
    int Target = 0;
    bool Fast = false, SnapNext = false;
    bool Settled(double) const;
    void Sky(FNLScene&, nl::V, double, double, double, double, int);
};

#include "SkyTransition.inl"

int main() {
    FNLScene scene;
    FNLClimate layer;
    const nl::V p{-2100, 371};
    auto frame = [&](double t, double rain, double clock, double seconds) {
        layer.Sky(scene, p, t, rain, clock, seconds, 1);
        if (layer.Work.IsValid())
            layer.Work.Wait();
    };
    frame(600, 0, 1, 1);
    okAt(!layer.Front);
    frame(600, 0, 1, 1.01);
    okAt(layer.Front && scene.textures.size() == 2 && scene.mat.fade < .0001);
    const auto original = layer.Front;
    for (int j = 1; j <= 180; ++j)
        frame(600, 0, 1, 1.02 + j / 60.);
    okAt(layer.Front == original && !layer.Work.IsValid());
    frame(600, 0, 4, 4.1);
    okAt(layer.Work.IsValid());
    frame(1280, 1, .01, 4.2);
    okAt(layer.Front == original);
    frame(1280, 1, .01, 4.3);
    okAt(layer.Front != original && layer.Front->Frame.minutes == 1280);
    frame(1280, 1, .01, 4.375);
    okAt(std::abs(scene.mat.fade - .5) < .001);
    frame(1280, 1, .01, 4.6);
    okAt(scene.mat.fade == 1.);
    for (int k = 0; k < 480; ++k) {
        double seconds = 5. + k / 60.;
        double rain = nl::clamp(1. - (k - 10) / 88., 0., 1.);
        frame(k < 210 ? 1439.98 : .01, rain, k / 60., seconds);
    }
    okAt(layer.Front->Frame.rain == 0. && layer.Front->Frame.minutes == .01 && scene.textures.size() == 2);
    // Cross a hard seek while a fast blend is still running, the exact
    // case covered by the in-engine weather replay and the initial load.
    for (int n = 0; n < 8; ++n) {
        const double time = 1200. - 60. * n;
        const double rain = n % 2 ? 1. : 0.;
        frame(time, rain, 25., 2537.8);
        frame(time, rain, 25., 2537.83);
        okAt(!layer.Settled(2537.83));
        frame(360, 0., 0., .02);
        frame(360, 0., 0., .04);
        frame(360, 0., 0., .30);
        okAt(layer.Settled(.30));
        okAt(layer.Front->Frame.minutes == 360 && layer.Front->Frame.rain == 0.);
        okAt(scene.textures.size() == 2);
    }
    // A cut from a lit dining hall to the gym and from the paper to the
    // tower must start at night, including when a prior job is still queued.
    for (double time : {1067., 1207., 1049., 1131., 1131.62, 1132.20}) {
        const double seconds = 2. + time / 300.;
        layer.SnapNext = true;
        frame(time, .29, .0, seconds);
        okAt(!layer.SnapNext && !layer.Work.IsValid() && layer.Settled(seconds));
        okAt(layer.Front->Frame.minutes == time && layer.Front->Frame.rain == .29);
        okAt(std::abs(scene.mat.fade - layer.Target) < 1.e-6 && scene.textures.size() == 2);
        frame(time, .29, 1., seconds + .02);
        okAt(layer.Work.IsValid());
    }
    std::cout << checks << " sky scheduling, old job discard, pause and transition checks passed\n";
}
