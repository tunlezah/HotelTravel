#!/usr/bin/env python3
"""ui-manifest.py - make, sign and check the signed list of interface files (plan 6.6 §4.8).

The list is what Nomad checks before an interface update writes anything: every file, its size
and SHA-256, signed by this project's key (the same key set as firmware, decision D1). Nomad
checks the signature over the exact bytes, then the grammar (firmware/JcorpNomadProject/
NomadUiManifest.h); this tool writes that grammar and parses its own output with the same rules
before it hands anything out.

Commands (run with python3 -I):
    build    list SD_Card_Template, write ui-manifest.txt (signed, or .unsigned for signing later)
    sign     sign a ui-manifest.txt.unsigned (the owner, offline)
    check    parse a manifest the way Nomad does and check its signature against trusted keys
    serve    a bench-only static server with Access-Control-Allow-Origin: * (?update=test)

    python3 -I tools/ui-manifest.py build --template SD_Card_Template --channels "experimental stable" \\
        --build 2026112601 --version 5.1 --min-firmware 5.0.1 [--date YYYY-MM-DD] [--boards '*'] \\
        [--base ../ui/5.1/] [--previous old/ui-manifest.txt] [--removed tools/ui-removed.txt] \\
        (--key key.pem | --key-env VAR | --sign-cmd 'cmd {in} {out}' | --unsigned) \\
        [--trust firmware/JcorpNomadProject/NomadReleaseKeys.h] [--copy-files] --out dist/ui

Signing uses tools/nomadfw.py's signer (--key, --key-env, --sign-cmd; the passphrase from
$NOMAD_KEY_PASSPHRASE or a prompt), so it needs `cryptography` (tools/requirements-release.txt).
build --unsigned, check without keys, and serve need only the standard library.
Exit codes: 0 ok, 1 usage, 2 a check failed, 3 the signer failed.
"""
import argparse
import hashlib
import http.server
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))   # python3 -I leaves the script's folder out
import nomadfw  # noqa: E402  (the shared signer, key headers and trust check)

ToolError = nomadfw.ToolError
MAX_FILES = 2048          # NOMAD_UPDATE_MAX_FILES
MAX_REMOVES = 512         # NOMAD_UI_MAX_REMOVES
FILE_MAX = 64 << 20       # NOMAD_UI_FILE_MAX
MANIFEST_MAX = 384 * 1024
LINE_MAX = 512
EMPTY_SHA = hashlib.sha256(b"").hexdigest()
NAME = re.compile(r"^[a-z0-9-]{1,24}$")
TOKEN = re.compile(r"^[\x21-\x7e]+$")
DATE = re.compile(r"^[0-9]{4}-[0-9]{2}-[0-9]{2}$")
MINFW = re.compile(r"^[0-9.]{1,15}$")
NUM = re.compile(r"^(0|[1-9][0-9]{0,9})$")


# ---------------------------------------------------------------- paths, as NomadGuard.h sees them

def canonical(p):
    """canonicalPath(): "//" is one separator, leading spaces and trailing dots/spaces of a
    component go, ASCII lower case."""
    out = []
    for comp in p.split("/"):
        c = comp.lstrip(" ").rstrip(". ")
        if c:
            out.append(c.lower())
    return "/" + "/".join(out)


def looks_like_alias(comp):
    """componentLooksLikeShortAlias(): NAME~N[.EXT], at most eight before the dot."""
    m = re.match(r"^([^~]+)~([0-9]+)(\.([^.]*))?$", comp)
    if not m:
        return False
    if len(m.group(1)) + 1 + len(m.group(2)) > 8:
        return False
    return m.group(3) is None or len(m.group(4)) <= 3


def interface_path(p):
    """isInterfacePath(): /assets, /emulatorjs, or a root file with an extension."""
    c = canonical(p)
    if c == "/assets" or c.startswith("/assets/") or c == "/emulatorjs" or c.startswith("/emulatorjs/"):
        return True
    if len(c) < 2 or "/" in c[1:]:
        return False
    return c[1] != "." and c.find(".", 1) > 0


def path_problem(p):
    """Why Nomad would refuse p in a manifest, or None. Mirrors nomadUiPathOk/nomadUpdatablePath."""
    if not p.startswith("/") or not 2 <= len(p) <= 255:
        return "not 2-255 bytes from /"
    if any(not 0x20 <= ord(ch) <= 0x7e for ch in p):
        return "not printable ASCII"
    if "\\" in p or any(seg and set(seg) <= {".", " "} for seg in p.split("/")):
        return "a component made of dots or spaces"
    if canonical(p) != p.lower():
        return "not in the one spelling the card opens (double /, leading space, trailing dot or space)"
    c = canonical(p)
    if c == "/config" or c.startswith("/config/") or c.startswith("/.system-"):
        return "/config or a system file"
    if any(looks_like_alias(seg) for seg in c.split("/")[1:]):
        return "looks like an 8.3 alias"
    if p.endswith(".nomad-new") or p.endswith(".nomad-old"):
        return "an updater side file"
    if not interface_path(p):
        return "not an interface file"
    return None


def select(template):
    """[(path, abspath)] of every file Nomad's updater may write, sorted by lower-case path."""
    found = []
    for dirpath, dirnames, names in os.walk(template):
        dirnames[:] = sorted(d for d in dirnames if not d.startswith("."))
        for n in sorted(names):
            if n.startswith(".") or n.endswith(".nomad-new") or n.endswith(".nomad-old"):
                continue
            full = os.path.join(dirpath, n)
            rel = "/" + os.path.relpath(full, template).replace(os.sep, "/")
            if not interface_path(rel):
                continue
            why = path_problem(rel)
            if why:
                raise ToolError("%s: %s; rename it before releasing" % (rel, why))
            if os.path.islink(full) or not os.path.isfile(full):
                raise ToolError("%s: not a plain file" % rel)
            found.append((rel, full))
    found.sort(key=lambda t: t[0].lower().encode())
    for a, b in zip(found, found[1:]):
        if a[0].lower() == b[0].lower():
            raise ToolError("%s and %s differ only in case: a card can hold only one" % (a[0], b[0]))
    return found


# ---------------------------------------------------------------- the grammar

def parse(data):
    """A manifest as NomadUiManifest.h reads it: (fields, files, removes, signed_len, sig or None).
    sig is None for an unsigned body. Raises ToolError on anything the device would refuse."""
    if len(data) > MANIFEST_MAX:
        raise ToolError("over %d bytes" % MANIFEST_MAX)
    signed, sig = data, None
    if data.endswith(b"\n"):
        start = data.rfind(b"\n", 0, len(data) - 1) + 1
        if data[start:start + 4] == b"sig ":
            hx = data[start + 4:-1]
            if not re.match(rb"^([0-9a-f]{2}){8,72}$", hx):
                raise ToolError("the sig line isn't 16-144 lower-case hex digits")
            signed, sig = data[:start], bytes.fromhex(hx.decode())
    if not signed.endswith(b"\n"):
        raise ToolError("the last line has no LF")
    for i, b in enumerate(signed):
        if b != 0x0a and not 0x20 <= b <= 0x7e:
            raise ToolError("byte %d is 0x%02x: only 0x20-0x7E and LF" % (i, b))
    lines = signed[:-1].decode("ascii").split("\n")
    if any(len(ln) > LINE_MAX for ln in lines):
        raise ToolError("a line is over %d bytes" % LINE_MAX)
    it = iter(lines)

    def take(key):
        ln = next(it, None)
        if ln is None or not ln.startswith(key + " "):
            raise ToolError("expected the %s line, got %r" % (key, (ln or "")[:40]))
        return ln[len(key) + 1:]

    if next(it, None) != "NOMADUI 2":
        raise ToolError("not a NOMADUI 2 manifest")
    f = {}
    f["channels"] = take("channels").split(" ")
    if not 1 <= len(f["channels"]) <= 4 or not all(NAME.match(c) for c in f["channels"]):
        raise ToolError("channels: 1-4 names of a-z 0-9 -")
    b = take("build")
    if not NUM.match(b) or not 1 <= int(b) <= 4294967295:
        raise ToolError("build: 1-4294967295, no leading zero")
    f["build"] = int(b)
    f["version"] = take("version")
    if not TOKEN.match(f["version"]) or len(f["version"]) > 15:
        raise ToolError("version: 1-15 printable characters, no spaces")
    f["date"] = take("date")
    if not DATE.match(f["date"]):
        raise ToolError("date: YYYY-MM-DD")
    f["minfw"] = take("minfw")
    if not MINFW.match(f["minfw"]):
        raise ToolError("minfw: digits and dots")
    f["boards"] = take("boards").split(" ")
    if f["boards"] != ["*"] and (not 1 <= len(f["boards"]) <= 8 or not all(NAME.match(x) for x in f["boards"])):
        raise ToolError("boards: * or 1-8 names")
    f["base"] = take("base")
    if not TOKEN.match(f["base"]) or len(f["base"]) > 200:
        raise ToolError("base: 1-200 printable characters")
    n, m = take("files"), take("removes")
    if not NUM.match(n) or not 1 <= int(n) <= MAX_FILES or not NUM.match(m) or int(m) > MAX_REMOVES:
        raise ToolError("files 1-%d, removes 0-%d" % (MAX_FILES, MAX_REMOVES))
    files, removes = [], []
    for _ in range(int(n)):
        ln = next(it, None) or ""
        mm = re.match(r"^f (0|[1-9][0-9]{0,9}) ([0-9a-f]{64}) (.+)$", ln)
        if not mm or int(mm.group(1)) > FILE_MAX:
            raise ToolError("a bad f line: %r" % ln[:60])
        size, sha, p = int(mm.group(1)), mm.group(2), mm.group(3)
        if size == 0 and sha != EMPTY_SHA:
            raise ToolError("%s: an empty file with another sha" % p)
        why = path_problem(p)
        if why:
            raise ToolError("%s: %s" % (p, why))
        if files and files[-1][2].lower().encode() >= p.lower().encode():
            raise ToolError("%s: files out of order, or a case-only duplicate" % p)
        files.append((size, sha, p))
    have = {p.lower() for _, _, p in files}
    for _ in range(int(m)):
        ln = next(it, None) or ""
        if not ln.startswith("d "):
            raise ToolError("a bad d line: %r" % ln[:60])
        p = ln[2:]
        why = path_problem(p)
        if why:
            raise ToolError("%s: %s" % (p, why))
        if removes and removes[-1].lower().encode() >= p.lower().encode():
            raise ToolError("%s: removes out of order" % p)
        if p.lower() in have:
            raise ToolError("%s: both a file and a removal" % p)
        removes.append(p)
    if next(it, None) != "end" or next(it, None) is not None:
        raise ToolError("the end line must come last")
    return f, files, removes, len(signed), sig


def render(fields, files, removes):
    lines = ["NOMADUI 2", "channels " + " ".join(fields["channels"]), "build %d" % fields["build"],
             "version " + fields["version"], "date " + fields["date"], "minfw " + fields["minfw"],
             "boards " + " ".join(fields["boards"]), "base " + fields["base"],
             "files %d" % len(files), "removes %d" % len(removes)]
    lines += ["f %d %s %s" % (s, h, p) for s, h, p in files]
    lines += ["d " + p for p in removes]
    lines.append("end")
    return ("\n".join(lines) + "\n").encode("ascii")


def default_date(template):
    sde = os.environ.get("SOURCE_DATE_EPOCH")
    if sde:
        import time
        return time.strftime("%Y-%m-%d", time.gmtime(int(sde)))
    r = subprocess.run(["git", "-C", template, "log", "-1", "--format=%cs", "--", "."], capture_output=True, text=True)
    if r.returncode == 0 and DATE.match(r.stdout.strip()):
        return r.stdout.strip()
    raise ToolError("give --date (no SOURCE_DATE_EPOCH and no git history for the template)", 1)


def signed_check(data, keys):
    """The signature, as Nomad checks it, against keys [(name, der)]: the key's name."""
    fields, files, removes, signed_len, sig = parse(data)
    if sig is None:
        raise ToolError("not signed")
    return nomadfw.check_signed(keys, data[:signed_len], sig)


# ---------------------------------------------------------------- commands

def cmd_build(a):
    template = os.path.abspath(a.template)
    fields = {"channels": a.channels.split(), "build": a.build, "version": a.version,
              "date": a.date or default_date(template), "minfw": a.min_firmware,
              "boards": a.boards.split(), "base": a.base or "../ui/%s/" % a.version}
    chosen = select(template)
    if not chosen:
        raise ToolError("no interface files under %s" % template)
    files, total = [], 0
    for rel, full in chosen:
        data = open(full, "rb").read()
        if len(data) > FILE_MAX:
            raise ToolError("%s: over 64 MiB" % rel)
        files.append((len(data), hashlib.sha256(data).hexdigest(), rel))
        total += len(data)
    have = {p.lower() for _, _, p in files}
    gone = set()
    if a.removed and os.path.exists(a.removed):
        # comments may say anything (UTF-8); the paths themselves are checked as Nomad would
        for ln in open(a.removed, encoding="utf-8"):
            ln = ln.split("#", 1)[0].strip()
            if ln:
                gone.add(ln)
    if a.previous:
        pf, pfiles, _, _, _ = parse(open(a.previous, "rb").read())
        if a.build <= pf["build"]:
            raise ToolError("build %d isn't above the previous manifest's %d" % (a.build, pf["build"]))
        gone |= {p for _, _, p in pfiles}
    removes = sorted({p for p in gone if p.lower() not in have}, key=lambda p: p.lower().encode())
    for p in removes:
        why = path_problem(p)
        if why:
            raise ToolError("removal %s: %s" % (p, why))
    if len(files) > MAX_FILES or len(removes) > MAX_REMOVES:
        raise ToolError("%d files and %d removals: over Travel's limits" % (len(files), len(removes)))
    body = render(fields, files, removes)
    parse(body)                                             # the same rules Nomad applies
    os.makedirs(a.out, exist_ok=True)
    if a.unsigned:
        out = os.path.join(a.out, "ui-manifest.txt.unsigned")
        nomadfw.write_atomic(out, body)
    else:
        signer = nomadfw.Signer(a)
        sig = signer.sign(body)
        data = body + b"sig " + sig.hex().encode() + b"\n"
        keys = nomadfw.trust_keys(a) if (a.trust or a.pub) else [("signer", signer.public_der())]
        name, _ = signed_check(data, keys)                  # refuses before anything is written
        out = os.path.join(a.out, "ui-manifest.txt")
        nomadfw.write_atomic(out, data)
        print("signed by %s" % name)
    if a.copy_files:
        for rel, full in chosen:
            dst = os.path.join(a.out, "files", rel.lstrip("/"))
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            with open(full, "rb") as s, open(dst, "wb") as d:
                d.write(s.read())
    print("wrote %s: %d files, %d bytes, %d removals; body sha256 %s"
          % (out, len(files), total, len(removes), hashlib.sha256(body).hexdigest()))
    return 0


def cmd_sign(a):
    body = open(a.input, "rb").read()
    fields, files, removes, signed_len, sig = parse(body)
    if sig is not None:
        raise ToolError("%s is already signed" % a.input, 1)
    signer = nomadfw.Signer(a)
    data = body + b"sig " + signer.sign(body).hex().encode() + b"\n"
    keys = nomadfw.trust_keys(a) if (a.trust or a.pub) else [("signer", signer.public_der())]
    name, _ = signed_check(data, keys)
    nomadfw.write_atomic(a.out, data)
    print("wrote %s, signed by %s (build %d, %d files)" % (a.out, name, fields["build"], len(files)))
    return 0


def cmd_check(a):
    data = open(a.input, "rb").read()
    fields, files, removes, _, sig = parse(data)
    print("%s: build %d, version %s, channels %s, %d files, %d removals"
          % (a.input, fields["build"], fields["version"], " ".join(fields["channels"]), len(files), len(removes)))
    if sig is None:
        print("unsigned")
        return 0 if a.allow_unsigned else 2
    keys = nomadfw.trust_keys(a)
    name, der = signed_check(data, keys)
    print("signed by %s (key id %s)" % (name, nomadfw.key_id(der)))
    return 0


def cmd_serve(a):
    class H(http.server.SimpleHTTPRequestHandler):
        def __init__(self, *args, **kw):
            super().__init__(*args, directory=a.dir, **kw)

        def end_headers(self):
            self.send_header("Access-Control-Allow-Origin", "*")   # bench only: the phone fetches from here
            self.send_header("Cache-Control", "no-store")
            super().end_headers()
    print("bench only: serving %s on port %d with Access-Control-Allow-Origin: *" % (a.dir, a.port))
    http.server.ThreadingHTTPServer(("0.0.0.0", a.port), H).serve_forever()


def main(argv=None):
    ap = argparse.ArgumentParser(prog="ui-manifest.py", description=__doc__.split("\n")[0],
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    b = sub.add_parser("build", help="list the template and write ui-manifest.txt")
    b.add_argument("--template", required=True)
    b.add_argument("--channels", required=True, help='e.g. "experimental stable" (D2)')
    b.add_argument("--build", type=int, required=True, help="YYYYMMDDNN, rising with every release")
    b.add_argument("--version", required=True)
    b.add_argument("--min-firmware", required=True)
    b.add_argument("--date")
    b.add_argument("--boards", default="*")
    b.add_argument("--base", help='default "../ui/<version>/" (D3)')
    b.add_argument("--previous")
    b.add_argument("--removed")
    b.add_argument("--copy-files", action="store_true")
    b.add_argument("--out", required=True)
    g = nomadfw.add_signer(b, required=False)
    g.add_argument("--unsigned", action="store_true", help="write ui-manifest.txt.unsigned for signing later")
    nomadfw.add_trust(b)
    s = sub.add_parser("sign", help="sign a ui-manifest.txt.unsigned")
    s.add_argument("input")
    s.add_argument("--out", required=True)
    nomadfw.add_signer(s)
    nomadfw.add_trust(s)
    c = sub.add_parser("check", help="parse and check a manifest the way Travel does")
    c.add_argument("input")
    c.add_argument("--allow-unsigned", action="store_true")
    nomadfw.add_trust(c)
    v = sub.add_parser("serve", help="bench-only static server")
    v.add_argument("dir")
    v.add_argument("--port", type=int, default=8981)
    a = ap.parse_args(argv)
    if a.cmd == "build" and not (a.unsigned or a.key or a.key_env or a.sign_cmd):
        ap.error("build needs --key, --key-env, --sign-cmd or --unsigned")
    try:
        return {"build": cmd_build, "sign": cmd_sign, "check": cmd_check, "serve": cmd_serve}[a.cmd](a)
    except ToolError as e:
        print("ui-manifest: %s" % e, file=sys.stderr)
        return e.code
    except (OSError, UnicodeDecodeError) as e:
        print("ui-manifest: %s" % e, file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
