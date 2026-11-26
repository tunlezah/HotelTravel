"""Shared setup for the card tools' Python tests (python3 -I -m unittest discover tools/card-tools/tests).

With -I, Python doesn't put the tools' folder on sys.path, so this does. It also stands in
for the pmtiles library when it isn't installed (CI has only the standard library): the map
modules import it at the top, and the tests never call into it.
"""
import os
import sys
import types

TOOLS = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
if TOOLS not in sys.path:
    sys.path.insert(0, TOOLS)


def stub_pmtiles():
    try:
        import pmtiles  # noqa: F401
        return
    except ImportError:
        pass
    root = types.ModuleType("pmtiles")
    for name in ("tile", "writer", "reader"):
        m = types.ModuleType("pmtiles." + name)
        m.__getattr__ = lambda attr: object                 # any name imports, as a dummy
        sys.modules["pmtiles." + name] = m
        setattr(root, name, m)
    sys.modules["pmtiles"] = root


def snapshot(top, skip):
    """{path: (size, mtime)} of every file under `top`, leaving out the folder `skip`."""
    out = {}
    for dirpath, dirnames, filenames in os.walk(top):
        dirnames[:] = [d for d in dirnames if os.path.join(dirpath, d) != skip]
        for f in filenames:
            p = os.path.join(dirpath, f)
            st = os.lstat(p)
            out[p] = (st.st_size, st.st_mtime_ns)
    return out
