#!/usr/bin/env bash
# Build and run fwtest: the firmware's .nomadfw trailer check (NomadFwTrailer.h) against the
# vectors tools/nomadfw.py makes, which must agree on every one (plan 6.7 §7 H2).
#
# Needs a C/C++ compiler, python3 with `cryptography`, git (first run) and unzip.
#   MBEDTLS_DIR=dir      use this mbedTLS source tree instead of the pinned clone
#   NOMAD_TOOLCHAIN=dir  where tools/build.sh keeps its downloads (for the ArduinoJson zip)
# Third-party headers come in with -isystem, so -Werror applies to Nomad's code only.
# -Wno-maybe-uninitialized: GCC 13 under ASan reports a false one inside ArduinoJson's inlined
# iterator (ObjectImpl.hpp:36), at the call site, where -isystem can't reach it.
# The first run clones mbedTLS v3.6.3 (the line ESP-IDF 5.5 uses) into ~/.cache/nomad-fwtest
# and builds it once (a few seconds); later runs reuse it.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
repo="$(cd "$here/../.." && pwd)"
cache="${NOMAD_FWTEST_CACHE:-$HOME/.cache/nomad-fwtest}"
mkdir -p "$cache"

# mbedTLS, pinned (mb, lib)
# shellcheck source=tools/fwtest/mbedtls.sh
. "$here/mbedtls.sh"

# ArduinoJson 7.3.0: the archive the firmware build uses, checked against the toolchain lock
line="$(grep ' libraries/ArduinoJson-7.3.0.zip ' "$repo/tools/build/toolchain.lock")"
read -r aj_sha _ aj_path aj_url <<<"$line"
aj_zip="${NOMAD_TOOLCHAIN:-$HOME/.cache/nomad-toolchain}/data/staging/$aj_path"
if [ ! -f "$aj_zip" ]; then
  aj_zip="$cache/ArduinoJson-7.3.0.zip"
  [ -f "$aj_zip" ] || curl -sSfL --retry 3 -o "$aj_zip" "$aj_url"
fi
echo "$aj_sha  $aj_zip" | sha256sum -c --quiet || { echo "fwtest: $aj_zip doesn't match the lock" >&2; exit 2; }
aj="$cache/ArduinoJson-7.3.0"
[ -f "$aj/src/ArduinoJson.h" ] || { rm -rf "$aj"; unzip -q "$aj_zip" -d "$cache"; }

out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
python3 -I "$here/make_vectors.py" "$out/vectors"
c++ -std=c++17 -Wall -Wextra -Werror -Wno-deprecated-declarations -Wno-maybe-uninitialized -g -O1 \
    -fsanitize=address,undefined -fno-sanitize-recover=all \
    -isystem "$aj/src" -isystem "$mb/include" -o "$out/fwtest" "$here/fwtest.cpp" "$lib"
"$out/fwtest" "$out/vectors"
