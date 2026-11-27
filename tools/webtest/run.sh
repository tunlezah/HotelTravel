#!/usr/bin/env bash
# The carried web server's request parsing on a PC (webtest.cpp), under AddressSanitizer and
# UndefinedBehaviorSanitizer: the multipart limits, uploads byte for byte, NomadLimit.h, and
# routes whose body handler answers. The library's own sources are compiled unchanged, with
# -DHOST and the stand-ins in shim/ for the Arduino core, FS and AsyncTCP.
#
# Then a check on the firmware's sources: no route may have an empty request handler. A
# request its body or upload handler never got (no body, a form, no file part) is answered
# by nobody there (nomadAnswerUnanswered in NomadGuardWeb.h is the fix).
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
fw="$here/../../firmware/JcorpNomadProject"
lib="$fw/src/AsyncWebServer"
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT

san="-fsanitize=address,undefined"
flags=(-std=c++17 -DHOST -g -O1 "$san" -fno-sanitize-recover=all -I"$here/shim")
# the library's warnings are upstream's (-w); -Werror applies to the test and the shims
objs=()
for f in WebRequest WebResponses AsyncWebHeader AsyncWebServerRequest WebHandlers Middleware WebServer; do
  c++ "${flags[@]}" -w -c "$lib/$f.cpp" -o "$out/$f.o"
  objs+=("$out/$f.o")
done
c++ "${flags[@]}" -Wall -Wextra -Werror -isystem "$lib" -c "$here/webtest.cpp" -o "$out/webtest.o"
c++ "${flags[@]}" -o "$out/webtest" "$out/webtest.o" "${objs[@]}"
"$out/webtest"

empty="$(grep -nE '\[\]\(AsyncWebServerRequest \*[A-Za-z_]*\) *\{ *\}' "$fw"/*.ino "$fw"/*.h "$fw"/*.cpp || true)"
if [ -n "$empty" ]; then
  echo "webtest: routes with an empty request handler (use nomadAnswerUnanswered):" >&2
  echo "$empty" >&2
  exit 1
fi
echo "no route has an empty request handler"
