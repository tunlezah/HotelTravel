# 04 Games: removal guide

Baseline commit `ecaa43cd209c3cfedd163482529b4a0f952d3acd`, researched 2026-11-29. Every line number
below is at that commit.

**Summary.**
1. What goes: the Games page (`games.html`), the built-in games in `SD_Card_Template/Games/` (27 files,
   29,416,209 bytes, 28.8 MB of it `Freedoom.wad`), EmulatorJS and its six cores (`SD_Card_Template/EmulatorJS/`,
   45 files, 27,922,647 bytes), two-player rooms (`/api/mp/*`, `assets/mp-client.js`), `chess.min.js`,
   `tenuki.min.js`, the shared Whiteboard (`/.whiteboard`), the ".gz sibling" ROM serving, `/api/games-list`,
   the "Speed up games" card tool, and the emulator licence warnings.
2. Size: 80 files deleted (about 57.4 MB of the template), 4 `/api/mp/*` routes + `/api/games-list` + the
   `/games` and `/games.html` page routes removed, about 38 files edited.
3. Also on the Games page and easy to miss: **Toolkit** (timers, stopwatch, dice, unit converter, calculator,
   metronome, ...) and the **Watch Together** card. Both go with it (Watch Together itself lives in `watch.html`,
   guide 03).
4. **Biggest risk: do not take `/emulatorjs` out of `isInterfacePath()` (`NomadGuard.h:165`) or out of
   `interface_path()` (`tools/ui-manifest.py:78`).** That rule is what lets the signed interface update
   *delete* the 45 EmulatorJS files from cards in the field. Take it out and the release tool refuses to build
   the update (proved below), and a device would refuse the manifest with `UI_E_PATH`.
5. Second risk: `/config/usage.json` stores page counts as a **positional array** in `kMenuPages` order. Taking
   `"games"` out of `kMenuPages` shifts every later page's all-time count onto the wrong name unless the load
   is migrated (shared with every guide that removes a page).

---

## 1. What this feature is

**A visitor sees** a Games tile on the home screen (hidden by default: `SD_Card_Template/.system-ui.json:1`
lists `"games"` in `hiddenPages`). The Games page (`/games`, `games.html`) shows:
- pinned "Built-in" cards, one per `.html` directly in `/Games` (order fixed by `BUILTIN_ORDER`,
  `games.html:209-210`): Watch Together (a redirect to `/watch.html`), Toolkit, Go, Connect Four, Chess,
  Tic-Tac-Toe, Whiteboard, Dots and Boxes, Crazy Eights, 2048, Minesweeper, Snake;
- ROM cards for every file in `/Games` (any depth) whose extension maps to an emulator (`deriveCore`,
  `games.html:245-288`), with a console filter, search, sort, size, and a per-phone "Recently played" row
  (`NomadPrefs` key `nomad:games:recent:v1`, `games.html:205`);
- DOOM: `Freedoom.wad` runs on the `prboom` core.

Tapping a ROM starts EmulatorJS in the page (`startGame`, `games.html:541-619`): it sets `window.EJS_*`,
loads `/EmulatorJS/data/loader.js`, which loads `emulator.min.js` and the core
`/EmulatorJS/data/cores/<core>-wasm.data` (or `-legacy-wasm.data`). Saves and caches go into the phone's
IndexedDB (`EmulatorJS-core`, `EmulatorJS-roms`, `EmulatorJS-states`, `EmulatorJS-bios`, and the IDBFS mount
`/data/saves`) and `localStorage` (`ejs-settings`, `ejs-<game>-settings`) — read from
`EmulatorJS/data/emulator.min.js`. Before a core is offered for N64/PS1 the page HEADs
`/media?file=/EmulatorJS/data/cores/...` (`games.html:294-315`). The menu's search opens a ROM with
`/games#play=<path>` (`menu.html:1342-1347`, `games.html:520-528`).

The two-player games (Chess, Go, Connect Four, Tic-Tac-Toe) load `/assets/mp-client.js`, which polls the
firmware's room store: `POST /api/mp/create`, `POST /api/mp/join`, `POST /api/mp/move` (also used for
"play again" with `reset:true`), `GET /api/mp/state`. Rooms are 8 fixed slots in RAM
(`JcorpNomadProject.ino:768-790`). Chess also loads `chess.min.js`, Go loads `tenuki.min.js`.

The Whiteboard (`Games/Whiteboard.html`) is the only page a visitor can make a root folder for: it
`/mkdir`s `/.whiteboard`, `/save`s its own layer `/.whiteboard/wb_<id>.json` (≤32 KB, ≤32 layers), polls
`/listfiles?dir=/.whiteboard`, and `/delete`s its layer. The firmware's guard allows this only while the
Games page is not hidden (`visitorPageOn`, `ino:2501`).

**The firmware** also: serves `Game.gba` from `Game.gba.gz` when only the `.gz` exists (`ino:7394-7399`,
for the card tool "Speed up games"), gives `/EmulatorJS/*` a one-day cache (`ino:6532`), trusts
`/Games/*.html` and `/EmulatorJS/*` HTML as interface (no CSP sandbox, `NomadGuard.h:417`), answers
`"games":true` in `/api/menu` unconditionally (`ino:4309-4311`), indexes `/Games` as a bucket, and counts
`/Games` + `/EmulatorJS` bytes as the "Games" kind on the device screen (`NomadStatus.cpp:177`).

**An admin sees** "Games" in the Pages table (`admin.js:1634`), a "Games" tile in the library statistics
(`admin.js:1841-1858`), "Games" in Activity's page counts (`admin.js:2692`), a "Clear whiteboard" button
(`admin.html:1203`, `admin.js:1786`), and the hint "Movies, Shows and the Games page" on the Watch Together
switch (`admin.html:1194`).

There is **no** COOP/COEP header, no `SharedArrayBuffer` support and no `Cross-Origin-*` handling anywhere in
the firmware (searched: 0 hits). `games.html:304-306` says so: the `-thread` cores need SharedArrayBuffer,
which Travel's pages never have, so EmulatorJS uses the non-thread builds.

---

## 2. Inventory

| Path | Action | What | Evidence |
|---|---|---|---|
| `SD_Card_Template/games.html` | DELETE | the Games page | read in full (632 lines) |
| `SD_Card_Template/Games/` (27 files) | DELETE | built-in games, covers, Freedoom | `git ls-files`, §3 |
| `SD_Card_Template/EmulatorJS/` (45 files) | DELETE | EmulatorJS 4.2.3 loader, cores, licences | `git ls-files`, §3 |
| `SD_Card_Template/assets/mp-client.js` | DELETE | multiplayer client | read; loaded only by 4 Games pages |
| `SD_Card_Template/assets/chess.min.js` | DELETE | chess.js 0.12.1 | loaded only by `Games/Chess.html:12` |
| `SD_Card_Template/assets/tenuki.min.js` | DELETE | tenuki 0.3.1 | loaded only by `Games/Go.html:12` |
| `tools/card-tools/games_prepare.py` | DELETE | "Speed up games" | read; imported only by `nomad-tools.py:22` |
| `tools/card-tools/docs/screens/60-speed-up-games.png` | DELETE | its screenshot | used only by card-tools `README.md:156` |
| `tools/pagetest/games_cores_test.mjs` | DELETE | EmulatorJS browser test | read; run by `pagetest/run.sh:24` |
| `tools/screen/icons/k-games.svg` | DELETE | screen icon source | `icongen.py:53` builds every `k-*.svg` |
| `firmware/JcorpNomadProject/JcorpNomadProject.ino` | EDIT | routes, room store, gz rule, cache rule, buckets, page lists, menu JSON, whiteboard /save, comments | §4.1 |
| `firmware/JcorpNomadProject/NomadGuard.h` | EDIT | whiteboard rules, sandbox trust list, comments | §4.2 (tested in a scratch copy) |
| `firmware/JcorpNomadProject/NomadStatus.h` | EDIT | `SK_GAMES`, `STATUS_SEGS` | `:31-34` |
| `firmware/JcorpNomadProject/NomadStatus.cpp` | EDIT | icon declare, kinds, colours, folder map | `:28, 65, 79, 177` |
| `firmware/JcorpNomadProject/nomad_status_icons.c` | REGENERATE | drops `nomad_icon_k_games` (`:1957-1982`) | `tools/screen/icongen.py` |
| `firmware/JcorpNomadProject/NomadUsage.h` | EDIT | positional page counts (migration) | `:25, 104-105, 148-149` |
| `firmware/JcorpNomadProject/NomadUiManifest.h` | KEEP-SHARED | `nomadUpdatablePath` relies on `isInterfacePath` keeping `/emulatorjs` | `:67-77` |
| `firmware/JcorpNomadProject/NomadUpdate.h` | KEEP-SHARED | comment `:23-25` stays true; recovery journal `:185` relies on the same rule | read |
| `firmware/JcorpNomadProject/NomadGuardWeb.h` | KEEP (no change) | generic; asks `nomadVisitorPage`/`visitorPageOn` | `:22, 91-92` |
| `firmware/JcorpNomadProject/NomadSupport.h` | KEEP (no change) | no game hooks (searched) | grep |
| `SD_Card_Template/menu.html` | EDIT | Games tile, probe, search, click, tile keys | §4.4 |
| `SD_Card_Template/admin.js` | EDIT | UI_PAGES, stats, Usage names, Clear whiteboard | §4.4 |
| `SD_Card_Template/admin.html` | EDIT | Clear whiteboard button, WT hint | `:1194, 1203` |
| `SD_Card_Template/.system-ui.json` | EDIT | `"games"` in `hiddenPages` | `:1` |
| `SD_Card_Template/watch.html` | EDIT (only if Watch Together is kept) | back link to `/games.html` | `:132` |
| `SD_Card_Template/cookbook.html` | EDIT (comments) | "mirror ... games.html" | `:19, 430` |
| `tools/guardtest/guardtest.cpp` | EDIT | whiteboard cases, sandbox/confirm cases | §8 |
| `tools/pagetest/check_pages.py` | EDIT | games.html CSP block, EmulatorJS skip | `:15-17, 40, 119-134` |
| `tools/pagetest/visitor_writes_test.mjs` | EDIT | Whiteboard cases | `:8, 124-151` |
| `tools/pagetest/run.sh` | EDIT | games_cores line | `:24` |
| `tools/screen/preview/preview.cpp` | EDIT | `SK_GAMES` in the sample ring | `:83` |
| `tools/ui-removed.txt` | EDIT | add 49 paths | §7 |
| `tools/ui-manifest.py` | KEEP-SHARED | `interface_path()` must keep `/emulatorjs` | `:75-82`, proved §7 |
| `tools/uitest/golden.py` | KEEP-SHARED | counts `emulatorjs` like `interface_path` | `:37` |
| `tools/card-tools/nomad-tools.py` | EDIT | import, menu item, blurb | `:22, 34, 54-56` |
| `tools/card-tools/add_media.py` | EDIT | Games branch, BUILTIN verdict, help | `:94, 110-122, 308, 327, 479, 596` |
| `tools/card-tools/media_types.py` | EDIT | ROM_CORES, ROM_WRAPPERS, Games bucket, rom_core | `:17, 57-75, 178-190, 240-252` |
| `tools/card-tools/build_index.py` | EDIT | `/Games` bucket | `:29-30` |
| `tools/card-tools/pictures.py` | EDIT | Games covers | `:19, 70, 73` |
| `tools/card-tools/nomad_common.py` | EDIT | docstring | `:379-380` |
| `tools/card-tools/README.md` | EDIT | section 8 and mentions | §9 |
| `tools/card-tools/docs/screens/02-main-menu.png`, `10-add-media-pick-folder.png`, `20-check-card-fresh.png` | REGENERATE (re-shoot) | show "Speed up games" / "Games" | viewed |
| `SD_Card_Template/Travel-Card-Tools.zip` | REGENERATE | holds `games_prepare.py`, `60-speed-up-games.png` and the edited tools | `unzip -l` |
| `README.md` | EDIT | features, quick start, layout, formats, licence | §9 |
| `docs/INSTALL.md` | EDIT | hidden pages, placeholder content, folders, by-hand update | §9 |
| `docs/building-and-verifying.md` | EDIT | interface definition wording | `:96` |
| `LICENSING.md` | EDIT | emulator-core sale warning | `:20-22` |
| `THIRD-PARTY-NOTICES.md` | EDIT | chess.js, tenuki, Emulators section, Freedoom/Toolkit/WT rows | `:56-57, 64-83, 94-96` |
| `todo.md` | EDIT | the core-licence item, Defaults | `:211-218, 245` |
| `todo-plan.md` | EDIT | stale games items | `:416, 503, 508, 605, 635` |
| `docs/security-fixes/README.md` | EDIT (annotate) | items about `/Games`, cores, whiteboard switch | `:333, 337, 350` |
| `brand/README.md` | EDIT | "the cover for a game or a book" | `:13` |

---

## 3. Whole files and folders to delete

### 3.1 `SD_Card_Template/Games/` — 27 files, 29,416,209 bytes

| File | Bytes | Notes |
|---|---|---|
| `2048.html`, `2048.png` | 14,539 / 15,454 | localStorage `nomadgame_2048_best` |
| `Chess.html`, `Chess.png` | 9,378 / 46,058 | loads `chess.min.js`, `mp-client.js` |
| `Connect Four.html`, `.png` | 7,967 / 50,723 | loads `mp-client.js` |
| `Crazy Eights.html`, `.png` | 20,340 / 61,690 | |
| `Dots and Boxes.html`, `.png` | 12,341 / 15,935 | |
| `Freedoom-COPYING.txt` | 1,644 | Freedoom BSD-3 licence |
| `Freedoom.png`, `Freedoom.wad` | 54,452 / 28,795,076 | DOOM on prboom |
| `Go.html`, `Go.png` | 10,831 / 52,457 | loads `tenuki.min.js`, `mp-client.js` |
| `Minesweeper.html`, `.png` | 14,029 / 19,709 | |
| `Snake.html`, `.png` | 16,655 / 15,814 | loads `/nomad-icons.js` (kept, shared); localStorage `nomadgame_snake_best` |
| `Tic-Tac-Toe.html`, `.png` | 7,276 / 38,632 | loads `mp-client.js` |
| `Toolkit.html`, `.png` | 39,837 / 17,730 | timers, stopwatch, tally, dice, cards, scoreboard, picker, converter, calculator, metronome; localStorage `nomad_toolkit_v1` |
| `Watch Together.html`, `.png` | 434 / 36,117 | a redirect to `/watch.html` (guide 03's feature) |
| `Whiteboard.html`, `.png` | 19,197 / 21,894 | `/.whiteboard`; sessionStorage `nomad_wb_id`, localStorage `nomad_wb_private` |

There are no ROM samples other than `Freedoom.wad` (the brief's "ROM samples" is just that file).
Pass D: the basenames are referenced only from `games.html:209-210, 360`, `README.md:259-261`,
`THIRD-PARTY-NOTICES.md:94-96`, guardtest/visitor_writes_test (edited below) and docs/security-fixes
history. Pass E: everything they load besides the three assets above (`/master.css`, `/theme-boot.js`,
`/theme-manager.js`, `/nomad-icons.js`, `/Logo.png`, `/favicon.ico`) is used by kept pages
(`movies.html` loads `theme-boot.js` and `master.css`; `nomad-icons.js` is in the card root and is shared).

### 3.2 `SD_Card_Template/EmulatorJS/` — 45 files, 27,922,647 bytes

- `LICENSE` (EmulatorJS GPL-3.0)
- `data/loader.js`, `data/emulator.min.js`, `data/emulator.min.css`, `data/version.json` (4.2.3)
- `data/compression/extract7z.js`, `extractzip.js`, `libunrar.js`, `libunrar.wasm` (EmulatorJS's own copies;
  `SD_Card_Template/assets/libunrar.js` is a separate file used by the comic reader, guide 05)
- `data/cores/LICENSE-{fceumm,gambatte,genesis_plus_gx,mgba,prboom,snes9x}` (6)
- `data/cores/{fceumm,gambatte,genesis_plus_gx,mgba,prboom,snes9x}-{wasm,legacy-wasm,thread-wasm,thread-legacy-wasm}.data` (24)
- `data/cores/reports/<core>.json` (6)

Pass D: `/EmulatorJS/` is named by `games.html:295, 571, 613`, `ino:6532` (cache rule), `NomadGuard.h:129,
165, 417`, `NomadStatus.cpp:177`, `NomadUiManifest.h:68`, `NomadUpdate.h:24`, `tools/ui-manifest.py:76-78`,
`tools/uitest/golden.py:37`, guardtest, check_pages.py, games_cores_test, docs. Each is handled in §4/§8/§9.
The `libunrar.wasm` is the only tracked `.wasm` in the repository (`git ls-files '*.wasm'`).

### 3.3 The three assets

- `assets/mp-client.js` (5,390 B): loaded by `Games/Chess.html:13`, `Connect Four.html:12`, `Go.html:13`,
  `Tic-Tac-Toe.html:12`; named by `ino:6538` (cache rule). Nothing kept.
- `assets/chess.min.js` (17,315 B): `Games/Chess.html:12` only.
- `assets/tenuki.min.js` (50,042 B): `Games/Go.html:12` only.
Checked kept pages: `movies.html`, `shows.html`, `music.html`, `songs.html`, `playlist.html`, `queue.html`,
`gallery.html`, `menu.html`, `index.html`, `admin.html/js`, `nomad-utils.js` (`git grep` for each basename:
no hits outside Games).

### 3.4 Tools

- `tools/card-tools/games_prepare.py` (217 lines): imported only by `nomad-tools.py:22`; uses
  `media_types.rom_core`; writes `/Games/.nomad-games.json` on cards.
- `tools/card-tools/docs/screens/60-speed-up-games.png`: card-tools `README.md:156` only.
- `tools/pagetest/games_cores_test.mjs` (243 lines): only `pagetest/run.sh:24`.
- `tools/screen/icons/k-games.svg`: input of `icongen.py`; then regenerate `nomad_status_icons.c`.

---

## 4. Edits, file by file

Order: firmware first in the order given (each step compiles), then web, tests, tools, docs.

### 4.1 `firmware/JcorpNomadProject/JcorpNomadProject.ino`

1. **Room store, `:768-790`.** Delete the comment and `#define MP_MAX_ROOMS` … `MP_ROOM_IDLE_MS`,
   `struct MpRoom`, `static MpRoom mpRooms[MP_MAX_ROOMS];` and `SemaphoreHandle_t gameMutex = NULL;`.
   (8 × 568 B = about 4.5 KB of static internal RAM freed.)
2. **Room handlers, `:4354-4622`.** Delete from `// Multiplayer (HTTP polling) helpers.` through the end of
   `handleMpState` (`mpGenerateCode`, `mpGenerateToken`, `mpReapIdleRooms`, `mpFindRoomByCode`,
   `mpFindSeatByToken`, `handleMpCreate`, `handleMpJoin`, `handleMpMove`, `handleMpState`). The `NOMAD_BENCH`
   `benchip` branch at `:4417-4421` goes with it (the same param stays in `NomadAuth.h:600`, `NomadParty.h:315`).
3. **`handleGamesList`, `:4161-4214`.** Delete (comment + function).
4. **`/api/menu`, `:4309-4311`.** Delete the comment line `// Games shows whenever this firmware answers…` and the
   line `",\"games\":true" +`. The JSON then begins `{"archive":…,"maps":…`.
5. **`gameMutex` creation, `:6923-6930`.** Delete the block (`if (!gameMutex) { … "[MP] gameMutex created" … }`).
6. **Routes, `:7266-7280`.** Delete `server.on("/api/games-list", HTTP_GET, handleGamesList);` (`:7271`), the
   two comment lines and `auto mpNoBody = …` (`:7274-7276`) and the four `server.on("/api/mp/…")` lines
   (`:7277-7280`). Fix the comment at `:7269` ("ZIMs today; ROMs/map tiles later") to drop ROMs (guide 02/01
   own the rest of that comment).
7. **Page route, `:7341`.** Delete `{ "games",       "/games.html" },` from `kPageRoutes`.
8. **gz-sibling ROM serving.** Delete `:7394-7399` (the comment and the `if (url.startsWith("/Games/") && …
   nomadOnlyGzSibling(url)) { … }` block). Delete `nomadOnlyGzSibling` and its comment, `:6515-6523`; it has no
   other caller (`grep nomadOnlyGzSibling`: definition + `:7396` only). Then `sendSdFile`'s `gzSibling`
   parameter is always false. Recommended: remove it — delete the comment `:6457`, change `:6460-6461` to
   `static void sendSdFile(AsyncWebServerRequest *request, const String &filePath, const String &mime, const char *cacheControl, const char *csp = nullptr)`,
   `:6467` to `const String &cardPath = filePath;` (or use `filePath` throughout), `:6491` to
   `if (size >= 0xFFFFFFFFull) {`, delete `:6509`, and drop the `false,` argument from the two callers
   `:7295` and `:7438`. (Leaving the parameter in place is also safe; the point is no caller passes `true`.)
9. **Cache rule, `:6525-6542`.** `:6532` becomes
   `if (path.startsWith("/Gallery/") || path.startsWith("/Files/")) return "public, max-age=86400";`
   (guide 06 may remove `/Files/` too). `:6538` drops `|| path.endsWith("/mp-client.js")`. Comment `:6529`
   "emulator cores and what people put in Gallery and Files keep a day" → "what people put in Gallery keeps a day".
10. **Buckets.** `:5838`: remove `filePath.startsWith("/Games/") ||` from `triggerIndexingIfNeeded`. `:5851`
    (`indexWorkerTask`) and `:6180` (`immediateEnqueueTopLevelTask`): remove `"/Games",` / `"Games",`. `:7413`
    (onNotFound "is it a file" test): remove `url.startsWith("/Games") ||`. (These arrays are shared: guides 02,
    05, 06, 08 remove other entries from the same lines.)
11. **Page registry, `:2470-2479`.** Remove `"games"` from `kMenuPages` and `"Games"` from `kMenuPageNames`
    (same position in both). Masks are rebuilt from page names on every config load (`refreshUiFlags`,
    `:2505-2518`), so shifting bits is safe **except** for `/config/usage.json` (see 4.5).
12. **`visitorPageOn`, `:2496-2503`.** Delete `:2501` (`if (!strcmp(page, "games")) return !(g_hiddenMask & bit);`)
    and reword the comment `:2496-2497` to "the upload switches for gallery, files and cookbook".
13. **`pageIndexForFile`, `:2520-2538`.** Delete `{ "/games.html", "games" },` from `:2529` and the line `:2533`
    (`if (f.startsWith("/games/") && … "/games/watch together.html") key = "games";`). Comment `:2520-2522`: drop
    "and the built-in games" and the Watch together clause about `/Games`.
14. **Whiteboard in `/save`, `:7764-7781`.** Current:
    ```
    // All the guard lets a visitor /save is a whiteboard layer or a recipe (plan 6.2 §4.3),
    ...
    // One card look: a new root folder is the admin's, and a layer not on the card yet has
    // to fit on a board that holds at most NOMAD_WB_MAX_LAYERS files.
    ...
    const bool newRoot = nomadMakesRootFolder(path);
    const bool boardFull = !newRoot && nomadIsWhiteboardLayer(c) && !SD_MMC.exists(path) &&
                           nomadWhiteboardLayers(NOMAD_WB_MAX_LAYERS) >= NOMAD_WB_MAX_LAYERS;
    if (sdMutex) xSemaphoreGive(sdMutex);
    if (newRoot) return request->send(401, ...);
    if (boardFull) return request->send(507, "application/json", "{\"error\":\"Board full\"}");
    ```
    Change to: comment "All the guard lets a visitor /save is a recipe (plan 6.2 §4.3), with its size cap.";
    comment "One card look: a new root folder is the admin's."; delete the `boardFull` lines and the
    `if (boardFull)` line. Keep `newRoot`, the 413 cap and the queue check while Cookbook exists (guide 08
    decides the rest of this branch; if Cookbook also goes, `nomadVisitorSaveMax` is 0 everywhere and the
    whole `if (!signedIn) { … }` branch collapses to a refusal — guide 08's call).
15. **`nomadWhiteboardLayers`, `:6711-6728`.** Delete (only caller was step 14).
16. **`nomadMakesRootFolder`, `:6704-6709`.** `return !isCommunityPath(root) && !SD_MMC.exists(root);` →
    `return !SD_MMC.exists(root);` (because `isCommunityPath` is deleted in 4.2). The comment `:6701-6703` stays true.
17. **Comments that become false:** `:2295` "(the brightness slider, a whiteboard layer)" → "(the brightness
    slider)"; `:3954` "chat and the live whiteboard poll this every couple of seconds" → "chat polls this" (or
    guide 03's wording); `:4053-4055` `archiveTypeForExt` returns `"rom"` for `.nes/.sfc/…` "future:
    EmulatorJS" — delete these three lines (guide 02 deletes the whole function with Archive; listed here so
    it isn't missed if Archive is kept).
18. **Keep:** the `.wasm` lines in `mimeForPath` (`:6418`) and `getMimeType` (`:6440`). After Games, nothing in
    the template ships a `.wasm` (Translate's runtime, guide 07, is fetched from `/Translate/runtime/`), but the
    lines are generic and cost nothing; deleting them would make a future wasm file download as
    `application/octet-stream`. Implementer: leave them.

### 4.2 `firmware/JcorpNomadProject/NomadGuard.h`

These edits were applied to a scratch copy together with the guardtest edits in §8; `tools/guardtest/run.sh`
printed `366 passed, 0 failed`, and `tools/uitest/run.sh` still passed (79).

1. `:165` **KEEP** `if (c == "/emulatorjs" || c.startsWith("/emulatorjs/")) return true;`. Add a comment above it:
   `// /EmulatorJS is no longer shipped. It stays an interface path so the signed update can delete the old files from cards (tools/ui-removed.txt) and the recovery journal can finish such a delete.`
   Comment `:159-161` unchanged. Comment `:128-129` (`/EMULAT~1 is /EmulatorJS`) stays true.
2. `:172-178` delete `isCommunityPath` and its comment (its only caller is `ino:6708`, changed in 4.1 step 16).
3. `:297-298` → `// The visitor cap on /save: a recipe.` and `static const int NOMAD_RECIPE_MAX = 64 * 1024;`
   (`NOMAD_WB_LAYER_MAX`, `NOMAD_WB_MAX_LAYERS` go; their other users were `ino:7773-7778` and guardtest).
4. `:307` delete `if (c == "/.whiteboard" || c.startsWith("/.whiteboard/")) return "games";`.
5. `:344-357` delete `nomadIsWhiteboardLayer` and its comment.
6. `:361` delete `if (nomadIsWhiteboardLayer(c)) return NOMAD_WB_LAYER_MAX;`.
7. `:366-374` comment: delete "the live whiteboard's layers" from the visitor-offered line.
8. `:385-386` `(isRootEntry(raw) && !(c == "/.whiteboard"));   // /Games, /Movies, new root folders` →
   `isRootEntry(raw);   // /Movies, new root folders`. (`c` is still used below.)
9. `:393-396` delete the `if (!strcmp(page, "games")) { … }` branch; the next line becomes
   `if (!strcmp(page, "cookbook")) {`.
10. **The active-content trust rule, `:408-418`.** Current:
    ```
    if (path.length() > 1 && path.indexOf('/', 1) < 0) return false;            // a root file: the interface
    return !(path.startsWith("/assets/") || path.startsWith("/EmulatorJS/") || path.startsWith("/Games/"));
    ```
    New `:417`: `return !path.startsWith("/assets/");`. Comment `:408-412`: drop "or the games shelf" and change the
    example to `("//assets", "/ASSETS")`. **The trust list after the change is: root files, and `/assets/`
    in that exact spelling. Nothing else.**
    What an old card does: `/Games/Chess.html` is served by onNotFound's file branch (`ino:7411-7440`, the URL
    has a dot), `getMimeType` says `text/html`, `markup` is true, `nomadDocNeedsSandbox` now returns true, so the
    reply carries `Content-Security-Policy: sandbox` (`ino:6510`): an opaque origin, no script. The page shows its
    static HTML and does nothing; it cannot read Travel's storage or act as the admin. Confirmed by the new
    guardtest case `T(nomadDocNeedsSandbox("/Games/2048.html", true))` passing in the scratch copy. Same for any
    HTML left under `/EmulatorJS/`. `pageIndexForFile` no longer matches `/games/…` (4.1 step 13), so these files
    are not "hidden page" 403s either; they are simply sandboxed documents.
11. `:420-424` comment "(the interface, .html/.js/.svg anywhere, /Games included)" → drop "/Games included".
    `:429` `|| (isRootEntry(raw) && !(c == "/.whiteboard"));` → `|| isRootEntry(raw);`. Consequence:
    `nomadWriteNeedsConfirm("/.whiteboard")` becomes true (an admin deleting the old folder types the password
    again, like any root entry). Intended.

### 4.3 `NomadStatus.h`, `NomadStatus.cpp`, generated icons, preview

- `NomadStatus.h:31` remove `SK_GAMES,` from `enum StatusKind`. `:34` `#define STATUS_SEGS 13` → `12` (the comment
  says one piece per kind; every guide that removes a kind lowers this again — final value is SK_COUNT).
- `NomadStatus.cpp:28` delete `LV_IMG_DECLARE(nomad_icon_k_games);`. `:65` remove `{ "Games", &nomad_icon_k_games },`
  from `kKinds` (rebalance the two-per-line layout). `:79` delete `0x9b6dff,   // Games    purple`. These arrays
  are sized `[SK_COUNT]`; leaving a row is a compile error ("too many initializers").
- `NomadStatus.cpp:177` remove `{ "Games", SK_GAMES }, { "EmulatorJS", SK_GAMES },`. Old cards' `/Games` and
  `/EmulatorJS` bytes then count as "Other".
- Delete `tools/screen/icons/k-games.svg`, run `python3 tools/screen/icongen.py` (as its header says), and commit
  the regenerated `nomad_status_icons.c` (drops `nomad_icon_k_games_map`/`nomad_icon_k_games`, `:1957-1982`). Do
  not hand-edit it.
- `tools/screen/preview/preview.cpp:83` `m.seg[6] = { SK_GAMES, 2600 };` → `m.seg[6] = { SK_OTHER, 2600 };`
  (guides that remove Archive/Maps/Translate/Cookbook/Workshop must also rework `:78-85`; `segN = 12` must not
  exceed the final STATUS_SEGS).

### 4.4 Web interface

**`SD_Card_Template/menu.html`**
- `:117` delete the `.ic-game { … }` rule.
- `:243` delete the Games tile `<a class="tile" href="/games" data-bucket="Games" …>`.
- `:264` remove `games: 1,` from `optional`.
- `:284` remove `'Games',` from `BUCKETS`.
- `:394-409` delete the comment and `probeGames()`.
- `:826-836` delete the Games loop (`for(const g of (byBucket['Games']||[])){ … }`) and "built-in .html games and
  ROMs" from the comment `:826-827`.
- `:882` delete `else if(p.includes('/games/')) e.bucket = 'Games';`.
- `:888` remove `'Games',` from the list. `:903` remove `e.bucket === 'Games' ||`.
- `:1144` remove `|| bucket === 'games'`.
- `:1246` remove `Games:5,` from `BUCKET_ORDER` (values are only an order; no renumber needed).
- `:1342-1347` delete the `if(item.bucket === 'Games'){ … }` block.
- `:1413` remove `'games',` from `TILE_KEYS`. `:1429` delete `set('Games', 'games');`.
- `:1486` delete `withTimeout(probeGames(), 4000),` — `runSix` is positional to `TILE_KEYS`, so both edits are
  needed together. Comments `:1465` and `:1483` say "six": make them "five" (or the final count after the other
  guides).

**`SD_Card_Template/admin.js`**
- `:1634` remove `['games',   'Games'],` from `UI_PAGES`.
- `:1754` comment "(chat / whiteboard state)" → "(chat state)".
- `:1786` delete `const clearWhiteboard = …`. (`clearCommunityDir` stays while `clearChatHistory` `:1784` uses it;
  guide 03 removes both if Chat goes.)
- `:1841` remove `'Games'` from the bucket list; `:1844` remove `, games` from the destructuring; `:1858` delete the
  `['Games', …]` row.
- `:2692` remove `games: 'Games',` from `Usage.NAMES`.

**`SD_Card_Template/admin.html`**
- `:1203` delete `<button onclick="clearWhiteboard()" class="btn btn-secondary">Clear whiteboard</button>`.
- `:1194` `title="Movies, Shows and the Games page"` → `title="Movies and Shows"` (only matters if Watch Together is
  kept; guide 03 deletes the row otherwise).

**`SD_Card_Template/.system-ui.json:1`** remove `"games",` from `hiddenPages` (shared line with guides 01, 02, 03,
07, 08).

**`SD_Card_Template/watch.html:132`** (only if the Watch Together module is kept): the back link
`href="/games.html" … Back to Games … <span class="nx-back-text">Games</span>` → `href="/menu"`, "Back to the menu",
"Menu" (as `games.html:128` does). Guide 03 owns this if Watch Together goes.

**`SD_Card_Template/cookbook.html:19, 430`** comments mention games.html: reword to movies.html (or let guide 08
delete the file).

### 4.5 `firmware/JcorpNomadProject/NomadUsage.h` (shared fix; do it once for all guides)

`USAGE_PAGES` is `sizeof(kMenuPages)` (`:25`). The all-time file `/config/usage.json` saves `"pages"` as an
**array by index** (`:104-105`) and reads it back by index (`:148-149`). Removing `"games"` (index 6) from
`kMenuPages` would load the old Games count as Maps, Maps as Archive, and so on. Fix:
- write (`:104-105`): `JsonObject pg = d["pages"].to<JsonObject>(); for (int i = 0; i < USAGE_PAGES; i++) pg[kMenuPages[i]] = before.pages[i] + now.pages[i];`
  and `d["v"] = 2;` (`:94`).
- read (`:148-149`):
  ```
  JsonVariant pg = d["pages"];
  if (pg.is<JsonObject>()) {
    for (int i = 0; i < USAGE_PAGES; i++) g_useBefore.pages[i] = pg[kMenuPages[i]] | 0;
  } else if (pg.is<JsonArray>()) {   // v1: in the page order before the media-only cleanup
    static const char *const kV1[] = { "movies", "shows", "music", "books", "gallery", "files", "games",
                                       "maps", "archive", "translate", "cookbook", "workshop", "chat" };
    JsonArray a = pg.as<JsonArray>();
    for (size_t j = 0; j < 13 && j < a.size(); j++)
      for (int i = 0; i < USAGE_PAGES; i++) if (!strcmp(kV1[j], kMenuPages[i])) g_useBefore.pages[i] = a[j] | 0;
  }
  ```
The `/api/usage` reply (`:113-114`) is already an object keyed by name; `admin.js:2692` drops `games`.

---

## 5. Shared touchpoints

| Registry | Entry | Line | Others in it |
|---|---|---|---|
| `kMenuPages` / `kMenuPageNames` | `"games"` / `"Games"` | `ino:2470, 2478` | 01, 02, 03, 05, 06, 07, 08 |
| `pageIndexForFile` table | `/games.html`, `/games/*.html` | `ino:2529, 2533` | all page guides |
| `visitorPageOn` | games special case | `ino:2501` | 06, 08 (uploads) |
| `kPageRoutes` | `games` | `ino:7341` | all page guides |
| `/api/menu` JSON | `"games":true` | `ino:4311` | 01, 02, 07, 08 |
| `triggerIndexingIfNeeded` | `/Games/` | `ino:5838` | 05, 06, 08 |
| `indexWorkerTask` buckets | `"/Games"` | `ino:5851` | 05, 06, 08 |
| `immediateEnqueueTopLevelTask` buckets | `"Games"` | `ino:6180` | 05, 06, 08 |
| onNotFound file prefixes | `/Games` | `ino:7413` | 01, 02, 05, 06 |
| `nomadCacheFor` | `/EmulatorJS/`, `mp-client.js` | `ino:6532, 6538` | 02 (`zim-frame.js`), 06 (`/Files/`) |
| `/save` visitor branch | whiteboard | `ino:7764-7781` | 08 (recipes) |
| `NomadGuard.h` `nomadVisitorPage` | `/.whiteboard` → games | `:307` | 06 (files), 08 (cookbook) |
| `NomadGuard.h` `nomadDocNeedsSandbox` | `/EmulatorJS/`, `/Games/` | `:417` | none else |
| `NomadGuard.h` `isInterfacePath` | `/emulatorjs` | `:165` | **keep** (signed update removes) |
| `StatusKind` / kinds / colours / folder map | `SK_GAMES`, `Games`, `EmulatorJS` | `NomadStatus.h:31`, `.cpp:28, 65, 79, 177` | 01, 02, 05, 07, 08 |
| `STATUS_SEGS` | 13 | `NomadStatus.h:34` | same |
| `NomadUsage.h` positional pages | via `kMenuPages` | `:25, 104, 148` | every page guide (see 4.5) |
| `UI_PAGES` | `['games','Games']` | `admin.js:1634` | all |
| admin library stats | `Games` | `admin.js:1841-1858` | 05, 06 |
| `Usage.NAMES` | `games` | `admin.js:2692` | all |
| `.system-ui.json` `hiddenPages` | `"games"` | `:1` | 01, 02, 03, 07, 08 |
| menu `optional`, `BUCKETS`, `TILE_KEYS`, `runSix`, `set(...)`, `BUCKET_ORDER`, search buckets | games | `menu.html:264, 284, 1413, 1486, 1429, 1246, 888, 903, 1144` | 01, 02, 05, 06, 07, 08 |
| card-tools `MENU` | "Speed up games" | `nomad-tools.py:54-56` | 01, 02, 07 |
| card-tools `BUCKETS` (media_types) | Games | `media_types.py:178-190` | 05, 06, 08 |
| card-tools `build_index.BUCKETS` | `/Games` | `build_index.py:29` | 05, 06, 08 |
| card-tools `COVER_FOLDERS` | Games | `pictures.py:73` | 05 |
| card-tools README section numbers/anchors | §8 | `README.md:36, 150` | 01, 02, 07 renumber too |
| `tools/ui-removed.txt` | 49 paths | §7 | all guides (512 cap) |
| `THIRD-PARTY-NOTICES.md` web table | chess.js, tenuki | `:56-57` | 01, 02, 05 rows |
| Watch Together | `Games/Watch Together.html/.png`, `games.html:375-376`, `watch.html:132`, `admin.html:1194` | | 03 |

---

## 6. Firmware impact

**Routes removed** (all in `setup()`):
| Method | Path | Handler | Line |
|---|---|---|---|
| GET | `/api/games-list` | `handleGamesList` | `ino:7271` (handler `:4163`) |
| POST | `/api/mp/create` | `mpNoBody` + body `handleMpCreate` | `:7277` (`:4398`) |
| POST | `/api/mp/join` | `mpNoBody` + `handleMpJoin` | `:7278` (`:4468`) |
| POST | `/api/mp/move` | `mpNoBody` + `handleMpMove` | `:7279` (`:4513`) |
| GET | `/api/mp/state` | `handleMpState` | `:7280` (`:4589`) |
| GET | `/games.html`, `/games` | `serveProtectedFile` via `kPageRoutes` | `:7341`, loop `:7361-7373` |

The brief's "five `/api/mp/*` routes" is wrong: there are four (`create`, `join`, `move`, `state`); "play again" is
`move` with `reset:true` (`ino:4542-4562`, `mp-client.js` `reset()`). There is no leave/delete route.

**Globals and memory.** `mpRooms[8]` (`struct MpRoom`, 568 B each with padding, about 4.5 KB, static `.bss` in
internal RAM), `gameMutex` (a FreeRTOS mutex created in `setup()` `:6923-6930`, heap), `handleGamesList`'s transient
24 KB `String` reserve (`:4182`), the `StaticJsonDocument<896>` on `async_tcp`'s stack in `handleMpMove`. No task,
timer or queue of its own (rooms are reaped lazily by `mpReapIdleRooms`). No NVS keys. No settings keys.

**Card files the firmware reads/writes for this feature:** `/Games` (listed by `/api/games-list`, indexed as a
bucket into `/.system-index/Games.index.ndjson`), `Game.<ext>.gz` siblings, `/.whiteboard/` (counted by
`nomadWhiteboardLayers`, written by the config writer through `/save`), `/EmulatorJS/**` (served, cached a day).

**Kept firmware that calls into this feature:** `nomadMakesRootFolder` → `isCommunityPath` (fixed, 4.1 step 16);
`/save` → `nomadIsWhiteboardLayer`/`nomadWhiteboardLayers`/`NOMAD_WB_MAX_LAYERS` (step 14); `sendSdFile`'s
`gzSibling` (step 8); `nomadCacheFor` (step 9); `visitorPageOn` (step 12); `NomadUsage.h` via `kMenuPages`
(4.5); `statusKindForFolder` (4.3). **Feature-only code now dead:** everything in §4.1 steps 1-3, 5, 8, 15,
`NomadGuard.h` items 2-6, 9.

**Compile-time.** The `MpRoom` functions take a slot index instead of `MpRoom&` because of Arduino's prototype
generation (`ino:4386-4388`); deleting them removes that constraint. Deleting `mpNoBody` leaves
`nomadAnswerUnanswered` used elsewhere (LED, party routes; `NomadGuardWeb.h`). `tools/webtest/run.sh:29` (no empty
request handlers) is unaffected. The `NomadStatus` arrays must shrink with the enum (compile error otherwise).
Firmware size win is small (a few KB of code). I did not build the firmware (no Arduino toolchain run here):
**UNVERIFIED** that the tree compiles after 4.1-4.5; host tests guardtest and uitest were run in a scratch copy.

**Indexing after the change.** `/Games` leaves the bucket lists, but `immediateEnqueueTopLevelTask` (`:6168-6209`)
enqueues every top-level folder that isn't a bucket or skipped, and `isBucketRootPath("/Games")` is true, so an
old card's `/Games` (and a leftover `/EmulatorJS` tree) is still indexed into `Games.index.ndjson` /
`EmulatorJS.index.ndjson` at boot, like any unknown folder. Harmless; nothing reads them. The nested-index sweep
(`:1239-1290`) only drops `*.nested.ndjson`; an old `/.system-index/Games.index.ndjson` stays until the folder is
deleted and a rescan happens. Not worth code.

---

## 7. Units and cards already in the field

**How removal reaches a card.** The signed interface list only ever names interface paths
(`nomadUiPathOk` → `nomadUpdatablePath` → `isInterfacePath`, `NomadUiManifest.h:74-77, 145-155`; tool side
`tools/ui-manifest.py:85-104`). Interface paths are root files with an extension, `/assets/**` and `/EmulatorJS/**`.
So:
- **Reachable by the update (49 paths):** `/games.html`, `/assets/chess.min.js`, `/assets/mp-client.js`,
  `/assets/tenuki.min.js`, and the 45 `/EmulatorJS/**` files.
- **Not reachable: `/Games/**` (27 template files, plus whatever ROMs the owner added).** `/Games` is a root folder,
  not an interface path, so no manifest can name or delete it. `docs/security-fixes/6.2-guest-write-policy.md:567`
  claims `Whiteboard.html` ships through the signed UI channel; it never did.

**Proof (scratch copy of the baseline):** built a "previous" manifest from the current template (919 files), deleted
the Games files from the template, rebuilt with `--previous` and `--removed tools/ui-removed.txt`: `870 files, 50
removals` (the 49 above plus the existing `/Nomad-Card-Tools.zip`). Then removed `/emulatorjs` from
`interface_path()` and rebuilt: `ui-manifest: /EmulatorJS/data/compression/extract7z.js: not an interface file`
(the tool cannot even parse the previous manifest). Because `ui-assets.sh:18-19` sets `--min-firmware` to the
release version, the new firmware is the one that parses the manifest, so its `isInterfacePath` must still accept
`/emulatorjs`. The recovery journal (`NomadUpdate.h:167-188`) likewise skips any path that fails
`nomadUpdatablePath`. **Keep `/emulatorjs` in both places, permanently** (the paths stay in the cumulative
`ui-removed.txt`).

**What goes in `tools/ui-removed.txt`:** append these 49 lines (`--previous` only covers a unit that had the
immediately previous release; `ui-removed.txt` covers units that skip a release). Remove count: **49** against the
512 limit (`NOMAD_UI_MAX_REMOVES`, `NomadUiManifest.h:38`), plus 1 already listed:
```
/assets/chess.min.js
/assets/mp-client.js
/assets/tenuki.min.js
/EmulatorJS/data/compression/extract7z.js
/EmulatorJS/data/compression/extractzip.js
/EmulatorJS/data/compression/libunrar.js
/EmulatorJS/data/compression/libunrar.wasm
/EmulatorJS/data/cores/fceumm-legacy-wasm.data
/EmulatorJS/data/cores/fceumm-thread-legacy-wasm.data
/EmulatorJS/data/cores/fceumm-thread-wasm.data
/EmulatorJS/data/cores/fceumm-wasm.data
/EmulatorJS/data/cores/gambatte-legacy-wasm.data
/EmulatorJS/data/cores/gambatte-thread-legacy-wasm.data
/EmulatorJS/data/cores/gambatte-thread-wasm.data
/EmulatorJS/data/cores/gambatte-wasm.data
/EmulatorJS/data/cores/genesis_plus_gx-legacy-wasm.data
/EmulatorJS/data/cores/genesis_plus_gx-thread-legacy-wasm.data
/EmulatorJS/data/cores/genesis_plus_gx-thread-wasm.data
/EmulatorJS/data/cores/genesis_plus_gx-wasm.data
/EmulatorJS/data/cores/LICENSE-fceumm
/EmulatorJS/data/cores/LICENSE-gambatte
/EmulatorJS/data/cores/LICENSE-genesis_plus_gx
/EmulatorJS/data/cores/LICENSE-mgba
/EmulatorJS/data/cores/LICENSE-prboom
/EmulatorJS/data/cores/LICENSE-snes9x
/EmulatorJS/data/cores/mgba-legacy-wasm.data
/EmulatorJS/data/cores/mgba-thread-legacy-wasm.data
/EmulatorJS/data/cores/mgba-thread-wasm.data
/EmulatorJS/data/cores/mgba-wasm.data
/EmulatorJS/data/cores/prboom-legacy-wasm.data
/EmulatorJS/data/cores/prboom-thread-legacy-wasm.data
/EmulatorJS/data/cores/prboom-thread-wasm.data
/EmulatorJS/data/cores/prboom-wasm.data
/EmulatorJS/data/cores/reports/fceumm.json
/EmulatorJS/data/cores/reports/gambatte.json
/EmulatorJS/data/cores/reports/genesis_plus_gx.json
/EmulatorJS/data/cores/reports/mgba.json
/EmulatorJS/data/cores/reports/prboom.json
/EmulatorJS/data/cores/reports/snes9x.json
/EmulatorJS/data/cores/snes9x-legacy-wasm.data
/EmulatorJS/data/cores/snes9x-thread-legacy-wasm.data
/EmulatorJS/data/cores/snes9x-thread-wasm.data
/EmulatorJS/data/cores/snes9x-wasm.data
/EmulatorJS/data/emulator.min.css
/EmulatorJS/data/emulator.min.js
/EmulatorJS/data/loader.js
/EmulatorJS/data/version.json
/EmulatorJS/LICENSE
/games.html
```
(Order in the file doesn't matter; the tool sorts.) The update deletes files, not folders (no `rmdir` in
`NomadUpdate.h`), so an empty `/EmulatorJS/data/{compression,cores/reports}` tree stays. Harmless.

**What an updated unit meets, and what happens:**
| Thing on the card / in the browser | After the update | Action |
|---|---|---|
| `/games.html`, the 3 assets, `/EmulatorJS/**` | deleted by the signed update (49 removes) | `ui-removed.txt` |
| `/Games/*.html` (template games) | stay; served sandboxed (no script), not listed anywhere | none required; optional module below |
| `/Games/Freedoom.wad` (28.8 MB) and owner ROMs, `Game.*.gz` from "Speed up games", `/Games/.nomad-games.json` | stay; downloadable by direct URL, not listed | tell owners in release notes they can delete `/Games` from the admin file browser; gzipped ROMs need `gunzip` now that `games_prepare.py --undo` is gone |
| `/.whiteboard/wb_*.json` (≤32 × 32 KB) | stay; visitors can no longer write or delete (`NW_ADMIN`) | admin deletes from the file browser (`nomad-files.js` has no dotfile filter that I found; **UNVERIFIED** in a browser), or optional module below |
| `/.system-ui.json` `hiddenPages:["games",…]`, `ulOff/dlOff` | `hiddenPages` keeps the stale string (`uiConfigBuild` copies any short string, `ino:2570-2573`) — harmless; `ulOff/dlOff` drop unknown names on the next admin save (`ino:2584`) | none |
| `/config/usage.json` positional `pages` | mis-attributed without 4.5 | do 4.5 |
| `/.system-index/Games.index.ndjson` | stays, rebuilt if `/Games` still exists | none |
| Bookmarks `/games`, `/games.html` | `/games` (no dot, not a file prefix) falls to the portal/home page; `/games.html` gets 404 "File not found" | none |
| Bookmarks `/Games/Chess.html`, shared multiplayer codes | sandboxed static page; `/api/mp/*` now answer with the home page HTML (onNotFound), which old `mp-client.js` already reports as "needs firmware update" | none |
| Browser: `localStorage` `nomadGamesSize`, `nomad:games:recent:v1`, `nomadgame_2048_best`, `nomadgame_snake_best`, `nomad_toolkit_v1`, `nomad_wb_private`, `ejs-settings`, `ejs-*-settings`; `sessionStorage` `nomad_wb_id`, `nomadLoadGuard:/games.html`; cached `nomadMenuTiles.v1.games` | inert | optional cleanup below |
| Browser IndexedDB `EmulatorJS-core`, `-roms`, `-states`, `-bios`, `/data/saves` | **can hold tens of MB per phone** (cached 1 MB cores and whole ROMs) and visitors' game saves; inert | optional cleanup below |
| Service workers | none registered by Games | none |

**Optional module G-1 (owner decides): clean the visitor's browser.** One-time snippet in a kept page (e.g. at the
end of `menu.html`'s boot), guarded by a `localStorage` flag: `indexedDB.deleteDatabase()` for the five names above
and `localStorage.removeItem()` for the keys above. Pro: frees phone storage. Con: destroys visitors' emulator saves
with no warning (they can't use them any more anyway). If skipped, nothing breaks.

**Optional module G-2 (owner decides): firmware one-time sweep of template leftovers.** At boot, delete
`/.whiteboard/wb_*.json` and the folder, and in `/Games` delete only the 27 template names when each file's size
equals the template size above, then the folder if empty. Pro: reclaims about 29 MB and removes dead pages. Con:
firmware deleting from a media folder; an owner who kept Freedoom on purpose loses it. Default for this research:
skip G-2, mention `/Games` in the release notes.

---

## 8. Tests

**Delete:** `tools/pagetest/games_cores_test.mjs`; `tools/pagetest/run.sh:24` (its line).

**`tools/guardtest/guardtest.cpp`** (applied in scratch: 366 passed):
- delete the whiteboard cases `:195, 202, 203, 242, 260-278` and `:342` (`T(!nomadWriteNeedsConfirm("/.whiteboard"));`).
- keep `:278-281` minus the whiteboard line: `nomadVisitorSaveMax` for cookbook/files cases stay.
- `:321` → `T(nomadDocNeedsSandbox("/Games/2048.html", true));   // games left on an old card: sandboxed`.
- `:324` → `T(nomadDocNeedsSandbox("/EmulatorJS/index.html", true));`.
- add (so the whiteboard can't come back silently):
  ```
  T(guest("/.whiteboard", NV_MKDIR) == NW_ADMIN);
  T(guest("/.whiteboard/wb_ab12cd.json", NV_SAVE) == NW_ADMIN);
  T(guest("/.whiteboard/wb_ab12cd.json", NV_DELETE) == NW_ADMIN);
  T(pageIs("/.whiteboard/wb_a.json", nullptr));
  T(nomadVisitorSaveMax("/.whiteboard/wb_a.json") == 0);
  T(nomadWriteNeedsConfirm("/.whiteboard"));
  ```
- keep as is (still true): `:155` (`/EMULAT~1/…`), `:163` (`/EmulatorJS/…` admin-only), `:167` (`/Games/evil.js`),
  `:168` (`/Games/Whiteboard.html` admin-only; reword the comment "deleting a shipped game too" → "active content in
  a media folder"), `:185` (`/Games` root entry; comment "recursive delete of shipped games" → "a root folder"),
  `:221`, `:318-319`, `:331`, `:336`. Comment `:203` "Games hidden" goes with the line.

**`tools/pagetest/check_pages.py`:** delete `:119-134` (the games.html CSP block) and the docstring bullet `:15-17`;
`:40` `dirnames[:] = [d for d in dirnames if d not in ("EmulatorJS",)]` can go (the folder is gone), or stay harmless.

**`tools/pagetest/visitor_writes_test.mjs`:** delete header bullet `:8` and the two Whiteboard blocks `:124-151`
(through the closing `}` before `await browser.close();` at `:153`). `saveStatus` (`:24, 34`) then stays 200; leave it.

**Unaffected (brief was wrong to list them):** `tools/pagetest/links_test.mjs` (no game hooks; its blocks are
workshop/others), `tools/webtest/` (no game hooks; `run.sh:29` empty-handler check unaffected).

**Keep:** `tools/uitest/golden.py:37` (`emulatorjs` must stay in step with `interface_path`), uitest passes (run).

**New checks worth adding:**
- in `check_pages.py` (or a shell step): fail if `SD_Card_Template/Games`, `SD_Card_Template/EmulatorJS` or
  `games.html` exist, or any page references `/api/mp/`, `/api/games-list`, `mp-client.js`, `EJS_`.
- in `tools/uitest` or `tools/release/test_assemble.py`: a manifest built with a previous one that lists
  `/EmulatorJS/x` succeeds (locks in "keep `/emulatorjs` interface").

**CI (`.github/workflows/firmware.yml`)**: no step names games; `pagetest/run.sh` drives the suites. Nothing to edit.

---

## 9. Documentation and strings

**`README.md`**
- `:49` delete "(plus the shared Whiteboard on the Games page, while Games is shown)".
- `:83` delete the **Games** bullet; `:84` delete **Local Multiplayer**. (`:80` "**Together**" heading: guide 03 —
  delete it if Watch Together and Chat go too.)
- `:184` remove `` `/Games`, `` from the folder list. `:190` remove "Games," from the hidden-pages list.
- `:256-261` delete the `/Games` block of the folder tree (and the blank line after it).
- `:301` delete the **Games** formats bullet.
- `:325` delete "If you sell units, take the SNES and Genesis emulator cores off their cards: their licences forbid
  commercial use."

**`docs/INSTALL.md`**
- `:693-694` remove "Games," from "Games, Maps, Archive, …start hidden".
- `:698-699` remove ", and built-in games".
- `:705-706` remove `` `Games`, ``.
- `:747-748` remove "Games," from the hidden list.
- `:810` delete "- the `EmulatorJS/` folder" (by-hand update list). Add a line for owners updating by hand: "You can
  delete the old `Games/` and `EmulatorJS/` folders."
- (`:471`, `:579`, `:870` say "ROM download mode"/`ESP-ROM`: the chip's boot ROM, not games. Leave.)

**`docs/building-and-verifying.md:96`** "root files with an extension, `assets/` and `EmulatorJS/`" → "root files with
an extension and `assets/` (`EmulatorJS/` is still accepted so updates can remove it from older cards)".

**`LICENSING.md:20-22`** "Sell Travel units you built, with or without changes. Take two emulator cores off the cards
you sell first: … (see THIRD-PARTY-NOTICES.md#emulators-…)." → "Sell Travel units you built, with or without
changes." The anchor target disappears, so the link must go.

**`THIRD-PARTY-NOTICES.md`** — each notice:
| Line | Notice | Goes? |
|---|---|---|
| `:56` | `chess.min.js` chess.js 0.12.1, BSD-2-Clause | **yes** (file deleted) |
| `:57` | `tenuki.min.js` tenuki 0.3.1, MIT | **yes** |
| `:64-81` | Emulators section: EmulatorJS 4.2.3 GPL-3.0, cores fceumm GPL-2.0, snes9x non-commercial, gambatte GPL-2.0, mgba MPL-2.0, genesis_plus_gx non-commercial, prboom GPL-2.0, and the "leave their files off any card you sell" paragraph | **yes**, whole section |
| `:83` | EmulatorJS's libunrar in `data/compression/` | **yes** (with the section). The separate `libunrar.js` row `:55` is `assets/` (comic reader, guide 05): not this guide |
| `:94` | `Games/Freedoom.wad` Freedoom BSD-3-Clause | **yes** |
| `:95` | `Games/Toolkit.png` photo, public domain | **yes** |
| `:96` | `Games/Watch Together.png` photo, CC0 | **yes** (the file is in `/Games`; guide 03 notes it too) |
Nothing in `:9-27` (firmware table) is games-related.

**`todo.md`**
- `:211-218` the open item "Two emulator cores on every card forbid commercial use" becomes moot: delete it (or tick it
  "resolved by removing Games, <date>").
- `:245-248` Defaults: remove "Games," from the hidden list.
- `:197` mentions "the emulator CDN" inside a done list: history, leave.

**`todo-plan.md`** (planning record; the brief says it has an open core-licence item — it does not: `grep -w snes9x`
finds nothing; the item is only in `todo.md`):
- `:416` (games_prepare README note) moot: strike or note "removed with Games".
- `:503` (item 11, emulator CDN) and `:508` ("sandbox `/Games` (item 7)"): mark moot — `/Games` is now sandboxed by
  default and the emulators are gone.
- `:605` "Show Games, for evenings in the room." and `:635` "Show Translate, Maps, Archive and Games": remove Games.

**`docs/security-fixes/README.md`** (historical log; annotate, don't rewrite the plans):
- `:333` "HTML games in `/Games` run on the device origin" → add "**Moot (media-only cleanup):** Games removed;
  `/Games` is no longer trusted (`nomadDocNeedsSandbox`)."
- `:337` N64/PS1 cores item: add "Games and EmulatorJS removed."
- `:350` "a dedicated whiteboard switch": add "moot, the Whiteboard was removed".
- `:329` lists `/api/mp/*` among fixed routes: leave (history).
- Plans `6.2-guest-write-policy.md` (42 hits), `6.3-…md:233, 256-262, 400, 515-516, 538, 541, 598, 611`,
  `6.5-…md:42, 70, 117, 472, 475, 500, 502, 532`, `6.6-…md:326`, `U-…md:93`, `R-ui-redesign-spec.md:101, 307` and the
  mockup `assets/nomad-ui-mockup.png` (shows a "Games" card): historical design records. Leave them; the README
  annotations are enough. List kept here for the reviewer.

**`tools/card-tools/README.md`**
- `:36` remove ", [Speed up games](#8-speed-up-games)".
- `:46` "films, shows, books, music, photos, games, recipes or 3D models" → drop "games".
- `:108` "Movies, Shows, Books and Games" → "Movies, Shows and Books".
- `:150-157` delete section "### 8. Speed up games" with its image. Renumber the later sections and their anchors in
  `:34-38` (shared with guides 01, 02, 07, which delete other sections: renumber once, last).
- `:257` remove "Games," from the hidden list.
- `:276` delete the `/Games` table row; `:285` delete "A zipped ROM keeps its console extension…"; `:288` delete
  "`.md` in `/Games` is a Sega Mega Drive ROM…".
- Screens: re-shoot `docs/screens/02-main-menu.png` (item 8 "Speed up games"), `10-add-media-pick-folder.png` (item 6
  "Games"), `20-check-card-fresh.png` (`/Games` row). Delete `60-speed-up-games.png`.

**Card-tool strings:** `nomad-tools.py:34` "films, shows, music, books, photos, games and more" → drop "games";
`:54-56` delete the menu tuple. `media_types.py:17` docstring row `Games …deriveCore()` delete. `pictures.py:19`
"Movies, Shows, Books and Games covers" → drop Games; `:70` comment "Games shows its covers…" delete.
`nomad_common.py:379-380` "ships Games, Maps, …" → drop Games. `add_media.py:596` help "like Movies, Shows or Games"
→ "like Movies, Shows or Music".

**`brand/README.md:13`** "the cover for a game or a book without its own" → "the cover for a film or a book without
its own" (`placeholder.jpg` is still the shared fallback).

**Firmware comments:** listed in 4.1 step 17 and 4.2.

**Release site** (`tools/release/site/*.html`): no Games mention (searched).

### 4.6 (card tools code, referenced from §9)

- `nomad-tools.py:22` delete `import games_prepare`; `:54-56` delete the "Speed up games" entry.
- `add_media.py`: delete `BUILTIN` (`:94`) and the `if bucket.folder == "Games": …` branch (`:110-122`); `:308`
  drop `BUILTIN: 0,` from `counts`; `:327` `shown = counts[SHOWN] + counts[BUILTIN] - len(loose)` →
  `counts[SHOWN] - len(loose)`; `:479` `p[2] in (SHOWN, BUILTIN)` → `p[2] == SHOWN`.
- `media_types.py`: delete `ROM_CORES` and `ROM_WRAPPERS` with comments (`:57-75`), the Games `Bucket(...)`
  (`:178-190`) and `rom_core` (`:240-252`). Check after: `git grep -n "rom_core\|ROM_CORES\|ROM_WRAPPERS" tools/`
  prints nothing.
- `build_index.py:29-30` remove `"/Games",` (comment says "matching indexWorkerTask order": keep in step with
  `ino:5851`).
- `pictures.py:73` `COVER_FOLDERS` drop `("Games", -1)`.
- Rebuild `SD_Card_Template/Travel-Card-Tools.zip` with `tools/card-tools/build-zip.sh` once, after all card-tools
  edits from every guide (`check-zip.sh` fails CI otherwise; each rebuild adds ~2.5 MB to history).

---

## 10. Proof of removal

Run from the repository root after the work. Each must print nothing unless an exception is listed.

```sh
# files
git ls-files SD_Card_Template/Games SD_Card_Template/EmulatorJS SD_Card_Template/games.html \
  SD_Card_Template/assets/mp-client.js SD_Card_Template/assets/chess.min.js SD_Card_Template/assets/tenuki.min.js \
  tools/card-tools/games_prepare.py tools/card-tools/docs/screens/60-speed-up-games.png \
  tools/pagetest/games_cores_test.mjs tools/screen/icons/k-games.svg

# firmware symbols
git grep -n -E "MpRoom|mpRooms|gameMutex|MP_(MAX_ROOMS|CODE_LEN|GAME_LEN|TOKEN_LEN|STATE_LEN|ROOM_IDLE_MS)|handleMp|handleGamesList|/api/mp|games-list|nomadOnlyGzSibling|gzSibling|isCommunityPath|nomadIsWhiteboardLayer|nomadWhiteboardLayers|NOMAD_WB_|SK_GAMES|k_games" -- firmware tools

# web
git grep -n -i -E "mp-client|chess\.min|tenuki|EJS_|probeGames|ic-game|clearWhiteboard|data-bucket=\"Games\"|'games'|\"games\"" -- SD_Card_Template ':!SD_Card_Template/Archive'

# whiteboard anywhere outside the history docs
git grep -n -i "whiteboard" -- . ':!docs/security-fixes' ':!docs/media-only-cleanup'
#   expected: only tools/guardtest/guardtest.cpp (the new NW_ADMIN cases)

# EmulatorJS anywhere
git grep -n -i "emulatorjs" -- . ':!docs/security-fixes' ':!docs/media-only-cleanup'
#   expected exactly: NomadGuard.h (isInterfacePath + its comment, the 8.3 alias comment),
#   NomadUiManifest.h:67-69 comment, NomadUpdate.h:23-25 comment, tools/ui-manifest.py:76-78,
#   tools/uitest/golden.py:37, tools/guardtest/guardtest.cpp (:155, :163, :307, :319),
#   tools/ui-removed.txt (45 lines), docs/building-and-verifying.md:96 (the "still accepted" note),
#   docs/INSTALL.md (the "you can delete EmulatorJS/" note)

# games words in the shipped template, tools and user docs
git grep -n -i -w -E "games?|roms?|emulators?|freedoom|doom|multiplayer|snes9x|genesis_plus_gx|prboom|fceumm|gambatte|mgba" -- \
  SD_Card_Template ':!SD_Card_Template/Archive' ':!SD_Card_Template/assets/maps' \
  tools/card-tools README.md docs/INSTALL.md LICENSING.md THIRD-PARTY-NOTICES.md firmware/JcorpNomadProject/*.ino firmware/JcorpNomadProject/*.h firmware/JcorpNomadProject/*.cpp
#   expected: docs/INSTALL.md "ROM download mode"/ESP-ROM lines (:471, :579, :870), NomadBench.h:28 <rom/ets_sys.h>,
#   NomadDNS.cpp:30 connect.rom.miui.com, NomadZimServe.h:27 "CRC32 from the ROM" (if Archive kept), assets/*.min.js vendor text

# zip in sync and without games
bash tools/card-tools/check-zip.sh && ! unzip -l SD_Card_Template/Travel-Card-Tools.zip | grep -i -E "games_prepare|speed-up-games"

# tests
bash tools/guardtest/run.sh && bash tools/uitest/run.sh && bash tools/pagetest/run.sh && bash tools/card-tools/run.sh

# removal list
for p in /games.html /assets/mp-client.js /EmulatorJS/data/loader.js /EmulatorJS/LICENSE; do grep -qxF "$p" tools/ui-removed.txt || echo "missing $p"; done
test "$(grep -c '^/EmulatorJS/' tools/ui-removed.txt)" = 45 || echo "EmulatorJS removes != 45"
```

Manual check on a device with an old card: `/Games/Chess.html` returns header `Content-Security-Policy: sandbox`
(`curl -sI`), `/api/mp/state?code=X` returns the home page HTML, the home screen has no Games tile, the admin Pages
table has no Games row, Activity's page counts for Maps/Archive/... match their pre-update values (4.5).

---

## 11. Order of work, and what depends on other guides

1. Firmware `NomadGuard.h` (4.2) + guardtest (§8) together; run guardtest.
2. `.ino` (4.1) in the listed order, `NomadStatus.*` + icon regeneration (4.3), `NomadUsage.h` (4.5, coordinate:
   do it once for all page guides, before or with the first `kMenuPages` change). Build both boards with
   `tools/build.sh` (not done in this research).
3. Web (4.4) and delete the template files (§3). Run pagetest after its edits (§8).
4. `tools/ui-removed.txt` (§7). Do **not** touch `isInterfacePath`'s `/emulatorjs`, `ui-manifest.py:78`, `golden.py:37`.
5. Card tools (4.6), then one zip rebuild after every guide's card-tools edits.
6. Docs (§9), card-tools README renumbering last (shared).

Dependencies: guide 03 (Watch Together card in `/Games`, `watch.html:132`, `admin.html:1194`, `clearCommunityDir`);
guide 08 (the visitor `/save` branch and `nomadVisitorPage` once Cookbook goes); guide 06 (`/Files/` in the cache rule,
`visitorPageOn`); guide 02 (`archiveTypeForExt` "rom" lines; `zim-frame.js` in the same cache-rule line); every page
guide (`kMenuPages`, `STATUS_SEGS`, menu `TILE_KEYS`/`runSix`, `.system-ui.json`, the 512-remove budget). Count of
removes from this guide: 49.

---

## 12. Risks, unknowns and questions for the owner

Risks:
1. **Removing `/emulatorjs` from the interface rule breaks the release** (proved, §7). Keep it.
2. **Usage counts shift** without the 4.5 migration (silent wrong numbers in the admin's Activity page).
3. **`/Games` cannot be removed by the update.** Old cards keep 29 MB of template files plus owner ROMs; the pages
   become sandboxed dead pages. Release notes must say so (or do G-2).
4. **Toolkit disappears** (timers, converter, calculator, metronome...). It is not a game; the owner may want to know.
5. Visitors' emulator saves live only in their phones' IndexedDB and become unreachable.
6. The menu's `runSix` fallback is positional; editing `TILE_KEYS` without `runSix` silently mislabels tiles on
   firmware without `/api/menu`.

Unknowns (not verified):
- Firmware compile of the edited tree (no Arduino build run). **UNVERIFIED.**
- Browser behaviour of the sandboxed `/Games/*.html` (reasoned from code: CSP `sandbox` with no tokens blocks script).
- Whether the admin file browser lists dot folders like `/.whiteboard` (no filter seen in `nomad-files.js`). **UNVERIFIED.**
- Whether root GIFs (`NomadMk5Scan.gif`) show a "Games" ring segment: not opened; they are not linked from any doc
  (only listed in `LICENSING.md:71`, `todo.md:123`, `todo-plan.md:319-322` as Jcorp images).

Questions for the owner:
- G-1: clear visitors' EmulatorJS IndexedDB/localStorage once? (recommend: yes, it frees phone storage)
- G-2: firmware sweep of template files in `/Games` and of `/.whiteboard`? (recommend: no; release notes instead)
- Keep Toolkit somewhere (e.g. a root page)? Working assumption: no ("nothing else is needed").
- If Watch Together is kept (guide 03 module), its only Games-side change is the card going away and `watch.html:132`.

Brief corrections: four `/api/mp/*` routes, not five; `games.html` lists games from `/api/index?path=/Games`, and
`/api/games-list` is used only by `menu.html`'s `probeGames()` fallback; `todo-plan.md` has no core-licence item;
`links_test.mjs` and `tools/webtest/` have no game hooks; the only "ROM sample" is `Freedoom.wad`; no COOP/COEP or
SharedArrayBuffer handling exists; `NomadUpdate.h` treats `/EmulatorJS/` as an interface path (yes, via
`isInterfacePath`), which is exactly why it must stay.

---

## 13. Search log

Read in full: `00-research-brief.md`, `games.html`, `NomadGuard.h`, `assets/mp-client.js` (first 80 lines + the
rest by grep), `Games/Watch Together.html`, `tools/ui-removed.txt`, `tools/uitest/golden.py`, `tools/pagetest/run.sh`.
Read in part (the cited ranges): `JcorpNomadProject.ino` (755-799, 860-890, 1236-1290, 2290-2300, 2452-2626,
3940-4065, 4150-4630, 5812-5870, 6085-6210, 6395-6560, 6700-6740, 6912-6933, 7080-7100, 7255-7455, 7690-7850),
`NomadUsage.h` (1-160), `NomadStatus.h` (20-62), `NomadStatus.cpp` (20-100, 160-200), `NomadUiManifest.h`
(1-160, 245-275), `NomadUpdate.h` (15-80, 165-195), `NomadGuardWeb.h` (80-100), `NomadDLNA.cpp` (288-302),
`tools/ui-manifest.py` (50-310), `tools/release/ui-assets.sh` (1-30), `guardtest.cpp` (20-360),
`check_pages.py` (1-60, 110-140), `visitor_writes_test.mjs` (1-30, 115-160), `games_cores_test.mjs` (1-40),
`links_test.mjs` (1-25), `webtest/run.sh`, `menu.html` (255-290, 385-420, 815-910, 1135-1150, 1240-1250,
1325-1350, 1405-1530), `admin.js` (1620-1660, 1750-1875, 2685-2700), `admin.html` (1185-1210), card tools
(`nomad-tools.py` 15-75, `add_media.py` 85-130, 300-335, 470-485, `media_types.py` 1-80, 170-262,
`games_prepare.py` 1-60, 120-140, `nomad_common.py` 370-390, `build_index.py` 25-35, `pictures.py` 15-22, 66-76),
`README.md`, `INSTALL.md`, `LICENSING.md`, `THIRD-PARTY-NOTICES.md` (1-110), `todo.md` (192-250), `todo-plan.md`
(405-420, 495-512, 598-640), card-tools `README.md` (30-50, 104-110, 145-160, 252-292), security-fixes `README.md`
(329-352). Images viewed: card-tools screens 02, 10, 20, 40; `docs/security-fixes/assets/nomad-ui-mockup.png`.

Scratch runs (copy at `.../scratchpad/agents/04/tree`): guardtest with the proposed NomadGuard edits (366 passed);
uitest (79 passed, 919 files in the current manifest); ui-manifest build with `--previous` after deleting Games
(870 files, 50 removals); same with `/emulatorjs` dropped from `interface_path` (refused).

Term counts (`git grep -I -i -E`, excluding `docs/media-only-cleanup`, `SD_Card_Template/EmulatorJS`, `/Archive`,
`assets/maps`): `games?` 524 hits/52 files; `emulatorjs` 75/23; `emulator` 105/28; `whiteboard` 103/12; `/api/mp`
21/5; `mp-client` 5/5; `chess` 22/8; `tenuki` 9/3; `freedoom` 11/4; `doom` 18/5; `prboom` 15/4; `snes9x` 5/3;
`genesis_plus_gx` 11/5; `libretro` 1/1; `retroarch` 0; `\brom\b` 64/21; `\broms\b` 17/10; `\.wad\b` 7/5;
`multiplayer` 8/4; `play together` 3/3; `gzsibling` 8/2; `wasm` 60/18; `sharedarraybuffer` 4/4;
`cross-origin-(opener|embedder)` 0; `gamepad` 0; `save state` 1/1; `\bseat\b` 37/8; `toolkit` 7/4; `minesweeper`
5/3; `\b2048\b` 65/38 (mostly byte sizes, dead end); `gameMutex` 25/1; `SK_GAMES` 3/3; `k-games` 0 in text (the
SVG file name only); storage keys `nomadgame|nomad_wb|nomad_toolkit|nomadGamesSize|nomad:games` 17/8; `ejs[-_]` 28/3.
Also searched: `MpRoom|mpRooms|MP_*|handleMp*|handleGamesList|games-list|benchip`; `isCommunityPath|isInterfacePath|
nomadDocNeedsSandbox|nomadVisitorPage|visitorPageOn|NOMAD_WB_*|nomadIsWhiteboardLayer|nomadVisitorSaveMax|
nomadWhiteboardLayers|nomadWriteNeedsConfirm|nomadMakesRootFolder`; `sendSdFile(`; `Cross-Origin|SharedArrayBuffer|
crossOriginIsolated` in firmware and pages; `.wasm` in the template; every Games file basename; `kMenuPages`;
`SK_`; `STATUS_SEGS`; `ui-removed|--previous`; `rmdir` in `NomadUpdate.h` (0); `hidden_page_note`; EmulatorJS
storage names in `emulator.min.js`; `unzip -l Travel-Card-Tools.zip`; `.github/workflows` for game/pagetest steps.

Dead ends: `SD_Card_Template/Archive/.nomad-zim/words-*.dat`, `0.list` and the sample `.zim` match "games"/"chess"
because they are Wikipedia text (guide 02's files). `rom` hits in `NomadBench.h:28`, `NomadDNS.cpp:30`,
`NomadZimServe.h:27`, `xz_nomad.c`, `flash-nomad.sh`, `6.1-secure-first-run.md`, `INSTALL.md:471/579/870` are the
ESP32 boot ROM or a hostname. `seat` hits in `NomadParty.h` are Watch Together's. `NomadHealth.h:342`,
`NomadDLNA.cpp:293-298`, `cards.py`, `subtitles.py`, `fix_videos.py` have no Games entry. `NomadSupport.h`,
`NomadGuardWeb.h` (beyond the generic hook), `links_test.mjs`, `tools/webtest/`, `tools/fwtest`, `setuptest`,
`authtest`, `casttest`, `updatecfg`, `tools/release/*` and `.gitattributes`: no game hooks.
