#!/usr/bin/env bash
# tools/release/check-site.sh - is the live update site serving what Nomad and the phone need?
# (plan U, section 7, "Live site"). The Pages workflow runs it after each deploy, as a smoke
# test that doesn't block; anyone can run it. Needs curl and python3, and the network.
#
#   tools/release/check-site.sh [--site URL] [--channels FILE] [--files N]
#
# For every channel in release/channels.json:
#   - firmware.json answers 200 with Access-Control-Allow-Origin: * and no redirect (the device
#     follows none it doesn't have to), and names the release the channel points at, or no
#     boards for a channel that points at nothing
#   - each board's .nomadfw answers 200, its Content-Length is the size the list gives, and its
#     SHA-256 matches
#   - ui-manifest.txt answers 200 with Access-Control-Allow-Origin: * (404 for an empty channel),
#     and N random files it lists (default 10) answer 200 with that header, at the size and
#     SHA-256 it gives
# The lists are asked for with a ?t= query, as the device does, so a CDN copy up to 10 minutes
# old can't hide the new deploy.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
repo="$(cd "$here/../.." && pwd)"

site="https://tunlezah.github.io/travel/" channels="$repo/release/channels.json" nfiles=10
while [ $# -gt 0 ]; do
  case "$1" in
    --site) site="${2:?}"; shift ;;
    --channels) channels="${2:?}"; shift ;;
    --files) nfiles="${2:?}"; shift ;;
    -h|--help) sed -n '2,6p' "$0" | sed 's/^# \{0,1\}//'; exit 0 ;;
    *) echo "check-site: unknown option $1" >&2; exit 1 ;;
  esac
  shift
done
case "$site" in https://*/|http://*/) ;; *) echo "check-site: --site is a URL ending in /" >&2; exit 1 ;; esac
[[ "$nfiles" =~ ^[0-9]{1,4}$ ]] || { echo "check-site: --files is a number" >&2; exit 1; }
base="${site}update/v1/"

fails=0
ok() { echo "ok: $*"; }
fail() { echo "FAIL: $*"; fails=$((fails + 1)); }
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT

# get URL FILE: the body into FILE, the headers into FILE.h; prints "<status> <redirects>".
# The Origin is what a phone on a Travel page sends, so the CORS answer is the real one.
get() {
  curl -sS --retry 3 --retry-delay 5 --max-time 300 -H "Origin: http://traveller.local" \
       -o "$2" -D "$2.h" -w '%{http_code} %{num_redirects}' "$1" 2>"$2.err" || true
}
header() {   # FILE NAME: one response header's value (the last response's), or empty
  tr -d '\r' < "$1.h" | sed -n "s/^$2:[[:space:]]*//Ip" | tail -1
}
sha256() { python3 -I -c 'import hashlib, sys; print(hashlib.sha256(open(sys.argv[1], "rb").read()).hexdigest())' "$1"; }
size() { wc -c < "$1" | tr -d ' '; }

# "<channel> <tag or ->" per line, from channels.json (assemble_site.py's own reader)
chan_lines="$(python3 -I -c '
import sys
sys.path.insert(0, sys.argv[1])
import assemble_site as A
for ch, c in A.parse_channels(open(sys.argv[2]).read(), sys.argv[2]).items():
    print(ch, c["tag"] or "-")' "$here" "$channels")"

while read -r ch tag; do
  echo "== $ch (${tag/#-/nothing})"
  f="$work/$ch-firmware.json"
  read -r code redirects <<<"$(get "${base}$ch/firmware.json?t=$RANDOM$RANDOM" "$f")"
  if [ "$code" != 200 ]; then fail "$ch/firmware.json answered $code"; continue; fi
  if [ "$redirects" = 0 ]; then ok "$ch/firmware.json: 200, no redirect"; else fail "$ch/firmware.json: $redirects redirect(s)"; fi
  [ "$(header "$f" access-control-allow-origin)" = "*" ] || fail "$ch/firmware.json: no Access-Control-Allow-Origin: *"
  # "<release>" then "<board> <url> <size> <sha256>" lines
  listing="$(python3 -I -c '
import json, sys
d = json.load(open(sys.argv[1]))
print(d.get("release") or "-")
for b, e in sorted(d.get("boards", {}).items()):
    print(b, e["url"], e["size"], e["sha256"])' "$f")" || { fail "$ch/firmware.json is not the expected JSON"; continue; }
  release="$(head -1 <<<"$listing")"
  if [ "$release" = "$tag" ]; then ok "$ch/firmware.json names ${release/#-/no release}"
  else fail "$ch/firmware.json names ${release/#-/no release}; release/channels.json says ${tag/#-/nothing} (an old deploy?)"; fi
  while read -r board url want_size want_sha; do
    [ -n "$board" ] || continue
    case "$url" in http*) u="$url" ;; *) u="$base$url" ;; esac
    out="$work/$ch-$board.nomadfw"
    read -r code _ <<<"$(get "$u" "$out")"
    if [ "$code" != 200 ]; then fail "$ch $board: $url answered $code"; continue; fi
    [ "$(header "$out" content-length)" = "$want_size" ] || fail "$ch $board: Content-Length isn't $want_size"
    if [ "$(size "$out")" = "$want_size" ] && [ "$(sha256 "$out")" = "$want_sha" ]; then ok "$ch $board: $url, $want_size bytes, SHA-256 matches"
    else fail "$ch $board: $url isn't the size and SHA-256 firmware.json gives"; fi
  done < <(tail -n +2 <<<"$listing")

  m="$work/$ch-ui-manifest.txt"
  murl="${base}$ch/ui-manifest.txt"
  read -r code _ <<<"$(get "$murl?t=$RANDOM$RANDOM" "$m")"
  if [ "$tag" = - ]; then
    if [ "$code" = 404 ]; then ok "$ch/ui-manifest.txt: 404, as an empty channel should"
    else fail "$ch/ui-manifest.txt answered $code; an empty channel should give 404"; fi
    continue
  fi
  if [ "$code" != 200 ]; then fail "$ch/ui-manifest.txt answered $code"; continue; fi
  if [ "$(header "$m" access-control-allow-origin)" = "*" ]; then ok "$ch/ui-manifest.txt: 200 with Access-Control-Allow-Origin: *"
  else fail "$ch/ui-manifest.txt: no Access-Control-Allow-Origin: *"; fi
  # N random "<url> <size> <sha256>" lines, each file's URL resolved against the list's base
  picks="$(python3 -I -c '
import random, sys, urllib.parse
sys.path.insert(0, sys.argv[1])
import assemble_site as A
fields, files, _, _, _ = A.uim.parse(open(sys.argv[2], "rb").read())
root = urllib.parse.urljoin(sys.argv[3], fields["base"])
for size, sha, p in random.SystemRandom().sample(files, min(int(sys.argv[4]), len(files))):
    print(root + urllib.parse.quote(p[1:]), size, sha)' "$here" "$m" "$murl" "$nfiles")" \
    || { fail "$ch/ui-manifest.txt doesn't parse the way Travel reads it"; continue; }
  n=0
  while read -r u want_size want_sha; do
    [ -n "$u" ] || continue
    out="$work/ui-file"
    read -r code _ <<<"$(get "$u" "$out")"
    if [ "$code" != 200 ]; then fail "$ch: $u answered $code"; continue; fi
    [ "$(header "$out" access-control-allow-origin)" = "*" ] || fail "$ch: $u has no Access-Control-Allow-Origin: *"
    if [ "$(size "$out")" = "$want_size" ] && [ "$(sha256 "$out")" = "$want_sha" ]; then n=$((n + 1))
    else fail "$ch: $u isn't the size and SHA-256 the list gives"; fi
  done <<<"$picks"
  ok "$ch: $n interface file(s) checked"
done <<<"$chan_lines"

if [ "$fails" -gt 0 ]; then echo "check-site: $fails problem(s) at $site"; exit 1; fi
echo "check-site: $site serves every channel correctly"
