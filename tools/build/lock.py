#!/usr/bin/env python3
"""Write tools/build/toolchain.lock: the SHA-256 of every archive the Nomad build downloads.

Run it with `python3 -I tools/build/lock.py` after changing sketch.yaml (a new core or library
version), then review the lock's diff as one commit. tools/build.sh refuses to run arduino-cli
until every archive in the lock is on disk with exactly this size and hash, and fails the build
if anything ends up in the download folder that the lock doesn't name. So a package index that
changes under us (a re-tagged release, a swapped zip) can't slip a different compiler or library
into a build that carries the same version numbers.

Only the standard library: this runs before anything is installed.

The lock has one line per archive:
    <sha256> <size> <staging path> <url>
The staging path is where arduino-cli keeps its downloads, under <data>/staging/ (packages/ for
platforms and tools, libraries/ for libraries). arduino-cli itself goes in cli/, which
tools/build.sh fetches the same way.
"""
import argparse
import gzip
import hashlib
import json
import os
import re
import sys
import urllib.request

# arduino-cli's own downloads, and the indexes the profile's platform and libraries come from.
CLI_BASE = "https://downloads.arduino.cc/arduino-cli/"
ARDUINO_INDEX = "https://downloads.arduino.cc/packages/package_index.json"   # the "arduino" packager (dfu-util)
LIBRARY_INDEX = "https://downloads.arduino.cc/libraries/library_index.json.gz"
# Tools every arduino-cli release installs by itself on first run, from the "builtin" packager.
# Their versions are fixed inside each arduino-cli release, so they are listed here per release.
# ctags writes the .ino's function prototypes, so it changes the compiled code; the discovery
# and monitor tools don't, but an unpinned download is an unpinned download.
BUILTIN_TOOLS = {
    "1.5.1": [("ctags", "5.8-arduino12"), ("serial-discovery", "1.5.2"), ("mdns-discovery", "1.1.0"),
              ("serial-monitor", "0.15.0"), ("dfu-discovery", "0.1.2")],
}

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
SKETCH_YAML = os.path.join(REPO, "firmware", "JcorpNomadProject", "sketch.yaml")
LOCK = os.path.join(HERE, "toolchain.lock")


class LockError(Exception):
    pass


def read_profile(path, name="nomad"):
    """The bits of sketch.yaml we need. sketch.yaml is ours and simple, so a few regexes do;
    anything they can't read is an error rather than a guess."""
    text = open(path, encoding="utf-8").read()
    m = re.search(r"^  %s:\n((?:    .*\n|\s*\n)+)" % re.escape(name), text + "\n", re.M)
    if not m:
        raise LockError("no profile %r in %s" % (name, path))
    body = m.group(1)
    plat = re.findall(r"^\s+- platform: ([\w.-]+):([\w.-]+) \(([\w.+-]+)\)\s*$", body, re.M)
    urls = re.findall(r"^\s+platform_index_url: (\S+)\s*$", body, re.M)
    fqbn = re.findall(r"^\s+fqbn: (\S+)\s*$", body, re.M)
    libs = re.findall(r"^\s+- ([A-Za-z0-9][\w .-]*?) \(([\w.+-]+)\)\s*(?:#.*)?$", body, re.M)
    if len(plat) != 1 or len(urls) != 1 or len(fqbn) != 1:
        raise LockError("expected exactly one platform, platform_index_url and fqbn in %s" % path)
    return {"packager": plat[0][0], "arch": plat[0][1], "version": plat[0][2],
            "index": urls[0], "fqbn": fqbn[0], "libraries": libs}


def fetch(url, cache_dir):
    """The bytes at url, kept in cache_dir under the URL's last name so a re-run is offline."""
    name = os.path.join(cache_dir, url.rsplit("/", 1)[1]) if cache_dir else None
    if name and os.path.exists(name):
        return open(name, "rb").read()
    with urllib.request.urlopen(url, timeout=120) as r:
        data = r.read()
    if name:
        os.makedirs(cache_dir, exist_ok=True)
        with open(name, "wb") as f:
            f.write(data)
    return data


def sha_of(checksum):
    m = re.fullmatch(r"SHA-256:([0-9a-f]{64})", checksum or "")
    if not m:
        raise LockError("index entry has no SHA-256 checksum: %r" % checksum)
    return m.group(1)


def host_matches(host, want):
    # arduino-cli picks a tool build by host triplet; an exact match first, then its own
    # loose rule for 64-bit Linux ("x86_64-.*linux-gnu")
    return host == want or (want == "x86_64-pc-linux-gnu" and re.fullmatch(r"x86_64-.*linux-gnu", host))


def tool_line(packages, packager, name, version, host):
    pkg = packages.get(packager)
    if not pkg:
        raise LockError("no package index for packager %r (tool %s)" % (packager, name))
    for t in pkg["tools"]:
        if t["name"] == name and t["version"] == version:
            systems = [s for s in t["systems"] if s["host"] == host] or \
                      [s for s in t["systems"] if host_matches(s["host"], host)]
            if not systems:
                raise LockError("%s:%s@%s has no build for %s" % (packager, name, version, host))
            s = systems[0]
            return (sha_of(s["checksum"]), int(s["size"]), "packages/" + s["archiveFileName"], s["url"])
    raise LockError("tool %s:%s@%s is not in the index" % (packager, name, version))


def resolve(profile, cli_version, host, cache_dir):
    lines = []
    # 1. arduino-cli itself, from its published checksum list
    cli_name = "arduino-cli_%s_Linux_64bit.tar.gz" % cli_version
    sums = fetch(CLI_BASE + "%s-checksums.txt" % cli_version, cache_dir).decode()
    m = re.search(r"^([0-9a-f]{64})\s+%s$" % re.escape(cli_name), sums, re.M)
    if not m:
        raise LockError("%s is not in the arduino-cli %s checksum list" % (cli_name, cli_version))
    cli = fetch(CLI_BASE + cli_name, cache_dir)            # the list has no sizes: measure it
    if hashlib.sha256(cli).hexdigest() != m.group(1):
        raise LockError("downloaded %s doesn't match its published checksum" % cli_name)
    lines.append((m.group(1), len(cli), "cli/" + cli_name, CLI_BASE + cli_name))

    # 2. the platform and every tool it depends on, then arduino-cli's own built-in tools
    if cli_version not in BUILTIN_TOOLS:
        raise LockError("add arduino-cli %s's built-in tool versions to BUILTIN_TOOLS" % cli_version)
    packages = {}
    for url in (profile["index"], ARDUINO_INDEX):
        for p in json.loads(fetch(url, cache_dir))["packages"]:
            packages.setdefault(p["name"], p)
    pkg = packages.get(profile["packager"])
    plat = [p for p in (pkg or {}).get("platforms", [])
            if p["architecture"] == profile["arch"] and p["version"] == profile["version"]]
    if len(plat) != 1:
        raise LockError("platform %s:%s@%s not found once in %s" % (profile["packager"], profile["arch"],
                                                                  profile["version"], profile["index"]))
    p = plat[0]
    lines.append((sha_of(p["checksum"]), int(p["size"]), "packages/" + p["archiveFileName"], p["url"]))
    for dep in p.get("toolsDependencies", []):
        lines.append(tool_line(packages, dep["packager"], dep["name"], dep["version"], host))
    for name, version in BUILTIN_TOOLS[cli_version]:
        lines.append(tool_line(packages, "builtin", name, version, host))

    # 3. the libraries, exactly the versions named (profiles don't pull dependencies)
    index = json.loads(gzip.decompress(fetch(LIBRARY_INDEX, cache_dir)))
    for name, version in profile["libraries"]:
        hits = [l for l in index["libraries"] if l["name"] == name and l["version"] == version]
        if len(hits) != 1:
            raise LockError("library %s@%s not found once in the library index" % (name, version))
        l = hits[0]
        lines.append((sha_of(l["checksum"]), int(l["size"]), "libraries/" + l["archiveFileName"], l["url"]))

    seen = set()
    for _, _, path, _ in lines:
        if path in seen:                   # two archives with one name would overwrite each other
            raise LockError("two archives share the staging path %s" % path)
        seen.add(path)
    return lines


def render(profile, cli_version, host, lines):
    out = ["# tools/build/toolchain.lock - written by tools/build/lock.py; do not edit by hand.",
           "# Every archive the Nomad build downloads, for host %s:" % host,
           "#   platform %s:%s@%s, arduino-cli %s, libraries %s" % (
               profile["packager"], profile["arch"], profile["version"], cli_version,
               ", ".join("%s@%s" % l for l in profile["libraries"])),
           "# <sha256> <size> <path under the download folder> <url>"]
    out += ["%s %d %s %s" % l for l in lines]
    return "\n".join(out) + "\n"


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--sketch-yaml", default=SKETCH_YAML)
    ap.add_argument("--profile", default="nomad")
    ap.add_argument("--cli-version", default="1.5.1")
    ap.add_argument("--host", default="x86_64-pc-linux-gnu")
    ap.add_argument("--cache", default=None, help="keep downloaded indexes here (re-runs are offline)")
    ap.add_argument("--out", default=LOCK)
    ap.add_argument("--check", action="store_true", help="fail if the lock on disk differs")
    a = ap.parse_args(argv)
    try:
        profile = read_profile(a.sketch_yaml, a.profile)
        text = render(profile, a.cli_version, a.host, resolve(profile, a.cli_version, a.host, a.cache))
    except (LockError, OSError, ValueError, KeyError) as e:
        print("lock.py: %s" % e, file=sys.stderr)
        return 2
    if a.check:
        old = open(a.out, encoding="utf-8").read() if os.path.exists(a.out) else ""
        if old != text:
            print("lock.py: %s is out of date; run tools/build/lock.py" % a.out, file=sys.stderr)
            return 1
        return 0
    with open(a.out, "w", encoding="utf-8") as f:
        f.write(text)
    print("wrote %s (%d archives)" % (a.out, len(text.splitlines()) - 4))
    return 0


if __name__ == "__main__":
    sys.exit(main())
