"""Read game-authored model offsets and bind transforms for standalone tests."""

from pathlib import Path
import struct
import json


def parent(key):
    if key in ("glasses", "hair"):
        return "head"
    if key in ("upperArmR", "upperArmL", "bag", "head"):
        return "torso"
    for part, up in [("foreArm", "upperArm"), ("shin", "thigh"), ("foot", "shin")]:
        if key.startswith(part):
            return up + key[-1]
    return ""


data = []
for name in ("male", "female", "car", "bus"):
    with Path("Unreal/Content/Campus/assets/" + name + ".bin").open("rb") as stream:
        header, size = struct.unpack("<4sI", stream.read(8))
        assert header == b"N219"
        obj = json.loads(stream.read(size))
    data.append('if(name=="' + name + '"){')
    for bone, (x, z, w) in obj["pivots"].items():
        data.append(f'joint("{bone}","{parent(bone)}",{{{-100 * w:.8f},{100 * x:.8f},{100 * z:.8f}}});')
    for b in obj["batches"]:
        data.append(
            f'part("{b["group"]}","{b["paint"]}",{8 + size + b["offset"]},{b["count"]},{b["numIdx"]});'
        )
    data.append("}")
import sys

target = Path(sys.argv[1]) / "fixture.inl"
target.parent.mkdir(parents=True, exist_ok=True)
target.write_text("\n".join(data), encoding="utf8")
