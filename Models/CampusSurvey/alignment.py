"""Fit the campus map's oblique drawing locally. Not a geodetic transformation."""

from pathlib import Path
import json
import numpy as np

# Manual ground-level readings, in game metres (east, south) and map pixels.
# Origin is the top left of the view in which Changwang's SE corner is (488,354).
# Adjacent views are translated by whole 210 px pan increments at the same zoom.
CONTROL = [
    ("长望塔", -2106.5211, 122.1347, 560, 19),
    ("尚贤楼西南", -1948.52, 275.92, 554, 674),
    ("尚贤楼东南", -1878.10, 263.68, 859, 797),
    ("基嘉楼西南", -2003.78, 224.03, 532, 448),
    ("基嘉楼东南", -1953.75, 216.46, 757, 543),
    ("藕舫亭", -1998.2499, 139.5990, 859, 298),
    ("长望楼东南", -2030.68, 202.80, 488, 354),
    ("启明楼东南", -2086.67, 81.03, 756, -25),
    ("小屋门口", -1869.28, 205.23, 1065, 680),
    ("范仲淹像", -2058.0385, 233.7118, 250, 375),
    ("长望楼西南", -2072.83, 210.01, 308, 281),
    ("教工食堂东南", -2093.17, 216.60, 231, 241),
    ("北辰楼西南", -2052.97, 94.02, 905, 98),
    ("明德楼南翼东南", -1888.59, 212.44, 986, 659),
    ("明德楼北翼东南", -1881.60, 182.03, 1138, 627),
]
TOWER = (405, -114)


def solve():
    data = np.array([row[1:] for row in CONTROL])
    origin = data[0, :2]
    xy = np.column_stack((data[:, :2] - origin, np.ones(len(data))))
    uv = data[:, 2:]

    def fit(mask):
        a = np.linalg.lstsq(xy[mask], uv[mask], rcond=None)[0]

        def project(p):
            return origin + (np.asarray(p) - a[2]) @ np.linalg.inv(a[:2])

        return a, project

    a, project = fit(slice(None))
    pred = project(uv)
    residuals = np.linalg.norm(pred - data[:, :2], axis=1)
    jackknife, tower = [], []
    for k in range(len(xy)):
        _, other = fit(np.arange(len(xy)) != k)
        jackknife.append(np.linalg.norm(other(uv[k]) - data[k, :2]))
        tower.append(other(TOWER))
    rms = lambda v: round(float(np.sqrt(np.mean(np.square(v)))), 3)
    return dict(
        source="https://map.nuist.edu.cn/",
        origin=origin.tolist(),
        transform=a.round(7).tolist(),
        rms_m=rms(residuals),
        loo_rms_m=rms(jackknife),
        controls=[
            dict(
                name=row[0],
                xz=row[1:3],
                pixel=row[3:],
                residual_m=round(float(err), 2),
                loo_m=round(float(loo), 2),
            )
            for row, err, loo in zip(CONTROL, residuals, jackknife)
        ],
        tower_pixel=TOWER,
        tower_xz=project(TOWER).round(3).tolist(),
        tower_loo_span_m=np.ptp(tower, axis=0).round(3).tolist(),
    )


if __name__ == "__main__":
    info = solve()
    target = Path(__file__).with_name("alignment.json")
    target.write_text(json.dumps(info, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print({k: v for k, v in info.items() if k != "controls"})
