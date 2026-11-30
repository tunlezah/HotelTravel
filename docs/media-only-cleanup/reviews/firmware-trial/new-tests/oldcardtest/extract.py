# extract.py INO OUTDIR: the firmware's own compatibility shims, pulled out of the sketch so
# the old-card test runs them, not a copy: uiConfigForPages() (the hiddenPages additions) and
# the constant GET /api/menu answer.
import re, sys, json
ino, out = open(sys.argv[1]).read(), sys.argv[2]
i = ino.find("static String uiConfigForPages(const String &json) {")
if i < 0: sys.exit("extract: uiConfigForPages() is gone from the sketch")
j = ino.find("\n}\n", i)
open(out + "/uicfg_fn.h", "w").write(ino[i:j + 3])
m = re.search(r'void handleMenuFeatures\(AsyncWebServerRequest \*request\) \{.*?beginResponse\(200, "application/json",\s*"((?:[^"\\]|\\.)*)"\);', ino, re.S)
if not m: sys.exit("extract: the constant /api/menu answer is gone from the sketch")
menu = m.group(1).encode().decode("unicode_escape")
json.loads(menu)
open(out + "/menu.json", "w").write(menu)
if 'server.on("/api/menu", HTTP_GET, handleMenuFeatures);' not in ino: sys.exit("extract: GET /api/menu is no longer a route")
if 'if (url.startsWith("/api/")) {' not in ino: sys.exit("extract: onNotFound has no JSON 404 for /api/*")
