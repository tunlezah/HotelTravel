# 16 Documentation, user-facing wording outside the web pages, and licensing notices: removal guide

Baseline commit `ecaa43cd209c3cfedd163482529b4a0f952d3acd`, researched 2026-11-29. Every line
number below is from that commit. Research only: nothing in the repository was changed except
this file.

**Summary.**
- **What goes:** every sentence in the user-facing documents that promises, explains, licenses or
  lists Maps, Archive/ZIM, Chat, Watch Together, Games/EmulatorJS, Books/readers, the visitor
  Files section, Translate, Cookbook or Workshop; the notices for the 20 third-party components
  that leave with them; and the sample-content rows for removed folders.
- **What changes:** the product story. README and `docs/INSTALL.md` are rewritten router first
  (Travel plugs into a travel router, tested with a GL.iNet Beryl, which powers it and provides
  the internet; Travel joins it in WiFi Mode) with four sections: Movies, Shows, Music, Gallery.
- **Size:** 14 documents edited (about 160 separate edits, counted per file in §4), 10 historical
  documents get a dated note instead of a rewrite, 10 card-tools screenshots become obsolete and 4
  need retaking.
- **Biggest risk:** deleting a notice for something that still ships, or keeping a promise for
  something that no longer does. Both were checked against the files (§5, §10). The second
  biggest is the card tools' README, which ships inside `Travel-Card-Tools.zip`: editing it
  without rebuilding the zip fails CI (`tools/card-tools/check-zip.sh`).

Words used here: "section" means a visitor-facing page group (Movies, Shows, Music, Gallery).
"Owner decision" refers to the open items in the brief (§1, "Owner decisions"); where the wording
depends on one, both variants are written and labelled **[A]** and **[B]**.

---

## 1. What this area is

The documents a person reads before, while and after using Travel, and the notices that say
whose work ships with it:

| Document | Read by | What it does today |
|---|---|---|
| `README.md` (327 lines) | everyone, first | product story, features, hardware, quick start, folder layout, formats, licence summary |
| `docs/INSTALL.md` (948) | builders and first-time owners | step by step from parts to first start, card setup, updates, troubleshooting |
| `docs/play-on-tv.md` (292) | owners using a Chromecast | Play on TV design, routes, tests |
| `docs/building-and-verifying.md` (158) | builders, verifiers | reproducible builds, signing, interface releases |
| `todo.md` (248), `todo-plan.md` (662) | owner, agents | open work, and the 2026-11-27 investigation of it |
| `LICENSING.md` (109), `THIRD-PARTY-NOTICES.md` (117) | anyone redistributing | what licence covers what; other people's components |
| `brand/README.md` (35) | anyone rebuilding the logo | where the logo files go |
| `docs/security-fixes/*` (10 files) | agents, reviewers | decision records of the security work, 2026-11-25 to 28 |
| `tools/card-tools/README.md` (380) | card-tools users (ships in the zip) | every card-tools job |
| `tools/handbrake/README.md` (19) | owners encoding video | HandBrake preset |
| `tools/release/site/index.html`, `flash.html` | visitors to the Pages site | update site and flash page |
| `.github/workflows/*.yml` headers | contributors | what CI does |
| `firmware/JcorpNomadProject/src/AsyncWebServer/README.md` | contributors | the carried web server's patches |

Files read **in full**, every line: `README.md`, `docs/INSTALL.md`, `docs/play-on-tv.md`,
`docs/building-and-verifying.md`, `todo.md`, `todo-plan.md`, `LICENSING.md`,
`THIRD-PARTY-NOTICES.md`, `brand/README.md`, `docs/security-fixes/README.md`, `6.1`, `6.2`,
`6.3`, `6.4`, `6.5`, `R-ui-redesign-spec.md`, `tools/card-tools/README.md`,
`tools/handbrake/README.md`, both site pages, both workflow headers (to the `name:` line),
`src/AsyncWebServer/README.md`. Files **read in part plus a full keyword grep** (see §13):
`6.6-signed-interface-updates.md`, `6.7-reproducible-builds-and-signing-tools.md`,
`U-update-hosting-on-your-repo.md` (header notes, §1, §2 rows 11-12, §4.6 and every grep hit read
in context). Those three are only touched by a dated note, so no line-level edit depends on the
unread lines; marked **PARTLY READ** where it matters.

---

## 2. Inventory

| Path | Action | What | Evidence |
|---|---|---|---|
| `README.md` | EDIT (rewrite of product story) | 52 edits, §4.1 | read in full |
| `docs/INSTALL.md` | EDIT | 24 edits, §4.2 | read in full |
| `docs/play-on-tv.md` | EDIT | 2 edits, §4.3 | `:23`, `:47` |
| `docs/building-and-verifying.md` | EDIT | 1 edit, §4.4 | `:96` |
| `todo.md` | EDIT | 21 edits, §4.5 and §8 | read in full |
| `todo-plan.md` | EDIT (dated note only) | 1 edit, §6 | read in full |
| `LICENSING.md` | EDIT | 3 edits (+1 owner decision), §4.6 | `:10`, `:20-22`, `:65-73` |
| `THIRD-PARTY-NOTICES.md` | EDIT | 14 edits, §4.7, table §5 | read in full, every path checked |
| `brand/README.md` | EDIT | 4 edits, §4.8 | `:10`, `:13`, `:25`, `:28` |
| `tools/card-tools/README.md` | EDIT (ships in the zip: REGENERATE `SD_Card_Template/Travel-Card-Tools.zip` after) | 33 edits, §4.9 | read in full |
| `docs/security-fixes/README.md` | EDIT (dated note) | 1 | §6 |
| `docs/security-fixes/6.1` … `6.7`, `R`, `U` | EDIT (dated note each; 6.7 optional) | 1 each | §6 |
| `tools/handbrake/README.md` | KEEP | names "Nomad" (pre-existing, not this cleanup) | `:3-4` |
| `tools/release/site/index.html`, `flash.html` | KEEP | nothing about removed sections | read in full |
| `.github/workflows/firmware.yml`, `publish-channels.yml` headers | KEEP (headers) | the header comment names no removed feature; the **job bodies** do (zimtest etc.): other guides | `firmware.yml:1-19` |
| `src/AsyncWebServer/README.md`, `LICENSE` | KEEP | the web server stays | read in full |
| `tools/card-tools/docs/screens/30-zim-add.png`, `31-zim-add-search-index.png`, `32-zim-speed-up.png`, `60-speed-up-games.png`, `71-map-tiles-download.png`, `73-map-sizes-sets.png`, `76-shrink-map-tiles.png`, `79-build-maps-what-it-gets.png`, `80-build-maps-run.png`, `86-translation-download.png` | DELETE (10 files) | screenshots of removed jobs; only `tools/card-tools/README.md` references them | §7 |
| `tools/card-tools/docs/screens/02-main-menu.png`, `10-add-media-pick-folder.png`, `20-check-card-fresh.png`, `40-pictures.png`, `61-rebuild-index.png` | REGENERATE (retake) or DELETE with their README lines | show removed menu items / folders | viewed, §7 |
| `docs/security-fixes/assets/nomad-ui-mockup.png` | KEEP (historical) | shows Books, Files, Games, Maps, Cookbook, Workshop | viewed, §7 |
| root `Nomad*.png/jpg/gif`, `docs/Nomad Technical Diagram.png` | owner decision (unchanged by this cleanup) | Jcorp's photos; no removed section is the subject | §7 |

Other guides delete the components behind the notices (`SD_Card_Template/assets/leaflet/`,
`assets/maps/`, `EmulatorJS/`, `src/xz`, `src/zstd`, …). This guide only deletes their notices,
and only once those files are gone (§11).

---

## 3. Whole files and folders to delete

Only the 10 card-tools screenshots listed in §2 (1 folder, 10 of its 20 files, 618,062 bytes in
total: 76112+66703+63796+29321+52230+86018+35954+62829+50207+59000).

Pass D for each: `git grep -n "docs/screens/<name>"` finds only `tools/card-tools/README.md`
(lines 80, 82, 95, 156, 198, 211, 213, 219, 224, 241), and those lines are deleted in §4.9. The
binary zip `SD_Card_Template/Travel-Card-Tools.zip` holds copies; it is rebuilt by
`tools/card-tools/build-zip.sh` (owned by the card-tools guide). Check `build-zip.sh` and
`check-zip.sh` take the folder as it is (they zip the tree; no file list was found naming the
screens: `git grep -n "screens" tools/card-tools/*.sh tools/card-tools/dev` prints nothing
relevant). **UNVERIFIED** that `cardzip.py` has no explicit list; the card-tools guide owns it.

---

## 4. Edits, file by file

Each edit: line, current text (quoted, trimmed with … only where the rest of the line is
unchanged), action. Apply top to bottom; line numbers are the baseline's, so apply from the
**bottom of each file upwards** if editing in place, or use the quoted text to find the place.

### 4.1 `README.md` (52 edits)

Owner-decision variants used here:
- **[H-A]** the hotspot stays a way to use Travel (no router); **[H-B]** the hotspot is only
  for setting a unit up and for when the router isn't there.
- **[W-keep]** / **[W-remove]** Watch Together (working assumption: remove).
- **[F-keep]** / **[F-remove]** the admin file browser (working assumption: keep).
- **[U-gallery]** visitor uploads kept for Gallery (working assumption) / **[U-none]** removed.

1. **`:7-8`** `<p align="center"><b>A portable, offline media server on an ESP32-S3, the size of a USB stick.</b><br>` / `Pack it with your charger, and your own films, shows, music and books play on the phones, tablets and laptops you brought, and on the hotel TV through a Chromecast.</p>`
   → reword both lines to:
   ```
   <p align="center"><b>A pocket media server on an ESP32-S3, the size of a USB stick.</b><br>
   Plug it into your travel router, and your own films, shows, music and photos play on the phones, tablets and laptops you brought, and on the hotel TV through a Chromecast.</p>
   ```
2. **`:27-36`** (the whole "What is Travel" body, from `Travel is an open-source offline media server…` to `…and the case can be 3D printed.`) → replace with the text in §4.1a below.
3. **`:38`** `**Status:** …Play on TV is built and tested on a PC but hasn't been tried on a real Chromecast yet. What's left is in [todo.md](todo.md).` → keep the line, but replace the sentence `Play on TV is built and tested on a PC but hasn't been tried on a real Chromecast yet.` with `Play on TV is built and tested on a PC but hasn't been tried on a real Chromecast yet. Travel 2.0 [or whatever version ships this cleanup] is the first release with only Movies, Shows, Music and Gallery; a unit updated from 1.0.x keeps the files you added to the removed sections' folders on its card, but no longer shows them.` (the second sentence depends on what the field-card guide decides; if removed folders are deleted from cards, say so instead: `…an update from 1.0.x removes the old pages; your own files in /Books, /Games and the other old folders stay on the card until you delete them.` Use whichever matches the implementation.)
4. **`:44`** Play on TV bullet: keep. Replace `WiFi Mode only (the Chromecast needs the internet), and off until the admin turns it on (Admin, Pages).` with `It needs the travel router (the Chromecast needs the internet), and is off until the admin turns it on (Admin, Pages).`
5. **`:46`** `- **A new look:** a home screen with a search, cards for the sections the admin has switched on and a More card for the rest, one header on every section, …` → replace `cards for the sections the admin has switched on and a More card for the rest` with `a card for each of the four sections the admin has switched on`. (Depends on the home-screen guide removing the More card; with four sections it has nothing left to hold.)
6. **`:49`** `- **Visitor uploads are off until you turn them on:** admin panel, Pages. With them on, visitors can add photos to Gallery and files to Files and write recipes in Cookbook, and that's all (plus the shared Whiteboard on the Games page, while Games is shown): films, archives, maps and everything else can only be changed by the signed-in admin. A card that had uploads on from older firmware starts with them off, and the admin page says so once.`
   - **[U-gallery]** → `- **Visitor uploads are off until you turn them on:** admin panel, Pages. With them on, visitors can add photos and clips to Gallery, and that's all: films, shows, music and everything else can only be changed by the signed-in admin. A card that had uploads on from older firmware starts with them off, and the admin page says so once.`
   - **[U-none]** → `- **Only the admin changes the card:** visitors can't upload, rename or delete anything; the signed-in admin can.`
7. **`:50`** `- **Untrusted documents are kept in their place:** the PDF and e-book readers don't run a document's scripts, HTML and SVG files from the card's folders are sandboxed, and no page on Travel can read the admin's sign-in.` → `- **Files on the card can't act as the admin:** HTML and SVG files from the card's folders are sandboxed, and no page on Travel can read the admin's sign-in.` (Keep "sandboxed" only if the firmware guide keeps `nomadDocNeedsSandbox`; it is admin-file-browser and Gallery relevant, so it should stay. If it goes, delete the bullet.)
8. **`:51`** `- **ZIM archives are sandboxed and checked:** …` → delete the line.
9. **`:52`** `- **Card tools you can trust:** the tools install only hash-pinned Python libraries and translation models, and a map pack list can only write map data into `/Maps`.` → `- **Card tools you can trust:** the tools install only hash-pinned Python libraries.`
10. **`:63`** `- **Movies & Shows:** season and special folder support, Up next, seek previews and resume on every episode.` → keep.
11. **`:64`** Play on TV feature: replace `(WiFi Mode; see above)` with `(through the travel router; see above)`.
12. **`:66`** `- **Digital Library:** EPUB, PDF, a Comic/Webtoon reader, audiobooks, and read aloud for e-books.` → delete.
13. **`:68`** `- **Gallery & Files:** photo viewer with folders and thumbnails, and Files opens docs, slides and sheets. Visitors can add to them when you turn uploads on in the admin panel (off by default).`
    - **[U-gallery]** → `- **Gallery:** photos and short clips, with folders and thumbnails. Visitors can add to it when you turn uploads on in the admin panel (off by default).`
    - **[U-none]** → `- **Gallery:** photos and short clips, with folders and thumbnails.`
14. **`:70`** `- **Search:** find media across every section from the home screen.` → `- **Search:** find films, shows, songs and photos from the home screen.`
15. **`:72`** `**Offline libraries**` → delete, with blank line `:73`.
16. **`:74-78`** (Offline Encyclopedia, Offline Maps, Offline Translation, Cookbook, Workshop) → delete all five, and blank line `:79`.
17. **`:80`** `**Together**` → delete, with blank `:81`.
18. **`:82`** `- **Watch Together:** pick something as a group and everyone watches it at the same moment.`
    - **[W-remove]** → delete.
    - **[W-keep]** → move it up into **Media**, after the Play on TV bullet (`:64`), unchanged.
19. **`:83`** Games bullet → delete.
20. **`:84`** Local Multiplayer → delete.
21. **`:85`** Chat → delete, and the blank `:86`.
22. **`:90`** `- **Hotspot or WiFi Mode:** Travel runs its own hotspot, or joins an existing WiFi network (a travel router, say), with automatic fallback to the hotspot so you can't lock yourself out.`
    - **[H-A]** → `- **WiFi Mode or hotspot:** Travel joins your travel router's network (WiFi Mode), or runs its own hotspot where there is no router, and falls back to the hotspot on its own so you can't lock yourself out.`
    - **[H-B]** → `- **WiFi Mode, with the hotspot as a fallback:** Travel joins your travel router's network. Its own hotspot is for setting it up, and comes back on its own when the router isn't there, so you can't lock yourself out.`
23. **`:91`** `- **Captive Portal:** joining the hotspot opens Travel on its own.` → keep.
24. **`:92`** QR code: keep. (`In WiFi Mode it opens Travel's address instead.` stays true.)
25. **`:96`** `- **File Browser:** upload, rename, delete, download, and inline file editing (easiest on a computer).`
    - **[F-keep]** → `- **File Browser (admin):** upload, rename, delete, download and inline file editing, for putting media on the card without taking it out (easiest on a computer).`
    - **[F-remove]** → delete.
26. **`:110`** `- **Chat times** come from the active users, so one phone with the wrong clock doesn't throw messages out of order.` → delete. (Check with the Chat guide whether the clock logic it describes stays for sign-in lifetimes; the bullet goes either way, it is about Chat.)
27. **`:125-131`** the "You also need" list → replace with the text in §4.1b.
28. **`:145-148`** the first copy of the migration steps (`1. Flash Travel over USB, from the [flash page]…`, `2. Keep the settings…`, `3. Check: … Compare those ids with the ones below and on [the update site]…`, blank) → delete. **Pre-existing duplication**, not caused by the cleanup: lines 149-151 repeat the same three steps and lead into the key table, so keep 149-151.
29. **`:178-197`** Quick Start → replace with the text in §4.1c.
30. **`:203-289`** Folder Structure: delete `:226-235` (the `/Books` block and the blank line after it) and `:252-287` (from `/Files` to the blank line after the `/Archive` block). `:288` `(plus the web interface files from SD_Card_Template, in the card's root)` stays.
31. **`:298`** `- **Books:** `.pdf, .epub, .cbz, .cbr`` → delete.
32. **`:299`** `- **Images:** `.jpg, .jpeg, .png, .webp, .gif, .avif` in Gallery (`.bmp` opens in Files, not Gallery)` → `- **Images:** `.jpg, .jpeg, .png, .webp, .gif, .avif` in Gallery, with `.mp4`, `.webm` and `.mov` clips beside them.` (The clip extensions are from `tools/card-tools/README.md:275`; the Gallery guide should confirm them against `gallery.html`. **UNVERIFIED** against the page.)
33. **`:300-305`** Archives, Games, Maps, Recipes, 3D Models, Translation → delete all six.
34. **`:311`** `Some content needs a one-time prep step on your computer before Travel can use it: ZIM archives, maps and translation packs. **Travel Card Tools** ([`tools/card-tools`](tools/card-tools/README.md)) does that, along with adding media, checking a card, fixing videos and rebuilding the index, all from one menu on Windows or Linux.` → `**Travel Card Tools** ([`tools/card-tools`](tools/card-tools/README.md)) fills and checks a card from your computer: it copies media in and tells you what will show up, fixes videos that won't play, makes Gallery previews and subtitle files, rebuilds the index and formats a card, all from one menu on Windows or Linux.` (List must match what the card-tools guide keeps.)
35. **`:325`** `… give your version its own name and logo. If you sell units, take the SNES and Genesis emulator cores off their cards: their licences forbid commercial use. [LICENSING.md]…` → delete the sentence `If you sell units, take the SNES and Genesis emulator cores off their cards: their licences forbid commercial use.` Keep the rest of the line.

Edits 1-35 above, with the multi-line replacements in §4.1a-c counted as one each and the
deletions of grouped lines counted per line group, make 52 separate changes when counted per
quoted line (`:72`, `:73`, `:74`…`:78`, `:79`, `:80`, `:81`, `:82`…`:86` counted singly).

#### 4.1a "What is Travel" (`README.md:27-36`, keep the `## What is Travel` heading on `:27`)

**[H-B] (recommended, matches the brief's target design):**
```
Travel is an open-source media server the size of a USB stick. It runs on an ESP32-S3 and serves the films, shows, music and photos on its microSD card to a web browser: no app to install, and nothing streams from the internet. Up to eight phones, tablets or laptops can watch and listen at the same time, each on its own stream.

**Made for hotel rooms, with a travel router.** A travel router (Travel is tested with a GL.iNet Beryl) joins the hotel WiFi and gets past its sign-in page. Travel plugs into the router's USB port, which powers it, and joins the router's network (WiFi Mode). Everyone in the room joins the router too: their phones keep real internet, and Travel is the media server on that network. With a Chromecast on the TV's HDMI, on the same network, **Play on TV** sends a film from Travel to the TV and turns your phone into the remote, from any phone browser, iPhones included. The router and the Chromecast are set up once, and follow you to every hotel. [docs/play-on-tv.md](docs/play-on-tv.md) explains the setup.

Travel also makes its own WiFi hotspot. That is how you set a new unit up, and it comes back on its own whenever the router isn't there, so you can always reach Travel.

The firmware, the web interface and the card tools are all open source and in this repository, and the case can be 3D printed.
```

**[H-A] (if the owner keeps the hotspot as a way to use Travel):**
```
Travel is an open-source media server the size of a USB stick. It runs on an ESP32-S3 and serves the films, shows, music and photos on its microSD card to a web browser: no app to install, and nothing streams from the internet. Up to eight phones, tablets or laptops can watch and listen at the same time, each on its own stream.

**Made for hotel rooms.** Travel works two ways:

- **With a travel router (recommended):** a travel router (Travel is tested with a GL.iNet Beryl) joins the hotel WiFi and gets past its sign-in page. Travel plugs into the router's USB port, which powers it, and joins the router's network (WiFi Mode). Everyone's phones keep real internet through the router, and Travel is the media server on that network. With a Chromecast on the TV's HDMI, **Play on TV** sends a film from Travel to the TV and turns your phone into the remote, from any phone browser, iPhones included. The router and the Chromecast are set up once, and follow you to every hotel. [docs/play-on-tv.md](docs/play-on-tv.md) explains the setup.
- **On its own:** plugged into any USB charger, Travel makes its own WiFi hotspot and everyone joins it. Phones on it have no internet, and Play on TV is off.

The firmware, the web interface and the card tools are all open source and in this repository, and the case can be 3D printed.
```

#### 4.1b Hardware: "You also need" (`README.md:125-131`)

```
You also need:

- **a travel router** with a USB port that can power Travel, and a repeater mode to join hotel WiFi. Travel is tested with a GL.iNet Beryl. Use the router's main network for Travel and the phones, not its guest network, and turn AP isolation off, or phones can't reach Travel.
- **a microSD card**: 16 to 128 GB recommended, up to 2 TB works
- **a computer with a USB port**, to flash the board and set up the card (and a data USB cable for the USB-C board)
- optional, for Play on TV: a **Chromecast** (or another Google Cast device that runs Google's Default Media Receiver) on the TV's HDMI
- optional: a **microSD extender**, which makes the card easier to reach in a case
- optional: a **3D-printed case**: `case/` has one bottom for both boards and a top for each (USB-A and USB-C)
```
**[H-A]** variant: first bullet starts `- **a travel router** (recommended; without one Travel runs its own hotspot) with a USB port…`.
Note: the brief says "a GL.iNet Beryl" without a model (GL-MT3000 Beryl AX or GL-MT3600BE
Beryl 7, `todo-plan.md:541`). **Owner question**: which model was tested; name it if known.

#### 4.1c Quick Start (`README.md:178-197`, keep the heading and the first sentence on `:180`)

```
The short version. Every step is explained in detail, with troubleshooting, in the **[compiling and installing guide](docs/INSTALL.md)**.

1. Flash the firmware from the [browser flasher](https://tunlezah.github.io/travel/flash/), or flash a release's files or your own build (`tools/build.sh` or the Arduino IDE) over USB ([guide](docs/INSTALL.md)).
2. Copy everything inside `/SD_Card_Template/` to the root of the card. Any exFAT or FAT32 card works as-is; you only need to format if the card is brand new or broken.
3. Put your films in `/Movies`, shows in `/Shows` (a folder per show), music in `/Music` and photos and clips in `/Gallery`.
4. Insert the SD card and plug Travel into a USB charger or a computer for this first setup.
5. Look at Travel's screen: it shows its own WiFi name (`Travel`) and password, and a QR code. Scan the code with your phone's camera, or join the WiFi and type the password. A build from this repository's source makes its own password the first time it starts (12 letters in three groups, like `kmpx-rtqe-wnab`, typed with the dashes) and keeps it. To compile in a password of your own instead, put `#define NOMAD_DEFAULT_AP_PASSWORD "your-password"` (8 to 63 characters) in `firmware/JcorpNomadProject/NomadLocal.h`, which git ignores.
6. Open the browser interface (most phones open it by themselves; otherwise go to `http://traveller.lan/`).
7. Open the admin panel: the gear icon, then **Admin page**. The first time, it asks you to set an admin password: tap **Show the code on Travel's screen**, type the 8-digit code that appears on Travel's screen, and choose a password of 10 or more characters (a few words in a row works well). Until then nobody, including you, can change Travel's settings. Then go to **Library index** → **Start scan**. The first scan may take a few minutes on a big card.
8. Join the travel router: admin panel → **WiFi Mode**, pick the router's network, type its password and tick **Reconnect on every boot**. Then plug Travel into the router's USB port. Just plugged in, Travel waits up to 90 seconds for the router's WiFi, so the two can share a power switch.
9. Join your phone to the router, and open Travel by scanning the QR code on its screen, or at `http://traveller.local/`.
10. Optional: to cast films to the TV, turn on **Play on TV (Chromecast)** under **Pages** (it starts off). [docs/play-on-tv.md](docs/play-on-tv.md) has the setup.

What WiFi Mode still can't do, because Travel speaks plain HTTP:
- Anyone on the same network who can capture traffic (anyone with its password, in practice) can copy the admin sign-in while you use it, or answer `traveller.local` in Travel's place. The sign-in itself never sends your password, but a captured one can be guessed at offline, which is why a long admin password matters. Your own travel router is better than a shared network.
- The network's password and the admin password aren't on the card, so they don't leave with it or show up in USB mode. They are in Travel's own memory, which someone holding Travel and a computer can still read. Older copies of `settings.json` can stay in the card's free space until overwritten: if you've lent the card out, change that WiFi password.
- A card moved to another unit doesn't take the network with it: that belongs to the device and the place.
- Without **Reconnect on every boot**, Travel goes back to its hotspot whenever it's unplugged.
- WiFi Mode joins a network with a name and password only. It can't get past a hotel network's sign-in page: that is the router's job.
- Going back to firmware from before this fork's WiFi Mode change finds no admin password on the card; set one again.
```
**[H-A]** variant: add after step 10: `Without a router, skip steps 8 and 9: Travel keeps running its own hotspot, and everyone joins that instead (no internet, and no Play on TV).`
Dependency: step 10's "it starts off" assumes Play on TV stays off by default and that no other
page starts hidden (the template `.system-ui.json` hidden list loses its seven removed names:
the UI-registry guide owns that file).

The "Forgot a password?" paragraph (`:199`) stays unchanged.

### 4.2 `docs/INSTALL.md` (24 edits)

1. **`:3-5`** `This guide takes you from nothing to a working Travel unit: what to buy, how to compile the firmware` / `(or skip compiling), how to put it on the board, how to set up the microSD card, and what to do` / `the first time it starts. It also covers updating later and fixing the usual problems.` → `This guide takes you from nothing to a working Travel unit: what to buy, how to compile the firmware` / `(or skip compiling), how to put it on the board, how to set up the microSD card, what to do` / `the first time it starts, and how to join it to your travel router. It also covers updating later and fixing the usual problems.`
2. **`:7-8`** `…was last` / `checked against its source on 2026-11-28 (firmware 1.0.1; …)` → change the date and version to the commit and version the implementer checks the edited guide against (do not leave 2026-11-28 once the sections are gone).
3. **`:71-80`** hardware table: insert a row after `:76` (the microSD row):
   `| **A travel router** | Joins the hotel WiFi, powers Travel from its USB port, and gives everyone internet; Travel joins its network ([9.1](#91-join-your-travel-router)). Tested with a GL.iNet Beryl. Use its main network, not the guest one, with AP isolation off. |`
   and change the last row `| Optional: microSD extender, 3D-printed case | …` to keep, adding a new row before it: `| Optional: a Chromecast | For Play on TV, on the TV's HDMI and the router's network ([play-on-tv.md](play-on-tv.md)). |`
4. **`:651-652`** `**Linux:** Travel Card Tools has a guided **Format a card** job (`tools/card-tools/start-linux.sh`,` / `then menu item 16).` → replace `then menu item 16)` with `then menu item N)` where N is Format a card's number in the card-tools menu after that guide's change (7 if the kept jobs keep their order: Add media, Check the card, Pictures, Fix videos, Subtitles, Rebuild the media index, Format a card). **Depends on the card-tools guide.**
5. **`:693-696`** `- `.system-ui.json` starts with a dot, … It holds the starting page settings: Games, Maps, Archive, Translate, Cookbook, Workshop and` / `Chat start hidden, and visitor uploads start off. If it doesn't get copied, nothing breaks:` / `every page shows, and uploads are still off.` → `- `.system-ui.json` starts with a dot, so macOS Finder and some Linux file managers hide it.` / `  It holds the starting page settings: visitor uploads start off. If it doesn't get copied,` / `  nothing breaks: uploads are still off.` (If the UI guide leaves any page hidden by default, name it here.)
6. **`:697-699`** `- The template comes with a little **placeholder content** so every page has something to` / `  show: a placeholder show, a small offline Wikipedia sample in `Archive/`, a map of Washington,` / `  DC in `Maps/dc/`, and built-in games. Keep it to try things out, or delete it.` → `- The template comes with a little **placeholder content** so every section has something to` / `  show: two placeholder films and a placeholder show, sample music, and a few photos in` / `  `Gallery/`. Keep it to try things out, or delete it.`
7. **`:701`** `- The copy is about 160 MB.` → `- The copy is about N MB.` with N measured after the cleanup: `du -sh --apparent-size SD_Card_Template` (150 MB today; the removed folders and assets account for about 133 MB of it: Archive 16, Books 50, EmulatorJS 27, Games 29, Maps 6.2, `assets/maps`+`assets/leaflet` 4.2, plus readers and archive assets, so expect roughly 15-20 MB). Note the 160 in the baseline was already above the measured 150.
8. **`:705-707`** `Put files in the matching folders: `Movies`, `Shows`, `Books`, `Music`, `Gallery`, `Files`,` / ``Games`, `Cookbook`, `Workshop`. The layout each page expects is in the README's` → `Put files in the matching folders: `Movies`, `Shows`, `Music` and `Gallery`. The layout each` / `section expects is in the README's`
9. **`:714-715`** `- **ZIM archives, maps and translation packs need preparing** with Travel Card Tools; dropping a` / `  `.zim` in `Archive/` isn't enough.` → delete both lines.
10. **`:717-721`** `**Travel Card Tools** (…) copies` / `media in and tells you what will and won't show up, adds ZIM archives, fixes videos that won't` / `play, adds maps and translation packs, and rebuilds the index. Start it with` → `**Travel Card Tools** (`tools/card-tools/`, or `Travel-Card-Tools.zip` on the card) copies` / `media in and tells you what will and won't show up, fixes videos that won't play, makes Gallery` / `previews and subtitle files, and rebuilds the index. Start it with` (rest of `:720-721` unchanged).
11. **`:747-749`** step 6 `6. **Turn on the pages you want.** Admin panel → **Pages**. Games, Maps, Archive, Translate,` / `   Cookbook, Workshop and Chat start hidden on a new card, and Play on TV is off. Visitor` / `   uploads are off until you turn them on there.` → `6. **Check the pages.** Admin panel → **Pages**: Movies, Shows, Music and Gallery show once` / `   they have something in them. Play on TV is off, and visitor uploads are off until you turn` / `   them on there.`
12. **`:750`** `7. Go back to the menu and enjoy your media.` → `7. Now join your travel router ([9.1](#91-join-your-travel-router)).` **[H-A]** variant: `7. Go back to the menu and enjoy your media, or join your travel router first ([9.1](#91-join-your-travel-router)).`
13. **`:761-768`** the paragraph `**Optional: WiFi Mode and Play on TV.** …` → replace with the new subsection in §4.2a.
14. **`:810`** `- the `EmulatorJS/` folder` → delete.
15. **`:812-814`** `Leave out `.system-ui.json` … and the media` / `folders (`Movies/`, `Shows/`, ...), so your own files…` → keep.
16. **`:826`** `…starts. Don't run Card Tools' **Speed up archives** over USB mode; use a card reader for that.` → delete the sentence `Don't run Card Tools' **Speed up archives** over USB mode; use a card reader for that.`
17. **`:880`** `| A page is missing from the menu | It's hidden. Admin panel → **Pages**. |` → `| A section is missing from the menu | It's hidden, or its folder is empty. Admin panel → **Pages**; then check the folder ([8.3](#83-add-your-media)). |` (Depends on `/api/menu` hiding empty sections, which the brief says it does: "`/api/menu` reports which sections have content".)
18. **`:881`** `…or Card Tools menu item 9 (**Rebuild the media index**).` → `…or Card Tools' **Rebuild the media index**.` (drop the number so a renumbered menu can't make it wrong).
19. **`:883`** `| Phone doesn't open Travel by itself | Go to `http://traveller.lan/` or `http://192.168.4.1/`. Turn off the phone's mobile data if it keeps leaving the hotspot for lacking internet. |` → `| Phone doesn't open Travel by itself | On Travel's hotspot: go to `http://traveller.lan/` or `http://192.168.4.1/`, and turn off the phone's mobile data if it keeps leaving the hotspot for lacking internet. On the router: scan the QR code on Travel's screen (it shows Travel's address there), or go to `http://traveller.local/`. |`
20. **after `:883`** insert a row: `| Travel is on its own hotspot, not the router | It didn't find the router within 90 seconds of being plugged in (20 if the router refused the password), or **Reconnect on every boot** isn't ticked. Check the router's WiFi is up, then unplug Travel and plug it back in ([9.1](#91-join-your-travel-router)). |`
21. **after `:883`** insert a row: `| Phones on the router can't reach Travel | The router keeps devices apart: use its main network, not the guest network, and turn AP isolation off. |`
22. **`:905`** `bash tools/zimtest/run.sh            # ZIM reader under sanitizers` → delete (the suite goes with the Archive guide).
23. **`:916`** keep.
24. **`:945`** `- [README](../README.md): features, folder layout, supported formats` → keep.

#### 4.2a New subsection replacing `docs/INSTALL.md:761-768`

```
### 9.1 Join your travel router

Travel is made to sit on a travel router's network (WiFi Mode): the router joins the hotel WiFi
and gets past its sign-in page, powers Travel from its USB port, and gives everyone internet,
while Travel serves the media. It is tested with a GL.iNet Beryl.

1. **The router, once:** give it its own network name and password. Travel and the phones go on
   its main network, not the guest one, and AP isolation must be off, or phones can't reach
   Travel and Play on TV can't find the Chromecast.
2. **Travel, once:** admin panel → **Network** → **WiFi Mode**. It needs the admin password.
   Pick the router's network, type its password, and tick **Reconnect on every boot**: without
   it, unplugging brings Travel's own hotspot back.
3. **Plug Travel into the router's USB port.** Just plugged in, Travel waits up to 90 seconds for
   the router's network, so a router switched on at the same time is found (20 seconds if the
   network refuses the password). If it doesn't find it, it starts its own hotspot, so you can
   always reach it.
4. **Open Travel from a phone on the router:** scan the QR code on Travel's screen, which shows
   its address in WiFi Mode, or go to `http://traveller.local/`.
5. **In a hotel:** connect the router to the hotel WiFi (its repeater mode) and pass the sign-in
   page from a phone on the router. Travel doesn't need to do anything.

Read the limits of WiFi Mode in the [README's Quick Start](../README.md#quick-start) first. To
cast films to a Chromecast on the router's network, turn on **Play on TV (Chromecast)** under
**Pages**; [play-on-tv.md](play-on-tv.md) describes the setup.
```
Also add `   - [9.1 Join your travel router](#91-join-your-travel-router)` under item 9 of the Contents
list (`:30`), as an indented sub-item (count it within edit 13). **Fact checks behind this text:**
90 s / 20 s and "Reconnect on every boot" are from `docs/INSTALL.md:763-766` and `todo.md:234-236`;
the QR in WiFi Mode showing the address is from `README.md:92`. The router steps restate
`todo-plan.md:565-588` (GL.iNet terms checked by that agent, not here: **UNVERIFIED** against
current GL.iNet firmware).

### 4.3 `docs/play-on-tv.md` (2 edits)

1. **`:23`** ` hotel WiFi ── GL.iNet router (internet) ── 5 GHz ── Chromecast on the TV's HDMI` → ` hotel WiFi ── GL.iNet travel router, e.g. Beryl (internet) ── 5 GHz ── Chromecast on the TV's HDMI` (keep the box-drawing alignment of `:24-26`: shift `│`/`├──`/`└──` right by the added characters, or shorten to `GL.iNet Beryl (internet)`; the latter keeps alignment simpler: replace `GL.iNet router` with `GL.iNet Beryl ` (same length, 14 characters)).
2. **`:47`** the C8 row ends `… | the receiver must read them with CORS once a subtitle track is loaded; a second, narrow exception to 6.5's "no CORS" (after `/zimview/`) |` → replace `a second, narrow exception to 6.5's "no CORS" (after `/zimview/`)` with `the one narrow exception to 6.5's "no CORS" (`/zimview/` had the other until the Archive was removed)`. Only once the Archive guide removes `/zimview/`.

Nothing else in play-on-tv.md names a removed feature (Movies, Shows, Activity, admin are kept).

### 4.4 `docs/building-and-verifying.md` (1 edit)

1. **`:95-96`** `The web interface (everything in `SD_Card_Template` that Travel's updater may write: root files` / `with an extension, `assets/` and `EmulatorJS/`) is released as a signed list…` → replace ``assets/` and `EmulatorJS/`` with `and `assets/``. Only once the Games guide removes `EmulatorJS/` from `tools/ui-manifest.py`'s updatable set and from `NomadUpdate.h`'s `nomadUpdatablePath` (check both: they define the set this sentence describes).

### 4.5 `todo.md` (21 edits; item-by-item reasoning in §8)

1. **`:3-6`** intro: keep.
2. **`:67-69`** §2 "Why it matters": `Play on TV is the heart of the hotel setup the README describes…` → keep.
3. **`:126-132`** §4 sample media item → reword to:
   ```
   - [ ] **Sample media with no recorded source.** These came from the original's card template,
         which didn't say where they came from: `Movies/The Phantom of The Opera.mp4` and its
         poster, the placeholder clips in `Movies/` and `Shows/` (two files, copied under several
         names: `MoviePlaceholder.mp4` and the 20-second clip that is also
         `The Phantom of The Opera.mp4`), and the cat photos in `Gallery/`. Confirm each one's
         source and licence and add it to THIRD-PARTY-NOTICES.md, or replace it with something
         whose source is known (the 1925 *Phantom of the Opera* is often public domain in the
         US, but check).
   ```
4. **`:144-158`** §6 "Map packs download from the original's server" (heading, Why, and four items) → delete the whole section. Renumber §7-§10 to §6-§9, or leave a stub `## 6. (Removed 20xx-xx-xx: Maps left Travel.)` to keep cross-references (`todo-plan.md` refers to §6 by number: **recommended: stub**, since todo-plan is a dated record that cites these numbers).
5. **`:162-163`** §7 "Why": `` `tools/card-tools/README.md` is linked from the README, and still describes the original in places.`` → keep.
6. **`:169`** `- [ ] Point the map packs at section 6's answer (line 182).` → delete.
7. **`:170-171`** `- [ ] Decide how to credit the original's Nomad Tools (line 381)…` → change `(line 381)` to the new line number after §4.9 (the license section moves up), or drop the number: `(the README's License section)`.
8. **`:172`** `- [ ] macOS is marked "untested" (lines 7–8): test it, or keep the note.` → keep.
9. **`:173-175`** screenshots item → reword to:
   ```
   - [ ] **The screenshots** in `tools/card-tools/docs/screens/` show "Nomad Card Tools" and the
         original's wording; the tools now say "Travel Card Tools". Ten were deleted with the
         removed jobs; the main menu, Add media, Check the card, Pictures and Rebuild the index
         also show removed sections and need retaking. Nothing regenerates them. The card picker
         also still marks a card "★ NOMAD" (`nomad_common.py`).
   ```
10. **`:182-187`** §8 streaming capacity: replace `Measure it, on the hotspot and through a travel router, and put the figure` with `Measure it through a travel router (the normal setup now), and on the hotspot, and put the figure`.
11. **`:195-198`** `- [ ] The remaining items in docs/security-fixes/README.md, "Future fixes". …(multipart caps, plain-password login, empty-body routes, `..` reads, the read-ahead copy, trailer padding, the emulator CDN, the browser tests in CI)…` → append: ` Items about Maps, Archive, Chat, Games, Books, Files, Translate and Workshop became moot when those sections were removed; the dated note at the top of that file lists them.`
12. **`:207-209`** buying links item → replace with:
    ```
    - [ ] Decide whether Travel links to places to buy the boards, the travel router and a
          Chromecast (plain links, not someone else's affiliate links). The README lists the board
          names, Waveshare's wiki, and the GL.iNet Beryl that Travel is tested with.
    ```
13. **`:211-218`** "Two emulator cores on every card forbid commercial use" → delete (Games and EmulatorJS are removed; LICENSING.md, THIRD-PARTY-NOTICES.md and the README lose the matching sentences in §4.1 edit 35, §4.6, §4.7).
14. **`:223-226`** §10 "The hotel setup" heading and Why → reword the Why to: `**Why it matters:** Travel is now built around a travel router: it powers Travel, joins the hotel WiFi and gives everyone internet, and Travel is the media server on its network. These are the gaps in that story.`
15. **`:228-233`** hotel guide item: keep, but move it to the top of todo.md's priorities (it is now the main setup, not an option) and change `link it from the README's "Made for hotel rooms"` to `link it from the README's "What is Travel" and docs/INSTALL.md section 9.1 (which has the short version)`.
16. **`:234-237`** `[x] Plugged in with the router` → keep.
17. **`:238-239`** WiFi Mode popup / guest network → keep (still true: `admin.html:994` per `todo-plan.md:84`).
18. **`:240-244`** "Without a router" → reword to:
    ```
    - [ ] **Without a router.** Decided [date]: Travel is built to sit on a travel router. Its own
          hotspot is for setting a unit up and the fallback when the router isn't there [H-B] /
          is still offered as a way to use Travel alone, without internet or Play on TV [H-A].
          Travel never joins hotel WiFi directly (it can't pass a sign-in page; see todo-plan.md
          §10). Keep the README and INSTALL in line with that.
    ```
    (pick the variant; tick the box once the owner decides).
19. **`:245-248`** "Defaults" (which pages a new card shows; Translate and Maps abroad) → delete. Moot: the hidden-by-default pages are all removed. If the owner still wants a default for Play on TV, write it as `- [ ] Decide whether Play on TV starts on for a new card (today off; the WiFi Mode popup could offer it).`
20. **new section at the end**, `## 11. After the media-only cleanup` → the items in §8.3 of this guide.
21. **`:116-117`** `…The other sample music is Musopen's public-domain Bach Aria.` → keep; append `(all 24 audio files in `Music/`, the "Demo" songs included, are that Aria: Shelley Katz, Musopen Kickstarter Project, by their ID3 tags).`

### 4.6 `LICENSING.md` (3 edits, plus 1 owner decision)

1. **`:20-22`** `- Sell Travel units you built, with or without changes. Take two emulator cores off the cards you` / `  sell first: Genesis Plus GX and Snes9x forbid commercial use (see` / `  [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md#emulators-sd_card_templateemulatorjs)).` → `- Sell Travel units you built, with or without changes.` (The anchor it links to disappears in §4.7.)
2. **`:65-67`** `…the logo: its sources in `brand/`, and the files made from` / `them, `SD_Card_Template/Logo.png`, `SD_Card_Template/favicon.ico`, the placeholder poster` / `(`SD_Card_Template/placeholder.jpg` and its copies, listed in `brand/README.md`) and the` → keep; the list now lives in `brand/README.md` (§4.8), so nothing here changes unless `placeholder.jpg` itself is deleted (see §12 risk 5): then replace `the placeholder poster` / `(`SD_Card_Template/placeholder.jpg` and its copies, listed in `brand/README.md`)` with `the placeholder posters (listed in `brand/README.md`)`.
3. **`:8`** `| Firmware, web interface, card tools, scripts, documentation | GPL-3.0-or-later |` → keep.
4. **Owner decision, not caused by this cleanup** (`:10`, `:69-73`): the original's photos. If the owner deletes them (recommended in `todo-plan.md:310-327`), apply that plan's edit: delete `:69-73` from `The product photos and renders…` to `…doesn't use them.` and change `:10` `names, logos and product photos` to `names and logos`. None of those images shows a removed section as its subject (§7).

### 4.7 `THIRD-PARTY-NOTICES.md` (14 edits; reasons in the table in §5)

1. **`:26`** XZ Embedded row → delete (once `firmware/JcorpNomadProject/src/xz/` is deleted by the Archive guide).
2. **`:27`** Zstandard row → delete (once `src/zstd/` is deleted).
3. **`:38`** `| `jquery.min.js` | jQuery 3.6.0 | MIT |` → delete **if and only if** `SD_Card_Template/assets/jquery.min.js` is deleted. No file in the repository loads it (§5 note 1); recommend deleting it in this cleanup.
4. **`:39-41`** epub.js, JSZip, PDF.js rows → delete.
5. **`:43-49`** Leaflet, protomaps-leaflet, MapLibre, PMTiles, basemaps, sprites, Noto glyphs rows → delete.
6. **`:50-55`** pako, fzstd, xzwasm, unzipit, uncompress.js, libunrar rows → delete.
7. **`:56-57`** chess.js, tenuki rows → delete.
8. **`:61-62`** `Bundled inside the files above, under their own licences: core-js (MIT) and localForage` / `(Apache-2.0) in `epub.min.js`, rangetouch and loadjs (MIT) in `plyr.min.js`.` → `Bundled inside `plyr.min.js`, under their own licences: rangetouch and loadjs (MIT).`
9. **`:64-83`** the whole "Emulators" section (heading, paragraph, table, the commercial-use paragraph, the libunrar note) → delete.
10. **`:85-96`** sample-content table → replace with:
    ```
    | Content | Source | Licence |
    |---|---|---|
    | The audio in `Music/` (the Bach Aria in seven formats, and the same recording as the "Demo" songs) | Goldberg Variations, Aria, Shelley Katz, [Musopen](https://musopen.org) Kickstarter Project (2012) | Public domain |
    ```
11. **`:98-103`** `The rest of the sample content came over…` → replace with:
    ```
    The rest of the sample content came over from Jcorp Nomad's card template, which didn't record
    where it came from: `Movies/The Phantom of The Opera.mp4` and its poster, the placeholder
    clips in `Movies/` and `Shows/`, and the cat photos in `Gallery/`. Confirming their sources,
    or replacing them, is on [todo.md](todo.md). Travel's own posters (`placeholder.jpg` and its
    copies) are made from `brand/`.
    ```
12. **`:105-110`** "Map packs you build" → delete (the card tools no longer build map packs; OpenStreetMap data no longer passes through anything Travel ships).
13. **`:23`** Roboto row (status pages' text): keep, and fix a gap found here: the Roboto source files `docs/assets/Roboto-Bold.ttf` and `docs/assets/Roboto-Regular.ttf` (and `docs/assets/ui_font_Font1.c`/`Font2.c`, copies of the boot-screen fonts for the SquareLine project) are in the repository but no row names them. Change the `:22` row's path note to `(`ui_font_Font1.c`, `ui_font_Font2.c`; the source TTFs and the SquareLine copies are in `docs/assets/`)`. **Which licence the two TTFs carry is UNVERIFIED:** Roboto was Apache-2.0 until 2023 and is OFL-1.1 since; check the font's `name` table (`fc-query docs/assets/Roboto-Bold.ttf`) and put the right one in the row.
14. **After `:117`**, add a closing section:
    ```
    ## Earlier versions

    Travel 1.0.0 and 1.0.1, and the repository's history up to the media-only change, also
    shipped map, archive, e-book, comic, document and game components (Leaflet, MapLibre GL JS,
    PMTiles, protomaps basemaps, Noto Sans glyphs, PDF.js, epub.js, JSZip, pako, fzstd, xzwasm,
    unzipit, uncompress.js, libunrar-js, chess.js, tenuki, EmulatorJS and its cores, XZ Embedded
    and Zstandard) and sample content (a Kiwix Wikipedia sample, USGS map tiles, Project
    Gutenberg and Internet Archive books, Freedoom). Their notices are in this file as it was in
    those versions (for example at the `v1.0.1` tag), and their licence texts are beside them in
    those commits.
    ```
    Reason in §5, "git history".

Also delete the "Bundled inside" emulator-specific link target: LICENSING.md's anchor
`#emulators-sd_card_templateemulatorjs` is handled in §4.6 edit 1. No other document links into
THIRD-PARTY-NOTICES.md anchors (`git grep -n "THIRD-PARTY-NOTICES.md#"` → only `LICENSING.md:22`).

### 4.8 `brand/README.md` (4 edits)

1. **`:10`** `| `travel-mark.svg` | The mark | README, `SD_Card_Template/Logo.png` (540 x 720, the page header) and its copy `Files/Logo.png`, the device's status pages (116 x 154) |` → `| `travel-mark.svg` | The mark | README, `SD_Card_Template/Logo.png` (540 x 720, the page header), the device's status pages (116 x 154) |`
2. **`:13`** `| `travel-poster.svg` | … | `SD_Card_Template/placeholder.jpg` (1327 x 2000, the cover for a game or a book without its own) and its copies `Movies/MoviePlaceholder.jpg`, `Movies/MoviePlaceholder2.jpg`, `Shows/Placeholder Show.jpg`, `Books/PlaceholderEbook.jpg` and `Files/PlaceholderEbook.jpg` |` → `| `travel-poster.svg` | The mark in white on Travel Blue under the name, 2:3 | `SD_Card_Template/placeholder.jpg` (1327 x 2000) and its copies `Movies/MoviePlaceholder.jpg`, `Movies/MoviePlaceholder2.jpg` and `Shows/Placeholder Show.jpg`, the posters of the sample films and show |`. Today only `games.html:368` and the OPDS feed (`JcorpNomadProject.ino:3167`, `:3220`) load the root `placeholder.jpg`; both go, so the root file may have no user left (§12 risk 5). If the media guides delete it, drop `SD_Card_Template/placeholder.jpg (1327 x 2000) and its copies` and say `Movies/MoviePlaceholder.jpg, …` directly, and change `:27-28` to write the first copy.
3. **`:25`** `cp SD_Card_Template/Logo.png SD_Card_Template/Files/Logo.png` → delete.
4. **`:28`** `for f in Movies/MoviePlaceholder.jpg Movies/MoviePlaceholder2.jpg "Shows/Placeholder Show.jpg" Books/PlaceholderEbook.jpg Files/PlaceholderEbook.jpg; do …` → `for f in Movies/MoviePlaceholder.jpg Movies/MoviePlaceholder2.jpg "Shows/Placeholder Show.jpg"; do cp SD_Card_Template/placeholder.jpg "SD_Card_Template/$f"; done`

### 4.9 `tools/card-tools/README.md` (33 edits)

This file ships inside `SD_Card_Template/Travel-Card-Tools.zip`; after editing, the zip must be
rebuilt (`tools/card-tools/build-zip.sh`) once, together with the card-tools guide's code
changes, or `check-zip.sh` fails CI. The job numbers below assume the card-tools guide keeps the
seven surviving jobs in their current order and renumbers them 1-7; **confirm against
`nomad-tools.py`'s menu after that guide's change** and adjust.

1. **`:3-5`** `Simple tools to set up and fill a Travel SD card from your computer. One menu copies your media` / `on and checks what will show up, adds offline Wikipedia, fixes videos that won't play, and gets` / `maps and translation packs onto the card.` → `Simple tools to set up and fill a Travel SD card from your computer. One menu copies your media` / `on and checks what will show up, fixes videos that won't play, makes Gallery previews and` / `subtitle files, and rebuilds the index.`
2. **`:32-39`** the "Everything it can do" table → replace with:
   ```
   | | |
   |---|---|
   | **Your media** | [Add media](#1-add-media), [Check the card](#2-check-the-card), [Rebuild the media index](#6-rebuild-the-media-index) |
   | **Make it play well** | [Pictures](#3-pictures), [Fix videos](#4-fix-videos), [Subtitles](#5-subtitles) |
   | **The card** | [Format a card](#7-format-a-card) |
   ```
3. **`:46-47`** `Copies films, shows, books, music, photos, games, recipes or 3D models onto the card, into the` / `folder whose page shows them.` → `Copies films, shows, music or photos onto the card, into the folder whose section shows them.`
4. **`:62-63`** `…and if the index needs rebuilding. It checks **Maps** and` / `**Archive** too. Nothing on the card gets changed.` → `…and if the index needs rebuilding. Nothing on the card gets changed.`
5. **`:67-95`** sections "3. Add ZIM archives" and "4. Speed up archives" with their four screenshots → delete.
6. **`:97`** `### 5. Pictures` → `### 3. Pictures`
7. **`:104-105`** `- **Covers for books.** …` → delete both lines.
8. **`:108`** `- **Shrink covers.** Covers in Movies, Shows, Books and Games wider than 200 px.` → `- **Shrink covers.** Covers in Movies and Shows wider than 200 px.`
9. **`:109`** `- **Shrink recipe photos.** Photos in Cookbook wider than 800 px.` → delete.
10. **`:111-112`** `The first three only add files. The two shrink jobs **replace** the pictures (no backup), so` / `they ask you to type YES first.` → `The first two only add files. Shrink covers **replaces** the pictures (no backup), so it asks` / `you to type YES first.`
11. **`:116`** `### 6. Fix videos` → `### 4. Fix videos`
12. **`:136`** `### 7. Subtitles` → `### 5. Subtitles`
13. **`:150-156`** "8. Speed up games" with its screenshot → delete.
14. **`:158`** `### 9. Rebuild the media index` → `### 6. Rebuild the media index`
15. **`:164-186`** "10. Download map packs" → delete.
16. **`:188-198`** "11. Download map tiles" with screenshot → delete.
17. **`:200-213`** "12. Build map packs yourself" with two screenshots → delete.
18. **`:215-219`** "13. Map areas and sizes" with screenshot → delete.
19. **`:221-224`** "14. Shrink map tiles" with screenshot → delete.
20. **`:226-241`** "15. Translation languages" with screenshot → delete.
21. **`:243`** `### 16. Format a card` → `### 7. Format a card`
22. **`:254-255`** `**A good order to do things:** add your media and archives first, fix videos and pictures next,` / `then rebuild the index last so it has everything. Maps and languages can go on any time.` → `**A good order to do things:** add your media first, fix videos and pictures next, then rebuild` / `the index last so it has everything.`
23. **`:257-259`** `**Some pages are off on a new card:** Games, Maps, Archive, Chat, Translate, Cookbook and` / `Workshop. Turn them on in the admin panel under **Pages**. …` → delete all three lines (no section starts hidden after the cleanup; if the UI guide keeps one hidden, name it instead).
24. **`:273`** `/Books` row → delete.
25. **`:276-278`** `/Games`, `/Cookbook`, `/Workshop` rows → delete.
26. **`:279`** `| `/Files` | anything | anything | any depth |` → delete (the visitor Files section is gone; **[F-keep]** the admin file browser shows every folder anyway and needs no row).
27. **`:285`** `- **A zipped ROM keeps its console extension.** …` → delete.
28. **`:286-287`** `- **A folder of three or more pictures in `/Books`** …` → delete both lines.
29. **`:288`** `- **`.md` in `/Games` is a Sega Mega Drive ROM,** not a text file.` → delete.
30. **`:292-293`** `**`/Archive`** and **`/Maps`** need more than a copy, …` → delete both lines.
31. **`:302-308`** "What you need": change `:302-303` `- **ffmpeg**, for *Fix videos*, *Subtitles*, and for *Pictures* to make stills and audiobook` / `  covers.` → `- **ffmpeg**, for *Fix videos*, *Subtitles*, and for *Pictures* to make stills.`; delete `:305` (Node.js, only for *Add ZIM archives*) and `:306-308` (poppler/PyMuPDF for PDF covers).
32. **`:321-338`** Advanced: change `:321-322` `…(from the `.venv` the launcher made if you want the map tools):` → `…(from the `.venv` the launcher made):`; delete `:328` (`import_zim.py`), `:329` (`zim_prepare.py`), `:334-337` (`translate_packs.py` ×2, `map_buckets.py`, `map_tiles.py`).
33. **`:344-373`** "Map region format" subsection → delete.

`:377-381` License: keep. (`todo.md:170` tracks the credit wording.)

---

## 5. Shared touchpoints, and the licence-notice table

### 5.1 Every third-party component named in `THIRD-PARTY-NOTICES.md` / `LICENSING.md`

"Kept pages checked" = `movies.html shows.html music.html songs.html playlist.html queue.html
gallery.html menu.html index.html appleindex.html admin.html admin.js filebrowser.html
theme-customization-ui.html theme-manager.js theme-boot.js nomad-utils.js nomad-settings.js
nomad-icons.js master.css assets/nomad-cast.js assets/nomad-marks.js assets/nomad-files.js
assets/nomad-crypto.js assets/nomad-qr.js` (grep of each library name and file name, §13).

| # | Component (TPN line) | Path in repo (verified exists) | Used by | After cleanup | Notice |
|---|---|---|---|---|---|
| 1 | Arduino core for ESP32 (`:13`) | not in repo; pinned in `sketch.yaml`/`toolchain.lock` | firmware | shipped | **stays** |
| 2 | ESP-IDF (`:14`) | via the core | firmware | shipped | **stays** |
| 3 | ESP Async WebServer 3.12.1 (`:15`) | `firmware/JcorpNomadProject/src/AsyncWebServer/` (+`LICENSE`, `README.md`) | firmware | shipped | **stays** |
| 4 | SHA-1 backport (`:16`) | `src/AsyncWebServer/BackPort_SHA1Builder.cpp/.h` | web server | shipped | **stays** |
| 5 | Async TCP (`:17`) | library, pinned | firmware | shipped | **stays** |
| 6 | ArduinoJson (`:18`) | library | firmware | shipped | **stays** |
| 7 | SdFat (`:19`) | library | firmware | shipped | **stays** |
| 8 | LVGL (`:20`) | library; `lv_conf.h` | screen | shipped | **stays** |
| 9 | Montserrat, Font Awesome (LVGL) (`:21`) | `lv_conf.h:366-368` enables Montserrat 12/14/16 | screen | shipped | **stays** |
| 10 | Roboto Bold, boot screen (`:22`) | `ui_font_Font1.c`, `ui_font_Font2.c` (exist); also `docs/assets/` copies and TTFs (not named) | screen | shipped | **stays; add the `docs/assets` paths** (§4.7 edit 13) |
| 11 | Roboto, status pages (`:23`) | `nomad_status_fonts.c` (exists), `tools/screen/fontgen.py` | screen | shipped | **stays** |
| 12 | Material Symbols (`:24`) | `nomad_status_icons.c`, `tools/screen/icons/` (24 SVGs incl. `k-archive.svg`, `k-books.svg`, `k-cookbook.svg`, `k-files.svg`, `k-games.svg`, `k-maps.svg`, `k-translate.svg`, `k-workshop.svg`) | status pages | shipped (fewer icons once the screen guide regenerates) | **stays** |
| 13 | Material Design Icons micro-sd, usb (`:25`) | same files (`card.svg`, `usb.svg`) | status pages | shipped | **stays** |
| 14 | XZ Embedded (`:26`) | `src/xz/` (12 files incl. `COPYING`) | only `NomadZimServe.h:28` | removed (Archive guide) | **goes** |
| 15 | Zstandard decoder (`:27`) | `src/zstd/` (6 files incl. `LICENSE`) | only `NomadZimCore.h:31`, `tools/zimtest/run.sh` | removed | **goes** |
| 16 | jQuery 3.6.0 (`:38`) | `SD_Card_Template/assets/jquery.min.js` | **nothing** (note 1) | dead today; delete recommended | **goes if the file goes** |
| 17 | epub.js (`:39`) | `assets/epub.min.js` | `epub.html`, `archive.html` | removed | **goes** |
| 18 | JSZip (`:40`) | `assets/jszip.min.js` | `epub.html`, `archive.html` | removed | **goes** |
| 19 | PDF.js (`:41`) | `assets/pdf.min.js`, `pdf.worker.min.js` | `pdf.html`, `archive.html` | removed | **goes** |
| 20 | Plyr 3.7.8 (`:42`) | `assets/plyr.min.js`, `plyr.css`, `plyr.svg` | `movies.html`, `shows.html`, `gallery.html`, `nomad-utils.js`, `nomad-cast.js` | **shipped** | **stays** (note 2) |
| 21 | Leaflet 1.9.4 (`:43`) | `assets/leaflet/` | `maps-basic.html` | removed | **goes** |
| 22 | protomaps-leaflet (`:44`) | `assets/leaflet/protomaps-leaflet.js` (+`.LICENSE.txt`) | maps | removed | **goes** |
| 23 | MapLibre GL JS (`:45`) | `assets/maps/maplibre-gl*` (+`LICENSE-maplibre.txt`) | `maps.html` | removed | **goes** |
| 24 | PMTiles (`:46`) | `assets/maps/pmtiles.js` (+`LICENSE-pmtiles.txt`) | maps | removed | **goes** |
| 25 | @protomaps/basemaps (`:47`) | `assets/maps/basemaps.js` (+`LICENSE-basemaps.md`, `SOURCE.txt`) | maps | removed | **goes** |
| 26 | Protomaps sprites (`:48`) | `assets/maps/sprites/` (+`LICENSE.md`) | maps | removed | **goes** |
| 27 | Noto Sans glyphs (`:49`) | `assets/maps/fonts/` | maps | removed | **goes** |
| 28 | pako (`:50`) | `assets/pako.min.js` | `comics.html` | removed | **goes** |
| 29 | fzstd (`:51`) | `assets/fzstd.min.js`; copy in the tools zip `zim/fzstd.min.js` | `archive.html`, `zim-sw.js`, card tools' ZIM indexer | removed (Archive + card-tools guides) | **goes** |
| 30 | xzwasm (`:52`) | `assets/xzwasm.min.js` | `archive.html`, `zim-sw.js` | removed | **goes** |
| 31 | unzipit (`:53`) | `assets/unzipit.min.js` | `assets/nomad-docs.js`, `assets/nomad-model.js` | removed | **goes** |
| 32 | uncompress.js (`:54`) | `assets/uncompress.js` | `comics.html` | removed | **goes** |
| 33 | libunrar-js (`:55`) | `assets/libunrar.js`, `.js.mem`; also in `EmulatorJS/data/compression/` | `comics.html`, EmulatorJS | removed | **goes** |
| 34 | chess.js (`:56`) | `assets/chess.min.js` | `Games/Chess.html` | removed | **goes** |
| 35 | tenuki (`:57`) | `assets/tenuki.min.js` | `Games/Go.html` | removed | **goes** |
| 36 | nomad-qr.js (Nayuki-derived) (`:58`) | `assets/nomad-qr.js` | `admin.js:2643` (WiFi QR) | **shipped** | **stays** |
| 37 | nomad-icons.js (Feather-derived) (`:59`) | `SD_Card_Template/nomad-icons.js` | every kept page | **shipped** | **stays** (the removed sections' icons inside it may be pruned by the UI guide; the row is unaffected) |
| 38 | core-js, localForage (in epub.min.js) (`:61-62`) | inside `epub.min.js` | readers | removed | **goes** |
| 39 | rangetouch, loadjs (in plyr.min.js) (`:62`) | inside `plyr.min.js` | Plyr | shipped | **stays** |
| 40 | EmulatorJS 4.2.3 + 6 cores (`:64-83`) | `SD_Card_Template/EmulatorJS/` (`LICENSE`, `data/version.json`, `data/cores/LICENSE-{fceumm,gambatte,genesis_plus_gx,mgba,prboom,snes9x}`) | `games.html` | removed (Games guide) | **goes** (whole section) |
| 41 | Wikipedia ZIM sample (`:89`) | `Archive/wikipedia_en_100_nopic_2026-07.zim` + `.nomad-zim/` (75 files) | Archive | removed | **goes** |
| 42 | `Maps/dc/` USGS (`:90`) | `Maps/dc/` (188 files) | Maps | removed | **goes** |
| 43 | Moby Dick (`:91`), The Iliad (`:92`) | `Books/MobyDick.epub`, `Books/TheIliad.pdf` | Books | removed | **goes** |
| 44 | Musopen Bach Aria (`:93`) | `Music/` (24 files) | Music | **shipped** | **stays, reworded** (§4.7 edit 10) |
| 45 | Freedoom (`:94`) | `Games/Freedoom.wad`, `Games/Freedoom-COPYING.txt` | Games | removed | **goes** |
| 46 | `Games/Toolkit.png` (`:95`), `Games/Watch Together.png` (`:96`) | `Games/` | Games page cards | removed | **goes** (also under [W-keep]: the photo is a Games-page card, not used by `watch.html`; **UNVERIFIED**, check `git grep -n "Watch Together.png"`) |
| 47 | OpenStreetMap / ODbL (`:105-110`) | none in repo (card tools fetch) | card-tools map builders | removed | **goes** |
| 48 | esp-web-tools 10.4.0 (`:112-117`) | not in repo; vendored into the site by `tools/release/assemble_site.py` | flash page | shipped (site) | **stays** |
| 49 | Espressif binary libraries, GPL additional permission (LICENSING `:86-97`) | via the core | firmware | shipped | **stays** |
| 50 | Case models CC BY-SA 4.0 (LICENSING `:9`) | `case/*.stl` (3 files) | case | shipped | **stays** |

Notes.
1. **jQuery is already dead.** `git grep -n -i jquery` finds only the file itself, a `window.jQuery`
   test inside `plyr.min.js`, a `jqueryFileTree` CSS class string in
   `JcorpNomadProject.ino:5395` and a comment in `NomadZimServe.h:838`. No page has a
   `<script src=…jquery…>`, and no script loads it dynamically. Deleting the file (and its row,
   and adding it to `tools/ui-removed.txt` so it leaves field cards) is safe; it belongs to no
   section guide, so the implementer of this guide should raise it with whoever owns
   `tools/ui-removed.txt`.
2. **Existing gap: Plyr's licence text isn't on the card.** MIT asks that the copyright and
   permission notice go with every copy. `plyr.min.js` has no banner (checked: it starts with
   the UMD wrapper), `plyr.css` neither, and THIRD-PARTY-NOTICES.md isn't copied to the card.
   The removed map libraries had their `LICENSE-*` files beside them; Plyr never did. Plyr is
   now the main third-party library on the card. Recommend adding
   `SD_Card_Template/assets/LICENSE-plyr.txt` with Plyr 3.7.8's MIT licence text (from the
   `plyr` npm package; **not fetched here**) and naming it in the `:42` row. It is an interface
   file, so it rides the next signed interface update. Same gap, smaller, for `nomad-qr.js` and
   `nomad-icons.js`, which are Jcorp Nomad's own (MIT per TPN) and carry their notices in their
   headers (`nomad-qr.js:1-4` checked; `nomad-icons.js` **UNVERIFIED**).
3. **Per-component licence files in the tree.** `git ls-files | grep -i -E "licen|copying|notice"`
   gives 22 files. Going with their folders: `SD_Card_Template/EmulatorJS/LICENSE`,
   `EmulatorJS/data/cores/LICENSE-*` (6), `Games/Freedoom-COPYING.txt`,
   `assets/leaflet/protomaps-leaflet.LICENSE.txt`, `assets/maps/LICENSE-basemaps.md`,
   `LICENSE-maplibre.txt`, `LICENSE-pmtiles.txt`, `assets/maps/SOURCE.txt`,
   `assets/maps/sprites/LICENSE.md`, `src/xz/COPYING`, `src/zstd/LICENSE` (16). Staying:
   `LICENSE`, `LICENSING.md`, `THIRD-PARTY-NOTICES.md`, `src/AsyncWebServer/LICENSE`,
   `tools/card-tools/LICENSE` (GPL-3.0 text; stays, the tools stay) (5), and the tools zip's own
   copy `Travel-Card-Tools/LICENSE`. **A licence file must not be deleted while its component
   stays**: the implementer deletes these only as part of deleting the whole folder.
4. **Card tools' Python dependencies** (`tools/card-tools/requirements.txt`: osmium, pmtiles,
   numpy, Pillow, zstandard) are installed on the user's PC from PyPI, not shipped, so they need
   no notice. After the cleanup only Pillow is still needed by a kept job (covers/previews); the
   card-tools guide owns the list and the lock.
5. **Nothing that stays is missing from the notices** apart from the `docs/assets` Roboto files
   (row 10) and the Plyr licence text on the card (note 2). Checked: every `.js`/`.css` the kept
   pages load (list above) is either Travel's own (`nomad-*.js`, `theme-*.js`, `master.css`,
   `admin.js`, `nomad-utils.js`, `nomad-settings.js`) or Plyr; the firmware's kept libraries
   match rows 1-13.

### 5.2 Git history: should the notices mention it?

Yes, once, briefly (§4.7 edit 14). The licences of the removed components (MIT, BSD, Apache,
GPL-2.0 cores, the Snes9x/Genesis Plus GX non-commercial terms, the UnRAR licence, ODbL for the
shipped USGS-free map packs) attach to copies that are still distributed: the public repository
history, the v1.0.0/v1.0.1 releases on GitHub (whose interface zips contain `EmulatorJS/`,
`assets/maps/` and the rest), and cards in the field. Each of those old copies carries its own
`THIRD-PARTY-NOTICES.md` and licence files, so they stay compliant without changes to the new
file. The closing paragraph only tells a reader of the new file where the old notices are, so
nobody concludes those components were never credited. No per-component rows are needed for
history, and nothing has to be rewritten in history (consistent with `todo-plan.md:326`).

### 5.3 Touchpoints in other guides' areas (listed so nothing falls in a gap)

| Touchpoint | Exact place | Whose |
|---|---|---|
| Card-tools menu numbers referenced by INSTALL | `docs/INSTALL.md:652` ("menu item 16"), `:881` ("menu item 9"); menu in `tools/card-tools/nomad-tools.py` | card tools (with Maps/Archive/Games/Translate) |
| Card-tools zip must be rebuilt after the README edit | `SD_Card_Template/Travel-Card-Tools.zip`, `tools/card-tools/build-zip.sh`, `check-zip.sh` | card tools |
| Template's hidden-pages default named in docs | `SD_Card_Template/.system-ui.json` (`hiddenPages":["games","maps","archive","translate","cookbook","workshop","chat"]`) vs `README.md:190`, `docs/INSTALL.md:694`, `:747`, `tools/card-tools/README.md:257` | UI registry |
| Interface-update set named in docs | `tools/ui-manifest.py` (`EmulatorJS/`), `docs/building-and-verifying.md:96`, `docs/INSTALL.md:810` | Games |
| `/zimview/` CORS exception named in docs | `docs/play-on-tv.md:47`, `docs/security-fixes/README.md:215` (D11) | Archive |
| `zimtest` in the contributor list | `docs/INSTALL.md:905`; CI step in `.github/workflows/firmware.yml` (body) | Archive |
| `jquery.min.js` dead file | `SD_Card_Template/assets/jquery.min.js` | none: raise it (§5.1 note 1) |
| Root `placeholder.jpg` loses its last users | `games.html:368`, `JcorpNomadProject.ino:3167,3220` (OPDS) | Games, Books |
| `Files/Logo.png`, `Files/PlaceholderEbook.*`, `Books/PlaceholderEbook.jpg` copies of brand files | `brand/README.md:10,13,25,28` | Files, Books |
| "More" card on the home screen | `README.md:46`; `docs/security-fixes/R-ui-redesign-spec.md:105` | home screen / UI |
| Admin file browser kept or not | `README.md:96`, `tools/card-tools/README.md:279` | owner decision, Files guide |
| Gallery clip extensions claimed in README | `README.md:299` (new text) vs `gallery.html` | Gallery owner (kept) |
| Status-screen kind icons (`k-*.svg`) | `tools/screen/icons/`; TPN row `:24` unaffected | screen |
| Watch Together photo | `SD_Card_Template/Games/Watch Together.png`, TPN `:96` | Games / Watch Together |

---

## 6. Historical records: dated note or rewrite

The repository's convention (`docs/security-fixes/README.md:3-7`, `U-update-hosting-on-your-repo.md:3-7`):
a blockquote at the very top, starting with the date in bold, saying how to read the document
after a later change; the body is left as written. `todo-plan.md:54` states the rule for decision
records ("Add a dated note to each rather than rewriting them"). **Recommendation for all ten
security-fixes files and `todo-plan.md`: a dated note, no rewrite.** They record why code was
written; rewriting them would erase the reasoning behind code that stays (the guard, sessions,
CSP sandbox, signed updates) and misdate it. Put each note **directly under the H1**, above any
existing note (newest first). Replace `20xx-xx-xx` with the date the cleanup lands, and `2.0.0`
with the release that ships it.

**`docs/security-fixes/README.md`** (dated note):
```
> **20xx-xx-xx: Travel became a media device.** Release 2.0.0 keeps only Movies, Shows, Music and
> Gallery (with Play on TV, DLNA, the admin panel and the device features), and removes Maps,
> Archive/ZIM, Chat, Watch Together, Games and the emulators, Books and the readers, the visitor
> Files section and the document viewer, Translate, Cookbook and Workshop. Travel now normally
> sits on a travel router's network (WiFi Mode); its hotspot is for setup and fallback. Read this
> pack as the record of how the kept code was made safe. Where it describes a removed feature,
> that code is gone: D11's `/zimview/` exception (Play on TV's is the only CORS left), 6.4's ZIM
> isolation and reader bounds, the card tools' map, ZIM and translation parts, 6.3's PDF and EPUB
> readers and Workshop links, 6.2's Files, Cookbook and whiteboard write rules, and R's nine home
> cards. These "Future fixes" became moot with them: map POI names; HTML games in `/Games`; the
> N64/PS1 cores; size caps for `/Translate/manifest.json` and `/.chat/log.jsonl`; the whiteboard
> switch; the reader items (pdf.js 4.x, epub.js, SVG blobs in EPUB/DOCX); chat log compaction;
> and everything under "Archives and card tools" except `fix_videos.py` running ffmpeg on
> untrusted media. Rule 2's Play on TV exception and the rest stand.
```

**`6.1-secure-first-run.md`** (dated note, short):
```
> **20xx-xx-xx:** Chat, Watch Together ("party") and multiplayer, named here among the guest
> features an unclaimed unit keeps (§4.2, §7), were removed in 2.0.0. Nothing else in this
> document changed.
```
(Under [W-keep], replace `Chat, Watch Together ("party") and multiplayer` with `Chat and multiplayer`.)

**`6.2-guest-write-policy.md`** (dated note):
```
> **20xx-xx-xx: read with the media-only change (2.0.0).** The Files, Cookbook and Games pages,
> the live whiteboard (`/.whiteboard`), Chat and the Archive are gone. The visitor-writable set
> this document designs (§4.1) is now Gallery only, add-only, while the admin turns uploads on.
> The rules for Files, Cookbook and the whiteboard, the ZIM part check (§4.5) and the trusted-file
> rows for `/Archive`, `/Translate`, `/Maps`, `/.chat` and `/Workshop` (§4.6) describe removed
> code. The allowlist design, the default-off migration and the path folding stand.
```
(Under the **[U-none]** decision: `The visitor-writable set this document designs is now empty: only a signed-in admin writes to the card.`)

**`6.3-untrusted-documents-and-admin-session.md`** (dated note):
```
> **20xx-xx-xx: read with the media-only change (2.0.0).** The PDF and EPUB readers, comics,
> the document viewer, Cookbook, Workshop and Chat are gone, so §4.1-§4.3, the Workshop link fix
> and most of §4.4's audit describe removed pages; epub.js and PDF.js left the card with them.
> The admin session (§4.5: the HttpOnly cookie, `X-Nomad-Admin`, lifetimes, the password
> re-check) and the `CSP: sandbox` header for HTML and SVG in people's folders stand, and are
> what still protects the admin from files on the card.
```

**`6.4-zim-archives-and-card-tools.md`** (dated note):
```
> **20xx-xx-xx: the Archive was removed in 2.0.0.** `NomadZimCore.h`, `NomadZimServe.h`,
> `archive.html`, `zim-sw.js`, `assets/zim-frame.js`, `tools/zimtest/` and the card tools' ZIM,
> map-pack and translation jobs are gone, and with them §4.1, §4.2, §4.3 items 2-4 and 6, and the
> `/zimview/` CORS exception (D11). What stands from this document: the card tools' source in
> `tools/card-tools/`, the reproducible zip and its CI check (§4.3 item 1, without the ZIM pins),
> and the hash-locked pip install (§4.3 item 5). Read the rest as a record.
```

**`6.5-wifi-mode-hardening.md`** (dated note):
```
> **20xx-xx-xx:** since 2.0.0 WiFi Mode is how Travel is normally used: it sits on a travel
> router's network, and the hotspot is for setup and fallback. Everything here stands. The CORS
> rows for the archive, games, maps and multiplayer lists (§2), the `/zimview/` exception (D11)
> and the regression items for the readers, EmulatorJS, Maps, the ZIM reader, Translate, Watch
> Together and multiplayer games (§7) name features that were removed then.
```
(Replace `the hotspot is for setup and fallback` with `the hotspot is still offered for use without a router` under [H-A]; drop `Watch Together` under [W-keep].)

**`6.6-signed-interface-updates.md`** (dated note; **PARTLY READ**):
```
> **20xx-xx-xx:** the template figures here (913 updatable files, 741 empty map glyph files,
> 39.5 MB) are from before 2.0.0, which removed the maps, the emulators and the readers. The
> updatable set is now root files with an extension and `assets/`. Removing those sections is the
> first release that deletes more files from cards than one list may name (512 removes); see
> docs/media-only-cleanup for how that was handled. The design stands.
```
(The last sentence must match what the field-cards design actually did; edit it then.)

**`6.7-reproducible-builds-and-signing-tools.md`**: **no note needed** (**PARTLY READ**). Its
only touches are the card-tools zip being built deterministically (stands) and examples; the grep
(§13) found no section-specific design. Optional one-liner if the owner wants all ten notes for
consistency: `> **20xx-xx-xx:** unchanged by the media-only change (2.0.0), except that the card-tools zip it builds no longer holds the ZIM, map and translation tools.`

**`R-ui-redesign-spec.md`** (dated note; important, because the spec says "Do not remove
features", §6 `:262`, and its acceptance criteria require "All existing sections … remain
accessible", `:414`):
```
> **20xx-xx-xx: the owner has since cut Travel back to four sections** (2.0.0): Movies, Shows,
> Music and Gallery. That owner decision overrides this spec's §6 "Do not remove features" and
> the acceptance criterion "All existing sections and functionality remain accessible". The home
> screen's nine cards and the More card (§3, *amended*) become the four kept sections' cards. The
> design system, header, palettes, Appearance panel and performance rules stand. The mockup
> (`assets/nomad-ui-mockup.png`) still shows Books, Files and the other removed sections: read it
> for layout and style only, as before.
```

**`U-update-hosting-on-your-repo.md`** (dated note; **PARTLY READ**):
```
> **20xx-xx-xx:** the card tools' map packs (rows 11-12 of §2, F8, §4.6, O3) were removed with
> Maps in 2.0.0, so no part of Travel fetches from nomadflash.jcorptech.net any more. The update
> hosting this document designs stands. The interface paths under `update/v1/ui/<ver>/` no
> longer include `EmulatorJS/` from 2.0.0 on.
```

**`todo-plan.md`** (dated note, after the H1, above the 2026-11-27 status):
```
> **20xx-xx-xx: Travel became a media device (2.0.0).** Maps, Archive, Chat, Watch Together,
> Games, Books, the Files section, Translate, Cookbook and Workshop were removed, and Travel now
> plugs into a travel router. Read this plan as the record of 2026-11-27. Moot since then: §6 and
> the map-packs patch (option b), the §7 card-tools README items about maps, ZIM and games, the
> "Defaults" part of §10 (it chose pages that no longer exist), B7's `games.html` reference, the
> §8 future fixes about the emulator CDN, `/Games` sandboxing, chat compaction and map names, the
> P4 comment mentions in `maps.html` and `nomad-epub-reader.js` (§9; those files are gone), and
> the "Default pages" and "Map packs" rows under Decisions. §10's hotel guide matters more now:
> it is the main setup. todo.md has the current list.
```

**`docs/play-on-tv.md`**, **`docs/building-and-verifying.md`**: not historical records; edited
in place (§4.3, §4.4).

---

## 7. Units and cards already in the field (documentation side)

What a person with a 1.0.x unit meets in the docs after 2.0.0, and what the docs must say:
- **The README and INSTALL describe only four sections.** A 1.0.x owner who updates must be
  told, once, what happens to their `/Books`, `/Games`, `/Maps`, `/Archive` and so on: shown no
  more, kept on the card (or deleted, if the field-cards guide decides that). §4.1 edit 3 puts
  this in the README status paragraph; the same text belongs in the **release notes** of 2.0.0
  (`gh release edit`, `todo.md:56-58` already tracks writing notes).
- **Old card-tools copies on cards** (`Travel-Card-Tools.zip` from 1.0.x) still offer the map,
  ZIM and translation jobs and still fetch map packs from the original's server. Nothing in the
  docs can reach them; the release note should say "get the new card tools from the card after
  the interface update, or from the release".
- **Bookmarked doc anchors:** removed README headings: none (the `Folder Structure`, `Supported
  Formats`, `Travel Card Tools` headings stay). Removed card-tools README anchors:
  `#3-add-zim-archives` … `#15-translation-languages`, and the kept jobs' anchors change number
  (`#5-pictures` → `#3-pictures`, etc.). Only the card-tools README's own table links to them
  (`git grep -n "card-tools/README.md#"` prints nothing else).
- **Notices for what is still on field cards:** covered by §5.2 (old notices live in those
  versions; field cards still hold their own copies of the licence files until the field-cards
  guide removes the folders, and when it removes a folder it removes the licence file with it,
  which is correct).

No `tools/ui-removed.txt` entries come from this guide (documents are not interface files),
except the optional `assets/jquery.min.js` (1 remove) and, if added, nothing else.

---

## 8. `todo.md` and `todo-plan.md` in detail

### 8.1 Items that become moot (delete, or stub)

| Line | Item | Why moot | Action |
|---|---|---|---|
| `todo.md:144-158` | §6 map packs from the original's server (4 items incl. the OpenStreetMap credit in `maps.html`) | Maps and the map tools are removed | delete section, keep a numbered stub (§4.5 edit 4) |
| `todo.md:169` | point the map packs at §6 | same | delete |
| `todo.md:211-218` | emulator cores that forbid commercial use | EmulatorJS removed | delete |
| `todo.md:245-248` | default pages (Translate, Maps abroad) | all hidden-by-default pages removed | delete (optional Play on TV default item instead) |
| `todo.md:126-132` (part) | sample books with no recorded source (`All Top Comics 6.cbz`, `PlaceholderEbook.pdf` and its `Files/` copy, the `Files/` clip) | Books and Files folders removed | reword (§4.5 edit 3) |
| `todo-plan.md:387-412` | §6 option (b) patch, OSM notice, user agents in map tools, menu blurb | Maps removed | dated note (§6) |
| `todo-plan.md:601-614` | §10 Defaults | moot | dated note |
| `todo-plan.md:503`, `:508` | item 11 (emulator CDN), item 7 (sandbox `/Games`) | Games removed | dated note |
| `todo-plan.md:515` | chat compaction | Chat removed | dated note |
| `todo-plan.md:529` | P4 comments in `maps.html`, `nomad-epub-reader.js` | files removed | dated note (the `NomadZimServe.h:814` one too) |

### 8.2 Items that change

| Line | Item | Change |
|---|---|---|
| `todo.md:118-120` | photograph Travel in the hotel setup, screenshots of the home screen, a section, Play on TV's remote, the admin panel | keep; add "the router with Travel in its USB port" to the photo, and note the screenshots must show the four-card home screen |
| `todo.md:173-175` | card-tools screenshots | reword (§4.5 edit 9) |
| `todo.md:182-187` | streaming capacity | router first (§4.5 edit 10) |
| `todo.md:195-198` | security future fixes | note the moot ones (§4.5 edit 11) |
| `todo.md:207-209` | buying links | the router is now required; name the Beryl (§4.5 edit 12) |
| `todo.md:223-233` | hotel setup guide | now the main setup; top priority (§4.5 edits 14-15) |
| `todo.md:240-244` | without a router | becomes the recorded decision [H-A]/[H-B] (§4.5 edit 18) |
| `todo.md:116-117` | Musopen note | clarify that the Demo songs are the same recording (§4.5 edit 21) |

### 8.3 New items this cleanup creates (append as `todo.md` §11, "After the media-only cleanup")

```
## 11. After the media-only cleanup

**Why it matters:** Travel 2.0.0 keeps only Movies, Shows, Music and Gallery and plugs into a
travel router. These are the loose ends of that change.

- [ ] **Release notes for 2.0.0** saying which sections went, what happens to people's own files
      in `/Books`, `/Games`, `/Maps`, `/Archive` and the other old folders, and to get the new
      card tools.
- [ ] **Owner decisions still open:** Watch Together (removed or kept), the admin file browser
      (kept), visitor uploads to Gallery (kept), and whether the hotspot is described as a way to
      use Travel or only for setup and fallback. The README and INSTALL carry the chosen wording.
- [ ] **Which GL.iNet Beryl was tested** (Beryl AX GL-MT3000 or Beryl 7 GL-MT3600BE): name it in
      the README, INSTALL 9.1 and docs/play-on-tv.md.
- [ ] **Retake the card-tools screenshots** that show removed jobs or folders (`02-main-menu.png`,
      `10-add-media-pick-folder.png`, `20-check-card-fresh.png`, `40-pictures.png`,
      `61-rebuild-index.png`), with "Travel Card Tools" in the title; rebuild the tools zip once.
- [ ] **Measure the card template again** and put the figure in docs/INSTALL.md 8.2 (it was
      about 150 MB with the old sections).
- [ ] **Plyr's licence text on the card:** add `SD_Card_Template/assets/LICENSE-plyr.txt`, now
      that Plyr is the main third-party library there (THIRD-PARTY-NOTICES.md lists it, but that
      file isn't on the card).
- [ ] **`assets/jquery.min.js`:** no page loads it. Delete it (with its THIRD-PARTY-NOTICES.md row
      and a `tools/ui-removed.txt` entry), or say why it stays.
- [ ] **`placeholder.jpg` in the card's root:** after the cleanup only its copies in `Movies/` and
      `Shows/` are used. Delete the root file, or keep it as the poster source and say so in
      brand/README.md.
- [ ] **Roboto files in `docs/assets/`:** check their licence (Apache-2.0 before 2023, OFL-1.1
      since) and name them in THIRD-PARTY-NOTICES.md.
- [ ] **A test that the removed sections stay out of the docs:** add the grep in
      docs/media-only-cleanup (guide 16, section 10) to CI, with its listed exceptions.
```

---

## 9. Sample media after the cleanup

What stays in the template (from `git ls-files`, sizes from the working tree):

| Folder | Files | Recorded source | Licence | Flagged in `todo.md` §4? |
|---|---|---|---|---|
| `Movies/` | `The Phantom of The Opera.mp4` (164,475 B, a 20-second clip, Lavf58.76.100), `The Phantom of The Opera.jpg` (559,988 B) | none | unknown | **yes** (`todo.md:127-128`) |
| `Movies/` | `MoviePlaceholder.mp4`, `MoviePlaceholder2.mp4` (identical, sha256 `ea9213bc…`, 56,160 B) | none ("placeholder clips") | unknown | **yes** (`todo.md:128`) |
| `Movies/` | `MoviePlaceholder.jpg`, `MoviePlaceholder2.jpg` (48,092 B) | Travel's poster, `brand/travel-poster.svg` | Travel's own (logo rules, LICENSING.md) | n/a (done, `todo.md:112-113`) |
| `Shows/` | `Placeholder Show.jpg` | Travel's poster | Travel's own | n/a |
| `Shows/Placeholder Show/` | 7 clips: 2 × the 56,160-byte placeholder, 5 × the 164,475-byte clip that is also `The Phantom of The Opera.mp4` (sha256 `1d81c66d…`) | none | unknown | **yes** (`todo.md:128`, "placeholder clips in … `Shows/`"; it does not say they are the Phantom clip) |
| `Music/` | 17 "Demo" songs (identical, sha256 `f941afb5…`, 481,371 B) and 7 `Format Test - Bach Aria/` files (AAC, FLAC, M4A, MP3, OGG, OPUS, WAV) | ID3 tags: "Goldberg Variations, BWV. 988; Aria", Shelley Katz, "Musopen Kickstarter Project", 2012, musopen.org | Public domain (per TPN `:93`; **not re-verified online here**) | no (recorded) |
| `Gallery/` | 7 cat photos `PlaceholderCat1(WEBP).webp` … `PlaceholderCat7(PNG).png` (8.8-63.5 KB) | none | unknown | **yes** (`todo.md:130`) |

What leaves with the removed folders (for the notices): `Archive/` (76 files, 15.3 MB ZIM),
`Books/` (8 files incl. MobyDick, TheIliad, All Top Comics 6), `Files/` (4: `Logo.png`,
`MoviePlaceholder.mp4`, `PlaceholderEbook.jpg/.pdf`), `Games/` (14 non-image files plus covers,
incl. Freedoom), `Maps/dc/` (188), `Cookbook/`, `Workshop/`, `EmulatorJS/`.

`todo.md` §4 today also flags `Books/All Top Comics 6.cbz` and its cover, `Books/PlaceholderEbook.pdf`
and the `Files/` clip: those leave, so the item shrinks (§4.5 edit 3).

---

## 10. Images and diagrams

| Image | Shows (looked at with Read unless noted) | Removed section in it? | Action |
|---|---|---|---|
| `docs/security-fixes/assets/nomad-ui-mockup.png` | the owner's mockup: home cards Movies, Shows, Music, Books, Gallery, Files; panels for comics, Cookbook, Moby Dick reader, Files, Gallery, Maps, Games, Music, a Workshop 3D preview | yes: Books, Files, comics, Cookbook, Maps, Games, Workshop | **keep** (it is the R spec's supplied reference, a historical record); the R dated note (§6) says to read it for layout only |
| `tools/card-tools/docs/screens/02-main-menu.png` | the 16-item menu (ZIM, archives, games, maps ×5, translation) | yes | **retake** after the card-tools change, or delete with README `:10` |
| `…/10-add-media-pick-folder.png` | folder choice: Movies, Shows, Books, Music, Gallery, Games, Cookbook, Workshop, Files; "ZIM archives and maps…" | yes | **retake** or delete with README `:56` |
| `…/20-check-card-fresh.png` | per-folder counts incl. Books, Games, Cookbook, Workshop, Files, Maps, Archive; `/media/you/NOMAD` | yes | **retake** or delete with README `:65` |
| `…/40-pictures.png` | Pictures jobs incl. "Covers for books", "Shrink recipe photos", `Books/Camping Checklist.pdf` | yes | **retake** or delete with README `:114` |
| `…/61-rebuild-index.png` | index run listing Books, Files, Games, Cookbook, Workshop | yes | **retake** or delete with README `:162` |
| `…/30-zim-add.png`, `31-zim-add-search-index.png`, `32-zim-speed-up.png`, `60-speed-up-games.png`, `71-map-tiles-download.png`, `73-map-sizes-sets.png`, `76-shrink-map-tiles.png`, `79-build-maps-what-it-gets.png`, `80-build-maps-run.png`, `86-translation-download.png` | the removed jobs (by name and README context; not each opened) | yes, wholly | **delete** (§3) |
| `…/01-start-pick-card.png`, `11-add-media-shows.png`, `50-fix-videos.png`, `52-subtitles.png`, `90-format-card.png` | kept jobs (not opened; by README context) | **UNVERIFIED** by eye; their jobs stay | keep; existing `todo.md:173` item covers their "Nomad" title |
| `NomadMk5Scan.gif` (first frame viewed) | Jcorp unit, "Connect to: Jcorp_Nomad", tree | no section as subject; later frames show scan screens (**not every frame viewed**) | owner decision on the original's images (`todo.md:121-125`), unaffected |
| `NomadCoverMK4v2.png`, `NomadCoverMk5.jpg`, `NomadMk4Explode.png`, `NomadMk5Explode.jpg`, `NomadMk5Printed.jpg`, `NomadMk5Spin.gif`, `NomadMk5Update.gif`, `NomadNewScreen.png` | product photos/renders (per `todo-plan.md:312-322`; not opened) | no | unaffected; owner decision |
| `docs/Nomad Technical Diagram.png` | "Jcorp Nomad PCB" drawing (per `todo-plan.md:323`; not opened) | no | unaffected |
| `docs/assets/*.png` (`Logo (2).png`, `nomad-card-48.png`, `nomad-wifi-48.png`) | Travel's mark, screen icons | no | keep |
| `brand/*.svg` | Travel's logo | no | keep |

None of the images is referenced by README or INSTALL (`git grep` in §13), so no document line
breaks when they go, except the card-tools README lines named above.

---

## 11. Glossary after the change

Use these, everywhere, consistently (they match the UI: `admin.js:1632` labels, page titles
`Travel • Movies`, `Travel • Shows`, `Travel • Music`, `Travel • Gallery`):

| Say | Not | Notes |
|---|---|---|
| **Movies** | Films (as a section name), Movie library | "films" is fine as the plain word for the items ("your own films") |
| **Shows** | TV Shows, Series | the brief says "TV Shows"; the UI says Shows, so the docs follow the UI |
| **Music** | Music Player (as a section name) | "the music player" fine as a description |
| **Gallery** | Photo gallery, Photos, Gallery & Files | |
| **the four sections** / **sections** | pages (for these four), libraries | "Pages" stays as the admin panel's tab name |
| **travel router** | router (alone, on first mention), hotspot router, GL.iNet router | first mention per document: "a travel router (Travel is tested with a GL.iNet Beryl)" |
| **WiFi Mode** | station mode, client mode, home network mode | the admin panel's name |
| **Travel's hotspot** / **its own hotspot** | access point, AP mode | |
| **Play on TV** | casting (as a feature name) | |
| **TV support (DLNA)** | | |
| **File Browser (admin)** | Files, Files section | only under [F-keep] |

Old words that must not appear in the edited documents (outside the listed exceptions). The
proof, run from the repository root after the work; it must print only the exceptions below:

```bash
git grep -n -i -E '\b(maps?|map packs?|archives?|zim|wikipedia|kiwix|encyclopedia|chat|watch together|party|games?|emulators?|emulatorjs|roms?|doom|freedoom|books?|e-?books?|epub|comics?|webtoon|audiobooks?|read aloud|translat(e|ion)|cookbook|recipes?|workshop|3d models?|stl|whiteboard|multiplayer|opds|leaflet|maplibre|pmtiles|openstreetmap|offline (libraries|encyclopedia|maps|translation))\b' -- \
  README.md docs/INSTALL.md docs/play-on-tv.md docs/building-and-verifying.md \
  LICENSING.md THIRD-PARTY-NOTICES.md brand/README.md tools/card-tools/README.md \
  tools/handbrake/README.md tools/release/site/ \
  ':!tools/card-tools/README.md' 2>/dev/null
git grep -n -i -E '\b(maps?|archives?|zim|wikipedia|games?|emulators?|books?|epub|comics?|translat(e|ion)|cookbook|recipes?|workshop|chat)\b' -- tools/card-tools/README.md
git grep -n -E '`/Files`|/Files\b|Files section|Gallery & Files' -- README.md docs/INSTALL.md tools/card-tools/README.md brand/README.md THIRD-PARTY-NOTICES.md
```

Expected, justified exceptions (anything else is a miss):
- `README.md:5` "Jcorp Nomad is built for camping" (the fork statement; no section named).
- `README.md` and `docs/INSTALL.md`: "3D-printed case", "3D model of both boards" (Waveshare's
  wiki), `waveshare.com/wiki/…` URLs (`\bwiki\b` is not in the pattern for that reason).
- `docs/INSTALL.md`: `git archive HEAD` (`:258`, and in building-and-verifying `:22` is not in
  scope of the pattern because `archive` there is followed by `HEAD`; it **will** match `archive`;
  accept these three lines: INSTALL `:258`, building-and-verifying `:22`, `:44`), "ROM download
  mode" (`:471`; `\broms?\b` matches "ROM"; accept), `ESP-ROM:esp32s3` (`:579`, `:870`; accept).
- `docs/building-and-verifying.md:150` "maps them back" (gdb; accept).
- `docs/play-on-tv.md:47` the `/zimview/` history in the new C8 wording (accept, or drop the
  parenthesis to avoid it).
- `THIRD-PARTY-NOTICES.md`: the new "Earlier versions" section (§4.7 edit 14) names removed
  components on purpose (accept that section only).
- `LICENSING.md:51-53` "works with Nomad cards" etc.: no match expected.
- `tools/handbrake/README.md`: no match expected.
- Third command: no output expected under [F-remove]; under [F-keep] none either (the file browser
  is called "File Browser").

The historical records (`docs/security-fixes/*`, `todo-plan.md`, `docs/media-only-cleanup/*`)
are **deliberately excluded**: they keep their old wording under a dated note. To prove each
has its note:
```bash
for f in docs/security-fixes/{README,6.1-secure-first-run,6.2-guest-write-policy,6.3-untrusted-documents-and-admin-session,6.4-zim-archives-and-card-tools,6.5-wifi-mode-hardening,6.6-signed-interface-updates,R-ui-redesign-spec,U-update-hosting-on-your-repo}.md todo-plan.md; do sed -n '2,4p' "$f" | grep -q 'media-only\|media device\|four sections\|2\.0\.0' || echo "no dated note: $f"; done
```

---

## 12. Proof of removal (documents and notices)

Must print nothing (or only §11's exceptions):
1. The three greps in §11.
2. `for p in $(grep -o -E '`[^`]*\.(js|css|svg|mjs|zim|wad|epub|pdf|cbz)`' THIRD-PARTY-NOTICES.md | tr -d '`'); do q="SD_Card_Template/assets/$p"; [ -e "$q" ] || [ -e "SD_Card_Template/$p" ] || [ -e "$p" ] || echo "notice for missing file: $p"; done`
   — every file a notice names exists (run after the "Earlier versions" paragraph is in place;
   that paragraph names projects, not files, so it passes).
3. `ls SD_Card_Template/EmulatorJS SD_Card_Template/assets/maps SD_Card_Template/assets/leaflet firmware/JcorpNomadProject/src/xz firmware/JcorpNomadProject/src/zstd 2>/dev/null` prints nothing **before** the matching TPN rows are deleted (order check: notices go after files).
4. `git grep -n "THIRD-PARTY-NOTICES.md#emulators"` → nothing.
5. `git grep -n -E "docs/screens/(30|31|32|60|71|73|76|79|80|86)-"` → nothing.
6. `git grep -n -E "Files/Logo.png|Books/PlaceholderEbook|Files/PlaceholderEbook" -- brand LICENSING.md THIRD-PARTY-NOTICES.md` → nothing.
7. `bash tools/card-tools/check-zip.sh` passes (the zip was rebuilt after the README edit).
8. Every relative link in the edited Markdown resolves: `grep -o -E '\]\(([^)#h][^)#]*)' README.md docs/*.md tools/card-tools/README.md | …` (check by hand, there are under 40), and the new anchors `#91-join-your-travel-router` and the card-tools `#1-add-media` … `#7-format-a-card` exist as headings.

Must print something (positive checks):
- `grep -n "Beryl" README.md docs/INSTALL.md docs/play-on-tv.md` → at least one line each.
- `grep -n "Plyr" THIRD-PARTY-NOTICES.md` → the row stays.
- `grep -n "Musopen" THIRD-PARTY-NOTICES.md` → the row stays.

---

## 13. Order of work, and dependencies on other guides

1. **Wait** for the section guides to delete the files; notices and docs follow the code, never
   lead it (a notice must not vanish while its file ships; a doc must not stop describing a
   feature a release still has).
2. The owner decides [H], [W], [F], [U] (or the implementer uses the working assumptions:
   [H-B], [W-remove], [F-keep], [U-gallery]).
3. Edit `THIRD-PARTY-NOTICES.md` and `LICENSING.md` (§4.6-4.7) in the same commit that deletes
   the last component each row covers (or right after), checked with §12 step 3.
4. README and INSTALL (§4.1-4.2), play-on-tv and building-and-verifying (§4.3-4.4), brand
   (§4.8).
5. Card-tools README (§4.9) in the card-tools guide's commit, then rebuild the zip once.
6. Delete the 10 screenshots (§3) in that same commit.
7. Dated notes (§6) and todo.md (§4.5, §8): last, when the release number and date are known.
8. Run §11 and §12.

Depends on: the card-tools guide (menu numbers, kept jobs, zip), the UI-registry guide
(`.system-ui.json` defaults, More card), the Games guide (`ui-manifest.py` set, EmulatorJS),
the Archive guide (`/zimview/`, `zimtest`, `src/xz`, `src/zstd`), the field-cards design (what
an update does to old folders: README status line and release notes), and the Books/Files
guides (placeholder copies, `Files/Logo.png`).

---

## 14. Risks, unknowns and questions for the owner

Riskiest findings:
1. **The R spec forbids what this cleanup does.** `R-ui-redesign-spec.md:262` ("Do not remove
   features") and `:414` ("All existing sections and functionality remain accessible") are
   acceptance criteria an agent may still apply. Without the dated note in §6, a later agent
   working from the security-fixes pack could "restore" sections. The note is not optional.
2. **Notices can go out of step with files.** Twenty rows go; Plyr and nomad-qr stay. A blanket
   "web interface" table rewrite would be easy to over-delete. Plyr is still loaded by Movies,
   Shows, Gallery and the cast remote; its licence text has never been on the card (existing gap,
   §5.1 note 2).
3. **The card-tools README is inside a CI-checked zip**, and INSTALL quotes its menu numbers.
   Editing either alone breaks CI or leaves wrong instructions.

Other risks:
4. `jquery.min.js` is dead today; deleting it is safe but no guide owns it.
5. Root `placeholder.jpg` loses its last two users (Games, OPDS); LICENSING.md and brand README
   name it.
6. The `README.md:145-151` duplicate migration steps (pre-existing) are fixed here in passing.
7. The INSTALL template size (`:701`) was already wrong (160 vs 150 MB measured).

Unknowns / could not verify:
- Which GL.iNet Beryl model was tested; GL.iNet menu names in INSTALL 9.1 (taken from
  `todo-plan.md`, not checked against GL.iNet).
- The Musopen recording's public-domain status (not checked online; ID3 tags only).
- The licence of `docs/assets/Roboto-*.ttf` (Apache-2.0 vs OFL-1.1).
- Plyr 3.7.8's licence text (not fetched).
- Gallery's exact clip extensions (README edit 32 uses the card-tools table).
- `6.6`, `6.7` and `U` were read in part plus a full keyword grep, not line by line.
- Five kept card-tools screenshots and most root `Nomad*` images were not opened (judged by name
  and by `todo-plan.md:312-323`); `NomadMk5Scan.gif` only its first frame.
- Whether `tools/card-tools/dev/cardzip.py` lists the screenshots by name.

Questions for the owner: [H] hotspot wording; [W] Watch Together; [F] admin file browser;
[U] Gallery uploads; the Beryl model; the release number that ships this (used in the dated
notes and README); delete `jquery.min.js` and root `placeholder.jpg`; add a Plyr licence file to
the card.

---

## 15. Search log

Files read in full: listed in §1. Images viewed: `nomad-ui-mockup.png`, `02-main-menu.png`,
`10-add-media-pick-folder.png`, `20-check-card-fresh.png`, `40-pictures.png`,
`61-rebuild-index.png`, `NomadMk5Scan.gif` (frame 1).

| Search | Scope | Hits / result |
|---|---|---|
| removed-feature regex (map, archive, zim, wiki, chat, watch together, party, game, emulator, book, epub, pdf, comic, files, translat, cookbook, recipe, workshop, 3d, stl, whiteboard, multiplayer, offline, freedoom, opds, leaflet, openstreetmap) | README.md | 87 lines, each read in context |
| same | docs/INSTALL.md | 75 lines (most "files"/"3D"/"archive HEAD"; relevant ones listed in §4.2) |
| same | play-on-tv.md, building-and-verifying.md, brand/README.md, handbrake | play-on-tv `:47` (zimview), building `:96` (EmulatorJS), brand `:10,13,25,28` |
| removed-feature regex | 6.6, 6.7, U | 6.6: 30+ hits (map glyphs `:34`, EmulatorJS `:326`, chat `:432`); 6.7: card-tools zip only; U: map packs `:43-44,63,222-226,315,326,347,367,377,384`, EmulatorJS `:93` |
| `<script src`/`href` per kept page | 13 kept pages | §5.1 list |
| asset names in kept JS | nomad-utils, admin.js, theme-*, nomad-cast/marks/files/crypto | only `nomad-crypto.js`, `plyr.svg`, `nomad-qr.js` |
| each TPN library name (jquery, jszip, epub.min, pdf.min, plyr, leaflet, protomaps, maplibre, pmtiles, basemaps, pako, fzstd, xzwasm, unzipit, uncompress, libunrar, chess, tenuki, nomad-qr, Feather, Montserrat, Noto) | kept set | only plyr (6 files) and nomad-qr (2) |
| each library file name | whole repo (`git grep -l`) | users listed in §5.1 col. "Used by"; jquery: none |
| `git grep -i jquery` | repo | 6 files, none a loader |
| `#include .*(xz|zstd)` | firmware, tools | only `NomadZimCore.h:31`, `NomadZimServe.h:28`, `tools/zimtest` |
| `git ls-files \| grep -i licen\|copying\|notice` | repo | 22 files (§5.1 note 3) |
| `unzip -l Travel-Card-Tools.zip` (licence, zim) | zip | `LICENSE`, `zim/fzstd.min.js`, `zim/nomad-zim.js`, `pins.json`, `zim_indexer.js` |
| `placeholder.jpg` | SD_Card_Template, firmware | `games.html:368`, `ino:3167,3220` |
| `docs/screens/`, `nomad-ui-mockup`, `Nomad(Cover|Mk|New)`, `Technical Diagram` | repo | only card-tools README, LICENSING `:69-72`, todo, todo-plan, 6.4 `:363`, security README `:82`, R `:3` |
| `THIRD-PARTY-NOTICES.md#` | repo | `LICENSING.md:22` only |
| `card-tools/README.md#` | repo | none outside the file |
| sha256 of Music, Movies, Shows media; ID3 tags | template | §9 |
| `du --apparent-size` per template folder | template | total 150 MB; §4.2 edit 7 |
| `UI_PAGES`, page `<title>`s, `BUCKETS` | admin.js, kept pages, menu.html | names Movies/Shows/Music/Gallery (§11) |
| `.system-ui.json` | template | hidden list of 7 removed pages |
| `LV_FONT_MONTSERRAT` | lv_conf.h | 12, 14, 16 enabled |
| `tools/screen/icons/` | ls | 24 SVGs incl. 8 removed-kind icons |
| `requirements.txt` | card tools | osmium, pmtiles, numpy, Pillow, zstandard |
| `docviewer|pdf.html|epub.html|…` | nomad-files.js, filebrowser, gallery, movies, shows, music | only `watch.html` links in movies `:656`, shows `:1011` (Watch Together) |
| dead ends | `ui_img_1859342711.c` (named in R and the security README) | does not exist any more (replaced by the status-page images); no edit, the R dated note doesn't need it |
