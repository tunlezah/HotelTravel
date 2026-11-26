#!/usr/bin/env python3
"""Fill tools/card-tools/translate_pins.json, the hashes translate_packs.py checks downloads against.

    python3 -I tools/card-tools/dev/pin_translate.py              pin every model and the runtime anew
    python3 -I tools/card-tools/dev/pin_translate.py --keep       keep existing pins, add only the missing
    python3 -I tools/card-tools/dev/pin_translate.py --only Xenova/opus-mt-en-es ...
    python3 -I tools/card-tools/dev/pin_translate.py --full       also download the big model files to check them

For the maintainer only (plan 6.4 §4.3.4). It is not in the tools zip: someone running the
tools must never re-pin from whatever the internet says that day, or the pins prove nothing.
Run it when adding a language or moving to newer models, read the diff, then rebuild the zip
(build-zip.sh) and commit both.

What it records:
  - runtime: each file of the Translate page's browser runtime, from the exact npm version on
    unpkg (translate_packs.RUNTIME_BASE), downloaded here and hashed: {url, sha256, size}
  - models: for each Hugging Face repo in translate_packs.CATALOG, the commit main points at
    now ("rev", so downloads use resolve/<rev>/ and can't change under us), and for each file
    the tools ship, {sha256, size}. Big files are stored in git LFS, and the HF API gives
    their sha256 (lfs.oid) and size. Small files are not, so they are downloaded at that
    commit, checked against the git blob id the API gives, and hashed here.
  - unusable: repos that lack a file the page needs, with the reason. translate_packs.py
    says those can't be had, rather than calling them unpinned.

It needs only the standard library and the internet (huggingface.co and unpkg.com).
"""
import argparse
import datetime
import hashlib
import json
import os
import re
import sys
import tempfile
import urllib.parse
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
TOOLS = os.path.dirname(HERE)
sys.path.insert(0, TOOLS)
import translate_packs as tp  # noqa: E402

OUT = os.path.join(TOOLS, "translate_pins.json")
REQUIRED = [f for f in tp.MODEL_FILES + tp.ONNX_FILES if f not in tp.OPTIONAL_MODEL_FILES]
UA = {"User-Agent": "nomad-card-tools-pin/1.0"}


def get(url, limit=None):
    """The body of url, refusing more than `limit` bytes."""
    with urllib.request.urlopen(urllib.request.Request(url, headers=UA), timeout=120) as r:
        data = r.read(limit + 1 if limit else -1)
    if limit and len(data) > limit:
        raise RuntimeError(f"{url} is bigger than the {limit} bytes the API said")
    return data


def get_json(url):
    return json.loads(get(url).decode("utf-8"))


def git_blob_id(data):
    return hashlib.sha1(b"blob %d\0" % len(data) + data).hexdigest()


def sha256_of_url(url, size):
    """sha256 of a download, streamed to a temporary file so a 300 MB model needn't fit in RAM."""
    h, got = hashlib.sha256(), 0
    with urllib.request.urlopen(urllib.request.Request(url, headers=UA), timeout=300) as r, \
            tempfile.TemporaryFile() as f:
        while True:
            chunk = r.read(1 << 20)
            if not chunk:
                break
            got += len(chunk)
            h.update(chunk)
            f.write(chunk)
    if got != size:
        raise RuntimeError(f"{url}: got {got} bytes, the API said {size}")
    return h.hexdigest()


def pin_model(repo, full):
    """({rev, files}, None) or (None, why it can't be used)."""
    q = urllib.parse.quote
    rev = get_json(f"{tp.HF}/api/models/{repo}/revision/main")["sha"]
    if not re.fullmatch(r"[0-9a-f]{40}", rev or ""):
        raise RuntimeError(f"{repo}: odd commit id {rev!r}")
    tree = get_json(f"{tp.HF}/api/models/{repo}/tree/{rev}?recursive=true")
    by = {f["path"]: f for f in tree if f.get("type") == "file"}
    missing = [p for p in REQUIRED if p not in by]
    if missing:
        return None, f"no {', '.join(missing)} at {rev}"
    files = {}
    for path in tp.MODEL_FILES + tp.ONNX_FILES:
        f = by.get(path)
        if f is None:
            continue
        url = f"{tp.HF}/{repo}/resolve/{rev}/{q(path)}"
        lfs = f.get("lfs")
        if lfs:
            sha, size = lfs.get("sha256") or lfs.get("oid"), int(lfs["size"])
            if full and sha256_of_url(url, size) != sha:
                raise RuntimeError(f"{repo}/{path}: the download doesn't match the API's sha256")
        else:
            size = int(f["size"])
            data = get(url, limit=size)
            if len(data) != size or git_blob_id(data) != f["oid"]:
                raise RuntimeError(f"{repo}/{path}: the download doesn't match the API's git blob id")
            sha = hashlib.sha256(data).hexdigest()
        if not re.fullmatch(r"[0-9a-f]{64}", sha or ""):
            raise RuntimeError(f"{repo}/{path}: odd sha256 {sha!r}")
        files[path] = {"sha256": sha, "size": size}
    return {"rev": rev, "files": files}, None


def pin_runtime():
    out = {}
    for name in tp.RUNTIME_FILES:
        url = f"{tp.RUNTIME_BASE}/{name}"
        data = get(url)
        out[name] = {"url": url, "sha256": hashlib.sha256(data).hexdigest(), "size": len(data)}
        print(f"  runtime {name}: {len(data)} bytes")
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--only", nargs="+", metavar="REPO", help="pin just these repos (keeps the others)")
    ap.add_argument("--keep", action="store_true", help="keep every existing pin, add only what's missing")
    ap.add_argument("--full", action="store_true", help="download the big LFS files too and check their sha256")
    ap.add_argument("--out", default=OUT)
    a = ap.parse_args()

    repos = sorted({row[0] for rows in tp.CATALOG.values() for row in rows})
    old = {}
    if os.path.exists(a.out):
        with open(a.out, encoding="utf-8") as f:
            old = json.load(f)
    pins = {"format": 1, "runtime": dict(old.get("runtime", {})), "models": dict(old.get("models", {})),
            "unusable": dict(old.get("unusable", {}))}
    if a.only:
        unknown = [r for r in a.only if r not in repos]
        if unknown:
            sys.exit("pin_translate: not in translate_packs.CATALOG: " + ", ".join(unknown))
        todo = a.only
    elif a.keep:
        todo = [r for r in repos if r not in pins["models"] and r not in pins["unusable"]]
    else:
        todo = repos
    if not a.only and (not a.keep or not pins["runtime"]):
        pins["runtime"] = pin_runtime()
    for repo in todo:
        pin, why = pin_model(repo, a.full)
        pins["models"].pop(repo, None)
        pins["unusable"].pop(repo, None)
        if pin:
            pins["models"][repo] = pin
            print(f"  {repo} @ {pin['rev'][:12]}: {sum(f['size'] for f in pin['files'].values()):,} bytes")
        else:
            pins["unusable"][repo] = why
            print(f"  {repo}: unusable, {why}")
    # repos no longer in the catalog drop out
    pins["models"] = {r: p for r, p in sorted(pins["models"].items()) if r in repos}
    pins["unusable"] = {r: w for r, w in sorted(pins["unusable"].items()) if r in repos}
    pins["checked"] = datetime.date.today().isoformat()
    pins["note"] = ("Written by dev/pin_translate.py. translate_packs.py downloads only these files, at "
                    "these commits, and installs a file only when its size and sha256 match.")
    tmp = a.out + ".tmp"
    with open(tmp, "w", encoding="utf-8") as f:
        json.dump(pins, f, indent=1, sort_keys=True)
        f.write("\n")
    os.replace(tmp, a.out)
    print(f"pin_translate: {len(pins['models'])} models pinned, {len(pins['unusable'])} unusable, "
          f"{len(pins['runtime'])} runtime files -> {a.out}")


if __name__ == "__main__":
    main()
