#!/usr/bin/env python3
"""nomadfw.py - make keys, write key headers, and pack, sign and verify Travel's .nomadfw files.

A .nomadfw file is the firmware image exactly as arduino-cli builds it, then a 512-byte trailer
that firmware/JcorpNomadProject/NomadFwTrailer.h checks before Nomad takes an update over the air:

    "NOMADFW1" | image size (u32 LE) | SHA-256 of the image | meta length (u16 LE) | meta JSON
    | signature length (u16 LE) | ECDSA P-256 signature (DER) | zero padding to 512 bytes

The signature is ECDSA-P256-SHA256 over everything before the signature length, so it covers
the image hash and the meta ({"board","version","channel"}). The padding isn't signed, so both
this tool and the firmware require it to be zeros: one signed firmware is then exactly one file,
with one SHA-256. This tool writes byte-for-byte the
same layout upstream's packer does, and its verifier mirrors the firmware's checks code for
code; tools/fwtest runs both on the same files.

Commands (run with python3 -I; `python3 -I tools/nomadfw.py <command> -h` for each one's options):
    keygen     make a P-256 signing key (the private half encrypted, never printed)
    header     write NomadReleaseKeys.h (fw-release) or a one-key header (fw-single)
    keyinfo    print the id and SHA-256 of keys in a .pem, .der or header
    info       what an app image says about itself (build stamp, size, ELF hash, IDF)
    pack       wrap an app image into a .nomadfw, signed, or .unsigned for signing later
    sign       sign a .nomadfw.unsigned
    verify     check .nomadfw files the way Travel does, plus the PC-side checks
    sign-blob  ECDSA-P256-SHA256 over any file's bytes (for interface manifests)

Exit codes: 0 ok, 1 usage, 2 a check failed, 3 the signer failed.

Signing needs the `cryptography` package (tools/requirements-release.txt pins it); info,
keyinfo and header parsing need only the standard library. The private key is never printed,
logged or put in an error message.
"""
import argparse
import base64
import getpass
import hashlib
import json
import os
import re
import shlex
import struct
import subprocess
import sys
import tempfile

TRAILER = 512                     # NOMAD_FW_TRAILER_BYTES in NomadFwTrailer.h
SLOT = 0x300000                   # app0/app1 in the app3M_fat9M_16MB partition table
MAGIC = b"NOMADFW1"
BOARDS = ("s3-usba", "s3-usbc")   # the boards this repo builds (NOMAD_BOARD_ID)
CHIP_ESP32S3 = 9                  # esp_image_header_t.chip_id
VERSION_RE = re.compile(r"^[0-9]+(\.[0-9]+){1,3}$")   # fwCompare reads up to four numbers
CHANNEL_RE = re.compile(r"^[a-z0-9-]{1,23}$")
NAME_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._-]{0,31}$")
# the build stamp NomadSupport.h compiles in; tools/build.sh writes the commit
STAMP = re.compile(rb"NOMADBUILD1;board=([a-z0-9-]{1,23});version=([0-9]+(?:\.[0-9]+){1,3});"
                   rb"channel=([a-z0-9-]{1,23});commit=([0-9a-f]{12}(?:-dirty)?|unknown);"
                   rb"(?:appw=(board|builtin);)?\x00")   # appw: absent before 2026-11-27
# every key is a P-256 public key as SubjectPublicKeyInfo DER: this fixed prefix, then 04|X|Y
SPKI_P256_PREFIX = bytes.fromhex("3059301306072a8648ce3d020106082a8648ce3d030107034200")
SPKI_LEN = 91
FIRMWARE_DIR = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                            "firmware", "JcorpNomadProject")
PASSPHRASE_ENV = "NOMAD_KEY_PASSPHRASE"
MIN_PASSPHRASE = 16

# the firmware's result codes, in NomadFwTrailer.h's order
CODES = ("ok", "not_ours", "size", "image_sha", "meta_len", "sig_len", "no_key", "bad_sig", "meta_json",
         "padding")


class ToolError(Exception):
    """A refusal with a plain message; `code` is the exit code."""
    def __init__(self, msg, code=2):
        super().__init__(msg)
        self.code = code


def crypto():
    """The cryptography modules, imported only by the commands that need them."""
    try:
        from cryptography.exceptions import InvalidSignature
        from cryptography.hazmat.primitives import hashes, serialization
        from cryptography.hazmat.primitives.asymmetric import ec
    except ImportError:
        raise ToolError("this needs the 'cryptography' package: "
                        "pip install --require-hashes -r tools/requirements-release.txt", 1)
    return ec, hashes, serialization, InvalidSignature


def slurp(path, text=False):
    """A whole file's bytes (or text), closed again at once."""
    with open(path, "r" if text else "rb", **({"encoding": "utf-8"} if text else {})) as f:
        return f.read()


# ---------------------------------------------------------------- keys

def key_id(der):
    """A key's short id: the first 8 bytes of SHA-256 over its DER, in hex (what Travel shows)."""
    return hashlib.sha256(der).hexdigest()[:16]


def check_spki(der, where="key"):
    """A 91-byte uncompressed P-256 SubjectPublicKeyInfo, or a refusal."""
    if len(der) != SPKI_LEN or not der.startswith(SPKI_P256_PREFIX) or der[26] != 4:
        raise ToolError("%s is not a P-256 public key (91-byte SubjectPublicKeyInfo DER)" % where)
    try:
        ec, _, serialization, _ = crypto()
    except ToolError:
        return der                                   # stdlib-only: the shape check is all we can do
    try:
        k = serialization.load_der_public_key(der)
    except ValueError:
        raise ToolError("%s does not load as a public key" % where)
    if not isinstance(k, ec.EllipticCurvePublicKey) or k.curve.name != "secp256r1":
        raise ToolError("%s is not on P-256" % where)
    return der


def pem_to_der(text, label="PUBLIC KEY"):
    m = re.search(r"-----BEGIN %s-----\s*([A-Za-z0-9+/=\s]+?)-----END %s-----" % (label, label), text)
    if not m:
        return None
    return base64.b64decode("".join(m.group(1).split()))


C_ARRAY = re.compile(r"static\s+const\s+unsigned\s+char\s+(\w+)\s*\[\s*\d*\s*\]\s*=\s*\{([^}]*)\}\s*;")


def header_keys(text, where="header"):
    """[(name, der)] from a key header: NomadReleaseKeys.h (fw-release, any count, the placeholder
    gives none) or a one-key NomadFirmwareKey.h / NomadFirmwareKeyDev.h (fw-single)."""
    arrays = {}
    for name, body in C_ARRAY.findall(text):
        arrays[name] = bytes(int(x, 16) for x in re.findall(r"0x([0-9a-fA-F]{1,2})", body))
    count = re.search(r"#\s*define\s+NOMAD_FW_KEY_COUNT\s+(\d+)", text)
    if count:                                        # fw-release
        entries = re.findall(r"\{\s*\"([^\"]*)\"\s*,\s*(\w+)\s*,\s*sizeof\s*\(\s*(\w+)\s*\)\s*\}", text)
        n = int(count.group(1))
        if n > len(entries):
            raise ToolError("%s says %d keys but lists %d" % (where, n, len(entries)))
        out = []
        for name, arr, arr2 in entries[:n]:
            if arr != arr2 or arr not in arrays:
                raise ToolError("%s: key %r points at an unknown array" % (where, name))
            out.append((name, check_spki(arrays[arr], "%s key %r" % (where, name))))
        return out
    if "NOMAD_FW_PUBKEY" in arrays:                  # fw-single
        ln = re.search(r"NOMAD_FW_PUBKEY_LEN\s*=\s*(\d+)", text)
        if ln and int(ln.group(1)) == 0:
            return []
        stem = os.path.splitext(os.path.basename(where))[0] or "key"
        return [(stem, check_spki(arrays["NOMAD_FW_PUBKEY"], where))]
    raise ToolError("%s has no Travel key list" % where)


def load_pub_file(path):
    """[(name, der)] from a .der, a .pem or a header."""
    data = slurp(path)
    name = os.path.basename(path).split(".")[0]
    if path.endswith(".h"):
        return header_keys(data.decode("utf-8", "replace"), path)
    if data.startswith(b"-----"):
        if b"PRIVATE KEY" in data:
            raise ToolError("%s is a private key; give the public half (.pub.der or .pub.pem)" % path, 1)
        der = pem_to_der(data.decode("ascii", "replace"))
        if der is None:
            raise ToolError("%s has no PUBLIC KEY block" % path)
        return [(name, check_spki(der, path))]
    return [(name, check_spki(data, path))]


def default_trust():
    rel = os.path.join(FIRMWARE_DIR, "NomadReleaseKeys.h")
    return rel if os.path.exists(rel) else os.path.join(FIRMWARE_DIR, "NomadFirmwareKey.h")


def trust_keys(args):
    """The keys --trust/--pub name, or the default header's."""
    keys = []
    for h in (getattr(args, "trust", None) or []):
        keys += load_pub_file(h)
    for p in (getattr(args, "pub", None) or []):
        keys += load_pub_file(p)
    if not (getattr(args, "trust", None) or getattr(args, "pub", None)):
        keys = load_pub_file(default_trust())
    return keys


def c_rows(der, indent="  "):
    """Rows of 12 bytes as 0x%02x, comma-separated, no trailing comma (NomadFirmwareKey.h's style)."""
    rows = []
    for i in range(0, len(der), 12):
        rows.append(indent + ", ".join("0x%02x" % b for b in der[i:i + 12]))
    return ",\n".join(rows)


def render_fw_single(der, name):
    return ("// %s - the public key this build takes firmware from (one key).\n"
            "// Written by tools/nomadfw.py header --format fw-single. Commit it only if it is a real\n"
            "// release key: it is public, but a bench key must stay on the bench.\n"
            "// key %s, id %s, sha256 %s\n"
            "#ifndef NOMAD_FIRMWARE_KEY_H\n"
            "#define NOMAD_FIRMWARE_KEY_H\n"
            "#include <stddef.h>\n"
            "static const unsigned char NOMAD_FW_PUBKEY[] = {\n%s\n};\n"
            "static const size_t NOMAD_FW_PUBKEY_LEN = %d;\n"
            "#endif\n") % ("NomadFirmwareKey.h", name, key_id(der), hashlib.sha256(der).hexdigest(),
                           c_rows(der), len(der))


def render_fw_release(keys, placeholder=False):
    head = ["// NomadReleaseKeys.h - the public keys this build takes updates from: firmware over the air",
            "// and (once 6.6 lands) the interface manifest. The private halves are kept offline by the",
            "// owner and never touch this repository or CI. Written by tools/nomadfw.py header",
            "// --format fw-release; regenerate it rather than editing it. NomadPubKey comes from",
            "// NomadUpdateConfig.h, which includes this file.",
            "#ifndef NOMAD_RELEASE_KEYS_H",
            "#define NOMAD_RELEASE_KEYS_H"]
    if placeholder:
        head += ["// PLACEHOLDER: no keys yet. With a count of 0 the firmware refuses every over-the-air",
                 "// file before it writes a byte, which is safe; USB flashing still works. Make keys with",
                 "// tools/nomadfw.py keygen (a primary and an offline backup), then",
                 "// tools/nomadfw.py header --format fw-release --pub NAME=FILE --pub NAME=FILE --out <this file>",
                 "#warning \"NomadReleaseKeys.h is the placeholder: this build refuses over-the-air updates\"",
                 "// a zero-length array is ill-formed C++, so one dummy entry stands in, never used",
                 "static const unsigned char NOMAD_FW_KEY0[1] = { 0 };",
                 "static const NomadPubKey NOMAD_FW_KEYS[1] = { { \"none\", NOMAD_FW_KEY0, 0 } };",
                 "#define NOMAD_FW_KEY_COUNT 0",
                 "#endif"]
        return "\n".join(head) + "\n"
    head.append("// primary first; the backup's private half lives offline at a second place")
    for i, (name, der) in enumerate(keys):
        head.append("// key %d: %s, id %s, sha256 %s" % (i, name, key_id(der), hashlib.sha256(der).hexdigest()))
    for i, (name, der) in enumerate(keys):
        head.append("static const unsigned char NOMAD_FW_KEY%d[] = {\n%s\n};" % (i, c_rows(der)))
    head.append("static const NomadPubKey NOMAD_FW_KEYS[] = {")
    for i, (name, der) in enumerate(keys):
        head.append("  { \"%s\", NOMAD_FW_KEY%d, sizeof(NOMAD_FW_KEY%d) }," % (name, i, i))
    head.append("};")
    head.append("#define NOMAD_FW_KEY_COUNT %d" % len(keys))
    head.append("#endif")
    return "\n".join(head) + "\n"


def write_new(path, data, mode):
    """Create path with mode, never replacing an existing file (O_EXCL)."""
    fd = os.open(path, os.O_WRONLY | os.O_CREAT | os.O_EXCL, mode)
    try:
        os.write(fd, data)
    finally:
        os.close(fd)


def write_atomic(path, data):
    d = os.path.dirname(os.path.abspath(path))
    fd, tmp = tempfile.mkstemp(prefix=".nomadfw-", dir=d)
    try:
        mask = os.umask(0)
        os.umask(mask)
        os.fchmod(fd, 0o666 & ~mask)     # mkstemp makes 0600; outputs are ordinary files
        os.write(fd, data)
        os.close(fd)
        os.replace(tmp, path)
    except BaseException:
        try:
            os.close(fd)
        except OSError:
            pass
        if os.path.exists(tmp):
            os.unlink(tmp)
        raise


def read_passphrase(confirm):
    env = os.environ.get(PASSPHRASE_ENV)
    if env is not None:
        return env.encode()
    if not sys.stdin.isatty():
        raise ToolError("no passphrase: set %s or run this in a terminal" % PASSPHRASE_ENV, 1)
    p = getpass.getpass("Passphrase for the key: ")
    if confirm and getpass.getpass("Same again: ") != p:
        raise ToolError("the passphrases differ", 1)
    return p.encode()


# ---------------------------------------------------------------- signers

class Signer:
    """Signs bytes with ECDSA-P256-SHA256 and returns DER. One of --key, --key-env, --sign-cmd."""
    def __init__(self, args):
        self.key = None
        self.cmd = None
        self.note = None
        if getattr(args, "sign_cmd", None):
            self.cmd = args.sign_cmd
            if "{in}" not in self.cmd or "{out}" not in self.cmd:
                raise ToolError("--sign-cmd needs {in} and {out}", 1)
            return
        if getattr(args, "key", None):
            pem = slurp(args.key)
        elif getattr(args, "key_env", None):
            v = os.environ.get(args.key_env)
            if not v:
                raise ToolError("environment variable %s is empty" % args.key_env, 1)
            pem = v.encode()
        else:
            raise ToolError("give a signer: --key PEM, --key-env VAR or --sign-cmd CMD", 1)
        ec, _, serialization, _ = crypto()
        password = None
        if b"ENCRYPTED" in pem:
            password = read_passphrase(confirm=False)
        try:
            key = serialization.load_pem_private_key(pem, password=password)
        except (ValueError, TypeError):
            # never echo what the library said: it may describe the key
            raise ToolError("couldn't open the private key (wrong passphrase, or not a PEM key)", 3)
        finally:
            pem = None
        if not isinstance(key, ec.EllipticCurvePrivateKey) or key.curve.name != "secp256r1":
            raise ToolError("the private key is not a P-256 key", 3)
        self.key = key

    def public_der(self):
        if not self.key:
            return None
        _, _, serialization, _ = crypto()
        return self.key.public_key().public_bytes(serialization.Encoding.DER,
                                                  serialization.PublicFormat.SubjectPublicKeyInfo)

    def sign(self, data):
        if self.key is not None:
            ec, hashes, _, _ = crypto()
            try:   # RFC 6979: the same key and bytes always give the same signature
                alg = ec.ECDSA(hashes.SHA256(), deterministic_signing=True)
            except TypeError:
                alg = ec.ECDSA(hashes.SHA256())
                if not self.note:
                    self.note = "note: this cryptography is older than 43, so signatures use a random nonce"
                    print(self.note, file=sys.stderr)
            return self.key.sign(data, alg)
        work = tempfile.mkdtemp(prefix="nomadfw-sign-")
        os.chmod(work, 0o700)
        src, dst = os.path.join(work, "in.bin"), os.path.join(work, "out.der")
        try:
            with open(src, "wb") as f:
                f.write(data)
            argv = [a.replace("{in}", src).replace("{out}", dst) for a in shlex.split(self.cmd)]
            try:
                r = subprocess.run(argv, stdin=subprocess.DEVNULL)
            except OSError as e:
                raise ToolError("the signing command didn't run: %s" % e.strerror, 3)
            if r.returncode != 0 or not os.path.exists(dst):
                raise ToolError("the signing command failed (exit %d)" % r.returncode, 3)
            sig = slurp(dst)
        finally:
            for p in (src, dst):
                if os.path.exists(p):
                    os.unlink(p)
            os.rmdir(work)
        if not sig or len(sig) > 80 or sig[0] != 0x30:
            raise ToolError("the signing command didn't write a DER ECDSA signature", 3)
        return sig


def verify_sig(der, data, sig):
    """True when sig is a valid ECDSA-P256-SHA256 signature of data under the SPKI der."""
    ec, hashes, serialization, InvalidSignature = crypto()
    try:
        k = serialization.load_der_public_key(der)
        k.verify(sig, data, ec.ECDSA(hashes.SHA256()))
        return True
    except (InvalidSignature, ValueError, TypeError):
        return False


def check_signed(keys, data, sig):
    """(name, der) of the first trusted key that verifies sig, or a refusal. Runs before any
    signed file is written, so a wrong key or a broken --sign-cmd never produces output."""
    if not keys:
        raise ToolError("no trusted keys to check the signature against (--trust/--pub; the "
                        "default header has none yet)", 3)
    for name, der in keys:
        if verify_sig(der, data, sig):
            return name, der
    raise ToolError("the new signature doesn't verify under any trusted key: wrong key, or "
                    "--trust names a different set", 3)


# ---------------------------------------------------------------- images

def image_info(img):
    """What the app image says about itself. Standard library only."""
    info = {"size": len(img), "slotBytes": SLOT, "slotPercent": round(100.0 * len(img) / SLOT, 1)}
    info["magic"] = len(img) > 0 and img[0] == 0xE9
    info["chipId"] = struct.unpack_from("<H", img, 12)[0] if len(img) >= 14 else None
    info["hashAppended"] = len(img) > 23 and img[23] == 1
    info["digestOk"] = (info["hashAppended"] and len(img) > 32 and
                        hashlib.sha256(img[:-32]).digest() == img[-32:])
    info["imageDigest"] = img[-32:].hex() if len(img) >= 32 else None
    # esp_app_desc_t is the first segment's data: 24-byte image header + 8-byte segment header
    d = 32
    if len(img) >= d + 256 and struct.unpack_from("<I", img, d)[0] == 0xABCD5432:
        cstr = lambda o, n: img[d + o:d + o + n].split(b"\0", 1)[0].decode("ascii", "replace")
        info["appVersion"] = cstr(16, 32)
        info["project"] = cstr(48, 32)
        info["idf"] = cstr(112, 32)
        info["elfSha256"] = img[d + 144:d + 176].hex()     # offset 0xb0 in the image
    stamps = STAMP.findall(img)
    info["stamps"] = [{"board": s[0].decode(), "version": s[1].decode(), "channel": s[2].decode(),
                       "commit": s[3].decode(), "appw": s[4].decode() or None} for s in stamps]
    return info


def check_image(img, board=None, version=None):
    """Refuse anything that isn't an ESP32-S3 app image we would ship; return (board, version,
    stamp channel or None). An image with no stamp (built before the stamp existed) needs
    --board and --version."""
    if len(img) <= 4096:
        raise ToolError("the image is too small to be firmware (%d bytes)" % len(img))
    if len(img) > SLOT:
        raise ToolError("the image is %d bytes; the slot holds %d" % (len(img), SLOT))
    i = image_info(img)
    if not i["magic"]:
        raise ToolError("byte 0 is not 0xE9: not an ESP32 app image")
    if i["chipId"] != CHIP_ESP32S3:
        raise ToolError("the image is for chip id %s, not the ESP32-S3 (%d)" % (i["chipId"], CHIP_ESP32S3))
    if not i["digestOk"]:
        raise ToolError("the image's own SHA-256 digest doesn't match: damaged or not finished")
    st = i["stamps"]
    if len(st) > 1:
        raise ToolError("the image carries %d build stamps; expected one" % len(st))
    chan = None
    if st:
        s = st[0]
        if board and board != s["board"]:
            raise ToolError("the image was built for %s, not %s" % (s["board"], board))
        if version and version != s["version"]:
            raise ToolError("the image says version %s, not %s" % (s["version"], version))
        board, version, chan = s["board"], s["version"], s["channel"]
    elif not (board and version):
        raise ToolError("the image has no build stamp; say --board and --version")
    if board not in BOARDS:
        raise ToolError("unknown board %r (expected one of %s)" % (board, ", ".join(BOARDS)))
    if not VERSION_RE.match(version):
        raise ToolError("version %r isn't numeric (1-4 numbers: Travel compares them as numbers)" % version)
    return board, version, chan


# ---------------------------------------------------------------- trailer

def meta_bytes(board, version, channel):
    # same key order and separators as upstream's packer, so the bytes match
    return json.dumps({"board": board, "version": version, "channel": channel},
                      separators=(",", ":")).encode()


def trailer_head_for(size, image_sha, meta):
    """Everything the signature covers, from the image's size and SHA-256."""
    return MAGIC + struct.pack("<I", size) + image_sha + struct.pack("<H", len(meta)) + meta


def trailer_head(image, meta):
    return trailer_head_for(len(image), hashlib.sha256(image).digest(), meta)


def trailer(head, sig=b""):
    """The 512-byte trailer; sig b"" makes a .nomadfw.unsigned."""
    t = head + struct.pack("<H", len(sig)) + sig
    if len(t) > TRAILER:
        raise ToolError("the meta is too long for the trailer")
    return t + bytes(TRAILER - len(t))


def parse_meta(raw):
    """The firmware reads the meta with ArduinoJson: one JSON value, whatever follows it ignored;
    a field that is missing or not a string reads as ""; 24 bytes or more doesn't fit."""
    try:
        s = raw.decode("utf-8", "surrogateescape").lstrip(" \t\r\n")
        v, _ = json.JSONDecoder().raw_decode(s)
    except ValueError:
        return None
    if not isinstance(v, dict):
        v = {}
    out = {}
    for k in ("board", "version", "channel"):
        x = v.get(k)
        x = x if isinstance(x, str) else ""
        if len(x.encode("utf-8", "surrogateescape")) >= 24:
            return None
        out[k] = x
    return out


def parse_trailer(t, total, image_sha, keys):
    """The firmware's fwParseTrailer (NomadFwTrailer.h), check for check and in its order.
    keys: [(name, der)]. Returns (code, meta or None, index of the signing key or -1)."""
    if len(t) != TRAILER or t[:8] != MAGIC:
        return "not_ours", None, -1
    size = struct.unpack_from("<I", t, 8)[0]
    if total < TRAILER or size != total - TRAILER:
        return "size", None, -1
    if t[12:44] != image_sha:
        return "image_sha", None, -1
    meta_len = struct.unpack_from("<H", t, 44)[0]
    if meta_len == 0 or 46 + meta_len + 2 > TRAILER:
        return "meta_len", None, -1
    sig_at = 46 + meta_len
    sig_len = struct.unpack_from("<H", t, sig_at)[0]
    if sig_len == 0 or sig_at + 2 + sig_len > TRAILER:
        return "sig_len", None, -1
    if any(t[sig_at + 2 + sig_len:]):              # unsigned bytes: zeros, or the file was changed
        return "padding", None, -1
    if not keys:
        return "no_key", None, -1
    signer = -1
    for i, (_, der) in enumerate(keys):
        if der and verify_sig(der, t[:sig_at], t[sig_at + 2:sig_at + 2 + sig_len]):
            signer = i
            break
    if signer < 0:
        return "bad_sig", None, -1
    meta = parse_meta(t[46:46 + meta_len])
    if meta is None:
        return "meta_json", None, signer
    return "ok", meta, signer


def split_nomadfw(data):
    if len(data) < TRAILER:
        raise ToolError("the file is shorter than a trailer")
    return data[:-TRAILER], data[-TRAILER:]


# ---------------------------------------------------------------- commands

def cmd_keygen(a):
    ec, _, serialization, _ = crypto()
    if not NAME_RE.match(a.name):
        raise ToolError("key names are letters, digits, '.', '_' and '-' (at most 32)", 1)
    d = os.path.expanduser(a.dir)
    os.makedirs(d, mode=0o700, exist_ok=True)
    base = os.path.join(d, a.name)
    paths = [base + ".key.pem", base + ".pub.der", base + ".pub.pem"]
    for p in paths:
        if os.path.exists(p):
            raise ToolError("%s already exists; keys are never overwritten" % p, 1)
    header_out = None
    if a.dev:
        header_out = a.header_out or os.path.join(FIRMWARE_DIR, "NomadFirmwareKeyDev.h")
        if os.path.exists(header_out):
            raise ToolError("%s already exists; delete it first" % header_out, 1)
    if a.dev or a.no_passphrase:
        enc = serialization.NoEncryption()
    else:
        pw = read_passphrase(confirm=True)
        if len(pw) < MIN_PASSPHRASE:
            raise ToolError("use a passphrase of at least %d characters (a random one from a password "
                            "manager): the key file's own encryption is only 2,048 PBKDF2 rounds" % MIN_PASSPHRASE, 1)
        enc = serialization.BestAvailableEncryption(pw)
    key = ec.generate_private_key(ec.SECP256R1())
    pem = key.private_bytes(serialization.Encoding.PEM, serialization.PrivateFormat.PKCS8, enc)
    der = key.public_key().public_bytes(serialization.Encoding.DER,
                                        serialization.PublicFormat.SubjectPublicKeyInfo)
    pub_pem = key.public_key().public_bytes(serialization.Encoding.PEM,
                                            serialization.PublicFormat.SubjectPublicKeyInfo)
    write_new(paths[0], pem, 0o600)
    pem = key = None
    write_new(paths[1], der, 0o644)
    write_new(paths[2], pub_pem, 0o644)
    print("name    %s" % a.name)
    print("id      %s" % key_id(der))
    print("sha256  %s" % hashlib.sha256(der).hexdigest())
    print("public  %s" % paths[1])
    print("private %s (%s)" % (paths[0], "NOT encrypted" if (a.dev or a.no_passphrase) else "encrypted"))
    if header_out:
        write_new(header_out, render_fw_single(der, a.name).replace(
            "NomadFirmwareKey.h - the public key this build takes firmware from (one key).",
            "NomadFirmwareKeyDev.h - a throwaway bench key (NOMAD_FW_DEVKEY=1 builds). Never commit it."
        ).encode(), 0o644)
        print("header  %s (bench builds: tools/build.sh --define NOMAD_FW_DEVKEY)" % header_out)
    return 0


def cmd_header(a):
    keys = []
    for spec in a.pub or []:
        if "=" not in spec:
            raise ToolError("--pub takes NAME=FILE", 1)
        name, path = spec.split("=", 1)
        if not NAME_RE.match(name):
            raise ToolError("bad key name %r" % name, 1)
        found = load_pub_file(path)
        if len(found) != 1:
            raise ToolError("%s holds %d keys; give one key per --pub" % (path, len(found)), 1)
        keys.append((name, found[0][1]))
    if len({d for _, d in keys}) != len(keys):
        raise ToolError("the same key is given twice", 1)
    if a.format == "fw-single":
        if a.placeholder or len(keys) != 1:
            raise ToolError("fw-single takes exactly one --pub", 1)
        text = render_fw_single(keys[0][1], keys[0][0])
    else:
        if a.placeholder and keys:
            raise ToolError("--placeholder takes no keys", 1)
        if not a.placeholder and not keys:
            raise ToolError("give the keys with --pub NAME=FILE (primary first), or --placeholder", 1)
        if keys and len(keys) < 2:
            print("note: one key only; U's release check wants a primary and an offline backup",
                  file=sys.stderr)
        text = render_fw_release(keys, a.placeholder)
    write_atomic(a.out, text.encode())
    for name, der in keys:
        print("%-24s %s" % (name, key_id(der)))
    print("wrote %s" % a.out)
    return 0


def cmd_keyinfo(a):
    rc = 0
    for f in a.files:
        try:
            keys = load_pub_file(f)
        except ToolError as e:
            print("%s: %s" % (f, e), file=sys.stderr)
            rc = 2
            continue
        if not keys:
            print("%s: no keys (placeholder)" % f)
        for name, der in keys:
            print("%s: %s id %s sha256 %s" % (f, name, key_id(der), hashlib.sha256(der).hexdigest()))
    return rc


def cmd_info(a):
    img = slurp(a.image)
    i = image_info(img)
    if a.json:
        print(json.dumps(i, indent=1, sort_keys=True))
        return 0
    print("size      %d bytes, %.1f%% of the %d-byte slot" % (i["size"], i["slotPercent"], SLOT))
    print("image     magic %s, chip id %s, digest %s" % ("ok" if i["magic"] else "BAD", i["chipId"],
                                                        "ok" if i["digestOk"] else "BAD/none"))
    for k in ("appVersion", "project", "idf", "elfSha256"):
        if k in i:
            print("%-9s %s" % (k, i[k]))
    if not i["stamps"]:
        print("stamp     none (built before the build stamp, or not by this repo)")
    for s in i["stamps"]:
        print("stamp     board=%(board)s version=%(version)s channel=%(channel)s commit=%(commit)s" % s
              + (" appw=%s" % s["appw"] if s["appw"] else ""))
    return 0


def pack_trailer(image, board, version, channel, signer, keys):
    meta = meta_bytes(board, version, channel)
    head = trailer_head(image, meta)
    if len(head) + 2 + 72 > TRAILER:              # a DER P-256 signature is at most 72 bytes
        raise ToolError("the meta is too long (%d bytes; at most %d fit)" % (len(meta), TRAILER - 46 - 2 - 72))
    if signer is None:
        return trailer(head), None
    sig = signer.sign(head)
    who = check_signed(keys, head, sig)
    return trailer(head, sig), who


def cmd_pack(a):
    image = slurp(a.image)
    board, version, stamp_chan = check_image(image, a.board, a.version)
    channel = a.channel or stamp_chan
    if not channel or not CHANNEL_RE.match(channel):
        raise ToolError("say --channel (a-z, 0-9 and '-', at most 23)", 1)
    signer = None if a.unsigned else Signer(a)
    keys = [] if a.unsigned else trust_keys(a)
    t, who = pack_trailer(image, board, version, channel, signer, keys)
    write_atomic(a.out, image + t)
    print("%s: %s %s channel %s, %s" % (a.out, board, version, channel,
          "UNSIGNED (sign it with: nomadfw.py sign)" if who is None
          else "signed by %s (%s)" % (who[0], key_id(who[1]))))
    return 0


def cmd_sign(a):
    data = slurp(a.input)
    image, t = split_nomadfw(data)
    code, _, _ = parse_trailer(t, len(data), hashlib.sha256(image).digest(), [("x", b"")])
    if code in ("not_ours", "size", "image_sha", "meta_len"):
        raise ToolError("%s is not a complete .nomadfw (%s)" % (a.input, code))
    meta_len = struct.unpack_from("<H", t, 44)[0]
    meta = parse_meta(t[46:46 + meta_len])
    if meta is None:
        raise ToolError("%s has an unreadable meta" % a.input)
    if struct.unpack_from("<H", t, 46 + meta_len)[0] != 0:
        raise ToolError("%s is already signed" % a.input)
    if a.image:
        rebuilt = slurp(a.image)
        if rebuilt != image:
            raise ToolError("the image in %s is not byte-identical to your rebuild %s: refusing to sign"
                            % (a.input, a.image))
    board, version, _ = check_image(image, meta["board"], meta["version"])
    channel = a.channel or meta["channel"]
    if not CHANNEL_RE.match(channel):
        raise ToolError("bad channel %r" % channel, 1)
    signer = Signer(a)
    keys = trust_keys(a)
    t2, who = pack_trailer(image, board, version, channel, signer, keys)
    write_atomic(a.out, image + t2)
    print("%s: %s %s channel %s, signed by %s (%s)" % (a.out, board, version, channel, who[0], key_id(who[1])))
    return 0


def verify_one(path, keys, a):
    data = slurp(path)
    r = {"file": path, "size": len(data), "sha256": hashlib.sha256(data).hexdigest(), "ok": False}
    try:
        image, t = split_nomadfw(data)
    except ToolError:
        r["code"] = "not_ours"
        return r
    code, meta, signer = parse_trailer(t, len(data), hashlib.sha256(image).digest(), keys)
    r["code"] = code
    if signer >= 0:
        r["signer"], r["keyId"] = keys[signer][0], key_id(keys[signer][1])
    if code != "ok":
        return r
    r.update(meta)
    # beyond the firmware's own checks: what a release must also be
    checks = []
    if a.board and meta["board"] != a.board:
        checks.append("board")
    elif meta["board"] not in BOARDS:
        checks.append("board")
    if (a.version and meta["version"] != a.version) or not VERSION_RE.match(meta["version"]):
        checks.append("version")
    info = image_info(image)
    if not info["magic"] or info["chipId"] != CHIP_ESP32S3:
        checks.append("image_header")
    if not info["digestOk"]:
        checks.append("digest")
    st = info["stamps"]
    if len(st) > 1 or (st and (st[0]["board"] != meta["board"] or st[0]["version"] != meta["version"])):
        checks.append("stamp")
    r["stamp"] = st[0] if st else None
    if len(image) > SLOT:
        checks.append("too_big")
    if a.image and slurp(a.image) != image:
        checks.append("image")
    if checks:
        r["code"] = checks[0]
        r["failed"] = checks
        return r
    r["ok"] = True
    return r


def cmd_verify(a):
    keys = trust_keys(a)
    results = [verify_one(f, keys, a) for f in a.files]
    if a.json:
        print(json.dumps(results if len(results) > 1 else results[0], indent=1, sort_keys=True))
    else:
        for r in results:
            if r["ok"]:
                print("%s: OK %s %s channel %s, signed by %s (%s)%s" % (
                    r["file"], r["board"], r["version"], r["channel"], r["signer"], r["keyId"],
                    "" if r.get("stamp") else ", no build stamp"))
            else:
                print("%s: FAILED %s" % (r["file"], ",".join(r.get("failed", [r["code"]]))))
    return 0 if all(r["ok"] for r in results) else 2


def cmd_sign_blob(a):
    data = slurp(a.input)
    signer = Signer(a)
    sig = signer.sign(data)
    keys = trust_keys(a) if (a.trust or a.pub) else ([("signer", signer.public_der())] if signer.key else [])
    if keys:
        check_signed(keys, data, sig)
    elif not a.no_check:
        raise ToolError("give --trust or --pub to check a --sign-cmd signature (or --no-check)", 1)
    if a.encoding == "hex":
        out = sig.hex().encode() + b"\n"
    elif a.encoding == "b64":
        out = base64.b64encode(sig) + b"\n"
    else:
        out = sig
    write_atomic(a.out, out)
    print("wrote %s (%d-byte signature)" % (a.out, len(sig)))
    return 0


def add_signer(p, required=True):
    g = p.add_mutually_exclusive_group(required=required)
    g.add_argument("--key", help="encrypted PKCS#8 PEM; passphrase from $%s or a prompt" % PASSPHRASE_ENV)
    g.add_argument("--key-env", help="name of an environment variable holding the PEM")
    g.add_argument("--sign-cmd", help="a command that signs {in} and writes a DER signature to {out}")
    return g


def add_trust(p):
    p.add_argument("--trust", action="append", help="key header (default: NomadReleaseKeys.h, else NomadFirmwareKey.h)")
    p.add_argument("--pub", action="append", help="a public key .der or .pem")


def build_parser():
    ap = argparse.ArgumentParser(prog="nomadfw.py", description=__doc__.split("\n")[0],
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)

    p = sub.add_parser("keygen", help="make a P-256 signing key")
    p.add_argument("--name", required=True)
    p.add_argument("--dir", default="~/.nomad-keys")
    p.add_argument("--no-passphrase", action="store_true", help="write the private key unencrypted")
    p.add_argument("--dev", choices=["fw"], help="a throwaway bench key and NomadFirmwareKeyDev.h")
    p.add_argument("--header-out", help="where --dev writes its header")
    p.set_defaults(func=cmd_keygen)

    p = sub.add_parser("header", help="write a key header")
    p.add_argument("--format", choices=["fw-single", "fw-release"], required=True)
    p.add_argument("--pub", action="append", help="NAME=FILE (.der or .pem), primary first")
    p.add_argument("--placeholder", action="store_true", help="fw-release with no keys (count 0)")
    p.add_argument("--out", required=True)
    p.set_defaults(func=cmd_header)

    p = sub.add_parser("keyinfo", help="ids of the keys in files")
    p.add_argument("files", nargs="+")
    p.set_defaults(func=cmd_keyinfo)

    p = sub.add_parser("info", help="what an app image says about itself")
    p.add_argument("image")
    p.add_argument("--json", action="store_true")
    p.set_defaults(func=cmd_info)

    p = sub.add_parser("pack", help="wrap an app image into a .nomadfw")
    p.add_argument("--image", required=True)
    p.add_argument("--out", required=True)
    p.add_argument("--channel")
    p.add_argument("--board", help="only for an image without a build stamp")
    p.add_argument("--version", help="only for an image without a build stamp")
    g = add_signer(p, required=True)
    g.add_argument("--unsigned", action="store_true", help="no signature: a .nomadfw.unsigned")
    add_trust(p)
    p.set_defaults(func=cmd_pack)

    p = sub.add_parser("sign", help="sign a .nomadfw.unsigned")
    p.add_argument("input")
    p.add_argument("--out", required=True)
    p.add_argument("--channel")
    p.add_argument("--image", help="refuse unless the file's image equals this rebuild, byte for byte")
    add_signer(p)
    add_trust(p)
    p.set_defaults(func=cmd_sign)

    p = sub.add_parser("verify", help="check .nomadfw files")
    p.add_argument("files", nargs="+")
    add_trust(p)
    p.add_argument("--image", help="the file's image must equal this build")
    p.add_argument("--board")
    p.add_argument("--version")
    p.add_argument("--json", action="store_true")
    p.set_defaults(func=cmd_verify)

    p = sub.add_parser("sign-blob", help="ECDSA-P256-SHA256 over a file's bytes")
    p.add_argument("--in", dest="input", required=True)
    p.add_argument("--out", required=True)
    p.add_argument("--encoding", choices=["der", "hex", "b64"], default="der")
    p.add_argument("--no-check", action="store_true", help="--sign-cmd without a key to check against")
    add_signer(p)
    add_trust(p)
    p.set_defaults(func=cmd_sign_blob)
    return ap


def main(argv=None):
    ap = build_parser()
    a = ap.parse_args(argv)
    try:
        return a.func(a)
    except ToolError as e:
        print("nomadfw.py %s: %s" % (a.cmd, e), file=sys.stderr)
        return e.code
    except FileNotFoundError as e:
        print("nomadfw.py %s: no such file: %s" % (a.cmd, e.filename), file=sys.stderr)
        return 1
    except FileExistsError as e:
        print("nomadfw.py %s: already exists: %s" % (a.cmd, e.filename), file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
