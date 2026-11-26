"""The launchers install only from requirements.lock, with pip's hash checking (plan 6.4 §4.3.5).

No network: this checks the files agree with each other, so a change to requirements.txt
without a new lock, or a launcher going back to unhashed installs, fails in CI.
"""
import re
import unittest
from pathlib import Path

import _tools

TOOLS = Path(_tools.TOOLS)
NAME = re.compile(r"^([A-Za-z0-9][A-Za-z0-9._-]*)")


def norm(name: str) -> str:
    return re.sub(r"[-_.]+", "-", name).lower()


def lock_entries():
    """[(name, version, marker, [hashes])] from requirements.lock (backslash lines joined)."""
    text = (TOOLS / "requirements.lock").read_text(encoding="utf-8").replace("\\\n", " ")
    out = []
    for line in text.splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        m = re.match(r"^([A-Za-z0-9][A-Za-z0-9._-]*)==([0-9][A-Za-z0-9.+!-]*)\s*(;[^-]*)?(.*)$", line)
        if not m:
            raise AssertionError(f"not an exact pin: {line[:80]}")
        hashes = re.findall(r"--hash=sha256:([0-9a-f]{64})\b", m.group(4))
        rest = re.sub(r"--hash=sha256:[0-9a-f]{64}", "", m.group(4)).strip()
        if rest:
            raise AssertionError(f"{m.group(1)}: unexpected text in the lock: {rest[:60]}")
        out.append((norm(m.group(1)), m.group(2), (m.group(3) or "").strip(), hashes))
    return out


def wanted():
    """{name: minimum version or None} from requirements.txt."""
    out = {}
    for line in (TOOLS / "requirements.txt").read_text(encoding="utf-8").splitlines():
        line = line.split("#", 1)[0].strip()
        if not line:
            continue
        name = NAME.match(line).group(1)
        lo = re.search(r">=\s*([0-9][0-9.]*)", line)
        out[norm(name)] = lo.group(1) if lo else None
    return out


def vtuple(v: str):
    return tuple(int(x) for x in re.findall(r"\d+", v)[:3])


class LockTest(unittest.TestCase):
    def test_every_entry_is_pinned_with_hashes(self):
        entries = lock_entries()
        self.assertTrue(entries)
        for name, version, _, hashes in entries:
            self.assertTrue(hashes, f"{name}=={version} has no sha256 hash")

    def test_the_lock_covers_requirements_txt(self):
        locked = {}
        for name, version, _, _ in lock_entries():
            locked.setdefault(name, []).append(version)
        for name, lo in wanted().items():
            self.assertIn(name, locked, f"{name} is in requirements.txt but not in the lock: make the lock again")
            if lo:
                for v in locked[name]:
                    self.assertGreaterEqual(vtuple(v), vtuple(lo), f"{name}=={v} is older than requirements.txt's {lo}")

    def test_the_launchers_install_from_the_lock_with_hashes(self):
        sh = (TOOLS / "start-linux.sh").read_text(encoding="utf-8")
        bat = (TOOLS / "START-Windows.bat").read_text(encoding="utf-8")
        for text, stamp in ((sh, 'cmp -s requirements.lock "$STAMP"'),
                            (bat, 'fc /b requirements.lock "%VENV%\\.requirements"')):
            self.assertIn("pip install --quiet --disable-pip-version-check --require-hashes -r requirements.lock", text)
            self.assertIn(stamp, text)
            self.assertNotIn("-r requirements.txt", text)


if __name__ == "__main__":
    unittest.main()
