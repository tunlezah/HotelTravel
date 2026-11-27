<p align="center"><img src="brand/travel-mark.svg" alt="" width="96"></p>

# <div align="center">Travel</div>

> **Travel is [tunlezah/nomad](https://github.com/tunlezah/nomad), a fork of [Jcorp Nomad](https://github.com/Jstudner/jcorp-nomad) by Jcorp Tech, under its own name and logo.** It adds the security fixes in [docs/security-fixes](docs/security-fixes/README.md), and its firmware and interface updates come from this repository, signed with this fork's own keys (see [Moving a Jcorp Nomad to Travel](#moving-a-jcorp-nomad-to-travel)). The "Jcorp" and "Nomad" names and logos belong to Jcorp Tech, and Travel's are this fork's ([LICENSING.md](LICENSING.md)). Where this README talks about buying, building or supporting a Nomad, or about Nomad's history, it is the original author's product and words, and the store and Ko-fi links are theirs. The photos show the Jcorp Nomad hardware Travel runs on.

<div align="center">
  <img src="NomadCoverMk5.jpg" alt="The Jcorp Nomad hardware Travel runs on" width="800">
</div>

<p align="center"><b>A portable, offline media server powered by the ESP32-S3 in a thumbdrive form factor.</b><br>
Stream movies, music, books, and shows anywhere - no internet required.</p>

<p align="center">
  <img src="https://img.shields.io/badge/license-GPL--3.0-blue.svg" alt="License: GPL-3.0" />
  <img src="https://img.shields.io/badge/platform-ESP32--S3-orange" alt="Platform: ESP32-S3" />
  <img src="https://img.shields.io/badge/status-stable-brightgreen" alt="Status: Stable" />
</p>

<p align="center">
  <a href="docs/INSTALL.md"><b>Compile &amp; Install Guide</b></a> &nbsp;|&nbsp;
  <a href="https://nomad.jcorptech.net"><b>Buy a Prebuilt Nomad</b></a> &nbsp;|&nbsp;
  <a href="https://ko-fi.com/jcorptech"><b>Support on Ko-fi</b></a>
</p>

## What is Travel

Travel, like the Jcorp Nomad it is built on, is an open-source offline media server designed for travel, remote work, classrooms, camping, and more. It's the size of a USB drive and plugs straight into a USB port for power. It runs entirely on an ESP32-S3, creates a local Wi-Fi hotspot, and serves media through a browser interface. Multiple users can access separate media streams simultaneously, all without internet access.

This project is compact, easy to modify, and includes optional 3D-printable hardware. Both firmware and web interface are fully open-source.

<p align="center">
  <img src="NomadMk5Spin.gif" alt="Nomad spinning, showing its screens" width="720">
</p>

---

## Get a Nomad

### Build It Yourself (Recommended)

I strongly recommend building your own Nomad. It's not a very difficult project, if you can follow instructions and plug in a USB drive, you can do it. The parts are cheap, widely available, and the whole build takes under an hour. See Hardware Requirements and Quick Start below, or follow the step-by-step **[compiling and installing guide](docs/INSTALL.md)**. If nothing else please check out the DIY option before purchasing. 

### Buy a Prebuilt

That said, I also won't say no to money. If you'd rather skip the DIY and get a ready-to-go unit, prebuilt Nomads are available at **[nomad.jcorptech.net](https://nomad.jcorptech.net)**.

Every Nomad, whether you build it or buy it, runs the same open-source firmware and web interface. When new features and updates are released, you can always flash the latest code yourself to stay up to date. 

### Support Development

If you just want to support the project, donations are always appreciated:  
**[ko-fi.com/jcorptech](https://ko-fi.com/jcorptech)**

---

## What's New in Mk5

Mk5 is mostly a stability pass. I went through the whole thing looking for ways it falls over in real use (power pulled mid save, a busy card, a phone walking off mid film) and fixed what I could find. On top of that I have added full screen updates for all the status's that used to be text.

<p align="center">
  <img src="NomadMk5Scan.gif" alt="Nomad's screen scanning the card, then indexing" width="280">
  &nbsp;&nbsp;
  <img src="NomadMk5Update.gif" alt="Nomad's screen updating its firmware" width="280">
</p>

- **First run (this fork):** Travel makes its own WiFi password and shows it on the screen, and the admin page stays locked until you set an admin password with a code from the screen. Before, everyone on the WiFi was admin until a password was set. A forgotten admin password is reset with the BOOT button, no PC needed.
- **A new look (this fork):** a home screen with a search, cards for the sections the admin has switched on and a More card for the rest, one header on every section, and an Appearance panel (the gear) open to everyone: light, dark or match the device, six palettes plus the old themes, and your own colours, kept in your browser. The admin can still save one look as everyone's default.
- **WiFi Mode, hardened (this fork):** WiFi Mode needs an admin password. Travel now answers only to its own address and its own names (`traveller.local`, `traveller`, `traveller.lan`, `traveller.home`, `traveller.home.arpa`: not "travel", because `.travel` is a real internet domain that others control); any other name is sent to its address, so a web page elsewhere can't take it over by pointing a name at it. Other sites can no longer read Travel's files (no CORS) or send it changes. The home network's name and password, and the admin password, are kept in Travel itself, not on the card. TVs on the home network find Travel only if you tick "Let TVs on this network find Travel".
- **Admin sign-in (this fork):** Sign in again after updating. The sign-in is now a cookie no page or document on Travel can read, and "Keep me signed in" lasts 30 days (14 if unused). Travel asks for the admin password again before big changes: updates, the admin or WiFi password, WiFi Mode, and changing the pages themselves.
- **Visitor uploads are off until you turn them on (this fork):** Admin, Pages, Upload. With it on, visitors can add photos to Gallery and files to Files and write recipes in Cookbook, and that's all: films, archives, maps and everything else can only be changed by the signed-in admin. A card that had uploads on from an older version starts with them off, and the admin page says so once.
- **Fancy Screens:** Starting up, indexing, card scans, USB mode, card problems, updates and shutting down each get a full screen page now instead of text in the corner. Indexing shows what it's on and a live count, and a card scan draws a ring of what's on the card by type. The main page keeps its layout with cleaner text and icons. This does add a bit of load during tasks, but I deemed it manageable. 
- **QR code to join:** The main screen can show a QR code in place of the logo. Scan it and your phone joins the hotspot, no typing. In WiFi Mode it opens Travel's address instead. Turn it on or off in the admin panel under Screen.
- **Card full:** The storage bar turns red and says Card full as well as disabling uploads. Uploads also stop a little before the card fills, so settings can still save.

- **Unplugging is safer:** Killing power in the middle of a settings save could reset your hotspot name and password back to the defaults. Settings get swapped in safely now, and put back on the next start if a save got cut off. Restart, shutdown and USB mode also finish saving before they run.
- **Card problems:** If the card gets pulled or stops answering, the screen shows that and Travel restarts on its own once the card is back to reset. A card it can't read now provides a reason instead of just "No SD card". Card reads also get a second try unlike before. 
- **Indexes can't come out half built:** A card hiccup during a scan could publish an index with most of your library missing. Now it keeps the old index and tries again, and a reindex from the admin panel always rebuilds.
- **Players recover on their own:** If Travel is busy or restarts mid film, Movies and Shows pick back up where you were instead of sitting on a black screen. Closing a player also frees its slot right away for someone else.
- **Archive pictures don't come back broken:** Under load, pictures in archives sometimes arrived a few hundred bytes short. That was a bug in the web library, fixed by updating it.
- **Big deletes don't freeze everyone:** Deleting a season or a big folder used to stall every phone until it finished, and could crash the device. It runs in the background now.
- **OPDS is fast:** The book feed for e-reader apps went from about 9 seconds to half a second. (no surprises I set it up wrong originally)
- **Older phones:** The pages work on older iPhones again, a few newer bits of code were leaving them blank.
- **MORE RAM!:** About 5 KB freed up from the screen driver, which goes straight to streaming. (we take what we can get)
- **Library Change:** Async TCP moved up a version (see Software Requirements); the firmware won't compile against the old one. ESP Async WebServer now comes with the firmware, so there's one library fewer to install.
- **Chat times:** Chat takes the time from active users, so one phone with the wrong clock doesn't throw everyone's messages out of order.
- **FAT32 free space is right:** Travel no longer trusts the estimate, and does its own count (many people had an issue with the usage reporting wrong over time.)

I also got to test away from the dorm this time. With less traffic around, Nomad carried about 8 to 9 Mbit/s in total, which is 4 films at full quality, 6 if they're around 1.4 Mbit/s each, or 8 at the 480p preset. Which matches the original goals / older versions (I was getting worried about it for awhile)

## Features

- **exFAT & FAT32:** Any card format, auto detected at boot. Cards over 32GB and files over 4GB both work.
- **WiFi Mode:** Join an existing WiFi network instead of running the hotspot, with automatic fallback so you can't lock yourself out. Also the fix for TV sticks that won't do anything on a network with no internet.
- **TV Support (DLNA):** Shows up as a media server for smart TVs, VLC, Kodi and friends, with cover art and seeking.
- **Play on TV (this fork):** Movies and Shows get a TV button: Travel plays the film on a Chromecast on the same network and the phone becomes the remote (pause, seek, volume, subtitles, next episode). Travel does the casting itself, so it works from any phone browser, iPhones included, with no app. WiFi Mode only, off until the admin turns it on (Admin, Pages). See [docs/play-on-tv.md](docs/play-on-tv.md).
- **Offline Encyclopedia:** ZIM archives (Wikipedia, Gutenberg, TED and others) served by Travel itself, with fast search.
- **Offline Maps:** Vector map packs with place search, Nearby, and turn by turn directions with voice and rerouting.
- **Offline Translation:** In-browser translation between installed language pairs, with a conversation mode, no internet ever.
- **Games:** ROMs play in the browser through EmulatorJS (the cores ship on the card), plus ten built-in games and DOOM (this is here so I can say it runs doom, you must keep this on the card it is load bearing.. I swear lol)
- **Local Multiplayer:** Two player game rooms over Travel's own WiFi, no internet needed.
- **Watch Together:** Pick something as a group and everyone watches it at the same moment.
- **Chat:** A simple local chat room for everyone connected to Travel.
- **Cookbook:** Recipe library with tick-off ingredient and step checklists.
- **Workshop:** 3D-print model library with an in-browser STL/3MF/OBJ preview.
- **Subtitles:** Sidecar subtitle files attach themselves to a video by filename, with selectable language tracks.
- **Firmware Updates:** Update from the admin panel with a signed build, no PC needed, and it rolls back on its own if the new one fails.
- **Interface Updates (this fork):** Admin panel, Overview, Interface update, Check for updates (in WiFi Mode). Travel installs only interface builds signed by this project's key: it checks the signed list itself, then takes each file only if it matches. No re-copying the SD template.
- **Admin Panel:** Device controls, library indexing, per page switches, Activity, card health, themes and a WiFi QR code, behind a sign in.
- **Themes:** 28 built in, plus a Theme Customizer for making your own.
- **File Browser:** Upload, rename, delete, download, and inline file editing. (Recommended to use a PC)
- **Global Search:** Quickly find media across all categories from the Menu page.
- **Music Player:** Background playback with no gap between songs, subdirectory playlists and a Queue.
- **Movies & Shows:** Season and special folder support, Up next, seek previews and resume on every episode.
- **Digital Library:** EPUB, PDF, a Comic/Webtoon reader, audiobooks, and read aloud for e-books.
- **Gallery & Files:** Photo viewer with folders and thumbnails, and Files opens docs, slides and sheets. Visitors can add to them when you turn uploads on in the admin panel (off by default).
- **Captive Portal:** Joining the hotspot opens Travel on its own.
- **Mobile-Friendly UI:** Built for phones first.

---

## Hardware Compatibility

Travel, like Nomad, is built specifically for the **Waveshare ESP32-S3 Dev Board (1.47" LCD version)**. Due to the number of low-level tricks used to squeeze this much functionality out of the hardware, it is difficult to get Nomad running on other boards.

If you want to run it on a different board, start with the original author's **[Nomad Lite](https://github.com/Jstudner/jcorp-nomad-lite)**. It's the bare-bones version of Nomad for almost any ESP32 with a microSD card or SD module, focused on streaming the basic media types, and it reads the same card as a full Nomad. New boards get added there, see [Adapting it to your board](https://github.com/Jstudner/jcorp-nomad-lite#adapting-it-to-your-board).

There's also an [ESP32-P4 branch](https://github.com/Jstudner/jcorp-nomad/tree/esp32-p4) for two of Waveshare's P4 boards.

---

## Hardware Requirements

- **Waveshare ESP32-S3 Dev Board (USB A Version)** - [Amazon Link](https://amzn.to/4ktB6oT)

  **OR**
- **the ESP32-S3-LCD-1.47B (USB C Version)**  [Amazon Link](https://link.amazon/B03vYZlXB)

  Drawings and a 3D model of both boards are on [Waveshare's wiki](https://www.waveshare.com/wiki/ESP32-S3-LCD-1.47).

- **microSD card, (16-128GB recommended, up to 2TB)**
  [Amazon Link](https://amzn.to/44tM1c4)

- **SD-Card Extender (optional, Ideal for the 3DP case)**
  [Amazon Link](https://amzn.to/45IWIJz)

- **A USB port to plug it into** (a computer or similar to flash it from)
- **Optional:** 3D-printed enclosure (STL files included)

### Case

<p align="center">
  <img src="NomadMk5Explode.jpg" alt="Nomad Mk5 exploded case view" width="700">
</p>

The case slides together **front-to-back**, so there's no direct pressure on the screen, which was a common cause of cracked screens on the old top-to-bottom case. The buttons stay exposed on the outside, so you can still flash firmware or hit the boot button without taking it apart.

<p align="center">
  <img src="NomadMk5Printed.jpg" alt="Nomad in its 3D-printed case" width="600">
</p>

---

## Flash It From Your Browser

**This fork:** its own flash page, **[tunlezah.github.io/nomad/flash](https://tunlezah.github.io/nomad/flash/)**, goes live with this fork's first release. It flashes this fork's firmware, which takes updates from this repository. The original author's site, described below, flashes the original firmware, which takes updates only from the original author.

If you would rather skip Arduino IDE entirely, **[nomadflash.jcorptech.net](https://nomadflash.jcorptech.net)** does the setup from a browser tab. The firmware is already compiled, so there is nothing to install and no library versions to line up. This system will lag a bit behind on the latest version, but makes setup much easier for most users. 

It covers three things:

- **Flash the firmware.** Plug Nomad into a USB port, pick a build, and it writes the bootloader, partition table and app in one image. Takes less than a minute.
- **Set up the SD card.** Copies the web interface onto the card and creates every media folder Nomad uses, including Games, Maps, Cookbook and Workshop. There is an optional test set of placeholder content if you want to see every page working before you load your own media.
- **Update an existing card.** Replaces only the interface files and leaves your media alone. (still WIP)

Both the main and experimental builds are included, and each is offered for both boards:

- **USB-A** for the ESP32-S3-LCD-1.47
- **USB-C** for the ESP32-S3-LCD-1.47B

Pick the one matching the connector on your board. The two differ only in which pin drives the LCD backlight, so flashing the wrong one boots fine but leaves the screen non-functional.

Formatting is the one step it cannot do, because a web page has no access to drives or partitions. You usually do not need it, since exFAT, FAT32 and FAT16 cards all mount as they come. If a card does need formatting, the site prints the exact command for Windows, macOS or Linux. I recommend a clean format just to get a good baseline and clear out any files from the manufacturer. 

**Requires Chrome, Edge or Opera on a desktop.** It uses Web Serial and the File System Access API, which Firefox and Safari do not implement, neither will work on iOS or Android unfortunately.

---

## Moving a Jcorp Nomad to Travel

A Jcorp Nomad running the original firmware only accepts updates signed by the original author, and nothing over the air can change that, so moving it to Travel takes one flash over USB. After that, firmware and interface updates come from this repository in the admin panel.

1. Open **[tunlezah.github.io/nomad/flash](https://tunlezah.github.io/nomad/flash/)** in Chrome or Edge on a computer, or Chrome on Android, and plug the unit in. The admin panel's "Flash mode" button puts it into download mode.
2. Pick USB-A or USB-C to match your board, choose Install, and **leave "Erase device" unticked**. That keeps the unit's own settings and your card as they are. A card still on the hotspot name "Nomad" or "Jcorp_Nomad" becomes "Travel"; any other name is kept.
3. Check: admin panel, Firmware says "Updates from tunlezah/nomad on GitHub. Accepts firmware signed with ..." and a key id. Compare that id with the one on the flash page and in this repository's release notes.

The key ids are listed here once the owner has made the keys. A Nomad still on the original firmware keeps working and keeps following the original author's updates.

## Software Requirements

**Step by step, for every operating system: [docs/INSTALL.md](docs/INSTALL.md).** The summary:

The firmware builds with one script, from a pinned toolchain:

```bash
tools/build.sh                     # both boards, into dist/
```

`tools/build.sh` downloads arduino-cli 1.5.1, the **esp32 board package 3.3.3** and the exact libraries (`ArduinoJson` 7.3.0, `Async TCP` 3.6.0 by ESP32Async, `LVGL` 8.3.10, `SdFat` 2.3.0), checks every archive against the SHA-256 in `tools/build/toolchain.lock`, and builds both boards (`--board s3-usba` or `--board s3-usbc` for one). It needs Linux (or macOS/Windows with `--docker`), bash, python3 and curl, and keeps its toolchain in `~/.cache/nomad-toolchain` (about 1.5 GB to download, about 7 GB once unpacked). `tools/flash-nomad.sh` builds with it and flashes a board over USB. ESP Async WebServer 3.12.1 is carried in the firmware (`firmware/JcorpNomadProject/src/AsyncWebServer`), with a limit on how much one request can ask for.

`tools/build.sh --reproducible` builds the committed source in a way anyone can repeat byte for byte; `--docker` does it in a pinned container. [docs/building-and-verifying.md](docs/building-and-verifying.md) explains how to check that a published build matches this source, how to build without over-the-air updates or with your own signing key, and how to decode a crash.

The Arduino IDE still works (esp32 board package 3.3.3 and the library versions above, exactly: mismatches are the most common build failure), but its builds are not byte-identical to the script's.

If you would rather not deal with the library alignment and scary software, use the browser flasher above its very cool. 

---

## Quick Start

The short version. Every step is explained in detail, with troubleshooting, in the **[compiling and installing guide](docs/INSTALL.md)**.

1. Flash the ESP32-S3 firmware from `/firmware/` (compile it with `tools/build.sh` or the Arduino IDE, see the [guide](docs/INSTALL.md)), or use the browser flasher above.
2. Copy `/SD_Card_Template/` files onto the card. Any exFAT or FAT32 card works as-is, you only need to format if the card is brand new or broken.
3. Place media in `/Movies`, `/Shows`, `/Books`, `/Music`, `/Gallery`, `/Files`, `/Games`, `/Cookbook`, `/Workshop`. (ZIMs, Maps and Translate packs get prepped with Travel Card Tools, see below.)
4. Insert the SD card and plug Travel into a USB port.
5. Look at Travel's screen: it shows its WiFi name (`Travel`) and password, and a QR code. Scan the code with your phone's camera, or join the WiFi and type the password. A build from this repository's source makes its own password the first time it starts (12 letters in three groups, like `kmpx-rtqe-wnab`, typed with the dashes) and keeps it. To compile in a password of your own instead, put `#define NOMAD_DEFAULT_AP_PASSWORD "your-password"` (8 to 63 characters) in `firmware/JcorpNomadProject/NomadLocal.h`, which git ignores.
6. Open the browser interface (most phones open it by themselves; otherwise go to `http://traveller.lan/`).
7. Open the admin panel (gear icon). The first time, it asks you to set an admin password: tap **Show the code on Travel's screen**, type the 8-digit code that appears on Travel's screen, and choose a password of 10 or more characters (a few words in a row works well). Until then nobody, including you, can change Travel's settings. Then go to **Library index** → **Start scan**.
8. The first scan may take a few minutes on a big card.
9. Return to Menu page and enjoy your media!
10. Optional: to serve your home network (and TVs) instead of running a hotspot, open the admin panel → **WiFi Mode** and join your network from there. It needs an admin password. What it still can't do, because Travel speaks plain HTTP:
    - Anyone on the same network who can capture traffic (anyone with its password, in practice) can copy the admin sign-in while you use it, or answer `traveller.local` in Travel's place. The sign-in itself never sends your password, but a captured one can be guessed at offline, which is why a long admin password matters. A guest network, or one that keeps devices apart, is still the better choice.
    - The home network's password and the admin password are no longer on the card, so they don't leave with it or show up in USB mode. They are in Travel's own memory, which someone holding Travel and a computer can still read. Older copies of `settings.json` can stay in the card's free space until overwritten: if you've lent the card out, change the home WiFi password.
    - A card moved to another Travel doesn't take the home network with it: that belongs to the device and the place.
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
        (map data, prepped with Travel Card Tools)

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
- **Subtitles:** `.srt, .vtt, .ass, .ssa, .sub` - drop them next to the video with the same name. `Movie.srt` or `Movie.en.srt` both attach, language suffixes become selectable tracks, and `.srt` is converted to WebVTT on the fly because browsers render nothing for raw SRT.
- **Books:** `.pdf, .epub, .cbz, .cbr` 
- **Images:** `.jpg, .jpeg, .png, .webp, .gif, .bmp, .avif` 
- **Archives:** `.zim` (offline Wikipedia and other ZIM-format wikis), needs special processing, you cant just drop a .zim in sadly. Prep them with [Travel Card Tools](#travel-card-tools) first.
- **Games:** ROMs for the systems EmulatorJS supports (GB, GBC, GBA, NES, SNES, Genesis, and others), `.wad` files for DOOM, plus `.html` files for built-in games
- **Maps:** map packs from Travel Card Tools, dropped into `/Maps`
- **Recipes:** `.md`, `.cook`, or `.json` files in `/Cookbook`
- **3D Models:** `.stl`, `.3mf`, `.obj` in `/Workshop`
- **Translation:** language packs installed into `/Translate` with Travel Card Tools

---

## Travel Card Tools

Some content needs a one-time prep step on your computer before Travel can use it: ZIM archives, maps and translation packs. Travel Card Tools ([tools/card-tools](tools/card-tools), from the original author's [Nomad Tools](https://github.com/Jstudner/Nomad-Tools)) does that, along with adding media, checking a card, fixing videos and rebuilding the index, all from one simple menu on Windows or Linux.

A copy comes on every Travel card as `Travel-Card-Tools.zip`, so you always have one with you. Its format option names the card "Travel", which is the name a computer shows for the drive in USB mode.

---

## What's Next

**Gallion** - A long overdue update, I have been putting some time into this. Gallion is still a ways off as accounts are scary and I hate them. One of the main features of Gallion over Voyager is that it is a full media system comparable to jellyfin. its meant to serve as a community hub and be always active. As a result the testing is evil and horrible, its way more complex than Nomad and a lot less fun to work on. Not sure when it will be published, but I am hoping to get everything at least kinda working so I can publish it soon. 

---

## Project Inspiration

Inspired by my experience running a Jellyfin server, I wanted a portable, low-cost solution for offline media streaming. Challenges with SBCs (Raspberry Pi, etc.) included high power usage, heat, and instability.

Nomad focuses on delivering:

- Offline access
- Wide device compatibility
- Simple frontend for media browsing and playback
- Multiple user support
- High customization potential

The ESP32-S3 provides enough performance to handle these requirements efficiently, in a pocket-sized form factor.

---

## License

[GPL-3.0](LICENSE). Build it, change it, sell it, as long as you share the source with whoever gets it and give your version its own name. The Jcorp, Nomad and Travel names and logos aren't covered. See [LICENSING.md](LICENSING.md) for what's what.

---

## Credits

Developed by **Jackson Studner (Jcorp Tech)**.
Inspired by open-source offline media projects. Contributions via PRs welcome.

<p align="center">
  <a href="https://ko-fi.com/jcorptech"><img src="https://ko-fi.com/img/githubbutton_sm.svg" alt="Support on Ko-fi"></a>
</p>
