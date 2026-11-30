# Firmware engineer: the complete end state, built and reviewed

**Verdict: SAFE WITH THE CHANGES BELOW.** The complete end state builds for both boards
(2,185,627-byte sketch each, 169,648 bytes under the baseline) and every host suite that touches
firmware code passes. The guides as written are not safe on their own. The corrections at BLOCKER
and MAJOR level below must go in, and the hardware steps at the end have to pass on a real unit.

**About the patch:** `firmware-trial/modified-files.patch` is a reference for the implementer. Do
not apply it blindly. The guide edits (trial C) and the shims I wrote are tested by build and host
suites, and I am confident in them. The two items marked *sketch* in §3 are designs for owner
decisions; only part of them is built.

Scratch tree: `/tmp/claude-0/-home-user-travel/0e8f1b1d-e67c-5d5a-a860-4bf3e8a5e6de/scratchpad/fw-engineer/final`
(branch `fw-final`, four commits on `ecaa43c`, measured at `694e116`). Exact commands:
`firmware-trial/build-results.txt`.

---

## 1. Build and suite results

| | Sketch | Globals | Slot | vs baseline |
|---|---|---|---|---|
| Baseline s3-usba / s3-usbc | 2,355,275 | 142,864 | 74.9 % | |
| **End state s3-usba** | **2,185,627** | **137,664** | 69.5 % | −169,648 / −5,200 |
| **End state s3-usbc** | **2,185,627** | **137,664** | 69.5 % | −169,648 / −5,200 |

- The s3-usbc baseline was built here for the first time. It matches s3-usba to the byte.
- Both end-state images pass `nomadfw.py info`: magic ok, digest ok, stamp `version=2.0.0`.
- The ESP32-S3's RTC_NOINIT variables (the safe-mode counters, the hang record and
  `g_hotspotOnce`) are at the **same addresses** in the baseline ELF and in both end-state ELFs
  (`nm`). So a crash record survives the upgrade and a rollback in both directions.
- Trial C was 2,183,647 bytes. The settled decisions add 1,980 bytes.
- The numbers come from an incremental dev build of a committed tree. A `--reproducible` build can
  be up to 16 bytes smaller (sceptic D, item 5).

| Suite | Baseline | End state | Notes |
|---|---|---|---|
| guardtest | 384/0 | **369/0** | guide 13 diff 319, plus 43 retired-page and 7 retired-state cases |
| fwtest | 329/0 | 329/0 | |
| test_nomadfw.py | 18 OK | 18 OK | |
| build/test-plan.sh | 28/0 | 28/0 | |
| authtest | 30/0 | 30/0 | |
| setuptest | 39+16+11 | 39+16+11 | |
| uitest | 79/0 | **84/0** | new vectors: 513, 886, 2048 removes ok; 2049 is `format`; a remove under `/EmulatorJS` ok. Golden still 919 files: the template is not trimmed in this firmware-only tree |
| updatecfg/check.sh | pass | pass | map-pack block left until guide 01 deletes `map_packs.py` |
| casttest | 81,413 + 20 + 16 | same | |
| webtest | 55/0 + grep | same | |
| release/run.sh | 36 + 11 OK | 36 + 11 OK | with `MAX_REMOVES = 2048` and the legacy-limit guard |
| zimtest | 107 + mutate | deleted | |
| **new** usagetest | | **10/0** | runs the real 1.0.1 and 2.0.0 `NomadUsage.h` lines, both directions |
| **new** oldcardtest | | **11/0** | v1.0.1 `menu.html` in Chromium against the 2.0.0 shims. The control without the shims shows Books, Chat, Cookbook, Files, Workshop |
| screen preview | 20 cards | 21 cards | builds with the toolchain's LVGL 8.3.10; `06b-scan-old-card` shows old folders as Other |

Inkscape 1.2.2 is installed. `nomad_status_icons.c` was **regenerated**, not hand-edited:
deletions only (`0 216`), and 5 k-icons remain. Not run: pagetest and card-tools (their edits
belong to the interface and card-tool guides) and shellcheck (not installed).

---

## 2. What I built, and every place I had to decide

Starting point: sceptic D's trial C (guides 11, 12 and 13 applied together), cherry-picked as-is.
On top of it:

| # | Item | What I did | Where |
|---|---|---|---|
| 1 | Retired-page refusal (decision 1) | `nomadRetiredPage()` in `NomadGuard.h` lists the 15 root pages, `zim-sw.js`, and `/Games/**` `.html/.htm/.xhtml/.html.gz`. It folds the path with `canonicalPath`, so `/MAPS.HTML`, `//maps.html` and `/maps.html.` are caught too. It is called **first** in `sendSdFile`, before the hidden check and before the card is touched. The answer is `302 Location: /menu` with `no-store`. guardtest has 43 cases: every retired page, the odd spellings, and every kept page must **not** match. | `NomadGuard.h`, `.ino` `sendSdFile` |
| 2 | Why only `sendSdFile` | Every page and file route reaches the card through `sendSdFile`: the page table, `onNotFound`'s file branch and `/assets/*`. The other path, `handleRangeRequest` (`/media`, Range requests), serves `.html` as `application/octet-stream` with `nosniff`, so a browser never renders it. The admin file browser opens files through `/media`, so it still works. | |
| 3 | `/api/menu` (decision 2) | Trial C already had the constant answer and had removed `g_menuLock`, the helpers and the tick. I added the keep-for-good comment. Because the declarations are gone, a stray `7803`/`9185` is now a compile error, not a boot loop. | `.ino` `handleMenuFeatures` |
| 4 | JSON 404 for unknown `/api/*` | `url.startsWith("/api/")` → `404 {"error":"not found"}`, `no-store`. It sits right after the WhatsApp check and **before the Range branch** (guide 14 says "before the file branch"; an `/api/x` request with a Range header would otherwise reach `handleRangeRequest`). Routes are matched case-sensitively, so this is too. I checked every `/api/` URL in the kept pages: all are registered routes, so no kept page relied on the `index.html` fallback. | `.ino` `onNotFound` |
| 5 | `hiddenPages` additions (decision 9) | `uiConfigForPages()` is applied in `GET /api/ui-config` only. It adds books, files, games, maps, archive, chat, translate, cookbook and workshop to `hiddenPages` when they are missing. It also covers the handler's own fallback: on a 200 ms mutex timeout the handler serves `"{}"`, and that `{}` would otherwise un-hide Books, Files and Chat. The file and the RAM copy keep what the admin saved. Whatever an old admin page or a restored backup (`admin.js:2351`) posts, `uiConfigBuild` keeps it as strings under 24 characters, and the next GET adds the keys again. So the save path cannot undo it. The `nomad-utils.js` fallback reads `/.system-ui.json` only if the API answer fails to parse, and it now always parses. `"watch"` is **not** added: v1.0.1's menu has no Watch tile. | `.ino` after `uiConfigBuild` |
| 6 | Usage file (decision 3) | Guide 13 §4.3 as trial C had it. I added a comment that the frozen list must stay. Proven both ways by `usagetest` on the real code. On upgrade, each count lands under its own page. On rollback, 1.0.x reads the v2 object as no counts: it restarts them and never misfiles one. A re-upgrade then reads the v1 file by name. | `NomadUsage.h` |
| 7 | `kLoopSteps` | Slot 16 `"menu"` is now `"-"` too, so slots 15 and 16 are both placeholders. No renumbering. | `NomadSupport.h` |
| 8 | Indexer skip list (decision 5) | `isRetiredTopFolder()`: `/Books /Files /Games /Cookbook /Workshop /Maps /Translate`, matched **case-insensitively** on the whole first component. FAT opens `/books` as `/Books`, and the guides' `path == "/Books"` form would miss a lower-case folder. `/Archive` is unchanged. The bucket lists were already as settled. | `.ino:852` |
| 9 | Remove limit (decision 7) | `NOMAD_UI_MAX_REMOVES` is 2048. The check's `exists()` pass and the commit's remove loop each yield (`vTaskDelay(1)` every 16); guide 14 only named the remove loop. `r.reserve` now counts removes. In the tool: `MAX_REMOVES = 2048`, plus the legacy guard (more than 512 removes needs `--min-firmware 2.0.0`). | `NomadUiManifest.h`, `NomadUpdate.h`, `tools/ui-manifest.py` |
| 10 | Remove skipped silently (**new**, pre-existing bug) | If the card lock was not had within 5 s, the commit skipped the remove without counting it or reporting it. The NVS build was still written, so the orphan was never offered again. With 886 removes this gets more likely. Now: a lock miss in the check counts the file as present, and a lock miss in the commit goes into `failed`, so the build is not recorded and the next check retries. | `NomadUpdate.h` |
| 11 | Device screen (decision 8) | Guide 09: five kinds, `static_assert(STATUS_SEGS == SK_COUNT)`, the 8 SVGs deleted, icons regenerated, `preview.cpp` updated. Guide 09 cites `preview.cpp:111-125`; the block is at `73-87`. | |
| 12 | Smaller ones (decision 12) | `.epub` MIME restored (trial C had followed guide 11 E-M1 and deleted it). `gzSibling` parameter and both `false,` arguments removed. `POST /api/clock` deleted. `NomadClock.h` header rewritten: sign-in sets the clock; the GET is kept. `/Archive` media branches gone. `nomadExtOf` deleted. The stale "community caches below" comment fixed. `/emulatorjs` keep-for-good comment added. | |
| 13 | Version | `NOMAD_FW_VERSION "2.0.0"` is set in the trial so the outputs carry it. Guide 14 is right that this belongs in the release commit. | |
| 14 | Old chat and whiteboard data, read side (**new**, my addition, decided by me) | `nomadRetiredState()` covers `/.chat/**` and `/.whiteboard/**`. A step 1b in `nomadGuardMiddleware` answers 404 to a non-admin for these paths, whether named in the URL or in any path parameter. That covers `onNotFound`, `/media?file=` and `/listfiles?dir=`. The admin can still look and delete. guardtest has 7 cases. This closes "any visitor can read `/.chat/log.jsonl`" whichever way the owner decides on deletion, and it is rollback-safe. | `NomadGuard.h`, `NomadGuardWeb.h` |

Guide edits not made here, because they are not firmware: the template and the `tools/ui-removed.txt`
contents (886 lines, generated by guide 14 §4.3), pagetest, card-tools, CI's suite loop and
`updatecfg`'s map-pack block. The `.mjs` test in `nomadCacheFor` is left; it is harmless.

### Names of removed sections that must stay (allowlist for the acceptance greps)

Each one carries a KEEP comment in the code:

1. `NomadGuard.h` `nomadRetiredPage()`: the `kRetired[]` page list and `/games/`.
2. `NomadGuard.h` `nomadRetiredState()`: `/.chat`, `/.whiteboard`.
3. `NomadGuard.h` `isInterfacePath()`: `/emulatorjs`, for good (`tools/ui-manifest.py` too).
4. `.ino` `handleMenuFeatures()`: the six keys `archive games maps translate cookbook workshop`, and the route `"/api/menu"`.
5. `.ino` `uiConfigForPages()`: `kRetiredPageKeys[]` (nine keys).
6. `.ino` `isRetiredTopFolder()`: `kRetired[]` folders, and the `/Archive` skip line.
7. `NomadUsage.h` `kUsagePagesV1[]`: the frozen 13-name v1 order.
8. `tools/guardtest/guardtest.cpp`: the retired-page and retired-state cases.
9. `tools/uitest/make_vectors.py`: the `/EmulatorJS/data/loader.js` remove vector.

---

## 3. Corrections to the guides

| # | Guide, section | Says | Right | Severity |
|---|---|---|---|---|
| C1 | 11 E-P4 + 12 E10/E11 | removes pages from the page table; nothing else | without a refusal, every default v1.0.x card serves its hidden Games, Maps, Archive, Translate, Cookbook, Workshop and Chat pages as trusted root pages after the **firmware** update. Built: item 1 | **BLOCKER** (sceptic D; now designed, built, tested) |
| C2 | 12 row 7803-7804, §4, §6.8, §10 | `/api/menu` REMOVE | keep it as a constant (item 3). Without it, old menus keep cached tiles; with the 404 shim and without it, old menus probe the card and show Translate, Cookbook and Workshop (oldcardtest control) | **MAJOR** |
| C3 | 12 E11, 14 §4.5 | JSON 404 "before the file branch", owned by neither | one `onNotFound` edit, before the Range branch, landing with C2 | **MAJOR** |
| C4 | 13 §2 inventory | `NomadUiManifest.h`, `NomadUpdate.h`, `NomadUpdateConfig.h` UNCHANGED | EDIT (guide 14 §4.1, 4.4, 4.6). Without the limit raise, 2.0.0 refuses its own interface list | **MAJOR** |
| C5 | 10 / 11 / 14: who serves `hiddenPages` | nobody wrote it | item 5. Must also cover the `"{}"` fallback in the GET handler | **MAJOR** |
| C6 | 11 E-U1 | positional v2 usage file | guide 13 §4.3 (rollback misfiles Gallery as Books otherwise). usagetest proves it | **MAJOR** |
| C7 | 11 E-I2/E-I6, 12 §7 | non-bucket folders "never indexed" / cost "unchanged" | `/Books` becomes a depth-10 walk. Skip all seven, case-insensitively (item 8) | **MAJOR** |
| C8 | 12 §12 order | guard edit, then E8 and E13 "after" | the same commit, or the tree does not compile | **MAJOR** |
| C9 | 14 §4.4 / `NomadUpdate.h` (pre-existing) | yield in the remove loop | also yield in the check's `exists()` loop, **and** report lock-miss skips (item 10). Otherwise an orphan can stay with the build recorded as installed | **MAJOR** (new) |
| C10 | 03 A7 (chat history delete in `setup()`) | delete `/.chat` at every boot, in `setup()` | not while the image is proving itself; see §4 R6. Add the read refusal (item 14) whichever way the owner decides | **MAJOR** (new) |
| C11 | 11 E-M1 | delete `.epub` MIME | keep it: the admin file browser opens `.epub` through `/media` | MINOR |
| C12 | 05/06 skip-list snippet | `path == "/Books" \|\| path.startsWith("/Books/")` | case-insensitive first component | MINOR |
| C13 | 14 §4.5 | add the 404 "before the file branch" | before the Range branch | MINOR |
| C14 | 13 §4.4 | only slot 15 becomes a placeholder | slot 16 too | MINOR |
| C15 | 13 §4.6 | `POST /api/clock` stays | deleted (decision 12); `NomadClock.h` comment rewritten to match | MINOR |
| C16 | 09 §4.5 | `preview.cpp:111-125` | `73-87` | MINOR |
| C17 | 14 §8.3 | guardtest "fewer than 384" | 369 with the shim cases (319 + 50) | MINOR |
| C18 | 13 §4.1 | guard diff | also delete `nomadExtOf` and fix the comment at `:168` | MINOR |
| C19 | 12 / 04 | `gzSibling` comment-only | remove the parameter (decision 12) | MINOR |

---

## 4. Review of the end state (boot, run time, concurrency, failures, update, old cards)

**Boot (`setup()`).** I walked it against trial C's deletions and found nothing kept that relied
on a side effect of a removed init:

- `gameMutex` had no other taker.
- The chat ring, party store and ZIM arena (4.7 MB of PSRAM, claimed late) were used only by their
  own headers. Removing the arena frees one contiguous block and changes no allocation order before
  it.
- `nomadChatRegister` was the only thing that fed the clock between sign-ins. The clock is now
  restored at boot, saved every 10 minutes and at sign-in. Admin sessions are unaffected.
- Safe mode level 2 loses only "no archive arena".
- Two fewer tasks ("zim", "unzip"; their stacks were in PSRAM). Internal heap gains a few hundred
  bytes of route objects. The image is 170 KB smaller, which only helps the 40 KB-heap check in the
  firmware proving step.

**Run time.**
- `loop()` loses the chat tick (an `sdMutex` take every second) and the menu tick (one every 30 s).
  Nothing kept needed either to serialise it.
- No stack size was tuned to a removed call chain: `updWork` stays 8 KB and gains no depth.
- No watchdog was fed from a removed loop. The `loop()` heartbeat is untouched.
- Handler chain, in order:
  1. front handler (OPTIONS: no `/zimview/` exception left);
  2. `NomadLimitHandler` (removed routes get the generic 16 KB body limit);
  3. guard middleware (new step 1b);
  4. routes;
  5. `onNotFound`: WhatsApp → `/api/` 404 → Range/media → file branch (retired check inside
     `sendSdFile`) → captive portal → `index.html`.

**Failure paths.**
- Card pulled: unchanged.
- Card full: unchanged. The visitor `/save` branch, which had its own queue-slot reserve, is gone;
  visitors get 401.
- Crash records: same RTC addresses (§1). `kLoopSteps` numbering is preserved, so the old firmware
  names the new firmware's hang step correctly after a rollback.

**The update itself.**
- 1.0.1 → 2.0.0 firmware: same trailer, slot and partition table. The version rises. The 60 s
  proof and 120 s deadline are unchanged.
- Then the interface update with 886 removes. Measured on the PC:
  - parse and policy at 886 and 2048 (uitest);
  - PSRAM: `dels` 886 × 8 B ≈ 7 KB, plus the list (~49 KB) and the check's JSON reply (~5.5 KB of
    indexes, String heap).
- Not measured, hardware only:
  - time under the lock: per file, never held across files;
  - the journal: about 920 lines, written under **one** lock hold of up to 5 s, so films may
    stutter once;
  - total commit time: 886 × (remove plus remove of the `.nomad-old` sibling).
- Power cut mid-commit: `nomadUpdateRecover` runs in `setup()` before the heartbeat starts, so no
  watchdog can cut it. Its bound is now 4096 lines; 1.0.1's is 2560, still enough if the firmware
  is rolled back mid-recovery.
- Reverse direction (rollback to 1.0.1 after the interface update):
  - 1.0.1 serves the 2.0.0 pages. They only call routes 1.0.1 has.
  - Usage page counts restart.
  - NVS `nomadui/build` holds 2.0.0's build, so 1.0.1 offers no interface "update" unless older
    builds are allowed.

**Old cards (first boot of 2.0.0 on a full v1.0.1 card).**
- `/.system-ui.json` is read; removed names in `dlOff`/`ulOff` are dropped in RAM (a lifted
  download switch for Books and Files, MINOR, sceptic D). `hiddenPages` is kept.
- `usage.json` v1 is migrated.
- No reindex: OTA restarts don't set the flag, and `root.index.ndjson` exists.
- The old folders are skipped by the indexer but still listed in the root index.
- The old index files stay. `/api/index?path=/Books` serves the stale one to nobody.
- The old pages get a 302 to `/menu`. `/books` (no dot) falls to `index.html`.
- `/.chat` and `/.whiteboard` are admin-only.
- The old menu shows exactly the four tiles (oldcardtest, 5 configs × 2 phone states).

**Risks that remain, and how each is tested**

| # | Risk | Test |
|---|---|---|
| R1 | Commit time and stutter with 886 removes | acceptance A4 (time it; play a film during it) |
| R2 | Power cut mid-remove, recovery time at boot | A5 |
| R3 | `rmdir` of empty folders is not done (guide 14 option): 1.5 K empty dirs stay under `/assets/maps` | A4 (file browser look); harmless |
| R4 | Old pages cached in a phone's browser still run, against the 404/redirects | A9 |
| R5 | A firmware rollback during the interface commit (both within 2 min) | A6 |
| R6 | Chat history, owner decision (below) | A9 |
| R7 | Watch Together, owner decision (below) | build-time |

**Owner decisions, both ways.**

- *Chat history.*
  - **Keep on card:** zero code beyond item 14, which is built. Visitors can no longer read it;
    the admin deletes `/.chat` in the file browser. Cost: about 0.3 KB of flash, already in the
    numbers.
  - **Delete:** add guide 03's walk, but run it **only when the image is not on trial**:
    `if (!g_fwProving)` in `setup()`, plus the same job queued from `fwKeep()` (on the
    DeleteWorker, not `async_tcp`), with an NVS flag so it runs once.
    - Never run it in the 60-120 s proving window: a rollback would hand 1.0.1 a card whose chat
      history the owner was told was kept.
    - Cost: about 0.5 KB of flash, and a one-off delete of at most about 1,000 lines' worth of
      files.
  - This part is a **sketch**, not built.
- *Watch Together kept:*
  - restore `NomadParty.h`, `nomadPartyRegister`, the `watch` page route, `watchOff` in
    `uiConfigBuild`, and the `/api/party/*` routes;
  - delete `"/watch.html"` from `kRetired[]`.
  - Cost: roughly the party header's share of the 131 KB trial A saving (guide 03 has the
    figure), plus 9 routes. Not built here.

**The new design (travel router, WiFi Mode). Listed, not fixed.**

1. The screen's "Connected Users" count, `getConnectedUserCount()`, the usage peak and
   `/api/status` `users`/`clients` all count **hotspot** clients only. In WiFi Mode they read 0.
2. A unit powered by the router reboots whenever the router does. A power cut in the first
   60-120 s after a firmware update rolls the update back, because the image is aborted while it
   is still proving itself. The update notes should say: don't touch power for 2 minutes.
3. On a cold start, WiFi Mode waits up to 90 s for the router (`NOMAD_STA_ROUTER_WAIT_MS`). That is
   good for the Beryl, but the screen says "Waiting for WiFi" for that long. Holding the button
   during the wait turns WiFi Mode auto-reconnect **off** for good.
4. Safe mode level 2 forces the hotspot: a unit in a crash loop disappears from the router's
   network.
5. DLNA in STA mode needs `dlnaSta`, which is off by default (`dlnaWanted()`). On a router network
   the TV won't see Travel until that is turned on.
6. The captive portal and the WhatsApp/probe handling are hotspot-only code paths. They are
   harmless in STA mode.

---

## 5. Hardware-only unknowns

1. Commit time for 886 removes on a real card (FAT32 and exFAT), and whether the single journal
   write's lock hold (~920 lines) makes a playing film stall or a page 503.
2. Recovery time at boot for an 886-line journal after a power cut. Nothing watches `setup()`, so
   it is not a crash risk, but it is a long "Starting" screen.
3. Whether `SD_MMC.remove` of 886 files leaves any `.nomad-old` debris on exFAT.
4. Free internal heap at the interface check with an 886-remove reply String, from the support
   file's heap low-water mark.
5. The new PSRAM layout (no 4.7 MB arena) under four films and Play on TV: expected better, not
   measured.
6. The retired-page 302 and the 404 JSON as seen by the browsers in the field (Safari's cached
   pages).

---

## 6. On-device acceptance script

Prerequisites:
- one unit flashed with v1.0.1 and holding a full v1.0.1 card, with content in every old folder,
  Chat used (so `/.chat/log.jsonl` exists) and usage counts on Books and Gallery;
- one blank unit and a freshly imaged 2.0.0 card;
- a phone that has opened the v1.0.1 menu with Games, Maps and Cookbook tiles showing;
- the admin Logs page open, and the support file downloadable.

"Logs" means admin → Logs. "Support" means the support file.

| Step | Action | Expected | Failure looks like |
|---|---|---|---|
| A1 Fresh flash | USB-flash 2.0.0 merged bin to the blank unit with the 2.0.0 card; first-run setup | Screen: Starting → First-time setup → address. Logs: no error. Support: version 2.0.0, safe mode 0 | Boot loop (screen restarts at "Starting"); support "Restarted: loop stopped"; `abort()` in serial |
| A2 Firmware OTA | On the v1.0.1 unit: admin → Firmware → check → apply. **Don't touch power for 2 min** | Restarts. After 60 s, Logs "Firmware 2.0.0 started fine and is kept". Screen legend shows Movies, Shows, Music, Gallery, Other only | Logs "failed its start-up check (...), going back"; Firmware card "it crashed while starting"; version still 1.0.1 |
| A3 Old card, new firmware | Before the interface update: open `/menu` on the phone that remembered tiles; type `/games.html`, `/maps.html`, `/books.html`, `/chat.html`, `/Games/2048.html` | Exactly 4 tiles. Each address → back to the menu (302). `/api/maps-list`, `/api/chat` → JSON 404. `/.chat/log.jsonl` as visitor → 404; as admin → the file | Any removed tile; any old page renders; JSON-parse errors looping in the browser console |
| A4 Interface OTA | admin → Interface → check (expect ~886 to remove, minus absent) → commit. Play a film on a second phone throughout | "done": 34 replaced or added, ~886 removed, failed `[]`. Film keeps playing (one stutter acceptable). Time it; record in the report. `/Movies`, `/Books`, `/Maps` content untouched. Second check offers nothing | "The update list is malformed" (firmware still 1.0.x, or the limit not raised); failed list non-empty; the build re-offered; the film stops for good; a 503 storm in Logs |
| A5 Power cut | Repeat A4 on a fresh v1.0.1 card, pull power when the progress bar is half-way through removes | Next boot Logs/serial "[Update] an interface update was cut short: N line(s) ... deleted". Second check offers nothing, or only the files still left | Unit stuck at "Starting" for more than 2 min; a page half old and half new; journal `/.system-index/update-swap.txt` still present after boot |
| A6 Rollback | On a 2.0.0 unit with the 2.0.0 interface: admin → Firmware → allow older → 1.0.1 | 1.0.1 boots, serves the 2.0.0 pages, 4 tiles; Usage page counts read 0 (by design); Movies plays | Crash loop; Usage shows a Gallery count under Books (the positional bug) |
| A7 Four sections | Movies (resume, subtitles, seek preview), Shows (season), Music (songs, playlist, queue), Gallery (photo, visitor upload with uploads on) | All work; Usage counts the right page each time | 403 "turned off" on a kept page; usage rising on the wrong section |
| A8 Play on TV, DLNA | Cast a film to a Chromecast; browse from a DLNA TV (hotspot, and WiFi Mode with DLNA on) | Plays; DLNA lists Movies, Shows, Music, Gallery | Cast "not found" (OPTIONS preflight changed); DLNA empty |
| A9 Visitor probes | As a visitor: `/save` POST (any path) → 401; `/listfiles?dir=/.chat` → 404; `/media?file=/.chat/log.jsonl` → 404; `/api/party/state` → JSON 404; a cached old `chat.html` (if the browser has one) fails quietly | As stated | Any 200 with content |
| A10 Admin file browser | Open `/Books/x.pdf`, `/Books/x.epub`, `/Games/readme.txt`; delete `/Games` and `/.chat` | All open (through `/media`), deletes succeed | `.epub` downloads as octet-stream (MIME lost); `.chat` invisible to the admin |
| A11 USB mode | Enter USB mode, copy a film into `/Movies`, leave | Reindex runs on the bucket folders only. The screen never shows "Indexing / Books" | "Indexing / Books" (skip list missing) |
| A12 Safe mode | Bench build `NOMAD_FW_BENCH_FAIL` or `/bench/fault` crash ×3, then ×5 | Level 1: "Indexing and TV support are off". Level 2: hotspot only, pages and admin work, `/api/menu` answers | Boot loop without safe mode; level 2 crash at `/api/menu` (the menu lock) |
| A13 Old admin page | Before the interface update, on the old `admin.html`: Pages table, save, restore an old backup | Removed sections show as hidden. Save works. After restore `/api/ui-config` still lists the nine keys in `hiddenPages` | Books/Files/Chat tiles appear on the old menu after a save or restore |
