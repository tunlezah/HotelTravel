#!/usr/bin/env bash
# oldcardtest/run.sh REPO: the v1.0.1 menu.html against the 2.0.0 firmware's shims, in Chromium.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"; repo="$(cd "${1:-$here/../../..}" && pwd)"
AJ="${AJ:-$(ls -d "$HOME"/.cache/nomad-toolchain/data/internal/ArduinoJson_7.3.0_*/ArduinoJson | head -1)}"
out="$(mktemp -d)"; trap 'rm -rf "$out"' EXIT
python3 -I "$here/extract.py" "$repo/firmware/JcorpNomadProject/JcorpNomadProject.ino" "$out"
g++ -std=c++17 -Wall -Wextra -Werror -I"$AJ/src" -I"$out" -o "$out/uicfg" "$here/uicfg.cpp"
mkdir -p "$out/tpl"; git -C "$repo" archive da2e037 SD_Card_Template | tar -x -C "$out/tpl"   # v1.0.1
echo '{"v":2,"hiddenPages":["maps"]}' | "$out/uicfg"; echo
NODE_PATH="${NODE_PATH:-/opt/node-tools/node_modules}" node "$here/old_menu_test.mjs" "$out/tpl/SD_Card_Template" "$out/uicfg" "$out/menu.json"
