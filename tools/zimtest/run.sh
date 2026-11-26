#!/usr/bin/env bash
# Build and run zimtest: Nomad's ZIM reader (NomadZimCore.h) on a PC, against archives written
# by the test, under AddressSanitizer and UndefinedBehaviorSanitizer (plan 6.4 §4.2.9, §7.1).
#
#   tools/zimtest/run.sh                  every case, then --mutate 20000
#   tools/zimtest/run.sh [--only NAME | --list | --mutate N [SEED]]
#   tools/zimtest/run.sh --write-vectors DIR     the crafted archives as files, for the device
#   NOMAD_ZIM_CORE=/path/to/NomadZimCore.h tools/zimtest/run.sh ...   test another copy
#
# Needs a C and C++ compiler. The zstd decoder is the firmware's own (src/zstd), built at -O1
# without sanitizers: it is vendored and trusted, and the point is the reader's checks.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
sketch="$(cd "$here/../../firmware/JcorpNomadProject" && pwd)"
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
core=()
[ -n "${NOMAD_ZIM_CORE:-}" ] && core=("-DZIMTEST_CORE=\"$(realpath "$NOMAD_ZIM_CORE")\"")
cc -O1 -c -o "$out/zstd.o" "$sketch/src/zstd/zstd_decoder.c"
c++ -std=c++17 -Wall -Wextra -Werror -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all \
    -fno-omit-frame-pointer -isystem "$sketch/src/zstd" "${core[@]+"${core[@]}"}" \
    -o "$out/zimtest" "$here/zimtest.cpp" "$out/zstd.o"
export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=1}"
if [ $# -eq 0 ]; then
  "$out/zimtest"                       # every case
  "$out/zimtest" --mutate 20000 1      # then 20,000 damaged archives (a few seconds)
else
  "$out/zimtest" "$@"
fi
