#!/usr/bin/env bash
# compare-dists.sh FIRST SECOND - are two tools/build.sh outputs the same bytes?
#
# Exit 0 when every file named in FIRST/SHA256SUMS is in SECOND with the same hash (and each
# folder matches its own sums). Otherwise, for each file that differs: where (cmp -l | head),
# esptool image-info on both for app images, and a hint to use diffoscope on the ELFs.
set -euo pipefail
a="${1:?usage: compare-dists.sh FIRST SECOND}"
b="${2:?usage: compare-dists.sh FIRST SECOND}"
for d in "$a" "$b"; do
  [ -f "$d/SHA256SUMS" ] || { echo "compare-dists: no $d/SHA256SUMS" >&2; exit 2; }
  ( cd "$d" && sha256sum -c --quiet SHA256SUMS ) || { echo "compare-dists: $d doesn't match its own SHA256SUMS" >&2; exit 2; }
done
if cmp -s "$a/SHA256SUMS" "$b/SHA256SUMS"; then
  echo "identical: $(wc -l < "$a/SHA256SUMS") files"
  exit 0
fi
esptool="${ESPTOOL:-}"
here="$(cd "$(dirname "$0")" && pwd)"
for env in "$a/../tools.env" "$b/../tools.env"; do
  # shellcheck source=/dev/null  # written by tools/build.sh: ESPTOOL=...
  [ -z "$esptool" ] && [ -f "$env" ] && esptool="$(. "$env" && echo "${ESPTOOL:-}")"
done
diff <(cut -c67- "$a/SHA256SUMS") <(cut -c67- "$b/SHA256SUMS") >/dev/null || {
  echo "the two outputs don't hold the same files:"
  diff <(cut -c67- "$a/SHA256SUMS") <(cut -c67- "$b/SHA256SUMS") || true
}
while read -r sum name; do
  [ -f "$b/$name" ] || continue
  [ "$(sha256sum < "$b/$name" | cut -d' ' -f1)" = "$sum" ] && continue
  echo "== $name differs ($(cmp -l "$a/$name" "$b/$name" 2>/dev/null | wc -l) bytes; first ones: offset, octal a, octal b)"
  cmp -l "$a/$name" "$b/$name" 2>/dev/null | head -12 || true
  case "$name" in
    *.bin)
      if [ -n "$esptool" ] && [ -x "$esptool" ]; then
        diff <("$esptool" --chip esp32s3 image-info "$a/$name" 2>&1) <("$esptool" --chip esp32s3 image-info "$b/$name" 2>&1) || true
      fi
      python3 -I "$here/../nomadfw.py" info "$a/$name" | grep -E "stamp|elfSha256" || true
      python3 -I "$here/../nomadfw.py" info "$b/$name" | grep -E "stamp|elfSha256" || true ;;
    *.elf) echo "   diffoscope $a/$name $b/$name   shows where in the ELF" ;;
  esac
done < "$a/SHA256SUMS"
exit 1
