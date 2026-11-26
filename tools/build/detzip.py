#!/usr/bin/env python3
"""Make a zip whose bytes depend only on the files in it: tools/build/detzip.py --root DIR --out F.zip [--prefix P/]

Entries are sorted, every date is SOURCE_DATE_EPOCH (clamped to 1980, the first date a zip can
hold), modes are 0644 (0755 for *.sh and *.bat), no extra fields are written, and data is
deflated at level 9. Symlinks are refused. It also writes F.zip.files.sha256, one
"sha256  path" line per file, sorted: deflate output can differ between zlib builds (zlib-ng,
for one), so two zips are judged equal by that list, and byte-equal only inside the container.
"""
import argparse
import hashlib
import os
import sys
import time
import zipfile


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--root", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--prefix", default="")
    a = ap.parse_args()
    if a.prefix and (not a.prefix.endswith("/") or a.prefix.startswith("/") or ".." in a.prefix.split("/")):
        sys.exit("detzip: --prefix is a relative folder ending in '/'")
    sde = int(os.environ.get("SOURCE_DATE_EPOCH", "315532800"))
    stamp = time.gmtime(max(sde, 315532800))[:6]          # 1980-01-01 or later
    files = []
    for dirpath, dirnames, filenames in os.walk(a.root, followlinks=False):
        dirnames.sort()
        for d in dirnames:
            if os.path.islink(os.path.join(dirpath, d)):
                sys.exit("detzip: refusing the symlink %s" % os.path.join(dirpath, d))
        for f in filenames:
            p = os.path.join(dirpath, f)
            if os.path.islink(p):
                sys.exit("detzip: refusing the symlink %s" % p)
            files.append(os.path.relpath(p, a.root).replace(os.sep, "/"))
    files.sort()
    lines = []
    with zipfile.ZipFile(a.out, "w", zipfile.ZIP_DEFLATED) as z:
        for rel in files:
            with open(os.path.join(a.root, rel), "rb") as f:
                data = f.read()
            info = zipfile.ZipInfo(a.prefix + rel, date_time=stamp)
            mode = 0o755 if rel.endswith((".sh", ".bat")) else 0o644
            info.external_attr = (0o100000 | mode) << 16
            info.create_system = 3                          # unix, whatever builds it
            info.compress_type = zipfile.ZIP_DEFLATED
            z.writestr(info, data, compresslevel=9)
            lines.append("%s  %s" % (hashlib.sha256(data).hexdigest(), a.prefix + rel))
    with open(a.out + ".files.sha256", "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + ("\n" if lines else ""))
    print("detzip: %s (%d files)" % (a.out, len(files)))


if __name__ == "__main__":
    main()
