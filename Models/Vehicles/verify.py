"""Geometry contract and wheel rig checks, using the exported meshes directly."""

from pathlib import Path
from collections import defaultdict
import re, json, numpy as np

HERE = Path(__file__).resolve().parent
REQUIRED = {"name", "group", "color", "paint", "pivot", "v", "n", "i"}
PAINT = {"", "coat", "metal", "brake", "headlight", "glass"}
FOUR = {"body", "wheelFR", "wheelFL", "wheelRR", "wheelRL"}
TWO = {"body", "wheelF", "wheelR", "steering"}


def check(name):
    data = json.loads((HERE / (name + ".json")).read_text("ascii"))
    groups = defaultdict(list)
    transforms = {}
    labels = set()
    total = 0
    seen = set()
    for part in data["parts"]:
        assert set(part) == REQUIRED
        label = part["name"]
        assert label not in labels
        labels.add(label)
        g = part["group"]
        p = np.array(part["pivot"], float)
        assert p.shape == (3,) and np.isfinite(p).all()
        if g in transforms:
            assert np.array_equal(p, transforms[g]), label
        transforms[g] = p
        assert re.fullmatch(r"#[a-fA-F0-9]{6}", part["color"])
        assert part["paint"] in PAINT
        seen.add(part["paint"])
        v = np.array(part["v"], float).reshape(-1, 3)
        n = np.array(part["n"], float).reshape(-1, 3)
        f = np.array(part["i"]).reshape(-1, 3)
        assert f.dtype.kind in "iu"
        assert f.min() == 0 and f.max() < len(v)
        assert np.unique(f).size == len(v)
        assert v.shape == n.shape and np.isfinite(v).all() and np.isfinite(n).all()
        assert np.max(np.abs(np.linalg.norm(n, axis=1) - 1)) < 0.00011, label
        tri = v[f]
        face = np.cross(tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0])
        agree = (face * n[f].mean(1)).sum(1)
        assert (agree > 0).all(), (label, agree.min())
        assert np.linalg.norm(face, axis=1).min() > 3.0e-9, label
        total += len(f)
        groups[g].append(v)
        if part["paint"] == "headlight":
            assert v[:, 1].mean() > 0, label
        if part["paint"] == "brake":
            assert v[:, 1].mean() < 0, label
        if label.endswith("_tire"):
            r = np.linalg.norm((v - p)[:, 1:], axis=1)
            crown = r > p[2] * 0.9999
            assert np.count_nonzero(crown) > 20
            dot = ((v - p)[:, 1:] * n[:, 1:]).sum(1)
            assert (dot[crown] > 0).all(), label
    assert seen == PAINT
    assert set(groups) == (TWO if name == "bike" else FOUR)
    assert 15000 < total < 55000
    v = np.vstack([np.vstack(vs) for vs in groups.values()])
    mn, mx = v.min(0), v.max(0)
    assert abs(mn[2]) < 1e-5
    assert np.max(abs(mn[:2] + mx[:2])) < 0.06
    assert mx[1] - mn[1] > mx[0] - mn[0]
    for g, vs in groups.items():
        p = transforms[g]
        if g == "steering":
            assert name == "bike" and np.allclose(p, [0.0, 0.44, 0.673])
            # The head tube axis goes through the front hub, not the rear.
            assert np.allclose(transforms["wheelF"] - p, [0.0, 0.139, -0.428])
            assert all(a["group"] == g for a in data["parts"] if a["paint"] == "headlight")
            continue
        if g == "body":
            assert np.all(p == 0)
            continue
        assert (p[1] > 0) if g[5] == "F" else (p[1] < 0), g
        if len(g) == 7:
            assert (p[0] > 0) if g[-1] == "R" else (p[0] < 0), g
        else:
            assert p[0] == 0
        rel = np.vstack(vs) - p
        radius = np.linalg.norm(rel[:, 1:], axis=1)
        assert abs(radius.max() - p[2]) < 1.0e-5
        assert abs(rel[:, 2].min() + p[2]) < 1.0e-5
        for a in (0.13, 0.35, -2.721):
            # Positive forward travel rolls the wheel about -X.
            z = rel[:, 2] * np.cos(a) - rel[:, 1] * np.sin(a) + p[2]
            assert -1.0e-5 < z.min() < 0.002
    print(f"{name}: {total:,} triangles, {len(labels)} parts, XYZ {np.round(mx - mn, 4)} m. PASS")


if __name__ == "__main__":
    for name in ("car", "bus", "bike"):
        check(name)
