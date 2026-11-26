#!/usr/bin/env bash
# The card tools' checks, as CI runs them (.github/workflows/firmware.yml, "Suites other
# workstreams add"). Needs python3 and git.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
echo "== the committed Nomad-Card-Tools.zip matches tools/card-tools/"
bash "$here/check-zip.sh"
