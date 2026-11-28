# Compiling and installing Travel: the complete guide

This guide takes you from nothing to a working Travel unit: what to buy, how to compile the firmware
(or skip compiling), how to put it on the board, how to set up the microSD card, and what to do
the first time it starts. It also covers updating later and fixing the usual problems.

It is written for this fork, [tunlezah/travel](https://github.com/tunlezah/travel), and was last
checked against its source on 2026-11-28 (firmware 1.0.1; before 1.0.0 this fork's builds called themselves 5.0.1). In
the build check on 2026-11-27, both the pinned build
(`tools/build.sh`) and an Arduino-IDE-style build (plain `arduino-cli` with the same core and
library versions) compiled cleanly in that check. The flashing steps follow the repository's own
scripts and esptool's documentation but were not run against a board in that check.

If you only want to check that a published build matches this source, or sign your own builds,
read [building-and-verifying.md](building-and-verifying.md) instead. This guide links to it
where it matters.

---

## Contents

1. [Pick your route](#1-pick-your-route)
2. [What you need](#2-what-you-need)
3. [Route A: flash a prebuilt firmware from your browser (no compiling)](#3-route-a-flash-a-prebuilt-firmware-from-your-browser-no-compiling)
4. [Get the source code](#4-get-the-source-code)
5. [Route B: compile with `tools/build.sh` (recommended)](#5-route-b-compile-with-toolsbuildsh-recommended)
6. [Route C: compile with the Arduino IDE](#6-route-c-compile-with-the-arduino-ide)
7. [Flash the firmware onto the board](#7-flash-the-firmware-onto-the-board)
8. [Prepare the microSD card](#8-prepare-the-microsd-card)
9. [First start](#9-first-start)
10. [Updating later](#10-updating-later)
11. [Troubleshooting](#11-troubleshooting)
12. [For contributors: running the tests](#12-for-contributors-running-the-tests)
13. [Reference](#13-reference)

---

## 1. Pick your route

There are three ways to get firmware onto the board. They all end the same way: a board running
Travel and a microSD card with Travel's web interface on it.

| You want to... | Use | Needs | Section |
|---|---|---|---|
| Get a working unit without compiling anything | **Route A**: the browser flasher (or a release's files with esptool) | Chrome or Edge on a computer, or Chrome on Android | [3](#3-route-a-flash-a-prebuilt-firmware-from-your-browser-no-compiling) |
| Compile this fork's firmware yourself (recommended for building) | **Route B**: `tools/build.sh` | Linux x86-64, or Windows with WSL2, or macOS with Docker. About 7 GB of free disk space. | [5](#5-route-b-compile-with-toolsbuildsh-recommended) |
| Compile in a graphical editor you already know | **Route C**: Arduino IDE 2 | Windows, macOS or Linux | [6](#6-route-c-compile-with-the-arduino-ide) |

Then, whatever the route: [flash it](#7-flash-the-firmware-onto-the-board) (Route A does this
for you), [prepare the card](#8-prepare-the-microsd-card) and do the
[first start](#9-first-start).

> **Prebuilt, signed firmware is on the [Releases page](https://github.com/tunlezah/travel/releases)
> and the browser flasher, [tunlezah.github.io/travel/flash](https://tunlezah.github.io/travel/flash/).**
> Travel's first releases (1.0.0 and 1.0.1) came out on 28 November 2026, on the **experimental**
> update channel; nothing is on stable yet ([10.1](#101-firmware)). A unit running firmware from
> anywhere else, or a Travel build from before 1.0.0, moves to this fork's updates with one USB
> flash ([README: Moving a unit to Travel's updates](../README.md#moving-a-unit-to-travels-updates)).

**Route B or Route C?** Both compile the same source with the same versions. Route B downloads
and checks the exact toolchain for you, builds both board variants, and produces every file you
might need (including one-file images for a fresh install). Route C is friendlier if you have
never used a terminal, but you set the versions and board options by hand, and that is where
most failed builds come from. Builds from Route C work but are not byte-identical to Route B's.

---

## 2. What you need

### Hardware

| Part | Notes |
|---|---|
| **The board.** One of: | Travel is built for these two Waveshare boards only. Both have an ESP32-S3 with 16 MB of flash and octal PSRAM, a 1.47" 172x320 screen and a microSD slot. |
| &nbsp;&nbsp;Waveshare **ESP32-S3-LCD-1.47** (USB-A plug) | Build name `s3-usba`. Screen backlight on GPIO 48. The default. |
| &nbsp;&nbsp;Waveshare **ESP32-S3-LCD-1.47B** (USB-C socket) | Build name `s3-usbc`. Screen backlight on GPIO 46. |
| **A microSD card** | 16 to 128 GB recommended, up to 2 TB works. exFAT, FAT32 or FAT16. |
| **A computer** | To compile and flash. See the routes above for what each needs. |
| **A USB cable that carries data** (USB-C board) | Many cheap cables are power-only and the computer will never see the board. The USB-A board plugs straight into a USB-A port; a short USB-A extension cable makes it easier to reach. |
| **SD card reader** | To set up the card from your computer. (Travel's own USB mode can do this later, see [10.3](#103-reaching-the-card-without-taking-it-out).) |
| Optional: microSD extender, 3D-printed case | A microSD extender makes the card easier to reach inside a case. The `case/` folder has one bottom for both boards and a top for each. |

Drawings and a 3D model of both boards are on [Waveshare's wiki](https://www.waveshare.com/wiki/ESP32-S3-LCD-1.47).

### Which board do I have?

Look at the plug. A full-size **USB-A** plug (like a thumb drive) is the **1.47**, build
`s3-usba`. A **USB-C** socket is the **1.47B**, build `s3-usbc`.

For Travel, the two boards differ only in which pin drives the screen backlight (the 1.47B also
has a motion sensor and a battery connector, which Travel doesn't use). Flashing the wrong build is
harmless: the board boots, the hotspot works, but the **screen stays dark**. Flash the other
build and it lights up. Travel's over-the-air updater refuses a file built for the other board.

---

## 3. Route A: flash a prebuilt firmware from your browser (no compiling)

The flash page writes the latest release on the experimental channel (the page names it).

1. Use **Chrome or Edge on a computer**, or **Chrome on Android**. Firefox and Safari can't do
   this, because they don't support Web Serial.
2. Open the flasher: **[tunlezah.github.io/travel/flash](https://tunlezah.github.io/travel/flash/)**.
3. Put the board in download mode (see [7.1](#71-put-the-board-in-download-mode)) and plug it in.
4. Pick **USB-A** or **USB-C** to match your board, choose **Install**, and pick the serial port
   the browser offers.
5. On a board that already runs Travel, leave **Erase device unticked**. That keeps the settings
   stored on the board (admin password, WiFi Mode network). The hotspot's name and password are
   on the card, so they stay either way. On a brand-new board it doesn't matter.
6. Wait for it to finish (under a minute). If you put the board in download mode with the BOOT
   button, unplug it and plug it back in to start Travel. Then go on to
   [8. Prepare the microSD card](#8-prepare-the-microsd-card).

**No Chrome or Edge?** Download your board's files from the
[Releases page](https://github.com/tunlezah/travel/releases) and flash them with esptool
([7.4](#74-option-2-esptool-by-hand-any-os)). The flash page lists the same esptool command.

---

## 4. Get the source code

You need this for Routes B and C, and for the card's web interface in every route.

```bash
git clone https://github.com/tunlezah/travel.git
cd travel
```

No git? On the repository page choose **Code → Download ZIP** and unzip it. Route B needs a git
checkout, though (it reads the commit and date from git), so install git for that route.

**Put it in a folder whose path has no spaces or special characters.** `tools/build.sh` refuses
paths containing spaces, quotes, `=` and similar, because they would end up inside compiler
flags. `/home/sam/src/travel` is fine; `/home/sam/My Projects/travel` is not. The same applies to
your home folder, since the toolchain is stored under it (set `NOMAD_TOOLCHAIN` to a plain path
if your home folder has a space in it).

To update your copy later: `git pull`.

What's where:

| Folder | What it is |
|---|---|
| `firmware/JcorpNomadProject/` | The firmware (an Arduino sketch). `JcorpNomadProject.ino` is the main file. |
| `SD_Card_Template/` | The web interface and the folder layout. Everything in it goes onto the card. |
| `tools/build.sh` | The pinned build script (Route B). |
| `tools/flash-nomad.sh` | Builds and flashes in one go (Linux). |
| `tools/build/` | The toolchain lock, the Docker image and build helpers. |
| `tools/card-tools/` | Travel Card Tools: fills and checks a card. A copy ships on every card as `Travel-Card-Tools.zip`. |
| `case/` | 3D-printable case files. |

---

## 5. Route B: compile with `tools/build.sh` (recommended)

`tools/build.sh` downloads one exact toolchain and builds with it:

- arduino-cli **1.5.1**
- the Espressif **esp32 board package 3.3.3**, with its compilers and esptool **5.1.0**
- the libraries **ArduinoJson 7.3.0**, **Async TCP 3.6.0** (by ESP32Async), **lvgl 8.3.10** and **SdFat 2.3.0**

Every download is checked against the SHA-256 in `tools/build/toolchain.lock` before anything
runs, and the build fails if anything else is downloaded. ESP Async WebServer 3.12.1 is not
downloaded: a patched copy lives in the firmware itself
(`firmware/JcorpNomadProject/src/AsyncWebServer`).

**The pinned toolchain is for x86-64 Linux.** On Windows, run it inside WSL2. On macOS, run it
inside Docker. On ARM Linux (a Raspberry Pi, for example) use Route C, or see the note in
[5.3](#53-macos-docker).

### 5.1 Linux (native)

**Prerequisites.** bash, git, curl, python3 and the usual GNU tools (coreutils, tar, sed, awk,
grep). Python packages are not needed for building. Most desktop distributions already have all
of them. If not:

```bash
# Debian, Ubuntu, Mint, Pop!_OS
sudo apt update && sudo apt install -y git curl python3 ca-certificates
# Fedora
sudo dnf install -y git curl python3
# Arch
sudo pacman -S --needed git curl python
```

**Disk space.** The first run downloads about 1.5 GB into `~/.cache/nomad-toolchain`, which
grows to **about 7 GB** once unpacked. Each board's build folder adds about 125 MB. Later runs
reuse all of it.

**Build:**

```bash
cd travel
tools/build.sh                      # both boards
tools/build.sh --board s3-usba      # only the USB-A board (1.47)
tools/build.sh --board s3-usbc      # only the USB-C board (1.47B)
```

What you will see on the first run (trimmed):

```text
==> fetching cli/arduino-cli_1.5.1_Linux_64bit.tar.gz
==> fetching packages/esp32-3.3.3.zip
...
==> fetching libraries/SdFat-2.3.0.zip
==> compiling s3-usba (dev)
Sketch uses 2142743 bytes (68%) of program storage space. Maximum is 3145728 bytes.
Global variables use 140664 bytes (42%) of dynamic memory, leaving 187016 bytes for local variables. Maximum is 327680 bytes.
==> done: /home/you/travel/dist (10 files, mode dev, commit 67f41fc1f298)
```

On a 4-core machine with a fast connection the first run took about 4.5 minutes for one board.
On a slow connection the downloads dominate. Later builds only recompile what changed.

The files land in `dist/`. Section [5.6](#56-what-the-build-produces) explains them; for
flashing you only need the four listed in [7.4](#74-option-2-esptool-by-hand-any-os).

`tools/build.sh` always hides compiler warnings. With warnings on (in the Arduino IDE, say), one
is expected and harmless:

- `Hotspot password is still the CHANGEBEFORECOMPILE placeholder`: the board will make its own
  random hotspot password on first start (see [5.5](#55-optional-your-own-hotspot-password-and-name)).

**Next:** [7. Flash the firmware](#7-flash-the-firmware-onto-the-board). On Linux,
`tools/flash-nomad.sh` builds and flashes in one step ([7.3](#73-option-1-toolsflash-nomadsh-linux-builds-and-flashes)).

### 5.2 Windows (WSL2)

The build script needs Linux. WSL2 gives Windows 10 and 11 a real Linux, and the build runs in
it natively, with no Docker needed.

1. Open **PowerShell as administrator** and run `wsl --install -d Ubuntu`. Restart when asked,
   then open **Ubuntu** from the Start menu and create a Linux user name and password.
2. In the Ubuntu window:
   ```bash
   sudo apt update && sudo apt install -y git curl python3 ca-certificates
   cd ~
   git clone https://github.com/tunlezah/travel.git
   cd travel
   tools/build.sh --board s3-usba     # or s3-usbc
   ```
   **Clone inside the Linux home folder (`~`), not under `/mnt/c/...`.** Windows folders are
   much slower from WSL, and paths like `/mnt/c/Users/First Last/` contain a space, which the
   script refuses.
3. The outputs are in `~/travel/dist`. From Windows, open them in Explorer at
   `\\wsl$\Ubuntu\home\<your-linux-user>\travel\dist` (or type `explorer.exe dist` in the Ubuntu
   window).
4. Flash from the Windows side with esptool ([7.4](#74-option-2-esptool-by-hand-any-os)) or in
   the browser ([7.6](#76-option-4-in-the-browser-with-your-own-build)). A USB device isn't
   visible inside WSL2 unless you attach it with
   [usbipd-win](https://learn.microsoft.com/windows/wsl/connect-usb), so flashing from Windows
   is simpler.

### 5.3 macOS (Docker)

The script's toolchain is Linux-only, so on a Mac it builds inside a Linux container
(`tools/build/Dockerfile`, Debian pinned by digest).

**What's different about Docker builds:**

- They build the **last commit** (`git archive HEAD`), not your working folder. Commit your
  changes first; the script refuses to run with uncommitted changes to tracked files.
- `--docker` only works together with `--reproducible` (or `--release`).
- Your git-ignored `NomadLocal.h` is **not** included, so a Docker build always uses the
  generated per-board hotspot password ([5.5](#55-optional-your-own-hotspot-password-and-name)).

**Prerequisites:**

1. [Docker Desktop](https://www.docker.com/products/docker-desktop/) (or another Docker engine),
   running.
2. Homebrew's bash and GNU coreutils. macOS ships bash 3.2, and the script needs bash 4 or
   newer and GNU `realpath -m`, even before it starts the container:
   ```bash
   brew install bash coreutils git
   export PATH="$(brew --prefix coreutils)/libexec/gnubin:$PATH"   # add to ~/.zshrc to keep it
   ```
3. **Apple silicon (M1 and later):** the pinned compilers are x86-64 Linux programs. Tell
   Docker to run the container as x86-64 (Docker Desktop: Settings → General → turn on
   "Use Rosetta for x86_64/amd64 emulation" to make it faster):
   ```bash
   export DOCKER_DEFAULT_PLATFORM=linux/amd64
   ```

**Build:**

```bash
git clone https://github.com/tunlezah/travel.git
cd travel
tools/build.sh --reproducible --docker --board s3-usba    # or s3-usbc, or leave --board out for both
```

The outputs are in `dist/`. Flash them with esptool ([7.4](#74-option-2-esptool-by-hand-any-os))
or in the browser ([7.6](#76-option-4-in-the-browser-with-your-own-build)).

> The Docker route has not been tested on a Mac yet. The bash, coreutils and platform notes
> above come from what the script uses. If it fails for you, Route C is the fallback.

On **ARM Linux** the same Docker route works only where x86-64 emulation is set up (binfmt and
QEMU). It's usually simpler to use Route C, or `tools/build.sh --no-profile` with your own
arduino-cli and the versions above installed (an unpinned build that still passes the right
compiler flags).

### 5.4 Build options

| Option | What it does |
|---|---|
| `--board s3-usba` / `s3-usbc` / `all` | Which board to build. Default `all`. |
| `--out DIR` | Where the outputs go. Default `dist/` in the repository. **The script deletes earlier Travel outputs in that folder first.** |
| `--build-dir DIR` | Where the intermediate files go. Default `build/nomad-<mode>/`. |
| *(no mode)* | A "dev" build of your working folder, incremental and fast. Includes `NomadLocal.h`. Never publish one of these. |
| `--reproducible` | Builds the committed source from scratch, refuses uncommitted changes, and checks that the output carries no build-machine paths. CI runs this on every push. |
| `--release` | `--reproducible` plus the release checks. For the owner's releases. |
| `--docker` | Builds inside the pinned container. Needs `--reproducible` or `--release`. |
| `--no-ota` | Firmware that refuses all over-the-air updates; USB only. |
| `--define NAME[=NUMBER]` | Adds a `-D` compiler define. Not allowed with `--release`. |
| `--no-profile` | Uses your own arduino-cli, core and libraries instead of the pinned ones. Unpinned; dev builds only. |
| `--sketch DIR` | Builds another copy of the sketch. Dev builds only. |
| `--expect-channel NAME` | Fails unless `NomadUpdateConfig.h`'s default update channel is `NAME` (CI uses it). |
| `--print-plan` | Shows what it would do, without building. |
| `NOMAD_TOOLCHAIN=DIR` (environment) | Where the toolchain is kept. Default `~/.cache/nomad-toolchain`. |

[building-and-verifying.md](building-and-verifying.md) has the details on the reproducible,
release and no-OTA modes.

### 5.5 Optional: your own hotspot password and name

You don't need to do anything here. A build from this repository's source, by default, makes
**its own random hotspot password** the first time a board starts (12 letters in three groups,
like `kmpx-rtqe-wnab`), keeps it in the board's memory (so swapping cards doesn't change it), and
shows it on the screen with a QR code.

If you'd rather compile in a password of your own, create
`firmware/JcorpNomadProject/NomadLocal.h` (git ignores it, so it can't be committed by
accident):

```c
// firmware/JcorpNomadProject/NomadLocal.h
#define NOMAD_DEFAULT_AP_PASSWORD "your-password-here"   // 8 to 63 characters
// #define NOMAD_DEFAULT_AP_SSID "MyTravel"              // optional, 1 to 32 bytes; default "Travel"
```

- It's the starting value only. A card that already holds its own hotspot settings keeps them,
  and the admin can change the password and name later.
- It's stored as plain text inside the firmware, so anyone with a copy of your `.bin` can read
  it. Don't share builds made with it.
- It's used by dev builds (`tools/build.sh` without a mode, `tools/flash-nomad.sh`) and the
  Arduino IDE. Reproducible, release and Docker builds leave it out on purpose.
- A wrong length stops the build with `NOMAD_DEFAULT_AP_PASSWORD must be 8 to 63 characters`.

### 5.6 What the build produces

All in `dist/` (or `--out`), named `nomad-<version>-<board>…`, for example `nomad-1.0.1-s3-usba.bin`:

| File | Use it for |
|---|---|
| `nomad-…-bootloader.bin` | Flash at `0x0` |
| `nomad-…-partitions.bin` | Flash at `0x8000` |
| `boot_app0.bin` | Flash at `0xe000` |
| `nomad-….bin` | The app. Flash at `0x10000`. |
| `nomad-….flash_args` | Those four addresses and files, for `esptool … write-flash @file`, run from `dist/` |
| `nomad-…-merged.bin` | All four in one file, for a **fresh install** at `0x0`. **It wipes the board's settings.** |
| `nomad-…-merged.hex` | All four in one file that esptool writes **without** touching the settings |
| `nomad-….elf` | Keep it: it turns a crash report into function names ([11](#11-troubleshooting)) |
| `nomad-….nomadfw.unsigned` | The over-the-air update file before signing. Travel refuses it until it's signed. |
| `build-info.json`, `SHA256SUMS` | What was built from which commit and toolchain, and every file's hash |

---

## 6. Route C: compile with the Arduino IDE

This compiles the same source with the same versions as Route B, set by hand. An
`arduino-cli` build set up exactly as below (the same engine the IDE uses) compiles cleanly.

### 6.1 Install the IDE and the ESP32 board package

1. Install **Arduino IDE 2** from [arduino.cc/en/software](https://www.arduino.cc/en/software).
2. **File → Preferences** (macOS: **Arduino IDE → Settings**). In **Additional boards manager
   URLs** add:
   ```
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```
3. **Tools → Board → Boards Manager**, search **esp32**, find **esp32 by Espressif Systems**,
   pick version **3.3.3** in the drop-down and install it. Not the newest one: exactly 3.3.3.
   If a different version is installed, pick 3.3.3 and install over it.

### 6.2 Install the four libraries, exact versions

**Tools → Manage Libraries…** For each one, search, check the **author**, pick the
**version** in the drop-down, then **Install**. If the IDE offers to install dependencies, choose
**Install without dependencies** (none are needed).

| Library (as listed) | Author | Version |
|---|---|---|
| **ArduinoJson** | Benoit Blanchon | **7.3.0** |
| **Async TCP** | ESP32Async | **3.6.0** |
| **lvgl** | kisvegabor / LVGL | **8.3.10** (not 9.x) |
| **SdFat** | Bill Greiman | **2.3.0** (not "SdFat - Adafruit Fork") |

Watch for look-alikes: there are several "AsyncTCP" libraries by other authors, and an
Adafruit fork of SdFat. Only the ones above work.

**You don't need ESP Async WebServer.** Travel carries its own patched copy (3.12.1, in
`src/AsyncWebServer`). Older versions of these instructions asked for the library (3.7.1). A
copy left installed from an earlier Travel build is ignored: a test build with 3.7.1 installed
came out identical.

You don't need to copy `lv_conf.h` anywhere: the esp32 3.3.3 package puts the sketch folder on
the include path, so LVGL finds `firmware/JcorpNomadProject/lv_conf.h` by itself.

### 6.3 Open the sketch and set the board options

1. **File → Open…** and open `firmware/JcorpNomadProject/JcorpNomadProject.ino`. The other files
   in the folder open as tabs. Keep the folder name as it is: the Arduino IDE needs the folder
   and the `.ino` to have the same name.
2. **Tools → Board → esp32 → ESP32S3 Dev Module.**
3. Set these in the **Tools** menu. Leave everything else at its default.

| Tools menu item | Set to | Default (wrong for Travel) |
|---|---|---|
| **USB CDC On Boot** | **Enabled** | Disabled |
| **Flash Size** | **16MB (128Mb)** | 4MB (32Mb) |
| **PSRAM** | **OPI PSRAM** | Disabled |
| **Partition Scheme** | **16M Flash (3MB APP/9.9MB FATFS)** | Default 4MB with spiffs |
| Erase All Flash Before Sketch Upload | Disabled (leave it). Enabled wipes the settings on every upload. | Disabled |

Defaults that stay as they are: CPU Frequency 240MHz (WiFi), Flash Mode QIO 80MHz, USB Mode
Hardware CDC and JTAG, Upload Mode UART0 / Hardware CDC, Upload Speed 921600, Arduino Runs On
Core 1, Events Run On Core 1, Core Debug Level None.

These match the build script's board setting:
`esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB`.

### 6.4 Choose the board variant

Open the **NomadScreen.h** tab and find:

```c
#ifndef BOARD_USB_C
#define BOARD_USB_C 0
#endif
```

- USB-A board (1.47): leave it at **0**.
- USB-C board (1.47B): change it to **1**.

It has to be changed **in `NomadScreen.h`**. A `#define` in the `.ino` doesn't reach
`NomadScreen.cpp`, and the board would boot with a dark screen.

### 6.5 Optional: hotspot password

Same as Route B: create `NomadLocal.h` next to the `.ino`
([5.5](#55-optional-your-own-hotspot-password-and-name)). Without it, the board makes its own.

### 6.6 Compile and upload

1. **Sketch → Verify/Compile** (the check-mark button). The first compile takes several minutes.
   It should end with `Sketch uses 21xxxxx bytes (68%) of program storage space. Maximum is 3145728 bytes.`
   A different maximum (1310720, for example) means the partition scheme or flash size is wrong.
2. Put the board in download mode ([7.1](#71-put-the-board-in-download-mode)) and plug it in.
3. **Tools → Port**: choose the board's port ([7.2](#72-find-the-serial-port)).
4. **Sketch → Upload** (the arrow button). The upload writes the bootloader, partition table,
   `boot_app0` and the app, and leaves the settings alone.
5. If the screen stays on a blank or boot-loader state after "Hard resetting via RTS pin...",
   unplug the board and plug it back in (see [7.1](#71-put-the-board-in-download-mode)).

Then go on to [8. Prepare the microSD card](#8-prepare-the-microsd-card).

---

## 7. Flash the firmware onto the board

### 7.1 Put the board in download mode

The ESP32-S3 has to be in its ROM download mode to accept new firmware. Ways to get there:

- **A new board, or one running other firmware:** hold the **BOOT** button, plug the board into
  the computer, then let go. The screen stays dark; that's normal in download mode.
- **A unit that's running Travel:** admin panel → **Device** → **Power** → **Flash mode**. Travel
  restarts into download mode without unplugging.
- **A running unit, on Linux with `tools/flash-nomad.sh` or esptool:** usually nothing. esptool
  resets the board into download mode over USB by itself (`--before default-reset`). If it can't
  connect, use one of the two ways above.

Don't confuse this with Travel's BOOT-button features. Holding BOOT *while plugging in* is
download mode; holding BOOT for 10 seconds *after* the main screen shows is the admin password
reset ([9](#9-first-start)).

After a manual download mode (BOOT button), the board may stay in the boot loader after
flashing. Unplug it and plug it back in to start Travel.

### 7.2 Find the serial port

The board's USB shows up as USB ID `303a:1001` ("USB JTAG/serial debug unit").

| OS | Port looks like | How to find it |
|---|---|---|
| Linux | `/dev/ttyACM0` | `ls /dev/ttyACM*` before and after plugging in, or `dmesg \| tail` |
| macOS | `/dev/cu.usbmodem1101` | `ls /dev/cu.usbmodem*` |
| Windows | `COM3`, `COM5`... | Device Manager → **Ports (COM & LPT)** → "USB Serial Device (COMn)". Windows 10 and 11 need no driver. |

The port number can change after a reset (`ttyACM0` becomes `ttyACM1`). Look again if a command
says the port doesn't exist.

**Linux: permission to use the port.** If you get `Permission denied` on `/dev/ttyACM0`, add
yourself to the serial group, then log out and back in:

```bash
sudo usermod -aG dialout "$USER"     # Debian, Ubuntu, Fedora
sudo usermod -aG uucp "$USER"        # Arch, Manjaro
```

### 7.3 Option 1: `tools/flash-nomad.sh` (Linux, builds and flashes)

The quickest loop on Linux. It runs a dev build of one board, finds the port by its USB ID, and
flashes the four app files, **keeping the settings and the card untouched**:

```bash
tools/flash-nomad.sh firmware/JcorpNomadProject            # USB-A board (1.47)
tools/flash-nomad.sh --usbc firmware/JcorpNomadProject     # USB-C board (1.47B)
tools/flash-nomad.sh firmware/JcorpNomadProject "" /dev/ttyACM1   # name the port yourself
```

- Its build goes in `firmware/JcorpNomadProject/build/` (git ignores it) and the files in
  `firmware/JcorpNomadProject/build/dist/`.
- It uses the pinned toolchain's esptool and resets with `--after watchdog-reset`, so the board
  restarts into Travel without a replug.
- It finds the port with `udevadm` before it builds, and stops with "no Espressif device found"
  if no board is plugged in. At the end it waits up to 100 seconds for the hotspot to
  come back, using NetworkManager (`nmcli`). It looks for the build's default hotspot name:
  `NOMAD_DEFAULT_AP_SSID` from your `NomadLocal.h` if it sets one, otherwise `Travel` (from
  `NomadBrand.h`). If your card gives the hotspot its own name, run it with
  `NOMAD_AP_SSID="that name"`; `NOMAD_AP_SSID=` skips the wait. Without NetworkManager or WiFi
  it doesn't wait: check the board's screen. Either way, a flash that worked exits 0.

### 7.4 Option 2: esptool by hand (any OS)

Use this on Windows and macOS, or with files from a Docker build or a GitHub release.

**Get esptool 5.** On Linux after a Route B build, it's already in the toolchain:

```bash
. build/nomad-dev/tools.env      # sets $ESPTOOL (after a plain tools/build.sh)
"$ESPTOOL" version
```

Anywhere else, install it with Python (3.10 or newer):

```bash
python3 -m pip install --upgrade "esptool>=5"     # Windows: py -m pip install --upgrade "esptool>=5"
```

On Linux distributions that refuse `pip install` outside a virtual environment, use
`pipx install esptool` or a venv. Below, `esptool` stands for whichever you have
(`"$ESPTOOL"`, `esptool`, or `python -m esptool`).

**Update a board, keeping its settings** (the normal case). From the `dist/` folder (or the
folder you downloaded a release's files into), with your port and board:

```bash
cd dist
esptool --chip esp32s3 --port /dev/ttyACM0 --baud 921600 \
  --before default-reset --after watchdog-reset \
  write-flash -z --flash-mode dio --flash-freq 80m --flash-size 16MB \
  0x0     nomad-1.0.1-s3-usba-bootloader.bin \
  0x8000  nomad-1.0.1-s3-usba-partitions.bin \
  0xe000  boot_app0.bin \
  0x10000 nomad-1.0.1-s3-usba.bin
```

On Windows PowerShell put it on one line (or end lines with a backtick `` ` `` instead of `\`),
and use your `COM` port. The short form does the same from the `.flash_args` file:

```bash
esptool --chip esp32s3 --port /dev/ttyACM0 --before default-reset --after watchdog-reset \
  write-flash @nomad-1.0.1-s3-usba.flash_args
```

Replace `1.0.1` and `s3-usba` with the version and board in your file names.

`--after watchdog-reset` matters: the ESP32-S3's built-in USB has no real reset line, so with
esptool's default (`hard-reset`) the board can stay in the boot loader, printing
`ESP-ROM:esp32s3-20210327`, until you unplug it.

### 7.5 Option 3: fresh install (wipes the settings)

For a board that's new, or one you want to start over. This erases what's stored on the board:
the admin password, the WiFi Mode network and the board's own generated hotspot password. The
microSD card isn't touched, so the hotspot name and password in use, which are on the card, stay.

```bash
cd dist
esptool --chip esp32s3 --port /dev/ttyACM0 erase-flash          # optional: wipes all 16 MB
esptool --chip esp32s3 --port /dev/ttyACM0 --baud 921600 --after watchdog-reset \
  write-flash 0x0 nomad-1.0.1-s3-usba-merged.bin
```

`-merged.bin` must go at `0x0`. It's the four files in one, with the gaps filled, which is what
overwrites the settings area.

### 7.6 Option 4: in the browser, with your own build

Handy after a WSL2 or Docker build when you don't want to install Python. Espressif's
[esptool-js](https://espressif.github.io/esptool-js/) page runs esptool in Chrome or Edge:

1. Put the board in download mode ([7.1](#71-put-the-board-in-download-mode)), open the page,
   set the baud rate to 921600 and choose **Connect**, then the board's port.
2. To keep the settings, add four rows: `0x0` bootloader, `0x8000` partitions, `0xe000`
   `boot_app0.bin`, `0x10000` the app `.bin`. For a fresh install, one row instead: `0x0`
   with `-merged.bin`.
3. **Program**. When it's done, unplug the board and plug it back in.

### 7.7 Check that it worked

- **The screen** shows Travel starting up, then the main screen with the hotspot name and a QR
  code. (A dark screen with a working hotspot means the wrong board build, see [2](#which-board-do-i-have).)
- With no card inserted, or one it can't read, the screen says so and gives a reason. That's
  expected until you do [section 8](#8-prepare-the-microsd-card).
- **The serial log**, if you want to watch it start: 115200 baud.
  ```bash
  python3 -m serial.tools.miniterm /dev/ttyACM0 115200     # pyserial, installed with esptool
  ```
  Or the Arduino IDE's **Serial Monitor** at 115200. Exit miniterm with Ctrl+].

---

## 8. Prepare the microSD card

### 8.1 Format it, if needed

A card that already has exFAT, FAT32 or FAT16 on it usually works as it comes. Formatting is
still worth doing on a new card, to clear out the maker's files and start clean.

What Travel needs:

- **exFAT** (recommended; required for files of 4 GB or more), FAT32 or FAT16.
- An **MBR** ("Master Boot Record", "DOS") partition table with the filesystem in the first
  partition, or no partition table at all. **GPT is not supported**: Travel won't find the
  filesystem on a GPT card.

**Windows:** in Explorer, right-click the card → **Format…** → File system **exFAT**,
Allocation unit size **4096 bytes** (8192 on cards over about 540 GB), Volume label `Travel`,
**Start**. (Windows uses MBR on SD cards.)

**macOS:** **Disk Utility** → **View → Show All Devices** → select the card itself (the top
line, not the volume under it) → **Erase** → Name `Travel`, Format **ExFAT**, Scheme
**Master Boot Record** → **Erase**. The scheme choice only appears when the device, not the
volume, is selected. From Terminal (replace `diskN` with the card's number from
`diskutil list`; this erases it):

```bash
diskutil eraseDisk ExFAT Travel MBRFormat /dev/diskN
```

**Linux:** Travel Card Tools has a guided **Format a card** job (`tools/card-tools/start-linux.sh`,
then menu item 16). It needs `exfatprogs` and `parted`. By hand, after checking the device name with
`lsblk` (**this erases `/dev/sdX`**; make sure it's the card):

```bash
sudo apt install -y exfatprogs parted          # or your distribution's packages
sudo umount /dev/sdX?* 2>/dev/null
sudo wipefs -a /dev/sdX
sudo parted -s /dev/sdX mklabel msdos
sudo parted -s /dev/sdX mkpart primary ntfs 1MiB 100%    # "ntfs" sets MBR type 0x07, which exFAT uses
sudo mkfs.exfat -c 4K -L Travel /dev/sdX1                 # -c 8K on cards over about 540 GB
```

### 8.2 Copy the web interface onto the card

Everything **inside** `SD_Card_Template/` goes in the **root** of the card, not in a
`SD_Card_Template` folder on the card. When you're done, the card's top level holds
`index.html`, `menu.html`, `admin.html`, `assets/`, `Movies/`, `Shows/` and so on.

**Linux:**

```bash
cp -r SD_Card_Template/. /media/$USER/Travel/     # the trailing /. copies the hidden file too
sync
```

**macOS:**

```bash
cp -R SD_Card_Template/ /Volumes/Travel/          # the trailing / copies the contents
dot_clean -m /Volumes/Travel                       # optional: removes the ._ files macOS adds
```

**Windows:** open `SD_Card_Template`, select everything (Ctrl+A), and copy it onto the card's
drive. Or in PowerShell (with your drive letter):

```powershell
robocopy .\SD_Card_Template E:\ /E
```

Notes:

- `.system-ui.json` starts with a dot, so macOS Finder and some Linux file managers hide it.
  It holds the starting page settings: Games, Maps, Archive, Translate, Cookbook, Workshop and
  Chat start hidden, and visitor uploads start off. If it doesn't get copied, nothing breaks:
  every page shows, and uploads are still off.
- The template comes with a little **placeholder content** so every page has something to
  show: a placeholder show, a small offline Wikipedia sample in `Archive/`, a map of Washington,
  DC in `Maps/dc/`, and built-in games. Keep it to try things out, or delete it.
- `Travel-Card-Tools.zip` is the card tools, carried on the card so you always have them.
- The copy is about 160 MB.

### 8.3 Add your media

Put files in the matching folders: `Movies`, `Shows`, `Books`, `Music`, `Gallery`, `Files`,
`Games`, `Cookbook`, `Workshop`. The layout each page expects is in the README's
[Folder Structure](../README.md#folder-structure) and [Supported Formats](../README.md#supported-formats).
The rules that trip people up most:

- **Shows only lists folders.** One folder per show, seasons inside it. A loose episode in
  `Shows/` never appears.
- **Cover art has the same name as the file:** `Dune.mp4` + `Dune.jpg`.
- **Files of 4 GB or more need exFAT.**
- **ZIM archives, maps and translation packs need preparing** with Travel Card Tools; dropping a
  `.zim` in `Archive/` isn't enough.

**Travel Card Tools** (`tools/card-tools/`, or `Travel-Card-Tools.zip` on the card) copies
media in and tells you what will and won't show up, adds ZIM archives, fixes videos that won't
play, adds maps and translation packs, and rebuilds the index. Start it with
`START-Windows.bat` or `./start-linux.sh`. It needs Python 3, and ffmpeg for the video jobs. Its
[README](../tools/card-tools/README.md) explains every job.

### 8.4 Eject the card safely

Eject it before pulling it out (Explorer: **Eject**; macOS: drag to the Trash or **Eject**;
Linux: `sync`, then eject in the file manager or `udisksctl power-off -b /dev/sdX`). Then put it
in the board.

---

## 9. First start

1. **Card in, then power.** Insert the card into the board, then plug the board into any USB
   port or USB charger. The screen shows Travel starting, then the main screen.
2. **Join the hotspot.** The screen shows the WiFi name (`Travel` by default) and its password,
   and a QR code. Scan the QR code with your phone's camera, or join the WiFi and type the
   password, dashes included (like `kmpx-rtqe-wnab`).
3. **Open Travel.** Most phones open it by themselves (captive portal). Otherwise go to
   `http://traveller.lan/` (or `http://192.168.4.1/`).
4. **Set the admin password.** Open the admin panel (the **gear** icon). The first time, it
   asks you to set an admin password: choose **Show the code on Travel's screen**, type the
   8-digit code that appears on the board's screen, and choose a password of **10 or more
   characters** (a few words in a row works well). Until this is done, nobody, including you,
   can change Travel's settings.
5. **Build the library index.** Admin panel → **Library** → **Library index** → **Start
   scan**. The first scan of a big card can take a few minutes; the screen shows its progress.
6. **Turn on the pages you want.** Admin panel → **Pages**. Games, Maps, Archive, Translate,
   Cookbook, Workshop and Chat start hidden on a new card, and Play on TV is off. Visitor
   uploads are off until you turn them on there.
7. Go back to the menu and enjoy your media.

**Forgot a password?**

- **WiFi password:** it's in the QR code on the screen, and in the admin panel under
  **Network → Hotspot**.
- **Admin password:** unplug the board, plug it back in, and once the main screen shows, hold
  **BOOT for 10 seconds** (within 2 minutes of plugging in). Travel shows a reset code and its WiFi
  details. In the admin panel choose "set a new password" and type the code within 10 minutes.
  Don't hold BOOT while plugging in: that's download mode ([7.1](#71-put-the-board-in-download-mode)).

**Optional: WiFi Mode and Play on TV.** To join a network (in a hotel, your travel router)
instead of running a hotspot: admin panel → **Network** → **WiFi Mode**. It needs the admin
password. Tick **Reconnect on every boot** if Travel should stay on that network: without it,
unplugging brings the hotspot back. With it ticked, a Travel that has just been plugged in waits
up to 90 seconds for the network, for a router switched on at the same time (20 seconds if the
network refuses the password). Read the limits in the
[README's Quick Start](../README.md#quick-start), step 10, first. To cast films to a Chromecast on that network, turn on **Play on TV (Chromecast)** under
**Pages**; [play-on-tv.md](play-on-tv.md) describes the travel-router setup it's made for.

---

## 10. Updating later

### 10.1 Firmware

**Over USB (always works).** Pull the new source and flash it the same way you did the first
time. The normal flash keeps the board's settings, and the card is never touched:

```bash
git pull
tools/flash-nomad.sh firmware/JcorpNomadProject        # Linux; add --usbc for the 1.47B
```

Or rebuild with `tools/build.sh` (or the Arduino IDE) and flash with
[7.4](#74-option-2-esptool-by-hand-any-os). Use the admin panel's **Flash mode** button to get
into download mode without unplugging.

After updating to firmware with the new sign-in, sign in to the admin panel again.

**Over the air (admin panel → Device → Firmware).** Travel installs only firmware **signed** with a key
compiled into it (`firmware/JcorpNomadProject/NomadReleaseKeys.h`): Travel's release keys,
`tunlezah-2026a` and its offline backup `tunlezah-2026b`
([README: the key ids](../README.md#moving-a-unit-to-travels-updates)).

1. **Pick the channel.** A new unit follows **stable**, but so far every release is on
   **experimental** and nothing is on stable. Set **Update channel** to **Experimental** on the
   Firmware card. [The update site](https://tunlezah.github.io/travel/) shows what each channel
   has.
2. **Check for updates** needs WiFi Mode on a network with internet. On stable it answers that
   the update site has no firmware for this board on the stable channel.
3. Or **Upload a file**: your board's `nomad-<version>-<board>.nomadfw` from the
   [Releases page](https://github.com/tunlezah/travel/releases). This works offline, on the
   hotspot, whatever the channel.
4. When it's written, **Restart into it**. If the new firmware fails its start-up check, Travel
   goes back to the old one by itself and says why on the Firmware card.

A Travel build from before 1.0.0 had no keys (and called itself 5.0.1, higher than 1.0.0), so it
takes its first release over USB only. So does a build made with `--no-ota`. A build of your own
from this source carries Travel's keys, so it takes Travel's signed releases over the air (only
newer versions, unless you tick **Allow older versions**). To sign builds of your own instead,
make your own keys:
[building-and-verifying.md: With your own signing key](building-and-verifying.md#with-your-own-signing-key).

### 10.2 The web interface on the card

Newer firmware often comes with newer interface files. Update them when you update the
firmware.

**By hand:** copy these from the new `SD_Card_Template/` onto the card, replacing what's there:

- every file in the template's top level that has an extension (`*.html`, `*.js`, `*.css`,
  `*.json`, `*.png`, `*.ico`, `*.jpg`, `Travel-Card-Tools.zip`)
- the `assets/` folder
- the `EmulatorJS/` folder

Leave out `.system-ui.json` (copying it resets the admin's page and upload choices) and the media
folders (`Movies/`, `Shows/`, ...), so your own files and the placeholders you deleted stay as
they are.

**From the admin panel:** admin panel → **Overview** → **Interface update** → **Check for
updates**, in WiFi Mode. Travel checks the signed list, then installs each file only if it
matches. The list comes from the unit's update channel, so set it to **Experimental** first
([10.1](#101-firmware)). On stable there's no list yet, and the check says it couldn't reach the
update site even when the phone is online.

Each release also has the interface files as `nomad-ui-<version>.zip` on the
[Releases page](https://github.com/tunlezah/travel/releases), laid out as on the card and
without `.system-ui.json`: unzipping it onto the card's root is the same as copying them by hand.

### 10.3 Reaching the card without taking it out

Admin panel → **Device** → **Power** → **USB mode**: Travel restarts and shows its card to the
computer it's plugged into, as a USB drive. It can take over a minute to appear. Copy your
files, eject the drive on the computer, then unplug Travel and plug it back in (or press
**BOOT**) to return to normal. If the computer changed anything, Travel rescans the card when it
starts. Don't run Card Tools' **Speed up archives** over USB mode; use a card reader for that.

---

## 11. Troubleshooting

### Building with `tools/build.sh`

| Message or symptom | Cause and fix |
|---|---|
| `... must be a plain absolute path: no spaces, '=', quotes or other special characters` | The repository, toolchain or output folder has a space or special character in its path. Move the checkout (for example to `~/src/nomad`) or set `NOMAD_TOOLCHAIN=/some/plain/path`. |
| `couldn't download <url>` | No network, or a proxy or firewall blocks `downloads.arduino.cc` or `github.com`. Fix the connection and run it again; finished downloads are kept. |
| `<file> doesn't match its SHA-256 in the lock` / `is not N bytes` | A download was cut short or changed on the way. The bad file is deleted; run it again. If it keeps happening, something between you and the server (a proxy) is altering downloads. |
| `arduino-cli downloaded something the lock doesn't pin` | Something unlisted landed in `~/.cache/nomad-toolchain/data/staging`. Delete that file (it's named in the message) and build again. |
| `the tree has uncommitted changes; reproducible builds are of a commit` | `--reproducible`, `--release` and `--docker` build commits only. Commit or stash, or build without a mode. |
| `--docker builds a commit: use it with --reproducible or --release` | Add `--reproducible`. |
| `declare: -A: invalid option` or `realpath: illegal option -- m` (macOS) | The script ran under macOS's old bash or BSD tools. Install `bash` and `coreutils` with Homebrew and put gnubin first on `PATH` ([5.3](#53-macos-docker)). |
| `cannot execute binary file: Exec format error` | x86-64 tools on an ARM machine. On Apple silicon set `DOCKER_DEFAULT_PLATFORM=linux/amd64`; on ARM Linux use Route C. |
| `compiling s3-usba failed (log: …/compile-s3-usba.log)` | A compile error. The last 40 lines are printed; the full log is at that path. If you changed the source, the error is likely yours; if not, run `git status` to check nothing changed by accident. |
| `the image is N bytes; the slot holds 3145728` | Your changes made the app too big for its 3 MB slot. |
| Running out of disk | The toolchain needs about 7 GB. Delete `build/` and `dist/` in the repository to free the build files; `~/.cache/nomad-toolchain` can be deleted too (it downloads again next time). |

### Building with the Arduino IDE

| Message or symptom | Cause and fix |
|---|---|
| `Travel needs Async TCP 3.6.0 or newer` | Install **Async TCP by ESP32Async 3.6.0** ([6.2](#62-install-the-four-libraries-exact-versions)). |
| `Multiple libraries were found for "…"` followed by errors | A look-alike library is installed (another AsyncTCP, the Adafruit SdFat fork). Remove it: in the Library Manager choose **Remove**, or delete its folder from `Documents/Arduino/libraries` (Windows/macOS) or `~/Arduino/libraries` (Linux). An old ESP Async WebServer is harmless and can stay. |
| Errors inside `lvgl/...` mentioning `lv_` names, or LVGL 9 | lvgl 9.x is installed. Install **8.3.10** exactly. |
| `exFAT`/`FsFile`/`SdFat` errors | SdFat isn't 2.3.0 by Bill Greiman. |
| `Sketch too big` / `Maximum is 1310720 bytes` | Partition Scheme isn't **16M Flash (3MB APP/9.9MB FATFS)**, or Flash Size isn't 16MB. |
| Compiles but the board restarts in a loop, or crashes when the screen starts | PSRAM isn't set to **OPI PSRAM**. |
| No serial output in the Serial Monitor | **USB CDC On Boot** isn't Enabled, or the baud rate isn't 115200. |
| Errors in the esp32 core itself | The board package isn't **3.3.3**. Install exactly that version. |

### Flashing

| Message or symptom | Cause and fix |
|---|---|
| No port appears when you plug the board in | A power-only USB cable (USB-C board), or a hub that doesn't pass data. Try another cable or port. Try download mode with BOOT ([7.1](#71-put-the-board-in-download-mode)). |
| `Permission denied: '/dev/ttyACM0'` (Linux) | Add yourself to `dialout` (or `uucp`) and log in again ([7.2](#72-find-the-serial-port)). |
| `Failed to connect to ESP32-S3: No serial data received` | The board isn't in download mode. Hold BOOT while plugging in, or use **Flash mode** in the admin panel. |
| Flashing stops part way, or the port disappears (Linux) | ModemManager sometimes grabs new serial ports. Try `sudo systemctl stop ModemManager` while flashing. Also try a lower `--baud 460800`. |
| `no Espressif device found` (`flash-nomad.sh`) | The script didn't see USB ID `303a:1001`. Check the cable, or pass the port yourself as the third argument. |
| After flashing, the log shows `ESP-ROM:esp32s3-20210327` and nothing else | The board stayed in the boot loader. Unplug it and plug it back in, and use `--after watchdog-reset` next time. |
| `flash-nomad.sh` says `flashed, but no hotspot '…' in 100s` | The flash itself worked. The board's hotspot has another name (the card's own, or the unit is in WiFi Mode), or it didn't start: look at the board's screen. For a hotspot with its own name, run with `NOMAD_AP_SSID="that name"` ([7.3](#73-option-1-toolsflash-nomadsh-linux-builds-and-flashes)). |

### On the board

| Symptom | Cause and fix |
|---|---|
| Hotspot works but the screen is dark | The other board's build. Flash `s3-usbc` on a USB-C 1.47B, `s3-usba` on a USB-A 1.47 ([2](#which-board-do-i-have)). |
| The screen shows a card problem | No card, a card it can't read, or one that's not seated. The screen gives the reason. Check that it's exFAT/FAT32/FAT16 with an **MBR** table, not GPT ([8.1](#81-format-it-if-needed)). Travel restarts by itself once a working card is back. |
| Hotspot is there, but the page is blank or "not found" | The interface isn't in the card's **root**. Check that `index.html` is at the top level of the card, not inside a `SD_Card_Template` folder ([8.2](#82-copy-the-web-interface-onto-the-card)). |
| A page is missing from the menu | It's hidden. Admin panel → **Pages**. |
| New files don't show up | Rebuild the index: admin panel → **Library** → **Library index** → **Start scan**, or Card Tools menu item 9 (**Rebuild the media index**). Check the folder rules ([8.3](#83-add-your-media)). |
| A video won't play, or plays without sound | Browser codec support. Run Card Tools' **Fix videos**. |
| Phone doesn't open Travel by itself | Go to `http://traveller.lan/` or `http://192.168.4.1/`. Turn off the phone's mobile data if it keeps leaving the hotspot for lacking internet. |
| Admin panel says over-the-air firmware isn't signed or is refused | The unit runs firmware from before 1.0.0, from another project, or built with `--no-ota`, or the file isn't a signed release for this board. Flash a release over USB once ([10.1](#101-firmware)). |
| Check for updates says the update site has no firmware for this board on the stable channel | Nothing is on stable yet. Set **Update channel** to **Experimental** ([10.1](#101-firmware)). |
| Travel crashed or restarted on its own | Admin panel → **Device** → **Support file** → **Save support file**, then decode it with the `.elf` from the same build (each release has its own): `python3 -I tools/build/decode-crash.py support.json --elf-dir dist/`. It needs `addr2line`, from one `tools/build.sh` run or `--addr2line PATH` ([building-and-verifying.md](building-and-verifying.md#decoding-a-crash)). |

---

## 12. For contributors: running the tests

CI (`.github/workflows/firmware.yml`) runs these host-side suites on every push, then builds
both boards with `tools/build.sh --reproducible`. They need no board. Most need a C/C++
compiler; some need `node`, `openssl`, or Python's `cryptography`:

```bash
python3 -m venv .venv && . .venv/bin/activate
pip install --require-hashes -r tools/requirements-release.txt   # cryptography, pinned

bash tools/guardtest/run.sh          # path rules (NomadGuard.h)
bash tools/fwtest/run.sh             # firmware update file checks vs tools/nomadfw.py
python3 -I tools/test_nomadfw.py     # nomadfw.py
bash tools/build/test-plan.sh        # build.sh's rules (no toolchain needed)
bash tools/release/run.sh            # release site and channels
bash tools/zimtest/run.sh            # ZIM reader under sanitizers
bash tools/pagetest/run.sh           # page tests (node)
bash tools/authtest/run.sh           # admin session rules
bash tools/uitest/run.sh             # signed interface manifest parsing
bash tools/setuptest/run.sh          # first-run and recovery rules (node)
bash tools/updatecfg/check.sh        # update source points at this fork
bash tools/card-tools/run.sh         # card tools (node)
bash tools/casttest/run.sh           # Play on TV's Cast protocol, and a fake Chromecast over TLS
bash tools/webtest/run.sh            # the carried web server's request parsing and limits
```

On Debian or Ubuntu, `sudo apt install build-essential libssl-dev openssl nodejs shellcheck`
covers the system side. Before you push, also run
`tools/build.sh --reproducible` to build the committed source as CI does.

---

## 13. Reference

**Board setting (FQBN):**
`esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB`,
plus `-DBOARD_USB_C=1` for the 1.47B.

**Flash layout** (16 MB, DIO at 80 MHz for flashing):

| Address | Contents |
|---|---|
| `0x0` | Bootloader |
| `0x8000` | Partition table |
| `0x9000`–`0xDFFF` | NVS: what's stored on the board (admin password, WiFi Mode network, the board's own generated hotspot password; the hotspot settings in use are on the card). A normal flash leaves it alone; `-merged.bin` and `erase-flash` wipe it. |
| `0xe000` | `boot_app0` (which app slot to boot) |
| `0x10000` | App (3 MB slot), plus a second slot for over-the-air updates |

**Pinned versions:** arduino-cli 1.5.1, esp32 board package 3.3.3 (esptool 5.1.0),
ArduinoJson 7.3.0, Async TCP 3.6.0, lvgl 8.3.10, SdFat 2.3.0. ESP Async WebServer 3.12.1 is
vendored. The source of truth is `firmware/JcorpNomadProject/sketch.yaml` and
`tools/build/toolchain.lock`.

**Related documents:**

- [README](../README.md): features, folder layout, supported formats
- [building-and-verifying.md](building-and-verifying.md): reproducible builds, checking a release, signing keys, crash decoding, changing the toolchain
- [tools/card-tools/README.md](../tools/card-tools/README.md): Travel Card Tools, every job
- [security-fixes/README.md](security-fixes/README.md): what this fork changes, and why
