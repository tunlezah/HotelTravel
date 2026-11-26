#!/usr/bin/env python3
"""check_pages.py - static checks on the card template's document readers (plan 6.3 §7).

    python3 -I tools/pagetest/check_pages.py [SD_Card_Template]

Every place the interface opens a PDF or an EPUB must carry the fixes, so a new viewer can't
quietly miss them:
- every pdf.js getDocument(...) call passes isEvalSupported: false (CVE-2024-4367)
- no pdf.js error text goes into innerHTML (pdf.html)
- every ePub(...) is followed, before it renders, by NomadEpubGuard.protect on the same book
- epub.html loads assets/nomad-epub-guard.js after epub.min.js
(The reader pages' own CSP comes with 6.3's later steps, which extend this file.)
"""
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

for f in fails:
    print("FAIL  " + f)
print("%d passed, %d failed" % (passes, len(fails)))
sys.exit(1 if fails else 0)
