#!/usr/bin/env python3
"""Write build-info.json for tools/build.sh: what was built, from what, with which toolchain.

It holds no paths and no wall-clock time, so two builds of one commit write the same bytes and
it can sit in SHA256SUMS with everything else. Standard library only (nomadfw.py's image and
header readers work without `cryptography`).
"""
import argparse
import hashlib
import json
import os
import re
import sys
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
import nomadfw  # noqa: E402


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def lock_versions(lock_text):
    libs = {}
    m = re.search(r"libraries (.*)$", lock_text, re.M)
    if m:
        for item in m.group(1).split(", "):
            name, _, ver = item.rpartition("@")
            libs[name] = ver
    plat = re.search(r"platform (\S+)@(\S+),", lock_text)
    return ("%s@%s" % plat.groups()) if plat else None, libs


def main():
    ap = argparse.ArgumentParser()
    for k in ("out", "commit", "sde", "mode", "version", "channel", "cli", "lock", "fqbn", "sketch",
              "no-ota", "profile", "card-tools"):
        ap.add_argument("--" + k, required=True)
    ap.add_argument("--define", action="append", default=[])
    ap.add_argument("--board", action="append", required=True)
    a = ap.parse_args()

    lock_text = nomadfw.slurp(a.lock, text=True)
    platform, libs = lock_versions(lock_text)
    devkey = any(d == "NOMAD_FW_DEVKEY" or d.startswith("NOMAD_FW_DEVKEY=") and not d.endswith("=0")
                 for d in a.define)
    key_header = os.path.join(a.sketch, "NomadFirmwareKeyDev.h" if devkey else "NomadReleaseKeys.h")
    try:
        keys = nomadfw.header_keys(nomadfw.slurp(key_header, text=True), key_header)
    except (OSError, nomadfw.ToolError):
        keys = []
    info = {
        "format": 1,
        "commit": a.commit,
        "sourceDateEpoch": int(a.sde),
        "mode": a.mode,
        "toolchain": {
            "arduinoCli": a.cli,
            "lockSha256": hashlib.sha256(lock_text.encode()).hexdigest(),
            "pinned": a.profile == "1",
            "platform": platform,
            "fqbn": a.fqbn,
            "libraries": libs,
        },
        "boards": {},
    }
    if os.path.exists(a.card_tools):
        # until 6.4 brings the card tools' source into the repo, the committed zip is recorded
        # here so a change to it shows up in the release diff (plan 6.7 §4.9)
        with zipfile.ZipFile(a.card_tools) as z:
            names = sorted(n for n in z.namelist() if not n.endswith("/"))
        info["cardTools"] = {"zip": "SD_Card_Template/Travel-Card-Tools.zip", "sha256": sha256_file(a.card_tools),
                             "files": len(names),
                             "namesSha256": hashlib.sha256("\n".join(names).encode()).hexdigest()}
    for board in a.board:
        n = "nomad-%s-%s" % (a.version, board)
        img_path = os.path.join(a.out, n + ".bin")
        img = nomadfw.slurp(img_path)
        i = nomadfw.image_info(img)
        defs = ["BOARD_USB_C=%d" % (board == "s3-usbc")] + [d for d in a.define if d != "BOARD_USB_C"]
        info["boards"][board] = {
            "version": a.version,
            "channel": a.channel,
            "defines": defs,
            "ota": bool(keys) and a.no_ota != "1",
            "keyIds": [nomadfw.key_id(der) for _, der in keys],
            "appBytes": len(img),
            "slotBytes": nomadfw.SLOT,
            "elfSha256": sha256_file(os.path.join(a.out, n + ".elf")),
            "imageElfSha256": i.get("elfSha256"),
            "imageDigest": i["imageDigest"],
            "flash": [["0x0", n + "-bootloader.bin"], ["0x8000", n + "-partitions.bin"],
                      ["0xe000", "boot_app0.bin"], ["0x10000", n + ".bin"]],
        }
    with open(os.path.join(a.out, "build-info.json"), "w", encoding="utf-8") as f:
        json.dump(info, f, indent=1, sort_keys=True)
        f.write("\n")


if __name__ == "__main__":
    main()
