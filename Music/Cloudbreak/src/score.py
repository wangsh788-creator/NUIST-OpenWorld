"""云隙初见 · First Light Through the Clouds. Original instrumental score.

The small pickup E–F# rises to A, then climbs another fifth to E and
folds back to D. In the coda it sounds over IV instead of the tonic.
Bar numbers start at 1. Within a bar, beat 0 is the downbeat.
"""

from dataclasses import dataclass
from random import Random
from instruments import BEAT, BARS


@dataclass
class Event:
    voice: str
    start: float
    duration: float
    pitch: int
    velocity: float
    level: float
    pan: float
    style: str = ""
    previous: int | None = None
    join: bool = False


def pitch(note):
    if type(note) is int:
        return note
    chromatic = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}
    accidental = {"#": 1, "b": -1, "": 0}[note[1:-1]]
    return chromatic[note[0]] + accidental + 12 * (1 + int(note[-1]))


# Bass, left hand, playable six-string voicing (low to high), string section.
CHORD = {
    "D": ("D2", "D2 A2 D3 F#3 A3 E4", "D3 A3 D4 F#4", "A4 F#4 E4 D3"),
    "D9": ("D2", "D2 A2 E3 F#3 A3 D4", "D3 A3 D4 E4", "A4 E4 F#3 D3"),
    "GD": ("D2", "D2 G2 D3 G3 B3 E4", "D3 G3 B3 E4", "B4 G4 D4 D3"),
    "AC": ("C#2", "C#2 A2 E3 A3 B3 C#4", "C#3 E3 A3 C#4 E4", "A4 E4 C#4 C#3"),
    "B": ("B1", "B1 F#2 B2 D3 A3 C#4", "B2 F#3 A3 D4 F#4", "A4 F#4 D4 B2"),
    "F": ("F#1", "F#2 C#3 F#3 A3 C#4 E4", "F#2 C#3 E3 A3 C#4 E4", "A4 E4 C#4 F#3"),
    "FA": ("A1", "A1 E2 C#3 F#3 A3 E4", "A2 C#3 F#3 A3 E4", "A4 E4 C#4 A2"),
    "G": ("G1", "G2 D3 G3 A3 B3 F#4", "G2 D3 G3 B3 F#4", "B4 F#4 D4 G2"),
    "DF": ("F#1", "F#2 A2 D3 F#3 A3 E4", "F#2 D3 A3 D4 E4", "A4 F#4 D4 A2"),
    "E": ("E1", "E2 B2 D3 G3 B3 F#4", "E2 B2 D3 G3 B3 F#4", "B4 G4 D4 E3"),
    "A": ("A1", "A2 E3 A3 B3 C#4 E4", "A2 E3 A3 C#4 E4", "B4 E4 C#4 A2"),
    "As": ("A1", "A2 E3 G3 A3 D4 E4", "A2 E3 G3 D4 E4", "A4 E4 D4 A2"),
    "A6": ("A1", "A2 E3 F#3 A3 C#4 E4", "A2 E3 A3 B3 E4", "A4 F#4 C#4 A2"),
    "AG": ("A1", "A2 E3 G3 B3 D4 E4", "A2 E3 G3 B3 E4", "B4 G4 D4 A2"),
    "Bb": ("Bb1", "Bb1 F2 D3 G3 Bb3 E4", "Bb2 D3 G3 Bb3 E4", "G4 E4 D4 Bb2"),
    "end": ("D2", "D2 A2 D3 F#3 B3 E4", "D3 A3 D4 E4", "A4 F#4 E4 D3"),
}
FORM = (
    "D9 GD B As   D AC B FA G DF E As   B A6 G DF E F G As   "
    "B A6 G Bb   D AC B FA G DF E As   B G DF As   G DF E As   D9 AC AG end"
).split()
assert len(FORM) == BARS - 1


def chord(bar, part):
    item = CHORD[FORM[bar - 1]][part]
    return [pitch(n) for n in item.split()]


# Beat, pitch, sounding length in beats, dynamic. The score is played in a
# fixed pulse for the picture edit, with independent touch and timing.
MELODY = {
    1: "0 F#4 .98 55   .79 A4 1.31 48    2.53 E5 1.21 58",
    2: "0 D5 1.37 59    1.54 B4 .62 41    2.31 A4 1.28 49",
    3: ".10 F#4 .98 48  1.06 E4 .49 38   1.59 F#4 1.54 51",
    4: ".03 E4 1.70 44  3.02 E4 .42 39   3.53 F#4 .38 53",
    5: "0 A4 1.32 73    1.51 E5 .48 65   2.03 D5 1.57 74",
    6: ".02 C#5 .91 65  1.04 B4 .42 51   1.54 A4 1.51 59   3.51 E4 .39 45",
    7: "0 F#4 .79 63    1.00 A4 .45 51   1.53 B4 1.31 66   3.01 D5 .47 52  3.54 B4 .35 49",
    8: "0 A4 1.91 59    2.53 F#4 .37 41  3.14 E4 .56 48",
    9: ".01 G4 .74 65   .79 B4 .63 55    1.51 D5 .92 68    2.55 A4 1.32 53",
    10: "0 F#4 1.31 58   1.51 A4 .46 51   2.05 C#5 .39 57   2.57 D5 .86 69",
    11: ".01 B4 .72 64   .79 A4 .59 54    1.55 G4 .82 56    2.61 E4 .96 52",
    12: "0 F#4 .78 55    1.03 E4 1.55 48",
    13: ".09 D5 1.27 64  1.45 F#5 .77 74  2.36 E5 .49 55    3.04 D5 .87 60",
    14: "0 C#5 1.68 52   2.16 E5 1.18 63",
    15: ".06 B4 .91 54   1.01 A4 .44 46   1.58 G4 1.52 52",
    16: ".04 F#4 1.66 56 2.45 A4 .44 51   3.02 D5 .83 61",
    17: "0 E5 .82 71     1.01 D5 .43 64   1.57 B4 1.06 62   2.83 A4 .32 44  3.22 G4 .59 48",
    18: ".01 A4 1.31 61  1.54 F#4 .69 56  2.53 E4 1.09 48",
    19: "0 G4 1.06 55    1.54 B4 .44 52   2.04 A4 1.39 54",
    20: ".06 E4 1.5 39",
    21: ".18 D4 1.52 48  2.49 A4 1.14 52",
    22: ".06 C#4 1.27 39 1.58 E4 .74 46   2.73 F#4 .97 42",
    23: ".03 B3 .94 43   1.01 D4 1.33 44  2.58 A4 1.05 58",
    24: "0 Bb3 .66 41    .72 D4 .84 46    1.56 G4 .75 53   3.04 E4 .39 55    3.54 F#4 .42 64",
    25: "0 A4 .91 77     1.03 A4 .43 56   1.55 E5 .44 69   2.02 D5 1.40 79",
    26: ".03 C#5 .84 71  .97 B4 .39 59    1.55 A4 .96 65   3.53 E4 .37 49",
    27: "0 F#4 .82 67    1.04 A4 .38 54   1.55 B4 1.23 73  3 D5 .47 68       3.51 E5 .41 60",
    28: ".03 F#5 .84 75  1.03 E5 .45 69   1.55 C#5 1.34 62",
    29: "0 B4 .74 64     .8 D5 .57 66     1.56 G5 .43 71   2.05 F#5 .84 68   3.04 D5 .68 65",
    30: ".04 A4 1.07 68  1.51 F#4 .45 53  2.01 A4 .38 61   2.54 D5 1.1 72",
    31: "0 B4 .71 66     .8 A4 .52 56     1.57 G4 .82 63   2.57 B4 .59 69    3.51 E5 .36 64",
    32: "0 D5 1.31 67    1.56 C#5 .58 66  2.52 A4 .69 55   3.54 C#5 .37 58",
    33: ".01 D5 .97 77   1.05 E5 .44 62   1.54 F#5 1.34 79 3.04 A5 .68 68",
    34: "0 G5 .74 72     .8 F#5 .64 67    1.56 E5 .9 68    2.57 D5 1.27 68",
    35: ".03 A4 1.16 72  1.52 D5 .45 65   2.02 E5 .44 63   2.57 F#5 1.23 73",
    36: "0 E5 1.47 78    1.57 C#5 .88 62",
    37: ".16 F#4 .77 47  .98 A4 1.28 45   2.68 E5 1.04 57",
    38: ".04 D5 1.39 54  1.56 B4 .63 44   2.45 A4 1.17 46",
    39: ".13 G4 1.14 49  1.4 F#4 .48 38   2.05 E4 1.49 45",
    40: "0 D4 .93 40     1.06 C#4 1.48 43 3.05 E4 .36 34   3.52 F#4 .34 44",
    41: "0 A4 1.24 61    1.52 E5 .41 59   2.05 D5 1.63 65",
    42: "0 C#5 .86 58    1.04 B4 .37 42   1.59 A4 1.64 52",
    43: ".02 G4 .75 47   .8 B4 .69 45     1.58 E5 .86 56   2.56 C#5 .95 49",
    44: ".06 D5 2.74 57",
}


def build():
    rng = Random(2190317)
    events = []

    def put(
        voice, bar, at, note, length, v, gain, pan=0, style="", error=0.009, previous=None, join=False
    ):
        # Acoustic musicians articulate a few milliseconds apart.
        start = (4 * (bar - 1) + at) * BEAT + rng.uniform(-error, error)
        key = pitch(note) if not isinstance(note, int) else note
        events.append(
            Event(
                voice,
                max(0.024, start),
                length * BEAT,
                key,
                v * rng.uniform(0.969, 1.03),
                gain,
                pan,
                style,
                previous,
                join,
            )
        )

    for i, line in MELODY.items():
        chunks = line.split()
        assert len(chunks) % 4 == 0
        for k in range(0, len(chunks), 4):
            a, n, d, v = chunks[k : k + 4]
            key = pitch(n)
            put(
                "lead",
                i,
                float(a) + 0.018,
                key,
                float(d) + 0.129,
                float(v) / 100,
                0.553 if key < 76 else 0.487,
                0.042 + (key - 65) * 0.009,
                error=0.011,
            )

    for i in range(1, 45):
        notes = chord(i, 1)
        # Right pedal is lifted on chord changes. Keep bass and upper fifths
        # separated by register even when the acoustic accompaniment is busy.
        base = 0.54
        if i in (20, 24, 36, 40, 43):
            base = 0.41
        if i in (21, 22, 23):
            base = 0.39
        if 25 <= i <= 35:
            base = 0.65

        def key(at, j, length, v=1.0, gain=0.43):
            if isinstance(j, int):
                n = notes[j]
            else:
                n = pitch(j)
            put(
                "piano",
                i,
                at,
                n,
                min(length, max(0.24, 4.14 - at)),
                base * v,
                gain,
                -0.165 + (n - 47) * 0.008,
                error=0.014,
            )

        if i == 44:
            for k, j in enumerate([0, 1, 2, 3, 4, 5, "A4"]):
                key(0.043 * k, j, 3.78, 0.88 if k < 3 else 0.72, 0.43)
        elif i in (4, 12, 20, 32, 36, 40):
            for k in range(3):
                key(0.047 * k, k, 2.03, 1 - 0.123 * k)
            key(2.18, "C#4", 1.29, 0.92)
            if i not in (20, 36):
                key(2.23, "E3", 1.41, 0.78)
        elif i == 24:
            for k, j in enumerate([0, 2, 3]):
                key(0.069 * k, j, 1.94, 1.0 - 0.07 * k)
            key(2.01, "A2", 1.79, 1.18)
            key(2.078, "C#4", 1.38, 0.94)
        elif i in (1, 2, 3, 21, 22, 23, 37, 38, 39, 41, 42, 43):
            key(0.015, 0, 3.86)
            key(0.15 if i in (1, 37) else 0.55, 1, 2.73, 0.79)
            key(0.59 if i in (1, 37) else 1.12, 2, 2.42, 0.77)
            key(1.63, 3, 1.59, 0.73)
            if i not in (21, 22):
                key(2.49, 4, 1.4, 0.63)
                key(3.11, 2, 0.78, 0.62)
        elif 25 <= i <= 35:
            for j in (2, 3, 4):
                key((j - 2) * 0.029, j, 1.058, 0.9, 0.34)
                key(2.54 + (j - 2) * 0.021, j, 0.47, 0.78, 0.34)
            if i % 2:
                key(3.49, 5, 0.44, 0.68)
        else:
            key(0.01, 0, 3.23, 0.94)
            key(0.79 if i % 2 else 0.57, 1, 1.71, 0.69)
            key(1.52, 2, 1.63, 0.655)
            key(1.58, 3, 1.51, 0.721)
            if i % 2 or i in (8, 14, 16):
                key(2.56, 4, 0.91, 0.63)
            if i in (6, 7, 10, 14, 15, 18):
                key(3.08, 1, 0.65, 0.53)

    # Open string harmonics answer short piano phrases.
    for bar, items in {
        2: [(3.32, "D5")],
        4: [(1.73, "A4")],
        8: [(1.76, "C#5")],
        12: [(2.63, "A4"), (3.29, "E5")],
        14: [(3.42, "A4")],
        16: [(1.67, "A4")],
        20: [(0.63, "A4"), (1.74, "E5")],
        22: [(3.6, "C#5")],
        23: [(3.23, "B4")],
        28: [(3.07, "A4")],
        36: [(2.16, "E5")],
        38: [(3.38, "D5")],
        41: [(3.6, "A4")],
        44: [(0.79, "A5")],
    }.items():
        for at, n in items:
            put("guitar", bar, at, n, 1.89, 0.48, 0.269, -0.47, "harmonic", 0.016)
    for i in range(5, 44):
        if i in (20, 21, 22, 23, 24, 37, 38, 39):
            continue
        strings = chord(i, 2)

        def pluck(at, j, d, v, style="", s=0.242):
            put(
                "guitar",
                i,
                at,
                strings[j],
                min(d, 4.075 - at),
                v,
                s,
                -0.369 + 0.055 * (j % 3),
                style,
                error=0.008,
            )

        if i < 20 or i >= 40:
            patterns = [
                [
                    (0, 0, 1.74, 0.64),
                    (0.55, 1, 1.39, 0.5),
                    (1.07, -2, 1.12, 0.61),
                    (1.55, -1, 1.32, 0.54),
                    (2.06, 1, 0.81, 0.5),
                    (2.58, -3, 0.68, 0.51),
                    (3.57, -2, 0.38, 0.4),
                ],
                [
                    (0, 0, 1.62, 0.61),
                    (0.75, -3, 1.46, 0.53),
                    (1.52, -1, 1.34, 0.68),
                    (2, 1, 1.04, 0.48),
                    (2.52, -2, 1.04, 0.43),
                    (3.05, -1, 0.74, 0.49),
                ],
                [
                    (0, 0, 1.65, 0.65),
                    (0.56, 1, 0.73, 0.47),
                    (1, -2, 1.27, 0.54),
                    (1.58, -3, 0.75, 0.49),
                    (2.53, -1, 1.38, 0.58),
                    (3.03, -2, 0.77, 0.47),
                    (3.54, 1, 0.38, 0.37),
                ],
            ]
            for at, k, d, v in patterns[(i - 5) % 3]:
                if i in (12, 40) and at > 1.7:
                    continue
                pluck(at, k, d, v)
            if i in (8, 13, 17, 19):
                for j in (-2, -1):
                    pluck(3.28 - 0.011 * j, j, 0.109, 0.39, "mute")
        else:
            # Adjacent strings retain the timing of each pick stroke.
            pattern = [
                (0, [0, 1, -2], 0.91, 0.68),
                (1.02, [-1, -2], 0.44, 0.58),
                (1.55, [-1, -2, -3], 0.66, 0.63),
                (2.29, [1, -2], 0.102, 0.39),
                (2.57, [-2, -1], 0.54, 0.53),
                (3.55, [-1, -2], 0.37, 0.57),
            ]
            if i % 2 == 0:
                pattern[1] = (0.79, [-1, -2], 0.36, 0.49)
                pattern[-1] = (3.03, [-3, -2, -1], 0.38, 0.51)
            for at, order, d, v in pattern:
                if i == 36 and at > 1.64:
                    continue
                for z, j in enumerate(order):
                    pluck(at + 0.026 * z, j, d, v * (1 - 0.051 * z), "mute" if d < 0.18 else "", 0.207)

    # Four desks. Number of players, bow speed, phrasing and vibrato differ.
    # The answering violin climbs through the holes in the main melody.
    lines = {
        7: "F#4:0:3.94",
        8: "E4:0:3.81",
        9: "D4:0:2.54 G4:2.54:1.46",
        10: "F#4:0:3.83",
        11: "G4:0:1.56 B4:1.56:2.44",
        12: "A4:0:3.43",
        13: "A4:0:2.49 B4:2.49:1.51",
        14: "A4:0:4",
        15: "G4:0:2.55 D5:2.55:1.45",
        16: "C#5:0:.94 D5:.94:1.54 A4:2.48:1.52",
        17: "G4:0:2.58 B4:2.58:1.42",
        18: "C#5:0:2.47 A4:2.47:1.53",
        19: "D5:0:3.79",
        20: "C#5:0:2.61",
        23: "D4:1.03:2.96",
        24: "E4:0:1.95 C#4:2:1.65",
        25: "F#4:0:2.45 A4:2.45:1.55",
        26: "E4:0:2.43 C#5:2.43:.97 B4:3.4:.6",
        27: "A4:0:2.48 F#4:2.48:1.52",
        28: "C#5:0:2.5 A4:2.5:1.5",
        29: "D5:0:4",
        30: "A4:0:1.58 F#4:1.58:.95 A4:2.53:1.45",
        31: "G4:0:2.24 B4:2.24:1.76",
        32: "A4:0:1.56 E5:1.56:2.44",
        33: "D5:0:1.5 F#5:1.5:2.5",
        34: "B4:0:2.45 D5:2.45:1.55",
        35: "A4:0:1.48 D5:1.48:2.52",
        36: "C#5:0:2.54",
        39: "B3:0:3.96",
        40: "C#4:0:3.64",
        41: "A4:0:2.26 F#4:2.26:1.74",
        42: "E4:0:1.59 A4:1.59:2.41",
        43: "G4:0:1.93 E4:1.93:2.07",
        44: "F#4:0:2.25",
    }

    def swell(i):
        anchors = [
            (3, 0.18),
            (7, 0.31),
            (11, 0.37),
            (13, 0.52),
            (19, 0.57),
            (20, 0.34),
            (21, 0.23),
            (24, 0.43),
            (25, 0.57),
            (29, 0.63),
            (33, 0.75),
            (35, 0.72),
            (36, 0.61),
            (37, 0.18),
            (39, 0.27),
            (41, 0.43),
            (43, 0.46),
            (44, 0.38),
        ]
        for (a, b), (c, d) in zip(anchors, anchors[1:]):
            if a <= i <= c:
                return b + (i - a) * (d - b) / (c - a)
        return anchors[-1][-1]

    for chair in range(4):
        row = []
        for i in range(3, 45):
            if i in (21, 22, 37, 38) or (i < 7 and chair != 3):
                continue
            if chair == 0:
                if i in lines:
                    for item in lines[i].split():
                        n, a, d = item.split(":")
                        row.append((i, float(a), float(d), pitch(n)))
                continue
            if chair == 1 and (i < 11 or i in (23, 24, 39, 40)):
                continue
            if chair == 2 and i in (7, 8, 23, 39):
                continue
            note = chord(i, 3)[chair]
            length = 2.47 if i in (20, 36, 44) else 4.0
            # The second violin and viola answer with separate short bows.
            # They follow phrasing points rather than duplicating the beat.
            if 25 <= i <= 36 and chair in (1, 2):
                pat = (i - 25) % 4
                if chair == 1:
                    figure = [
                        [(0.01, 1.11), (1.74, 0.42), (2.62, 0.92)],
                        [(0.38, 1.87), (3.06, 0.69)],
                        [(0.04, 0.96), (1.56, 0.86), (3.21, 0.48)],
                        [(0.06, 2.12)],
                    ][pat]
                else:
                    figure = [
                        [(0.04, 1.9), (2.78, 0.75)],
                        [(0.01, 0.86), (1.28, 0.44), (2.58, 1.13)],
                        [(0.29, 1.37), (2.05, 0.89)],
                        [(0.02, 1.23), (1.62, 0.61)],
                    ][pat]
                for offset, length in figure:
                    row.append((i, offset, length, note))
                continue
            if 25 <= i <= 32 and chair == 3:
                row.extend([(i, 0.045, 1.61, note), (i, 2.46, 1.074, note + (7 if i % 2 else 0))])
                continue
            if i in (12, 32, 40) and chair == 2:
                row.extend([(i, 0.0, 2.0, note), (i, 2.0, 2.0, pitch("C#4"))])
            elif i == 24:
                row.extend([(i, 0.0, 2.0, note), (i, 2.0, 1.87, chord(14, 3)[chair])])
            elif i in (17, 27, 31, 35) and chair == 3:
                row.extend([(i, 0.0, 2.52, note), (i, 2.52, 1.34, note + 7)])
            else:
                row.append((i, 0.0, length, note))
        for j, (i, at, d, note) in enumerate(row):
            previous = None
            if j:
                a, b, c, n = row[j - 1]
                if abs((a - i) * 4 + b + c - at) < 0.1:
                    previous = n
            joined = False
            if j + 1 < len(row):
                a, b, _, _ = row[j + 1]
                joined = abs((i - a) * 4 + at + d - b) < 0.1
            count = [3, 2, 2, 3][chair]
            for player in range(count):
                pan = [-0.39, 0.34, 0.45, -0.21][chair] + (player - (count - 1) * 0.5) * 0.204
                level = [0.131, 0.118, 0.129, 0.136][chair]
                dyn = swell(i) * (1.03 if chair == 0 else 0.91)
                dyn *= rng.uniform(0.91, 1.09) * (0.88 if at > 1.75 else 1.0)
                lead = (-0.023 if previous is not None else -0.061) + player * 0.012
                put(
                    "strings",
                    i,
                    at + lead,
                    note,
                    d + 0.015,
                    dyn,
                    level,
                    pan,
                    str(chair),
                    0.015,
                    previous,
                    joined,
                )

    for i in range(5, 44):
        if i in (21, 22, 23, 24, 37, 38, 39, 40):
            continue
        n = chord(i, 0)[0]
        if n < 30:
            n += 12
        # Space for a voice or game sound in the first half. From bar 25
        # the short offbeat notes pull against the longer cello.
        if i < 13:
            put("bass", i, 0.057, n, 2.85, 0.41, 0.214)
        elif i < 20:
            put("bass", i, 0.025, n, 1.71, 0.54, 0.245)
            put("bass", i, 2.53, n + 7 if i % 2 else n, 1.03, 0.456, 0.233)
        elif 25 <= i <= 36:
            root = chord(i, 0)[0]
            if root < 30:
                root += 12
            for at, k, d, v in [
                (0.0, 0, 1.12, 0.78),
                (1.52, 12, 0.53, 0.54),
                (2.52, 0, 0.681, 0.679),
                (3.49, 7, 0.362, 0.57),
            ]:
                if i == 36 and at > 1.79 or i % 4 == 0 and at > 3.0:
                    continue
                if i in (26, 30, 35) and k == 7:
                    k = 5 if i == 26 else 3
                put("bass", i, at + 0.014, root + k, d, v, 0.379, error=0.004)
        elif i >= 41:
            put("bass", i, 0.042, n, 2.73, 0.431, 0.231)

    # Brushes enter after the first phrase. Put the snare just behind the
    # beat. No four-bar loop is sampled or bounced back into the arrangement.
    def hit(i, beat, name, v, pan=0.0, gain=0.383, lag=0.002):
        put("drums", i, beat + lag, 0, 0.43, v, gain, pan, name, 0.002 if name == "k" else 0.006)

    for i in range(9, 20):
        if i != 12:
            for k in range(4):
                if i < 13 and k % 2 == 0:
                    continue
                hit(i, k + 0.51, "sh", 0.15 if i < 13 else 0.204, 0.29 if k % 2 else -0.25)
        if i > 12:
            hit(i, 0.01, "k", 0.358, gain=0.323)
            if i % 2:
                hit(i, 2.519, "k", 0.247, gain=0.297)
            hit(i, 2, "r", 0.27, -0.13, 0.312, 0.043)
            if i in (14, 17, 19):
                hit(i, 3.54, "r", 0.151, 0.19, 0.33, 0.045)
    for i in (5, 13, 25, 29, 33, 37):
        hit(i, 0, "c", 0.21 if i < 25 or i == 37 else 0.42, 0.35, 0.38)
    for i in range(25, 37):
        kicks = (
            ((0.0, 0.82), (1.54, 0.48), (2.5, 0.68))
            if i % 2
            else ((0.0, 0.81), (2.0, 0.715), (2.785, 0.44))
        )
        if i in (28, 32, 36):
            kicks = ((0.0, 0.82), (2.0, 0.62))
        for at, v in kicks:
            hit(i, at, "k", v * rng.uniform(0.932, 1.047), gain=0.407)
        for b in (1.0, 3.0):
            if i == 36 and b > 1.0:
                continue
            value = (0.54 if b == 1 else 0.698) * rng.uniform(0.91, 1.07)
            if i in (26, 30, 34) and b == 1.0:
                hit(i, b, "r", 0.38, -0.16, 0.36, 0.046)
            else:
                hit(i, b, "s", value, 0.068, 0.331, 0.042 + rng.uniform(-0.012, 0.013))
            if b > 1 and i % 2:
                hit(i, b, "cl", 0.223 if i < 33 else 0.283, -0.28, 0.31, 0.027)
                hit(i, b, "cl", 0.229, 0.39, 0.27, 0.065)
        if i % 4 in (0, 3):
            hit(i, 0.779, "r", 0.194, 0.19, 0.32, 0.014)
        for j in range(8):
            if i == 36 and j > 4:
                break
            beat = j * 0.5
            if j % 2:
                hit(i, beat + 0.016, "sh", 0.311 if j == 3 else 0.243, 0.381, 0.31)
                if j in (1, 5, 7) or i % 3:
                    hit(
                        i,
                        beat + 0.007,
                        "o" if i % 2 and j == 7 else "h",
                        rng.uniform(0.18, 0.273),
                        -0.39,
                        0.318,
                    )
            elif i > 28 or j % 4 == 0:
                hit(i, beat + 0.017, "h", 0.167, -0.239, 0.32)
            if i in (27, 30, 32, 33, 35) and j in (2, 6):
                hit(i, beat + 0.258, "sh", 0.159, -0.252, 0.351)
    for i in (28, 32, 36):
        at = 2.11 if i == 36 else 3.12
        for k, name in enumerate(("t1", "t1", "t2")):
            hit(i, at + 0.257 * k, name, (0.269, 0.329, 0.396)[k], -0.25 + k * 0.21, 0.368)
    for i, beats in [(24, (2.02, 2.76, 3.54)), (32, (2.805, 3.79))]:
        for k, b in enumerate(beats):
            hit(i, b, "r", 0.21 + 0.054 * k, -0.24 + 0.26 * k, 0.305)

    # All upper partials are generated from the pitches in this score.
    for i, at, n, v in [
        (1, 2.56, "E6", 0.31),
        (2, 0.11, "D6", 0.27),
        (5, 0, "A5", 0.224),
        (8, 1.57, "E6", 0.203),
        (12, 2.51, "A5", 0.21),
        (13, 1.6, "F#6", 0.23),
        (17, 0.04, "E6", 0.26),
        (19, 1.65, "B5", 0.257),
        (20, 2.29, "E6", 0.265),
        (21, 0.17, "D5", 0.279),
        (23, 2.63, "A5", 0.213),
        (25, 1.56, "E6", 0.271),
        (29, 1.61, "G6", 0.259),
        (33, 1.58, "F#6", 0.229),
        (35, 2.58, "F#6", 0.265),
        (37, 2.71, "E6", 0.271),
        (41, 1.55, "E6", 0.319),
        (42, 0.11, "C#6", 0.206),
        (44, 0.076, "D6", 0.33),
    ]:
        put("air", i, at, n, 2.4, v, 0.204, 0.34 if i % 2 else -0.49, "halo", 0.017)
    for i, d, v in [
        (4, 1.91, 0.056),
        (12, 2.46, 0.071),
        (19, 1.39, 0.042),
        (24, 3.87, 0.102),
        (28, 1.42, 0.049),
        (32, 2.39, 0.088),
        (36, 1.43, 0.038),
        (40, 2.67, 0.045),
    ]:
        for p in (-0.74, 0.74):
            put("air", i, 4.0 - d, 0, d, v, 0.477, p, "wind", 0.008)
    return sorted(events, key=lambda e: e.start)
