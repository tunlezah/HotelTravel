#!/usr/bin/env bash
# The admin session's pure rules (NomadAuthCore.h) on a PC, under AddressSanitizer and
# UndefinedBehaviorSanitizer. Plan 6.3 §7.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
c++ -std=c++17 -Wall -Wextra -Werror -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all \
    -o "$out/authtest" "$here/authtest.cpp"
"$out/authtest"
