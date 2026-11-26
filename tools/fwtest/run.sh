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

# mbedTLS, pinned by the tag's commit
MBEDTLS_TAG=v3.6.3
MBEDTLS_COMMIT=22098d41c6620ce07cf8a0134d37302355e1e5ef
mb="${MBEDTLS_DIR:-$cache/mbedtls-3.6.3}"
if [ -z "${MBEDTLS_DIR:-}" ]; then
  if [ ! -d "$mb/.git" ]; then
    rm -rf "$mb.tmp"
    git -c advice.detachedHead=false clone -q --depth 1 --branch "$MBEDTLS_TAG" \
        https://github.com/Mbed-TLS/mbedtls "$mb.tmp"
    mv "$mb.tmp" "$mb"
  fi
  got="$(git -C "$mb" rev-parse HEAD)"
  [ "$got" = "$MBEDTLS_COMMIT" ] || { echo "fwtest: $mb is at $got, not $MBEDTLS_TAG ($MBEDTLS_COMMIT)" >&2; exit 2; }
fi
lib="$cache/libmbedcrypto-3.6.3.a"
if [ ! -f "$lib" ] || [ -n "${MBEDTLS_DIR:-}" ]; then
  lib="$cache/libmbedcrypto-$$.a"
  objs="$(mktemp -d)"
  # shellcheck disable=SC2016  # the single quotes are the inner sh's script; it expands $1..$3
  printf '%s\n' "$mb"/library/*.c | xargs -P "$(nproc 2>/dev/null || echo 2)" -I{} sh -c \
      'cc -O1 -I"$1/include" -I"$1/library" -c "$2" -o "$3/$(basename "$2" .c).o"' sh "$mb" {} "$objs"
  ar rcs "$lib" "$objs"/*.o
  rm -rf "$objs"
  if [ -z "${MBEDTLS_DIR:-}" ]; then mv "$lib" "$cache/libmbedcrypto-3.6.3.a"; lib="$cache/libmbedcrypto-3.6.3.a"; fi
fi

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
