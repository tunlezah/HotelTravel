"""A stand-in for the GitHub CLI, for tools/release's tests: the few `gh release` commands
assemble_site.py and publish.sh use, served from a folder instead of GitHub.

    FAKE_GH_ROOT/<tag>/release.json   the release: tagName, isDraft, isPrerelease, createdAt,
                                      publishedAt, url
    FAKE_GH_ROOT/<tag>/<asset>        its files
    FAKE_GH_ROOT/calls.log            every call, one per line, for the tests to read

install(bindir, root) writes an executable `gh` into bindir and returns the environment
(PATH and FAKE_GH_ROOT) to run it with.
"""
import os
import sys

SCRIPT = r'''
import fnmatch, json, os, shutil, sys
root = os.environ["FAKE_GH_ROOT"]
a = sys.argv[1:]
with open(os.path.join(root, "calls.log"), "a") as f:
    f.write(" ".join(a) + "\n")
def opt(name):
    return [a[i + 1] for i, x in enumerate(a) if x == name]
def meta(d):
    with open(os.path.join(d, "release.json")) as f:
        return json.load(f)
def assets(d):
    return sorted(n for n in os.listdir(d) if n != "release.json")
if a[:2] == ["release", "list"]:
    rows = []
    for tag in sorted(os.listdir(root)):
        if os.path.isdir(os.path.join(root, tag)):
            m = meta(os.path.join(root, tag))
            if not (m["isDraft"] and "--exclude-drafts" in a):
                rows.append({"tagName": tag, "publishedAt": m["publishedAt"], "isDraft": m["isDraft"]})
    print(json.dumps(rows)); sys.exit(0)
tag = a[2]
d = os.path.join(root, tag)
if not os.path.isdir(os.path.join(d)):
    print("release not found", file=sys.stderr); sys.exit(1)
m = meta(d)
if a[:2] == ["release", "view"]:
    m["assets"] = [{"name": n, "size": os.path.getsize(os.path.join(d, n))} for n in assets(d)]
    jq = opt("--jq")
    if jq == [".isDraft"]:
        print(json.dumps(m["isDraft"]))
    elif jq == [".assets[].name"]:
        print("\n".join(x["name"] for x in m["assets"]))
    elif jq:
        print("fake gh: unsupported --jq " + jq[0], file=sys.stderr); sys.exit(2)
    else:
        print(json.dumps(m))
    sys.exit(0)
if a[:2] == ["release", "download"]:
    out = opt("--dir")[0]
    pats = opt("--pattern") or ["*"]
    os.makedirs(out, exist_ok=True)
    for n in assets(d):
        if any(fnmatch.fnmatchcase(n, p) for p in pats):
            shutil.copy(os.path.join(d, n), os.path.join(out, n))
    sys.exit(0)
if a[:2] == ["release", "upload"]:
    if not m["isDraft"]:
        print("HTTP 422: cannot modify an immutable release", file=sys.stderr); sys.exit(1)
    for p in a[3:]:
        if p.startswith("--"):
            continue
        if os.path.exists(os.path.join(d, os.path.basename(p))) and "--clobber" not in a:
            print("asset exists", file=sys.stderr); sys.exit(1)
        shutil.copy(p, os.path.join(d, os.path.basename(p)))
    sys.exit(0)
if a[:2] == ["release", "delete-asset"]:
    os.remove(os.path.join(d, a[3])); sys.exit(0)
if a[:2] == ["release", "edit"]:
    if "--draft=false" in a:
        m["isDraft"] = False
        m["publishedAt"] = "2026-11-28T10:00:00Z"
    if "--prerelease" in a:
        m["isPrerelease"] = True
    with open(os.path.join(d, "release.json"), "w") as f:
        json.dump(m, f)
    sys.exit(0)
print("fake gh: unsupported: " + " ".join(a), file=sys.stderr); sys.exit(2)
'''


def install(bindir, root):
    os.makedirs(bindir, exist_ok=True)
    path = os.path.join(bindir, "gh")
    with open(path, "w") as f:
        f.write("#!%s -I\n%s" % (sys.executable, SCRIPT))
    os.chmod(path, 0o755)
    return {"PATH": bindir + os.pathsep + os.environ.get("PATH", ""), "FAKE_GH_ROOT": root}
