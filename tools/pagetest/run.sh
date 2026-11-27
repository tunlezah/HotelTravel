#!/usr/bin/env bash
# The card template's page tests (plan 6.3 §7): the link and URL filters, the static checks
# on every PDF/EPUB entry point, and, where Playwright is installed, the EPUB guard in a real
# browser against the shipped epub.js. Needs node and python3.
#
# The browser suites get Playwright through browser.mjs (`npm ci` in this folder installs the
# pinned one). Without it each prints SKIP; with NOMAD_REQUIRE_BROWSER=1 (CI) that is a FAIL.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
# a suite that loads Playwright itself would SKIP past NOMAD_REQUIRE_BROWSER, so none may
if grep -lE "require\\(['\"]playwright['\"]\\)|from ['\"]playwright['\"]" "$here"/*_test.mjs "$here"/../setuptest/*.mjs; then
  echo "FAIL  the suites above load Playwright themselves: use chromiumOrSkip() from browser.mjs"; exit 1
fi
node "$here/links_test.mjs"
[ -e "$here/check_pages.py" ] && python3 -I "$here/check_pages.py"
[ -e "$here/epub_guard_test.mjs" ] && node "$here/epub_guard_test.mjs"   # says SKIP without Playwright
[ -e "$here/visitor_writes_test.mjs" ] && node "$here/visitor_writes_test.mjs"   # plan 6.2 step 5; SKIP without Playwright
[ -e "$here/admin_session_test.mjs" ] && node "$here/admin_session_test.mjs"   # plan 6.3 step 8; SKIP without Playwright
[ -e "$here/zim_isolation_test.mjs" ] && node "$here/zim_isolation_test.mjs"   # plan 6.4 steps 6-9; SKIP without Playwright
[ -e "$here/zim_app_bridge_test.mjs" ] && node "$here/zim_app_bridge_test.mjs"   # plan 6.4 step 10; SKIP without Playwright
[ -e "$here/reader_csp_test.mjs" ] && node "$here/reader_csp_test.mjs"   # plan 6.3 steps 3-4; SKIP without Playwright
[ -e "$here/ui_update_test.mjs" ] && node "$here/ui_update_test.mjs"   # plan 6.6 step 7; SKIP without Playwright
[ -e "$here/cast_ui_test.mjs" ] && node "$here/cast_ui_test.mjs"   # Play on TV (docs/play-on-tv.md); SKIP without Playwright
[ -e "$here/games_cores_test.mjs" ] && node "$here/games_cores_test.mjs"   # emulator cores only from the card; SKIP without Playwright
exit 0
