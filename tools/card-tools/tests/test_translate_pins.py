"""Translation downloads are pinned and checked before they land on the card (plan 6.4 §4.3.4, §7.1).

Downloads here are file:// URLs into a temporary folder, so the tests need no internet.
"""
import contextlib
import hashlib
import io
import json
import re
import tempfile
import unittest
from pathlib import Path
from unittest import mock

import _tools  # noqa: F401
import nomad_common as nc
import translate_packs as tp


def quietly(fn, *args, **kw):
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf):
        r = fn(*args, **kw)
    return r, buf.getvalue()


def pin_of(data: bytes) -> dict:
    return {"sha256": hashlib.sha256(data).hexdigest(), "size": len(data)}


class Base(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.top = Path(self.tmp.name).resolve()
        self.log = nc.Progress()

    def tearDown(self):
        self.tmp.cleanup()
        tp._pins = None                                   # forget any pins a test loaded

    def served(self, name: str, data: bytes) -> str:
        """A file:// URL that serves `data`."""
        p = self.top / "server" / name
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(data)
        return p.as_uri()

    def use_pins(self, pins: dict) -> None:
        path = self.top / "pins.json"
        path.write_text(json.dumps(pins), encoding="utf-8")
        tp._pins = None
        tp._pins = quietly(tp.load_pins, path)[0]


class FetchTest(Base):
    def test_a_file_with_the_wrong_hash_is_not_installed_and_its_part_is_gone(self):
        url = self.served("model.onnx", b"tampered bytes")
        dest = self.top / "card" / "Translate" / "models" / "model.onnx"
        pin = pin_of(b"the real bytes")
        with self.assertRaises(RuntimeError) as cm:
            quietly(tp.fetch, url, dest, self.log, "x", 0, 0, {"sha256": pin["sha256"], "size": len(b"tampered bytes")})
        self.assertIn("doesn't match its pinned sha256", str(cm.exception))
        self.assertFalse(dest.exists())
        self.assertFalse(dest.with_suffix(".onnx.part").exists())
        self.assertEqual(list(dest.parent.iterdir()), [])

    def test_a_file_bigger_than_its_pin_is_cut_off_and_not_installed(self):
        url = self.served("big.wasm", b"x" * 300000)
        dest = self.top / "card" / "big.wasm"
        with self.assertRaises(RuntimeError) as cm:
            quietly(tp.fetch, url, dest, self.log, "x", 0, 0, pin_of(b"x" * 1000))
        self.assertIn("bigger than its pinned", str(cm.exception))
        self.assertEqual(list(dest.parent.iterdir()), [])

    def test_a_short_file_is_not_installed(self):
        url = self.served("short.json", b"{}")
        dest = self.top / "card" / "short.json"
        with self.assertRaises(RuntimeError):
            quietly(tp.fetch, url, dest, self.log, "x", 0, 0, {"sha256": "0" * 64, "size": 10})
        self.assertEqual(list(dest.parent.iterdir()), [])

    def test_the_right_file_is_installed(self):
        data = b"model weights"
        dest = self.top / "card" / "m.onnx"
        got, _ = quietly(tp.fetch, self.served("m.onnx", data), dest, self.log, "x", 0, 0, pin_of(data))
        self.assertEqual(got, len(data))
        self.assertEqual(dest.read_bytes(), data)
        self.assertTrue(tp.matches_pin(dest, pin_of(data)))
        self.assertFalse(tp.matches_pin(dest, pin_of(b"other")))


class PinnedDownloadsTest(Base):
    REV = "4b002a4c7edd54a7ced58877258b87f7efd3f892"

    def model_pins(self, repo="Xenova/opus-mt-en-es"):
        files = {f: pin_of(f.encode()) for f in tp.MODEL_FILES + tp.ONNX_FILES}
        return {"format": 1, "runtime": {}, "models": {repo: {"rev": self.REV, "files": files}}, "unusable": {}}

    def test_models_download_by_commit_never_main(self):
        self.use_pins(self.model_pins())
        urls = []

        def fake_fetch(url, dest, log, label, done, total, pin):
            urls.append(url)
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_bytes(b"x" * pin["size"])
            return pin["size"]

        with mock.patch.object(tp, "fetch", fake_fetch):
            tp.fetch_model("Xenova/opus-mt-en-es", self.top / "models", self.log, 0, 0)
        self.assertEqual(len(urls), len(tp.MODEL_FILES + tp.ONNX_FILES))
        for u in urls:
            self.assertIn(f"/Xenova/opus-mt-en-es/resolve/{self.REV}/", u)
            self.assertNotIn("/resolve/main/", u)

    def test_an_unpinned_model_is_refused_and_nothing_is_downloaded(self):
        self.use_pins({"format": 1, "runtime": {}, "models": {}, "unusable": {}})
        card = self.top / "card"
        card.mkdir()
        with mock.patch("urllib.request.urlopen", side_effect=AssertionError("downloaded something")):
            rc, out = quietly(tp.run, dest=str(card), add=["spanish"], assume_yes=True)
            with self.assertRaises(RuntimeError):
                tp.fetch_model("Xenova/opus-mt-en-es", card / "models", self.log, 0, 0)
        self.assertEqual(rc, 1, out)
        self.assertIn("refused, as these tools have no pinned hash", out)
        self.assertIn("Xenova/opus-mt-en-es", out)
        self.assertFalse((card / "Translate" / "models").exists())

    def test_runtime_files_need_pins_too(self):
        self.use_pins(self.model_pins())                  # models pinned, runtime not
        with mock.patch("urllib.request.urlopen", side_effect=AssertionError("downloaded something")):
            with self.assertRaises(RuntimeError) as cm:
                quietly(tp.ensure_runtime, self.top / "Translate", self.log)
        self.assertIn("no pin for", str(cm.exception))

    def test_a_runtime_file_on_the_card_that_does_not_match_is_fetched_again(self):
        good = b"the pinned runtime"
        pins = self.model_pins()
        pins["runtime"] = {f: dict(pin_of(good), url=self.served(f, good).replace("file://", "https://"))
                           for f in tp.RUNTIME_FILES}
        self.use_pins(pins)
        rt = self.top / "Translate" / "runtime"
        rt.mkdir(parents=True)
        for f in tp.RUNTIME_FILES:
            (rt / f).write_bytes(good)
        (rt / "transformers.min.js").write_bytes(b"something older or changed")
        fetched = []

        def fake_fetch(url, dest, log, label, done, total, pin):
            fetched.append(dest.name)
            dest.write_bytes(good)
            return len(good)

        with mock.patch.object(tp, "fetch", fake_fetch):
            quietly(tp.ensure_runtime, self.top / "Translate", self.log)
        self.assertEqual(fetched, ["transformers.min.js"])

    def test_malformed_pins_are_dropped(self):
        good = self.model_pins()["models"]["Xenova/opus-mt-en-es"]
        bad_rev = dict(good, rev="main")
        no_onnx = {"rev": self.REV, "files": {k: v for k, v in good["files"].items() if not k.startswith("onnx/")}}
        odd_path = {"rev": self.REV, "files": dict(good["files"], **{"../../x.js": pin_of(b"x")})}
        bad_sha = {"rev": self.REV, "files": dict(good["files"], **{"config.json": {"sha256": "ab", "size": 1}})}
        no_gen = {"rev": self.REV, "files": {k: v for k, v in good["files"].items() if k != "generation_config.json"}}
        pins = {"format": 1, "models": {"a/bad-rev": bad_rev, "a/no-onnx": no_onnx, "a/odd-path": odd_path,
                                        "a/bad-sha": bad_sha, "a/no-gen": no_gen},
                "runtime": {"transformers.min.js": dict(pin_of(b"x"), url="http://unpkg.com/x"),
                            "evil.js": dict(pin_of(b"x"), url="https://unpkg.com/x")},
                "unusable": {"a/gone": "no onnx"}}
        path = self.top / "pins.json"
        path.write_text(json.dumps(pins), encoding="utf-8")
        got, _ = quietly(tp.load_pins, path)
        self.assertEqual(sorted(got["models"]), ["a/no-gen", "a/odd-path"])
        self.assertNotIn("../../x.js", got["models"]["a/odd-path"]["files"])
        self.assertEqual(got["runtime"], {})              # plain http, and a name that isn't ours
        self.assertEqual(got["unusable"], {"a/gone": "no onnx"})
        path.write_text("not json", encoding="utf-8")
        got, out = quietly(tp.load_pins, path)
        self.assertEqual(got, {"runtime": {}, "models": {}, "unusable": {}})
        self.assertIn("missing or damaged", out)


class ShippedPinsTest(unittest.TestCase):
    """The translate_pins.json in the tools covers everything translate_packs.py can fetch."""

    def test_every_model_and_runtime_file_is_pinned(self):
        raw = json.loads(tp.PINS_FILE.read_text(encoding="utf-8"))
        got, out = quietly(tp.load_pins, tp.PINS_FILE)
        self.assertEqual(out, "")
        repos = {row[0] for rows in tp.CATALOG.values() for row in rows}
        self.assertEqual(set(got["models"]) | set(got["unusable"]), repos,
                         "every model in CATALOG needs a pin (or an 'unusable' reason): run dev/pin_translate.py")
        self.assertEqual(len(got["models"]), len(raw["models"]), "a pin in the file is malformed")
        self.assertEqual(sorted(got["runtime"]), sorted(tp.RUNTIME_FILES))
        for name, p in got["runtime"].items():
            self.assertTrue(p["url"].startswith(tp.RUNTIME_BASE + "/"), p["url"])
            self.assertTrue(re.search(r"@\d+\.\d+\.\d+/", p["url"]), "the runtime URL must name an exact version")


if __name__ == "__main__":
    unittest.main()
