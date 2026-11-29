# 09 The device's own screen: change guide

Baseline commit `ecaa43cd209c3cfedd163482529b4a0f952d3acd`, researched 2026-11-29. Every line number
is from that commit.

Summary:

1. **What changes.** The screen's card-scan ring and its legend know 13 "kinds" (`SK_*`). They go
   down to five: Movies, Shows, Music, Gallery and Other. Folders of removed sections (`/Books`,
   `/Maps`, `/Archive`, `/Games`, ...) are then counted as **Other**, which the code already does for
   any folder it doesn't know, so the ring still adds up to the card's used space.
2. **How big.** 3 hand-written files edited (`NomadStatus.h`, `NomadStatus.cpp`,
   `tools/screen/preview/preview.cpp`), 8 SVGs deleted, 1 generated file regenerated
   (`nomad_status_icons.c`, 216 lines out, pure deletion). No route, task, NVS key, setting or
   card file changes. Fonts do not change. `JcorpNomadProject.ino` needs no edit.
3. **Gains, measured in a private copy.** 4,608 bytes of icon pixels plus 8 descriptors out of
   flash. `sizeof(StatusMsg)` goes from 256 to 192 bytes (64 bytes less in each of the four queue
   slots and every copy). 24 fewer LVGL objects at start-up: `statusInit()` takes 7,424 bytes less
   of LVGL's 48 KB pool on a 64-bit PC build. The device saves less, because its pointers are
   32-bit (not measured on hardware).
4. **Proven.** I built the PC preview before and after the change. The 18 pages that don't show the
   ring come out pixel-identical. The ring pages draw correctly with five kinds and with an old
   card's Books/Maps/Archive folded into Other. Re-running `icongen.py` on the baseline gives a
   byte-identical file, so the generator is deterministic. The changed tree builds for `s3-usba`:
   "Sketch uses" drops by 5,008 bytes and global variables by 272 bytes (§8.3).
5. **Single biggest risk.** The kinds are **positional** arrays (`kKinds`, `s_kindColor`) indexed
   by the enum value. If the enum loses its middle values and an array is not reordered to match,
   the code still compiles, but the legend shows the wrong names and colours. (A missing array
   entry would give a NULL name pointer and a crash.) The `static_assert` and the preview scenes
   in this guide catch this. Second risk: the indexing page's detail line names the folder being
   indexed. It keeps saying "Books", "Files", "Games" until the indexer's bucket lists change.
   Those lists belong to other guides (§5).

## 1. What this feature is

The board has a 1.47 inch, 172 x 320 ST7789 panel (`NomadScreen.h:1-16`, `NomadScreen.cpp`),
driven by LVGL 8.3.10 (`tools/build/toolchain.lock:3`, `sketch.yaml:16`). The screen has three
layers:

- **The main screen** (SquareLine `ui_Screen1.c`, restyled by `NomadMain.cpp`). It shows the
  storage bar, "Connect to:", the network name in a pill, "Connected Users:" with a count drawn on
  the logo, the WiFi and card switches, and a QR code in place of the logo when the setting is on.
  It names **no** section.
- **Status pages** (`NomadStatus.cpp/.h`). These are full-screen pages for starting up, indexing,
  the card scan, USB mode, WiFi Mode, card trouble, updates and shutting down. There are two
  layouts:
  - The icon layout: an icon, a title, a detail line, an optional big number, a bar and a footer.
  - The **card-scan ring**: one coloured arc per kind of media, GB found in the middle, "of N GB"
    under it, "Scanning card", and a legend of four visible rows (icon, kind name, GB) that slides
    up as more kinds appear.
- **Setup screens** (`NomadSetupScreen.cpp/.h`). These are the first-run join strip and the admin
  code page. They show WiFi name, password, code and "Works for 10 minutes", and name no section.

How the ring works end to end:

1. An admin presses the full scan button in the admin panel (`admin.js:77-114`,
   `triggerSDScan`). It POSTs to `/api/sd-scan` (`JcorpNomadProject.ino:8575`), which starts
   `scanSDCardUsage()` (`.ino:5192`).
2. The walk buckets every file by its top-level folder (`topLevelBucketFor`, `.ino:5248-5251`).
   A file in the card root goes to bucket `"/"`. It adds each file's bytes to that bucket
   (`.ino:5284-5286`).
3. About once a second (`.ino:5296-5299`), `sendRing()` (`.ino:5223-5245`) does the following:
   - It maps every bucket to a kind with `statusKindForFolder()` (`NomadStatus.cpp:172-183`) and
     sums the bytes per kind into `byKind[SK_COUNT]` (`.ino:5224-5225`).
   - It records the order in which kinds first appear in `seenOrder[SK_COUNT]` (`.ino:5220`,
     `5226-5231`).
   - It fills a `StatusMsg` with one `seg` per kind seen (`.ino:5236-5243`), with
     `capMb = cachedTotalBytes >> 20`, and queues it (`lvglSendStatusMsg`, `.ino:352-358`;
     queue of 4, `.ino:6873-6874`).
4. UiTask drains the queue (`lvglDrainQueue`, `.ino:420-430`) into `statusShow()`. A message with
   `segN > 0` selects the ring layout (`NomadStatus.cpp:528-537`). `showRingLayout()`
   (`NomadStatus.cpp:455-526`) then draws the arcs in walk order, with colours from
   `s_kindColor[kind]`, and fills the legend from `kKinds[kind]` (name and icon).

The per-kind numbers exist **only** on the screen. `/api/sd-breakdown` (`.ino:7191-7210`) and
the saved `/.system-index/sd_breakdown.json` (`.ino:5101`, `5113-5156`) carry raw folder names
(`dir`), never kinds. The admin page's "Size by folder" table (`admin.html:1089-1096`,
`admin.js:42-61`) prints those raw folder names. So the brief's suggestion that the admin page
shares the kinds is **not right**: nothing outside `NomadStatus.*`, `sendRing()` and the preview
uses `SK_*`. `/api/sd-refresh-totals` (`.ino:8554-8572`) returns only total, used and percent, and
nothing in `SD_Card_Template` or `tools` calls it (one hit in the whole tree, its own
definition). It has no kinds.

## 2. Inventory

| Path | Action | What | Evidence |
|---|---|---|---|
| `firmware/JcorpNomadProject/NomadStatus.h` | EDIT | `StatusKind` enum to 5 values; `STATUS_SEGS` 13 -> 5; comments | `NomadStatus.h:29-34` |
| `firmware/JcorpNomadProject/NomadStatus.cpp` | EDIT | 8 `LV_IMG_DECLARE`s, `kKinds`, `s_kindColor`, the folder-to-kind table, a new `static_assert` | `NomadStatus.cpp:26,28-34,61-87,175-179` |
| `tools/screen/preview/preview.cpp` | EDIT | the scan scenes use `SK_ARCHIVE`, `SK_MAPS`, `SK_BOOKS`, `SK_GAMES`, `SK_TRANSLATE`, `SK_WORKSHOP`, `SK_FILES`, `SK_COOKBOOK`: it stops compiling otherwise | `preview.cpp:111-125` |
| `tools/screen/icons/k-archive.svg` | DELETE | legend icon, Archive | 1 file, 1 line |
| `tools/screen/icons/k-books.svg` | DELETE | legend icon, Books | 1 file |
| `tools/screen/icons/k-cookbook.svg` | DELETE | legend icon, Cookbook | 1 file |
| `tools/screen/icons/k-files.svg` | DELETE | legend icon, Files | 1 file |
| `tools/screen/icons/k-games.svg` | DELETE | legend icon, Games | 1 file |
| `tools/screen/icons/k-maps.svg` | DELETE | legend icon, Maps | 1 file |
| `tools/screen/icons/k-translate.svg` | DELETE | legend icon, Translate | 1 file |
| `tools/screen/icons/k-workshop.svg` | DELETE | legend icon, Workshop | 1 file |
| `firmware/JcorpNomadProject/nomad_status_icons.c` | REGENERATE | by `tools/screen/icongen.py`; loses the 8 `nomad_icon_k_*` arrays (lines 1822-1929, 1957-2010, 2118-2171) | `nomad_status_icons.c:1822-2171`; regenerated in scratch, see §4.4 |
| `tools/screen/icons/x-people.svg` | KEEP-SHARED | it is **not** Chat or Watch Together. It is the "connected users" icon on the main screen with the QR code (`nomad_icon_people_22`) | `icongen.py:23`, `NomadMain.cpp:14,80`, `nomad_status_icons.c:5232-5254` |
| `tools/screen/icons/k-movies.svg`, `k-shows.svg`, `k-music.svg`, `k-gallery.svg`, `k-other.svg` | KEEP-SHARED | the five kinds that stay | `NomadStatus.cpp:23-25,27,35` |
| `firmware/JcorpNomadProject/nomad_status_fonts.c` | unchanged | full printable ASCII plus `·` `…`, **not** subset to the strings shown, so nothing to regenerate | `fontgen.py:13-24` |
| `tools/screen/icongen.py`, `fontgen.py`, `preview/build.sh` | unchanged | the generator lists SVGs by directory listing; nothing names a kind | `icongen.py:52-55` |
| `firmware/JcorpNomadProject/JcorpNomadProject.ino` | unchanged (here) | `sendRing()` uses only `SK_COUNT`, `SK_OTHER`, `STATUS_SEGS`, which keep working. Its indexer bucket lists are other guides' (§5) | `.ino:5219-5245` |

Every other screen file is unchanged. The per-file verdict table is in §4.6.

## 3. Whole files and folders to delete

Eight files, all in `tools/screen/icons/`. Each is a single-line Material Symbols SVG (48 x 48
viewBox). The generated pixel data is 576 bytes each (24 x 24, alpha 8-bit).

| File | Generated array (gone after regenerate) | Bytes in flash |
|---|---|---|
| `k-archive.svg` | `nomad_icon_k_archive` (`nomad_status_icons.c:1822-1847`) | 576 |
| `k-books.svg` | `nomad_icon_k_books` (`:1849-1874`) | 576 |
| `k-cookbook.svg` | `nomad_icon_k_cookbook` (`:1876-1901`) | 576 |
| `k-files.svg` | `nomad_icon_k_files` (`:1903-1928`) | 576 |
| `k-games.svg` | `nomad_icon_k_games` (`:1957-1982`) | 576 |
| `k-maps.svg` | `nomad_icon_k_maps` (`:1984-2009`) | 576 |
| `k-translate.svg` | `nomad_icon_k_translate` (`:2119-2144`) | 576 |
| `k-workshop.svg` | `nomad_icon_k_workshop` (`:2146-2171`) | 576 |
| **Total** | | **4,608** pixel bytes + 8 `lv_img_dsc_t` (12 bytes each on the ESP32: 96) = **4,704** |

Pass D (who uses them):
- `git grep -n 'k-archive\|k-books\|k-cookbook\|k-files\|k-games\|k-maps\|k-translate\|k-workshop'`
  finds nothing outside `tools/screen/icons/` itself (and this guide folder). `icongen.py` takes
  every `*.svg` in the folder by listing (`icongen.py:52`). It names no file except `folder`,
  `card`, `wifi` and `x-people` (`:21,23`).
- `git grep -n 'nomad_icon_k_'`: the eight arrays are referenced only by
  `NomadStatus.cpp:26,28-34` (declares) and `NomadStatus.cpp:64-69` (`kKinds`). Both are edited
  in §4.2.
- `THIRD-PARTY-NOTICES.md:24` and `LICENSING.md:68` name the folder and the generated file, not
  individual icons. No change.
- Flash note: the Arduino ESP32 link uses `--gc-sections`, so an unreferenced array would be
  dropped from the binary even if left in the `.c`. Once `kKinds` stops naming them, the flash
  saving happens either way. Regenerating keeps the committed source honest and is required by
  the "never hand-edit, always regenerate" rule.

## 4. Edits, file by file

Order: 4.1 and 4.2 together (the tree doesn't compile with only one of them), then 4.3, then 4.4
(delete SVGs, regenerate), then 4.5 (preview). After 4.2 the firmware already builds and runs:
the regenerate step only removes now-unreferenced data.

### 4.1 `firmware/JcorpNomadProject/NomadStatus.h`

Lines 29-34, current:

```c
// kinds of media on the card, by top folder
enum StatusKind : uint8_t {
  SK_MOVIES = 0, SK_SHOWS, SK_MUSIC, SK_BOOKS, SK_GALLERY, SK_GAMES, SK_MAPS, SK_ARCHIVE,
  SK_COOKBOOK, SK_WORKSHOP, SK_TRANSLATE, SK_FILES, SK_OTHER, SK_COUNT
};
#define STATUS_SEGS 13   // one piece for every kind, so a big kind is never folded into Other
```

Replace with:

```c
// kinds of media on the card, by top folder
enum StatusKind : uint8_t {
  SK_MOVIES = 0, SK_SHOWS, SK_MUSIC, SK_GALLERY, SK_OTHER, SK_COUNT
};
#define STATUS_SEGS 5    // one piece for every kind (== SK_COUNT); every other top folder is Other
```

Why these values are safe to renumber:
- Gallery moves from 4 to 3 and Other from 12 to 4.
- No `SK_*` number is stored anywhere. Nothing goes to NVS, settings, the card or JSON: `StatusMsg`
  only crosses the in-RAM queue (`.ino:289-292`, `352-358`).
- The breakdown file and `/api/sd-breakdown` carry folder names (`.ino:5126-5129`, `7200-7205`).
- Every array sized by kind uses `SK_COUNT` or `STATUS_SEGS`: `kKinds`, `s_kindColor`
  (`NomadStatus.cpp:62,73`), `s_dialColor`, `s_dialEnd`, `s_leg` (`:96-99`), `StatusMsg.seg`
  (`NomadStatus.h:52`), and `seenOrder` and `byKind` (`.ino:5220,5224`).
- The only hard-coded number is `13` on line 34, changed here.

Lines 59 (`// "/Movies" -> SK_MOVIES. Anything not a Nomad folder is SK_OTHER.`) and 1-8 stay
true. No change.

Effect: `sizeof(StatusMsg)` goes from 256 to 192 bytes. The struct has no pointers, so the size is
the same on the ESP32 and on a PC. Measured in the scratch build (§8.3).

### 4.2 `firmware/JcorpNomadProject/NomadStatus.cpp`

**a) Declares, lines 26 and 28-34.** Delete these eight lines:

```c
LV_IMG_DECLARE(nomad_icon_k_books);
LV_IMG_DECLARE(nomad_icon_k_games);
LV_IMG_DECLARE(nomad_icon_k_maps);
LV_IMG_DECLARE(nomad_icon_k_archive);
LV_IMG_DECLARE(nomad_icon_k_cookbook);
LV_IMG_DECLARE(nomad_icon_k_workshop);
LV_IMG_DECLARE(nomad_icon_k_translate);
LV_IMG_DECLARE(nomad_icon_k_files);
```

Keep 23-25 (`movies`, `shows`, `music`), 27 (`gallery`) and 35 (`other`).

**b) Kinds, colours, lines 61-87.** Replace the whole block from `struct KindInfo` to the closing
`};` of `s_kindColor` with:

```c
struct KindInfo { const char *name; const lv_img_dsc_t *icon; };
static const KindInfo kKinds[SK_COUNT] = {
  { "Movies", &nomad_icon_k_movies },   { "Shows", &nomad_icon_k_shows },
  { "Music", &nomad_icon_k_music },     { "Gallery", &nomad_icon_k_gallery },
  { "Other", &nomad_icon_k_other },
};
// One colour per kind, the same on every card. Shows, Movies and Music take the colours of the
// apps that fetch them (Sonarr, Radarr, Lidarr: their logos), Gallery its own hue.
static const uint32_t s_kindColor[SK_COUNT] = {
  0xffc230,   // Movies   Radarr yellow
  0x00ccff,   // Shows    Sonarr blue
  0x009252,   // Music    Lidarr green
  0xe83e8c,   // Gallery  pink
  C_SECONDARY // Other    grey
};
static_assert(STATUS_SEGS == SK_COUNT, "one ring piece and one legend row for every kind");
```

The order **must** match the enum in 4.1, entry by entry. Colours are unchanged for the five kept
kinds (old lines 74-76, 78, 86). The old comment on lines 71-72 named Books and Readarr, so it is
reworded. Why the `static_assert`:
- `.ino:5235` relies on `STATUS_SEGS == SK_COUNT` in a comment only. If `STATUS_SEGS` fell below
  `SK_COUNT`, a kind would be silently dropped from the ring, which is the very thing the old
  line-34 comment warned about.
- Too many initialisers in either array is already a compile error. Too few is not: the missing
  entry would get a NULL name, and `lv_txt_get_size(..., kKinds[k].name, ...)` at line 498 would
  read NULL. Review that each array has exactly five entries.

**c) Folder-to-kind table, lines 175-179.** Current:

```c
  static const struct { const char *folder; uint8_t kind; } map[] = {
    { "Movies", SK_MOVIES }, { "Shows", SK_SHOWS }, { "Music", SK_MUSIC }, { "Books", SK_BOOKS },
    { "Gallery", SK_GALLERY }, { "Games", SK_GAMES }, { "EmulatorJS", SK_GAMES }, { "Maps", SK_MAPS },
    { "Archive", SK_ARCHIVE }, { "Cookbook", SK_COOKBOOK }, { "Workshop", SK_WORKSHOP }, { "Translate", SK_TRANSLATE }, { "Files", SK_FILES },
  };
```

Replace the three entry lines with one:

```c
    { "Movies", SK_MOVIES }, { "Shows", SK_SHOWS }, { "Music", SK_MUSIC }, { "Gallery", SK_GALLERY },
```

Lines 180-182 (`strcasecmp` loop, `return SK_OTHER;`) stay as they are. This is what makes old
folders count as Other (§4.2d).

**d) Proof that an unknown top-level folder is counted, not dropped (no edit, the reason the design
works).**
- `statusKindForFolder()` returns `SK_OTHER` for a NULL path (line 173), for the root bucket
  `"/"`, and for any name not in the table (line 182). For `"/"`, line 174 strips the slash, the
  empty string matches nothing, and line 182 returns `SK_OTHER`.
- In `sendRing()`, **every** breakdown entry is added to some `byKind[]` slot (`.ino:5225`: a
  plain loop over `breakdown`, no filter).
- `breakdown` gets every file's bytes (`.ino:5283-5286`).
- So `sum(byKind) == walked` at every update, minus at most 1 MiB per kind lost to the `>> 20`
  at `.ino:5239`.
- The ring's middle number is the sum of the segments (`NomadStatus.cpp:458-459`, `477-478`), so
  the ring keeps adding up to the card's used space.
- An old card with `/Books`, `/Maps` or `/Archive` therefore shows those bytes in the grey
  **Other** arc and the "Other" legend row. Rendered in scene `06b-scan-old-card` (§8.3).

**e) Layout assumptions (checked, no edit needed).**
- `LEGEND_ROWS = 4` (line 58) is the visible window, not a count of kinds. With 5 kinds, the
  scroll code (`:511-525`) slides the list up one row (27 px) when all five are present. This is
  the same mechanism that handled up to 13 before.
- A fifth visible row doesn't fit: `LEGEND_Y 204 + 5 x 27 = 339 > SH 320`. Keep 4 rows; see §12
  for the design option.
- The legend list height is `STATUS_SEGS * LEGEND_ROW` (`:310`) and the cell loop runs
  `STATUS_SEGS` times (`:311-324`). Both shrink with the macro. This is where the 24 fewer LVGL
  objects come from (13 to 5 cells x 3 objects).
- `% SK_COUNT` at `:468` and `:491` is a defensive bound and stays correct.
- The ring draws `s_dialN <= STATUS_SEGS` pieces (`:473`, `:223-231`). There is no fixed segment
  count.
- No index arithmetic depends on specific enum values: nothing does `kind - SK_X`,
  `kind < SK_FILES` or anything similar (`git grep -nE '\bSK_[A-Z]+'` gives 58 hits; all are
  listed in §13).

### 4.3 `firmware/JcorpNomadProject/JcorpNomadProject.ino`

No edit for this guide. Checked:
- `.ino:5219-5245` uses `SK_COUNT`, `SK_OTHER` and `STATUS_SEGS` only.
- The comment `// a piece for every kind (STATUS_SEGS == SK_COUNT)` at `.ino:5235` stays true, and
  is now enforced by the `static_assert`.
- `.ino:5242` (`if (!n) { m.seg[0].kind = SK_OTHER; ... }`) still compiles and means the same
  thing.

### 4.4 Regenerate `nomad_status_icons.c` (delete the SVGs first)

Never hand-edit the `.c`. Steps, from the repository root:

```bash
git rm tools/screen/icons/k-archive.svg tools/screen/icons/k-books.svg \
       tools/screen/icons/k-cookbook.svg tools/screen/icons/k-files.svg \
       tools/screen/icons/k-games.svg tools/screen/icons/k-maps.svg \
       tools/screen/icons/k-translate.svg tools/screen/icons/k-workshop.svg
python3 tools/screen/icongen.py firmware/JcorpNomadProject/nomad_status_icons.c
```

Dependencies (`icongen.py:9-13,32`):
- Python 3 with Pillow.
- `inkscape` on the PATH, called as
  `inkscape <svg> --export-type=png --export-filename=<png> -w N -h N`.
- It also reads `brand/travel-mark-solid.svg` and `brand/travel-mark.svg` for the two logos
  (`:27`).
- The generator takes about 4 s.

Determinism, proven in a private copy:
- With Inkscape 1.2.2 (b0a8486541, 2022-12-01) and Pillow 13.0.0, regenerating the **baseline**
  tree gives a file `cmp`-identical to the committed `nomad_status_icons.c`.
- Commit `ddc3d97` also states "the icons it already made come out byte-identical".
- Regenerating after deleting the 8 SVGs gives 6,015 lines (from 6,231) and 1,017,376 bytes (from
  1,047,897). `diff` against the baseline is **deletions only**, in three hunks: `1822,1929d1821`,
  `1957,2010d1848`, `2118,2171d1955`. Those are exactly the 8 arrays and descriptors. Every kept
  array is byte-identical.

How to check the result (run after regenerating; all must pass):

```bash
f=firmware/JcorpNomadProject/nomad_status_icons.c
# 1. only deletions against the baseline, no added lines
git diff --numstat ecaa43cd -- $f            # expect: "0	216	..."
# 2. exactly these k-icons remain
grep -o 'nomad_icon_k_[a-z]*_map\[\]' $f     # expect: gallery movies music other shows (5 lines)
# 3. every remaining k-icon has its SVG, and every SVG has its array
ls tools/screen/icons/k-*.svg | sed 's|.*/k-||; s|\.svg||' | sort > /tmp/svgs
grep -o 'nomad_icon_k_[a-z]*_map' $f | sed 's/nomad_icon_k_//; s/_map//' | sort > /tmp/arrays
diff /tmp/svgs /tmp/arrays                    # expect: no output
```

If the implementer's Inkscape is a different version and kept arrays change too (check 1 shows
additions), do not hand-patch. Either install Inkscape 1.2.2 or accept the regenerated file
**only after** the preview sheet (§8.3) shows the icons unchanged by eye.

There is **no CI check** that the generated files are current. `.github/workflows/firmware.yml`
never runs `icongen.py`, `fontgen.py` or `tools/screen/preview` (searched: `screen`, `icongen`,
`fontgen`, `preview`, `inkscape` give 0 hits in `.github/` and in `tools/*/run.sh`). A stale
`.c` would only be caught at link time, and only if `NomadStatus.cpp` still declared a removed
icon.

**Fonts (`fontgen.py`): no action.**
- Every text font is the full printable ASCII range plus `·` and `…` (`fontgen.py:13-14,18-22`).
- The big and count fonts are digits only (`:17,23`).
- The glyph set is a fixed range, **not** a subset of the strings the screen shows, so removing
  labels changes nothing.
- A **new** string needs new glyphs only if it uses characters outside ASCII, `·` (U+00B7) and `…`
  (U+2026). "Other", "Gallery" and so on are ASCII.
- Regenerating would also need the **variable** Roboto TTF (`fontgen.py:6`). The repo only holds
  static `docs/assets/Roboto-Bold.ttf` and `Roboto-Regular.ttf`, so do not regenerate fonts in
  this change.

### 4.5 `tools/screen/preview/preview.cpp`

Lines 111-125 use eight removed enum values, so the preview stops compiling without this edit.
The preview is not in CI, so nothing else would notice. Current:

```c
  // the scan: three kinds found so far, then a card with many
  {
    statusMake(&m, SI_CARD, ST_WORK, "Scanning card", "", -1, 0, "");
    m.capMb = 953800; m.segN = 3;
    m.seg[0] = { SK_MOVIES, 209900 }; m.seg[1] = { SK_SHOWS, 120800 }; m.seg[2] = { SK_MUSIC, 31200 };
    statusShowNow(&m); run(400); lv_obj_invalidate(lv_scr_act()); lv_refr_now(NULL); save("05-scan-3");
    statusShow(&m); run(100);
    m.segN = 5; m.seg[3] = { SK_ARCHIVE, 98000 }; m.seg[4] = { SK_MAPS, 15500 };
    ...
    m.seg[10] = { SK_FILES, 60 }; m.seg[11] = { SK_COOKBOOK, 6 };
    statusShowNow(&m); run(400); lv_obj_invalidate(lv_scr_act()); lv_refr_now(NULL); save("06-scan-8");
  }
```

Replace lines 111-125 (from the comment through the block's closing `}`) with:

```c
  // the scan: three kinds found so far, then a card with every kind (one more than the legend's
  // four rows, so the list has slid up a row), then an old card whose Books, Maps and Archive
  // folders are counted as Other
  {
    statusMake(&m, SI_CARD, ST_WORK, "Scanning card", "", -1, 0, "");
    m.capMb = 953800; m.segN = 3;
    m.seg[0] = { SK_MOVIES, 209900 }; m.seg[1] = { SK_SHOWS, 120800 }; m.seg[2] = { SK_MUSIC, 31200 };
    statusShowNow(&m); run(400); lv_obj_invalidate(lv_scr_act()); lv_refr_now(NULL); save("05-scan-3");
    statusShow(&m); run(100);
    m.segN = 4; m.seg[3] = { SK_OTHER, 900 };
    statusShow(&m); run(100);
    m.seg[2] = { SK_MUSIC, 55300 }; m.seg[4] = { SK_GALLERY, 9900 }; m.segN = 5;
    statusShowNow(&m); run(400); lv_obj_invalidate(lv_scr_act()); lv_refr_now(NULL); save("06-scan-all");
    m.seg[3] = { SK_OTHER, 900 + 98000 + 15500 + 4100 };   // + /Archive, /Maps, /Books
    statusShowNow(&m); run(400); lv_obj_invalidate(lv_scr_act()); lv_refr_now(NULL); save("06b-scan-old-card");
  }
```

The sheet then has 21 pages instead of 20. `05-scan-3` stays pixel-identical; `06-scan-8` is
replaced by `06-scan-all` and `06b-scan-old-card`.

### 4.6 Every `firmware/JcorpNomadProject` file read, with a verdict

| File | Read | Verdict |
|---|---|---|
| `NomadStatus.h` (80 lines) | in full | **EDIT**: enum and `STATUS_SEGS` (§4.1) |
| `NomadStatus.cpp` (667) | in full | **EDIT**: declares, `kKinds`, `s_kindColor`, folder table, `static_assert` (§4.2) |
| `nomad_status_icons.c` (6,231) | every array header and size mapped | **REGENERATE** (§4.4) |
| `nomad_status_fonts.c` (2,479) | the 7 fonts mapped: big 3,918 bitmap bytes, title 11,943, head 7,520, body 6,015, small 4,142, label 4,513, count 5,211 | unchanged |
| `NomadMain.cpp` (199) / `NomadMain.h` (34) | in full | unchanged: no section names. Its `nomad_icon_people_22` comes from `x-people.svg` (kept) |
| `NomadScreen.cpp` (162) / `NomadScreen.h` (28) | in full | unchanged: panel and SPI driver only |
| `NomadSetupScreen.cpp` (105) / `.h` (38) | in full | unchanged: strings "Type this code on your phone"; callers give "Admin setup/reset", "WiFi", "Password", "Open", "on your phone", "None (open)", "Works for 10 minutes" (`.ino:2937-2971`) |
| `ui.c` (44) / `ui.h` (47) | in full | unchanged |
| `ui_Screen1.c` (171) / `ui_Screen1.h` (37) | in full | unchanged: "Connected Users:", "Connect to:", the app name, "0", "Starting....". `ui_MediaGen` is the hidden media-generation textarea (`ui_Screen1.c:141-147`): not a removed section |
| `lv_conf.h` (770) | grepped for every enabled `LV_USE_*`/font and every section word; read 44-60, 360-420, 650-660 | unchanged. `LV_USE_DEMO_MUSIC 1` (`:757`) is LVGL's demo, not Travel's Music, and is not compiled into the sketch's UI |
| `JcorpNomadProject.ino` | read 280-440, 874-879, 1860-1900, 2925-2995, 3060-3080, 5093-5350, 5845-5950, 6040-6065, 6172-6190, 7185-7215, 8490-8600 | unchanged by this guide; screen-visible indexer strings belong to other guides (§5) |
| `filelist.txt`, `CMakeLists.txt` | grepped | unchanged (SquareLine leftovers naming `nomad_status_icons.c`) |
| `ui_helpers.c/.h`, `ui_events.h`, `ui_comp_hook.c`, `ui_font_Font1.c`, `ui_font_Font2.c` | grepped for section words (0 real hits) | unchanged |
| `NomadSupport.h` | read line 233 (its only screen call, "Restarting") | unchanged |

## 5. Shared touchpoints

| Entry | Where | Whose | What happens |
|---|---|---|---|
| The status-screen kinds `SK_BOOKS`, `SK_GAMES`, `SK_MAPS`, `SK_ARCHIVE`, `SK_COOKBOOK`, `SK_WORKSHOP`, `SK_TRANSLATE`, `SK_FILES` | `NomadStatus.h:31-32` | this guide (also listed by guides 01, 02, 04, 05, 06, 07, 08) | removed here; do it once |
| Folder-to-kind entries `"Books"`, `"Games"`, `"EmulatorJS"`, `"Maps"`, `"Archive"`, `"Cookbook"`, `"Workshop"`, `"Translate"`, `"Files"` | `NomadStatus.cpp:176-178` | this guide (05, 04, 04, 01, 02, 08, 08, 07, 06) | removed here; those folders become Other |
| Legend names and icons | `NomadStatus.cpp:63-69`, declares `:26,28-34` | this guide | removed here |
| Legend icon SVGs | `tools/screen/icons/k-*.svg` (8) | this guide | deleted here |
| **Indexer bucket list** (drives the "Indexing / <folder>" detail line) | `.ino:5851` `{ "/Shows", "/Music", "/Movies", "/Books", "/Gallery", "/Files", "/Games", "/Cookbook", "/Workshop", "/", NULL }` | indexer owners: 05 (Books), 06 (Files), 04 (Games), 08 (Cookbook, Workshop) | each bucket is shown as `statusTopFolder(bucket)` on the screen (`.ino:5939-5941`); the progress `%` is `i / totalBuckets` (`:5927`) so shortening the list changes the percentages, harmlessly |
| Known-bucket skip list | `.ino:6180` `{ "Shows", "Music", "Movies", "Books", "Gallery", "Files", "Games", "Cookbook", "Workshop", NULL }` | same | if Books etc. leave this list but not `shouldSkipIndexingPath` (`.ino:874-878`, skips only `/Archive`), an old card's `/Books`, `/Maps`, `/Games` are queued as unknown folders and the screen still shows "Indexing / Books" (`.ino:6058-6061`). Owners must decide skip or index; the screen code needs nothing |
| Reindex branches for `/Books` | `.ino:8519-8524` | 05 | the screen's line is `statusTopFolder(p)` (`.ino:8505-8507`), dynamic |
| Admin library tiles `Books`, `Audiobooks`, `Files`, `Games` | `SD_Card_Template/admin.js:1841-1858` | admin owners: 05, 06, 04 | these are **not** the screen's kinds (counted from index files); listed because the brief pointed at the admin page |
| Admin "Size by folder" table | `admin.js:42-61`, `admin.html:1089-1096` | none | raw folder names from `/api/sd-breakdown`: an old card's `/Books` row keeps showing, correctly; **no change** |
| Template card folders `SD_Card_Template/Books/`, `Games/`, `EmulatorJS/`, `Files/`, `Cookbook/`, ... | the card | 04, 05, 06, 08 | while they ship, a fresh card's scan shows their bytes as Other (and `Freedoom.wad` / EmulatorJS cores are large). Once they are removed, Other on a fresh card is just the interface files in the root and `/assets` |

## 6. Firmware impact

- **Routes**: none removed or changed. `/api/sd-scan` (`.ino:8575`), `/api/sd-breakdown`
  (`:7191`) and `/api/sd-refresh-totals` (`:8554`) keep their behaviour. None of them exposes
  kinds.
- **Tasks, timers, queues**: unchanged. `lvglQueue` stays 4 slots of `LvglMsg`
  (`.ino:6873-6874`, PSRAM first, internal RAM fallback). Each slot shrinks by 64 bytes (`StatusMsg`
  256 -> 192), so the queue saves 256 bytes.
- **Globals and buffers**: in `NomadStatus.cpp`, `s_dialColor[13]`/`s_dialEnd[13]`/`s_leg[13]`
  become `[5]`, and `s_cur` and `s_pending` (`:103,114`) shrink by 64 bytes each. Host
  measurement: `.bss` of `status.o` goes from 1,128 to 760 bytes, `.data` from 416 to 144, `.text`
  from 11,067 to 10,713 (x86-64, `-O1`). Stack copies of `StatusMsg` in `sendRing()`,
  `lvglSendStatus()`, `statusNow()` and the update path (`.ino:5232`, `362`, `377`, `387`, `8950`)
  are each 64 bytes smaller.
- **LVGL pool** (`LV_MEM_SIZE` 48 KB, internal, `lv_conf.h:52`): `statusInit()` creates
  `STATUS_SEGS x 3` legend objects (`NomadStatus.cpp:311-324`). That drops from 39 to 15. Measured
  with `lv_mem_monitor` around `statusInit()` on the PC build: **17,640 -> 10,216 bytes (7,424
  saved)**. On the ESP32, `lv_obj_t` and style entries are smaller (32-bit pointers), so the device
  figure is lower. UNVERIFIED on hardware.
- **Flash**: measured 5,008 bytes less "Sketch uses" for `s3-usba` (2,355,275 -> 2,350,267). That
  is 4,704 bytes of icon data and descriptors, plus the removed names, colours and table entries.
- **NVS keys, settings keys, card files**: none. `sd_breakdown.json` keeps folder names, so old
  snapshots load unchanged (`.ino:5158-5185`).
- **Boot-time work**: `statusInit()` does less, as above.
- **Include order / compile**: `NomadStatus.h` is included by the `.ino` (`:42`), `NomadStatus.cpp`
  and `preview.cpp` only. Nothing else names a removed enum value or icon.

## 7. Units and cards already in the field

- Nothing on the screen is stored on the card or in NVS, so an updated unit simply draws the new
  five-kind ring.
- **Person's own content** in `/Books`, `/Maps`, `/Archive`, `/Games`, `/EmulatorJS`, `/Cookbook`,
  `/Workshop`, `/Translate`, `/Files`: counted in the grey **Other** arc and legend row, never
  dropped. The ring's total still equals the bytes walked. Verified by reading (§4.2d) and by
  rendering (§8.3).
- An old card with a lot of, say, ZIM data will show a large grey Other piece. That is the
  intended, honest result.
- `tools/ui-removed.txt`: nothing from this guide. The screen code and assets are firmware, not
  card files. **0 removes** against the 512 limit.
- Browser caches, `localStorage`, service workers: not applicable (the screen is not a web page).

## 8. Tests

### 8.1 Suites

- No CI suite covers the screen. `firmware.yml` host-tests run `guardtest`, `fwtest`,
  `test_nomadfw.py`, `build/test-plan.sh`, `shellcheck`, `release/run.sh`, then `zimtest`,
  `pagetest`, `setuptest`, `authtest`, `uitest`, `updatecfg/check.sh`, `card-tools/run.sh`,
  `casttest`, `webtest` (`firmware.yml:68-84`). None includes `NomadStatus.*` or `tools/screen`.
- `tools/uitest` confirmed unrelated: it tests the signed **interface manifest** parse path
  (`tools/uitest/run.sh:2-4`; files `golden.py`, `make_vectors.py`, `run.sh`, `uitest.cpp`).
- The CI **build** job (`firmware.yml:104-121`, `tools/build.sh --board all`) compiles
  `NomadStatus.cpp` and the `.ino`, so a missed `SK_*` use breaks CI there. A mismatched array
  order does not.

### 8.2 How to run the preview (before and after)

Needs `gcc`/`g++`, Python 3 with Pillow, and LVGL 8.3.10 sources. The build's own pinned zip
works: `~/.cache/nomad-toolchain/data/staging/libraries/lvgl-8.3.10.zip`, sha256 `97d05932...1030`,
the same as `tools/build/toolchain.lock:24`.

```bash
mkdir -p /tmp/lvgl && unzip -q ~/.cache/nomad-toolchain/data/staging/libraries/lvgl-8.3.10.zip -d /tmp/lvgl
# before (on the baseline) and after (on the changed tree), into different folders:
LVGL=/tmp/lvgl/lvgl-8.3.10 bash tools/screen/preview/build.sh /tmp/screen-before
LVGL=/tmp/lvgl/lvgl-8.3.10 bash tools/screen/preview/build.sh /tmp/screen-after
```

`build.sh` defaults `LVGL` to `~/Arduino/libraries/lvgl`, which is absent on this machine. It
writes one PNG per page plus `sheet.png` and caches objects in `OUTDIR/obj`. The pages that
exercise the ring and legend are `05-scan-3` (three kinds) and `06-scan-8` before the change, or
`06-scan-all` and `06b-scan-old-card` after it.

To compare everything else:

```bash
for f in /tmp/screen-before/*.png; do b=$(basename "$f"); [ -e "/tmp/screen-after/$b" ] && { cmp -s "$f" "/tmp/screen-after/$b" && echo "same $b" || echo "DIFF $b"; }; done
```

Expect `same` for all 19 shared names, `sheet.png` excepted.

### 8.3 What I ran (private copies under the scratch dir; nothing in the repository)

- **Preview, baseline**: built, 20 cards. `06-scan-8` shows 510 of 931 GB with the legend scrolled
  to Translate, Workshop, Files, Cookbook.
- **Preview, changed tree** (edits of §4.1, 4.2, 4.5, SVGs deleted, `icongen.py` re-run): built
  with no errors, 21 cards. The changed `NomadStatus.cpp` also compiles cleanly with
  `g++ -std=c++17 -Wall -Wextra -fsyntax-only` (no warnings from Travel's code).
  - `01`-`05` and `07`-`20`: **pixel-identical** to the baseline (`cmp`).
  - `06-scan-all`: 388 of 931 GB, ring yellow/blue/green/grey/pink, legend slid up one row:
    Shows 118, Music 54, Other 0.9, Gallery 9.7.
  - `06b-scan-old-card`: Other grows to 116 (0.9 + Archive 95.7 + Maps 15.1 + Books 4.0), the
    middle reads 502, and the grey arc grows to match.
- **Icon generator determinism**: baseline regenerate `cmp`-identical (Inkscape 1.2.2, installed
  into the container for this; the repo doesn't ship it).
- **Sizes**: `icons.o` `.text` 169,408 -> 164,800 (-4,608), `.data` 464 -> 336; `StatusMsg` 256
  -> 192; LVGL pool used by `statusInit()` 17,640 -> 10,216.
- **Firmware build** (`tools/build.sh --board s3-usba`, dev mode, on scratch git copies of the
  baseline and of the changed tree, using the cached pinned toolchain): both build with rc 0 and
  0 warnings in the changed tree's compile log.

  | | Sketch uses (flash) | Global variables (internal RAM) |
  |---|---|---|
  | baseline | 2,355,275 bytes | 142,864 bytes |
  | changed | 2,350,267 bytes | 142,592 bytes |
  | **saved** | **5,008 bytes** | **272 bytes** |

  The 272 bytes of static RAM do not include the LVGL pool objects, which come out of the 48 KB
  pool at run time, or the queue, which lives in PSRAM. `s3-usbc` differs only in the backlight
  pin, and I did not build it.

### 8.4 Checks worth adding (optional, small)

- The `static_assert` in §4.2b.
- A one-line CI guard, so a removed kind can't creep back without an icon (or an icon without a
  kind). It needs no Inkscape: the SVG list and the generated array list must match (the
  `diff /tmp/svgs /tmp/arrays` check in §4.4), and
  `grep -c 'nomad_icon_k_' firmware/JcorpNomadProject/NomadStatus.cpp` must be 10 (5 declares +
  5 uses).
- Optionally build `tools/screen/preview` in CI. It needs only gcc, Pillow and the pinned LVGL
  zip, about a minute, and keeps `preview.cpp` from rotting the way it would have here.

## 9. Documentation and strings

Every string the screen can show that names a removed section:

| String | Where | Action |
|---|---|---|
| "Books", "Games", "Maps", "Archive", "Cookbook", "Workshop", "Translate", "Files" (legend names) | `NomadStatus.cpp:64-69` | removed by §4.2b |
| "Indexing" + detail line with the bucket's folder name: "Books", "Files", "Games", "Cookbook", "Workshop" | built at runtime by `statusTopFolder()` (`.ino:393-400`) from `buckets[]` (`.ino:5851`), queued requests (`:6058-6061`), reindex (`:8505-8507`) | goes away when the indexer guides drop those buckets (§5); no string in screen code |
| "Indexing" + item name (file name without extension) | `.ino:1876-1890` | dynamic; nothing to do |
| Ring title "Scanning card", "of N GB" | `.ino:5233`, `NomadStatus.cpp:481` | keep |

No other screen string names a removed feature. I checked every `statusNow`, `lvglSendStatus`,
`statusNotice` and `statusBeforeRestart` call (`.ino:1890, 2771-2775, 2803, 2830, 5233, 5580, 5606,
5640, 5668, 5697, 5778, 5942, 5982, 6061, 6345, 6359, 6799, 6813, 6851, 6961, 8277, 8507, 8818,
8826-8828, 8951, 9057, 9096, 9100, 9122-9123, 9141, 9156`; `NomadSupport.h:233`), the setup-screen
strings (`.ino:2937-2971`, `NomadSetupScreen.cpp:316`), the main screen's (`ui_Screen1.c:197,206,
225,266,273`, `NomadMain.cpp:129`) and the QR payloads (`.ino:2979-2988`, a WIFI: string or
`http://<ip>/`). "Safe mode / Indexing and TV support are off" (`.ino:8828`) names TV, which is kept.

Comments that become false, fixed in §4.2b: `NomadStatus.cpp:71-72` ("Shows, Movies, Music and
Books ... Readarr").

Docs:
- `README.md:93` ("a card scan draws a ring of what's on the card by type") stays true.
- `todo-plan.md:335` ("drew all 20 status cards") becomes 21 with the new preview scene. Optional
  wording change, owned by whoever edits `todo-plan.md`.
- `brand/README.md:20-21` and `LICENSING.md:68` give the icongen command and stay true.
- `THIRD-PARTY-NOTICES.md:24` says "sources and list in `tools/screen/icons/`". There is no list
  or README in that folder at baseline (`git ls-files tools/screen/icons` gives 20 SVGs, no
  README), though `icongen.py:6` also points to "the README there". This is a pre-existing gap,
  not caused by this change. Flag it to the owner; don't fix it here.

SquareLine and docs assets (confirmed: nothing to change):
- `docs/waveshare.spj` (64,916 bytes JSON), `docs/waveshare.sll` (5,194), `docs/Themes.slt` (114)
  and `docs/assets/ui_font_Font{1,2}.fcfg` have 0 matches for
  `book|maps|game|archive|cookbook|workshop|translat|files|chat|zim|wiki|emulator`.
- `docs/assets/ui_font_Font{1,2}.c` have 3 matches each, all false positives (`BITMAPS`,
  `cmaps`).
- The `.fcfg` ranges are `0x20-0x7f`.
- `docs/assets/nomad-card-48.png`, `nomad-wifi-48.png` and `Logo (2).png` are card, WiFi and logo
  images.
- Pass C images: `NomadMk5Scan.gif` (root, Jcorp's) shows the old Jcorp main screen with the tree,
  not the ring (frame 40 inspected). `NomadNewScreen.png` is listed in `todo-plan.md:322` as
  "Device screen, Jcorp_Nomad". Neither shows the kinds.

## 10. Proof of removal

Run from the repository root after the work. Each must print nothing unless noted.

```bash
# no removed kind anywhere
git grep -nE '\bSK_(BOOKS|GAMES|MAPS|ARCHIVE|COOKBOOK|WORKSHOP|TRANSLATE|FILES)\b'
# no removed legend icon in source, generated file or tooling
git grep -nE 'nomad_icon_k_(books|games|maps|archive|cookbook|workshop|translate|files)\b|k-(books|games|maps|archive|cookbook|workshop|translate|files)\.svg'
ls tools/screen/icons/k-*.svg            # prints exactly: k-gallery k-movies k-music k-other k-shows
# the folder table names only the kept folders (prints the one line with Movies, Shows, Music, Gallery)
sed -n '/statusKindForFolder/,/^}/p' firmware/JcorpNomadProject/NomadStatus.cpp | grep -E '"[A-Za-z]+", SK_'
# the legend uses only the five kept icons: prints 10 (5 LV_IMG_DECLAREs + 5 kKinds entries)
grep -o 'nomad_icon_k_[a-z]*' firmware/JcorpNomadProject/NomadStatus.cpp | wc -l
grep -o 'nomad_icon_k_[a-z]*' firmware/JcorpNomadProject/NomadStatus.cpp | sort -u   # gallery movies music other shows
grep -n 'STATUS_SEGS 5' firmware/JcorpNomadProject/NomadStatus.h          # prints one line
grep -n 'static_assert(STATUS_SEGS == SK_COUNT' firmware/JcorpNomadProject/NomadStatus.cpp   # prints one line
# generated file regenerated, deletions only (prints "0<TAB>216<TAB>...")
git diff --numstat ecaa43cd -- firmware/JcorpNomadProject/nomad_status_icons.c
# fonts untouched (prints nothing)
git diff --stat ecaa43cd -- firmware/JcorpNomadProject/nomad_status_fonts.c tools/screen/fontgen.py
```

Tester:
1. Build the preview before and after (§8.2). Confirm the 19 shared pages are identical and the
   two new ring pages look as described in §8.3.
2. Run the firmware build for both boards (`tools/build.sh --board all`).
3. On a device, run a full card scan from the admin panel on an old card that still holds
   `/Books` or `/Archive`. Watch for: five kinds at most, a grey "Other" row that includes those
   folders, and a middle number that ends close to the "used" figure in the admin's storage bar.
   The walk counts file bytes, while the storage bar may come from filesystem stats, so expect a
   small difference.

## 11. Order of work, and what depends on other guides

1. §4.1 + §4.2 in one commit (the build breaks between them).
2. §4.4: delete the 8 SVGs, regenerate the icons, run the §4.4 checks.
3. §4.5: preview edit, then build the preview before and after.
4. Firmware build.

This guide depends on no other guide: it can land first or last. It is idempotent with respect to
the others, so if several guides each say "remove `SK_BOOKS`", do it once. The indexer bucket
lists (§5) are independent: until they change, "Indexing / Books" can still appear on the screen.
That is correct while Books is still indexed.

## 12. Risks, unknowns and questions for the owner

1. **Positional arrays** (§4.2b): the main correctness risk. It is caught by careful review, the
   `static_assert` (which catches size, not order) and the preview scene `06-scan-all`, which
   shows each kind's name next to its colour.
2. **Legend shows 4 of 5 rows.** When all five kinds are present, the first kind found scrolls
   out of view. That is usually Other, because the walk counts root files first. This is
   unchanged behaviour, not a regression. Option: shrink `LEGEND_ROW` to 23 px and set
   `LEGEND_ROWS` to 5, so the legend never scrolls (`204 + 5 x 23 = 319`). The body font's line
   height (20 px Roboto Medium) makes that tight. It is a design decision for the owner and not
   part of this guide.
3. **Other as a catch-all.** On a fresh card today, Other already includes the interface files at
   the root and `/assets`, plus `/.system-index` and any hidden folder. After the cut it also holds
   old sections. Should the owner want a distinct "Old sections" kind, that would mean adding
   names back to the folder table. Not recommended: "Other" matches the brief.
4. **LVGL pool saving on the device** is not measured. The 7,424 bytes come from a 64-bit PC
   build, and the ESP32 figure will be lower. The flash (-5,008) and static RAM (-272) numbers
   are measured from real `s3-usba` builds (§8.3).
5. **Inkscape version.** Byte-identical regeneration is proven with Inkscape 1.2.2 only. Another
   version could change kept icons; the check in §4.4 detects that.
6. "Connected Users" on the main screen counts hotspot stations (`.ino:3071-3077`,
   `esp_wifi_ap_get_sta_list`). In the new router setup (WiFi Mode), phones join the router, so
   this count reads 0. This is not a removed section, but the owner may want to know. Out of scope.
7. Missing `tools/screen/icons/README` (see §9). Pre-existing.

## 13. Search log

Files read in full:
- `firmware/JcorpNomadProject/`: `NomadStatus.cpp`, `NomadStatus.h`, `NomadMain.cpp`,
  `NomadMain.h`, `NomadScreen.cpp`, `NomadScreen.h`, `NomadSetupScreen.cpp`,
  `NomadSetupScreen.h`, `ui.c`, `ui.h`, `ui_Screen1.c`, `ui_Screen1.h`.
- `tools/screen/`: `icongen.py`, `fontgen.py`, `preview/build.sh`, `preview/preview.cpp`.
- Also: `tools/uitest/run.sh` (head), and `firmware.yml:40-125`.

Read in part:
- `lv_conf.h`, every enabled option.
- `.ino` ranges, listed in §4.6.
- `nomad_status_icons.c`: all 29 array headers and `data_size`s.
- `nomad_status_fonts.c`: the 7 font headers and bitmap byte counts (parsed with Python).
- `admin.js:30-120` and `admin.js:1780-1870`; `admin.html:1080-1100`.
- `LICENSING.md:60-75`, `brand/README.md:15-40`.
- The heads of all 20 SVGs.

Searches (`git grep`, whole tree, excluding `docs/media-only-cleanup`):

| Pattern | Hits | Notes |
|---|---|---|
| `\bSK_[A-Z]+` (word) | 58 in 4 text files: `.ino`, `NomadStatus.cpp`, `NomadStatus.h`, `preview.cpp` | plus 3 binary false hits (`EmulatorJS/.../*.data`, `Games/Freedoom.wad`) |
| `SK_[A-Z]+` (substring) | 43 lines | also includes `ESP_RST_TASK_WDT`, `WS_MASK_CHUNK_SIZE`, `BIT_MASK_SIZE`, `CAST_LOCK_TASK_MS`: dead ends |
| `STATUS_SEGS` | 14 | `NomadStatus.h/.cpp`, `.ino:5235,5237` |
| `statusKindForFolder` | 3 | def, decl, `.ino:5225` |
| `nomad_icon_k_` | 59 | `NomadStatus.cpp` + the generated file |
| `StatusSeg\|\.seg\[` | 12 | one false hit `gallery.html:63` (`.seg[hidden]` CSS) |
| `segN` | 18 | |
| `capMb` | 5 | |
| `kKinds\|s_kindColor` | 7 | `NomadStatus.cpp` only |
| `LEGEND_ROWS?` | 6 | `NomadStatus.cpp` only |
| `icongen` / `fontgen` / `tools/screen` | 6 / 10 / 27 | docs and comments listed in §9 |
| `x-people\|people_22` | 6 | main-screen users icon |
| `nomad_status_icons` | 10 | |
| `statusTopFolder` | 4 | `.ino` |
| `sd-breakdown` / `sd-scan` / `sd-refresh-totals` | 6 / 4 / 1 | admin uses the first two; nothing calls the third |
| `lvglSendStatus` | 19 | all read (§9) |
| `lvglSendStatus\|statusNow\|statusShow\|statusNotice\|statusBeforeRestart\|setupScreenShow` in `*.h *.cpp` other than the screen modules | 1 | `NomadSupport.h:233` |
| `k-(archive\|books\|...)\|icongen\|fontgen\|tools/screen\|nomad_status_icons\|nomad_icon_k\|x-people\|people_22` | listed | `LICENSING.md:68`, `THIRD-PARTY-NOTICES.md:23-24`, `brand/README.md:20-21,34`, `docs/security-fixes/6.1-secure-first-run.md:126,281`, `todo-plan.md:335`, `CMakeLists.txt:5`, `filelist.txt:5`, plus code |

Section-word scan (`book|maps?|game|emulator|archive|zim|wiki|kiwix|cookbook|recipe|workshop|
translat|files?|chat|party|watch|readarr|comic|epub|pdf|opds|stl`, case-insensitive) over every
screen file:
- `NomadStatus.cpp`: 27 lines, all the kinds code edited above, plus the Readarr comment.
- `NomadStatus.h`: 2 lines (the enum).
- `NomadMain.*`, `NomadScreen.*`, `NomadSetupScreen.*`: 0.
- `ui*.c/h`: 1 each, the "This file was generated" header ("file").
- `lv_conf.h`: 10, all generic ("file", gradient "maps", "File system").
- `icongen.py`: 1 ("x-*.svg files").
- `fontgen.py`: 1 ("font files").
- `build.sh`: 2 (`files` variable).
- `preview.cpp`: 7, the scan scene.

SquareLine and docs scan: §9. CI scan (`screen|icongen|fontgen|nomad_status|preview|inkscape` in
`.github/`, `tools/*.sh`, `tools/*/run.sh`): 0 relevant hits (2 in `flash-nomad.sh`, "check the
board's screen").

Dead ends:
- The admin page does not use kinds.
- `/api/sd-refresh-totals` has no client.
- The fonts are not subset.
- `x-people` is not Chat.
- `LV_USE_DEMO_MUSIC` is LVGL's demo.
- `NomadMk5Scan.gif` shows no ring.
- `ui_MediaGen` is media generation, not a section.
