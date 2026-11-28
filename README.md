<p align="center"><img src="brand/travel-mark.svg" alt="" width="96"></p>

# <div align="center">Travel</div>

> **Travel ([tunlezah/travel](https://github.com/tunlezah/travel)) is a fork of [Jcorp Nomad](https://github.com/Jstudner/jcorp-nomad) by Jcorp Tech, going in a different direction: Jcorp Nomad is built for camping, Travel is built for hotel rooms.** It's GPL-3.0 like the original. The "Jcorp" and "Nomad" names and logos belong to Jcorp Tech; Travel's name and logo are this fork's ([LICENSING.md](LICENSING.md)).

<p align="center"><b>A portable, offline media server on an ESP32-S3, the size of a USB stick.</b><br>
Pack it with your charger, and your own films, shows, music and books play on the phones, tablets and laptops you brought, and on the hotel TV through a Chromecast.</p>

<p align="center">
  <img src="https://img.shields.io/badge/license-GPL--3.0-blue.svg" alt="License: GPL-3.0" />
  <img src="https://img.shields.io/badge/platform-ESP32--S3-orange" alt="Platform: ESP32-S3" />
  <a href="https://github.com/tunlezah/travel/releases"><img src="https://img.shields.io/github/v/release/tunlezah/travel?label=release" alt="Latest release" /></a>
  <img src="https://img.shields.io/badge/update%20channel-experimental-yellow" alt="Releases are on the experimental update channel" />
</p>

<p align="center">
  <a href="https://tunlezah.github.io/travel/flash/"><b>Flash in your browser</b></a> &nbsp;|&nbsp;
  <a href="https://github.com/tunlezah/travel/releases"><b>Releases</b></a> &nbsp;|&nbsp;
  <a href="docs/INSTALL.md"><b>Compile &amp; Install Guide</b></a> &nbsp;|&nbsp;
  <a href="docs/play-on-tv.md"><b>Play on TV</b></a> &nbsp;|&nbsp;
  <a href="todo.md"><b>To do</b></a> &nbsp;|&nbsp;
  <a href="docs/security-fixes/README.md"><b>Security fixes</b></a>
</p>

> **Installing Travel?** The quickest way is the **[browser flasher](https://tunlezah.github.io/travel/flash/)**: Chrome or Edge on a computer and a USB cable, no compiling. The **[complete compiling and installing guide](docs/INSTALL.md)** goes step by step through the parts, flashing a release or compiling your own on Linux, Windows or macOS (or in the Arduino IDE), setting up the microSD card, the first start, updating, and fixing the usual problems.

## What is Travel

Travel is an open-source offline media server the size of a USB stick. It runs entirely on an ESP32-S3, powers itself from any USB port or charger, and serves the media on its microSD card through a web browser: no app to install, and no internet needed. Up to eight phones, tablets or laptops can watch, listen and read at the same time, each on its own stream.

**Made for hotel rooms.** Travel works two ways:

- **On its own:** Travel makes its own WiFi hotspot, and everyone joins it. Nothing else is needed.
- **With a travel router and a Chromecast:** a travel router joins the hotel WiFi, Travel joins the router (WiFi Mode, powered from the router's USB port), and a Chromecast on the TV's HDMI joins it too. Then **Play on TV** sends a film from Travel to the TV and turns your phone into the remote, from any phone browser, iPhones included. The Chromecast only has to be set up once, on the router's network, and follows it to every hotel. [docs/play-on-tv.md](docs/play-on-tv.md) explains the setup.

The firmware, the web interface and the card tools are all open source and in this repository, and the case can be 3D printed.

**Status: early releases.** Travel's first releases came out on 28 November 2026 (1.0.0, then 1.0.1). They're signed, on the [Releases page](https://github.com/tunlezah/travel/releases) and the [browser flasher](https://tunlezah.github.io/travel/flash/), and a unit can update itself from the admin panel. So far releases go to the **experimental** update channel only, so set a unit to it to get updates ([Updating](#updating)). Play on TV is built and tested on a PC but hasn't been tried on a real Chromecast yet. What's left is in [todo.md](todo.md).

---

## What this fork changes

- **Play on TV:** Movies and Shows get a TV button: Travel plays the film on a Chromecast on the same network, and the phone becomes the remote (pause, seek, volume, subtitles, next episode). Travel does the casting itself, so it works from any phone browser with no app. WiFi Mode only (the Chromecast needs the internet), and off until the admin turns it on (Admin, Pages). See [docs/play-on-tv.md](docs/play-on-tv.md).
- **Secure first run:** Travel makes its own WiFi password and shows it on the screen. The admin page stays locked until you set an admin password with a code from the screen. A forgotten admin password is reset with the BOOT button, no PC needed.
- **A new look:** a home screen with a search, cards for the sections the admin has switched on and a More card for the rest, one header on every section, and an Appearance panel (the gear) open to everyone: light, dark or match the device, six palettes plus 28 older themes, and your own colours, kept in your browser. The admin can still save one look as everyone's default.
- **WiFi Mode, hardened:** WiFi Mode needs an admin password. Travel answers only to its own address and its own names (`traveller.local`, `traveller`, `traveller.lan`, `traveller.home`, `traveller.home.arpa`, `www.traveller`; not "travel", because `.travel` is a real internet domain that others control). Any other name is sent to its address, so a web page elsewhere can't take it over by pointing a name at it. Other sites can't read Travel's files (no CORS) or send it changes. The network's name and password, and the admin password, are kept in Travel itself, not on the card. TVs on the network find Travel over DLNA only if you tick "Let TVs on this network find Travel".
- **Admin sign-in:** the sign-in is a cookie no page or document on Travel can read, and "Keep me signed in" lasts 30 days (14 if unused). Travel asks for the admin password again before big changes: updates, the admin or WiFi password, WiFi Mode, and changing the pages themselves. Sign in again after updating from older firmware.
- **Visitor uploads are off until you turn them on:** admin panel, Pages. With them on, visitors can add photos to Gallery and files to Files and write recipes in Cookbook, and that's all (plus the shared Whiteboard on the Games page, while Games is shown): films, archives, maps and everything else can only be changed by the signed-in admin. A card that had uploads on from older firmware starts with them off, and the admin page says so once.
- **Untrusted documents are kept in their place:** the PDF and e-book readers don't run a document's scripts, HTML and SVG files from the card's folders are sandboxed, and no page on Travel can read the admin's sign-in.
- **ZIM archives are sandboxed and checked:** an archive's pages run in a sandbox where they can't reach Travel's admin, and a damaged or malicious archive shows a "could not be read" note instead of crashing Travel.
- **Card tools you can trust:** the tools install only hash-pinned Python libraries and translation models, and a map pack list can only write map data into `/Maps`.
- **Updates from this repository only:** firmware and interface updates are accepted only when signed with this fork's own keys ([the key ids](#moving-a-unit-to-travels-updates)), and the build is reproducible byte for byte ([building-and-verifying.md](docs/building-and-verifying.md)). Releases are built by CI, rebuilt and signed offline by the owner, and published to this repository's Pages site.

The reasoning, the threat each fix answers and its tests are in [docs/security-fixes](docs/security-fixes/README.md).

---

## Features

**Media**

- **Movies & Shows:** season and special folder support, Up next, seek previews and resume on every episode.
- **Play on TV:** cast a film or an episode to a Chromecast, with the phone as the remote (WiFi Mode; see above).
- **Music Player:** background playback with no gap between songs, subdirectory playlists and a Queue.
- **Digital Library:** EPUB, PDF, a Comic/Webtoon reader, audiobooks, and read aloud for e-books.
- **Subtitles:** sidecar subtitle files attach themselves to a video by filename, with selectable language tracks.
- **Gallery & Files:** photo viewer with folders and thumbnails, and Files opens docs, slides and sheets. Visitors can add to them when you turn uploads on in the admin panel (off by default).
- **TV Support (DLNA):** shows up as a media server for smart TVs, VLC, Kodi and friends, with cover art and seeking.
- **Search:** find media across every section from the home screen.

**Offline libraries**

- **Offline Encyclopedia:** ZIM archives (Wikipedia, Gutenberg, TED and others) served by Travel itself, with fast search.
- **Offline Maps:** vector map packs with place search, Nearby, and turn-by-turn directions with voice and rerouting. Build the packs from OpenStreetMap data with the card tools.
- **Offline Translation:** in-browser translation between installed language pairs, with a conversation mode, no internet ever.
- **Cookbook:** recipe library with tick-off ingredient and step checklists.
- **Workshop:** 3D-print model library with an in-browser STL/3MF/OBJ preview.

**Together**

- **Watch Together:** pick something as a group and everyone watches it at the same moment.
- **Games:** ROMs play in the browser through EmulatorJS, with the emulators for NES, SNES, Game Boy, Game Boy Color, GBA, Genesis and Master System on the card (nothing loads from the internet), plus built-in games (Chess, Go, 2048, Minesweeper, Snake and more) and DOOM with the free Freedoom data.
- **Local Multiplayer:** two-player game rooms over Travel's own WiFi.
- **Chat:** a simple local chat room for everyone connected.

**The device**

- **exFAT & FAT32:** any card format, detected at start-up. Cards over 32 GB and files over 4 GB both work.
- **Hotspot or WiFi Mode:** Travel runs its own hotspot, or joins an existing WiFi network (a travel router, say), with automatic fallback to the hotspot so you can't lock yourself out.
- **Captive Portal:** joining the hotspot opens Travel on its own.
- **QR code to join:** the main screen can show a QR code in place of the logo. Scan it and your phone joins the hotspot, no typing. In WiFi Mode it opens Travel's address instead. Admin panel, Device, Screen.
- **Status screens:** starting up, indexing, card scans, USB mode, card problems, updates and shutting down each get a full-screen page. Indexing shows what it's on and a live count, and a card scan draws a ring of what's on the card by type.
- **Admin Panel:** device controls, library indexing, per-page switches, Activity, card health, themes and a WiFi QR code, behind a sign-in.
- **Themes:** six palettes, 28 older themes, or your own colours, from the Appearance panel. The admin can save one look as everyone's default.
- **File Browser:** upload, rename, delete, download, and inline file editing (easiest on a computer).
- **USB mode:** shows the card to the computer Travel is plugged into, so you can copy files without taking the card out.
- **Firmware updates:** from the admin panel (Firmware), no PC needed: **Check for updates** in WiFi Mode, or **Upload a file** with the signed `.nomadfw` from the Releases page, which works offline. Travel takes only firmware signed with this project's keys, and rolls back on its own if the new one fails.
- **Interface updates:** admin panel, Overview, Interface update, Check for updates (in WiFi Mode). Travel installs only interface builds signed by this project's keys, and takes each file only if it matches the signed list.
- **Mobile-friendly:** built for phones first, and works on older iPhones.

**Reliability**

- **Power cuts are safe:** settings are swapped in safely, and put back on the next start if a save got cut off. Restart, shutdown and USB mode finish saving before they run.
- **Card problems:** if the card is pulled or stops answering, the screen says so and Travel restarts on its own once the card is back. A card it can't read gets a reason, not just "No SD card". Card reads get a second try.
- **Card full:** the storage bar turns red and says Card full, and uploads stop a little before the card fills, so settings can still save. On FAT32, Travel counts the free space itself at each scan rather than taking the card's own figure on trust.
- **Indexes can't come out half built:** a card hiccup during a scan keeps the old index and tries again, and a reindex from the admin panel always rebuilds.
- **Players recover on their own:** if Travel is busy or restarts mid-film, Movies and Shows pick up where you were. Closing a player frees its slot right away for someone else.
- **Big deletes run in the background,** so deleting a season doesn't stall everyone else.
- **Chat times** come from the active users, so one phone with the wrong clock doesn't throw messages out of order.

---

## Hardware Requirements

Travel runs on two Waveshare boards. It relies on their exact hardware (16 MB of flash, octal PSRAM, the screen and the SD wiring), so other boards aren't supported.

| Board | Connector | Build name |
|---|---|---|
| Waveshare **ESP32-S3-LCD-1.47** | USB-A plug | `s3-usba` |
| Waveshare **ESP32-S3-LCD-1.47B** | USB-C socket | `s3-usbc` |

For Travel, the two differ only in which pin drives the screen's backlight (the 1.47B also has a motion sensor and a battery connector, which Travel doesn't use). Flash the build that matches your board: the wrong one boots, but the screen stays dark. Drawings and a 3D model of both boards are on [Waveshare's wiki](https://www.waveshare.com/wiki/ESP32-S3-LCD-1.47).

You also need:

- **a microSD card**: 16 to 128 GB recommended, up to 2 TB works
- **a computer with a USB port**, to flash the board and set up the card (and a data USB cable for the USB-C board)
- optional: a **microSD extender**, which makes the card easier to reach in a case
- optional: a **3D-printed case**: `case/` has one bottom for both boards and a top for each (USB-A and USB-C)
- optional, for Play on TV: a **travel router** with a USB port (the setup in [docs/play-on-tv.md](docs/play-on-tv.md) uses a GL.iNet) and a **Chromecast**

---

## Getting the firmware

**Flash it from your browser.** Travel's flash page, **[tunlezah.github.io/travel/flash](https://tunlezah.github.io/travel/flash/)**, writes the latest release for either board in under a minute. It needs Chrome or Edge on a computer, or Chrome on Android, and a USB cable that carries data. Put the board in download mode first (hold BOOT while you plug it in, or use the admin panel's **Flash mode** button on a unit already running Travel), pick your board, then **Install**. It can't format a card (a web page has no access to drives), but you usually don't need to: exFAT, FAT32 and FAT16 cards all mount as they come.

**Download it.** Each release on the [Releases page](https://github.com/tunlezah/travel/releases) has every file for both boards: the parts esptool writes (with a ready `.flash_args` list), a `-merged.bin` for a fresh install, the signed `.nomadfw` for the admin panel's **Upload a file**, the `.elf` for decoding crashes, the interface files, and `SHA256SUMS`. The [guide, section 7](docs/INSTALL.md#7-flash-the-firmware-onto-the-board) shows how to flash them with esptool.

**Build it yourself.** The [compiling and installing guide](docs/INSTALL.md) covers Linux, Windows (WSL2), macOS (Docker) and the Arduino IDE, then flashing, the card and the first start. `tools/build.sh --release --docker` rebuilds a published release byte for byte ([building-and-verifying.md](docs/building-and-verifying.md)).

## Updating

New units follow the **stable** update channel, but so far every release is on **experimental**: nothing is on stable yet ([the update site](https://tunlezah.github.io/travel/) shows what each channel has). Until that changes, open the admin panel → **Firmware** and set **Update channel** to **Experimental**. Then:

- **Firmware:** **Check for updates** (in WiFi Mode, on a network with internet), or **Upload a file** with your board's `.nomadfw` from the Releases page (works anywhere, offline included, whatever the channel). On stable, Check for updates says the update site has no firmware for this board on the stable channel.
- **The web interface on the card:** admin panel → **Overview** → **Interface update** → **Check for updates**, in WiFi Mode. Or copy the files by hand ([guide, 10.2](docs/INSTALL.md#102-the-web-interface-on-the-card)).

Travel never goes online by itself: it only asks for an update when an admin presses one of these buttons.

## Moving a unit to Travel's updates

A unit running firmware from anywhere else only accepts updates signed by that firmware's keys, and nothing over the air can change that, so moving it to Travel's updates takes one flash over USB. That includes Travel builds from before 1.0.0, which had no keys and called themselves 5.0.1. After that, firmware and interface updates come from this repository in the admin panel.

1. Flash Travel over USB, from the [flash page](https://tunlezah.github.io/travel/flash/) or with the release files or your own build ([guide, section 7](docs/INSTALL.md#7-flash-the-firmware-onto-the-board)). The admin panel's **Flash mode** button puts the board into download mode.
2. Keep the settings: on the flash page leave **"Erase device"** unticked; with esptool, use the normal (not the fresh-install) flash. That keeps the unit's own settings and the card as they are. A card still on an older default hotspot name becomes "Travel"; any other name is kept.
3. Check: admin panel, Firmware says "Updates from tunlezah/travel on GitHub. Accepts firmware signed with tunlezah-2026a (48d81a27654d0d3d) or tunlezah-2026b (1fdeadf36fe0dab5)". Compare those ids with the ones below and on [the update site](https://tunlezah.github.io/travel/).

Travel's release keys:

| Key | Id | SHA-256 of the public key |
|---|---|---|
| `tunlezah-2026a` (signs releases) | `48d81a27654d0d3d` | `48d81a27654d0d3d04e40153dace44f3a05ab48ad3ae83b847a09fcbca16dd0e` |
| `tunlezah-2026b` (offline backup) | `1fdeadf36fe0dab5` | `1fdeadf36fe0dab518de2804f52f71b57a200b1912375d537a193eef55a22ceb` |

They're compiled into the firmware from [`NomadReleaseKeys.h`](firmware/JcorpNomadProject/NomadReleaseKeys.h).

## Software Requirements

**Step by step, for every operating system: [docs/INSTALL.md](docs/INSTALL.md).** The summary:

The firmware builds with one script, from a pinned toolchain:

```bash
tools/build.sh                     # both boards, into dist/
```

`tools/build.sh` downloads arduino-cli 1.5.1, the **esp32 board package 3.3.3** and the exact libraries (`ArduinoJson` 7.3.0, `Async TCP` 3.6.0 by ESP32Async, `LVGL` 8.3.10, `SdFat` 2.3.0), checks every archive against the SHA-256 in `tools/build/toolchain.lock`, and builds both boards (`--board s3-usba` or `--board s3-usbc` for one). It needs x86-64 Linux (Windows through WSL2, or macOS with `--reproducible --docker`), bash, git (it builds from a git checkout), python3 and curl, and keeps its toolchain in `~/.cache/nomad-toolchain` (about 1.5 GB to download, about 7 GB once unpacked). `tools/flash-nomad.sh` builds with it and flashes a board over USB. ESP Async WebServer 3.12.1 is carried in the firmware (`firmware/JcorpNomadProject/src/AsyncWebServer`), with a limit on how much one request can ask for.

`tools/build.sh --reproducible` builds the committed source in a way anyone can repeat byte for byte; `--docker` does it in a pinned container. [docs/building-and-verifying.md](docs/building-and-verifying.md) explains how to check that a published build matches this source, how to build without over-the-air updates or with your own signing key, and how to decode a crash.

The Arduino IDE also works (esp32 board package 3.3.3 and the library versions above, exactly: mismatches are the most common build failure), but its builds are not byte-identical to the script's. The guide lists the IDE's board settings.

---

## Quick Start

The short version. Every step is explained in detail, with troubleshooting, in the **[compiling and installing guide](docs/INSTALL.md)**.

1. Flash the firmware from the [browser flasher](https://tunlezah.github.io/travel/flash/), or flash a release's files or your own build (`tools/build.sh` or the Arduino IDE) over USB ([guide](docs/INSTALL.md)).
2. Copy everything inside `/SD_Card_Template/` to the root of the card. Any exFAT or FAT32 card works as-is; you only need to format if the card is brand new or broken.
3. Place media in `/Movies`, `/Shows`, `/Books`, `/Music`, `/Gallery`, `/Files`, `/Games`, `/Cookbook`, `/Workshop`. (ZIMs, Maps and Translate packs get prepared with Travel Card Tools, see below.)
4. Insert the SD card and plug Travel into a USB port.
5. Look at Travel's screen: it shows its WiFi name (`Travel`) and password, and a QR code. Scan the code with your phone's camera, or join the WiFi and type the password. A build from this repository's source makes its own password the first time it starts (12 letters in three groups, like `kmpx-rtqe-wnab`, typed with the dashes) and keeps it. To compile in a password of your own instead, put `#define NOMAD_DEFAULT_AP_PASSWORD "your-password"` (8 to 63 characters) in `firmware/JcorpNomadProject/NomadLocal.h`, which git ignores.
6. Open the browser interface (most phones open it by themselves; otherwise go to `http://traveller.lan/`).
7. Open the admin panel: the gear icon, then **Admin page**. The first time, it asks you to set an admin password: tap **Show the code on Travel's screen**, type the 8-digit code that appears on Travel's screen, and choose a password of 10 or more characters (a few words in a row works well). Until then nobody, including you, can change Travel's settings. Then go to **Library index** → **Start scan**.
8. The first scan may take a few minutes on a big card.
9. Turn on the pages you want under **Pages** (Games, Maps, Archive, Translate, Cookbook, Workshop and Chat start hidden, and so does Play on TV), go back to the home screen and enjoy your media.
10. Optional: to join a network (a travel router, for Play on TV and TVs) instead of running a hotspot, open the admin panel → **WiFi Mode** and join it from there. It needs an admin password. What it still can't do, because Travel speaks plain HTTP:
    - Anyone on the same network who can capture traffic (anyone with its password, in practice) can copy the admin sign-in while you use it, or answer `traveller.local` in Travel's place. The sign-in itself never sends your password, but a captured one can be guessed at offline, which is why a long admin password matters. Your own travel router is better than a shared network.
    - The network's password and the admin password aren't on the card, so they don't leave with it or show up in USB mode. They are in Travel's own memory, which someone holding Travel and a computer can still read. Older copies of `settings.json` can stay in the card's free space until overwritten: if you've lent the card out, change that WiFi password.
    - A card moved to another unit doesn't take the network with it: that belongs to the device and the place.
    - Tick **Reconnect on every boot**, or Travel goes back to its hotspot whenever it's unplugged. With it ticked, a Travel that has just been plugged in waits up to 90 seconds for the network to appear, so it can share a power switch with the travel router it joins.
    - WiFi Mode joins a network with a name and password only. It can't get past a hotel network's sign-in page, so in a hotel let a travel router do that, or use the hotspot.
    - Going back to firmware from before this fork's WiFi Mode change finds no admin password on the card; set one again.

**Forgot a password?** The WiFi password is on the screen's QR code, and in the admin panel under Hotspot. For the admin password: unplug Travel, plug it back in, and once the main screen shows, hold the BOOT button for 10 seconds (within 2 minutes of plugging in). Travel shows a reset code and its WiFi details. Open the admin panel, choose "set a new password", and type the code within 10 minutes. Your old password keeps working until then. Don't hold BOOT while plugging in: that starts the chip's flashing mode (unplug and try again).

---

## Folder Structure

```
/Movies
    Interstellar.mp4
    Interstellar.jpg

/Shows
    /The Office
        S01E01 - Pilot.mp4
        S01E02 - Diversity Day.mp4
    The Office.jpg

    /Gravity Falls
        /Season 1
            S1E1 - Tourist Trapped.mp4
            S1E2 - The Legend of the Gobblewonker.mp4
        /Season 2
            S2E1 - Scary-oke.mp4
            S2E2 - Into the Bunker.mp4
        Alex Hirsch Interview.mp4
    Gravity Falls.jpg

/Books
    The Martian.pdf
    The Martian.jpg
    /How to Train Your Dragon
        book1.pdf
        book2.mp3
        book1.jpg
        book2.jpg
    How to Train Your Dragon.jpg

/Music
    track01.mp3
    /Artist1
        track01.mp3
        /Album1
            track02.mp3
    /PersonName
        /Playlist1
            track01.mp3
        /Playlist2
            track02.mp3

/Gallery
    image01.jpg
    video01.mp4

/Files
    document.pdf
    example.txt

/Games
    Pokemon Red.gb
    Pokemon Red.png
    Freedoom.wad
    Chess.html
    Go.html

/Cookbook
    Grandma's Chili.md
    Grandma's Chili.jpg
    /Desserts
        Brownies.md

/Workshop
    /Brackets
        shelf bracket.stl
        README.txt

/Maps
    /pennsylvania
        manifest.json
        (map data, built with Travel Card Tools)

/Translate
    manifest.json
    (language packs, installed with Travel Card Tools)

/Archive
    wikipedia_en_all_maxi.zim
    /.nomad-zim
        (search index, built by Travel Card Tools)

(plus the web interface files from SD_Card_Template, in the card's root)
```

---

## Supported Formats

- **Video:** `.mp4, .webm, .m4v` play everywhere. `.mkv, .avi, .mov` are listed too, but whether they play is down to your browser (Safari is usually fine with `.mov`, Chrome usually is not with `.mkv`). Remux to `.mp4`, or run **Fix videos** in Travel Card Tools.
- **Audio:** `.mp3, .flac, .wav, .ogg, .aac, .m4a`, plus `.opus` with the same browser caveat as above.
- **Subtitles:** `.srt` and `.vtt` - drop them next to the video with the same name. `Movie.srt` or `Movie.en.srt` both attach, language suffixes become selectable tracks, and `.srt` is converted to WebVTT on the fly because browsers render nothing for raw SRT. `.ass`, `.ssa` and `.sub` files are recognised but not shown yet: convert them to `.srt` (ffmpeg can). Travel Card Tools' **Subtitles** job saves the text tracks inside an MKV or MP4 as `.srt` files.
- **Books:** `.pdf, .epub, .cbz, .cbr`
- **Images:** `.jpg, .jpeg, .png, .webp, .gif, .avif` in Gallery (`.bmp` opens in Files, not Gallery)
- **Archives:** `.zim` (offline Wikipedia and other ZIM-format wikis). These need preparing: you can't just drop a `.zim` in. Add them with **Add ZIM archives** in [Travel Card Tools](#travel-card-tools).
- **Games:** ROMs for NES, SNES, Game Boy, Game Boy Color, GBA, Genesis and Master System (their emulators are on the card), `.wad` files for DOOM, plus `.html` files for built-in games. N64 and PlayStation games show only once you add an emulator core for them to `/EmulatorJS/data/cores`: Travel never fetches one from the internet.
- **Maps:** map packs built with Travel Card Tools, in `/Maps`
- **Recipes:** `.md`, `.cook`, or `.json` files in `/Cookbook`
- **3D Models:** `.stl`, `.3mf`, `.obj` in `/Workshop`
- **Translation:** language packs installed into `/Translate` with Travel Card Tools

---

## Travel Card Tools

Some content needs a one-time prep step on your computer before Travel can use it: ZIM archives, maps and translation packs. **Travel Card Tools** ([`tools/card-tools`](tools/card-tools/README.md)) does that, along with adding media, checking a card, fixing videos and rebuilding the index, all from one menu on Windows or Linux.

A copy comes on every card as `Travel-Card-Tools.zip`, so you always have one with you. Its format option names the card "Travel", which is also the name a computer shows for the drive in USB mode.

---

## Roadmap

What Travel still needs (a stable release, Play on TV on a real Chromecast, photos, a hotel setup guide and more) is in [todo.md](todo.md).

---

## License

GPL-3.0-or-later ([LICENSE](LICENSE)); the case models are CC BY-SA 4.0. Build it, change it, sell it, as long as you share the source with whoever gets it and give your version its own name and logo. If you sell units, take the SNES and Genesis emulator cores off their cards: their licences forbid commercial use. [LICENSING.md](LICENSING.md) explains what's covered, and [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md) lists the other projects that ship with it.

Contributions via pull requests are welcome.
