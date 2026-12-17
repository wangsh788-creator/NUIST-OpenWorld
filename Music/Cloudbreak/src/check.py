"""Check the two mixes and four stems without playing any audio."""

from pathlib import Path
import csv, json, re, subprocess, shutil
from render import HOME, MASTER, energy, lufs, SECTIONS
from instruments import LEN, SR, BPM, BEAT, BARS, db, np, wave
from score import build, FORM
from hashlib import sha256


def wave24(path):
    with wave.open(str(path), "rb") as f:
        assert f.getsampwidth() == 3 and f.getnchannels() == 2
        assert f.getframerate() == SR and f.getnframes() == LEN
        assert f.getcomptype() == "NONE"

        # Expand the packed 24-bit integers into the high end of int32.
        def read(raw):
            b = np.frombuffer(raw, dtype="u1").reshape(-1, 3)
            c = np.empty((len(b), 4), dtype="u1")
            c[:, 0] = 0
            c[:, 1:] = b
            return c.view("<i4").reshape(-1, 2) >> 8

        return read(f.readframes(LEN))


def ffmeter(path):
    ff = shutil.which("ffmpeg")
    if not ff:
        try:
            import imageio_ffmpeg
        except ImportError:
            return None
        ff = imageio_ffmpeg.get_ffmpeg_exe()
    r = subprocess.run(
        [
            ff,
            "-nostdin",
            "-hide_banner",
            "-nostats",
            "-i",
            str(path),
            "-af",
            "ebur128=peak=true:framelog=verbose",
            "-f",
            "null",
            "-",
        ],
        stdout=subprocess.DEVNULL,
        stderr=subprocess.PIPE,
        check=True,
    )
    text = r.stderr.decode("utf8", "replace").split("Summary:")[-1]
    return {
        k: float(re.search(pattern, text)[1])
        for k, pattern in [
            ("LUFS", r"I:\s*([\-0-9.]+)\s*LUFS"),
            ("LRA", r"LRA:\s*([\-0-9.]+)\s*LU"),
            ("dBTP", r"Peak:\s*([\-0-9.]+)\s*dBFS"),
        ]
    }


def audit():
    assert BARS * 4 * BEAT == 90 and LEN == 4_320_000 and BPM == 120
    grid = SR * 2
    report = {
        "sample_rate": SR,
        "samples_per_channel": LEN,
        "tempo": BPM,
        "bars": BARS,
        "events": len(build()),
        "meter": "4/4",
        "tracks": {},
    }
    with (HOME / "review/cues.csv").open("w", encoding="utf8", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(
            ["bar", "start_sec", "sample", "frame_24fps", "frame_30fps", "frame_60fps", "voicing"]
        )
        for j, chord in enumerate(FORM + ["tail"]):
            writer.writerow([j + 1, j * 2, j * grid, j * 48, j * 60, j * 120, chord])
    master = HOME / "mix" / f"{MASTER}-Main.wav"
    underrun = HOME / "mix" / f"{MASTER}-Underscore.wav"
    stems = sorted((HOME / "stems").glob("[0-9][0-9]-*.wav"))
    assert len(stems) == 4
    diff = np.zeros((LEN, 2), dtype="i4")
    for path in [master, underrun] + stems:
        a = wave24(path)
        assert np.max(abs(a)) < 8388607 and (a[-int(0.6 * SR) :] == 0).all()
        assert not np.array_equal(a[:, 0], a[:, 1])
        rec = dict(
            sha256=sha256(path.read_bytes()).hexdigest(),
            peak_dBFS=round(float(db(abs(a).max() / 8388608)), 3),
        )
        report["tracks"][path.name] = rec
        if path == master:
            diff += a
        if path in stems:
            diff -= a
            continue
        y = a.astype("f4") / 8388608.0
        meter = ffmeter(path)
        block = energy(y)
        rec["integrated_LUFS"] = round(float(lufs(block)), 3)
        rec["stereo_corr"] = round(float(np.corrcoef(y.T)[0, 1]), 4)
        assert 0.2 < rec["stereo_corr"] < 0.999
        rec["sections"] = {}
        for x, z in zip(SECTIONS, SECTIONS[1:]):
            rec["sections"][f"{x}-{z}"] = round(float(lufs(block[x * 10 : z * 10 - 3])), 2)
        rec["ffmpeg"] = meter
        if meter:
            assert meter["dBTP"] <= -1.5 and abs(meter["LUFS"] - rec["integrated_LUFS"]) < 0.2
        print(path.name, rec)
    err = int(abs(diff).max())
    assert err <= 4
    report["stem_sum_max_error_pcm24"] = err
    (HOME / "review/checks.json").write_text(json.dumps(report, indent=2) + "\n", encoding="ascii")
    print(f"Checked 6 PCM files. Maximum stem sum error: {err} integer units.")


if __name__ == "__main__":
    audit()
