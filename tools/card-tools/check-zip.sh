#!/usr/bin/env bash
# Fail if SD_Card_Template/Travel-Card-Tools.zip is not what build-zip.sh makes from this folder
# and the card template's assets (plan 6.4 §4.3.1, 6.7 §4.9). CI runs it through run.sh.
#
#   tools/card-tools/check-zip.sh [ZIP] [--bytes]
#
# It rebuilds the zip twice, with the date the committed zip carries, and fails if the two
# rebuilds differ by a single byte. Then it compares every name, date, mode and file hash with
# the committed zip. --bytes also fails when only the compressed bytes differ (another zlib
# build). Fix a failure with build-zip.sh, and put the new zip in the same commit.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
exec python3 -I "$here/dev/cardzip.py" check "$@"
