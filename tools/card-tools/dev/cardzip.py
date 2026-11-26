#!/usr/bin/env python3
"""Build, stage or check SD_Card_Template/Travel-Card-Tools.zip from tools/card-tools/ (plan 6.4 §4.3.1).

    python3 -I tools/card-tools/dev/cardzip.py build [--out FILE]   write the zip (default: the template's)
    python3 -I tools/card-tools/dev/cardzip.py stage DIR            the same files as a folder, to run or test
    python3 -I tools/card-tools/dev/cardzip.py check [ZIP]          rebuild and compare with ZIP (default: the template's)

build-zip.sh and check-zip.sh beside the tools are the usual way in. This file only uses the
standard library, so it runs with python3 -I and nothing installed.

What goes in the zip, under one Travel-Card-Tools/ folder:
  - every file git tracks under tools/card-tools/, with the working tree's bytes, except the
    repo-only ones (this dev/ folder, tests/, the build, check and test scripts, .gitignore)
  - zim/nomad-zim.js and zim/fzstd.min.js, copied from SD_Card_Template/assets/, so the card's
    reader and the tools' reader have one source
  - zim/pins.json, the sha256 of those two, for zim_indexer.js to check before it loads them

How the bytes are made the same every time:
  - entries sorted by name, folders included, each written with Python's zipfile
  - one date for every entry: SOURCE_DATE_EPOCH, or else the last commit's time
    (clamped to 1980-2107, the years a zip can hold; zips keep even seconds only)
  - modes 0755 for files git marks executable and for folders, 0644 for the rest
  - deflate at level 9, no extra fields, no comment

check rebuilds with the date already stamped in the zip it checks: a commit can't hold its own
time, and a cherry-pick changes commit times, so "the last commit's time" can't be recomputed
later. It then compares names, dates, modes and the sha256 of every file. Those must match.
The compressed bytes are compared too and reported, but a difference there alone is not a
failure: deflate output can differ between zlib builds (zlib-ng, for one), the same rule
tools/build/detzip.py follows (plan 6.7 §4.9). --bytes makes it a failure.
"""
import argparse
import calendar
import hashlib
import io
import json
import os
import subprocess
import sys
import tempfile
import time
import zipfile
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
TOOLS = os.path.dirname(HERE)                        # tools/card-tools
REPO = os.path.dirname(os.path.dirname(TOOLS))       # the repo root
TEMPLATE_ZIP = os.path.join(REPO, "SD_Card_Template", "Travel-Card-Tools.zip")
ASSETS = os.path.join(REPO, "SD_Card_Template", "assets")
PREFIX = "Travel-Card-Tools/"

# Files in tools/card-tools/ that serve the repo, not the person running the tools.
REPO_ONLY_DIRS = ("dev/", "tests/")
REPO_ONLY_FILES = {".gitignore", "build-zip.sh", "check-zip.sh", "run.sh"}

# Copied in from the card template at build time. They must not also sit in tools/card-tools/,
# or there would be two sources again.
FROM_TEMPLATE = {"zim/nomad-zim.js": "nomad-zim.js", "zim/fzstd.min.js": "fzstd.min.js"}
PINS = "zim/pins.json"

ZIP_MIN = 315532800      # 1980-01-01 00:00:00 UTC, the earliest date a zip can hold
ZIP_MAX = 4354819198     # 2107-12-31 23:59:58 UTC, the latest


def die(msg):
    sys.exit("cardzip: " + msg)


def git(*args):
    try:
        r = subprocess.run(["git", "-C", REPO] + list(args), stdout=subprocess.PIPE,
                           stderr=subprocess.PIPE, check=False)
    except OSError as e:
        die("git is needed (it lists the files to zip): %s" % e)
    if r.returncode != 0:
        die("git %s failed: %s" % (" ".join(args), r.stderr.decode("utf-8", "replace").strip()))
    return r.stdout


def tracked_files():
    """{path inside the tools: executable?} for every file git tracks under tools/card-tools/."""
    out = {}
    for rec in git("ls-files", "-s", "-z", "--", "tools/card-tools").split(b"\0"):
        if not rec:
            continue
        meta, path = rec.decode("utf-8").split("\t", 1)
        mode = meta.split(" ")[0]
        rel = path[len("tools/card-tools/"):]
        if rel in REPO_ONLY_FILES or rel.startswith(REPO_ONLY_DIRS):
            continue
        if mode == "120000":
            die("refusing the symlink %s" % path)
        if mode not in ("100644", "100755"):
            die("unexpected git mode %s for %s" % (mode, path))
        out[rel] = mode == "100755"
    # a new file has to be added to git first, so a stray local file never ships by accident
    for rec in git("ls-files", "-o", "--exclude-standard", "-z", "--", "tools/card-tools").split(b"\0"):
        rel = rec.decode("utf-8")[len("tools/card-tools/"):]
        if rec and rel not in REPO_ONLY_FILES and not rel.startswith(REPO_ONLY_DIRS):
            print("cardzip: note: %s is not in git, so it is left out" % rec.decode("utf-8"), file=sys.stderr)
    return out


def contents():
    """[(path inside the tools, bytes, executable?)], sorted: everything the zip holds."""
    files = []
    for rel, exe in tracked_files().items():
        if rel in FROM_TEMPLATE or rel == PINS:
            die("tools/card-tools/%s is made from SD_Card_Template/assets at build time; "
                "remove it from tools/card-tools" % rel)
        p = os.path.join(TOOLS, rel)
        if not os.path.isfile(p) or os.path.islink(p):
            die("%s is tracked by git but missing or not a plain file" % p)
        with open(p, "rb") as f:
            files.append((rel, f.read(), exe))
    pins = {}
    for rel, name in FROM_TEMPLATE.items():
        with open(os.path.join(ASSETS, name), "rb") as f:
            data = f.read()
        files.append((rel, data, False))
        pins[name] = hashlib.sha256(data).hexdigest()
    files.append((PINS, (json.dumps(pins, indent=2, sort_keys=True) + "\n").encode("utf-8"), False))
    files.sort(key=lambda t: t[0])
    return files


def default_epoch():
    sde = os.environ.get("SOURCE_DATE_EPOCH", "").strip()
    if sde:
        try:
            return int(sde)
        except ValueError:
            die("SOURCE_DATE_EPOCH must be a whole number of seconds, not %r" % sde)
    return int(git("log", "-1", "--format=%ct").decode().strip())


def stamp(epoch):
    epoch = min(max(epoch, ZIP_MIN), ZIP_MAX)
    return time.gmtime(epoch)[:6]


def zip_bytes(files, epoch):
    """The zip as bytes. Folders get their own entries, as the original zip had."""
    when = stamp(epoch)
    names = {}
    for rel, data, exe in files:
        names[PREFIX + rel] = (data, exe)
        parts = rel.split("/")[:-1]
        for i in range(len(parts) + 1):
            names.setdefault(PREFIX + "".join(p + "/" for p in parts[:i]), None)
    buf = io.BytesIO()
    with zipfile.ZipFile(buf, "w") as z:
        for name in sorted(names):
            info = zipfile.ZipInfo(name, date_time=when)
            info.create_system = 3                        # unix, whoever builds it
            if names[name] is None:                       # a folder
                info.external_attr = (0o040755 << 16) | 0x10
                info.compress_type = zipfile.ZIP_STORED
                z.writestr(info, b"")
            else:
                data, exe = names[name]
                info.external_attr = (0o100000 | (0o755 if exe else 0o644)) << 16
                info.compress_type = zipfile.ZIP_DEFLATED
                z.writestr(info, data, compresslevel=9)
    return buf.getvalue()


def write_atomic(path, data):
    d = os.path.dirname(os.path.abspath(path))
    fd, tmp = tempfile.mkstemp(dir=d, prefix=".cardzip-")
    try:
        with os.fdopen(fd, "wb") as f:
            f.write(data)
        os.chmod(tmp, 0o644)
        os.replace(tmp, path)
    except BaseException:
        if os.path.exists(tmp):
            os.unlink(tmp)
        raise


def cmd_build(a):
    epoch = a.epoch if a.epoch is not None else default_epoch()
    data = zip_bytes(contents(), epoch)
    write_atomic(a.out, data)
    print("cardzip: wrote %s (%d bytes, sha256 %s, dated %s UTC)" % (
        os.path.relpath(a.out), len(data), hashlib.sha256(data).hexdigest(),
        "%04d-%02d-%02d %02d:%02d:%02d" % stamp(epoch)))


def cmd_stage(a):
    """Write the zip's files into DIR (which must be empty or new), to run or test them."""
    os.makedirs(a.dir, exist_ok=True)
    if os.listdir(a.dir):
        die("%s is not empty" % a.dir)
    for rel, data, exe in contents():
        p = os.path.join(a.dir, *rel.split("/"))
        os.makedirs(os.path.dirname(p), exist_ok=True)
        with open(p, "wb") as f:
            f.write(data)
        os.chmod(p, 0o755 if exe else 0o644)
    print("cardzip: staged the tools in %s" % a.dir)


def entries(data):
    """{name: (date, mode, method, size, crc, sha256)} for every entry of a zip."""
    out = {}
    with zipfile.ZipFile(io.BytesIO(data)) as z:
        for i in z.infolist():
            if i.filename in out:
                die("the zip names %s twice" % i.filename)
            out[i.filename] = (i.date_time, i.external_attr >> 16, i.compress_type,
                               i.file_size, i.CRC, hashlib.sha256(z.read(i)).hexdigest())
    return out


def cmd_check(a):
    with open(a.zip, "rb") as f:
        committed = f.read()
    have = entries(committed)
    if not have:
        die("%s is empty" % a.zip)
    # rebuild with the committed zip's own date (see the top of this file for why)
    first = min(have)
    epoch = calendar.timegm(have[first][0] + (0, 0, 0))
    rebuilt = zip_bytes(contents(), epoch)
    # two builds from the same files must agree to the byte, or the zip isn't reproducible
    if zip_bytes(contents(), epoch) != rebuilt:
        print("cardzip: two rebuilds from the same files differ; the build is not deterministic")
        return 1
    want = entries(rebuilt)
    bad = []
    for name in sorted(set(have) | set(want)):
        if name not in want:
            bad.append("only in the committed zip: " + name)
        elif name not in have:
            bad.append("missing from the committed zip: " + name)
        elif have[name] != want[name]:
            what = [k for k, x, y in zip(("date", "mode", "method", "size", "crc", "sha256"), have[name], want[name]) if x != y]
            bad.append("%s differs (%s)" % (name, ", ".join(what)))
    if bad:
        print("cardzip: %s does not match tools/card-tools/ and SD_Card_Template/assets:" % a.zip)
        for b in bad:
            print("  " + b)
        print("Run tools/card-tools/build-zip.sh and commit the zip with the change.")
        return 1
    if committed == rebuilt:
        print("cardzip: OK, %s is byte-identical to a rebuild (%d entries)" % (os.path.relpath(a.zip), len(have)))
        return 0
    print("cardzip: every file, name, date and mode matches (%d entries), but the compressed bytes differ;" % len(have))
    print("         this zlib (%s) deflates differently from the one that built it" % zlib.ZLIB_RUNTIME_VERSION)
    return 1 if a.bytes else 0


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    sub = ap.add_subparsers(dest="cmd")
    b = sub.add_parser("build", help="write the zip")
    b.add_argument("--out", default=TEMPLATE_ZIP)
    b.add_argument("--epoch", type=int, help="the date to stamp, in seconds (default: SOURCE_DATE_EPOCH or the last commit's)")
    s = sub.add_parser("stage", help="write the zip's files into a folder")
    s.add_argument("dir")
    c = sub.add_parser("check", help="rebuild and compare")
    c.add_argument("zip", nargs="?", default=TEMPLATE_ZIP)
    c.add_argument("--bytes", action="store_true", help="also fail when only the compressed bytes differ")
    a = ap.parse_args()
    if a.cmd == "build":
        cmd_build(a)
    elif a.cmd == "stage":
        cmd_stage(a)
    elif a.cmd == "check":
        sys.exit(cmd_check(a))
    else:
        ap.print_help()
        sys.exit(2)


if __name__ == "__main__":
    main()
