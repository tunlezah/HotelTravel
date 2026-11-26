#!/usr/bin/env bash
# The release tools' checks, as CI runs them (.github/workflows/firmware.yml, host-tests).
# Needs python3, openssl and git, and no network. The publish.sh tests also need `cryptography`
# (tools/requirements-release.txt, as CI installs it); without it they are skipped.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
repo="$(cd "$here/../.." && pwd)"
echo "== release/channels.json (what the update site serves)"
python3 -I "$here/assemble_site.py" check-channels "$repo/release/channels.json"
echo "== assemble_site.py, on fake releases signed with throwaway keys"
python3 -I "$here/test_assemble.py"
echo "== publish.sh, end to end against a throwaway repository and a fake gh (needs cryptography and git)"
python3 -I "$here/test_publish.py"
