"""Make the verified LOD0 selection portable, with embedded game textures."""

from collections import defaultdict
import json
from pathlib import Path
import struct
import sys

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "artifacts/CampusLandmarks"
ORIGIN = (-2106.5211, 122.1347)
ROWS = (("POSITION", 0, 3), ("NORMAL", 12, 3), ("TEXCOORD_0", 24, 2), ("COLOR_0", 32, 4))


def srgb_lut():
    s = np.arange(256, dtype=np.float32) / 255.0
    return np.where(s <= 0.04045, s / 12.92, ((s + 0.055) / 1.055) ** 2.4)


class Export:
    def __init__(self):
        self.doc = dict(
            asset=dict(
                version="2.0",
                generator="Ningliu · CampusSurvey",
                copyright="Base footprints © OpenStreetMap contributors (ODbL 1.0). Campus game assets, see Assets.txt.",
            ),
            scene=0,
            scenes=[
                dict(name="宁六路219号 · 建筑选集", nodes=[], extras=dict(originXZ=ORIGIN, units="m"))
            ],
            meshes=[],
            nodes=[],
            materials=[],
            bufferViews=[],
            accessors=[],
            images=[],
            textures=[],
        )
        self.buf = bytearray()
        self.mats = {}
        self.maps = {}
        self.lut = srgb_lut()

    def add(self, key, item):
        items = self.doc[key]
        items.append(item)
        return len(items) - 1

    def view(self, raw, target=None):
        base = len(self.buf)
        rec = dict(buffer=0, byteOffset=base, byteLength=len(raw))
        self.buf.extend(raw)
        self.buf.extend(bytes(-len(raw) % 4))
        if target:
            rec["target"] = target
        return self.add("bufferViews", rec)

    def accessor(self, arr, attr):
        ix = attr == "indices"
        item = dict(
            bufferView=self.view(arr.tobytes(), 34963 if ix else 34962),
            componentType=5125 if ix else 5126,
            count=len(arr),
            type="SCALAR" if ix else "VEC" + str(arr.shape[1]),
        )
        if attr == "POSITION":
            item.update(min=arr.min(axis=0).tolist(), max=arr.max(axis=0).tolist())
        return self.add("accessors", item)

    def material(self, key, textures):
        if key not in self.mats:
            pbr = dict(
                metallicFactor=0.22 if key == "metal" else 0.015,
                roughnessFactor=0.25 if key in ("window", "landmarkglass", "glass") else 0.88,
            )
            m = dict(name=key, pbrMetallicRoughness=pbr, doubleSided=True)
            if key == "glass":
                pbr["baseColorFactor"] = [1, 1, 1, 0.28]
                m["alphaMode"] = "BLEND"
            source = "landmark" if key == "landmarkglass" else key
            if source in textures:
                sign = key == "signboard"
                if source not in self.maps:
                    path = ROOT / "Play/art" / (source + (".png" if sign else ".jpg"))
                    img = self.add(
                        "images",
                        dict(
                            name=source,
                            bufferView=self.view(path.read_bytes()),
                            mimeType="image/png" if sign else "image/jpeg",
                        ),
                    )
                    self.maps[source] = self.add("textures", dict(source=img))
                pbr["baseColorTexture"] = dict(index=self.maps[source])
                if sign:
                    m.update(alphaMode="MASK", alphaCutoff=0.48)
            self.mats[key] = self.add("materials", m)
        return self.mats[key]

    def primitive(self, raw, group, pivot, textures):
        n, offset = group["n"], group["offset"]
        attr = {}
        for key, step, width in ROWS:
            if key == "TEXCOORD_0" and group["mat"] not in textures and group["mat"] != "landmarkglass":
                continue
            kind = "u1" if key == "COLOR_0" else "<f4"
            vals = np.frombuffer(raw, kind, n * width, offset + n * step).reshape(n, width)
            if key == "POSITION":
                vals = (vals - np.array(pivot, dtype=np.float64)).astype("<f4")
            if key == "TEXCOORD_0":
                vals = vals.copy()
                vals[:, 1] = 1.0 - vals[:, 1]
            if key == "COLOR_0":
                vals = self.lut[vals[:, :3]]
            assert np.isfinite(vals).all()
            attr[key] = self.accessor(vals, key)
        idx = np.frombuffer(raw, "<u4", group["indices"], offset + n * 36)
        assert idx.max() < n and len(idx) % 3 == 0
        return dict(
            attributes=attr,
            indices=self.accessor(idx, "indices"),
            material=self.material(group["mat"], textures),
        )

    def save(self, path):
        self.doc["buffers"] = [dict(byteLength=len(self.buf))]
        info = json.dumps(self.doc, separators=(",", ":"), ensure_ascii=False, allow_nan=False).encode()
        info += b" " * (-len(info) % 4)
        with path.open("wb") as f:
            f.write(struct.pack("<4sII", b"glTF", 2, 28 + len(info) + len(self.buf)))
            for tag, raw in ((b"JSON", info), (b"BIN\0", self.buf)):
                f.write(struct.pack("<I4s", len(raw), tag))
                f.write(raw)


def main(data):
    meta = json.loads((data / "meta.json").read_bytes())
    raw = (data / "after.bin").read_bytes()
    grouped = defaultdict(list)
    for g in meta["after"]:
        grouped[g["key"]].append(g)
    sites = meta["sites"].copy()
    sites["radar"] = dict(name="长望塔", anchor=ORIGIN)
    sites["park"] = dict(name="水塔公园步道", anchor=sites["tower-west"]["anchor"])
    assert sites.keys() == grouped.keys()
    scene = Export()
    for key, site in sites.items():
        x, z = site["anchor"]
        parts = [scene.primitive(raw, g, [x, 0, z], meta["textures"]) for g in grouped[key]]
        name = site["name"]
        mesh = scene.add("meshes", dict(name=name, primitives=parts))
        node = scene.add(
            "nodes",
            dict(
                name=name,
                translation=[x - ORIGIN[0], 0, z - ORIGIN[1]],
                mesh=mesh,
                extras=dict(siteKey=key, gameXZ=[x, z]),
            ),
        )
        scene.doc["scenes"][0]["nodes"].append(node)
    path = OUT / "NUIST-Campus.glb"
    scene.save(path)
    print(
        path,
        len(sites),
        "nodes,",
        sum(i["indices"] // 3 for i in meta["after"]),
        "triangles,",
        path.stat().st_size,
        "bytes",
    )


if __name__ == "__main__":
    main(Path(sys.argv[1]))
