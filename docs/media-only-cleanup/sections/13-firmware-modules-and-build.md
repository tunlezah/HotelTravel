# 13 Firmware modules and build: removal guide (module census)

Baseline commit `ecaa43cd209c3cfedd163482529b4a0f952d3acd`, researched 2026-11-29.

Summary:

- **Scope.** Every tracked file under `firmware/JcorpNomadProject/` except `JcorpNomadProject.ino` (116 files), the build configuration, and the host suites that compile firmware code. The `.ino` itself belongs to the two `.ino` census guides. Its lines are cited here only where a module depends on them.
- **What goes.** `NomadChat.h`, `NomadParty.h`, `NomadZimCore.h`, `NomadZimServe.h`, `src/xz/` (12 files) and `src/zstd/` (6 files): 22 files, 1.29 MB of source. `tools/zimtest/` goes with them. Each deletion is confirmed below: **nothing kept includes or calls `src/xz` or `src/zstd`**. Firmware updates, interface updates, DLNA, Cast and the indexer use neither.
- **Will it build?** Yes, and this was **proved by real builds**, not estimated. Trial A deletes the 22 files and makes the 9 `.ino` line deletions they force: it compiles, links and packs with the pinned toolchain. The image shrinks from **2,355,520 to 2,224,368 bytes (-131,152 B, -5.6%)**, which is 70.7% of the 3 MB slot. Trial B adds every policy edit proposed here: it also compiles, links and packs: 2,217,680 B (70.5% of the slot), so the policy edits and module S save a further 6.7 KB.
- **Biggest risk.** The risk is not the compile, it is the shared policy left behind. (1) `NomadUsage.h` saves page counts **by position**, so shrinking the `.ino`'s `kMenuPages` silently moves every unit's saved counts onto the wrong pages. (2) `isInterfacePath()` must **keep** `/emulatorjs`, or a signed interface update can no longer delete EmulatorJS from cards in the field. (3) Chat's page is the only page that feeds Nomad's clock (`POST /api/clock`), so once Chat goes the clock is fed only by admin sign-in.
- **Runtime win.** At boot the archive server claims a **4.5 MiB PSRAM arena** and starts two 12 KiB tasks. That all goes away, along with ~32 KB of PSRAM for chat and ~21 KB for watch parties.

---

## 1. What this area is

The firmware is a single Arduino sketch. `JcorpNomadProject.ino` `#include`s the header-only `Nomad*.h` modules into its one translation unit, mostly at `.ino:6554-6564`. The `.cpp`/`.c` files in the sketch folder are compiled separately (NomadSD, NomadDLNA, NomadDNS, NomadLed, NomadMain, NomadScreen, NomadSetupScreen, NomadStatus, usb_mode, LVGL UI and generated assets).

arduino-cli also compiles **every `.c`/`.cpp`/`.S` file under `src/`, recursively**, into the sketch's objects. That is how `src/AsyncWebServer/*.cpp`, `src/xz/xz_nomad.c` and `src/zstd/zstd_decoder.c` get built. No file list exists for this anywhere: deleting a folder under `src/` needs **no configuration change** (proved by trial A). The xz and zstd sources were written so that only `xz_nomad.c` and `zstd_decoder.c` are compiled, with the other files named `*_impl.h` (`src/xz/README.md`, `src/zstd/README.md`).

Removed sections reach this area in two ways:

- **Four whole modules:** Chat, Watch Together, and the ZIM reader and server.
- **Entries in shared policy:** guard rules, usage counters, safe-mode loop names, the video-check buckets, the status screen's kinds, comments.

---

## 2. Inventory: a verdict for every tracked file

`git ls-files firmware/` lists 117 files. Leaving out the `.ino`, that is **116 files**:

| Verdict | Count |
|---|---|
| DELETE | 22 |
| EDIT | 12 (10 required or recommended, plus 2 in optional module S) |
| REGENERATE | 1 (optional module S) |
| UNCHANGED | 81 |

| Path | Action | What | Evidence |
|---|---|---|---|
| `NomadChat.h` | DELETE | Chat store, `/api/chat`, `/api/chat/clear`, `/.chat/log.jsonl` writer | read in full, 390 lines; §3 |
| `NomadParty.h` | DELETE | Watch Together, `/api/party/*` | read in full, 508 lines; §3 |
| `NomadZimCore.h` | DELETE | ZIM reader (`namespace nzim`), the only includer of `src/zstd/zstd.h` (`:30-34`) | read `:1-60, 292-330, 470-505`, grepped the rest |
| `NomadZimServe.h` | DELETE | `/zimview/*`, `/api/zimserve`, the "zim"/"unzip" tasks, the only includer of `src/xz/xz.h` (`:27-28`) | read in full, 875 lines |
| `src/xz/` (12 files: COPYING, README.md, xz.h, xz_config.h, xz_crc32_impl.h, xz_crc64_impl.h, xz_dec_lzma2_impl.h, xz_dec_stream_impl.h, xz_lzma2.h, xz_nomad.c, xz_private.h, xz_stream.h) | DELETE | XZ Embedded, for ZIMs from before 2021 | README, `xz_nomad.c` read; §3 proof |
| `src/zstd/` (6 files: LICENSE, README.md, zstd.h, zstd_decoder.c, zstd_errors.h, zstddeclib_impl.h) | DELETE | zstd decoder for ZIM clusters | README, `zstd_decoder.c` read; §3 proof |
| `NomadGuard.h` | EDIT | Visitor write policy (Files, Cookbook, whiteboard out), sandbox trust list (`/EmulatorJS/`, `/Games/` out), ZIM part rules out. **`/emulatorjs` stays in `isInterfacePath`** | read in full; §4.1 |
| `NomadGuardWeb.h` | EDIT | `:147-149` OPTIONS exception for `/zimview/` | read in full; §4.2 |
| `NomadUsage.h` | EDIT | Page counts saved by position, which must become by name | read in full; §4.3 |
| `NomadSupport.h` | EDIT | `kLoopSteps` "chat" (`:79`), comment `:37` | read in full; §4.4 |
| `NomadHealth.h` | EDIT | Video check bucket "Files" (`:342`) | read `:1-60, 260-375, 430-510`; §4.5 |
| `NomadClock.h` | EDIT (comments) | `:1-3` say "the time of day for the chat page ... Only chat uses it" | read `:1-60`; §4.6 |
| `NomadBrand.h` | EDIT (comment) | `:4` "the OPDS catalogue reading apps show" | read in full |
| `NomadSD.cpp` | EDIT (comment) | `:317` "the same fixed epoch plus uptime as the OPDS timestamps" | read `:1-40, 300-330`, grepped the rest |
| `NomadPageBody.h` | EDIT (comment) | `:13` "The archive server reads the card the same way." | read `:1-60`, grepped the rest |
| `NomadBench.h` | EDIT (comment, optional) | `:982` "film and archive replies" (bench builds only) | grepped, read `:930-1050` |
| `NomadStatus.h` | EDIT (module S, optional) | Status ring kinds `SK_BOOKS ... SK_FILES`, `STATUS_SEGS 13` | read `:1-80`; §4.7 |
| `NomadStatus.cpp` | EDIT (module S, optional) | `kKinds`, colours, `statusKindForFolder` map, icon declarations | read `:1-200`; §4.7 |
| `nomad_status_icons.c` | REGENERATE (module S, optional) | 8 `k-*` icons (576 B each) for removed kinds | nm: `nomad_icon_k_*_map` 0x240 each; §4.7 |
| `NomadActivity.h` | UNCHANGED | Generic per-file activity | read in full |
| `NomadAuth.h` | UNCHANGED | No section gating lists here (the brief's "route gating lists" are **not** in this file). It feeds the clock at `:637` | read `:1-80, 230-330, 490-731` |
| `NomadAuthCore.h` | UNCHANGED | | read |
| `NomadBench.h` | (see EDIT above) | `/bench/mk` requires `dir` under `/Files/z` (`:944`). Bench only. Keeping it is harmless: it creates its own test folder | read `:930-990` |
| `NomadCast.h`, `NomadCastCore.h` | UNCHANGED | Generic media paths, no section names | grepped, read `:900-1010, 1110-1253` |
| `NomadDLNA.cpp` | UNCHANGED | Serves exactly `/Movies`, `/Shows`, `/Music`, `/Gallery` (`:293-298`), nothing removed | read `:280-300, 360-375, 430-560, 680-760` |
| `NomadDLNA.h`, `NomadDNS.cpp`, `NomadDNS.h`, `NomadLed.*`, `NomadMain.*`, `NomadScreen.*`, `NomadSetupScreen.*`, `NomadSecrets.h`, `NomadSetup.h`, `NomadSetupPage.h`, `NomadSign.h`, `NomadFwTrailer.h`, `NomadFirmware.h`, `NomadFirmwareKey.h`, `NomadReleaseKeys.h`, `NomadUpdateConfig.h`, `NomadStorageHealth.h`, `NomadReadAhead.h`, `NomadLimit.h`, `NomadNetGuard.h`, `NomadUiManifest.h`, `NomadUpdate.h`, `NomadSD.h`, `usb_mode.*`, `boot_mode.h` | UNCHANGED | No reference to a removed section. Grepped all of them for every section name, route and path. Read the policy ones (§5) | grep log §13 |
| `ui.c`, `ui.h`, `ui_Screen1.c/.h`, `ui_comp_hook.c`, `ui_events.h`, `ui_helpers.c/.h`, `ui_font_Font1.c`, `ui_font_Font2.c`, `nomad_status_fonts.c` | UNCHANGED | SquareLine/LVGL UI and fonts (ASCII glyphs only, `tools/screen/fontgen.py:13`) | grepped |
| `.gitignore`, `CMakeLists.txt`, `filelist.txt`, `build_opt.h`, `lv_conf.h`, `sketch.yaml` | UNCHANGED | None of them lists a removed file (§6) | read in full |
| `src/AsyncWebServer/` (28 files) | UNCHANGED | Vendored web server; no xz/zstd/zim reference | grepped |

Outside the firmware folder, owned by this guide's build and test scope:

| Path | Action | Evidence |
|---|---|---|
| `tools/zimtest/` (run.sh, zimtest.cpp) | DELETE | Its only purpose is `NomadZimCore.h` plus `src/zstd` (`run.sh:14-21`, `zimtest.cpp:27-29`) |
| `tools/guardtest/guardtest.cpp` | EDIT | §8 |
| `.github/workflows/firmware.yml:82` | EDIT | Remove `tools/zimtest/run.sh` from the loop (the loop skips missing files, so this is tidiness, not breakage) |
| `tools/screen/icons/k-{books,games,maps,archive,cookbook,workshop,translate,files}.svg` | DELETE (module S) | Inputs of `nomad_status_icons.c` (`icongen.py:52-53`) |
| `tools/screen/preview/preview.cpp:77-85` | EDIT (module S) | Uses `SK_ARCHIVE`, `SK_MAPS`, `SK_BOOKS`, `SK_GAMES`, `SK_TRANSLATE`, `SK_WORKSHOP`, `SK_FILES`, `SK_COOKBOOK`. A developer tool, not in CI |
| `tools/uitest/make_vectors.py:35-36`, `uitest.cpp:117` | UNCHANGED (optional tidy) | Fixture paths `/assets/maps/fonts/...`, `/assets/zim-frame.js` are only strings. They stay valid interface paths and the suite passes with the new guard (run, §8) |
| `tools/uitest/golden.py:37` | UNCHANGED | Mirrors `isInterfacePath` (`assets`, `emulatorjs`). It must stay in step with §4.1, which keeps `emulatorjs` |

---

## 3. Whole files and folders to delete

| What | Files | Bytes (source) | Flash in the baseline ELF (symbols attributed by DWARF to the file) |
|---|---|---|---|
| `NomadZimServe.h` | 1 | 43,787 | 15,916 B text/data, 73 symbols |
| `NomadZimCore.h` | 1 | 42,016 | 10,361 B, 40 symbols |
| `NomadChat.h` | 1 | 15,544 | 8,740 B, 33 symbols |
| `NomadParty.h` | 1 | 21,317 | 9,287 B, 32 symbols |
| `src/zstd/` | 6 | 1,118,268 | 58,309 B (55,904 text, 2,405 rodata), 74 symbols |
| `src/xz/` | 12 | 97,370 | 5,711 B, 10 symbols |
| **Total** | **22** | **1,338,302** | **108,324 B attributed**. The real build saving is 131,152 B, because string literals and template instances are not attributed to a file |

### 3.1 Proof that `src/xz` and `src/zstd` are ZIM-only (Pass D)

The search was `git grep -n -i -E 'src/xz|src/zstd|xz\.h|zstd\.h|xz_dec|ZSTD_|xz_crc|NOMAD_ZSTD|NOMAD_XZ'` over the whole tree, minus the two folders themselves. Every hit:

- `firmware/JcorpNomadProject/NomadZimCore.h:16,29-33,296-704`: the only `#include "src/zstd/zstd.h"` and every `ZSTD_*` call.
- `firmware/JcorpNomadProject/NomadZimServe.h:27-28,73-77`: the only `#include "src/xz/xz.h"` and the only calls `xz_dec_init`/`xz_dec_run`/`xz_dec_end`, wrapped as `zimsrv::xzDecode`, which is handed to `nzim::hooks` (`:812`).
- `tools/zimtest/run.sh:10,19,21`: builds `src/zstd/zstd_decoder.c` for the ZIM test.
- `THIRD-PARTY-NOTICES.md:26-27` (licence rows), `docs/security-fixes/6.4-zim-archives-and-card-tools.md:337`, `docs/security-fixes/6.7-...md:19`: documentation.
- `tools/card-tools/zim_prepare.py`: Python's own zstd, not the firmware copy (guide 02).

**`xz_crc32`** is a global symbol defined in `src/xz/xz_nomad.c:16`. Nothing outside xz references it (grep). The other kept code was checked as well: `NomadFirmware.h` and `NomadFwTrailer.h` (raw `.nomadfw` with an ECDSA trailer, no compression), `NomadUpdate.h` and `NomadUiManifest.h` (plain files, SHA-256), the `.ino`, `NomadDLNA.cpp`, `NomadCast*.h`, `NomadSD.cpp` and `src/AsyncWebServer`. None of them decompresses anything. The only `.gz` handling is `serveStatic` sending `page.html.gz` as-is with `Content-Encoding: gzip` (`NomadGuard.h:184-185`), and the browser does the inflating.

### 3.2 What each deleted header needs from outside (Pass E)

None of these needs anything that only it uses: every outside symbol is still used by kept code.

| Header | Outside symbols it uses (all stay) |
|---|---|
| `NomadChat.h` | `sdMutex`, `SD_MMC`, `checkAdminAuth`, `nomadClockFromPhone`, `nomadClockSave` (`.ino:228`), `g_clockQ`, `CLOCK_PHONE`, `CLOCK_AGREE_MS`, `nomadNowMs` (NomadClock.h) |
| `NomadParty.h` | `webLogf`, `nomadAnswerUnanswered` (NomadGuardWeb.h:63), `NOMAD_BENCH` (`.ino:6550`) |
| `NomadZimServe.h` | `sdMutex`, `NomadFile64` (NomadSD.h), `streamDmaFree`, `nomadFillStalled`, `nomadCreateTask` (`.ino:319`), `g_benchNoFillGuard` (`.ino:96`), `g_benchBadRead` (`.ino:176`), `NOMAD_APP_NAME`, `WiFi`, and from NomadGuard.h `NomadZimPartCheck`/`nomadZimPartAdd`/`nomadZimPartsOk` |
| `NomadZimCore.h` | Self-contained apart from `src/zstd` |

After the deletion, `g_benchNoFillGuard` and `g_benchBadRead` are still used by the `.ino` film path (`.ino:3786, 3861`) and by NomadBench, so they stay. `nomadZimPart*` in NomadGuard.h becomes dead and is removed in §4.1.

### 3.3 Include graph: who includes each removed file, and what dangles

| Removed file | Included by | Defines that someone else uses | Dangling references once it is gone |
|---|---|---|---|
| `NomadParty.h` | `.ino:6561` only | `nomadPartyRegister` | `.ino:8791` `nomadPartyRegister(server);` |
| `NomadZimServe.h` | `.ino:6562` only | `nomadZimRegister` | `.ino:8793-8795` (`#ifndef NOMAD_NO_ZIMSERVE` / `if (!g_safeDeep) nomadZimRegister(server);` / `#endif`). `NOMAD_NO_ZIMSERVE` is defined nowhere (grep), so it dies with these lines |
| `NomadZimCore.h` | `NomadZimServe.h:25`, `tools/zimtest/zimtest.cpp:27-29` | `nzim::*` | none outside zimtest |
| `NomadChat.h` | `.ino:6563` only | `nomadChatRegister`, `nomadChatTick` (external linkage) | `.ino:8796` `nomadChatRegister(server);`, `.ino:9184` `LOOP_AT(15); nomadChatTick();` |
| `src/zstd/*` | `NomadZimCore.h:31`, `tools/zimtest/run.sh` | | none |
| `src/xz/*` | `NomadZimServe.h:28` | `xz_crc32` | none |

Trial A deleted exactly those 9 `.ino` lines (6561, 6562, 6563, 8791, 8793, 8794, 8795, 8796, 9184) and nothing else, and the build succeeded. That is the complete set of **compile-forced** `.ino` edits. Everything else the `.ino` guides remove (`/api/clock`'s comment, `/zimview/` strings, menu entries...) is behaviour, not a compile requirement.

---

## 4. Edits, file by file

Order: §4.1 must land **together with** its `.ino` counterpart (§4.1.1) and the guardtest edit (§8), or the build or CI breaks. Everything else is independent.

### 4.1 `NomadGuard.h` (read in full)

This is the rule-by-rule review. The full diff is below and was compiled in trial B; guardtest passes 319/319 with the edited test.

| Rule (baseline line) | Names | Decision | Why |
|---|---|---|---|
| `isInterfacePath` `/emulatorjs` (`:165`) | EmulatorJS | **KEEP** | `nomadUpdatablePath()` (`NomadUiManifest.h:74-78`) requires `isInterfacePath`, and it checks every `f` **and every `d` line** of a signed list (`NomadUiManifest.h:149`) and the swap journal (`NomadUpdate.h:185`). Drop `/emulatorjs` and a signed update can **no longer delete** `/EmulatorJS/**` from cards in the field: the parser refuses the whole manifest (`UI_E_PATH`). Keeping it also keeps `/EmulatorJS` admin-only with password re-confirm, which is protective on old cards. Revisit only after every supported release has removed EmulatorJS |
| Comment `:127-130` (`/EMULAT~1` example) | | KEEP | Still a true example of 8.3 aliasing |
| Comment `:168` "(Movies, Files, ...)" | Files | EDIT → "(Movies, Gallery, ...)" | Wording |
| `isCommunityPath` (`:172-178`, `/.whiteboard`) | Games whiteboard | DELETE | Only caller `.ino:6708`. Without it `/.whiteboard` is an ordinary root entry: admin-only. That is safer on old cards |
| `NOMAD_WB_LAYER_MAX`, `NOMAD_WB_MAX_LAYERS`, `NOMAD_RECIPE_MAX` (`:297-298`) | whiteboard, Cookbook | DELETE | Only callers `.ino:7768-7778` (§4.1.1) |
| `nomadVisitorPage` (`:303-309`) | files, cookbook, games | EDIT → gallery only | Owner decision "visitor uploads: Gallery only" |
| `nomadIsRecipe`, `nomadIsWhiteboardLayer`, `nomadVisitorSaveMax` (`:338-364`) | Cookbook, whiteboard | DELETE | Callers `.ino:7768, 7777` (§4.1.1), guardtest |
| `nomadWriteVerdict` (`:366-406`) | Files, Cookbook, whiteboard | EDIT: one branch (gallery, add only), `/.whiteboard` exception gone | |
| `nomadDocNeedsSandbox` trust list (`:414-418`) `/EmulatorJS/`, `/Games/` | Games | EDIT → trust `/assets/` only | **Narrowing is the safer choice.** Old cards keep `/Games/*.html` and `/EmulatorJS/*` that nothing links to any more. Serving them sandboxed costs nothing, while trusting them keeps an unmaintained script surface at Nomad's origin. Only an admin could ever write there, so either choice is safe, but narrower is better |
| `nomadWriteNeedsConfirm` `/.whiteboard` exception (`:429`) | whiteboard | EDIT: exception gone | |
| ZIM part rules (`:472-529`) | Archive | DELETE (keep the 3-line comment `:469-471`, which describes `nomadRouteMatches`) | Only user `NomadZimServe.h:246-251` and guardtest. **Keeping them would be harmless** (inline, unused, no flash), but they would be dead code that names `/zimview/` |
| `nomadUiUploadsOff`, read rules, alias rules, `nomadHtmlEscape`, `nomadSecretEquals`, `nomadRouteMatches` | | UNCHANGED | Generic |

**Old cards and the visitor switches.** If the `.ino` guides drop `"files"`, `"cookbook"` or `"games"` from `kMenuPages`, the `.ino`'s `visitorPageOn()` (`.ino:2498-2503`) returns `false` for an unknown page (`if (!bit) return false;`). Even an un-edited guard therefore fails closed (`NW_GUESTS_OFF`), never open. That ordering is safe either way.

Exact diff (baseline → after), compiled in trial B:

```diff
--- /home/user/travel/firmware/JcorpNomadProject/NomadGuard.h	2026-11-29 05:48:25.542056061 +0000
+++ NomadGuard.h	2026-11-29 06:09:32.181210353 +0000
@@ -165,18 +165,10 @@
   if (c == "/emulatorjs" || c.startsWith("/emulatorjs/")) return true;
   if (c.length() < 2 || c.indexOf('/', 1) >= 0) return false;   // not at the root
   // a root entry with an extension is a file the interface ships. Root folders
-  // (Movies, Files, ...) have none. Dotfiles are the community caches below.
+  // (Movies, Gallery, ...) have none. Dotfiles are the community caches below.
   return c.charAt(1) != '.' && c.indexOf('.', 1) > 0;
 }
 
-// The one root folder a visitor's page makes for itself: the live whiteboard on the Games
-// page keeps its layers there. Chat is written by the firmware (/api/chat), and the
-// menu's old search cache is the interface's, so neither is a visitor's any more.
-static inline bool isCommunityPath(const String &p) {
-  const String c = canonicalPath(p);
-  return c == "/.whiteboard" || c.startsWith("/.whiteboard/");
-}
-
 // File types a browser will run when this device serves them. The card is the web
 // origin, so a guest who could leave one here could run script as every later visitor,
 // including an admin whose session token sits in sessionStorage on that origin.
@@ -294,21 +286,15 @@
 // pages; everything else on the card is a signed-in admin's.
 enum NomadWriteVerb : uint8_t { NV_CREATE = 0, NV_SAVE, NV_DELETE, NV_RENAME, NV_MKDIR };
 
-// The visitor caps on /save: a whiteboard layer, a recipe, and how many layers a board holds.
-static const int NOMAD_WB_LAYER_MAX = 32 * 1024, NOMAD_WB_MAX_LAYERS = 32, NOMAD_RECIPE_MAX = 64 * 1024;
-
 // The page a visitor write belongs to, from canonicalPath() output, so every spelling SdFat
-// would open (//Files, /FILES, "/Files.", "/ Files") lands on one page and one switch.
+// would open (//Gallery, /GALLERY, "/Gallery.", "/ Gallery") lands on one page and one switch.
 // nullptr: not a page visitors are offered anything on.
 static inline const char *nomadVisitorPage(const String &c) {
   if (c.startsWith("/gallery/")) return "gallery";
-  if (c.startsWith("/files/")) return "files";
-  if (c.startsWith("/cookbook/")) return "cookbook";
-  if (c == "/.whiteboard" || c.startsWith("/.whiteboard/")) return "games";
   return nullptr;
 }
 
-// "/." anywhere: a dot folder or dotfile (/Gallery/.previews, /Files/.DS_Store), which pages
+// "/." anywhere: a dot folder or dotfile (/Gallery/.previews, /Gallery/.DS_Store), which pages
 // and tools keep their own data in.
 static inline bool nomadHasDotComponent(const String &c) {
   const int n = c.length();
@@ -335,43 +321,15 @@
   return c.substring(dot + 1);
 }
 
-// A recipe file the Cookbook page reads and writes (cookbook.html RECIPE_RE).
-static inline bool nomadIsRecipe(const String &c) {
-  const String e = nomadExtOf(c);
-  return e == "md" || e == "markdown" || e == "txt" || e == "json" || e == "cook";
-}
-
-// One live-whiteboard layer: /.whiteboard/wb_<id>.json, <id> 1 to 16 of a-z 0-9 _ -.
-static inline bool nomadIsWhiteboardLayer(const String &c) {
-  if (!c.startsWith("/.whiteboard/wb_")) return false;
-  const int n = c.length(), start = 16;   // strlen("/.whiteboard/wb_")
-  if (n < start + 6) return false;
-  if (!(c.substring(n - 5) == ".json")) return false;
-  const int idLen = n - 5 - start;
-  if (idLen < 1 || idLen > 16) return false;
-  for (int i = start; i < n - 5; ++i) {
-    const char ch = c.charAt(i);
-    if (!((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '_' || ch == '-')) return false;
-  }
-  return true;
-}
-
-// The most a visitor's /save may hold at this path (0: visitors can't /save it).
-static inline int nomadVisitorSaveMax(const String &c) {
-  if (nomadIsWhiteboardLayer(c)) return NOMAD_WB_LAYER_MAX;
-  if (c.startsWith("/cookbook/") && nomadIsRecipe(c)) return NOMAD_RECIPE_MAX;
-  return 0;
-}
-
 // The write rule (plan 6.2 §4.1), in four classes:
 //   never            the card root and /config, for anyone, through any file route.
 //   interface        system dotfiles, 8.3 look-alikes, the interface's own files, anything a
 //                    browser would run, and root entries: an admin only (unchanged).
-//   visitor-offered  Gallery and Files (add only), Cookbook recipes (add, save, delete), the
-//                    live whiteboard's layers: anyone, while the admin's switch for that page
-//                    is on, if the verb and the name are ones visitors are offered.
-//   everything else  media folders, Archive (and its .nomad-zim index), Translate, Maps,
-//                    Workshop, every dot folder: a signed-in admin only.
+//   visitor-offered  Gallery (add only): anyone, while the admin's switch for it is on, if
+//                    the verb and the name are ones visitors are offered.
+//   everything else  the other media folders, folders left by sections this build no longer
+//                    has (Files, Books, Archive, Maps, ...), every dot folder: a signed-in
+//                    admin only.
 // admin is checkAdminAuth(). signedIn is "an admin password is set and this request carries
 // its session"; with the 6.1 rule (no password, nobody is admin) the two are the same, and
 // NW_SET_PASSWORD stays for a caller that ever passes admin without signedIn. visitorOn is
@@ -383,50 +341,41 @@
   if (c == "/") return NW_NEVER;
   if (nomadReadBlocked(raw)) return NW_NEVER;
   const bool adminOnly = isSystemPath(raw) || hasShortNameAlias(raw) || isInterfacePath(raw) || isActiveContent(raw) ||
-                         (isRootEntry(raw) && !(c == "/.whiteboard"));   // /Games, /Movies, new root folders
+                         isRootEntry(raw);   // /Movies, /.whiteboard, new root folders
   if (adminOnly) return admin ? NW_OK : NW_ADMIN;
   if (signedIn) return NW_OK;
   const NomadWriteVerdict refuse = admin ? NW_SET_PASSWORD : NW_ADMIN;
   const char *page = nomadVisitorPage(c);
   if (!page) return refuse;
-  bool verbOk, nameOk;
-  if (!strcmp(page, "games")) {                    // the folder is made once, layers saved and cleared
-    verbOk = (c == "/.whiteboard") ? verb == NV_MKDIR : (verb == NV_SAVE || verb == NV_DELETE);
-    nameOk = verb == NV_MKDIR || nomadIsWhiteboardLayer(c);
-  } else if (!strcmp(page, "cookbook")) {          // recipes: write, edit and remove
-    verbOk = verb == NV_CREATE || verb == NV_SAVE || verb == NV_DELETE;
-    nameOk = nomadVisitorNameOk(c) && nomadIsRecipe(c);
-  } else {                                         // gallery, files: add only
-    verbOk = verb == NV_CREATE;
-    nameOk = nomadVisitorNameOk(c);
-  }
-  if (!verbOk) return refuse;
+  // gallery: add only
+  const bool nameOk = nomadVisitorNameOk(c);
+  if (verb != NV_CREATE) return refuse;
   if (!visitorOn) return NW_GUESTS_OFF;
   return nameOk ? NW_OK : NW_TYPE;
 }
 
 // A page or picture that can carry script, served from where people keep files rather than
-// from the interface or the games shelf (plan 6.3 §4.4): the browser shows it on an origin of
-// its own with no script (CSP sandbox), so it can't read Nomad's storage or act as the admin.
-// Only the exact spellings the interface links to count as trusted; an odd spelling ("//Games",
-// "/games") is sandboxed, never trusted. markup: the reply's type is HTML, XHTML, SVG or XML.
+// from the interface (plan 6.3 §4.4): the browser shows it on an origin of its own with no
+// script (CSP sandbox), so it can't read Nomad's storage or act as the admin. Only the exact
+// spelling the interface links to counts as trusted; an odd spelling ("//assets", "/ASSETS")
+// is sandboxed, never trusted. markup: the reply's type is HTML, XHTML, SVG or XML.
 // No allocation.
 static inline bool nomadDocNeedsSandbox(const String &path, bool markup) {
   if (!markup) return false;
   if (path.length() > 1 && path.indexOf('/', 1) < 0) return false;            // a root file: the interface
-  return !(path.startsWith("/assets/") || path.startsWith("/EmulatorJS/") || path.startsWith("/Games/"));
+  return !path.startsWith("/assets/");
 }
 
 // A write a signed-in admin may make, but only with the password typed in the last few minutes
 // (plan 6.3 §4.5): what the pages load code from or a browser would run (the interface,
-// .html/.js/.svg anywhere, /Games included), anything that might be an 8.3 alias of one, and
+// .html/.js/.svg anywhere), anything that might be an 8.3 alias of one, and
 // the card's root layout. The theme and the UI config (/.system-*) stay prompt-free, as do
 // media and documents.
 static inline bool nomadWriteNeedsConfirm(const String &raw) {
   if (!isCleanWritePath(raw) || isSystemPath(raw) || nomadReadBlocked(raw)) return false;
   const String c = canonicalPath(raw);
   if (c == "/") return false;
-  return hasShortNameAlias(raw) || isInterfacePath(raw) || isActiveContent(raw) || (isRootEntry(raw) && !(c == "/.whiteboard"));
+  return hasShortNameAlias(raw) || isInterfacePath(raw) || isActiveContent(raw) || isRootEntry(raw);
 }
 
 static inline int nomadWriteStatus(NomadWriteVerdict v) {
@@ -469,65 +418,6 @@
 // ESPAsyncWebServer's AsyncCallbackWebHandler::canHandle accepts a route itself or
 // anything under it (url.startsWith(route + "/")), so a guard keyed on a route has to
 // match the same set: POST /delete/x reaches the /delete handler.
-// ---------------------------------------------------------------------------------
-// ZIM archive parts.
-//
-// /Archive/.nomad-zim/manifest.json names the files that make up each archive, and the
-// archive server opens them on its own task, where no request URL names them and the rules
-// above never see them. The manifest is just a file on the card (edited on a PC, in USB
-// mode, or through a write route), so without this a manifest listing
-// "/config/settings.json" as a "part" would have the hotspot password, the home WiFi
-// password and the admin key served out under /zimview/. The card tools only ever write
-// "/Archive/<name>.zim" or the split parts "/Archive/<name>.zimaa" ... ".zimzz", so that is
-// all a manifest may name: one archive's files directly under /Archive, nothing else.
-static const int NOMAD_ZIM_MAX_PARTS = 64;   // 26*26 are possible; real split archives use a handful
-
-// One part's name: the stem, and the suffix -1 for name.zim or 0..675 for name.zimaa..zimzz.
-// Decided on the folded path SdFat would open, so "/ARCHIVE/X.ZIMAA" and "/Archive//x.zimaa"
-// count, while "/Archive/sub/x.zim", "X~1.ZIM" and anything under /config don't.
-static inline bool nomadZimPartName(const String &raw, String &stem, int &suffix) {
-  if (raw.length() == 0 || raw.charAt(0) != '/') return false;
-  if (!isCleanWritePath(raw) || nomadReadBlocked(raw) || hasShortNameAlias(raw)) return false;
-  const String c = canonicalPath(raw);
-  if (!c.startsWith("/archive/")) return false;
-  const String name = c.substring(9);
-  const int n = name.length();
-  if (n < 5 || name.indexOf('/') >= 0 || name.charAt(0) == '.') return false;
-  if (name.substring(n - 4) == ".zim") {
-    stem = name.substring(0, n - 4);
-    suffix = -1;
-  } else if (n > 6 && name.substring(n - 6, n - 2) == ".zim") {
-    const char a = name.charAt(n - 2), b = name.charAt(n - 1);
-    if (a < 'a' || a > 'z' || b < 'a' || b > 'z') return false;
-    stem = name.substring(0, n - 6);
-    suffix = (a - 'a') * 26 + (b - 'a');
-  } else {
-    return false;
-  }
-  return stem.length() > 0;
-}
-
-// The whole list: one .zim on its own, or one archive's split parts (same stem) in strictly
-// rising order, 1..NOMAD_ZIM_MAX_PARTS of them. Feed every path to nomadZimPartAdd, then ask
-// nomadZimPartsOk. Any bad name, a second stem, a repeat, a step backwards, or a .zim mixed
-// with split parts spoils the whole list: the archive is then treated as damaged.
-struct NomadZimPartCheck {
-  String stem;
-  int first = -2, last = -2, n = 0;
-  bool ok = true;
-};
-static inline void nomadZimPartAdd(NomadZimPartCheck &k, const String &raw) {
-  if (!k.ok) return;
-  if (++k.n > NOMAD_ZIM_MAX_PARTS) { k.ok = false; return; }
-  String stem;
-  int suffix = -2;
-  if (!nomadZimPartName(raw, stem, suffix)) { k.ok = false; return; }
-  if (k.n == 1) { k.stem = stem; k.first = k.last = suffix; return; }
-  if (suffix < 0 || k.first < 0 || !(stem == k.stem) || suffix <= k.last) { k.ok = false; return; }
-  k.last = suffix;
-}
-static inline bool nomadZimPartsOk(const NomadZimPartCheck &k) { return k.ok && k.n >= 1; }
-
 static inline bool nomadRouteMatches(const String &url, const char *route) {
   if (url == route) return true;
   const int n = (int)strlen(route);
```

#### 4.1.1 The `.ino` lines this forces (owned by the `.ino` guides; listed so they land in the same commit)

- `.ino:6708`: `return !isCommunityPath(root) && !SD_MMC.exists(root);` → `return !SD_MMC.exists(root);`
- `.ino:6711-6728`: delete `nomadWhiteboardLayers()` (its comment and body). Its only caller is the `/save` block below.
- `.ino:7764-7782`: the whole `if (!signedIn) { ... }` visitor block in `/save` (it uses `nomadVisitorSaveMax`, `nomadIsWhiteboardLayer`, `NOMAD_WB_MAX_LAYERS`, `nomadWhiteboardLayers`) becomes:

  ```cpp
    // nothing on the card is a visitor's to /save: the guard refuses it first, this is the backstop
    if (!signedIn) return request->send(401, "text/plain", "Admin login required");
  ```

  Once the guard edit is in, no visitor `/save` reaches the handler at all: `/save` is `NV_SAVE`, and the only visitor page left allows `NV_CREATE` only.
- `.ino:2496-2503` (`visitorPageOn`, "games" branch and comment): wording only, for the `.ino` guides.

Trial B carried exactly these `.ino` edits.

### 4.2 `NomadGuardWeb.h` (read in full)

- `:147-149` (the preflight exception for archive pages). Current:

  ```cpp
      // no preflight is granted, except an archive page's to its own archive (D11): /zimview/
      // has its own OPTIONS route, which never allows credentials
      if (r->method() == HTTP_OPTIONS) return !r->url().startsWith("/zimview/");
  ```

  New:

  ```cpp
      // no preflight is granted (Play on TV adds its one exception in handleRequest)
      if (r->method() == HTTP_OPTIONS) return true;
  ```

  **Keeping it would be less safe.** With `NomadZimServe.h` gone nothing registers `OPTIONS /zimview/*`, so such a request would fall through to whatever else matches instead of getting the front handler's bare `204 Allow`. Play on TV's preflight is unaffected: it runs inside `handleRequest` (`:169-175`, `g_nomadPreflightHook`).
- Everything else: unchanged. `kNomadWriteRoutes` (`:80-86`): `/save` stays (the admin file editor `assets/nomad-files.js:304` and `theme-manager.js:138` use it), and `/upload-cancel` stays (Gallery uploads, `nomad-utils.js:1368`).

### 4.3 `NomadUsage.h` (read in full): the positional page counts

`USAGE_PAGES = sizeof(kMenuPages)/...` (`:25`) uses the `.ino`'s `kMenuPages` (`.ino:2470-2471`: movies, shows, music, books, gallery, files, games, maps, archive, translate, cookbook, workshop, chat). `/config/usage.json` stores `"pages"` as a **positional array** (`:104-105`) and reads it back the same way (`:148-149`).

When the `.ino` guides shrink `kMenuPages` to movies, shows, music, gallery, the first boot of the new firmware reads the old file as follows:

- index 3, Books' count, lands on **gallery**;
- gallery's own count, index 4, is dropped;
- the next save writes the wrong numbers for good.

The fix: version 2 of the file keeps the counts **by name**, and a v1 file is read through the old order. The API answer (`GET /api/usage`) already uses names (`:114`), so `admin.js` is unaffected. Diff (compiled in trial B):

```diff
diff --git a/firmware/JcorpNomadProject/NomadUsage.h b/firmware/JcorpNomadProject/NomadUsage.h
index 5264f13..100072d 100644
--- a/firmware/JcorpNomadProject/NomadUsage.h
+++ b/firmware/JcorpNomadProject/NomadUsage.h
@@ -49,6 +49,14 @@ static int usageResetKind() {
   }
 }
 static UsageTop *g_useTop = nullptr;     // all time, in PSRAM
+// Before v2, /config/usage.json kept the page counts by place, in this order (the menu's then).
+// They are read back by name, so a menu with fewer pages keeps each count with its own page.
+static const char *const kUsagePagesV1[] = { "movies", "shows", "music", "books", "gallery", "files", "games",
+                                             "maps", "archive", "translate", "cookbook", "workshop", "chat" };
+static int usagePageIndex(const char *key) {
+  for (int i = 0; i < USAGE_PAGES; i++) if (key && !strcmp(key, kMenuPages[i])) return i;
+  return -1;
+}
 static volatile bool g_useDirty = false;
 static uint32_t g_useSampleMs = 0, g_useSavedMs = 0;
 static portMUX_TYPE g_useMux = portMUX_INITIALIZER_UNLOCKED;
@@ -91,7 +99,7 @@ static String usageJson(bool forFile) {
   portENTER_CRITICAL(&g_useMux); now = g_useNow; before = g_useBefore; portEXIT_CRITICAL(&g_useMux);
   now.peak = max(now.peak, (uint32_t)getConnectedUserCount());   // between samples, right now counts too
   JsonDocument d;
-  d["v"] = 1;
+  d["v"] = forFile ? 2 : 1;   // the file: v2 keeps the page counts by name
   const uint64_t sent = now.staticBytes + usageMediaBytes();
   if (forFile) {
     // the file holds the all-time totals, this start included
@@ -101,8 +109,8 @@ static String usageJson(bool forFile) {
     d["peak"] = max(before.peak, now.peak);
     d["plays"] = before.plays + now.plays;
     d["bytes"] = before.staticBytes + sent;
-    JsonArray pg = d["pages"].to<JsonArray>();
-    for (int i = 0; i < USAGE_PAGES; i++) pg.add(before.pages[i] + now.pages[i]);
+    JsonObject pg = d["pages"].to<JsonObject>();
+    for (int i = 0; i < USAGE_PAGES; i++) pg[kMenuPages[i]] = before.pages[i] + now.pages[i];
   } else {
     JsonObject n = d["now"].to<JsonObject>();
     n["up"] = millis() / 1000; n["peak"] = now.peak; n["plays"] = now.plays; n["bytes"] = sent;
@@ -145,8 +153,19 @@ static void nomadUsageLoad() {
       g_useBefore.peak = d["peak"] | 0;
       g_useBefore.plays = d["plays"] | 0;
       g_useBefore.staticBytes = d["bytes"] | (uint64_t)0;
-      JsonArray pg = d["pages"];
-      for (int i = 0; i < USAGE_PAGES && i < (int)pg.size(); i++) g_useBefore.pages[i] = pg[i] | 0;
+      if (d["pages"].is<JsonObject>()) {           // v2: by name
+        for (JsonPair kv : d["pages"].as<JsonObject>()) {
+          const int i = usagePageIndex(kv.key().c_str());
+          if (i >= 0) g_useBefore.pages[i] = kv.value() | 0;
+        }
+      } else {                                     // v1: by place, in kUsagePagesV1's order
+        JsonArray pg = d["pages"];
+        const int n = sizeof(kUsagePagesV1) / sizeof(kUsagePagesV1[0]);
+        for (int k = 0; k < n && k < (int)pg.size(); k++) {
+          const int i = usagePageIndex(kUsagePagesV1[k]);
+          if (i >= 0) g_useBefore.pages[i] = pg[k] | 0;
+        }
+      }
       JsonArray top = d["top"];
       for (int i = 0; i < USAGE_TOP && i < (int)top.size() && g_useTop; i++) {
         strlcpy(g_useTop[i].path, top[i][0] | "", sizeof(g_useTop[i].path));
```

A downgrade after this change reads `pages` as an empty array: page counts start over and nothing else is lost. Note this in the release notes. If the `.ino` guides keep `kMenuPages` unchanged, the edit is harmless.

### 4.4 `NomadSupport.h` (read in full)

- `:79` `kLoopSteps` index 15 is `"chat"`, named by `LOOP_AT(15)` at `.ino:9184`. The index is stored in RTC memory (`g_runLoopAt`, `:74`) and printed after a hang restart (`:208`, `:327`). **Do not delete the entry**: that would renumber `"menu"`/`"idle"` (`LOOP_AT(16)`, `LOOP_AT(17)`). Replace it with a placeholder: `"tasks", "chat", "menu", "idle" };` → `"tasks", "-", "menu", "idle" };   // 15 was chat: the numbers stay`.
- `:36-37` comment "support, no archives, no chat history, no storage breakdown" → "support, no storage breakdown". The `g_safeDeep` user it describes (`nomadZimRegister`) is gone. Level-2 safe mode keeps its other effects in the `.ino`.

### 4.5 `NomadHealth.h`

- `:342` `const char *buckets[] = { "Movies", "Shows", "Files", "Gallery" };` → `{ "Movies", "Shows", "Gallery" };`. "Check videos" reads `/.system-index/<bucket>.index.ndjson`. Once the Files bucket stops being indexed (the `.ino` guides), a missing index is harmless, but its name would still appear in the result's `buckets` note. Videos left in `/Files` on old cards are then not checked. They remain reachable only through the admin file browser.

### 4.6 `NomadClock.h`: comments, and a behaviour question

- `:1-3` currently say: "the time of day for the chat page ... the chat page sends its phone's once a visit, and each message carries one. Only chat uses it". That is already wrong at baseline: `NomadAuth.h:78, 253, 280, 321` time admin sessions with it, and `NomadAuth.h:637` feeds it at sign-in. Replace with:

  ```cpp
  // NomadClock.h - the time of day, with no clock chip and no internet. Phones know the time:
  // the admin's sign-in sends its phone's (NomadAuth.h), and any page may POST /api/clock.
  // It times kept admin sign-ins; file dates and the rest keep the fixed date.
  ```

- **Behaviour (owner and `.ino` guides).** The only page that POSTs `/api/clock` is `SD_Card_Template/chat.html:99` (grep over the template). Once Chat goes, phone time arrives only at admin sign-in (`NomadAuth.h:635-637`). The clock is saved and restored across restarts (`.ino:228-231, 6848`), and only moves forward from one phone, so kept sign-ins (30 days, `NomadAuth.h:23-25`) still work. But the clock will be less accurate on a unit nobody signs into. Options:
  - (a) accept this;
  - (b) move the one-line ping from `chat.html:99` into a kept shared script (for example `nomad-utils.js` or `index.html`); this belongs to the interface guides.

  `POST /api/clock` itself (`.ino:8798-8812`) should **stay**: it is anonymous, cheap and rate-safe.

### 4.7 Optional module S: the status screen's media kinds

The status screen's card ring (`NomadStatus.*`, `.ino:5220-5242`) shows space per top folder, with an icon and colour per kind for 13 kinds.

- **If skipped:** everything still builds. Old cards with `/Books`, `/Maps` and so on still show those names, which is truthful about what is on the card.
- **If done:** the removed kinds fold into "Other". Trial B did this and built.

Steps:

1. `NomadStatus.h:30-34` and `NomadStatus.cpp` as in the diff below.
2. Delete `tools/screen/icons/k-{books,games,maps,archive,cookbook,workshop,translate,files}.svg`.
3. Regenerate: `python3 tools/screen/icongen.py firmware/JcorpNomadProject/nomad_status_icons.c`. This needs Inkscape, **which is not installed on this machine**. The generator emits one block per SVG in sorted order (`icongen.py:52-62`), so deleting the eight `nomad_icon_k_<kind>_map[]` + `lv_img_dsc_t` blocks gives the same bytes. Trial B did exactly that; verify with a real regeneration when Inkscape is available.
4. `tools/screen/preview/preview.cpp:77-85` uses the removed `SK_*` values. Rewrite the two multi-kind demo states with `SK_MOVIES`, `SK_SHOWS`, `SK_MUSIC`, `SK_GALLERY` and `SK_OTHER`.

`.ino:5220-5242` is written against `SK_COUNT`/`STATUS_SEGS` and needs no change. Flash saved: 8 × 576 B icons + tables ≈ 4.8 KB.

```diff
diff --git a/firmware/JcorpNomadProject/NomadStatus.cpp b/firmware/JcorpNomadProject/NomadStatus.cpp
index e85de58..496c5f7 100644
--- a/firmware/JcorpNomadProject/NomadStatus.cpp
+++ b/firmware/JcorpNomadProject/NomadStatus.cpp
@@ -23,15 +23,7 @@ LV_IMG_DECLARE(nomad_icon_check);
 LV_IMG_DECLARE(nomad_icon_k_movies);
 LV_IMG_DECLARE(nomad_icon_k_shows);
 LV_IMG_DECLARE(nomad_icon_k_music);
-LV_IMG_DECLARE(nomad_icon_k_books);
 LV_IMG_DECLARE(nomad_icon_k_gallery);
-LV_IMG_DECLARE(nomad_icon_k_games);
-LV_IMG_DECLARE(nomad_icon_k_maps);
-LV_IMG_DECLARE(nomad_icon_k_archive);
-LV_IMG_DECLARE(nomad_icon_k_cookbook);
-LV_IMG_DECLARE(nomad_icon_k_workshop);
-LV_IMG_DECLARE(nomad_icon_k_translate);
-LV_IMG_DECLARE(nomad_icon_k_files);
 LV_IMG_DECLARE(nomad_icon_k_other);
 LV_IMG_DECLARE(nomad_logo_status);   // the logo (brand/travel-mark.svg), drawn at LOGO_W x LOGO_H
 
@@ -61,28 +53,16 @@ static const int ICON_TOP = 26;          // every icon page puts its icon here,
 struct KindInfo { const char *name; const lv_img_dsc_t *icon; };
 static const KindInfo kKinds[SK_COUNT] = {
   { "Movies", &nomad_icon_k_movies },   { "Shows", &nomad_icon_k_shows },
-  { "Music", &nomad_icon_k_music },     { "Books", &nomad_icon_k_books },
-  { "Gallery", &nomad_icon_k_gallery }, { "Games", &nomad_icon_k_games },
-  { "Maps", &nomad_icon_k_maps },       { "Archive", &nomad_icon_k_archive },
-  { "Cookbook", &nomad_icon_k_cookbook }, { "Workshop", &nomad_icon_k_workshop },
-  { "Translate", &nomad_icon_k_translate },
-  { "Files", &nomad_icon_k_files },     { "Other", &nomad_icon_k_other },
+  { "Music", &nomad_icon_k_music },     { "Gallery", &nomad_icon_k_gallery },
+  { "Other", &nomad_icon_k_other },
 };
-// One colour per kind, the same on every card. Shows, Movies, Music and Books take the colours of
-// the apps that fetch them (Sonarr, Radarr, Lidarr, Readarr: their logos), the rest one hue each.
+// One colour per kind, the same on every card. Shows, Movies and Music take the colours of the
+// apps that fetch them (Sonarr, Radarr, Lidarr: their logos), Gallery a hue of its own.
 static const uint32_t s_kindColor[SK_COUNT] = {
   0xffc230,   // Movies   Radarr yellow
   0x00ccff,   // Shows    Sonarr blue
   0x009252,   // Music    Lidarr green
-  0x8e2222,   // Books    Readarr red
   0xe83e8c,   // Gallery  pink
-  0x9b6dff,   // Games    purple
-  0x20c997,   // Maps     teal
-  0xfd7e14,   // Archive  orange
-  0xc08457,   // Cookbook tan
-  0xa9e34b,   // Workshop lime
-  0x748ffc,   // Translate indigo
-  C_MUTED,    // Files    slate
   C_SECONDARY // Other    grey
 };
 
@@ -173,9 +153,7 @@ extern "C" uint8_t statusKindForFolder(const char *top) {
   if (!top) return SK_OTHER;
   while (*top == '/') ++top;
   static const struct { const char *folder; uint8_t kind; } map[] = {
-    { "Movies", SK_MOVIES }, { "Shows", SK_SHOWS }, { "Music", SK_MUSIC }, { "Books", SK_BOOKS },
-    { "Gallery", SK_GALLERY }, { "Games", SK_GAMES }, { "EmulatorJS", SK_GAMES }, { "Maps", SK_MAPS },
-    { "Archive", SK_ARCHIVE }, { "Cookbook", SK_COOKBOOK }, { "Workshop", SK_WORKSHOP }, { "Translate", SK_TRANSLATE }, { "Files", SK_FILES },
+    { "Movies", SK_MOVIES }, { "Shows", SK_SHOWS }, { "Music", SK_MUSIC }, { "Gallery", SK_GALLERY },
   };
   for (const auto &e : map)
     if (!strcasecmp(top, e.folder)) return e.kind;
diff --git a/firmware/JcorpNomadProject/NomadStatus.h b/firmware/JcorpNomadProject/NomadStatus.h
index 738ed42..139ef3a 100644
--- a/firmware/JcorpNomadProject/NomadStatus.h
+++ b/firmware/JcorpNomadProject/NomadStatus.h
@@ -28,10 +28,9 @@ enum : uint8_t {
 };
 // kinds of media on the card, by top folder
 enum StatusKind : uint8_t {
-  SK_MOVIES = 0, SK_SHOWS, SK_MUSIC, SK_BOOKS, SK_GALLERY, SK_GAMES, SK_MAPS, SK_ARCHIVE,
-  SK_COOKBOOK, SK_WORKSHOP, SK_TRANSLATE, SK_FILES, SK_OTHER, SK_COUNT
+  SK_MOVIES = 0, SK_SHOWS, SK_MUSIC, SK_GALLERY, SK_OTHER, SK_COUNT
 };
-#define STATUS_SEGS 13   // one piece for every kind, so a big kind is never folded into Other
+#define STATUS_SEGS 5    // one piece for every kind, so a big kind is never folded into Other
 
 struct StatusSeg {
   uint8_t kind;         // StatusKind
```

### 4.8 Comment-only edits

- `NomadBrand.h:4`: "its maker, the OPDS catalogue reading apps show, the pages the firmware builds" → "its maker, the pages the firmware builds".
- `NomadSD.cpp:316-318`: "this uses the same fixed epoch plus uptime as the OPDS timestamps" → "this uses a fixed epoch plus uptime".
- `NomadPageBody.h:12-13`: delete the sentence "The archive server reads the card the same way."
- `NomadBench.h:982`: "film and archive replies" → "film replies". This is only built with `-DNOMAD_BENCH=1`. `NomadBench.h:537, 937-944` use `/Files/z...` as scratch test folders. Optionally change them to `/Gallery/z`, but that would put bench junk into an indexed media folder, so keeping `/Files/z` is the better choice.
- `NomadUpdate.h:23-24`, `NomadUiManifest.h:67-68` mention `/EmulatorJS`: **keep**, because the rule they describe is kept (§4.1).

---

## 5. Shared touchpoints: the policy headers reviewed rule by rule

| Header | Entries naming a removed section | Result |
|---|---|---|
| `NomadGuard.h` | `/emulatorjs` (`:165`), `/.whiteboard` (`:172-178, 307, 344-357, 386, 393-395, 429`), files/cookbook (`:305-306, 338-342, 362, 396-399`), `/EmulatorJS/` and `/Games/` trust (`:417`), ZIM parts (`:472-529`) | §4.1 |
| `NomadGuardWeb.h` | `/zimview/` OPTIONS (`:147-149`) | §4.2. The brief put this exception in `NomadNetGuard.h`; **it is in `NomadGuardWeb.h`** |
| `NomadNetGuard.h` | none (host names, cross-site writes, SSDP gate) | UNCHANGED |
| `NomadLimit.h` | Knows `/api/update/stage`, `/api/firmware/stage`, `/upload` (multipart), `/api/update/manifest` (384 KiB), `/save` (256 KiB), else 16 KiB (`:24-29`). No removed route | UNCHANGED. `/save` stays for the admin editor and themes |
| `NomadAuth.h` | none. It has no per-section route gating (that lives in the `.ino`) | UNCHANGED |
| `NomadUsage.h` | Page names come from `.ino` `kMenuPages`, saved by position | §4.3 |
| `NomadActivity.h` | none (generic per-file rows; device names from User-Agent) | UNCHANGED |
| `NomadSupport.h` | `kLoopSteps` "chat" (`:79`), comment `:37`. No "shows/archive/DLNA" support-file fields name a removed section: `dlna` stays | §4.4 |
| `NomadPageBody.h` | Comment `:13` only. The server-made pages it serves are generic | §4.8 |
| `NomadBench.h` | `/Files/z` test dir, "archive replies" comment | §4.8 |
| `NomadHealth.h` | Bucket "Files" (`:342`) | §4.5 |
| `NomadUpdate.h`, `NomadUiManifest.h` | `/EmulatorJS` in comments; `nomadUpdatablePath` via `isInterfacePath` | UNCHANGED (keep). **Interface** for update and removal: root files with an extension, `/assets/**`, `/EmulatorJS/**`. **Not interface:** `/Games/**`, `/Maps/**`, `/Archive/**`, `/Books/**`, `/Files/**`, `/Cookbook/**`, `/Workshop/**`, `/Translate/**`, `/.whiteboard`, `/.chat`, `/.system-*`, `/config`. A signed list **cannot delete sample content or people's files in those folders**, so the field-cleanup design (brief §3) must use some other mechanism for them, or leave them |
| `NomadDLNA.cpp` | Serves `/Movies`, `/Shows`, `/Music`, `/Gallery` only (`:293-298`) | UNCHANGED (confirmed) |
| `NomadCast.h`, `NomadCastCore.h` | none | UNCHANGED |
| `NomadSD.cpp` | OPDS comment `:317` | §4.8 |
| `NomadReadAhead.h` | none | UNCHANGED |
| `NomadBrand.h` | OPDS comment `:4` | §4.8 |
| `NomadSetupPage.h` | none (the /setup page text is generic) | UNCHANGED |
| `NomadStatus.h/.cpp` | 8 removed kinds | §4.7 (optional) |
| `NomadClock.h` | Chat comments; chat was its feed | §4.6 |

For the `.ino` guides, these `.ino` tables are shared with this guide's headers: `kMenuPages` / `kMenuPageNames` (`.ino:2470-2477`, read by NomadUsage), `pageIndexForFile` (`.ino:2521-2535`), `visitorPageOn` (`.ino:2498`), the `/save` handler (`.ino:7746-7795`), the status ring (`.ino:5220-5242`), `LOOP_AT(15)` (`.ino:9184`), `/api/clock` (`.ino:8797`).

---

## 6. Firmware impact

### 6.1 Routes removed (all registered inside the deleted headers)

| Method | Path | Handler |
|---|---|---|
| GET | `/api/chat` | `NomadChat.h:322` |
| POST | `/api/chat/clear` | `NomadChat.h:344` |
| POST | `/api/chat` | `NomadChat.h:357` |
| POST | `/api/party/create`, `/join`, `/sync`, `/item`, `/vote`, `/pick`, `/leave`, `/end` | `NomadParty.h:497-504` |
| GET | `/api/party/state` | `NomadParty.h:505` |
| GET, HEAD | `/zimview/*` | `NomadZimServe.h:836` |
| OPTIONS | `/zimview/*` | `NomadZimServe.h:840` |
| GET | `/api/zimserve` | `NomadZimServe.h:850` |

That makes 15 registrations: 3 for chat, 9 for party, 3 for ZIM.

### 6.2 Tasks, queues, mutexes, memory

| Module | When | What | Where |
|---|---|---|---|
| ZimServe | Boot, in `setup()`, unless `g_safeDeep` (`.ino:8794`) | `nzim::Clusters` object; **arena `claim()` = 2 × 2304 KiB = 4,718,592 B (72 × 64 KiB pages)**, kept for good (`NomadZimServe.h:820-825`, `NomadZimCore.h:316-322, 342, 493-503`); `_owner` 144 B; unpin counters 48 × 2 B | PSRAM |
| ZimServe | Boot | Queues `g_q` 96 × 8 B and `g_uq` 192 × 8 B (`:827-828`); tasks "zim" (12 KiB stack, prio 3, core 1) and "unzip" (12 KiB, prio 2, core 0) via `nomadCreateTask` (PSRAM stack, internal-RAM fallback, `.ino:319-327`); page-policy block 640 B (`:834`) | PSRAM |
| ZimServe/Core | On use | Up to 2 zstd decoder contexts (~230 KB each, `NomadZimCore.h:13-16`) + 2 × 16 KiB input; per open archive (max 6) a 64 KiB URL cache (512 × 128 B) and its mime list; the manifest text (≤ 4 MB); copies of small files ≤ 1.5 MiB total | PSRAM |
| ZimServe | On use | File handles, `std::vector`/`std::map` nodes, per-read 4 KiB DMA buffer (transient) | internal RAM |
| Chat | Boot (`nomadChatRegister`) | Ring of 500 `ChatMsg` (64 B each on xtensa) = 32,000 B, plus each name and text exact-sized | PSRAM |
| Chat | Boot / use | Mutex; `g_chatRate` map ≤ 64 nodes; `/.chat/log.jsonl` read at boot (card time) and appended once a second from `loop()` | internal RAM, card |
| Party | Boot (`nomadPartyRegister`) | 4 × `Party` (5,408 B each on xtensa: 456 B item + 10 × 456 B picks + 10 × 32 B members) = 21,632 B; one mutex | PSRAM |
| All four | Static | 272 B of `.bss`/`.data` (trial A: "Global variables" 142,864 → 142,592 B) | internal RAM |

There are no NVS keys in these modules. Card files: `/.chat/log.jsonl`, `/.chat/log.jsonl.tmp`, `/.chat/chat_*.json` (legacy import), and `/Archive/.nomad-zim/manifest.json` plus `/Archive/*.zim*` (read only).

### 6.3 Size (measured, not estimated)

| Build | App image | Slot use | Sketch (arduino-cli) | Globals |
|---|---|---|---|---|
| Baseline `ecaa43c` (`scratchpad/baseline-dist`, another agent's build) | 2,355,520 B | 74.9% | 2,355,275 B | 142,864 B |
| Trial A: delete the 22 files + 9 `.ino` lines | **2,224,368 B** | **70.7%** | 2,224,111 B | 142,592 B |
| Trial B: A + §4.1-4.5 + §4.1.1 + module S | 2,217,680 B | 70.5% | 2,217,427 B | 142,320 B |

Both trials used `tools/build.sh --board s3-usba` (dev mode, pinned profile, toolchain at `~/.cache/nomad-toolchain`). They ran on private git copies in `scratchpad/agents/13/trial` and `trialB`. **s3-usbc was not built**; it differs only by `-DBOARD_USB_C=1`, so expect the same delta. The `.ino` guides will remove more (menu tiles, routes, OPDS...), so the final figure will be lower still. Get the real number from `tools/build.sh` after all the guides land.

**Where the size check lives:** `tools/build.sh:40` `SLOT_BYTES=3145728`, `:363-365` (hard fail above the slot, a warning above 90%). `build_info.py` records `slotBytes`/`appBytes` into `build-info.json`. No other check exists.

### 6.4 Compile-order hazards (what kept code got only from a removed header)

Trial A is the proof: deleting the four headers and the two folders, with only the 9 forced `.ino` lines removed, compiles and links with the pinned toolchain. Each item below was also checked by hand:

| What a removed header brought in | Who could have depended on it | Status |
|---|---|---|
| `NomadZimServe.h:21-24` `<memory> <new> <atomic> <map>` | `NomadCast.h` (included after it, `.ino:6564`) | Safe. `NomadCast.h:27-35` includes `<memory> <new> <deque>` and `NomadCastCore.h`, which brings `<vector> <string> <utility>`. The `.ino` includes `<vector> <algorithm> <atomic> <memory>` at `:240-243` and `<map>` at `:502, 3271`, all long before `:6561` |
| `NomadZimServe.h:26` `#include "NomadGuard.h"` | everything | Safe. NomadGuard.h first comes in through `NomadGuardWeb.h:14` at `.ino:33`; it is also `#pragma once` |
| `NomadChat.h:16-23` `<algorithm> <map> <vector> <esp_random.h> <esp_heap_caps.h>` | NomadCast.h, `.ino` after `:6563` | Safe. Already included earlier, and `NomadCast.h` uses none of `esp_random`/`std::sort`/`std::map`/`std::atomic` (grep). `<esp_random.h>` also comes from `NomadAuth.h:41` and `NomadStorageHealth.h:18` |
| `NomadParty.h:28-32` `<esp_random.h> <esp_heap_caps.h> <ArduinoJson.h>` | | Safe, for the same reasons |
| Macros `ZSTD_STATIC_LINKING_ONLY` (`NomadZimCore.h:29`), `XZ_INTERNAL_CRC32` (`NomadZimServe.h:27`), `CHAT_*` (`NomadChat.h:25-31, 291-292`), `PARTY_HOST_OR_FAIL` (`NomadParty.h:302`), enums `VOTE_*`/`MODE_*` (`NomadParty.h:44-45`) | anything after `:6561` | Safe. Grepped the `.ino` and `NomadCast*.h`: no use. `MEDIA_MODE` in `boot_mode.h` is unrelated |
| Helpers `nomadAnswerUnanswered`, `webLogf`, `nomadCreateTask`, `streamDmaFree`, `nomadFillStalled`, `g_bench*` | defined in kept files, used by removed ones | Safe. All still used by kept code: `nomadAnswerUnanswered` 4× in the `.ino`; the others by the `.ino` media path |
| Forward declarations / `typedef`s | | none: the removed headers declare nothing that kept code uses (`PartyBodyFn`, `zimsrv::*`, `nzim::*`, `ChatMsg` are only used inside them) |

**Hazards created by the edits in this guide** (ordering, not missing includes):

1. The `NomadGuard.h` edit removes `isCommunityPath`, `nomadVisitorSaveMax`, `nomadIsWhiteboardLayer` and `NOMAD_WB_MAX_LAYERS`, which are used at `.ino:6708, 7768, 7777-7778`. Land it in the same commit as §4.1.1, or the sketch fails to compile.
2. It also removes `NomadZimPartCheck`/`nomadZimPart*`. If the guard edit lands **before** `NomadZimServe.h` is deleted, `NomadZimServe.h:246-251` fails to compile. Delete ZimServe first or in the same commit.
3. `guardtest.cpp` uses `nomadVisitorSaveMax` and `nomadZimPart*`, so it must change with the guard (§8).
4. `NomadUsage.h:25` needs `kMenuPages` declared before `.ino:2684`. That stays true (`.ino:2470`); this is a data hazard, not a compile one (§4.3).
5. Module S: `STATUS_SEGS` must equal `SK_COUNT` (comment at `.ino:5235`), and `StatusMsg` changes size. Every user is in this one build, so nothing else is affected. `tools/screen/preview/preview.cpp` does break until it is edited (not in CI).

---

## 7. Units and cards already in the field

- **Firmware only:** a unit updated to this firmware simply stops answering `/api/chat*`, `/api/party/*`, `/zimview/*` and `/api/zimserve`. These fall to the not-found handler. Old cached pages that call them get errors; the interface guides decide what those pages become.
- **`/.chat/` on the card** (logs written by the firmware) and **`/.whiteboard/`** stay as dead data. With §4.1 both are admin-only to change. They are not interface paths, so a signed list cannot remove them. The admin file browser can.
- **`/Archive/*.zim` and `.nomad-zim/`** stay as people's files and are no longer served. A manifest naming `/config/settings.json` is harmless now, because nothing opens manifest parts any more.
- **`/config/usage.json`** is converted from v1 to v2 on its next save, without losing counts (§4.3).
- **RTC loop step 15** shows as "-" (§4.4).
- **Interface removal:** `/EmulatorJS/**` and `/assets/**` (maps fonts, zim-frame.js...) can be deleted through `tools/ui-removed.txt`, because §4.1 keeps `/emulatorjs` an interface path. This counts against the 512-remove limit; that question belongs to the interface guides.

---

## 8. Tests

Baseline, run today on a private copy (`git archive HEAD`) in `scratchpad/agents/13/tree`:

| Suite | Firmware code it compiles | Today | What happens to it |
|---|---|---|---|
| `tools/guardtest` | `NomadGuard.h`, `NomadNetGuard.h` | 384 passed, 0 failed | **EDIT** (below). After: 319 passed, 0 failed |
| `tools/fwtest` | `NomadFwTrailer.h` (+ `NomadSign.h`) | 329 passed | Unchanged |
| `tools/zimtest` | `NomadZimCore.h`, `src/zstd/zstd_decoder.c` | 107 passed + mutate 1 passed | **DELETE the suite** (2 files) |
| `tools/authtest` | `NomadAuthCore.h` | 30 passed | Unchanged |
| `tools/setuptest` | `NomadSetup.h`; reads `NomadSetupPage.h` text | 39 + 16 + 11 passed | Unchanged |
| `tools/uitest` | `NomadGuard.h`, `NomadSign.h`, `NomadUiManifest.h`, golden over the template | 79 passed (golden: 919 files) | Unchanged. **Re-run with the edited guard: 79 passed.** Its fixtures `/assets/maps/fonts/...` and `/assets/zim-frame.js` (`make_vectors.py:35-36`, `uitest.cpp:117`) are just paths; renaming them to kept assets is optional tidying. Golden's count follows the template, so it changes automatically when the template shrinks |
| `tools/casttest` | `NomadCastCore.h` | 81,413 + 16 passed; fake receiver 20 messages, 0 failed | Unchanged |
| `tools/webtest` (+ `shim/`) | `src/AsyncWebServer/*.cpp`, `NomadLimit.h`; then greps `*.ino *.h *.cpp` for empty request handlers | 55 passed; "no route has an empty request handler" | Unchanged. Its `/Files/...` strings (`webtest.cpp:199, 207, 284-289`) are upload/parser fixtures that never reach the guard, so they stay valid |
| `tools/build/test-plan.sh` | none (`--print-plan`) | 28 passed (run on the git copy) | Unchanged |

Not run by me: `tools/pagetest` (browser, other guides), `tools/release/run.sh`, `tools/updatecfg/check.sh`, `tools/card-tools/run.sh`, shellcheck (not installed).

**guardtest edit.** Exact diff, giving 319 passed / 0 failed against the §4.1 guard:

- Remove the zim helpers and the ZIM block.
- Remove `nomadVisitorSaveMax` cases and the Cookbook and whiteboard blocks.
- Move generic visitor-name cases from `/Files/` to `/Gallery/`, so the rules stay covered.
- Flip Files/Cookbook/whiteboard expectations to `NW_ADMIN`.
- Flip `/Games/`, `/EmulatorJS/` sandbox and `/.whiteboard` confirm.

```diff
--- /home/user/travel/tools/guardtest/guardtest.cpp	2026-11-29 05:48:25.550056062 +0000
+++ guardtest.cpp	2026-11-29 06:10:07.000612310 +0000
@@ -38,14 +38,6 @@
   return want ? (got && !strcmp(got, want)) : got == nullptr;
 }
 
-// the whole manifest list for one archive, as getArc() checks it
-static bool zimParts(std::initializer_list<String> paths) {
-  NomadZimPartCheck k;
-  for (const String &p : paths) nomadZimPartAdd(k, p);
-  return nomadZimPartsOk(k);
-}
-static bool zimPart(const String &p) { return zimParts({p}); }
-
 
 int main() {
   // --- folding matches what SdFat opens
@@ -143,8 +135,8 @@
   T(guest("/Files/. . /x") == NW_BAD_PATH);
   T(guest("/Files\\x.txt") == NW_BAD_PATH);
   T(guest("/Files/a\nb.txt") == NW_BAD_PATH);
-  T(guest("/Files/notes..txt") == NW_OK);                  // dots inside a name are fine
-  T(guest("/Files/.hidden") == NW_TYPE);                   // dotfiles are where pages keep their own data
+  T(guest("/Gallery/notes..txt") == NW_OK);                  // dots inside a name are fine
+  T(guest("/Gallery/.hidden") == NW_TYPE);                   // dotfiles are where pages keep their own data
 
   // --- what only an admin may change
   T(guest("/.system-theme.json") == NW_ADMIN);
@@ -170,14 +162,14 @@
   T(guest("/Gallery/x.html.gz") == NW_ADMIN);              // served as text/html, gzip-encoded
   T(guest("/Files/x.svg.br") == NW_ADMIN);
   T(guest("/Files/x.js.gz.gz") == NW_ADMIN);
-  T(guest("/Files/backup.tar.gz") == NW_OK);
-  T(guest("/Files/notes.txt.gz") == NW_OK);
+  T(guest("/Gallery/backup.tar.gz") == NW_OK);
+  T(guest("/Gallery/notes.txt.gz") == NW_OK);
   T(admin("/index.html") == NW_OK);
   T(admin("/.system-theme.json") == NW_OK);
   T(admin("/Files/page.html") == NW_OK);
 
   // --- what a visitor may add while the page's switch is on (plan 6.2 §4.1)
-  T(guest("/Files/notes.txt") == NW_OK);
+  T(guest("/Files/notes.txt") == NW_ADMIN);                 // Files is no longer a visitor page
   T(guest("/Gallery/IMG_0001.jpg") == NW_OK);
   T(guest("/Gallery/Some Album/x.jpg") == NW_OK);          // inside a visitor page is fine
   T(guest("/Movies/Film (2001).mp4") == NW_ADMIN);         // media folders are the admin's
@@ -186,21 +178,23 @@
   T(guest("/Workshop") == NW_ADMIN);
   T(guest("/New Folder") == NW_ADMIN);
   T(guest("/notes.txt") == NW_ADMIN);
-  T(guest("/Files/My~Notes.txt") == NW_OK);                // '~' alone is not an alias
-  T(guest("/Files/~1.txt") == NW_OK);                      // nothing before the '~'
-  T(guest("/Files/LONGNAME~1.TXT") == NW_OK);              // nine characters: not 8.3
-  T(guest("/Cookbook/Soup.md") == NW_OK);
+  T(guest("/Gallery/My~Notes.txt") == NW_OK);                // '~' alone is not an alias
+  T(guest("/Gallery/~1.txt") == NW_OK);                      // nothing before the '~'
+  T(guest("/Gallery/LONGNAME~1.TXT") == NW_OK);              // nine characters: not 8.3
+  T(guest("/Cookbook/Soup.md") == NW_ADMIN);               // nor Cookbook
   T(guest("/.search-index.json", NV_SAVE) == NW_ADMIN);    // the interface's, not a visitor's
   T(guest("/.chat/room.json", NV_SAVE) == NW_ADMIN);       // chat goes through /api/chat
-  T(guest("/.whiteboard/layer-1.json", NV_SAVE) == NW_TYPE);   // not a layer name the board uses
+  T(guest("/.whiteboard/layer-1.json", NV_SAVE) == NW_ADMIN);   // nor the whiteboard
+  T(guest("/.whiteboard/wb_ab12cd.json", NV_SAVE) == NW_ADMIN);
+  T(guest("/.whiteboard", NV_MKDIR) == NW_ADMIN);   // not a layer name the board uses
 
   // --- and with the admin's switch for that page off
-  T(guestOff("/Files/notes.txt") == NW_GUESTS_OFF);
+  T(guestOff("/Gallery/notes.txt") == NW_GUESTS_OFF);
   T(guestOff("/Movies/Some Show") == NW_ADMIN);
-  T(guestOff("/Cookbook/Soup.md") == NW_GUESTS_OFF);
+  T(guestOff("/Cookbook/Soup.md") == NW_ADMIN);
   T(guestOff("/.chat/room.json", NV_SAVE) == NW_ADMIN);
-  T(guestOff("/.whiteboard/layer-1.json", NV_SAVE) == NW_GUESTS_OFF);
-  T(guestOff("/.whiteboard/wb_ab12.json", NV_SAVE) == NW_GUESTS_OFF);   // Games hidden
+  T(guestOff("/.whiteboard/layer-1.json", NV_SAVE) == NW_ADMIN);
+  T(guestOff("/.whiteboard/wb_ab12.json", NV_SAVE) == NW_ADMIN);
   T(guestOff("/.search-index.json", NV_SAVE) == NW_ADMIN);
 
   // --- trusted metadata: files the firmware, pages or card tools act on are never a visitor's
@@ -227,58 +221,24 @@
     T(guest("/Gallery/IMG_0001.jpg", v) == NW_ADMIN);
     T(guest("/Files/notes.txt", v) == NW_ADMIN);
   }
-  T(guest("/Files/a<b>.txt") == NW_TYPE);
-  T(guest("/Files/what?.txt") == NW_TYPE);
-  T(guest("/Files/a:b.txt") == NW_TYPE);
-  T(guest("/Files/50% off.pdf") == NW_OK);
-  T(guest("/Files/Bob's notes.txt") == NW_OK);
+  T(guest("/Gallery/a<b>.txt") == NW_TYPE);
+  T(guest("/Gallery/what?.txt") == NW_TYPE);
+  T(guest("/Gallery/a:b.txt") == NW_TYPE);
+  T(guest("/Gallery/50% off.jpg") == NW_OK);
+  T(guest("/Gallery/Bob's photo.jpg") == NW_OK);
 
   // --- every spelling SdFat opens is one page and one switch
-  T(pageIs("//Files/x", "files"));
-  T(pageIs("/FILES/x", "files"));
-  T(pageIs("/Files./x", "files"));
+  T(pageIs("//Gallery/x", "gallery"));
+  T(pageIs("/GALLERY/x", "gallery"));
+  T(pageIs("/Gallery./x", "gallery"));
   T(pageIs("/ Gallery/x", "gallery"));
-  T(pageIs("/Cookbook/Soups/x.md", "cookbook"));
-  T(pageIs("/.WhiteBoard/wb_a.json", "games"));
+  T(pageIs("/Files/x", nullptr));                         // sections this build no longer has
+  T(pageIs("/Cookbook/Soups/x.md", nullptr));
+  T(pageIs("/.WhiteBoard/wb_a.json", nullptr));
   T(pageIs("/Filesx/y", nullptr));
   T(pageIs("/Files", nullptr));                            // the folder itself is the root's layout
   T(pageIs("/Movies/x", nullptr));
 
-  // --- Cookbook: recipes may be written, edited and removed
-  T(guest("/Cookbook/Soup.md", NV_DELETE) == NW_OK);
-  T(guest("/Cookbook/Soups/Leek.cook", NV_SAVE) == NW_OK);
-  T(guest("/Cookbook/Pie.json", NV_SAVE) == NW_OK);
-  T(guest("/Cookbook/Pie.MARKDOWN", NV_SAVE) == NW_OK);
-  T(guest("/Cookbook/Pie.txt") == NW_OK);
-  T(guest("/Cookbook/pie.jpg") == NW_TYPE);
-  T(guest("/Cookbook/pie", NV_SAVE) == NW_TYPE);          // no extension
-  T(guest("/Cookbook/pie.html", NV_SAVE) == NW_ADMIN);    // active content, anywhere
-  T(guest("/Cookbook/Soup.md", NV_RENAME) == NW_ADMIN);
-  T(guest("/Cookbook/Soups", NV_MKDIR) == NW_ADMIN);
-  T(guestOff("/Cookbook/Soup.md", NV_SAVE) == NW_GUESTS_OFF);
-
-  // --- the live whiteboard: its folder once, then layers saved and cleared
-  T(guest("/.whiteboard", NV_MKDIR) == NW_OK);
-  T(guest("/.whiteboard/wb_ab12cd.json", NV_SAVE) == NW_OK);
-  T(guest("/.whiteboard/WB_AB12CD.JSON", NV_DELETE) == NW_OK);   // any case
-  T(guest("/.whiteboard/wb_a-b_c.json", NV_SAVE) == NW_OK);
-  T(guest("/.whiteboard/wb_ab12cd.json") == NW_ADMIN);            // CREATE: not an upload target
-  T(guest("/.whiteboard/wb_ab12cd.json", NV_RENAME) == NW_ADMIN);
-  T(guest("/.whiteboard/sub", NV_MKDIR) == NW_ADMIN);
-  T(guest("/.whiteboard", NV_DELETE) == NW_ADMIN);
-  T(guest("/.whiteboard", NV_SAVE) == NW_ADMIN);
-  T(guest("/.whiteboard/wb_.json", NV_SAVE) == NW_TYPE);
-  T(guest("/.whiteboard/wb_abcdefghijklmnopq.json", NV_SAVE) == NW_TYPE);   // 17 characters
-  T(guest("/.whiteboard/wb_abcdefghijklmnop.json", NV_SAVE) == NW_OK);      // 16
-  T(guest("/.whiteboard/wb_a.b.json", NV_SAVE) == NW_TYPE);
-  T(guest("/.whiteboard/x/wb_a.json", NV_SAVE) == NW_TYPE);
-  T(guest("/.whiteboard/wb_a.txt", NV_SAVE) == NW_TYPE);
-  T(guest("/.whiteboard/wb_x.json.html", NV_SAVE) == NW_ADMIN);
-  T(guestOff("/.whiteboard", NV_MKDIR) == NW_GUESTS_OFF);
-  T(nomadVisitorSaveMax("/.whiteboard/wb_a.json") == 32768);
-  T(nomadVisitorSaveMax("/cookbook/soup.md") == 65536);
-  T(nomadVisitorSaveMax("/files/notes.txt") == 0);
-  T(nomadVisitorSaveMax("/cookbook/soup.jpg") == 0);
 
   // --- a signed-in admin may change everything but the root and /config
   T(admin("/Movies/Film (2001).mp4", NV_DELETE) == NW_OK);
@@ -291,8 +251,8 @@
   // --- an owner with no password set (admin, not signed in)
   T(open_("/.system-theme.json", NV_SAVE) == NW_OK);       // the interface class keeps its rule
   T(open_("/index.html", NV_SAVE) == NW_OK);
-  T(open_("/Files/notes.txt", NV_CREATE) == NW_OK);
-  T(open_("/Files/notes.txt", NV_CREATE, false) == NW_GUESTS_OFF);
+  T(open_("/Gallery/notes.txt", NV_CREATE) == NW_OK);
+  T(open_("/Gallery/notes.txt", NV_CREATE, false) == NW_GUESTS_OFF);
   T(open_("/Movies/x.mp4", NV_DELETE) == NW_SET_PASSWORD);
   T(open_("/Archive/.nomad-zim/manifest.json", NV_SAVE) == NW_SET_PASSWORD);
   T(open_("/Files/notes.txt", NV_DELETE) == NW_SET_PASSWORD);
@@ -318,10 +278,10 @@
   T(nomadDocNeedsSandbox("//Games/x.html", true));          // an odd spelling is never trusted
   T(nomadDocNeedsSandbox("/games/x.html", true));
   T(nomadDocNeedsSandbox("/Workshop/Readme.html", true));
-  T(!nomadDocNeedsSandbox("/Games/2048.html", true));       // the games shelf runs as the interface
+  T(nomadDocNeedsSandbox("/Games/2048.html", true));        // no games shelf any more: an old card's pages are sandboxed
   T(!nomadDocNeedsSandbox("/maps-basic.html", true));       // a root file: the interface
   T(!nomadDocNeedsSandbox("/assets/x.html", true));
-  T(!nomadDocNeedsSandbox("/EmulatorJS/index.html", true));
+  T(nomadDocNeedsSandbox("/EmulatorJS/index.html", true));
   T(!nomadDocNeedsSandbox("/Files/a.html", false));         // not markup: nothing to sandbox
   T(!nomadDocNeedsSandbox("/Gallery/x.jpg", false));
 
@@ -339,7 +299,7 @@
   T(!nomadWriteNeedsConfirm("/Files/a.pdf"));
   T(!nomadWriteNeedsConfirm("/Movies/Film.mp4"));
   T(!nomadWriteNeedsConfirm("/.chat/x"));
-  T(!nomadWriteNeedsConfirm("/.whiteboard"));
+  T(nomadWriteNeedsConfirm("/.whiteboard"));                // a root entry like any other
   T(!nomadWriteNeedsConfirm("/config/settings.json"));    // never writable at all: nothing to confirm
   T(!nomadWriteNeedsConfirm("/"));
   T(!nomadWriteNeedsConfirm("/Files/../admin.js"));       // refused as malformed first
@@ -442,59 +402,6 @@
   T(!nomadSecretEquals("", "a"));
   T(nomadSecretEquals("", ""));
 
-  // --- ZIM manifest parts: one archive's files directly under /Archive, nothing else.
-  // The chain this closes: a manifest naming /config/settings.json as a "part" had
-  // /zimview/ serve the hotspot, WiFi and admin secrets.
-  T(zimPart("/Archive/wikipedia_en_all.zim"));
-  T(zimParts({"/Archive/big.zimaa", "/Archive/big.ZIMAB", "/ARCHIVE/BIG.ZimAc"}));   // case folds
-  T(zimPart("/Archive/big.zimaa"));                       // a lone first part
-  T(zimPart("/Archive//x.zim"));                          // SdFat opens /Archive/x.zim
-  T(zimParts({"/Archive/x.zimaa", "/Archive/x.zimac"}));  // a gap is the file's problem, not a risk
-  T(!zimParts({"/Archive/crafted.zim", "/config/settings.json"}));   // the chain
-  T(!zimPart("/config/settings.json"));
-  T(!zimPart("/CONFIG/settings.zim"));
-  T(!zimPart("/Archive/../config/settings.zim"));
-  T(!zimPart("/Archive/sub/x.zim"));                      // a subfolder
-  T(!zimPart("/Archive/.nomad-zim/x.zim"));
-  T(!zimPart("/Archive/.zim"));
-  T(!zimPart("/Archive/x.json"));
-  T(!zimPart("/Archive/x.zimbabwe"));
-  T(!zimPart("/Archive/x.zim1"));
-  T(!zimPart("/Archive/ab.zim1"));
-  T(!zimPart("/Archive/X~1.ZIM"));                        // an 8.3 alias could be anything
-  T(!zimPart("Archive/x.zim"));                           // no leading slash
-  T(!zimPart("/Files/x.zim"));
-  T(!zimPart("/.system-index/x.zim"));
-  T(!zimPart("/Archive"));
-  T(!zimPart(""));
-  T(!zimPart(String("/Archive/x.zim\0/../config/settings.json", 39)));   // an embedded NUL
-  T(!zimPart("/Archive/x.zim\\..\\config"));         // backslashes
-  T(!zimPart("/Archive/%2e%2e/config/settings.zim"));     // decoded forms are checked too
-  T(!zimParts({"/Archive/x.zimab", "/Archive/x.zimaa"}));   // out of order
-  T(!zimParts({"/Archive/x.zimaa", "/Archive/x.zimaa"}));   // the same part twice
-  T(!zimParts({"/Archive/x.zimaa", "/Archive/y.zimab"}));   // two stems
-  T(!zimParts({"/Archive/x.zim", "/Archive/x.zimaa"}));     // .zim mixed with parts
-  T(!zimParts({"/Archive/x.zimaa", "/Archive/x.zim"}));
-  T(!zimParts({"/Archive/x.zim", "/Archive/y.zim"}));       // two archives
-  T(!zimParts({}));                                         // empty
-  {
-    NomadZimPartCheck k;
-    char name[32];
-    for (int i = 0; i < 64; i++) {
-      snprintf(name, sizeof(name), "/Archive/x.zim%c%c", 'a' + i / 26, 'a' + i % 26);
-      nomadZimPartAdd(k, name);
-    }
-    T(nomadZimPartsOk(k));                                  // 64 parts: the limit
-    nomadZimPartAdd(k, "/Archive/x.zimcm");
-    T(!nomadZimPartsOk(k));                                 // 65: too many
-  }
-  {
-    String stem;
-    int suffix = 0;
-    T(nomadZimPartName("/Archive/W.zimzz", stem, suffix) && stem == "w" && suffix == 675);
-    T(nomadZimPartName("/Archive/W.zim", stem, suffix) && stem == "w" && suffix == -1);
-  }
-
   printf("%d passed, %d failed\n", g_pass, g_fail);
   return g_fail ? 1 : 0;
 }
```

**New checks worth adding:**

- A guardtest case `T(!pageIs("/Files/x", "files"))` (included above as `pageIs("/Files/x", nullptr)`).
- A CI grep that fails if `NomadChat.h`, `NomadParty.h`, `NomadZim*.h`, `src/xz` or `src/zstd` reappear (§10).

---

## 9. Documentation and strings in this area

- **Firmware comments:** §4.6, §4.8, and the `NomadGuard.h` comments in the diff.
- **Shared, owned by other guides** (listed so nothing is missed):
  - `THIRD-PARTY-NOTICES.md:26-27`: XZ Embedded and Zstandard rows. Delete them with the folders.
  - `docs/INSTALL.md:905`: `bash tools/zimtest/run.sh`. Delete the line.
  - `.github/workflows/firmware.yml:82`: drop `tools/zimtest/run.sh` from the loop.
  - `docs/security-fixes/6.2-guest-write-policy.md`, `6.4-zim-archives-and-card-tools.md`, `6.7-...md:19`: historical design docs that cite the deleted headers. Owner's call whether to annotate them.
  - `todo-plan.md:529`: mentions `NomadZimServe.h:814`.

---

## 10. Proof of removal

Run from the repository root once the work is done:

```sh
git ls-files firmware/JcorpNomadProject | grep -E 'NomadChat\.h|NomadParty\.h|NomadZim(Core|Serve)\.h|/src/(xz|zstd)/'   # nothing
git ls-files tools/zimtest                                                                                   # nothing
git grep -n -E 'nomadChat|nomadParty|nomadZim|NomadZim|nzim::|zimsrv|NOMAD_NO_ZIMSERVE|xz_dec|ZSTD_|src/(xz|zstd)' -- firmware tools .github   # nothing
git grep -n -E 'isCommunityPath|nomadVisitorSaveMax|nomadIsWhiteboardLayer|nomadIsRecipe|NOMAD_WB_|NOMAD_RECIPE_MAX|nomadWhiteboardLayers' -- firmware tools   # nothing
git grep -n -E '"(files|cookbook|games)"' -- firmware/JcorpNomadProject/NomadGuard.h                        # nothing
git grep -n -E '/EmulatorJS/|/Games/' -- firmware/JcorpNomadProject/NomadGuard.h                             # nothing
git grep -n 'emulatorjs' -- firmware/JcorpNomadProject/NomadGuard.h                                           # exactly :165 (kept on purpose, §4.1)
git grep -n 'zimview' -- firmware                                                                             # nothing (after the .ino guides)
git grep -n '"chat"' -- firmware/JcorpNomadProject/NomadSupport.h                                              # nothing
bash tools/guardtest/run.sh && bash tools/uitest/run.sh && bash tools/webtest/run.sh && bash tools/fwtest/run.sh   # all pass
tools/build.sh --board all     # both boards build; "Sketch uses" well under 3145728
```

---

## 11. Order of work, and what depends on other guides

1. In one commit with the `.ino` guides' lines: delete the 4 headers, `src/xz`, `src/zstd` and `tools/zimtest`, plus the 9 compile-forced `.ino` lines (§3.3). The build is green afterwards (trial A).
2. In one commit: the `NomadGuard.h` edit, guardtest, and `.ino` §4.1.1. The build is green and guardtest passes (trial B).
3. `NomadGuardWeb.h`, `NomadUsage.h` (before or with the `.ino` change to `kMenuPages`), `NomadSupport.h`, `NomadHealth.h`, comments.
4. Optional module S.
5. Docs and CI tidy-ups.

Dependencies on other guides:

- `kMenuPages` (`.ino` guides) must not shrink before §4.3 lands.
- The clock ping (§4.6) belongs to the interface guides.
- `ui-removed.txt` relies on §4.1 keeping `/emulatorjs`.

---

## 12. Risks, unknowns and questions for the owner

1. **Usage counts shift** if `kMenuPages` shrinks without §4.3. This is silent data corruption on every field unit.
2. **Dropping `/emulatorjs` from `isInterfacePath`** would make every signed list that removes EmulatorJS fail on device (`UI_E_PATH`). Keep it.
3. **The clock loses its main feed** with Chat (§4.6). Owner: accept, or move the ping to a kept page?
4. **Signed interface updates cannot delete non-interface folders** (`/Games`, `/Maps`, `/Archive`, `/Books`, `/Files`, `/Cookbook`, `/Workshop`, `/Translate`, `/.chat`, `/.whiteboard`). The field-cleanup design must not assume they can.
5. **Status ring (module S):** fold removed kinds into "Other", or keep naming them on old cards? Recommended: fold. `nomad_status_icons.c` must really be regenerated with Inkscape, which was not available here.
6. **Unverified:** the s3-usbc build (not built; same code). On-device behaviour (no hardware): boot without the arena, safe mode level 2, and DLNA/Cast regression. Exact zstd context size at run time (taken from the code comment). shellcheck, pagetest, release and card-tools suites not run.

---

## 13. Search log

**Read in full:** `NomadChat.h`, `NomadParty.h`, `NomadZimServe.h`, `NomadGuard.h`, `NomadGuardWeb.h`, `NomadNetGuard.h`, `NomadLimit.h`, `NomadUsage.h`, `NomadActivity.h`, `NomadSupport.h`, `NomadBrand.h`, `.gitignore`, `CMakeLists.txt`, `sketch.yaml`, `filelist.txt`, `build_opt.h`, `src/xz/README.md`, `src/zstd/README.md`, `src/xz/xz_nomad.c` (head), `src/zstd/zstd_decoder.c`, `tools/build/test-plan.sh`, `tools/guardtest/run.sh`, `tools/webtest/run.sh`, `tools/uitest/run.sh`.

**Read in part:**

- `NomadZimCore.h` (`:1-60, 292-330, 470-505` and all `hooks`/class lines);
- `NomadAuth.h` (`:1-37, 625-645`, route list);
- `NomadUiManifest.h` (`:1-120, 140-155`); `NomadUpdate.h` (`:1-30, 140-200, 415-445`);
- `NomadHealth.h` (`:320-375`); `NomadStatus.h` (`:20-80`); `NomadStatus.cpp` (`:15-200`);
- `NomadClock.h` (`:1-40`); `NomadPageBody.h` (`:1-30`); `NomadSD.cpp` (`:312-322`); `NomadDNS.cpp` (`:30-50`); `NomadDLNA.cpp` (`:280-300`); `NomadBench.h` (`:975-990`);
- `.ino` (`:2465-2545, 6550-6566, 6700-6725, 7745-7800, 8780-8800`, `LOOP_AT` lines, `nomadCreateTask`);
- `tools/build.sh` (`:28-40, 168-240, 318-365`); `tools/build/Dockerfile`; `tools/screen/icongen.py:1-62`; `tools/screen/preview/build.sh`;
- `tools/guardtest/guardtest.cpp` (`:1-75, 148-346, 438-500`); `tools/uitest/golden.py:20-50`; `.github/workflows/firmware.yml:68-100`.

**Searches** (hit counts approximate, all hits read):

| Pattern | Scope | Result |
|---|---|---|
| `#include` | every non-vendored firmware file | full include graph, §3.3 |
| `src/xz\|src/zstd\|xz\.h\|zstd\.h\|xz_dec\|ZSTD_\|xz_crc\|NOMAD_ZSTD\|NOMAD_XZ` | whole repo minus the two folders | NomadZimCore, NomadZimServe, zimtest, notices and docs only |
| `nzim::\|zimsrv\|nomadZim\|NomadZim\|NOMAD_ZIM\|nomadChat\|nomadParty\|g_party\|g_chat\|CHAT_\|PARTY_` | whole repo | `.ino` 4 call sites, NomadGuard ZIM block, guardtest, template JS (`NomadZim` JS object, guide 02) |
| `VOTE_\|MODE_(MOST\|RANDOM\|RUNOFF)\|PartyThing\|ChatMsg\|chat[A-Z]\w+\|party[A-Z]\w+\|lockedRead\|xzDecode\|FRAME_TAG...` | `.ino`, `NomadCast*.h` | 0: no leaked helpers |
| Section words (`maps?\|archive\|zim\|wiki\|chat\|party\|watch\|game\|emulat\|book\|comic\|epub\|pdf\|opds\|files\|translat\|xlate\|cookbook\|recipe\|workshop\|whiteboard\|audiobook\|docview\|kiwix\|leaflet\|pmtiles\|\.stl`), case-insensitive | all non-vendored firmware files and build configs | about 230 lines; each classified in §2/§4/§5 (false positives: `std::map`, `cmap`, watchdog, Chromebook, `ibook.info` captive probe host) |
| Route strings `"/(api\|bench\|auth\|media\|zimview\|...)` | headers and `.cpp` | per-header route table, §5/§6 |
| `nomadClock\|g_clockQ\|CLOCK_PHONE\|nomadNowMs` | firmware, tools | Auth and `.ino` keep using it; `api/clock` in template: `chat.html:99` only |
| `kMenuPages` | firmware | `.ino:2470-2536`, `NomadUsage.h:25,114` |
| `isInterfacePath\|nomadUpdatablePath\|nomadDocNeedsSandbox\|...` | firmware, tools | callers in `.ino`, NomadUiManifest, NomadUpdate, guardtest |
| `SK_[A-Z]+\|statusKindForFolder\|STATUS_SEGS\|nomad_icon_k_` | repo | `.ino:5220-5242`, `preview.cpp`, NomadStatus |
| `['"]/save['"?]` | template | admin editor, themes, whiteboard, chat, cookbook |
| `NOMAD_NO_ZIMSERVE\|g_benchNoFillGuard\|g_benchBadRead\|NOMAD_BENCH` | repo | §3.2 |
| Docs grep for `xz embedded\|zstandard\|zimtest\|zimview\|NomadZim\|NomadChat\|NomadParty` | repo | §9 |
| `nm -S -l -C` on the baseline ELF | | symbols by source file, §3; icon sizes 0x240 each |

**Dead ends:**

- `tools/clocktest`: named in `NomadClock.h:16`, but it does not exist.
- `CMakeLists.txt` and `filelist.txt`: SquareLine leftovers listing `fonts/ui_font_*.c` paths that don't exist. arduino-cli ignores them, and no removed file is listed.
- `tools/build/lock.py`, `build_info.py`, `Dockerfile`, `toolchain.lock`: no source lists.
- `lv_conf.h`: LVGL settings only.
