#!/usr/bin/env bash
# tools/casttest/rehearse.sh - Play on TV's on-device checks 2, 3, 4 and 7 (docs/play-on-tv.md),
# run with curl against a real Travel, and its diagnostics gathered into one file.
#
#   tools/casttest/rehearse.sh TRAVEL_IP --film /Movies/Film.mp4 [--sub /Movies/Film.en.srt]
#                              [--tv TV_IP] [--toggle] [--quick] [--out FILE] [--receiver-log FILE]
#
# Travel in WiFi Mode with Play on TV on (check 1, by hand), and a Chromecast on the same network,
# or a fake one: `python3 -I tools/casttest/fake_receiver.py --lan` on a PC there. The checks:
#   2  the TV list (a fresh search), then the film played on the TV (--tv, else the first found)
#   3  pause, seek, play, volume, subtitles off and on (--sub), then a minute with no remote (the
#      phone locked: Travel hangs up after 20 s) and back: the status follows the TV again.
#      --quick leaves out the minute.
#   4  stop: the TV goes back to its backdrop
#   7  with --toggle: Play on TV turned off (the TV routes answer 403, the status 200
#      {"enabled":false}), then on again. Without it, check 7 is left to do by hand.
# What a person must see (the picture on the TV, the phone's buttons) still needs a person.
#
# The admin's parts (/api/cast/debug, --toggle) sign in with the challenge the admin page uses:
# the password never leaves this PC. It comes from $TRAVEL_PASSWORD, or a prompt; Enter alone
# skips them. The session is signed out at the end.
#
# Everything Travel answered goes to --out (default travel-cast-<date>.txt here): the status,
# the TV list, /api/health and /api/cast/debug before and after each check, each with its HTTP
# code, and --receiver-log (fake_receiver.py --log) at the end. Attach it to the report.
set -euo pipefail

usage() { sed -n '2,25p' "$0" | sed 's/^# \{0,1\}//'; exit "${1:-1}"; }

[ $# -ge 1 ] || usage
case "$1" in -h|--help) usage 0 ;; esac
IP="$1"
shift
FILM="" SUB="" TV="" TOGGLE=0 QUICK=0 OUT="" RXLOG=""
while [ $# -gt 0 ]; do
  case "$1" in
    --film) FILM="${2:?}"; shift ;;
    --sub) SUB="${2:?}"; shift ;;
    --tv) TV="${2:?}"; shift ;;
    --toggle) TOGGLE=1 ;;
    --quick) QUICK=1 ;;
    --out) OUT="${2:?}"; shift ;;
    --receiver-log) RXLOG="${2:?}"; shift ;;
    -h|--help) usage 0 ;;
    *) echo "rehearse.sh: unknown option $1" >&2; usage ;;
  esac
  shift
done
[[ "$IP" =~ ^[0-9]{1,3}(\.[0-9]{1,3}){3}$ ]] || { echo "rehearse.sh: TRAVEL_IP must be an IPv4 address, like 192.168.8.20" >&2; exit 1; }
command -v curl >/dev/null || { echo "rehearse.sh: needs curl" >&2; exit 1; }
command -v python3 >/dev/null || { echo "rehearse.sh: needs python3" >&2; exit 1; }

BASE="http://$IP"
OUT="${OUT:-travel-cast-$(date +%Y%m%d-%H%M%S).txt}"
TMP="$(mktemp -d)"
TOKEN=""
RESULTS=()

cleanup() {
  if [ -n "$TOKEN" ]; then
    curl -sS --max-time 5 -o /dev/null -X POST -H "X-Admin-Token: $TOKEN" "$BASE/auth/logout" || true
  fi
  rm -rf "$TMP"
}
trap cleanup EXIT

say() { printf '%s\n' "$*"; }
result() { RESULTS+=("$1"); say "  => $1"; }

# One request: the body in $TMP/body, the code on stdout ("000": no answer). Extra curl args after the URL.
call() {
  local method="$1" path="$2"
  shift 2
  curl -sS --max-time 15 -o "$TMP/body" -w '%{http_code}' -X "$method" "$@" "$BASE$path" 2>"$TMP/curlerr" || true
}
admin() { if [ -n "$TOKEN" ]; then call "$@" -H "X-Admin-Token: $TOKEN"; else call "$@"; fi; }
# a form field "body" holding JSON, as the pages send it
post() { local path="$1" json="$2"; call POST "$path" --data-urlencode "body=$json"; }

# A field of the JSON in $TMP/body (dotted path), or empty
field() {
  python3 -I -c 'import json, sys
try:
    v = json.load(open(sys.argv[1]))
    for k in sys.argv[2].split("."):
        v = v[int(k)] if isinstance(v, list) else v[k]
    print(json.dumps(v) if isinstance(v, (dict, list)) else ("true" if v is True else "false" if v is False else v))
except Exception:
    pass' "$TMP/body" "$1"
}
json() { python3 -I -c 'import json, sys; print(json.dumps(dict(zip(sys.argv[1::2], [json.loads(x) for x in sys.argv[2::2]]))))' "$@"; }
jstr() { python3 -I -c 'import json, sys; print(json.dumps(sys.argv[1]))' "$1"; }

# Everything worth reading afterwards, into $OUT
snap() {
  local label="$1" code
  {
    printf '\n######## %s  (%s)\n' "$label" "$(date '+%F %T')"
  } >>"$OUT"
  for path in /api/cast/status /api/cast/devices /api/health /api/cast/debug; do
    if [ "$path" = /api/cast/debug ]; then code="$(admin GET "$path")"; else code="$(call GET "$path")"; fi
    { printf '\n## GET %s -> HTTP %s\n' "$path" "$code"; cat "$TMP/body" 2>/dev/null || true; printf '\n'; } >>"$OUT"
  done
}

# Poll the status (as the remote does, once a second) until state is one of $1 (a|b) or $2 s pass.
STATE="" ERR=""
wait_state() {
  local want="$1" limit="$2" t0 last="" code
  t0=$(date +%s)
  while :; do
    code="$(call GET /api/cast/status)"
    STATE="$(field state)"
    ERR="$(field error)"
    if [ "$STATE" != "$last" ]; then say "    status $code: state=${STATE:-?} time=$(field time) ${ERR:+error=\"$ERR\"}"; last="$STATE"; fi
    if [[ "|$want|" == *"|$STATE|"* ]]; then return 0; fi
    if [ "$STATE" = error ] && [[ "|$want|" != *"|error|"* ]]; then return 1; fi
    if [ $(( $(date +%s) - t0 )) -ge "$limit" ]; then return 1; fi
    sleep 1
  done
}
control() {   # cmd [extra JSON pairs]
  local cmd="$1" code
  shift
  code="$(post /api/cast/control "$(json cmd "$(jstr "$cmd")" "$@")")"
  say "    control $cmd -> HTTP $code $(cat "$TMP/body")"
  [ "$code" = 202 ]
}

say "Travel at $BASE; diagnostics to $OUT"
: >"$OUT"
{ say "Play on TV rehearsal, $(date '+%F %T'), Travel at $IP"; say "film=${FILM:-none} sub=${SUB:-none} tv=${TV:-first found} toggle=$TOGGLE quick=$QUICK"; } >>"$OUT"

# ---- the admin's sign-in (challenge and proof: the password stays here)
PW="${TRAVEL_PASSWORD:-}"
if [ -z "$PW" ] && [ -t 0 ]; then
  read -rsp "Admin password (Enter alone skips /api/cast/debug and --toggle): " PW || true
  echo
fi
if [ -n "$PW" ]; then
  code="$(call GET /auth/challenge)"
  if [ "$code" = 200 ] && [ "$(field mode)" = v2 ]; then
    cp "$TMP/body" "$TMP/challenge"
    proof="$(printf '%s\n' "$PW" | python3 -I -c 'import hashlib, hmac, json, sys, time
ch = json.load(open(sys.argv[1]))
pw = sys.stdin.readline().rstrip("\n")
key = hashlib.pbkdf2_hmac("sha256", pw.encode("utf-8"), bytes.fromhex(ch["salt"]), int(ch["iter"]), 32)
print(json.dumps({"nonce": ch["nonce"], "proof": hmac.new(key, bytes.fromhex(ch["nonce"]), "sha256").hexdigest(), "t": int(time.time() * 1000)}))' "$TMP/challenge")"
    code="$(post /auth/login "$proof")"
    TOKEN="$(field token)"
    if [ "$code" = 200 ] && [ -n "$TOKEN" ]; then say "Signed in as the admin (signed out at the end)"; else say "Sign-in refused (HTTP $code): the admin's parts are skipped"; TOKEN=""; fi
  else
    say "This Travel's sign-in isn't the challenge kind (HTTP $code): the password won't be sent, the admin's parts are skipped"
  fi
fi
PW=""

snap "before"
code="$(call GET /api/cast/status)"
if [ "$code" != 200 ] || [ "$(field enabled)" != true ]; then
  say "Play on TV isn't on, or this isn't WiFi Mode: $(cat "$TMP/body")"
  say "Check 1 first: Admin, WiFi Mode, then Admin, Pages, \"Play on TV (Chromecast)\"."
  result "FAIL check 1: /api/cast/status says $(cat "$TMP/body")"
fi

# ---- check 2: the TV list, then the film on the TV
say "Check 2: the TV list"
code="$(call GET '/api/cast/devices?fresh=1')"
for _ in 1 2 3 4 5 6 7 8 9 10; do
  [ "$(field scanning)" = true ] || break
  sleep 1
  code="$(call GET /api/cast/devices)"
done
say "    devices -> HTTP $code $(cat "$TMP/body")"
cp "$TMP/body" "$TMP/devices"
if [ -z "$TV" ]; then TV="$(field devices.0.ip)"; fi
if [ -z "$TV" ]; then
  result "FAIL check 2: no TV found (is it on the same network? /api/cast/debug lists what was left out and why)"
elif [ -z "$FILM" ]; then
  result "SKIP checks 2-4: no --film given (the TV list worked: $TV)"
else
  t0=$(date +%s)
  body="$(json device "$(jstr "$TV")" file "$(jstr "$FILM")" title "$(jstr "Rehearsal: ${FILM##*/}")" start 0 \
          sub "$(jstr "$SUB")" subName '"EN"' subOn "$([ -n "$SUB" ] && echo true || echo false)")"
  code="$(post /api/cast/play "$body")"
  say "    play on $TV -> HTTP $code $(cat "$TMP/body")"
  if [ "$code" = 202 ] && wait_state "playing" 30; then
    took=$(( $(date +%s) - t0 ))
    if [ "$took" -le 10 ]; then result "PASS check 2: playing on the TV after ${took}s"; else result "FAIL check 2: playing, but only after ${took}s (the doc says about 10 s)"; fi
  else
    tverr="$(field tvError)"
    result "FAIL check 2: not playing: state=${STATE:-?} error=\"$ERR\"${tverr:+ tvError=$tverr} (see /api/cast/debug's errors and requests)"
  fi
  snap "after check 2"

  # ---- check 3: the remote's buttons, then a minute away
  if [ "$STATE" = playing ]; then
    say "Check 3: pause, seek, play, volume, subtitles, a minute away"
    ok=1
    { control pause && wait_state paused 8; } || { ok=0; say "    pause failed"; }
    if control seek t 120 && sleep 2 && wait_state "paused|playing" 8; then
      t="$(field time)"
      python3 -I -c 'import sys; sys.exit(0 if abs(float(sys.argv[1] or -1) - 120) < 5 else 1)' "$t" || { ok=0; say "    seek: the time is $t, not 120"; }
    else ok=0; say "    seek failed"; fi
    { control play && wait_state playing 8; } || { ok=0; say "    play failed"; }
    if control volume level 0.3 && sleep 2 && call GET /api/cast/status >/dev/null; then
      v="$(field volume)"
      python3 -I -c 'import sys; sys.exit(0 if abs(float(sys.argv[1] or -1) - 0.3) < 0.02 else 1)' "$v" || { ok=0; say "    volume: the TV says $v, not 0.3"; }
    else ok=0; say "    volume failed"; fi
    if [ -n "$SUB" ]; then
      for on in false true; do
        if control subs on "$on" && sleep 2 && call GET /api/cast/status >/dev/null; then
          [ "$(field subs)" = "$on" ] || { ok=0; say "    subtitles $on: the TV says $(field subs)"; }
        else ok=0; say "    subtitles $on failed"; fi
      done
    fi
    if [ "$QUICK" = 0 ]; then
      call GET /api/cast/status >/dev/null
      before="$(field time)"
      say "    a minute with no remote (as a locked phone): Travel hangs up after 20 s..."
      sleep 60
      if wait_state "playing|paused" 15; then
        after="$(field time)"
        python3 -I -c 'import sys; d = float(sys.argv[2] or 0) - float(sys.argv[1] or 0); sys.exit(0 if 45 <= d <= 80 else 1)' "$before" "$after" ||
          { ok=0; say "    back after a minute: the time went from $before to $after, not about 60 s on"; }
      else ok=0; say "    back after a minute: state=${STATE:-?} error=\"$ERR\""; fi
    fi
    if [ "$ok" = 1 ]; then result "PASS check 3: the remote's buttons$([ "$QUICK" = 0 ] && echo ", and the TV's place after a minute away")"
    else result "FAIL check 3: see the lines above"; fi
    snap "after check 3"

    # ---- check 4: stop
    say "Check 4: stop"
    if control stop && wait_state idle 10; then result "PASS check 4: stopped (the TV should show its backdrop: look)"
    else result "FAIL check 4: state=${STATE:-?} error=\"$ERR\""; fi
    snap "after check 4"
  else
    result "SKIP checks 3-4: nothing playing"
  fi
fi

# ---- check 7: Play on TV off, then on again
if [ "$TOGGLE" = 1 ] && [ -n "$TOKEN" ]; then
  say "Check 7: Play on TV off"
  code="$(admin POST /settings --data-urlencode 'body={"castEnabled":false}')"
  say "    settings castEnabled=false -> HTTP $code"
  ok=1
  code="$(call GET /api/cast/status)"
  { [ "$code" = 200 ] && [ "$(field enabled)" = false ]; } || { ok=0; say "    status: HTTP $code $(cat "$TMP/body"), not 200 {\"enabled\":false}"; }
  for path in /api/cast/devices /api/cast/sub; do
    code="$(call GET "$path")"
    [ "$code" = 403 ] || { ok=0; say "    GET $path: HTTP $code, not 403"; }
  done
  for path in /api/cast/play /api/cast/control; do
    code="$(post "$path" '{}')"
    [ "$code" = 403 ] || { ok=0; say "    POST $path: HTTP $code, not 403"; }
  done
  if [ "$ok" = 1 ]; then result "PASS check 7: off, the routes answer 403 and the status {\"enabled\":false} (the TV button: look)"
  else result "FAIL check 7: see above"; fi
  snap "Play on TV off"
  code="$(admin POST /settings --data-urlencode 'body={"castEnabled":true}')"
  say "    settings castEnabled=true -> HTTP $code"
  call GET /api/cast/status >/dev/null
  [ "$(field enabled)" = true ] || say "    Play on TV didn't come back on: turn it on in Admin, Pages"
elif [ "$TOGGLE" = 1 ]; then
  result "SKIP check 7: --toggle needs the admin's password"
else
  result "SKIP check 7: by hand (or --toggle)"
fi

snap "after"
if [ -n "$RXLOG" ] && [ -f "$RXLOG" ]; then
  { printf '\n######## the fake receiver'"'"'s log (%s)\n' "$RXLOG"; cat "$RXLOG"; } >>"$OUT"
fi
{ printf '\n######## results\n'; printf '%s\n' "${RESULTS[@]}"; } >>"$OUT"
say ""
printf '%s\n' "${RESULTS[@]}"
say "Diagnostics: $OUT"
for r in "${RESULTS[@]}"; do case "$r" in FAIL*) exit 1 ;; esac; done
