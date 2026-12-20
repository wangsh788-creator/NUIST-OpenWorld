"""Register the NEW game roof meshes to three local project aerials.
Photo coordinates refer to the documented crops, not to a geodetic frame.
Only four parameters are allowed: horizontal translation, rotation, uniform scale.
"""

from pathlib import Path
import sys, json
import numpy as np

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / "tools"))
from survey_sites import SITES, projector

U, T, Y, L = "862952689", "862952697", "1114843833", "685183294"

# (building, east, north, pixel X, pixel Y). Mark the outer, upper eaves.
PANELS = {
    "union40": (
        750,
        716,
        [2496, 2380, 4800, 3000],
        [
            (U, -20.94, 29.83, 252, 86),
            (U, 26, 29.83, 668, 93),
            (U, 31.97, -29.85, 720, 620),
            (U, -32, -29.85, 159, 611),
        ],
        [
            (U, -7.05, -10.93, 381, 454),
            (U, -7.05, -17.1, 383, 520),
            (U, -1.08, 23, 434, 149),
            (U, 27.95, -2.08, 683, 365),
            (U, -28.46, 5.71, 195, 305),
            (U, -20.94, -10.93, 266, 445),
            # Retain this far eave even though the raised roof and base diverge.
            (U, 22.13, -17.1, 674, 522),
        ],
    ),
    "theatre40": (
        630,
        660,
        [1376, 1440, 0, 3740],
        [
            (T, 9.29, 9.02, 244, 234),
            (T, 9.29, -19.38, 240, 523),
            (T, 18.07, 12.65, 337, 162),
            (T, 18.07, -23.14, 335, 578),
        ],
        [
            (T, 22.51, 8.18, 404, 213),
            (T, 22.51, -18.54, 403, 504),
            (T, 10.09, 23.74, 229, 77),
            (T, 10.09, 12.65, 230, 178),
        ],
    ),
    "district45": (
        1080,
        788,
        [2700, 1968, 0, 0],
        [
            (L, 28.1, -60.05, 97, 746),
            (L, -27.07, 60.05, 440, 259),
            (L, 28.1, 60.05, 566, 460),
            (Y, -26.08, -41.54, 525, 198),
            (Y, 26.08, -41.54, 647, 398),
            (Y, -26.08, 41.54, 817, 20),
            (Y, 26.08, 41.54, 947, 221),
        ],
        [
            (Y, -15.12, -21.39, 609, 210),
            (Y, 12.46, -21.39, 674, 319),
            (Y, -15.12, 21.39, 767, 116),
            (Y, 12.46, 21.39, 833, 226),
            (L, -27.07, -12.45, 171, 429),
            (L, 28.1, -12.45, 301, 628),
            (L, -27.07, 12.45, 264, 374),
            (L, 28.1, 12.45, 398, 564),
        ],
    ),
}


def register(w, h, crop, controls, checks):
    def pair(rows):
        a, b = [], []
        for code, x, y, u, v in rows:
            a.append(complex(*projector(SITES[code])(x, y)))
            b.append(complex(u, v))
        return np.array(a), np.array(b)

    x, y = pair(controls)
    scale = np.vdot(x - x.mean(), y - y.mean()) / np.vdot(x - x.mean(), x - x.mean())
    offset = y.mean() - scale * x.mean()
    center = (complex(0.5 * w, 0.5 * h) - offset) / scale

    def report(rows):
        p, q = pair(rows)
        error = np.abs(p * scale + offset - q) / abs(scale)
        return {
            "observations": rows,
            "rms": round(float(np.mean(error**2) ** 0.5), 2),
            "max": round(float(error.max()), 2),
            "distances": [round(i, 2) for i in error.tolist()],
        }

    return dict(
        ids=sorted({c[0] for c in controls}),
        crop=crop,
        px=[w, h],
        center=[center.real, center.imag],
        metres=[w / abs(scale), h / abs(scale)],
        angle=float(np.angle(scale)),
        fit=report(controls),
        check=report(checks),
    )


def main():
    result = {name: register(*args) for name, args in PANELS.items()}
    base = PANELS["union40"]
    pts = [
        (U, -7.92, -3.32, 370, 381),
        (U, 21.75, -3.32, 634, 384),
        (U, -7.92, -16.31, 370, 491),
        (U, 21.75, -16.31, 634, 494),
    ]
    result["union40"]["floor"] = register(*base[:-1], pts)["check"]
    for name, item in result.items():
        print(name, item["fit"]["rms"], item["check"]["rms"], item["check"]["distances"])
    (HERE / "overhead.json").write_text(
        json.dumps(result, ensure_ascii=False, indent=2) + "\n", encoding="utf-8"
    )


if __name__ == "__main__":
    main()
