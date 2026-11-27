#!/usr/bin/env bash
# tools/updatecfg/check.sh - does this build take its updates from this fork, and only from it?
# (plan U, section 7: the host checks). It reads the source; no toolchain, no network.
#
#   bash tools/updatecfg/check.sh [--release]
#
# It checks that:
#   - NomadUpdateConfig.h points the device at this fork's Pages site (update list, flash page,
#     releases), with "stable" as a new unit's channel and a numeric version
#   - NomadUpdate.h and NomadFirmware.h include NomadUpdateConfig.h, before upstream's old
#     #ifndef defaults, and nothing includes upstream's key file NomadFirmwareKey.h
#   - no firmware code names upstream's server (comments may; tools/updatecfg/scan.py)
#   - NomadReleaseKeys.h has the symbols the firmware uses, no key twice, and never upstream's key
#   - the web interface names upstream's server nowhere, once U step 5 has reworded it
#   - the card tools' map-pack list (the one thing still fetched from upstream, plan U section
#     4.6) can be pointed elsewhere with NOMAD_PACKS_INDEX
#
# --release (and any CI run on a v* tag) also needs real release keys: at least two distinct
# P-256 keys, each one confirmed by openssl. Until the owner makes keys, an ordinary run only
# notes the placeholder: a placeholder build safely refuses every over-the-air update.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
repo="$(cd "$here/../.." && pwd)"
fw="$repo/firmware/JcorpNomadProject"
cfg="$fw/NomadUpdateConfig.h"

# This fork's addresses. A fork of this fork changes these three lines together with
# NomadUpdateConfig.h (and the site in tools/release/).
OWNER_REPO="tunlezah/travel"
SITE="https://tunlezah.github.io/travel/"
RELEASES="https://github.com/$OWNER_REPO/releases"

release=0
[ "${1:-}" = "--release" ] && release=1
case "${GITHUB_REF:-}" in refs/tags/v*) release=1 ;; esac

fails=0
ok() { echo "ok: $*"; }
fail() { echo "FAIL: $*"; fails=$((fails + 1)); }

# the quoted value of '#define NAME "value"' in NomadUpdateConfig.h; empty unless exactly one
define_value() {
  local v
  v="$(sed -n "s/^[[:space:]]*#[[:space:]]*define[[:space:]]\{1,\}$1[[:space:]]\{1,\}\"\([^\"]*\)\".*/\1/p" "$cfg")"
  [ "$(printf '%s' "$v" | grep -c '^')" = 1 ] && printf '%s' "$v"
  return 0
}

expect_define() {   # NAME expected-value why
  local v
  v="$(define_value "$1")"
  if [ "$v" = "$2" ]; then ok "$1 = \"$v\""; else fail "$1 is \"$v\", expected \"$2\" ($3)"; fi
}

echo "== NomadUpdateConfig.h"
[ -f "$cfg" ] || { echo "FAIL: no $cfg"; exit 1; }
expect_define NOMAD_UPDATE_BASE "${SITE}update/v1/" "the device's firmware list and the phone's interface list"
expect_define NOMAD_FLASH_URL "${SITE}flash/" "the browser flash page"
expect_define NOMAD_RELEASES_URL "$RELEASES" "where people download releases"
expect_define NOMAD_UPDATE_CHANNEL "stable" "a new unit follows stable (decision D2)"
src="$(define_value NOMAD_UPDATE_SOURCE)"
case "$src" in
  *"$OWNER_REPO"*) ok "NOMAD_UPDATE_SOURCE = \"$src\"" ;;
  *) fail "NOMAD_UPDATE_SOURCE is \"$src\"; messages should name $OWNER_REPO" ;;
esac
base="$(define_value NOMAD_UPDATE_BASE)"
case "$base" in https://*/) ;; *) fail "NOMAD_UPDATE_BASE must start with https:// and end with /" ;; esac
ver="$(define_value NOMAD_FW_VERSION)"
if [[ "$ver" =~ ^[0-9]+(\.[0-9]+){1,3}$ ]]; then ok "NOMAD_FW_VERSION = \"$ver\""
else fail "NOMAD_FW_VERSION is \"$ver\": numbers only, 2-4 parts (decision D10)"; fi
if grep -Eq '^[[:space:]]*struct[[:space:]]+NomadPubKey[[:space:]]*\{' "$cfg"; then ok "struct NomadPubKey is defined"
else fail "NomadUpdateConfig.h doesn't define struct NomadPubKey"; fi
if grep -Eq '^[[:space:]]*#[[:space:]]*include[[:space:]]+"NomadReleaseKeys\.h"' "$cfg"; then ok "it includes NomadReleaseKeys.h"
else fail "NomadUpdateConfig.h doesn't include NomadReleaseKeys.h"; fi

echo "== firmware source: include order, upstream's key and server"
if out="$(python3 -I "$here/scan.py" refs "$repo/firmware")"; then
  ok "NomadUpdate.h and NomadFirmware.h include NomadUpdateConfig.h first; no live code names upstream's server or key"
else
  while IFS= read -r line; do fail "$line"; done <<<"$out"
fi

echo "== release keys (NomadReleaseKeys.h)"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
keyargs=("$fw/NomadReleaseKeys.h" "$fw/NomadFirmwareKey.h" --der-out "$tmp/der")
[ "$release" = 1 ] && keyargs+=(--release)
if out="$(python3 -I "$here/scan.py" keys "${keyargs[@]}")"; then
  [ -z "$out" ] || printf '%s\n' "$out" | sed 's/^key:/ok: key:/'
else
  while IFS= read -r line; do
    case "$line" in key:*|note:*) echo "$line" ;; *) fail "$line" ;; esac
  done <<<"$out"
fi
for der in "$tmp"/der/key*.der; do
  [ -e "$der" ] || continue
  if openssl pkey -pubin -inform DER -in "$der" -noout -text 2>/dev/null | grep -q prime256v1; then
    ok "openssl reads $(basename "$der" .der) as a P-256 public key"
  else
    fail "openssl doesn't read $(basename "$der" .der) of NomadReleaseKeys.h as a P-256 public key"
  fi
done

echo "== web interface (SD_Card_Template)"
ui_hits="$(grep -rIn -i -E 'jcorptech|nomadflash' "$repo/SD_Card_Template" --include='*.html' --include='*.js' \
             | sed "s|^$repo/||" || true)"
flash_page="$(sed -n "s/^.*NOMAD_FLASH_PAGE[[:space:]]*=[[:space:]]*[\"'\`]\([^\"'\`]*\)[\"'\`].*/\1/p" \
                "$repo/SD_Card_Template/admin.js" | head -1)"
if ! grep -q NOMAD_FLASH_PAGE "$repo/SD_Card_Template/admin.js"; then
  # U step 5 (admin.html/admin.js) adds NOMAD_FLASH_PAGE when it rewords every upstream
  # mention. Until it lands, the old wording is expected, so it is reported, not failed.
  if [ -n "$ui_hits" ]; then
    echo "note: U step 5 hasn't landed (admin.js has no NOMAD_FLASH_PAGE); the interface still names"
    echo "      upstream's server $(printf '%s\n' "$ui_hits" | grep -c '^') times. Once it lands, any mention fails:"
    printf '%s\n' "$ui_hits" | sed 's/^/      /' | cut -c1-140
  fi
else
  if [ "$flash_page" = "$(define_value NOMAD_FLASH_URL)" ]; then ok "admin.js NOMAD_FLASH_PAGE = NOMAD_FLASH_URL"
  else fail "admin.js NOMAD_FLASH_PAGE is '$flash_page', NomadUpdateConfig.h NOMAD_FLASH_URL is '$(define_value NOMAD_FLASH_URL)'"; fi
  if [ -z "$ui_hits" ]; then ok "no page or script names upstream's server"
  else while IFS= read -r line; do fail "names upstream's server: ${line:0:140}"; done <<<"$ui_hits"; fi
fi

echo "== this fork's old name"
# The repository was renamed from nomad to travel on 2026-11-27. GitHub redirects its git and web
# addresses, but not its Pages site, so an old address left in the firmware, the interface,
# the release tools or the docs points at nothing. Only the dated design records in
# docs/security-fixes/ and the plan in todo-plan.md may still say it.
old_hits="$(grep -rIn -E 'tunlezah(/|\.github\.io/)nomad\b' "$repo" \
              --exclude-dir=.git --exclude-dir=.claude --exclude-dir=security-fixes --exclude-dir=node_modules \
              --exclude-dir=build --exclude-dir=dist --exclude=todo-plan.md \
              | sed "s|^$repo/||" || true)"
if [ -z "$old_hits" ]; then ok "nothing names the old repository or its old Pages site"
else while IFS= read -r line; do fail "names the old repository: ${line:0:140}"; done <<<"$old_hits"; fi

echo "== card tools: map packs"
mp="$repo/tools/card-tools/map_packs.py"
if [ -f "$mp" ]; then
  if grep -Eq '^INDEX[[:space:]]*=.*NOMAD_PACKS_INDEX' "$mp"; then
    ok "the map-pack list can be moved with NOMAD_PACKS_INDEX (plan U, section 4.6)"
  else
    fail "tools/card-tools/map_packs.py: INDEX must honour NOMAD_PACKS_INDEX (plan U, section 4.6)"
  fi
fi

if [ "$fails" -gt 0 ]; then
  echo "updatecfg: $fails check(s) failed"
  exit 1
fi
echo "updatecfg: all checks passed$([ "$release" = 1 ] && echo ' (release mode)')"
