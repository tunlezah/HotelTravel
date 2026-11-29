# 11 Firmware census, part 1: `JcorpNomadProject.ino` lines 1 to 4750

Baseline commit `ecaa43cd209c3cfedd163482529b4a0f952d3acd`, 2026-11-29. The file has 9,201 lines.
This census covers lines 1 to 4750. Lines 4650 to 9201 are another agent's (the overlap is on
purpose). All line numbers are from the baseline. Every row in the table below was read in order.
No range was sampled.

Summary:
1. Lines 1 to 4750 hold the **shared library indexer core** (`writeNDIndexForDir`, about lines
   1395 to 2088), the media streamer (`handleRangeRequest`, 3326 to 3946), settings, the UI-config
   page registry (`kMenuPages`, 2470), OPDS (3043 to 3250), the archive, games and maps list
   handlers (4025 to 4352), the `/api/menu` answer (4264 to 4345) and the multiplayer room store
   (768 to 790 and 4354 to 4622).
2. **No route is registered in this half.** There are zero `server.on(` calls in lines 1 to 4750.
   The handlers defined here are registered at 7097 to 7098, 7270 to 7280, 7331, 7738 to 7739 and
   7804 (listed in section 4.4).
3. To delete: OPDS (about 230 lines), the archive, games and maps lists (about 220), the
   multiplayer store (about 300), the comic-folder logic, and four helpers. Together that is about
   900 lines. The `mpRooms` table frees **4,544 bytes of internal static RAM**.
4. The indexer edits are small and leave the Movies, Shows, Music, Gallery and root indexes
   **byte-identical**. Every Books branch in it is behind `startsWith("/Books")`.
5. **Biggest risk:** shrinking `kMenuPages` (2470) silently changes the meaning of the saved
   `/config/usage.json`. `NomadUsage.h:25,105,149` stores page counts **by position**, so after
   the edit Gallery would inherit the old Books count. That needs a migration (edit E-U1). The
   second risk is `/api/menu`: old cached `menu.html` uses it as its "device reachable" probe, so
   keep the route and change only its answer.

---

## 1. Method and how to read this

- Read in order in chunks of about 400 lines. Running notes are in the scratch dir
  (`.../scratchpad/agents/11/notes.md`).
- Every symbol marked REMOVE or DEAD-AFTER was grepped across `firmware/JcorpNomadProject/*.ino`,
  `*.h`, `*.cpp` and `*.c` (with `src/` left out: it holds vendored libraries). The uses outside
  this half are listed in section 5.
- Removed-section headers (`NomadChat.h`, `NomadParty.h`, `NomadZimServe.h`, `NomadZimCore.h`) were
  checked for identifiers defined in this half. A script took the intersection of identifiers, and
  each hit was then checked by hand. None of these definitions loses its last kept user when those
  headers go. `nomadFillStalled`, `streamDmaFree`, `urlDecode`, `g_benchBadRead` and
  `g_benchNoFillGuard` stay used by kept code (lines 3779, 3383, NomadGuard.h:78, 3861, 3786 and
  NomadBench.h).
- Verdicts are as defined in the task. `EDIT` rows give the exact change in section 3. Where the
  only thing to change is a comment, the row says "comment".

---

## 2. The census table (1 to 4750, no gaps)

| Lines | Name | What it does | Verdict | Notes |
|---|---|---|---|---|
| 1-11 | file header | Board-variant comment | KEEP | |
| 12-63 | core includes | Arduino, WiFi, AsyncTCP (3.6 check), vendored ESPAsyncWebServer, NomadSD/DLNA/DNS/Guard/Limit/ReadAhead, mDNS, ArduinoJson, screen/LVGL/status/setup/main/clock/LED, SPIFFS, Preferences, esp_wifi, soc/rtc, tinyusb, usb_mode, boot_mode, idf_additions; `#define SD_MMC NomadSD`, `SD` | KEEP | All device or media. No removed-section header here (those are at about 6554 to 6564, the other half). |
| 64-68 | `BreakdownStats` | Storage breakdown counters | KEEP | Used 5093 to 5284, 7192 (storage breakdown) |
| 69-70 | fwd `handleRangeRequest` | Prototype | KEEP | |
| 71-82 | `NOMAD_AP_HT20`, `NOMAD_ROUTES_PSRAM`, `NOMAD_MEDIA_SNDBUF` | Build knobs | KEEP | |
| 83-99 | bench prototypes and fault globals | `#if NOMAD_BENCH` | KEEP | |
| 100-105 | prototypes | `urlDecode`, `enqueueIndexUpdateForPath`, `nomadPartNote` (upload parts), RGB, `sanitizeToken` | KEEP | `nomadPartNote` is upload `.nomad-part` files, not Party |
| 106-108 | `NOMAD_NET_CARD_WAIT_MS` | 1.5 s card wait for handlers | KEEP | |
| 109-117 | `NomadCounts g_counts` | Error counters for /api/health | KEEP | |
| 118-141 | `nomadBusyReply`, `nomadSendBusy` | 503 with Retry-After or a self-reloading page | KEEP | |
| 142-149 | `NOMAD_FILL_GIVE_UP_MS`, `g_repliesGivenUp` | Fill gives up after 12 s | EDIT | comment 142 "A film or archive reply" (E-C1) |
| 150-174 | DMA reserve and budget globals | `g_fillDmaReserve`, `NOMAD_GATED_FLOOR`, `g_fillBudget`, `NOMAD_SEG` | KEEP | |
| 175-177 | `g_benchBadRead` | Bench fault | EDIT | comment 176 "film and archive reads" (E-C2). Also referenced by NomadZimServe.h:514 (goes with Archive) |
| 178-187 | `nomadFillStalled` | Closes a fill that got nothing for 12 s | KEEP | Also used by NomadZimServe.h:512,519 (removed header, no effect) |
| 188-192 | `NOMAD_WALK_BUDGET_MS` | 1.5 s budget for a walk inside a request | KEEP | |
| 193-194 | `struct NomadWalkBudget;` and the `isComicFolder` prototype (with default arg) | Forward declarations for the comic check | REMOVE:books | Delete both lines. The struct is defined at 195 before its kept use at 5399. The default argument lives only here: delete it together with 1395. |
| 195-199 | `NomadWalkBudget` | Time budget for a walk | KEEP | Kept user: 5399 (admin jqueryFileTree listing) |
| 200-222 | `nomadPathFits` | Path depth and length limits for mkdir, upload, save, rename | KEEP | |
| 223-224 | prototypes | `saveSettings`, `queueConfigWrite` | KEEP | |
| 225-233 | `NOMAD_CLOCK_PATH`, `nomadClockSave` | `/config/clock.json` | KEEP | |
| 234-239 | prototypes, `BOOT_BUTTON_PIN` | | KEEP | |
| 240-243 | `<vector> <algorithm> <atomic> <memory>` | | KEEP | |
| 244-272 | `NomadTextReply` | PSRAM-friendly text reply | EDIT | comment 246 "an 18 KB book feed" (E-C3). Kept users 3981, 8227 |
| 273-283 | `DeleteJob`, `DeleteJobP` | Delete-worker job | KEEP | Admin file browser |
| 284-289 | `GLOBAL_INDEX_BUF`, `HALF_INDEX_BUF`, `g_lineBuf[1024]` | Index line buffer | KEEP | |
| 290-305 | `LvglMsg`, `lvglQueue`, `lvglMutex`, `LvglLock` | LVGL serialisation | KEEP | |
| 306-349 | `g_taskReapQueue`, `nomadCreateTask`, `nomadTaskExit`, `nomadReapTasks` | PSRAM-stack tasks | KEEP | |
| 350-420 | status-card helpers (`lvglSendStatus*`, `statusNow`, `statusBeforeRestart`, `statusTopFolder`, `g_noticeUntil`, `g_noticeTitle[28]`, `statusNotice`, `statusPath`) | Screen status card | KEEP | `statusPath` (412) already has zero callers (dead today, optional cleanup) |
| 421-447 | `lvglDrainQueue` | | KEEP | |
| 448-458 | `g_bootPowerOn`, reset window, `g_lvglPumpTaskUp`, `g_enterFlashMode` | | KEEP | |
| 459-470 | `INDEX_MIN_HEAP`, `enoughHeapForIndex` | | KEEP | |
| 471-494 | `jsonEscapeToBuf` | | KEEP | Users 1907, 1908, 4001, 8234, 8236 |
| 495-503 | `handleConnector` proto, `currentTempC`, `mediaStreamingActive`, `g_fwPausingMedia`, `lastStreamIoMs`, `sdMutex`, `nextStreamId` | | KEEP | |
| 504-526 | `StreamHandle`, `streamingFiles`, `streamPathIndex`, `streamingFilesMutex`, `MAX_CONCURRENT_STREAMS=16` | Stream handle table | KEEP | |
| 527-549 | `continuingStream` | | KEEP | |
| 550-571 | DMA floors | | KEEP | |
| 572-640 | media slots, `nomadMemAllow`, `nomadInflight`, `nomadSendGate`, `nomadFillMemAllowance` | | KEEP | |
| 641-689 | `mediaSlotTake/Give`, `MediaSlotGuard` | | KEEP | |
| 690-742 | `streamUnpublish`, `closeStreamById`, `releaseStreamsFor`, `streamReplyDone` | | KEEP | |
| 743-750 | `cachedTotalBytes`, `cachedUsedBytes`, `g_sdStatTrusted`, `SD_USAGE_FILE`, `lastScanTime`, `sdbarDirty`, `activeStreams` | | KEEP | |
| 751-766 | `IndexBuildArgs`, `indexQueue`, task handles, indexing progress globals, `indexingPathMutex` | | KEEP | |
| 767-790 | multiplayer room store: `MP_*` defines, `MpRoom`, `mpRooms[8]`, `gameMutex` | Two-seat game rooms for `/api/mp/*` | REMOVE:games | 4,544 B static internal RAM. Creation at 6923 to 6929 (other half). |
| 791-798 | prototypes for task management | | KEEP | |
| 799-812 | `updateSDBAR`, `updateSDBAR_UI_ThreadOnly` | | KEEP | |
| 813-849 | `<string>`, index request coalescing ring | | KEEP | |
| 850-859 | `parentDirFromPath` | | KEEP | |
| 860-872 | `isFilesystemNoisePath` | | KEEP | |
| 873-878 | `shouldSkipIndexingPath` | Noise paths plus `/Archive` | EDIT | 876: keep the line, change the comment (E-I6). See UNSURE U1 |
| 879-885 | `MAX_CLIENTS 8`, `encodeIndexName` proto | | KEEP | |
| 886-927 | AP password and SSID defaults, `NomadLocal.h`, old SSIDs | | KEEP | |
| 928-984 | `NomadSetup.h`, hotspot password generation (NVS `boot/appw`) | | KEEP | |
| 985-1012 | `AdminSettings` | Settings struct | KEEP | No field names a removed section |
| 1013-1023 | `settings`, cast prototypes, `lcdRotatePending`, `g_mainPageDirty`, `SETTINGS_PATH` | | KEEP | |
| 1024-1034 | auth prototypes | | KEEP | |
| 1035-1094 | web console log (`webLogs` in PSRAM, `webLog`, `webLogf`) | | KEEP | |
| 1095-1101 | SD pins, `INDEX_DIR` | | KEEP | |
| 1102-1122 | `normalizePath` | | KEEP | Comment 1108 uses "//Books" as an example. It is still a true example (any folder). Optional reword to "//Movies". |
| 1123-1167 | `NestedIndexStream` | `/api/index-nested` streaming | KEEP | |
| 1168-1189 | `indexEtag` | | KEEP | |
| 1190-1237 | `encodeIndexName` | | KEEP | Comment 1227 uses "/Files/a b" as an example. Still true; optional reword to "/Movies/a b". Also used by NomadDLNA.cpp:429 |
| 1238-1290 | `nomadIndexSweepTask` | Removes stale nested indexes 90 s after start | KEEP | Only `*.nested.ndjson`. Stale bucket indexes (`Books.index.ndjson` ...) are **not** swept (section 7, F6) |
| 1291-1302 | `sanitizeToken` | | KEEP | |
| 1303-1316 | `jsonEscape` | | KEEP | Users 1323, 8365, 8412, 8448 |
| 1317-1330 | `buildIndexHeader` | | KEEP | |
| 1331-1350 | `readIndexHeaderSig` | | KEEP | |
| 1351-1377 | `isMediaFile` | Extension list incl. books and documents | DEAD-AFTER | **Already zero callers today** (only the definition and the comment at 1379). Delete it (E-I1). |
| 1378-1394 | `isTimedMediaExtension` | Audio and video that streams | EDIT | comment 1379 to 1381 mentions `isMediaFile` and "books" (E-I1b). The list itself is KEEP |
| 1395-1441 | `isComicFolder` | /Books comic detection | REMOVE:books | Callers 1653, 1848, 1921 (indexer, edited) and 3162 (OPDS, removed) |
| 1442-1448 | `isBookFormat` | | REMOVE:books | Already zero callers |
| 1449-1458 | `ensureIndexDir` | | KEEP | |
| 1459-1469 | `fnv1a64_update` | | KEEP | |
| 1470-1490 | `renameOrCopy` | | KEEP | |
| 1491-1497 | `indexBuildMutex`, `g_indexForceRewrite` | | KEEP | |
| 1498-1508 | `indexEndsCleanly` | | KEEP | |
| 1509-1548 | `indexReadsBack` | Verify a new index before swap | KEEP | 4 KB internal DMA, transient |
| 1549-1563 | `writeNDIndexForDir` | Takes the build lock and the SD watch | KEEP | |
| 1564-2058 | `writeNDIndexForDirLocked` | **The indexer**: prepass for the signature, writepass to NDJSON, readback, atomic swap | EDIT | Books branches 1613 to 1615, 1620 to 1625, 1653 to 1656, 1848, 1921 to 1924; comment 1794 (E-I2 to E-I5) |
| 2059-2070 | `writeBucketIndex` | | DEAD-AFTER | **Already zero callers today**. Optional delete |
| 2071-2088 | `buildBucketIndex` | Builds `<Bucket>.index.ndjson` | KEEP | |
| 2089-2108 | `urlencode` | | KEEP | Kept users 3299 (`nomadAttachment`), NomadDLNA.cpp:17,366,371 |
| 2109-2164 | `g_settingsBootNote`, `configFileIsJson`, `nomadRestoreConfigFile` | Config .tmp/.bak/.bad recovery | KEEP | |
| 2165-2166 | `#include "NomadSecrets.h"` | | KEEP | |
| 2167-2262 | `loadSettings` | Reads `/config/settings.json` | KEEP | Key list in section 4.5 |
| 2263-2281 | card-full flag, `NOMAD_CARD_RESERVE`, `NOMAD_RESERVE_PATH` | | EDIT | comment 2267 and 2269 "guest saves" (E-C4). Visitor `/save` existed only for Cookbook and the whiteboard |
| 2282-2298 | `ConfigWriteJob`, `cfgWriteQueue`, `g_cfgWriting`, `CFG_PENDING`, `cfgPending`, `cfgPendingMutex` | | EDIT | comment 2295 "a whiteboard layer" (E-C5) |
| 2299-2356 | `writeFileAtomicBlocking` | | KEEP | |
| 2357-2370 | `nomadKeepReserve` | | KEEP | |
| 2371-2397 | power actions, `nomadQuietCard` | | KEEP | |
| 2398-2425 | `g_cfgWritesDone`, `configWriterTask` | | EDIT | comment 2411 to 2414 "(the cookbook editor)" (E-C6) |
| 2426-2453 | `queueConfigWrite` | | KEEP | |
| 2454-2465 | `UI_CONFIG_PATH`, `UI_CONFIG_DEFAULT`, `g_uiConfigJson`, `uiCfgMutex` | | EDIT | Watch Together module only: comment 2455 and `watchOff` in the default (E-P2). `marksOff` stays (movies.html and shows.html load nomad-marks.js) |
| 2466-2479 | `kMenuPages[13]`, flags and masks, `kMenuPageNames[13]` | The page registry | EDIT | **E-P1. Dangerous: see E-U1 for NomadUsage.h** |
| 2480-2495 | `pageBit`, `pageBitForPath` | | EDIT | comment 2484 to 2485 "the Files page" (E-C7) |
| 2496-2503 | `visitorPageOn` | Visitor write switch for NomadGuard | EDIT | games/whiteboard branch and comment (E-P3) |
| 2504-2518 | `downloadsOffFor`, `refreshUiFlags` | | KEEP | |
| 2519-2538 | `pageIndexForFile` | Page file to page index (hidden switch and usage) | EDIT | E-P4 |
| 2539-2559 | `sendPageOff` | "X is turned off" page | KEEP | Indexes `kMenuPageNames`; it stays consistent with E-P1 |
| 2560-2591 | `uiConfigBuild` | Known-keys UI config | EDIT | Watch Together module only: `watchOff` (E-P2) |
| 2592-2618 | `loadUiConfigFromSD` | | KEEP | |
| 2619-2679 | `saveSettings` | | KEEP | |
| 2680-2684 | `NomadAuth.h`, `NomadActivity.h`, `g_prevRunHung`, `NomadUsage.h` | | KEEP | NomadUsage.h depends on `kMenuPages` (E-U1) |
| 2685-2735 | `deleteRecursive` | | KEEP | |
| 2736-2764 | `sdErrorFlag`, `sdErrorCooldownUntil`, `g_sdModeDesc`, `mountSDCard` | | KEEP | |
| 2765-2782 | `sdCardTrouble`, `sdBootHalt` | | KEEP | |
| 2783-2842 | `g_cardLost`, `nomadCardTick` | | KEEP | |
| 2843-2853 | `rfc3339Now` | Fake clock for OPDS | REMOVE:books | Only callers 3133, 3190, 3231 (OPDS) |
| 2854-2872 | `server(80)`, `activeUploads`, `connectedClients`, LED globals, `RGB_SetColor`, `ui_wifi`/`ui_SDcard` externs | | KEEP | |
| 2873-2885 | scan and index flags | | KEEP | |
| 2886-2896 | STA, safe and low-power globals, `dlnaWanted` | | KEEP | |
| 2897-2902 | `nomadLocalIP` | | EDIT | comment 2898 "(OPDS, m3u, DLNA)" (E-C8). Kept user NomadDLNA.cpp:21 |
| 2903-2913 | `maskToCidr`, `sdScan*` flags | | KEEP | |
| 2914-2989 | first-run screen helpers, `mainApplyQr` | | KEEP | |
| 2990-3041 | `updateUI`, `updateToggleStatus`, `updateSDStatus` | | KEEP | |
| 3042-3046 | `opdsWrite` | | REMOVE:books | |
| 3047-3059 | `xmlEscape` | | EDIT | comment 3047 "(OPDS thing ...)" (E-C9). The function is **KEEP**: NomadDLNA.cpp:20,340,341,356,357,650 |
| 3060-3069 | `slugify` | | REMOVE:books | Only callers 3165, 3214 |
| 3070-3078 | `updateClientCount` | | KEEP | |
| 3079-3083 | `absURL` | | REMOVE:books | Only OPDS callers (3099 to 3236) |
| 3084-3115 | `handleOPDSRoot` | GET /opds/root.xml | REMOVE:books | Registered 7097 |
| 3116-3250 | `handleOPDSBooks` (holds the `processDir` lambda) | GET /opds/books.xml, a walk of /Books | REMOVE:books | Registered 7098. **Not part of the library indexer** (the brief's "processDir" is here). Links to `/comicreader.html`, which does not exist (bug, section 7 F9) |
| 3251-3269 | `urlDecode` | | KEEP | NomadGuard.h:78,266 |
| 3270-3279 | `<map> <set> <utility>`, `NOMAD_BLOCK_MEDIA_WHILE_INDEXING` | | KEEP | |
| 3280-3288 | `nomadEtag` | | KEEP | |
| 3289-3300 | `nomadAttachment` | | KEEP | |
| 3301-3324 | `nomadMediaMime` | Content-Type for /media | EDIT | Delete .epub, .cbz, .cbr. **Keep .pdf** (admin file browser "Open", nomad-files.js:58,241) (E-M1) |
| 3325-3946 | `handleRangeRequest` | /media and the catch-all file streamer: admission, Range, stream handles, fill, DLNA headers | EDIT | Delete the `/archive/` branches at 3619 to 3622 and 3680 to 3693 (E-M2, E-M3) |
| 3947-4023 | `handleListFiles` | GET /listfiles | EDIT | comment 3954 to 3955 "chat and the live whiteboard poll this" (E-C10) |
| 4024-4042 | `escapeJsonString` | | EDIT | comment 4025 "// Archive manifest" (E-C11). The function is KEEP: NomadHealth.h:416, NomadUpdate.h:220,347,349,414,424,606,624 |
| 4043-4057 | `archiveTypeForExt` | zim, mbtiles, ROM extensions | REMOVE:archive | Also uses: maps (`mbtiles`), games (ROMs). Callers 4094, 4283 (both removed) |
| 4058-4159 | `handleArchiveList` | GET /api/archive-list | REMOVE:archive | Registered 7270 |
| 4160-4214 | `handleGamesList` | GET /api/games-list | REMOVE:games | Registered 7271 |
| 4215-4262 | `mapsListJson` | /Maps region scan | REMOVE:maps | Caller 4349 only |
| 4263-4269 | `MENU_ANY`, `MENU_ZIM`, `MENU_MAP` | | REMOVE:archive, maps, cookbook, workshop | |
| 4270-4288 | `menuDirHas` | | REMOVE:archive, maps, cookbook, workshop | Callers 4310 to 4315 only |
| 4289-4299 | `menuTranslatePacks` | | REMOVE:translate | |
| 4300-4303 | `g_menuJson`, `g_menuAt`, `g_menuLock` | Menu answer cache | DEAD-AFTER | Once E-H1 makes the answer constant. `g_menuLock` is created at 7803 (other half) |
| 4304-4322 | `menuFeaturesRefresh` | Builds `{"archive","games","maps","translate","cookbook","workshop"}` | REMOVE:archive, games, maps, translate, cookbook, workshop | Every key is a removed section |
| 4323-4330 | `nomadMenuTick` | 30 s refresh from loop() | DEAD-AFTER | Caller 9185 `LOOP_AT(16)` (other half). See F3 on `kLoopSteps` |
| 4331-4345 | `handleMenuFeatures` | GET /api/menu | EDIT | Keep the route and answer a constant (E-H1) |
| 4346-4352 | `handleMapsList` | GET /api/maps-list | REMOVE:maps | Registered 7272 |
| 4353-4395 | `mpGenerateCode`, `mpGenerateToken`, `mpReapIdleRooms`, `mpFindRoomByCode`, `mpFindSeatByToken` | | REMOVE:games | |
| 4396-4465 | `handleMpCreate` | POST /api/mp/create | REMOVE:games | Registered 7277 |
| 4466-4507 | `handleMpJoin` | POST /api/mp/join | REMOVE:games | Registered 7278 |
| 4508-4586 | `handleMpMove` | POST /api/mp/move | REMOVE:games | Registered 7279. `StaticJsonDocument<896>` on the async_tcp stack |
| 4587-4622 | `handleMpState` | GET /api/mp/state | REMOVE:games | Registered 7280 |
| 4623-4750 | `handleRename` (first part; it continues to about 4840) | POST /rename | KEEP | Admin file browser. Nothing section-specific in 4623 to 4750 |

**Row counts (146 rows; counted by script from the verdict column, and the line ranges were checked
to run 1 to 4750 with no gap or overlap):** KEEP 96, EDIT 22, REMOVE 24, DEAD-AFTER 4, UNSURE 0
(the one open question, line 876, is tracked as U1 under its EDIT row).
REMOVE by section: books 9, games 7, archive 2, maps 2, translate 1, multi-section menu helpers 3
(`MENU_*` and `menuDirHas`: archive, maps, cookbook, workshop; `menuFeaturesRefresh`: archive, games,
maps, translate, cookbook, workshop). DEAD-AFTER: `isMediaFile` and `writeBucketIndex` (both have
zero callers already today), the menu cache globals, and `nomadMenuTick`.

---

## 3. Every edit, exact text

Before you start: nothing in this half is compiled by a host test suite. No file under `tools/`
includes or parses `JcorpNomadProject.ino`. The only one that greps it is `tools/webtest/run.sh:29`,
which forbids empty `[](AsyncWebServerRequest *x) {}` handlers. E-H1 keeps a non-empty handler.

### 3.1 The indexer (lines 1351 to 2088)

**Which sections reach each indexer function** (from the callers):

| Function | Reached by | After the cut |
|---|---|---|
| `writeNDIndexForDir` / `...Locked` (1552, 1565) | `buildBucketIndex` (all buckets incl. "/"), `enqueueIndexUpdateForPath` to the index worker (6129 to 6131), admin reindex (8510 to 8527), `/api/index` and `/api/index-nested` builds (8321, 8403) | Movies, Shows, Music, Gallery, root "/", admin file browser nested indexes, DLNA (reads the indexes) |
| `isComicFolder` (1395) | indexer, only for paths under `/Books/` (1653, 1848, 1921); OPDS (3162) | nobody: REMOVE |
| `shouldSkipIndexingPath` (874) | indexer 1648, 1846; `enqueueIndexUpdateForPath` 6108; top-level scan 6188; index handlers 8329, 8430 | all, KEEP |
| `readIndexHeaderSig`, `indexEndsCleanly`, `indexReadsBack`, `buildIndexHeader`, `fnv1a64_update`, `renameOrCopy`, `jsonEscapeToBuf` | the indexer only | KEEP |
| `buildBucketIndex` (2073) | 8512 to 8527 and the bucket loop in the index worker (5851) | KEEP |
| `writeBucketIndex` (2062) | nobody, today | DEAD-AFTER (optional delete) |
| `isMediaFile` (1352), `isBookFormat` (1443) | nobody, today | delete |

**The bucket lists are not in this half.** They are at 5835 to 5839 (`triggerIndexingIfNeeded`),
5851 (`indexWorkerTask` `buckets[]`), 6180 (`immediateEnqueueTopLevelTask` `buckets[]`) and 8520 to
8523 (explicit `/Books` reindex). They are the other half's and are listed in section 6 so they are
not missed.

**E-I1. Delete `isMediaFile` (1351 to 1377)** together with its header comment. It has zero callers
today. Proof: `grep -rnw isMediaFile firmware/JcorpNomadProject` gives only 1352 (definition) and
1379 (comment).

**E-I1b. Comment above `isTimedMediaExtension` (1379 to 1381).**
Before:
```
// Audio or video a player pulls with Range requests over minutes. isMediaFile() also
// covers images and books, and the grids fetch every cover through /media, so using it
// would mark the box as streaming on every scroll. Keep the two lists next to each other.
```
After:
```
// Audio or video a player pulls with Range requests over minutes. Covers and pictures also
// come through /media (the grids fetch every cover there), and counting them would mark the
// box as streaming on every scroll.
```

**E-I1c. Delete `isComicFolder` (1395 to 1441), `isBookFormat` (1442 to 1448), and lines 193 to 194**
(`struct NomadWalkBudget;` and `static bool isComicFolder(const String &dirPath, NomadWalkBudget *walk = nullptr);`).
The struct definition at 195 stays: it is used at 5399.

**E-I2. Recursion depth (1607 to 1626).**
Before:
```
  bool isMusicSubfolder = normPath.startsWith("/Music/");
  bool isBooks = (normPath == "/Books");
  bool isBooksSubfolder = normPath.startsWith("/Books/") && normPath.indexOf('/', 7) < 0;
  bool isBooksComicFolder = normPath.startsWith("/Books/") && normPath.indexOf('/', 7) > 0;
  int maxDepth = 10;

  if (isRoot) {
    maxDepth = 0;
  } else if (isBooks) {
    maxDepth = 0;
  } else if (isBooksSubfolder) {
    maxDepth = 0;
  } else if (isBooksComicFolder) {
    maxDepth = 0;
  }
```
After:
```
  bool isMusicSubfolder = normPath.startsWith("/Music/");
  int maxDepth = 10;

  if (isRoot) {
    maxDepth = 0;
  }
```
**Do not delete the `isRoot` branch.** It keeps the root index (`root.index.ndjson`) to the top
level. Without it the root build walks the whole card, up to 20,000 entries and 20 minutes, holding
`indexBuildMutex`. Optional: 1609 to 1612 (`isShows`, `isShowSubfolder`, `isShowSeasonFolder`,
`isMusicSubfolder`) are already unused today (one grep hit each, the declaration). Delete them too if
you are cleaning up. They have no effect.

Behaviour change: none for Movies, Shows, Music, Gallery or "/" (none of them equals or starts with
`/Books`). On a field card that still has a personal `/Books` folder, an admin opening it in the
kept file browser now builds a recursive (depth 10) nested index instead of a flat one. That is
exactly how `/Files/x` and every other non-bucket folder behaves today. It is bounded by the same
20,000-item and 20-minute caps.

**E-I3. Prepass comic skip (1652 to 1656).** Delete:
```

    if (path.startsWith("/Books/") && isComicFolder(path)) {
    Serial.printf("[Index] Detected comic folder, skipping contents: %s\n", path.c_str());
    return;
    }
```

**E-I4. Writepass comic skip (1847 to 1848).** Delete:
```

    if (path.startsWith("/Books/") && isComicFolder(path)) return;
```

**E-I5. Comic flag on folder lines (1920 to 1926).**
Before:
```
    } else {
    bool isComic = full.startsWith("/Books/") && isComicFolder(full);
    int pos = snprintf(g_lineBuf, GLOBAL_INDEX_BUF,
    "{\"t\":\"d\",\"n\":\"%s\",\"p\":\"%s\"%s}\n",
    escName, escPath, isComic ? ",\"comic\":true" : "");
    if (!emitLine(pos)) { e.close(); break; }
    }
```
After:
```
    } else {
    int pos = snprintf(g_lineBuf, GLOBAL_INDEX_BUF,
    "{\"t\":\"d\",\"n\":\"%s\",\"p\":\"%s\"}\n",
    escName, escPath);
    if (!emitLine(pos)) { e.close(); break; }
    }
```
The output is unchanged for every kept index: `"comic":true` was only ever written for paths
starting with `/Books/`. The signature is computed in the prepass from names and sizes, never from
the output lines, so no kept index is rebuilt because of this edit. The only reader of `comic` is
`books.html:913,972` (goes with Books). `gallery.html`, `nomad-files.js` and `NomadDLNA.cpp` do not
read it (grep for `comic` finds nothing).

E-I5b, optional comment, 1793 to 1794: "a phone backup in /Files" becomes "a phone backup copied to the card".

**E-I6. The `/Archive` skip (876).** Recommended: keep the line and change its comment only.
Before: `  if (path.startsWith("/Archive")) return true;             // large ZIM archives, not media`
After:  `  if (path.startsWith("/Archive")) return true;             // left by older versions: ZIM files of many GB, not media`
Why keep it: cards in the field keep their `/Archive` folder with multi-GB `.zim` files. Today the
indexer (1648, 1846), the enqueue gate (6108), the top-level scan (6188) and the index handlers
(8329, 8430) all leave it alone. That behaviour is safe and costs one `startsWith`. If the owner
prefers no mention of Archive in the firmware, deleting the line is also safe: `/Archive` would then
be treated like any non-bucket folder (it is not in any bucket list, so it is never indexed except
when an admin browses into it). This is U1.

### 3.2 The media streamer (3301 to 3946)

**E-M1. `nomadMediaMime` (3303 to 3324).** Delete these three lines:
```
  if (pLower.endsWith(".epub")) return "application/epub+zip";
```
```
  if (pLower.endsWith(".cbz")) return "application/vnd.comicbook+zip";
  if (pLower.endsWith(".cbr")) return "application/vnd.comicbook-rar";
```
**Keep** `if (pLower.endsWith(".pdf")) return "application/pdf";`. The kept admin file browser
offers "Open" on `.pdf` (`SD_Card_Template/assets/nomad-files.js:58` MEDIA regex, `:241`
`window.open('/media?file=...')`), and the browser shows a PDF inline only with this type. Effect of
the deletions: those files download as `application/octet-stream`. Nothing kept plays or shows them.

**E-M2. Archive streaming flag (3619 to 3622).** Delete:
```
  if (pLower.indexOf("/archive/") >= 0) {
    mediaStreamingActive = true;
    lastStreamIoMs = millis();
  }
```

**E-M3. Archive single-handle rule (3680 to 3693).** Delete the whole block, from
`    bool isArchive = (filePath.indexOf("/Archive/") >= 0) || (filePath.indexOf("/archive/") >= 0);`
to its closing `    }`, the line before the blank line that precedes
`    if ((int)streamingFiles.size() >= MAX_CONCURRENT_STREAMS) {`.

Behaviour change for kept sections: an **improvement** (see F7). Today any film, song or picture
whose path merely contains `/archive/` or `/Archive/` (for example `/Movies/Archive/Old.mp4`, or two
people playing different songs in `/Music/archive/`) marks streaming active and **closes every
other open handle in such folders** on each new request. The filler reopens a closed handle
(3794 to 3822), so playback survives, but it costs re-seeks. After E-M2 and E-M3 these paths are
treated like every other media path. Be careful with this function: it is `/media`, "THE MOST
IMPORTANT ONE" (7738). Delete only the lines quoted and rebuild.

### 3.3 The page registry and UI config (2454 to 2618)

**E-P1. `kMenuPages` and `kMenuPageNames` (2470 to 2471, 2478 to 2479).**
Before:
```
static const char *const kMenuPages[] = { "movies", "shows", "music", "books", "gallery", "files", "games",
                                          "maps", "archive", "translate", "cookbook", "workshop", "chat" };
...
static const char *const kMenuPageNames[] = { "Movies", "Shows", "Music", "Books", "Gallery", "Files", "Games",
                                              "Maps", "Archive", "Translate", "Cookbook", "Workshop", "Chat" };
```
After:
```
static const char *const kMenuPages[] = { "movies", "shows", "music", "gallery" };
...
static const char *const kMenuPageNames[] = { "Movies", "Shows", "Music", "Gallery" };
```
The two arrays must stay the same length and order (`sendPageOff` indexes the second with the
first's index). Consider adding
`static_assert(sizeof(kMenuPages) == sizeof(kMenuPageNames), "page tables differ");`.

What it does at run time:
- The masks `g_hiddenMask`, `g_ulOffMask` and `g_dlOffMask` are **never saved**. They are rebuilt
  from page *names* by `refreshUiFlags` at boot (2616) and after each admin POST (7845). Shifting bit
  positions is therefore safe.
- `dlOff` and `ulOff` names for removed pages in an old `/.system-ui.json` are dropped on load
  (`uiConfigBuild` 2584 keeps only names where `pageBit(k)` is non-zero). `hiddenPages` keeps any
  string under 24 characters (2572), so stale names like `"games"` survive in the served JSON.
  That is harmless: no kept page acts on them.
- `visitorPageOn("files")`, `("cookbook")` and `("games")` now return false (2500,
  `if (!bit) return false;`). The visitor write rules in `NomadGuard.h:303 to 307` therefore **fail
  closed** for `/Files/`, `/Cookbook/` and `/.whiteboard` even before guides 04, 06 and 08 edit
  NomadGuard.h. **`"gallery"` must stay in `kMenuPages`**, or Gallery visitor uploads stop
  (NW_GUESTS_OFF).
- **Do E-U1 in the same commit.** `NomadUsage.h:25` sizes the usage table from this array.

**E-U1. `NomadUsage.h` usage migration (kept "Usage" feature; no other guide owns it).**
`USAGE_PAGES = sizeof(kMenuPages)/sizeof(kMenuPages[0])` (NomadUsage.h:25).
`/config/usage.json` saves `"pages"` as a **positional array** (NomadUsage.h:105, `pg.add(...)`) and
reloads it by position (NomadUsage.h:149). After E-P1, an old file's `pages[3]` (Books) would be read
as Gallery, and Gallery's real count (`pages[4]`) would be lost. Change `nomadUsageLoad`
(NomadUsage.h:148 to 149).
Before:
```
      JsonArray pg = d["pages"];
      for (int i = 0; i < USAGE_PAGES && i < (int)pg.size(); i++) g_useBefore.pages[i] = pg[i] | 0;
```
After:
```
      JsonArray pg = d["pages"];
      // v1 files (1.0.x) list 13 pages in the old order, gallery 5th: movies, shows, music,
      // books, gallery, files, games, maps, archive, translate, cookbook, workshop, chat
      static const int kFromV1[] = { 0, 1, 2, 4 };   // movies, shows, music, gallery
      static_assert(sizeof(kFromV1) / sizeof(kFromV1[0]) == USAGE_PAGES, "kFromV1 must match kMenuPages");
      const bool v1 = (d["v"] | 1) < 2;
      for (int i = 0; i < USAGE_PAGES; i++) {
        const int from = v1 ? kFromV1[i] : i;
        if (from < (int)pg.size()) g_useBefore.pages[i] = pg[from] | 0;
      }
```
and in `usageJson` (NomadUsage.h:92) change `d["v"] = 1;` to `d["v"] = 2;`. The `"v"` key is shared
by the file form and the live form. `admin.js:2718` reads `d.pages` as an object and ignores `v`
(grep). A more durable alternative is to store `pages` in the file as an object keyed by page name
and accept both shapes on load. Either works. The positional form is what breaks.

**E-P2. Watch Together (optional module; do only if Watch Together is removed).**
- 2455: `// UI config (menu pages, downloads, uploads, motd, Watch Together and video bookmarks).` becomes `// UI config (menu pages, downloads, uploads, motd and video bookmarks).`
- 2462: delete `\"watchOff\":false,` from `UI_CONFIG_DEFAULT`, so it reads
  `"{\"v\":2,\"hiddenPages\":[],\"downloadsDisabled\":false,\"uploadsDisabled\":true,"`
  `"\"marksOff\":false,\"dlOff\":[],\"ulOff\":[],\"motd\":\"\"}"`.
- 2578 to 2579: `  // Movies and Shows: hide Watch Together and the player's bookmarks` plus `  out["watchOff"] = in["watchOff"] | false;`
  become `  // Movies and Shows: hide the player's bookmarks` (delete the watchOff line).
  A saved file's `watchOff` is dropped at the next admin save. `uiConfigBuild` writes only known keys.
- If Watch Together is kept, leave all three. `marksOff` stays either way: `movies.html` and
  `shows.html` load `nomad-marks.js` (grep).

**E-P3. `visitorPageOn` (2496 to 2503).**
Before:
```
// The admin's switch for a visitor page (NomadGuard.h nomadVisitorPage): the upload switches
// for gallery, files and cookbook, and the Games page being shown for the live whiteboard.
bool visitorPageOn(const char *page) {
  const uint32_t bit = pageBit(page);
  if (!bit) return false;
  if (!strcmp(page, "games")) return !(g_hiddenMask & bit);
  return !g_guestWritesOff && !(g_ulOffMask & bit);
}
```
After:
```
// The admin's switch for a visitor page (NomadGuard.h nomadVisitorPage): Gallery's upload switch.
bool visitorPageOn(const char *page) {
  const uint32_t bit = pageBit(page);
  if (!bit) return false;
  return !g_guestWritesOff && !(g_ulOffMask & bit);
}
```
After E-P1 the games line can never run anyway (`pageBit("games")` is 0).

**E-P4. `pageIndexForFile` (2520 to 2538).**
Before (2520 to 2533): the comment mentions "the built-in games. Readers (epub, pdf, comics) and
Watch together", and the table lists 17 files plus a `/games/*.html` rule.
After:
```
// The page a page file belongs to, for the hidden-pages switch and the usage counts: its own
// file and the music page's tabs.
static int pageIndexForFile(const String &path) {
  String f = path;
  f.toLowerCase();
  static const char *const files[][2] = {
    { "/movies.html", "movies" }, { "/shows.html", "shows" }, { "/music.html", "music" }, { "/songs.html", "music" },
    { "/playlist.html", "music" }, { "/queue.html", "music" }, { "/gallery.html", "gallery" } };
  const char *key = nullptr;
  for (auto &m : files) if (!key && f == m[0]) key = m[1];
  if (!key) return -1;
  for (size_t i = 0; i < sizeof(kMenuPages) / sizeof(kMenuPages[0]); ++i) if (!strcmp(key, kMenuPages[i])) return i;
  return -1;
}
```
Behaviour: removed pages (`/books.html`, `/games/*.html`, ...) that are still on a field card are no
longer counted and no longer answer "turned off" when hidden. If they are still on the card they are
served as ordinary files (see F8 and section 7).

### 3.4 `/api/menu` (4264 to 4352)

**E-H1.** Delete 4264 to 4330 (`MENU_*`, `menuDirHas`, `menuTranslatePacks`, the cache globals,
`menuFeaturesRefresh`, `nomadMenuTick`) and 4347 to 4352 (`handleMapsList`, REMOVE:maps). Then replace
`handleMenuFeatures` (4332 to 4345) with:
```
// GET /api/menu: which optional home-screen tiles have content. Travel has none now (Movies,
// Shows, Music and Gallery always show). Every key a 1.0.x menu.html asks about is answered
// false, so a phone still holding that page hides those tiles. An answer of {} would leave
// tiles it had cached as shown. The page also counts any answer as "device reachable".
void handleMenuFeatures(AsyncWebServerRequest *request) {
  AsyncWebServerResponse *r = request->beginResponse(200, "application/json",
      "{\"archive\":false,\"games\":false,\"maps\":false,\"translate\":false,\"cookbook\":false,\"workshop\":false}");
  r->addHeader("Cache-Control", "no-store");
  request->send(r);
}
```
Evidence: `SD_Card_Template/menu.html:1465 to 1530`. `probeMenu()` sets `__reached = true` on any
answer (the "Connected to Travel" status). A 404 makes it fall back to six probes of the removed
`/api/archive-list`, `/api/games-list`, `/api/maps-list` and so on. A non-boolean key leaves the
tile's cached state from `localStorage` (`TILE_CACHE_KEY`) in place. Explicit `false` hides them.
The other half must, in the same commit: delete `g_menuLock = xSemaphoreCreateMutex();` (7803), delete
`LOOP_AT(16); nomadMenuTick();` (9185), and keep `server.on("/api/menu", HTTP_GET, handleMenuFeatures);`
(7804). See F3 for `kLoopSteps`. When the home-screen guide rewrites `menu.html` without the tile
probes, this answer can shrink to `{}`. The route should stay as long as the page uses it for
"reachable".

### 3.5 Comment-only edits

| Id | Line(s) | Before (quote) | After |
|---|---|---|---|
| E-C1 | 142 | `A film or archive reply promises a length,` | `A film reply promises a length,` |
| E-C2 | 176 | `film and archive reads come back empty` | `film reads come back empty` |
| E-C3 | 246 | `an 18 KB book feed takes 8.7 s` | `an 18 KB reply takes 8.7 s` |
| E-C4 | 2267, 2269 | `uploads and guest saves are turned away` / `kept back from uploads and guest saves` | `uploads are turned away` / `kept back from uploads` |
| E-C5 | 2295 | `(the brightness slider, a whiteboard layer)` | `(the brightness slider)` |
| E-C6 | 2411 to 2412 | `/save writes land here, so a file saved into a content folder (the cookbook` / `editor) needs ...` | `/save writes land here, so a file saved into a content folder (the admin file` / `browser's editor) needs ...` |
| E-C7 | 2484 to 2485 | `so "//Files/x" and "/FILES./x" are the Files page too` | `so "//Gallery/x" and "/GALLERY./x" are the Gallery page too` |
| E-C8 | 2898 | `every generated URL (OPDS, m3u, DLNA) uses this` | `every generated URL (m3u, DLNA) uses this` |
| E-C9 | 3047 | `//(OPDS thing, MUST FIX THIS ITS SO BROKEN (...))` | `// XML text escape for NomadDLNA.cpp (DIDL-Lite titles and paths)` |
| E-C10 | 3954 to 3955 | `chat and the live whiteboard poll this every couple of seconds, so it has` / `to fail fast ...` | `the file browser and pages call this on the network task, so it has` / `to fail fast ...` |
| E-C11 | 4025 | `// Archive manifest` | `// JSON string escape (NomadHealth.h, NomadUpdate.h use it too)` |
| E-I6 | 876 | see 3.1 | |

### 3.6 Whole-block deletions (no replacement)

193-194, 767-790, 1351-1377, 1395-1448, 2843-2853, 3042-3046, 3060-3069, 3079-3083, 3084-3250,
4043-4057 (and its header if E-C11 is done), 4058-4214, 4215-4262, 4264-4330, 4347-4352, 4353-4622.
Optional: 2059-2070 (`writeBucketIndex`), 412-420 (`statusPath`), 1609-1612 (unused bools).

---

## 4. The lists

### 4.1 `#include`s in 1 to 4750

| Line | Include | Verdict |
|---|---|---|
| 12 | `<Arduino.h>` | KEEP |
| 13 | `"NomadBrand.h"` | KEEP |
| 14 | `<WiFi.h>` | KEEP |
| 15 | `<esp_netif.h>` | KEEP |
| 16 | `<esp_heap_caps.h>` | KEEP |
| 17 | `<AsyncTCP.h>` | KEEP |
| 18 | `"src/AsyncWebServer/ESPAsyncWebServer.h"` | KEEP |
| 26 | `"NomadSD.h"` | KEEP |
| 27 | `"NomadDLNA.h"` | KEEP |
| 32 | `"NomadDNS.h"` | KEEP |
| 33 | `"NomadGuardWeb.h"` | KEEP (its visitor rules name files, cookbook and games: guides 04, 06, 08) |
| 34 | `"NomadLimit.h"` | KEEP |
| 35 | `"NomadReadAhead.h"` | KEEP |
| 36 | `<ESPmDNS.h>` | KEEP |
| 37 | `<ArduinoJson.h>` | KEEP |
| 38 | `<map>` | KEEP |
| 39 | `<time.h>` | KEEP |
| 40 | `"NomadScreen.h"` | KEEP |
| 41 | `"ui.h"` | KEEP |
| 42 | `"NomadStatus.h"` | KEEP (its icon kinds such as SI_FOLDER are used at 1890. Generated icons are guide-owned elsewhere) |
| 43 | `"NomadSetupScreen.h"` | KEEP |
| 44 | `"NomadMain.h"` | KEEP |
| 45 | `"NomadClock.h"` | KEEP |
| 46 | `"NomadLed.h"` | KEEP |
| 47 | `<SPIFFS.h>` | KEEP (not verified that SPIFFS is still used anywhere: possible pre-existing dead include, out of scope) |
| 48 | `<Preferences.h>` | KEEP |
| 49 | `"esp_wifi.h"` | KEEP |
| 50 | `"esp_netif.h"` | KEEP (duplicate of 15, harmless) |
| 51 | `"esp_heap_caps.h"` | KEEP (duplicate of 16) |
| 53-56 | `soc/soc.h`, `soc/rtc_cntl_reg.h`, `esp_system.h`, `esp_core_dump.h` | KEEP |
| 58 | `"esp32-hal-tinyusb.h"` | KEEP |
| 59 | `"usb_mode.h"` | KEEP |
| 60 | `"boot_mode.h"` | KEEP |
| 61 | `"freertos/idf_additions.h"` | KEEP |
| 240-243 | `<vector> <algorithm> <atomic> <memory>` | KEEP |
| 502 | `<map>` (duplicate) | KEEP |
| 813 | `<string>` | KEEP |
| 895-897 | `"NomadLocal.h"` (if present) | KEEP |
| 936 | `"NomadSetup.h"` | KEEP |
| 2166 | `"NomadSecrets.h"` | KEEP |
| 2681 | `"NomadAuth.h"` | KEEP |
| 2682 | `"NomadActivity.h"` | KEEP |
| 2684 | `"NomadUsage.h"` | KEEP, edit it (E-U1) |
| 3271-3273 | `<map> <set> <utility>` | KEEP |

No removed-section header is included in this half. `NomadChat.h`, `NomadParty.h`, `NomadZimServe.h`
and `NomadCast.h` are included in the other half.

### 4.2 Globals and buffers

| Line | Name | Type and size | Where allocated | Verdict |
|---|---|---|---|---|
| 87-98 | bench fault globals | `volatile uint32_t` | static (only with `NOMAD_BENCH`) | KEEP |
| 117 | `g_counts` | `NomadCounts`, 16 B | static | KEEP |
| 149 | `g_repliesGivenUp` | `uint32_t` | static | KEEP |
| 160-173 | `g_fillDmaReserve`, `g_fillMemWaits`, `g_fillMemTrims`, `g_fillBudget`, `g_fillShareWaits`, `g_fillNudges` | `uint32_t` | static | KEEP |
| 176 | `g_benchBadRead` | `uint32_t` | static (bench) | KEEP (comment edit) |
| 227 | `NOMAD_CLOCK_PATH` | `const char*` | flash | KEEP |
| 289 | `g_lineBuf` | `char[1024]` | static .bss (internal) | KEEP |
| 294 | `lvglQueue` | queue 4 x `LvglMsg` | PSRAM (`xQueueCreateWithCaps`, 6873) | KEEP |
| 300 | `lvglMutex` | recursive mutex | heap (6882) | KEEP |
| 317 | `g_taskReapQueue` | queue 8 x handle | heap (6883) | KEEP |
| 403-404 | `g_noticeUntil`, `g_noticeTitle[28]` | | static | KEEP |
| 451-458 | `g_bootPowerOn`, `g_lvglPumpTaskUp`, `g_enterFlashMode` | bool | static | KEEP |
| 497-503 | `currentTempC`, `mediaStreamingActive`, `g_fwPausingMedia`, `lastStreamIoMs`, `sdMutex`, `nextStreamId` | | static; `sdMutex` heap (6894) | KEEP |
| 521-523 | `streamingFiles`, `streamPathIndex`, `streamingFilesMutex` | `std::map`, at most 16 handles of about 300 B | heap | KEEP |
| 588-596 | `mediaSlotMux`, `mediaSlotStartMs[8]` (32 B), `inFlightMediaResponses`, `g_sendGateWaits` | | static | KEEP |
| 744-750 | `cachedTotalBytes`, `cachedUsedBytes`, `g_sdStatTrusted`, `SD_USAGE_FILE`, `lastScanTime`, `sdbarDirty`, `activeStreams` | | static | KEEP |
| 755-766 | `indexQueue` (16 pointers, 6863), task handles, `shutdownBackgroundTasks`, `indexingTasksActive`, `currentIndexingPath` (String), progress ints, `indexingPathMutex` | | static and heap | KEEP |
| 789 | `mpRooms[8]` | `MpRoom` x 8 = **4,544 B** (568 B each: 1+5+16+18+512 padded to 552, plus 4 x 4) | static .bss, **internal DRAM** | REMOVE:games |
| 790 | `gameMutex` | mutex | heap (6924) | REMOVE:games |
| 819-820 | `g_indexReq[16]` (128 B), `g_indexReqMux` | | static | KEEP |
| 923 | `NOMAD_OLD_DEFAULT_SSIDS` | | flash | KEEP |
| 945-949 | `g_apPwReplace`, `g_settingsParsed`, `g_settingsCreateOnly`, `g_apFallback`, `g_apRunningPw[64]` | | static | KEEP |
| 1014 | `settings` | `AdminSettings` (Strings on heap) | static plus heap | KEEP |
| 1021-1023 | `lcdRotatePending`, `g_mainPageDirty`, `SETTINGS_PATH` | | static | KEEP |
| 1045-1051 | `webLogs` (50 x 220 B = 11,000 B), `logIndex`, `logCount`, `webLogMutex` | | **PSRAM**, `heap_caps_calloc` at the first log line (1062); mutex heap (6887) | KEEP |
| 1101 | `INDEX_DIR` | `"/.system-index"` | flash | KEEP |
| 1495-1497 | `indexBuildMutex` (6895), `g_indexForceRewrite` | | heap and static | KEEP |
| 1788-1796 | indexer `out.buf` 16 KB, `escName` 2 x 512 B | per build | **PSRAM** (falls back to heap for escName) | KEEP |
| 1516 | `indexReadsBack` buffer 4 KB | per build | internal DMA, aligned | KEEP |
| 2114 | `g_settingsBootNote` | | static | KEEP |
| 2269-2274 | `NOMAD_CARD_RESERVE` (32 MB), `NOMAD_RESERVE_PATH`, `NOMAD_RESERVE_BYTES` (2 MB on card), `g_cardFull` | | static | KEEP |
| 2292-2298 | `cfgWriteQueue` (8 pointers, 6935), `g_cfgWriting`, `cfgPending[8]`, `cfgPendingMutex` (6936) | | static and heap | KEEP |
| 2377-2378, 2399 | `g_powerAction`, `g_powerAt`, `g_cfgWritesDone` | | static | KEEP |
| 2458-2465 | `UI_CONFIG_PATH`, `UI_CONFIG_DEFAULT`, `g_uiConfigJson` (String), `uiCfgMutex` (6933) | | flash, heap | EDIT (watchOff, optional) |
| 2470-2479 | `kMenuPages`, `g_guestWritesOff`, `g_downloadsOff`, `g_ulOffMask`, `g_dlOffMask`, `g_hiddenMask`, `kMenuPageNames` | | flash and static | EDIT (E-P1) |
| 2683 | `g_prevRunHung` | | static | KEEP |
| 2739-2744 | `sdErrorFlag`, `sdErrorCooldownUntil`, `g_sdModeDesc` | | static | KEEP |
| 2790 | `g_cardLost` | | static | KEEP |
| 2856-2872 | `server`, `activeUploads` (map), `connectedClients`, `currentLEDMode`, `solidR/G/B`, `lastWifiStatus`, `lastSDStatus` | | static and heap | KEEP |
| 2874-2913 | scan, index, STA, safe-mode and setup globals | | static | KEEP |
| 4131 | archive list `resp.reserve(12 KB)` | per request | heap | REMOVE:archive |
| 4182 | games list `resp.reserve(24 KB)` | per request | heap | REMOVE:games |
| 4233 | maps list `resp.reserve(6 KB)` | per request | heap | REMOVE:maps |
| 4301-4303 | `g_menuJson` (String, about 120 B), `g_menuAt`, `g_menuLock` | | heap and static; lock created at 7803 | DEAD-AFTER |
| 4514 | `StaticJsonDocument<896>` in `handleMpMove` | per request | async_tcp stack | REMOVE:games |

### 4.3 FreeRTOS objects (declared or defined in this half; created in the other half)

| Object | Kind | Created at | Stack, core, prio | Verdict |
|---|---|---|---|---|
| `nomadIndexSweepTask` (1244) | task "IndexSweep" | 9034 (not in safe mode) | 8 KB PSRAM, core 1, prio 1 | KEEP |
| `configWriterTask` (2401) | task "CfgWriter" | 6938 | 6 KB PSRAM, core 1, prio 1 | KEEP |
| `nomadCreateTask` (319) | helper: PSRAM stack, internal fallback | | | KEEP |
| `lvglQueue` | queue 4 | 6873 (PSRAM), 6874 fallback | | KEEP |
| `lvglMutex` | recursive mutex | 6882 | | KEEP |
| `g_taskReapQueue` | queue 8 | 6883 | | KEEP |
| `webLogMutex` | mutex | 6887 | | KEEP |
| `sdMutex` | mutex | 6894 | | KEEP |
| `indexBuildMutex` | mutex | 6895 | | KEEP |
| `streamingFilesMutex` | mutex | 6906 | | KEEP |
| `indexQueue` | queue 16 | 6863 | | KEEP |
| `indexingPathMutex` | mutex | 6915 | | KEEP |
| `gameMutex` | mutex | **6923 to 6929** | | **REMOVE:games** (delete the creation block in the other half) |
| `uiCfgMutex` | mutex | 6933 | | KEEP |
| `cfgWriteQueue` / `cfgPendingMutex` | queue 8 / mutex | 6935 / 6936 | | KEEP |
| `g_menuLock` | mutex | **7803** | | **DEAD-AFTER** (delete the creation) |
| `mediaSlotMux`, `g_indexReqMux` | spinlocks | static init | | KEEP |
| `indexWorkerTaskHandle`, `storageMonitorTaskHandle` | handles | 6242/8982, 6255/7075 | IndexWorker 16 KB core 0 prio 2; StorageMonitor 4 KB core 0 prio 1 | KEEP |

No timers are created in this half.

### 4.4 HTTP routes whose handlers live in this half

There are **no `server.on` calls in 1 to 4750** (grep `server\.on` limited to lines up to 4750
finds nothing). Registrations are in the other half:

| Method | Path | Handler (line) | Registered | Auth | Verdict |
|---|---|---|---|---|---|
| GET | `/opds/root.xml` | `handleOPDSRoot` (3085) | 7097 | open | REMOVE:books |
| GET | `/opds/books.xml` | `handleOPDSBooks` (3117) | 7098 | open | REMOVE:books |
| GET | `/api/archive-list` | `handleArchiveList` (4059) | 7270 | open | REMOVE:archive |
| GET | `/api/games-list` | `handleGamesList` (4163) | 7271 | open | REMOVE:games |
| GET | `/api/maps-list` | `handleMapsList` (4347) | 7272 | open | REMOVE:maps |
| POST | `/api/mp/create` | `handleMpCreate` (4398), no-body `mpNoBody` (7276) | 7277 | open | REMOVE:games |
| POST | `/api/mp/join` | `handleMpJoin` (4468) | 7278 | open | REMOVE:games |
| POST | `/api/mp/move` | `handleMpMove` (4513) | 7279 | open | REMOVE:games |
| GET | `/api/mp/state` | `handleMpState` (4589) | 7280 | open | REMOVE:games |
| GET | `/api/menu` | `handleMenuFeatures` (4332) | 7804 | open | EDIT (constant answer, E-H1) |
| GET | `/listfiles` | `handleListFiles` (3947) | 7331 | open read; `/config` refused by the card-wide rules (NomadGuard) | KEEP |
| GET, HEAD | `/media` | `handleRangeRequest` (3326) | 7738 | open; downloads refused when switched off unless admin (3510); Activity block (3523) | KEEP, edits E-M2 and E-M3 |
| (catch-all) | `/Books/*`, `/Archive/*`, any timed-media extension, any request with `Range`, `*.pmtiles`, `/Maps/*.bin` | `handleRangeRequest`, called from the not-found handler at 7403 to 7406 | other half | open | KEEP the call. **The match at 7403 to 7405 must lose `/Books/`, `/Archive/`, `.pmtiles` and `/Maps/*.bin` (other half, guides 01, 02, 05)** |
| POST | `/rename` | `handleRename` (4624) | 7739 | write route (NomadGuardWeb.h:82): admin or signed-in; visitors refused (Gallery is add-only) | KEEP |

Hand-matched paths inside handlers in this half:
- `pageIndexForFile` (2523) matches page file names. It is called by `sendSdFile` at 6463 for the
  hidden switch and usage. EDIT (E-P4).
- `handleRangeRequest` matches `/archive/` at 3619 and `/Archive/`/`/archive/` at 3680 and 3684.
  EDIT (E-M2, E-M3). It also reads params `file` (3336) and `download` (3507). KEEP.
- `pageBitForPath` (2486) maps the first folder to a page (download switch). KEEP.

**Route count for this census:** 14 route rows above (13 explicit paths plus the catch-all
dispatch). REMOVE 9 (OPDS 2, archive 1, games 5, maps 1), EDIT 2 (`/api/menu`, plus the catch-all
match in the other half), KEEP 3 (`/listfiles`, `/media`, `/rename`).

### 4.5 Settings keys, NVS keys, card paths

**`/config/settings.json` keys** (read 2203 to 2259, written 2622 to 2638 and 2659 to 2674): `rgbMode`,
`rgbColor`, `adminPassword` (only until moved to NVS), `wifiSSID`, `wifiPassword`, `brightness`,
`autoGenerateMedia`, `flipScreen`, `screenQr`, `dlnaEnabled`, `dlnaSta`, `castEnabled`, `castHost`,
`staSSID`/`staPassword`/`staPersist` (only until moved to NVS), `dnsCatchAll`, `wifiPwNotice`. All
KEEP. None names a removed section.

**`/.system-ui.json` keys** (2461 to 2463, 2566 to 2590): `v`, `hiddenPages`, `downloadsDisabled`,
`uploadsDisabled`, `watchOff` (Watch Together, E-P2), `marksOff` (KEEP), `dlOff`, `ulOff`, `motd`,
`ulReset` (RAM only). The *values* in `hiddenPages`, `dlOff` and `ulOff` are page keys from
`kMenuPages` (E-P1).

**NVS:** namespace `boot`, key `appw` (961 to 973, the hotspot password). KEEP. No other NVS access in
this half.

**Card paths:**

| Path | Lines | R/W | Verdict |
|---|---|---|---|
| `/config/clock.json` | 227, 232 | W (queued) | KEEP |
| `/config/settings.json`, `.tmp`, `.bak`, `.bad` | 1023, 2129 to 2163, 2185, 2646 to 2652 | R/W | KEEP |
| `/config` (mkdir) | 2650 | W | KEEP |
| `/.system-index/` | 1101, 1575, 2365 | mkdir | KEEP |
| `/.system-index/sd_usage.json` | 747 (used 4919 to 4955) | R/W | KEEP |
| `/.system-index/reserve.bin` (2 MB) | 2272, 2347, 2366 | W/remove | KEEP |
| `/.system-index/<Bucket>.index.ndjson`, `root.index.ndjson` | 2068, 2078, 1740 to 1741, 2007 (`.tmp`, `.new`) | W | KEEP. Field cards also hold `Books`, `Files`, `Games`, `Cookbook` and `Workshop` `.index.ndjson`, which nothing sweeps (F6) |
| `/.system-index/<enc>.nested.ndjson` | 1256 to 1283 (sweep), 4722 (rename) | R/remove | KEEP |
| `*.nomad-part` (upload parts) | 1688 | noted | KEEP |
| `/.system-ui.json` | 2458, 2597 to 2601 | R (written via the config writer at 7836+) | KEEP |
| `/Archive` | 876, 3619, 3680 to 3684, 4073, 4121, 4310 | R | REMOVE (876 kept as a skip, E-I6) |
| `/Games` | 4173, 4199 | R | REMOVE:games |
| `/Maps`, `/Maps/<r>/manifest.json` | 4225, 4244, 4284, 4312 | R | REMOVE:maps |
| `/Translate/manifest.json` | 4291 | R | REMOVE:translate |
| `/Cookbook`, `/Workshop` | 4314, 4315 | R | REMOVE:cookbook, workshop |
| `/Books`, `<book>.jpg` covers, `placeholder.jpg` | 1613 to 1615, 1653, 1848, 1921, 3218 to 3220, 3245, 3167 | R | REMOVE:books |
| `/comicreader.html` (link only) | 3195 | (none) | REMOVE (page does not exist) |

### 4.6 Extension lists and MIME maps in this half

| Where | Entries | Needed by | Verdict |
|---|---|---|---|
| `isMediaFile` 1358-1374 | video mp4 mov mkv webm m4v ts m2ts / audio mp3 flac wav aac m4a ogg opus / images jpg jpeg png webp avif gif bmp tiff tif heic / pdf epub txt html htm cbz cbr azw3 mobi / avi flv rmvb | none (no callers) | delete whole function |
| `isTimedMediaExtension` 1387-1391 | mp4 m4v mov mkv webm ts m2ts avi / mp3 m4a flac wav ogg opus aac | Movies, Shows (video), Music (audio), DLNA, cast, Activity, media slots | KEEP all |
| `isComicFolder` 1420-1430 | pdf epub azw3 mobi mp3 m4a m4b flac (book markers) / png jpg jpeg webp (pages) | Books | REMOVE |
| `isBookFormat` 1446-1447 | pdf epub azw3 mobi | none | REMOVE |
| OPDS 3176, 3207, 3215 | jpg png jpeg / epub pdf; `application/epub+zip`, `application/pdf` | Books | REMOVE |
| `nomadMediaMime` 3304-3322 | `.epub` (Books), `.pdf` (Books **and admin file browser Open**), `.mp3 .flac .wav .ogg .aac .m4a` (Music), `.mp4 .webm .m4v` (Movies, Shows), `.jpg .jpeg .png .webp .gif .bmp .avif` (Gallery; posters and covers for Movies, Shows, Music), `.cbz .cbr` (Books), default octet-stream | as listed | E-M1: delete epub, cbz, cbr; keep the rest |
| `archiveTypeForExt` 4045-4055 | `.zim`, `.zimaa`-`.zimzz` (Archive), `.mbtiles` (Maps), `.nes .sfc .smc .gb .gbc .gba .md .z64` (Games) | removed sections | REMOVE |
| `handleGamesList` 4195 | skips `.png .jpg .jpeg` | Games | REMOVE |

Already a gap today, not caused by this work: `nomadMediaMime` has no entry for `.mkv .mov .ts .m2ts .opus .avi`.
They go out as `application/octet-stream` (with DLNA headers, because `isTimedMediaExtension`
matches). Leave it; it is noted only so nobody "fixes" it inside this cleanup.

---

## 5. Uses outside this half of everything marked REMOVE or DEAD-AFTER

Grep scope: `firmware/JcorpNomadProject/*.{ino,h,cpp,c}`, with `src/` left out.

| Symbol | Uses outside 1 to 4750 | What to do there |
|---|---|---|
| `MpRoom`, `mpRooms`, `MP_*`, `mp*` helpers | `JcorpNomadProject.ino:7274` (comment naming MpRoom) | delete with the routes |
| `gameMutex` | `.ino:6922-6929` (creation block) | delete the block |
| `handleMpCreate/Join/Move/State` | `.ino:7277-7280`; `mpNoBody` lambda 7276; comment 7274 | delete 7274-7280 |
| `isComicFolder` | none in firmware. `tools/card-tools/build_index.py:81` mirrors its rule | guide 05 (card tools, zip rebuild) |
| `isBookFormat`, `isMediaFile`, `writeBucketIndex` | none | (none) |
| `rfc3339Now`, `opdsWrite`, `slugify`, `absURL` | none | (none) |
| `handleOPDSRoot`, `handleOPDSBooks` | `.ino:7097-7098` | delete both `server.on` lines |
| `archiveTypeForExt` | none | (none) |
| `handleArchiveList` | `.ino:7270`; comments `.ino:7266` ("static + Archive handlers") and 7269 ("Advanced-content manifest") | delete or reword |
| `handleGamesList` | `.ino:7271` | delete |
| `handleMapsList`, `mapsListJson` | `.ino:7272` | delete |
| `MENU_*`, `menuDirHas`, `menuTranslatePacks`, `menuFeaturesRefresh`, `g_menuJson`, `g_menuAt` | none | (none) |
| `g_menuLock` | `.ino:7803` | delete the creation line |
| `nomadMenuTick` | `.ino:9185` `LOOP_AT(16); nomadMenuTick();` | delete. Keep `kLoopSteps` aligned (F3) |
| `handleMenuFeatures` (kept) | `.ino:7804` | keep |
| struct `NomadWalkBudget` (kept) | `.ino:5399` | keep |

Removed headers calling into this half (no action needed in this half, listed for completeness):
`NomadZimServe.h:512,519` (`nomadFillStalled`), `:514` (`g_benchBadRead`), `:141,459,575,864`
(`streamDmaFree`); `NomadZimCore.h:718` (`urlDecode`). All of these stay used by kept code.

---

## 6. Shared touchpoints (things in other files or the other half that this half depends on)

- **Bucket arrays (the other half):** `triggerIndexingIfNeeded` 5835-5839 lists `/Books/ /Files/ /Games/ /Cookbook/ /Workshop/`;
  `indexWorkerTask` `buckets[]` at 5851; `immediateEnqueueTopLevelTask` `buckets[]` at 6180; explicit
  `/Books` reindex at 8520-8523; comments 6087 and 8301-8305. After E-I2 to E-I5 the indexer no longer
  special-cases any of them, so trimming those arrays does not depend on anything here. The reverse
  is also true: leaving `/Books` in a bucket array after E-I2 would make it a recursive bucket.
- **Not-found dispatch to `handleRangeRequest`:** 7403-7405 (`/Books/`, `/Archive/`, `.pmtiles`,
  `/Maps/*.bin`); 7411-7414 (bucket prefixes); 7396 (`/Games/` gzip); 6532 (`/EmulatorJS/`,
  `/Files/` cache rule); 7432 (`/Files/` user bucket). These belong to guides 01, 02, 04, 05 and 06.
- **Page alias table (the other half), 7336-7357**: `{ "books", "/books.html" }`, `games`, `maps`,
  `archive`, `files`, `translate`, `chat`, `cookbook`, `workshop` (the "/name" short routes). This is
  the third page registry next to `kMenuPages` and `pageIndexForFile`. Trim all three together.
- **`NomadGuard.h:303-307` `nomadVisitorPage`** returns `"gallery"`, `"files"`, `"cookbook"` and
  `"games"`; `:386` and `:393+` hold the whiteboard and cookbook rules; `:410` `nomadDocNeedsSandbox`
  trusts `/EmulatorJS/` and `/Games/`. Guides 04, 06 and 08 own these. Through `visitorPageOn` they
  fail closed after E-P1.
- **`NomadUsage.h:25,105,114,149`**: `kMenuPages` length and order (E-U1). No section guide owns this,
  so the implementer must do it here.
- **`NomadSupport.h:78-79` `kLoopSteps`**: `"chat"` at 15 and `"menu"` at 16 (F3).
- **`SD_Card_Template/menu.html:1465-1530`**: `/api/menu` consumer (E-H1). **`admin.js`** `UI_PAGES`
  sends page keys that `kMenuPages` must know to act on them (stale keys are harmless).
- **`SD_Card_Template/books.html:913,972`** is the only reader of the index `comic` flag (guide 05).
- **`SD_Card_Template/assets/nomad-files.js:58,241`** needs `.pdf` to stay `application/pdf` (E-M1).
- **`tools/card-tools/build_index.py:81`** mirrors `isComicFolder` (guide 05; zip rebuild).

---

## 7. Bugs, fragile assumptions, boot-order points

- **F1 (dangerous). `usage.json` is positional.** See E-U1. `USAGE_PAGES` is a `sizeof` of a table
  whose order is saved on the card.
- **F2. `kMenuPages` and `kMenuPageNames` are parallel arrays** with no static check. Add the
  `static_assert` from E-P1. Bit positions (`1u << i`) are at most 13 today, so a `uint32_t` mask is
  fine. They are never saved (rebuilt from names), so shifting is safe.
- **F3. `kLoopSteps` (NomadSupport.h:78-79) is indexed by the `LOOP_AT(n)` numbers** in loop()
  (other half, 9182-9187: 13 dlna, 14 tasks, 15 chat, 16 menu, 17 idle). `g_runLoopAt` is
  `RTC_NOINIT_ATTR`: it survives a restart, including the restart into new firmware after an OTA,
  and the support file names the step from the table. When `nomadChatTick()` (15) and
  `nomadMenuTick()` (16) go, either keep `LOOP_AT(17)` and leave `"chat"` and `"menu"` as unused
  names in the table, or renumber `LOOP_AT` and the table **together**. Do not remove table entries
  alone, or "idle" will be reported as something else.
- **F4. The `isComicFolder` prototype at 194 carries the default argument.** If the definition goes
  and the prototype stays, it still compiles (an unused declaration), but delete both. With Arduino's
  generated prototypes, also make sure no other prototype of `isComicFolder` is left.
- **F5. `isRoot` maxDepth.** The only depth special case left after E-I2. Losing it makes the root
  index walk the whole card (20,000 items, 20 minutes, holding `indexBuildMutex`, which blocks every
  other build).
- **F6. Stale bucket indexes on field cards.** `nomadIndexSweepTask` (1244) removes only
  `*.nested.ndjson`. `/.system-index/Books.index.ndjson`, `Files.`, `Games.`, `Cookbook.` and
  `Workshop.index.ndjson` stay on updated cards for ever. They cost only card space; nothing kept
  reads them. Optional: one line in the sweep that removes those five names (they are fixed names
  from `buildBucketIndex`, 2078). That is an owner choice; it would add removed names back into the
  firmware.
- **F7. The archive branches in `handleRangeRequest` already hurt kept sections.** Any path
  containing `/archive/` (any case covered: `/Archive/` and `/archive/`; `/ARCHIVE/` is not) triggers
  them, including films and music in a user folder called "Archive". E-M2 and E-M3 fix this.
- **F8. Old page files on cards.** After E-P4, `/books.html`, `/games.html`, `/maps.html` and the
  rest, if still on a card, are served as normal pages (the "turned off" check no longer knows
  them), and they call removed APIs. Whether they are deleted by the signed interface update
  (`tools/ui-removed.txt`, 512 limit) is decided by guides 01 to 08. If not every one of them can be
  deleted, a firmware-side refusal list would be needed. Raise it with the owner.
- **F9. OPDS links to `/comicreader.html`** (3195), which does not exist (the reader is
  `comics.html`). This is a dead link today. It goes with OPDS.
- **F10. `readIndexHeaderSig` (1348) reads `doc["count"] | doc["count"]`.** Harmless.
- **F11. Already-dead code in this half:** `isMediaFile`, `isBookFormat`, `writeBucketIndex`,
  `statusPath`, and the bools `isShows`/`isShowSubfolder`/`isShowSeasonFolder`/`isMusicSubfolder`
  (1609-1612).
- **F12. Boot order.** `g_menuLock` is created at 7803 "before loop() or a phone can reach it", and
  `handleMenuFeatures` takes it with `portMAX_DELAY`. E-H1 removes the lock and its use together. If
  only one of the two is done, the result is a null-semaphore take (crash) or a leaked mutex. Do both
  in one commit. `gameMutex` is the same: creation at 6923 and use only in the removed handlers.
- **F13. Visitor-write fail-closed order.** E-P1 can land before or after the NomadGuard.h edits. It
  only ever turns visitor writes *off* for removed pages. It must never drop `"gallery"`.

## 8. Units in the field (this half only)

- `/config/usage.json`: migrated by E-U1 (v1 to v2).
- `/.system-ui.json`: stale page keys are harmless. `dlOff`/`ulOff` names are pruned on load;
  `hiddenPages` and `watchOff` linger until the next admin save of the Pages card.
- `/.system-index/*.index.ndjson` for removed buckets: orphaned (F6).
- Cached `menu.html` on phones: handled by E-H1's explicit-false answer.
- The person's own `/Archive`, `/Books`, `/Games`, `/Maps` and other folders: untouched. The admin
  file browser can still list, download and delete them (`/listfiles`, `/media?download=1`, `/delete`).
  `/Archive` stays out of the indexer under E-I6.

## 9. Unsure

- **U1.** Keep or delete the `/Archive` skip at 876. Recommendation: keep, with the comment changed.
  The owner, or guide 02 and the reviewer, decide whether any mention of Archive may stay.
- **U2.** `watchOff` (E-P2) depends on the Watch Together owner decision.
- **U3.** Whether the firmware should actively refuse old removed page files still on cards (F8).
  Settled by the ui-removed plan in guides 01 to 08.
- **U4.** `<SPIFFS.h>` (47) might be unused. Not checked; out of scope.

## 10. Proof of removal (for lines that were 1 to 4750)

Run from the repository root after the work. Each must print nothing, except the justified
exceptions noted:
```
f=firmware/JcorpNomadProject/JcorpNomadProject.ino
grep -nE 'isComicFolder|isBookFormat|isMediaFile|rfc3339Now|opdsWrite|slugify|absURL|handleOPDS' $f
grep -nE 'archiveTypeForExt|handleArchiveList|handleGamesList|handleMapsList|mapsListJson' $f
grep -nE 'menuDirHas|menuTranslatePacks|menuFeaturesRefresh|nomadMenuTick|g_menuJson|g_menuAt|g_menuLock|MENU_(ANY|ZIM|MAP)' $f
grep -nE 'MpRoom|mpRooms|gameMutex|MP_[A-Z_]+|handleMp[A-Z]|mpReapIdleRooms|mpFind|mpGenerate|/api/mp/' $f
grep -nE '"comic"|\\"comic\\"|isBooks|/opds|comicreader' $f
grep -nE '"books"|"files"|"games"|"maps"|"archive"|"translate"|"cookbook"|"workshop"|"chat"' $f
# expected exceptions: the /api/menu constant (E-H1), one line holding the six keys; and
# o["files"] / stats.files at old lines 5128, 5179, 7203 (BreakdownStats file counts, kept).
# Today it also hits the page-alias table at 7338-7357 (other half): it must be gone too.
grep -nE 'epub|cbz|cbr' $f                           # must print nothing (today also 7352, the alias table)
grep -nE '/archive/|/Archive/' $f                    # must print nothing
grep -nE '/Archive' $f                               # only the skip at the old line 876 if U1 = keep
grep -rnw 'kMenuPages' firmware/JcorpNomadProject    # only the .ino definition and its uses, plus NomadUsage.h
grep -n 'kFromV1' firmware/JcorpNomadProject/NomadUsage.h   # must print the migration
```
Then build both boards (`tools/build.sh` for `s3-usba` and `s3-usbc`) and run `tools/webtest/run.sh`.

## 11. Order of work

1. One commit: E-P1 together with E-U1 (usage migration) and E-P3, E-P4 (and E-P2 if Watch Together goes).
2. One commit: E-H1 together with the other half's 7803 and 9185 deletions (and the F3 choice).
3. Games: 767-790, 4160-4214, 4353-4622 together with the other half's 6922-6929 and 7270-7280 lines.
4. Archive and maps: 4043-4159, 4215-4262, 4347-4352, E-M2, E-M3, together with 7270-7272 and the
   7403-7405 dispatch.
5. Books: 193-194, 1351-1448, E-I2 to E-I5, 2843-2853, 3042-3250, E-M1, together with 7097-7098.
   Build after each step. Every step leaves the tree buildable if done with its paired other-half lines.
6. Comment edits (3.5) last.

## 12. Search log

- Read in full, in order: `JcorpNomadProject.ino` 1 to 4760.
- Read for cross-checks: `.ino` 5395-5402, 5830-5860, 6085-6103, 6104-6112, 6180-6192, 6455-6470,
  6918-6930, 7088-7100, 7266-7282, 7322-7331, 7398-7410, 7800-7806, 8325-8333, 8426-8434, 8505-8530,
  9180-9188; `NomadUsage.h` 15-62, 85-160; `NomadGuardWeb.h` 15-30, 60-100; `NomadGuard.h`
  303-317, 378-420; `NomadDLNA.cpp` 10-25; `NomadSupport.h` 70-160 (`kLoopSteps`);
  `SD_Card_Template/menu.html` 1440-1530; `assets/nomad-files.js` 50-75, 227-242.
- `grep -n "server\.on"` limited to lines up to 4750: 0 hits.
- Case-insensitive sweep of 1-4750 for `whiteboard|chat|party|watch together|watchoff|zim|opds|epub|pdf|cookbook|workshop|translate|maps?|book|comic|game|archive|emulator|rom|files|docview|wiki|kiwix|pmtiles|mbtiles|.stl|audiobook|m4b|recipe|multiplayer|mp`:
  all hits are accounted for in the table (about 230 lines of hits).
- `grep -rnw` across the firmware dir (not `src/`) for 80+ symbols, including every REMOVE and
  DEAD-AFTER name, every helper they call, the page-registry names, `escapeJsonString` (16 hits:
  NomadHealth.h and NomadUpdate.h keep it), `xmlEscape` and `urlencode` (NomadDLNA.cpp keeps them),
  `kMenuPages` (NomadUsage.h, the key finding), `NomadWalkBudget` (5399 keeps it), `jsonEscape`,
  `encodeIndexName`, `nomadFillStalled`, and `streamDmaFree`.
- Identifier intersection between the removed headers (NomadChat.h, NomadParty.h, NomadZimServe.h,
  NomadZimCore.h) and this half: 823 shared tokens. Filtered to definitions in this half with two or
  fewer other users: 13, all common words or kept uses.
- `git grep` in `tools/` and `.github/` for `JcorpNomadProject.ino`, `kMenuPages`, `pageIndexForFile`,
  `watchOff`, `/api/menu`, `/api/mp/`, `opds`, `isComicFolder`, `uiConfigBuild`: no test compiles
  or parses the .ino. The only hit is `tools/card-tools/build_index.py:81` (a comment mirroring
  `isComicFolder`).
- Template greps: `comic` (books.html, files.html, menu.html, nomad-epub-reader.js, nomad-marks.js:
  none kept read the index flag); `nomad-marks` (movies.html and shows.html use it, so `marksOff`
  stays); `/api/menu` (menu.html only); `pdf|epub` in nomad-files.js, filebrowser.html and
  gallery.html (nomad-files.js:58 needs pdf).
- Dead end: the brief places `processDir` in the indexer. It is the OPDS walker
  (`handleOPDSBooks`, 3140). The brief also places the bucket indexes in 750 to 3300. The bucket
  *lists* are in the other half (5835, 5851, 6180, 8520).
