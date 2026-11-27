#!/usr/bin/env bash
# The card template's page tests (plan 6.3 §7): the link and URL filters, the static checks
# on every PDF/EPUB entry point, and, where Playwright is installed, the EPUB guard in a real
# browser against the shipped epub.js. Needs node and python3.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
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
exit 0
