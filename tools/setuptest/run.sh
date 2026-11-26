#!/usr/bin/env bash
# The first-run and recovery rules (NomadSetup.h) on a PC, and, once the /setup page exists,
# its crypto and password rules against admin.js (pagetest.mjs). Plan 6.1 §7.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
c++ -std=c++17 -Wall -Wextra -Werror -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all \
    -o "$out/setuptest" "$here/setuptest.cpp"
"$out/setuptest"
if [ -e "$here/pagetest.mjs" ]; then node "$here/pagetest.mjs"; fi
if [ -e "$here/setup_flow_test.mjs" ]; then node "$here/setup_flow_test.mjs"; fi   # says SKIP without Playwright
