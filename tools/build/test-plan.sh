#!/usr/bin/env bash
# test-plan.sh - tools/build.sh's argument and safety rules, without compiling anything
# (plan 6.7 §7 H3). Uses --print-plan, so it needs no toolchain and runs in seconds.
set -uo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
repo="$(cd "$here/../.." && pwd)"
build="$repo/tools/build.sh"
pass=0 fail=0
ok()  { pass=$((pass + 1)); }
bad() { fail=$((fail + 1)); echo "FAIL  $*"; }
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
export NOMAD_TOOLCHAIN="$tmp/tc"
# build.sh takes the release tag from GITHUB_REF_NAME when it's set, and CI sets it on every
# run: to the real tag (v1.0.0) when a tag is pushed. These cases build fake trees with their
# own versions and tags, so a tag from outside must not leak in; the one case that wants a
# CI-style tag sets it itself.
unset GITHUB_REF_NAME GITHUB_REF GITHUB_REF_TYPE

# expect NAME CODE PATTERN -- ARGS: run build.sh, check its exit code and that the output has PATTERN
expect() {
  local name="$1" code="$2" pat="$3" out rc
  shift 4
  out="$("$@" 2>&1)"; rc=$?
  if [ "$code" = 0 ] && [ "$rc" != 0 ]; then bad "$name: exit $rc: $out"; return; fi
  if [ "$code" != 0 ] && [ "$rc" = 0 ]; then bad "$name: should have been refused"; return; fi
  if [ -n "$pat" ] && ! grep -qE -- "$pat" <<<"$out"; then bad "$name: output lacks /$pat/: $out"; return; fi
  ok
}

# 1. the maps, outermost first, whatever order the folders nest in
out="$("$build" --print-plan --build-dir "$repo/build/plan-test" 2>&1)" || bad "plan: $out"
maps="$(grep '^map ' <<<"$out" | sed 's/.*-ffile-prefix-map=\([^=]*\)=.*/\1/')"
prev=0 order_ok=1
while read -r p; do
  [ "${#p}" -ge "$prev" ] || order_ok=0
  prev=${#p}
done <<<"$maps"
if [ "$order_ok" = 1 ] && [ "$(wc -l <<<"$maps")" = 3 ]; then ok; else bad "maps are not outermost first: $maps"; fi
if grep -q -- "-ffile-prefix-map=$repo/build/plan-test=/build" <<<"$out"; then ok; else bad "no map for the build folder"; fi
if grep -q -- "-ffile-prefix-map=$repo=/nomad" <<<"$out"; then ok; else bad "no map for the source"; fi
if grep -q -- "-DBOARD_USB_C=1" <<<"$(grep '^flags s3-usbc' <<<"$out")"; then ok; else bad "s3-usbc doesn't set BOARD_USB_C=1"; fi
if grep -q -- "-DBOARD_USB_C=0" <<<"$(grep '^flags s3-usba' <<<"$out")"; then ok; else bad "s3-usba doesn't set BOARD_USB_C=0"; fi

# 2. paths that would need quoting in a compiler flag
expect "space in build dir" 1 "plain absolute path" -- "$build" --print-plan --build-dir "$tmp/with space"
expect "= in build dir" 1 "plain absolute path" -- "$build" --print-plan --build-dir "$tmp/a=b"
expect "quote in out dir" 1 "plain absolute path" -- "$build" --print-plan --out "$tmp/it's"
NOMAD_TOOLCHAIN="$tmp/t c" expect "space in toolchain" 1 "plain absolute path" -- "$build" --print-plan

# 3. --define: NAME or NAME=NUMBER only
expect "define string" 1 "NAME or NAME=NUMBER" -- "$build" --print-plan --define 'FOO="x"'
expect "define flag" 1 "NAME or NAME=NUMBER" -- "$build" --print-plan --define 'FOO -DBAR'
expect "define lowercase" 1 "NAME or NAME=NUMBER" -- "$build" --print-plan --define 'foo'
expect "define version" 1 "NomadUpdateConfig.h" -- "$build" --print-plan --define NOMAD_FW_VERSION=5
expect "define ok" 0 "-DNOMAD_FW_BENCH_FAIL=2" -- "$build" --print-plan --define NOMAD_FW_BENCH_FAIL=2
expect "no-ota ok" 0 "-DNOMAD_FW_NO_OTA=1" -- "$build" --print-plan --no-ota

# 4. --release refuses anything but the tagged source
expect "release define" 1 "takes no --define" -- "$build" --print-plan --release --define NOMAD_FW_DEVKEY
expect "release no-ota" 1 "can't drop OTA" -- "$build" --print-plan --release --no-ota
expect "release no-profile" 1 "pinned profile" -- "$build" --print-plan --release --no-profile
expect "reproducible sketch" 1 "dev builds only" -- "$build" --print-plan --reproducible --sketch "$repo/firmware/JcorpNomadProject"
expect "bad board" 1 "s3-usba, s3-usbc or all" -- "$build" --print-plan --board esp32
expect "bad channel" 1 "expected 'nope'" -- "$build" --print-plan --expect-channel nope

# 5. in a scratch repo: a dirty tree, a non-numeric version, a tag that disagrees
fake="$tmp/fake"
mkdir -p "$fake/tools/build" "$fake/firmware/JcorpNomadProject"
cp "$build" "$fake/tools/build.sh"
cp "$repo/tools/build/toolchain.lock" "$fake/tools/build/"
cfg="$fake/firmware/JcorpNomadProject/NomadUpdateConfig.h"
printf '#define NOMAD_FW_VERSION "5.1-rc1"\n#define NOMAD_UPDATE_CHANNEL "stable"\n' > "$cfg"
git -C "$fake" init -q && git -C "$fake" -c user.name=t -c user.email=t@t add -A && \
  git -C "$fake" -c user.name=t -c user.email=t@t commit -q -m one
expect "release rc version" 1 "numbers only" -- "$fake/tools/build.sh" --print-plan --release
printf '#define NOMAD_FW_VERSION "5.1.0"\n#define NOMAD_UPDATE_CHANNEL "stable"\n' > "$cfg"
expect "dirty tree" 1 "uncommitted changes" -- "$fake/tools/build.sh" --print-plan --reproducible
expect "dirty dev ok" 0 "-dirty" -- "$fake/tools/build.sh" --print-plan
git -C "$fake" -c user.name=t -c user.email=t@t commit -q -am two
git -C "$fake" tag v5.0.9
expect "tag mismatch" 1 "tag is v5.0.9" -- "$fake/tools/build.sh" --print-plan --release
git -C "$fake" tag -d v5.0.9 >/dev/null && git -C "$fake" tag v5.1.0
expect "tag match" 0 "mode        release" -- "$fake/tools/build.sh" --print-plan --release --expect-channel stable
GITHUB_REF_NAME=v5.2.0 expect "ci tag mismatch" 1 "tag is v5.2.0" -- "$fake/tools/build.sh" --print-plan --release
expect "reproducible src" 0 "source      $tmp/fake/build/nomad-reproducible/src" -- "$fake/tools/build.sh" --print-plan --reproducible

echo "$pass passed, $fail failed"
[ "$fail" = 0 ]
