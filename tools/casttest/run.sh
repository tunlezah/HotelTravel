#!/usr/bin/env bash
# Play on TV's Cast sender (docs/play-on-tv.md): NomadCastCore.h on a PC.
#   casttest:  framing against Google's protobuf library (vectors.txt), JSON, messages, statuses,
#              subtitles, and the Session against a scripted receiver in memory
#   casttls:   the same Session over real TLS (mbedTLS 3.6, TLS 1.2 as on the device) to a fake
#              Chromecast in Python (fake_receiver.py, its own protobuf code), start to stop
# Needs a C++17 compiler, python3 and openssl; mbedTLS comes from tools/fwtest/mbedtls.sh.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=1}"
c++ -std=c++17 -Wall -Wextra -Werror -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all \
    -o "$out/casttest" "$here/casttest.cpp"
"$out/casttest" "$here/vectors.txt"

# casttls against fake_receiver.py, over TLS
repo="$(cd "$here/../.." && pwd)"
cache="${NOMAD_FWTEST_CACHE:-$HOME/.cache/nomad-fwtest}"
mkdir -p "$cache"
# shellcheck source=tools/fwtest/mbedtls.sh
. "$repo/tools/fwtest/mbedtls.sh"
c++ -std=c++17 -Wall -Wextra -Werror -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all \
    -isystem "$mb/include" -o "$out/casttls" "$here/casttls.cpp" "$lib"
openssl req -x509 -newkey rsa:2048 -nodes -keyout "$out/key.pem" -out "$out/cert.pem" -days 1 \
    -subj "/CN=fake-chromecast" 2>/dev/null
python3 -I "$here/fake_receiver.py" "$out/cert.pem" "$out/key.pem" "$out/port" &
rx=$!
for _ in $(seq 1 100); do [ -s "$out/port" ] && break; sleep 0.1; done
[ -s "$out/port" ] || { echo "casttest: fake_receiver.py didn't start" >&2; kill "$rx" 2>/dev/null || true; exit 1; }
rc=0
"$out/casttls" "$(cat "$out/port")" || rc=1
wait "$rx" || rc=1
exit "$rc"
