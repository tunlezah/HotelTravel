#!/usr/bin/env python3
"""check_pages.py - static checks on the card template's document readers (plan 6.3 §7).

    python3 -I tools/pagetest/check_pages.py [SD_Card_Template]

Every place the interface opens a PDF or an EPUB must carry the fixes, so a new viewer can't
quietly miss them:
- every pdf.js getDocument(...) call passes isEvalSupported: false (CVE-2024-4367)
- no pdf.js error text goes into innerHTML (pdf.html)
- every ePub(...) is followed, before it renders, by NomadEpubGuard.protect on the same book
- epub.html loads assets/nomad-epub-guard.js after epub.min.js
- the reader pages' own CSP (plan 6.3 §4.3), on each page listed in CSP_PAGES: the policy
  meta comes right after <meta charset>, every inline script's sha256 is in it, there is no
  'unsafe-eval' and no on...= attribute, and the reader script it loads carries the fixes
- games.html's CSP, which keeps EmulatorJS from fetching cores off cdn.emulatorjs.org: the
  same placement and hashes, connect-src only 'self' and blob:, and no host or scheme other
  than blob: and data: anywhere in it (it does allow eval, which EmulatorJS needs)
"""
import base64
import hashlib
import os
import re
import sys

root = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "SD_Card_Template")
fails = []
passes = 0


def check(ok, what):
    global passes
    if ok:
        passes += 1
    else:
        fails.append(what)


def files():
    for dirpath, dirnames, names in os.walk(root):
        dirnames[:] = [d for d in dirnames if d not in ("EmulatorJS",)]
        for n in names:
            if n.endswith((".html", ".js")) and not n.endswith(".min.js") and "pdf.worker" not in n:
                yield os.path.join(dirpath, n)


def call_args(src, start):
    """The text between the parenthesis at src[start] and its match."""
    depth = 0
    for i in range(start, len(src)):
        if src[i] == "(":
            depth += 1
        elif src[i] == ")":
            depth -= 1
            if depth == 0:
                return src[start + 1:i]
    return src[start + 1:]


for path in files():
    rel = os.path.relpath(path, root)
    with open(path, encoding="utf-8", errors="replace") as f:
        src = f.read()
    for m in re.finditer(r"\bgetDocument\s*\(", src):
        args = call_args(src, m.end() - 1)
        line = src.count("\n", 0, m.start()) + 1
        check(re.search(r"isEvalSupported\s*:\s*false", args) is not None,
              "%s:%d: pdf.js getDocument without isEvalSupported: false" % (rel, line))
    for m in re.finditer(r"(\w+)\s*=\s*ePub\s*\(", src):
        book = m.group(1)
        after = src[m.end():]
        guard = re.search(r"NomadEpubGuard\.protect\(\s*%s\s*\)" % re.escape(book), after)
        render = re.search(r"\b%s\.renderTo\(|createEpubRendition\(\s*%s\b|\.display\(" % (re.escape(book), re.escape(book)), after)
        line = src.count("\n", 0, m.start()) + 1
        check(guard is not None and (render is None or guard.start() < render.start()),
              "%s:%d: ePub() for %s is not guarded by NomadEpubGuard.protect before it renders" % (rel, line, book))
    for m in re.finditer(r"innerHTML\s*[+]?=[^;\n]*failMessage", src):
        line = src.count("\n", 0, m.start()) + 1
        check(False, "%s:%d: an error message goes into innerHTML" % (rel, line))

epub = open(os.path.join(root, "epub.html"), encoding="utf-8").read()
a, b = epub.find("/assets/epub.min.js"), epub.find("/assets/nomad-epub-guard.js")
check(a >= 0 and b > a, "epub.html must load assets/nomad-epub-guard.js after epub.min.js")
guard = open(os.path.join(root, "assets", "nomad-epub-guard.js"), "rb").read()
check(all(c < 0x80 for c in guard), "assets/nomad-epub-guard.js must be plain ASCII (archive.html loads it from /assets)")
check(b"spine" in guard and b"hooks" in guard, "the guard registers on epub.js's spine content hook")

# page -> (its reader script, what that script must contain)
CSP_PAGES = {
    "pdf.html": ("assets/nomad-pdf-reader.js", [r"isEvalSupported\s*:\s*false"]),
    "epub.html": ("assets/nomad-epub-reader.js", [r"NomadEpubGuard\.protect\("]),
}
def page_policy(page):
    """The page's source and its CSP, after checking the policy's place, that every inline
    script is in it by hash, and that there's no on...= attribute (the policy blocks them)."""
    src = open(os.path.join(root, page), encoding="utf-8").read()
    head = src[src.find("<head>") + 6:]
    tags = re.findall(r"<(?!!--)[^>]+>", head[:head.find("</head>")])
    check(len(tags) >= 2 and re.match(r'<meta charset="utf-8"\s*/?>', tags[0], re.I) is not None,
          "%s: <meta charset> must come first in <head>" % page)
    csp = re.match(r'<meta http-equiv="Content-Security-Policy" content="([^"]+)"', tags[1]) if len(tags) > 1 else None
    check(csp is not None, "%s: the CSP <meta> must come right after <meta charset>" % page)
    policy = csp.group(1) if csp else ""
    for m in re.finditer(r"<script>(.*?)</script>", src, re.S):
        h = "'sha256-" + base64.b64encode(hashlib.sha256(m.group(1).encode("utf-8")).digest()).decode() + "'"
        check(h in policy, "%s: an inline script's hash %s is not in the policy" % (page, h))
    check(re.search(r"<[a-zA-Z][^>]*\son[a-z]+\s*=", src) is None, "%s: no on...= attributes (the policy blocks them)" % page)
    return src, policy


for page, (reader, musts) in CSP_PAGES.items():
    src, policy = page_policy(page)
    check("'unsafe-eval'" not in policy, "%s: the policy must not allow eval" % page)
    check(('src="/%s' % reader) in src, "%s must load %s" % (page, reader))
    rsrc = open(os.path.join(root, reader), encoding="utf-8").read()
    for want in musts:
        check(re.search(want, rsrc) is not None, "%s must contain %s" % (reader, want))
    check(re.search(r"innerHTML\s*[+]?=[^;\n]*failMessage", rsrc) is None, "%s: an error message goes into innerHTML" % reader)

# games.html: EmulatorJS fetches a core that isn't on the card from cdn.emulatorjs.org, and the
# policy is what stops it. So no source in it may name a host (or any scheme but the blob: and
# data: URLs the page makes itself), and connect-src is the card and those blob: URLs only.
_, policy = page_policy("games.html")
directives = {}
for d in policy.split(";"):
    words = d.split()
    if words:
        directives[words[0]] = words[1:]
for name, sources in directives.items():
    for s in sources:
        check(s in ("'self'", "'none'", "'unsafe-inline'", "'unsafe-eval'", "blob:", "data:") or
              re.match(r"^'sha256-[A-Za-z0-9+/]+=*'$", s) is not None,
              "games.html: %s %s names somewhere other than the card" % (name, s))
check(directives.get("default-src") == ["'self'"], "games.html: default-src must be 'self'")
check(directives.get("connect-src") == ["'self'", "blob:"], "games.html: connect-src must be 'self' blob: and nothing else")

for f in fails:
    print("FAIL  " + f)
print("%d passed, %d failed" % (passes, len(fails)))
sys.exit(1 if fails else 0)
