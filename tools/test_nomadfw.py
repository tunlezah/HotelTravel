#!/usr/bin/env python3
"""Tests for tools/nomadfw.py (plan 6.7 §7 H1). Run: python3 -I -m unittest tools/test_nomadfw.py

Everything runs on synthetic images and keys made in a temporary folder, plus the real trailer of
upstream's published 5.0 USB-A file (tools/fwtest/vectors), so no network and no toolchain are
needed. Needs the `cryptography` package (tools/requirements-release.txt).
"""
import hashlib
import json
import os
import re
import shlex
import stat
import struct
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import nomadfw  # noqa: E402

slurp = nomadfw.slurp
TOOL = os.path.join(HERE, "nomadfw.py")
VEC = os.path.join(HERE, "fwtest", "vectors")
FW = os.path.join(os.path.dirname(HERE), "firmware", "JcorpNomadProject")


def fake_image(board="s3-usba", version="5.0.1", channel="stable", commit="0123456789ab",
               size=8192, chip=9, stamps=1, magic=0xE9, digest=True, appw="board"):
    """Bytes shaped like an ESP32-S3 app image: header, app description, build stamp(s),
    padding, and the appended SHA-256 the bootloader checks."""
    b = bytearray(size - 32)
    b[0] = magic
    struct.pack_into("<H", b, 12, chip)
    b[23] = 1                                         # hash_appended
    struct.pack_into("<I", b, 32, 0xABCD5432)         # esp_app_desc_t magic
    b[48:48 + 6] = b"5.0.1\0"
    b[144:144 + 7] = b"v5.5.1\0"
    b[176:208] = hashlib.sha256(b"elf").digest()
    stamp = ("NOMADBUILD1;board=%s;version=%s;channel=%s;commit=%s;" % (board, version, channel, commit)
             + ("appw=%s;" % appw if appw else "")).encode() + b"\0"
    at = 512
    for _ in range(stamps):
        b[at:at + len(stamp)] = stamp
        at += 256
    body = bytes(b)
    tail = hashlib.sha256(body).digest() if digest else bytes(32)
    return body + tail


def run(*args, env=None):
    e = dict(os.environ)
    e.update(env or {})
    return subprocess.run([sys.executable, "-I", TOOL] + list(args), capture_output=True, text=True, env=e)


class Base(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.d = self.tmp.name
        self.env = {"NOMAD_KEY_PASSPHRASE": "correct horse battery staple 42"}

    def tearDown(self):
        self.tmp.cleanup()

    def path(self, name):
        return os.path.join(self.d, name)

    def keygen(self, name, *extra):
        r = run("keygen", "--name", name, "--dir", self.d, *extra, env=self.env)
        self.assertEqual(r.returncode, 0, r.stderr)
        return r

    def write(self, name, data):
        p = self.path(name)
        with open(p, "wb") as f:
            f.write(data)
        return p


class Headers(Base):
    def test_fw_single_matches_committed_header(self):
        # header --format fw-single from the DER in NomadFirmwareKey.h reproduces its lines 8-18
        committed = slurp(os.path.join(FW, "NomadFirmwareKey.h"), text=True).splitlines(True)
        der = slurp(os.path.join(VEC, "upstream-key.der"))
        out = self.path("k.h")
        r = run("header", "--format", "fw-single", "--pub", "up=" + os.path.join(VEC, "upstream-key.der"), "--out", out)
        self.assertEqual(r.returncode, 0, r.stderr)
        mine = slurp(out, text=True)
        self.assertIn("".join(committed[7:18]), mine)
        self.assertEqual(nomadfw.header_keys(mine, out)[0][1], der)

    def test_fw_release_round_trip_and_placeholder(self):
        self.keygen("a", "--no-passphrase")
        self.keygen("b", "--no-passphrase")
        out = self.path("NomadReleaseKeys.h")
        r = run("header", "--format", "fw-release", "--pub", "tunlezah-2026a=" + self.path("a.pub.der"),
                "--pub", "tunlezah-2026b=" + self.path("b.pub.pem"), "--out", out)
        self.assertEqual(r.returncode, 0, r.stderr)
        keys = nomadfw.header_keys(slurp(out, text=True), out)
        self.assertEqual([k[0] for k in keys], ["tunlezah-2026a", "tunlezah-2026b"])
        self.assertEqual(keys[0][1], slurp(self.path("a.pub.der")))
        text = slurp(out, text=True)
        self.assertIn("#define NOMAD_FW_KEY_COUNT 2", text)
        self.assertIn("id " + nomadfw.key_id(keys[0][1]), text)
        ph = self.path("ph.h")
        self.assertEqual(run("header", "--format", "fw-release", "--placeholder", "--out", ph).returncode, 0)
        t = slurp(ph, text=True)
        self.assertIn("#define NOMAD_FW_KEY_COUNT 0", t)
        self.assertIn("#warning", t)
        self.assertEqual(nomadfw.header_keys(t, ph), [])

    def test_header_refuses_bad_keys(self):
        bad = self.write("bad.der", b"\x30" * 91)
        self.assertNotEqual(run("header", "--format", "fw-single", "--pub", "x=" + bad, "--out", self.path("o.h")).returncode, 0)
        self.keygen("a", "--no-passphrase")
        self.assertNotEqual(run("header", "--format", "fw-single", "--pub", "x=" + self.path("a.key.pem"),
                                "--out", self.path("o.h")).returncode, 0)          # a private key


class Keygen(Base):
    def test_private_key_mode_no_overwrite_no_leak(self):
        r = self.keygen("tunlezah-2026a")
        key = self.path("tunlezah-2026a.key.pem")
        self.assertEqual(stat.S_IMODE(os.stat(key).st_mode), 0o600)
        pem = slurp(key)
        self.assertIn(b"ENCRYPTED PRIVATE KEY", pem)
        out = r.stdout + r.stderr
        self.assertNotIn("PRIVATE", out)
        body = b"".join(pem.splitlines()[1:-1]).decode()
        for i in range(0, len(body) - 16, 16):
            self.assertNotIn(body[i:i + 16], out)
        from cryptography.hazmat.primitives import serialization
        k = serialization.load_pem_private_key(pem, password=self.env["NOMAD_KEY_PASSPHRASE"].encode())
        scalar = "%064x" % k.private_numbers().private_value
        self.assertNotIn(scalar, out.lower())
        self.assertNotIn(scalar[:16], out.lower())
        der = slurp(self.path("tunlezah-2026a.pub.der"))
        self.assertIn(nomadfw.key_id(der), r.stdout)
        self.assertIn(hashlib.sha256(der).hexdigest(), r.stdout)
        again = run("keygen", "--name", "tunlezah-2026a", "--dir", self.d, env=self.env)
        self.assertNotEqual(again.returncode, 0)
        self.assertEqual(slurp(key), pem)                  # untouched

    def test_short_passphrase_refused(self):
        r = run("keygen", "--name", "k", "--dir", self.d, env={"NOMAD_KEY_PASSPHRASE": "short"})
        self.assertNotEqual(r.returncode, 0)
        self.assertFalse(os.path.exists(self.path("k.key.pem")))

    def test_dev_key_writes_bench_header(self):
        h = self.path("NomadFirmwareKeyDev.h")
        self.keygen("bench", "--dev", "fw", "--header-out", h)
        keys = nomadfw.header_keys(slurp(h, text=True), h)
        self.assertEqual(keys[0][1], slurp(self.path("bench.pub.der")))
        self.assertIn("Never commit it", slurp(h, text=True))


class PackVerify(Base):
    def setUp(self):
        super().setUp()
        self.keygen("prim")
        self.keygen("back")
        self.trust = self.path("NomadReleaseKeys.h")
        r = run("header", "--format", "fw-release", "--pub", "prim=" + self.path("prim.pub.der"),
                "--pub", "back=" + self.path("back.pub.der"), "--out", self.trust)
        self.assertEqual(r.returncode, 0, r.stderr)
        self.img = self.write("app.bin", fake_image())

    def pack(self, *extra, key="prim", out="app.nomadfw"):
        return run("pack", "--image", self.img, "--out", self.path(out), "--key", self.path(key + ".key.pem"),
                   "--trust", self.trust, *extra, env=self.env)

    def test_pack_verify_and_deterministic(self):
        self.assertEqual(self.pack().returncode, 0)
        self.assertEqual(self.pack(out="again.nomadfw").returncode, 0)
        a, b = slurp(self.path("app.nomadfw")), slurp(self.path("again.nomadfw"))
        self.assertEqual(a, b)                                       # RFC 6979 nonces
        r = run("verify", self.path("app.nomadfw"), "--trust", self.trust, "--json", "--image", self.img)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        j = json.loads(r.stdout)
        self.assertEqual((j["board"], j["version"], j["channel"], j["signer"]), ("s3-usba", "5.0.1", "stable", "prim"))
        self.assertEqual(j["stamp"]["commit"], "0123456789ab")

    def test_stamp_says_where_the_hotspot_password_comes_from(self):
        # appw: "board" (each board makes its own; what tools/build.sh --release needs),
        # "builtin" (compiled in), or absent in a stamp from before the field existed
        for appw, want in (("board", "board"), ("builtin", "builtin"), (None, None)):
            img = self.write("appw-%s.bin" % appw, fake_image(appw=appw))
            r = run("info", "--json", img)
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            st = json.loads(r.stdout)["stamps"]
            self.assertEqual(len(st), 1)
            self.assertEqual((st[0]["board"], st[0]["commit"], st[0]["appw"]), ("s3-usba", "0123456789ab", want))
        img = self.write("appw-odd.bin", fake_image(appw="maybe"))               # anything else isn't a stamp
        self.assertEqual(json.loads(run("info", "--json", img).stdout)["stamps"], [])
        src = slurp(os.path.join(FW, "NomadSupport.h")).decode()
        self.assertIn('";appw=" NOMAD_AP_PW_MODE ";"', src)                     # the firmware writes it

    def test_backup_key_and_channel_override(self):
        self.assertEqual(self.pack("--channel", "experimental", key="back").returncode, 0)
        j = json.loads(run("verify", self.path("app.nomadfw"), "--trust", self.trust, "--json").stdout)
        self.assertEqual((j["signer"], j["channel"]), ("back", "experimental"))

    def test_unsigned_then_sign(self):
        r = run("pack", "--image", self.img, "--out", self.path("u.nomadfw.unsigned"), "--unsigned")
        self.assertEqual(r.returncode, 0, r.stderr)
        v = json.loads(run("verify", self.path("u.nomadfw.unsigned"), "--trust", self.trust, "--json").stdout)
        self.assertEqual(v["code"], "sig_len")
        r = run("sign", self.path("u.nomadfw.unsigned"), "--out", self.path("s.nomadfw"), "--key",
                self.path("prim.key.pem"), "--trust", self.trust, "--image", self.img, env=self.env)
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertEqual(self.pack(out="direct.nomadfw").returncode, 0)
        self.assertEqual(slurp(self.path("s.nomadfw")), slurp(self.path("direct.nomadfw")))
        # a CI image that differs from the owner's rebuild is never signed
        other = self.write("other.bin", fake_image(commit="ba9876543210"))
        r = run("sign", self.path("u.nomadfw.unsigned"), "--out", self.path("x.nomadfw"), "--key",
                self.path("prim.key.pem"), "--trust", self.trust, "--image", other, env=self.env)
        self.assertEqual(r.returncode, 2)
        self.assertFalse(os.path.exists(self.path("x.nomadfw")))

    def test_sign_cmd_openssl(self):
        if subprocess.run(["sh", "-c", "command -v openssl"], capture_output=True).returncode:
            self.skipTest("no openssl")
        self.keygen("plain", "--no-passphrase")
        trust = self.path("plain.h")
        run("header", "--format", "fw-single", "--pub", "plain=" + self.path("plain.pub.der"), "--out", trust)
        cmd = "openssl dgst -sha256 -sign %s -out {out} {in}" % shlex.quote(self.path("plain.key.pem"))
        r = run("pack", "--image", self.img, "--out", self.path("o.nomadfw"), "--sign-cmd", cmd, "--trust", trust)
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertEqual(run("verify", self.path("o.nomadfw"), "--trust", trust).returncode, 0)

    def refused(self, r, code=2):
        self.assertEqual(r.returncode, code, r.stdout + r.stderr)
        self.assertFalse(os.path.exists(self.path("app.nomadfw")))

    def test_refusals(self):
        self.refused(self.pack("--board", "s3-usbc"))                                  # stamp says s3-usba
        self.img = self.write("rc.bin", fake_image(version="5.1-rc1"))                  # no stamp match: not numeric
        self.refused(self.pack("--board", "s3-usba", "--version", "5.1-rc1"))
        self.img = self.write("ns.bin", fake_image(stamps=0))
        self.refused(self.pack("--board", "s3-usba", "--version", "5.1-rc1"))          # numeric versions only
        self.refused(self.pack())                                                      # no stamp, no --board
        self.img = self.write("big.bin", fake_image(size=nomadfw.SLOT + 16))
        self.refused(self.pack())
        self.img = self.write("magic.bin", fake_image(magic=0xE8))
        self.refused(self.pack())
        self.img = self.write("chip.bin", fake_image(chip=0))
        self.refused(self.pack())
        self.img = self.write("digest.bin", fake_image(digest=False))
        self.refused(self.pack())
        self.img = self.write("two.bin", fake_image(stamps=2))
        self.refused(self.pack())
        self.img = self.write("ok.bin", fake_image())
        # a signer whose signature doesn't verify against --trust
        self.keygen("stranger")
        self.refused(self.pack(key="stranger"), 3)
        # a --sign-cmd that writes garbage
        junk = self.write("junk.py", b"import sys\nopen(sys.argv[2],'wb').write(b'0garbage')\n")
        cmd = "%s -I %s {in} {out}" % (shlex.quote(sys.executable), shlex.quote(junk))
        self.refused(run("pack", "--image", self.img, "--out", self.path("app.nomadfw"), "--sign-cmd", cmd,
                         "--trust", self.trust), 3)
        # a meta too long for the trailer (only reachable by a caller bypassing the checks)
        with self.assertRaises(nomadfw.ToolError):
            nomadfw.pack_trailer(slurp(self.img), "s3-usba", "5.0.1", "x" * 400, None, [])

    def test_verify_catches_damage(self):
        self.assertEqual(self.pack().returncode, 0)
        data = bytearray(slurp(self.path("app.nomadfw")))
        data[1000] ^= 1
        bad = self.write("bad.nomadfw", bytes(data))
        j = json.loads(run("verify", bad, "--trust", self.trust, "--json").stdout)
        self.assertEqual(j["code"], "image_sha")
        self.keygen("stranger")
        other = self.path("other.h")
        run("header", "--format", "fw-single", "--pub", "s=" + self.path("stranger.pub.der"), "--out", other)
        j = json.loads(run("verify", self.path("app.nomadfw"), "--trust", other, "--json").stdout)
        self.assertEqual(j["code"], "bad_sig")
        ph = self.path("ph.h")
        run("header", "--format", "fw-release", "--placeholder", "--out", ph)
        j = json.loads(run("verify", self.path("app.nomadfw"), "--trust", ph, "--json").stdout)
        self.assertEqual(j["code"], "no_key")
        self.assertEqual(run("verify", self.path("app.nomadfw"), "--trust", self.trust, "--board", "s3-usbc").returncode, 2)

    def test_padding_written_as_zeros_and_required(self):
        # pack and sign both end the trailer in zeros
        self.assertEqual(self.pack().returncode, 0)
        r = run("pack", "--image", self.img, "--out", self.path("u.nomadfw.unsigned"), "--unsigned")
        self.assertEqual(r.returncode, 0, r.stderr)
        r = run("sign", self.path("u.nomadfw.unsigned"), "--out", self.path("s.nomadfw"), "--key",
                self.path("prim.key.pem"), "--trust", self.trust, env=self.env)
        self.assertEqual(r.returncode, 0, r.stderr)
        for name in ("app.nomadfw", "s.nomadfw", "u.nomadfw.unsigned"):
            t = slurp(self.path(name))[-512:]
            sig_at = 46 + struct.unpack_from("<H", t, 44)[0]
            end = sig_at + 2 + struct.unpack_from("<H", t, sig_at)[0]
            self.assertGreater(512 - end, 300, name)
            self.assertEqual(t[end:], bytes(512 - end), name)
        # one changed padding byte, first or last: the signature still checks out, the file doesn't
        good = slurp(self.path("app.nomadfw"))
        t = good[-512:]
        end = 46 + struct.unpack_from("<H", t, 44)[0]
        end += 2 + struct.unpack_from("<H", t, end)[0]
        for at in (len(good) - 512 + end, len(good) - 1):
            data = bytearray(good)
            data[at] = 0x01
            bad = self.write("pad.nomadfw", bytes(data))
            r = run("verify", bad, "--trust", self.trust, "--json")
            self.assertEqual(r.returncode, 2, r.stdout)
            self.assertEqual(json.loads(r.stdout)["code"], "padding")
            self.assertNotIn("signer", json.loads(r.stdout))   # refused before any key is tried
        # a re-sign of a file with changed padding is refused (it is already signed)
        r = run("sign", bad, "--out", self.path("x.nomadfw"), "--key", self.path("prim.key.pem"),
                "--trust", self.trust, env=self.env)
        self.assertEqual(r.returncode, 2)
        self.assertFalse(os.path.exists(self.path("x.nomadfw")))


class Upstream(unittest.TestCase):
    """The trailer of upstream's published 5.0 USB-A file, byte for byte."""
    def setUp(self):
        self.t = slurp(os.path.join(VEC, "upstream-5.0-main-s3-usba.trailer"))
        self.j = json.loads(slurp(os.path.join(VEC, "upstream-5.0-main-s3-usba.json"), text=True))
        self.key = slurp(os.path.join(VEC, "upstream-key.der"))

    def test_golden_verifies(self):
        code, meta, who = nomadfw.parse_trailer(self.t, self.j["total"], bytes.fromhex(self.j["imageSha"]),
                                                [("upstream", self.key)])
        self.assertEqual((code, who), ("ok", 0))
        self.assertEqual(meta, {"board": "s3-usba", "version": "5.0", "channel": "main"})

    def test_our_head_is_upstreams(self):
        meta = nomadfw.meta_bytes("s3-usba", "5.0", "main")
        head = nomadfw.trailer_head_for(self.j["total"] - 512, bytes.fromhex(self.j["imageSha"]), meta)
        self.assertEqual(self.t[:len(head)], head)
        sig_len = struct.unpack_from("<H", self.t, len(head))[0]
        self.assertTrue(70 <= sig_len <= 72)
        self.assertEqual(self.t[len(head) + 2 + sig_len:], bytes(512 - len(head) - 2 - sig_len))

    def test_wrong_key_or_flipped_bit(self):
        sha = bytes.fromhex(self.j["imageSha"])
        self.assertEqual(nomadfw.parse_trailer(self.t, self.j["total"], sha, [])[0], "no_key")
        t = bytearray(self.t)
        t[60] ^= 1
        self.assertEqual(nomadfw.parse_trailer(bytes(t), self.j["total"], sha, [("u", self.key)])[0], "bad_sig")

    def test_padding(self):
        # upstream's own file ends in zeros, and any other byte there is refused
        sha = bytes.fromhex(self.j["imageSha"])
        t = bytearray(self.t)
        t[511] = 0xFF
        self.assertEqual(nomadfw.parse_trailer(bytes(t), self.j["total"], sha, [("u", self.key)]), ("padding", None, -1))
        self.assertEqual(nomadfw.parse_trailer(bytes(t), self.j["total"], sha, [])[0], "padding")


if __name__ == "__main__":
    unittest.main()
