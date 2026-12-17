"""Publish a byte-identical, gzip-compressed N219 for source checkouts.

UE reads the uncompressed map directly. Only the source checkout stores
the compressed form, so large edits do not require Git LFS or reduce detail.
"""

import gzip
from hashlib import sha256
from pathlib import Path
import json


def export(path):
    path = Path(path)
    archive = path.with_suffix(".bin.gz")
    index = path.with_suffix(".source.json")
    digest = sha256()
    with open(path, "rb") as src, open(archive, "wb") as dst:
        if src.read(4) != b"N219":
            raise ValueError("Not a Ningliu map")
        src.seek(0)
        with gzip.GzipFile(filename="", mode="wb", fileobj=dst, mtime=0, compresslevel=6) as packed:
            for block in iter(lambda: src.read(1024 * 1024), b""):
                digest.update(block)
                packed.write(block)
    with gzip.open(archive, "rb") as stream:
        verify = sha256()
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            verify.update(block)
        if verify.digest() != digest.digest():
            raise RuntimeError("Terrain round trip failed")
    meta = {
        "size": path.stat().st_size,
        "sha256": digest.hexdigest(),
        "packedSHA256": sha256(archive.read_bytes()).hexdigest(),
    }
    index.write_text(json.dumps(meta, indent=2) + "\n", encoding="ascii", newline="\n")
    print(archive.name, archive.stat().st_size, "bytes. Verified uncompressed map:", meta["sha256"])


if __name__ == "__main__":
    export(Path(__file__).resolve().parents[1] / "Play/assets/terrain.bin")
