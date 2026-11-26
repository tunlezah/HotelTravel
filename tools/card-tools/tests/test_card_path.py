"""nomad_common.card_path: where a path someone else named may land (plan 6.4 §4.3.3, §7.1)."""
import os
import tempfile
import unittest
from pathlib import Path

import _tools  # noqa: F401  (puts the tools on sys.path)
import nomad_common as nc


class CardPathTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.top = Path(self.tmp.name).resolve()
        self.card = self.top / "card"
        (self.card / "Maps").mkdir(parents=True)

    def tearDown(self):
        self.tmp.cleanup()

    def bad(self, rel, kind="file"):
        with self.assertRaises(nc.BadCardPath, msg=f"{rel!r} ({kind}) was accepted"):
            nc.card_path(self.card, rel, kind)

    def good(self, rel, kind="file"):
        p = nc.card_path(self.card, rel, kind)
        self.assertEqual(p, self.card.joinpath(*rel.strip("/").split("/")))
        return p

    def test_the_plan_cases(self):
        # plan 6.4 §7.1, word for word
        for rel in ("../x", "/etc/x", "C:/x", "Maps/../../x", "Maps\\x", "Maps/con.pmtiles",
                    "Maps/a:b", "", "/Maps/x.html"):
            self.bad(rel)
        self.good("/Maps/blocks/9/1/2.pmtiles")

    def test_pack_files(self):
        for rel in ("/Maps/world/world.pmtiles", "/Maps/us-washington/manifest.json",
                    "/Maps/us-washington/routing/roads.idx", "/Maps/us-washington/routing/roads.bin",
                    "/Maps/us-washington/places/places.tsv", "/Maps/liechtenstein/addresses/streets.tsv",
                    "/Maps/overview-north-america/overview.pmtiles", "/Maps/a_b/c.d.json"):
            self.good(rel)
        for rel in ("/Maps/../x.json", "/Maps/./x.json", "/Maps/.hidden.json", "//Maps/x.json",
                    "/Maps//x.json", "/Maps/x.json/", "/Maps/x", "/Maps/x.js", "/Maps/x.JS",
                    "/Maps/x.svg", "/Maps/x.css", "/Maps/x.htm", "/Maps/x.mjs", "/Maps/a b.json",
                    "/Maps/x.json\0", "/Maps/é.json", "/maps/x.json", "/Mapsx/y.json", "Maps/x.json",
                    "/Maps/C:/x.json", "/Maps/-x.json", "/Maps"):
            self.bad(rel)
        for rel in (None, 5, b"/Maps/x.json", ["/Maps/x.json"]):
            self.bad(rel)

    def test_windows_device_names(self):
        for rel in ("/Maps/con.pmtiles", "/Maps/CON.json", "/Maps/x/NUL.json", "/Maps/aux/x.json",
                    "/Maps/prn.tar.json", "/Maps/Lpt1/x.json", "/Maps/com9.bin", "/Maps/com0.bin"):
            self.bad(rel)
        self.good("/Maps/console/x.json")
        self.good("/Maps/com10.bin")

    def test_blocks(self):
        self.good("/Maps/blocks/9/77/176.pmtiles", "block")
        for rel in ("/Maps/blocks/9/a/2.pmtiles", "/Maps/other/9/1/2.pmtiles", "/Maps/blocks/9/1/2.json",
                    "/Maps/blocks/9/1/2/3.pmtiles", "/Maps/blocks/9/-1/2.pmtiles", "/Maps/blocks/../1/2.pmtiles"):
            self.bad(rel, "block")
        self.assertEqual(nc.block_rel("/Maps/blocks", 9, 1, 2), "/Maps/blocks/9/1/2.pmtiles")
        self.assertEqual(nc.block_rel("/Maps/blocks", "9", "77", "176"), "/Maps/blocks/9/77/176.pmtiles")
        for args in (("/Maps/../..", 9, 1, 2), ("/Maps/blocks/", 9, 1, 2), (None, 9, 1, 2),
                     ("/Maps/blocks", "outside", 1, 2), ("/Maps/blocks", 9, "../x", 2),
                     ("/Maps/blocks", 9, None, 2), ("/Maps/blocks", 9, 1, [2])):
            with self.assertRaises(nc.BadCardPath, msg=repr(args)):
                nc.block_rel(*args)
        # int() lets a negative through; the block pattern then stops it
        self.bad(nc.block_rel("/Maps/blocks", 9, -1, 2), "block")

    def test_pack_folders_and_ids(self):
        self.good("/Maps/us-washington", "pack")
        self.good("/Maps/us-washington-2", "pack")
        for rel in ("/Maps/US", "/Maps/a/b", "/Maps/..", "/Maps/con", "/Maps/", "/Maps/_x", "Maps/x"):
            self.bad(rel, "pack")
        self.assertTrue(nc.pack_id_ok("highways-north-america"))
        for pid in ("Bad", "../x", "", None, "a/b", "-x", "a b", 7):
            self.assertFalse(nc.pack_id_ok(pid), repr(pid))

    def test_catalog_files(self):
        self.good("packs/us-washington.json", "catalog")
        self.good("/packs/world.json", "catalog")
        for rel in ("packs/../x.json", "../outside.json", "packs/x.txt", "packs/a/b.json", "/etc/passwd",
                    "Maps/x.json", "packs/Upper.json"):
            self.bad(rel, "catalog")

    def test_unknown_kind_is_a_programming_error(self):
        with self.assertRaises(ValueError):
            nc.card_path(self.card, "/Maps/x.json", "html")

    @unittest.skipUnless(hasattr(os, "symlink"), "no symlinks here")
    def test_links(self):
        outside = self.top / "outside"
        outside.mkdir()
        try:
            (self.card / "Maps" / "out").symlink_to(outside, target_is_directory=True)
            (self.card / "Maps" / "b").mkdir()
            (self.card / "Maps" / "a").symlink_to(self.card / "Maps" / "b", target_is_directory=True)
        except (OSError, NotImplementedError):
            self.skipTest("can't make symlinks here")
        self.bad("/Maps/out/x.json")          # leads outside the card
        self.bad("/Maps/out", "pack")
        self.bad("/Maps/a/x.json")            # a link that stays on the card is still a link
        self.good("/Maps/b/x.json")
        # a card reached through a link of its own is fine: the root is resolved first
        alias = self.top / "alias"
        alias.symlink_to(self.card, target_is_directory=True)
        self.assertEqual(nc.card_path(alias, "/Maps/b/x.json"), self.card / "Maps" / "b" / "x.json")


if __name__ == "__main__":
    unittest.main()
