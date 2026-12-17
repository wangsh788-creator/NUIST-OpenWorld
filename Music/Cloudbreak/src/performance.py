"""Render this score only from its notes. Raw cache is optional and local."""

from dataclasses import astuple
from hashlib import sha256
from time import perf_counter
from acoustics import *
from score import build

ORDER = ("lead", "piano", "guitar", "strings", "air", "bass", "drums")


def dimensions():
    return LEN, 2


def render_part(name, events, clean=False, cache=True):
    notes = [ev for ev in events if ev.voice == name]
    identifier = sha256()
    for path in (Path(__file__), HOME / "src/instruments.py", HOME / "src/acoustics.py"):
        identifier.update(path.read_bytes())
    for ev in notes:
        identifier.update(repr(astuple(ev)).encode())
    digest = identifier.hexdigest()
    path = HOME / "tmp" / (name + ".npy")
    sig = path.with_suffix(".txt")
    start = perf_counter()
    if cache and not clean and path.exists() and sig.exists() and sig.read_text("ascii") == digest:
        x = np.load(path, allow_pickle=False)
        assert x.shape == dimensions()
        return x
    x = np.zeros(dimensions(), dtype="f4")
    for index, ev in enumerate(notes):
        rng = np.random.default_rng([219, 10, ORDER.index(name), index])
        n, v, d = ev.pitch, ev.velocity, ev.duration
        if name in ("lead", "piano"):
            a = piano(n, v, d, rng)
        elif name == "guitar":
            a = guitar(n, v, d, rng, ev.style == "mute", ev.style == "harmonic")
        elif name == "strings":
            a = bow(n, v, d, rng, int(ev.style), ev.previous, ev.join)
        elif name == "bass":
            a = bass(n, v, d, rng, ev.start >= 47.97)
        elif name == "air":
            a = wind(d, rng) * np.float32(v) if ev.style == "wind" else halo(n, v, d, rng)
        elif name == "drums":
            a = drums(ev.style, v, rng)
        else:
            raise ValueError(name)
        add(x, ev.start, a, ev.level, ev.pan)
    x = stage(x, "piano" if name == "lead" else name)
    assert np.isfinite(x).all()
    if cache:
        path.parent.mkdir(exist_ok=True)
        np.save(path, x)
        sig.write_text(digest, encoding="ascii")
    print(
        f"{name:9} {len(notes):3} events   {perf_counter() - start:5.1f} s   peak {db(abs(x).max()):4.1f} dB   rms {db(rms(x)):.1f}",
        flush=True,
    )
    return x


if __name__ == "__main__":
    events = build()
    for channel in ORDER:
        render_part(channel, events)
