# Sceptic E: guide 14 (release, update, CI, tests) and the whole-repository check

Baseline for every line number: commit `ecaa43cd209c3cfedd163482529b4a0f952d3acd`.
Reviewed 2026-11-29. Research only: nothing outside this file was changed.

Experiments ran in private copies under my scratch dir
(`/tmp/claude-0/-home-user-travel/0e8f1b1d-e67c-5d5a-a860-4bf3e8a5e6de/scratchpad/sceptics/E`):
`tree/` (a `git archive` of the baseline), `clone/` (a local clone checked out at the baseline,
for the suites that need git), `sim/` (the simulated 2.0.0 template and patched tools),
`scripts/` (the cross-guide scripts), `out/` (their output).

This file is written in parts as each part is finished. Status of the parts:

| Part | Status |
|---|---|
| Job 1: `sections/14-release-update-ci-tests.md` | done |
| Job 2.1: every tracked file gets a verdict | done |
| Job 2.2: conflicting verdicts | done |
| Job 2.3: one list of `tools/ui-removed.txt` additions | done |
| Job 2.4: one list of same-commit groups | done |
| Job 2.5: one list of owner decisions | pending |
| Job 2.6: the known contradictions | pending |
| Job 2.7: the end-state test | pending |
| The ten findings to fix first | pending |

---

# Job 1

## sections/14-release-update-ci-tests.md

Verdict: **PASS WITH GAPS**

The recommendation (one release, 2.0.0, firmware and tool raise the remove limit to 2048, all
removed interface files go into `tools/ui-removed.txt`) survives a line-by-line read of
`NomadUiManifest.h`, `NomadUpdate.h` and `NomadFirmware.h`, and three experiments. A 1.0.x unit
**is not stuck**: evidence in "The question that matters" below. What the guide gets wrong is the
state in between (new firmware, old card): it says the old pages are "broken" there, and five of
the removed sections in fact keep working.

### What I reproduced

| Claim in the guide | Result | How |
|---|---|---|
| 919 files in today's list, 108,616 bytes | **Confirmed** | `ui-manifest.py build --unsigned` on `tree/` (`out/ui-now/`) |
| 886 removes, 34 files, with the guide's deletion set | **Confirmed**: `ui-manifest: 34 files and 886 removals: over Travel's limits`, exit 2 | `sim/T`, tool unchanged |
| With both limits at 2048 the list builds, 48.7 KB | **Confirmed**: 34 files, 886 removals, 48,719 bytes unsigned | `sim/tools/ui-manifest.py` |
| A 1.0.x parser refuses it as `format`, before the `minfw` check, and writes nothing | **Confirmed with the device's own headers on a PC**: `header: format (limit 512)` | `scripts/devparse.cpp` built against `tree/firmware/...` (unpatched), the list signed with a throwaway key |
| The raised parser accepts it | **Confirmed**: `policy(fw 2.0.0): ok; files 33 removes 888`; and `firmware` when the build says 1.0.1 | same harness against `sim/fw/` (limit 2048) |
| The parser in the tree is the 1.0.x parser | **Confirmed**: `git diff 05577fb da2e037 -- NomadUiManifest.h NomadUpdate.h NomadFirmware.h` is empty; `git diff da2e037 ecaa43c -- firmware` is one comment in `NomadUpdateConfig.h:66-68`; the templates of v1.0.0, v1.0.1 and the baseline differ only in `Travel-Card-Tools.zip` | git |
| Baseline suites pass | **Confirmed for the three I re-ran** in `clone/`: guardtest `384 passed, 0 failed`; `tools/release/run.sh` channels + `Ran 36 tests ... OK` + `Ran 11 tests ... OK`; `tools/card-tools/run.sh` `byte-identical ... (72 entries)`, `indexer_test: 10 passed`, `Ran 29 tests ... OK` | logs in `out/base-*.log` |

**The number 886 is not the final number.** Guide 10 also deletes `assets/jquery.min.js` and
`placeholder.jpg` (10 §2, lines 78-79). With those the list is **33 files and 888 removes**
(`out/ui-200b/`). Guide 14 mentions jquery as a maybe (887) and never mentions `placeholder.jpg`.
Nothing breaks, because the guide tells the implementer to generate the lines by script, but every
"34" and "886" in it (summary, §2.3, §7.2, §8.5 "golden 34 files", §10 "<~34>", "<~886>") is a
model, not the answer. MINOR.

### The limit: only a constant, or more?

Read `NomadUiManifest.h` (325 lines) and `NomadUpdate.h` (749 lines) in full for this.

| Where the limit is used | What it sizes | Cost of 2048 |
|---|---|---|
| `NomadUiManifest.h:37` the constant, `uint16_t` | nothing by itself | none |
| `NomadUiManifest.h:226-227` `nomadUiNum(v, vlen, NOMAD_UI_MAX_REMOVES, &num)` | the header's `removes` count | none |
| `NomadUpdate.h:306` `heap_caps_calloc(nRemoves ? nRemoves : 1, sizeof(NomadUiDel), SPIRAM)` | the remove table, sized by the **list's own count**, in PSRAM | `sizeof(NomadUiDel)` is 8 (measured): 7.1 KB for 888, 16 KB at the limit |
| `NomadUpdate.h:180` `n < NOMAD_UPDATE_MAX_FILES + NOMAD_UI_MAX_REMOVES` | the journal reader's loop bound | 2,560 lines today, 4,096 after. The 2.0.0 journal is at most 33 + 888 lines, under both |
| `NomadUpdate.h:98` `volatile uint16_t done, total` and `:406` `total = staged + nRemoves` | progress counters | 4,096 at most, fits |
| `NomadUpdate.h:350` `r.reserve(... 6 * nFiles + 64)` | the `ready` answer; the `remove` array is appended after | about 3.5 KB more for 888 indexes; grows by realloc (the guide's §4.4 fix is right, cosmetic) |
| `NomadUiManifest.h:35`, `NomadUpdate.h:685`, `NomadLimit.h:28`, `ui-manifest.py:42` (384 KB) | the whole list | the 888-remove list is 48.8 KB signed; the cap is not touched |

No stack array, no static buffer and no file is sized from the constant. `g_upd.hdr` is one static
`NomadUiHeader` (568 bytes, measured). The worker's stack stays 8,192 bytes (`NomadUpdate.h:470`).
**The guide is right that this is safe.** `tools/release/assemble_site.py:302` parses lists with
`tools/ui-manifest.py`'s own `parse()`, so the site builder follows the tool's constant and has no
second limit. `tools/uitest/make_vectors.py` has no vector at the old limit (lines 99-114 read), so
raising it breaks no existing vector.

### The remove loop, the watchdog, and what it blocks

- The loop is `NomadUpdate.h:419-429`, inside `nomadUpdCommit`, which runs on the task `updWork`:
  `xTaskCreatePinnedToCore(nomadUpdTask, "updWork", 8192, ..., 1, NULL, 1)` (`:470`), priority 1,
  core 1.
- **No task in this firmware is subscribed to the task watchdog.** `git grep esp_task_wdt` over
  `firmware/JcorpNomadProject` finds only the `#include` at `NomadUpdate.h:34` and reset-reason
  names. The pinned toolchain's own settings
  (`~/.cache/nomad-toolchain/data/internal/esp32_esp32-arduino-libs_idf-release_v5.5-.../esp32s3/sdkconfig:2313-2318`)
  are `CONFIG_ESP_TASK_WDT_TIMEOUT_S=5`, `CONFIG_ESP_TASK_WDT_CHECK_IDLE_TASK_CPU0=y`,
  `# CONFIG_ESP_TASK_WDT_CHECK_IDLE_TASK_CPU1 is not set`. The loop runs on core 1, whose idle task
  is not watched, and every card call blocks on I/O anyway. **So 886 deletes cannot trip the
  watchdog.** The guide's "UNVERIFIED on hardware" (§2.5, §12 risk 4) can be closed from the code:
  the `vTaskDelay` it adds is harmless and not needed.
- What the loop holds: the card lock, per file (`nomadUpdLockLong`, `:140-142`, a 5 s wait), for one
  `SD_MMC.remove(p)`, one `exists` when that fails, and one `SD_MMC.remove(p + ".nomad-old")`
  (`:421-427`). It is released between files, so a film's reads and a web request (which wait
  1.5 s, `JcorpNomadProject.ino:108`) get the card in between. The web server is not blocked.
- Time, from how the code deletes: per file, one directory search to find the entry, one
  directory-sector write, FAT writes only for files that have clusters (741 of the removed files
  are empty), and one more full directory search for the `.nomad-old` name, which is never there.
  The 768 font files sit in three folders of 256 entries, so each search reads a few tens of
  sectors. That is tens of milliseconds a file: **about half a minute to a minute for 886**, on top
  of the 886 `exists` calls the check already made (`:343-345`). UNVERIFIED on a unit, but nothing
  times out: the admin page polls for up to 20 minutes (`admin.js:2018`, 2,400 polls of 0.5 s) and
  shows "Putting files in place… N of M".

**What the guide missed in that loop** (MAJOR, a wrong fix an implementer would follow): if the
card lock is not obtained within 5 s, the file is **skipped and nothing is recorded**.
`NomadUpdate.h:421` is `if (nomadUpdLockLong()) { ... }` with no `else`; `failed` stays empty, so
`:433-438` writes the new build to NVS and the page says "Updated to build N". The check has the
same hole one step earlier: `:344` leaves `present` at 0 when the lock times out, so the file is
not even in the journal. One holder can keep the card that long: the comment at
`JcorpNomadProject.ino:6671` says `usedBytes()` "can hold the card for seconds". With one remove
this never mattered; with 886 lock takes it is 886 chances. The damage is bounded (the next Check
shows "N files will be removed" again), but the fix belongs in §4.4 next to the `vTaskDelay`:
count a lock timeout as failed in both places.

### Power cut half way through 886 removes

Read `nomadUpdCommit` (`:379-447`) and `nomadUpdateRecover` (`:176-202`).

- Before the first swap, the journal `/.system-index/update-swap.txt` is written with every staged
  path and a `-/path` line for every remove that is present (`:394-402`).
- On the next start, `setup()` calls `nomadUpdateRecover()` at `JcorpNomadProject.ino:6945`, before
  the server takes requests. Every staged file still waiting is swapped in, every `-` line is
  deleted, then the journal goes. **The update is finished, not rolled back.** There is no
  half-removed interface after the restart.
- The installed build is not written to NVS in that case (`:433-438` was never reached). The card
  is complete; the Update card still names the old build until the admin presses Check again, which
  finds nothing to do. Harmless, and not in the guide.
- If the 2.0.0 firmware was still in its 60 s proving window when the power went, the bootloader
  goes back to 1.0.1 (`CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=y`, sdkconfig:424), and it is 1.0.1's
  `nomadUpdateRecover` that finishes the job. It can: the code is the same, `-` lines included, and
  its bound is 2,560 lines. The unit ends on 1.0.1 firmware with a complete 2.0.0 card (see
  "Rollback").
- One hole the guide does not mention (MINOR, already there today): the journal has no end marker.
  Power lost **while the journal itself is being written** leaves a short journal; the next start
  swaps in the files it lists and no others, which is the half-old, half-new card the comment at
  `:193-194` calls "the worse outcome". The window is one small file write.

### The question that matters: is a 1.0.x unit stuck between the firmware and the interface?

**No.** The whole path, step by step:

1. **Firmware, from 1.0.x.** `fwPullWork` (`NomadFirmware.h:300-393`) reads
   `<base><channel>/firmware.json`, refuses `usbOnly` (`:332`) and anything not newer (`:333`,
   `fwCompare`), then checks the signed trailer: this board (`:214`), newer unless "Allow older"
   (`:215`). There is no other version rule and no anti-rollback counter. 2.0.0 is newer than
   1.0.1; the keys are unchanged (guide 13 marks `NomadReleaseKeys.h`, `NomadSign.h`,
   `NomadFirmware.h` UNCHANGED); the image only gets smaller. The same works by file upload in
   hotspot mode (`/api/firmware/begin`, `:544`).
2. **Restart.** The new image must pass `fwChecksPass` (`:439-445`: card present, network up, server
   up, more than 40 KB of internal heap) between 60 s and 115 s, or it goes back. None of those
   depends on what is on the card.
3. **The admin page comes from the old card.** `/admin.html` stays in `kPageRoutes`
   (`JcorpNomadProject.ino:7340`; guide 12's route table keeps it), and its scripts
   (`/admin.js`, `/nomad-utils.js`, `/assets/nomad-crypto.js`, ...) are plain card files.
4. **Every route the old page needs to sign in and update is untouched by all sixteen guides.**
   By script over the guides' inventories: `NomadAuth.h`, `NomadAuthCore.h`, `NomadFirmware.h`,
   `NomadLimit.h`, `NomadNetGuard.h`, `NomadSign.h` are UNCHANGED (guide 13 §2); `NomadUpdate.h` and
   `NomadUiManifest.h` are edited only by guide 14 (the constant, a `vTaskDelay`, a `reserve`);
   `GET /settings` is KEEP (guide 12, route table). `/api/update/env` keeps `"uiFormat":2`
   (`NomadUpdate.h:623`), which is the one thing that would make the old page hide its Check button
   (`admin.js:1921-1925`). No guide proposes a new list format.
5. **The old page's own parser does not care how many removes there are.** `NomadUpdate.parse`
   (`admin.js:1961-1974`) reads only `f `, `files `, `base ` and `date ` lines. It has no limit.
6. **Run, not only read.** `scripts/zz_inbetween_test.mjs` (in `clone/tools/pagetest/`, Chromium):
   the baseline `admin.html` and `admin.js` (byte-identical to v1.0.1's) served from a copy of the
   1.0.x card, the simulated 2.0.0 list (33 files, 888 removes, 5 changed, 1 new) on a stand-in
   update site, and a stand-in device that does what `NomadUpdate.h` does (hash the card, take a
   staged file only if it hashes to the list's sha under the list's spelling, swap and delete at
   commit). Every route the stand-in does not have is answered the way a 2.0.0 firmware answers a
   route it dropped, in both variants: `index.html` with a 200 (today's `onNotFound`) and a JSON 404
   (the guide's proposed shim). That is harsher than a real unit: `/settings`, `/sdinfo`,
   `/admin-status`, `/api/ui-config`, `/api/support` and more were all answered as unknown.
   Result, both variants: **15 passed, 0 failed**. The old page showed
   `5 changed · 1 new · 887 files will be removed · 391 KB · build 2026120101`, staged six files,
   committed, reloaded into the 2.0.0 admin page; afterwards none of the 888 paths was on the card,
   every listed file hashed to the list, and `/Maps/dc/manifest.json` and `/Games/2048.html` were
   untouched. (887, not 888: `/Nomad-Card-Tools.zip` is not on a 1.0.x card.) No page error.
   Logs: `out/inbetween-html.log`, `out/inbetween-json.log`.

What that leaves as the things that **would** make a unit stuck, so they belong in the guide as
hard rules and in a test, not as prose:

| Would strand units | Why | Guarded today? |
|---|---|---|
| `/emulatorjs` leaves `isInterfacePath` | 2.0.0 refuses its own list (`path`) | Guides 04, 13, 14 all say keep; 14 §9 checks 1 and 4 would catch it |
| The list format or `uiFormat` changes | the old page hides Check (`admin.js:1921`) | No guide proposes it. **Not stated as a rule, no test** |
| A change to `/auth/*`, `GET /settings`, `/api/update/*`, or to how `/admin.html` and card files are served | the old page cannot sign in or post | Nothing proposed. Guide 14 states the rule only for the other direction (§2.6, "kept pages must keep working against 1.0.1's routes"). **The forward rule (the 1.0.1 pages `admin.html`, `admin.js`, `nomad-utils.js` must keep working against 2.0.0) is missing, and so is a test for it** |
| The unit is in hotspot mode only | Check is disabled unless `env.mode === 'station'` (`admin.js:1936-1937`); a phone on the hotspot has no internet | **Not in the guide.** Such a unit takes the firmware by upload and can never take the interface over the air. The guide treats "never runs the interface update" as the admin's choice (§7.4); for these units it is structural. The release notes and §2.4 option F need to say so |

A pagetest like mine, with the v1.0.1 `admin.html`, `admin.js` and `nomad-utils.js` vendored as
fixtures, is the missing check. It belongs in §9 beside check 7.

### A 1.0.x unit that tries the interface first

Confirmed: `format`, "The update list is malformed.", nothing written (the only card work before
the refusal is `nomadUpdUnstage` of an earlier check, `NomadUpdate.h:283`).

The guide then says (§12 risk 2): "Could 1.0.x be told better? No: its parser is fixed in the
field." **That is wrong.** The parser is fixed, but what it is given is not. A 1.0.x unit reads
`<base><channel>/ui-manifest.txt` (`NomadUpdate.h:207-209`). If 2.0.0's firmware asks for a
different name (one changed line in `nomadUiManifestUrl()`), the old name can carry a small signed
list with `minfw 2.0.0` and at most 512 removes. A 1.0.x unit parses that one all the way to the
policy step and says "That interface needs newer firmware. Update the firmware first (Firmware
card)", with the link the old page already draws for `code:"firmware"` (`admin.js:2032`). The cost
is in `assemble_site.py` (two lists per channel) and its tests. It is an option for the owner, not
a must; the guide should list it instead of ruling it out. MAJOR as a wrong statement.

### In between, what works and what a visitor can reach

The guide's §2.6 and §7.1 say the old pages are "served; broken where they call removed routes" and
"show an error or an empty state". For five sections that is wrong, because they never needed a
removed route:

| Old page on the card | What it asks the device for | After the 2.0.0 firmware |
|---|---|---|
| `books.html`, with `epub.html`, `pdf.html`, `comics.html` | `NomadIndex.fetch` → `GET /api/index?path=/Books` (`books.html:883`), then the file | **Works.** `/api/index` is kept and answers for any folder not on the skip list (`JcorpNomadProject.ino:8329`); `/Books/x.epub` is served by the dotted-URL branch (`:7411`) |
| `files.html`, `docview.html` | `NomadIndex.fetch(ROOT_PATH)` (`files.html:336`) | **Works** (read side) |
| `workshop.html` | `NomadIndex.fetch(WORKSHOP_DIR)` (`workshop.html:381`) | **Works** |
| `cookbook.html` | recipe files by URL (`cookbook.html:798`) | **Works** read-only; saving is refused |
| `translate.html` | `/Translate/manifest.json` and the packs, all card files (`translate.html:392`) | **Works** where packs are installed |
| `maps.html`, `archive.html`, `games.html`, `chat.html`, `watch.html` | `/api/maps-list`, `/api/zimserve`, `/api/games-list`, `/api/chat`, `/api/party/*` | broken, as the guide says |

And the admin's switch stops applying. Today a hidden page's file answers "turned off":
`sendSdFile` asks `pageIndexForFile` (`JcorpNomadProject.ino:6463-6464`). Guide 11 E-P4 cuts that
table to the kept pages and guide 12 drops the old names from `kPageRoutes` (route table, row
7371-7372), so `/translate.html`, `/cookbook.html`, `/workshop.html`, `/games.html`, `/maps.html`,
`/archive.html` and `/chat.html`, **all hidden by default on every 1.0.x card**
(`SD_Card_Template/.system-ui.json`), are now served straight from the card by `onNotFound`.
Guides 01 (§7 item 1) and 03 (A7) notice the bypass for their own page and stop there.

**BLOCKER by the brief's definition** (a removed feature stays reachable, and a setting the admin
made stops being honoured), for every unit between the two updates and for good on units that never
take the interface update. It does not brick anything, and the fix is small and entirely in the
firmware half that every unit gets:

- answer the 16 removed root pages and their short names with the home page (a 16-row table where
  `kPageRoutes` used to carry them, or keep `pageIndexForFile`'s old rows pointing at "always
  off"); and
- the home-page fix in the next finding.

### The old home page: the stub hides six tiles, not nine

The guide's fix for the old home page is a constant all-false `GET /api/menu` (§2.6, §4.5): "Old
home pages then hide all six tiles." True, and not enough. The old `menu.html` has **nine** tiles
for removed sections. Six are the optional ones `/api/menu` governs (`TILE_KEYS`,
`menu.html:1413`). Books, Files and Chat are "always there", shown unless the admin hid them
(`menu.html:1392-1397`), and `/api/menu` has no say.

Run in Chromium against a stand-in (`scripts/zz_oldmenu_test.mjs`, baseline `menu.html`, a card
that still has `/Cookbook` and `/Workshop`):

| Firmware answers | Card's `.system-ui.json` as shipped | Admin had switched every page on, tile cache warm |
|---|---|---|
| `/api/menu` all-false (guide 14) | Movies, Shows, Music, **Books**, Gallery, **Files** | the same plus **Chat** |
| `/api/menu` gone, `index.html` at 200 (guide 12 as written) | the same six | **all thirteen tiles** |
| `/api/menu` gone, JSON 404 | the same six | the six plus **Workshop, Cookbook, Chat** (from the `/listfiles` probes) |
| any of the above, and `GET /api/ui-config` lists the nine removed keys in `hiddenPages` | **Movies, Shows, Music, Gallery** | **Movies, Shows, Music, Gallery** |

The old tiles link to `/books`, `/files` (`menu.html:240`, `:242`), which the new firmware no
longer routes, so a tap lands on the instructions page: two dead tiles on every old card.

- **MAJOR.** The guide's row "Old home page tiles: hidden if `/api/menu` answers all-false" (§7.1)
  is wrong for three sections, and its own check 7 (§9: "It asserts no removed tile is shown")
  **fails as written**: Books and Files are shown.
- The fix is one line in the firmware: when it serves the UI config (`GET /api/ui-config`,
  `JcorpNomadProject.ino:7805`), add `books files games maps archive translate cookbook workshop
  chat` to `hiddenPages`. `applyTileStates` already ANDs with `isPageHidden` (`menu.html:1423`), so
  this hides all nine whatever `/api/menu` does. Guide 11 notes that stale names in `hiddenPages`
  are harmless to the kept pages (E-P1). The new admin page builds its list from its own four rows.

### The leftovers on an old card after both updates

The claim checked first: only `/assets/**`, `/EmulatorJS/**` and root files with an extension can
be in a signed list. **Confirmed**: `interface_path()` (`ui-manifest.py:75-82`),
`isInterfacePath()` (`NomadGuard.h:162-170`), `nomadUpdatablePath` (`NomadUiManifest.h:74-78`),
and the built list (`out/ui-now/`: 792 + 45 + 9 + 73, nothing else). So this is what stays, and
what a 2.0.0 firmware (as guides 11 to 13 specify it) does with each:

| Left on the card | Served by URL? | Listed without sign-in? | Indexed? | On the screen | Which guide deals with it |
|---|---|---|---|---|---|
| `/Games/*.html`, `.png`, `Freedoom.wad` (27 sample) and the person's ROMs | Yes (dotted URL, `:7411`); HTML sandboxed once guide 13's `nomadDocNeedsSandbox` edit lands | Yes, `/listfiles?dir=/Games` (`handleListFiles`, no sign-in, guide 03 A7) and `/api/index?path=/Games` | As an ordinary folder unless skipped (guide 12 §7) | ring: Other, with module S | 04 §7 (release note; optional boot cleanup of the 27 sample names) |
| `/Maps/dc` (188) and the person's packs, possibly GBs | Yes | Yes | Yes, as today (never a bucket) | Other | 01 §7 item 2 (release note only) |
| `/Archive/*.zim`, `/Archive/.nomad-zim/` (70) | Yes, whole file | `/listfiles` yes | **No**, `/Archive` stays on the skip list (`:876`) | Other | 02 (keep the skip, decision D1); 13 §6 |
| `/Books`, the person's own | Yes | Yes | Depends: 05 module B adds a skip line "if done"; 12 says index as an ordinary folder | Other | 05 §7 |
| `/Files`, the person's own | Yes | Yes | 06 §4.5 item 9 adds a skip line | Other | 06 §7 |
| `/Cookbook`, `/Workshop` | Yes | Yes | 08 asks the owner | Other | 08 A7/B7 |
| `/Translate` packs | Yes | Yes | Yes, as today | Other | 07 §7 (release note) |
| `/.chat/log.jsonl` | **Yes: every visitor's chat lines, readable by anyone** (`onNotFound` blocks only `/config`, `:7418`) | Yes | No (dot folder) | no | 03 A4.7 step 9: delete at boot (recommended), or owner decides (A12 Q2) |
| `/.whiteboard/wb_*.json` | Yes | Yes | No | no | 04 §7: admin deletes by hand, or the optional boot module |
| `/.system-index/Books.index.ndjson` and the other removed buckets' indexes | Yes | n/a | rewritten if the folder is still indexed | no | 05 ("unread", optional), 06 ("orphan", optional boot cleanup), 08, 11 F6. **These contradict guide 12**: if the folder is indexed "as an ordinary folder" its index is not an orphan, it is live and `/api/index` serves it |
| `/config/usage.json` in the old positional form | no (`/config`) | no | no | no | three different fixes: see Job 2.6 |
| `/.system-ui.json` naming old pages | via `/api/ui-config` | n/a | no | no | 03, 10, 11: harmless |
| Empty folders under `/assets` and `/EmulatorJS` | n/a | in the admin file browser | no | no | 14 §4.4 optional `rmdir` |

Two things follow that guide 14's §7 does not say:

1. **"No longer appear anywhere" (release-note text, §2.7 step 7) is not true.** Everything in
   those folders stays downloadable by URL and listable through `/listfiles` and `/api/index` by
   anyone on the network, exactly as today. For `/.chat/log.jsonl` that is other people's words.
   The release note must say "still on the card and still readable; delete them in the file
   browser", and guide 03's boot delete of `/.chat` should be treated as required, not optional.
   MAJOR (exposes data that the owner will believe is gone).
2. Whether the leftovers are indexed is answered three ways by five guides. Job 2.6.

### Rollback

- 2.0.0 fails its self-test, or hangs, or crashes: back to 1.0.1 (`NomadFirmware.h:404-409`,
  `:464-478`). If the interface was not yet updated, nothing has changed. Confirmed.
- If the admin had already committed the 2.0.0 interface (possible only inside the 60 to 120 s
  window, or through the power-cut path above): 1.0.1 serves the 2.0.0 card. The guide's condition
  for that to work is "no kept route changes its contract in 2.0.0". Checked by script: today's
  24 kept pages and scripts use 38 `/api/...` URLs and 1.0.1 registers every one. The guides only
  take calls out of those pages (guide 10 §4 adds none), so the 2.0.0 pages use a subset, and the
  firmware headers behind the kept routes are unchanged. Two soft edges, both acceptable:
  `/config/usage.json` written by 2.0.0 in a new shape reads as empty page counts on 1.0.1
  (guide 13 §4.3 says so), and 1.0.1 cannot re-install an interface ("malformed"), so the way
  forward is the Firmware card again.
- The guide says a full go-back exists by pointing a channel at v1.0.1 (§2.7 step 6). It also says
  `ui/1.0.1/` drops off the site once both channels move (§2.8). Both are true; the go-back needs
  the channel moved first. Fine, but say it in one place.

### `--min-firmware` and ordering

Confirmed: `tools/release/ui-assets.sh:77` passes `--min-firmware "$version"`, with no option to
override it; `publish.sh:146-161` remakes the list from the tag's own copy and requires the same
bytes. So a 2.0.0 list always says `minfw 2.0.0`. On a 1.0.x unit the `minfw` line is never
reached (the header fails first), which the guide says. The tool-side guard it adds (§4.2) is
sound. One thing it breaks and does not list: `docs/building-and-verifying.md:101-104` documents
`ui-manifest.py build ... --version 1.0.1 --min-firmware 1.0.0 ... --removed tools/ui-removed.txt`;
once `ui-removed.txt` holds 886 lines that documented command exits 2. Guide 16 edits only `:96`
of that file. MINOR miss.

### Misses

1. **BLOCKER** Five removed sections keep working from an old card after the firmware update, and
   the hidden-page switch stops applying to seven (above). `JcorpNomadProject.ino:6463-6464`,
   `:7411-7414`, `:8329`; guide §2.6, §7.1, §7.4.
2. **MAJOR** The old home page keeps Books, Files and Chat (above). `menu.html:1392-1397`; guide
   §2.6, §4.5, §7.1, §9 check 7.
3. **MAJOR** Leftover folders and `/.chat/log.jsonl` stay readable by anyone; the release-note
   wording says the opposite. `JcorpNomadProject.ino:7418`; guide §2.7 step 7, §7.1.
4. **MAJOR** The silent skip on a lock timeout in the remove loop and in the presence check.
   `NomadUpdate.h:344`, `:421`; guide §4.4.
5. **MAJOR** No forward-compatibility rule and no test for "the 1.0.1 admin page against 2.0.0"
   (the table above). Guide §2.6, §9.
6. **MAJOR** Hotspot-only units can never take the interface update. `admin.js:1936-1937`; guide
   §2.4 F, §7.4, §2.7 step 7.
7. **MINOR** `docs/building-and-verifying.md:101-104` (above); and
   `docs/security-fixes/6.6-signed-interface-updates.md:82`, `:189` still say 512 (guide 16 gives
   that file a dated note, which is enough if the note names the new limit).
8. **MINOR** `placeholder.jpg` and `jquery.min.js` in the count (above).
9. **MINOR** The journal has no end marker (above). `NomadUpdate.h:394-402`.

### Errors

1. **MAJOR** "Could 1.0.x be told better? No" (§12 risk 2). It can (above).
2. **MAJOR** "Pages show an error or an empty state" (§2.6) for old pages: wrong for Books, Files,
   Workshop, Cookbook and Translate (above).
3. **MAJOR** "Old home pages then hide all six tiles" presented as the fix; check 7 "asserts no
   removed tile is shown" cannot pass (above).
4. **MINOR** "watchdog risk UNVERIFIED" (§2.5, §12 risk 4): there is no watchdog on that task or
   that core (above). Decidable from the tree.
5. **MINOR** `check-site.sh:193-196` (§1.3): the file has 127 lines.
6. **MINOR** §12 "Not verified: whether any kept page relies on `onNotFound` answering an
   `/api/...` URL". Checked by script: none of the 24 kept pages and scripts does; all 38 `/api/`
   URLs they use are registered routes.

### Unsafe edits

1. **MAJOR** §4.5 `/api/menu` "constant all-false" is specified as six keys. Guides 01, 02, 04,
   07 and 08 each delete their own key from that JSON (for example 02 §6: "`/api/menu` stays,
   without the `archive` key"; 07 §4: "The route `/api/menu` stays"), guide 12 deletes the route
   with its lock (`:7803-7804`), and guide 11 E-H1 keeps a constant. Applied together as written
   they do not merge, and one partial order crashes: guide 12 warns that removing the lock
   creation at `:7803` while `nomadMenuTick` (`:9185`) or the old handler still runs asserts in
   `loop()` within 30 s. An old `menu.html` treats a missing key as "unknown" and retries five
   times (07 §7), so the constant must keep **all six keys as `false`**. One owner is needed for
   these lines. Job 2.6.
2. **MINOR** §4.5 `onNotFound`: `if (url.startsWith("/api/")) 404` is safe for the kept pages
   (Errors 6). Put it after the WhatsApp check and before the Range routing, or a ranged request to
   a removed `/api/` URL still goes to `handleRangeRequest` (`:7402-7406`).
3. **MINOR** §4.3's generator appends to `tools/ui-removed.txt` with `>>`. Run twice it writes the
   lines twice. The build tolerates duplicates (`gone` is a set, `ui-manifest.py:273-285`), but
   the guide's own check 1 should also refuse duplicates.

### Weak proofs (§10, each run on today's tree)

| Command | Today | Problem |
|---|---|---|
| the two-step build, "expect `<~34>` files, `<~886>` removals" | (needs the edits) | an approximate count proves nothing. Assert instead that every `f` path of the 1.0.1 list is shipped or removed, which is the guide's own check 2 |
| "no shipped file is also in ui-removed.txt (prints nothing)" | **prints nothing today** | passes before any work is done. Pair it with a count: at least 886 non-comment lines |
| `grep -n '"/api/menu"' ...ino` "one route, constant all-false" | prints `7804` today | prints the same line before and after; it does not show the handler became a constant. Grep for `menuFeaturesRefresh\|nomadMenuTick\|g_menuLock` printing nothing instead |
| `grep -n 'emulatorjs' NomadGuard.h ui-manifest.py` "both present" | prints today | fine as an invariant, weak as a proof: a comment satisfies it. The uitest vector (check 4) is the real proof |
| `grep -n 'zimtest'`, the `ls` of deleted suites, the three `run.sh` greps | print today (2, 11, 7, 1, 5 lines) | good |
| `grep -n 'startsWith("/api/")'` | nothing today | good, as a must-print |
| (missing) | | nothing checks `NOMAD_FW_VERSION`, the new uitest vectors, the renamed fixtures, or that the old admin page still drives an update |

### Contradictions with other guides

| Subject | Guide 14 | Others |
|---|---|---|
| `/api/menu` | keep, constant, six keys false | 11: keep, constant. 12: remove route, lock and tick. 01/02/04/07/08: delete own key, route stays. 10: "no reader left", leaves it to the firmware guides |
| Removed routes answer | JSON 404 for `/api/*` (new) | 03 A7 and B7 already assume a 404 ("It gets 404 from `/api/chat`"); 12 §4 assumes `index.html` at 200. Only one can be true |
| `tools/pagetest/check_pages.py` | DELETE | 10: DELETE. 02: EDIT `:84`. 04: EDIT (delete `:119-134`). 05: EDIT "or DELETE". 06: KEEP. 08 runs it as a proof (`A10`) |
| `tools/pagetest/links_test.mjs` | DELETE, and its unconditional line in `run.sh:14` | 10: DELETE. 05: EDIT `:32-40`. 08: EDIT `:22-30`, and runs it as a proof. 06: KEEP |
| `visitor_writes_test.mjs` Files block | rewrite on `gallery.html` (about 11 checks left) | 10 §4.11: delete the block (6 left). 06 §8.3: its own edit |
| `ui_update_test.mjs:24`, `make_vectors.py:35-36`, `uitest.cpp:117` fixtures | rename to non-removed names | 01: KEEP "or EDIT in lockstep". 06: KEEP. 13: UNCHANGED "optional tidy". 10: EDIT `ui_update_test` |
| `test_card_path.py` | "DELETE or EDIT" | 01, 15: DELETE |
| guardtest count after | "fewer than 384" | 13: 319 with its edited test (trial B) |
| `jquery.min.js`, `placeholder.jpg` | kept in the count; jquery an owner question | 10: DELETE both. 05: `placeholder.jpg` KEEP-SHARED |
| Release notes on leftovers | "no longer appear anywhere" | 03: `/.chat` readable by anyone, delete at boot |

### Citation check

Sample 26, seed 14 (`scripts/cites.py`, 73 citations with an explicit file to draw from). Wrong in
the sample: **0**. One wrong citation seen outside the sample: `check-site.sh:193-196` (§1.3; the
file has 127 lines). `NomadGuard.h:172-174`, cited twice for "the guard refuses visitor writes",
is the comment above the rule, not the rule (`:175-178`); close enough.

### What the author must fix

1. Add the firmware-side closing of the removed pages for old cards: the 16 page names and their
   short names answer with the home page, and say plainly that without it Books, Files, Workshop,
   Cookbook and Translate keep working from an old card (BLOCKER).
2. Replace "constant `/api/menu`" as the home-page fix with: `GET /api/ui-config` lists the nine
   removed keys as hidden; keep `/api/menu` as a constant with all six keys `false`; rewrite check
   7 to expect exactly Movies, Shows, Music, Gallery, in the four cases of the table above.
3. State the forward rule (the 1.0.1 `admin.html`, `admin.js` and `nomad-utils.js` must drive a
   2.0.0 firmware through sign-in and an interface update; `uiFormat` and the list grammar do not
   change) and add the pagetest for it, with the 1.0.1 files as fixtures and a list of more than
   512 removes.
4. Correct §2.7 step 7 and §7.1: leftovers stay readable and listable; make the `/.chat` boot
   delete a requirement with guide 03; say hotspot-only units cannot take the interface update.
5. In §4.4, count a lock timeout as a failed remove (`NomadUpdate.h:344`, `:421`), and drop the
   watchdog wording.
6. Take one position with guides 11 and 12 on `/api/menu`, the lock at `:7803` and the tick at
   `:9185`, and on what a removed `/api/` route answers.
7. Withdraw "1.0.x cannot be told better"; list the second-list option for the owner.
8. Settle the suite verdicts that differ (`check_pages.py`, `links_test.mjs`, the Files block of
   `visitor_writes_test.mjs`, the three fixture names) and remove guide 08's proofs that run a
   deleted suite.
9. Tighten §10 as in the weak-proofs table; add `docs/building-and-verifying.md:101-104` to the
   edits; fix the `check-site.sh` citation; replace the fixed 34 and 886 with "generated".


---

# Job 2: the whole repository

Method for all seven parts: scripts over the sixteen guides and the baseline tree
(`scripts/claims.py`, `uncited.py`, `dangling.py`, `removed_lists.py`, `cites.py`; output in
`out/`). I read guide text where a script flagged something, and read the code wherever I say
what the code does.

## 2.1 Every tracked file gets a verdict

`git ls-tree -r ecaa43c` lists 1,631 files. For each one the script looked for its path in every
guide (full path, the guide's own short form such as `NomadChat.h` or `assets/maps/`, globs and
`{a,b}` lists), and for the action in the guide's inventory row.

| | Files |
|---|---|
| Named by at least one guide, by file or by a folder that guide treats as a unit | **1,631 of 1,631** |
| Named by no guide | **0** |
| With a DELETE verdict from some guide (counting `assets/unzipit.min.js`, which 06 and 08 each hand to "whichever lands second") | **1,277** |
| Left after the work | **354**, plus whatever is added |

The one file my script first reported as unnamed, `docs/Nomad Technical Diagram.png`, is in guide
16 (§2 line 86, §10 line 892); the script tripped on the space in its name.

**Folders handled as a unit** (checked that every tracked file under each is covered):

| Unit | Files | Verdict | Guide |
|---|---|---|---|
| `SD_Card_Template/assets/maps/` | 792 | DELETE | 01 |
| `SD_Card_Template/Maps/` | 188 | DELETE | 01 |
| `SD_Card_Template/Archive/` | 71 | DELETE | 02 |
| `SD_Card_Template/EmulatorJS/` | 45 | DELETE | 04 |
| `SD_Card_Template/Games/` | 27 | DELETE | 04 |
| `SD_Card_Template/assets/leaflet/` | 9 | DELETE | 01 |
| `SD_Card_Template/Books/`, `Files/`, `Workshop/`, `Cookbook/` | 8, 4, 4, 2 | DELETE | 05, 06, 08 |
| `firmware/.../src/xz/`, `src/zstd/` | 12, 6 | DELETE | 02, 13 |
| `tools/zimtest/` | 2 | DELETE | 02, 13, 14 |
| `SD_Card_Template/Movies/`, `Shows/`, `Music/`, `Gallery/` | 6, 8, 24, 7 | KEEP | 16 §9, 10 |
| root `Nomad*.png/jpg/gif`, `docs/assets/`, `docs/*.sll/.spj/.slt`, `brand/*.svg`, `case/` | 9, 11, 3, 4, 3 | unchanged | 16 §10, 09 |
| `docs/security-fixes/` | 13 | dated note each | 16 §6 |
| `firmware/.../src/AsyncWebServer/` and the other 81 firmware files | | UNCHANGED | 13 §2 |

**What is left by area, for the end-state test (2.7):**

| Area | Tracked today | DELETE | Left |
|---|---|---|---|
| `SD_Card_Template/` | 1,269 | 1,191 | 78 (25 root files, 8 in `assets/`, 45 sample media) |
| `firmware/` | 117 | 22 | 95 |
| `tools/card-tools/` | 77 | 47 | 30 (31 with guide 15's one new test) |
| `tools/pagetest/` | 17 | 7 | 10 |
| `tools/screen/` | 28 | 8 | 20 |
| `tools/zimtest/` | 2 | 2 | 0 |
| everything else | 121 | 0 | 121 |
| **Total** | **1,631** | **1,277** | **354** |

Ten of the 1,277 are disputed between guides (2.2): five screenshots, `placeholder.jpg`,
`jquery.min.js`, `check_pages.py`, `links_test.mjs`, `test_card_path.py`.

**The files that survive and still contain a removed-section word.** A file being named is not
the same as its lines being dealt with, so the second script took every text file that no guide
deletes (leaving out the `.ino`, which guides 11 and 12 cover line by line and sceptic D audits;
the dated records in `docs/security-fixes/` and `todo-plan.md`; minified vendor files and lock
files), searched it for the wide term list (map, pmtiles, leaflet, maplibre, osm, routing, archive,
zim, wiki, kiwix, chat, party, watch together, game, emulator, rom, doom, multiplayer, whiteboard,
book, comic, epub, pdf, opds, audiobook, read aloud, files page, docview, translat, xlate,
cookbook, recipe, workshop, stl, 3mf; any case), and listed each hit that is more than three lines
from every line any guide cites in that file.

| | |
|---|---|
| Kept text files holding at least one such word | 83 |
| Of those, files with a hit away from every citation | 33 (about 150 lines) |
| Read each one: real misses | **0** |

What the 150 lines were: JavaScript variables named `map` (`shows.html` 20 lines, `movies.html`,
`nomad-files.js`, `queue.html`, `nomad-utils.js:1004`); `git archive` and "archive" for a
download (`tools/build.sh`, `tools/build/lock.py`, `publish.sh:150`, `sketch.yaml:2`,
`fwtest/run.sh:23`); ffmpeg's `-map` (`fix_videos.py`, `subtitles.py`); `-ffile-prefix-map`
(`build.sh`); "ESP-ROM" (`docs/INSTALL.md:579`, `:870`, `flash-nomad.sh`); LVGL's gradient "maps"
(`lv_conf.h:154`); `.pdf` in the vendored web server's MIME table (`literals.h:164`, `:178`); the
GPL text. Two groups looked like misses and are not: `menu.html:292`, `:592`, `:612-615`,
`:1316` (the home search's book results) are in guide 05 §4 (lines 475-494) and guide 10 §4.1
(lines 216, 248) by bare line number; `tools/card-tools/pictures.py:333-490` (book covers) is
guide 15 §4.6 and its Appendix C `cut("pictures.py", "    Covers for books ", ...)`.

**References to deleted files from kept files** (`scripts/dangling.py`: the base name of every
file some guide deletes, searched in every kept text file): 127 references, **119 within three
lines of a guide citation**; the other 8 are all `<img src="/Logo.png">`, the kept root logo that
shares a name with a deleted sample file. Real dangling references: **0** outside the `.ino`.

**Images.** Guide 16 §10 lists every image and says which it did not open. I opened
`NomadNewScreen.png` (the original's main screen: "Connect to", a user count, two switches) and
four of the five kept card-tools screenshots (`01-start-pick-card`, `11-add-media-shows`,
`50-fix-videos`, `90-format-card`): none shows a removed section. They do say "Nomad Card Tools"
and "looks like a Nomad card", which `todo.md` already tracks. Not opened by anyone:
`52-subtitles.png`, `docs/Nomad Technical Diagram.png`, the root product photos.

### Findings, 2.1

- **None at BLOCKER or MAJOR.** At file level the sixteen slices do add up: no file is unclaimed
  and no kept file has an unexplained mention. The pack's real gaps are disagreements between
  guides (2.2, 2.6) and behaviour on old cards (Job 1), not missing files.
- **MINOR** `SD_Card_Template/assets/unzipit.min.js` has no DELETE row anywhere: guides 05, 06 and
  08 each mark it KEEP-SHARED and hand it on (06 §3.5 "only after guide 08"; 08 B2 "DELETE only
  after guide 06"). Guides 10 and 14 count it as gone. Someone must own the delete, its
  `THIRD-PARTY-NOTICES.md:53` row and its `ui-removed.txt` line.
- **MINOR** Guide 13's inventory says "116 files, a verdict for every tracked file" but gives no
  row to `ui_Screen1.c`, `ui_Screen1.h`, `ui_helpers.c`, `ui_helpers.h` that my parser could find;
  they hold no removed word, so nothing is lost.

## 2.2 Conflicting verdicts

Found by script (a DELETE in one guide's inventory against any other action in another's), then
the hot spots in the task read by hand. "Sequencing" means both guides end in the same place and
only the wording differs; those are listed once at the end.

### Real conflicts

| # | File or lines | Who says what | Severity |
|---|---|---|---|
| C1 | `NomadUsage.h:94`, `:104-105`, `:148-149` (the saved page counts) | Three different on-disk formats, all called `"v":2`. Detail in 2.6 | **BLOCKER** |
| C2 | `JcorpNomadProject.ino:4264-4345`, `:7803-7804`, `:9185` (`/api/menu`) | 12: remove route, lock, tick. 11 and 14: keep the route, constant answer. 01, 02, 04, 07, 08: delete own key, route stays. 10: no reader left. Detail in 2.6 | **BLOCKER** (one partial order crash-loops, guide 12 line 13) |
| C3 | `NomadStatus.h:29-34`, `NomadStatus.cpp`, `nomad_status_icons.c`, `tools/screen/icons/k-*.svg`, `preview.cpp` | 09: one edit to five kinds, required. 01, 02, 13: "module S, optional". 04, 05, 07, 08: each writes "`STATUS_SEGS 13` → `12`", which can be true for only the first of them. 06: "do it once". Detail in 2.6 | MAJOR |
| C4 | `JcorpNomadProject.ino:874-878` (`shouldSkipIndexingPath`) and `tools/card-tools/build_index.py:33-34` | 05: add `/Books` (if module B). 06: add `/Files`. 08, 12: ask the owner. 12 default: index leftovers as ordinary folders. 11, 02, 15: keep `/Archive`. Detail in 2.6 | MAJOR |
| C5 | `JcorpNomadProject.ino:8798-8807` (`POST /api/clock`) | 03 (A4.7 step 4) and 12 (E16): delete. 13 §4.6: "should **stay**" | MAJOR |
| C6 | `SD_Card_Template/placeholder.jpg` | 10: DELETE (after 04 and 05). 05: KEEP-SHARED "decide in guide 04/brand", and `LICENSING.md:67` "stays true". 10 rewrites `LICENSING.md:66-67`, `THIRD-PARTY-NOTICES.md:103`, `brand/README.md:13`, `:27-28`. 14 keeps it in the signed list | MAJOR |
| C7 | `SD_Card_Template/assets/jquery.min.js` | 10: DELETE. 16: delete recommended, "no guide owns it" (10 does). 14: kept, owner question 4 | MINOR |
| C8 | `tools/card-tools/docs/screens/02`, `10`, `20`, `40`, `61` `.png` | 15: DELETE all five (with ten more). 16: "retake, or delete with their README lines", and its order of work deletes only **ten** (§13 step 6). 02, 04, 05: REGENERATE. 01: KEEP (stale). 07, 08: EDIT (retake). Nothing in the repository can regenerate them (15 §12 item 6) | MAJOR |
| C9 | `tools/pagetest/check_pages.py` | 10, 14: DELETE. 02: EDIT `:84`. 04: EDIT (delete `:119-134`, `:15-17`) and add new checks to it (§8, line 624). 05: EDIT "or DELETE"; also suggests new checks at its end (line 803). 06: KEEP. 08 A10 runs it as a proof | MAJOR |
| C10 | `tools/pagetest/links_test.mjs` and `run.sh:14` | 10, 14: DELETE both. 05: EDIT `:32-40`. 08: EDIT `:22-30`; B10 runs it as a proof. `run.sh:14` runs it with no `[ -e ]` guard, so a deleted file with the line left in fails the suite | MAJOR |
| C11 | `tools/pagetest/visitor_writes_test.mjs:79-103` (the Files block) | 14: rewrite on `gallery.html`. 10 §4.11: delete. 06 §8.3: its own edit | MINOR |
| C12 | `tools/guardtest/guardtest.cpp` | 13: an exact diff, 319 checks pass (trial B). 14: rewrite the Files cases on `/Gallery`, delete Cookbook and whiteboard cases, "fewer than 384". 04, 06, 08: each adds new `NW_ADMIN` regression cases (04 line 602; 06 §8.2 "4 + 2 lines"; 08 A8). 03: comment only. 01: optional. The final file and its count depend on whose version is taken | MAJOR |
| C13 | The three fixture names: `tools/uitest/make_vectors.py:35-36`, `uitest.cpp:117`, `tools/pagetest/ui_update_test.mjs:24` | 14, 10: rename. 01, 06: KEEP. 13: UNCHANGED. 02: optional. Guide 14's own removedtest (§9 check 6) fails on them unless renamed or allow-listed | MINOR |
| C14 | `tools/card-tools/tests/test_card_path.py` | 01, 15: DELETE. 14: "DELETE or EDIT" | MINOR |
| C15 | The 512 limit itself | 14: raise to 2048, list every file. 01 §7: recommends a firmware sweep of retired folders plus a `--retired-dir` tool option, and adds only **2** lines to `ui-removed.txt`. 10 §12 item 3: "two releases, or a folder-remove primitive". 14 rejects all three (options B, C, E) | **BLOCKER** until one is chosen: 2.3 shows what falls through |
| C16 | What a removed `/api/` route answers | 14: JSON 404 (new code). 03 A7, B7 write as if it already were 404. 12 §4 (line 499): `index.html` at 200 | MAJOR |
| C17 | `README.md`, `THIRD-PARTY-NOTICES.md`, `docs/INSTALL.md`, `docs/building-and-verifying.md:96` | 16 rewrites them (52, 14, 24 and 1 edits). Guides 01 to 08 and 10 each give their own wording for the same lines (for example 04 §9 and 16 §4.4 both reword `building-and-verifying.md:96`) | MINOR, if guide 16 is declared the owner of the words |
| C18 | Counts | Removed interface files: 14 says 885, 10 says 887 (§7, line 556). Removes in the first list: 886 or 888 | MINOR |
| C19 | `NomadSupport.h:79` slot 15 | 13: `"-"`. 12: `""` or keep `"chat"`. 03: keep the slot. 11 F3: also allows renumbering table and `LOOP_AT` together. Slot 16 `"menu"` goes dead too and only 11 says so | MINOR |

### Sequencing only (same end state)

`archive.html` (01 keeps it until 02 deletes it); `epub.min.js`, `jszip.min.js`, `pdf.min.js`,
`pdf.worker.min.js`, `nomad-epub-guard.js` (02 keeps them for Books, 05 deletes); `nomad-xlate.js`
(02 a comment, 07 deletes); `translate.html` (03 notes a false positive, 07 deletes);
`cookbook.html`, `games.html`, `watch.html` (edits offered "only if kept"); `.system-ui.json`
(six guides each drop their key, 10 sets `hiddenPages` to `[]`: the same result); `menu.html`
`TILE_KEYS` and `runSix` (01, 04, 07, 08 remove one entry each and warn they are positional; 10
removes the whole mechanism: take 10); `admin.js` `UI_PAGES`, `DL_PAGES`, `UL_PAGES` (the same:
take 10); `tools/pagetest/run.sh`; `requirements.lock`, `nomad-tools.py`, `dev/cardzip.py` (01,
02, 04, 05, 07 give pieces, 15 gives the whole and an edit script: take 15).

### Findings, 2.2

19 real conflicts: **3 BLOCKER** (C1, C2, C15), **9 MAJOR** (C3, C4, C5, C6, C8, C9, C10, C12,
C16), **7 MINOR**. Every one comes from the same cause: a shared file was given to nine section
guides and to a cross-cutting guide, and nobody was told who wins. The cure is one line per
shared file in the implementation brief: **09 owns the status screen, 10 the web shell, 11 and 12
the `.ino`, 13 the firmware headers, 14 the suites and the update path, 15 the card tools, 16 the
words; where a section guide differs, the owner's version stands.** Then C1, C2, C4, C5, C6, C8
and C15 still need an answer, because there the owners disagree with each other.

## 2.3 One list of `tools/ui-removed.txt` additions

Each guide's own lines, merged by script and compared with the paths that leave the signed list
(`out/ui-200b/`, built from the baseline list and the template with every guide's deletions).

| Guide | Lines it adds | Which |
|---|---|---|
| 01 | **2** | `/maps.html`, `/maps-basic.html`; the 801 asset files only "if the tool takes" folder lines (§7 option A) |
| 02 | 6 | `/archive.html`, `/zim-sw.js`, `/assets/zim-frame.js`, `nomad-zim.js`, `xzwasm.min.js`, `fzstd.min.js` |
| 03 | 2 | `/chat.html`, `/watch.html` |
| 04 | 49 | `/games.html`, `/assets/mp-client.js`, `chess.min.js`, `tenuki.min.js`, and 45 under `/EmulatorJS/` |
| 05 | 16 | `/books.html`, `/comics.html`, `/epub.html`, `/pdf.html`, and 12 assets |
| 06 | 3 (+1 shared) | `/files.html`, `/docview.html`, `/assets/nomad-docs.js`; `unzipit.min.js` with 08 |
| 07 | 2 | `/translate.html`, `/assets/nomad-xlate.js` |
| 08 | 3 (+1 shared) | `/cookbook.html`, `/workshop.html`, `/assets/nomad-model.js`; `unzipit.min.js` with 06 |
| 10 | 2 | `/placeholder.jpg`, `/assets/jquery.min.js` |
| **Section guides together** | **86** | 41 root files and top-level assets, 45 EmulatorJS files |
| 14 | 885, generated | everything the 1.0.1 list had that its model of the template no longer ships |

The comparison:

| | Paths |
|---|---|
| Leave the signed list if every guide's deletions are done | **887** (17 root files, 24 top-level assets, 9 leaflet, 792 maps, 45 EmulatorJS) |
| In guide 14's 885 and in no section guide's list | **801**: all of `/assets/maps/**` (792) and `/assets/leaflet/**` (9). Guide 01 leaves them to a firmware sweep that guide 14 rejects |
| In a section guide's list and not in guide 14's 885 | **2**: `/assets/jquery.min.js`, `/placeholder.jpg` (guide 10) |
| In the 887 and named by nobody, exactly or by folder | 0 |
| The file's lines after the work | 1 (`/Nomad-Card-Tools.zip`, there today) + 887 = **888** |

All 41 root and top-level asset paths are claimed by exactly the guides one would expect; the
per-path table is `scripts/removed_lists.py`'s output.

### Findings, 2.3

- **BLOCKER** (the same as C15) If the implementer takes guide 01's two lines for Maps and guide
  14's limit, 801 files are removed only through `--previous`, once, and a card that skips 2.0.0
  keeps 4.3 MB of map code for good, which is the case guide 14 §2.2 warns about. If the
  implementer takes guide 01's sweep instead, guide 14's limit change, its tool guard, three of its
  new checks and its release plan are all moot. One decision, before any of it is written.
- **MAJOR** The list must be generated once, at the end, by guide 14's script (§4.3), and the
  section guides' hand lists dropped. Hand lists and a generated list side by side will drift, and
  the hand lists already miss 801 paths. Each section guide's "N removes of 512" sentence is then
  also wrong and should go.
- **MINOR** Guide 14's generator must run after guide 10's two deletes, or the list is 2 short and
  its own check 2 (§9: "every fixture path is either shipped or removed") is what catches it.

## 2.4 One list of what must land in the same commit

Gathered from every guide's order of work and every "same commit", "atomic", "together with".

| Group | What must move together | Why | Who says so |
|---|---|---|---|
| G1 Page registry | `.ino` `kMenuPages` and `kMenuPageNames` (`:2470-2479`), `pageIndexForFile` (`:2523-2538`), `kPageRoutes` (`:7334-7359`), and the `NomadUsage.h` format change; `watchOff` (`:2462`, `:2578-2579`) if Watch Together goes | the two arrays are indexed together (`sendPageOff`, `:2542`); `USAGE_PAGES` is sized from the first (`NomadUsage.h:25`) | 11 order 1; 13 §4.3; 06 order 4; 08 A11.3; 01, 04, 05, 07 |
| G2 Menu tiles | `.ino:4264-4345` (the `MENU_*` code, `g_menuJson`, `g_menuLock`, `menuFeaturesRefresh`, `nomadMenuTick`, `handleMenuFeatures`), `:7803-7804`, `:9185`; with 14's stub and JSON 404 | removing the lock's creation while the tick or handler still takes it asserts in `loop()` within 30 s | 12 F2 and line 13; 11 order 2; 14 §11.3 |
| G3 Deleted headers | `NomadChat.h`, `NomadParty.h`, `NomadZimCore.h`, `NomadZimServe.h`, `src/xz`, `src/zstd`, `tools/zimtest`, and nine `.ino` lines (`6561-6563`, `8791`, `8793-8796`, `9184`) | the sketch does not compile in between | 13 order 1 (trial A) |
| G4 Guard | `NomadGuard.h`, `tools/guardtest/guardtest.cpp`, and `.ino:6708`, `:7768`, `:7777-7778` | the `.ino` calls what the header deletes; guardtest compiles the header | 13 order 2 (trial B); 02 order 2; 06 order 2; 08 A11.2; 04 |
| G5 Games rooms | `gameMutex` (`.ino:790`, `:6923`), the `/api/mp/*` handlers (`:4354-4615`), `:6922-6929`, `:7270-7280` | a lock created and never used, or used and never created | 11 order 3; 12 line 495 |
| G6 Indexer | `.ino` bucket lists (`:5835-5839`, `:5851`, `:6180`), `shouldSkipIndexingPath` (`:874-878`), the Books rules in `writeNDIndexForDirLocked`; `tools/card-tools/build_index.py` `BUCKETS` and `SKIP_FOLDERS`; `NomadHealth.h:342` with `fix_videos.py:43` | the device rebuilds every index if a PC-built one does not match; 15's new parity test fails | 15 §4.5, order 3; 05 risk 1; 02 (`.ino:876` with `build_index.py:33`); 15 §4.8 |
| G7 Card tools and the zip | everything under `tools/card-tools/` (47 deletes, 17 edits, including `README.md`, which guide 16 also edits) and `SD_Card_Template/Travel-Card-Tools.zip` | `check-zip.sh` fails CI unless the zip is a rebuild of the folder | 15 order 2; 01 order 4; 16 §13 |
| G8 Zip's copied-in files | `dev/cardzip.py` `FROM_TEMPLATE` (`:58-59`) before or with the deletion of `assets/nomad-zim.js` and `fzstd.min.js` | `cardzip.py` opens them on every build and check | 15 order 1; 14 §5; 02 |
| G9 Status screen | `NomadStatus.h`, `NomadStatus.cpp`, `preview.cpp`, the eight `k-*.svg`, regenerated `nomad_status_icons.c` | arrays sized by `SK_COUNT`; a declared icon with no array does not link | 09 order 1 |
| G10 The limit | `NomadUiManifest.h:37`, `ui-manifest.py:40` and the new guard, the generated `ui-removed.txt` lines, the new uitest vectors | `tools/release/run.sh` fails if the lines land without the constant (14 §8.3, run) | 14 order 1 |
| G11 Page tests | each deleted page with the suite that opens it: `links_test.mjs` and `run.sh:14` with `workshop.html` and `nomad-epub-guard.js`; `check_pages.py` with `epub.html`, `pdf.html`, `games.html`; `games_cores_test` with `games.html`; the two zim tests with `archive.html` | the suite throws on a missing page | 08 B11; 05 §4.3; 14 order 2 |
| G12 Cache-buster | `nomad-utils.js?v=55` in every kept page with the first edit to `nomad-utils.js` | a page beside an older script | 05 line 540; 06 line 271; 10 |
| G13 Notices | `THIRD-PARTY-NOTICES.md` and `LICENSING.md` rows with the files they describe | a notice for a file that is not shipped, or the reverse | 16 §13 step 3 |

**Groups that are really one commit:**

- **G6 is inside G7.** `build_index.py` lives in `tools/card-tools/`, so the firmware's indexer
  change, the PC indexer change and the rebuilt zip cannot be separated. Guide 15 says so for
  §4.5; nobody says it about the zip. And guide 16's edits to `tools/card-tools/README.md` change
  the zip too. In practice: firmware indexer + all of card-tools + the zip, once.
- **G3 before or with G4.** The guard edit deletes the ZIM part rules that `NomadZimServe.h:246-251`
  still calls (13 §6, line 729).
- **G1 with the usage fix, in one of two orders.** If the fix is "by name" (13's diff), it can land
  alone first (01 order 1 wants that) or with G1. If it is guide 11's index table, its
  `static_assert(... == USAGE_PAGES)` only compiles after the arrays shrink, so it cannot land
  first. The order follows from the choice in 2.6.
- **G2 touches G3's neighbourhood.** `.ino:9184` (G3) and `:9185` (G2) are adjacent lines and both
  leave a dead name in `NomadSupport.h:79`. Not one commit, but one person.
- **G10 is last and in the tag.** `publish.sh` remakes the list with the tag's own tools.

**Orders that contradict each other:**

| Subject | One guide | Another |
|---|---|---|
| Usage fix | 01 order 1: "first (separate commit)" | 11 order 1, 06, 08: "one commit" with `kMenuPages` |
| Firmware removal order | 13 order 1: all four headers and nine lines at once | 12 line 1054: "module by module" |
| Deleted suites | 14 order 2: "in the same commit as the feature they test" | 10 §4.11 line 473: "or leave them: each is guarded by `[ -e ... ]`" (true for all but `links_test.mjs`) |
| Status screen | 09: one commit, required | 01 order 2: "Module S in its own commit"; 13: optional |
| `cardzip.py` | 15 order 1: first | 02 order: its card-tools edits "after any other guide's card-tools edits in the same batch" |
| When to count removes | 14 order 1: last, generated | 01 to 08: each adds its lines in its own step |

### Findings, 2.4

- **MAJOR** G6 inside G7 (firmware indexer, PC indexer, zip) is stated by no guide as one commit.
  An implementer following guide 05 or 06 alone changes the firmware buckets and breaks either
  the parity test or `check-zip.sh`.
- **MAJOR** G2 is the one group where the wrong split is a crash loop on the device, not a red
  build. It needs to be a single named step with one author.
- **MINOR** The remaining order contradictions resolve themselves once the owners in 2.2 are
  named.
