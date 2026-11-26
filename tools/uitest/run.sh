#!/usr/bin/env bash
# The interface manifest's parse path (NomadUiManifest.h, NomadSign.h) on a PC: manifests
# signed at run time by make_vectors.py, tampered and malformed ones refused (plan 6.6 §7).
# Needs a C++ compiler, python3 with `cryptography`, git (first run). Shares the pinned mbedTLS
# build with tools/fwtest (tools/fwtest/mbedtls.sh).
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
repo="$(cd "$here/../.." && pwd)"
cache="${NOMAD_FWTEST_CACHE:-$HOME/.cache/nomad-fwtest}"
mkdir -p "$cache"
# shellcheck source=tools/fwtest/mbedtls.sh
. "$repo/tools/fwtest/mbedtls.sh"

out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
python3 -I "$here/make_vectors.py" "$out/vectors"
c++ -std=c++17 -Wall -Wextra -Werror -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all \
    -isystem "$mb/include" -o "$out/uitest" "$here/uitest.cpp" "$lib"
golden=()
if [ -e "$repo/tools/ui-manifest.py" ]; then
  # H1: the generator on the real template, signed by a key made now, must parse as the device does
  python3 -I "$here/golden.py" "$repo" "$out/golden"
  golden=("$out/golden/ui-manifest.txt" "$out/golden/key.der" "$(cat "$out/golden/count")")
fi
"$out/uitest" "$out/vectors" "${golden[@]}"
