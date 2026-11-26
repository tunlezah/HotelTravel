#!/usr/bin/env python3
"""golden.py - H1 for tools/uitest (plan 6.6 §7): tools/ui-manifest.py on the real template,
signed by a key made now, for the C++ side to parse the way Nomad does.

    python3 -I tools/uitest/golden.py REPO OUT_DIR

Writes OUT_DIR/ui-manifest.txt, key.der (the public half) and count: the number of updatable
files in the template, worked out here independently of the generator.
"""
import os
import subprocess
import sys

from cryptography.hazmat.primitives import serialization
from cryptography.hazmat.primitives.asymmetric import ec

repo, out = sys.argv[1], sys.argv[2]
os.makedirs(out, exist_ok=True)
key = ec.generate_private_key(ec.SECP256R1())
pem = os.path.join(out, "key.pem")
with open(pem, "wb") as f:
    f.write(key.private_bytes(serialization.Encoding.PEM, serialization.PrivateFormat.PKCS8, serialization.NoEncryption()))
with open(os.path.join(out, "key.der"), "wb") as f:
    f.write(key.public_key().public_bytes(serialization.Encoding.DER, serialization.PublicFormat.SubjectPublicKeyInfo))

tpl = os.path.join(repo, "SD_Card_Template")
count = 0
for dirpath, dirnames, names in os.walk(tpl):
    dirnames[:] = [d for d in dirnames if not d.startswith(".")]
    rel_dir = os.path.relpath(dirpath, tpl).replace(os.sep, "/")
    top = rel_dir.split("/")[0].lower()
    for n in names:
        if n.startswith("."):
            continue
        if rel_dir == ".":
            count += "." in n[1:]                      # a root file with an extension
        elif top in ("assets", "emulatorjs"):
            count += 1
with open(os.path.join(out, "count"), "w") as f:
    f.write(str(count))

r = subprocess.run([sys.executable, "-I", os.path.join(repo, "tools", "ui-manifest.py"), "build", "--template", tpl,
                    "--channels", "experimental stable", "--build", "2026112601", "--version", "5.1",
                    "--min-firmware", "5.0.1", "--date", "2026-11-26", "--key", pem, "--out", out],
                   capture_output=True, text=True)
os.unlink(pem)
if r.returncode != 0:
    sys.exit("golden: ui-manifest.py failed: " + r.stderr.strip())
print("golden: " + r.stdout.strip().splitlines()[-1])
