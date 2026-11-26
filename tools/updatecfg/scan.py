#!/usr/bin/env python3
"""scan.py - the source checks behind tools/updatecfg/check.sh (plan U §7). Standard library only.

    python3 -I tools/updatecfg/scan.py refs FIRMWARE_DIR
    python3 -I tools/updatecfg/scan.py keys RELEASE_KEYS_H UPSTREAM_KEY_H [--release] [--der-out DIR]

refs   reads every .h/.c/.cpp/.ino under FIRMWARE_DIR as a compiler would, with comments
       blanked out, and refuses:
         - a "jcorptech" or "nomadflash" in live code (a string, a name, anything but a comment).
           Two places are allowed: upstream's own key file, NomadFirmwareKey.h, which is kept
           untouched and never included; and upstream's dead #ifndef NOMAD_UPDATE_BASE default in
           NomadUpdate.h, as long as NomadUpdateConfig.h is included above it (decision D4)
         - an #include of NomadFirmwareKey.h anywhere: upstream's key is not trusted (U O6)
         - NomadUpdate.h or NomadFirmware.h not including NomadUpdateConfig.h
keys   reads the release key header the way tools/nomadfw.py does and refuses duplicate keys,
       upstream's key, or a count that disagrees with the list. --release also needs at least two
       keys (a primary and an offline backup). --der-out writes each key's DER there, so
       check.sh can have openssl confirm it is a P-256 public key.

Prints what it found; exits 0 when every check passes, 1 when one fails.
"""
import hashlib
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))          # python3 -I leaves tools/ out of the path
import nomadfw  # noqa: E402  (the one reader of key headers)

UPSTREAM_HOST = re.compile(r"jcorptech|nomadflash", re.I)
SOURCE_EXT = (".h", ".c", ".cpp", ".ino")
# the first 8 bytes of SHA-256 over upstream's DER key, as the plan records it (U §2 row 5)
UPSTREAM_KEY_ID = "9e956fde71ccad28"


# ---------------------------------------------------------------- comments out, code left

def code_lines(text):
    """The file's lines with every comment replaced by spaces, so line numbers stay true.
    Strings and character constants are kept as they are (a URL's "//" is not a comment), and
    raw strings (R"tag( ... )tag", as NomadSetupPage.h uses) are read to their real end."""
    i, n = 0, len(text)
    buf = []
    state = "code"
    raw_end = None
    while i < n:
        c = text[i]
        nxt = text[i + 1] if i + 1 < n else ""
        if state == "code":
            if c == "/" and nxt == "/":
                state = "line"
                buf.append("  ")
                i += 2
                continue
            if c == "/" and nxt == "*":
                state = "block"
                buf.append("  ")
                i += 2
                continue
            if c == '"':
                # R"tag( ... )tag", optionally after u8, u, U or L
                m = re.search(r"(?:^|[^A-Za-z0-9_])(?:u8|u|U|L)?R$", text[max(0, i - 4):i])
                if m:
                    open_paren = text.find("(", i)
                    tag = text[i + 1:open_paren] if open_paren > 0 else None
                    if tag is not None and re.fullmatch(r"[^\s()\\]{0,16}", tag):
                        state = "raw"
                        raw_end = ")" + tag + '"'
                        buf.append(text[i:open_paren + 1])
                        i = open_paren + 1
                        continue
                state = "string"
            elif c == "'":
                # a C++14 digit separator (1'000) is not a character constant
                prev = text[i - 1] if i else ""
                if not (prev.isalnum() and nxt.isalnum() and re.match(r"[0-9A-Fa-fxX']", prev)):
                    state = "char"
            buf.append(c)
            i += 1
            continue
        if state == "line":
            if c == "\n":
                state = "code"
                buf.append(c)
            else:
                buf.append(" ")
            i += 1
            continue
        if state == "block":
            if c == "*" and nxt == "/":
                state = "code"
                buf.append("  ")
                i += 2
                continue
            buf.append("\n" if c == "\n" else " ")
            i += 1
            continue
        if state == "raw":
            if text.startswith(raw_end, i):
                buf.append(raw_end)
                i += len(raw_end)
                state = "code"
                continue
            buf.append(c)
            i += 1
            continue
        # inside "..." or '...'
        quote = '"' if state == "string" else "'"
        if c == "\\" and i + 1 < n:
            buf.append(text[i:i + 2])
            i += 2
            continue
        if c == quote or c == "\n":                  # a newline ends a broken literal too
            state = "code"
        buf.append(c)
        i += 1
    return "".join(buf).split("\n")


def sources(root):
    for dirpath, dirnames, names in os.walk(root):
        dirnames.sort()
        for name in sorted(names):
            if name.endswith(SOURCE_EXT):
                yield os.path.join(dirpath, name)


def include_lines(lines, header):
    pat = re.compile(r'^\s*#\s*include\s*[<"]%s[>"]' % re.escape(header))
    return [k for k, ln in enumerate(lines, 1) if pat.search(ln)]


def dead_default_block(lines):
    """(first, last) line numbers of upstream's '#ifndef NOMAD_UPDATE_BASE ... #endif' in
    NomadUpdate.h, or None."""
    for k, ln in enumerate(lines, 1):
        if re.match(r"^\s*#\s*ifndef\s+NOMAD_UPDATE_BASE\b", ln):
            for j in range(k, len(lines)):
                if re.match(r"^\s*#\s*endif\b", lines[j]):
                    return k, j + 1
            return None
    return None


def cmd_refs(root):
    bad = []
    seen_update = seen_firmware = False
    for path in sources(root):
        rel = os.path.relpath(path, root)
        name = os.path.basename(path)
        with open(path, encoding="utf-8", errors="replace") as f:
            lines = code_lines(f.read())
        for k in include_lines(lines, "NomadFirmwareKey.h"):
            bad.append("%s:%d: includes NomadFirmwareKey.h (upstream's key; this fork trusts only "
                       "NomadReleaseKeys.h)" % (rel, k))
        allowed = range(0)
        if name == "NomadUpdate.h":
            seen_update = True
            inc = include_lines(lines, "NomadUpdateConfig.h")
            block = dead_default_block(lines)
            if not inc:
                bad.append("%s: doesn't include NomadUpdateConfig.h" % rel)
            elif block and inc[0] > block[0]:
                bad.append("%s:%d: NomadUpdateConfig.h is included after upstream's #ifndef "
                           "NOMAD_UPDATE_BASE at line %d, so upstream's site would win" % (rel, inc[0], block[0]))
            elif block:
                allowed = range(block[0], block[1] + 1)    # dead: the config defined it first
        if name == "NomadFirmware.h":
            seen_firmware = True
            if not include_lines(lines, "NomadUpdateConfig.h"):
                bad.append("%s: doesn't include NomadUpdateConfig.h" % rel)
        if name == "NomadFirmwareKey.h":
            continue                                       # upstream's key file, left untouched
        for k, ln in enumerate(lines, 1):
            if UPSTREAM_HOST.search(ln) and k not in allowed:
                bad.append("%s:%d: names upstream's server in live code: %s" % (rel, k, ln.strip()[:100]))
    if not seen_update or not seen_firmware:
        bad.append("NomadUpdate.h or NomadFirmware.h is missing from %s" % root)
    for b in bad:
        print(b)
    return 1 if bad else 0


def cmd_keys(header, upstream, release, der_out):
    bad = []
    up = nomadfw.header_keys(nomadfw.slurp(upstream, text=True), upstream)
    up_ids = {nomadfw.key_id(der) for _, der in up}
    if UPSTREAM_KEY_ID not in up_ids:
        bad.append("%s no longer holds upstream's key %s…; this check compares against it" % (upstream, UPSTREAM_KEY_ID))
    text = nomadfw.slurp(header, text=True)
    for sym in (r"NomadPubKey\s+NOMAD_FW_KEYS\s*\[", r"#\s*define\s+NOMAD_FW_KEY_COUNT\s+\d+"):
        if not re.search(sym, text):
            bad.append("%s has no %s" % (header, sym.replace("\\s+", " ").replace("\\s*", "").replace("\\", "")))
    try:
        keys = nomadfw.header_keys(text, header)
    except nomadfw.ToolError as e:
        bad.append(str(e))
        keys = []
    # the count the firmware loops to, against the entries actually listed (header_keys reads
    # only the first COUNT, so a list longer than its count would go unnoticed there)
    declared = re.search(r"#\s*define\s+NOMAD_FW_KEY_COUNT\s+(\d+)", text)
    listed = len(re.findall(r"\{\s*\"[^\"]*\"\s*,\s*\w+\s*,\s*sizeof\s*\(", text))
    if declared and int(declared.group(1)) != listed:
        bad.append("%s: NOMAD_FW_KEY_COUNT is %s but %d keys are listed" % (header, declared.group(1), listed))
    if not keys and not bad:
        print("note: no keys yet (the placeholder): every over-the-air update is refused until the owner makes keys")
        if release:
            bad.append("a release needs real keys: tools/nomadfw.py keygen (twice), then "
                       "tools/nomadfw.py header --format fw-release (docs/building-and-verifying.md)")
    ders = [d for _, d in keys]
    if len(set(ders)) != len(ders) or len({n for n, _ in keys}) != len(keys):
        bad.append("%s lists the same key or name twice" % header)
    for name, der in keys:
        kid = nomadfw.key_id(der)
        print("key: %s id %s sha256 %s" % (name, kid, hashlib.sha256(der).hexdigest()))
        if kid in up_ids:
            bad.append("%s: key %r is upstream's key; this fork must not trust it (U O6)" % (header, name))
    if release and 0 < len(keys) < 2:
        bad.append("a release needs at least two keys, a primary and an offline backup (U §4.7)")
    if der_out:
        os.makedirs(der_out, exist_ok=True)
        for k, (name, der) in enumerate(keys):
            with open(os.path.join(der_out, "key%d.der" % k), "wb") as f:
                f.write(der)
    for b in bad:
        print(b)
    return 1 if bad else 0


def main(argv):
    if len(argv) >= 2 and argv[0] == "refs":
        return cmd_refs(argv[1])
    if len(argv) >= 3 and argv[0] == "keys":
        rest = argv[3:]
        der_out = None
        if "--der-out" in rest:
            der_out = rest[rest.index("--der-out") + 1]
        return cmd_keys(argv[1], argv[2], "--release" in rest, der_out)
    print(__doc__.split("\n\n")[1], file=sys.stderr)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
