#!/usr/bin/env python3
"""Tests for tools/release/assemble_site.py (plan U section 7). Run: python3 -I tools/release/test_assemble.py

Every release here is fake: synthetic app images, signed with throwaway P-256 keys that openssl
makes in a temporary folder, plus a fake esp-web-tools tarball and a fake `gh`. No network, no
toolchain and no Python packages: the standard library and the openssl command line.
"""
import base64
import contextlib
import hashlib
import io
import json
import os
import shutil
import stat
import subprocess
import sys
import tarfile
import tempfile
import unittest
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.dirname(HERE))
import assemble_site as A  # noqa: E402
import nomadfw  # noqa: E402

REPO = os.path.dirname(os.path.dirname(HERE))
UI_FILES = {"/index.html": b"<p>Nomad</p>\n", "/assets/app.js": b"console.log(1);\n", "/empty.txt": b""}


def openssl(*args):
    r = subprocess.run(["openssl"] + list(args), capture_output=True)
    if r.returncode != 0:
        raise RuntimeError("openssl %s: %s" % (args[0], r.stderr.decode()))
    return r.stdout


def fake_image(board, version, size=8192):
    """Bytes shaped like an ESP32-S3 app image with Nomad's build stamp (as tools/test_nomadfw.py)."""
    b = bytearray(size - 32)
    b[0] = 0xE9
    b[12] = 9                                         # chip id: ESP32-S3
    b[23] = 1                                         # hash appended
    stamp = ("NOMADBUILD1;board=%s;version=%s;channel=stable;commit=0123456789ab;" % (board, version)).encode() + b"\0"
    b[512:512 + len(stamp)] = stamp
    body = bytes(b)
    return body + hashlib.sha256(body).digest()


class Fixture(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory(prefix="nomad-assemble-")
        self.d = self.tmp.name
        self.keys = {n: self.make_key(n) for n in ("tz-a", "tz-b", "stranger")}
        self.trust = os.path.join(self.d, "NomadReleaseKeys.h")
        with open(self.trust, "w") as f:
            f.write(nomadfw.render_fw_release([("tz-a", self.keys["tz-a"][1]), ("tz-b", self.keys["tz-b"][1])]))
        self.releases = os.path.join(self.d, "releases")
        os.makedirs(self.releases)
        self.ewt = self.make_esp_web_tools()
        self.saved_pin = A.ESP_WEB_TOOLS["sha512"]
        A.ESP_WEB_TOOLS["sha512"] = base64.b64encode(hashlib.sha512(nomadfw.slurp(self.ewt)).digest()).decode()

    def tearDown(self):
        A.ESP_WEB_TOOLS["sha512"] = self.saved_pin
        self.tmp.cleanup()

    def make_key(self, name):
        pem = os.path.join(self.d, name + ".pem")
        openssl("ecparam", "-name", "prime256v1", "-genkey", "-noout", "-out", pem)
        der = openssl("pkey", "-in", pem, "-pubout", "-outform", "DER")
        return pem, der

    def sign(self, key, data):
        src = os.path.join(self.d, "to-sign")
        with open(src, "wb") as f:
            f.write(data)
        return openssl("dgst", "-sha256", "-sign", self.keys[key][0], src)

    def make_esp_web_tools(self, extra=None):
        path = os.path.join(self.d, "esp-web-tools.tgz")
        buf = io.BytesIO()
        with tarfile.open(fileobj=buf, mode="w:gz") as tf:
            for name, data in [("package/dist/web/install-button.js", b"export {};\n"),
                               ("package/dist/web/esp32s3-x.js", b"export {};\n"),
                               ("package/LICENSE", b"Apache-2.0\n"), ("package/README.md", b"skip me\n")] + (extra or []):
                ti = tarfile.TarInfo(name)
                ti.size = len(data)
                tf.addfile(ti, io.BytesIO(data))
        with open(path, "wb") as f:
            f.write(buf.getvalue())
        return path

    def make_release(self, tag, draft=False, signer="tz-a", unsigned=False, meta_board=None, meta_version=None,
                     ui_channels=("experimental", "stable"), ui_base=None, ui_signer=None, zip_extra=None,
                     zip_override=None, mutate=None, link_in_zip=False):
        """A release folder as fetch leaves it: release.json, the assets, SHA256SUMS."""
        v = tag[1:]
        d = os.path.join(self.releases, tag)
        os.makedirs(d)
        files = {}
        for board in A.BOARDS:
            img = fake_image(board, v)
            meta = nomadfw.meta_bytes((meta_board or {}).get(board, board), meta_version or v, "stable")
            head = nomadfw.trailer_head(img, meta)
            sig = b"" if unsigned else self.sign(signer, head)
            files[A.asset("nomadfw_unsigned" if unsigned else "nomadfw", v, board)] = img + nomadfw.trailer(head, sig)
            files[A.asset("app", v, board)] = img
            files[A.asset("bootloader", v, board)] = b"\xe9" + bytes(4000)
            files[A.asset("partitions", v, board)] = bytes(3072)
        files["boot_app0.bin"] = bytes(8192)
        fields = {"channels": list(ui_channels), "build": 2026112601, "version": v, "date": "2026-11-26",
                  "minfw": v, "boards": ["*"], "base": ui_base or "../ui/%s/" % v}
        entries = sorted(((len(b), hashlib.sha256(b).hexdigest(), p) for p, b in UI_FILES.items()),
                         key=lambda t: t[2].lower().encode())
        body = A.uim.render(fields, entries, [])
        if unsigned:
            files[A.asset("ui_manifest_unsigned", v)] = body
        else:
            files[A.asset("ui_manifest", v)] = body + b"sig " + self.sign(ui_signer or signer, body).hex().encode() + b"\n"
        zbuf = io.BytesIO()
        with zipfile.ZipFile(zbuf, "w") as z:
            for p, b in sorted((zip_override or UI_FILES).items()):
                z.writestr(p[1:], b)
            for name, b in (zip_extra or {}).items():
                z.writestr(name, b)
            if link_in_zip:
                zi = zipfile.ZipInfo("assets/link.js")
                zi.external_attr = (stat.S_IFLNK | 0o777) << 16
                z.writestr(zi, "../../../etc/passwd")
        files[A.asset("ui_zip", v)] = zbuf.getvalue()
        files["build-info.json"] = json.dumps({"format": 1, "commit": "ab" * 20}).encode()
        sums = "".join("%s  %s\n" % (hashlib.sha256(b).hexdigest(), n) for n, b in sorted(files.items()))
        if mutate:
            mutate(files)
        files["SHA256SUMS"] = sums.encode()
        for n, b in files.items():
            with open(os.path.join(d, n), "wb") as f:
                f.write(b)
        meta = {"tagName": tag, "isDraft": draft, "isPrerelease": False, "createdAt": "2026-11-26T09:00:00Z",
                "publishedAt": None if draft else "2026-11-26T10:00:00Z",
                "url": "https://github.com/tunlezah/nomad/releases/tag/" + tag}
        with open(os.path.join(d, "release.json"), "w") as f:
            json.dump(meta, f)
        return d

    def channels(self, stable=None, experimental=None, **extra):
        doc = {"format": 1, "stable": {"tag": stable}, "experimental": {"tag": experimental}}
        doc.update(extra)
        path = os.path.join(self.d, "channels.json")
        with open(path, "w") as f:
            json.dump(doc, f)
        return path

    def run_main(self, *argv):
        err = io.StringIO()
        out = io.StringIO()
        with contextlib.redirect_stderr(err), contextlib.redirect_stdout(out):
            rc = A.main(list(argv))
        return rc, out.getvalue(), err.getvalue()

    def build(self, chans, *extra, trust=None):
        out = os.path.join(self.d, "site")
        rc, so, se = self.run_main("build", "--channels", chans, "--releases", self.releases, "--esp-web-tools",
                                   self.ewt, "--trust", trust or self.trust, "--out", out, *extra)
        return rc, out, so + se

    def refused(self, chans, words, *extra):
        rc, out, msg = self.build(chans, *extra)
        self.assertEqual(rc, 2, msg)
        self.assertIn(words, msg)
        self.assertFalse(os.path.exists(out), "a refused build must leave no site")
        self.assertFalse(os.path.exists(out + ".partial"))


class Site(Fixture):
    def test_two_channels(self):
        self.make_release("v5.0.1")
        self.make_release("v5.0.2", signer="tz-b")
        rc, out, msg = self.build(self.channels("v5.0.1", "v5.0.2"))
        self.assertEqual(rc, 0, msg)
        upd = os.path.join(out, "update", "v1")
        for ch, v, signer in (("stable", "5.0.1", "tz-a"), ("experimental", "5.0.2", "tz-b")):
            raw = nomadfw.slurp(os.path.join(upd, ch, "firmware.json"))
            self.assertLess(len(raw), 2048)
            fj = json.loads(raw)
            self.assertEqual((fj["format"], fj["channel"], fj["release"]), (1, ch, "v" + v))
            self.assertEqual(sorted(fj["boards"]), sorted(A.BOARDS))
            for board, b in fj["boards"].items():
                self.assertEqual(b["version"], v)
                self.assertFalse(b["url"].startswith(("http", "/")), "urls are relative to update/v1/")
                data = nomadfw.slurp(os.path.join(upd, *b["url"].split("/")))
                self.assertEqual((len(data), hashlib.sha256(data).hexdigest()), (b["size"], b["sha256"]))
                self.assertFalse(b["usbOnly"])
                fm = json.loads(nomadfw.slurp(os.path.join(out, "flash", v, board + ".json")))
                self.assertIs(fm["new_install_prompt_erase"], True)
                parts = fm["builds"][0]["parts"]
                self.assertEqual([p["offset"] for p in parts], [0x0, 0x8000, 0xE000, 0x10000])
                for p in parts:
                    self.assertTrue(os.path.isfile(os.path.join(out, "flash", v, *p["path"].split("/"))))
                app = nomadfw.slurp(os.path.join(out, "flash", v, board, "app.bin"))
                self.assertEqual(app, data[:-512], "the flash page and OTA carry the same image")
            man = nomadfw.slurp(os.path.join(upd, ch, "ui-manifest.txt"))
            self.assertEqual(man, nomadfw.slurp(os.path.join(self.releases, "v" + v, "ui-manifest-%s.txt" % v)))
            for p, b in UI_FILES.items():
                self.assertEqual(nomadfw.slurp(os.path.join(upd, "ui", v, *p[1:].split("/"))), b)
            self.assertIn(signer, msg + nomadfw.slurp(os.path.join(out, "index.html"), text=True))
        self.assertTrue(os.path.isfile(os.path.join(out, "flash", "esp-web-tools", "install-button.js")))
        self.assertTrue(os.path.isfile(os.path.join(out, "flash", "esp-web-tools", "LICENSE")))
        self.assertFalse(os.path.exists(os.path.join(out, "flash", "esp-web-tools", "README.md")))
        index = nomadfw.slurp(os.path.join(out, "index.html"), text=True)
        flash = nomadfw.slurp(os.path.join(out, "flash", "index.html"), text=True)
        self.assertIn(nomadfw.key_id(self.keys["tz-a"][1]), index)
        self.assertIn("5.0.1/s3-usba.json", flash)
        self.assertIn("5.0.2/s3-usbc.json", flash)
        for page in (index, flash):
            self.assertNotIn("{{", page)

    def test_null_channel_is_an_empty_list(self):
        self.make_release("v5.0.2")
        rc, out, msg = self.build(self.channels(None, "v5.0.2"))
        self.assertEqual(rc, 0, msg)
        fj = json.loads(nomadfw.slurp(os.path.join(out, "update", "v1", "stable", "firmware.json")))
        self.assertEqual((fj["release"], fj["boards"]), (None, {}))
        self.assertFalse(os.path.exists(os.path.join(out, "update", "v1", "stable", "ui-manifest.txt")))
        self.assertTrue(os.path.exists(os.path.join(out, "update", "v1", "experimental", "ui-manifest.txt")))

    def test_nothing_released_with_placeholder_keys(self):
        # today's state: channels.json points at nothing and the keys are the placeholder
        placeholder = os.path.join(self.d, "placeholder.h")
        with open(placeholder, "w") as f:
            f.write(nomadfw.render_fw_release([], placeholder=True))
        rc, out, msg = self.build(os.path.join(REPO, "release", "channels.json"), trust=placeholder)
        self.assertEqual(rc, 0, msg)
        for ch in A.REQUIRED_CHANNELS:
            self.assertEqual(json.loads(nomadfw.slurp(os.path.join(out, "update", "v1", ch, "firmware.json")))["boards"], {})
        self.assertIn("No release keys yet", nomadfw.slurp(os.path.join(out, "index.html"), text=True))

    def test_usb_only_channel(self):
        self.make_release("v5.0.1")
        chans = self.channels("v5.0.1", None)
        doc = json.loads(nomadfw.slurp(chans))
        doc["stable"]["usbOnly"] = True
        with open(chans, "w") as f:
            json.dump(doc, f)
        rc, out, msg = self.build(chans)
        self.assertEqual(rc, 0, msg)
        fj = json.loads(nomadfw.slurp(os.path.join(out, "update", "v1", "stable", "firmware.json")))
        self.assertTrue(all(b["usbOnly"] for b in fj["boards"].values()))

    def test_out_must_be_empty(self):
        os.makedirs(os.path.join(self.d, "site", "old"))
        rc, out, msg = self.build(self.channels())
        self.assertEqual(rc, 2)
        self.assertIn("isn't empty", msg)


class Refusals(Fixture):
    def test_draft(self):
        self.make_release("v5.0.1", draft=True)
        self.refused(self.channels("v5.0.1"), "is a draft")

    def patch(self, d, name, change):
        """Change one file of a release folder on disk and rewrite SHA256SUMS to match, so only
        the check under test can catch it."""
        p = os.path.join(d, name)
        data = bytearray(nomadfw.slurp(p))
        change(data)
        with open(p, "wb") as f:
            f.write(data)
        with open(os.path.join(d, "SHA256SUMS"), "w") as f:
            for n in sorted(os.listdir(d)):
                if n not in ("SHA256SUMS", "release.json"):
                    f.write("%s  %s\n" % (A.sha256_file(os.path.join(d, n)), n))

    def test_unsigned_nomadfw(self):
        # an .unsigned file renamed to look signed: SHA256SUMS agrees, Nomad's check doesn't
        d = self.make_release("v5.0.1", unsigned=True)
        for b in A.BOARDS:
            os.rename(os.path.join(d, A.asset("nomadfw_unsigned", "5.0.1", b)), os.path.join(d, A.asset("nomadfw", "5.0.1", b)))
        os.rename(os.path.join(d, "ui-manifest-5.0.1.txt.unsigned"), os.path.join(d, "ui-manifest-5.0.1.txt"))
        self.patch(d, "build-info.json", lambda data: None)
        self.refused(self.channels("v5.0.1"), "sig_len (not signed)")

    def test_signed_by_a_stranger(self):
        self.make_release("v5.0.1", signer="stranger")
        self.refused(self.channels("v5.0.1"), "no key in NomadReleaseKeys.h signed it")

    def test_flipped_signature_byte(self):
        def flip(data):
            data[-512 + 46 + 60] ^= 1                   # inside the signature
        d = self.make_release("v5.0.1")
        self.patch(d, A.asset("nomadfw", "5.0.1", "s3-usba"), flip)
        self.refused(self.channels("v5.0.1"), "fails Nomad's check")

    def test_wrong_board(self):
        self.make_release("v5.0.1", meta_board={"s3-usba": "s3-usbc"})
        self.refused(self.channels("v5.0.1"), "is for board 's3-usbc'")

    def test_meta_version_isnt_the_tag(self):
        self.make_release("v5.0.1", meta_version="5.0.9")
        self.refused(self.channels("v5.0.1"), "says version '5.0.9'")

    def test_sums_mismatch(self):
        def change(files):
            files["boot_app0.bin"] = bytes(8191) + b"\x01"
        self.make_release("v5.0.1", mutate=change)
        self.refused(self.channels("v5.0.1"), "boot_app0.bin doesn't match SHA256SUMS")

    def test_ota_and_usb_images_differ(self):
        def change(data):
            data[600] ^= 1
        d = self.make_release("v5.0.1")
        self.patch(d, A.asset("app", "5.0.1", "s3-usbc"), change)
        self.refused(self.channels("v5.0.1"), "are not the same image")

    def test_ui_hash_mismatch(self):
        self.make_release("v5.0.1", zip_override=dict(UI_FILES, **{"/assets/app.js": b"console.log(2);\n"}))
        self.refused(self.channels("v5.0.1"), "doesn't match the SHA-256 the list gives")

    def test_ui_file_missing_from_zip(self):
        self.make_release("v5.0.1", zip_override={k: v for k, v in UI_FILES.items() if k != "/index.html"})
        self.refused(self.channels("v5.0.1"), "has no /index.html")

    def test_dotdot_in_zip(self):
        self.make_release("v5.0.1", zip_extra={"assets/../../evil.js": b"x"})
        self.refused(self.channels("v5.0.1"), "could escape")

    def test_absolute_path_in_zip(self):
        self.make_release("v5.0.1", zip_extra={"/etc/evil.js": b"x"})
        self.refused(self.channels("v5.0.1"), "could escape")

    def test_link_in_zip(self):
        self.make_release("v5.0.1", link_in_zip=True)
        self.refused(self.channels("v5.0.1"), "holds a link")

    def test_extra_file_in_zip(self):
        self.make_release("v5.0.1", zip_extra={"assets/extra.js": b"x"})
        self.refused(self.channels("v5.0.1"), "doesn't name")

    def test_ui_signed_by_a_stranger(self):
        self.make_release("v5.0.1", ui_signer="stranger")
        self.refused(self.channels("v5.0.1"), "interface list's signature doesn't verify")

    def test_ui_base(self):
        self.make_release("v5.0.1", ui_base="files/")
        self.refused(self.channels("v5.0.1"), "must be \"../ui/5.0.1/\"")

    def test_experimental_only_list_on_stable(self):
        self.make_release("v5.0.1", ui_channels=("experimental",))
        rc, out, msg = self.build(self.channels(None, "v5.0.1"))
        self.assertEqual(rc, 0, msg)                    # fine on experimental
        shutil.rmtree(out)
        self.refused(self.channels("v5.0.1", None), "is signed for experimental, not stable")

    def test_size_cap(self):
        self.make_release("v5.0.1")
        self.refused(self.channels("v5.0.1"), "cap", "--max-bytes", "20000")

    def test_esp_web_tools_pin(self):
        A.ESP_WEB_TOOLS["sha512"] = self.saved_pin       # the real pin: the fake tarball fails it
        self.refused(self.channels(), "isn't the pinned one")

    def test_esp_web_tools_link(self):
        buf = io.BytesIO()
        with tarfile.open(fileobj=buf, mode="w:gz") as tf:
            ti = tarfile.TarInfo("package/dist/web/install-button.js")
            ti.type = tarfile.SYMTYPE
            ti.linkname = "/etc/passwd"
            tf.addfile(ti)
        with open(self.ewt, "wb") as f:
            f.write(buf.getvalue())
        A.ESP_WEB_TOOLS["sha512"] = base64.b64encode(hashlib.sha512(buf.getvalue()).digest()).decode()
        self.refused(self.channels(), "esp-web-tools: refusing")

    def test_no_keys(self):
        self.make_release("v5.0.1")
        placeholder = os.path.join(self.d, "placeholder.h")
        with open(placeholder, "w") as f:
            f.write(nomadfw.render_fw_release([], placeholder=True))
        rc, out, msg = self.build(self.channels("v5.0.1"), trust=placeholder)
        self.assertEqual(rc, 2)
        self.assertIn("has no keys", msg)


class Channels(Fixture):
    def test_committed_file(self):
        path = os.path.join(REPO, "release", "channels.json")
        chans = A.parse_channels(nomadfw.slurp(path, text=True))
        self.assertEqual({c: v["tag"] for c, v in chans.items()}, {"stable": None, "experimental": None})
        self.assertEqual(nomadfw.slurp(path, text=True), A.render_channels(chans), "keep set-channel's layout")

    def test_shapes_refused(self):
        bad = [
            '{"format": 2, "stable": {"tag": null}, "experimental": {"tag": null}}',
            '{"format": 1, "stable": {"tag": null}}',
            '{"format": 1, "stable": {"tag": null}, "experimental": {"tag": null}, "stabel": {"tag": null}}',
            '{"format": 1, "stable": {"tag": "5.0.1"}, "experimental": {"tag": null}}',
            '{"format": 1, "stable": {"tag": "v5.1-rc1"}, "experimental": {"tag": null}}',
            '{"format": 1, "stable": {"tag": null, "usbOnly": "yes"}, "experimental": {"tag": null}}',
            '{"format": 1, "stable": {"tag": null, "url": "x"}, "experimental": {"tag": null}}',
            '{"format": 1, "stable": "v5.0.1", "experimental": {"tag": null}}',
            'not json']
        for text in bad:
            with self.assertRaises(A.Refused, msg=text):
                A.parse_channels(text)

    def test_set_channel(self):
        path = os.path.join(self.d, "channels.json")
        shutil.copy(os.path.join(REPO, "release", "channels.json"), path)
        self.assertEqual(self.run_main("set-channel", path, "experimental", "v5.0.2")[0], 0)
        self.assertEqual(self.run_main("set-channel", path, "bench-test", "v5.0.2")[0], 0)
        chans = A.parse_channels(nomadfw.slurp(path, text=True))
        self.assertEqual((chans["stable"]["tag"], chans["experimental"]["tag"], chans["bench-test"]["tag"]),
                         (None, "v5.0.2", "v5.0.2"))
        self.assertEqual(self.run_main("set-channel", path, "experimental", "none")[0], 0)
        self.assertIsNone(A.parse_channels(nomadfw.slurp(path, text=True))["experimental"]["tag"])
        self.assertEqual(self.run_main("set-channel", path, "stable", "5.0.1")[0], 2)
        self.assertEqual(self.run_main("set-channel", path, "nightly", "v5.0.1")[0], 2)


class Publishing(Fixture):
    """The pieces publish.sh uses: check-release on a draft, fetch and previous-ui with gh."""

    def fake_gh(self):
        """A `gh` that serves self.releases: release view/download/list, as the real one would."""
        bindir = os.path.join(self.d, "bin")
        os.makedirs(bindir, exist_ok=True)
        script = os.path.join(bindir, "gh")
        with open(script, "w") as f:
            f.write("#!%s -I\n" % sys.executable + r'''
import fnmatch, json, os, shutil, sys
root = os.environ["FAKE_GH_ROOT"]
a = sys.argv[1:]
def opt(name):
    return [a[i + 1] for i, x in enumerate(a) if x == name]
if a[:2] == ["release", "list"]:
    rows = []
    for tag in sorted(os.listdir(root)):
        m = json.load(open(os.path.join(root, tag, "release.json")))
        if not m["isDraft"]:
            rows.append({"tagName": tag, "publishedAt": m["publishedAt"], "isDraft": False})
    print(json.dumps(rows)); sys.exit(0)
tag = a[2]
d = os.path.join(root, tag)
if not os.path.isdir(d):
    print("release not found", file=sys.stderr); sys.exit(1)
if a[:2] == ["release", "view"]:
    m = json.load(open(os.path.join(d, "release.json")))
    m["assets"] = [{"name": n} for n in sorted(os.listdir(d)) if n != "release.json"]
    print(json.dumps(m)); sys.exit(0)
if a[:2] == ["release", "download"]:
    out = opt("--dir")[0]
    for n in os.listdir(d):
        if n != "release.json" and any(fnmatch.fnmatchcase(n, p) for p in opt("--pattern")):
            shutil.copy(os.path.join(d, n), os.path.join(out, n))
    sys.exit(0)
sys.exit(2)
''')
        os.chmod(script, 0o755)
        return {"PATH": bindir + os.pathsep + os.environ.get("PATH", ""), "FAKE_GH_ROOT": self.releases}

    def with_env(self, env, fn):
        saved = {k: os.environ.get(k) for k in env}
        os.environ.update(env)
        try:
            return fn()
        finally:
            for k, v in saved.items():
                if v is None:
                    os.environ.pop(k, None)
                else:
                    os.environ[k] = v

    def test_check_release_on_an_unsigned_draft(self):
        d = self.make_release("v5.0.3", draft=True, unsigned=True)
        rc, out, err = self.run_main("check-release", "--dir", d, "--tag", "v5.0.3", "--draft", "--trust", self.trust)
        self.assertEqual(rc, 0, err)
        self.assertIn("unsigned", out)
        rc, out, err = self.run_main("check-release", "--dir", d, "--tag", "v5.0.3", "--trust", self.trust)
        self.assertEqual(rc, 2)
        self.assertIn("is a draft", err)

    def test_fetch_then_build(self):
        self.make_release("v5.0.1")
        self.make_release("v5.0.2", draft=True)
        env = self.fake_gh()
        got = os.path.join(self.d, "got")
        chans = self.channels("v5.0.1")
        rc, out, err = self.with_env(env, lambda: self.run_main("fetch", "--channels", chans, "--into", got))
        self.assertEqual(rc, 0, err)
        self.assertEqual(sorted(os.listdir(os.path.join(got, "v5.0.1"))),
                         sorted(A.asset_names("5.0.1", A.SITE_NEEDS) + ["release.json"]))
        rc, out, err = self.with_env(env, lambda: self.run_main("fetch", "--tag", "v5.0.2", "--into", got))
        self.assertEqual(rc, 2)
        self.assertIn("is a draft", err)
        self.releases = got
        rc, site, msg = self.build(chans)
        self.assertEqual(rc, 0, msg)

    def test_previous_ui(self):
        env = self.fake_gh()
        into = os.path.join(self.d, "prev")
        rc, out, err = self.with_env(env, lambda: self.run_main("previous-ui", "--into", into))
        self.assertEqual((rc, out), (0, ""), "no releases yet: no previous list")
        self.make_release("v5.0.1")
        d2 = self.make_release("v5.0.2")
        with open(os.path.join(d2, "release.json")) as f:
            meta = json.load(f)
        meta["publishedAt"] = "2026-11-27T10:00:00Z"
        with open(os.path.join(d2, "release.json"), "w") as f:
            json.dump(meta, f)
        self.make_release("v5.0.3", draft=True)
        rc, out, err = self.with_env(env, lambda: self.run_main("previous-ui", "--into", into))
        self.assertEqual(out.strip(), os.path.join(into, "ui-manifest-5.0.2.txt"))
        rc, out, err = self.with_env(env, lambda: self.run_main("previous-ui", "--into", into,
                                                                 "--before", "2026-11-27T00:00:00Z"))
        self.assertEqual(out.strip(), os.path.join(into, "ui-manifest-5.0.1.txt"))


class UiAssets(Fixture):
    """tools/release/ui-assets.sh: CI makes the interface files with it, and publish.sh makes
    them again from the tag and needs the same bytes, so it must depend only on its inputs."""

    def run_ui_assets(self, out, *extra):
        tpl = os.path.join(self.d, "template")
        if not os.path.isdir(tpl):
            for p, b in UI_FILES.items():
                os.makedirs(os.path.dirname(os.path.join(tpl, p[1:])), exist_ok=True)
                with open(os.path.join(tpl, p[1:]), "wb") as f:
                    f.write(b)
            os.makedirs(os.path.join(tpl, "Movies"))
            with open(os.path.join(tpl, "Movies", "film.mp4"), "wb") as f:
                f.write(b"not interface")                     # not an interface path: left out
        env = dict(os.environ, SOURCE_DATE_EPOCH="1764150000")  # 2025-11-26
        r = subprocess.run(["bash", os.path.join(HERE, "ui-assets.sh"), "--version", "5.0.2", "--out", out,
                            "--template", tpl] + list(extra), capture_output=True, text=True, env=env)
        self.assertEqual(r.returncode, 0, r.stderr)
        return (nomadfw.slurp(os.path.join(out, "ui-manifest-5.0.2.txt.unsigned")),
                nomadfw.slurp(os.path.join(out, "nomad-ui-5.0.2.zip")))

    def test_same_inputs_same_bytes(self):
        a = self.run_ui_assets(os.path.join(self.d, "a"), "--no-previous")
        b = self.run_ui_assets(os.path.join(self.d, "b"), "--no-previous")
        self.assertEqual(a, b)
        fields, files, who, entries = A.check_ui(a[0], os.path.join(self.d, "a", "nomad-ui-5.0.2.zip"), "5.0.2", [],
                                                 signed=False)
        self.assertEqual((fields["build"], fields["channels"], fields["minfw"]), (2025112601, ["experimental", "stable"], "5.0.2"))
        self.assertEqual(sorted(p for _, _, p in files), sorted(UI_FILES))

    def test_build_number_rises_above_the_previous(self):
        prev = os.path.join(self.d, "prev.txt")
        fields = {"channels": ["experimental", "stable"], "build": 2025112607, "version": "5.0.1",
                  "date": "2025-11-26", "minfw": "5.0.1", "boards": ["*"], "base": "../ui/5.0.1/"}
        gone = (5, hashlib.sha256(b"gone!").hexdigest(), "/old-page.html")
        with open(prev, "wb") as f:
            f.write(A.uim.render(fields, [gone], []))
        body, _ = self.run_ui_assets(os.path.join(self.d, "c"), "--previous", prev)
        f, files, removes, _, _ = A.uim.parse(body)
        self.assertEqual(f["build"], 2025112608)
        self.assertIn("/old-page.html", removes)       # with whatever tools/ui-removed.txt lists


class Assets(unittest.TestCase):
    def test_names(self):
        self.assertEqual(A.asset("ui_manifest", "5.0.1"), "ui-manifest-5.0.1.txt")        # D3
        self.assertEqual(A.asset("nomadfw", "5.0.1", "s3-usbc"), "nomad-5.0.1-s3-usbc.nomadfw")
        with self.assertRaises(A.Refused):
            A.asset("app", "5.0.1")

    def test_build_sh_names_match(self):
        # tools/build.sh writes the firmware files under these names: keep the two in step
        text = nomadfw.slurp(os.path.join(REPO, "tools", "build.sh"), text=True)
        for needle in ('n="nomad-$VERSION-$board"', '"$OUT/$n.bin"', '"$OUT/$n-bootloader.bin"',
                       '"$OUT/$n-partitions.bin"', '"$OUT/boot_app0.bin"', '"$OUT/$n.nomadfw.unsigned"',
                       '"$OUT/build-info.json"', '"$OUT/SHA256SUMS"'):
            self.assertIn(needle, text)


if __name__ == "__main__":
    unittest.main(verbosity=1)
