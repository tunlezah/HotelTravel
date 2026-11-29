# 07 Translate: removal guide

Baseline commit `ecaa43cd209c3cfedd163482529b4a0f952d3acd`, researched 2026-11-29. (While this
guide was being written, HEAD moved to `c1b1498`, which only adds the research brief: every path
and line number below is identical at both commits. Checked with
`git diff --stat ecaa43c HEAD`.)

Summary:
- **What goes:** the Translate page (`translate.html`), its fetch/IndexedDB loader
  (`assets/nomad-xlate.js`), the PC-side language-pack installer (`translate_packs.py`,
  `translate_pins.json`, `dev/pin_translate.py`, their test), the firmware's `/Translate`
  menu probe and page route, the status screen's "Translate" kind and icon, and every registry
  entry, string and doc line that names it.
- **How big:** 8 files deleted (about 203 KB), 2 generated files regenerated, 19 files edited.
  No firmware header goes, no task, mutex, NVS key or setting goes. Two page routes go.
- **The engine is not in the repository.** It is transformers.js 2.17.2 + onnxruntime-web WASM
  + Helsinki-NLP OPUS-MT models (ONNX), downloaded by the card tools straight onto the card's
  `/Translate` folder. It is **not** Bergamot / Firefox Translations / Marian-in-wasm. There is
  no `/Translate` folder in `SD_Card_Template` (confirmed).
- **Biggest risk:** removing `"translate"` from the firmware's `kMenuPages` array shifts the
  positions of `cookbook`, `workshop` and `chat`, and `NomadUsage.h` saves page counts to
  `/config/usage.json` **by position**. On the first boot of the new firmware, old Translate
  counts become Cookbook counts, Cookbook's become Workshop's, and so on (section 6.4). Every
  guide that shrinks `kMenuPages` (01, 02, 03, 04, 05, 06, 08) hits the same thing; fix it once.
- **Second risk:** the language packs on cards in the field (up to about 3.8 GB for the `world`
  collection) and the IndexedDB copies on every phone that used Translate (about 115 MB per
  direction per phone) are left behind. An interface update cannot delete `/Translate`
  (it is not an interface path), and nothing on a kept page clears the phones' IndexedDB.

---

## 1. What this feature is

**Visitor.** A "Translate" tile in the home screen's **More** card (`menu.html:249`), shown only
when the card has language packs and the admin has not hidden the page. The page
(`/translate` or `/translate.html`) has two language pickers with a swap button, and two modes:

- **Conversation** (default): two people take turns typing; each line goes into a chat log with
  its translation; the log is kept in `localStorage`. Optional "Read aloud" uses the phone's
  own `speechSynthesis` voices (`translate.html:843-864`). There is **no microphone and no
  `SpeechRecognition`** anywhere in the page (searched: `SpeechRecognition`, `getUserMedia`,
  `webkitSpeech`, `microphone`: 0 hits in `SD_Card_Template` outside vendored minified bundles).
- **Text**: two text boxes, either one is the source.

The first use of a pair downloads the models from the card into the phone (progress screen,
resumable), after which translation runs entirely in the phone's browser.

**Admin.** A "Translate" row in the admin panel's **Pages** table (show/hide) (`admin.js:1635`),
a "Translate" bar in Activity (`admin.js:2693`), Translate hidden by default in the template's
`.system-ui.json`. Language packs are installed on a PC with Travel Card Tools, menu item
"Translation languages" (`nomad-tools.py:75-77`) or `translate_packs.py`.

**End to end.**

1. PC: `translate_packs.py` downloads, checking every file against `translate_pins.json`
   (sha256 + size), from `https://unpkg.com/@xenova/transformers@2.17.2/dist/`
   (`transformers.min.js`, `ort-wasm-simd.wasm`, `ort-wasm.wasm`) into `<card>/Translate/runtime/`,
   and from `https://huggingface.co/Xenova/opus-mt-*/resolve/<rev>/` (`config.json`,
   `tokenizer.json`, `tokenizer_config.json`, `generation_config.json`,
   `onnx/encoder_model_quantized.onnx`, `onnx/decoder_model_merged_quantized.onnx`) into
   `<card>/Translate/models/Xenova/<model>/`, and writes `<card>/Translate/manifest.json`
   (`{"version":2,"engine":"transformers.js@2.17.2","names":{...},"packs":[{id, model, from, to,
   bytes, targetPrefix, prefixMap, license:"CC-BY-4.0", source:"Helsinki-NLP OPUS-MT"}]}`;
   v1 cards used `"pairs"`) (`translate_packs.py:47-66, 293-316, 611-626`). 35 models are pinned.
2. Firmware: every 30 s `menuFeaturesRefresh()` opens `/Translate/manifest.json`
   (`menuTranslatePacks()`, `ino:4290-4299`) and reports `"translate":true|false` in `/api/menu`
   (`ino:4313`). `kPageRoutes` serves `/translate` and `/translate.html` (`ino:7350`).
   `pageIndexForFile()` maps `/translate.html` to the `translate` page bit for the hidden-page
   switch and the usage counter (`ino:2530`, `ino:6463-6465`).
3. Phone: `menu.html` shows the tile from `/api/menu` (or, on firmware without `/api/menu`, by
   fetching `/Translate/manifest.json` itself, `menu.html:421-436`).
4. Phone: `translate.html` loads `assets/nomad-xlate.js` (classic script) which **patches
   `window.fetch`**: every request for `/Translate/models/**` or `/Translate/runtime/**` is turned
   into 1 MiB `Range` reads through `GET /media?file=<path>` (the kept `handleRangeRequest`,
   `ino:7738`), stored chunk by chunk in IndexedDB database `nomad-xlate` (stores `chunks`,
   `meta`), and answered from IndexedDB as a synthetic `Response` with its own MIME
   (`nomad-xlate.js:291-329`). Off-origin requests are refused (`:338-362`). Then the page
   `import`s `/Translate/runtime/transformers.min.js` as an ES module
   (`translate.html:272`), configures `env.localModelPath='/Translate/models/'`,
   `wasmPaths='/Translate/runtime/'`, `numThreads=1`, `proxy=false` (no worker), and builds a
   `pipeline('translation', ...)` per model.

**Browser features used** (all inside the two deleted files): `fetch` monkey-patching, ES module
import, WebAssembly (single-threaded SIMD; no `SharedArrayBuffer`, no COOP/COEP), IndexedDB
(`nomad-xlate` v1, stores `chunks`, `meta`), `localStorage` keys `nomad_xlate_pair`,
`nomad_xlate_autospeak`, `nomad_xlate_conversation`, `nomad_xlate_mode`, `sessionStorage` key
`nomadLoadGuard:/translate.html` (the shared load guard), `speechSynthesis` /
`SpeechSynthesisUtterance`, `document.execCommand('copy')` / `navigator.clipboard`,
`AbortController`, `performance.now`. **Not used:** Cache Storage (`useBrowserCache=false`,
`translate.html:285`), service workers, Web Workers, microphone, `SpeechRecognition`.

**Firmware MIME / headers.** Nothing in the firmware exists for the translator alone. There is
no COOP/COEP, no `application/wasm` special case for `/Translate`, no `.onnx` or model `.bin`
MIME, no cache rule for `/Translate` (`nomadCacheFor`, `ino:6530-6542`, names only
`/EmulatorJS/`, `/Gallery/`, `/Files/`), and no Range rule for `/Translate` in `onNotFound`
(`ino:7402-7408`): the page deliberately goes through `/media?file=` instead
(`nomad-xlate.js:6-10`). The `.wasm` MIME lines (`ino:6418`, `ino:6440`) are not used by
Translate at all (its wasm reaches the browser re-wrapped by `nomad-xlate.js` with its own
`Content-Type`), see 3.3.

---

## 2. Inventory

| Path | Action | What | Evidence |
|---|---|---|---|
| `SD_Card_Template/translate.html` | DELETE | the page (1,041 lines, 44,370 B) | read in full |
| `SD_Card_Template/assets/nomad-xlate.js` | DELETE | fetch interceptor + IndexedDB chunk cache (433 lines, 16,119 B) | read in full |
| `tools/card-tools/translate_packs.py` | DELETE | language-pack installer (747 lines) | read in full |
| `tools/card-tools/translate_pins.json` | DELETE | sha256/size pins, 35 models + 3 runtime files | parsed with `python3 -c json.load` |
| `tools/card-tools/dev/pin_translate.py` | DELETE | maintainer's pin writer (not in the zip) | read in full |
| `tools/card-tools/tests/test_translate_pins.py` | DELETE | 10 unit tests of the pins | read in full |
| `tools/card-tools/docs/screens/86-translation-download.png` | DELETE | README screenshot of the job | `README.md:241` (card tools) is its only reference |
| `tools/screen/icons/k-translate.svg` | DELETE | status-screen "Translate" kind icon source | `icongen.py:52-53` picks up every `icons/*.svg` |
| `firmware/JcorpNomadProject/nomad_status_icons.c` | REGENERATE | loses `nomad_icon_k_translate` (`:2119-2144`) | `tools/screen/icongen.py` |
| `SD_Card_Template/Travel-Card-Tools.zip` | REGENERATE | loses 3 entries, 3 entries change | `unzip -l`; `build-zip.sh` |
| `firmware/JcorpNomadProject/JcorpNomadProject.ino` | EDIT | `kMenuPages`, `kMenuPageNames`, `pageIndexForFile`, `menuTranslatePacks`, `/api/menu` key, `kPageRoutes` | `:2470-2471, 2478-2479, 2530, 4290-4299, 4313, 7350` |
| `firmware/JcorpNomadProject/NomadStatus.h` | EDIT | `SK_TRANSLATE`, `STATUS_SEGS` | `:31-34` |
| `firmware/JcorpNomadProject/NomadStatus.cpp` | EDIT | icon declare, `kKinds`, colour, folder map | `:33, 68, 84, 178` |
| `firmware/JcorpNomadProject/NomadGuard.h` | EDIT | comment only | `:373` |
| `firmware/JcorpNomadProject/NomadUsage.h` | EDIT (recommended, shared) | positional `pages` array in `/config/usage.json` | `:25, 104-105, 148-149` |
| `tools/screen/preview/preview.cpp` | EDIT | uses `SK_TRANSLATE` (not in CI, but stops compiling) | `:84` |
| `tools/guardtest/guardtest.cpp` | EDIT | two `/Translate` cases | `:215-216` |
| `SD_Card_Template/menu.html` | EDIT | tile, icon CSS, probe, `TILE_KEYS`, pre-paint list, comments | `:92, 122, 249, 264, 421-436, 1247, 1413, 1429, 1435, 1465, 1483, 1488` |
| `SD_Card_Template/admin.js` | EDIT | `UI_PAGES`, `Usage.NAMES` | `:1635, 2693` |
| `SD_Card_Template/.system-ui.json` | EDIT | `"translate"` in `hiddenPages` | `:1` |
| `tools/card-tools/nomad-tools.py` | EDIT | import + menu entry | `:29, 75-77` |
| `tools/card-tools/nomad_common.py` | EDIT | docstring | `:379-380` |
| `tools/card-tools/README.md` | EDIT | intro, table, section 15, numbering, examples | `:5, 38-39, 226-243, 255, 257, 334-335` |
| `tools/card-tools/docs/screens/02-main-menu.png` | EDIT (re-capture, shared) | screenshot shows "15. Translation languages" | viewed the image |
| `README.md` | EDIT | feature list, setup steps, card layout, formats, tools intro | `:52, 76, 184, 190, 279-281, 305, 311` |
| `docs/INSTALL.md` | EDIT | hidden-pages notes, card-tools notes | `:693-694, 714, 719, 747` |
| `todo.md` | EDIT | section 7 (done item), section 10 defaults | `:167, 246-248` |
| `todo-plan.md` | EDIT | Mac checklist, defaults proposal, decision table | `:440, 603-605, 614, 635` |
| `docs/security-fixes/README.md` | EDIT | open items naming Translate | `:353, 419` (and optionally `:35, 62`) |
| `tools/ui-removed.txt` | EDIT | add 2 paths | file read in full (5 lines) |
| `SD_Card_Template/nomad-icons.js` | KEEP-SHARED | `'swap'` icon (`:39`) is also used by `maps.html:258`; orphan only once guide 01 is done too | grep `data-icon="swap"` |
| `firmware/.../JcorpNomadProject.ino:6418, 6440` | KEEP-SHARED | `.wasm` -> `application/wasm`; `EmulatorJS/data/compression/libunrar.wasm` (guide 04) is served through them, Translate never was | section 3.3 |
| `firmware/.../JcorpNomadProject.ino:7738` `/media` | KEEP-SHARED | the ranged media route; every video/audio player uses it | read `:3326-3420` |
| `tools/card-tools/nomad_common.py` helpers `banner`, `c`, `choose_card`, `hidden_page_note`, `human`, `Progress` | KEEP-SHARED | used by `add_media`, `import_zim`, `map_*`, others | ast import graph (section 13) |
| `master.css`, `theme-boot.js`, `nomad-icons.js`, `theme-manager.js`, `favicon.ico`, `Logo.png` | KEEP-SHARED | loaded by `translate.html:10-14,170` and by every kept page | forward pass |
| `docs/security-fixes/6.2-*.md`, `6.4-*.md`, `6.5-*.md`, `R-ui-redesign-spec.md` | KEEP (historical) | dated plan records; see section 9 | read the cited lines |

---

## 3. Whole files and folders to delete

### 3.1 Files

| Path | Lines | Bytes | Pass D: every reference in the repository |
|---|---|---|---|
| `SD_Card_Template/translate.html` | 1,041 | 44,370 | `ino:2530` (pageIndexForFile), `ino:7350` (kPageRoutes), `menu.html:249` (`href="/translate"`), `translate_packs.py:504-507` (deleted), docs (`6.2-*.md:101,363,615`, `6.4-*.md:63,76,557`). All deleted or edited below. |
| `SD_Card_Template/assets/nomad-xlate.js` | 433 | 16,119 | only `translate.html:23`. `git grep -n 'nomad-xlate\|NomadXlate\|NOMAD_XLATE'` hits nothing else. `nomadCacheFor` treats any `/assets/nomad-*.js` as no-cache by name pattern (`ino:6537-6538`), not by name: no edit. |
| `tools/card-tools/translate_packs.py` | 747 | 31,226 | imported by `nomad-tools.py:29` (edit), `dev/pin_translate.py:41` (deleted), `tests/test_translate_pins.py:17` (deleted). Named in `README.md:334-335` (card tools), `6.2-*.md:623`, `6.4-*.md:16,63,384,444,558`. |
| `tools/card-tools/translate_pins.json` | 1,040 | 34,612 | read by `translate_packs.py:68` and the two deleted dev/test files; named in card-tools `README.md:236`, `6.4-*.md:385,403`, `security-fixes/README.md:62`. |
| `tools/card-tools/dev/pin_translate.py` | 178 | 7,767 | nothing imports it; `dev/` is repo-only (`dev/cardzip.py:53`), so not in the zip. Named in `6.4-*.md:388`. |
| `tools/card-tools/tests/test_translate_pins.py` | 201 | 9,417 | discovered by `run.sh:11` (`unittest discover -s tests`). Proven: with the 4 card-tools files deleted and `nomad-tools.py` edited in a private copy, `python3 -I -m unittest discover -s tests` ran 19 tests, OK (baseline 29: this file held 10). |
| `tools/card-tools/docs/screens/86-translation-download.png` | (PNG) | 59,000 | only card-tools `README.md:241`; in the zip. |
| `tools/screen/icons/k-translate.svg` | (SVG) | 651 | `icongen.py` globs the folder; the generated symbol `nomad_icon_k_translate` is used only at `NomadStatus.cpp:33, 68`. |

Total: 8 files, 203,162 bytes.

### 3.2 Folders

None in the repository. `SD_Card_Template` has **no** `/Translate` folder
(`git ls-files SD_Card_Template | grep -i transl` lists only `translate.html` and
`assets/nomad-xlate.js`). The page expects its packs at `/Translate/manifest.json`,
`/Translate/runtime/` and `/Translate/models/<owner>/<model>/` on the card, written only by
`translate_packs.py`. No other file in the template is translator-only: searched for
`wasm|onnx|tokenizer|vocab|lex|shortlist|bergamot|marian` across `git ls-files SD_Card_Template`;
the only wasm-bearing files are `EmulatorJS/**` (guide 04), `assets/xzwasm.min.js` (guide 02,
wasm inline as base64) and `assets/pdf.worker.min.js` (guide 05, a false hit on
`wasmallhiragana`).

### 3.3 Things that looked deletable and must stay (Pass E)

- **`.wasm` MIME** (`ino:6418` in `mimeForPath`, `ino:6440` in `getMimeType`). Translate never
  depended on them: its runtime is fetched via `/media?file=` and re-wrapped by
  `nomad-xlate.js:291-329`. Kept pages that need `.wasm`: none (checked `movies.html`,
  `shows.html`, `music.html`, `songs.html`, `playlist.html`, `queue.html`, `gallery.html`,
  `menu.html`, `admin.html`/`admin.js`, `filebrowser.html`, `assets/nomad-cast.js`: no `wasm`).
  The remaining user is `EmulatorJS/data/compression/libunrar.wasm` (guide 04). So: not this
  guide's to remove. Once 04 is done, the two lines are dead and can go (owner of that call:
  guide 04 or the final integration pass). Leaving them is harmless.
- **`/media` and `handleRangeRequest`**: core video/audio route. Untouched.
- **`nomad-icons.js:39` `'swap'`**: used by `maps.html:258` too. Delete only after guide 01;
  no other user (`git grep -n "data-icon=\"swap\"\|icon('swap'"`).
- **`nomad_common.hidden_page_note` / `page_hidden`**: used by `add_media.py:588`,
  `import_zim.py:125`, `map_build.py:497`, `map_packs.py:312`, `map_tiles.py:391`.
- **pip requirements**: the translator uses only the standard library (`translate_packs.py:31-45`;
  ast check: `argparse, hashlib, json, os, pathlib, re, shutil, sys, textwrap, urllib.*`).
  Nothing in `requirements.txt` / `requirements.lock` / `tests/test_requirements_lock.py` is
  translator-only. **No edit** to those three files.

---

## 4. Edits, file by file

Order: card tools first (self-contained, tests prove it), then the web interface, then firmware,
then generated files, then docs. The tree builds after each file group.

### 4.1 `tools/card-tools/nomad-tools.py`

- `:29` delete `import translate_packs`.
- `:75-77` delete the menu entry:
  ```python
      ("Translation languages",
       "Language packs for the Translate page. Most work both ways.",
       translate_packs.run),
  ```
  The menu numbers are computed (`enumerate(MENU, 1)`, `:106`), so "Format a card" becomes 15
  by itself. Verified in a private copy (section 3.1).

### 4.2 `tools/card-tools/nomad_common.py`

- `:379-380` docstring of `page_hidden`: "The card template ships Games, Maps, Archive, Chat,
  Translate, Cookbook and Workshop hidden" -> drop "Translate, " (and whatever other guides drop;
  after all eight guides the sentence has nothing left to list: reword to "Pages the admin hides
  are invisible until switched on."). Comment only; behaviour unchanged.

### 4.3 `tools/card-tools/README.md`

- `:5` "gets maps and translation packs onto the card" -> drop "and translation packs" (shared
  sentence with guide 01).
- `:38` delete the table row `| **Translation** | [Translation languages](#15-translation-languages) |`.
- `:39` `[Format a card](#16-format-a-card)` -> `(#15-format-a-card)`.
- `:226-241` delete the whole "### 15. Translation languages" section, including the image line
  `:241`.
- `:243` `### 16. Format a card` -> `### 15. Format a card`. (Other guides also renumber; the
  implementer should renumber once at the end so headings run 1..N with no gaps, and fix every
  `#NN-` anchor in `:30-39`.)
- `:255` "Maps and languages can go on any time." -> drop "and languages" (with guide 01: delete
  the sentence).
- `:257` "Games, Maps, Archive, Chat, Translate, Cookbook and Workshop" -> drop "Translate".
- `:334-335` delete the two `translate_packs.py` example lines.

### 4.4 `tools/card-tools/docs/screens/02-main-menu.png`

Shows "15. Translation languages" (and the map and ZIM jobs). Re-capture after all card-tools
guides are done (it already says "Nomad Card Tools", so it is stale anyway). Shared with 01, 02,
04. It is in the zip.

### 4.5 `SD_Card_Template/Travel-Card-Tools.zip` (REGENERATE)

After 4.1 to 4.4 and the deletions: `bash tools/card-tools/build-zip.sh`, then
`bash tools/card-tools/check-zip.sh` must pass. Entries that leave the zip (verified with
`unzip -l`): `Travel-Card-Tools/translate_packs.py`, `Travel-Card-Tools/translate_pins.json`,
`Travel-Card-Tools/docs/screens/86-translation-download.png` (72 -> 69 files, before other
guides). Entries that change: `nomad-tools.py`, `nomad_common.py`, `README.md`, and
`docs/screens/02-main-menu.png` if re-captured. `dev/pin_translate.py` and the test are not in
the zip (`dev/cardzip.py:53`). Rebuild the zip **once**, after all card-tools guides.

### 4.6 `SD_Card_Template/admin.js`

- `:1634-1635` `UI_PAGES`: remove `['translate','Translate'],` from
  ```js
    ['chat',    'Chat'],    ['translate','Translate'],
  ```
  (guide 03 removes `chat` from the same line). `DL_PAGES`/`UL_PAGES` (`:1641-1642`) don't name
  translate. The Pages table is drawn from `UI_PAGES` (`:1690`) and `savePerms()` rebuilds
  `hiddenPages` from the drawn rows (`:1714-1716`), so a saved `"translate"` disappears from
  `/.system-ui.json` the next time the admin saves Pages.
- `:2693` `Usage.NAMES`: remove `translate: 'Translate', `. Display falls back to the raw key
  (`:2721`, `this.NAMES[k] || k`), so an old firmware still reporting `translate` is harmless.

### 4.7 `SD_Card_Template/.system-ui.json`

`:1` remove `"translate",` from `hiddenPages`. (Guides 01-04, 08 remove the others; after all,
`"hiddenPages":[]`.) Not an interface file in updates (`/.system-` is refused by
`ui-manifest.py:96`), so existing cards keep theirs; harmless, see 7.

### 4.8 `SD_Card_Template/menu.html`

All translate-specific; several lines are shared with guides 01, 02, 04, 08 (the optional-tile
machinery). If every optional tile goes, the whole `TILE_KEYS` / `probe*` / `/api/menu` /
More-card machinery becomes dead; that is a whole-page decision for the integration pass. The
translate-only edits:

- `:92` comment "More: Archive, Translate, Cookbook and Chat" -> drop "Translate".
- `:122` delete the `.ic-lang { ... }` rule (only user is the tile at `:249`; `git grep ic-lang`
  = 2 hits, both here).
- `:249` delete the `<a class="tile" href="/translate" data-bucket="Translate" ...>` line.
- `:264` pre-paint `optional` map: remove `translate: 1, `.
- `:421-436` delete the comment and `async function probeTranslate() {...}`.
- `:1247` comment "so "maps" or "translate" opens one" -> e.g. "so "movies" opens one".
- `:1413` `TILE_KEYS`: remove `'translate', `.
- `:1429` `applyTileStates`: remove `set('Translate', 'translate');`.
- `:1435` comment "More: Archive, Translate, Cookbook and Chat" -> drop "Translate".
- `:1465` comment "for all six" and `:1483` "the six separate checks" -> the new count.
- `:1488` delete `withTimeout(probeTranslate(), 4000),`. **This array must stay in `TILE_KEYS`
  order** (`:1483` says so; `fold()` at `:1507-1513` maps results by index), so remove the
  `TILE_KEYS` entry and this line together.

Search (`performSearch`, `BUCKETS` at `:284`, `BUCKET_ORDER` at `:1246`) does not include
Translate; the page shortcut search (`pageShortcuts`, `:1248-1253`) reads the tiles, so deleting
the tile removes it from search. Phones' cached `nomadMenuTiles.v1` may hold a stale
`"translate"` key: unused once no tile has that bucket (`:265-270` iterates tiles), harmless.

### 4.9 `firmware/JcorpNomadProject/JcorpNomadProject.ino`

1. `:2470-2471` `kMenuPages`: remove `"translate", `.
   `:2478-2479` `kMenuPageNames`: remove `"Translate", `. **The two arrays are parallel**
   (`sendPageOff` indexes `kMenuPageNames` with a `kMenuPages` index, `:2542`): remove the same
   position from both, in the same commit. Bits are recomputed from JSON at runtime
   (`refreshUiFlags`, `:2504-2518`), so the masks themselves need no migration. See 6.4 for
   `NomadUsage.h`.
2. `:2530` `pageIndexForFile`: remove `{ "/translate.html", "translate" }, ` from
   ```cpp
       { "/archive.html", "archive" }, { "/translate.html", "translate" }, { "/cookbook.html", "cookbook" },
   ```
3. `:4290-4299` delete `static bool menuTranslatePacks() { ... }` (sole caller `:4313`).
4. `:4313` delete
   ```cpp
                      ",\"translate\":" + (menuTranslatePacks() ? "true" : "false") +
   ```
   The JSON stays valid (each line starts with its own comma). The route `/api/menu` stays.
5. `:7350` `kPageRoutes`: delete `{ "translate",   "/translate.html" },`. This removes two
   registrations, `GET /translate.html` and `GET /translate`.

No other line in the `.ino` is translator-specific (`ino:4387` "translation unit" is a C++
comment, unrelated). No folder list (`:5851`, `:6180` buckets) names Translate.

### 4.10 `firmware/JcorpNomadProject/NomadStatus.h`

`:31-32` remove `SK_TRANSLATE, ` from `enum StatusKind`; `:34` `#define STATUS_SEGS 13` -> `12`
(the comment and `ino:5235` require `STATUS_SEGS == SK_COUNT`). Each further guide that removes a
kind (01 Maps, 02 Archive, 04 Games, 05 Books, 06 Files, 08 Cookbook/Workshop) lowers both again.

### 4.11 `firmware/JcorpNomadProject/NomadStatus.cpp`

- `:33` delete `LV_IMG_DECLARE(nomad_icon_k_translate);`
- `:68` delete `{ "Translate", &nomad_icon_k_translate },` from `kKinds`.
- `:84` delete `0x748ffc,   // Translate indigo` from `s_kindColor`.
  Both arrays are sized `[SK_COUNT]` and indexed by kind: the entries must stay in enum order.
- `:178` remove `{ "Translate", SK_TRANSLATE }, ` from `statusKindForFolder`'s map. A
  `/Translate` folder on an old card then counts as "Other" in the scan ring
  (`return SK_OTHER`, `:182`), which is correct: it still takes space.

### 4.12 `firmware/JcorpNomadProject/nomad_status_icons.c` (REGENERATE)

`python3 tools/screen/icongen.py firmware/JcorpNomadProject/nomad_status_icons.c` after deleting
`k-translate.svg`. Needs Inkscape (`icongen.py:30`). Expected diff: exactly the block
`:2119-2145` (`nomad_icon_k_translate_map[]` and `nomad_icon_k_translate`, 576 B of flash)
disappears. If the local Inkscape renders other icons differently, the diff will be larger: see
section 12, question Q3.

### 4.13 `firmware/JcorpNomadProject/NomadGuard.h`

`:373` comment "media folders, Archive (and its .nomad-zim index), Translate, Maps," -> drop
"Translate, ". No code in the guard names Translate: `/Translate` was admin-only through the
generic "everything else" class (`:377-388`), which stays.

### 4.14 `firmware/JcorpNomadProject/NomadUsage.h` (recommended; shared with every guide that shrinks `kMenuPages`)

`USAGE_PAGES` is `sizeof(kMenuPages)` (`:25`). The file save writes `pages` as a **positional
array** (`:104-105`) and the load reads it back by position (`:148-149`). Removing `translate`
(index 9) silently moves counts: old index 9 (Translate) -> Cookbook, 10 (Cookbook) -> Workshop,
11 (Workshop) -> Chat; old 12 (Chat) is dropped. Proposed fix, once for all guides: save
`pages` as an object keyed by page name (as the API view already does, `:113-114`), and on load
accept both: if `d["pages"]` is an object, read by `kMenuPages[i]`; if it is an array, map it
through the **old** 13-name list (`movies, shows, music, books, gallery, files, games, maps,
archive, translate, cookbook, workshop, chat`) and keep only the names still present. If the
owner doesn't care about Activity history, the alternative is to drop array-form `pages` on load
(counts restart). Either way, say so in the release notes.

### 4.15 `tools/screen/preview/preview.cpp`

`:84-85` (desktop preview, not in CI; `build.sh` compiles `NomadStatus.cpp`):
```cpp
    m.segN = 12; m.seg[8] = { SK_TRANSLATE, 3900 }; m.seg[9] = { SK_WORKSHOP, 2500 };
    m.seg[10] = { SK_FILES, 60 }; m.seg[11] = { SK_COOKBOOK, 6 };
```
->
```cpp
    m.segN = 11; m.seg[8] = { SK_WORKSHOP, 2500 };
    m.seg[9] = { SK_FILES, 60 }; m.seg[10] = { SK_COOKBOOK, 6 };
```
(Guides 01, 02, 04, 05, 08 remove the other kinds used here; rewrite the scene once at the end.)

### 4.16 `tools/guardtest/guardtest.cpp`

`:215-216`
```cpp
  T(guest("/Translate/runtime/ort-wasm-simd.wasm") == NW_ADMIN);
  T(guest("/Translate/manifest.json", NV_SAVE) == NW_ADMIN);
```
They still pass after the removal (the guard has no Translate code), but the block is "trusted
metadata: files the firmware, pages or card tools act on" (`:206`) and nothing acts on
`/Translate` any more. Delete both lines. Optional: keep one generic case for a `.wasm` file in
a non-visitor root folder, e.g. `T(guest("/Movies/x.wasm") == NW_ADMIN);`, so the "a `.wasm`
outside the interface needs an admin" property (6.2 doc `:380`) stays tested.

### 4.17 `tools/ui-removed.txt`

Append (cumulative list, `:1-4`):
```
/assets/nomad-xlate.js
/translate.html
```
(`--previous` already removes them when the previous release listed them; the explicit lines
cover cards that skipped a release.) Both are interface paths (`ui-manifest.py:102`).

### 4.18 Docs: see section 9.

---

## 5. Shared touchpoints

| Registry | Exact entry | Line | Also holds |
|---|---|---|---|
| firmware `kMenuPages` | `"translate"` | `ino:2471` | every section (01-08) |
| firmware `kMenuPageNames` | `"Translate"` | `ino:2479` | same, parallel array |
| firmware `pageIndexForFile` files table | `{ "/translate.html", "translate" }` | `ino:2530` | 01, 02, 03, 04, 05, 06, 08 |
| firmware `/api/menu` JSON | `",\"translate\":"...` | `ino:4313` | archive (02), games (04), maps (01), cookbook/workshop (08) |
| firmware `kPageRoutes` | `{ "translate", "/translate.html" }` | `ino:7350` | most sections |
| `NomadUsage.h` usage counters | via `kMenuPages` (positional file format) | `NomadUsage.h:25,104,148` | all |
| status kinds `StatusKind` / `STATUS_SEGS` | `SK_TRANSLATE`, 13 | `NomadStatus.h:32,34` | 01, 02, 04, 05, 06, 08 |
| `NomadStatus.cpp` `kKinds`, `s_kindColor`, folder map | Translate rows | `:68, 84, 178` | same |
| generated icons | `nomad_icon_k_translate` | `nomad_status_icons.c:2119-2144` | k-maps, k-archive, k-games, k-books, k-files, k-cookbook, k-workshop |
| guard comment | "Translate," | `NomadGuard.h:373` | 01, 02, 08 |
| `admin.js` `UI_PAGES` | `['translate','Translate']` | `:1635` | all |
| `admin.js` `Usage.NAMES` | `translate: 'Translate'` | `:2693` | all |
| `.system-ui.json` `hiddenPages` | `"translate"` | `:1` | 01, 02, 03, 04, 08 |
| `menu.html` More card tiles | Translate tile | `:249` | Archive (02), Cookbook (08), Chat (03) |
| `menu.html` `TILE_KEYS`, pre-paint `optional`, `applyTileStates`, fallback probes | `'translate'` | `:1413, 264, 1429, 1488` | 01, 02, 04, 08 |
| `nomad-icons.js` | `'swap'` | `:39` | 01 (maps.html:258) |
| card-tools menu `MENU` | "Translation languages" | `nomad-tools.py:75-77` | 01, 02, 04 |
| card-tools zip | 3 entries | `Travel-Card-Tools.zip` | 01, 02, 04 |
| `nomad_common.page_hidden` docstring | "Translate" | `:379-380` | 01, 02, 03, 04, 08 |
| guardtest trusted-metadata block | `/Translate/...` | `guardtest.cpp:215-216` | 01 (`/Maps/x/manifest.json`), 08 (`/Workshop/x.md`), 02, 04, 05, 03 |
| `ui-removed.txt` | two new lines | end of file | all |
| `preview.cpp` scan scene | `SK_TRANSLATE` | `:84` | 01, 02, 04, 05, 08 |

---

## 6. Firmware impact

### 6.1 Routes removed

| Method | Path | Handler | Line |
|---|---|---|---|
| GET | `/translate.html` | `kPageRoutes` lambda -> `serveProtectedFile` | `ino:7350` (registered in the loop `:7361-7373`) |
| GET | `/translate` | same | same |

Route kept, payload shrinks: `GET /api/menu` loses `"translate"` (`ino:4313`). After removal,
`/translate` falls to `onNotFound` and gets `/index.html` (`ino:7451-7453`; `appleindex.html` for
Apple user agents in hotspot mode, `:7445-7449`); `/translate.html`, if the file is still on the
card, is served as a plain file by `onNotFound` (`:7409-7440`), otherwise not found.

### 6.2 Tasks, timers, mutexes, buffers, NVS, settings

None owned by Translate. The only recurring work is `menuTranslatePacks()` inside
`menuFeaturesRefresh()` (from `nomadMenuTick()` in `loop()`, every 30 s, under `sdMutex`):
one `SD_MMC.open` + `deserializeJson` of `/Translate/manifest.json` into a heap `JsonDocument`
(no size cap; flagged in `6.2-*.md:102,576` and `security-fixes/README.md:353`). Removing it
removes one SD open and an unbounded JSON parse every 30 s. No NVS keys, no `settings` fields,
no PSRAM buffers, no boot-time work.

### 6.3 Files the firmware reads on the card

`/Translate/manifest.json` (read only, `ino:4291`). Nothing written. `/.system-ui.json` may
name `translate` in `hiddenPages` (kept verbatim by `uiConfigBuild`, `ino:2569-2573`; ignored by
`pageBit`, which returns 0 for unknown keys, `ino:2480-2483`). `/config/usage.json` holds
positional page counts (6.4).

### 6.4 Calls in both directions / compile consequences

- Kept firmware -> Translate: `menuFeaturesRefresh` -> `menuTranslatePacks` (deleted together).
- Translate -> kept firmware: `menuTranslatePacks` uses `SD_MMC`, `JsonDocument`: both used
  everywhere. Nothing becomes dead.
- `kMenuPages` shrink: `USAGE_PAGES`, `pageBit`, `pageIndexForFile`, `sendPageOff`, the masks:
  all compute from the array size, compile fine. **Data risk:** `/config/usage.json`
  positional `pages` (4.14).
- `SK_TRANSLATE` removal: `SK_FILES`, `SK_OTHER`, `SK_COUNT` renumber. `StatusMsg` is passed by
  value through `lvglSendStatusMsg` within one firmware image (not persisted, not on the wire),
  so renumbering is safe. `kKinds` / `s_kindColor` are `[SK_COUNT]` initialiser lists: a
  missed row is a compile error only if there are too many; too few compiles silently with a
  zeroed tail (wrong icon/colour), so count them.
- No header include changes. Flash saved: about 576 B of icon data plus a few hundred bytes of
  code and strings.

---

## 7. Units and cards already in the field

| What the updated unit meets | What happens | What to do |
|---|---|---|
| `/translate.html`, `/assets/nomad-xlate.js` on the card | deleted by the interface update when the previous signed list named them (`--previous`), and by `ui-removed.txt` lines (4.17) otherwise | 2 removes against the 512 limit |
| `/Translate/` (runtime ~20 MB + models ~115 MB each; `world` ~3.8 GB) | **cannot** be removed by an interface update: `ui-manifest.py` refuses non-interface paths in removes (`path_problem`, `:102`, mirrored by `nomadUiPathOk`) | It is the person's content. Release note: "Translate is gone; delete the `/Translate` folder to get the space back", via the admin file browser (kept) or a PC. Whether the admin file browser deletes a non-empty folder: UNVERIFIED. The status ring shows it as "Other". |
| `/.system-ui.json` with `"translate"` in `hiddenPages` | harmless (ignored); dropped on the admin's next Pages save (4.6) | nothing |
| `/config/usage.json` positional `pages` | counts shift by one from index 9 | 4.14 |
| bookmarks to `/translate` | land on the landing page (6.1) | nothing |
| phones: IndexedDB `nomad-xlate` (stores `chunks`, `meta`), about 115 MB per direction per pair used | orphaned on every phone that used Translate; same origin as the kept pages, so only Travel's own pages can clear it | **Optional module:** a one-time cleanup in a kept page (e.g. `menu.html`): `try { indexedDB.deleteDatabase('nomad-xlate'); } catch (e) {}` guarded by a `localStorage` flag, plus removing the `localStorage` keys below. Skip it and the space stays used until the person clears site data. Note: hostnames differ (`192.168.4.1`, `traveller.lan`, `traveller.local`, the router IP), each is its own origin, and the cleanup only runs on the origin the phone visits. |
| phones: `localStorage` `nomad_xlate_pair`, `nomad_xlate_autospeak`, `nomad_xlate_conversation` (up to 80 messages, the people's own words), `nomad_xlate_mode` | orphaned | same optional module: `localStorage.removeItem(...)` for the four keys. The conversation log is private text; worth clearing. |
| phones: `sessionStorage` `nomadLoadGuard:/translate.html` | dies with the tab | nothing |
| phones: cached `menu.html` / `nomadMenuTiles.v1` with `translate` | `menu.html` is no-cache (`nomadCacheFor`), re-fetched; stale key ignored | nothing |
| service worker, Cache Storage | Translate registered none and used none | nothing |
| older menu.html with new firmware | `/api/menu` lacks `translate` -> `null` -> treated unknown, retried 5 x 5 s (`menu.html:1522-1526`), tile stays hidden | harmless |
| new menu.html with old firmware | extra `translate` key ignored | harmless |
| Travel-Card-Tools.zip on the card | updated by the interface update (it is a root interface file) | nothing extra |

Removes this guide adds to the update list: **2** (`/translate.html`, `/assets/nomad-xlate.js`).

---

## 8. Tests

- **Delete:** `tools/card-tools/tests/test_translate_pins.py` (10 tests: `FetchTest` 4,
  `PinnedDownloadsTest` 5, `ShippedPinsTest` 1). Proven the rest of the card-tools suite passes
  without it (19 tests, OK, in a private copy).
- **Edit:** `tools/guardtest/guardtest.cpp:215-216` (4.16). `tools/card-tools/check-zip.sh` will
  fail until the zip is rebuilt (4.5); that is expected and is the check.
- **Not affected (checked, no mention):** `tools/pagetest/*` (incl. `links_test.mjs`,
  `check_pages.py`: the latter walks every `.html`/`.js` but checks only pdf.js/ePub/CSP rules,
  `check_pages.py:1-17, 37-42`), `tools/webtest`, `tools/setuptest`, `tools/authtest`,
  `tools/uitest`, `tools/fwtest`, `tools/updatecfg`, `tools/casttest`, `tools/zimtest`,
  `tools/release`, `.github/workflows/firmware.yml`, `tools/card-tools/tests/test_requirements_lock.py`.
- **Worth adding (so it can't come back):** in `tools/card-tools/run.sh` or a small CI step,
  fail if `git ls-files | grep -iE 'translate|xlate'` returns anything besides justified
  exceptions, or (simpler) add `translate`/`xlate` to the proof list of section 10 as a CI grep.

---

## 9. Documentation and strings

User-visible strings live only in the deleted files, except:

| Path:line | Text | Action |
|---|---|---|
| `README.md:52` | "install only hash-pinned Python libraries and translation models" | -> "install only hash-pinned Python libraries" |
| `README.md:76` | "**Offline Translation:** in-browser translation ... conversation mode ..." | delete the bullet |
| `README.md:184` | "(ZIMs, Maps and Translate packs get prepared ...)" | drop "and Translate packs" (01/02 drop the rest) |
| `README.md:190` | "(Games, Maps, Archive, Translate, Cookbook, Workshop and Chat start hidden, ...)" | drop "Translate" |
| `README.md:279-281` | `/Translate` / `manifest.json` / "(language packs, ...)" in the card layout | delete the 3 lines and the blank line after |
| `README.md:305` | "**Translation:** language packs installed into `/Translate` ..." | delete |
| `README.md:311` | "ZIM archives, maps and translation packs" | drop "and translation packs" |
| `docs/INSTALL.md:693-694` | "Games, Maps, Archive, Translate, Cookbook, Workshop and Chat start hidden" | drop "Translate" |
| `docs/INSTALL.md:714` | "ZIM archives, maps and translation packs need preparing" | drop "and translation packs" |
| `docs/INSTALL.md:719` | "adds maps and translation packs" | drop "and translation packs" |
| `docs/INSTALL.md:747` | "Games, Maps, Archive, Translate, Cookbook, Workshop and Chat start hidden" | drop "Translate" |
| `tools/card-tools/README.md` | `:5, 38-39, 226-243, 255, 257, 334-335` | see 4.3 |
| `todo.md:167` | done item: "Korean, Polish and Turkish translate into English only;" | delete that clause (checked item, history) |
| `todo.md:246-248` | "Archive, Translate, ... start hidden ... Translate and Maps, for example, may matter more abroad" | drop "Translate"; delete the "Translate and Maps ..." sentence (with 01) |
| `todo-plan.md:440` | "map builds and translations work" | drop "and translations" (with 01: "map builds") |
| `todo-plan.md:603-605` | defaults proposal "**Show** Translate, Maps and Archive" | drop Translate (with 01, 02 the bullet goes) |
| `todo-plan.md:614` | "`nomad_common.py:379-380`" | still valid as a pointer; update after 4.2 |
| `todo-plan.md:635` | "Default pages | Show Translate, Maps, Archive and Games" | drop Translate |
| `docs/security-fixes/README.md:353` | "**Size caps** for `/Translate/manifest.json` and `/.chat/log.jsonl`." | open item: drop the Translate half (guide 03 the chat half) |
| `docs/security-fixes/README.md:419` | "**Translation models** already on a card aren't re-hashed ..." | open item: delete |
| `docs/security-fixes/README.md:35, 62` | "pinned translation downloads", "`translate_pins.json` is complete (35 models ...)" | historical status log: leave, or append "(removed 2026-xx with Translate)" |
| `docs/security-fixes/6.2-guest-write-policy.md:101-102, 123, 363, 380, 466, 576, 615, 623, 632` | Translate paths in the write-policy plan | historical plan, leave (optionally one note at top) |
| `docs/security-fixes/6.4-zim-archives-and-card-tools.md:5, 16, 63, 76, 384-388, 403, 444, 489, 546, 557-558, 575` | S8 poisoned translation runtime, pins | historical, leave |
| `docs/security-fixes/6.5-wifi-mode-hardening.md:501` | "..., Translate;" in a test list | historical, leave |
| `docs/security-fixes/R-ui-redesign-spec.md:105` | "(Archive, Translate, Cookbook and Chat) get no card" | historical spec, leave |
| `THIRD-PARTY-NOTICES.md` | **no entry exists** for transformers.js (Apache-2.0), onnxruntime-web (MIT) or the OPUS-MT models (CC-BY-4.0): they were never in the repository (downloaded to cards). `:92` "Simcox translation (1865)" is the Iliad, unrelated. | nothing to remove |
| `LICENSING.md` | no translation entry (grep: 0 hits) | nothing |
| `tools/release/site/*.html`, `brand/*` | no mention (`brand/travel-poster.svg:9` is an SVG `transform="translate(...)"`) | nothing |
| Code comments that become false | `NomadGuard.h:373`, `nomad_common.py:379-380`, `menu.html:92, 1247, 1435, 1465, 1483` | 4.2, 4.8, 4.13 |

---

## 10. Proof of removal

Run from the repository root after the work. Each must print nothing, except where stated.

```sh
# files
git ls-files | grep -iE 'translat|xlate'                                 # nothing
test ! -e SD_Card_Template/Translate && echo ok                          # ok

# identifiers and paths
git grep -n -iE 'xlate|NomadXlate|nomad-xlate|menuTranslatePacks|SK_TRANSLATE|k_translate|k-translate|translate_packs|translate_pins|pin_translate|probeTranslate|ic-lang' -- ':!docs/security-fixes' ':!docs/media-only-cleanup'
git grep -n -E '/Translate\b|"translate"|'"'"'translate'"'"'|Translate' -- ':!docs/security-fixes' ':!docs/media-only-cleanup' ':!*.min.js' ':!*.mjs' ':!SD_Card_Template/EmulatorJS' ':!*.zim'
#   expected exceptions: none. (CSS "translate(" / "translateX/Y" in .css/.html and
#   brand/travel-poster.svg are not matched by these patterns because they are lower-case
#   with "(": re-check any hit by eye.)
git grep -n -iE 'translation' -- ':!docs/security-fixes' ':!docs/media-only-cleanup' ':!*.min.js' ':!*.mjs' ':!SD_Card_Template/EmulatorJS' ':!*.zim' ':!firmware/JcorpNomadProject/src/zstd'
#   expected exceptions: THIRD-PARTY-NOTICES.md:92 (Iliad, Simcox translation);
#   firmware/JcorpNomadProject/JcorpNomadProject.ino "translation unit" comment (C++ term).
git grep -n -iE 'huggingface|unpkg|xenova|opus-mt|onnx|transformers\.min|ort-wasm|language pack' -- ':!docs/security-fixes' ':!docs/media-only-cleanup'

# card tools zip
unzip -l SD_Card_Template/Travel-Card-Tools.zip | grep -iE 'transl|pin_'  # nothing
bash tools/card-tools/run.sh                                               # passes (zip check + unit tests)

# firmware and suites
bash tools/guardtest/run.sh                                                # passes
tools/build.sh   # both boards build, app fits the 3 MB slot
grep -c 'nomad_icon_k_' firmware/JcorpNomadProject/nomad_status_icons.c   # one fewer pair than before
python3 -c "import re;h=open('firmware/JcorpNomadProject/NomadStatus.h').read();print(re.search(r'STATUS_SEGS (\d+)',h).group(1))"  # equals the number of SK_ kinds before SK_COUNT

# interface update list
grep -nE '^/(translate\.html|assets/nomad-xlate\.js)$' tools/ui-removed.txt  # exactly 2 lines
```

On a device: `curl -s http://<unit>/api/menu` has no `translate` key; `/translate` returns the
landing page; the admin's Pages table and Activity have no Translate row; the home screen has
no Translate tile with a `/Translate/manifest.json` present on the card; the scan ring files a
`/Translate` folder under Other.

---

## 11. Order of work, and what depends on other guides

1. Card tools: delete the 4 translator files and the screenshot; edit `nomad-tools.py`,
   `nomad_common.py`, card-tools `README.md`; run `python3 -I -m unittest discover -s
   tools/card-tools/tests`. Rebuild the zip **once**, after guides 01, 02, 04 have also changed
   card tools (otherwise it is rebuilt several times; harmless but noisy).
2. Web: delete `translate.html`, `assets/nomad-xlate.js`; edit `menu.html`, `admin.js`,
   `.system-ui.json`; add the 2 lines to `ui-removed.txt`.
3. Firmware: `.ino` (5 edits), `NomadStatus.h/.cpp`, `NomadGuard.h` comment; delete
   `k-translate.svg`; regenerate `nomad_status_icons.c`; fix `preview.cpp`; edit `guardtest.cpp`;
   build both boards; run guardtest.
4. `NomadUsage.h` format fix (4.14): do it **once**, before or with the first guide that shrinks
   `kMenuPages`. All of 01-08 depend on it.
5. Docs (section 9).

Dependencies on other guides: `kMenuPages`/`kMenuPageNames`/`pageIndexForFile`/`kPageRoutes`,
the status kinds, `menu.html` optional-tile machinery, `UI_PAGES`, `.system-ui.json`, the
card-tools menu, zip and README numbering are all shared (section 5); edits are line-local and
merge cleanly, but `STATUS_SEGS`, the `menu.html` counts ("six"), the card-tools README
numbering and the preview scene should be finalised once at the end. The `'swap'` icon goes
after 01; the `.wasm` MIME lines after 04 (3.3).

---

## 12. Risks, unknowns and questions for the owner

1. **Usage history shift** (4.14, 6.4). Q1: keep Activity's all-time page counts across the
   update (format migration) or let them restart?
2. **Phones keep ~115 MB+ per pair in IndexedDB, and the conversation log in `localStorage`.**
   Q2: add the optional one-time cleanup to `menu.html` (7)? It is about six lines; without it,
   phones that used Translate keep the data until site data is cleared.
3. **Icon regeneration needs Inkscape** and may re-render other icons differently. Q3: accept a
   larger regenerated diff, or allow removing exactly the `nomad_icon_k_translate` block
   (identical to what the generator would emit with the same Inkscape, since it emits one block
   per sorted SVG)? The brief says never hand-edit generated files; this is the owner's call.
4. **Language packs on cards** (up to ~3.8 GB) stay behind and can't be removed by an update.
   Release-note wording needed. Whether the admin file browser can delete a non-empty
   `/Translate` folder in one go is UNVERIFIED.
5. **Brief corrections:** the engine is transformers.js/onnxruntime + OPUS-MT, not Bergamot;
   there is no microphone or `SpeechRecognition` use; there are no translator-specific MIME
   types, headers, COOP/COEP or cache lifetimes in the firmware; `NomadUsage.h` and
   `NomadSupport.h` do not name Translate (`NomadSupport.h` has no relation at all;
   `NomadUsage.h` is affected only through `kMenuPages`); `THIRD-PARTY-NOTICES.md` and
   `LICENSING.md` have **no** translation notices to remove; no pip requirement is
   translator-only.
6. If the owner later wanted Translate back as an *online* feature (the router gives internet),
   none of this code would be reused: it is built around being offline.

---

## 13. Search log

Commands run with `git grep` / `grep` on the baseline tree (hit counts are files unless noted).

| Pattern | Scope | Result |
|---|---|---|
| `-i 'translat\|xlate\|bergamot\|marian\|opus-mt'` | whole repo | 63 files; triaged: CSS `translate(`/`translateX` in template pages and vendor bundles, EmulatorJS licences/bundles, `.zim`, zstd comments = false hits; real hits are every file in section 2 |
| `-i 'translat\|xlate\|wasm\|onnx\|\.bin"\|Cross-Origin\|COOP\|COEP\|SharedArray'` | firmware | `.ino:2272` (reserve.bin, unrelated), `2471, 2479, 2530, 4290-4313, 4387(false), 6418, 6440, 7289(comment), 7350, 7405(Maps .bin)`, `NomadGuard.h:373`, `NomadStatus.*`, icons |
| `-i 'translat\|xlate'` | `tools/{guardtest,fwtest,pagetest,webtest,setuptest,authtest,uitest,updatecfg,casttest,zimtest,release,screen}`, `tools/*.sh`, `tools/*.py`, `.github` | `guardtest.cpp:215-216`, `preview.cpp:84` only |
| `'Translate\|/translate\|xlate\|Translat'` (case-sensitive) | template html/js/css/json except the two deleted files, menu.html, admin.js, .system-ui.json, minified | 0 |
| `'kPageRoutes\|UI_PAGES\|kMenuPages\|nomad-load-guard\|hiddenPages\|api/menu'` | tools, .github | only `visitor_writes_test.mjs:55,71` (generic `hiddenPages: []`) |
| `kMenuPages\|kMenuPageNames\|pageIndexForFile\|g_hiddenMask\|statusKindForFolder\|SK_COUNT\|STATUS_SEGS` | firmware + tools | found `NomadUsage.h:25,114` dependency (the usage risk) |
| `-i 'huggingface\|unpkg\|xenova\|opus-mt\|helsinki\|onnx\|transformers\.js\|transformers@\|onnxruntime\|ort-wasm'` | repo minus the deleted files | only `6.2-*.md`, `6.4-*.md`, `guardtest.cpp:215`: no allowlist, no other code names the download hosts |
| `wasm` | template minus EmulatorJS | archive.html, xzwasm.min.js, zim-sw.js, games.html, pdf.worker.min.js (false), plus the two deleted files |
| `\.wasm` | html/js minus vendor | only `translate.html:286-288` |
| `data-icon="swap"\|icon('swap'\|'swap'` | template, tools | `maps.html:258`, `nomad-icons.js:39`, `translate.html:180` |
| `ic-lang` | template | `menu.html:122, 249` |
| `nomad-xlate\|NomadXlate\|NOMAD_XLATE` | repo | only `translate.html` and `nomad-xlate.js` |
| `SpeechRecognition\|getUserMedia\|webkitSpeech\|microphone` | template (non-minified) | 0 |
| `-i 'cc-by\|apache\|onnx\|marian\|opus\|model\|xenova\|transformers\|language\|helsinki\|wasm'` | THIRD-PARTY-NOTICES.md, LICENSING.md | no translation entries (only firmware/fonts/pdf.js/xzwasm/case models) |
| `-i 'translat\|xlate\|language pack'` | README, docs, LICENSING, THIRD-PARTY, todo*, brand, tools/release | section 9 list |
| `-i 'pin_translate\|translate\|language\|#16\|16\.'` | card-tools README | `:38, 39, 140(subtitle language, unrelated), 226-243, 255, 257, 334-335` |
| `'"/\?cookbook"\|/Workshop"'` | firmware | folder lists `ino:5851, 6180` do not include Translate |
| `'NomadStatus\|nomad_status_icons'` | tools | only `icongen.py`, `preview/*` (no CI suite compiles the status screen) |
| `-i 'preview\|guardtest\|icongen\|pagetest'` | `.github/workflows` | preview and icongen not in CI |
| `-i 'remove'` | `ui-manifest.py`, `NomadUiManifest.h` | removes must pass `path_problem` -> interface paths only |
| `unzip -l SD_Card_Template/Travel-Card-Tools.zip` | zip | 72 files; translator: `translate_packs.py`, `translate_pins.json`, `docs/screens/86-translation-download.png` |
| ast import graph (`agents/07/imports.py` in the scratch dir) | `tools/card-tools/**/*.py` | `translate_packs` imported only by `nomad-tools.py`, `dev/pin_translate.py`, `tests/test_translate_pins.py`; it imports only stdlib + `nomad_common`; `nc.*` used: `Progress, banner, c, choose_card, hidden_page_note, human` (all shared) |
| private copy test | scratch `tree/tools/card-tools` with translator files deleted and `nomad-tools.py` edited | `unittest discover -s tests`: 19 tests OK (baseline 29 OK) |

Dead ends: `NomadUsage.h`/`NomadSupport.h` (no Translate text), `tools/pagetest/links_test.mjs`
and `check_pages.py` (no Translate), Cache Storage / service worker (not used), COOP/COEP
(absent), `.onnx`/`.bin` MIME for models (absent), any `/Translate` in `SD_Card_Template`
(absent), requirements files (no translator dependency), release site (no mention),
`docs/security-fixes/assets/nomad-ui-mockup.png` (viewed: no Translate).

Files read in full: `translate.html`, `assets/nomad-xlate.js`, `translate_packs.py`,
`dev/pin_translate.py`, `tests/test_translate_pins.py`, `nomad-tools.py`,
`tests/test_requirements_lock.py` (first 80 lines, the whole logic), `ui-removed.txt`.
Read in part (the cited ranges): `JcorpNomadProject.ino:2455-2545, 2566-2600, 3326-3420,
4280-4330, 5212-5245, 6395-6470, 6525-6550, 7270-7300, 7330-7475, 7816-7850`;
`NomadStatus.cpp:20-100, 160-200`; `NomadStatus.h:20-45`; `NomadGuard.h:355-400`;
`NomadUsage.h:1-35, 95-160`; `nomad_status_icons.c:2114-2150`; `guardtest.cpp:200-225`;
`preview.cpp:70-95`; `menu.html:85-100, 235-300, 405-445, 1240-1260, 1400-1530`;
`admin.js:1620-1650, 1705-1720, 2680-2700`; `nomad_common.py:365-395`; `ui-manifest.py:1-110,
195-222`; `NomadUiManifest.h:255-290`; `icongen.py:1-60`; `check_pages.py:1-60`;
card-tools `README.md`, `README.md`, `docs/INSTALL.md`, `todo.md`, `todo-plan.md`,
`security-fixes/README.md` at the cited lines; `THIRD-PARTY-NOTICES.md:95-117`; images
`02-main-menu.png`, `nomad-ui-mockup.png`.

Process note: one card-tools test run from the repository path created
`tools/card-tools/__pycache__/` and `tools/card-tools/tests/__pycache__/` (git-ignored); I
removed those two directories I had just created, leaving the tree as it was.
