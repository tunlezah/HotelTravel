#!/usr/bin/env python3
"""make_vectors.py - signed interface manifests for tools/uitest (plan 6.6 §7 H2-H4).

    python3 -I tools/uitest/make_vectors.py OUT_DIR

Makes two P-256 keys at run time (never kept), then writes into OUT_DIR:
  key.der           the trusted key's public half (SPKI DER), what the device would compile in
  NNN.txt           one manifest per case
  cases.txt         one line per case: file expect channel firmware board installed older name
Each case is a manifest a server could send. H2: tampered bytes or another key, which must fail
the signature. H3: bodies *validly signed* by the trusted key that break a rule and must be
refused anyway. H4: policy. The C++ side runs the device's exact parse path over each.
"""
import hashlib
import os
import sys

from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import ec

out = sys.argv[1]
os.makedirs(out, exist_ok=True)
key = ec.generate_private_key(ec.SECP256R1())
other = ec.generate_private_key(ec.SECP256R1())
with open(os.path.join(out, "key.der"), "wb") as f:
    f.write(key.public_key().public_bytes(serialization.Encoding.DER, serialization.PublicFormat.SubjectPublicKeyInfo))

EMPTY = hashlib.sha256(b"").hexdigest()


def sha(s):
    return hashlib.sha256(s.encode()).hexdigest()


FILES = [(5, sha("hello"), "/admin.js"), (0, EMPTY, "/assets/maps/fonts/Noto Sans Medium/0-255.pbf"),
         (12, sha("x" * 12), "/assets/zim-frame.js"), (7, sha("abcdefg"), "/index.html")]


def body(channels="stable experimental", build="2026112601", version="5.1", date="2026-11-26", minfw="5.0.1",
         boards="*", base="../ui/5.1/", files=None, removes=(), nfiles=None, nremoves=None, extra_header=None,
         order=None):
    files = FILES if files is None else files
    head = [("NOMADUI 2", None), ("channels", channels), ("build", build), ("version", version), ("date", date),
            ("minfw", minfw), ("boards", boards), ("base", base),
            ("files", str(len(files) if nfiles is None else nfiles)),
            ("removes", str(len(removes) if nremoves is None else nremoves))]
    if order:
        head = [head[0]] + [head[i] for i in order]
    lines = [k if v is None else "%s %s" % (k, v) for k, v in head]
    if extra_header:
        lines.insert(extra_header[0], extra_header[1])
    lines += ["f %d %s %s" % f for f in files]
    lines += ["d %s" % p for p in removes]
    lines.append("end")
    return ("\n".join(lines) + "\n").encode("latin-1")


def signed(b, k=key):
    der = k.sign(b, ec.ECDSA(hashes.SHA256()))
    return b + b"sig " + der.hex().encode() + b"\n"


cases = []


def case(name, data, expect, channel="stable", fw="5.1", board="s3-usba", installed=0, older=0):
    fn = "%03d.txt" % len(cases)
    with open(os.path.join(out, fn), "wb") as f:
        f.write(data)
    cases.append("%s %s %s %s %s %d %d %s" % (fn, expect, channel, fw, board, installed, older, name))


good = signed(body())
case("good", good, "ok")

# --- H2 tamper: one byte, anywhere signed, and the signature itself
def flip(data, at):
    b = bytearray(data)
    b[at] ^= 0x01
    return bytes(b)


for what in ["NOMADUI", "channels stable", "build 2026", "f 5 ", sha("hello")[:8], "/admin.js", "end\n"]:
    at = good.index(what.encode()) + (len(what) - 1 if what != "end\n" else 1)
    case("tamper " + what.strip(), flip(good, at), "sig")
sig_at = good.rindex(b"sig ") + 10
case("tamper the signature", flip(good, sig_at) if chr(good[sig_at] ^ 1) in "0123456789abcdef" else flip(good, sig_at + 1), "sig")
case("a byte after the signature line", good + b"x", "nosig")
case("a line after the signature line", good + b"end\n", "nosig")
case("signed by another key", signed(body(), other), "sig")
case("no signature line", body(), "nosig")
case("signature line without LF", good[:-1], "nosig")

# --- H3 structure, each validly signed
case("CRLF line ends", signed(body().replace(b"\n", b"\r\n")), "format")
case("a TAB", signed(body(version="5.1\tx")), "format")
case("a NUL", signed(body(version="5.1\x00")), "format")
case("a byte over 0x7E", signed(body(version="5.1\x80")), "format")
case("a line over 512 bytes", signed(body(base="b" * 600)), "format")
case("headers out of order", signed(body(order=[2, 1, 3, 4, 5, 6, 7, 8, 9])), "format")
case("a header twice", signed(body(extra_header=(3, "build 2026112601"))), "format")
case("an unknown header", signed(body(extra_header=(8, "colour blue"))), "format")
case("files count too high", signed(body(nfiles=5)), "format")
case("files count too low", signed(body(nfiles=3)), "format")
case("removes count wrong", signed(body(removes=("/old.js",), nremoves=0)), "format")
case("unsorted files", signed(body(files=[FILES[1], FILES[0]] + FILES[2:])), "order")
case("a case-only duplicate", signed(body(files=[(5, sha("hello"), "/Admin.js")] + FILES)), "order")
case("a removal that is also a file", signed(body(removes=("/admin.js",))), "order")
case("removals unsorted", signed(body(removes=("/zz.js", "/aa.js"))), "order")
for bad in ["/config/x.json", "/.system-theme.json", "/Movies/a.mp4", "/assets/../config", "/SYSTEM~1.JSO",
            "/assets/a./b.js", "//admin.js", "/assets/x.js.nomad-new", "/assets/x.js.nomad-old", "admin.js",
            "/ admin.js", "/Files/x.html", "/"]:
    case("path " + bad, signed(body(files=[(5, sha("hello"), bad)])), "path")
case("a refused removal path", signed(body(removes=("/config/settings.json",))), "path")
case("size 0 with another sha", signed(body(files=[(0, sha("x"), "/a.js")])), "format")
case("size over 64 MiB", signed(body(files=[(64 * 1024 * 1024 + 1, sha("x"), "/a.js")])), "format")
case("size with a leading zero", signed(body().replace(b"f 5 ", b"f 05 ")), "format")
case("upper-case sha", signed(body(files=[(5, sha("hello").upper(), "/a.js")])), "format")
case("build with a leading zero", signed(body(build="02026112601")), "format")
case("build 0", signed(body(build="0")), "format")
case("build over u32", signed(body(build="4294967296")), "format")
case("build u32 max", signed(body(build="4294967295")), "ok")
case("no files", signed(body(files=[])), "format")
case("2049 files", signed(body(files=[(0, EMPTY, "/assets/f%05d.js" % i) for i in range(2049)])), "format")
case("2048 files", signed(body(files=[(0, EMPTY, "/assets/f%05d.js" % i) for i in range(2048)])), "ok")
case("five channels", signed(body(channels="a b c d e")), "format")
case("a bad channel name", signed(body(channels="Stable")), "format")
case("a bad date", signed(body(date="26-11-2026")), "format")
case("minfw with a letter", signed(body(minfw="5.1a")), "format")
case("a long version", signed(body(version="1234567890123456")), "format")
case("no end line", signed(body().replace(b"end\n", b"")), "format")
odd = body()
der = key.sign(odd, ec.ECDSA(hashes.SHA256())).hex()
case("a signature of odd length", odd + b"sig " + der[:-1].encode() + b"\n", "nosig")
case("upper-case signature hex", odd + b"sig " + der.upper().encode() + b"\n", "nosig")

# --- H4 policy
case("another channel", good, "channel", channel="beta")
case("experimental is listed", good, "ok", channel="experimental")
case("an experimental-only build on stable", signed(body(channels="experimental")), "channel")
case("older than installed", good, "older", installed=2026112602)
case("older, allowed", good, "ok", installed=2026112602, older=1)
case("the same build again", good, "ok", installed=2026112601)
case("needs newer firmware", signed(body(minfw="5.2")), "firmware", fw="5.1")
case("firmware 5.1.0 is 5.1", signed(body(minfw="5.1")), "ok", fw="5.1.0")
case("another board", signed(body(boards="s3-usbc")), "board")
case("one of the boards", signed(body(boards="s3-usbc s3-usba")), "ok")

with open(os.path.join(out, "cases.txt"), "w") as f:
    f.write("\n".join(cases) + "\n")
print("make_vectors: %d manifests in %s" % (len(cases), out))
