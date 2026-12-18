#include "KitView.h"
#include "NingliuMode.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"

namespace {
using Sample = nl::breakaudio::PCM;
constexpr int Rate = nl::breakaudio::Rate;

Sample BodySound(int track) {
    // Band-limited noise, a short pitch fall and a second, quieter reflection.
    const bool motor = track >= 7, boom = track == 6, rocket = track == 3 || track == 5, heavy = track == 4;
    const double duration = motor ? 1.0 : boom ? 1.38 : heavy ? .85 : rocket ? .63 : .382;
    Sample pcm(int(Rate * duration));
    double low = 0, high = 0;
    uint32 seed = 0x23059a4;
    for (int i = 0; i < int(pcm.size()); ++i) {
        seed = 1664525 * seed + 1013904223;
        const double t = double(i) / Rate, a = nl::tau * t;
        const double n = double(seed >> 8) / 8388608.0 - 1;
        low += .034 * (n - low);
        high += .46 * (n - high);
        double wave = 0;
        if (motor) {
            const bool air = track == 7;
            const double pulse = std::pow(.5 + .5 * std::cos(a * (air ? 17 : 23)), 4);
            wave = air ? (.31 * std::sin(a * 68) + low * 2.04) * (.24 + .66 * pulse) + .039 * std::sin(a * 618)
                       : .24 * std::sin(a * 49 + .18 * std::sin(29 * a)) + .12 * std::sin(a * 98) +
                             (high + low) * pulse * .43;
        } else {
            const double decay = boom ? 4.6 : heavy ? 8.1 : rocket ? 10.6 : 19;
            const double tone = boom ? 42 : heavy ? 62 : rocket ? 94 : track == 2 ? 114 : 152;
            const double time = t * decay;
            wave = (.61 * std::sin(a * (tone + 132 * std::exp(-time * 4))) + low * 2.7) * std::exp(-time);
            wave += ((n - high) * .41 + high * .94) * std::exp(-time * (rocket ? 1.5 : 3.9));
            if (t > .098)
                wave += .44 * high * std::exp(-(t - .098) * decay * .85);
            wave *= nl::clamp(t * 2200, 0, 1) * nl::clamp((duration - t) * 60, 0, 1);
        }
        pcm[i] = int16(std::tanh(wave) * 27600);
    }
    return pcm;
}

const Sample& Clip(int id) {
    static const std::array<Sample, 9> sounds{{{},
                                               BodySound(1),
                                               BodySound(2),
                                               BodySound(3),
                                               BodySound(4),
                                               BodySound(5),
                                               BodySound(6),
                                               BodySound(7),
                                               BodySound(8)}};
    return sounds[id];
}
}

void FNLKitView::Silence() {
    for (auto* entry : {&ShotsPlaying[0], &ShotsPlaying[1], &Echoes[0], &Echoes[1], &Engine}) {
        if (auto* c = entry->Get())
            c->Stop();
        entry->Reset();
    }
    Motor = nl::Gear::Empty;
}

void FNLKitView::Sound(ANingliuMode& mode) {
    auto& scene = mode.Scene;
    const auto& kit = mode.Kit;
    const double volume = mode.SoundVolume;
    const bool play =
        mode.bSandbox && mode.Page == ENLPage::Play && !scene.bSilent && scene.Host && volume > .001;
    if (!play) {
        if (Engine.IsValid() || ShotsPlaying[0].IsValid() || Echoes[0].IsValid())
            Silence();
    } else {
        if (kit.fired > Shots && kit.active())
            scene.Transient(Clip(int(kit.gear)), volume * (kit.mounted() ? .78 : .64), ShotsPlaying, .42f);
        if (kit.booms > Booms)
            scene.Transient(Clip(6), volume * .83, Echoes, .72f);
        if (kit.strikes > Hits)
            scene.Sound(TEXT("stamp"), volume * .55, 1.52);
        if (kit.fills > Loads)
            scene.Sound(TEXT("latch"), volume * .46, 1.24);
        if (Motor != kit.gear && Engine.IsValid()) {
            Engine->Stop();
            Engine.Reset();
        }
        Motor = kit.gear;
        if (kit.mounted()) {
            const auto& pcm = Clip(kit.heli() ? 7 : 8);
            auto queue = [&](USoundWaveProcedural* w) {
                w->QueueAudio(reinterpret_cast<const uint8*>(pcm.data()), int32(pcm.size() * sizeof(int16)));
            };
            if (!Engine.IsValid()) {
                auto* w = NewObject<USoundWaveProcedural>();
                w->NumChannels = 1;
                w->SetSampleRate(Rate);
                w->Duration = INDEFINITELY_LOOPING_DURATION;
                w->bLooping = false;
                queue(w);
                Engine = UGameplayStatics::SpawnSound2D(scene.Host, w, float(volume * .32));
            }
            if (auto* engine = Engine.Get()) {
                if (auto* wave = Cast<USoundWaveProcedural>(engine->Sound))
                    if (wave->GetAvailableAudioByteCount() < Rate)
                        queue(wave);
                const double load = nl::clamp(kit.rig.velocity.len() / (kit.heli() ? 42 : 19), 0, 1);
                engine->SetPitchMultiplier(float(kit.heli() ? .93 + .16 * load : .81 + .65 * load));
                engine->SetVolumeMultiplier(float(volume * (.32 + load * .19)));
            }
        }
    }
    Shots = kit.fired;
    Booms = kit.booms;
    Hits = kit.strikes;
    Loads = kit.fills;
}
