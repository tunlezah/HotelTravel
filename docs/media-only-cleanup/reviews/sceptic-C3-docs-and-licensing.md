# Sceptic C3: guide 16, docs and licensing

Reviewer: sceptic C3. Baseline `ecaa43cd209c3cfedd163482529b4a0f952d3acd` (nothing outside
`docs/media-only-cleanup/` differs at HEAD: `git diff --stat ecaa43cd HEAD -- . ':!docs/media-only-cleanup'`
is empty). Guide reviewed: `docs/media-only-cleanup/sections/16-docs-and-licensing.md` (1,077 lines).
Scratch (scripts and outputs): `/tmp/claude-0/-home-user-travel/0e8f1b1d-e67c-5d5a-a860-4bf3e8a5e6de/scratchpad/sceptics/C3`
(`quotecheck.py`, `qc.json`, `diff.py`, `blind-hits.txt`, `uncited.txt`, `proof1-today.txt`, private
copy `tree/`).

Guide 16 is cross-cutting, so it is judged on its stated area (the user documents, todo files,
licence notices, card-tools README, historical records) and not on the thirteen section headings.

---

## 16-docs-and-licensing.md

**Verdict: PASS WITH GAPS.**

The guide is careful where it matters most for an implementer: every line number and every quoted
"current text" in its 133 edits is right (below, 0 errors). It never deletes a notice for something
that still ships. Its gaps are in what it claims about the product and the licences. Two INSTALL
edits describe behaviour the code doesn't have (empty sections don't hide). It calls old releases
"compliant without changes" when they are not for the GPL-2.0 emulator cores. Its "nothing that stays
is missing" check only compares names. It also misses one broken command in
`building-and-verifying.md`, the hand-update path that keeps removed pages on cards, and four loose
ends that todo.md should carry.

No BLOCKER: following the guide breaks no build, suite, boot or update, and no notice goes while
its component still ships (checked row by row, section 3 below).

### 1. Quote and line check (task 1)

Method: `quotecheck.py` parses every numbered edit in §4.1-§4.9 of the form ``N. **`:a-b`** `quote` → …``,
attributes it to the file of its §4.x heading, splits the quote on `` ` / ` `` (line joins) and
`…` (trims), and checks that each fragment occurs inside lines a..b of the baseline file
(whitespace-normalised). Edits that describe rather than quote (e.g. "Games bullet → delete") were
printed beside the real lines and checked by eye. Inserted rows ("after `:883`") and the sub-ranges
of README edit 30 were checked by hand.

| File | Edits parsed | Literal quote, script-verified | Paraphrase, checked by eye | Wrong |
|---|---|---|---|---|
| `README.md` | 35 | 22 | 13 | 0 |
| `docs/INSTALL.md` | 22 | 18 | 4 | 0 |
| `docs/play-on-tv.md` | 2 | 1 | 1 | 0 |
| `docs/building-and-verifying.md` | 1 | 1 | 0 | 0 |
| `todo.md` | 20 | 5 (+1 flagged) | 14 | 0 |
| `LICENSING.md` | 3 | 3 | 0 | 0 |
| `THIRD-PARTY-NOTICES.md` | 13 | 3 | 10 | 0 |
| `brand/README.md` | 4 | 4 | 0 | 0 |
| `tools/card-tools/README.md` | 33 | 20 (+1 flagged) | 12 | 0 |
| **Total** | **133** | **77 + 2** | **54** | **0** |

The two script flags were the guide's own shorthand, not errors: `todo.md:234-237` quoted as
"`[x] Plugged in with the router`" (the line is `- [x] **Plugged in with the router.**`) and
`card-tools/README.md:276-278` quoted as the three folder names. Deletion ranges were also
checked at both ends (README 72-86, 145-148, 226-235, 252-287, 300-305; card-tools 67-95, 150-156,
164-186, 188-198, 200-213, 215-219, 221-224, 226-241, 344-373; TPN 64-83, 85-96, 98-103,
105-110): each starts and ends on the right line and leaves the next heading intact.

**Quote-check error rate: 0 of 133 (0 %).**

A second sample of citations outside §4 (seed 1616, 32 of the 70 `path:line` citations in §5-§15:
§5.3 touchpoints, §8.1 todo-plan lines, `admin.js:2643`, `lv_conf.h:366-368`, `ino:3167`, `:5395`,
R spec `:105`, `:262`, `:414`, `todo-plan.md:54`, `:529`, `:541` …): **0 wrong.** The only wrong line
references are in the §11 exception list (W1 below).

### 2. Misses (blind pass, task 2)

Blind search: the twelve documents in the task, with the wide term list (map, tile, openstreetmap,
osm, leaflet, pmtiles, archive, zim, wiki, kiwix, encyclop, chat, watch together, party, game,
emulat, rom, doom, multiplayer, whiteboard, book, e-book, epub, pdf, comic, audiobook, read aloud,
opds, files section, document, docview, translat, language pack, cookbook, recipe, workshop, 3d,
stl, offline, chess, tenuki, xz, zstd, jszip, pako, reader; then Files, Nearby, directions,
Gutenberg, camping, More card, hidden, every section, Whiteboard, nomadflash, .wad, EmulatorJS,
NES, ROMs, section). 269 + 22 hits (`blind-hits.txt`, `blind2.txt`). `diff.py` drops every hit
within two lines of a range the guide edits or cites: 36 + 22 left (`uncited.txt`), and every one
of them is noise ("offline backup" key, `git archive HEAD`, "ROM download mode", `ESP-ROM:`, the
Cast JSON "reader", "3D model of both boards", LICENSING "section 7"). **On removed-section wording
in these twelve files, coverage is complete.** The misses are elsewhere:

- **MAJOR. `docs/building-and-verifying.md:101-104` documents a command that will stop working.**
  It shows `ui-manifest.py build … --version 1.0.1 --min-firmware 1.0.0 … --removed tools/ui-removed.txt`.
  Guide 14 grows `ui-removed.txt` to about 886 lines and adds a tool-side guard that refuses more
  than 512 removes when `--min-firmware` is below 2.0.0 (`14-release-update-ci-tests.md:347`,
  `:497-499`). So the documented example exits with an error. Guide 16 edits only `:96` of this
  file (§4.4). Fix: change the example to `--version 2.0.0 --min-firmware 2.0.0` (or whatever
  release number is chosen), and add one sentence: a list with more than 512 removes needs
  firmware 2.0.0 or later.
- **MAJOR. `docs/INSTALL.md` §10.2 "By hand" (`:800-814`) still leaves the removed pages on the card.**
  The guide deletes only the `EmulatorJS/` bullet (§4.2 edit 14). The procedure copies new files
  over old ones and never says to delete anything. A card updated this way keeps `books.html`,
  `games.html`, `maps.html`, `chat.html`, `EmulatorJS/`, `assets/maps/` and the rest. And
  hand-copying is the **only** route for a unit used on the hotspot alone: the admin's interface
  update needs WiFi Mode (`admin.js:1936-1937`: `check.disabled = !online` unless
  `env.mode === 'station'`). sceptic E records that old pages keep working on new firmware (its
  BLOCKER 1). Fix: add a "Delete these from the card" step that lists the removed root pages,
  `EmulatorJS/`, `assets/maps/` and `assets/leaflet/`, or points at `tools/ui-removed.txt`. Also
  drop `*.jpg` from `:807`: no root `.jpg` is left once guide 10 deletes `placeholder.jpg`
  (`10-web-shell.md:79`, `:611`).
- **MAJOR. todo.md §11 (§8.3) misses four of the loose ends the other guides and reviews found.**
  1. **Hotspot-only units can't take the interface update over the air** (`admin.js:1936-1937`;
     sceptic E finding 6).
  2. **The "Connected Users" count and the Usage page's "phones" read 0 on the router.** Both
     count hotspot stations only: `updateClientCount()` uses `esp_wifi_ap_get_sta_list`
     (`JcorpNomadProject.ino:3071-3077`), and `getConnectedUserCount()` uses
     `WiFi.softAPgetStationNum()` (`:5780-5784`). The same count feeds `NomadUsage.h:92`, `:109`,
     `:168` and `NomadSupport.h:341`. Guide 09 §12 item 6 and the firmware-engineer brief (`:122`)
     raise it. Once the router is the normal setup, the main screen shows 0 all the time.
  3. **Visitor content left on old cards:** `/.chat/log.jsonl`, `/.whiteboard/wb_*.json` and a
     leftover `/Files` stay readable by anyone (`/listfiles`, `/media?file=`), and a signed update
     can't remove them because they aren't interface paths (sceptic B, "Check 4"; guide 06 §12
     risk 4). The guide's release-notes item covers people's own `/Books` and `/Games` but not
     these.
  4. **Screenshots:** it lists the card-tools retakes but not the README photos and screenshots,
     which must show the four-card home screen and the router. That change is in §8.2
     (`todo.md:118-120`) but missing from the §4.5 edit list (see MINOR M3).
- **MAJOR. Watch Together, if kept, ships third-party-derived code with no notice.**
  `firmware/JcorpNomadProject/NomadParty.h:2` reads "Ported from Gallion's party.js (Voyager)".
  `THIRD-PARTY-NOTICES.md` has no row for Voyager, and the guide's **[W-keep]** variants never
  mention it. Under [W-remove] the file goes and the gap closes. Under [W-keep] the owner must find
  Voyager's licence and add a row. (The four `Games/*.html` "ported from Voyager" files go with
  Games.) Voyager's licence is **UNVERIFIED**, not fetched.
- **MAJOR. The commercial-use warning is deleted while old cards still carry the cores.**
  LICENSING edit 1 (`:20-22`), TPN edit 9 (`:64-83`), README edit 35 (`:325`) and todo edit 13 all
  drop the "take snes9x and genesis_plus_gx off cards you sell" warning. A 1.0.x card that is
  updated by hand (above) or never updated still holds `EmulatorJS/data/cores/snes9x-*` and
  `genesis_plus_gx-*`. Fix: keep one sentence in the new "Earlier versions" paragraph: "a card set
  up from 1.0.x may still hold `EmulatorJS/`; delete that folder before selling a unit with such a
  card".
- **MINOR M1.** `docs/security-fixes/6.6-signed-interface-updates.md:82` and `:189` state the
  512-remove limit. Guide 14 raises it to 2048 (`14-…:13`, `:481`), but the drafted 6.6 note
  (§6) still says "(512 removes)". It should name the new limit.
- **MINOR M2.** Section 9.1 says it "restates `todo-plan.md:565-588`" but drops facts that source
  lists:
  - the ESP32-S3 joins only the router's **2.4 GHz** band ("same name on both bands, or join
    Travel to the 2.4 GHz one"), as `docs/play-on-tv.md:23-24` also shows;
  - WPA2 or WPA2/WPA3;
  - fixed addresses (a DHCP reservation for Travel);
  - "Android won't open `.local`: use the QR code or `traveller.lan`". The firmware sets the DHCP
    host name `traveller` (`ino:5585`), and Travel answers to `traveller.lan` (README `:47`).
    Quick Start step 9, section 9.1 step 4 and new troubleshooting row 19 all offer only
    `traveller.local`;
  - the captive-portal fallbacks (login mode, MAC clone).
- **MINOR M3.** `todo.md:118-120` (photos and screenshots): §8.2 says to change it, but no edit in
  §4.5 does it. An implementer who follows §4.5 top to bottom skips it.
- **MINOR M4.** The new README, INSTALL and 9.1 text says "use the main network, not the guest
  one". The WiFi Mode popup the admin reads at the same moment still says "A guest network is still
  the better choice" (`admin.html:994`). The guide keeps the todo item (`todo.md:238-239`, edit 17).
  It should say this contradicts the 2.0.0 docs and belongs in the same release, and should name an
  owner (no guide edits `admin.html:994`).
- **MINOR M5.** LVGL's bundled QR encoder is unnamed. `LV_USE_QRCODE 1` (`lv_conf.h:656`), used at
  `NomadMain.cpp:74`, compiles LVGL's copy of Project Nayuki's qrcodegen (MIT) into the firmware.
  The LVGL row (`TPN:20`) doesn't mention it. This gap predates the cleanup.
- **MINOR M6.** The licence-file census (§5.1 note 3, "22 files") misses
  `SD_Card_Template/assets/maps/fonts/OFL.txt`, because the grep `licen|copying|notice` doesn't
  match "OFL". It goes with Maps, so nothing breaks.

Correctly left alone (checked):
- `todo.md:165-168` is a ticked item that names Translate and map regions: a done record.
- `README.md:5` "Jcorp Nomad is built for camping" is the fork statement.
- `README.md:98` and `docs/INSTALL.md:795`, "Check for updates … WiFi Mode", are still true.
- `docs/INSTALL.md:82` and `README.md:123`, "3D model of both boards", are Waveshare's.
- `tools/release/site/index.html:25` "offline" refers to signing.
- `todo.md:197` "the emulator CDN" sits inside an item the guide annotates (edit 11).
- `tools/handbrake/README.md` has no hits.
- `brand/README.md:11` (connected-users count on the main screen) is still drawn.
- `docs/security-fixes/README.md:281`, `:312` (R-Q3, nine cards and a More card) are covered by the
  pack note.

### 3. The licence notices, rebuilt (task 3)

How it was rebuilt: every component in `THIRD-PARTY-NOTICES.md` and `LICENSING.md`, its files at
the baseline, and whether it still ships once guides 01-08 and 10 are applied. Sources: sceptic C's
asset graph (`sceptic-C-books-shell-screen-docs.md` §0, reach set from the 13 kept pages);
`#include` scan of `firmware/JcorpNomadProject/` for `src/xz`, `src/zstd`; guide 02
(`02-archive-zim.md:80-81`, both folders DELETE); guide 13; `unzip -l Travel-Card-Tools.zip`.

| TPN / LICENSING | Files | Kept user after cleanup | Ships after? | Guide 16 | Agree? |
|---|---|---|---|---|---|
| Arduino core, ESP-IDF, Espressif binaries (`TPN:13-14`, `LIC:86-97`) | toolchain | firmware | yes | stays | yes |
| ESP Async WebServer + SHA-1 backport (`:15-16`) | `src/AsyncWebServer/` (LGPL-3.0 `LICENSE` beside it) | every route | yes | stays | yes |
| Async TCP, ArduinoJson, SdFat, LVGL (`:17-20`) | libraries, `sketch.yaml:14-17` | firmware | yes | stays | yes |
| Montserrat/FA (`:21`) | `lv_conf.h:366-368` | screen | yes | stays | yes |
| Roboto Bold, boot (`:22`) | `ui_font_Font1.c`, `ui_font_Font2.c`; `docs/assets/Roboto-*.ttf`, `ui_font_Font*.c/.bin/.fcfg` (unnamed) | `ui_Screen1` | yes | stays, add `docs/assets` | yes |
| Roboto, status (`:23`) | `nomad_status_fonts.c` (header says OFL-1.1) | status pages | yes | stays | yes |
| Material Symbols, MDI (`:24-25`) | `nomad_status_icons.c` | status pages | yes (fewer icons) | stays | yes |
| XZ Embedded (`:26`) | `src/xz/` (12) | only `NomadZimServe.h:28` | **no** | goes | yes |
| Zstandard (`:27`) | `src/zstd/` (6) | only `NomadZimCore.h:31`, zimtest | **no** | goes | yes |
| jQuery (`:38`) | `assets/jquery.min.js` | none (whole-repo grep) | **no** (guide 10 deletes, `10-web-shell.md:78`) | "goes if the file goes; no guide owns it" | row yes; ownership wrong (C1) |
| epub.js, JSZip, PDF.js (`:39-41`) | `epub.min.js`, `jszip.min.js`, `pdf.min.js`, `pdf.worker.min.js` | none kept | **no** | goes | yes |
| Plyr 3.7.8 + rangetouch, loadjs (`:42`, `:62`) | `plyr.min.js`, `plyr.css`, `plyr.svg` | `movies.html:10,18`, `shows.html:9,17`, `gallery.html:11,13`, `nomad-utils.js:748` | **yes** | stays | yes |
| Leaflet … Noto glyphs (`:43-49`) | `assets/leaflet/`, `assets/maps/` | none kept | **no** | goes | yes |
| pako, xzwasm, unzipit, uncompress.js, libunrar-js (`:50`, `:52-55`) | `assets/*` | none kept | **no** | goes | yes |
| fzstd (`:51`) | `assets/fzstd.min.js` **and** `Travel-Card-Tools.zip:zim/fzstd.min.js` (copied by `cardzip.py:58`) | card-tools ZIM indexer until guide 15 | **no**, once guides 02 **and** 15 land | goes | yes, but the order check misses the zip copy (W3) |
| chess.js, tenuki (`:56-57`) | `assets/*` | `Games/` only | **no** | goes | yes |
| nomad-qr.js, nomad-icons.js (`:58-59`) | kept | `admin.js:2643`; every page | **yes** | stays | yes |
| core-js, localForage (`:61`) | inside `epub.min.js` | – | **no** | goes | yes |
| EmulatorJS + 6 cores, libunrar in `data/compression` (`:64-83`) | `EmulatorJS/` | `games.html` only | **no** | goes | yes (but see E3: `extract7z.js` was never named) |
| Wikipedia ZIM, `Maps/dc`, Moby Dick, Iliad, Freedoom, Toolkit.png, Watch Together.png (`:89-96`) | sample folders | removed sections | **no** | goes | yes. Resolving the guide's UNVERIFIED: `Watch Together.png` is only a Games-page cover (`games.html:209`, cover lookup by name). No `git grep` hit in `watch.html` or the firmware, so it goes under [W-keep] too |
| Musopen Aria (`:93`) | `Music/` 24 files (17 identical "Demo" songs, sha `f941afb5…`, ID3 "Goldberg Variations … Aria", Shelley Katz, Musopen Kickstarter Project, 2012; 7 format files) | Music | **yes** | stays, reworded | yes (licence status not re-verified online; neither did the author) |
| OpenStreetMap/ODbL (`:105-110`) | none in repo | card-tools map builders | **no** | goes | yes |
| esp-web-tools (`:112-117`) | site build (`assemble_site.py:484-494` keeps its `LICENSE`) | flash page | yes | stays | yes |
| Case models CC BY-SA (`LIC:9`) | `case/*.stl` | – | yes | stays | yes |

**No BLOCKER:** no row the guide deletes covers a file that still ships, and no row it keeps is for
something gone (jQuery's row goes with the file).

The guide's two gap claims:
- **Plyr's licence text has never been on the card: confirmed.**
  `git log --all --name-only -- 'SD_Card_Template/*plyr*' 'SD_Card_Template/*LICENSE*' 'SD_Card_Template/*licen*'`
  shows only the three Plyr files and the map and EmulatorJS licence files. `plyr.min.js` begins
  with the UMD wrapper and `plyr.css` with `@charset`; neither has a banner, and that holds in every
  committed version (one, `22f1cac`). The fix is too narrow (MINOR E6).
- **`docs/assets/Roboto-*.ttf` has no notice: confirmed, and the UNVERIFIED licence can be
  resolved.** The fonts' `name` table (parsed in Python, records 0, 5, 13, 14) says "Font data
  copyright Google 2011" and "Version 1.00000; 2011", with no licence record. That is the 2011
  Apache-2.0 Roboto, the same licence as the `:22` row. They aren't on the card or in the firmware
  (the `ui_font_*.c` files are), so this is repository distribution only.

Other components shipped without a notice: Voyager (NomadParty.h, [W-keep] only, MAJOR above) and
LVGL's qrcodegen (MINOR M5). `nomad-icons.js` and `nomad-qr.js` are named, but neither file carries
a notice (E5).

#### GPL points

- The "Earlier versions" paragraph pointing at the `v1.0.1` notices, without rewriting history, is
  sound in shape: history is not rewritten, the tags stay, and each old commit keeps its own TPN.
  It agrees with `todo-plan.md:326`.
- **But two of its supporting claims are wrong (MAJOR E3, below).** The paragraph and §5.2 conclude
  the old copies "stay compliant without changes". That is not so for the **GPL-2.0 emulator cores**
  `fceumm`, `gambatte` and `prboom`, which ship as compiled `*.data` wasm builds
  (`EmulatorJS/data/cores/*-wasm.data`; build date 2025-06-14 in `cores/reports/*.json`). The v1.0.0
  and v1.0.1 interface releases and the public history keep distributing those binaries after
  2.0.0. GPL-2.0 §3 asks for the corresponding source, or an offer, with them, and nothing in those
  copies gives either: the `LICENSE-<core>` files are the licence text, not the source. Something is
  needed for these: one line naming where each core's source is (EmulatorJS 4.2.3's core builds and
  their libretro sources), in the new "Earlier versions" paragraph and in the v1.0.x release notes
  if GitHub's immutable releases (`todo.md:41-42`) still allow editing notes (**UNVERIFIED**).
- The removed LGPL item is `EmulatorJS/data/compression/extract7z.js` (7-Zip, LGPL-2.1 with the
  unRAR restriction). No TPN row ever named it: only libunrar (`TPN:83`).
- `src/xz` (0BSD) and `src/zstd` (BSD-3) are not copyleft. Their notices at the tag are enough for
  the old firmware binaries.

### 4. Errors

- **MAJOR E1. Two INSTALL edits describe behaviour the code doesn't have.**
  - §4.2 edit 11 ("Movies, Shows, Music and Gallery show once they have something in them") and
    edit 17 (troubleshooting: "It's hidden, or its folder is empty … then check the folder") say
    the four sections hide while their folder is empty.
  - They don't. The only content-gated home tiles are `TILE_KEYS = ['archive', 'games', 'maps',
    'translate', 'cookbook', 'workshop']` (`menu.html:1413`). `/api/menu` reports only those
    (`JcorpNomadProject.ino:4300-4316`). Guide 10 deletes `TILE_KEYS` and `probeMenu`
    (`10-web-shell.md:257`, `:260`). Movies, Shows, Music and Gallery show unless the admin hides
    them.
  - The author took "`/api/menu` reports which sections have content" from the brief, which says
    not to trust it.
  - Fix: step 6 becomes "Movies, Shows, Music and Gallery all show; hide any you don't use";
    the troubleshooting row becomes "It's hidden. Admin panel → Pages."
- **MAJOR E2. "Nothing that stays is missing from the notices" (§5.1 note 5) checks names, not
  texts.** The kept firmware binary carries MIT (ArduinoJson, SdFat, LVGL), Apache-2.0 (ESP-IDF,
  Roboto 2011, Material icons), OFL-1.1 (Montserrat, Roboto status fonts) and LGPL-2.1 (the Arduino
  core) code. The repository holds full texts only for GPL-3.0 (`LICENSE`) and LGPL-3.0
  (`src/AsyncWebServer/LICENSE`). TPN names the licences without the copyright lines or the texts
  that MIT, BSD, Apache-2.0 §4(a) and OFL ask to accompany copies. No release asset carries TPN:
  `publish.sh`, `ui-assets.sh` and `firmware.yml` never mention it. This predates the cleanup, but it
  is in this guide's area and the guide declares it complete. Fix: say so, and add a todo item
  (a `LICENSES/` folder or the texts appended to TPN, attached to each release).
- **MAJOR E3. §5.2 and the "Earlier versions" text overstate how compliant the old copies are.**
  1. The GPL-2.0 core binaries have no source pointer (above).
  2. "Their licence texts are beside them in those commits" is true only for the map libraries
     (`LICENSE-*`, `OFL.txt`), EmulatorJS, `src/xz`, `src/zstd`, protomaps-leaflet and Freedoom.
     For the rest, the minified file carries at most a banner (jQuery, JSZip, PDF.js, pako, xzwasm,
     unzipit, uncompress.js, chess.js, tenuki, Leaflet). `epub.min.js`, `fzstd.min.js` and
     `libunrar.js` carry nothing (checked: first 400 bytes of each).
  3. "Each of those old copies carries its own `THIRD-PARTY-NOTICES.md`" is false for field cards
     and the interface zips: TPN is not an interface file.

  Fix: reword to "their notices are in THIRD-PARTY-NOTICES.md at the `v1.0.1` tag, with licence
  files or banners beside some of them", name 7-Zip, and add the core-source line.
- **MINOR E4. INSTALL edit 7 and risk 7: "the 160 MB was already wrong (150 measured)".** It wasn't.
  `du -sb --apparent-size SD_Card_Template` is 157.2 MB in decimal, and `du -sh` printed 150 MiB.
  The guide's "expect roughly 15-20 MB" is right: Movies, Shows, Music, Gallery and the current zip
  come to 16.1 MB, plus about 1.1 MB of kept pages, minus the zip's shrink.
- **MINOR E5. "`nomad-qr.js` and `nomad-icons.js` … carry their notices in their headers
  (`nomad-qr.js:1-4` checked)" is wrong.** `assets/nomad-qr.js:1-4` describes the encoder and
  mentions Nayuki, but has no copyright or licence line. `nomad-icons.js:1-5` (the guide's
  UNVERIFIED) has none either, and doesn't mention Feather.
- **MINOR E6. The Plyr fix is too narrow.** `LICENSE-plyr.txt` alone leaves out rangetouch and
  loadjs (bundled in `plyr.min.js`, `TPN:62`) and the two Jcorp files above. Better: one notices
  file at the card root (an interface file, so it reaches field cards), covering Plyr, rangetouch,
  loadjs, nomad-icons (Feather), nomad-qr and a pointer to Travel's GPL source.
- **MINOR E7. The 6.1 dated note** says "Chat, Watch Together ("party") and multiplayer, named
  here". 6.1 names chat and party at `:85` and chat at `:307`; it never names multiplayer (its
  `:41` "party" is a social party).
- **MINOR E8. README edit 28** removes a duplicate the cleanup didn't cause, and keeps the weaker
  copy. `:145-147` names the release files, esptool and both key ids; `:149-151` ends "signed with
  ..." and leaves the ids to the table. If it is done at all, merge the two, keeping `:147`'s ids.
- **MINOR E9. README edit 32**'s clip list (".mp4, .webm and .mov") is incomplete:
  `gallery.html:271` plays `.mp4 .m4v .webm .ogg .mov .mkv`, and the card-tools table (`:275`) says
  `.mov .mp4 .ogg .webm`. It also differs from guide 06's wording for the same line (C3).
- **MINOR E10. TPN edit 11's new text** still says "Travel's own posters (`placeholder.jpg` and its
  copies)". Guide 10 deletes the root `placeholder.jpg` (`10-web-shell.md:79`) and gives the
  wording (`:616`). LICENSING edit 2 and brand edit 2 must take their "if deleted" branch, not
  stay conditional.
- **MINOR E11.** The new TPN heading "Earlier versions" sits next to LICENSING.md's "Older versions"
  (`:106-109`, the pre-fork CC BY-NC-SA releases), which means something else. Call it "Components in
  earlier releases".

### 5. Unsafe edits

None would break the build, a suite or a page. The card-tools README edits break `check-zip.sh`
unless the zip is rebuilt, and the guide says so (§4.9, §13 step 5). play-on-tv edit 1 keeps the
14-character width (`GL.iNet router` → `GL.iNet Beryl `). The new anchor `#91-join-your-travel-router`
matches the INSTALL heading style (`#71-put-the-board-in-download-mode`).

### 6. New product text (task 4)

Checked against the code:
- "Up to eight … each on its own stream": `MEDIA_SLOTS = 8` (`ino:586`); `MAX_CLIENTS 8` (`:884`)
  only limits hotspot stations.
- 90 s and 20 s: `NomadSetup.h:100-105`.
- "Reconnect on every boot": `admin.html:976`.
- "pick the router's network": the Scan button, `admin.html:966`.
- "admin panel → Network → WiFi Mode": `admin.html:1022`, `:1228`.
- QR shows the address in WiFi Mode, on by default: `screenQr = true` (`ino:995`); `mainApplyQr`
  builds `http://<ip>/` (`:2981-2982`).
- "comes back on its own whenever the router isn't there": true at boot, and after **3 minutes**
  without the router at runtime (`ino:9108-9118`). After that Travel stays on its hotspot for the
  rest of that power cycle, so new row 20's "unplug Travel and plug it back in" is the right advice.
- Play on TV off on the hotspot: README `:44` and `admin.html:1182`.

Not true, or not yet true:
- E1 (empty sections hide).
- M2 (`.local` on Android, 2.4 GHz).
- README edit 3's "keeps the files … but no longer shows them" depends on the firmware closing old
  pages (sceptic E BLOCKER 1) and on [F-keep] (the admin file browser lists every folder). Keep it
  conditional, as the guide does, and add the hand-update case.

Variants: [H], [W], [F] and [U] are written for every README line that depends on them, and
for 6.1, 6.2 and 6.5. They are **not** written for:
- the INSTALL hardware row (`:76` insert), which calls the router required, where [H-A] makes it
  "recommended";
- INSTALL edits 5, 11 and 12 under [U-none] (they still say "visitor uploads start off" / "turn
  them on there");
- section 9.1's opening sentence under [H-A] ("Travel is made to sit on a travel router's network").

All MINOR, folded into M2/fix list item 9.

**Router-specific claims the owner must check (the author could not, and neither can this
review):**
1. The model tested: GL.iNet Beryl AX (GL-MT3000) or Beryl 7 (GL-MT3600BE) (`todo-plan.md:541`).
   It is named in README §4.1a, §4.1b, INSTALL hardware row, 9.1, `play-on-tv.md:23`, todo edit 12.
2. The router's USB-A port powers Travel, stays powered while the router runs, and the board
   doesn't upset the router's USB host.
3. "Repeater" is the GL.iNet menu name for joining hotel WiFi.
4. The router "gets past the hotel sign-in page" when a phone on it opens any page. Login mode,
   MAC clone and "Camouflage" are the fallbacks (`todo-plan.md:583`).
5. AP isolation is a per-network setting, off by default on the main network, and its menu
   location (`todo-plan.md:568`: "NETWORK → Subnet").
6. The guest network isolates clients, so Travel and the Chromecast must not be on it.
7. The router serves 2.4 GHz with the same SSID as 5 GHz, or a separate 2.4 GHz SSID that Travel
   must join; WPA2 or WPA2/WPA3 works for the ESP32-S3.
8. The Chromecast on 5 GHz and Travel on 2.4 GHz are on one bridged LAN (`play-on-tv.md:23-26`), so
   Cast discovery and mDNS cross bands.
9. The router's boot time with WiFi up is under Travel's 90 s wait ("can share a power switch").
10. `traveller.local` resolves for iPhone and Android on the router, and `traveller.lan` resolves
    through the router's DNS (OpenWrt's default `.lan` domain plus Travel's DHCP host name).
11. "Set up once, follows you to every hotel": the Chromecast keeps the router's SSID, and the router
    keeps its own SSID whatever the upstream.
12. "Use the router's main network … AP isolation off" contradicts the Travel popup
    (`admin.html:994`) until it is reworded (M4).

### 7. Historical records (task 5)

Confirmed: `R-ui-redesign-spec.md:262` ("Do not remove features …", in §6 "Existing application
sections", `:258`) and `:414` ("All existing sections and functionality remain accessible", §11
acceptance criteria). §6 also has per-section subsections that restate the removed sections:
`:277` Books and PDF viewer, `:301` Files, `:307` "Maps, games, recipes, chat, and workshop".

The drafted note overrides `:262` and `:414` by name and says four sections. A reader who starts at
the top will stop. Two things would make it hold for an agent that greps or jumps straight to §6 or
§11:

- **MINOR.** Put inline markers at `:262`, `:277`, `:301`, `:307` and `:414`, such as
  "*(superseded 20xx-xx-xx: see the note at the top)*". The spec already uses inline
  "*(amended)*" markers (`:26`, `:105`, `:148`), so this follows its own convention and isn't a
  rewrite.
- **MINOR.** Add a decision-log row to `docs/security-fixes/README.md`. The pack's rules make the
  decision log what overrides an individual doc ("The cross-workstream decisions override an
  individual doc", `:97`; rule 5 "Record any override in the decision log", `:104`), and the
  current R-Q3 row (`:281`) still records nine cards.

`todo-plan.md:54` confirms the dated-note convention. The other notes are accurate apart from E7
and M1.

### 8. todo.md (task 6)

Moot items, each confirmed:
- `:144-158`: map packs; the map tools go with guides 01 and 15.
- `:169`: same.
- `:211-218`: the EmulatorJS cores leave the template, though old cards keep them (MAJOR above).
- `:245-248`: the hidden-by-default list in `.system-ui.json` is exactly the seven removed pages.
- `:126-132`: the reworded text's claims match the hashes. `ea9213bc…` ×4 (two in Movies, two in
  Shows) and `1d81c66d…` ×6 (the Phantom clip and five in Shows), recomputed.

New items against the known loose ends:

| Loose end | In the guide? |
|---|---|
| leftover folders on old cards | **partly**: own files yes; `/.chat`, `/.whiteboard` and a readable `/Files`, no |
| hotspot-only units can't take the interface update | **no** |
| Connected Users / Usage reads 0 on the router | **no** |
| screenshots to retake | card tools yes (but C2); README photos only in §8.2, not §4.5 |

### 9. Weak proofs (task 7)

All were run against today's tree (`proof1-today.txt`).

- **MINOR W1. The forbidden-word grep (§11) gives false hits, and its exception list is wrong.**
  - Today it prints 104, 79 and 5 lines, so it has something to prove.
  - After the edits these lines survive, and none is in the exception list:
    - `\bparty\b` matches "THIRD-PARTY": `LICENSING.md:12` and `THIRD-PARTY-NOTICES.md:1`
      ("Third-party notices"), plus any new "third-party" wording;
    - `\bstl\b` matches `LICENSING.md:9` ("Case models (`*.stl`)");
    - `archive` matches `README.md:170` and `docs/building-and-verifying.md:17`.
  - The list names `README.md:5` and `building-and-verifying.md:44`, which don't match.
  - As written, the CI check proposed in §8.3 would fail on day one.
  - The pattern also misses pdf, cbz, wad, Gutenberg, TED, Nearby, NES/SNES/Game Boy, `nomadflash`,
    "language packs", "slides and sheets", and the new Voyager row if added.
  - `todo.md`, which the guide edits 21 times, isn't scanned at all.
- **MINOR W2. The §12 step 2 "every notice names an existing file" loop**
  - word-splits on spaces: today it prints `Books/All`, `Top`, `Comics`, `6.cbz` as missing;
  - skips every row without one of its extensions, so stale `leaflet/`, `maps/*`, `maps/sprites/`,
    `maps/fonts/`, `Maps/dc/`, `EmulatorJS/`, `src/xz/` and `src/zstd/` rows would pass;
  - only checks one direction, never "a shipped component with no row".
- **MINOR W3. The §12 step 3 order check** (`ls` of EmulatorJS, maps, leaflet, xz, zstd) omits
  `assets/fzstd.min.js`, the zip's `zim/fzstd.min.js` and the reader libraries. The fzstd row could
  go while the copy in `Travel-Card-Tools.zip` still ships, if guide 02 lands before guide 15.
- The dated-note loop works (all ten print "no dated note" today). The positive checks (Beryl,
  Plyr, Musopen) are fine.

### 10. Contradictions with other guides

- **C1 MINOR.** `jquery.min.js`: guide 16 says "no guide owns it" (§5.1 note 1, risk 4, §8.3).
  Guide 10 deletes it (`10-web-shell.md:78`, `:107`, `:129`). The root `placeholder.jpg` is also
  DELETE in guide 10 (`:79`), where 16 stays conditional (E10).
- **C2 MINOR.** Card-tools screenshots `02`, `10`, `20`, `40`, `61`: guide 15 deletes them
  (`15-card-tools.md:61`, `:375` "delete the 162 image"). Guide 16 says "retake or delete" and adds
  a todo item to retake them (§8.3), and its order of work deletes only ten (§13 step 6).
- **C3 MINOR.** `README.md:299`: guide 06 (`06-files-and-uploads.md:683`) deletes the `.bmp`
  parenthesis; 16 adds a clip list (E9).
- **C4 MINOR.** Guides 03, 05, 06, 07, 08, 10 and 15 each word the same README and INSTALL lines
  (`README.md:46`, `:49`, `:68`, `:184`, `:190`, `:311`). For example guide 10 (`:607`) rewrites
  QS step 9 as "Choose what visitors see under Pages"; guide 16 drops the step. Guide 04 (`:654`)
  also rewords `building-and-verifying.md:96`. Guide 16 should declare itself the owner of the
  words, and the section guides should defer (sceptic E, C17).

### What the author must fix

1. **INSTALL edits 11 and 17 (E1):** the four sections never hide when empty
   (`menu.html:1413`). Reword both.
2. **INSTALL §10.2 (`:800-814`):** add the "delete these from the card" step for hand updates (or
   point at `tools/ui-removed.txt`), say a hotspot-only unit can only update this way
   (`admin.js:1936-1937`), and drop `*.jpg`.
3. **`docs/building-and-verifying.md:101-104`:** update the `ui-manifest.py build` example so it
   doesn't trip guide 14's more-than-512-removes guard (`--min-firmware` 2.0.0), and say why.
4. **Licence history (E3):** reword §5.2 and the "Earlier versions" paragraph. Add where the GPL-2.0
   core sources are (fceumm, gambatte, prboom wasm builds); name `extract7z.js` (7-Zip, LGPL-2.1);
   stop claiming licence texts sit beside every component; keep a one-line warning about the
   non-commercial cores on 1.0.x cards; rename the heading (E11).
5. **Licence completeness (E2):** withdraw "nothing that stays is missing" and add a todo item for
   the missing licence texts and a notices file with each release. Widen the Plyr fix to a card-root
   notices file covering rangetouch, loadjs, nomad-icons and nomad-qr (E5, E6).
6. **[W-keep]:** add the Voyager row question for `NomadParty.h:2`.
7. **todo.md §11:** add hotspot-only interface updates; Connected Users / Usage reading 0 on the
   router (`ino:3071-3077`, `:5780-5784`); `/.chat`, `/.whiteboard` and leftover `/Files` readable
   and not removable by update; the README photos item (`todo.md:118-120`) as a §4.5 edit; and the
   missing licence texts (item 5).
8. **Ownership:** take guide 10's definite deletions of `jquery.min.js` and `placeholder.jpg` (fix
   TPN edit 11, LICENSING edit 2, brand edit 2). Settle screenshots with guide 15. Declare guide 16
   the owner of README and INSTALL wording (C1-C4).
9. **Section 9.1 and the router text:** add 2.4 GHz, WPA2, `traveller.lan` for Android, a DHCP
   reservation and the captive-portal fallbacks (M2). Write the [H-A] and [U-none] variants for
   INSTALL. Put the twelve router claims in section 6 above to the owner as one checklist.
10. **Proofs:** fix the §11 pattern and exceptions (`party` vs THIRD-PARTY, `stl`, the two
    `archive` lines; drop `README.md:5`, `building:44`), add `todo.md` and the missing terms, quote
    the §12 step 2 loop properly and include directory rows, add fzstd and the zip to step 3.
11. **Smaller corrections:** E4 (160 MB was right), E7 (6.1 never names multiplayer), E8 (merge,
    don't drop, the richer migration copy), E9 (Gallery extensions), M1 (6.6 note names the new
    limit), M5 (qrcodegen), M6 (`OFL.txt`).
12. **R spec:** add inline "*(superseded)*" markers at `:262`, `:277`, `:301`, `:307`, `:414` and a
    decision-log row in `docs/security-fixes/README.md`.

---

## Summary table

| Guide | Verdict | BLOCKER | MAJOR | MINOR |
|---|---|---|---|---|
| 16-docs-and-licensing.md | PASS WITH GAPS | 0 | 8 | 24 |

MAJOR (8): E1, E2, E3, and the misses for `building-and-verifying.md:101-104`, INSTALL §10.2,
todo §11 loose ends, Voyager under [W-keep], and the commercial-use warning.

MINOR (24): M1-M6, E4-E11, W1-W3, C1-C4, the two R-spec suggestions, and the [H-A]/[U-none]
INSTALL variants.

Quote-check error rate: 0 of 133 edits; second citation sample 0 of 32 (seed 1616).

Five to fix first:
1. INSTALL edits 11 and 17: empty sections don't hide (E1).
2. INSTALL §10.2: the hand-update path keeps removed pages, and hotspot-only units have no other
   path.
3. GPL-2.0 core binaries in v1.0.x and history: give their source, and stop calling the old copies
   compliant (E3).
4. `building-and-verifying.md:101-104`: the documented build command trips guide 14's guard.
5. todo.md §11: add the four missing loose ends (interface update on hotspot-only units, Connected
   Users reading 0, visitor content left readable on old cards, README screenshots).
