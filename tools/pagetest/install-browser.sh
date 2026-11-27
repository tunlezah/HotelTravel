#!/usr/bin/env bash
# install-browser.sh - the browser the page tests run in, checked against browser.lock.
#
# `playwright install` downloads its browser without checking it. This fetches the build that
# browser.lock names (the one package-lock.json's playwright-core expects), checks its size and
# SHA-256 every time, a cached download too, and unpacks it where Playwright looks for it:
# $PLAYWRIGHT_BROWSERS_PATH, by default ~/.cache/ms-playwright. Downloads are kept in
# $NOMAD_PAGETEST_CACHE (~/.cache/nomad-pagetest). Run `npm ci --ignore-scripts` in this folder
# first; the browser's system libraries come from `npx playwright install-deps chromium`.
# Linux x86-64 only, like CI. Elsewhere `npx playwright install chromium-headless-shell` here
# gets the same build, unchecked.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
cache="${NOMAD_PAGETEST_CACHE:-$HOME/.cache/nomad-pagetest}"
dest="${PLAYWRIGHT_BROWSERS_PATH:-$HOME/.cache/ms-playwright}"
die() { echo "install-browser: $*" >&2; exit 1; }

[ "$(uname -s)-$(uname -m)" = Linux-x86_64 ] || die "browser.lock is for Linux x86-64; here, run npx playwright install chromium-headless-shell"
core="$here/node_modules/playwright-core/browsers.json"
[ -f "$core" ] || die "no Playwright in $here/node_modules: run npm ci --ignore-scripts there first"
read -r sha size folder version url < <(grep -v '^#' "$here/browser.lock" | grep .)

# the build the installed playwright-core will look for: anything else means the two locks disagree
want="$(node -e 'const b = require(process.argv[1]).browsers.find((x) => x.name === "chromium-headless-shell");
                 console.log("chromium_headless_shell-" + b.revision + " " + b.browserVersion);' "$core")"
[ "$want" = "$folder $version" ] || die "playwright-core wants $want, browser.lock has $folder $version: update browser.lock"

zip="$cache/$folder.zip"
checked() { [ -f "$1" ] && [ "$(stat -c %s "$1")" = "$size" ] && echo "$sha  $1" | sha256sum -c --status; }
if ! checked "$zip"; then
  mkdir -p "$cache"
  curl -sSfL --retry 4 --retry-delay 5 -o "$zip.part" "$url" || die "couldn't download $url"
  checked "$zip.part" || { rm -f "$zip.part"; die "$url doesn't match its size and SHA-256 in browser.lock"; }
  mv "$zip.part" "$zip"
fi
# unpacked afresh each time: a folder left from before was never checked
rm -rf "${dest:?}/$folder"
mkdir -p "$dest/$folder"
unzip -q "$zip" -d "$dest/$folder"
echo "install-browser: $folder (Chrome for Testing $version), SHA-256 checked, in $dest"
