# Building and verifying Travel's firmware

Everything that goes into a firmware build is pinned in the repository, so anyone can rebuild a release and get the same bytes. (New to building Travel? Start with the step-by-step [compiling and installing guide](INSTALL.md).) This page covers:
- building
- checking that a published build matches this source
- building without over-the-air updates, or with your own signing key
- decoding a crash

## Building

```bash
tools/build.sh
```

This builds both boards (USB-A `s3-usba` and USB-C `s3-usbc`) into `dist/`. `--board s3-usba` or `--board s3-usbc` builds one.

The first run downloads arduino-cli, the esp32 core and the libraries (about 1.5 GB, about 7 GB once unpacked) into `~/.cache/nomad-toolchain` (or `$NOMAD_TOOLCHAIN`). Every archive must match the SHA-256 in `tools/build/toolchain.lock` before anything runs, and the build fails if anything the lock doesn't name is downloaded.

| Mode | What it does |
|---|---|
| (default) | Builds your working tree, incrementally. It includes your git-ignored `NomadLocal.h` (your own hotspot password), so **never publish one of these**. |
| `--reproducible` | Builds the committed source (`git archive HEAD`) from scratch. It refuses uncommitted changes and fails unless the output is free of build-machine paths, carries the commit's date, and has a correct build stamp. CI runs this on every push. |
| `--release` | `--reproducible`, plus: no `--define`, `--no-ota` or `--no-profile`, a numeric version that matches the `v*` tag, and an image that makes each board's own hotspot password (`appw=board` in its build stamp), never one with a password compiled in. |
| `--docker` | The same, inside `tools/build/Dockerfile` (Debian, pinned by digest). Use it on macOS, or as a second, independent build. It needs `--reproducible` or `--release`. (On Windows, `tools/build.sh` runs in WSL2 without Docker.) |

The outputs, named `nomad-<version>-<board>…`:

| File | What it is |
|---|---|
| `.bin` | The app image (the OTA slot, at 0x10000) |
| `-bootloader.bin`, `-partitions.bin`, `boot_app0.bin` | The other parts a USB flash writes |
| `.elf` | For decoding crashes. Its SHA-256 equals the `elf` that `/api/support` reports. |
| `-merged.bin` | All four parts in one file, for a **fresh install at 0x0. It erases the settings** (it fills 0x9000–0xDFFF). |
| `-merged.hex` | All four parts in one file that `esptool write-flash` writes **without touching the settings** |
| `.flash_args` | `esptool --chip esp32s3 write-flash @nomad-<v>-<board>.flash_args`, run from `dist/` |
| `.nomadfw.unsigned` | The over-the-air file before signing. The owner signs it (below). A device refuses it as "isn't signed". |
| `build-info.json`, `SHA256SUMS` | What was built, from which commit and toolchain, and the hash of every file |

`tools/flash-nomad.sh [--usbc] firmware/JcorpNomadProject` builds one board this way and flashes it over USB. It writes the four parts and leaves the settings and the card alone.

## Checking a published build against this source

1. `git checkout v1.0.1` (or the release you're checking)
2. `tools/build.sh --release --docker --out /tmp/rebuild`
3. In `/tmp/rebuild`, run `sha256sum -c <the release's SHA256SUMS> --ignore-missing`. Every file it names must match. The signed `.nomadfw` files aren't build outputs, so they aren't in your build's sums.
4. `python3 -I tools/nomadfw.py verify nomad-1.0.1-s3-usba.nomadfw --image /tmp/rebuild/nomad-1.0.1-s3-usba.bin --trust firmware/JcorpNomadProject/NomadReleaseKeys.h` checks that the signed file wraps exactly your build, and that one of the keys in the header signed it.
5. On the device, the admin page's support file (`/api/support`) shows:
   - `elf`, which must equal `sha256sum nomad-1.0.1-s3-usba.elf`
   - `build`, which names the commit

`tools/build/compare-dists.sh A B` compares two output folders. When they differ, it shows where (`cmp -l`) and what `esptool image-info` says about each `.bin`.

**Known differences:**
- The pinned toolchain is for x86-64 Linux, so on a Mac use `--docker`. An Arduino IDE build differs (other toolchain binaries and paths), so it can't be compared.
- A different `SOURCE_DATE_EPOCH` changes the date strings.

## Without over-the-air updates

```bash
tools/build.sh --no-ota
```

This build refuses every uploaded or downloaded firmware file at once, before writing anything. The admin page says it can only be updated over USB. In the Arduino IDE, put `#define NOMAD_FW_NO_OTA 1` at the top of `NomadFirmware.h` instead.

## With your own signing key

A unit only takes over-the-air firmware signed by a key compiled into it (`NomadReleaseKeys.h`). This repository's copy holds Travel's release keys, `tunlezah-2026a` and its offline backup `tunlezah-2026b` (their ids are in the [README](../README.md#moving-a-unit-to-travels-updates)), so a build from this source takes Travel's signed releases. To sign builds of your own instead, replace them with your own keys:

```bash
pip install --require-hashes -r tools/requirements-release.txt
```

```bash
python3 -I tools/nomadfw.py keygen --name me-2026a
```

```bash
python3 -I tools/nomadfw.py keygen --name me-2026b
```

```bash
python3 -I tools/nomadfw.py header --format fw-release --pub me-2026a=$HOME/.nomad-keys/me-2026a.pub.der --pub me-2026b=$HOME/.nomad-keys/me-2026b.pub.der --out firmware/JcorpNomadProject/NomadReleaseKeys.h
```

- **Keys.** The second key is your offline backup. Keep its private half somewhere else. `keygen` asks for a passphrase (at least 16 characters; use a random one from a password manager) and never prints the private key.
- **First flash.** Commit the header, build, and flash once over USB.
- **Signing.** After that, sign each build for upload in the admin page: `python3 -I tools/nomadfw.py sign dist/nomad-<v>-<board>.nomadfw.unsigned --out nomad-<v>-<board>.nomadfw --key ~/.nomad-keys/me-2026a.key.pem`. The passphrase comes from `$NOMAD_KEY_PASSPHRASE` or a prompt.
- **Release builds.** `sign --image <your own rebuild>.bin` refuses unless the file's image is byte-identical to the build you made yourself. That way a compromised CI can't get its image signed.
- **Bench keys.** `keygen --dev fw` makes an unencrypted throwaway key and `NomadFirmwareKeyDev.h` for bench builds (`tools/build.sh --define NOMAD_FW_DEVKEY`). Never commit either.

`nomadfw.py verify` checks a `.nomadfw` exactly as the firmware does, plus the PC-side checks. `nomadfw.py info` shows what an app image says about itself.

## Releasing an interface update

The web interface (everything in `SD_Card_Template` that Travel's updater may write: root files
with an extension, `assets/` and `EmulatorJS/`) is released as a signed list, `ui-manifest.txt`,
next to the files themselves (plan 6.6, decisions D1-D3). Travel checks the list's signature
against the keys compiled into its firmware (`NomadReleaseKeys.h`, the same keys as firmware
updates), then takes each file only if its bytes hash to what the list says.

```bash
python3 -I tools/ui-manifest.py build --template SD_Card_Template --channels "experimental stable" \
    --build 2026120101 --version 1.0.1 --min-firmware 1.0.0 --previous old/ui-manifest.txt \
    --removed tools/ui-removed.txt --unsigned --copy-files --out dist/ui
```

- `--build` must rise with every release (YYYYMMDDNN); Travel refuses an older build unless the
  admin ticks "Allow older builds".
- `--channels` lists the channels the build may be installed from: a release signed for
  `experimental stable` can be promoted without signing it again.
- `--previous` adds every file the last release had and this one doesn't to the list of files
  Travel deletes; `tools/ui-removed.txt` keeps a permanent list of those too.
- `--unsigned` writes `ui-manifest.txt.unsigned`; the owner signs it offline with
  `python3 -I tools/ui-manifest.py sign dist/ui/ui-manifest.txt.unsigned --key KEY.pem
  --trust firmware/JcorpNomadProject/NomadReleaseKeys.h --out dist/ui/ui-manifest.txt`, which
  checks the new signature against the keys the firmware trusts before writing anything.
- `python3 -I tools/ui-manifest.py check FILE` parses a list exactly as Travel does and names the
  key that signed it.

The release scripts (U) put the signed list at `update/v1/<channel>/ui-manifest.txt` on the
project's Pages site, with the files under `update/v1/ui/<version>/`.

## How a release is made

1. Bump `NOMAD_FW_VERSION` in `firmware/JcorpNomadProject/NomadUpdateConfig.h` (numbers only),
   merge it to main, then push an annotated tag `v<that version>`.
2. CI (`.github/workflows/firmware.yml`) runs the host tests, makes `--release` builds of both
   boards, rebuilds them in Docker to check they match byte for byte, makes the interface zip
   and its unsigned list (`tools/release/ui-assets.sh`), and puts it all in a **draft** release.
   CI holds no keys.
3. The owner runs `tools/release/publish.sh v<version> --channel experimental` on their own
   machine. It downloads the draft, rebuilds it in Docker and compares, signs both `.nomadfw`
   files and the interface list offline, verifies everything, publishes the release and points
   the channel at it in `release/channels.json`.
4. That commit to main runs `.github/workflows/publish-channels.yml`, which rebuilds the Pages
   site (`https://tunlezah.github.io/travel/`: the update channels and the flash page) from the
   published releases, checking every signature against `NomadReleaseKeys.h`.

To move a channel by hand (promoting a tested release to stable, or rolling one back), use
`python3 -I tools/release/assemble_site.py set-channel release/channels.json stable v<version>`
and commit the change to main. The full design is in
[security-fixes/U-update-hosting-on-your-repo.md](security-fixes/U-update-hosting-on-your-repo.md).

## Decoding a crash

```bash
python3 -I tools/build/decode-crash.py support.json --elf-dir dist/
```

The support file holds the crashing build's ELF hash, the program counter and the backtrace. This picks the matching `.elf` (every release publishes its own) and prints function names and lines. It needs the toolchain's `addr2line`: run `tools/build.sh` once (it finds it from there), or pass `--addr2line PATH` or set `ADDR2LINE`. Paths print as `/nomad/…`. In gdb, `set substitute-path /nomad <your checkout>` maps them back.

## Changing the toolchain

1. Edit `firmware/JcorpNomadProject/sketch.yaml`.
2. Run `python3 -I tools/build/lock.py`.
3. Review the lock's diff and commit it with the change. Expect every byte of the output to change.

`lock.py` also pins the five tools arduino-cli installs by itself, per arduino-cli version. To move arduino-cli, change `CLI_VERSION` in `tools/build.sh`, add the new version's list to `BUILTIN_TOOLS` in `lock.py`, and run it with `--cli-version <new version>` (its default is 1.5.1).
