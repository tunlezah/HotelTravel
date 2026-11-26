#!/usr/bin/env bash
# tools/release/ui-assets.sh - the interface half of a release: its files as a zip, and the
# unsigned list of them for the owner to sign (plans 6.6 and U, decisions D2, D3 and D10).
#
#   tools/release/ui-assets.sh --version V --out DIR (--previous FILE | --no-previous)
#                              [--template DIR]
#
# Writes DIR/nomad-ui-<V>.zip and DIR/ui-manifest-<V>.txt.unsigned (names from the ASSETS table
# in assemble_site.py). CI's "interface" job runs it on a v* tag for the draft release, and
# publish.sh runs the tag's own copy again on the owner's machine and requires the same bytes,
# so a CI runner can't slip a different file list past the owner's signature.
#
# The list is valid for "experimental stable" (D2): promoting a release needs no re-signing.
# Its build number (D10) is YYYYMMDD01 from the commit's date, or one more than the previous
# release's if that is already as high, so it always rises. --previous is the latest published
# release's signed list (assemble_site.py previous-ui finds it): files that list had and this one
# doesn't are removed from cards (tools/ui-manifest.py --previous), as are those named in
# tools/ui-removed.txt. --min-firmware is V: an interface is installed only on firmware at least
# as new as the release it came with.
#
# Standard library Python only, no network. SOURCE_DATE_EPOCH (default: the commit's time)
# dates the list and the zip, so the output depends only on the tree and these arguments.
set -euo pipefail
umask 022
here="$(cd "$(dirname "$0")" && pwd)"
tools="$(dirname "$here")"
repo="$(dirname "$tools")"

die() { echo "ui-assets: $*" >&2; exit 1; }

version="" out="" previous="" no_previous=0 template="$repo/SD_Card_Template"
while [ $# -gt 0 ]; do
  case "$1" in
    --version) version="${2:?}"; shift ;;
    --out) out="${2:?}"; shift ;;
    --previous) previous="${2:?}"; shift ;;
    --no-previous) no_previous=1 ;;
    --template) template="${2:?}"; shift ;;
    -h|--help) sed -n '2,6p' "$0" | sed 's/^# \{0,1\}//'; exit 0 ;;
    *) die "unknown option $1" ;;
  esac
  shift
done
[[ "$version" =~ ^[0-9]+(\.[0-9]+){1,3}$ ]] || die "--version is numbers only, like 5.0.1 (decision D10)"
[ -n "$out" ] || die "--out DIR is needed"
if [ "$no_previous" = 0 ] && [ -z "$previous" ]; then
  die "say --previous FILE (the latest published release's ui-manifest-<v>.txt) or --no-previous"
fi
[ -z "$previous" ] || [ -f "$previous" ] || die "no $previous"
[ -d "$template" ] || die "no template folder $template"

if [ -z "${SOURCE_DATE_EPOCH:-}" ]; then
  SOURCE_DATE_EPOCH="$(git -C "$repo" log -1 --format=%ct)" || die "set SOURCE_DATE_EPOCH (no git history here)"
fi
[[ "$SOURCE_DATE_EPOCH" =~ ^[0-9]{1,12}$ ]] || die "SOURCE_DATE_EPOCH must be seconds"
export SOURCE_DATE_EPOCH

# the build number: the commit's day, then 01; above the previous list's whatever happens
build="$(python3 -I -c 'import sys, time; print(time.strftime("%Y%m%d", time.gmtime(int(sys.argv[1]))))' \
          "$SOURCE_DATE_EPOCH")01"   # not date -d: the owner may run this on a Mac
if [ -n "$previous" ]; then
  prev_build="$(sed -n 's/^build \([0-9]\{1,10\}\)$/\1/p' "$previous" | head -1)"
  [ -n "$prev_build" ] || die "$previous has no build line"
  [ "$prev_build" -lt "$build" ] || build=$((prev_build + 1))
fi

name() { python3 -I "$here/assemble_site.py" asset "$1" --version "$version"; }
zip_name="$(name ui_zip)"
list_name="$(name ui_manifest_unsigned)"

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
# ui-removed.txt without its comments: ui-manifest.py reads the file as ASCII, and a comment
# may hold other characters (its header has a section sign). The paths themselves must be ASCII.
LC_ALL=C sed 's/#.*//' "$tools/ui-removed.txt" > "$work/removed.txt"
args=(build --template "$template" --channels "experimental stable" --build "$build"
      --version "$version" --min-firmware "$version" --removed "$work/removed.txt"
      --unsigned --copy-files --out "$work/ui")
[ -n "$previous" ] && args+=(--previous "$previous")
python3 -I "$tools/ui-manifest.py" "${args[@]}" >&2
python3 -I "$tools/build/detzip.py" --root "$work/ui/files" --out "$work/$zip_name" >&2
mkdir -p "$out"
mv "$work/$zip_name" "$out/$zip_name"
mv "$work/ui/ui-manifest.txt.unsigned" "$out/$list_name"
echo "ui-assets: $out/$zip_name and $out/$list_name (build $build, version $version)"
