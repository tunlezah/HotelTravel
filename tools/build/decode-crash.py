#!/usr/bin/env python3
"""Turn the crash in a Travel support file into function names:

    python3 -I tools/build/decode-crash.py support.json --elf-dir dist/ [--addr2line PATH]

The support file (admin page, Support) has the crashing build's ELF hash prefix, the program
counter and the backtrace. This picks the .elf in --elf-dir whose SHA-256 starts with that
prefix (every release publishes its .elf) and runs the toolchain's addr2line on the addresses.
addr2line comes from --addr2line, $ADDR2LINE, or the tools.env tools/build.sh writes next to
its build folder. Paths print as /nomad/... (the repo); in gdb use
`set substitute-path /nomad <your checkout>`.
"""
import argparse
import glob
import hashlib
import json
import os
import shlex
import subprocess
import sys


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def find_addr2line(arg):
    if arg:
        return arg
    if os.environ.get("ADDR2LINE"):
        return os.environ["ADDR2LINE"]
    here = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    for env in glob.glob(os.path.join(here, "build", "*", "tools.env")):
        with open(env, encoding="utf-8") as f:
            for line in f:
                if line.startswith("ADDR2LINE="):
                    return shlex.split(line.split("=", 1)[1])[0]
    sys.exit("decode-crash: no addr2line; pass --addr2line, set ADDR2LINE, or run tools/build.sh once")


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("support")
    ap.add_argument("--elf-dir", required=True)
    ap.add_argument("--addr2line")
    a = ap.parse_args()
    with open(a.support, encoding="utf-8") as f:
        s = json.load(f)
    # the admin page's support file may wrap /api/support in an object of its own
    crash = s.get("crash") or next((v["crash"] for v in s.values() if isinstance(v, dict) and v.get("crash")), {})
    prefix = str(crash.get("elf", "")).lower()
    if not prefix:
        sys.exit("decode-crash: the support file has no stored crash")
    elfs = [p for p in glob.glob(os.path.join(a.elf_dir, "*.elf")) if sha256_file(p).startswith(prefix)]
    if len(elfs) != 1:
        sys.exit("decode-crash: %d .elf files in %s start with %s; need exactly one (the crashing build's)"
                 % (len(elfs), a.elf_dir, prefix))
    addrs = [crash.get("pc")] + list(crash.get("bt") or [])
    addrs = [x if str(x).startswith("0x") else hex(int(x)) for x in addrs if x not in (None, "")]
    print("crash in task %s, %s; build %s" % (crash.get("task", "?"), os.path.basename(elfs[0]), prefix))
    r = subprocess.run([find_addr2line(a.addr2line), "-pfiaC", "-e", elfs[0]] + addrs)
    return r.returncode


if __name__ == "__main__":
    sys.exit(main())
