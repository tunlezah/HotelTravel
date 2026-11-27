#!/usr/bin/env bash
# The card tools' checks, as CI runs them (.github/workflows/firmware.yml, "Suites other
# workstreams add"). Needs python3, node and git.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
echo "== the committed Travel-Card-Tools.zip matches tools/card-tools/"
bash "$here/check-zip.sh"
echo "== zim_indexer.js loads only its own pinned reader"
node "$here/tests/indexer_test.js"
echo "== the Python tools' unit tests (paths on the card, ...)"
python3 -I -m unittest discover -s "$here/tests"
