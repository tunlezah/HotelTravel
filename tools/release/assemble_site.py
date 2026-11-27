#!/usr/bin/env python3
"""assemble_site.py - build this fork's update site (GitHub Pages) from its published releases.

The site holds only what published GitHub Releases hold, laid out where Nomad and the phone look
for it (plan U sections 4.2, 4.3 and 4.9, with decisions D2 and D3). release/channels.json says
which release each channel serves; it is the one file the owner edits to move a channel.
Everything is checked before anything is written, and any doubt stops the build (fail closed):
  - the release is published, not a draft, and its files match its SHA256SUMS
  - each .nomadfw: the trailer Nomad checks (tools/nomadfw.py's reader), signed by a key in
    NomadReleaseKeys.h, for the board its name says and the version its tag says, wrapping
    exactly the image the USB flash page installs
  - the interface list (ui-manifest-<v>.txt): Nomad's grammar (tools/ui-manifest.py's parser),
    signed by a key in NomadReleaseKeys.h, version <v>, base "../ui/<v>/", valid for the channel
    it is published on; and every file in the zip present, the size and SHA-256 it lists,
    with no "..", absolute path, link or extra file
  - esp-web-tools, vendored for the flash page, is the npm tarball with the pinned SHA-512
  - the whole site is under 900 MB (Pages allows 1 GB)

Layout (under --out; the site is https://tunlezah.github.io/travel/):
    index.html                                   channels, versions, key fingerprints, privacy
    update/v1/<channel>/firmware.json            the device's list (format 1, NomadFirmware.h)
    update/v1/<channel>/ui-manifest.txt          the phone's signed interface list (D3)
    update/v1/fw/<v>/nomad-<v>-<board>.nomadfw   by version, so no cache ever holds a stale copy
    update/v1/ui/<v>/<card path>                 the interface files the list names
    flash/index.html                             the USB flash page (ESP Web Tools)
    flash/esp-web-tools/...                      the vendored esp-web-tools
    flash/<v>/<board>.json                       its manifest for one board
    flash/<v>/<board>/{bootloader,partitions,boot_app0,app}.bin

Commands (python3 -I; the standard library plus the openssl and gh command-line tools):
    fetch          download the releases release/channels.json names (gh: GH_TOKEN, GH_REPO)
    build          check the downloaded releases and lay out the site
    check-release  build's checks on one release folder (publish.sh runs it before publishing)
    check-channels check release/channels.json
    set-channel    point a channel at a tag, or at nothing (publish.sh --channel)
    previous-ui    download the interface list of the latest published release (CI, publish.sh)
    asset          print a release asset's name from the one ASSETS table
    esp-web-tools-url  where the pinned esp-web-tools tarball is downloaded from

Exit codes: 0 ok, 1 usage, 2 a check failed.
"""
import argparse
import base64
import hashlib
import html
import importlib.util
import io
import json
import os
import re
import shutil
import stat
import subprocess
import sys
import tarfile
import tempfile
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
TOOLS = os.path.dirname(HERE)
REPO = os.path.dirname(TOOLS)
sys.path.insert(0, TOOLS)                       # python3 -I leaves tools/ out of the path
import nomadfw  # noqa: E402  (the key header reader and the .nomadfw trailer rules)

OWNER_REPO = "tunlezah/travel"
SITE_URL = "https://tunlezah.github.io/travel/"
REPO_URL = "https://github.com/" + OWNER_REPO
SITE_NAME = "Travel (tunlezah/travel)"
DEFAULT_TRUST = os.path.join(REPO, "firmware", "JcorpNomadProject", "NomadReleaseKeys.h")
MAX_SITE_BYTES = 900 * 1000 * 1000             # Pages allows 1 GB; keep a margin
MAX_FIRMWARE_JSON = 2048                        # the device parses it in a 4 KB document

# Release asset names (plan U section 4.3, with decision D3). The one place they are written:
# tools/build.sh makes the firmware files, tools/release/ui-assets.sh the interface files, and
# publish.sh turns each .unsigned one into a signed one. {v} is the version (the tag without its
# "v"), {board} one of BOARDS.
ASSETS = {
    "nomadfw": "nomad-{v}-{board}.nomadfw",                     # owner-signed: over the air
    "nomadfw_unsigned": "nomad-{v}-{board}.nomadfw.unsigned",   # CI: for the owner to sign
    "app": "nomad-{v}-{board}.bin",                             # USB: flash page and esptool
    "bootloader": "nomad-{v}-{board}-bootloader.bin",
    "partitions": "nomad-{v}-{board}-partitions.bin",
    "boot_app0": "boot_app0.bin",
    "ui_manifest": "ui-manifest-{v}.txt",                       # owner-signed interface list (D3)
    "ui_manifest_unsigned": "ui-manifest-{v}.txt.unsigned",     # CI: for the owner to sign
    "ui_zip": "nomad-ui-{v}.zip",                               # the interface files it lists
    "sums": "SHA256SUMS",
    "build_info": "build-info.json",
}
SITE_NEEDS = ("nomadfw", "app", "bootloader", "partitions", "boot_app0", "ui_manifest", "ui_zip",
              "sums", "build_info")
DRAFT_NEEDS = ("nomadfw_unsigned", "app", "bootloader", "partitions", "boot_app0",
               "ui_manifest_unsigned", "ui_zip", "sums", "build_info")
BOARDS = nomadfw.BOARDS
BOARD_LABEL = {"s3-usba": "USB-A (Waveshare ESP32-S3 1.47)", "s3-usbc": "USB-C (Waveshare ESP32-S3 1.47B)"}

# The USB parts and where they go: tools/flash-nomad.sh and the app3M_fat9M_16MB partition
# table. Each part must fit before the next one, and NVS (0x9000-0xDFFF) is never written.
FLASH_PARTS = (("bootloader", "bootloader.bin", 0x0, 0x8000),
               ("partitions", "partitions.bin", 0x8000, 0x1000),
               ("boot_app0", "boot_app0.bin", 0xE000, 0x2000),
               ("app", "app.bin", 0x10000, nomadfw.SLOT))

# Channels (decision D2). bench-test is optional: NOMAD_FW_BENCH=2 builds pull firmware from it.
CHANNELS = ("stable", "experimental", "bench-test")
REQUIRED_CHANNELS = ("stable", "experimental")
TAG_RE = re.compile(r"^v[0-9]+(\.[0-9]+){1,3}$")      # numeric versions only (decision D10)

# esp-web-tools for the flash page: the npm tarball, checked against npm's published SHA-512
# ("integrity") before a byte of it is used. Resolved 2026-11-26; 10.4.0 was published
# 2026-07-15 (plan U section 4.2). Only dist/web/ (the browser bundle) and LICENSE are kept.
ESP_WEB_TOOLS = {
    "version": "10.4.0",
    "url": "https://registry.npmjs.org/esp-web-tools/-/esp-web-tools-10.4.0.tgz",
    "sha512": "3pwkeFFm5Fj7UQo8SJNYK5RXrtNCpq6X9QoI6bMT4GBZWgrJqjn0YvM9ihG74BtMoSFYXfmDtkehuxe50PTMPQ==",
}


class Refused(Exception):
    """A check failed: the message says what and where."""


def load_ui_manifest_module():
    """tools/ui-manifest.py (its name has a dash, so it is loaded by path): the parser Nomad's
    grammar is written in, used here so the site never serves a list Nomad would refuse."""
    spec = importlib.util.spec_from_file_location("ui_manifest", os.path.join(TOOLS, "ui-manifest.py"))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


uim = load_ui_manifest_module()


# ---------------------------------------------------------------- signatures, with openssl

def pem_from_der(der):
    b64 = base64.b64encode(der).decode()
    return ("-----BEGIN PUBLIC KEY-----\n" + "\n".join(b64[i:i + 64] for i in range(0, len(b64), 64))
            + "\n-----END PUBLIC KEY-----\n").encode()


def openssl_verify(der, data, sig):
    """True when sig (DER ECDSA) is a valid ECDSA-P256-SHA256 signature of data under the SPKI
    der. openssl does the maths, so this file needs no Python packages."""
    if not der or not sig:
        return False
    with tempfile.TemporaryDirectory(prefix="nomad-verify-") as t:
        paths = {}
        for name, blob in (("key.pem", pem_from_der(der)), ("data", data), ("sig", sig)):
            paths[name] = os.path.join(t, name)
            with open(paths[name], "wb") as f:
                f.write(blob)
        r = subprocess.run(["openssl", "dgst", "-sha256", "-verify", paths["key.pem"],
                            "-signature", paths["sig"], paths["data"]],
                           capture_output=True, stdin=subprocess.DEVNULL)
    return r.returncode == 0 and r.stdout.strip() == b"Verified OK"


# nomadfw.py's trailer reader (parse_trailer, the firmware's checks in the firmware's order)
# calls nomadfw.verify_sig, which needs the `cryptography` package. Here it calls openssl
# instead, so there is one copy of the trailer rules and this file runs on the standard library.
nomadfw.verify_sig = openssl_verify


def signer_of(keys, data, sig):
    """(name, der) of the first trusted key that verifies sig over data, or None."""
    for name, der in keys:
        if openssl_verify(der, data, sig):
            return name, der
    return None


# ---------------------------------------------------------------- small helpers

def asset(key, v, board=None):
    name = ASSETS[key]
    if "{board}" in name:
        if board not in BOARDS:
            raise Refused("asset %s needs a board (%s)" % (key, ", ".join(BOARDS)))
        return name.format(v=v, board=board)
    return name.format(v=v)


def asset_names(v, needs):
    out = []
    for key in needs:
        if "{board}" in ASSETS[key]:
            out += [asset(key, v, b) for b in BOARDS]
        else:
            out.append(asset(key, v))
    return out


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def plain_file(path, what):
    """path is a regular file (not a link, not a folder)."""
    try:
        st = os.lstat(path)
    except FileNotFoundError:
        raise Refused("%s: missing (%s)" % (what, os.path.basename(path)))
    if not stat.S_ISREG(st.st_mode):
        raise Refused("%s: %s is not a plain file" % (what, os.path.basename(path)))
    return st.st_size


def write_file(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(data)
    return len(data)


def keys_from(paths):
    keys = []
    for p in paths:
        keys += nomadfw.header_keys(nomadfw.slurp(p, text=True), p)
    return keys


# ---------------------------------------------------------------- channels.json

def parse_channels(data, where="channels.json"):
    """{channel: {"tag": "v5.0.1" or None, "usbOnly": bool}} from release/channels.json's text.
    Unknown keys are refused, so a typo can't silently leave a channel where it was."""
    try:
        doc = json.loads(data)
    except ValueError as e:
        raise Refused("%s is not JSON: %s" % (where, e))
    if not isinstance(doc, dict) or doc.get("format") != 1:
        raise Refused('%s: expected an object with "format": 1' % where)
    out = {}
    for key, val in doc.items():
        if key == "format":
            continue
        if key not in CHANNELS:
            raise Refused("%s: unknown channel %r (channels: %s)" % (where, key, ", ".join(CHANNELS)))
        if not isinstance(val, dict) or not set(val) <= {"tag", "usbOnly"} or "tag" not in val:
            raise Refused('%s: %s must be {"tag": "v1.2.3" or null, optional "usbOnly": true/false}' % (where, key))
        tag = val["tag"]
        if tag is not None and (not isinstance(tag, str) or not TAG_RE.match(tag)):
            raise Refused("%s: %s's tag %r is not v<numbers> (decision D10) or null" % (where, key, tag))
        usb = val.get("usbOnly", False)
        if not isinstance(usb, bool):
            raise Refused("%s: %s's usbOnly must be true or false" % (where, key))
        out[key] = {"tag": tag, "usbOnly": usb}
    for ch in REQUIRED_CHANNELS:
        if ch not in out:
            raise Refused("%s: no %s channel (use {\"tag\": null} for an empty one)" % (where, ch))
    return out


def render_channels(chans):
    """channels.json text, always in one order and layout, so a change is a one-line diff."""
    doc = {"format": 1}
    for ch in CHANNELS:
        if ch in chans:
            entry = {"tag": chans[ch]["tag"]}
            if chans[ch].get("usbOnly"):
                entry["usbOnly"] = True
            doc[ch] = entry
    return json.dumps(doc, indent=2) + "\n"


# ---------------------------------------------------------------- one release

def read_sums(path):
    sums = {}
    for n, line in enumerate(nomadfw.slurp(path, text=True).splitlines(), 1):
        if not line.strip():
            continue
        m = re.match(r"^([0-9a-f]{64}) [ *]([^/\\]+)$", line)
        if not m:
            raise Refused("SHA256SUMS line %d is not '<sha256>  <name>'" % n)
        if m.group(2) in sums:
            raise Refused("SHA256SUMS lists %s twice" % m.group(2))
        sums[m.group(2)] = m.group(1)
    return sums


def check_zip_name(name):
    """A zip entry name that can only land inside the version's folder: relative, '/'-separated,
    no '..', '.', empty or drive-letter parts, printable ASCII."""
    if not name or name.startswith("/") or "\\" in name or ":" in name:
        return False
    if any(not 0x20 < ord(ch) < 0x7f and ch != " " for ch in name):
        return False
    parts = name.rstrip("/").split("/")
    return all(p not in ("", ".", "..") for p in parts)


def check_ui(manifest_data, zip_path, v, keys, signed=True):
    """The interface list and its zip. Returns (fields, files, signer name or None, zip entries)."""
    try:
        fields, files, removes, signed_len, sig = uim.parse(manifest_data)
    except nomadfw.ToolError as e:
        raise Refused("the interface list doesn't parse the way Travel reads it: %s" % e)
    who = None
    if signed:
        if sig is None:
            raise Refused("the interface list is not signed")
        who = signer_of(keys, manifest_data[:signed_len], sig)
        if who is None:
            raise Refused("the interface list's signature doesn't verify under any key in NomadReleaseKeys.h")
    elif sig is not None:
        raise Refused("the unsigned interface list already has a sig line")
    if fields["version"] != v:
        raise Refused("the interface list says version %s, the tag says %s" % (fields["version"], v))
    if fields["base"] != "../ui/%s/" % v:
        raise Refused('the interface list\'s base is %r; it must be "../ui/%s/" (decision D3)' % (fields["base"], v))
    try:
        z = zipfile.ZipFile(zip_path)
    except (zipfile.BadZipFile, OSError) as e:
        raise Refused("%s: not a zip (%s)" % (os.path.basename(zip_path), e))
    with z:
        infos = z.infolist()
        seen = set()
        entries = {}
        for info in infos:
            if not check_zip_name(info.filename):
                raise Refused("the interface zip holds a path that could escape: %r" % info.filename)
            if info.filename in seen:
                raise Refused("the interface zip holds %s twice" % info.filename)
            seen.add(info.filename)
            mode = (info.external_attr >> 16) & 0o170000
            if mode == stat.S_IFLNK:
                raise Refused("the interface zip holds a link: %s" % info.filename)
            if info.is_dir():
                continue
            if mode not in (0, stat.S_IFREG):
                raise Refused("the interface zip holds something other than a file: %s" % info.filename)
            entries["/" + info.filename] = info
        listed = {p for _, _, p in files}
        extra = sorted(set(entries) - listed)
        if extra:
            raise Refused("the interface zip holds %d file(s) the list doesn't name, e.g. %s" % (len(extra), extra[0]))
        for size, sha, p in files:
            info = entries.get(p)
            if info is None:
                raise Refused("the interface zip has no %s, which the list names" % p)
            if info.file_size != size:
                raise Refused("%s is %d bytes in the zip; the list says %d" % (p, info.file_size, size))
            h = hashlib.sha256()
            with z.open(info) as f:
                for block in iter(lambda: f.read(1 << 20), b""):
                    h.update(block)
            if h.hexdigest() != sha:
                raise Refused("%s in the zip doesn't match the SHA-256 the list gives" % p)
    return fields, files, (who[0] if who else None), entries


def check_release(d, tag, keys, draft=False):
    """Every check on one downloaded release folder. Returns what the layout needs."""
    if not TAG_RE.match(tag):
        raise Refused("%s is not v<numbers>" % tag)
    v = tag[1:]
    rel = {"tag": tag, "v": v, "dir": d}
    meta_path = os.path.join(d, "release.json")
    try:
        meta = json.loads(nomadfw.slurp(meta_path, text=True))
    except (OSError, ValueError):
        raise Refused("%s: no readable release.json (from fetch)" % tag)
    if meta.get("tagName") != tag:
        raise Refused("%s: release.json is for %r" % (tag, meta.get("tagName")))
    if meta.get("isDraft") is not False and not (draft and meta.get("isDraft") is True):
        raise Refused("%s is a draft: publish it (tools/release/publish.sh) before a channel points at it" % tag)
    rel["url"] = meta.get("url") or "%s/releases/tag/%s" % (REPO_URL, tag)
    rel["published"] = meta.get("publishedAt")
    rel["prerelease"] = bool(meta.get("isPrerelease"))
    needs = DRAFT_NEEDS if draft and meta.get("isDraft") else SITE_NEEDS
    # a draft being checked by publish.sh after signing holds the signed files too
    if draft and os.path.exists(os.path.join(d, asset("ui_manifest", v))):
        needs = SITE_NEEDS
    sums_path = os.path.join(d, ASSETS["sums"])
    plain_file(sums_path, tag)
    sums = read_sums(sums_path)
    for name in asset_names(v, needs):
        if name == ASSETS["sums"]:
            continue
        plain_file(os.path.join(d, name), tag)
        if name not in sums:
            raise Refused("%s: SHA256SUMS doesn't list %s" % (tag, name))
        if sha256_file(os.path.join(d, name)) != sums[name]:
            raise Refused("%s: %s doesn't match SHA256SUMS" % (tag, name))
    try:
        info = json.loads(nomadfw.slurp(os.path.join(d, ASSETS["build_info"]), text=True))
    except ValueError:
        raise Refused("%s: build-info.json is not JSON" % tag)
    commit = info.get("commit") if isinstance(info, dict) else None   # shown on the landing page
    rel["commit"] = commit if isinstance(commit, str) and re.match(r"^[0-9a-f]{40}$", commit) else None
    rel["boards"] = {}
    signed = "nomadfw" in needs
    for board in BOARDS:
        b = {}
        for key, _, _, room in FLASH_PARTS:
            p = os.path.join(d, asset(key, v, board) if "{board}" in ASSETS[key] else asset(key, v))
            size = plain_file(p, tag)
            if not 0 < size <= room:
                raise Refused("%s: %s is %d bytes; it must fit in 0x%x" % (tag, os.path.basename(p), size, room))
            b[key] = p
        fw = os.path.join(d, asset("nomadfw" if signed else "nomadfw_unsigned", v, board))
        data = nomadfw.slurp(fw)
        if len(data) < nomadfw.TRAILER:
            raise Refused("%s: %s is shorter than a trailer" % (tag, os.path.basename(fw)))
        image, t = data[:-nomadfw.TRAILER], data[-nomadfw.TRAILER:]
        code, fmeta, who = nomadfw.parse_trailer(t, len(data), hashlib.sha256(image).digest(),
                                                 keys if signed else [("unsigned", b"x")])
        if signed and code != "ok":
            raise Refused("%s: %s fails Travel's check: %s%s" % (
                tag, os.path.basename(fw), code,
                " (not signed)" if code == "sig_len" else
                " (no key in NomadReleaseKeys.h signed it)" if code == "bad_sig" else
                " (NomadReleaseKeys.h has no keys)" if code == "no_key" else ""))
        if not signed:
            if code != "sig_len":
                raise Refused("%s: %s is not an unsigned .nomadfw (%s)" % (tag, os.path.basename(fw), code))
            ml = int.from_bytes(t[44:46], "little")
            fmeta = nomadfw.parse_meta(t[46:46 + ml]) or {}
        if fmeta.get("board") != board:
            raise Refused("%s: %s is for board %r" % (tag, os.path.basename(fw), fmeta.get("board")))
        if fmeta.get("version") != v:
            raise Refused("%s: %s says version %r; the tag says %s" % (tag, os.path.basename(fw), fmeta.get("version"), v))
        ii = nomadfw.image_info(image)
        if not ii["magic"] or ii["chipId"] != nomadfw.CHIP_ESP32S3 or not ii["digestOk"]:
            raise Refused("%s: %s doesn't wrap a whole ESP32-S3 app image" % (tag, os.path.basename(fw)))
        st = ii["stamps"]
        if len(st) > 1 or (st and (st[0]["board"] != board or st[0]["version"] != v)):
            raise Refused("%s: %s's build stamp disagrees with its name" % (tag, os.path.basename(fw)))
        if nomadfw.slurp(b["app"]) != image:
            raise Refused("%s: %s and %s are not the same image" % (tag, os.path.basename(fw), os.path.basename(b["app"])))
        b.update(nomadfw=fw, size=len(data), sha256=hashlib.sha256(data).hexdigest(),
                 signer=keys[who][0] if signed and who >= 0 else None,
                 key_id=nomadfw.key_id(keys[who][1]) if signed and who >= 0 else None)
        rel["boards"][board] = b
    man = os.path.join(d, asset("ui_manifest" if signed else "ui_manifest_unsigned", v))
    plain_file(man, tag)
    rel["ui_manifest"] = nomadfw.slurp(man)
    rel["ui_zip"] = os.path.join(d, asset("ui_zip", v))
    try:
        fields, files, who, entries = check_ui(rel["ui_manifest"], rel["ui_zip"], v, keys, signed)
    except Refused as e:
        raise Refused("%s: %s" % (tag, e))
    rel.update(ui_fields=fields, ui_files=files, ui_signer=who)
    return rel


# ---------------------------------------------------------------- the site

def firmware_json(channel, conf, rel):
    """The device's list for one channel: format 1, which NomadFirmware.h reads unchanged.
    url is relative to update/v1/, the device's base. No release (tag null) means no boards:
    the device then says this channel has nothing for it (the emergency stop)."""
    doc = {"format": 1, "channel": channel, "release": rel["tag"] if rel else None,
           "updated": rel["published"] if rel else None, "boards": {}}
    if rel:
        for board, b in rel["boards"].items():
            doc["boards"][board] = {
                "version": rel["v"], "url": "fw/%s/%s" % (rel["v"], os.path.basename(b["nomadfw"])),
                "size": b["size"], "sha256": b["sha256"], "usbOnly": conf["usbOnly"], "notes": rel["url"]}
    data = (json.dumps(doc, indent=1) + "\n").encode()
    if len(data) > MAX_FIRMWARE_JSON:
        raise Refused("%s/firmware.json would be %d bytes; Travel reads at most %d" % (channel, len(data), MAX_FIRMWARE_JSON))
    return data


def flash_manifest(rel, board):
    """ESP Web Tools' manifest for one board (plan U section 4.3). new_install_prompt_erase:
    without it ESP Web Tools erases the whole flash, settings included, before installing.
    new_install_improv_wait_time 0: Nomad doesn't speak Improv, so don't wait for it."""
    return {"name": "%s %s for %s" % (SITE_NAME, rel["v"], BOARD_LABEL[board]), "version": rel["v"],
            "new_install_prompt_erase": True, "new_install_improv_wait_time": 0,
            "builds": [{"chipFamily": "ESP32-S3", "parts": [
                {"path": "%s/%s" % (board, fname), "offset": off} for _, fname, off, _ in FLASH_PARTS]}]}


def vendor_esp_web_tools(tgz, dest):
    """Unpack the browser bundle (package/dist/web/) and the licence from the npm tarball, after
    checking the tarball against the pinned SHA-512. Returns the bytes written."""
    data = nomadfw.slurp(tgz)
    got = base64.b64encode(hashlib.sha512(data).digest()).decode()
    if got != ESP_WEB_TOOLS["sha512"]:
        raise Refused("%s is not esp-web-tools %s (its SHA-512 isn't the pinned one)" % (tgz, ESP_WEB_TOOLS["version"]))
    total = 0
    with tarfile.open(fileobj=io.BytesIO(data), mode="r:gz") as tf:
        for m in tf.getmembers():
            if m.name == "package/LICENSE":
                rel = "LICENSE"
            elif m.name.startswith("package/dist/web/"):
                rel = m.name[len("package/dist/web/"):]
            else:
                continue
            if m.isdir():
                continue
            if not m.isfile() or not check_zip_name(rel):
                raise Refused("esp-web-tools: refusing %r" % m.name)
            total += write_file(os.path.join(dest, *rel.split("/")), tf.extractfile(m).read())
    if not os.path.isfile(os.path.join(dest, "install-button.js")):
        raise Refused("esp-web-tools: no dist/web/install-button.js in the tarball")
    return total


def fill(template, values):
    text = nomadfw.slurp(os.path.join(HERE, "site", template), text=True)
    for k, v in values.items():
        text = text.replace("{{%s}}" % k, v)
    left = re.findall(r"\{\{[A-Z_]+\}\}", text)
    if left:
        raise Refused("site/%s: nothing fills %s" % (template, ", ".join(sorted(set(left)))))
    return text.encode()


def e(s):
    return html.escape(str(s), quote=True)


def index_html(chans, rels, keys):
    rows = []
    for ch, conf in chans.items():
        rel = rels.get(conf["tag"]) if conf["tag"] else None
        if not rel:
            rows.append("<tr><th>%s</th><td colspan=\"4\">Nothing published on this channel.</td></tr>" % e(ch))
            continue
        signers = sorted({"%s (%s)" % (b["signer"], b["key_id"]) for b in rel["boards"].values()})
        rows.append("<tr><th>%s</th><td><a href=\"%s\">%s</a>%s</td><td>%s%s</td><td>build %s</td><td>%s</td></tr>" % (
            e(ch), e(rel["url"]), e(rel["tag"]), " (pre-release)" if rel["prerelease"] else "",
            e(rel["v"]), " (USB only)" if conf["usbOnly"] else "", e(rel["ui_fields"]["build"]),
            e(", ".join(signers))))
    key_rows = ["<li><b>%s</b>: id <code>%s</code><br><small>SHA-256 <code>%s</code></small></li>" % (
        e(n), e(nomadfw.key_id(der)), e(hashlib.sha256(der).hexdigest())) for n, der in keys]
    commits = ["<li>%s: <a href=\"%s/commit/%s\"><code>%s</code></a></li>" % (
        e(t), e(REPO_URL), e(r["commit"]), e(r["commit"][:12])) for t, r in sorted(rels.items()) if r.get("commit")]
    return fill("index.html", {
        "NAME": e(SITE_NAME), "REPO": e(REPO_URL), "CHANNELS": "\n".join(rows),
        "KEYS": "\n".join(key_rows) or "<li>No release keys yet: nothing can be signed.</li>",
        "COMMITS": "\n".join(commits) or "<li>None yet.</li>"})


def flash_html(chans, rels):
    blocks = []
    for ch, conf in chans.items():
        rel = rels.get(conf["tag"]) if conf["tag"] else None
        if not rel or ch == "bench-test":
            continue
        buttons, cmds = [], []
        for board in BOARDS:
            buttons.append(
                "<esp-web-install-button manifest=\"%s/%s.json\">"
                "<button slot=\"activate\">Install %s for %s</button>"
                "<span slot=\"unsupported\">This browser can't flash over USB. Use Chrome or Edge on a computer, "
                "or Chrome on Android.</span>"
                "<span slot=\"not-allowed\">Flashing needs a secure page (https).</span>"
                "</esp-web-install-button>" % (e(rel["v"]), e(board), e(rel["v"]), e(BOARD_LABEL[board])))
            files = " ".join("0x%x <a href=\"%s/%s/%s\">%s</a>" % (off, e(rel["v"]), e(board), e(fname), e(fname))
                             for _, fname, off, _ in FLASH_PARTS)
            cmds.append("<p>%s:</p><pre>esptool --chip esp32s3 --baud 921600 write-flash -z --flash-mode dio "
                        "--flash-freq 80m --flash-size 16MB %s</pre>" % (e(BOARD_LABEL[board]), files))
        blocks.append("<section><h2>%s: Travel %s</h2><p>%s</p><details><summary>Or with esptool</summary>%s</details>"
                      "</section>" % (e(ch.capitalize()), e(rel["v"]), "\n".join(buttons), "\n".join(cmds)))
    return fill("flash.html", {
        "NAME": e(SITE_NAME), "REPO": e(REPO_URL),
        "BUILDS": "\n".join(blocks) or "<p>Nothing is published yet.</p>"})


def build_site(chans, rels, keys, out, ewt_tgz, max_bytes):
    total = 0
    upd = os.path.join(out, "update", "v1")
    for ch, conf in chans.items():
        rel = rels.get(conf["tag"]) if conf["tag"] else None
        total += write_file(os.path.join(upd, ch, "firmware.json"), firmware_json(ch, conf, rel))
        if not rel:
            continue
        if ch in rel["ui_fields"]["channels"]:
            # the same signed bytes on every channel it names (D2): promotion needs no re-signing
            total += write_file(os.path.join(upd, ch, "ui-manifest.txt"), rel["ui_manifest"])
        elif ch in REQUIRED_CHANNELS:
            raise Refused("%s's interface list is signed for %s, not %s; Travel on %s would refuse it "
                          "(re-sign it with that channel to promote it, decision D2)" % (
                              rel["tag"], " ".join(rel["ui_fields"]["channels"]), ch, ch))
    for tag, rel in sorted(rels.items()):
        v = rel["v"]
        for board, b in rel["boards"].items():
            total += write_file(os.path.join(upd, "fw", v, os.path.basename(b["nomadfw"])), nomadfw.slurp(b["nomadfw"]))
            fl = os.path.join(out, "flash", v)
            total += write_file(os.path.join(fl, board + ".json"),
                                (json.dumps(flash_manifest(rel, board), indent=1) + "\n").encode())
            for key, fname, _, _ in FLASH_PARTS:
                total += write_file(os.path.join(fl, board, fname), nomadfw.slurp(b[key]))
        ui = os.path.join(upd, "ui", v)
        with zipfile.ZipFile(rel["ui_zip"]) as z:
            for size, sha, p in rel["ui_files"]:
                data = z.read(p[1:])
                if len(data) != size or hashlib.sha256(data).hexdigest() != sha:
                    raise Refused("%s: %s changed while the site was built" % (tag, p))
                total += write_file(os.path.join(ui, *p[1:].split("/")), data)
        if total > max_bytes:
            break                                      # said below, once
    if total <= max_bytes:
        total += vendor_esp_web_tools(ewt_tgz, os.path.join(out, "flash", "esp-web-tools"))
        total += write_file(os.path.join(out, "index.html"), index_html(chans, rels, keys))
        total += write_file(os.path.join(out, "flash", "index.html"), flash_html(chans, rels))
    if total > max_bytes:
        raise Refused("the site is over the size cap: more than %d bytes (Pages allows 1 GB). Point "
                      "fewer channels at different releases, or move firmware to release assets "
                      "(plan U section 4.1)" % max_bytes)
    return total


# ---------------------------------------------------------------- gh

def gh(args, capture=True):
    try:
        r = subprocess.run(["gh"] + args, capture_output=capture, text=True, stdin=subprocess.DEVNULL)
    except OSError as e:
        raise Refused("gh didn't run (%s); install the GitHub CLI" % e.strerror)
    if r.returncode != 0:
        raise Refused("gh %s failed: %s" % (" ".join(args[:3]), (r.stderr or "").strip()[:300]))
    return r.stdout


def fetch_release(tag, into, draft):
    if not TAG_RE.match(tag):
        raise Refused("%s is not v<numbers>" % tag)
    d = os.path.join(into, tag)
    os.makedirs(d, exist_ok=True)
    meta = json.loads(gh(["release", "view", tag, "--json", "tagName,isDraft,isPrerelease,publishedAt,createdAt,url"]))
    if meta.get("isDraft") and not draft:
        raise Refused("%s is a draft: publish it before a channel points at it" % tag)
    if draft and not meta.get("isDraft"):
        raise Refused("%s is already published" % tag)
    write_file(os.path.join(d, "release.json"), (json.dumps(meta, indent=1, sort_keys=True) + "\n").encode())
    names = asset_names(tag[1:], DRAFT_NEEDS if draft else SITE_NEEDS)
    args = ["release", "download", tag, "--dir", d, "--clobber"]
    for n in names:
        args += ["--pattern", n]
    gh(args)
    missing = [n for n in names if not os.path.isfile(os.path.join(d, n))]
    if missing:
        raise Refused("%s has no %s" % (tag, ", ".join(missing)))
    print("%s: %d files" % (tag, len(names)))
    return d


# ---------------------------------------------------------------- commands

def cmd_fetch(a):
    tags = set(a.tag or [])
    if a.channels:
        tags |= {c["tag"] for c in parse_channels(nomadfw.slurp(a.channels, text=True), a.channels).values() if c["tag"]}
    for tag in sorted(tags):
        fetch_release(tag, a.into, a.draft)
    if not tags:
        print("no channel names a release")
    return 0


def cmd_build(a):
    chans = parse_channels(nomadfw.slurp(a.channels, text=True), a.channels)
    keys = keys_from(a.trust or [DEFAULT_TRUST])
    tags = sorted({c["tag"] for c in chans.values() if c["tag"]})
    if tags and not keys:
        raise Refused("NomadReleaseKeys.h has no keys (the placeholder), so no release can be checked")
    rels = {t: check_release(os.path.join(a.releases, t), t, keys) for t in tags}
    out = os.path.abspath(a.out)
    if os.path.exists(out) and os.listdir(out):
        raise Refused("%s isn't empty: the site is built from nothing, so nothing stale can slip in" % out)
    partial = out + ".partial"
    shutil.rmtree(partial, ignore_errors=True)
    try:
        total = build_site(chans, rels, keys, partial, a.esp_web_tools, a.max_bytes)
    except BaseException:
        shutil.rmtree(partial, ignore_errors=True)
        raise
    if os.path.exists(out):
        os.rmdir(out)
    os.replace(partial, out)
    for ch, conf in chans.items():
        print("%-13s %s" % (ch, conf["tag"] or "(nothing)"))
    print("site: %s, %.1f MB" % (out, total / 1e6))
    return 0


def cmd_check_release(a):
    keys = keys_from(a.trust or [DEFAULT_TRUST])
    rel = check_release(a.dir, a.tag, keys, draft=a.draft)
    for board, b in rel["boards"].items():
        print("%s %s: %d bytes, %s" % (rel["tag"], board, b["size"],
                                       "signed by %s (%s)" % (b["signer"], b["key_id"]) if b["signer"] else "unsigned"))
    f = rel["ui_fields"]
    print("%s interface: build %d, channels %s, %d files, %s" % (
        rel["tag"], f["build"], " ".join(f["channels"]), len(rel["ui_files"]),
        "signed by %s" % rel["ui_signer"] if rel["ui_signer"] else "unsigned"))
    return 0


def cmd_check_channels(a):
    chans = parse_channels(nomadfw.slurp(a.file, text=True), a.file)
    for ch, conf in chans.items():
        print("%-13s %s%s" % (ch, conf["tag"] or "(nothing)", " usbOnly" if conf["usbOnly"] else ""))
    if nomadfw.slurp(a.file, text=True) != render_channels(chans):
        print("note: %s isn't in set-channel's layout; set-channel will rewrite it" % a.file)
    return 0


def cmd_set_channel(a):
    chans = parse_channels(nomadfw.slurp(a.file, text=True), a.file)
    if a.channel not in CHANNELS:
        raise Refused("unknown channel %s" % a.channel)
    tag = None if a.tag in ("none", "null") else a.tag
    if tag is not None and not TAG_RE.match(tag):
        raise Refused("%s is not v<numbers> (or none)" % a.tag)
    old = chans.get(a.channel, {}).get("tag")
    chans[a.channel] = {"tag": tag, "usbOnly": a.usb_only if a.usb_only is not None
                        else chans.get(a.channel, {}).get("usbOnly", False)}
    nomadfw.write_atomic(a.file, render_channels(chans).encode())
    print("%s: %s -> %s" % (a.channel, old or "(nothing)", tag or "(nothing)"))
    return 0


def cmd_previous_ui(a):
    """The interface list of the most recently published release (published before --before,
    when given), downloaded into --into; prints its path, or nothing when there is none. The
    next list removes the files that one had and the new one doesn't, and its build number
    must be higher (tools/ui-manifest.py --previous)."""
    rows = json.loads(gh(["release", "list", "--exclude-drafts", "--limit", "100",
                          "--json", "tagName,publishedAt,isDraft"]))
    rows = [r for r in rows if not r.get("isDraft") and r.get("publishedAt") and TAG_RE.match(r.get("tagName", ""))
            and (not a.before or r["publishedAt"] < a.before)]
    if not rows:
        return 0
    tag = max(rows, key=lambda r: r["publishedAt"])["tagName"]
    name = asset("ui_manifest", tag[1:])
    assets = json.loads(gh(["release", "view", tag, "--json", "assets"])).get("assets", [])
    if name not in {x.get("name") for x in assets}:
        print("note: %s has no %s" % (tag, name), file=sys.stderr)
        return 0
    os.makedirs(a.into, exist_ok=True)
    gh(["release", "download", tag, "--dir", a.into, "--clobber", "--pattern", name])
    print(os.path.join(a.into, name))
    return 0


def cmd_asset(a):
    if a.key not in ASSETS:
        raise Refused("no asset %r (%s)" % (a.key, ", ".join(ASSETS)))
    print(asset(a.key, a.version, a.board))
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser(prog="assemble_site.py", description=__doc__.split("\n")[0],
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("fetch", help="download releases with gh")
    p.add_argument("--channels", help="every release release/channels.json names")
    p.add_argument("--tag", action="append", help="this release (repeatable)")
    p.add_argument("--draft", action="store_true", help="a draft and its unsigned files (publish.sh)")
    p.add_argument("--into", required=True)
    p.set_defaults(func=cmd_fetch)
    p = sub.add_parser("build", help="check the releases and lay out the site")
    p.add_argument("--channels", required=True)
    p.add_argument("--releases", required=True, help="the folder fetch filled: <tag>/...")
    p.add_argument("--esp-web-tools", required=True, help="the npm tarball (esp-web-tools-url)")
    p.add_argument("--trust", action="append", help="key header (default NomadReleaseKeys.h)")
    p.add_argument("--max-bytes", type=int, default=MAX_SITE_BYTES)
    p.add_argument("--out", required=True)
    p.set_defaults(func=cmd_build)
    p = sub.add_parser("check-release", help="build's checks on one release folder")
    p.add_argument("--dir", required=True)
    p.add_argument("--tag", required=True)
    p.add_argument("--draft", action="store_true", help="it may still be a draft")
    p.add_argument("--trust", action="append")
    p.set_defaults(func=cmd_check_release)
    p = sub.add_parser("check-channels", help="check release/channels.json")
    p.add_argument("file")
    p.set_defaults(func=cmd_check_channels)
    p = sub.add_parser("set-channel", help="point a channel at a tag (or none)")
    p.add_argument("file")
    p.add_argument("channel")
    p.add_argument("tag")
    g = p.add_mutually_exclusive_group()
    g.add_argument("--usb-only", dest="usb_only", action="store_true", default=None)
    g.add_argument("--not-usb-only", dest="usb_only", action="store_false")
    p.set_defaults(func=cmd_set_channel)
    p = sub.add_parser("previous-ui", help="download the latest published interface list")
    p.add_argument("--into", required=True)
    p.add_argument("--before", help="only releases published before this time (ISO 8601, UTC)")
    p.set_defaults(func=cmd_previous_ui)
    p = sub.add_parser("asset", help="a release asset's name")
    p.add_argument("key")
    p.add_argument("--version", required=True)
    p.add_argument("--board")
    p.set_defaults(func=cmd_asset)
    p = sub.add_parser("esp-web-tools-url", help="the pinned esp-web-tools tarball")
    p.set_defaults(func=lambda a: print(ESP_WEB_TOOLS["url"]) or 0)
    a = ap.parse_args(argv)
    try:
        return a.func(a)
    except Refused as err:
        print("assemble_site %s: %s" % (a.cmd, err), file=sys.stderr)
        return 2
    except nomadfw.ToolError as err:
        print("assemble_site %s: %s" % (a.cmd, err), file=sys.stderr)
        return 2
    except FileNotFoundError as err:
        print("assemble_site %s: no such file: %s" % (a.cmd, err.filename), file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
