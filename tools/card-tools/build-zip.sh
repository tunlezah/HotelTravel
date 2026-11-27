#!/usr/bin/env bash
# Rebuild SD_Card_Template/Travel-Card-Tools.zip from this folder (plan 6.4 §4.3.1).
#
#   tools/card-tools/build-zip.sh                  rewrite the template's zip
#   tools/card-tools/build-zip.sh --out FILE       write it somewhere else
#   tools/card-tools/build-zip.sh --stage DIR      the zip's files as a folder, to run or test them
#
# The zip holds every file git tracks here (minus dev/, tests/ and these scripts), plus the
# card template's assets/nomad-zim.js and fzstd.min.js and a zim/pins.json with their sha256.
# Its bytes depend only on those files and one date: SOURCE_DATE_EPOCH if set, otherwise the
# last commit's time. Run it after any change here or to those two assets, and put the new zip
# in the same commit; check-zip.sh (run in CI) fails until you do. dev/cardzip.py has the details.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
if [ "${1:-}" = "--stage" ]; then
  [ $# -eq 2 ] || { echo "usage: $0 --stage DIR" >&2; exit 2; }
  exec python3 -I "$here/dev/cardzip.py" stage "$2"
fi
exec python3 -I "$here/dev/cardzip.py" build "$@"
