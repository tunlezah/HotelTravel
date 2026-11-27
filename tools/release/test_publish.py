#!/usr/bin/env python3
"""Tests for tools/release/publish.sh (plan U section 4.9). Run: python3 -I tools/release/test_publish.py

Each test makes a throwaway git repository holding the release tools, a tiny card template and
a tag, a draft release for that tag as CI would make it (served by a fake `gh`), and two signing
keys made with tools/nomadfw.py keygen. Then it runs publish.sh end to end, or until the check
under test stops it. No network and no toolchain (--rebuild none); needs `cryptography` for
signing, as publish.sh does.
"""
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
TOOLS = os.path.dirname(HERE)
REPO = os.path.dirname(TOOLS)
sys.path.insert(0, HERE)
sys.path.insert(0, TOOLS)
import fake_gh  # noqa: E402
import nomadfw  # noqa: E402
from test_assemble import fake_image  # noqa: E402

try:
    import cryptography  # noqa: F401
    HAVE_CRYPTO = True
except ImportError:
    HAVE_CRYPTO = False

PASS = "correct horse battery staple 42"
TAG, V = "v5.0.9", "5.0.9"
FW = "firmware/JcorpNomadProject"
# what a throwaway repository needs to run publish.sh, copied from this one
COPY = ["tools/nomadfw.py", "tools/ui-manifest.py", "tools/ui-removed.txt", "tools/build/detzip.py",
        "tools/updatecfg/scan.py", "tools/release/assemble_site.py", "tools/release/ui-assets.sh",
        "tools/release/publish.sh", "tools/release/site/index.html", "tools/release/site/flash.html",
        "release/channels.json", FW + "/NomadFirmwareKey.h"]


def git(repo, *args):
    r = subprocess.run(["git", "-C", repo, "-c", "user.name=test", "-c", "user.email=test@example.invalid",
                        "-c", "commit.gpgsign=false", "-c", "tag.gpgsign=false"] + list(args),
                       capture_output=True, text=True)
    if r.returncode != 0:
        raise RuntimeError("git %s: %s" % (args[0], r.stderr))
    return r.stdout.strip()


@unittest.skipUnless(HAVE_CRYPTO, "signing needs the cryptography package (tools/requirements-release.txt)")
class Publish(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory(prefix="nomad-publish-")
        self.d = self.tmp.name
        self.home = os.path.join(self.d, "home")
        self.env = dict(os.environ, HOME=self.home, NOMAD_KEY_PASSPHRASE=PASS, GH_REPO="test/nomad",
                        # who publish.sh's channel commit is by, here; on the owner's machine, the owner
                        GIT_AUTHOR_NAME="test", GIT_AUTHOR_EMAIL="test@example.invalid",
                        GIT_COMMITTER_NAME="test", GIT_COMMITTER_EMAIL="test@example.invalid",
                        GIT_CONFIG_COUNT="1", GIT_CONFIG_KEY_0="commit.gpgsign", GIT_CONFIG_VALUE_0="false")
        for name in ("tz-2026a", "tz-2026b"):
            r = subprocess.run([sys.executable, "-I", os.path.join(TOOLS, "nomadfw.py"), "keygen", "--name", name,
                                "--dir", os.path.join(self.home, ".nomad-keys")], capture_output=True, text=True, env=self.env)
            self.assertEqual(r.returncode, 0, r.stderr)
        self.gh_root = os.path.join(self.d, "github")
        os.makedirs(self.gh_root)
        self.env.update(fake_gh.install(os.path.join(self.d, "bin"), self.gh_root))
        self.repo = os.path.join(self.d, "repo")
        self.work = os.path.join(self.d, "work")

    def tearDown(self):
        self.tmp.cleanup()

    def key_der(self, name):
        return nomadfw.slurp(os.path.join(self.home, ".nomad-keys", name + ".pub.der"))

    def make_repo(self, placeholder=False):
        """The tagged tree: the tools, a template, NomadReleaseKeys.h; on branch 'work', not main."""
        for rel in COPY:
            dst = os.path.join(self.repo, rel)
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            shutil.copy(os.path.join(REPO, rel), dst)
        keys = [] if placeholder else [("tz-2026a", self.key_der("tz-2026a")), ("tz-2026b", self.key_der("tz-2026b"))]
        with open(os.path.join(self.repo, FW, "NomadReleaseKeys.h"), "w") as f:
            f.write(nomadfw.render_fw_release(keys, placeholder=placeholder))
        for p, data in {"index.html": b"<p>Nomad</p>\n", "assets/app.js": b"go();\n", "Movies/a.mp4": b"film"}.items():
            dst = os.path.join(self.repo, "SD_Card_Template", p)
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            with open(dst, "wb") as f:
                f.write(data)
        git(self.d, "init", "-q", "-b", "work", self.repo)
        git(self.repo, "add", "-A")
        git(self.repo, "commit", "-q", "-m", "release " + V)
        git(self.repo, "tag", TAG)
        return git(self.repo, "rev-parse", "HEAD")

    def make_draft(self, commit, tamper=None):
        """The draft CI's draft-release job would leave on GitHub for the tag."""
        d = os.path.join(self.gh_root, TAG)
        os.makedirs(d)
        env = dict(self.env, SOURCE_DATE_EPOCH=git(self.repo, "log", "-1", "--format=%ct", TAG))
        r = subprocess.run(["bash", os.path.join(self.repo, "tools/release/ui-assets.sh"), "--version", V,
                            "--out", d, "--no-previous"], capture_output=True, text=True, env=env)
        self.assertEqual(r.returncode, 0, r.stderr)
        for board in nomadfw.BOARDS:
            img = fake_image(board, V)
            head = nomadfw.trailer_head(img, nomadfw.meta_bytes(board, V, "stable"))
            n = "nomad-%s-%s" % (V, board)
            for name, data in {n + ".bin": img, n + ".nomadfw.unsigned": img + nomadfw.trailer(head),
                               n + "-bootloader.bin": b"\xe9" + bytes(4000), n + "-partitions.bin": bytes(3072),
                               n + ".elf": b"\x7fELF" + bytes(100), n + "-merged.bin": b"merged"}.items():
                with open(os.path.join(d, name), "wb") as f:
                    f.write(data)
        with open(os.path.join(d, "boot_app0.bin"), "wb") as f:
            f.write(bytes(8192))
        with open(os.path.join(d, "build-info.json"), "w") as f:
            json.dump({"format": 1, "commit": commit}, f)
        if tamper:
            tamper(d)
        sums = ["%s  %s\n" % (hashlib.sha256(nomadfw.slurp(os.path.join(d, n))).hexdigest(), n) for n in sorted(os.listdir(d))]
        with open(os.path.join(d, "SHA256SUMS"), "w") as f:
            f.writelines(sums)
        with open(os.path.join(d, "release.json"), "w") as f:
            json.dump({"tagName": TAG, "isDraft": True, "isPrerelease": False, "publishedAt": None,
                       "createdAt": "2026-11-28T09:00:00Z", "url": "https://github.com/test/nomad/releases/tag/" + TAG}, f)
        return d

    def publish(self, *args, phase="all"):
        r = subprocess.run(["bash", os.path.join(self.repo, "tools/release/publish.sh"), phase, TAG,
                            "--work", self.work, "--rebuild", "none"] + list(args),
                           capture_output=True, text=True, env=self.env, stdin=subprocess.DEVNULL)
        return r.returncode, r.stdout + r.stderr

    def assert_no_secrets(self, out):
        self.assertNotIn(PASS, out)
        self.assertNotIn("PRIVATE KEY", out)
        self.assertNotIn("-----BEGIN", out)

    def test_end_to_end(self):
        commit = self.make_repo()
        d = self.make_draft(commit)
        rc, out = self.publish("--yes", "--channel", "experimental")
        self.assertEqual(rc, 0, out)
        self.assert_no_secrets(out)
        meta = json.loads(nomadfw.slurp(os.path.join(d, "release.json")))
        self.assertFalse(meta["isDraft"], "published")
        names = sorted(n for n in os.listdir(d) if n != "release.json")
        self.assertFalse([n for n in names if n.endswith(".unsigned")])
        for b in nomadfw.BOARDS:
            self.assertIn("nomad-%s-%s.nomadfw" % (V, b), names)
            self.assertIn("nomad-%s-%s.elf" % (V, b), names)                    # the rest is kept
        self.assertIn("ui-manifest-%s.txt" % V, names)
        sums = dict(reversed(ln.split("  ", 1)) for ln in nomadfw.slurp(os.path.join(d, "SHA256SUMS"), text=True).splitlines())
        self.assertEqual(sorted(sums), [n for n in names if n != "SHA256SUMS"])
        for n, h in sums.items():
            self.assertEqual(hashlib.sha256(nomadfw.slurp(os.path.join(d, n))).hexdigest(), h, n)
        keys = os.path.join(self.repo, FW, "NomadReleaseKeys.h")
        r = subprocess.run([sys.executable, "-I", os.path.join(TOOLS, "nomadfw.py"), "verify", "--trust", keys]
                           + [os.path.join(d, "nomad-%s-%s.nomadfw" % (V, b)) for b in nomadfw.BOARDS],
                           capture_output=True, text=True)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("signed by tz-2026a", r.stdout)                         # the primary, by default
        r = subprocess.run([sys.executable, "-I", os.path.join(TOOLS, "ui-manifest.py"), "check", "--trust", keys,
                            os.path.join(d, "ui-manifest-%s.txt" % V)], capture_output=True, text=True)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        chans = json.loads(nomadfw.slurp(os.path.join(self.repo, "release", "channels.json")))
        self.assertEqual(chans["experimental"]["tag"], TAG)
        self.assertIsNone(chans["stable"]["tag"])
        self.assertEqual(git(self.repo, "log", "-1", "--format=%s"), "release: %s on experimental" % TAG)
        self.assertIn("not main", out)                                        # committed, not pushed

    def test_sign_runs_offline(self):
        commit = self.make_repo()
        self.make_draft(commit)
        self.assertEqual(self.publish(phase="fetch")[0], 0)
        marker = os.path.join(self.d, "gh-was-called")
        with open(os.path.join(self.d, "bin", "gh"), "w") as f:              # a gh that only fails
            f.write("#!/bin/sh\necho \"$*\" >> '%s'\nexit 99\n" % marker)
        rc, out = self.publish(phase="sign")
        self.assertEqual(rc, 0, out)
        self.assertFalse(os.path.exists(marker), "sign never calls gh")

    def test_refuses_the_placeholder_keys(self):
        commit = self.make_repo(placeholder=True)
        self.make_draft(commit)
        rc, out = self.publish("--yes")
        self.assertNotEqual(rc, 0)
        self.assertIn("can't sign a release", out)
        self.assertTrue(json.loads(nomadfw.slurp(os.path.join(self.gh_root, TAG, "release.json")))["isDraft"])

    def test_refuses_a_list_the_tag_doesnt_make(self):
        def swap(d):
            # a list that agrees with the zip and parses, but isn't what the tag makes
            p = os.path.join(d, "ui-manifest-%s.txt.unsigned" % V)
            text = nomadfw.slurp(p, text=True).replace("\nminfw %s\n" % V, "\nminfw 5.0\n", 1)
            with open(p, "w") as f:
                f.write(text)
        commit = self.make_repo()
        self.make_draft(commit, tamper=swap)
        rc, out = self.publish("--yes")
        self.assertNotEqual(rc, 0)
        self.assertIn("isn't the one %s makes" % TAG, out)
        self.assertFalse(os.path.exists(os.path.join(self.work, "out", "ui-manifest-%s.txt" % V)), "nothing signed")

    def test_refuses_files_that_dont_match_their_sums(self):
        commit = self.make_repo()
        d = self.make_draft(commit)
        with open(os.path.join(d, "nomad-%s-s3-usba-merged.bin" % V), "ab") as f:
            f.write(b"!")
        rc, out = self.publish("--yes")
        self.assertNotEqual(rc, 0)
        self.assertIn("don't match its SHA256SUMS", out)

    def test_refuses_another_commit(self):
        self.make_repo()
        self.make_draft("0" * 40)
        rc, out = self.publish("--yes")
        self.assertNotEqual(rc, 0)
        self.assertIn("doesn't name %s's commit" % TAG, out)

    def test_refuses_a_key_inside_the_repository(self):
        commit = self.make_repo()
        self.make_draft(commit)
        inside = os.path.join(self.repo, "build", "k.key.pem")
        os.makedirs(os.path.dirname(inside))
        shutil.copy(os.path.join(self.home, ".nomad-keys", "tz-2026a.key.pem"), inside)
        rc, out = self.publish("--yes", "--key", inside)
        self.assertNotEqual(rc, 0)
        self.assertIn("inside the repository", out)
        self.assert_no_secrets(out)

    def test_wrong_passphrase(self):
        commit = self.make_repo()
        self.make_draft(commit)
        self.env["NOMAD_KEY_PASSPHRASE"] = "not the passphrase at all"
        rc, out = self.publish("--yes")
        self.assertNotEqual(rc, 0)
        self.assertIn("couldn't open the private key", out)
        self.assertNotIn("not the passphrase at all", out)
        self.assertTrue(json.loads(nomadfw.slurp(os.path.join(self.gh_root, TAG, "release.json")))["isDraft"])

    def test_refuses_an_already_published_release(self):
        commit = self.make_repo()
        d = self.make_draft(commit)
        meta = json.loads(nomadfw.slurp(os.path.join(d, "release.json")))
        meta["isDraft"] = False
        with open(os.path.join(d, "release.json"), "w") as f:
            json.dump(meta, f)
        rc, out = self.publish(phase="fetch")
        self.assertNotEqual(rc, 0)
        self.assertIn("already published", out)

    def test_channel_needs_a_git_identity_before_publishing(self):
        # --channel ends in a commit; without an identity it must stop before publishing, not after
        commit = self.make_repo()
        d = self.make_draft(commit)
        for k in ("GIT_AUTHOR_NAME", "GIT_AUTHOR_EMAIL", "GIT_COMMITTER_NAME", "GIT_COMMITTER_EMAIL", "EMAIL"):
            self.env.pop(k, None)
        # no guessing from the host name either, as git would on a machine whose name has a domain
        self.env.update(GIT_CONFIG_NOSYSTEM="1", GIT_CONFIG_COUNT="2",
                        GIT_CONFIG_KEY_1="user.useConfigOnly", GIT_CONFIG_VALUE_1="true")
        rc, out = self.publish("--yes", "--channel", "experimental")
        self.assertNotEqual(rc, 0, out)
        self.assertIn("doesn't know who you are", out)
        self.assertTrue(json.loads(nomadfw.slurp(os.path.join(d, "release.json")))["isDraft"], "still a draft")
        self.assertEqual(git(self.repo, "status", "--porcelain", "release/channels.json"), "")

    def test_refuses_xtrace(self):
        self.make_repo()
        r = subprocess.run(["bash", "-x", os.path.join(self.repo, "tools/release/publish.sh"), "sign", TAG],
                           capture_output=True, text=True, env=self.env)
        self.assertNotEqual(r.returncode, 0)
        self.assertIn("xtrace", r.stderr)


if __name__ == "__main__":
    unittest.main(verbosity=1)
