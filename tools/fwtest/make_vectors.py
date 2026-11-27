#!/usr/bin/env python3
"""Write the .nomadfw trailer vectors tools/fwtest checks (plan 6.7 §7 H2).

    python3 -I tools/fwtest/make_vectors.py OUT_DIR

Each vector is one trailer (OUT_DIR/<name>.trailer, 512 bytes) plus a line in OUT_DIR/vectors.txt:

    <name> <total> <image sha256 hex> <key files, comma-separated, or -> <code> <signer> <board|-> <version|-> <channel|->

<code>/<signer>/<meta> are what tools/nomadfw.py's parse_trailer returns for it, and this script
first checks that matches the failure the vector was made for. fwtest.cpp then runs the
firmware's own fwParseTrailer (NomadFwTrailer.h) on the same bytes and must get the same
answer, so the two implementations can't drift apart. Keys are made fresh on every run.
"""
import hashlib
import json
import os
import random
import shutil
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
import nomadfw  # noqa: E402
from cryptography.hazmat.primitives import hashes, serialization  # noqa: E402
from cryptography.hazmat.primitives.asymmetric import ec  # noqa: E402


def der_of(key):
    return key.public_key().public_bytes(serialization.Encoding.DER,
                                         serialization.PublicFormat.SubjectPublicKeyInfo)


def sign(key, data):
    return key.sign(data, ec.ECDSA(hashes.SHA256()))


def main(out):
    os.makedirs(out, exist_ok=True)
    k1, k2, k3 = (ec.generate_private_key(ec.SECP256R1()) for _ in range(3))
    keys = {"primary.der": der_of(k1), "backup.der": der_of(k2), "stranger.der": der_of(k3)}
    for name, der in keys.items():
        with open(os.path.join(out, name), "wb") as f:
            f.write(der)
    shutil.copy(os.path.join(HERE, "vectors", "upstream-key.der"), os.path.join(out, "upstream-key.der"))
    keys["upstream-key.der"] = nomadfw.slurp(os.path.join(out, "upstream-key.der"))

    image = bytes(range(256)) * 40                       # any bytes: only their hash matters here
    total = len(image) + 512
    sha = hashlib.sha256(image).digest()
    good_meta = nomadfw.meta_bytes("s3-usba", "5.0.1", "stable")

    def make(meta=good_meta, key=k1, size=None, img_sha=sha, sig_edit=None, sig=None, magic=b"NOMADFW1"):
        head = magic + struct.pack("<I", len(image) if size is None else size) + img_sha + \
            struct.pack("<H", len(meta)) + meta
        s = sign(key, head) if sig is None else sig
        if sig_edit:
            s = sig_edit(s)
        t = head + struct.pack("<H", len(s)) + s
        return (t + bytes(512 - len(t)))[:512]

    def raw(meta_len_field=None, sig_len_field=None):
        t = bytearray(make())
        if meta_len_field is not None:
            struct.pack_into("<H", t, 44, meta_len_field)
        if sig_len_field is not None:
            struct.pack_into("<H", t, 46 + len(good_meta), sig_len_field)
        return bytes(t)

    flip = lambda s: s[:-3] + bytes([s[-3] ^ 1]) + s[-2:]

    def padded(t, at, value=1):
        """t with one byte of its zero padding set; at counts from the end of the signature
        (0 = the first padding byte), or from the trailer's end when negative."""
        t = bytearray(t)
        sig_at = 46 + struct.unpack_from("<H", t, 44)[0]
        end = sig_at + 2 + struct.unpack_from("<H", t, sig_at)[0]
        t[end + at if at >= 0 else 512 + at] = value
        return bytes(t)
    vectors = [
        # name, trailer, total, image sha the device computed, trusted keys, expected code
        ("valid", make(), total, sha, ["primary.der", "backup.der"], "ok"),
        ("backup-key", make(key=k2), total, sha, ["primary.der", "backup.der"], "ok"),
        ("bad-magic", make(magic=b"NOMADFW2"), total, sha, ["primary.der"], "not_ours"),
        ("size-minus-1", make(), total - 1, sha, ["primary.der"], "size"),
        ("size-field", make(size=len(image) + 1), total, sha, ["primary.der"], "size"),
        ("image-byte-flipped", make(), total, hashlib.sha256(image[:-1] + b"\x00").digest(), ["primary.der"], "image_sha"),
        ("meta-len-0", raw(meta_len_field=0), total, sha, ["primary.der"], "meta_len"),
        ("meta-len-465", raw(meta_len_field=465), total, sha, ["primary.der"], "meta_len"),
        ("meta-len-464", raw(meta_len_field=464), total, sha, ["primary.der"], "sig_len"),
        ("sig-len-0", raw(sig_len_field=0), total, sha, ["primary.der"], "sig_len"),
        ("sig-len-too-long", raw(sig_len_field=512 - 46 - len(good_meta) - 1), total, sha, ["primary.der"], "sig_len"),
        ("sig-len-padded", raw(sig_len_field=100), total, sha, ["primary.der"], "bad_sig"),
        ("sig-byte-flipped", make(sig_edit=flip), total, sha, ["primary.der"], "bad_sig"),
        ("wrong-key", make(key=k3), total, sha, ["primary.der", "backup.der"], "bad_sig"),
        ("meta-not-json", make(meta=b'{"board":"s3-usba",'), total, sha, ["primary.der"], "meta_json"),
        ("meta-board-24", make(meta=nomadfw.meta_bytes("x" * 24, "5.0.1", "stable")), total, sha, ["primary.der"], "meta_json"),
        ("meta-board-23", make(meta=nomadfw.meta_bytes("x" * 23, "5.0.1", "stable")), total, sha, ["primary.der"], "ok"),
        ("meta-missing-field", make(meta=b'{"board":"s3-usba"}'), total, sha, ["primary.der"], "ok"),
        ("zero-keys", make(), total, sha, [], "no_key"),
        ("unsigned", make(sig=b""), total, sha, ["primary.der"], "sig_len"),
        # the padding isn't signed: anything but zeros there is a changed file
        ("padding-first-byte", padded(make(), 0), total, sha, ["primary.der"], "padding"),
        ("padding-last-byte", padded(make(), -1, 0x80), total, sha, ["primary.der"], "padding"),
        ("padding-backup-key", padded(make(key=k2), 100), total, sha, ["primary.der", "backup.der"], "padding"),
        ("padding-zero-keys", padded(make(), -1), total, sha, [], "padding"),
        ("padding-wrong-key", padded(make(key=k3), -1), total, sha, ["primary.der"], "padding"),
        ("padding-unsigned", padded(make(sig=b""), -1), total, sha, ["primary.der"], "sig_len"),
    ]
    up = nomadfw.slurp(os.path.join(HERE, "vectors", "upstream-5.0-main-s3-usba.trailer"))
    uj = json.loads(nomadfw.slurp(os.path.join(HERE, "vectors", "upstream-5.0-main-s3-usba.json"), text=True))
    vectors.append(("upstream-5.0", up, uj["total"], bytes.fromhex(uj["imageSha"]), ["upstream-key.der"], "ok"))
    vectors.append(("upstream-5.0-our-keys", up, uj["total"], bytes.fromhex(uj["imageSha"]),
                    ["primary.der", "backup.der"], "bad_sig"))
    vectors.append(("upstream-5.0-padding", padded(up, 200), uj["total"], bytes.fromhex(uj["imageSha"]),
                    ["upstream-key.der"], "padding"))

    # damage nobody planned: seeded, so every run checks the same 300. Whatever each gives in
    # nomadfw.py is what the firmware's code must give too.
    rnd = random.Random(0x6e6f6d6164)
    base = make()
    for i in range(300):
        t = bytearray(base)
        for _ in range(rnd.choice((1, 1, 2, 3))):
            at = rnd.choice((rnd.randrange(0, 512), rnd.randrange(0, 50), rnd.randrange(44, 48 + len(good_meta) + 2)))
            t[at] = rnd.randrange(256) if rnd.random() < 0.5 else t[at] ^ (1 << rnd.randrange(8))
        vectors.append(("mutant-%03d" % i, bytes(t), total, sha, ["primary.der", "backup.der"], None))

    lines = []
    for name, t, tot, isha, knames, want in vectors:
        code, meta, signer = nomadfw.parse_trailer(t, tot, isha, [(k, keys[k]) for k in knames])
        if want is not None and code != want:
            raise SystemExit("make_vectors: %s gave %s in nomadfw.py, expected %s" % (name, code, want))
        with open(os.path.join(out, name + ".trailer"), "wb") as f:
            f.write(t)
        m = meta or {}
        field = lambda k: m.get(k) or "-"
        lines.append("%s %d %s %s %s %d %s %s %s" % (name, tot, isha.hex(), ",".join(knames) or "-", code,
                                                     signer, field("board"), field("version"), field("channel")))
    with open(os.path.join(out, "vectors.txt"), "w") as f:
        f.write("\n".join(lines) + "\n")
    print("make_vectors: %d vectors in %s" % (len(lines), out))


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    main(sys.argv[1])
