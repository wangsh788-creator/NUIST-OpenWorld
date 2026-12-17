"""Small NL13 fixtures. Run with python tools/test_navigation.py from the checkout."""

import json
from pathlib import Path
from struct import pack
from tempfile import TemporaryDirectory
import unittest

from navigation import bake, fixture_circles, solid_outlines


class RouteFormat(unittest.TestCase):
    def test_outline_indices_survive_site_additions(self):
        ring = [[4, 5], [7, 5], [7, 7]]
        campus = {
            "buildings": [("", 9, ring, "skip", ""), ("", 8, ring, "keep", "")],
            "noCollision": ["skip"],
            "obstacles": [[ring, 7, 0]],
            "facadeSolids": [[ring, 5, 0]],
            "waterRails": [[0, 0, 0, 0, False], [0, 0, 2, 0, True]],
            "siteSolids": [[ring, 4, 0]],
        }
        outlines = solid_outlines(campus, {"obstacles": [[ring, 6, 0]]})
        self.assertEqual([row[1] for row in outlines], [8, 7, 6, 5, 1.22, 4])
        self.assertEqual(outlines[4][0][0], [-0.052, -0.112])

    def test_fixture_bases_use_local_indices(self):
        campus = {
            "circles": [[1, 2, 1, 3, 0]],
            "trees": [[3, 2, 0.2], [4, 2, 0.3]],
            "lamps": [[5, 2, 0, 0.5]],
            "fixtureBases": {"trees": {"1": 2}, "lamps": {"0": 1}},
            "lotusTrees": [[6, 2, 0.15, 3.65, 0]],
        }
        rows = fixture_circles(campus, {"circles": [[2, 2, 1, 3, 0]]})
        self.assertEqual([r[0] for r in rows], [1, 2, 3, 4, 5, 6])
        self.assertEqual([r[-1] for r in rows], [0, 0, 0, 2, 1, 0])
        self.assertAlmostEqual(rows[4][-2], 4.77)
        self.assertEqual(len(campus["circles"]), 1)

    def test_binary_with_no_metro(self):
        # City::load must still see all six empty transit lists before the terrain profiles.
        campus = dict.fromkeys(
            "buildings obstacles circles trees lamps fields tunnels steps".split(), []
        )
        campus.update(
            water=[[[0, 0], [0, 2], [2, 2]]],
            roads=[[3.5, "路", "path", [[0, 1], [2, 3]], "17"]],
            pois=[["楼", 4, 5, "hall", 0.5]],
            profiles=[{"index": 0, "type": "stairs", "samples": [[1, 2, 3, 4, 5]]}],
        )
        with TemporaryDirectory() as folder:
            root = Path(folder)
            (root / "campus.json").write_text(json.dumps(campus), encoding="utf8")
            bake(root)
            actual = (root / "routes.dat").read_bytes()
        expected = (
            b"NL13"
            + pack("<4I6f4I", 0, 0, 1, 3, 0, 0, 0, 2, 2, 2, 0, 0, 0, 0)
            + pack("<II5fI3sI4sI2s", 1, 2, 0, 1, 2, 3, 3.5, 3, "路".encode(), 4, b"path", 2, b"17")
            + pack("<II3s3fI4s", 1, 3, "楼".encode(), 4, 5, 0.5, 4, b"hall")
            + bytes(6 * 4)
            + pack("<4I5f", 1, 0, 1, 1, 1, 2, 3, 4, 5)
        )
        self.assertEqual(actual, expected)


if __name__ == "__main__":
    unittest.main()
