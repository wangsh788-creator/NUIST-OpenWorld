"""Generate the two default Ningliu 219 player bodies from scratch."""

from meshlib import *
from portrait import sculpt
from wardrobe import student

ROOT = Path(__file__).resolve().parent


def generate(name):
    a = Artist(name == "female")
    student(a)
    sculpt(a)
    parts = a.finish(ROOT / (name + ".json"))
    v = np.concatenate([V(q["v"]).reshape(-1, 3) for q in parts], axis=0)
    print("AABB(m):", v.min(axis=0), v.max(axis=0))
    return parts


if __name__ == "__main__":
    for name in ("male", "female"):
        generate(name)
