# mbedtls.sh - sourced by tools/fwtest/run.sh and tools/uitest/run.sh: the pinned mbedTLS
# (v3.6.3, the line ESP-IDF 5.5 uses) cloned once into $cache and built once into a static
# libmbedcrypto. Sets mb (the source tree) and lib (the library). Needs cache set.
#   MBEDTLS_DIR=dir      use this mbedTLS source tree instead of the pinned clone
# shellcheck shell=bash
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

