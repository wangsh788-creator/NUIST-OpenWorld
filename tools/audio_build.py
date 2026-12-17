"""Generate original PCM audio for Ningliu Road 219, entirely offline.

Usage:
  python tools/audio_build.py --missing    # generate missing tracks only
  python tools/audio_build.py --check      # validate all files and example mixes
  python tools/audio_build.py car train    # rebuild only selected stems
  python tools/audio_build.py              # rebuild the entire sound set

The five announcements use the locally installed Simplified Chinese voice.
No output is played through the user's speakers. No network access.
"""

import argparse
import base64
import json
import math
from pathlib import Path
import subprocess
import tempfile
import wave
import zlib

import numpy as np
from scipy import signal
from scipy.ndimage import uniform_filter1d

OUT = Path(__file__).resolve().parents[1] / "Play" / "sound"
SR = 24_000
TAU = 2 * np.pi
VOICE = "Microsoft Huihui Desktop"
LINES = {
    "next": "本次列车开往金牛湖，下一站，信息工程大学。",
    "arrive": "信息工程大学站，到了。请带好随身物品，有序下车。",
    "pass": "下一站，卸甲甸。",
    "xie": "卸甲甸站，到了。",
    "return": "下一站，信息工程大学。",
}
LOOPS = {"train", "campus", "rain", "bike", "car", "bus", "music"}
rng = np.random.default_rng(219)


def samples(seconds):
    return round(SR * seconds)


def time(seconds):
    return np.arange(samples(seconds), dtype=np.float64) / SR


def rms(y):
    return np.sqrt(np.mean(y * y))


def db(x):
    return 20 * np.log10(max(float(x), 1.0e-10))


def unit(x):
    return x / max(rms(x), 1.0e-10)


def gain_db(x):
    return 10.0 ** (x / 20.0)


def edge(t, start, end):
    q = np.clip((t - start) / (end - start), 0.0, 1.0)
    return q * q * (3.0 - 2.0 * q)


def envelope(t, attack, release, hold=0.0):
    return edge(t, 0.0, attack) * np.exp(-np.maximum(t - attack - hold, 0.0) / release)


def pan_window(t, start, stop, fade):
    return edge(t, start, start + fade) * edge(t, stop, stop - fade)


def partial(t, hz, phase=0):
    """Phase is in cycles. Periodic loops use whole numbers of cycles."""
    return np.sin(TAU * (hz * t + phase))


def oscillator(freqs):
    return np.sin(TAU * np.cumsum(freqs) / SR)


def put(mix, seconds, src, gain=1.0):
    """Place an event on a circular timeline so its tail can cross the seam."""
    start = samples(seconds) % len(mix)
    assert len(src) <= len(mix)
    n = min(len(mix) - start, len(src))
    mix[start : start + n] += gain * src[:n]
    if n < len(src):
        mix[: len(src) - n] += gain * src[n:]


def filter_band(x, lo, hi, periodic=False, order=2):
    if not lo or not hi:
        sos = signal.butter(order, lo or hi, fs=SR, btype="highpass" if lo else "lowpass", output="sos")
    else:
        sos = signal.butter(order, [lo, hi], fs=SR, btype="bandpass", output="sos")
    if not periodic:
        return signal.sosfilt(sos, x)
    # Re-run the filter over the end of the same loop for a periodic state.
    n = min(len(x), SR)
    return signal.sosfilt(sos, np.r_[x[-n:], x])[n:]


def band(t, lo, hi):
    return unit(filter_band(rng.standard_normal(len(t)), lo, hi, periodic=True))


def room(x, seconds=0.38, send=0.11, loop=False):
    """Small original synthetic room, with four early and a diffuse late return."""
    impulse_time = time(seconds)
    ir = (
        band(impulse_time, 220.0, 5100.0)
        * np.exp(-impulse_time * 6.0 / seconds)
        * edge(impulse_time, 0.013, 0.032)
    )
    ir *= 0.64 / np.linalg.norm(ir)
    for start, gain in ((0.0094, 0.53), (0.0196, -0.33), (0.0296, 0.317), (0.0449, 0.216)):
        ir[samples(start)] += gain
    wet = signal.fftconvolve(x, ir)
    if loop:
        wet[: len(wet) - len(x)] += wet[len(x) :]
    return x + send * wet[: len(x)]


def master(x, target=-18.0, loop=False):
    """Preserve a little headroom even when a driver changes playback rate."""
    x = np.asarray(x, dtype=float)
    assert np.isfinite(x).all() and rms(x) > 1.0e-7
    x -= x.mean()
    if not loop:
        n = min(samples(0.012), len(x) // 2)
        fade = edge(np.arange(n), 0, n - 1)
        x[:n] *= fade
        x[-n:] *= fade[::-1]
    x *= gain_db(target) / rms(x)
    # Soft knee. Preserve quiet material and transient timing.
    a = np.abs(x)
    return np.sign(x) * (np.minimum(a, 0.58) + 0.30 * np.tanh(np.maximum(a - 0.58, 0.0) / 0.30))


def load(path):
    with wave.open(str(path), "rb") as wav:
        fs = wav.getframerate()
        assert wav.getsampwidth() == 2 and wav.getcomptype() == "NONE"
        y = np.frombuffer(wav.readframes(wav.getnframes()), dtype="<i2") / 32768.0
        return y.reshape(-1, wav.getnchannels()), fs


def check(name, path=None):
    y, fs = load(path if path is not None else OUT / (name + ".wav"))
    assert fs == SR and y.shape[1] == 1 and len(y) > SR // 6
    y = y[:, 0]
    loudness, peak = db(rms(y)), db(np.abs(y).max())
    assert -32 < loudness < -11 and -25 < peak < -0.9, (name, loudness, peak)
    assert abs(y.mean()) < 0.002
    # Catch inter-sample overflows that can arise during pitch changes.
    tp = db(np.abs(signal.resample_poly(y, 4, 1, window=("kaiser", 9.0))).max())
    assert tp < -0.95, (name, tp)
    tag = "event"
    if name in LOOPS:
        seam = abs(y[0] - y[-1]) / rms(np.diff(y))
        curvature = abs((y[1] - y[0]) - (y[0] - y[-1])) / rms(np.diff(y, 2))
        assert seam < 7 and curvature < 7, (name, seam, curvature)
        tag = f"loop join delta/RMS {seam:4.2f}, curvature/RMS {curvature:4.2f}"
    else:
        assert y[0] == 0 and y[-1] == 0
    print(f"{name:>9}.wav  {len(y) / SR:5.2f}s  {loudness:5.1f} dB RMS  {peak:5.1f} dB peak  {tag}")


def save(name, x, target):
    x = master(x, target, loop=name in LOOPS)
    pcm = np.rint(x * 32767).astype("<i2")
    tmp = OUT / (name + ".building")
    with wave.open(str(tmp), "wb") as wav:
        wav.setnchannels(1)
        wav.setsampwidth(2)
        wav.setframerate(SR)
        wav.writeframes(pcm.tobytes())
    check(name, tmp)
    tmp.replace(OUT / (name + ".wav"))


def bell(freq, length=0.77, decay=0.165):
    t = time(length)
    y = np.zeros_like(t)
    for ratio, vol, rel in (
        (1.0, 1.0, 1.0),
        (2.0015, 0.17, 0.47),
        (2.976, 0.083, 0.28),
        (4.135, 0.016, 0.25),
    ):
        y += vol * partial(t, freq * ratio) * envelope(t, 0.007, rel * decay)
    return y * edge(t, length, length - 0.047)


def speech(name):
    # Force the local desktop SAPI engine. No SSML, Web Speech or cloud voices.
    with tempfile.TemporaryDirectory(dir=OUT) as folder:
        raw = Path(folder) / "utterance.wav"
        spec = {"message": LINES[name], "voice": VOICE, "path": str(raw)}
        args = base64.b64encode(json.dumps(spec, ensure_ascii=False).encode()).decode("ascii")
        commands = r"""
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Speech
$spec = [System.Text.Encoding]::UTF8.GetString([System.Convert]::FromBase64String('__ARGS__')) | ConvertFrom-Json
$voice = New-Object -TypeName System.Speech.Synthesis.SpeechSynthesizer
try {
  $voice.SelectVoice($spec.voice)
  if ($voice.Voice.Name -ne $spec.voice) { throw 'The requested local voice is unavailable' }
  $voice.Rate = 0
  $voice.Volume = 94
  $voice.SetOutputToWaveFile($spec.path)
  $voice.Speak($spec.message)
  $voice.SetOutputToNull()
} finally {
  $voice.Dispose()
}
""".replace("__ARGS__", args)
        subprocess.run(
            ["powershell.exe", "-NoProfile", "-NonInteractive", "-Command", commands],
            check=True,
            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
        )
        y, rate = load(raw)
    y = y.mean(1)
    if rate != SR:
        divisor = math.gcd(rate, SR)
        y = signal.resample_poly(y, SR // divisor, rate // divisor)
    # Cut the variable lead and release time generated by Windows Speech.
    active = np.flatnonzero(np.abs(y) > 0.008 * np.max(np.abs(y)))
    y = y[max(0, active[0] - samples(0.035)) : active[-1] + samples(0.085)]
    y = filter_band(y, 148.0, 7170.0, order=3)
    y += 0.21 * filter_band(y, 1240.0, 3740.0)
    power = np.maximum(uniform_filter1d(y * y, size=samples(0.064)), 1.0e-10)
    y *= np.power(power + 0.11 * rms(y) ** 2, -0.24)
    y = np.tanh(0.322 * unit(y))
    lead = 0.681 if name in ("next", "return", "pass") else 0.038
    mix = np.zeros(samples(lead + 0.245) + len(y))
    put(mix, lead, y)
    if lead > 0.2:
        put(mix, 0.034, bell(659.255), 0.328)
        put(mix, 0.216, bell(987.767), 0.267)
    return room(mix, 0.21, 0.14)


def cycle(t, hz, phase=0.0):
    """Periodic sine, with phase modulation in cycles. No crossfade needed."""
    period = len(t) / SR
    return partial(t, round(hz * period) / period, phase)


def constant_variation(t, rate):
    """Slow smooth periodic variation with no LFO reset."""
    period = len(t) / SR
    reps = max(1, round(rate * period))
    pts = rng.uniform(-1.0, 1.0, reps)
    s = t * reps / period
    i = s.astype(np.int64)
    return pts[i % reps] + (pts[(i + 1) % reps] - pts[i % reps]) * edge(s - i, 0.0, 1.0)


def transient(length, lo, hi, decay, attack=0.002):
    t = time(length)
    return band(t, lo, hi) * envelope(t, attack, decay) * edge(t, length, length - 0.014)


def thump(root, length=0.25, weight=0.08):
    """Contact impulse with decaying, pitch-dropping modal resonances."""
    t = time(length)
    return (
        (oscillator(root * (1.0 + 0.55 * np.exp(-t / 0.012))) + 0.38 * partial(t, root * 1.83))
        * envelope(t, 0.0023, weight)
        * edge(t, length, length - 0.026)
    )


def door_shuttle(closing=False):
    onset = 0.84 if closing else 0.25
    t = time(onset + 1.61)
    mix = np.zeros_like(t)
    if not closing:
        put(mix, 0.01, bell(698.456), 0.44)
        put(mix, 0.147, bell(932.328), 0.37)
    else:
        for start in (0.012, 0.239, 0.466, 0.693):
            pulse = time(0.172)
            note = (
                (partial(pulse, 962.0) + 0.128 * partial(pulse, 1924.0))
                * edge(pulse, 0.002, 0.012)
                * edge(pulse, 0.14, 0.117)
            )
            put(mix, start, note, 0.24)
    put(mix, onset - 0.067, thump(153.0), 0.55)
    put(mix, onset - 0.086, transient(0.51, 1230, 6240, 0.105, 0.021), 0.21)
    s = t - onset
    glide = edge(s, 0.0, 0.236) * edge(s, 1.204, 0.948)
    wheel = oscillator((68.0 + 94.0 * glide + 2.7 * partial(t, 7.3)) * 3.8)
    mix += glide * (0.067 * wheel + 0.10 * band(t, 404.0, 1520.0) + 0.155 * band(t, 73.0, 490.0))
    mix += 0.054 * band(t, 1460.0, 5400.0) * glide * (0.82 + 0.18 * partial(t, 28.0))
    put(mix, onset + 1.16, thump(94.0, weight=0.049), 0.71 if closing else 0.44)
    put(mix, onset + 1.177, transient(0.19, 402.0, 3310.0, 0.022), 0.33)
    put(mix, onset + 1.235, thump(177.0, weight=0.032), 0.49)
    if closing:
        put(mix, onset + 1.284, transient(0.187, 1630.0, 5832.0, 0.021), 0.29)
    return room(mix, 0.27, 0.195)


def train():
    t = time(16.0)
    speed = constant_variation(t, 0.51)
    rumble = 0.51 * band(t, 39.0, 108.0) + 0.435 * band(t, 111.0, 258.0) + 0.255 * band(t, 245.0, 523.0)
    mix = rumble * (1.0 + 0.13 * speed)
    mix += (
        0.24 * band(t, 530.0, 1140.0)
        + 0.124 * band(t, 1170.0, 3240.0)
        + 0.065 * band(t, 3100.0, 6900.0)
    )
    mix += 0.17 * band(t, 179.0, 186.0) + 0.16 * band(t, 64.0, 70.0)
    for signal_hz, strength in [
        (83.5, 0.185),
        (167.0, 0.19),
        (339.0, 0.083),
        (517.0, 0.056),
        (835.0, 0.059),
    ]:
        phase = 0.18 * cycle(t, 0.43) + 0.04 * constant_variation(t, 11.0)
        mix += strength * cycle(t, signal_hz, phase) * (1.0 + 0.26 * constant_variation(t, 1.7))
    for distance in [0.0, 2.98, 5.11, 8.96, 13.24, 15.32]:
        gain = rng.uniform(0.49, 0.95)
        for k in [0.0, 0.146, 0.855, 1.001]:
            stamp = distance + k
            g = gain * rng.uniform(0.61, 1.0)
            put(mix, stamp, thump(rng.uniform(61.0, 76.0), 0.368, 0.097), g * 1.31)
            put(mix, stamp, transient(0.283, 109.0, 834.0, 0.056, 0.009), g * 0.574)
            put(mix, stamp + 0.01, transient(0.179, 891.0, 3980.0, 0.027, 0.004), g * 0.226)
    for stamp in [4.45, 12.68]:
        # Two short sections of higher wheel noise.
        curve = time(1.48)
        motor = oscillator(1320.0 + 22.0 * partial(curve, 0.72) + 3.0 * band(curve, 0.6, 8.0))
        squeal = (
            0.028 * motor + 0.051 * band(curve, 1240.0, 1552.0) + 0.115 * band(curve, 280.0, 2298.0)
        )
        put(mix, stamp, squeal * pan_window(curve, 0.0, 1.46, 0.481), 1.0)
    return room(mix, 0.198, 0.217, loop=True)


def vehicle(name):
    """Reference pitch at light throttle. The game shifts this by wheel speed."""
    t = time(6.0)
    body = 0.17 * band(t, 55.0, 145.0) + 0.12 * band(t, 146.0, 373.0)
    tyres = 0.062 * band(t, 381.0, 1490.0) + 0.027 * band(t, 1300.0, 3850.0)
    low = constant_variation(t, 0.83)
    wobble = 0.021 * cycle(t, 2.2) + 0.016 * constant_variation(t, 7.7) + 0.005 * cycle(t, 9.8)
    if name == "car":
        # Four-stroke inline four. Vary each cylinder slightly over two turns.
        root = 18.0  # 2160 RPM
        mix = body + tyres
        orders = (
            (2, 0.125),
            (3, 0.071),
            (4, 0.612),
            (5, 0.073),
            (6, 0.114),
            (7, 0.036),
            (8, 0.242),
            (10, 0.046),
            (12, 0.143),
            (14, 0.041),
            (16, 0.092),
            (20, 0.063),
            (24, 0.053),
            (28, 0.036),
            (32, 0.031),
            (40, 0.024),
            (48, 0.011),
        )
        for h, strength in orders:
            mix += strength * cycle(t, root * h, rng.random() + h * wobble / 4.0)
        pulses = ((1.0 + cycle(t, root * 4.0, wobble)) * 0.5) ** 3
        mix += pulses * (0.296 * band(t, 154.0, 458.0) + 0.12 * band(t, 461.0, 1789.0))
        mix += 0.041 * cycle(t, 1332.0, 0.053 * low)
        mix = np.tanh(mix * 1.09)
    else:
        bike = name == "bike"
        mix = (body * 0.37 + tyres * 0.88) if bike else body * 1.22 + tyres * 0.80
        root = 48.0 if bike else 41.0
        orders = (
            (
                (1, 0.034),
                (2, 0.049),
                (4, 0.062),
                (6, 0.038),
                (8, 0.025),
                (12, 0.021),
                (16, 0.011),
                (24, 0.008),
                (48, 0.004),
            )
            if bike
            else (
                (1, 0.056),
                (2, 0.122),
                (3, 0.088),
                (4, 0.107),
                (6, 0.064),
                (9, 0.049),
                (12, 0.049),
                (16, 0.053),
                (18, 0.038),
                (24, 0.031),
                (32, 0.018),
                (48, 0.006),
            )
        )
        for h, strength in orders:
            mix += strength * cycle(t, root * h, rng.random() + h * wobble / 5.0)
        if bike:
            mix += 0.061 * band(t, 761.0, 3570.0) * (0.76 + 0.14 * cycle(t, 2.8))
            mix += 0.015 * cycle(t, 1160.0, cycle(t, 55.0) * 0.034)
        else:
            mix += 0.105 * band(t, 256.0, 622.0) + 0.057 * band(t, 490.0, 1383.0)
            mix += 0.063 * band(t, 81.0, 96.0) * (1.0 + 0.27 * cycle(t, 1.42))
    return mix * (1.0 + low * 0.068)


def ignition():
    t = time(1.74)
    rpm = (5.0 + 2.0 * partial(t, 3.1)) * (1.0 - edge(t, 0.348, 0.488)) + edge(t, 0.338, 0.641) * (
        46.0 - 18.0 * edge(t, 0.641, 1.47)
    )
    mix = np.zeros_like(t)
    put(mix, 0.01, thump(119.0), 0.41)
    put(mix, 0.035, transient(0.192, 641.0, 4231.0, 0.044), 0.19)
    starter = oscillator(rpm * 55.0) * 0.059 + band(t, 54.0, 310.0) * 0.183
    mix += starter * pan_window(t, 0.079, 0.519, 0.066)
    for h, v in [
        (1.0, 0.109),
        (2.0, 0.53),
        (3.0, 0.096),
        (4.0, 0.24),
        (6.0, 0.1),
        (8.0, 0.05),
        (10.0, 0.026),
    ]:
        mix += oscillator(h * rpm) * v * edge(t, 0.315, 0.52)
    mix += (0.135 * band(t, 70.0, 302.0) + 0.064 * band(t, 330.0, 1561.0)) * edge(t, 0.303, 0.521)
    return np.tanh(mix) * edge(t, 1.718, 1.213)


def car_latch():
    mix = time(0.614) * 0.0
    put(mix, 0.014, transient(0.181, 663.0, 4350.0, 0.052), 0.23)
    put(mix, 0.045, thump(211.0, 0.23, 0.038), 0.43)
    put(mix, 0.179, transient(0.342, 53.0, 282.0, 0.083), 0.42)
    put(mix, 0.209, thump(77.0, 0.373, 0.093), 1.04)
    put(mix, 0.222, transient(0.222, 488.0, 2650.0, 0.038), 0.36)
    put(mix, 0.246, thump(147.0, 0.266, 0.057), 0.47)
    return room(mix, 0.188, 0.104)


def horn():
    t = time(0.618)
    mix = np.zeros_like(t)
    for hz, amp in [(410.0, 1.0), (512.0, 0.8)]:
        phase = 0.051 * partial(t, 8.0) + 0.13 * edge(t, 0.0, 0.029) - 0.21 * edge(t, 0.28, 0.374)
        for h in range(1, 10):
            mix += amp * partial(t, hz * h, phase * h + 0.234 * h) / (h**1.05)
    mix = np.tanh(0.87 * mix) * pan_window(t, 0.014, 0.374, 0.042)
    return room(mix, 0.31, 0.193)


def call_bird(glide, length, pitch):
    """Breathy pitch sweep with independent micro-vibrato for each syllable."""
    t = time(length)
    knots = np.linspace(0.0, length, len(glide))
    f = pitch * np.interp(t, knots, glide)
    f += 21.0 * partial(t, rng.uniform(9.0, 16.0)) + 9.0 * band(t, 14.0, 65.0)
    phase = np.cumsum(f) / SR
    chirp = np.sin(TAU * phase) + 0.145 * np.sin(2 * TAU * phase) + 0.038 * band(t, 1900.0, 5640.0)
    return (
        chirp
        * pan_window(t, 0.0, length, min(0.024, length * 0.32))
        * (0.875 + 0.125 * partial(t, 28.0))
    )


def campus():
    t = time(28.0)
    distant = (
        0.21 * band(t, 70.0, 163.0) + 0.096 * band(t, 139.0, 465.0) + 0.078 * band(t, 497.0, 1130.0)
    )
    leaves = (
        0.091 * band(t, 470.0, 1530.0)
        + 0.053 * band(t, 1420.0, 4150.0)
        + 0.021 * band(t, 3480.0, 7260.0)
    )
    gusts = 1.0 + 0.44 * constant_variation(t, 0.35) + 0.18 * constant_variation(t, 1.76)
    high = 1.0 + 0.16 * constant_variation(t, 3.72) + 0.14 * constant_variation(t, 6.78)
    mix = distant * (1.0 + 0.14 * constant_variation(t, 0.338)) + leaves * gusts * high
    # Low distant motor with Doppler, below the birds and broad leaf wash.
    pass_t = time(8.76)
    p = (pass_t - 4.42) / 1.77
    freq = 116.0 * (1.0 - 0.052 * p / np.sqrt(1.0 + p * p))
    pass_by = (
        0.108 * oscillator(freq) + 0.055 * oscillator(2.0 * freq) + 0.071 * band(pass_t, 139.0, 853.0)
    )
    put(mix, 9.25, pass_by / (1.0 + p * p) * pan_window(pass_t, 0.0, 8.76, 0.79))
    phrases = [
        (
            (0.0, 0.19, (1860.0, 2030.0, 2940.0, 2800.0, 2110.0)),
            (0.244, 0.102, (2360.0, 2690.0, 2280.0, 2260.0)),
            (0.415, 0.17, (1670.0, 2200.0, 3030.0, 2590.0, 2260.0)),
        ),
        (
            (0.0, 0.174, (3100.0, 2860.0, 2260.0, 2100.0)),
            (0.238, 0.112, (2720.0, 3390.0, 3540.0, 2970.0)),
            (0.415, 0.188, (2620.0, 2890.0, 2830.0, 2050.0)),
        ),
        (
            (0.0, 0.18, (2230.0, 2430.0, 2150.0, 1720.0)),
            (0.272, 0.14, (2270.0, 2650.0, 2530.0, 2180.0)),
            (0.475, 0.179, (1990.0, 2220.0, 2030.0, 1440.0)),
            (0.728, 0.089, (1880.0, 2150.0, 2050.0, 1670.0)),
        ),
        (
            (0.0, 0.081, (3610.0, 3980.0, 3130.0)),
            (0.138, 0.103, (3150.0, 4100.0, 3790.0)),
            (0.269, 0.079, (3060.0, 3930.0, 3370.0)),
        ),
    ]
    for start, phrase, pitch, gain in [
        (0.85, 2, 0.91, 0.206),
        (2.09, 2, 0.935, 0.137),
        (4.82, 1, 0.82, 0.119),
        (7.55, 0, 1.045, 0.164),
        (8.53, 3, 0.87, 0.079),
        (10.11, 0, 1.022, 0.139),
        (14.18, 3, 0.84, 0.101),
        (17.46, 1, 0.87, 0.129),
        (18.81, 2, 1.02, 0.238),
        (20.06, 2, 1.028, 0.159),
        (22.37, 3, 0.85, 0.108),
        (26.37, 0, 1.064, 0.169),
    ]:
        for onset, duration, glide in phrases[phrase]:
            y = call_bird(glide, duration, pitch * rng.uniform(0.956, 1.045))
            put(mix, start + onset, y, gain * rng.uniform(0.8, 1.05))
            put(mix, start + onset + 0.079, y, 0.124 * gain)
    # Barely audible flutter in a nearby canopy.
    for onset in (3.6, 12.5, 24.25):
        for j in range(13):
            put(
                mix,
                onset + rng.uniform(0.0, 0.87),
                transient(0.21, 1240.0, 5260.0, 0.041, 0.008),
                rng.uniform(0.012, 0.052),
            )
    return room(mix, 0.485, 0.061, loop=True)


def rain():
    t = time(18.0)
    gust = constant_variation(t, 0.314)
    wash = (
        0.145 * band(t, 69.0, 258.0) + 0.235 * band(t, 320.0, 1220.0) + 0.226 * band(t, 1200.0, 3820.0)
    )
    fine = 0.192 * band(t, 3290.0, 7540.0) + 0.068 * band(t, 7310.0, 9620.0)
    mix = wash * (1.0 + 0.146 * gust) + fine * (1.0 + 0.14 * gust + 0.082 * constant_variation(t, 2.87))
    # Non-uniform shot noise through a bank of impact resonators: leaves, roofs, asphalt.
    for low, high, rate, gain in [
        (330.0, 1630.0, 1020.0, 0.067),
        (1300.0, 2680.0, 2170.0, 0.093),
        (2010.0, 3870.0, 1340.0, 0.105),
        (3520.0, 7560.0, 1818.0, 0.099),
        (205.0, 680.0, 610.0, 0.062),
    ]:
        impulses = np.zeros_like(t)
        indices = rng.integers(0, len(t), round(rate * 18.0))
        impulses[indices] = rng.normal(size=len(indices))
        mix += gain * unit(filter_band(impulses, low, high, periodic=True))
    for i in range(280):
        stamp = rng.uniform(0.0, 18.0)
        low = rng.uniform(220.0, 1830.0)
        y = transient(0.138, low, low * 2.61, rng.uniform(0.006, 0.024), rng.uniform(0.001, 0.003))
        put(mix, stamp, y, rng.uniform(0.148, 0.51))
    dript = time(0.139)
    for i in range(41):
        f = rng.uniform(538.0, 1590.0) * (1.0 + 0.385 * edge(dript, 0.0, 0.024))
        droplet = oscillator(f) * envelope(dript, 0.0023, 0.014) * edge(dript, 0.139, 0.08)
        put(mix, rng.uniform(0.0, 18.0), droplet, rng.uniform(0.188, 0.68))
    return mix


def footstep(floor="road"):
    """One step with separated heel, grit, and ball-of-foot transients."""
    soft = floor == "grass"
    mix = np.zeros(samples(0.352))
    put(mix, 0.011, transient(0.205, 62.0, 227.0, 0.044, 0.009), 0.43 if not soft else 0.211)
    put(mix, 0.014, thump(rng.uniform(81.0, 105.0), 0.136, 0.036), 0.41 if not soft else 0.22)
    put(mix, 0.022, transient(0.133, 424.0, 1990.0, 0.018, 0.003), 0.196)
    put(mix, 0.061, transient(0.214, 75.0, 345.0, 0.052, 0.009), 0.403)
    put(mix, 0.091, transient(0.167, 738.0, 2864.0, 0.022, 0.003), 0.114)
    put(mix, 0.016, transient(0.263, 1500.0, 5760.0, 0.093, 0.022), 0.069 if not soft else 0.134)
    put(mix, 0.116, transient(0.171, 359.0, 1100.0, 0.036, 0.009), 0.091)
    for i in range(27 if soft else 13):
        s = rng.uniform(0.012, 0.193)
        put(mix, s, transient(0.059, 1540.0, 5630.0, 0.011, 0.0018), rng.uniform(0.023, 0.089))
    return room(mix, 0.151, 0.068 if soft else 0.162)


def splash():
    t = time(0.817)
    mix = np.zeros_like(t)
    put(mix, 0.019, thump(61.0, 0.321, 0.055), 0.582)
    put(mix, 0.021, transient(0.387, 79.0, 459.0, 0.079, 0.019), 0.557)
    put(mix, 0.022, transient(0.558, 326.0, 2150.0, 0.151, 0.05), 0.314)
    put(mix, 0.041, transient(0.711, 1360.0, 5540.0, 0.188, 0.053), 0.29)
    for i in range(84):
        drop = time(0.126)
        freq = rng.uniform(301.0, 2440.0)
        f = freq * (1.0 + rng.uniform(0.1, 0.93) * edge(drop, 0.0, 0.031))
        bubble = oscillator(f) * envelope(drop, 0.0017, rng.uniform(0.009, 0.021))
        start = 0.08 + 0.55 * rng.random() ** 1.76
        put(mix, start, bubble * edge(drop, 0.12, 0.094), rng.uniform(0.083, 0.42) * (1.0 - start))
    return room(mix, 0.336, 0.094)


def message():
    mix = np.zeros(samples(0.813))
    put(mix, 0.015, bell(830.609, 0.611, 0.098), 0.76)
    put(mix, 0.126, bell(1244.508, 0.639, 0.113), 0.65)
    return room(mix, 0.226, 0.125)


def shutter():
    mix = np.zeros(samples(0.364))
    for when, hz, vol in [
        (0.017, 470.0, 0.348),
        (0.035, 824.0, 0.131),
        (0.087, 290.0, 0.434),
        (0.111, 340.0, 0.289),
        (0.147, 467.0, 0.135),
    ]:
        put(mix, when, transient(0.13, 560.0, 6450.0, 0.0094, 0.001), vol)
        put(mix, when + 0.001, thump(hz, 0.103, 0.016), vol * 0.762)
    put(mix, 0.028, transient(0.169, 1100.0, 4630.0, 0.044, 0.006), 0.154)
    return room(mix, 0.143, 0.097)


def clock_bell():
    # A single large bronze chime. Keep the tail uncut even for hourly repetitions.
    t = time(6.25)
    mix = np.zeros_like(t)
    for mult, strength, tau in [
        (0.497, 0.329, 1.64),
        (1.0, 0.708, 1.46),
        (1.204, 0.342, 0.99),
        (1.504, 0.196, 0.79),
        (2.015, 0.743, 0.981),
        (2.677, 0.327, 0.621),
        (3.010, 0.167, 0.767),
        (3.653, 0.239, 0.497),
        (4.39, 0.119, 0.32),
        (5.48, 0.087, 0.294),
        (6.098, 0.068, 0.138),
        (8.771, 0.041, 0.101),
    ]:
        f = 293.665 * mult
        mod = 0.77 + 0.23 * partial(t, rng.uniform(0.81, 2.3), rng.random())
        mix += strength * partial(t, f, rng.random()) * envelope(t, 0.007, tau) * mod
    put(mix, 0.006, transient(0.263, 540.0, 4620.0, 0.032, 0.002), 0.136)
    return room(mix, 1.88, 0.54) * edge(t, 6.22, 5.75)


def midi(key):
    return 440.0 * 2.0 ** ((key - 69) / 12.0)


def felt(key, hold, upper=False):
    """Damped electric piano with a short tine attack and two detuned strings."""
    hz = midi(key)
    t = time(hold + 1.31)
    life = 0.88 * (440.0 / hz) ** 0.259
    stretch = 0.000073 * (hz / 440.0) ** 0.6
    detune = rng.uniform(0.00083, 0.00154)
    dry = np.zeros_like(t)
    harmonics = [1.0, 0.325, 0.264, 0.132, 0.081, 0.061, 0.024, 0.011]
    if upper:
        harmonics = [1.0, 0.156, 0.105, 0.074, 0.048, 0.025, 0.019]
    for i, amp in enumerate(harmonics, 1):
        freq = hz * i * np.sqrt(1.0 + stretch * i * i)
        if freq > 9300.0:
            break
        tone = partial(t, freq) + 0.48 * partial(t, freq * (1.0 + detune), 0.037)
        dry += tone * amp * envelope(t, 0.008, life / (i**0.84))
    dry += 0.042 * band(t, 540.0, 4060.0) * envelope(t, 0.003, 0.014)
    if upper:
        dry += 0.077 * partial(t, hz * 2.986) * envelope(t, 0.007, 0.044)
    return (
        dry
        * (0.817 if hz > 600.0 else 1.0)
        * envelope(t, 0.006, 0.221, hold)
        * edge(t, t[-1], t[-1] - 0.176)
    )


def muted(key, hold):
    """Short nylon pluck with string inharmonicity and a quiet pick noise."""
    hz = midi(key)
    t = time(hold + 0.187)
    tone = np.zeros_like(t)
    for i in range(1, 16):
        freq = hz * i * (1.0 + 0.000041 * i * i)
        if freq > 9100.0:
            break
        inv = i**1.31
        v = math.sin(math.pi * 0.294 * i) / inv
        phase = 0.002 * i * (1.0 - np.exp(-t / 0.011))
        tone += v * partial(t, freq, phase) * envelope(t, 0.003, 0.449 / (i**0.75))
    tone += 0.064 * band(t, 830.0, 4360.0) * envelope(t, 0.0015, 0.009)
    return tone * envelope(t, 0.002, 0.041, hold) * edge(t, t[-1], t[-1] - 0.034)


def low_note(key, duration):
    hz = midi(key)
    t = time(duration + 0.263)
    note = oscillator(hz * (1.0 + 0.026 * np.exp(-t / 0.021)))
    note += 0.36 * partial(t, hz * 2.0) * np.exp(-t * 2.3) + 0.139 * partial(t, hz * 3.0) * np.exp(
        -t * 4.9
    )
    return (
        np.tanh(note)
        * envelope(t, 0.017, 0.886)
        * envelope(t, 0.011, 0.051, duration)
        * edge(t, t[-1], t[-1] - 0.064)
    )


def bowed(key, duration):
    hz = midi(key)
    t = time(duration + 1.321)
    out = np.zeros_like(t)
    vib = 0.018 * partial(t, rng.uniform(3.3, 4.2))
    for j, detune in enumerate([-0.0023, -0.0008, 0.0012, 0.0026]):
        base = hz * (1.0 + detune)
        phase = rng.random() + vib + 0.023 * partial(t, rng.uniform(0.67, 1.19))
        for i, amp in enumerate([1.0, 0.272, 0.106, 0.057], 1):
            out += amp * partial(t, base * i, phase * i)
    return out * 0.242 * edge(t, 0.017, 0.991) * edge(t, duration + 1.301, duration - 0.311)


def percussion(track, beat, bar, energy):
    """Sparse brushed rim, felt kick, and syncopated seed shaker."""
    if energy <= 0.0:
        return
    start = 4 * beat * bar
    for p, v in [(0.0, 0.181), (2.5, 0.126)]:
        tk = time(0.442)
        kick = oscillator(51.0 + 79.0 * np.exp(-tk / 0.032)) * envelope(tk, 0.006, 0.104)
        put(track, start + p * beat, kick * edge(tk, 0.442, 0.376), energy * v)
    for p, v in [(1.01, 0.045), (3.014, 0.052)]:
        i = time(0.261)
        rim = 0.52 * band(i, 1080.0, 5430.0) * envelope(i, 0.004, 0.045)
        rim += partial(i, 719.0) * envelope(i, 0.002, 0.027) + 0.42 * partial(i, 1763.0) * envelope(
            i, 0.002, 0.016
        )
        put(track, start + p * beat, rim * edge(i, 0.261, 0.201), v * energy)
    for j in range(8):
        p = j * 0.5 + (j % 2) * 0.027
        shake = transient(0.151, 3670.0, 7650.0, 0.026, 0.008)
        put(
            track,
            start + p * beat + rng.uniform(-0.008, 0.008),
            shake,
            (0.011 if j % 2 == 0 else 0.022) * rng.uniform(0.851, 1.07) * energy,
        )


def music():
    """Original 24-bar instrumental 'Sixteen Thirty-Two', 80 bpm, 4/4."""
    beat = 0.75
    # Bass and four upper voices, written for the moving S8 opening.
    progression = [
        (38, 54, 57, 61, 64),
        (37, 52, 57, 61, 66),
        (35, 50, 54, 57, 61),
        (40, 52, 57, 59, 64),
        (31, 50, 54, 59, 62),
        (30, 50, 57, 62, 64),
        (40, 52, 55, 59, 66),
        (33, 52, 55, 59, 62),
        (31, 54, 57, 59, 62),
        (30, 50, 57, 61, 64),
        (40, 50, 55, 59, 64),
        (33, 52, 57, 61, 64),
        (35, 54, 57, 61, 62),
        (33, 52, 57, 59, 64),
        (31, 50, 55, 59, 64),
        (33, 52, 55, 57, 62),
        (30, 50, 57, 61, 64),
        (31, 54, 57, 59, 62),
        (35, 50, 54, 57, 61),
        (33, 52, 57, 59, 64),
        (40, 50, 55, 59, 66),
        (31, 50, 54, 59, 62),
        (30, 50, 57, 62, 64),
        (33, 52, 55, 59, 62),
    ]
    # Each tuple holds offset in beats, pitch and held beats. Phrases breathe
    # through the bar lines, with a two-bar answer on the upper register.
    melody = [
        [(0.0, 69, 1.0), (1.53, 73, 0.42), (2.0, 76, 0.83), (3.27, 74, 0.47)],
        [(0.53, 69, 1.1), (2.0, 66, 1.48)],
        [(0.0, 62, 0.78), (1.0, 66, 0.42), (1.52, 71, 1.44), (3.26, 73, 0.46)],
        [(0.0, 69, 1.65), (2.51, 64, 0.92)],
        [(0.04, 66, 0.72), (1.01, 67, 0.42), (1.53, 69, 0.78), (2.77, 71, 1.36)],
        [(0.54, 69, 1.31), (2.52, 66, 0.59), (3.25, 64, 0.47)],
        [(0.0, 62, 0.78), (1.0, 64, 0.82), (2.0, 66, 1.4)],
        [(0.02, 64, 2.0), (3.0, 69, 0.44), (3.52, 71, 0.37)],
        [(0.0, 74, 0.93), (1.52, 78, 1.38), (3.04, 76, 0.71)],
        [(0.0, 73, 0.95), (1.22, 74, 0.73), (2.55, 69, 1.41)],
        [(0.24, 67, 0.62), (1.0, 71, 0.92), (2.52, 74, 0.77), (3.49, 76, 0.36)],
        [(0.0, 73, 1.52), (2.0, 69, 0.76), (3.28, 66, 0.48)],
        [(0.0, 71, 0.8), (1.0, 73, 0.44), (1.53, 74, 1.31), (3.21, 78, 0.69)],
        [(0.0, 76, 1.56), (2.0, 73, 0.42), (2.57, 69, 1.02)],
        [(0.19, 71, 0.65), (1.0, 69, 0.4), (1.51, 67, 1.21), (3.0, 66, 0.76)],
        [(0.0, 64, 1.86), (2.51, 62, 0.54), (3.21, 64, 0.49)],
        [(0.01, 66, 1.0), (1.55, 69, 0.57), (2.51, 74, 0.81), (3.49, 73, 0.31)],
        [(0.0, 71, 1.7), (2.18, 69, 0.56), (3.0, 66, 0.71)],
        [(0.0, 62, 0.91), (1.51, 66, 0.49), (2.0, 71, 1.0), (3.51, 73, 0.33)],
        [(0.0, 69, 1.73), (2.51, 64, 1.0)],
        [(0.03, 67, 1.0), (1.51, 71, 0.6), (2.53, 74, 1.2)],
        [(0.02, 69, 1.1), (1.53, 66, 0.81), (3.22, 64, 0.48)],
        [(0.0, 62, 1.52), (2.24, 66, 0.51), (3.05, 64, 0.72)],
        [(0.0, 62, 1.69), (2.04, 64, 1.46)],
    ]
    assert len(melody) == len(progression)
    count = samples(len(progression) * 4 * beat)
    lead, accomp, pad, pluck, drums = (np.zeros(count) for _ in range(5))
    for bar, (bass, *notes) in enumerate(progression):
        start = bar * 4.0 * beat
        energy = 0.0 if bar < 4 or bar >= 22 else 0.62 if bar < 8 or bar >= 20 else 1.0
        for i, (offset, note, hold) in enumerate(melody[bar]):
            speed = rng.uniform(0.91, 1.02) * (0.79 if hold < 0.65 else 1.0)
            stamp = start + offset * beat + rng.uniform(-0.008, 0.007)
            put(lead, stamp, felt(note, hold * beat, True), speed * 0.24)
        put(accomp, start + 0.018, low_note(bass, 1.961), 0.341)
        if energy > 0.5:
            put(accomp, start + 2.52 * beat, low_note(bass + 12, 0.69), 0.182)
        for j, n in enumerate(notes):
            put(accomp, start + j * 0.021, felt(n, 2.15), 0.076 if j < 2 else 0.062)
            if j > 0:
                put(pad, start - 0.321, bowed(n, 2.82), 0.104 if energy else 0.065)
        if bar in [3, 7, 11, 15, 19, 23]:
            order = [(1.0, 0), (1.52, 1), (2.0, 2), (2.54, 3), (3.21, 1), (3.56, 0)]
        else:
            order = [(0.51, 1), (1.0, 2), (1.53, 3), (2.02, 2), (2.53, 1), (3.03, 2), (3.53, 0)]
        for pos, j in order:
            put(
                pluck,
                start + pos * beat + rng.uniform(-0.009, 0.009),
                muted(notes[j], 0.317),
                (0.112 if energy > 0.5 else 0.076) * rng.uniform(0.83, 1.04),
            )
        percussion(drums, beat, bar, energy)
    # A filtered dotted-eighth delay and a diffuse tail both wrap around the
    # musical phrase. This keeps the loop continuous at the first downbeat.
    lead += 0.15 * np.roll(filter_band(lead, 380.0, 2940.0, periodic=True), samples(beat * 0.75))
    keyboard = room(lead + accomp + pluck, 1.92, 0.398, loop=True)
    backing = room(pad, 2.32, 0.537, loop=True)
    mix = keyboard + backing + drums
    mix = filter_band(mix, 35.0, 9390.0, periodic=True)
    return np.tanh(1.12 * mix)


def action_fx(name):
    """Short mono Foley events synthesized for the campus and sports hall."""
    if name == "swing":
        t = time(0.254)
        return (
            band(t, 270, 690) * pan_window(t, 0.0, 0.171, 0.074)
            + 0.42 * band(t, 830, 2450) * pan_window(t, 0.035, 0.23, 0.093)
            + 0.16 * band(t, 3600, 5700) * pan_window(t, 0.046, 0.164, 0.05)
        )
    if name in ("touch", "guard"):
        soft = name == "guard"
        t = time(0.31)
        y = thump(181.0 if soft else 108.0, 0.31, 0.041)
        y += transient(0.31, 137 if soft else 70, 822, 0.036) * 0.47
        y += transient(0.31, 680, 5270, 0.021, 0.0007) * (0.42 if soft else 0.20)
        put(y, 0.031, transient(0.14, 816, 1580, 0.015), 0.14 if soft else 0.046)
        return room(y, 0.18, 0.067)
    if name == "stamp":
        y = time(0.46) * 0.0
        for at, f, vol in (
            (0.0, 491.0, 0.21),
            (0.083, 140.0, 1.0),
            (0.111, 315.0, 0.55),
            (0.208, 698.0, 0.14),
        ):
            put(y, at, thump(f, 0.176, 0.036) + 0.67 * transient(0.176, 700, 5900, 0.012), vol)
        return room(y, 0.247, 0.061)
    if name == "bounce":
        t = time(0.42)
        y = 0.73 * thump(95.0, 0.42, 0.055) + 0.48 * thump(157.0, 0.42, 0.066)
        y += (0.25 * partial(t, 536.0) + 0.22 * partial(t, 313.0)) * envelope(t, 0.0021, 0.046)
        y += transient(0.42, 350.0, 1120.0, 0.023, 0.00068) * 0.44
        y += transient(0.42, 1870.0, 4860.0, 0.012) * 0.26
        return room(y, 0.35, 0.24)
    t = time(0.528)
    y = band(t, 760.0, 1360.0) * pan_window(t, 0.009, 0.218, 0.077) * 0.42
    for i in range(45):
        put(
            y,
            0.033 + 0.304 * rng.beta(1.8, 3.51),
            transient(0.139, 1500.0, 6850.0, rng.uniform(0.007, 0.021)),
            rng.uniform(0.14, 0.33),
        )
    return room(y, 0.32, 0.135)


def impact_fx(kind):
    """Contact sounds, synthesized with separate normal and tangent components."""
    if kind == "scuff":
        t = time(0.56)
        rough = band(t, 180.0, 750.0) * 0.62 + band(t, 870.0, 4260.0) * 0.44
        tremolo = np.maximum(0.08, 0.7 + 0.22 * partial(t, 32.0) + 0.22 * band(t, 18.0, 62.0))
        return rough * tremolo * envelope(t, 0.012, 0.083, 0.066) * edge(t, 0.51, 0.42)
    length = 0.74
    t = time(length)
    if kind == "timber":
        modes = [(145.0, 0.056, 1.0), (327.0, 0.035, 0.68), (719.0, 0.019, 0.26), (1221.0, 0.015, 0.1)]
        y = 0.26 * transient(length, 244.0, 4270.0, 0.025, 0.0008)
        for at in rng.uniform(0.082, 0.499, 24):
            put(
                y,
                at,
                transient(0.14, 1600.0, 7390.0, rng.uniform(0.006, 0.022)),
                rng.uniform(0.033, 0.101),
            )
    elif kind == "panel":
        modes = [
            (87.0, 0.11, 0.63),
            (234.0, 0.098, 0.63),
            (367.0, 0.094, 0.28),
            (636.0, 0.168, 0.16),
            (1365.0, 0.107, 0.14),
        ]
        y = 0.37 * transient(length, 680.0, 3260.0, 0.021, 0.0008)
        for at, pitch, vol in [
            (0.018, 493.0, 0.36),
            (0.053, 655.0, 0.18),
            (0.091, 519.0, 0.24),
            (0.173, 318.0, 0.131),
        ]:
            put(y, at, thump(pitch, 0.183, 0.028) + 0.47 * transient(0.183, 1220.0, 7240.0, 0.021), vol)
    else:
        modes = [(72.0, 0.093, 1.0), (126.0, 0.071, 0.54), (187.0, 0.042, 0.41), (261.0, 0.021, 0.35)]
        y = 0.48 * transient(length, 125.0, 1990.0, 0.031, 0.00083)
        y += 0.32 * transient(length, 2640.0, 7810.0, 0.014, 0.0011)
        for at in rng.uniform(0.017, 0.28, 13):
            put(y, at, transient(0.105, 400, 4200, 0.009), rng.uniform(0.055, 0.143))
    for freq, decay, level in modes:
        y += level * oscillator(freq * (1.0 + 0.31 * np.exp(-t / 0.008))) * envelope(t, 0.0016, decay)
    return room(y, 0.22, 0.083) * edge(t, length, length - 0.064)


EFFECTS = {
    **{
        key: (lambda key=key: impact_fx(key), -23.0 if key == "scuff" else -21.5)
        for key in ["scuff", "timber", "panel", "masonry"]
    },
    **{
        key: (lambda key=key: action_fx(key), -21.0 if key != "swing" else -24.0)
        for key in ["swing", "touch", "guard", "stamp", "bounce", "swish"]
    },
    "music": (music, -20.0),
    "campus": (campus, -24.0),
    "rain": (rain, -24.0),
    "step": (footstep, -21.0),
    "step_alt": (footstep, -21.0),
    "grass": (lambda: footstep("grass"), -21.5),
    "message": (message, -23.0),
    "shutter": (shutter, -21.5),
    "bell": (clock_bell, -23.0),
    "splash": (splash, -21.0),
    "train": (train, -21.0),
    "door": (door_shuttle, -19.0),
    "close": (lambda: door_shuttle(True), -19.0),
    "car": (lambda: vehicle("car"), -21.0),
    "bike": (lambda: vehicle("bike"), -23.0),
    "bus": (lambda: vehicle("bus"), -21.0),
    "start": (ignition, -20.0),
    "latch": (car_latch, -20.0),
    "horn": (horn, -20.0),
}


def verify_mixes():
    """Reference gains for three offline composite scenes, without writing or playing them."""
    bank = {f.stem: load(f)[0][:, 0] for f in (OUT / (name + ".wav") for name in [*LINES, *EFFECTS])}

    def mix_check(name, duration, layers):
        mix = np.zeros(samples(duration))
        for track, onset, volume in layers:
            y = bank[track]
            if track in LOOPS:
                start = samples(onset)
                mix[start:] += np.resize(y, len(mix) - start) * volume
            else:
                assert onset * SR + len(y) <= len(mix)
                put(mix, onset, y, volume)
        tp = db(np.max(np.abs(signal.resample_poly(mix, 4, 1, window=("kaiser", 9.0)))))
        assert tp < -1.0, (name, tp)
        print(f"{name:>12}  {db(rms(mix)):.2f} dB RMS  {tp:.2f} dB TP (4x)")

    mix_check(
        "train mix",
        26.0,
        [
            ("next", 0.2, 0.79),
            ("arrive", 8.0, 0.79),
            ("door", 9.5, 0.46),
            ("close", 21.0, 0.5),
            ("train", 0.0, 0.55),
            ("music", 0.0, 0.18),
        ],
    )
    mix_check(
        "campus mix",
        13.0,
        [
            ("campus", 0.0, 0.66),
            ("music", 0.0, 0.26),
            ("bell", 1.0, 0.42),
            ("step", 2.0, 0.59),
            ("step_alt", 2.39, 0.59),
            ("grass", 3.013, 0.54),
            ("message", 6.39, 0.58),
            ("shutter", 7.33, 0.45),
        ],
    )
    mix_check(
        "car mix",
        12.0,
        [
            ("latch", 0.13, 0.62),
            ("start", 0.5, 0.58),
            ("car", 1.31, 0.67),
            ("rain", 0.0, 0.41),
            ("horn", 6.95, 0.44),
            ("music", 0.0, 0.31),
            ("splash", 7.1, 0.57),
        ],
    )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("tracks", nargs="*", help="File stems to process. With none given rebuild all.")
    method = parser.add_mutually_exclusive_group()
    method.add_argument("--check", action="store_true", help="Only inspect existing audio files.")
    method.add_argument("--missing", action="store_true", help="Retain existing audio files.")
    options = parser.parse_args()
    names = options.tracks or [*LINES, *EFFECTS]
    OUT.mkdir(exist_ok=True, parents=True)
    global rng
    for name in names:
        if name not in LINES and name not in EFFECTS:
            parser.error("Unknown stem " + name)
        if options.check or (options.missing and (OUT / (name + ".wav")).is_file()):
            check(name)
            continue
        rng = np.random.default_rng(zlib.crc32(name.encode("ascii"), 219))
        if name in LINES:
            save(name, speech(name), -16.0)
        else:
            fn, target = EFFECTS[name]
            save(name, fn(), target)
    if options.check and not options.tracks:
        verify_mixes()
    print(
        "PCM 24 kHz mono, 16-bit, {:.2f} MiB".format(
            sum((OUT / (s + ".wav")).stat().st_size for s in names) / 1048576
        )
    )


if __name__ == "__main__":
    main()
