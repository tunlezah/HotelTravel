#!/usr/bin/env bash
# tools/release/publish.sh - sign a draft release on your own machine and publish it (plan U,
# section 4.9; custody A in the decision log: the keys never leave this machine, CI holds none).
#
#   tools/release/publish.sh [fetch|sign|upload|all] vX.Y.Z [options]
#
#   fetch    (online)  download the draft CI made for the tag, every file of it
#   sign     (offline) check it, remake what can be remade from the tag, sign, verify
#   upload   (online)  put the signed files on the draft, publish it, check what was published,
#                      and with --channel point a channel at it
#   all      the three in a row (the default), asking before anything is published
#
# Options:
#   --key PEM          your encrypted signing key (default: ~/.nomad-keys/<primary>.key.pem, the
#                      first key named in the tag's NomadReleaseKeys.h). The passphrase comes
#                      from NOMAD_KEY_PASSPHRASE or one prompt.
#   --sign-cmd CMD     sign with a hardware token or another tool instead ('... {in} ... {out}',
#                      as tools/nomadfw.py takes it)
#   --rebuild MODE     docker (default), native or none: rebuild the firmware from the tag with
#                      tools/build.sh --release and sign only if CI's files are the same bytes
#   --channel NAME     after publishing, point experimental or stable at this release in
#                      release/channels.json and commit it (pushed when you are on main)
#   --prerelease       publish it as a GitHub pre-release
#   --work DIR         where the files go (default: build/release-<tag> in this repository)
#   --yes              don't ask before publishing
#
# What "sign" checks before it asks for the passphrase, so nothing is signed on CI's word alone:
#   - the tag's NomadReleaseKeys.h has real keys (two at least, never upstream's): the keys the
#     firmware built from this tag trusts, and the ones every signature is checked against
#   - every draft file matches its SHA256SUMS, and build-info.json names the tag's commit
#   - the interface list is the one this tag's own tools/release/ui-assets.sh makes, byte for
#     byte, and the zip holds exactly the files it lists (assemble_site.py check-release)
#   - with --rebuild: every file the build makes (the app images, and the unsigned USB parts:
#     bootloader, partitions, merged images) is the same bytes as your own rebuild
# After signing, every signature is verified against that header, SHA256SUMS is regenerated
# (the .unsigned files out, the signed ones in), and the release is checked the way the Pages
# build will check it. The release is published only after all of that.
#
# The private key is never printed, logged or copied: this script only passes its path to
# tools/nomadfw.py and tools/ui-manifest.py, which never print it either. Don't run this with
# bash -x (it refuses): a trace would show the passphrase.
set -euo pipefail
case "$-" in *x*) echo "publish.sh: refusing to run with xtrace on (it would print the passphrase)" >&2; exit 1 ;; esac
umask 022
here="$(cd "$(dirname "$0")" && pwd)"
tools="$(dirname "$here")"
repo="$(dirname "$tools")"
fwdir="firmware/JcorpNomadProject"
export GH_REPO="${GH_REPO:-tunlezah/travel}"

die() { echo "publish.sh: $*" >&2; exit 1; }
note() { echo "==> $*" >&2; }
py() { python3 -I "$@"; }
assemble() { py "$here/assemble_site.py" "$@"; }

usage() { sed -n '2,29p' "$0" | sed 's/^# \{0,1\}//'; exit "${1:-1}"; }
phase=all
case "${1:-}" in fetch|sign|upload|all) phase="$1"; shift ;; -h|--help|"") usage 0 ;; esac
tag="${1:-}"
[ $# -gt 0 ] && shift
key="" sign_cmd="" rebuild=docker channel="" prerelease=0 work="" yes=0
while [ $# -gt 0 ]; do
  case "$1" in
    --key) key="${2:?}"; shift ;;
    --sign-cmd) sign_cmd="${2:?}"; shift ;;
    --rebuild) rebuild="${2:?}"; shift ;;
    --channel) channel="${2:?}"; shift ;;
    --prerelease) prerelease=1 ;;
    --work) work="${2:?}"; shift ;;
    --yes) yes=1 ;;
    -h|--help) usage 0 ;;
    *) die "unknown option $1 (see --help)" ;;
  esac
  shift
done
[[ "$tag" =~ ^v[0-9]+(\.[0-9]+){1,3}$ ]] || die "give the release tag, like v5.0.1 (numbers only, decision D10)"
v="${tag#v}"
case "$rebuild" in docker|native|none) ;; *) die "--rebuild is docker, native or none" ;; esac
case "$channel" in ""|stable|experimental) ;; *) die "--channel is experimental or stable" ;; esac
[ -z "$key" ] || [ -z "$sign_cmd" ] || die "give --key or --sign-cmd, not both"
work="$(mkdir -p "${work:-$repo/build/release-$tag}" && cd "${work:-$repo/build/release-$tag}" && pwd)"
draft="$work/draft"      # the draft as CI made it, untouched after fetch
out="$work/out"          # what upload sends: the signed files and the new SHA256SUMS
keys="$work/NomadReleaseKeys.h"
asset() { assemble asset "$1" --version "$v" ${2:+--board "$2"}; }
boards=(s3-usba s3-usbc)

# ---------------------------------------------------------------- fetch (online)

do_fetch() {
  command -v gh >/dev/null || die "fetch needs the GitHub CLI (gh), signed in as the repository's owner"
  git -C "$repo" rev-parse -q --verify "refs/tags/$tag" >/dev/null \
    || die "there is no tag $tag here; git fetch --tags first"
  rm -rf "$draft" "$work/previous" && mkdir -p "$draft" "$work/previous"
  note "downloading the draft $tag (every file)"
  gh release view "$tag" --json tagName,isDraft,isPrerelease,publishedAt,createdAt,url > "$work/release.json"
  py -c 'import json, sys; sys.exit(0 if json.load(open(sys.argv[1]))["isDraft"] else 1)' "$work/release.json" \
    || die "$tag is already published; nothing to sign"
  gh release download "$tag" --dir "$draft" --clobber
  # release.json is this script's note of the release, kept beside its files: no asset may take its name
  [ ! -e "$draft/release.json" ] || die "the draft has an asset named release.json; refusing"
  mv "$work/release.json" "$draft/release.json"
  # the latest release published before CI made this draft: CI built the interface list
  # against it, and sign remakes the list the same way
  created="$(py -c 'import json, sys; print(json.load(open(sys.argv[1]))["createdAt"])' "$draft/release.json")"
  assemble previous-ui --into "$work/previous" --before "$created" > "$work/previous.txt"
  note "fetched into $draft ($(find "$draft" -type f | wc -l | tr -d ' ') files)"
}

# ---------------------------------------------------------------- sign (offline)

check_keys() {
  git -C "$repo" show "$tag:$fwdir/NomadReleaseKeys.h" > "$keys" || die "the tag has no $fwdir/NomadReleaseKeys.h"
  # the same check CI runs on a tag: real keys, at least two, none of them upstream's
  py "$tools/updatecfg/scan.py" keys "$keys" "$repo/$fwdir/NomadFirmwareKey.h" --release \
    || die "the tag's NomadReleaseKeys.h can't sign a release (above). Make keys with tools/nomadfw.py keygen and header first"
}

check_draft() {
  [ -f "$draft/release.json" ] || die "nothing fetched yet: run publish.sh fetch $tag (online)"
  note "checking the draft's files against its SHA256SUMS"
  py - "$draft" <<'EOF' || die "the draft's files don't match its SHA256SUMS"
import hashlib, os, sys
d = sys.argv[1]
sums = {}
for line in open(os.path.join(d, "SHA256SUMS")):
    h, name = line.rstrip("\n").split("  ", 1)
    sums[name] = h
have = sorted(n for n in os.listdir(d) if n not in ("SHA256SUMS", "release.json"))
bad = [n for n in have if n not in sums] + [n for n in sums if n not in have]
for n in have:
    if n in sums and hashlib.sha256(open(os.path.join(d, n), "rb").read()).hexdigest() != sums[n]:
        bad.append(n)
for n in bad:
    print("  " + n, file=sys.stderr)
sys.exit(1 if bad else 0)
EOF
  local commit
  commit="$(git -C "$repo" rev-parse "$tag^{commit}")"
  py -c 'import json, sys; sys.exit(0 if json.load(open(sys.argv[1])).get("commit") == sys.argv[2] else 1)' \
    "$draft/build-info.json" "$commit" || die "build-info.json doesn't name $tag's commit $commit"
  assemble check-release --dir "$draft" --tag "$tag" --draft --trust "$keys" >&2 \
    || die "CI's draft doesn't hold together (above)"
}

remake_ui() {
  # the tag's own tools, on the tag's own template, dated as CI dated it
  note "remaking the interface list from $tag"
  rm -rf "$work/src" "$work/ui-rebuild" && mkdir -p "$work/src"
  git -C "$repo" archive "$tag" | tar -x -C "$work/src"
  [ -f "$work/src/tools/release/ui-assets.sh" ] || die "$tag has no tools/release/ui-assets.sh to remake the list with"
  local prev=() p
  p="$(cat "$work/previous.txt" 2>/dev/null || true)"
  if [ -n "$p" ]; then prev=(--previous "$p"); else prev=(--no-previous); fi
  SOURCE_DATE_EPOCH="$(git -C "$repo" log -1 --format=%ct "$tag^{commit}")" \
    bash "$work/src/tools/release/ui-assets.sh" --version "$v" --out "$work/ui-rebuild" "${prev[@]}" \
    > "$work/ui-rebuild.log" 2>&1 || die "the tag's ui-assets.sh failed (see $work/ui-rebuild.log)"
  cmp -s "$work/ui-rebuild/$(asset ui_manifest_unsigned)" "$draft/$(asset ui_manifest_unsigned)" \
    || die "CI's interface list isn't the one $tag makes; refusing to sign it (compare $work/ui-rebuild with $draft)"
  note "the interface list is the same bytes as the tag makes"
}

remake_firmware() {
  if [ "$rebuild" = none ]; then
    note "WARNING: --rebuild none: signing CI's firmware images without rebuilding them"
    return 0
  fi
  note "rebuilding $tag (tools/build.sh --release$([ "$rebuild" = docker ] && echo ' --docker'); this takes a while)"
  local tree="$work/tree"
  git -C "$repo" worktree remove --force "$tree" >/dev/null 2>&1 || rm -rf "$tree"
  git -C "$repo" worktree add --detach "$tree" "$tag" >/dev/null 2>&1 || die "couldn't check out $tag in $tree"
  local args=(--release --board all --out "$work/rebuild" --build-dir "$work/build")
  [ "$rebuild" = docker ] && args+=(--docker)
  GITHUB_REF_NAME="$tag" "$tree/tools/build.sh" "${args[@]}" || die "the rebuild failed"   # the tag it must match
  git -C "$repo" worktree remove --force "$tree" >/dev/null 2>&1 || true
  # every file the build makes must be in the draft with the same hash: the app images that get
  # signed, and the USB parts that never are (bootloader, partitions, merged images)
  py - "$work/rebuild/SHA256SUMS" "$draft/SHA256SUMS" <<'EOF' || die "CI's files differ from your rebuild (above); refusing to sign"
import sys
def read(p):
    return dict(reversed(line.rstrip("\n").split("  ", 1)) for line in open(p) if line.strip())
mine, ci = read(sys.argv[1]), read(sys.argv[2])
bad = [n for n, h in sorted(mine.items()) if ci.get(n) != h]
for n in bad:
    print("  " + n + (" is missing from the draft" if n not in ci else " differs"), file=sys.stderr)
sys.exit(1 if bad else 0)
EOF
  note "every build output is the same bytes as your rebuild"
}

signer_args=()
choose_signer() {
  if [ -n "$sign_cmd" ]; then signer_args=(--sign-cmd "$sign_cmd"); return 0; fi
  if [ -z "$key" ]; then
    local primary
    primary="$(py -c '
import sys
sys.path.insert(0, sys.argv[1])
import nomadfw
print(nomadfw.header_keys(open(sys.argv[2]).read(), sys.argv[2])[0][0])' "$tools" "$keys")"
    key="$HOME/.nomad-keys/$primary.key.pem"
  fi
  [ -f "$key" ] || die "no key at $key (--key PEM, or --sign-cmd)"
  case "$(cd "$(dirname "$key")" && pwd)/" in
    "$repo"/*) die "$key is inside the repository; keep private keys out of it (~/.nomad-keys)" ;;
  esac
  grep -q "ENCRYPTED PRIVATE KEY" "$key" || note "WARNING: $key is not encrypted"
  signer_args=(--key "$key")
}

do_sign() {
  check_keys
  check_draft
  remake_ui
  remake_firmware
  choose_signer
  local pass="${NOMAD_KEY_PASSPHRASE:-}" have_pass="${NOMAD_KEY_PASSPHRASE+set}"
  if [ -n "$key" ] && [ -z "$have_pass" ] && grep -q "ENCRYPTED PRIVATE KEY" "$key"; then
    [ -r /dev/tty ] || die "no terminal to ask for the passphrase: set NOMAD_KEY_PASSPHRASE"
    IFS= read -rs -p "Passphrase for $(basename "$key"): " pass </dev/tty
    echo >&2
  fi
  rm -rf "$out" && mkdir -p "$out"
  local b img
  for b in "${boards[@]}"; do
    img=()
    [ "$rebuild" = none ] || img=(--image "$work/rebuild/$(asset app "$b")")
    note "signing $(asset nomadfw "$b")"
    NOMAD_KEY_PASSPHRASE="$pass" py "$tools/nomadfw.py" sign "$draft/$(asset nomadfw_unsigned "$b")" \
      --out "$out/$(asset nomadfw "$b")" --trust "$keys" ${img[@]+"${img[@]}"} "${signer_args[@]}" >&2 \
      || die "signing $(asset nomadfw "$b") failed"
  done
  note "signing $(asset ui_manifest)"
  NOMAD_KEY_PASSPHRASE="$pass" py "$tools/ui-manifest.py" sign "$draft/$(asset ui_manifest_unsigned)" \
    --out "$out/$(asset ui_manifest)" --trust "$keys" "${signer_args[@]}" >&2 \
    || die "signing the interface list failed"
  pass=""
  note "verifying against the tag's NomadReleaseKeys.h"
  for b in "${boards[@]}"; do
    py "$tools/nomadfw.py" verify "$out/$(asset nomadfw "$b")" --trust "$keys" --board "$b" --version "$v" >&2 \
      || die "$(asset nomadfw "$b") doesn't verify"
  done
  py "$tools/ui-manifest.py" check "$out/$(asset ui_manifest)" --trust "$keys" >&2 \
    || die "the signed interface list doesn't verify"
  # SHA256SUMS: the draft's lines without the .unsigned files, plus the signed ones
  py - "$draft/SHA256SUMS" "$out" <<'EOF'
import hashlib, os, sys
lines = {}
for line in open(sys.argv[1]):
    h, name = line.rstrip("\n").split("  ", 1)
    if not name.endswith(".unsigned"):
        lines[name] = h
for name in os.listdir(sys.argv[2]):
    lines[name] = hashlib.sha256(open(os.path.join(sys.argv[2], name), "rb").read()).hexdigest()
with open(os.path.join(sys.argv[2], "SHA256SUMS"), "w") as f:
    f.writelines("%s  %s\n" % (lines[n], n) for n in sorted(lines))
EOF
  # the release as it will be published, checked as the Pages build will check it
  rm -rf "$work/final" && mkdir -p "$work/final"
  local n
  while read -r _ n; do
    if [ -f "$out/$n" ]; then cp "$out/$n" "$work/final/$n"; else cp "$draft/$n" "$work/final/$n"; fi
  done < "$out/SHA256SUMS"
  cp "$out/SHA256SUMS" "$draft/release.json" "$work/final/"
  assemble check-release --dir "$work/final" --tag "$tag" --draft --trust "$keys" >&2 \
    || die "the signed release fails the site's checks (above)"
  if ! cmp -s "$keys" "$repo/$fwdir/NomadReleaseKeys.h"; then
    assemble check-release --dir "$work/final" --tag "$tag" --draft >/dev/null 2>&1 \
      || note "WARNING: this checkout's NomadReleaseKeys.h doesn't accept these signatures; the Pages build checks against main's"
  fi
  note "signed: $work/final holds the release as it will be published"
}

# ---------------------------------------------------------------- upload (online)

do_upload() {
  [ -f "$work/final/SHA256SUMS" ] || die "nothing signed yet: run publish.sh sign $tag"
  command -v gh >/dev/null || die "upload needs the GitHub CLI (gh)"
  gh release view "$tag" --json isDraft --jq .isDraft | grep -qx true || die "$tag is no longer a draft"
  # --channel ends in a commit: check everything that commit needs before anything is published,
  # so a release is never left published with its channel half moved
  if [ -n "$channel" ]; then
    { git -C "$repo" var GIT_AUTHOR_IDENT && git -C "$repo" var GIT_COMMITTER_IDENT; } >/dev/null 2>&1 \
      || die "--channel commits release/channels.json, but git doesn't know who you are; set user.name and user.email first"
    if ! git -C "$repo" diff --quiet -- release/channels.json || ! git -C "$repo" diff --cached --quiet; then
      die "release/channels.json or the index has uncommitted changes; commit them first, or leave out --channel"
    fi
  fi
  if [ "$yes" = 0 ]; then
    [ -r /dev/tty ] || die "no terminal to confirm on: use --yes"
    local answer
    read -r -p "Publish $tag? Once published, its files can't change. [y/N] " answer </dev/tty
    case "$answer" in y|Y|yes) ;; *) die "not published" ;; esac
  fi
  # every file of the release, as checked: the published release is exactly $work/final
  note "uploading $tag's files"
  local files=() n
  while read -r _ n; do files+=("$work/final/$n"); done < "$work/final/SHA256SUMS"
  gh release upload "$tag" "${files[@]}" "$work/final/SHA256SUMS" --clobber
  for n in $(gh release view "$tag" --json assets --jq '.assets[].name'); do
    case "$n" in *.unsigned) gh release delete-asset "$tag" "$n" --yes ;; esac
  done
  local want got
  want="$(cut -d' ' -f3- "$work/final/SHA256SUMS"; echo SHA256SUMS)"
  got="$(gh release view "$tag" --json assets --jq '.assets[].name')"
  [ "$(sort <<<"$want")" = "$(sort <<<"$got")" ] \
    || die "the draft's files aren't exactly the signed set; not publishing (gh release view $tag)"
  note "publishing $tag"
  local edit=(--draft=false)
  [ "$prerelease" = 1 ] && edit+=(--prerelease)
  gh release edit "$tag" "${edit[@]}" >/dev/null
  # what is now published, checked the way the Pages build will check it
  rm -rf "$work/published"
  assemble fetch --tag "$tag" --into "$work/published" >&2
  assemble check-release --dir "$work/published/$tag" --tag "$tag" --trust "$keys" >&2 \
    || die "the published release fails the site's checks (above); don't point a channel at it"
  note "published: https://github.com/$GH_REPO/releases/tag/$tag"
  [ -n "$channel" ] || { note "no channel moved (release/channels.json; or publish.sh --channel)"; return 0; }
  local cj="$repo/release/channels.json"
  if ! git -C "$repo" diff --quiet -- release/channels.json || ! git -C "$repo" diff --cached --quiet; then
    die "release/channels.json or the index has uncommitted changes; move the channel by hand"
  fi
  assemble set-channel "$cj" "$channel" "$tag" >&2
  git -C "$repo" add release/channels.json
  git -C "$repo" commit -q -m "release: $tag on $channel" -m "Moved by tools/release/publish.sh."
  if [ "$(git -C "$repo" rev-parse --abbrev-ref HEAD)" = main ]; then
    git -C "$repo" push -q origin main && note "pushed: the publish-channels workflow deploys it (about 2 minutes)"
  else
    note "committed on $(git -C "$repo" rev-parse --abbrev-ref HEAD), not main: merge it to main to deploy"
  fi
}

case "$phase" in
  fetch) do_fetch ;;
  sign) do_sign ;;
  upload) do_upload ;;
  all) do_fetch; do_sign; do_upload ;;
esac
