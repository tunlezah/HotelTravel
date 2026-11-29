# 12 Firmware `.ino` census, part 2 (lines 4650 to 9201)

Baseline commit `ecaa43cd209c3cfedd163482529b4a0f952d3acd`, 2026-11-29. File:
`firmware/JcorpNomadProject/JcorpNomadProject.ino` (9,201 lines). This guide covers lines 4650
to 9201. Part 1 (lines 1 to 4750) is guide 11; the overlap is deliberate.

Summary:
- Every line from 4650 to 9201 was read in order and is accounted for in the census table (section 2), with no gaps.
- 181 rows: 145 KEEP, 14 EDIT, 21 REMOVE, 1 DEAD-AFTER. One REMOVE row (7388-7399) also has a comment EDIT. Nothing is left UNSURE in the table. The open questions are owner decisions, listed in section 12.
- Routes registered directly in this half: 113. 36 REMOVE, 5 EDIT (`/assets/*`, onNotFound, `/save`, `/api/reindex`, `/api/index` comments), 1 DEAD-AFTER, 71 KEEP. The three removed headers register 15 more (all REMOVE).
- Removal is mostly the three header includes (6561 to 6563) and their four call sites, the hand-written page/route tables, the bucket arrays, the catch-all handler and the `/save` visitor branch.
- **Biggest risk: a partial removal that bricks the unit at runtime rather than failing to compile.** Two examples:
  1. Deleting the `g_menuLock` creation (7803) while `nomadMenuTick()` (9185) or `/api/menu` still runs. `xSemaphoreTake(NULL, portMAX_DELAY)` asserts in `loop()` within 30 s, the unit crash-loops, and safe mode follows.
  2. Dropping `"/"` from the index worker's bucket list (5851). `root.index.ndjson` is then never written, so every boot runs "First-time setup" again.

Ground rules followed: read-only work; this file is the only one written. Everything cited was
opened and read at the cited line unless marked `UNVERIFIED`.

---

## 1. What this half of the file is

Lines 4650 to 9201 hold:
- the end of the admin file operations (rename, delete with its worker task);
- storage accounting (usage snapshot, breakdown, full-card walk, the screen ring);
- `applyRGBSettings`, mDNS, the hotspot's DHCP and DNS, WiFi Mode join and `startNetwork()`;
- the indexer's task layer (trigger, index worker, enqueue, top-level enqueue, boot coordinator);
- the MIME tables, the card file sender and the cache policy;
- **the feature header includes (6554 to 6564)**;
- the upload machinery (parts, quotas, target checks);
- **all of `setup()`** (6762 to 9036): boot, every route registration, the catch-all, and the task spawns;
- **all of `loop()`** (9039 to 9189);
- `RGB_SetMode`.

## 2. Census table

Verdict key: `KEEP`, `EDIT` (exact change in section 4), `REMOVE:<section>`, `DEAD-AFTER`
(becomes unused once the removals land; callers proven in section 6.3), `UNSURE`. Section names:
maps(01), archive(02), chat(03), watch(03, the Watch Together module), games(04), books(05),
files(06), translate(07), cookbook(08), workshop(08).

| Lines | Name | What it does | Verdict | Notes |
|---|---|---|---|---|
| 4650-4775 | `handleRename` (tail; head at 4624) | Streaming check, sdMutex, rename, verify, drop the old nested index, reindex the parents and the first-segment bucket | KEEP | Route `/rename` (7739). The bucket here is the generic first path segment, not a fixed list |
| 4776-4781 | comment + `g_deleteQueue` | Delete job queue handle (static, `DeleteJobP*` items) | KEEP | Created at 6951 (4 entries) |
| 4782-4831 | `nomadDeleteNow` | The card side of a delete (sdMutex 20 s, `deleteRecursive`, nested index cleanup, reindex, `nomadNoteSpaceFreed`) | KEEP | |
| 4832-4842 | `deleteWorkerTask` | Pulls jobs off `g_deleteQueue` | KEEP | Task "DeleteWorker" (6952) |
| 4843-4874 | `class NomadJobReply` | Deferred async response, polled until the job is done (202 after 120 s) | KEEP | |
| 4875-4908 | `handleDelete` | Param check, config-path admin check, stream release, queue the job | KEEP | Route `/delete` (7740). Visitor/admin rule is in the guard middleware (section 5) |
| 4909-4951 | `saveSdUsageToFile` | Writes `SD_USAGE_FILE` (`/.system-index/sd_usage.json`, defined at 747) atomically | KEEP | |
| 4952-4978 | `loadSdUsageFromFile` | Restores the cached totals at boot | KEEP | Called at 7060 |
| 4979-5060 | `refreshCachedTotalsFromStat(out, ms)` | Card total/used from the FS, exFAT sliced count with a 5-minute TTL, bench hooks | KEEP | `g_benchRecountNow`, `g_benchRecountMs` under `NOMAD_BENCH` |
| 5061-5066 | `refreshCachedTotalsFromStat(ms)` | Overload | KEEP | |
| 5067-5089 | `reconcileStatTrust` | Trusts the FS stat only if it agrees with a walk to within 2% | KEEP | |
| 5090-5099 | `g_lastBreakdown`, `g_breakdownMutex`, `BreakdownLock` | Per-top-folder byte map, and its lock (created lazily) | KEEP | Heap `std::map<String,BreakdownStats>` |
| 5100-5102 | `SD_BREAKDOWN_FILE`, `SD_BREAKDOWN_MAX_ENTRIES` | `/.system-index/sd_breakdown.json`, at most 48 rows | KEEP | 48 counts top folders, not sections |
| 5103-5114 | `sortedBreakdownEntries` | Sorts by bytes and caps at 48 | KEEP | |
| 5115-5156 | `saveSdBreakdownToFile` | Writes the breakdown JSON atomically | KEEP | |
| 5157-5185 | `loadSdBreakdownFromFile` | Reads it at boot (skipped in deep safe mode, 7068) | KEEP | |
| 5186-5246 | `scanSDCardUsage` (start, ring lambda) | Takes sdMutex, sets up the walk, `sendRing()` builds the screen's per-kind ring | KEEP | **Fragile:** `seenOrder[SK_COUNT]`, `byKind[SK_COUNT]`, and the comment "STATUS_SEGS == SK_COUNT" (5235). The enum (NomadStatus.h:31-32) lists BOOKS, GAMES, MAPS, ARCHIVE, COOKBOOK, WORKSHOP, TRANSLATE, FILES, and `STATUS_SEGS` is hard-coded to 13 (NomadStatus.h:34). See section 11 |
| 5247-5350 | `scanSDCardUsage` (walk) | Depth-first walk, buckets by first segment, gives up the lock every 50 ms, saves every 32 MB, commits at the end | KEEP | Generic; no folder list |
| 5351-5365 | `handleSDInfo` | `/sdinfo` JSON | KEEP | |
| 5366-5374 | `extern` decls, `calcUsagePct` | Percentage helper | KEEP | Used at 8566 |
| 5375-5428 | `handleConnector` | jqueryFileTree HTML listing of a directory | KEEP | Route `/connector` (7741). **Already dead before this work:** no page, script or tool in the repo posts to `/connector` (`git grep` for `connector` and `jqueryFileTree`: only the `.ino`). It has no auth. Optional separate cleanup, not part of this removal |
| 5429-5450 | `applyRGBSettings` | LED mode from settings | KEEP | |
| 5451-5464 | `MDNS_HOSTNAME`, `UNICAST_HOSTNAME`, `g_mdnsRunning`, `g_dnsOffered`, `g_captivePortalUri` | Names and state flags | KEEP | |
| 5465-5481 | `stopNomadMDNS`, `startNomadMDNS` | mDNS responder | KEEP | |
| 5482-5520 | `ensureApDhcpServer` | Rebuilds softAP DHCP if it is down | KEEP | Also called from NomadBench.h:293 |
| 5521-5573 | `apAdvertiseDns` | DHCP option 6 (and 114), 20-minute lease | KEEP | |
| 5574-5650 | `startStationMode` | WiFi Mode join, waiting for the router, BOOT escape, teardown on failure | KEEP | |
| 5651-5670 | `g_webServerUp`, `g_dnsWaitsForServer`, `g_wifiScanAt`, `g_uiTaskUp`, `HOTSPOT_ONCE_MAGIC`, `g_hotspotOnce` (RTC_NOINIT), `nomadHotspotThisPowerCycle` | Network state; hotspot-until-unplugged | KEEP | |
| 5671-5779 | `startNetwork` | STA or AP decision, softAP, DHCP, DNS, mDNS, DLNA enable/network/restart | KEEP | |
| 5780-5784 | `getConnectedUserCount` | softAP station count | KEEP | Used by NomadUsage.h, NomadSupport.h |
| 5785-5806 | `sdScanTask` | Runs `scanSDCardUsage` on its own task | KEEP | "ManualSDScan" (8614) |
| 5807-5816 | `getServerLoadScore` | Users x 3 + uploads x 5 | KEEP | Pre-existing bug, not this work: `activeUploads` (2857) is never written, so the upload term is always 0. The real upload map is `g_uploads` (6656) |
| 5817-5830 | `chooseWorkBudget` | Batch and pause sizes for indexing | KEEP | |
| 5831-5848 | `triggerIndexingIfNeeded` | Reindexes the parent if the path is under a known media folder | **EDIT** | 5835-5839 list Books, Files, Games, Cookbook, Workshop (E1) |
| 5849-6086 | `indexWorkerTask` | Full-scan loop over `buckets[]`, then drains the queue | **EDIT** | 5851 `buckets[]` (E2). **Keep `"/"` and `NULL`.** Progress counts the array, so it adapts |
| 6087-6094 | `isBucketRootPath` | One segment means a bucket root | **EDIT** | Comment 6087 names Books, Files (E3); the code is generic |
| 6095-6103 | `indexTargetForPath` | Folds `/Music/*` and `/Shows/*` onto their bucket | KEEP | |
| 6104-6144 | `enqueueIndexUpdateForPath` | Skips system paths, coalesces, chooses the index name, queues | KEEP | |
| 6145-6166 | `storageMonitorTask` | Refreshes totals every 10 s (30 s while streaming) | KEEP | |
| 6167-6215 | `immediateEnqueueTopLevelTask` | Queues every top-level folder that is not a bucket | **EDIT** | 6180 `buckets[]` (E4). Effect on old cards: see section 7 |
| 6216-6231 | `shutdownBackgroundTasksForStreaming` | Admin kill switch | KEEP | |
| 6232-6264 | `ensureBackgroundTasks` | Recreates IndexWorker and StorageMonitor | KEEP | |
| 6265-6276 | `startBackgroundTasksIfNeeded` | Lifts the kill switch | KEEP | |
| 6277-6320 | `checkStreamingTimeout` | Clears the streaming flag after 15 s idle; closes stream handles idle for 120 s | KEEP | |
| 6321-6397 | `bootCoordinatorTask` | Legacy `/media.json` upgrade, first index if `root.index.ndjson` is missing, boot reindex | KEEP | Relies on `"/"` staying in 5851 |
| 6398-6409 | `humanSize` | Byte formatting | KEEP | Used at 3608 |
| 6410-6433 | `mimeForPath` | Full MIME table | KEEP | `.mjs` (6416) and `.wasm` (6418) become unused: section 6.6 |
| 6434-6452 | `getMimeType` | Short MIME table | KEEP | `.mjs` (6439) and `.wasm` (6440) as above |
| 6453-6458 | `#include "NomadPageBody.h"` | Page body reader | KEEP | Header comment line 13 mentions "the archive server" (shared, guide 02) |
| 6459-6513 | `sendSdFile` | Hidden-page check, sdMutex stat, ETag/304, redirect to `/media` at 4 GB or more, `nomadPageResponse` | **EDIT** | Comment only, 6490 "a 4 GB file in /Files" (E5). Depends on part 1's `pageIndexForFile` / `g_hiddenMask` / `usageNotePage` (section 11, fragile item F1) |
| 6514-6523 | `nomadOnlyGzSibling` | Gzipped ROM sibling check | **REMOVE:games** | Only caller 7396 |
| 6524-6542 | `nomadCacheFor` | Cache-Control per path | **EDIT** | 6529, 6532 (EmulatorJS, Files), 6538 (`mp-client.js`, `zim-frame.js`) (E6) |
| 6543-6547 | `serveProtectedFile` | MIME + cache + send | KEEP | Only caller 7369 |
| 6548-6555 | `NOMAD_BENCH` default + `#include "NomadBench.h"` | Bench endpoints (off in shipped builds) | KEEP | Bench uses `/Files/z...` test folders (NomadBench.h:537, 937-944): comment and tooling only, admin writes |
| 6556 | `#include "NomadUpdate.h"` | Interface updates | KEEP | NomadUpdate.h:24 names `/EmulatorJS` as interface (shared, guide 04) |
| 6557 | `#include "NomadHealth.h"` | Video check | KEEP | |
| 6558 | `#include "NomadStorageHealth.h"` | Card health | KEEP | |
| 6559 | `#include "NomadFirmware.h"` | OTA firmware | KEEP | |
| 6560 | `#include "NomadSupport.h"` | Safe mode, support file, heartbeat, `LOOP_AT` | KEEP | `kLoopSteps[15]="chat"` (NomadSupport.h:78-79) and comment 37 "no archives, no chat history": section 11 F3 |
| 6561 | `#include "NomadParty.h"` | Watch Together | **REMOVE:watch** | Separable module (owner decision) |
| 6562 | `#include "NomadZimServe.h"` | ZIM page server (pulls in NomadZimCore.h, src/xz, src/zstd) | **REMOVE:archive** | |
| 6563 | `#include "NomadChat.h"` | Chat store | **REMOVE:chat** | |
| 6564 | `#include "NomadCast.h"` | Play on TV | KEEP | Uses nothing from 6561 to 6563 (section 3) |
| 6565-6598 | Upload comment, `NomadPart`, `g_parts`, `g_partsLock`, `NOMAD_PARTS_PATH`, `g_partsRemovedAtBoot`, `nomadIsPartPath`, `nomadPartsSave` | Resumable upload part bookkeeping (`/.system-index/upload-parts.json`) | KEEP | Comment examples use `/Gallery`, which is fine |
| 6599-6613 | `nomadPartNote` | Lists a part (at most 64) | KEEP | |
| 6614-6624 | `nomadPartDone` | Unlists a part | KEEP | |
| 6625-6647 | `nomadPartsBoot` | Removes parts unused across two boots | KEEP | 24 KB JsonDocument, transient, at boot |
| 6648-6656 | `NomadUpload`, `g_uploads` | Per-request upload state (heap map) | KEEP | |
| 6657-6669 | `nomadPartPath` | `.name.total.nomad-part` | KEEP | |
| 6670-6686 | `nomadFreeBytes`, `nomadRoomBytes` | Free space less the reserve and less in-flight uploads | KEEP | Comment 6678 "an upload or a guest's save": optional reword once visitor saves are gone (E7) |
| 6687-6699 | `nomadU64Param`, `nomadUploadJson` | Helpers | KEEP | |
| 6700-6709 | `nomadMakesRootFolder` | A visitor may not create a new root folder | KEEP | Calls `isCommunityPath` (NomadGuard.h:175, whiteboard only). Edit if guide 04 deletes that function (E8) |
| 6710-6728 | `nomadWhiteboardLayers` | Counts `/.whiteboard` entries | **REMOVE:games** | Only caller 7778 |
| 6729-6760 | `nomadUploadTarget` | Builds the upload path and asks the guard (`nomadUploadAllowed`), root-folder and config checks | KEEP | Visitor upload stays for Gallery only (decided in NomadGuard.h, section 5) |
| 6761-6768 | `setup()` entry | `g_bootPowerOn`, Serial, `nomadFirmwareBoot`, `nomadSafeBoot`, banner | KEEP | Boot step B1 to B4 |
| 6769-6786 | reset-reason print, BOOT pin | Diagnostics | KEEP | B5 |
| 6787-6807 | USB mode branch | MSC first, then screen, then `usb_loop` forever | KEEP | B6 |
| 6808-6817 | screen, ui, main, status init | Boot screen at 5% | KEEP | B7 |
| 6818-6838 | SD pins + `mountSDCard` / `sdBootHalt` | Card | KEEP | B8 |
| 6839-6856 | Clock restore, Starting 25%, log, `refreshCachedTotalsFromStat()` | | KEEP | B9 to B10 (sdMutex is still NULL here; the null checks make that safe) |
| 6857-6869 | `updateSDStatus`, `indexQueue` (16 entries) | | KEEP | B11 |
| 6870-6890 | `lvglQueue` (4 x `LvglMsg`, PSRAM), `lvglMutex`, `g_taskReapQueue` (8), `webLogMutex` | | KEEP | B12 |
| 6891-6921 | `sdMutex`, `indexBuildMutex`, `streamingFilesMutex`, `indexingPathMutex` | | KEEP | B13 |
| 6922-6930 | `gameMutex` creation | Multiplayer room lock | **REMOVE:games** | Global at 790 and all users (4354 to 4615) are in part 1. Remove together |
| 6931-6943 | `uiCfgMutex`, `cfgWriteQueue` (8), `cfgPendingMutex`, CfgWriter task | | KEEP | B15 |
| 6944-6955 | `nomadUpdateRecover`, restore UI config / usage / sessions, `nomadPartsBoot`, `g_deleteQueue` + DeleteWorker, `loadUiConfigFromSD`, `nomadUsageLoad` | | KEEP | B16 |
| 6956-6982 | `loadSettings`, `nomadStaBoot`, `nomadAdminBoot`, `NOMAD_RESET_ADMIN_PASSWORD`, `nomadAuthLoad`, scrub, `settingsReady` | | KEEP | B17 |
| 6983-7004 | `startNetwork`, RGB, flip, SSID label, QR, setup screen, brightness log | | KEEP | B18 |
| 7005-7058 | Boot reindex decision (`/generate_once.flag`, NVS `boot/needs_reindex`, `/boot_done.flag`) | | KEEP | B19 |
| 7059-7076 | Usage snapshot, breakdown, backlight, SDBAR, StorageMonitor task | | KEEP | B20 |
| 7077-7083 | `NOMAD_ROUTES_PSRAM` on, captive DNS comment | | KEEP | B21 |
| 7084 | `//OPDS Endpoint (LIVE NOW!)` | Stale comment | **REMOVE:books** | |
| 7085-7096 | `installNomadGuard(...)`, `NomadLimitHandler` | Front handler, guard middleware, size limits | KEEP | Hooks include `visitorPageOn` (part 1, 2498). Header edits are shared (section 5) |
| 7097-7098 | `/opds/root.xml`, `/opds/books.xml` | OPDS catalogue | **REMOVE:books** | Handlers at 3085 and 3117 (part 1) |
| 7099-7102 | `dlnaRegisterRoutes(server)` | DLNA routes | KEEP | |
| 7103-7156 | `/led/onoff`, `/led/rainbow`, `/led/color` | LED (admin) | KEEP | |
| 7157 | `/sdinfo` | Totals | KEEP | |
| 7158-7190 | `/api/netdiag` | Name-resolution diagnostics | KEEP | |
| 7191-7210 | `/api/sd-breakdown` | Breakdown JSON | KEEP | admin.js:65 |
| 7211-7265 | `/generate-media` | Full index (admin), "ImmediateEnq" task | KEEP | |
| 7266-7269 | Comments "static + Archive handlers", "Advanced-content manifest (ZIMs today...)" | | **REMOVE:archive** | Delete with 7270 to 7272 |
| 7270 | `/api/archive-list` | | **REMOVE:archive** | `handleArchiveList` (4059, part 1) |
| 7271 | `/api/games-list` | | **REMOVE:games** | `handleGamesList` (4163) |
| 7272-7273 | `/api/maps-list` | | **REMOVE:maps** | `handleMapsList` (4347) |
| 7274-7280 | `mpNoBody`, `/api/mp/create`, `/api/mp/join`, `/api/mp/move`, `/api/mp/state` | Multiplayer | **REMOVE:games** | Handlers at 4398, 4468, 4513, 4589 |
| 7281-7297 | `/assets/*` | Assets with MIME and cache; CSP for the PDF.js worker | **EDIT** | 7283, 7289, 7292-7295 (E9). pdf.worker belongs to books (05) and archive (02) |
| 7298-7308 | `/hotspot-detect.html`, `/generate_204` | Captive probes | KEEP | |
| 7309-7330 | `kProbePaths` (8 routes) | Other OS connectivity probes | KEEP | |
| 7331 | `/listfiles` | Directory listing (no auth) | KEEP | Comment at 3954 (part 1) mentions chat and whiteboard |
| 7332-7374 | `kPageRoutes` | 24 page files, each as `/x.html` and `/x` (48 routes) | **EDIT** | Remove 13 entries (E10). `admin` redirects to `/setup` when unclaimed |
| 7375-7387 | `onNotFound`: start, WhatsApp block | | KEEP | |
| 7388-7399 | `onNotFound`: comment + `/Games/` gz-sibling branch | Sends `Game.gba.gz` for `Game.gba` | **REMOVE:games** + **EDIT** comment 7389-7393 | E11 |
| 7400-7408 | `onNotFound`: Range dispatch | `/Books/`, `/Archive/`, timed media, `Range`, `.pmtiles`, `/Maps/*.bin` go to `handleRangeRequest` | **EDIT** | Keep timed media and Range; drop books, archive, maps (E11) |
| 7409-7441 | `onNotFound`: file branch | Prefix list, config 404, directory to index.html, MIME choice, sandbox CSP | **EDIT** | Prefixes Files, Books, Archive, Games, Maps; `userBucket` Files; comment "games shelf" (E11) |
| 7442-7455 | `onNotFound`: Apple portal page in hotspot mode, else `/index.html` | | KEEP | |
| 7456-7459 | Comments | "/Gallery and /Files are served from onNotFound" | **EDIT** | E12 |
| 7460-7482 | `/upload-status` | Resume probe (guard-checked) | KEEP | |
| 7483-7502 | `/upload-cancel` | Drops a part (guard: `NV_CREATE` on `path`) | KEEP | |
| 7503-7678 | `/upload` | Chunked upload to a part, rename into place, reindex | KEEP | `g_runGrowWrite` (NomadSupport.h); `triggerIndexingIfNeeded` (E1) |
| 7679-7737 | `/mkdir` | Create a folder (guard: `NV_MKDIR`) | KEEP | Visitor mkdir existed only for `/.whiteboard` |
| 7738 | `/media` GET\|HEAD | `handleRangeRequest` | KEEP | |
| 7739 | `/rename` | | KEEP | |
| 7740 | `/delete` | | KEEP | |
| 7741-7745 | `/connector` | `handleConnector` | KEEP | Already dead (see 5375) |
| 7746-7799 | `/save` | Queued write; visitor branch for whiteboard layers and recipes | **EDIT** | 7764-7782 (E13) |
| 7800-7802 | Comment (belongs to `/api/ui-config`) | | KEEP | |
| 7803-7804 | `g_menuLock = xSemaphoreCreateMutex()`, `/api/menu` | Optional menu tiles (archive, games, maps, translate, cookbook, workshop) | **REMOVE:archive+games+maps+translate+cookbook+workshop** | All six keys are removed sections. **Atomic with 9185 and part 1's 4264-4345** (F2) |
| 7805-7815 | GET `/api/ui-config` | | KEEP | |
| 7816-7853 | POST `/api/ui-config` | Admin; `uiConfigBuild` (part 1) knows the page list | KEEP | |
| 7854-7890 | GET `/settings` | | KEEP | |
| 7891-7991 | POST `/settings` | Admin | KEEP | |
| 7992-7993 | `nomadAuthRegister(server)` | `/auth/*`, `/setup` | KEEP | |
| 7994-8022 | GET `/api/wifi-mode` | Admin | KEEP | `uploadsOpen` from `g_guestWritesOff` |
| 8023-8102 | POST `/api/wifi-mode` | Admin + confirm | KEEP | |
| 8103-8144 | `/api/wifi-scan` | Admin | KEEP | |
| 8145-8159 | `/admin-status` | | KEEP | |
| 8160-8215 | `/scan-status` | | KEEP | |
| 8216-8244 | `/console-logs` | Admin | KEEP | |
| 8245-8272 | `/brightness` | Admin | KEEP | |
| 8273-8281 | `/shutdown` | Admin | KEEP | |
| 8282-8288 | `/restart` | Admin | KEEP | |
| 8289-8292 | `/cpu-temp` | | KEEP | |
| 8293-8375 | `/api/index` | Serves or queues an NDJSON index | **EDIT** | Comments 8301, 8305, 8358 (E14) |
| 8376-8460 | `/api/index-nested` | Streams the nested index | KEEP | |
| 8461-8551 | `/api/reindex` | Admin; "ReindexTask" with a per-path dispatcher | **EDIT** | 8520-8523 `/Books` branches (E15) |
| 8552-8573 | `/api/sd-refresh-totals` | Admin | KEEP | |
| 8574-8620 | `/api/sd-scan` | Admin; "ManualSDScan" | KEEP | |
| 8621-8622 | `// GET /api/books -> List all CBZ/CBR files...` | Stale comment | **REMOVE:books** | |
| 8623-8649 | `/api/tasks` | Admin | KEEP | |
| 8650-8717 | `/api/health` | | KEEP | |
| 8718-8753 | `/api/performance` | | KEEP | |
| 8754-8762 | `/flash-mode` | Admin | KEEP | |
| 8763-8770 | `/enterUsb` | Admin | KEEP | |
| 8771-8779 | Card-lost middleware | | KEEP | |
| 8780-8790 | `nomad_send_gate`; Bench, Update, Health, Act, StorageHealth, Firmware, Support Register | | KEEP | |
| 8791 | `nomadPartyRegister(server)` | 9 `/api/party/*` routes, PSRAM store | **REMOVE:watch** | |
| 8792 | `nomadUsageRegister(server)` | | KEEP | |
| 8793-8795 | `#ifndef NOMAD_NO_ZIMSERVE` / `nomadZimRegister` | 3 routes, 4.6 MB PSRAM arena, 2 tasks | **REMOVE:archive** | `NOMAD_NO_ZIMSERVE` is defined nowhere in the repo |
| 8796 | `nomadChatRegister(server)` | 3 `/api/chat*` routes, PSRAM ring, reads `/.chat` | **REMOVE:chat** | |
| 8797 | `nomadCastRegister(server)` | | KEEP | |
| 8798-8807 | POST `/api/clock` | A page's own time | **DEAD-AFTER** | Only caller is `chat.html:99` (E16) |
| 8808-8814 | GET `/api/clock` | | KEEP | docs/security-fixes/6.7 uses it |
| 8815-8832 | PSRAM back off, `server.begin`, `g_webServerUp`, DNS start, `nomadFirmwareServerUp`, status, spinner, logs | | KEEP | B23 |
| 8833-8866 | "StreamingTask" (really the LVGL pump plus rainbow LED) | | KEEP | B24 |
| 8867-8976 | "UiTask" | Periodic UI work | KEEP | B25 |
| 8977-8992 | IndexWorker spawn | | KEEP | B26 |
| 8993-8998 | Boot logs | | KEEP | |
| 8999-9026 | Reset reason and core dump summary | | KEEP | |
| 9027-9036 | BootCoord, IndexSweep, `nomadHeartStart`, end of `setup()` | | KEEP | B27 to B29 |
| 9037-9049 | `loop()` start: `g_beatLoop`, bench hang, `LOOP_AT(1..4)` ticks | | KEEP | |
| 9050-9074 | Flash-mode entry; USB reindex flag clear | | KEEP | |
| 9075-9107 | BOOT button (`nomadBtnStep`) | | KEEP | |
| 9108-9118 | WiFi Mode lost for 3 minutes: hotspot | | KEEP | |
| 9119-9150 | Power actions (off, restart, USB) | | KEEP | |
| 9151-9161 | Deferred WiFi Mode restart | | KEEP | |
| 9162-9173 | LVGL fallback; stale WiFi scan cleanup | | KEEP | |
| 9174-9183 | `LOOP_AT(11)` card tick, card-lost return, `(12)` streaming timeout, `(13)` DLNA, `(14)` reap | | KEEP | |
| 9184 | `LOOP_AT(15); nomadChatTick();` | Flushes chat to the card once a second | **REMOVE:chat** | Do not renumber 16 and 17 (F3) |
| 9185 | `LOOP_AT(16); nomadMenuTick();` | Menu tiles refresh every 30 s | **REMOVE:archive+games+maps+translate+cookbook+workshop** | Atomic with 7803-7804 (F2). Keep the `LOOP_AT(16)` number if a line stays there |
| 9186-9190 | `LOOP_AT(17); delay(10);` end of loop | | KEEP | |
| 9191-9201 | `RGB_SetMode` | | KEEP | |

Row counts (computed from the table): **181 rows, contiguous from 4650 to 9201**. KEEP 145,
EDIT 14, REMOVE 21 (the 7388-7399 row is REMOVE:games with a comment EDIT), DEAD-AFTER 1
(8798-8807), UNSURE 0. Three KEEP rows carry an edit that depends on another guide: 6670 (E7,
comment only), 6700 (E8, only if guide 04 deletes `isCommunityPath`) and 6560 (NomadSupport.h
`kLoopSteps`, F3).

---

## 3. The feature headers (6554 to 6564) in detail

All are header-only and included mid-file. They see every global and function defined above
line 6554, and code below them calls into them.

### 3.1 `NomadParty.h` (508 lines), Watch Together: REMOVE (module "watch", guide 03)

- **Calls from the `.ino` into it:** `nomadPartyRegister(server)` at 8791. Nothing else (`grep -n -E "g_party|party[A-Z]|PARTY_|VOTE_|MODE_(MOST|RANDOM|RUNOFF)|PartyBodyFn"` over all `.h`, `.cpp` and `.ino` outside NomadParty.h: no hits).
- **`.ino` and other symbols it uses:**
  - `nomadAnswerUnanswered` (NomadGuardWeb.h:63; NomadParty.h:494)
  - `webLogf` (`.ino`; three uses)
  - `NOMAD_BENCH` (the `benchip` test parameter, NomadParty.h:315-317)
  - Arduino, ArduinoJson, ESPAsyncWebServer, `heap_caps_calloc`, `esp_random`, FreeRTOS mutex
- **What it allocates at register time:** `g_party = heap_caps_calloc(PARTY_MAX=4, sizeof(Party), MALLOC_CAP_SPIRAM)` (about 18 KB by its own comment) and the mutex `g_partyMx`. No task, no card files.
- **Routes (9):** POST `/api/party/create`, `/join`, `/sync`, `/item`, `/vote`, `/pick`, `/leave`, `/end`; GET `/api/party/state`. All are visitor-reachable. Host checks use the party token.
- **Unscoped names:** the anonymous enums `VOTE_*` and `MODE_MOST/RANDOM/RUNOFF`, plus `VOTE_MODES`. Nothing else uses them, so removing the header cannot break a later user.

### 3.2 `NomadZimServe.h` (875 lines) + `NomadZimCore.h` (988): REMOVE (guide 02)

- **Calls from the `.ino`:** only `nomadZimRegister(server)` at 8794 (inside `#ifndef NOMAD_NO_ZIMSERVE` and `if (!g_safeDeep)`).
- **Symbols it uses from outside itself:**

  | Symbol | Defined at | Used elsewhere after removal? |
  |---|---|---|
  | `sdMutex` | `.ino` | yes |
  | `NomadFile64` | NomadSD.h:34 | yes (Bench, Health, PageBody, ReadAhead) |
  | `RESPONSE_TRY_AGAIN` | library | yes (`.ino` 1140, 1149, 3779, 3834) |
  | `nomadCreateTask` | `.ino` 319 | yes |
  | `nomadFillStalled` | `.ino` 179 | yes (3779) |
  | `streamDmaFree` | `.ino` 569 | yes (3383, 3433, 8685, 8742) |
  | `g_benchBadRead` | `.ino` 176 | yes (3861); its comment "film and archive reads" needs rewording (part 1) |
  | `g_benchNoFillGuard` | `.ino` 96 | yes (3786) |
  | `nomadZimPartAdd`, `nomadZimPartsOk`, `NomadZimPartCheck`, `nomadZimPartName`, `NOMAD_ZIM_MAX_PARTS` | NomadGuard.h:473-529 | **no**: DEAD-AFTER, only ZimServe and `tools/guardtest/guardtest.cpp:43,481` use them (guide 02) |
  | `NOMAD_APP_NAME` | NomadBrand.h | yes |
  | WiFi `localIP`/`softAPIP` | core | yes |
  | `src/xz/xz.h`, `src/zstd/zstd.h` | src/ | **no**: only NomadZimServe.h and NomadZimCore.h include them (`grep -rl "xz.h\|zstd.h\|ZSTD_"`). Arduino compiles every `.c` under `src/` whether or not it is included, so leaving the folders costs build time but not flash (the linker drops them) |

- **What it allocates (all at register time, during `setup()`):**
  - the cluster arena, "claimed now, while PSRAM is in one piece": about 4.6 MB PSRAM on a 16 MB part (`g_slots = 48`)
  - `g_unpins` (PSRAM)
  - queues `g_q` (96 x Msg) and `g_uq` (192 x Msg) in PSRAM
  - `g_pol` (640 B PSRAM)
  - **two permanent tasks**: "zim" (12288 B stack, priority 3, core 1) and "unzip" (12288 B, priority 2, core 0), both via `nomadCreateTask` (PSRAM stacks)
  - a transient internal DMA buffer per read (`g_dma`)
- **Routes (3):** GET\|HEAD `/zimview/*`, OPTIONS `/zimview/*`, GET `/api/zimserve`.
- **Cross-header hook:** NomadGuardWeb.h:147-149. The front handler leaves OPTIONS on `/zimview/` to this route. After removal that exception is dead (edit in guide 02; harmless if left).
- **Effect of removing it:** about 4.6 MB more PSRAM free, and two fewer tasks. Nothing later in the boot relies on that PSRAM being taken. Nothing relies on the tasks.

### 3.3 `NomadChat.h` (390 lines): REMOVE (guide 03)

- **Calls from the `.ino`:** `nomadChatRegister(server)` at 8796 and `nomadChatTick()` at 9184 (`LOOP_AT(15)`).
- **Symbols it uses from outside itself:**
  - `checkAdminAuth` (for `/api/chat/clear`)
  - `sdMutex`, `SD_MMC`
  - `nomadNowMs`, `nomadClockFromPhone`, `nomadClockSave`, `g_clockQ`, `CLOCK_PHONE` (NomadClock.h and `.ino` 228)
  - `esp_random`, `heap_caps_*`
- **What it allocates and does at register time:**
  - `g_chatLock`, plus `g_chat = heap_caps_calloc(CHAT_KEEP=500, sizeof(ChatMsg), SPIRAM)`
  - **`chatLoad()` reads `/.chat/log.jsonl` from the card during `setup()`** and imports and deletes the old `/.chat/chat_<id>.json` files
  - the rate map `g_chatRate` (heap); message text is allocated in PSRAM per message
- **Runtime:** `nomadChatTick()` appends to `/.chat/log.jsonl` (and compacts it) from `loop()`.
- **Routes (3):** GET `/api/chat`, POST `/api/chat`, POST `/api/chat/clear` (admin). admin.js also calls `/api/chat` (shared touchpoint, guide 03).
- **Side effect that something kept used:** chat was one of two places a visitor's phone fed the device clock. `POST /api/chat` carries `t`, and `chat.html:99` posts `/api/clock`. The clock (`nomadNowMs`) is what **admin session expiry** runs on (NomadAuth.h:78, 253, 280, 321; NomadAuthCore.h:36).
  - After removal the clock is still fed at admin sign-in (NomadAuth.h:637), restored from `/config/clock.json` at boot (6839-6850), and saved every 10 minutes (8897-8900) and before restarts.
  - So auth keeps working. The clock is simply corrected less often. Not a brick. NomadClock.h:1-3 and 13 must be reworded (section 9).

### 3.4 Does any kept header after them use what they define?

No. `NomadCast.h` and `NomadCastCore.h` were checked for every identifier the three headers
define:
- `g_party`, `party*`, `PARTY_*`, `VOTE_*`, `MODE_*`
- `g_chat*`, `chat*`, `CHAT_*`
- the namespaces `zimsrv`/`nzim`, `nomadZim*`, `XZ_INTERNAL_CRC32`, `ZSTD_STATIC_LINKING_ONLY`

None appears. The `.ino` below 6564 uses none of them except the four calls listed.

Transitive includes were also checked: `<map>`, `<vector>`, `<algorithm>`, `<atomic>`,
`<memory>`, `<new>` and `<esp_random.h>` are all included earlier in the `.ino` (lines 38,
240-243, 502, 3271-3273) or by NomadAuth.h:41. Removing the three headers drops no include that
later code needs.

### 3.5 Kept headers in this block: section names found in them

| Header | Line | Text | Owner |
|---|---|---|---|
| NomadSupport.h | 37 | "no archives, no chat history" (safe-mode description) | guides 02, 03 |
| NomadSupport.h | 78-79 | `kLoopSteps[]` slot 15 = "chat" | this guide (F3), guide 03 |
| NomadUpdate.h | 24 | interface includes `/EmulatorJS` | guide 04 |
| NomadBench.h | 537, 937-944 | `/Files/z...` bench test folders | guide 06 (bench only) |
| NomadBench.h | 982 | "film and archive replies" | guide 02 (comment) |
| NomadPageBody.h | 13 | "The archive server reads the card the same way" | guide 02 (comment) |

---

## 4. Edits, with exact text

The order lets the tree build after each group. Edits marked "module" can be done or skipped
with their section.

**E1 (5835-5839) `triggerIndexingIfNeeded`.** Current:
```
  if (filePath.startsWith("/Shows/") || filePath.startsWith("/Music/") ||
      filePath.startsWith("/Movies/") || filePath.startsWith("/Books/") ||
      filePath.startsWith("/Gallery/") || filePath.startsWith("/Files/") ||
      filePath.startsWith("/Games/") || filePath.startsWith("/Cookbook/") ||
      filePath.startsWith("/Workshop/")) {
```
Replace with:
```
  if (filePath.startsWith("/Shows/") || filePath.startsWith("/Music/") ||
      filePath.startsWith("/Movies/") || filePath.startsWith("/Gallery/")) {
```
Per module: drop `/Books/` (05), `/Files/` (06), `/Games/` (04), `/Cookbook/`, `/Workshop/` (08).

**E2 (5851) `indexWorkerTask` buckets.** Current:
`const char *buckets[] = { "/Shows", "/Music", "/Movies", "/Books", "/Gallery", "/Files", "/Games", "/Cookbook", "/Workshop", "/", NULL };`

Replace with:
`const char *buckets[] = { "/Shows", "/Music", "/Movies", "/Gallery", "/", NULL };`

**Do not remove `"/"` or `NULL`.** `"/"` writes `root.index.ndjson` (buildBucketIndex, 2077-2078).
`bootCoordinatorTask` checks for that file at 6355-6356 and treats its absence as "never
indexed", so it would rebuild on every boot.

**E3 (6087) comment.** Replace with
`// Helper: is this request for a top-level bucket root? ("/", "/Shows", "/Music", "/Movies", "/Gallery")`.

**E4 (6180) `immediateEnqueueTopLevelTask` buckets.** Current:
`const char* buckets[] = { "Shows", "Music", "Movies", "Books", "Gallery", "Files", "Games", "Cookbook", "Workshop", NULL };`

Replace with:
`const char* buckets[] = { "Shows", "Music", "Movies", "Gallery", NULL };`

It must stay in step with E2 (minus `"/"`). If a folder is in E2 but missing here, it is
indexed twice. If it is missing from E2 but listed here, it is never indexed.

**E5 (6490) comment.** Current `// a whole-file reply's length is a size_t: a 4 GB file in /Files goes the way films do`.

Replace `in /Files` with `in a folder`.

**E6 (6525-6542) `nomadCacheFor`.**
- 6528-6529: replace `minutes; emulator cores and what people put in Gallery and Files keep a day.` with `minutes; what people put in Gallery keeps a day.`
- 6532: replace with `    if (path.startsWith("/Gallery/")) return "public, max-age=86400";` (module 04 removes `/EmulatorJS/`, module 06 removes `/Files/`).
- 6537-6538: replace with `        const bool ours = path.startsWith("/assets/") && path.startsWith("nomad-", nameAt);` (module 04 removes `mp-client.js`, module 02 removes `zim-frame.js`).

**E7 (6678) optional comment.** Replace `What an upload or a guest's save may still take` with
`What an upload or a save may still take`. Do this only once visitor `/save` is gone (E13).

**E8 (6704-6709) `nomadMakesRootFolder`.** Edit only if guide 04 deletes `isCommunityPath`
(NomadGuard.h:172-178). Then 6708 becomes `  return !SD_MMC.exists(root);` and comment 6701-6703
stays. If `isCommunityPath` is kept, leave this line as is.

**E9 (7281-7296) `/assets/*`.**
- 7283: change the example to `// e.g. "/assets/plyr.min.js"`.
- 7289-7290: replace with `      // No CORS header is sent, so no other site can read the card (plan 6.5 §4.3). OPTIONS is the front handler's.`
- 7292-7295 (when modules 05 and 02 are both done; pdf.worker is used by pdf.html and archive.html): replace with `      sendSdFile(request, url, assetMime, nomadCacheFor(url, assetMime));`.

**E10 (7334-7360) `kPageRoutes`.** Remove these 13 entries:
- `books` (05)
- `games` (04)
- `maps` (01)
- `archive` (02)
- `files` (06)
- `comic`, `comics` (05)
- `translate` (07)
- `chat` (03)
- `epub`, `pdf` (05)
- `cookbook`, `workshop` (08)

The result is:
```
        { "movies",      "/movies.html" },
        { "music",       "/music.html" },
        { "playlist",    "/playlist.html" },
        { "shows",       "/shows.html" },
        { "admin",       "/admin.html" },
        { "menu",        "/menu.html" },
        { "gallery",     "/gallery.html" },
        { "filebrowser", "/filebrowser.html" },
        { "songs",       "/songs.html" },
        { "queue",       "/queue.html" },
        // iframed by admin.html, without a route it fell to onNotFound
        { "theme-ui",    "/theme-customization-ui.html" },
```
Note: `watch.html`, `docview.html`, `maps-basic.html`, `Games/*.html` and `zim-sw.js` were
never in this table. They reach the browser through `onNotFound`'s file branch (any URL with a
dot). Taking a page out of this table **does not stop a copy left on an old card from being
served** (section 7).

**E11 (7388-7441) `onNotFound`.**
- Delete 7394-7399 (the `/Games/` gz-sibling branch) together with `nomadOnlyGzSibling` (6514-6523).
- Replace comment 7389-7393 with:
```
        // Direct links to big, seeked files go to the ranged handler: audio and video (DLNA,
        // Play on TV and external players link straight to them) and anything asked for by
        // byte range. Regex routes don't work in this build (ASYNCWEBSERVER_REGEX isn't
        // defined), so it's done here.
```
- 7403-7405: replace with `        if (isTimedMediaExtension(routeLower) || request->hasHeader("Range")) {`. Per module: drop `url.startsWith("/Books/")` (05), `url.startsWith("/Archive/")` (02), `routeLower.endsWith(".pmtiles") || (url.startsWith("/Maps/") && routeLower.endsWith(".bin"))` (01).
- 7411-7414: replace with:
```
        if (url.indexOf('.') > 0 || url.startsWith("/Gallery") || url.startsWith("/Movies") ||
            url.startsWith("/Music") || url.startsWith("/Shows")) {
```
- 7429-7433: replace with:
```
            // Gallery holds whatever people put there, in any case and in formats
            // getMimeType() doesn't list (.avif, .WEBP), so it uses the full table.
            // Otherwise those reach the browser as text/plain and download.
            const bool userBucket = filePath.startsWith("/Gallery/");
            String mime = userBucket ? mimeForPath(filePath) : getMimeType(filePath);
```
- 7434-7435: replace `(not the interface, the assets or the games` / `// shelf)` with `(not the interface or the assets)`. The `/EmulatorJS/` and `/Games/` exemptions themselves live in NomadGuard.h:417 (guide 04).

Safety: every non-root, non-`/assets/` HTML/SVG/XML file is still sandboxed by
`nomadDocNeedsSandbox`, so a `/Files/x.html` left on a card stays sandboxed.

**E12 (7456-7457).** Replace with
`    // /Gallery is served from onNotFound, don't use serveStatic for it:` (the second line is unchanged).

**E13 (7764-7782) `/save` visitor branch.**
- **When modules 04 (whiteboard) and 08 (cookbook) are both done**, replace the whole `if (!signedIn) { ... }` block with:
```
  if (!signedIn) {
    // visitors /save nothing: the Games whiteboard and Cookbook recipes were the only visitor saves
    return request->send(401, "text/plain", "Admin login required");
  }
```
  Do not simply delete the block. Until NomadGuard.h is edited too, the guard still lets a visitor write `/.whiteboard/wb_*.json` or recipes. Without this block those writes would have no size cap, would not keep the config writer's reserve (`uxQueueSpacesAvailable(cfgWriteQueue) < 3`), and would not respect the board limit, so a visitor could starve settings saves.
- **If only 04 is done:** delete 7772-7773 (comment), 7777-7778 (`boardFull`), and 7781. Keep the rest; `nomadVisitorSaveMax` then allows only recipes.
- **If only 08 is done:** leave the block. `nomadVisitorSaveMax` (NomadGuard.h:360-364) loses its recipe line in guide 08.

**E14 (8293-8375) `/api/index` comments.**
- 8301: `/Books` becomes `/Gallery`.
- 8305: `"/Books/SeriesName"` becomes `"/Shows/SeriesName"`.
- 8358: `(/Archive, /config, dot folders)`. Edit only if guide 02 removes `/Archive` from `shouldSkipIndexingPath` (876). This guide recommends keeping that skip (section 7), and then 8358 stays.

**E15 (8520-8523) `/api/reindex`.** Delete:
```
    } else if(p == "/Books"){
      buildBucketIndex("/Books", true);
    } else if(p.startsWith("/Books/")){
      buildBucketIndex("/Books", true);
```
The `else` that follows then handles any path. Keep the remaining branches (`"/"`, `/Shows`,
`/Music*`, `/Shows/*`).

**E16 (8798-8807) POST `/api/clock`.** Delete it (its only caller, `chat.html:99`, goes with
guide 03). Keep GET `/api/clock` (8808-8814). Update NomadClock.h:1-3 ("the time of day for the
chat page... Only chat uses it") to "the time of day for admin sessions and logs, taken from the
admin's phone at sign-in". Delete the POST line, NomadClock.h:13.

Alternative if the owner wants visitors to keep correcting the clock: keep the route and change
comment 8798 to `// a page's own time, once a visit; anyone may send it, NomadClock.h decides`.

**Removals (no replacement text), grouped by module:**
- Archive (02): 6562; 7266-7270; 8793-8795.
- Watch Together (03, "watch"): 6561; 8791.
- Chat (03): 6563; 8796; 9184 (delete the whole line `LOOP_AT(15); nomadChatTick();   // ...`).
- Games (04):
  - 6514-6523; 6710-6728; 6922-6930; 7271; 7274-7280; 7394-7399
  - the global `gameMutex` (790) and every MP user (4354 to 4615) go in the same step (part 1, guide 11/04). Removing only one side breaks the compile.
- Books (05): 7084; 7097-7098; 8621-8622.
- Maps (01): 7272-7273.
- Menu tiles (01, 02, 04, 07, 08 together): 7803-7804 and 9185, **in one commit with part 1's 4264-4345** (`MENU_*`, `menuDirHas`, `menuTranslatePacks`, `g_menuJson`, `g_menuAt`, `g_menuLock`, `menuFeaturesRefresh`, `nomadMenuTick`, `handleMenuFeatures`) **and menu.html's `probeMenu` / `bootMenuFeatures` (menu.html:1465-1500)**.
  - If menu.html keeps calling `/api/menu`, a missing route falls to `onNotFound`, which serves `index.html` with status 200 (no dot in the URL). `JSON.parse` then throws and `probeMenu` returns `null`, which is harmless.
  - Do not keep any part of the firmware side on its own.

`tools/webtest/run.sh:29` fails the build if any route is left with an empty request lambda
`[](AsyncWebServerRequest *r) {}`. None of the edits above creates one. Don't "stub out" a
route that way.

---

## 5. Shared touchpoints: the request filter, the guard and write rules

**Front handler** (`NomadFrontHandler`, NomadGuardWeb.h:143-179), installed first at 7088. It
applies to every request:
- foreign Host: 302 for GET/HEAD, 421 otherwise;
- OPTIONS: 204 with Allow only, **except `/zimview/`** (NomadGuardWeb.h:149; guide 02 removes the exception);
- cross-site writes: 403.

`g_nomadPreflightHook` belongs to Cast (kept).

**Guard middleware** (`nomadGuardMiddleware`, NomadGuardWeb.h:187-228):
- Read block on `/config` for the URL and for the path parameters `path`, `dir`, `file`, `filename`, `oldname`, `newname`, `dirname` (NomadGuardWeb.h:68-70).
- The cross-site check.
- Write verdicts for the routes in `kNomadWriteRoutes` (NomadGuardWeb.h:80-86): `/delete` (`filename`, `NV_DELETE`), `/rename` (`oldname`/`newname`, `NV_RENAME`), `/mkdir` (`dirname`, `NV_MKDIR`), `/save` (`filename`, `NV_SAVE`), `/upload-cancel` (`path`, `NV_CREATE`). All are kept routes; no entry is removed.

**Uploads** bypass middleware for their chunks and call `nomadUploadAllowed`
(NomadGuardWeb.h:233-246) from `nomadUploadTarget` (6750), `/upload-status` (7464) and
`/upload-cancel` (7488).

**Size limits** (`NomadLimitHandler`, NomadLimit.h:15-34), added at 7096:
- more than 64 parameters: 413
- `/api/update/stage` and `/api/firmware/stage` raw octet-stream: unlimited (streamed)
- `/upload` multipart: unlimited
- `/api/update/manifest`: 384 KB
- `/save`: 256 KB
- everything else: 16 KB

No route name of a removed section appears. Note that `/save`'s 256 KB limit was sized for
whiteboard layers and recipes. After E13 only the admin uses `/save` (theme-manager.js:138,
nomad-files.js:304), so 256 KB can stay.

**Who can write what** (`nomadWriteVerdict`, NomadGuard.h:380-406, and `nomadVisitorPage`,
NomadGuard.h:303-309; edited by guides 04, 06, 08). Today, visitor-offered pages are:
- `gallery`: add only, behind the uploads switch
- `files`: add only (06)
- `cookbook`: add, save and delete recipes (08)
- `games`: `/.whiteboard` mkdir, plus save/delete of layers, behind the Games page switch (04)

After removal only `gallery` (`NV_CREATE`) remains. The switch hook is `visitorPageOn`
(`.ino` 2498-2503, part 1), whose `"games"` special case (2501) goes with guide 04.

Admin-only callers are reached through the same routes:
- `/delete`, `/rename`, `/mkdir`, `/save`: from `assets/nomad-files.js:267-304` (admin file browser), `admin.js:1765`, `theme-manager.js:136-138` (admin headers)
- `/upload`: from `nomad-utils.js:1288`, used by `gallery.html:268` (visitor, kept) and by the admin pages

Visitor callers that disappear:
- `Games/Whiteboard.html:306, 359, 363, 487`
- `cookbook.html:1419, 1463`
- `chat.html:396, 401`

**Sandbox CSP for user files** (`nomadDocNeedsSandbox`, NomadGuard.h:414-418, called at
7439): trusted prefixes `/assets/`, `/EmulatorJS/`, `/Games/`. Guide 04 removes the last two.

**Registries in this half that other sections also sit in:**

| Registry | Lines |
|---|---|
| Bucket lists | 5835-5839, 5851, 6180 |
| Cache policy | 6532, 6538 |
| Include block | 6561-6563 |
| Page route table | 7334-7360 |
| Catch-all prefix lists | 7403-7405, 7411-7414, 7432 |
| Register calls | 8791-8796 |
| `loop()` ticks | 9184-9185 |
| Reindex dispatcher | 8509-8527 |
| Menu tiles route | 7804 |

Registries outside this half that this half depends on:
- `kMenuPages`/`kMenuPageNames`/`pageIndexForFile` (part 1, 2470-2538), used by `sendSdFile` 6463-6465
- `shouldSkipIndexingPath` (876)
- the `SK_*` kinds (NomadStatus.h:31-34; NomadStatus.cpp:62-80, 172-182)
- `kLoopSteps` (NomadSupport.h:78-79)

---

## 6. Firmware impact

### 6.1 Boot sequence (`setup()`), step by step

| # | Lines | Step | Allocates | Verdict |
|---|---|---|---|---|
| B1 | 6763 | `g_bootPowerOn` from reset reason | | KEEP |
| B2 | 6764-6765 | `Serial.begin`, 100 ms | | KEEP |
| B3 | 6766 | `nomadFirmwareBoot()` (new image proving itself / rollback) | | KEEP |
| B4 | 6767 | `nomadSafeBoot()` (crash counting, safe mode, stored crash, reads `g_runLoopAt` into `kLoopSteps`) | | KEEP |
| B5 | 6768-6786 | Banner, reset reason, `pinMode(BOOT)` | | KEEP |
| B6 | 6788-6805 | USB mode: `clear_boot_mode` (NVS `boot/mode`), `btStop`, `usb_setup`, screen, ui, `mainInit`, `statusInit`, `usb_loop` forever | | KEEP |
| B7 | 6808-6817 | `screenBegin`, `ui_init`, `mainInit`, `statusInit`, Starting 5% | LVGL objects | KEEP |
| B8 | 6823-6838 | `SD_MMC.setPins`, `mountSDCard`; `sdBootHalt` on failure | | KEEP |
| B9 | 6839-6850 | Clock from `/config/clock.json`, `nomadClockBoot` | transient JsonDocument | KEEP |
| B10 | 6851-6855 | Starting 25%, log, `refreshCachedTotalsFromStat()` (sdMutex still NULL) | | KEEP |
| B11 | 6859-6869 | `updateSDStatus`; `indexQueue` | 16 x ptr (internal) | KEEP |
| B12 | 6871-6890 | `lvglQueue`; `lvglMutex` (recursive); `g_taskReapQueue`; `webLogMutex` | 4 x `LvglMsg` (PSRAM, internal fallback); 8 x handle | KEEP |
| B13 | 6893-6921 | `sdMutex`, `indexBuildMutex`, `streamingFilesMutex`, `indexingPathMutex` | | KEEP |
| B14 | 6923-6930 | `gameMutex` | | **REMOVE:games** (nothing later relies on it except MP handlers) |
| B15 | 6933-6943 | `uiCfgMutex`, `cfgWriteQueue`, `cfgPendingMutex`, task "CfgWriter" | 8 x ptr; 6 KB stack (PSRAM) | KEEP |
| B16 | 6945-6955 | `nomadUpdateRecover`; restore `/.system-ui.json`, `/config/usage.json`, `/config/sessions.json`; `nomadPartsBoot` (`g_partsLock`); `g_deleteQueue` + "DeleteWorker"; `loadUiConfigFromSD`; `nomadUsageLoad` | 4 x ptr; 8 KB stack; 24 KB transient JSON; `g_useTop` PSRAM | KEEP. Note `nomadUsageLoad` reads `pages[]` by `kMenuPages` position (F1) |
| B17 | 6957-6982 | `loadSettings`, `nomadStaBoot` (NVS `nomadsec`), `nomadAdminBoot`, reset-admin build flag, `nomadAuthLoad`, scrub, `settingsReady = true` | | KEEP |
| B18 | 6984-7004 | `startNetwork()` (B18a below), `applyRGBSettings`, flip, SSID label, `mainApplyQr`, `nomadApplySetupScreen` | | KEEP |
| B18a | 5672-5779 | Hotspot-once / STA-once flags (RTC, NVS `boot/sta_once`); admin-password gate; STA join, or AP + DHCP + HT20 + bench radio + DNS option + catch-all DNS + deferred DNS start; mDNS; DLNA enable/network/restart; low-power TX | | KEEP |
| B19 | 7005-7055 | Boot reindex: `/generate_once.flag`, NVS `boot/needs_reindex`; sets `requestIndexing`, `bootReindexQueued`, `g_usbReindexOwed`; removes `/boot_done.flag` | | KEEP |
| B20 | 7060-7075 | `loadSdUsageFromFile`, `loadSdBreakdownFromFile`, backlight, `updateSDBAR`; task "StorageMonitor" | 4 KB stack, priority 1, core 0 | KEEP |
| B21 | 7077-7082 | `NOMAD_ROUTES_PSRAM` (default 0) | | KEEP |
| B22 | 7088-8814 | Route registration, in order: guard, limit, OPDS, DLNA, LED, `/sdinfo`, netdiag, breakdown, generate-media, manifests, MP, assets, captive probes, `/listfiles`, page routes, `onNotFound`, upload trio, `/mkdir`, `/media`, `/rename`, `/delete`, `/connector`, `/save`, **`g_menuLock` creation (7803)** + `/api/menu`, ui-config, settings, auth, wifi-mode, wifi-scan, status, logs, brightness, power, temp, index, reindex, sd totals/scan, tasks, health, performance, flash/USB, card-lost middleware, send gate, the module registers (**Party PSRAM; Zim 4.6 MB PSRAM + "zim"/"unzip" tasks; Chat PSRAM + `/.chat` read**), Cast, clock | Route objects (internal or PSRAM per B21) | Mixed, per section 2 |
| B23 | 8815-8832 | Extmem back to default; Starting 90%; `server.begin`; `g_webServerUp`; deferred `nomadDnsStart`; `nomadFirmwareServerUp`; fade; notices; spinner hidden; `updateToggleStatus` | | KEEP |
| B24 | 8836-8865 | Task "StreamingTask" (LVGL pump + rainbow, 10 ms) | 8 KB **internal** stack (`xTaskCreatePinnedToCore`), priority 2, core 1 | KEEP |
| B25 | 8868-8975 | Task "UiTask" (`g_uiTaskUp`) | 8 KB internal stack, priority 1, core 1 | KEEP |
| B26 | 8980-8991 | Task "IndexWorker" (`indexWorkerTaskHandle`) | 16 KB (PSRAM), priority 2, core 0 | KEEP |
| B27 | 8993-9025 | Logs, core dump summary | transient malloc | KEEP |
| B28 | 9028-9034 | Task "BootCoord"; task "IndexSweep" (`nomadIndexSweepTask`, not in safe mode) | 8 KB each, priority 1, core 1 | KEEP |
| B29 | 9035 | `nomadHeartStart(g_uiTaskUp)`: esp_timer "heart", 5 s, restarts after 90 s without a loop/UI beat | | KEEP |

**Init side effects something later relies on (checked):**
- `g_menuLock` (7803) is relied on by `nomadMenuTick` (9185) and `handleMenuFeatures` (4339), both through `xSemaphoreTake(g_menuLock, portMAX_DELAY)` with no null check (4317, 4339). Remove all three or none (F2).
- `gameMutex` (6923) is relied on only by MP handlers (4354 to 4615), which go with it.
- `nomadZimRegister` claims PSRAM and starts tasks; nothing else reads `zimsrv::*`.
- `nomadChatRegister` reads `/.chat` and sets `g_chatEpoch`; nothing else reads them.
- `nomadPartyRegister` allocates `g_party`; nothing else reads it.
- The clock is no longer fed by visitor phones (3.3); auth still works.
- The `"/"` bucket writes `root.index.ndjson`, which BootCoord relies on (6355). E2 keeps it.

### 6.2 Periodic work

**`loop()` (9039-9189)**, `LOOP_AT` steps:
- (1) `nomadFirmwareTick`, (2) `nomadSafeTick`, (3) `nomadUsageTick`, (4) `benchSerialTick` (bench builds only)
- flash mode; post-USB reindex flag clear; BOOT button state machine; WiFi Mode lost for 3 minutes; power actions; deferred WiFi Mode restart; LVGL fallback (only if StreamingTask failed); stale scan cleanup after 30 s
- (11) `nomadCardTick` (card loss/recovery); card-lost early return
- (12) `checkStreamingTimeout` every 2 s
- (13) `dlnaTick`, (14) `nomadReapTasks`
- **(15) `nomadChatTick`: REMOVE:chat**
- **(16) `nomadMenuTick`: REMOVE (menu module)**
- (17) `delay(10)`

No watchdog feeding happens inside the removed steps (the heartbeat is stamped once at 9040).

**Tasks** (name, stack, priority, core, where created):

| Task | Stack | Priority | Core | Created at | Verdict |
|---|---|---|---|---|---|
| CfgWriter | 6 KB PSRAM | 1 | 1 | 6938 | KEEP |
| DeleteWorker | 8 KB PSRAM | 1 | 1 | 6952 | KEEP |
| StorageMonitor | 4 KB PSRAM | 1 | 0 | 7075, 6255 | KEEP |
| ImmediateEnq | 12 KB | 1 | 1 | 7247 | KEEP |
| ReindexTask | 12 KB | 1 | 1 | 8540 | KEEP |
| ManualSDScan | 20 KB | 1 | 1 | 8614 | KEEP |
| StreamingTask | 8 KB internal | 2 | 1 | 8858 | KEEP |
| UiTask | 8 KB internal | 1 | 1 | 8969 | KEEP |
| IndexWorker | 16 KB | 2 | 0 | 8982, 6242 | KEEP |
| BootCoord | 8 KB | 1 | 1 | 9028 | KEEP |
| IncScanBoot | 12 KB | 1 | 1 | 6380 | KEEP |
| IndexSweep | 8 KB | 1 | 1 | 9034 | KEEP |
| zim | 12288 | 3 | 1 | NomadZimServe.h:831 | **REMOVE:archive** |
| unzip | 12288 | 2 | 0 | NomadZimServe.h:832 | **REMOVE:archive** |

The kept per-task loops:
- UiTask (8873-8967): toggles every 2 s, temperature every 12 s, SDBAR every 500 ms, `lvglDrainQueue`, clock save every 10 minutes, card-full flag, notice expiry, STA IP follow + `dlnaSetNetwork`, QR redraw, `nomadSetupExpireTick`, setup screen, firmware progress, `updateClientCount`, 200 ms sleep.
- StreamingTask: rotation, `lv_timer_handler`, rainbow, every 10 ms.
- IndexWorker: full scan, then queue drain, sleeping 500 ms (2 s while streaming).
- StorageMonitor: `refreshCachedTotalsFromStat` every 10 s (30 s while streaming).

None names a removed section except IndexWorker's `buckets[]` (E2).

**Timers:** esp_timer "heart" (NomadSupport.h:95-103), kept.

**Queues:**
- `indexQueue` (16), `lvglQueue` (4, PSRAM), `g_taskReapQueue` (8), `cfgWriteQueue` (8), `g_deleteQueue` (4): KEEP
- zim `g_q` (96) and `g_uq` (192): REMOVE

**Mutexes:**
- `lvglMutex`, `webLogMutex`, `sdMutex`, `indexBuildMutex`, `streamingFilesMutex`, `indexingPathMutex`, `uiCfgMutex`, `cfgPendingMutex`, `g_partsLock`, `g_breakdownMutex`: KEEP
- `gameMutex`: REMOVE:games
- `g_menuLock`: REMOVE (menu)
- `g_partyMx`: REMOVE:watch
- `g_chatLock`: REMOVE:chat

### 6.3 REMOVE and DEAD-AFTER items: every use across the firmware folder

Search: `grep -n "\b<sym>\b" firmware/JcorpNomadProject/*.h *.cpp *.ino`.

| Symbol | Definition | All uses |
|---|---|---|
| `nomadOnlyGzSibling` | `.ino` 6518 | `.ino` 7396 only |
| `nomadWhiteboardLayers` | `.ino` 6714 | `.ino` 7778 only |
| `gameMutex` | `.ino` 790 | `.ino` 4354, 4407, 4438, 4459, 4474, 4482, 4488, 4498, 4523, 4531, 4538, 4557, 4566, 4571, 4581, 4595, 4602, 4615 (part 1, MP), 6923-6928 |
| `handleOPDSRoot` / `handleOPDSBooks` | `.ino` 3085 / 3117-3118 | 7097 / 7098 |
| `handleArchiveList` | `.ino` 4059 (also 4162) | 7270 |
| `handleGamesList` | 4163 | 7271 |
| `handleMapsList` | 4347 | 7272 |
| `handleMpCreate/Join/Move/State` | 4398/4468/4513/4589 | 7277-7280 |
| `handleMenuFeatures` | 4332 | 7804 |
| `nomadMenuTick` | 4324 | 9185 |
| `g_menuLock` | 4303 | 4317, 4320, 4339, 4341, 7803 |
| `nomadPartyRegister` | NomadParty.h:490 | `.ino` 8791 |
| `nomadZimRegister` | NomadZimServe.h | `.ino` 8794 |
| `nomadChatRegister` / `nomadChatTick` | NomadChat.h | `.ino` 8796 / 9184 |
| `NOMAD_NO_ZIMSERVE` | (nowhere) | `.ino` 8793 only; repo-wide `git grep`: only this line |
| POST `/api/clock` | `.ino` 8799 | callers: `SD_Card_Template/chat.html:99` only (`git grep "api/clock"`) |
| `nomadIsWhiteboardLayer`, `nomadVisitorSaveMax`, `NOMAD_WB_MAX_LAYERS` | NomadGuard.h:345, 360, 298 | `.ino` 7768, 7773, 7777, 7778, plus NomadGuard.h internals (guide 04/08 edits) |
| `isCommunityPath` | NomadGuard.h:175 | `.ino` 6708 (E8) |
| `nomadDocNeedsSandbox` | NomadGuard.h:414 | `.ino` 7439 (kept; guide 04 edits its body) |
| `isTimedMediaExtension` | `.ino` 1382 | 3358, 3602, 7404 (kept) |
| `mimeForPath` | 6410 | 7291, 7397 (removed with E11), 7433 (kept) |
| `getMimeType` | 6436 | 6545, 7433 (kept) |

### 6.4 Every `#include` in this half

| Line | Header | Verdict |
|---|---|---|
| 6458 | NomadPageBody.h | KEEP |
| 6554 | NomadBench.h (under `NOMAD_BENCH`) | KEEP |
| 6556 | NomadUpdate.h | KEEP |
| 6557 | NomadHealth.h | KEEP |
| 6558 | NomadStorageHealth.h | KEEP |
| 6559 | NomadFirmware.h | KEEP |
| 6560 | NomadSupport.h | KEEP |
| 6561 | NomadParty.h | REMOVE:watch |
| 6562 | NomadZimServe.h | REMOVE:archive |
| 6563 | NomadChat.h | REMOVE:chat |
| 6564 | NomadCast.h | KEEP |

### 6.5 Globals and buffers defined in this half

| Line | Name | Type / size | Where it lives | Verdict |
|---|---|---|---|---|
| 4781 | `g_deleteQueue` | QueueHandle_t (4 x ptr) | heap | KEEP |
| 5093 | `g_lastBreakdown` | `std::map<String,BreakdownStats>` (at most 48 saved) | heap | KEEP |
| 5095 | `g_breakdownMutex` | mutex, lazy | heap | KEEP |
| 5101-5102 | `SD_BREAKDOWN_FILE`, `SD_BREAKDOWN_MAX_ENTRIES=48` | const | flash | KEEP |
| 5454, 5457 | `MDNS_HOSTNAME`, `UNICAST_HOSTNAME` | const char* | flash | KEEP |
| 5462-5464 | `g_mdnsRunning`, `g_dnsOffered`, `g_captivePortalUri` | static bool | .bss | KEEP |
| 5655-5660 | `g_webServerUp`, `g_dnsWaitsForServer`, `g_wifiScanAt` (volatile u32), `g_uiTaskUp` | static | .bss | KEEP |
| 5663-5664 | `HOTSPOT_ONCE_MAGIC`, `g_hotspotOnce` | const / `RTC_NOINIT_ATTR u32` | RTC memory | KEEP |
| 6582-6586 | `NomadPart`, `g_parts` (vector, at most 64), `g_partsLock`, `NOMAD_PARTS_PATH`, `g_partsRemovedAtBoot` | | heap / .bss | KEEP |
| 6649-6656 | `NomadUpload`, `g_uploads` | std::map | heap | KEEP |
| 7314-7323 | `kProbePaths[8]` (function-static const) | | flash | KEEP |
| 7334-7360 | `kPageRoutes[24]` becomes `[11]` | | flash | EDIT |
| 8980 | `indexWorkerStarted` (function-static bool) | | .bss | KEEP |

Function-local statics: 4922, 4944 (log throttles); 4990-4992 (exFAT cache); 6291
(`lastCleanup`); 8898, 8903, 8914, 8945 (UiTask); 9084 `btn`, 9111 `lostSince` (`loop()`).

Stack buffers worth knowing:
- `scanSDCardUsage` holds `seenOrder[SK_COUNT]` and `byKind[SK_COUNT]` (13 x 8 B) on the 20 KB ManualSDScan stack.
- `char where[48]` (5940, 6059), `reindexWhere[48]` (8505), `body[128]` (7475), `b[112]` (8810), `esc[2*sizeof(LogEntry.message)]` (8228).

Transient JSON documents: 256 B (4913, 4960, 5352); breakdown sized by entry count (5120, 7195);
s.length()+512 (5165); 24 KB (6631); 4096 (8120); 512 static (7855, 7900, 7998, 8033); 384
static (8147, 8162); 192, 160, 128, 64 static. **None is sized by a section count.**

### 6.6 MIME mappings and extension lists

**`mimeForPath` (6410-6433)** entries: `.html .css .js .mjs .json .wasm .svg .png .jpg/.jpeg
.gif .webp .avif .bmp .ico .map .woff2 .woff .ttf`, with octet-stream as the fallback.

**`getMimeType` (6436-6452)** entries: `.html .js .mjs .wasm .css .json .map .svg .png
.jpg/.jpeg .gif .webp .ico .ndjson`, with octet-stream as the fallback.

| Entry | Needed by (tracked files: `git ls-files SD_Card_Template \| grep -i "\.<ext>$"`) | Verdict |
|---|---|---|
| `.wasm` (6418, 6440) | 1 file, `SD_Card_Template/EmulatorJS/data/...` (games) | DEAD-AFTER once guide 04 lands. Harmless to keep; remove only if the owner wants it gone |
| `.mjs` (6416, 6439) | 3 files, all `SD_Card_Template/assets/maps/` (maps). The `/assets/foliate/vendor/pdf.mjs` in comment 7283 does not exist | DEAD-AFTER once guide 01 lands. Same advice |
| `.avif .bmp .webp .gif .png .jpg` | Gallery (people's photos), posters, covers | KEEP |
| `.ico` | `favicon.ico` | KEEP |
| `.svg` | `assets/plyr.svg`, themes | KEEP |
| `.woff2 .woff .ttf` | no tracked file; Appearance/themes may load fonts | KEEP |
| `.map` | source maps; none tracked | KEEP (harmless) |
| `.ndjson` | the index files served through `nomadSendCardFile` | KEEP |
| `.html .css .js .json` | interface | KEEP |

Other extension lists:
- `isTimedMediaExtension` (part 1, 1382-1394) routes `.mp4 .m4v .mov .mkv .webm .ts .m2ts .avi .mp3 .m4a .flac .wav .ogg .opus .aac` to the range handler (7404). All media, KEEP.
- The removed `onNotFound` checks `.pmtiles` and `/Maps/*.bin` (maps) and `.gz` ROM siblings (games).
- `isMediaFile` (part 1, 1370-1371) holds book extensions; that is guide 05 / part 1.

### 6.7 Settings keys, NVS keys and card paths touched by this half

**Settings (`settings.*`)**, all KEEP; no key names a removed section:
- read: `rgbMode`, `rgbColor`, `staSSID`, `staPassword`, `staPersist`, `wifiSSID`, `wifiPassword`, `wifiPwNotice`, `dnsCatchAll`, `flipScreen`, `autoGenerateMedia`, `brightness`, `adminPassword`, `screenQr`, `dlnaEnabled`, `dlnaSta`, `castEnabled`, `castHost`
- written by POST `/settings`, POST `/api/wifi-mode` and `/brightness`

**NVS** (indirect, through helpers):
- `boot/mode` (USB mode; `get_boot_mode`/`set_boot_mode`/`clear_boot_mode`, 6788-6789 and 9148)
- `boot/needs_reindex` (7008, 7049, 9072)
- `boot/sta_once` (5622, 5673, 5684, 5708, 8006, 8076, 8089)
- `nomadsec`: `sta_ssid`, `sta_pass`, `sta_auto`, `v`, `adm_rec`, `adm_v` (`nomadStaBoot`/`Save`/`Forget`, `nomadAdminBoot`, 6959-6960, 5623, 8077, 8090)

All KEEP.

**RTC memory:** `g_hotspotOnce` (5664), plus `g_runLoopAt` and `g_runGrowWrite` written here (7616-7618) and defined in NomadSupport.h.

**Card paths read or written in this half:**

| Path | Lines | Verdict |
|---|---|---|
| `/.system-index/sd_usage.json` (+ `.tmp`) | 4912-4978 | KEEP |
| `/.system-index/sd_breakdown.json` (+ `.tmp`) | 5101-5185 | KEEP |
| `/.system-index/*.index.ndjson`, `*.nested.ndjson` | 4722, 4814, 6129-6131, 6355, 8303-8310, 8386-8393 | KEEP |
| `/.system-index/upload-parts.json` | 6585 | KEEP |
| `/media.json` (legacy) | 6343-6346 | KEEP |
| `/config/clock.json` | 6842 | KEEP |
| `/config/sessions.json` | 6970 | KEEP |
| `/.system-ui.json`, `/config/usage.json`, `/config/sessions.json` (restore) | 6946-6948 | KEEP |
| `/generate_once.flag` | 7007, 7032-7033, 7044-7045, 7255-7256 | KEEP |
| `/boot_done.flag` | 7055 | KEEP |
| `/appleindex.html`, `/index.html` | 7302, 7307, 7325, 7447, 7453 | KEEP |
| `/.whiteboard` | 6715 | **REMOVE:games** |
| `/.chat/log.jsonl`, `/.chat/chat_*.json` (via NomadChat.h) | | **REMOVE:chat** |
| `/Archive/.nomad-zim/manifest.json` and `/Archive/*.zim*` (via NomadZimServe.h) | | **REMOVE:archive** |

### 6.8 Every HTTP route in this half

**Direct registrations: 113.**

| Lines | Method | Path | Handler | Auth | Verdict |
|---|---|---|---|---|---|
| 7097 | GET | /opds/root.xml | handleOPDSRoot | none | REMOVE:books |
| 7098 | GET | /opds/books.xml | handleOPDSBooks | none | REMOVE:books |
| 7104 | POST | /led/onoff | lambda (body) | admin | KEEP |
| 7121 | POST | /led/rainbow | lambda | admin | KEEP |
| 7128 | POST | /led/color | lambda (body) | admin | KEEP |
| 7157 | GET | /sdinfo | handleSDInfo | none | KEEP |
| 7163 | GET | /api/netdiag | lambda | none | KEEP |
| 7191 | GET | /api/sd-breakdown | lambda | none | KEEP |
| 7211 | POST | /generate-media | lambda | admin | KEEP |
| 7270 | GET | /api/archive-list | handleArchiveList | none | REMOVE:archive |
| 7271 | GET | /api/games-list | handleGamesList | none | REMOVE:games |
| 7272 | GET | /api/maps-list | handleMapsList | none | REMOVE:maps |
| 7277 | POST | /api/mp/create | handleMpCreate | none | REMOVE:games |
| 7278 | POST | /api/mp/join | handleMpJoin | none | REMOVE:games |
| 7279 | POST | /api/mp/move | handleMpMove | none | REMOVE:games |
| 7280 | GET | /api/mp/state | handleMpState | none | REMOVE:games |
| 7282 | GET | /assets/* | lambda → sendSdFile | none | EDIT |
| 7300 | GET | /hotspot-detect.html | lambda | none | KEEP |
| 7305 | GET | /generate_204 | lambda | none | KEEP |
| 7326 | GET | 8 probe paths: /connecttest.txt, /ncsi.txt, /success.txt, /canonical.html, /check_network_status.txt, /static/hotspot.txt, /kindle-wifi/wifistub.html, /library/test/success.html | lambda | none | KEEP (8) |
| 7331 | GET | /listfiles | handleListFiles | none | KEEP |
| 7371-7372 | GET | `/x.html` + `/x` for 24 pages | serveProtectedFile (admin goes to /setup if unclaimed) | none | 22 KEEP (movies, music, playlist, shows, admin, menu, gallery, filebrowser, songs, queue, theme-ui); 26 REMOVE (books 05; games 04; maps 01; archive 02; files 06; comic, comics 05; translate 07; chat 03; epub, pdf 05; cookbook, workshop 08) |
| 7376 | any | onNotFound | lambda | none | EDIT (branches below) |
| 7460 | GET | /upload-status | lambda | guard (`nomadUploadAllowed`) | KEEP |
| 7484 | POST | /upload-cancel | lambda | guard | KEEP |
| 7503 | POST | /upload | lambda + upload callback | guard + root/config checks | KEEP |
| 7679 | POST | /mkdir | lambda | guard (`NV_MKDIR`) | KEEP |
| 7738 | GET\|HEAD | /media | handleRangeRequest | download switch (part 1) | KEEP |
| 7739 | POST | /rename | handleRename | guard (`NV_RENAME`) | KEEP |
| 7740 | POST | /delete | handleDelete | guard (`NV_DELETE`) | KEEP |
| 7741 | POST | /connector | handleConnector | none | KEEP (already dead) |
| 7746 | POST | /save | lambda | guard (`NV_SAVE`) + visitor branch | EDIT |
| 7804 | GET | /api/menu | handleMenuFeatures | none | REMOVE (menu, six sections) |
| 7805 | GET | /api/ui-config | lambda | none | KEEP |
| 7816 | POST | /api/ui-config | lambda | admin | KEEP |
| 7854 | GET | /settings | lambda | none (secrets masked) | KEEP |
| 7892 | POST | /settings | lambda | admin (+ confirm) | KEEP |
| 7996 | GET | /api/wifi-mode | lambda | admin | KEEP |
| 8025 | POST | /api/wifi-mode | lambda | admin + confirm | KEEP |
| 8106 | GET | /api/wifi-scan | lambda | admin | KEEP |
| 8145 | GET | /admin-status | lambda | none (masked) | KEEP |
| 8161 | GET | /scan-status | lambda | none | KEEP |
| 8217 | GET | /console-logs | lambda | admin | KEEP |
| 8246 | POST | /brightness | lambda | admin | KEEP |
| 8274 | POST | /shutdown | lambda | admin | KEEP |
| 8282 | POST | /restart | lambda | admin | KEEP |
| 8289 | GET | /cpu-temp | lambda | none | KEEP |
| 8294 | GET | /api/index | lambda | none | EDIT (comments) |
| 8377 | GET | /api/index-nested | lambda | none | KEEP |
| 8462 | POST | /api/reindex | lambda | admin | EDIT |
| 8554 | POST | /api/sd-refresh-totals | lambda | admin | KEEP |
| 8575 | POST | /api/sd-scan | lambda | admin | KEEP |
| 8624 | POST | /api/tasks | lambda | admin | KEEP |
| 8654 | GET | /api/health | lambda | none | KEEP |
| 8719 | GET | /api/performance | lambda | none | KEEP |
| 8757 | POST | /flash-mode | lambda | admin | KEEP |
| 8763 | POST | /enterUsb | lambda | admin | KEEP |
| 8799 | POST | /api/clock | lambda | none | DEAD-AFTER |
| 8808 | GET | /api/clock | lambda | none | KEEP |

**Handlers and middleware (not routes):**
- 7088 front handler + guard middleware (KEEP; edits in headers)
- 7096 `NomadLimitHandler` (KEEP)
- 8773 card-lost middleware (KEEP; exempts `/api/health` and `/bench/`)

**Hand-matched branches inside `onNotFound` (7376-7455):**

| Lines | Matches | Action | Verdict |
|---|---|---|---|
| 7384-7387 | UA contains WAChat/WhatsApp | 204 | KEEP |
| 7396-7399 | `/Games/*` (not `.gz`) with only a `.gz` sibling | gzip send | REMOVE:games |
| 7403 | `/Books/*` | range handler | REMOVE:books |
| 7403 | `/Archive/*` | range handler | REMOVE:archive |
| 7404 | timed media extension, or a `Range` header | range handler | KEEP |
| 7405 | `.pmtiles`; `/Maps/*.bin` | range handler | REMOVE:maps |
| 7411-7414 | URL has a dot, or starts with `/Gallery`, `/Movies`, `/Music`, `/Shows` | file branch | KEEP |
| 7411-7414 | starts with `/Files`, `/Books`, `/Archive`, `/Games`, `/Maps` | file branch | REMOVE (06, 05, 02, 04, 01) |
| 7418-7421 | config path | 404 | KEEP |
| 7424-7427 | no dot: append `/index.html` | | KEEP |
| 7432 | `/Gallery/` uses the full MIME table | | KEEP |
| 7432 | `/Files/` uses the full MIME table | | REMOVE:files |
| 7438-7439 | sandbox CSP via `nomadDocNeedsSandbox` | | KEEP (header edit, guide 04) |
| 7445-7449 | hotspot + Apple UA | appleindex.html | KEEP |
| 7452-7454 | everything else | index.html | KEEP |

Static file serving is **not** `serveStatic`. `/assets/*` (7282) and `onNotFound` are the only
static paths. The per-path decisions are `nomadCacheFor` (6530, EDIT) and
`nomadDocNeedsSandbox` (NomadGuard.h:414).

**Registered through calls in this half:**
- `dlnaRegisterRoutes` (7101): 8 DLNA routes, KEEP
- `nomadAuthRegister` (7992): 9 routes including `/setup`, KEEP
- `nomadBenchRegister` (8783, bench only): 13, KEEP
- `nomadUpdateRegister`: 7, KEEP
- `nomadHealthRegister`: 2, KEEP
- `nomadActRegister`: 3, KEEP
- `nomadStorageHealthRegister`: 2, KEEP
- `nomadFirmwareRegister`: 6, KEEP
- `nomadSupportRegister`: 4, KEEP
- `nomadUsageRegister`: 2, KEEP
- `nomadCastRegister`: 6, KEEP
- **`nomadPartyRegister`: 9, REMOVE**
- **`nomadZimRegister`: 3, REMOVE**
- **`nomadChatRegister`: 3, REMOVE**

**Route totals for this half:** 113 direct (36 REMOVE, 5 EDIT (`/assets/*`, onNotFound, `/save`, `/api/reindex`, `/api/index` comments), 1 DEAD-AFTER, 71 KEEP), plus 15
REMOVE via the removed headers.

---

## 7. Units and cards already in the field (as seen from this half)

- **Old page files stay servable.** Any `.html` or `.js` left on a card is served by `onNotFound`'s file branch, because any URL with a dot qualifies. Removing a `kPageRoutes` entry only drops the short alias (`/books`). Examples: `books.html`, `chat.html`, `watch.html`, `Games/*.html`, `zim-sw.js`, `assets/mp-client.js`.
  - The hidden-pages switch (`pageIndexForFile`, part 1) stops covering a page once its row is removed there.
  - So the card files must go through `tools/ui-removed.txt` and the signed list (other guides). The firmware alone does not hide them.
- **People's own folders** (`/Books`, `/Files`, `/Games`, `/Cookbook`, `/Workshop`, `/Maps`, `/Translate`, `/Archive`): after E2/E4 the first five are no longer buckets.
  - `immediateEnqueueTopLevelTask` (6183-6206) then treats them as ordinary top-level folders on a manual index (`/generate-media`) or a boot reindex. It queues them, and `enqueueIndexUpdateForPath` builds `<Name>.index.ndjson` for them (6127-6129).
  - `/Maps` and `/Translate` were never buckets and were already queued this way. `/Archive` stays skipped while `shouldSkipIndexingPath` (876) keeps its `/Archive` line.
  - So the indexing cost on a full old card is unchanged, not worse. Optional, owner decision: add the removed folder names to `shouldSkipIndexingPath` to stop indexing them at all. **Recommendation: keep the `/Archive` skip.** Without it, a field card's multi-GB ZIMs become an ordinary folder to walk.
- **The storage breakdown and screen ring** still bucket those folders by first segment (5248-5251, 5284). The ring's colours come from `statusKindForFolder` (NomadStatus.cpp:172-182). If guide 11/screen shrinks the kinds, those folders fall into "Other". That is correct.
- **`/.chat/` and `/.whiteboard/`** stay on cards as dot folders. They are not indexed (`isFilesystemNoisePath`, 864) and nothing reads them after removal. Clearing them is a card-side decision (guides 03/04).
- **`/config/usage.json` `pages[]`** is stored by position in `kMenuPages` (F1). A field unit that updates will misattribute its stored page counts if that array is reordered.
- **Browsers:** `nomadCacheFor` makes pages `no-cache` (ETag revalidated), so a removed page that is deleted from the card 404s on the next load. Gallery files keep their one-day max-age.

## 8. Tests

- `tools/webtest/run.sh:29` greps the firmware for empty request lambdas. Don't introduce any.
- `tools/guardtest/guardtest.cpp:43, 481` use `NomadZimPartCheck` (NomadGuard.h), and the guard suites cover the whiteboard, cookbook and files verdicts. These are owned by guides 02/04/06/08, but any NomadGuard.h edit implied by E8/E13 must keep guardtest green.
- No host suite compiles the `.ino` itself (`git grep "\.ino" tools .github`: only `tools/build.sh`, `tools/build/lock.py`, `tools/updatecfg/scan.py` and the webtest grep). The `.ino` is only proven by a full `tools/build.sh` for both boards (`s3-usba`, `s3-usbc`).
- `tools/updatecfg/scan.py` reads every `.h/.c/.cpp/.ino` "as a compiler would" (scan.py:7, 32). Rerun it after the edits. `UNVERIFIED` whether it keys on any removed symbol.
- Suggested new check (CI grep): fail if the `.ino` contains any of `NomadParty.h`, `NomadZimServe.h`, `NomadChat.h`, `nomadChatTick`, `nomadMenuTick`, `/api/mp/`, `/opds/`, `/api/archive-list`, `/api/games-list`, `/api/maps-list`, `EmulatorJS`, `.whiteboard`, `"/Books`, `"/Files`, `"/Games`, `"/Cookbook`, `"/Workshop`, `"/Archive`, `"/Maps`.

## 9. Words in this half to change (comments and strings)

| Line | Text | Action |
|---|---|---|
| 6087 | bucket list in comment | E3 |
| 6490 | "a 4 GB file in /Files" | E5 |
| 6515-6517 | Nomad-Tools ROM comment | deleted with 6514-6523 |
| 6528-6529 | "emulator cores ... Gallery and Files" | E6 |
| 6561-6563 | include comments | deleted with the includes |
| 6678 | "a guest's save" | E7 (optional) |
| 6701-6703 | "/upload and /save create the file's folder" | still true, keep |
| 6711-6713 | whiteboard comment | deleted with 6710-6728 |
| 7084 | "//OPDS Endpoint (LIVE NOW!)" | delete |
| 7266-7269 | "static + Archive handlers", "ZIMs today; ROMs/map tiles later" | delete |
| 7274-7275 | Multiplayer comment | delete |
| 7283, 7289-7290, 7292-7293 | foliate pdf.mjs, PDF.js worker | E9 |
| 7389-7395 | books, archives, map packs, ROM | E11 |
| 7429-7431, 7434-7435 | Gallery and Files; games shelf | E11 |
| 7456 | "/Gallery and /Files" | E12 |
| 7765-7766, 7772-7773 | whiteboard, recipe | E13 |
| 8301, 8305, 8358 | /Books, /Archive | E14 |
| 8621 | "GET /api/books -> List all CBZ/CBR" | delete |
| 8794 | "safe mode level 2: no archive arena" | deleted with the line |
| 8798 | "the chat page's own time" | E16 |
| 8828 | "Indexing and TV support are off" | keep |

Outside this half but caused by it: NomadClock.h:1-3, 13 (E16); NomadSupport.h:37, 79; `.ino`
176 (`g_benchBadRead` "film and archive reads"); `.ino` 3954 ("chat and the live whiteboard
poll this"); `.ino` 2496-2497 (`visitorPageOn` comment).

## 10. Proof of removal (run from the repository root after the work)

Each of these must print nothing:

```
f=firmware/JcorpNomadProject/JcorpNomadProject.ino
grep -nE 'NomadParty\.h|NomadZimServe\.h|NomadChat\.h|nomadPartyRegister|nomadZimRegister|nomadChatRegister|nomadChatTick|NOMAD_NO_ZIMSERVE' "$f"
grep -nE 'nomadMenuTick|handleMenuFeatures|g_menuLock|"/api/menu"' "$f"     # if the menu module is done
grep -nE '/api/(archive|games|maps)-list|/api/mp/|/opds/|mpNoBody|gameMutex|nomadOnlyGzSibling|nomadWhiteboardLayers|NOMAD_WB_MAX_LAYERS|nomadIsWhiteboardLayer' "$f"
grep -nE '"/(Books|Files|Games|Cookbook|Workshop|Archive|Maps|EmulatorJS)' "$f"
grep -nE '"(books|games|maps|archive|files|comic|comics|translate|chat|epub|pdf|cookbook|workshop)", +"/' "$f"
grep -nE 'mp-client\.js|zim-frame\.js|pdf\.worker|\.pmtiles|foliate' "$f"
grep -nE 'LOOP_AT\(15\)' "$f"
grep -nE '\[\]\(AsyncWebServerRequest \*[A-Za-z_]*\) *\{ *\}' firmware/JcorpNomadProject/*.ino firmware/JcorpNomadProject/*.h
```

Each of these must print exactly what is shown:

```
grep -n 'const char \*buckets\[\]' "$f"   # -> one line: { "/Shows", "/Music", "/Movies", "/Gallery", "/", NULL }
grep -n 'const char\* buckets\[\]' "$f"   # -> one line: { "Shows", "Music", "Movies", "Gallery", NULL }
grep -nE 'LOOP_AT\((16|17)\)' "$f"        # -> LOOP_AT(17) (and LOOP_AT(16) only if a step still uses it); numbers unchanged
```

Then build both boards with `tools/build.sh` and boot one:
- with an empty card: first-time index runs once, and the second boot shows no "First-time setup";
- with a v1.0.1 card holding `/Books`, `/Archive`, `/.chat` and `/.whiteboard`: boots, and `/api/health` reports ok;
- the menu page loads; Gallery upload works as a visitor with uploads on; `/save` as a visitor returns 401.

## 11. Fragile points

- **F1. Section count tied to array positions (part 1, used here).**
  - `sendSdFile` (6463-6465) uses `pageIndexForFile` to index `g_hiddenMask` bits and `usageNotePage(page)`.
  - `USAGE_PAGES = sizeof(kMenuPages)/sizeof(kMenuPages[0])` (NomadUsage.h:25). `/config/usage.json` stores `pages` as a **positional array** (NomadUsage.h:104-105) and reloads it by position (149).
  - `kMenuPages` (2470-2471) is `movies, shows, music, books, gallery, files, ...`. Deleting `books` moves `gallery` from slot 4 to slot 3, so every updated unit shows its old Books count as Gallery's.
  - `ulOff`, `dlOff` and `hiddenPages` are stored by name, so they survive. Only `usage.json` is positional.
  - Fix, one of two:
    1. keep the removed names in place in `kMenuPages` (unused slots), or
    2. switch `usage.json` `pages` to an object keyed by page name. The read path already emits it keyed for the live view (NomadUsage.h:113-114). The file loader then needs a migration from the old array.
  - Owned by guide 11/usage, flagged here because this half calls it on every page load.
- **F2. Menu tile module: partial removal crashes `loop()`.** `menuFeaturesRefresh` (4317) and `handleMenuFeatures` (4339) take `g_menuLock` with `portMAX_DELAY` and no null check. `g_menuLock` is created only at 7803.
  - Removing 7803 but leaving 9185 (or `/api/menu`) means `xSemaphoreTake(NULL)` asserts in `loop()` within 30 s of boot.
  - That is a crash loop; safe mode follows after three restarts.
  - Remove 7803, 7804, 9185 and part 1's 4264-4345 together.
- **F3. `LOOP_AT` numbers index `kLoopSteps[]`** (NomadSupport.h:78-80, 149). These numbers are written to RTC memory and shown in the next start's support file and log as "where loop() hung".
  - Delete the line at 9184. **Do not renumber `LOOP_AT(16)` / `LOOP_AT(17)`.**
  - Leave `kLoopSteps[15]` in place (change its text to `""` or keep "chat"). Deleting the array entry shifts "menu" and "idle".
  - The bounds check at 149 prevents a crash, but labels would be wrong.
- **F4. `STATUS_SEGS == SK_COUNT`** (comment 5235; NomadStatus.h:31-34 hard-codes `STATUS_SEGS 13`).
  - If the kinds enum loses BOOKS, GAMES, MAPS, ARCHIVE, COOKBOOK, WORKSHOP, TRANSLATE and FILES, set `STATUS_SEGS` to the new `SK_COUNT`. Shrink `kKinds`/`s_kindColor` (NomadStatus.cpp:62-80) and the folder map (172-182) to match. Regenerate the icons.
  - The `.ino` code here is generic and needs no change.
  - The loops are bounded by both constants, so a mismatch makes the ring wrong rather than crashing. A larger `STATUS_SEGS` only wastes bytes in every `LvglMsg` (the lvgl queue's 4 items are PSRAM).
- **F5. The `"/"` bucket** (5851) feeds the "ever indexed?" check (6355-6356). Covered in E2.
- **F6. Bucket lists must agree.** 5835-5839, 5851 and 6180 are three hand-kept copies of the same list (E1, E2, E4).
- **F7. Stack sizes.** IndexWorker (16 KB), ReindexTask (12 KB) and ImmediateEnq/IncScanBoot (12 KB) were tuned to `buildBucketIndex`, which includes the comic and book detection (`isComicFolder`, 1395) that guide 05 removes. Removal only shortens the call chain. **Do not shrink the stacks as part of this work.**
- **F8. No JSON document in this half is sized by the number of sections.** `SD_BREAKDOWN_MAX_ENTRIES = 48` counts top folders. `/settings` is a static 512 B document with no section keys.
- **F9. PSRAM layout changes** when NomadZimServe.h goes: about 4.6 MB more free, claimed early today. Nothing here depends on that memory being taken. `NOMAD_ROUTES_PSRAM` (default 0) is unaffected.
- **F10. Include order.** NomadCast.h (6564) keeps compiling after 6561-6563 go (section 3.4).
  - The `.ino` relies on Arduino's generated prototypes (`tools/build/lock.py:34`; comment at 4266).
  - None of the functions removed in this half has a hand-written forward declaration.
  - Part 1's handlers do: `handleConnector` at 496 stays. Check part 1 for the others.
- **Pre-existing, not caused by this work** (worth a separate task):
  - `activeUploads` (2857) is never written, so `getServerLoadScore`'s upload term is always 0.
  - `/connector` (7741) has no client and no auth.

## 12. Order of work, dependencies, and questions for the owner

Order (each step builds):
1. E1 to E7, E9 to E12, E14, E15 (comments and lists; no symbol goes away).
2. Module by module, removing the definitions in part 1 **in the same step** as their registrations here:
   - **books:** 7084, 7097-7098, 8621
   - **maps:** 7272
   - **archive:** 6562, 7266-7270, 8793-8795
   - **watch:** 6561, 8791
   - **chat:** 6563, 8796, 9184
   - **games:** 6514-6523, 6710-6728, 6922-6930, 7271, 7274-7280, 7394-7399, and part 1's 790 and 4350-4620
   - **menu:** 7803-7804, 9185, and part 1's 4264-4345
3. E13 after guide 04 and/or 08 decide, and after the NomadGuard.h edits.
4. E8 after guide 04.
5. E16 after guide 03.

Depends on:
- guide 11 (part 1 definitions, `kMenuPages`, `shouldSkipIndexingPath`, `visitorPageOn`, `pageIndexForFile`)
- guide 02 (NomadGuardWeb.h `/zimview/` exception, NomadGuard.h ZIM part checks, src/xz and src/zstd)
- guide 04 (NomadGuard.h whiteboard, `isCommunityPath`, `nomadDocNeedsSandbox`, NomadUpdate.h `/EmulatorJS`)
- guides 06 and 08 (NomadGuard.h visitor pages)
- guide 03 (NomadClock.h comments, admin.js `/api/chat`)
- the menu.html owner (`probeMenu`)
- the screen owner (NomadStatus kinds, F4)

Questions for the owner:
1. Watch Together: remove? (Working assumption: yes. If kept, keep 6561 and 8791.)
2. POST `/api/clock`: delete (E16), or keep so pages could feed the clock?
3. Leftover user folders on old cards: index them as ordinary folders (the default after this work), or add `/Books`, `/Files`, `/Games`, `/Cookbook`, `/Workshop`, `/Maps`, `/Translate` to `shouldSkipIndexingPath`? Keep the `/Archive` skip (recommended).
4. `usage.json` page counts: keep the positions (unused slots) or migrate to keyed storage (F1)?
5. Should `.wasm` and `.mjs` stay in the MIME tables (harmless) or go?
6. Fix `/connector` and `activeUploads` separately?

## 13. Search log

Files read in full for this census:
- `JcorpNomadProject.ino` lines 4650-9201, in order, in 300 to 400-line chunks
- `NomadGuardWeb.h` (316 lines), `NomadLimit.h` (34)

Read in part:
- `.ino`: 860-895, 1370-1409, 2462-2541, 4260-4349, 3947-3960, 765-800, 486-500, 230-240, 2850-2860, 319-331
- NomadGuard.h: 295-420, plus grep hits 121-178, 473-529
- NomadSupport.h: 60-170
- NomadUsage.h: 50-60, 95-155
- NomadClock.h: 1-30
- NomadParty.h: 1-130, 280-310, 486-508
- NomadChat.h: 1-15, 240-260, 312-325, 375-390, plus every `^static`/`server.on`/`heap_caps`/`SD_MMC` line
- NomadZimServe.h: 1-20, 30-60, 808-875, plus every `server.on`/`nomadCreateTask`/allocation/`sdMutex` line
- NomadBench.h: 290-295, 342-346
- NomadSetup.h: 93-97
- boot_mode.h: key lines
- NomadSecrets.h: NVS lines
- tools/webtest/run.sh: 20-35
- menu.html: 1460-1500

Searches (`grep -n` over `firmware/JcorpNomadProject/*.h *.cpp *.ino` unless noted):

| Search | Result |
|---|---|
| `#include` at line 4650 or later | 11 |
| `LOOP_AT`, `g_runLoopAt`, `kLoopSteps` | NomadSupport.h only, plus 17 `.ino` uses |
| Identifiers of NomadParty/Chat/ZimServe/ZimCore intersected with `.ino` identifiers | the lists in section 3 |
| `g_party\|party[A-Z]\|g_chat\|chat[A-Z]\|nomadZim\|ZimArchive\|zim[A-Z]\|NOMAD_NO_ZIMSERVE\|NOMAD_ZIM` outside the 4 headers | NomadGuard.h ZIM part checks only |
| `MODE_MOST\|VOTE_\|PARTY_\|PartyBodyFn` outside NomadParty.h | 0 |
| `std::atomic\|std::map\|std::sort\|std::vector\|xz_` in NomadCast*.h | CastCore vector only |
| `esp_random` | covered by NomadAuth.h:41 |
| `xz.h\|zstd.h\|ZSTD_` | ZimServe/ZimCore only |
| `NOMAD_NO_ZIMSERVE\|NOMAD_ROUTES_PSRAM\|NOMAD_AP_HT20` (`git grep`) | defaults in `.ino` only |
| Uses of 34 symbols (mimeForPath ... nomadDocNeedsSandbox) | the table in 6.3 |
| Uses in headers of 50 symbols defined in this half | only `ensureApDhcpServer` (NomadBench), `startStationMode` and `startNetwork` (comments in NomadSetup/NomadBench) |
| `api/menu\|/api/clock\|/connector\|/api/sd-breakdown\|/cpu-temp\|/api/performance\|/admin-status\|/scan-status` in SD_Card_Template | admin.js, menu.html, chat.html only; `/connector` 0 |
| `connector\|jqueryFileTree` (whole repo, excluding the zip) | `.ino` only |
| `api/clock` (whole repo) | chat.html, NomadClock.h, docs/security-fixes/6.7 |
| `/save`, `/mkdir`, `/delete`, `/rename`, upload callers in SD_Card_Template | listed in section 5 |
| `git ls-files SD_Card_Template` by extension (wasm, mjs, map, woff2, woff, ttf, gif, bmp, ico, avif, webp, svg, ndjson, json) | section 6.6 |
| `pdf.worker\|pdf.min.js` | archive.html, nomad-pdf-reader.js, pdf.html, tools/pagetest/check_pages.py |
| `watch\|party` in SD_Card_Template file names | watch.html, Games/Watch Together.html/.png |
| `api/party` | watch.html only |
| `api/chat\|zimview\|api/zimserve` | admin.js, archive.html, zim-frame.js, chat.html, zim-sw.js |
| `zim\|archive\|party\|chat\|games\|maps\|books\|cookbook\|workshop\|translate\|whiteboard\|emulator\|opds\|/Files\|comic\|epub\|pdf` in the kept headers of 6554-6564 and NomadPageBody.h | section 3.5 |
| `SK_\|statusKindForFolder\|STATUS_SEGS` | NomadStatus.h/.cpp and `.ino` 5220-5242 |
| `usageNotePage\|kMenuPages\|USAGE_PAGES` | `.ino` and NomadUsage.h |
| `nomadNowMs\|nomadClockIso` | Auth, AuthCore, Chat, `.ino` |
| `\.ino` in tools and .github (`git grep`) | build.sh, lock.py, updatecfg/scan.py, webtest/run.sh |
| `kPageRoutes\|nomadCacheFor\|kProbePaths` in tools and docs | docs/security-fixes/6.1 only (historical line numbers) |
| `server.on` in each kept header | the route counts in 6.8 |
| `.ino` string literals starting with `/` at line 4650 or later (awk) | section 6.7 / 6.8 |

Dead ends:
- `NOMAD_NO_ZIMSERVE` is defined nowhere.
- `/connector` has no client.
- `activeUploads` is never written.
- `assets/foliate/vendor/pdf.mjs` (named in comment 7283) does not exist.
- No host test compiles the `.ino`.

Not opened: `tools/updatecfg/scan.py` beyond its header comment (`UNVERIFIED` whether it needs
an update), and part 1's `buildBucketIndex` body beyond lines 2077-2078.
