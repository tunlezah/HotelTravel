#!/usr/bin/env bash
# tools/build.sh - build Travel's firmware for one board or both, with the pinned toolchain.
#
#   tools/build.sh [--board s3-usba|s3-usbc|all] [--out DIR] [--build-dir DIR]
#                  [--reproducible | --release] [--docker] [--no-ota] [--expect-channel NAME]
#                  [--define NAME[=NUMBER]]... [--no-profile] [--sketch DIR] [--print-plan]
#
# Modes:
#   (default, "dev")  builds the working tree, incrementally. Fast, for flashing your own unit
#                     (tools/flash-nomad.sh uses it). Includes your git-ignored NomadLocal.h.
#   --reproducible    refuses a dirty tree, builds `git archive HEAD` from scratch (--clean),
#                     and fails unless the outputs are free of build paths and carry the
#                     commit's date and a correct build stamp. CI runs this on every push.
#   --release         --reproducible, plus -DNOMAD_RELEASE=1, no --define/--no-ota/--no-profile,
#                     a numeric version that matches a v* tag on HEAD, and no placeholder
#                     hotspot password in the image.
#   --docker          the same, inside tools/build/Dockerfile (Debian, pinned by digest): the
#                     canonical place to rebuild a release and compare (docs/building-and-verifying.md).
#
# Every download is checked against tools/build/toolchain.lock before arduino-cli runs, and the
# build fails if anything unlisted turns up in the download folder. Outputs, in --out (default
# <repo>/dist), are named nomad-<version>-<board>.*: the app .bin, bootloader, partitions,
# boot_app0.bin, the .elf for crash decoding, merged .bin/.hex, flash_args, an unsigned .nomadfw
# for the owner to sign, build-info.json and SHA256SUMS. Nothing in them depends on the build
# machine's paths or clock: SOURCE_DATE_EPOCH is the commit's time, and -ffile-prefix-map maps
# the toolchain, source and build folders to /toolchain, /nomad and /build.
#
# Environment: NOMAD_TOOLCHAIN (default ~/.cache/nomad-toolchain) holds arduino-cli, its data
# folder and the downloads; SOURCE_DATE_EPOCH overrides the commit time (dev mode only).
set -euo pipefail
umask 022

SELF="$(realpath "${BASH_SOURCE[0]}")"
TOOLS="$(dirname "$SELF")"
REPO="$(dirname "$TOOLS")"
LOCK="$TOOLS/build/toolchain.lock"
SKETCH_REL="firmware/JcorpNomadProject"
FQBN="esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB"
CLI_VERSION="1.5.1"
SLOT_BYTES=3145728

die() { echo "build.sh: $*" >&2; exit 1; }
note() { echo "==> $*" >&2; }

usage() { sed -n '2,8p' "$SELF" | sed 's/^# \{0,1\}//'; exit "${1:-1}"; }

BOARD=all OUT="" BDIR="" MODE=dev DOCKER=0 NO_OTA=0 EXPECT_CHANNEL="" NO_PROFILE=0 PLAN=0
SKETCH_ARG="" INSIDE=""
DEFINES=()
while [ $# -gt 0 ]; do
  case "$1" in
    --board) BOARD="${2:?}"; shift ;;
    --out) OUT="${2:?}"; shift ;;
    --build-dir) BDIR="${2:?}"; shift ;;
    --reproducible) MODE=reproducible ;;
    --release) MODE=release ;;
    --docker) DOCKER=1 ;;
    --no-ota) NO_OTA=1 ;;
    --expect-channel) EXPECT_CHANNEL="${2:?}"; shift ;;
    --define) DEFINES+=("${2:?}"); shift ;;
    --no-profile) NO_PROFILE=1 ;;
    --sketch) SKETCH_ARG="${2:?}"; shift ;;
    --print-plan) PLAN=1 ;;
    --inside-docker) INSIDE="${2:?}"; shift ;;   # internal: the prepared tree, in the container
    -h|--help) usage 0 ;;
    *) die "unknown option $1 (see --help)" ;;
  esac
  shift
done

case "$BOARD" in
  s3-usba|s3-usbc) BOARDS=("$BOARD") ;;
  all) BOARDS=(s3-usba s3-usbc) ;;
  *) die "--board is s3-usba, s3-usbc or all" ;;
esac
# --define takes NAME or NAME=<digits> only, so nothing ever needs quoting or can smuggle a flag
for d in "${DEFINES[@]+"${DEFINES[@]}"}"; do
  [[ "$d" =~ ^[A-Z][A-Z0-9_]{0,63}(=[0-9]{1,10})?$ ]] || die "--define takes NAME or NAME=NUMBER, not '$d'"
done
if [ "$MODE" = release ]; then
  [ ${#DEFINES[@]} -eq 0 ] || die "--release takes no --define (a release is exactly the tagged source)"
  [ "$NO_OTA" = 0 ] || die "--release can't drop OTA (--no-ota)"
  [ "$NO_PROFILE" = 0 ] || die "--release builds only with the pinned profile"
fi
if [ "$MODE" != dev ]; then
  [ -z "$SKETCH_ARG" ] || die "--sketch is for dev builds only"
  [ "$NO_PROFILE" = 0 ] || die "--no-profile is for dev builds only"
fi
[ -n "$EXPECT_CHANNEL" ] && { [[ "$EXPECT_CHANNEL" =~ ^[a-z0-9-]{1,23}$ ]] || die "bad --expect-channel"; }

# A path that goes into a compiler flag must not need quoting: arduino-cli splits build
# properties on spaces, and '=' would confuse -ffile-prefix-map.
safe_path() {
  local p="$1" what="$2"
  [[ "$p" =~ ^/[A-Za-z0-9._/+-]*$ ]] || die "$what ($p) must be a plain absolute path: no spaces, '=', quotes or other special characters"
}

TC="$(realpath -m "${NOMAD_TOOLCHAIN:-$HOME/.cache/nomad-toolchain}")"
if [ -n "$INSIDE" ]; then
  B="$(realpath -m "$BDIR")"
else
  B="$(realpath -m "${BDIR:-$REPO/build/nomad-$MODE}")"
fi
OUT="$(realpath -m "${OUT:-$REPO/dist}")"
safe_path "$TC" "the toolchain folder"
safe_path "$B" "the build folder"
safe_path "$OUT" "the output folder"

# ---------------------------------------------------------------- source, commit and date

# the commit and date come from git on the host, never inside the container (git refuses a
# tree owned by another user, and the container doesn't need git)
if [ -n "$INSIDE" ]; then
  SRC="$(realpath "$INSIDE")"
  COMMIT_FULL="${NOMAD_BUILD_COMMIT:?}"
  COMMIT="${NOMAD_BUILD_COMMIT_SHORT:?}"
  : "${SOURCE_DATE_EPOCH:?}"
else
  git -C "$REPO" rev-parse --git-dir >/dev/null 2>&1 || die "$REPO is not a git checkout"
  COMMIT_FULL="$(git -C "$REPO" rev-parse HEAD)"
  COMMIT="$(git -C "$REPO" rev-parse --short=12 HEAD)"
  DIRTY=""
  [ -z "$(git -C "$REPO" status --porcelain --untracked-files=no)" ] || DIRTY="-dirty"
  if [ "$MODE" != dev ]; then
    [ -z "$DIRTY" ] || die "the tree has uncommitted changes; $MODE builds are of a commit (commit or stash them)"
    [ -z "${SOURCE_DATE_EPOCH:-}" ] || [ "$SOURCE_DATE_EPOCH" = "$(git -C "$REPO" log -1 --format=%ct)" ] \
      || die "$MODE builds take SOURCE_DATE_EPOCH from the commit"
  fi
  COMMIT="$COMMIT$DIRTY"
  SOURCE_DATE_EPOCH="${SOURCE_DATE_EPOCH:-$(git -C "$REPO" log -1 --format=%ct)}"
  if [ "$MODE" = dev ]; then SRC="$REPO"; else SRC="$B/src"; fi
fi
[[ "$SOURCE_DATE_EPOCH" =~ ^[0-9]{1,12}$ ]] || die "SOURCE_DATE_EPOCH must be a number of seconds"
export SOURCE_DATE_EPOCH
safe_path "$SRC" "the source folder"

SKETCH="$SRC/$SKETCH_REL"
if [ -n "$SKETCH_ARG" ]; then
  SKETCH="$(realpath "$SKETCH_ARG")"
  safe_path "$SKETCH" "--sketch"
  [ -f "$SKETCH/$(basename "$SKETCH").ino" ] || die "$SKETCH has no $(basename "$SKETCH").ino"
fi

# the version and default channel, as the source being built says them
config_text() {
  if [ "$MODE" != dev ] && [ -z "$INSIDE" ]; then
    git -C "$REPO" show "HEAD:$SKETCH_REL/NomadUpdateConfig.h"
  else
    cat "$SKETCH/NomadUpdateConfig.h"
  fi
}
VERSION="$(config_text | sed -n 's/^#define NOMAD_FW_VERSION "\(.*\)".*/\1/p' | head -1)"
CHANNEL="$(config_text | sed -n 's/^#define NOMAD_UPDATE_CHANNEL "\(.*\)".*/\1/p' | head -1)"
[ -n "$VERSION" ] || die "no NOMAD_FW_VERSION in NomadUpdateConfig.h"
for d in "${DEFINES[@]+"${DEFINES[@]}"}"; do
  case "$d" in NOMAD_FW_VERSION*|NOMAD_UPDATE_*) die "set the version and update settings in NomadUpdateConfig.h, not with --define";; esac
done
if [ "$MODE" = release ]; then
  [[ "$VERSION" =~ ^[0-9]+(\.[0-9]+){1,3}$ ]] || die "release versions are numbers only (fwCompare reads up to four), not '$VERSION'"
  TAG="${GITHUB_REF_NAME:-}"
  [[ "$TAG" == v* ]] || TAG="$( [ -n "$INSIDE" ] || git -C "$REPO" tag --points-at HEAD --list 'v*' | head -1)"
  if [ -n "$TAG" ] && [ "$TAG" != "v$VERSION" ]; then
    die "the tag is $TAG but NomadUpdateConfig.h says $VERSION"
  fi
fi
if [ -n "$EXPECT_CHANNEL" ] && [ "$CHANNEL" != "$EXPECT_CHANNEL" ]; then
  die "NomadUpdateConfig.h's default channel is '$CHANNEL', expected '$EXPECT_CHANNEL'"
fi

# ---------------------------------------------------------------- flags

# -ffile-prefix-map for the toolchain, source and build folders. GCC tries the maps from the
# last one given to the first, so they go outermost first: when one folder holds another (a
# build folder inside the repo), the inner, longer one comes later and wins.
declare -A MAPTO=( ["$TC"]=/toolchain ["$SRC"]=/nomad ["$B"]=/build )
MAPS=""
while read -r p; do
  [ -n "$p" ] && MAPS="$MAPS -ffile-prefix-map=$p=${MAPTO[$p]}"
done < <(printf '%s\n' "${!MAPTO[@]}" | awk '{ print length($0) "\t" $0 }' | sort -n -k1,1 -s | cut -f2-)
MAPS="${MAPS# }"
DEFS=""
for d in "${DEFINES[@]+"${DEFINES[@]}"}"; do DEFS="$DEFS -D$d"; done
[ "$NO_OTA" = 1 ] && DEFS="$DEFS -DNOMAD_FW_NO_OTA=1"
[ "$MODE" = release ] && DEFS="$DEFS -DNOMAD_RELEASE=1"
DEFS="${DEFS# }"
CLEAN=""
[ "$MODE" != dev ] && CLEAN="--clean"
PROFILE=(--profile nomad)
[ "$NO_PROFILE" = 1 ] && PROFILE=(--fqbn "$FQBN")
# NOMAD_LIBS=dir (unpinned builds): those libraries ahead of the installed ones
[ "$NO_PROFILE" = 1 ] && [ -n "${NOMAD_LIBS:-}" ] && PROFILE+=(--libraries "$NOMAD_LIBS")

flags_for() {   # board -> the extra compiler flags
  local usbc=0
  [ "$1" = s3-usbc ] && usbc=1
  echo "-DLV_CONF_INCLUDE_SIMPLE -I$SKETCH -I$B/gen -DBOARD_USB_C=$usbc${DEFS:+ $DEFS} $MAPS"
}

if [ "$PLAN" = 1 ]; then
  echo "mode        $MODE$([ "$DOCKER" = 1 ] && echo ' (docker)')"
  echo "boards      ${BOARDS[*]}"
  echo "version     $VERSION"
  echo "channel     $CHANNEL"
  echo "commit      $COMMIT ($COMMIT_FULL)"
  echo "date        $SOURCE_DATE_EPOCH"
  echo "toolchain   $TC"
  echo "source      $SRC"
  echo "sketch      $SKETCH"
  echo "build       $B"
  echo "out         $OUT"
  echo "clean       ${CLEAN:-no}"
  echo "profile     $([ "$NO_PROFILE" = 1 ] && echo "none (unpinned)" || echo nomad)"
  for m in $MAPS; do echo "map         $m"; done
  for b in "${BOARDS[@]}"; do echo "flags $b  $(flags_for "$b")"; done
  exit 0
fi

# ---------------------------------------------------------------- docker

if [ "$DOCKER" = 1 ] && [ -z "$INSIDE" ]; then
  command -v docker >/dev/null || die "--docker needs docker"
  [ "$MODE" != dev ] || die "--docker builds a commit: use it with --reproducible or --release"
  mkdir -p "$B" "$OUT" "$TC"
  rm -rf "$B/src" && mkdir -p "$B/src"
  git -C "$REPO" archive HEAD | tar -x -C "$B/src"
  note "building the container (tools/build/Dockerfile)"
  docker build -q -t nomad-build:local "$TOOLS/build" >/dev/null
  args=(--board "$BOARD" "--$MODE" --build-dir /work/build --out /work/out --inside-docker /work/build/src)
  [ -n "$EXPECT_CHANNEL" ] && args+=(--expect-channel "$EXPECT_CHANNEL")
  for d in "${DEFINES[@]+"${DEFINES[@]}"}"; do args+=(--define "$d"); done
  [ "$NO_OTA" = 1 ] && args+=(--no-ota)
  # The host's user, so the files it writes in the mounted folders stay the host's. The
  # toolchain is mounted at /work/toolchain, not /toolchain: a prefix map that changes nothing
  # (/toolchain=/toolchain) makes GCC write the line tables differently (each main source file
  # listed once instead of twice), and the .elf, and so the image's ELF hash, would differ from
  # a native build's.
  docker run --rm --user "$(id -u):$(id -g)" --network bridge \
    -e NOMAD_TOOLCHAIN=/work/toolchain -e HOME=/tmp -e SOURCE_DATE_EPOCH -e GITHUB_REF_NAME \
    -e NOMAD_BUILD_COMMIT="$COMMIT_FULL" -e NOMAD_BUILD_COMMIT_SHORT="$COMMIT" \
    -v "$TC:/work/toolchain" -v "$B:/work/build" -v "$OUT:/work/out" \
    nomad-build:local bash /work/build/src/tools/build.sh "${args[@]}"
  exit $?
fi

# ---------------------------------------------------------------- toolchain

export ARDUINO_DIRECTORIES_DATA="$TC/data" ARDUINO_DIRECTORIES_USER="$TC/user" \
       ARDUINO_BUILD_CACHE_PATH="$B/cache" ARDUINO_UPDATER_ENABLE_NOTIFICATION=false \
       LC_ALL=C TZ=UTC
STAGING="$TC/data/staging"

# every archive in the lock, on disk with exactly its size and hash
fetch_locked() {
  local sha size path url f n
  n=0
  mkdir -p "$STAGING"
  while read -r sha size path url; do
    case "$sha" in ''|'#'*) continue ;; esac
    f="$STAGING/$path"
    n=$((n + 1))
    if [ -f "$f" ] && [ "$(stat -c %s "$f")" = "$size" ] && echo "$sha  $f" | sha256sum -c --status; then
      continue
    fi
    note "fetching $path"
    mkdir -p "$(dirname "$f")"
    curl -sSfL --retry 4 --retry-delay 5 -o "$f.part" "$url" || die "couldn't download $url"
    [ "$(stat -c %s "$f.part")" = "$size" ] || { rm -f "$f.part"; die "$path is not $size bytes"; }
    echo "$sha  $f.part" | sha256sum -c --status || { rm -f "$f.part"; die "$path doesn't match its SHA-256 in the lock"; }
    mv "$f.part" "$f"
  done < "$LOCK"
  [ "$n" -gt 0 ] || die "the lock lists nothing"
}

# after the build: nothing in the download folder that the lock doesn't name, and every
# archive still the bytes the lock names (arduino-cli could have replaced one)
check_staging() {
  local listed found sha path
  listed="$(grep -v '^#' "$LOCK" | awk 'NF { print $3 }' | sort)"
  found="$(cd "$STAGING" && find . -type f ! -name '*.part' | sed 's|^\./||' | sort)"
  if [ "$listed" != "$found" ]; then
    echo "staged but not in the lock:" >&2
    comm -13 <(echo "$listed") <(echo "$found") >&2
    die "arduino-cli downloaded something the lock doesn't pin; review it and run tools/build/lock.py"
  fi
  while read -r sha _ path _; do
    case "$sha" in ''|'#'*) continue ;; esac
    echo "$sha  $STAGING/$path" | sha256sum -c --status || die "$path changed after the build"
  done < "$LOCK"
}

if [ "$NO_PROFILE" = 1 ]; then
  CLI="${ARDUINO_CLI:-$(command -v arduino-cli || true)}"
  [ -x "$CLI" ] || die "--no-profile uses your own arduino-cli (on PATH or ARDUINO_CLI=)"
  unset ARDUINO_DIRECTORIES_DATA ARDUINO_DIRECTORIES_USER
  note "UNPINNED build: your installed core and libraries, not the lock"
else
  fetch_locked
  CLI="$TC/cli-$CLI_VERSION/arduino-cli"
  if [ ! -x "$CLI" ]; then
    mkdir -p "$TC/cli-$CLI_VERSION"
    tar -xzf "$STAGING/cli/arduino-cli_${CLI_VERSION}_Linux_64bit.tar.gz" -C "$TC/cli-$CLI_VERSION" arduino-cli
  fi
  "$CLI" version | grep -q "Version: $CLI_VERSION " || die "$CLI is not arduino-cli $CLI_VERSION"
fi

# ---------------------------------------------------------------- source tree

mkdir -p "$B" "$B/gen" "$OUT"
if [ "$MODE" != dev ] && [ -z "$INSIDE" ]; then
  rm -rf "$B/src" && mkdir -p "$B/src"
  git -C "$REPO" archive HEAD | tar -x -C "$B/src"   # exactly the commit: no stray or ignored files
fi
# the commit, for /api/support and the build stamp: in the build folder, never in the sketch
printf '// written by tools/build.sh\n#define NOMAD_FW_COMMIT "%s"\n' "$COMMIT" > "$B/gen/nomad_build_info.h"
[ -f "$SKETCH/NomadLocal.h" ] && [ "$MODE" = dev ] && \
  note "NomadLocal.h is included (your own hotspot password): never publish this build"

# ---------------------------------------------------------------- build each board

prop() { sed -n "s|^$1=||p" "$2" | head -1; }

rm -f "$OUT"/nomad-*-s3-usb[ac]* "$OUT/boot_app0.bin" "$OUT/build-info.json" "$OUT/SHA256SUMS"
for board in "${BOARDS[@]}"; do
  bp="$B/out-$board"
  flags="$(flags_for "$board")"
  common=("${PROFILE[@]}" --build-path "$bp" --warnings none
          --build-property "compiler.cpp.extra_flags=$flags"
          --build-property "compiler.c.extra_flags=$flags"
          --build-property "compiler.S.extra_flags=$MAPS")
  note "compiling $board ($MODE)"
  # shellcheck disable=SC2086  # $CLEAN is empty or one word
  ( cd "$B" && "$CLI" compile "${common[@]}" $CLEAN "$SKETCH" ) > "$B/compile-$board.log" 2>&1 \
    || { tail -40 "$B/compile-$board.log" >&2; die "compiling $board failed (log: $B/compile-$board.log)"; }
  grep -E "^(Sketch uses|Global variables use)" "$B/compile-$board.log" >&2 || true
  ( cd "$B" && "$CLI" compile "${common[@]}" --show-properties=expanded "$SKETCH" ) > "$B/props-$board.txt" 2>/dev/null
  P="$B/props-$board.txt"
  if [ "$(prop build.flash_mode "$P")" != dio ] || [ "$(prop build.flash_freq "$P")" != 80m ] ||
     [ "$(prop build.flash_size "$P")" != 16MB ] || [ "$(prop build.bootloader_addr "$P")" != 0x0 ]; then
    die "unexpected flash settings in the board definition (want dio, 80m, 16MB, bootloader at 0x0)"
  fi
  PLATFORM="$(prop runtime.platform.path "$P")"
  ESPTOOL="$(prop tools.esptool_py.path "$P")/$(prop tools.esptool_py.cmd "$P")"
  ADDR2LINE="$(prop compiler.path "$P")$(prop compiler.prefix "$P")addr2line"

  n="nomad-$VERSION-$board"
  ino="$bp/$(basename "$SKETCH").ino"
  install -m 0644 "$ino.bin" "$OUT/$n.bin"
  install -m 0644 "$ino.bootloader.bin" "$OUT/$n-bootloader.bin"
  install -m 0644 "$ino.partitions.bin" "$OUT/$n-partitions.bin"
  install -m 0644 "$ino.elf" "$OUT/$n.elf"
  install -m 0644 "$PLATFORM/tools/partitions/boot_app0.bin" "$OUT/boot_app0.bin"
  rm -f "$ino.merged.bin"   # Arduino's is padded to 16 MB: written at 0x0 it wipes FAT and NVS
  parts=(0x0 "$OUT/$n-bootloader.bin" 0x8000 "$OUT/$n-partitions.bin" 0xe000 "$OUT/boot_app0.bin" 0x10000 "$OUT/$n.bin")
  "$ESPTOOL" --chip esp32s3 merge-bin --format raw -o "$OUT/$n-merged.bin" \
    --flash-mode keep --flash-freq keep --flash-size keep "${parts[@]}" >/dev/null
  "$ESPTOOL" --chip esp32s3 merge-bin --format hex -o "$OUT/$n-merged.hex" \
    --flash-mode keep --flash-freq keep --flash-size keep "${parts[@]}" >/dev/null
  printf '%s\n' "--flash-mode dio --flash-freq 80m --flash-size 16MB" \
    "0x0 $n-bootloader.bin" "0x8000 $n-partitions.bin" "0xe000 boot_app0.bin" "0x10000 $n.bin" > "$OUT/$n.flash_args"
  python3 -I "$TOOLS/nomadfw.py" pack --image "$OUT/$n.bin" --out "$OUT/$n.nomadfw.unsigned" --unsigned >/dev/null

  # ---- checks
  size="$(stat -c %s "$OUT/$n.bin")"
  [ "$size" -le "$SLOT_BYTES" ] || die "$board: the image is $size bytes; the slot holds $SLOT_BYTES"
  [ "$size" -le $((SLOT_BYTES * 9 / 10)) ] || note "WARNING: $board uses $((size * 100 / SLOT_BYTES))% of its slot"
  stamp="$(python3 -I "$TOOLS/nomadfw.py" info --json "$OUT/$n.bin" | python3 -I -c '
import json, sys
s = json.load(sys.stdin)["stamps"]
print(len(s), *(s[0][k] or "" for k in ("board", "version", "channel", "commit", "appw")) if s else "")')"
  read -r ns sboard sversion schannel scommit sappw <<<"$stamp"
  [ "$ns" = 1 ] || die "$board: expected one build stamp in the image, found ${ns:-0}"
  if [ "$sboard" != "$board" ] || [ "$sversion" != "$VERSION" ] || [ "$schannel" != "$CHANNEL" ] || [ "$scommit" != "$COMMIT" ]; then
    die "$board: the stamp says $sboard $sversion $schannel $scommit; expected $board $VERSION $CHANNEL $COMMIT"
  fi
  case "$sappw" in
    board) ;;
    builtin) note "$board: the hotspot password is compiled in (NomadLocal.h or --define): keep this build to yourself" ;;
    *) die "$board: the build stamp doesn't say where the hotspot password comes from (no appw)" ;;
  esac
  [ "$(python3 -I "$TOOLS/nomadfw.py" info --json "$OUT/$n.bin" | sed -n 's/.*"elfSha256": "\([0-9a-f]*\)".*/\1/p')" \
    = "$(sha256sum < "$OUT/$n.elf" | cut -d' ' -f1)" ] || die "$board: the image's ELF hash isn't the .elf's"
  # The folders this build controls must not appear in the output. Not $HOME: Espressif's
  # precompiled IDF libraries carry their own build machine's paths
  # (/home/runner/.espressif/..., /home/runner/work/esp32-arduino-lib-builder/...), the same
  # bytes for everyone, and on a GitHub runner $HOME is /home/runner too.
  leaks=0
  for p in "$TC" "$SRC" "$B" "$REPO"; do
    case "$p" in /|/toolchain|/nomad|/build|/tmp) continue ;; esac
    for f in "$OUT/$n.bin" "$OUT/$n.elf"; do
      if grep -aqF "$p/" "$f"; then
        echo "build.sh: $board: $(basename "$f") contains the path $p, e.g.:" >&2
        grep -aoF "$p/" "$f" >/dev/null && LC_ALL=C grep -ao "$p/[[:print:]]\{0,60\}" "$f" | sort -u | head -3 >&2
        leaks=1
      fi
    done
  done
  d1="$(date -u -d "@$SOURCE_DATE_EPOCH" '+%b %e %Y')" d2="$(date -u -d "@$SOURCE_DATE_EPOCH" '+%H:%M:%S')"
  dates=1
  grep -aqF "$d1" "$OUT/$n.bin" && grep -aqF "$d2" "$OUT/$n.bin" || dates=0
  if [ "$MODE" != dev ]; then
    [ "$leaks" = 0 ] || die "$board: build paths leaked into the output (see above)"
    [ "$dates" = 1 ] || die "$board: the image doesn't carry the commit's date ($d1 $d2): SOURCE_DATE_EPOCH wasn't used"
  fi
  # A published build makes each board's own hotspot password (6.1 §4.1, decision R-Q4). The
  # placeholder text is always in the image, as the value the firmware compares against, so
  # the stamp says which kind this is. A "builtin" image would publish someone's password.
  if [ "$MODE" = release ] && [ "$sappw" != board ]; then
    die "$board: a release must make each board's hotspot password, but this image has one compiled in (appw=$sappw)"
  fi
  printf 'ESPTOOL=%q\nADDR2LINE=%q\nPLATFORM=%q\n' "$ESPTOOL" "$ADDR2LINE" "$PLATFORM" > "$B/tools.env"
done

[ "$NO_PROFILE" = 1 ] || check_staging

# ---------------------------------------------------------------- build-info.json and sums

defs_json=("BOARD_USB_C")
for d in "${DEFINES[@]+"${DEFINES[@]}"}"; do defs_json+=("$d"); done
[ "$NO_OTA" = 1 ] && defs_json+=("NOMAD_FW_NO_OTA=1")
[ "$MODE" = release ] && defs_json+=("NOMAD_RELEASE=1")
python3 -I "$TOOLS/build/build_info.py" --out "$OUT" --commit "$COMMIT_FULL" --sde "$SOURCE_DATE_EPOCH" \
  --mode "$MODE" --version "$VERSION" --channel "$CHANNEL" --cli "$CLI_VERSION" --lock "$LOCK" \
  --fqbn "$FQBN" --sketch "$SKETCH" --no-ota "$NO_OTA" --profile "$((1 - NO_PROFILE))" \
  --card-tools "$SRC/SD_Card_Template/Travel-Card-Tools.zip" \
  "${defs_json[@]/#/--define=}" "${BOARDS[@]/#/--board=}"
sums="$(cd "$OUT" && find . -maxdepth 1 -type f ! -name SHA256SUMS ! -name '*.part' -printf '%f\n' | LC_ALL=C sort \
         | xargs sha256sum)"
printf '%s\n' "$sums" > "$OUT/SHA256SUMS"
note "done: $OUT ($(wc -l < "$OUT/SHA256SUMS") files, mode $MODE, commit $COMMIT)"
