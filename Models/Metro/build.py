"""Build the original S8 transit car directly from procedural geometry."""

from studio import *
from carbody import shell, equipment
from saloon import saloon
from cab import cab


def check(parts):
    assert {p["group"] for p in parts} == {"body", "cab", "doorLF", "doorLB", "doorRF", "doorRB"}
    assert len(set(p["name"] for p in parts)) == len(parts)
    blocks = []
    for p in parts:
        v, n, i = [np.array(p[k]).reshape(-1, 3) for k in ("v", "n", "i")]
        assert v.shape == n.shape and np.isfinite(v).all()
        assert np.allclose(np.linalg.norm(n, axis=1), 1, atol=1e-5)
        assert i.min() >= 0 and i.max() < len(v)
        blocks.append(v)
        g = p["group"]
        if g.startswith("door"):
            s = -1 if g[4] == "L" else 1
            k = 1 if g[5] == "F" else -1
            assert (v[:, 0] * s >= 1.290).all() and (v[:, 0] * s <= 1.36).all()
            local = k * (v[:, 1] - np.round((v[:, 1] - 2.4) / 4.8) * 4.8 - 2.4)
            assert local.min() >= -1e-6 and local.max() <= 0.7001
            assert (local + 0.705 > 0.7).all()
    v = np.concatenate(blocks, axis=0)
    print("AABB, m:", v.min(axis=0), v.max(axis=0))
    print(
        "By group",
        [
            (g, sum(len(p["i"]) // 3 for p in parts if p["group"] == g))
            for g in sorted({p["group"] for p in parts})
        ],
    )
    print("Highest y", v[v[:, 1].argmax()])


def build():
    a = Studio()
    shell(a)
    equipment(a)
    saloon(a)
    cab(a)
    # Thin decals and curved lamps fit inside the specified 2.8 x 19.5 m envelope.
    for _, vertices, indices in a.buffers.values():
        for j, (x, y, z) in enumerate(vertices):
            if abs(x) > 1360:
                x = math.copysign(1360 + (abs(x) - 1360) * 40 / 43, x)
            if y > 9170:
                y = 9170 + (y - 9170) * 580 / 611.139
            vertices[j] = (x, y, z)
    parts = a.finish(ROOT / "car.json")
    check(parts)


if __name__ == "__main__":
    build()
