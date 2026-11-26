"""Map packs stay inside the card's /Maps (plan 6.4 §4.3.3, §7.1; U §4.6).

A pack list in a temporary folder (the --index local mode, downloads through file:// URLs)
names good and escaping paths. Nothing may be written, changed or deleted outside the card.
"""
import contextlib
import hashlib
import importlib
import io
import json
import os
import tempfile
import unittest
from pathlib import Path
from unittest import mock

import _tools
import nomad_common as nc
import map_packs

_tools.stub_pmtiles()
import map_build  # noqa: E402  (needs the pmtiles stand-in first)


def quietly(fn, *args, **kw):
    """Run fn with its output captured; returns (result, output)."""
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf):
        r = fn(*args, **kw)
    return r, buf.getvalue()


class Fixture(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.top = Path(self.tmp.name).resolve()
        self.card = self.top / "card"
        (self.card / "Maps").mkdir(parents=True)
        self.outside = self.top / "outside"
        self.outside.mkdir()
        (self.outside / "victim.pmtiles").write_bytes(b"keep me")

    def tearDown(self):
        self.tmp.cleanup()

    def outside_card(self):
        return _tools.snapshot(str(self.top), skip=str(self.card))


class GetTest(Fixture):
    def make_catalog(self, packs):
        """packs: {id: (files, blocks, manifest path)} where files and blocks are [(path, bytes)].
        Each file is put in the catalog folder at its own path, so a download can find it."""
        cat = self.top / "catalog"
        (cat / "packs").mkdir(parents=True)
        index = {"format": 2, "packs": [], "collections": []}
        for pid, (files, blocks, manifest) in packs.items():
            entry = {"id": pid, "title": f"Pack {pid}", "kind": "maps", "group": "Test", "country": "",
                     "requires": [], "manifest": manifest or f"packs/{pid}.json", "size": 0}
            index["packs"].append(entry)
            listed = {"files": [], "blocks": []}
            for key, items in (("files", files), ("blocks", blocks)):
                for path, data in items:
                    listed[key].append({"path": path, "size": len(data), "sha256": hashlib.sha256(data).hexdigest()})
                    src = Path(os.path.normpath(str(cat) + path)) if path.startswith("/") else None
                    if src is not None and str(src).startswith(str(self.top)) and not src.exists():
                        src.parent.mkdir(parents=True, exist_ok=True)
                        src.write_bytes(data)
            if manifest is None:
                (cat / "packs" / f"{pid}.json").write_text(json.dumps(listed), encoding="utf-8")
            else:
                # a list whose per-pack file sits outside the catalog folder
                (self.top / "escaped.json").write_text(json.dumps(listed), encoding="utf-8")
        (cat / "index.json").write_text(json.dumps(index), encoding="utf-8")
        return cat

    def test_escaping_paths_write_nothing_outside_the_card(self):
        man = json.dumps({"type": "pack", "id": "good", "name": "Good"}).encode()
        cat = self.make_catalog({
            "good": ([("/Maps/good/places/places.tsv", b"a\tb\n"), ("/Maps/good/manifest.json", man)],
                     [("/Maps/blocks/9/1/2.pmtiles", b"block")], None),
            "linux": ([("/Maps/../../outside/bashrc.json", b"evil"), ("/Maps/linux/manifest.json", b"{}")], [], None),
            "windows": ([("C:/Users/x/Startup/x.bat", b"evil")], [], None),
            "html": ([("/Maps/html/index.html", b"<script>"), ("/Maps/html/manifest.json", b"{}")], [], None),
            "block": ([("/Maps/block/manifest.json", b"{}")], [("/Maps/blocks/../../../outside/victim.pmtiles", b"x")], None),
            "listfile": ([("/Maps/listfile/manifest.json", b"{}")], [], "../escaped.json"),
        })
        before = self.outside_card()
        catalog = map_packs.Catalog(str(cat))
        card = map_packs.Card(self.card)
        ids = ["good", "linux", "windows", "html", "block", "listfile"]
        rc, out = quietly(map_packs.get, catalog, card, ids, True)
        self.assertEqual(rc, 1, out)                      # some were skipped
        self.assertEqual(self.outside_card(), before, "something outside the card changed:\n" + out)
        self.assertEqual((self.card / "Maps" / "good" / "places" / "places.tsv").read_bytes(), b"a\tb\n")
        self.assertTrue((self.card / "Maps" / "blocks" / "9" / "1" / "2.pmtiles").is_file())
        for pid in ("linux", "windows", "html", "block", "listfile"):
            self.assertIn(f"Skipping Pack {pid}", out)
            self.assertFalse((self.card / "Maps" / pid).exists(), f"part of {pid} was written")
        self.assertEqual(sorted(card.rec["files"]), ["/Maps/blocks/9/1/2.pmtiles", "/Maps/good/manifest.json",
                                                     "/Maps/good/places/places.tsv"])

    def test_a_pack_id_that_is_not_a_name_is_dropped(self):
        cat = self.make_catalog({"Bad.Id": ([("/Maps/x/manifest.json", b"{}")], [], None),
                                 "ok": ([("/Maps/ok/manifest.json", b"{}")], [], None)})
        catalog, out = quietly(map_packs.Catalog, str(cat))
        self.assertEqual([p["id"] for p in catalog.packs], ["ok"])
        self.assertIn("Skipping a pack with the id 'Bad.Id'", out)
        rc, out = quietly(map_packs.get, catalog, map_packs.Card(self.card), ["Bad.Id"], True)
        self.assertIn("doesn't have it", out)
        self.assertFalse((self.card / "Maps" / "x").exists())

    def test_has_never_looks_outside_the_card(self):
        # the old code found top/outside/victim.pmtiles (7 bytes) through this path and said yes
        card = map_packs.Card(self.card)
        card.rec["files"]["/Maps/../../outside/victim.pmtiles"] = "x"
        self.assertFalse(card.has({"path": "/Maps/../../outside/victim.pmtiles", "sha256": "x", "size": 7}))


class RemoveTest(Fixture):
    def pack(self, pid, blocks=None, where=None):
        d = where or (self.card / "Maps" / pid)
        d.mkdir(parents=True, exist_ok=True)
        m = {"type": "pack", "id": pid, "name": pid.title()}
        if blocks is not None:
            m["blocks"] = blocks
        (d / "manifest.json").write_text(json.dumps(m), encoding="utf-8")
        (d / "data.bin").write_bytes(b"data")
        return d

    def test_manifest_blocks_cannot_delete_outside_the_card(self):
        # the old code made "/Maps/../../outside/./victim.pmtiles" from this and unlinked it
        self.pack("evil", {"dir": "/Maps/../..", "zoom": "outside", "tiles": [[".", "victim"]]})
        self.pack("evil2", {"dir": "/Maps/blocks", "zoom": 9, "tiles": [["../../../../outside", "victim"]]})
        before = self.outside_card()
        rc, out = quietly(map_packs.remove, None, map_packs.Card(self.card), ["evil", "evil2"], True)
        self.assertEqual(rc, 0, out)
        self.assertEqual(self.outside_card(), before, out)
        self.assertIn("leaving a block alone", out)
        self.assertFalse((self.card / "Maps" / "evil").exists())   # its own folder is fine to remove

    @unittest.skipUnless(hasattr(os, "symlink"), "no symlinks here")
    def test_a_linked_pack_folder_is_left_alone(self):
        real = self.pack("linked", where=self.outside / "linkedpack")
        try:
            (self.card / "Maps" / "linked").symlink_to(real, target_is_directory=True)
        except (OSError, NotImplementedError):
            self.skipTest("can't make symlinks here")
        before = self.outside_card()
        rc, out = quietly(map_packs.remove, None, map_packs.Card(self.card), ["linked"], True)
        self.assertEqual(rc, 1, out)
        self.assertIn("Leaving linked alone", out)
        self.assertEqual(self.outside_card(), before)

    def test_good_blocks_go_and_shared_ones_stay(self):
        blocks = self.card / "Maps" / "blocks" / "9"
        for x, y in ((1, 2), (3, 4)):
            (blocks / str(x)).mkdir(parents=True, exist_ok=True)
            (blocks / str(x) / f"{y}.pmtiles").write_bytes(b"b")
        self.pack("a", {"dir": "/Maps/blocks", "zoom": 9, "tiles": [[1, 2], [3, 4]]})
        self.pack("b", {"dir": "/Maps/blocks", "zoom": 9, "tiles": [[3, 4]]})
        card = map_packs.Card(self.card)
        card.rec["files"].update({"/Maps/a/data.bin": "x", "/Maps/blocks/9/1/2.pmtiles": "y"})
        rc, out = quietly(map_packs.remove, None, card, ["a"], True)
        self.assertEqual(rc, 0, out)
        self.assertFalse((self.card / "Maps" / "a").exists())
        self.assertFalse((blocks / "1").exists())          # its only block, and the emptied folder
        self.assertTrue((blocks / "3" / "4.pmtiles").exists())   # b still uses this one
        self.assertEqual(card.rec["files"], {})


class IndexOverrideTest(unittest.TestCase):
    def tearDown(self):
        importlib.reload(map_packs)                       # back to the environment's own setting

    def test_nomad_packs_index(self):
        with mock.patch.dict(os.environ, {"NOMAD_PACKS_INDEX": "https://example.invalid/packs/index.json"}):
            importlib.reload(map_packs)
            self.assertEqual(map_packs.INDEX, "https://example.invalid/packs/index.json")
        with mock.patch.dict(os.environ, {"NOMAD_PACKS_INDEX": ""}):
            importlib.reload(map_packs)
            self.assertEqual(map_packs.INDEX, "https://nomadflash.jcorptech.net/packs/v2/index.json")
        env = {k: v for k, v in os.environ.items() if k != "NOMAD_PACKS_INDEX"}
        with mock.patch.dict(os.environ, env, clear=True):
            importlib.reload(map_packs)
            self.assertEqual(map_packs.INDEX, "https://nomadflash.jcorptech.net/packs/v2/index.json")


class MapBuildTest(Fixture):
    def test_block_files_stay_in_the_blocks_folder(self):
        self.assertEqual(map_build.block_file(self.card, (77, 176)),
                         self.card / "Maps" / "blocks" / "9" / "77" / "176.pmtiles")
        self.assertEqual(map_build.block_file(self.card, ["77", "176"]),
                         self.card / "Maps" / "blocks" / "9" / "77" / "176.pmtiles")
        for b in (("..", 1), (1, "../../x"), (-1, 2), (None, 1)):
            with self.assertRaises(nc.BadCardPath, msg=repr(b)):
                map_build.block_file(self.card, b)
        with self.assertRaises(nc.BadCardPath):
            map_build.blocks_on_card(self.card, [(1, 2), ("..", "x")], 10)


if __name__ == "__main__":
    unittest.main()
