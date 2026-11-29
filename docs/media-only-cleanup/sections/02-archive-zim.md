# 02 Archive / ZIM / "wiki" / offline encyclopedia: removal guide

Baseline commit `ecaa43cd209c3cfedd163482529b4a0f952d3acd`, researched 2026-11-29. Every line
number below refers to that commit.

Summary:
1. **What goes.** The visitor Archive page (`archive.html`), its service worker, its four
   scripts and the 15 MB Wikipedia sample. In firmware: the on-device ZIM server
   (`NomadZimCore.h` + `NomadZimServe.h`, 1,863 lines), the vendored zstd and XZ decoders
   (`src/zstd`, `src/xz`, 18 files), `/api/archive-list`, `/api/zimserve` and `/zimview/*`.
   Also the ZIM host test suites, the card tools' "Add ZIM archives" and "Speed up archives"
   jobs, and the `zstandard` pip requirement.
2. **Size.** 111 tracked files deleted (about 17.3 MB, 16.2 MB of it `SD_Card_Template/Archive/`),
   about 50 files edited, 6 routes removed. Firmware loses two FreeRTOS tasks and a
   **4.5 MB PSRAM arena claimed at boot**. By host-compiler estimate it also loses about
   150 KB of flash (UNVERIFIED on Xtensa).
3. **xz/zstd are ZIM-only** (proved in section 3.1). Firmware updates, interface updates and
   gzip serving never decompress anything on the device.
4. **No service worker on released units.** No released unit ever registered `zim-sw.js`:
   v1.0.0 and v1.0.1 both answer `"iso":1`, so `archive.html` never calls
   `serviceWorker.register` on a Travel. Nothing has to unregister it. See section 7.
5. **Biggest risk.** The shared registries, not the ZIM code: `kMenuPages`
   (`JcorpNomadProject.ino:2470`) is also the positional layout of the persisted
   `/config/usage.json` "pages" array (`NomadUsage.h:105,149`). Deleting "archive"
   (index 8) moves every later page's all-time count one place. The other parts are the
   menu tiles' `TILE_KEYS`/`runSix` order in `menu.html` (they must change together) and
   the status-screen kind enum. The ZIM code itself has no callers outside its two headers
   except one `#include` and one register call.

---

## 1. What this feature is

**Visitor view.** The home screen (`menu.html`) has an "Archive" tile, inside the "More" card.
It shows only when `/api/menu` says `"archive":true` (some `.zim` file is directly under
`/Archive`) and the admin hasn't hidden the page. Typing in the home search also searches
article titles: `menu.html` loads `/assets/nomad-zim.js`, reads the PC-built title index in
`/Archive/.nomad-zim/` and lists hits under a "From Archive" heading. Tapping one opens
`/archive?a=&c=&b=&t=`.

`archive.html` (2,297 lines, 112 KB) lists the archives (`/api/archive-list`), searches them
and opens articles in one of three ways:
- **Full mode.** Used when `/api/zimserve` answers `"iso":1`, which every released firmware
  does. The page frames `/zimview/<n>/<ns>/<path>`, and Travel serves the page out of the ZIM
  with a CSP `sandbox` (opaque origin). `assets/zim-frame.js` is injected after `<head>` and
  talks to `archive.html` by `postMessage`.
- **App mode** (srcdoc frame plus bridge shim) and **script-less mode**. In both, the phone
  reads the ZIM itself, through `/media?file=/Archive/...` ranges, with `nomad-zim.js`,
  `fzstd.min.js` and `xzwasm.min.js`.
- **Service worker** (`zim-sw.js`, scope `/zimview/`). Only on secure origins and only on the
  online demo or very old firmware.

Documents inside an archive borrow the Books readers (pdf.js, epub.js + JSZip,
`nomad-epub-guard.js`) and the Plyr player.

**Admin view.** Admin panel → Pages has an "Archive" row: hide it, and a downloads switch
(`admin.js:1634,1641`). Activity/Usage has an "Archive" counter (`admin.js:2693`). The
on-device screen's card-scan ring has an orange "Archive" kind (`NomadStatus.cpp:66,81,178`).

**Card tools.** "Add ZIM archives" (`import_zim.py` → `zim_engine.py` → Node
`zim/zim_indexer.js`) copies or splits `.zim` files into `/Archive` and writes
`/Archive/.nomad-zim/{manifest.json, words-*.dat, words-*.skp, <n>.list}`. "Speed up
archives" (`zim_prepare.py`, needs `zstandard`) rewrites clusters and journals in
`/Archive/.nomad-zim/remap-pending.json`.

**End to end.** `menu.html`/`archive.html` → `/api/menu`, `/api/archive-list`, `/api/zimserve`,
`/zimview/*`, `/media?file=/Archive/...` → `JcorpNomadProject.ino` (`handleArchiveList`,
`menuDirHas(...MENU_ZIM)`, the range handler) and `NomadZimServe.h` ("zim" and "unzip" tasks)
→ `NomadZimCore.h` + `src/zstd` + `src/xz` → `/Archive/*.zim[aa..zz]` and
`/Archive/.nomad-zim/manifest.json` on the card.

---

## 2. Inventory

| Path | Action | What | Evidence |
|---|---|---|---|
| `firmware/JcorpNomadProject/NomadZimCore.h` | DELETE | ZIM reader, cluster cache, `/zimview` resolver, manifest parser (988 lines) | read in full |
| `firmware/JcorpNomadProject/NomadZimServe.h` | DELETE | routes, tasks, isolation headers (875 lines) | read in full |
| `firmware/JcorpNomadProject/src/xz/` (12 files) | DELETE | XZ Embedded, built by `xz_nomad.c` | `src/xz/xz_nomad.c:1-3`, sec. 3.1 |
| `firmware/JcorpNomadProject/src/zstd/` (6 files) | DELETE | zstd 1.5.7 decoder, built by `zstd_decoder.c` | `src/zstd/README.md:3-4`, sec. 3.1 |
| `firmware/JcorpNomadProject/JcorpNomadProject.ino` | EDIT | routes, include, register, archive branches, menu JSON, page tables, comments | sec. 4.1 |
| `firmware/JcorpNomadProject/NomadGuard.h` | EDIT | ZIM part rules :472-530, comment :373 | sec. 4.2 |
| `firmware/JcorpNomadProject/NomadGuardWeb.h` | EDIT | the `/zimview/` OPTIONS exception :147-149 | sec. 4.3 |
| `firmware/JcorpNomadProject/NomadNetGuard.h` | none | no ZIM code: the brief's "CORS exception" is in `NomadGuardWeb.h`/`NomadZimServe.h` | read in full (114 lines) |
| `firmware/JcorpNomadProject/NomadPageBody.h` | EDIT | comment :13 | read :1-20 |
| `firmware/JcorpNomadProject/NomadBench.h` | EDIT | comment :982 | read :975-1000 |
| `firmware/JcorpNomadProject/NomadSupport.h` | EDIT | comment :36-38 | read :30-45 |
| `firmware/JcorpNomadProject/NomadStatus.h` | EDIT (optional module S) | `SK_ARCHIVE`, `STATUS_SEGS` :31-34 | read :25-40 |
| `firmware/JcorpNomadProject/NomadStatus.cpp` | EDIT (module S) | icon decl :30, kinds :66, colour :81, folder map :178 | read :20-95, 165-185 |
| `tools/screen/icons/k-archive.svg` | DELETE (module S) | icon source | `tools/screen/icongen.py:52-53` globs the folder |
| `firmware/JcorpNomadProject/nomad_status_icons.c` | REGENERATE (module S) | `nomad_icon_k_archive` :1822-1847 | generated by `tools/screen/icongen.py` |
| `tools/screen/preview/preview.cpp` | EDIT (module S) | `SK_ARCHIVE` :80,82 | read :70-90 |
| `SD_Card_Template/archive.html` | DELETE | the page | sec. 3.2 |
| `SD_Card_Template/zim-sw.js` | DELETE | service worker, scope `/zimview/` | `archive.html:2143` |
| `SD_Card_Template/assets/nomad-zim.js` | DELETE | browser and Node ZIM reader and title index | sec. 3.2 |
| `SD_Card_Template/assets/zim-frame.js` | DELETE | script injected into `/zimview` pages | `NomadZimServe.h:289` |
| `SD_Card_Template/assets/xzwasm.min.js` | DELETE | xz in wasm | sec. 3.2 |
| `SD_Card_Template/assets/fzstd.min.js` | DELETE | zstd in JS | sec. 3.2 |
| `SD_Card_Template/Archive/` (71 files, 16,246,788 B) | DELETE | sample `wikipedia_en_100_nopic_2026-07.zim` + `.nomad-zim/` index (70) | `git ls-files` |
| `SD_Card_Template/menu.html` | EDIT | tile, archive search, probes, TILE_KEYS | sec. 4.5 |
| `SD_Card_Template/admin.js` | EDIT | `UI_PAGES` :1634, `DL_PAGES` :1641, `Usage.NAMES` :2693 | read :1625-1650, 2685-2700 |
| `SD_Card_Template/.system-ui.json` | EDIT | `"archive"` in `hiddenPages` | read (1 line) |
| `SD_Card_Template/nomad-utils.js` | EDIT | comment :739 "ZIM video" | read :735-742 |
| `SD_Card_Template/shows.html` | EDIT | comment :1080 "archive files" | read :1076-1084 |
| `SD_Card_Template/assets/nomad-epub-guard.js` | KEEP-SHARED (comment edit) | used by `epub.html`, `nomad-epub-reader.js` (guide 05); comment :14,17 names archive.html | grep |
| `SD_Card_Template/assets/pdf.min.js`, `pdf.worker.min.js` | KEEP-SHARED | `pdf.html`, `nomad-pdf-reader.js` (guide 05) | grep |
| `SD_Card_Template/assets/jszip.min.js`, `epub.min.js` | KEEP-SHARED | `epub.html`, `uncompress.js` (guide 05) | grep |
| `SD_Card_Template/assets/plyr.*` | KEEP-SHARED | movies, shows, gallery (kept) | grep |
| `SD_Card_Template/assets/nomad-xlate.js` | KEEP-SHARED (comment) | :10,22 mention nomad-zim.js (guide 07) | read |
| `SD_Card_Template/Travel-Card-Tools.zip` | REGENERATE | holds `zim/`, `import_zim.py`, `zim_*.py`, 3 screenshots | `unzip -l` |
| `tools/card-tools/import_zim.py` | DELETE | "Add ZIM archives" | `nomad-tools.py:39-41` |
| `tools/card-tools/zim_engine.py` | DELETE | copy/split/index driver | imported only by `import_zim.py:27`, `zim_prepare.py:43` |
| `tools/card-tools/zim_prepare.py` | DELETE | "Speed up archives" | `nomad-tools.py:42-44` |
| `tools/card-tools/zim/zim_indexer.js` | DELETE | Node indexer | `zim_engine.py:33` |
| `tools/card-tools/docs/screens/30-zim-add.png`, `31-zim-add-search-index.png`, `32-zim-speed-up.png` | DELETE | README screenshots | `tools/card-tools/README.md:80,82,95` |
| `tools/card-tools/docs/screens/02-main-menu.png`, `20-check-card-fresh.png` | REGENERATE (or accept stale) | show "Add ZIM archives", "Speed up archives", "/Archive 1 shown" | viewed both |
| `tools/card-tools/nomad-tools.py` | EDIT | imports :17-18, MENU :39-44 | read in full |
| `tools/card-tools/add_media.py` | EDIT | `_check_archive` :256-285, call :353-354, `_ELSEWHERE` :386-388, note :405 | read |
| `tools/card-tools/media_types.py` | EDIT | docstring :25-26 | read |
| `tools/card-tools/nomad_common.py` | EDIT | docstrings :7-8, :82-84, :101, :379 | read |
| `tools/card-tools/build_index.py` | KEEP (decision D1) | `SKIP_FOLDERS` "Archive" :33 matches firmware :876 | read :28-38 |
| `tools/card-tools/requirements.txt` | EDIT | `zstandard` line | read |
| `tools/card-tools/requirements.lock` | REGENERATE | `zstandard` (:987, :1086), `cffi` (:7, via zstandard), `pycparser` (:959, via cffi) | read |
| `tools/card-tools/dev/cardzip.py` | EDIT | `FROM_TEMPLATE`/`PINS` :14-16, 58-59, 108-110, 116-122; `json`, `ASSETS` now unused | tested in copy |
| `tools/card-tools/build-zip.sh` | EDIT | comment :8-11 | read |
| `tools/card-tools/run.sh` | EDIT | indexer step :8-9 | read |
| `tools/card-tools/tests/indexer_test.js` | DELETE | tests zim_indexer.js | read head |
| `tools/card-tools/tests/zimfixture.js` | DELETE | only used by indexer_test.js:14 | grep |
| `tools/card-tools/README.md` | EDIT | :4, 35, 63, 67-95, 254, 257, 292-293, 305, 328-329, section renumbering | sec. 9 |
| `tools/zimtest/` (2 files) | DELETE | host fuzz suite for NomadZimCore.h | read run.sh |
| `tools/pagetest/zim_app_bridge_test.mjs` | DELETE | reads archive.html's shim | read head |
| `tools/pagetest/zim_isolation_test.mjs` | DELETE | `/zimview` sandbox headers | read head |
| `tools/pagetest/run.sh` | EDIT | :19-20 | read |
| `tools/pagetest/check_pages.py` | EDIT | message :84 | read |
| `tools/guardtest/guardtest.cpp` | EDIT | :41-48, 207-213, 286, 297, 444-496 | tested in copy |
| `tools/uitest/make_vectors.py` | EDIT (optional) | sample path `/assets/zim-frame.js` :36 | read; uitest.cpp checks only f[1] |
| `.github/workflows/firmware.yml` | EDIT | `tools/zimtest/run.sh` in loop :82 | read :60-100 |
| `tools/ui-removed.txt` | EDIT | add 6 paths | read |
| `README.md`, `docs/INSTALL.md`, `todo.md`, `todo-plan.md`, `THIRD-PARTY-NOTICES.md`, `docs/play-on-tv.md` | EDIT | text | sec. 9 |
| `docs/security-fixes/README.md`, `6.2-…`, `6.3-…`, `6.4-…`, `6.5-…`, `R-ui-redesign-spec.md` | EDIT (dated note) | decision records | sec. 9 |
| `LICENSING.md`, `brand/README.md`, `tools/release/site/*` | none | no Archive/ZIM mention | grep |

---

## 3. Whole files and folders to delete

| Path | Files | Bytes |
|---|---|---|
| `firmware/JcorpNomadProject/NomadZimCore.h` | 1 | 988 lines |
| `firmware/JcorpNomadProject/NomadZimServe.h` | 1 | 875 lines |
| `firmware/JcorpNomadProject/src/xz/` | 12 | ~98 KB source |
| `firmware/JcorpNomadProject/src/zstd/` | 6 | ~1.12 MB source |
| `SD_Card_Template/archive.html` | 1 | 111,823 |
| `SD_Card_Template/zim-sw.js` | 1 | 11,826 |
| `SD_Card_Template/assets/nomad-zim.js` | 1 | 58,015 |
| `SD_Card_Template/assets/zim-frame.js` | 1 | 8,806 |
| `SD_Card_Template/assets/xzwasm.min.js` | 1 | 19,832 |
| `SD_Card_Template/assets/fzstd.min.js` | 1 | 8,394 |
| `SD_Card_Template/Archive/` | 71 | 16,246,788 |
| `tools/zimtest/` (`run.sh`, `zimtest.cpp`) | 2 | 35,962 |
| `tools/pagetest/zim_app_bridge_test.mjs`, `zim_isolation_test.mjs` | 2 | 13,530 |
| `tools/card-tools/tests/indexer_test.js`, `zimfixture.js` | 2 | 12,807 |
| `tools/card-tools/import_zim.py`, `zim_engine.py`, `zim_prepare.py`, `zim/zim_indexer.js` | 4 | 87,594 |
| `tools/card-tools/docs/screens/30-*.png`, `31-*.png`, `32-*.png` | 3 | 206,611 |
| `tools/screen/icons/k-archive.svg` (module S only) | 1 | small |
| **Total** | **111** (110 without module S) | |

`SD_Card_Template/Archive/` census: `wikipedia_en_100_nopic_2026-07.zim` (15,317,049 B) and
`.nomad-zim/` with `0.list`, `manifest.json`, and `words-<k>.dat` / `words-<k>.skp` for
k in `0 1 2 3 4 5 6 8 a`..`z` (34 pairs, 68 files). All 71 belong to this section.

`src/xz/` census: `COPYING README.md xz.h xz_config.h xz_crc32_impl.h xz_crc64_impl.h
xz_dec_lzma2_impl.h xz_dec_stream_impl.h xz_lzma2.h xz_nomad.c xz_private.h xz_stream.h`.
`src/zstd/` census: `LICENSE README.md zstd.h zstd_decoder.c zstd_errors.h zstddeclib_impl.h`.
All are ours. `src/AsyncWebServer/` stays: grep found no ZIM-specific patch in it.

### 3.1 Proof that `src/xz` and `src/zstd` serve only the ZIM server

- Every include or symbol use outside the two folders: `git grep -n -I -E
  'src/xz|src/zstd|xz_nomad|zstd_decoder|zstddeclib|xz\.h|zstd\.h|XZ_|ZSTD'`. Hits:
  - `NomadZimCore.h:16,29-33,296-307,428,483-487,564,622-623,645,701-704`
  - `NomadZimServe.h:27-28,73-79`
  - `tools/zimtest/run.sh:10,19,21` (deleted)
  - `THIRD-PARTY-NOTICES.md:26-27`
  - docs (`6.4…:337`, `6.7…:19`)
  - `SD_Card_Template/assets/nomad-zim.js:20,538` and `tools/card-tools/zim_prepare.py`
    (JS/Python constants, unrelated to the C code)
- No build file names them. `CMakeLists.txt` lists only the UI `.c` files.
  `filelist.txt` (7 lines) and `build_opt.h` (5 lines) don't name them, and `sketch.yaml`
  pins only ArduinoJson, Async TCP, lvgl and SdFat. `tools/build.sh` has no reference (grep
  `zim|xz|zstd`). Arduino compiles every `.c` under `src/` recursively, so deleting the
  folders is enough to drop them from the image. `zstddeclib_impl.h` and the `*_impl.h`
  files are named `.h` precisely so they compile only through `zstd_decoder.c`/`xz_nomad.c`
  (`src/zstd/README.md`, `src/xz/README.md`).
- Kept paths that might plausibly decompress, checked:
  - `NomadFirmware.h` and `NomadUpdate.h` (signed firmware and interface updates):
    `grep -i 'inflate|miniz|gzip|decompress|uncompress|lzma|tinfl'` finds nothing in any
    `.h/.ino/.cpp` except the ZIM headers.
  - gzip serving (`JcorpNomadProject.ino:6457-6520`, `nomadOnlyGzSibling`) sends the
    `.gz` file as-is with `Content-Encoding: gzip` and decodes nothing.
  - `NomadGuard.h:193` only peels `.gz/.br/.zst` extensions when classifying a path.
- **Flash saving (estimate, UNVERIFIED on target).** No Xtensa toolchain here. Host gcc
  (x86-64) text sizes in the scratch copy:
  - zstd decoder at -O2 (as built): 133,868 B
  - xz at -O2: 8,997 B
  - `NomadZimCore.h` instantiated at -Os: about 20 KB
  - `NomadZimServe.h`: not measured
  - `src/zstd/README.md` says "About 100 KB of code" on the device.

  Expect roughly 130-170 KB of the 3 MB slot (`SLOT_BYTES=3145728`, `tools/build.sh:40`).
  The implementer should record the before/after image size from `tools/build.sh` (it
  prints size and the 90% warning, `build.sh:364-365`).
- `NomadZimServe.h:27` defines `XZ_INTERNAL_CRC32 0` and `xz_nomad.c` uses
  `esp_rom_crc32_le`. Nothing else uses either.

### 3.2 Proof for the web assets (Pass D/E)

`git grep -l -F <name> -- SD_Card_Template ':!SD_Card_Template/Archive'` for each:
- `xzwasm`: `archive.html:14`, `zim-sw.js:14`, itself. **Delete.**
- `fzstd`: `archive.html:15`, `zim-sw.js:14`, `Travel-Card-Tools.zip`, itself. The zip
  copy is made from this file by `tools/card-tools/dev/cardzip.py:58` (`FROM_TEMPLATE`),
  edited in 4.8. **Delete.**
- `nomad-zim`:
  - `archive.html:16`, `menu.html:340-341` (edited in 4.5), `zim-sw.js:14`, the zip (via
    `cardzip.py:58`)
  - comments in `assets/nomad-xlate.js:10,22` and `tools/card-tools/assets/route-app.html:285`
  - **Delete.**
- `zim-frame`: `archive.html` (frame), `NomadZimServe.h:289,333` (deleted),
  `JcorpNomadProject.ino:6538` (edited), `tools/uitest/make_vectors.py:36` (sample path
  only). **Delete.**
- `zim-sw`: `archive.html:2121,2143`, `zim-frame.js:2`, the firmware headers' comments.
  **Delete.**
- Borrowed readers, **KEEP-SHARED** (guide 05 decides; deleting `archive.html` alone
  orphans none of them):
  - `pdf.min.js`: also `pdf.html`
  - `pdf.worker.min.js`: also `assets/nomad-pdf-reader.js`
  - `jszip.min.js`: also `epub.html`, `assets/uncompress.js`
  - `epub.min.js`: also `epub.html`
  - `nomad-epub-guard.js`: also `epub.html`, `assets/nomad-epub-reader.js`
  - `plyr.*`: also `movies.html`, `shows.html`, `gallery.html`, `nomad-utils.js`,
    `assets/nomad-cast.js` (kept)
- Routes `archive.html` calls:
  - `/api/maps-list` (`archive.html:1928`): guide 01's, still used by `menu.html:428`
  - `/media` (kept)
  - `/api/zimserve`, `/api/archive-list` (removed here)
- Kept pages checked for any of these names: `movies.html shows.html music.html songs.html
  playlist.html queue.html gallery.html index.html appleindex.html menu.html admin.html
  admin.js filebrowser.html theme-customization-ui.html nomad-utils.js nomad-settings.js
  theme-boot.js theme-manager.js nomad-icons.js master.css`. Only `menu.html` (edited) and
  comments in `nomad-utils.js:739` and `shows.html:1080` hit.

### 3.3 Card tools and tests

- `zim_engine.py` is imported only by `import_zim.py:27` and `zim_prepare.py:43`.
  `zim/zim_indexer.js` is used only by `zim_engine.py:7,33`.
- `tests/zimfixture.js` is required only by `tests/indexer_test.js:14`.
- `tools/zimtest` is referenced only by `.github/workflows/firmware.yml:82`,
  `docs/INSTALL.md:905`, `todo-plan.md:36` and the 6.4 doc.
- The pagetest suites are referenced only by `tools/pagetest/run.sh:19-20` and todo-plan.
- Proved in a scratch copy (`git archive HEAD`, then a local git commit): with the four tool
  files, the two tests and three screenshots removed and the 4.8 edits made,
  `build-zip.sh` wrote a zip with **0** `zim` entries (2,287,136 B instead of 2,532,998 B).
  `tools/card-tools/run.sh` passed (29 unit tests OK).

---

## 4. Edits, file by file

Work in this order so the firmware builds after each numbered firmware step:
- 4.1 F1 + 4.3 together (disconnect the server)
- delete the two headers and `src/xz`, `src/zstd`
- 4.2 (guard rules, together with the guardtest edits in 4.10)
- the rest of 4.1
- then web, tools, docs

### 4.1 `firmware/JcorpNomadProject/JcorpNomadProject.ino`

**F1. Disconnect the server (do first).**
- `:6562` delete the line
  `#include "NomadZimServe.h"  // archive pages served from the ZIM by Nomad, for phones without a service worker`.
- `:8793-8795` delete the three lines:
  ```
  #ifndef NOMAD_NO_ZIMSERVE
    if (!g_safeDeep) nomadZimRegister(server);   // safe mode level 2: no archive arena
  #endif
  ```
  `NOMAD_NO_ZIMSERVE` is used nowhere else (grep). `g_safeDeep` stays (`:2893`,
  `NomadSupport.h:175`, `:5690`, `:7068`, `:8827`).
- Then delete `NomadZimCore.h`, `NomadZimServe.h`, `src/xz/`, `src/zstd/`. Symbols the
  headers used from the sketch all stay, because other code uses them:
  - `sdMutex`, `NomadFile64`, `streamDmaFree` (`:569`, used at `:3383,3433,8685,8742`)
  - `nomadFillStalled` (`:179`, used at `:3779`)
  - `nomadCreateTask` (`:319`, many users)
  - `g_benchNoFillGuard` (`:96`, `:3786`, NomadBench), `g_benchBadRead` (`:176`, `:3861`,
    NomadBench)
  - `NOMAD_APP_NAME`, `WiFi`
  - `NomadZimPartCheck`/`nomadZimPartAdd`/`nomadZimPartsOk`, removed in 4.2

**F2. `/api/archive-list`.**
- `:7266-7270` currently:
  ```
      // static + Archive handlers


      // Advanced-content manifest (ZIMs today; ROMs/map tiles later (hopes and prayers)).
      server.on("/api/archive-list", HTTP_GET, handleArchiveList);
  ```
  Delete the comment lines and the `/api/archive-list` line. Keep the `/api/games-list`
  and `/api/maps-list` lines (`:7271-7272`); guides 04 and 01 own them.
- `:4059-4159` delete `handleArchiveList` (with its local `ArchivePart`/`ArchiveGroup`
  structs).
- `:4025` comment `// Archive manifest` sits above `escapeJsonString` (`:4026-4041`).
  **Keep the function**: it is used at `:4199,4249,4503,4619`, `NomadHealth.h:416` and
  `NomadUpdate.h:220,347,349,414,424,624`. Reword the comment to `// JSON string escaping`.
- `:4161-4162` the comment above `handleGamesList` says "same pattern as
  handleArchiveList". Reword it to "a cheap directory scan, reads no file content".

**F3. `/api/menu` and `archiveTypeForExt`.**
- `:4310` currently:
  ```
    const String j = String("{\"archive\":") + (menuDirHas("/Archive", MENU_ZIM) ? "true" : "false") +
                     ",\"games\":true" +
  ```
  Replace those two lines with `  const String j = String("{\"games\":true") +`. The
  following lines (`,"maps":`...) are unchanged.
- `:4268` delete `#define MENU_ZIM 1`. `MENU_ANY 0` and `MENU_MAP 2` keep their values
  (they are ints, compared by value).
- `:4283` delete `else if (want == MENU_ZIM) found = !isDir && archiveTypeForExt(low) == "zim";`.
  `:4284` (`else found = isDir && ...manifest.json`) stays.
- `:4044-4057` delete `archiveTypeForExt`: its only callers were `:4094` and `:4283`.
- `:4264-4266` comment ("whether each optional page has anything to show") stays.

**F4. Page tables (shared touchpoints, sec. 5).**
- `:2470-2471` `kMenuPages`: remove `"archive", `.
- `:2478-2479` `kMenuPageNames`: remove `"Archive", `. **Remove both at the same index**, or
  `sendPageOff` (`:2542`) names the wrong page. Read the `/config/usage.json` warning in
  sec. 5 first: this edit shifts the persisted usage array.
- `:2530` `pageIndexForFile` table: remove `{ "/archive.html", "archive" }, `.
- `:7345` `kPageRoutes`: delete `{ "archive",     "/archive.html" },`. This removes both
  the `/archive.html` and `/archive` routes (`:7368-7369`).

**F5. File serving.**
- `:3619-3622` delete:
  ```
    if (pLower.indexOf("/archive/") >= 0) {
      mediaStreamingActive = true;
      lastStreamIoMs = millis();
    }
  ```
  It marked `/media` reads of ZIM files (the phone-side reader) as streaming. It also
  misfired for any path containing `/archive/`, such as `/Music/archive/x.mp3`.
- `:3680-3692` delete the `bool isArchive = ...` line and its `if (isArchive) { ... }`
  block. The single-handle rule existed for the phone-side ZIM reader. `:3694`
  (`if ((int)streamingFiles.size() >= MAX_CONCURRENT_STREAMS)`) follows directly.
- `:7403` in `onNotFound`: change `if (url.startsWith("/Books/") || url.startsWith("/Archive/") ||`
  to `if (url.startsWith("/Books/") ||`. Guide 05 may remove `/Books/` too: coordinate.
- `:7413` remove `url.startsWith("/Archive") || ` from the file-request list.
- `:7389` comment "books, archives," → "books,".
- `:6538` `nomadCacheFor`: remove ` || path.endsWith("/zim-frame.js")`. Guide 04 may also
  remove `mp-client.js`.

**F6. Index skip `:876` (decision D1, recommended KEEP).**
`if (path.startsWith("/Archive")) return true;             // large ZIM archives, not media`.
Cards in the field keep multi-GB `/Archive` folders (section 7). The PC indexer
`tools/card-tools/build_index.py:33` must match the firmware "byte for byte" (`:36`).
Keeping the rule keeps both indexes identical and keeps the walker out of a folder of huge
non-media files. Recommended: keep the line and reword the comment to
`// old Archive (ZIM) folders: never media`.

If the owner decides otherwise, delete this line **and** `"Archive"` from
`build_index.py:33` in the same commit. Then also reword the comment at `:8358`
(`(/Archive, /config, dot folders)`).

**F7. Comments that become false.**
- `:142` "A film or archive reply promises a length" → "A film reply promises a length".
- `:176` `// /bench/fault?badread=1: film and archive reads come back empty` → "film reads
  come back empty".
- `:1369` "Books / Documents / Archives (... CBZ ...)": comic archives, not ZIM. Leave it
  (guide 05).

### 4.2 `firmware/JcorpNomadProject/NomadGuard.h`

- `:472-530` delete:
  - the dashed separator at `:472`
  - the `// ZIM archive parts.` block
  - `NOMAD_ZIM_MAX_PARTS`, `nomadZimPartName`, `struct NomadZimPartCheck`, `nomadZimPartAdd`,
    `nomadZimPartsOk`
  - the blank `:530`

  The comment at `:469-471` ("ESPAsyncWebServer's AsyncCallbackWebHandler::canHandle...")
  belongs to `nomadRouteMatches` (`:531`) and then sits directly above it. Verified in the
  scratch copy: guardtest compiles and passes.
- `:373` comment `//   everything else  media folders, Archive (and its .nomad-zim index), Translate, Maps,`
  → remove `Archive (and its .nomad-zim index), `. Guides 01/07 edit the same line.

### 4.3 `firmware/JcorpNomadProject/NomadGuardWeb.h`

`:147-149` currently:
```
    // no preflight is granted, except an archive page's to its own archive (D11): /zimview/
    // has its own OPTIONS route, which never allows credentials
    if (r->method() == HTTP_OPTIONS) return !r->url().startsWith("/zimview/");
```
Replace with:
```
    // every preflight is answered here: 204 with Allow, and nothing else unless Play on TV's
    // hook (NomadCast.h) grants the Chromecast player its one film
    if (r->method() == HTTP_OPTIONS) return true;
```
**What remains of CORS once `/zimview/` is gone.**
- The only `Access-Control-*` headers left are in `NomadCast.h`:
  - `:905-906` `Access-Control-Allow-Origin: CAST_ORIGIN` (https://www.gstatic.com) plus
    Expose-Headers on the film or subtitle being cast
  - `:927-930`, the preflight answer, reached through `g_nomadPreflightHook`
    (`NomadGuardWeb.h:141,173`, set at `NomadCast.h:1114`)
- That makes Play on TV the **only** CORS exception.
- `NomadNetGuard.h` has no CORS code at all; the brief's pointer to it is wrong.

### 4.4 Other firmware comments

- `NomadPageBody.h:13`: delete the sentence ` The archive server reads the card the same way.`
- `NomadBench.h:982`: `fillguard=0: film and archive replies ask...` → `film replies ask...`.
- `NomadSupport.h:36-37`: `hotspot only, no TV support, no archives, no chat history, no
  storage breakdown` → remove `no archives, `. Guide 03 removes "no chat history".

### Module S (optional, coordinate with guides 01/04/05/06/07/08): the status-screen kind

Renumbering is safe, because kinds are never persisted:
- The breakdown file is keyed by folder name (`loadSdBreakdownFromFile`,
  `JcorpNomadProject.ino:5158-5175`).
- `statusKindForFolder` maps names to kinds at run time (`:5225`).

Without `SK_ARCHIVE`, a card's old `/Archive` shows as grey "Other", which is accurate.
- `NomadStatus.h:31` remove `SK_ARCHIVE,`. `:34` `#define STATUS_SEGS 13` → `12`; the
  comment there says it equals `SK_COUNT`, and `:5235` relies on that.
- `NomadStatus.cpp:30` delete `LV_IMG_DECLARE(nomad_icon_k_archive);`. `:66` remove
  `{ "Archive", &nomad_icon_k_archive },`. `:81` delete the `0xfd7e14,   // Archive  orange`
  line. `:178` remove `{ "Archive", SK_ARCHIVE }, `. Arrays `kKinds`/`s_kindColor` are
  `[SK_COUNT]` and must stay in enum order.
- Delete `tools/screen/icons/k-archive.svg`, then regenerate `nomad_status_icons.c` with
  `tools/screen/icongen.py` (it lists the folder, `icongen.py:52`). Never hand-edit it.
- `tools/screen/preview/preview.cpp:80,82`: replace `{ SK_ARCHIVE, 98000 }` (both lines)
  with a kept kind, or drop the segment and lower `m.segN`. The preview's numbering
  (`m.segN = 12`, `:84`) must stay ≤ `STATUS_SEGS`.

If module S is skipped, nothing breaks. The ring just keeps an "Archive" kind for old cards.

### 4.5 `SD_Card_Template/menu.html` (kept home page)

1. `:92` comment `More: Archive, Translate, Cookbook and Chat` → drop `Archive, `.
2. `:121` delete the `.ic-globe { ... }` rule (only the Archive tile uses it; grep).
3. `:248` delete the `<a class="tile" href="/archive" data-bucket="Archive" ...>` line.
4. `:264` `var optional = { games: 1, maps: 1, archive: 1, translate: 1, ...}` → remove
   `archive: 1, `.
5. `:307-311` currently:
   ```
   // warm archives on first focus so theyre open by the time the user stops typing
   searchInput.addEventListener('focus', () => {
     warmArchives();
     if (!buildPromise) buildPromise = buildSearchIndex();   // ready by the time the typing stops
   });
   ```
   Delete the comment and the `warmArchives();` line. Keep the listener with its
   `buildPromise` line.
6. `:313-372` delete:
   - the Archive search comment and `__archiveIndex`/`__archiveIndexReady`/`__archivesPresent`
   - `loadScriptOnce` (`:321-333`, used only by `:340`)
   - `getArchiveIndex`, `warmArchives`, `applyArchiveUI`
7. `:378-392` delete `probeArchive`. Keep the "Feature probes" comment `:374-376`.
8. `:450-506` delete `archiveSearch` and `renderArchiveSection`.
9. `:1255` comment `// media results first, the archive section after` → `// media results`.
10. `:1294-1311` delete the archive block in `performSearch`, from
    `// archive results below media` through the closing `}` of its `catch`. That includes
    `const stillCurrent = ...`, which nothing else uses. `return mediaResults;` (`:1313`) stays.
11. `:1351-1355` delete the blank-with-spaces line and the `if(item.bucket === 'Archive') {...}`
    branch in the result click handler.
12. `:1413` `TILE_KEYS = ['archive', 'games', ...]` → remove `'archive', `.
    `:1417` delete `__archivesPresent = !!st.archive;`. `:1429` remove
    `set('Archive', 'archive'); `.
13. `:1484-1485` remove `withTimeout(probeArchive(), 4000),` from `runSix`.
    **`runSix`'s entries must stay in `TILE_KEYS` order**: `fold()` (`:1507-1513`) pairs
    them by index. Reword the comments `:1465` and `:1483` ("all six", "six separate
    checks") to say five. `runSix` may be renamed; it's local.
14. `:1435` comment `More: Archive, Translate, ...` → drop `Archive, `.

Old phones keep `localStorage['nomadMenuTiles.v1'].archive`. That's harmless: the pre-paint
loop (`:265`) walks only tiles that exist.

### 4.6 `SD_Card_Template/admin.js`

- `:1634` `['games',   'Games'],   ['maps',     'Maps'],     ['archive', 'Archive'],` →
  remove `['archive', 'Archive'],`. Guide 01 removes maps, 04 games: coordinate the row.
- `:1641` `DL_PAGES = ['movies', 'shows', 'music', 'books', 'files', 'archive', 'workshop']`
  → remove `'archive', `.
- `:2693` `Usage.NAMES`: remove `archive: 'Archive', `.

### 4.7 Other template files

- `SD_Card_Template/.system-ui.json`: remove `"archive",` from `hiddenPages`. This dotfile
  is not in interface updates (`tools/ui-manifest.py:111-113` skips dot names), so only new
  cards see the change.
- `nomad-utils.js:739` `(movies, shows, gallery, ZIM video)` → `(movies, shows, gallery)`.
- `shows.html:1080` `on gallery and archive files` → `on gallery files`.
- `assets/nomad-epub-guard.js:14,17` (guide 05 owns the file): drop the archive.html
  mentions if it stays.
- `assets/nomad-xlate.js:10,22` (guide 07): reword "as nomad-zim.js" if the file stays.

### 4.8 Card tools

- `nomad-tools.py`:
  - delete `:17` `import import_zim` and `:18` `import zim_prepare`
  - delete the two MENU entries `:39-44` ("Add ZIM archives", "Speed up archives")
  - menu numbers renumber themselves
- `add_media.py`:
  - delete `_check_archive` (`:256-285`)
  - `:353-354` → `    # Maps need more than a copy, so they aren't buckets` and
    `for line, issue in _check_maps(root):` (guide 01 may delete the whole loop)
  - `:386-388` delete the `"archive": ...` entry of `_ELSEWHERE`
  - `:405` `ZIM archives and maps have their own menu items,` → `Maps have their own menu items,`
- `media_types.py:25-26` → "Maps are not here: they need more than a copy (a tile pyramid),
  so they belong to map_tiles." (guide 01 may drop it entirely).
- `nomad_common.py`:
  - `:7-8` → "It needs only Python (plus Pillow for image work)". Node was needed only by
    `zim_indexer.js`; grep finds no other `node` use.
  - `:82-84` and `:101` (`sd/archives.py interface`): reword to "plan/step/pct, which the
    long jobs drive" (`translate_packs.py:391,606,609` still uses them).
  - `:379` drop `Archive, ` from the list of hidden pages.
- `build_index.py:33`: leave `"Archive"` (decision D1).
- `requirements.txt`: delete the `zstandard>=0.22; ...` line. Only `zim_prepare.py:46-60`
  imports zstd; `pmtiles_extract.py` hits only on "compression" words.
- `requirements.lock`: regenerate with the command in `requirements.txt:7`
  (`uv pip compile --universal --generate-hashes --python-version 3.8 requirements.txt -o requirements.lock`).
  Expected removals: `zstandard` (`:987-1085`, `:1086-1186`), `cffi` (`:7-75`,
  `# via zstandard`), `pycparser` (`:959-962`, `# via cffi`). If regeneration needs
  network that isn't available, delete exactly those blocks by hand.
  `tests/test_requirements_lock.py` only checks that the lock covers `requirements.txt`
  (`:24`), so either way passes.
- `dev/cardzip.py` (proved in the scratch copy):
  - delete docstring lines `:14-16` (the `zim/` bullets)
  - delete `:56-59` (the "Copied in from the card template" comment, `FROM_TEMPLATE`, `PINS`)
  - delete `:108-110` (the `if rel in FROM_TEMPLATE or rel == PINS: die(...)` check)
  - delete `:116-122` (the pins loop and the `PINS` append)
  - delete now-unused `import json` (`:33`) and `ASSETS = ...` (`:46`); `hashlib` stays
    (`:170,196`)
- `build-zip.sh:8-11` → "The zip holds every file git tracks here (minus dev/, tests/ and
  these scripts)." Delete "plus the card template's assets/nomad-zim.js ... sha256" and "or
  to those two assets".
- `run.sh:8-9` delete the `== zim_indexer.js` echo and `node "$here/tests/indexer_test.js"`.
  The header comment `:2-3` ("Needs python3, node and git") → "python3 and git".
- Rebuild the zip: `tools/card-tools/build-zip.sh` and commit it.
  `tools/card-tools/check-zip.sh` (CI) fails otherwise.
- `README.md`: see sec. 9.

### 4.9 `tools/ui-removed.txt`

Append, one per line:
```
/archive.html
/zim-sw.js
/assets/nomad-zim.js
/assets/zim-frame.js
/assets/xzwasm.min.js
/assets/fzstd.min.js
```
That is 6 removes; the file has 1 path today (`/Nomad-Card-Tools.zip`). See sec. 7.

### 4.10 Tests and CI

- `tools/guardtest/guardtest.cpp` (scratch copy: 384 → 340 passed, 0 failed):
  - delete `:41-48`: the `zimParts`/`zimPart` helpers and their comment, plus one blank line
  - delete `:207-213`: seven `/Archive/.nomad-zim/...` and `/Archive/wikipedia.zim` guest
    cases. They pass by accident afterwards, but they claim "files the firmware ... act on",
    which is no longer true.
  - delete `:286`: `admin("/Archive/.nomad-zim/manifest.json")`. `:287` already covers a
    dot folder.
  - `:297` `T(open_("/Archive/.nomad-zim/manifest.json", NV_SAVE) == NW_SET_PASSWORD);` →
    `T(open_("/Music/Album/cover.jpg", NV_SAVE) == NW_SET_PASSWORD);`. Verified to pass.
  - delete `:444-496`: the blank line, the `// --- ZIM manifest parts` block and the two
    `{ ... }` blocks after it, up to the closing `}` before the blank above `printf`.
- `tools/pagetest/run.sh:19-20` delete the two `zim_*` lines.
- `tools/pagetest/check_pages.py:84` message → `"assets/nomad-epub-guard.js must be plain
  ASCII"` (or guide 05 deletes the check with the file).
- `tools/uitest/make_vectors.py:36` (optional): `"/assets/zim-frame.js"` →
  `"/assets/plyr.min.js"`. Order stays sorted; `uitest.cpp:117` checks only entry 1. The
  vectors are generated at run time, so there's nothing to regenerate. The scratch copy
  passed uitest (79/79).
- `.github/workflows/firmware.yml:82`: remove `tools/zimtest/run.sh ` from the `for t in`
  list. The `[ -e "$t" ]` guard means CI wouldn't fail either way. The shellcheck glob
  `tools/*/run.sh` (`:77`) needs no change.

---

## 5. Shared touchpoints

| Registry | Exact entry | Line | Who else sits there |
|---|---|---|---|
| `kMenuPages` | `"archive"` (index 8) | `JcorpNomadProject.ino:2470-2471` | 01,03,04,05,06,07,08 |
| `kMenuPageNames` | `"Archive"` (index 8, parallel) | `:2478-2479` | same |
| `pageIndexForFile` files table | `{ "/archive.html", "archive" }` | `:2530` | same |
| `kPageRoutes` | `{ "archive", "/archive.html" }` | `:7345` | same |
| `/api/menu` JSON | `"archive":` | `:4310` | 01 maps, 04 games, 07 translate, 08 cookbook/workshop |
| `menuDirHas` modes | `MENU_ZIM` | `:4268,4283` | 01 (`MENU_MAP`) |
| onNotFound range routing | `url.startsWith("/Archive/")` | `:7403` | 01 (`.pmtiles`, `/Maps/*.bin`), 05 (`/Books/`) |
| onNotFound file prefixes | `url.startsWith("/Archive")` | `:7413` | 01, 04, 05, 06 |
| `nomadCacheFor` "ours" list | `/zim-frame.js` | `:6538` | 04 (`mp-client.js`) |
| front-handler OPTIONS rule | `/zimview/` exception | `NomadGuardWeb.h:147-149` | Play on TV (kept) |
| write-rule comment | `Archive (and its .nomad-zim index)` | `NomadGuard.h:373` | 01, 07, 08 |
| status kinds | `SK_ARCHIVE`, icon, colour, folder map | `NomadStatus.h:31-34`, `NomadStatus.cpp:30,66,81,178` | 01,04,05,06,07,08 |
| icon sources | `k-archive.svg` | `tools/screen/icons/` | same |
| Usage counters | positional `pages` array | `NomadUsage.h:25,105,114,149` | everyone who edits `kMenuPages` |
| admin Pages table | `['archive','Archive']`, `DL_PAGES 'archive'` | `admin.js:1634,1641` | all |
| admin Usage names | `archive: 'Archive'` | `admin.js:2693` | all |
| template UI config | `"archive"` in hiddenPages | `SD_Card_Template/.system-ui.json` | 01,03,04,07,08 |
| home tiles | Archive tile; `optional`; `TILE_KEYS`; `runSix`; `applyTileStates` `set(...)`; More card comments | `menu.html:92,248,264,1413,1429,1435,1465,1483-1491` | 01,03,04,07,08 |
| home search | archive section (only Archive appends a second section) | `menu.html:1294-1311` | — |
| card tools menu | two MENU entries | `nomad-tools.py:39-44` | 01, 04, 07 |
| card check | `_check_maps(root) + _check_archive(root)` | `add_media.py:354` | 01 |
| `_ELSEWHERE` | `"archive"` | `add_media.py:386-388` | 01 (`"maps"`) |
| card zip extras | `FROM_TEMPLATE`, `PINS` | `cardzip.py:58-59` | — |
| pip requirements | `zstandard` | `requirements.txt` last line | 01 (`osmium`, `pmtiles`, `numpy`) |
| PC indexer skip list | `"Archive"` | `build_index.py:33` | — (decision D1) |
| CI suite loop | `tools/zimtest/run.sh` | `firmware.yml:82` | others' suites |
| `ui-removed.txt` | 6 paths | — | every guide appends |
| security decision D11 | "/zimview/ is the one CORS exception" | `docs/security-fixes/README.md:215-225` | Play on TV text in it stays |

**`/config/usage.json` (must be handled by whoever edits `kMenuPages`, possibly all at
once).**
- `nomadUsageSave` writes `d["pages"]` as a plain array in `kMenuPages` order
  (`NomadUsage.h:104-105`).
- `nomadUsageLoad` reads it back by position (`:148-149`).
- Deleting index 8 ("archive") moves translate, cookbook, workshop and chat down one slot.
  Deleting books (3) and files (5) too moves gallery from slot 4 to 3, so Gallery would
  inherit Books' all-time count.

Recommended fix, once, in the first guide that edits `kMenuPages`:
- save `pages` as an object keyed by page name (`pg[kMenuPages[i]] = …`, the same shape
  the live view already uses at `:114`) and add a `"pv":2` key
- on load, if `pages` is an array (old file), map it through the **old** 13-name order
  (`movies shows music books gallery files games maps archive translate cookbook workshop chat`)
  and keep only names still in `kMenuPages`

Otherwise, accept and document that all-time per-page counts reset or shift once.
`hiddenPages` needs nothing: unknown names are kept and ignored (`:2568-2572`, `pageBit`
returns 0). `dlOff`/`ulOff` unknown names are dropped on the next save (`:2584`).

---

## 6. Firmware impact

**Routes removed** (6 registrations):

| Method | Path | Handler | Line |
|---|---|---|---|
| GET, HEAD | `/zimview/*` | `zimsrv::onRequest` | `NomadZimServe.h:836` |
| OPTIONS | `/zimview/*` | lambda (CORS `*` preflight) | `NomadZimServe.h:840-849` |
| GET | `/api/zimserve` | lambda (stats JSON) | `NomadZimServe.h:850-872` |
| GET | `/api/archive-list` | `handleArchiveList` | `JcorpNomadProject.ino:7270` (def `:4059`) |
| GET | `/archive.html` | `serveProtectedFile` via `kPageRoutes` | `:7345` → `:7368` |
| GET | `/archive` | same | `:7345` → `:7369` |

`/api/menu` (`:7804`) stays, without the `archive` key.

After removal:
- `/archive` and `/zimview/...` (no dot) fall through to `index.html`/`appleindex.html`
  (`:7443-7453`).
- `/archive.html` and dotted `/zimview/` paths go to the file branch and get the
  missing-file answer.

**Tasks.** `"zim"` (12,288 B stack, prio 3, core 1) and `"unzip"` (12,288 B, prio 2,
core 0). Both are created at boot in `nomadZimRegister` (`NomadZimServe.h:831-832`) with
PSRAM stacks (`nomadCreateTask`, `ino:319-327`). Not created in safe mode level 2.

**Queues.** `g_q` (96 × `Msg`) and `g_uq` (192 × `Msg`), `xQueueCreateWithCaps` in PSRAM
(`:827-828`).

**Locks.** `portMUX g_unpinMux` (`:379`). The ZIM code also takes the shared `sdMutex`; no
mutex of its own.

**Allocations claimed at boot (all PSRAM)** (`:812-835`):
- **cluster arena** `2 × 2304 KB = 4,608 KB` (72 × 64 KB pages, `NomadZimCore.h:318-322`)
  plus `int16_t[72]` owner map, via `claim()` (`:825`); ×3 on a >16 MB PSRAM part
- the `nzim::Clusters` object with 48 slots
- the unpin counters (48 × 2 B)
- the policy block (640 B)
- the two queues
- two 12 KB task stacks

About **4.7 MB of PSRAM** goes back to the system. The arena comment says "an S3 keeps
~3.7 MB for the rest" (`NomadZimServe.h:824`).

**Allocated on first use (PSRAM unless noted):**
- manifest text (≤ 4 MB, `:173`)
- per open archive (≤ `MAX_OPEN` 6): the mime list (≤ 2,561 B) and a 512 × 128 B = 64 KB
  lookup cache (`NomadZimCore.h:98,113`)
- up to 3 zstd decoder contexts (~230 KB each) with 16 KB input buffers
- oversize-cluster buffers up to 32 MB
- per-file copies (≤ 1.5 MB total, `:62`)
- one transient 4 KB DMA-capable **internal** buffer per card read (`NomadZimServe.h:99`)
- internal RAM per open archive: `NomadFile64` handles plus `Arc` objects

**Globals/statics** (in `zimsrv` and `nzim`, gone with the headers):
- `g_task`, `g_utask`, `g_q`, `g_uq`, `g_clusters`, `g_slots`, `g_open`
- `g_manBuf`/`g_manLen`/`g_gen`/`g_tick`/`g_lastCheck`/`g_manifestSize`
- `g_dma`, `g_pol`/`g_polHost`, `g_unpins`, `g_closeLater`
- the `s_*` counters
- `nzim::hooks`

**NVS keys:** none. **Settings keys:** none (grep of `zim|archive` in `Preferences`/settings
code finds none). **UI config:** page key `archive` (see sec. 5).

**Card files the firmware reads:** `/Archive/.nomad-zim/manifest.json`
(`NomadZimServe.h:36`), the part files it names, and directory listings of `/Archive`
(`handleArchiveList`, `menuDirHas`). Nothing on the card is written by the ZIM firmware.

**Boot work removed:** the hook setup, arena claim, queue and task creation and the policy
block in `nomadZimRegister` (called at `ino:8794`, after `nomadUsageRegister`, before
`nomadChatRegister`). The "[zim] no room for the archive arena" log line goes too.

**Kept firmware that called into the feature:**
- `ino:6562` (include)
- `ino:8794` (register)
- that's all. No other file references a `zimsrv::` or `nzim::` symbol (grep).

**What the feature used that is now dead:**
- `archiveTypeForExt` (`ino:4044`), `MENU_ZIM`, `handleArchiveList`
- the `NomadGuard.h` ZIM part rules
- `src/xz`, `src/zstd`

Everything else it used stays (sec. 4.1 F1). `streamDmaFree` and `nomadFillStalled` lose
one caller each but keep others.

**Include-order / compile consequences:**
- `NomadZimServe.h` included `NomadGuard.h` itself (`:26`); NomadGuard.h is still included
  elsewhere, so nothing changes.
- `NomadZimCore.h:30-34` used `__has_include("src/zstd/zstd.h")`. With both gone nothing
  looks for zstd.
- Removing the include before deleting the files keeps every intermediate commit building.
- `Deferred` subclassed `AsyncWebServerResponse`; no library patch was made for it (grep of
  `src/AsyncWebServer` for zim, deferred or nomad finds only unrelated NOMAD PATCHes).

**Behavior change in kept code:** `/Archive/*` reads are no longer treated as streams
(F5). An old ZIM can still be downloaded whole as a plain file
(`/media?file=/Archive/x.zim` or `/Archive/x.zim`), like any other root folder.

---

## 7. Units and cards already in the field

- **Interface files on the card.** Interface updates cover root files with an extension and
  `/assets/**` (`tools/ui-manifest.py:75-82,107-121`). The 6 removed interface files are
  deleted automatically on update when the previous release listed them
  (`ui-manifest.py --previous`). Listing them in `tools/ui-removed.txt` (4.9) also covers
  cards that skip a release. **6 removes against the 512 limit** (7 with the existing line).
- **`Travel-Card-Tools.zip`** is an interface file and is replaced by the rebuilt zip.
- **Sample content and people's own ZIMs.** `/Archive/**` is not an interface path, so
  updates never touch it. Every v1.0.x card keeps the 15 MB sample, `.nomad-zim/` and any
  multi-GB ZIMs. That's intended (it's the person's content).
  - The firmware stops reading them: the archive tile is gone, `/api/menu` has no archive
    key, and the status ring counts the folder as Other (module S) or Archive (no module S).
  - Indexing still skips `/Archive` (decision D1, recommended).
  - Release notes should tell owners they can delete `/Archive` from the card to free the
    space. Do **not** add `/Archive/...` paths to `ui-removed.txt`: they are not interface
    paths, so the device would refuse them (`path_problem` → "not an interface file").
- **Settings that name the section.** `/.system-ui.json` may hold `"archive"` in
  `hiddenPages` and `dlOff`; harmless (sec. 5). `/config/usage.json` holds a positional page
  array; see sec. 5.
- **Bookmarks.** `/archive` (and `?a=&c=&b=` deep links from old search results) lands on
  the home page. `/archive.html` gets the missing-file answer. Optional nicety: a
  `server.on("/archive.html")` redirect to `/`. Not recommended: it puts a route back.
- **Browser caches.** Pages are `no-cache`, so the next load of `menu.html` is the new one.
  Library assets were `public, max-age=600` (`ino:6541`); a cached `nomad-zim.js` lives at
  most 10 minutes and nothing loads it any more.
- **localStorage/sessionStorage.**
  - `nomadMenuTiles.v1` may keep `archive:true`; harmless (4.5).
  - `archive.html` itself stored only the shared `nomad_dark_mode` and `nomadLoadGuard:<path>`
    (session) keys.
  - No IndexedDB or Cache Storage use was found in `archive.html`, `nomad-zim.js` or `zim-sw.js`.
- **Service worker.** `zim-sw.js` registers with scope `/zimview/` (`archive.html:2143`),
  only when the page is a secure context and `fullMode()` reaches `zimWorker()`. It reaches
  it only on the online demo or on firmware without `"iso":1`:
  `_fullP = nomadServesZim().then((iso) => { _fullIso = iso; return iso || (onDemo() && zimWorker()); })`
  (`archive.html:2154`).
  - Released v1.0.0 (`d4261db`) and v1.0.1 (`9e23391`) both have `"iso\":1` in
    `NomadZimServe.h`, and Travel is plain http (`isSecureContext` false except on
    localhost). **So no phone in the field should have it registered.**
  - If one somehow does (a developer on localhost or with Chrome's "treat as secure" flag):
    its scope is `/zimview/` only, so it controls no kept page.
  - The browser's update check for `/zim-sw.js` gets a non-script answer. Per the Service
    Worker spec, a failed update keeps the old worker; it does not unregister. Browser
    behavior is UNVERIFIED here.
  - Inside it, `fetch('/api/zimserve')` 404s, so it tries to read ZIMs itself and fails on
    pages nobody visits.
  - Users can clear it in browser site settings. A self-unregistering stub `zim-sw.js`
    (`self.registration.unregister()`) would actively remove it, at the cost of keeping a
    file. Recommended: no stub, given the registration conditions above.

---

## 8. Tests

- **Delete:**
  - `tools/zimtest/` (whole suite)
  - `tools/pagetest/zim_app_bridge_test.mjs`, `zim_isolation_test.mjs`
  - `tools/card-tools/tests/indexer_test.js`, `zimfixture.js`
- **Edit:**
  - `tools/guardtest/guardtest.cpp` (4.10; 44 fewer assertions, tested)
  - `tools/pagetest/run.sh:19-20`
  - `tools/pagetest/check_pages.py:84`
  - `tools/card-tools/run.sh:8-9`
  - `.github/workflows/firmware.yml:82`
  - optional `tools/uitest/make_vectors.py:36`
- **Kept suites that still compile edited headers:** `guardtest` and `uitest` include
  `NomadGuard.h`. Both pass in the scratch copy after the 4.2 edit (340/340, 79/79).
  `webtest` doesn't include the guard headers; its empty-handler grep covers all `*.h`.
  Removing two headers can't add an empty handler.
- **New checks worth adding** so the feature can't come back quietly, for example as a
  step in `tools/pagetest/run.sh` or a small script CI runs:
  - `test ! -e SD_Card_Template/archive.html -a ! -e SD_Card_Template/zim-sw.js`
  - `! git grep -n -I -E 'zimview|/api/zimserve|/api/archive-list|nomad-zim\.js|NomadZim' -- firmware SD_Card_Template tools/card-tools`
  - `! git ls-files firmware/JcorpNomadProject/src | grep -E '/(xz|zstd)/'`

---

## 9. Documentation and strings

**README.md**
- `:51` delete the "ZIM archives are sandboxed and checked" bullet.
- `:72-74` delete the "Offline Encyclopedia" bullet. Guides 01/07/08 handle the rest of the
  "Offline libraries" list; the heading goes when its last bullet goes.
- `:184` → "(Maps and Translate packs get prepared ...)" by 01/07; here drop "ZIMs, ".
- `:190` drop "Archive, " from the hidden-pages list.
- `:283-286` delete the `/Archive` folder-structure block (4 lines, plus the blank line).
- `:300` delete the "Archives: `.zim` ..." format bullet.
- `:311` "ZIM archives, maps and translation packs" → drop "ZIM archives, ".

**docs/INSTALL.md**
- `:694` drop "Archive, ".
- `:698` delete "a small offline Wikipedia sample in `Archive/`, ".
- `:714-715` "ZIM archives, maps and translation packs need preparing ...; dropping a
  `.zim` in `Archive/` isn't enough." → drop the ZIM parts.
- `:718` delete "adds ZIM archives, ".
- `:747` drop "Archive, ".
- `:826` delete the sentence "Don't run Card Tools' **Speed up archives** over USB mode; use
  a card reader for that."
- `:905` delete the `bash tools/zimtest/run.sh` line.

**todo.md**
- `:246` drop "Archive, ".

**todo-plan.md** (a dated plan; add a note rather than rewrite, per its own `:54` convention)
- `:36` "zimtest, " and `:78` "ZIM isolation, " are stale suite names.
- `:289` `zim_indexer.js:110,125`: file deleted.
- `:440` drop "ZIM, ".
- `:529` `NomadZimServe.h:814`: file deleted.
- `:605,635` the "Show Translate, Maps and Archive" default-page decision is moot for Archive.

**THIRD-PARTY-NOTICES.md**
- Delete rows `:26` (XZ Embedded), `:27` (Zstandard decoder), `:51` (`fzstd.min.js`),
  `:52` (`xzwasm.min.js`) and `:89` (`Archive/wikipedia_en_100_nopic_2026-07.zim`, Kiwix,
  CC BY-SA).
- `:91` (`Books/MobyDick.epub`, Project Gutenberg) belongs to guide 05.
- No separate Kiwix or openZIM licence entry exists.

**LICENSING.md**: no mention.

**docs/play-on-tv.md**
- `:47` "a second, narrow exception to 6.5's "no CORS" (after `/zimview/`...)" → "the one
  narrow exception to 6.5's "no CORS"".

**tools/card-tools/README.md**
- `:4` delete "adds offline Wikipedia, ".
- `:35` delete the "Offline libraries" table row.
- `:63` "It checks **Maps** and **Archive** too." → "It checks **Maps** too." (01 may drop it).
- `:67-95` delete sections "### 3. Add ZIM archives" and "### 4. Speed up archives" with
  their three images.
- **Renumber** sections 5-16 to 3-14, and every anchor in the table at `:34-39`
  (`#5-pictures` → `#3-pictures`, ... `#16-format-a-card` → `#14-format-a-card`) and any
  other in-text anchor. Guides 01/07 remove more sections: coordinate one renumbering pass.
- `:254` "add your media and archives first" → "add your media first".
- `:257` drop "Archive, ".
- `:292-293` delete the `/Archive` half ("Use *Add ZIM archives* for `.zim` files, and").
- `:305` delete the **Node.js** requirement bullet.
- `:328-329` delete the two command examples.
- Screenshots `02-main-menu.png` (shows items 3 and 4) and `20-check-card-fresh.png` (shows
  "/Archive 1 shown"): retake after all guides land, or accept them as stale. Note them in
  todo.md.

**Firmware and tools strings and comments:** listed in 4.1 F7, 4.4, 4.7, 4.8. The user-visible
strings that disappear with deleted files include:
- the "Not in this archive" / "Couldn't open this page" notes
- `[zim]`, `[ARCHIVE]` and `[Stream] Archive single-handle` log lines
- the card tools' "Run 'Add ZIM archives'..." advice

**docs/security-fixes/** (decision records; add a dated note, don't rewrite history, the
convention named in `todo-plan.md:54`)
- `6.4-zim-archives-and-card-tools.md` (140 mentions): add at the top "2026-11-29: the
  Archive section was removed (media-only cleanup, guide 02); this record is historical."
- `6.2-guest-write-policy.md` (66 mentions; §4.5 ZIM part validation, `:8,23,74-104,301-348,
  360-362,390,399-409,462-514,564-565,600,620-622`): same note, naming §4.5 as removed.
- `6.3-…:18,582`, `6.5-…:26,44,65,71,73,116,473,501,536`, `R-ui-redesign-spec.md:105`:
  one-line note each.
- `README.md`:
  - **D11 at `:215-225`** must be amended, because it states a live rule ("`/zimview/` is
    the one CORS exception", and the acceptance grep "exempts `NomadZimServe.h` only"). Add
    a dated line: "2026-11-29: `/zimview/` removed; Play on TV's
    `Access-Control-Allow-Origin: https://www.gstatic.com` is now the only CORS exception;
    the acceptance grep exempts `NomadCast.h` only."
  - Lines `:35,49,60,77,203,234,236,244,247,248,281,302,312,407,430-435,444-445,454,467`
    are history; covered by one note under the 6.4 row (`:77`).

---

## 10. Proof of removal

Run from the repository root after the work. Each must print nothing unless noted.

```sh
# files gone
git ls-files | grep -E '(^|/)(archive\.html|zim-sw\.js|nomad-zim\.js|zim-frame\.js|xzwasm\.min\.js|fzstd\.min\.js|NomadZim(Core|Serve)\.h|import_zim\.py|zim_engine\.py|zim_prepare\.py|zim_indexer\.js|indexer_test\.js|zimfixture\.js|zim_(app_bridge|isolation)_test\.mjs)$'
git ls-files SD_Card_Template/Archive tools/zimtest tools/card-tools/zim firmware/JcorpNomadProject/src/xz firmware/JcorpNomadProject/src/zstd
git ls-files tools/card-tools/docs/screens | grep -i zim

# code references (firmware, template, tools, CI)
git grep -n -I -i -E 'zimview|zimserve|archive-list|nomad-zim|zim-frame|zim-sw|xzwasm|fzstd|NomadZim|nzim::|zimsrv|MENU_ZIM|archiveTypeForExt|handleArchiveList|NOMAD_NO_ZIMSERVE|nomadZimPart|NOMAD_ZIM_MAX|zimtest|import_zim|zim_prepare|zim_engine|zim_indexer|zstandard' -- firmware SD_Card_Template tools .github ':!SD_Card_Template/Travel-Card-Tools.zip'
#   expected: nothing

git grep -n -I -E '"archive"|'"'"'archive'"'"'|data-bucket="Archive"|SK_ARCHIVE|k_archive|k-archive' -- firmware SD_Card_Template tools
#   expected: nothing (with module S); without module S only NomadStatus.h/.cpp, nomad_status_icons.c, preview.cpp

git grep -n -I -E '/Archive|\.zim\b' -- firmware SD_Card_Template tools
#   expected exceptions only: JcorpNomadProject.ino:876 and tools/card-tools/build_index.py:33 (decision D1)

git grep -n -I -E 'src/(xz|zstd)|zstd\.h|xz\.h|ZSTD_|xz_dec' -- . ':!docs/security-fixes'
#   expected: nothing

unzip -l SD_Card_Template/Travel-Card-Tools.zip | grep -i -E 'zim|fzstd'
#   expected: nothing

# words (user- and developer-visible)
git grep -n -I -i -E 'offline encyclop|wikipedia|kiwix|openzim|gutenberg, ted|ZIM archive|Speed up archives|Add ZIM' -- README.md docs/INSTALL.md todo.md tools/card-tools SD_Card_Template firmware THIRD-PARTY-NOTICES.md
#   expected exceptions: THIRD-PARTY-NOTICES.md Gutenberg line for Books/MobyDick.epub (guide 05)

# suites
bash tools/guardtest/run.sh        # 0 failed
bash tools/uitest/run.sh           # 0 failed
bash tools/card-tools/run.sh       # zip matches, unit tests OK
bash tools/pagetest/run.sh
bash tools/webtest/run.sh
tools/build.sh                     # both boards build; record image size vs baseline
```

On a device (tester):
- `curl -s http://<ip>/api/menu` has no `archive` key.
- `curl -si http://<ip>/api/zimserve` and `/api/archive-list` do not answer JSON (they get
  the index page).
- `curl -si -X OPTIONS http://<ip>/zimview/0/` gives 204 with `Allow` and **no**
  `Access-Control-Allow-Origin`.
- `/api/health` or `/bench/memwhy` shows about 4.5 MB more free PSRAM than v1.0.1.
- The serial log has no `[zim]` line at boot.
- A card with an old `/Archive` folder boots, indexes and plays media normally.

---

## 11. Order of work, and what depends on other guides

1. Firmware F1 + `NomadGuardWeb.h`: remove the include and register call, fix the OPTIONS
   rule, delete the two headers and `src/xz`, `src/zstd`. The build works.
2. `NomadGuard.h` ZIM block plus the guardtest edits (same commit, or guardtest stops
   compiling).
3. The rest of the `.ino` (F2-F7), comment fixes 4.4. Agree the `kMenuPages`/usage.json
   approach (sec. 5) with the other guides **before** this commit. Ideally one commit edits
   `kMenuPages`, `kMenuPageNames`, the pageIndexForFile table, `kPageRoutes`, `admin.js`
   and the usage migration for every removed section at once.
4. Template: delete the 6 files and `Archive/`; edit `menu.html`, `admin.js`,
   `.system-ui.json` and comments; append `ui-removed.txt`.
5. Card tools: delete files, edit, regenerate `requirements.lock`, rebuild the zip (last,
   after any other guide's card-tools edits in the same batch).
6. Tests and CI cleanup; docs.
7. Module S, coordinated with every guide that removes a status kind. One icongen run.

Depends on or touches other guides:
- 01 Maps: `/api/menu`, `menuDirHas`, onNotFound routing, `add_media.py:354`, `_ELSEWHERE`,
  `media_types.py`, the README tables, `maps-basic.html:142` / `add_media.py:233`
  "streetzim" (a map type, not ours), `route-app.html:285` comment
- 04 Games: `nomadCacheFor`, `/api/games-list` lines next to ours
- 05 Books: `/Books/` routing, the shared readers, `nomad-epub-guard.js` comments,
  `check_pages.py:84`, the THIRD-PARTY Gutenberg line
- 07 Translate: `nomad-xlate.js` comments, `nomad_common.Progress` users
- 03/08: the More card and menu registries

---

## 12. Risks, unknowns and questions for the owner

1. **usage.json shift** (sec. 5). Decide: migrate (recommended) or accept a one-time
   mis-attribution of all-time page counts.
2. **Decision D1: keep the `/Archive` index skip?** Recommended keep: field cards hold big
   ZIM folders, and the PC indexer must match. The alternative removes `ino:876` and
   `build_index.py:33` together.
3. **Old ZIMs stay reachable as plain files** through `/media` and onNotFound, like any
   folder. Visitors can't list `/Archive` without the admin file browser, but anyone who
   knows a name can download it. Acceptable? The owner may prefer release notes telling
   people to delete `/Archive`.
4. **Flash saving is an estimate** (130-170 KB from host builds). Verify with
   `tools/build.sh`.
5. **Service worker** spec behavior on a failed update (old worker kept) was not tested in a
   real browser. It matters only for a phone that registered it, which released firmware
   never caused.
6. **`requirements.lock` regeneration** needs `uv` and network access, neither checked here.
   The hand-edit fallback is described in 4.8.
7. **Screenshots** `02-main-menu.png` and `20-check-card-fresh.png` show the removed jobs.
   They need retaking after all guides land (they already say "Nomad", so they are stale
   anyway).
8. **Module S** (status kind) is optional. Skipping it leaves an orange "Archive" legend
   entry for old cards.
9. **Brief corrections:**
   - the CORS exception is in `NomadGuardWeb.h:147-149` and `NomadZimServe.h:349-356,
     840-849`, not `NomadNetGuard.h`
   - `zim-sw.js` was never registered by released firmware
   - `nomad-epub-guard.js` and pdf.js are not orphaned by this guide: Books still loads them

---

## 13. Search log

**Read in full:**
- firmware: `NomadZimCore.h`, `NomadZimServe.h`, `NomadNetGuard.h`, `src/xz/xz_nomad.c`,
  `src/zstd/zstd_decoder.c`, both `src/*/README.md`, `CMakeLists.txt`, `sketch.yaml`,
  `filelist.txt`, `build_opt.h`
- card tools: `nomad-tools.py`, `requirements.txt`, `dev/cardzip.py:1-140`, `build-zip.sh`,
  `run.sh`
- `tools/zimtest/run.sh`, `tools/pagetest/run.sh`, the brief

**Read in part (ranges cited above):**
- `JcorpNomadProject.ino`: `:138-200, 300-345, 560-575, 860-895, 1012-1022, 1360-1380,
  2455-2595, 3600-3700, 4020-4330, 5158-5245, 6525-6570, 7262-7470, 8352-8362, 8785-8800`
- `NomadGuard.h:155-215, 355-400, 460-532`
- `NomadGuardWeb.h:130-200`
- `NomadPageBody.h:1-20`
- `NomadBench.h:975-1000`
- `NomadSupport.h:30-45`
- `NomadStatus.h:25-40`
- `NomadStatus.cpp:20-95, 165-185`
- `NomadUsage.h:15-35, 95-150`
- `menu.html:88-121, 244-520, 1250-1530`
- `archive.html:1-16, 2105-2175` plus greps of scripts, storage and API calls
- `zim-sw.js:1-80`
- `admin.js:1625-1650, 2685-2700`
- `nomad-utils.js:735-742`
- `shows.html:1076-1084`
- `add_media.py:250-290, 345-410`
- `nomad_common.py:1-14, 78-110, 372-392`
- `build_index.py:28-38`
- `media_types.py:18-30`
- `requirements.lock` (package list and via lines)
- `tests/test_requirements_lock.py:1-60`
- `guardtest.cpp:36-50, 200-300, 440-500`
- `firmware.yml:60-100`
- `check_pages.py:1-95`
- `uitest/run.sh`, `uitest.cpp:110-125`, `make_vectors.py:25-45`
- `tools/ui-manifest.py:70-130`
- `tools/screen/icongen.py` (grep), `preview.cpp:70-90`
- README and INSTALL ranges in sec. 9
- `todo-plan.md:283-292, 524-531`, `todo.md:240-248`
- `tools/card-tools/README.md:28-66, 298-310`

**Images viewed:** `tools/card-tools/docs/screens/02-main-menu.png`, `20-check-card-fresh.png`.

**Searches (git grep unless noted; counts are files or hits at baseline):**
- `-i 'zim|kiwix|openzim|wikipedia|\bwiki\b|encyclop|gutenberg|xapian|xzwasm|fzstd'`, all
  tracked files: 63 files. Every file was triaged.
  - False positives: `maplibre-gl.mjs` (5, "azimuth"-like), `nomad-model.js:448`
    ("azimuth"), `6.1…:42` (wiki.wireshark), `INSTALL.md:82` (Waveshare wiki),
    `THIRD-PARTY:95-96` (Wikimedia photos for Games, guide 04),
    `zstddeclib_impl.h` (4, inside the deleted folder)
  - `maps-basic.html:142` and `add_media.py:233` "streetzim": a map type, guide 01
- `-i 'archive'` excluding `src/`: 80 files. Triaged.
  - Not ZIM: `uncompress.js`, `libunrar.js` (both copies), `comics.html`, `books.html:1280`
    and `files.html` (zip/rar "archive" icons, guides 05/06)
  - Not ZIM: `games_prepare.py:38`, `pmtiles_extract.py`, `nomad-maps.js`, `pmtiles.js`,
    `protomaps-leaflet.js`, `epub.min.js`, `pdf.worker.min.js`, `nomad-epub-reader.js`
  - Not ZIM: `tools/build/lock.py`, `toolchain.lock`, `tools/build.sh`,
    `tools/release/publish.sh`, `fwtest/run.sh`, `sketch.yaml` ("archive" = toolchain
    tarballs or `git archive`)
  - Not ZIM: `6.7…` (git archive), `U-update…:82`, `building-and-verifying.md`
- `src/xz|src/zstd|xz_nomad|zstd_decoder|zstddeclib|xz\.h|zstd\.h|XZ_|ZSTD`: 9 files, all
  listed in 3.1.
- `-i 'inflate|miniz|gzip|decompress|uncompress|lzma|tinfl|\.gz\b'` in firmware: only the
  gz sibling serving and NomadGuard ext peel.
- `serviceWorker|zim-sw|getRegistrations|unregister|caches\.` in the template: registration
  only in `archive.html:2124-2143`; `gallery.html:278` (its own caches, unrelated).
- Symbol fan-out checked one by one, each found only in the deleted headers and the cited
  lines:
  - Core and server: `streamDmaFree`, `nomadFillStalled`, `nomadCreateTask`, `NomadFile64`,
    `g_benchNoFillGuard`, `g_benchBadRead`, `NOMAD_NO_ZIMSERVE`, `g_safeDeep`,
    `XZ_INTERNAL_CRC32`, `xz_dec`, `nomadZimPart`, `NOMAD_ZIM`
  - Sketch helpers: `escapeJsonString`, `archiveTypeForExt`, `handleArchiveList`, `MENU_*`,
    `kMenuPages`, `kMenuPageNames`, `pageBit`, `pageIndexForFile`, `USAGE_PAGES`, `SK_*`,
    `STATUS_SEGS`, `statusKindForFolder`, `k-archive`/`k_archive`
  - CORS and preflight: `Access-Control`, `HTTP_OPTIONS`, `g_nomadPreflightHook`, `D11`
  - Web side: `NomadZim`, `NomadArchiveIndex`, `nomadZim`, `__archives`,
    `wikipedia_en_100`, `.nomad-zim`, `remap-pending`, `/api/menu`, `/api/archive-list`,
    `/api/zimserve`, `/zimview`, `archive.html`, `"/archive"`, `ic-globe`, `loadScriptOnce`
  - Card tools and tests: `zstandard`, `compression.zstd`, `node` in card tools, `.plan(`,
    `.step(`, `zimfixture`, `indexer_test`, `zim_app_bridge`, `zim_isolation`, `zimtest`
- Task names `"zim"`, `"unzip"` and log prefixes `[zim]`, `[ARCHIVE]`: only in the deleted
  header and `ino:4158`.
- NVS or settings keys containing zim or archive: none.
- `unzip -l SD_Card_Template/Travel-Card-Tools.zip`: 10 ZIM-related entries (`zim/` folder
  plus 3 files, `import_zim.py`, `zim_engine.py`, `zim_prepare.py`, 3 screenshots).
- `git show d4261db:` and `9e23391:` (v1.0.0 and v1.0.1) of `NomadZimServe.h` and
  `archive.html`: both have `iso":1` and the same register call.

**Scratch-copy runs** in `/tmp/claude-0/-home-user-travel/0e8f1b1d-e67c-5d5a-a860-4bf3e8a5e6de/scratchpad/agents/02/tree`:
- guardtest at baseline: 384/0. After the 4.2 and 4.10 edits: 340/0.
- uitest after the 4.2 edit: 79/0.
- card tools after the 4.8 deletions and edits: zip rebuilt with 0 zim entries;
  `run.sh` OK (29 tests).
- Host size builds of zstd, xz and the core in
  `/tmp/claude-0/-home-user-travel/0e8f1b1d-e67c-5d5a-a860-4bf3e8a5e6de/scratchpad/agents/02/sz`.

**Dead ends:**
- no Xtensa toolchain or arduino-cli, so no firmware build or real flash size
- no browser test of service worker behavior
- `requirements.lock` regeneration not attempted (no uv or network)
- `zimtest`/pagetest zim suites not run (being deleted)
