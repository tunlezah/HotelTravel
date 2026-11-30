#!/usr/bin/env bash
# usagetest/run.sh REPO: /config/usage.json across the upgrade and a rollback, on the real code.
# Needs g++, python3, git, and ArduinoJson 7.3.0 (the pinned toolchain's copy, or AJ=dir).
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"; repo="$(cd "${1:-$here/../../..}" && pwd)"
AJ="${AJ:-$(ls -d "$HOME"/.cache/nomad-toolchain/data/internal/ArduinoJson_7.3.0_*/ArduinoJson | head -1)}"
out="$(mktemp -d)"; trap 'rm -rf "$out"' EXIT
git -C "$repo" show ecaa43cd209c3cfedd163482529b4a0f952d3acd:firmware/JcorpNomadProject/NomadUsage.h > "$out/old.h"
python3 -I "$here/extract.py" "$out/old.h" "$repo/firmware/JcorpNomadProject/NomadUsage.h" "$out/extracted.h"
g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -I"$AJ/src" -I"$out" -o "$out/t" "$here/usagetest.cpp"
"$out/t"
