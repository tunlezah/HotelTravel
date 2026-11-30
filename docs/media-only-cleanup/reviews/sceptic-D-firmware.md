# Sceptic D: the three firmware censuses (guides 11, 12, 13)

Reviewer brief: `reviews/00-sceptic-brief.md`. Baseline `ecaa43cd209c3cfedd163482529b4a0f952d3acd`.
Guides reviewed as they stand at commit `6165dad` (11, 12 and 13 are unchanged since `2fff22e`).
Scratch dir: `/tmp/claude-0/-home-user-travel/0e8f1b1d-e67c-5d5a-a860-4bf3e8a5e6de/scratchpad/sceptics/D`
(scripts in `scripts/`, parsed census in `census.json`, grep results in `keep-hits.txt` and
`edit-hits.txt`, trial trees in `trialA/` and `tree/`).

**STATUS: COMPLETE.** Part 1 gives the evidence, item by item, in the order of the task.
Part 2 is the per-guide verdict in the sceptic brief's format. Part 3 is the summary table,
the five fixes to make first, and the adjudications of 6a to 6f.

---

## Part 1. Results by task item

### Item 5. The build claim (guide 13, trial A): REPRODUCED

Method: `git clone -q /home/user/travel <scratch>/trialA`, deleted exactly `NomadChat.h`,
`NomadParty.h`, `NomadZimCore.h`, `NomadZimServe.h`, `src/xz/`, `src/zstd/` and the nine `.ino`
lines guide 13 §3.3 lists (6561, 6562, 6563, 8791, 8793, 8794, 8795, 8796, 9184), nothing
else, then `tools/build.sh --board s3-usba`. The diff is 23 files, 31,893 deletions, the same
stat as the author's own trial commit.

| Build | App image | Sketch | Globals | Result |
|---|---|---|---|---|
| Baseline (`scratchpad/baseline-dist`) | 2,355,520 | 2,355,275 | 142,864 | given |
| Guide 13's claim for trial A | 2,224,368 | 2,224,111 | 142,592 | |
| Mine, tree committed in the private clone, fresh `--build-dir` | **2,224,368** | **2,224,111** | **142,592** | exact match |
| Mine, uncommitted tree (stamp says `-dirty`) | 2,224,384 | 2,224,127 | 142,592 | +16 B |
| Mine, committed, but reusing the first build's object cache | 2,224,384 | 2,224,127 | 142,592 | +16 B |

The clean build differs from the author's binary in 91 bytes only: the commit id, the build
time and the checksums that follow from them (`cmp -l`, and a `strings` diff shows nothing
else). So:

- **The nine lines are the complete compile-forced set.** The build would have failed otherwise.
- The byte count is exact, with one caveat the guide does not state: the figure only
  reproduces from a **committed tree and a fresh build directory**. A dirty tree adds 16 bytes
  (`commit=...-dirty` appears twice in the image). A dev-mode rebuild over an older object
  cache also adds 16 bytes (two different `__TIME__` strings end up in the image). MINOR:
  guide 13 §6.3 should say so, or an implementer comparing sizes will see a 16-byte "mismatch".
- Trial B (2,217,680) was not rebuilt by me as a whole. Its header diffs were tested
  separately: see item 4/5b below (the four diffs in guide 13 apply cleanly to the baseline and
  guardtest gives 319 passed, 0 failed, as claimed).

### Item 1a. Are the census tables gap-free?

Parsed by script (`scripts/census.py`):

| Guide | Rows | First | Last | Gaps | Overlaps | Verdict counts (mine) | Guide's own count |
|---|---|---|---|---|---|---|---|
| 11 | 146 | 1 | 4750 | 0 | 0 | KEEP 96, EDIT 22, REMOVE 24, DEAD-AFTER 4 | same |
| 12 | 181 | 4650 | 9201 | 0 | 0 | KEEP 145, EDIT 14, REMOVE 21, DEAD-AFTER 1 | same |

Both tables are contiguous and their stated row counts are right. The 4650 to 4750 overlap is
one function, `handleRename`: guide 11 row `4623-4750` KEEP, guide 12 row `4650-4775` KEEP. They
agree. (Guide 11's note says the function "continues to about 4840"; it ends at 4774. MINOR.)

### Item 1b. 40 random rows per guide, read against the code

`scripts/sample.py`, seed `20261129`, 30 rows drawn from the KEEP rows and 10 from the rest,
per guide (the picks are in `sample.json`). For each I read the code at the row's first and
last lines, the line before and after (to test the boundary), the signatures inside, and for
the rows with a claim attached the whole body (for example `nomadIndexSweepTask` 1238-1290,
`handleListFiles` 3947-4023, `/mkdir` 7679-7737, `nomadUploadTarget` 6729-6760,
`bootCoordinatorTask` 6321-6397, `/api/index` 8293-8375, `/api/tasks` 8623-8649).

| Guide | Rows sampled | Boundary wrong | Name or description wrong | Verdict I disagree with |
|---|---|---|---|---|
| 11 | 40 | 0 | 0 | 0 |
| 12 | 40 | 0 | 0 | 0 |

Every sampled row starts and ends where the function or block does. I found no row marked
KEEP that I would mark otherwise. The censuses were read, not skimmed.

Things the sample turned up that are true but not said:

- Guide 12 flags `/connector` as "already dead" (right: `git grep -i connector` over the
  template and tools finds nothing). The same is true of `GET /api/index-nested`
  (`.ino:8376-8460`, with `NestedIndexStream` at `1123-1167`): no page, script or tool in the
  repository requests it (`git grep index-nested -- SD_Card_Template tools`: 0 hits). Also
  uncalled by any page: `/api/netdiag`, `/api/performance`, `/api/tasks`,
  `/api/sd-refresh-totals`. These are diagnostics and were dead before this work, so KEEP is a
  fair verdict, but guide 12's search-log row that puts `/api/performance` in "admin.js,
  menu.html, chat.html" is wrong (0 hits in the template). MINOR.
- Guide 12's search log says "`LOOP_AT` ... 17 `.ino` uses". There are 11
  (`.ino:9044-9048, 9174, 9179, 9182-9185, 9187`). Steps 5 to 10 are named in `kLoopSteps` but
  never set, so the table already carries unused slots today. MINOR, and it supports 6c.

### Item 2. References to removed sections inside KEEP and EDIT rows

Script `scripts/hits.py`: every `.ino` line matched against the wide term list (maps, pmtiles,
mbtiles, archive, zim, chat, party, watch, together, games, emulator, multiplayer, whiteboard,
books, comics, epub, pdf, opds, audiobook, files, docview, translate, xlate, cookbook, recipe,
workshop, stl, model, kiwix, wiki, cbz, cbr, rom, guest, visitor, leaflet, foliate, wasm, mjs,
m4b, mobi, azw, and the `mp`/`Mp`/`MP_` identifier forms; all case forms), then joined to the
census row that holds the line.

- **KEEP rows: 80 hits (27 in guide 11, 53 in guide 12).** I read every one. All are noise
  (`std::map`, `watchdog`, `files` as a plain word, `ROM download mode`, `fileSize`) or a
  justified keep that the row's note already explains (`.mjs`/`.wasm` MIME entries, the
  `/Files` comment examples at 1108 and 1227, `guest` in the Gallery upload switch). **No miss.**
- **EDIT rows: 143 hits.** Each was checked against the edit text in the guide. Two are not
  covered by any edit:
  1. `JcorpNomadProject.ino:6533` `path.endsWith(".mjs")` in `nomadCacheFor`. Guide 12 E6
     edits 6529, 6532 and 6538 and leaves this. Its own §6.6 says `.mjs` is dead once Maps
     goes. Harmless. MINOR.
  2. `sendSdFile`'s `gzSibling` parameter (`.ino:6457, 6461, 6467, 6491, 6509`). Guide 12
     removes the only caller that passes `true` (`7397`, with `nomadOnlyGzSibling`) and marks
     the `sendSdFile` row "Comment only, 6490". The parameter, its comment and two branches are
     then dead code that still compiles in. Guide 04 step 8 does cover it and removes the
     parameter, including the `false,` argument at `7295` and `7438`. **Contradiction** between
     guide 12 (row says comment-only) and guide 04. MINOR, but the implementer needs one answer.
- A second, wider pass (`sw.js`, `service worker`, `Cross-Origin`, `.gz`, `Content-Encoding`,
  `wb_`, `sandbox`, `community`, `search-index`, `g_safeDeep`, `SK_*`, `manifest`,
  `placeholder`) found nothing further in KEEP rows.

Conclusion for item 2: neither census is a lazy KEEP-everything list. At grep level the tables
are complete.

### Item 3. Routes

My own list, from the code (`scripts/routes.py`):

- `.ino`: 56 single `server.on(` calls, 8 probe paths registered in a loop (`7314-7329`),
  24 pages each registered twice (`7334-7373`): **112 registrations**, plus `onNotFound`.
  Guide 12 says 113 "direct"; that is 112 plus `onNotFound`. Correct.
- Every one of the 56 single registrations has a row in guide 12 §6.8 with the right line,
  method and path. The probes row and the pages row are right (24 entries, 13 to remove, 11
  left). Guide 12's totals (36 REMOVE, 5 EDIT, 1 DEAD-AFTER, 71 KEEP) add up.
- Headers and `.cpp` files: I counted every `server.on(` in each. All of guide 12's counts
  are right (DLNA 8, auth 9, bench 13, update 7, health 2, activity 3, storage health 2,
  firmware 6, support 4, usage 2, cast 6, party 9, zim 3, chat 3). Guide 13 §6.1 lists the 15
  removed ones with the right lines.
- Hand-matched paths: `onNotFound` (`7384-7454`) is fully covered by guide 12's branch table.
  The others are the card-lost middleware (`8774`, `/api/health` and `/bench/`), the
  `/assets/*` handler's `pdf.worker.` test (`7294`, guide 12 E9), `handleRangeRequest`'s
  `/archive/` tests (`3619`, `3680`, `3684`, guide 11 E-M2/E-M3), `pageIndexForFile`
  (`2526-2533`, guide 11 E-P4), the front handler's `/zimview/` (`NomadGuardWeb.h:149`,
  guide 13 §4.2), `kNomadWriteRoutes` (`NomadGuardWeb.h:80-86`, all kept) and `NomadLimit.h:24-29`
  (all kept). Nothing unlisted.

Findings:

1. **`/api/menu` has two verdicts.** Guide 11 §4.4: EDIT, keep the route. Guide 12 §2 row
   `7803-7804`, §4 removals, §6.8 and §10: REMOVE. Guide 14 §4.5 sides with guide 11. See 6a.
   MAJOR (a contradiction on a line that can brick the unit if half-applied).
2. **`POST /api/clock` has two verdicts.** Guide 12 E16: delete `8798-8807` (DEAD-AFTER).
   Guide 13 §4.6: "should **stay**", and its replacement comment for `NomadClock.h:1-3` says
   "any page may POST /api/clock". The two guides also give different replacement text for
   the same comment. MAJOR: pick one. (Either builds; trial C deleted it.)
3. **A route edit neither firmware guide has.** Guide 14 §4.5 adds to `onNotFound`
   (`.ino:7376`) `if (url.startsWith("/api/")) { 404 JSON }`. Guide 12 owns `onNotFound` and
   its E11 does not have it. With that shim **and** guide 12's removal of `/api/menu`, an old
   `menu.html` gets a real 404, returns `'old'`, and runs its six probes; `probeTranslate`
   and `probeDirBucket` read the card directly, so Translate, Cookbook and Workshop tiles
   come back on cards that hold those folders. That is the failure guide 11 feared, and it
   only exists if guide 14's shim lands without the constant `/api/menu` answer. The three
   edits (E11, the 404 shim, the constant answer) have to be written as one `onNotFound` /
   `/api/menu` change by one author. MAJOR.

### Item 4. Symbols

**Forward: every symbol marked REMOVE or DEAD-AFTER.** The decisive test is the compiler.
Trial C (below) applies guides 11, 12 and 13 together and builds, so no kept code in the
sketch's translation unit or in any `.cpp` still uses a removed symbol. For code the firmware
build does not compile I grepped `tools/` and the kept headers by hand:

- `tools/guardtest/guardtest.cpp` uses `nomadVisitorSaveMax`, `NomadZimPartCheck`,
  `nomadZimPartAdd`, `nomadZimPartsOk`, `nomadZimPartName`: covered by guide 13 §8's diff
  (applied: 319 passed).
- `tools/zimtest/` uses `NomadZimCore.h` and `src/zstd`: deleted by guide 13.
- `tools/screen/preview/preview.cpp:77-85` uses the eight removed `SK_*` values: covered by
  guide 13 module S (and guide 09).
- No other host suite includes a removed header (`grep -rn 'Nomad(Chat|Party|Zim)' tools`).

Two leftovers the guides do not list:

- **`nomadExtOf` (`NomadGuard.h:331-336`) is dead after guide 13's guard diff.** Its only
  caller was `nomadIsRecipe`, which the diff deletes. `static inline`, so no warning and no
  flash cost, but it is dead code in a security header and guide 13 §4.1 claims a
  rule-by-rule review. MINOR.
- **`NomadGuard.h:168` comment "Dotfiles are the community caches below."** The diff deletes
  the function "below" (`isCommunityPath`) and leaves the sentence pointing at nothing. MINOR.

**Reverse: the four deleted headers.** `scripts/hdrsyms.py` extracted every identifier the
four headers define (426 candidates: functions, globals, macros, types, enum constants,
namespaces) and looked for each in every kept `.ino/.h/.cpp/.c` and in `tools/`. 184 names
also appear in kept code; I went through the ones that look global (`hdrsyms.txt`). All are
coincidences: a different definition of the same name in kept code (`urlDecode` in the
`.ino:3251`, `jsonStr` in `nomadcast::`, `_sourceValid` overrides), or a use by the removed
header of something kept (`nomadFillStalled`, `stalledSince`). **Nothing kept uses anything
the four headers define**, apart from the nine lines trial A removes. Guide 12 §3.4 and
guide 13 §6.4 are right.

### Item 5b. Trial C: all three guides applied together

Not asked for, but it is the only way to test "would the edits work". In a private clone at
the baseline I applied, by script (`scripts/apply_trialC.py`, 95 edits by baseline line
number, each quoted "before" text asserted against the file):

- guide 11: every deletion in §3.6 and every edit E-I1 to E-I6, E-M1 to E-M3, E-P1 to E-P4,
  E-H1, E-C1 to E-C11;
- guide 12: E1 to E16 and every removal in §4, **except** line 7804, kept as guide 11 says;
- guide 13: the 22 file deletions, `tools/zimtest`, the four diffs as printed in the guide
  (`NomadGuard.h`, `NomadUsage.h`, `NomadStatus.*`, `guardtest.cpp`: all four apply cleanly
  with `patch`), §4.2, §4.4 and §4.5.

Result: `.ino` 9,201 to 8,150 lines. `tools/build.sh --board s3-usba`: **builds.**
Sketch 2,183,647 B (69% of the slot, 171,628 B under the baseline), globals 137,664 B
(5,200 B under). Host suites on that tree: guardtest 319/0, uitest 79/0, webtest 55/0 and "no
route has an empty request handler", fwtest 329/0, authtest 30/0, setuptest 39+16+11/0,
casttest 81,413/0, `tools/updatecfg/check.sh` "all checks passed" (this closes guide 12's
`UNVERIFIED` on `scan.py`: it does not key on any removed symbol).

So no edit in the three guides is syntactically broken, and none leaves a dangling call,
once the three conflicts are settled (`/api/menu`, `POST /api/clock`, `NomadUsage.h`). The
`s3-usbc` board was not built by anyone, including me.

### Item 6. Adjudications (from the code; the one-line forms are in Part 3)

**6a. `/api/menu`: guide 11's design is the safe one, but for a reason neither guide states
correctly.**

What the code does today: `handleMenuFeatures` (`.ino:4332-4345`) and `menuFeaturesRefresh`
(`4307-4322`) both call `xSemaphoreTake(g_menuLock, portMAX_DELAY)` with no null check (`4317`,
`4339`). The lock is created only at `7803`. `nomadMenuTick` (`4324-4330`) runs from `loop()` at
`9185`.

- Guide 12 is right about the crash: delete `7803` alone and the first `loop()` pass after
  5 s of uptime takes a null semaphore (`4327`: the first try is at `millis() >= 5000`, so
  "within 30 s" in guide 12 is true but loose: it is the first pass). Assertions are on in
  the pinned core (`CONFIG_COMPILER_OPTIMIZATION_ASSERTIONS_ENABLE`), so that is an abort on
  every start, and safe mode does not help because `loop()` is the same in safe mode. One
  correction: on a unit updated over the air the outcome is not a crash loop. The new image
  is still proving itself for its first 60 s (`NomadFirmware.h:10-17, 103-104, 415`), a crash
  in that window makes the boot loader go back to the old firmware, and the admin sees "it
  crashed while starting". Only a unit flashed by cable has nothing to go back to and loops.
- Guide 11 is wrong about why the route should stay. It says (E-H1) "A 404 makes it fall back
  to six probes". **This firmware never answers 404 for `/api/menu`.** With the route gone the
  request reaches `onNotFound` (`.ino:7376`); the URL has no dot and no media prefix, so it
  gets `/index.html` with status 200 (`7452-7454`). In `menu.html:1467-1476` that means
  `res.ok` is true, `JSON.parse` throws, and `probeMenu` returns `null`, not `'old'`. The six
  probes (`runSix`, `menu.html:1484-1491`) never run. `menu.html:402-403` says the same thing
  in its own comment ("old firmware answers unknown /api/* routes with the captive portal HTML
  at 200"). Guide 10 §7 repeats guide 11's mistake. Guide 12 has the mechanism right.
- Guide 12 calls the missing route "harmless". Not quite. With `null` for all six keys,
  `fold()` (`menu.html:1507-1514`) keeps whatever the phone has in `localStorage`
  `nomadMenuTiles.v1`. A phone that saw the Games, Maps or Cookbook tile before the update
  **keeps showing it**, and the page retries five more times at 5 s intervals, each one a
  card read of `index.html`. A constant all-false answer hides the six tiles at the first
  load and costs one small request.
- The firmware update reaches a unit **before** the interface update, by design: the signed
  interface list carries `minfw` and the device refuses a list that needs newer firmware
  (`NomadUiManifest.h:19, 315`; `NomadUpdate.h:248` "Update the firmware first"). So "new
  firmware, old `menu.html`" is the normal state of every field unit for some time, not a
  corner case.

The safe design, exactly:

1. Delete `.ino:4264-4330` (the comment, `MENU_ANY/ZIM/MAP`, `menuDirHas`,
   `menuTranslatePacks`, `g_menuJson`, `g_menuAt`, `g_menuLock`, `menuFeaturesRefresh`,
   `nomadMenuTick`).
2. Replace `.ino:4332-4345` with guide 11's constant handler (all six keys `false`,
   `Cache-Control: no-store`).
3. Delete `.ino:7803` (`g_menuLock = xSemaphoreCreateMutex();`). Keep `7804`.
4. Delete `.ino:9185` (`LOOP_AT(16); nomadMenuTick();`). Do not renumber `LOOP_AT(17)`.
5. `NomadSupport.h:79`: slot 16 `"menu"` becomes a placeholder like slot 15 (see 6c).
6. One commit. This is self-checking: because the declaration at `4303` goes too, leaving
   `7803` or `9185` behind is a **compile error**, not a boot loop. The crash guide 12 warns
   about needs `4303`/`4317`/`4339` to stay while `7803` goes, which neither guide proposes.
7. Remove the route one release later, once no 1.0.x `menu.html` can still be on a card.

What the authors must change: guide 12's row `7803-7804` (REMOVE both), its removal list
("Menu tiles ... 7803-7804"), its route table (`/api/menu` REMOVE) and its proof command
(`grep ... '"/api/menu"'` must print nothing) all contradict guide 11. Guide 11 must correct
the 404 claim. Guide 14 §4.5 independently reaches guide 11's design ("keep the route for as
long as v1.0.x cards can exist") and adds a JSON 404 for unknown `/api/*` URLs in
`onNotFound`. If that shim lands, guide 11's 404 story becomes true and the constant answer
stops being a nicety: without it old menus run the six probes and show Translate, Cookbook
and Workshop tiles straight from the card (item 3, finding 3).

**6b. `kMenuPages` and `/config/usage.json`: guide 13 §4.3 is correct and complete. Guide 11's
E-U1 is not safe on rollback. Guide 12's "keep the names in place" leaves the sections alive.**

`NomadUsage.h:104-105` writes `pages` as a 13-item array in `kMenuPages` order and `:148-149`
reads it back by position with no version check (`:94` writes `"v":1` but nothing reads it).

| Fix | Proposed by | Upgrade | Rollback (old 1.0.x firmware reads the new file) |
|---|---|---|---|
| Positional 4-item array, `"v":2`, v1 read through `kFromV1 = {0,1,2,4}` | guide 11 E-U1 | correct | **Wrong.** 1.0.x ignores `v`, reads the 4 numbers into slots 0 to 3: Gallery's count is shown and re-saved as **Books**, Gallery becomes 0. A later re-upgrade reads that file as v1 and Gallery stays 0. |
| Positional v2, v1 counts dropped | guide 05 §6.4 | loses history | Same misattribution as above. |
| Keep the 13 names in `kMenuPages` | guide 12 F1 option 1 | no shift | Fine, but `pageBit("files")` and `pageBit("games")` stay non-zero, so `visitorPageOn` no longer fails closed for removed pages, `uiConfigBuild` keeps accepting them, and `GET /api/usage` (`NomadUsage.h:113-114`) keeps listing Books, Files, Games... to the admin. A visible trace of every removed section. |
| `pages` as an object keyed by name, v1 array read through a frozen 13-name list | guide 13 §4.3 (also 01, 04, 06, 07, 08, 10) | correct | **Safe.** 1.0.x does `JsonArray pg = d["pages"]` on an object: a null array, size 0, so page counts restart at zero and nothing lands on the wrong page. It then writes a v1 array, which a re-upgrade reads correctly by name. |

Run, not argued: `usagetest/t.cpp` in the scratch dir compiles the 1.0.x loader and both new
loaders against the pinned ArduinoJson 7.3.0 and feeds them a 1.0.1 file with books=40,
gallery=500:

```
== guide 13 4.3 (keyed v2)
  after upgrade                      movies=100 shows=200 music=300 gallery=500
  new file: {"v":2,"pages":{"movies":100,"shows":200,"music":300,"gallery":500}}
  rollback: 1.0.1 reads the new file                       (all zero)
== guide 11 E-U1 (positional v2)
  after upgrade                      movies=100 shows=200 music=300 gallery=500
  new file: {"v":2,"pages":[100,200,300,500]}
  rollback: 1.0.1 reads the new file movies=100 shows=200 music=300 books=500
  re-upgrade after the rollback      movies=101 shows=200 music=300      (gallery lost)
```

So guide 13's fix never shows a wrong number; its cost on a rollback is that **all four**
page counts restart, not only the removed ones (the guide says "page counts start over",
which is accurate). If the owner wants rollback to keep the counts too, there is a third
form no guide proposes: keep writing the 13-slot v1 array in the frozen order, with zeros in
the removed slots, and read it through the same frozen list. Old firmware then reads every
kept count in its right place and no version bump is needed. Either is acceptable; guide
11's and guide 05's are not.

Checked for guide 13's diff: it applies to the baseline; the frozen list equals the order
1.0.0 and 1.0.1 shipped (`kMenuPages` last changed in `afb498c`, 2026-11-26, before both
releases on 2026-11-28); the loader keys on the shape of `pages`, not on `v`, which is the
robust choice; nothing else reads the file (`git grep usage.json`: `NomadUsage.h` and the
restore at `.ino:6947` only). One sentence to add: counts of removed pages are dropped at the
first save by the new firmware, so a rollback after that shows them as zero.

Guides 11 and 13 give **two different diffs for the same lines** (`NomadUsage.h:94, 148-149`).
An implementer cannot apply both. Guide 11 must defer to guide 13.

**6c. `kLoopSteps`: keep slots 15 and 16 as placeholders. Do not renumber.**

`g_runLoopAt` is `RTC_NOINIT_ATTR` (`NomadSupport.h:74`). It is read at the next start
(`:149`) only when the heartbeat restarted the board (`:147`). The one case where the number
is read by a **different** firmware than wrote it is a new image that hangs in `loop()` in
its first 60 s, before it has proved itself (`NomadFirmware.h:103`): the heartbeat restarts
it at 90 s, the boot loader takes that restart as a failed start and goes back, and the old
firmware then prints the new firmware's step number through its own table. With the numbers kept, "idle" is still 17 in both. With
renumbering, the old firmware would report "chat" for the new "idle". The bounds check at
`:149` means no crash either way, so this is diagnostic accuracy only, but the placeholder
costs nothing. Guides 12 (F3) and 13 (§4.4) agree; guide 11 (F3) offers renumbering as an
equal option and should not. Gap in all three: guide 13 changes only slot 15 (`"chat"` to
`"-"`). Once `nomadMenuTick` goes (6a), slot 16 `"menu"` is also a name for nothing and
should become `"-"` in the same edit. MINOR.

**6d. The folder lists: guide 12 is right, `"/"` must stay.**

`buildBucketIndex("/")` writes `root.index.ndjson` (`.ino:2074-2078`). `bootCoordinatorTask`
treats a missing `root.index.ndjson` as "never indexed" (`.ino:6355-6356`), shows "First-time
setup" and sets `requestIndexing` on every start. Confirmed. The exact final lists:

- `.ino:5835-5839`: `filePath.startsWith("/Shows/") || filePath.startsWith("/Music/") || filePath.startsWith("/Movies/") || filePath.startsWith("/Gallery/")`
- `.ino:5851`: `{ "/Shows", "/Music", "/Movies", "/Gallery", "/", NULL }`
- `.ino:6180`: `{ "Shows", "Music", "Movies", "Gallery", NULL }`
- `tools/card-tools/build_index.py:29-30`: `BUCKETS = ["/Shows", "/Music", "/Movies", "/Gallery", "/"]`
  (guide 15 §4.5 has exactly this and adds a test that parses `.ino:5851`; that test fails
  until the firmware line changes, so the two must land together).

One correction to guide 12 E4: "If it is missing from E2 but listed here, it is never indexed"
is right; "if a folder is in E2 but missing here, it is indexed twice" is right. But a folder
in **neither** list is still indexed, as an ordinary top-level folder (see 6e). Guide 12 says
so in §7; guide 11 denies it.

**6e. Old folders on field cards: they are indexed, at depth 10, but not at every boot. `/Books`
gets worse than today. Add them to `shouldSkipIndexingPath`.**

Facts from the code:

- `immediateEnqueueTopLevelTask` (`.ino:6168-6215`) queues **every** top-level folder that is
  not in its `buckets[]` and not refused by `shouldSkipIndexingPath`. `enqueueIndexUpdateForPath`
  (`6105-6144`) turns each into a `<Name>.index.ndjson` build at `maxDepth = 10`
  (`1616`), capped at 20,000 entries and 20 minutes (`1638-1639`).
- That task runs in two places only: `/generate-media` (admin, `7247`) and a boot where
  `bootReindexQueued` is set (`6374-6380`), which needs `/generate_once.flag` or the post-USB
  NVS flag **and** `autoGenerateMedia` (`7027-7036`). An ordinary boot does no index work. A
  first-ever index (`6356-6369`) runs the bucket loop only, not the top-level pass.
- Cost per entry is at least 2 ms of forced yield in each of two passes (`vTaskDelay(10)`
  every 5 entries, `1708-1712` and `1935-1939`), plus the card reads, with `indexBuildMutex`
  held for the whole build (`1554`), so every other index build waits.
- `/Files`, `/Games`, `/Cookbook`, `/Workshop`: bucket builds at depth 10 today, ordinary
  builds at depth 10 after. Same cost. `/Maps`, `/Translate`, `/EmulatorJS`, `/assets`: never
  buckets, already walked this way today. Same cost.
- **`/Books` is different.** Today it is a bucket at `maxDepth = 0` (`1613-1626`) and comic
  folders are never entered (`1653`, `1848`). After guide 11's E-I2 to E-I4 it is an ordinary
  folder at depth 10 with no comic skip, so every comic page on the card is walked twice. A
  card with 10,000 pages adds at least 40 s of yields plus reads to each reindex; above 20,000
  entries the build aborts at the cap, writes nothing (`1729-1733`), and does the same walk
  again at the next reindex. The device screen shows "Indexing / Books" while it does
  (guide 09 §5 notes this).
- Nothing kept reads those indexes. The admin file browser lists through `/listfiles`
  (`assets/nomad-files.js:140`), which does not ask `shouldSkipIndexingPath`.
- The index queue holds 16 requests and a full queue drops the request (`.ino:6136-6143`).
  Five more top-level folders in the top-level pass bring an old card closer to that limit,
  and the request that gets dropped may be for a folder that matters.

Who is right: guide 12 §7 has the mechanism right but its conclusion "the indexing cost on a
full old card is unchanged, not worse" is **wrong for `/Books`**. Guide 11 E-I6 says a
non-bucket folder "is never indexed except when an admin browses into it": **wrong**, and its
E-I2 behaviour note misses the reindex path. Guides 05 (§4.1 e5) and 06 (§4.5 item 9) have it
right and give the edit:

```cpp
if (path == "/Books" || path.startsWith("/Books/")) return true;
```

and the same for `/Files`. Recommendation: add all of Books, Files, Games, Cookbook, Workshop,
Maps, Translate in that exact-match form next to the kept `/Archive` line, in the same commit
as E2/E4. At the least `/Books` must go in, because E-I2 removes its depth limit. Whether
`build_index.py` `SKIP_FOLDERS` should mirror them is guide 15's question, and guides 05 and
15 answer it differently: the firmware still lists a skipped folder's **name** in the root
index (the entry is counted at `.ino:1693-1696` before the callee's skip test), while the PC
tool drops a skipped folder from the listing altogether (`build_index.py:135-136`). That
difference exists today for `/Archive`.

**6f. `/save`: the pieces fit, with one ordering error in guide 12.**

- Guide 12's E13 and guide 13's §4.1.1 give the same replacement for `.ino:7764-7782`
  (`if (!signedIn) return 401`). Either text compiles.
- "Explicit 401, not delete" is right. With the guard edited, a visitor `/save` is refused in
  the middleware (`NomadGuardWeb.h:206-224`: `/save` is `NV_SAVE`, and Gallery allows
  `NV_CREATE` only). The handler's own check is still needed for one case the middleware lets
  through: an empty `filename` (`NomadGuardWeb.h:214` `continue`, "the handler answers a
  missing parameter"), which the handler turns into path `"/"`.
- Guide 13's "one commit" rule is right: its `NomadGuard.h` diff removes `isCommunityPath`,
  `nomadVisitorSaveMax`, `nomadIsWhiteboardLayer` and `NOMAD_WB_MAX_LAYERS`, used at
  `.ino:6708, 7768, 7777, 7778`, and `nomadZimPart*`, used by `guardtest.cpp` and
  `NomadZimServe.h:246-251`.
- **Guide 12 §12 gets the order wrong**: "3. E13 after guide 04 and/or 08 decide, and after
  the NomadGuard.h edits. 4. E8 after guide 04." Landing the guard edit first and E13/E8 in a
  later commit leaves a commit that does not compile. It must read "in the same commit as".
  MAJOR (a wrong instruction; the compiler catches it).
- Guide 12's partial variants ("if only 04 is done...") cannot be combined with guide 13's
  guard diff, which removes the whiteboard **and** recipe rules in one piece. Fine if all the
  sections go together, which is the plan; say so.

### Item 7. Boot and runtime safety

I read `setup()` (`.ino:6762-9036`) and `loop()` (`9039-9189`) against guide 12's B1 to B29.

- **No step is missing.** Every statement in `setup()` falls in one of the 29 steps. Two small
  things the list folds into "logs": `nomad_send_gate = nomadSendGate` (`8781`, it is in the
  census row) and `nomadNoteCardFull(...)` at `8996`, which is a state change (it marks the
  card full after a restart during an upload), not a log line. MINOR.
- **The ZIM arena.** `nomadZimRegister` (`NomadZimServe.h:811-834`) claims 2 x 2304 KiB =
  4,718,592 bytes of PSRAM at step B22 and keeps it (guide 13's figure is exact; the "4.6 MB"
  in guide 12 is the code comment's rounding). What is allocated from PSRAM **before** it
  (the web log block, the LVGL queue, the usage table, the stacks of CfgWriter, DeleteWorker
  and StorageMonitor, the party store) is unaffected. What comes **after** it (Chat's ring,
  Play on TV's TLS and device tables in `NomadCast.h:218-605`, the stacks of IndexWorker,
  BootCoord and IndexSweep, and everything at run time: the 16 KB index buffer, the update
  list, the video-check arena) only gains room. Removing it changes no order and cannot make
  a later allocation fail: the one effect is about 4.5 MiB more free PSRAM in one piece.
- **The two tasks.** "zim" and "unzip" are made with `nomadCreateTask`, so stack and TCB are
  in PSRAM. Their removal changes internal RAM only by the route objects and two mutexes
  (a few hundred bytes more free when the two internal-stack tasks, "StreamingTask" and
  "UiTask", are made at `8858` and `8969`).
- **Does kept code size itself from free PSRAM?** No. `heap_caps_get_free_size(MALLOC_CAP_SPIRAM)`
  and the largest-block call are used only for reporting (`NomadSupport.h:306-307`,
  `NomadCast.h:681-690, 1101-1102`, `NomadBench.h:57`). Nothing grows a cache because more is
  free.
- **Does kept code check that the tasks or queues exist?** No. Nothing outside the removed
  header names "zim" or "unzip" or `zimsrv::*`. `/api/tasks` (`8623-8649`) reports three
  flags, not a task list. `NomadSupport.h:308` reports `uxTaskGetNumberOfTasks()` as a number
  only (it will be 2 lower).
- **Safe mode level 2** loses one effect ("no archive arena", `8794`). The others stay
  (`5690` hotspot only, `7068` no breakdown, no index work). Guide 13 §4.4 updates the comment.
- **`loop()`.** Chat and menu ticks sit below the card-lost early return (`9175`). Removing
  them removes two takes of `sdMutex` from `loop()` (chat's once a second, the menu's every
  30 s). Nothing kept depends on either.
- **The clock.** With Chat gone the clock is fed at admin sign-in only (`NomadAuth.h:637`),
  restored at B9 and saved every 10 minutes. Admin sessions keep working. Guides 12 and 13
  both say so.

**First boot after the update, on a card that still has everything.** Traced through the code:

1. B16: `/.system-ui.json` is read. `hiddenPages` keeps its old names as strings; `dlOff` and
   `ulOff` names for removed pages are dropped in RAM (`2584`) and from the file at the next
   admin save. One consequence nobody states: an admin who had turned downloads off for
   Books or Files finds `/media?file=/Files/x&download=1` allowed again (`3510`,
   `pageBitForPath` now gives 0). The download switch was never a read barrier (the same URL
   without `download` always worked), so MINOR, but it is a switch silently lifted.
2. B16: `/config/usage.json` v1 is read through whichever migration lands (6b).
3. B19: no reindex. Only USB mode sets the reindex flag (`usb_mode.cpp:86, 143, 149`); an OTA
   restart does not. `root.index.ndjson` exists, so BootCoord does nothing (`6387-6391`).
4. B22: no `/.chat/log.jsonl` read, no arena. `/.chat`, `/.whiteboard`,
   `/Archive/.nomad-zim/` stay on the card untouched and unread.
5. The old index files (`Books.index.ndjson`, `Files.`, `Games.`, `Cookbook.`, `Workshop.`)
   stay. `/api/index?path=/Books` still serves the stale one (`8343-8353`); the sweep
   (`1244-1290`) removes nested indexes only.
6. **Every old page file is still served.** See the BLOCKER below.

**BLOCKER (guide 11 E-P4, with guide 12 E10): the firmware update un-hides removed pages.**
`sendSdFile` answers 403 "turned off" for a hidden page only when `pageIndexForFile` knows the
file (`.ino:6462-6464`). The template every v1.0.x card shipped with hides seven sections
(`SD_Card_Template/.system-ui.json`: games, maps, archive, translate, cookbook, workshop,
chat). Today `/games.html`, `/maps.html`, `/maps-basic.html`, `/archive.html`,
`/translate.html`, `/cookbook.html`, `/workshop.html`, `/chat.html` and `/Games/*.html` answer
403 on those cards. After E-P1 and E-P4 `pageIndexForFile` returns -1 for all of them, E10
removes their routes, and the request falls to `onNotFound`'s file branch (`7411`, any URL
with a dot), which serves the old file from the card as a trusted root page (not sandboxed:
`NomadGuard.h:416`; only `/Games/*.html` become inert, because guide 13's guard edit
sandboxes them). The same is true of `/books.html` and `/files.html` for an admin who had
hidden those. The old `menu.html` still hides the tiles (it reads `hiddenPages` itself,
`menu.html:1386`), so the pages are reached by address, bookmark or a link from another old
page, which is exactly what the 403 was there to stop (`.ino:2475-2476`: "so typing the
address doesn't get round it").

The firmware reaches units before the interface does (`minfw`, see 6a), and a unit whose
owner never runs the interface update stays like this for good (guide 14 §7.4). On such a
unit Translate works fully (client-side, packs read from `/Translate`), Cookbook and
Workshop read, and Books and Files work through `/api/index`, `/listfiles` and `/media`.
So following guides 11 and 12 as written makes removed sections **more** reachable than
they are today. Both guides see half of this (11: F8 and U3, "a firmware-side refusal list
would be needed. Raise it with the owner"; 12 §7, "the firmware alone does not hide them")
and neither writes the edit. Guide 10 §7 asks the firmware guide for exactly this.

Fix, in the same commit as E-P4: keep a short table of the removed page files (the 16 root
pages that `tools/ui-removed.txt` will list, plus `/games/*.html`) and answer them before
the card is touched, for example in `sendSdFile` where the hidden check is now:

```cpp
if (mime == "text/html" && nomadRemovedPage(filePath)) { request->redirect("/menu"); return; }
```

It is the same kind of shim as the constant `/api/menu` answer, it costs about 300 bytes,
and it must stay for as long as a v1.0.x card can exist. Add a guardtest-style or webtest
case so it cannot be "tidied" away.

### Item 8. Guide 14, and contradictions with the other guides

Guide 14 exists and was read (`§2.6`, `§4`, `§5`, `§6`, `§7`). It changes three verdicts in
guide 13 and adds two edits to the `.ino` halves:

| Line or file | Guide 13 / 11 / 12 | Other guide | Who is right |
|---|---|---|---|
| `NomadUiManifest.h:37` `NOMAD_UI_MAX_REMOVES` | 13: file UNCHANGED | 14 §4.1: 512 to 2048, or the 2.0.0 firmware refuses its own 886-remove list | 14. Guide 13's inventory must say EDIT. Without it the signed interface update fails (`UI_E_FORMAT`, `NomadUiManifest.h:227`) |
| `NomadUpdate.h:350, 419-429` | 13: UNCHANGED | 14 §4.4: yield in the remove loop, `reserve` | 14 |
| `NomadUpdateConfig.h:25` | 13: UNCHANGED | 14 §4.6: version `2.0.0` | 14 |
| `tools/uitest` | 13 §8: "Unchanged", 79 passed | 14 §8.3: rename fixtures, add remove-limit vectors | 14; the count will not stay 79 |
| `/api/menu` | 11: keep, constant. 12: remove | 14 §4.5: keep "in practice for ever"; 10 §7 offers both | 11 and 14 |
| `onNotFound` | 12 E11: no `/api/` rule | 14 §4.5: JSON 404 for `/api/*` | needs one author; see item 3, finding 3 |
| `POST /api/clock` (`.ino:8798-8807`) | 12 E16: delete. 13 §4.6: keep | 03 A4.2: delete (recommended) | delete, unless a kept page gets the ping; 13 must stop documenting the route as present |
| `NomadClock.h:1-3` | 12 and 13 give different text | 03 A4.8 gives a third | one text; 03's and 12's agree in substance |
| `NomadUsage.h:94, 148-149` | 11 E-U1: positional v2. 13 §4.3: keyed v2 | 05 §6.4: v2, drop v1. 01, 04, 06, 07, 08, 10: keyed | 13 (6b) |
| `kLoopSteps` slot 15 text | 12: `""` or keep "chat". 13: `"-"` | 03 A4.9: `"chat (removed)"` or keep with a comment | any placeholder; but 13's proof (`'"chat"'` prints nothing) fails with two of the five wordings |
| `nomadMediaMime` `.epub` (`.ino:3304`) | 11 E-M1: delete, "nothing kept plays or shows them" | 05 §4.1 k: keep, the admin file browser opens it | 05. `nomad-files.js:58` lists `pdf|epub` in the same regex guide 11 cites for `.pdf` |
| `shouldSkipIndexingPath` (`.ino:874-878`) | 11: keep `/Archive` only. 12: owner question | 05, 06: add `/Books`, `/Files`. 09: notes the screen shows "Indexing / Books" | add them (6e) |
| `sendSdFile` `gzSibling` | 12: comment-only edit | 04 step 8: remove the parameter | 04 |
| `tools/guardtest/guardtest.cpp` | 13 §8: one whole diff, 319 passed | 01 (`:322`), 04 (`:321, 324`), 06 (`:315, 317, 325`) each edit the same lines differently | 13's diff is the tested one; the others must be folded into it, and the count will then differ from 319 |
| `NomadStatus.*` (module S) | 13: optional | 09: its main edit, same five kinds, plus a `static_assert` | same result; 13 should not call it optional if 09 does it |
| `nomad_status_icons.c` | 13: delete eight blocks by hand until Inkscape is available | brief §3: generated files are regenerated, never hand-edited | regenerate; the hand edit is a stopgap and 13 says so |

Guides that agree with these three and were checked: 04 and 14 on keeping `/emulatorjs` in
`isInterfacePath` (13 §4.1); 04 on sandboxing `/Games/` and `/EmulatorJS/` (13 §4.1); 15 on
the final bucket list (12 E2); 02 on the `/zimview/` OPTIONS exception (13 §4.2); 03 on not
renumbering `LOOP_AT` (12 F3, 13 §4.4).

---

### Item 9. The proof-of-removal commands, run

Every command in the three guides was run against today's tree and against the trial C tree
(`scripts/proofs11.sh`, `proofs12.sh`, `proofs13.sh`).

- **Print something today:** all of them, except guide 12's empty-handler grep (`§10`, the
  `\[\]\(AsyncWebServerRequest ...\) *\{ *\}` line). It prints nothing today, so it proves
  nothing about the removal. It is a regression guard and should be labelled as one.
- **After the removal** (trial C), these do not behave as their guide says:

| Guide | Command | Says | Prints after | Why |
|---|---|---|---|---|
| 11 | `grep -nE '/Archive' $f` | "only the skip at the old line 876" | 2 lines | also the comment at old `8358`, which guide 12 E14 keeps |
| 11 | `grep -n 'kFromV1' NomadUsage.h` | "must print the migration" | nothing | it tests for guide 11's own fix, the wrong one (6b) |
| 11 | `grep -nE '"books"\|"files"\|...'` | exception "the `/api/menu` constant" | only the three `["files"]` lines | the pattern cannot match `\"archive\"` inside a C string. Today it does not see `.ino:4310-4315` either, so it would not notice the menu JSON surviving |
| 12 | `grep -nE '"/(Books\|Files\|...\|Archive\|...)'` | nothing | 2 lines | the `/Archive` skip at `876`, which guide 12 itself recommends keeping (§7, E14), and the comment example at `1227` (guide 11: KEEP) |
| 12 | `grep -nE 'nomadMenuTick\|handleMenuFeatures\|g_menuLock\|"/api/menu"'` | nothing | 2 lines | contradicts guide 11 and guide 14, which keep the route |
| 13 | `git grep -n -E 'nomadChat\|...\|NomadZim\|...' -- firmware tools .github` | nothing | 10 lines | `tools/card-tools/zim/zim_indexer.js` and `tools/pagetest/zim_*.mjs`, deleted by guide 02, not by 13. Say "after guide 02" |

- **Missing proofs.** Guide 13 has no command for `NomadUsage.h` (for example that `pg.add(`
  is gone from the file form), `NomadHealth.h:342` (`"Files"`), or `NomadClock.h` (`chat`).
  Guide 11 has none for `watchOff` (E-P2). None of the three checks the escaped JSON key
  form `\"games\"`.

---

## Part 2. Per-guide verdicts

## 11-firmware-ino-part1.md

Verdict: **FAIL** (one BLOCKER, in an otherwise accurate and fully read census).

The table is gap-free, the row boundaries are exact, no KEEP row hides a reference to a
removed section, every edit compiles, and the indexer edits do leave the four kept indexes
and the root index byte-identical (checked by reading both passes: the comic flag and the
depth rule only ever fire for paths under `/Books`). What fails is one edit's effect on
units in the field, and two wrong statements about how the firmware behaves.

### Misses

1. **BLOCKER. E-P4 (with E-P1) un-hides removed pages on every default v1.0.x card.**
   `JcorpNomadProject.ino:6462-6464`, `2523-2538`, `SD_Card_Template/.system-ui.json`. Full
   trace and fix in item 7. The guide names the need (F8, U3) and then makes the edit
   without it.
2. MINOR. The download switch for removed folders is silently lifted (`.ino:2584`, `3510`).
   §3.3 calls the dropped `dlOff` names "harmless" without saying what they did.
3. MINOR. `urlDecode` (`.ino:100`, `3251-3269`) has **no caller anywhere**, today or after.
   The row and §1 give `NomadGuard.h:78, 266` as its users; both are comments
   (`NomadGuard.h` keeps its own copy, `nomadSketchDecode`). It belongs in F11's list of
   already-dead code. A grep hit was taken for a use without reading the line.

### Errors

1. **MAJOR. E-I6 and the E-I2 "behaviour change" note are wrong about non-bucket folders.**
   Guide lines 290-294 and 345-347: "never indexed except when an admin browses into it".
   `immediateEnqueueTopLevelTask` (`.ino:6168-6215`) queues every one of them on a boot
   reindex and on the admin's full index. For `/Books` the edit turns a depth-0 bucket with a
   comic skip into a depth-10 walk of every page (6e). The guide's own row for
   `shouldSkipIndexingPath` cites `6188`, so the caller was seen and its effect not followed.
2. **MAJOR. E-U1 is not rollback-safe**, and §10 makes the implementer prove it is in
   (`kFromV1`). See 6b, with the host test.
3. MINOR. E-H1: "A 404 makes it fall back to six probes" (guide lines 525-528). This firmware
   answers 200 with `index.html` (`.ino:7452-7454`); `probeMenu` returns `null`, and the six
   probes do not run. The design (keep the route, constant answer) is still the right one (6a).
4. MINOR. E-M1: "Nothing kept plays or shows them" is false for `.epub`.
   `assets/nomad-files.js:58`, the line the guide cites for `.pdf`, lists `pdf|epub`.
   Guide 05 keeps both.
5. MINOR. F3 offers renumbering `LOOP_AT` as an equal choice. It is not (6c).
6. MINOR. Row `4623-4750`: `handleRename` "continues to about 4840". It ends at `4774`.

### Unsafe edits

None that breaks the build: all of §3 was applied and compiled (trial C). Two cautions:

- §5 and §4.3 give the `gameMutex` block as `6922-6929` and "6923 to 6929". The block's
  closing brace is on `6930` (guide 12 has `6922-6930`). Deleting what guide 11 says leaves a
  stray `}` that ends `setup()` early. The compiler catches it. MINOR.
- E-U1 names `NomadUsage.h:92` for `d["v"] = 1;`. It is line `94`. MINOR.

### Weak proofs

See item 9: the `/Archive` grep prints two lines, the `kFromV1` grep enforces the wrong fix,
and the quoted-name grep cannot see names inside JSON string literals.

### Contradictions with other guides

- `/api/menu` route: guide 12 removes it. Guide 14 keeps it. (6a)
- `NomadUsage.h`: guide 13 gives a different diff for the same lines. (6b)
- `.epub` MIME: guide 05 keeps it.
- `shouldSkipIndexingPath`: guides 05 and 06 add lines; guide 11 changes a comment only.
- `sendSdFile` and `gzSibling`: guide 04 removes the parameter; neither firmware half does.

### Citation check

The 40-row sample (item 1b): 0 wrong. `file:line` citations: sample of 26 with seed
`20261140` (`scripts/cites.py 11 26`), **2 wrong**. Because that is the limit, I checked all
50 `file:line` citations in the guide: **4 wrong**.

| Guide says | Really |
|---|---|
| `NomadUsage.h:92` holds `d["v"] = 1;` | line 94 |
| `gameMutex` creation block `.ino:6922-6929` | `6922-6930` |
| `nomadLocalIP` kept user `NomadDLNA.cpp:21` | line 22 (21 is `webLogf`) |
| `urlDecode` used at `NomadGuard.h:78, 266` | both are comments; no use exists |

### What the author must fix

1. Add the removed-page refusal to E-P4 (BLOCKER).
2. Replace E-U1 with a pointer to guide 13 §4.3 and drop the `kFromV1` proof.
3. Correct E-I6 and E-I2: non-bucket folders are indexed; add the skip lines (at least
   `/Books`) to E-I6.
4. Correct the 404 claim in E-H1; state that guides 12 and 14 must match on `7804`.
5. Keep `.epub` in E-M1 or say why the admin file browser should lose it.
6. Fix the four citations; move `urlDecode` to the dead-code list.
7. F3: recommend the placeholder only.

## 12-firmware-ino-part2.md

Verdict: **PASS WITH GAPS.**

The census is complete and exact: 181 rows, every route present once with the right line,
every header's route count right, the boot list complete, the `"/"` warning correct. The
edits compile. The gaps are one wrong verdict, one wrong conclusion, and an ordering
instruction that contradicts guide 13.

### Misses

1. **MAJOR. The serving path for removed pages.** This guide owns `kPageRoutes` and
   `onNotFound`. §7 says old pages "stay servable" and that "the firmware alone does not
   hide them", then leaves it to other guides. With guide 11's E-P4 that becomes the
   BLOCKER in item 7. The refusal belongs in this half (`sendSdFile`, `.ino:6462`) and
   nobody wrote it.
2. **MAJOR. `onNotFound` and unknown `/api/*` URLs.** Guide 14 §4.5 adds a JSON 404 before
   the file branch. E11 does not have it, and its interplay with the `/api/menu` removal is
   the one combination that brings optional tiles back (item 3, finding 3).
3. MINOR. `sendSdFile`'s `gzSibling` parameter is dead after E11 (`.ino:6457-6509`); the
   row says "comment only". Guide 04 removes it.
4. MINOR. `.mjs` in `nomadCacheFor` (`.ino:6533`) is left by E6.
5. MINOR. `GET /api/index-nested` (`.ino:8376-8460`) has no caller in the repository,
   like `/connector`. Not caused by this work; worth the same "already dead" note.

### Errors

1. **MAJOR. `/api/menu` is marked REMOVE** (row `7803-7804`, §4, §6.8, §10). Removing it is
   not "harmless": phones keep whatever tiles they had cached and retry five times
   (`menu.html:1507-1527`). Keep the route with guide 11's constant answer (6a).
2. **MAJOR. §7: "the indexing cost on a full old card is unchanged, not worse."** True for
   Files, Games, Cookbook, Workshop, Maps and Translate. False for `/Books` (6e). The owner
   question that follows from it (§12 question 3) is therefore put with the wrong default.
3. MINOR. Summary risk 1 and F2: "asserts in `loop()` within 30 s". It is the first pass
   after 5 s of uptime (`.ino:4327`).
4. MINOR. Search log: "`LOOP_AT` ... 17 `.ino` uses" (there are 11), and `/api/performance`
   listed as found in `admin.js, menu.html, chat.html` (0 hits in the template).

### Unsafe edits

1. **MAJOR. §12 order, steps 3 and 4:** "E13 after ... the NomadGuard.h edits", "E8 after
   guide 04". The guard edit removes four symbols that `.ino:6708, 7768, 7777, 7778` use, so
   any commit that has the guard edit without E8 and E13 does not compile. Guide 13 §4 and
   §6.4 say "same commit". Change "after" to "in the same commit as" (6f).
2. No other edit is unsafe. E2, E4, E10, E11, E13, E15, E16 and the removals were applied
   and built (trial C).

### Weak proofs

See item 9: one command contradicts the guide's own `/Archive` recommendation, one
contradicts guide 11, one prints nothing today.

### Contradictions with other guides

- `/api/menu`: guides 11 and 14.
- `POST /api/clock`: guide 13 keeps it; guide 03 agrees with this guide.
- `kLoopSteps[15]` text: `""` or "chat" here, `"-"` in 13, `"chat (removed)"` in 03.
- `shouldSkipIndexingPath`: guides 05 and 06 add the old folders; this guide asks the owner.
- `gzSibling`: guide 04.

### Citation check

The 40-row sample: 0 wrong. `file:line` citations: 30 sampled with seed `20261141`
(`scripts/cites.py 12 30`), **0 wrong**.

### What the author must fix

1. `/api/menu`: change the verdict to EDIT (keep `7804`, delete `7803` and `9185`) and fix
   the route table and the proof command.
2. Write the removed-page refusal with guide 11, and the `/api/*` 404 with guide 14, as one
   `onNotFound` / `sendSdFile` edit.
3. Correct §7 for `/Books` and recommend the skip lines.
4. §12: "same commit" for the guard edit, E8, E13 and guardtest.
5. Proof §10: allow the `/Archive` skip and the `1227` comment, or stop recommending them.
6. Note `gzSibling`, `.mjs` at `6533`, and the already-dead routes.

## 13-firmware-modules-and-build.md

Verdict: **PASS WITH GAPS.**

The strongest of the three. The build claim reproduces to the byte. The four diffs printed
in the guide apply cleanly and do what it says (guardtest 319/0, uitest 79/0, and they build
together with both `.ino` guides). Every non-`.ino` firmware file with a reference to a
removed section is named (my tight grep over the kept headers and `.cpp` files found no
hit the guide does not cover). The `NomadUsage.h` fix is the right one. The gaps are at the
edges, where another guide's decision changes a verdict.

### Misses

1. **MAJOR. Three files marked UNCHANGED that the update path must edit:**
   `NomadUiManifest.h` (`:37`, the 512-remove limit), `NomadUpdate.h` (`:350, 419-429`) and
   `NomadUpdateConfig.h` (`:25`). Guide 14 §4.1, §4.4, §4.6. With the limit unchanged the
   2.0.0 firmware refuses the 2.0.0 interface list. The inventory count (EDIT 12,
   UNCHANGED 81) changes.
2. MINOR. `nomadExtOf` (`NomadGuard.h:331-336`) is dead after the §4.1 diff.
3. MINOR. `NomadGuard.h:168` "Dotfiles are the community caches below" is left pointing at
   the deleted `isCommunityPath`; `NomadGuard.h:216` keeps a `/Files/../config` example
   while its neighbours were changed to Gallery.
4. MINOR. `kLoopSteps[16]` `"menu"` (`NomadSupport.h:79`) also becomes a name for nothing
   once the menu tick goes; §4.4 changes slot 15 only.
5. MINOR. §9 misses kept files that name the deleted headers:
   `docs/security-fixes/6.5-wifi-mode-hardening.md:42, 44`, `docs/security-fixes/README.md:224,
   385, 431, 454`, `todo-plan.md:36` (lists zimtest among the CI suites) and the comment at
   `SD_Card_Template/admin.js:1774` ("NomadChat.h").

### Errors

1. **MAJOR. §4.6: "`POST /api/clock` itself should stay"**, and the replacement comment for
   `NomadClock.h:1-3` says "any page may POST /api/clock". Guides 03 and 12 delete the route
   (`.ino:8798-8807`). If they do, this comment is false on the day it is written.
2. MINOR. §8: `tools/uitest` "Unchanged". Guide 14 §8.3 edits its vectors.
3. MINOR. §6.3: the byte counts reproduce only from a committed tree and a fresh build
   directory (+16 B otherwise). Say so.
4. MINOR. §4.7 calls module S optional; guide 09 does the same edit as its main work.

### Unsafe edits

None. One process point: §4.7 step 3 hand-deletes blocks from the generated
`nomad_status_icons.c` because Inkscape was missing. The brief says generated files are
regenerated. The guide flags it; the implementer must regenerate and diff.

### Weak proofs

See item 9: the wide `git grep` over `tools` only passes after guide 02; there is no proof
for the `NomadUsage.h`, `NomadHealth.h` or `NomadClock.h` edits.

### Contradictions with other guides

- Guide 14: the three UNCHANGED files, and uitest.
- Guides 03 and 12: `POST /api/clock`, and the wording of `NomadClock.h:1-3`.
- Guide 11: `NomadUsage.h` (this guide is right).
- Guides 01, 04, 06: each edits `tools/guardtest/guardtest.cpp` on the same lines
  (`:315-325`); this guide's whole-file diff will not apply on top of theirs, and the
  "319 passed" figure only holds for this guide's diff alone.
- Guide 09: module S.

### Citation check

28 sampled with seed `20261142` (`scripts/cites.py 13 28`). 26 resolved to a file and were
read: **0 wrong**. 2 could not be resolved by the script and were checked by hand
(`make_vectors.py:35-36` is `tools/uitest/make_vectors.py`, correct; `6.7-...md:19` is an
abbreviated path). The arena figure (4,718,592 B) was recomputed from
`NomadZimCore.h:318-322` and is right.

### What the author must fix

1. Mark `NomadUiManifest.h`, `NomadUpdate.h` and `NomadUpdateConfig.h` EDIT (owner: guide 14).
2. Settle `POST /api/clock` with guides 03 and 12, then write one comment for `NomadClock.h`.
3. Delete `nomadExtOf` in the guard diff; fix the two stale comments; make slot 16 a
   placeholder too.
4. State that the guardtest diff replaces the per-section guardtest edits in 01, 04 and 06.
5. Scope the proof commands (after guide 02), add the three missing ones, add the
   committed-tree note to §6.3, complete §9.

---

## Part 3. Summary

| Guide | Verdict | BLOCKER | MAJOR | MINOR |
|---|---|---|---|---|
| 11-firmware-ino-part1.md | FAIL | 1 | 2 | 10 |
| 12-firmware-ino-part2.md | PASS WITH GAPS | 0 | 5 | 8 |
| 13-firmware-modules-and-build.md | PASS WITH GAPS | 0 | 2 | 10 |

What held up under test: both census tables are gap-free and exact; 80 sampled rows, 0
disagreements; 108 `file:line` citations read, 4 wrong (all in guide 11); the route list is
complete (112 registrations plus `onNotFound`, 15 more in the removed headers); nothing kept
uses a symbol from the four deleted headers; trial A reproduces at 2,224,368 bytes; all
three guides applied together build (2,183,647-byte sketch) and pass every host suite that
compiles firmware code.

**The five findings to fix first**

1. **Removed pages become reachable after the firmware update** (guide 11 E-P4, guide 12
   `onNotFound`). Seven are hidden by default on every v1.0.x card and answer 403 today.
   Add a firmware-side refusal for the removed page files in the same commit. BLOCKER.
2. **`/api/menu`: one design, in three guides.** Keep `7804` with a constant all-false
   answer; delete `4264-4330`, `7803`, `9185` in the same commit; write it together with
   guide 14's `/api/*` 404. Guide 12 must stop marking the route REMOVE.
3. **`/config/usage.json`:** use guide 13 §4.3 (keyed by name). Withdraw guide 11's E-U1 and
   its `kFromV1` proof: on a rollback it files Gallery's count under Books.
4. **Old folders and the indexer:** add `/Books` (at least) and the other removed folders to
   `shouldSkipIndexingPath` with E2/E4. Guide 11's "never indexed" and guide 12's "cost
   unchanged" are both wrong for `/Books`.
5. **Guide 13's inventory against guide 14, and the commit order:** `NomadUiManifest.h` must
   change (512 removes) or the new firmware refuses the new interface; and guide 12 §12 must
   say the guard edit, `.ino:6708`, `7764-7782` and guardtest land in one commit.

**Adjudications, one line each**

- **6a `/api/menu`:** keep the route and answer all six keys `false` (guide 11's design,
  guide 14 agrees); delete `.ino:4264-4330`, replace `4332-4345`, delete `7803` and `9185`,
  keep `7804`, in one commit. Guide 11's stated reason (a 404) is wrong for this firmware
  and guide 12's "harmless" is wrong for phones with cached tiles.
- **6b `kMenuPages` and `usage.json`:** guide 13 §4.3 is correct and complete (keyed by name,
  frozen v1 order); on rollback 1.0.x reads no page counts and restarts them, never a wrong
  one. Guide 11's positional v2 files Gallery under Books on rollback; guide 12's "keep the
  names" keeps the sections alive in `pageBit` and `/api/usage`.
- **6c `kLoopSteps`:** placeholder, do not renumber; make slot 16 a placeholder as well as
  slot 15.
- **6d folder lists:** confirmed, `"/"` must stay or every boot is "First-time setup". Final:
  `5835-5839` Shows, Music, Movies, Gallery; `5851` `{ "/Shows", "/Music", "/Movies",
  "/Gallery", "/", NULL }`; `6180` `{ "Shows", "Music", "Movies", "Gallery", NULL }`;
  `build_index.py` `["/Shows", "/Music", "/Movies", "/Gallery", "/"]`.
- **6e old folders:** they are indexed as ordinary folders at depth 10, capped at 20,000
  entries and 20 minutes each, but only on a post-USB boot reindex or the admin's full
  index, never on an ordinary boot. Cost is unchanged except for `/Books`, which goes from
  depth 0 with comics skipped to a full walk. Add them to `shouldSkipIndexingPath`
  (guides 05 and 06 are right).
- **6f `/save`:** the pieces fit. The visitor branch becomes an explicit 401 (both guides
  give the same text), and the guard diff, `.ino:6708`, `6710-6728`, `7764-7782` and
  guardtest must be one commit. Guide 12 §12's "after the NomadGuard.h edits" is the one
  thing that does not fit.
