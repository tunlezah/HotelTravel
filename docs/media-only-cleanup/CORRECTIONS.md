# Corrections to the removal guides

How to use this document. The sixteen guides in `sections/` hold the detail (line numbers,
quotes, file lists). This document overrides them wherever the two differ: read the section
of this file for your guide before you start, and the settled answers in section 2 before
you touch a shared file. `reviews/firmware-engineer.md`, once it carries a verdict, overrides
both on firmware points. Every item cites the review (or settled decision) it comes from;
open the review for the evidence. Line numbers are at baseline `ecaa43c` unless stated.

Short names used below: "guide 11 §3.3 E-P4" is a section of `sections/11-*.md`; "D 6a" is
`reviews/sceptic-D-firmware.md` adjudication 6a; "E Job 1" and "E 2.2 C9" are parts of
`reviews/sceptic-E-release-and-whole-repo.md`; "A", "A2", "B", "B2", "C", "C2", "C3" are the other
`reviews/sceptic-*.md` files; "brief #n" is decision n in `reviews/00-firmware-engineer-brief.md`.
`.ino` is `firmware/JcorpNomadProject/JcorpNomadProject.ino`. "S7" is settled answer 7 below.

`reviews/firmware-engineer.md` ("FE" below) arrived while this file was being written and is
folded in. Its verdict: **SAFE WITH THE CHANGES BELOW**. It built the complete firmware end state
for both boards (2,185,627-byte sketch each, 169,648 bytes under the baseline) with every firmware
host suite passing; its patch is `reviews/firmware-trial/modified-files.patch` (a reference, not
to be applied blindly; its chat-delete and Watch-Together-kept parts are sketches). Where FE and a
sceptic differ on a firmware point, FE wins, and this file says so.


## 1. Verdicts

Counts are the reviewer's own where the review has a summary table. Sceptic B wrote no table for
guides 03, 04 and 06; those counts were tallied here from its text, each defect once, and are
marked (t).

| Guide | Reviewer | Verdict | BLOCKER / MAJOR / MINOR | Why, in one line |
|---|---|---|---|---|
| 01 Maps | A | PASS WITH GAPS | 0 / 5 / 26 | Deletes the `"maps"` key from `/api/menu`; leaves the retired-page rule optional; puts 2 of 803 paths in `ui-removed.txt`; claims a test covers `menu.html` (none does) |
| 02 Archive / ZIM | A | **FAIL** | 2 / 3 / 19 | An old card's `archive.html` keeps working (phone-side reader) after the firmware update and can no longer be hidden; its order of work breaks `tools/card-tools/run.sh` |
| 03 Chat, Watch Together | B | PASS WITH GAPS | 0 / 3 / 10 (t) | Boot-time delete of `/.chat` runs while the new firmware can still roll back; `POST /api/clock` and Usage answers differ from other guides |
| 04 Games | B | **FAIL** | 2 / 7 / 14 (t) | `NomadGuard.h` edit collides with 08's (guardtest and uitest stop compiling); `/games.html` un-hidden on old cards; `menu.html:826-836` range breaks the home page; sandbox lost on a 304 |
| 05 Books | C | PASS WITH GAPS | 0 / 5 / 7 | Misses the `pdf.worker.` CSP branch (`.ino:7281-7296`); three delete ranges stop short of the function end; Usage fix drops counts and is not rollback-safe; audiobook advice incomplete |
| 06 Files and uploads | B | PASS WITH GAPS | 1 / 7 / 9 (t) | (Set level) its `guardtest.cpp` cannot coexist with guide 13's; `files.html` refusal and Gallery type rule left optional; `media_types.py:220-227` range wrong; proof 3 flags the admin Files tab |
| 07 Translate | A | **FAIL** | 1 / 2 / 15 | `translate.html` needs no removed route, so it keeps working on old cards after the firmware update and can no longer be hidden |
| 08 Cookbook, Workshop | B2 | **FAIL** | 3 / 9 / 13 | No refusal of the two pages; claims its guard edit is independent of 04's (it is not); `/save` left as dead security code; `NomadList` wrongly called shared |
| 09 Device screen | C2 | PASS | 0 / 0 / 3 | Tables line up; only the `preview.cpp` line range (`:111-125` should be `:73-87`) is wrong |
| 10 Web shell | C2 | PASS WITH GAPS | 0 / 4 / 11 | Tells the firmware to delete `/api/menu` and to filter `hiddenPages` (both wrong); misses Books, Files, Chat tiles on old home pages; its word proof cannot pass |
| 11 `.ino` part 1 | D | **FAIL** | 1 / 2 / 10 | E-P4 un-hides removed pages on every default 1.0.x card; E-U1 Usage fix misfiles Gallery as Books on rollback; "non-bucket folders are never indexed" is wrong |
| 12 `.ino` part 2 | D | PASS WITH GAPS | 0 / 5 / 8 | Marks `/api/menu` REMOVE; no refusal of removed pages; §12 order "after" must be "same commit"; §7 indexing-cost conclusion wrong for `/Books` |
| 13 Modules and build | D | PASS WITH GAPS | 0 / 2 / 10 | Marks `NomadUiManifest.h`, `NomadUpdate.h`, `NomadUpdateConfig.h` UNCHANGED (14 edits them); keeps `POST /api/clock` that 03 and 12 delete |
| 14 Release, update, CI | E | PASS WITH GAPS | 1 / 9 / 8 | Old pages are not "broken" in between: five sections keep working; the `/api/menu` stub hides 6 tiles, not 9; lock timeouts in the remove loop are silently skipped; no forward-compatibility rule or test |
| 15 Card tools | A2 | **FAIL** | 1 / 2 / 10 | Section 4 and Appendix C commit a failing test (red CI); `pictures.py` 4.6 starts shrinking non-cover photos in Movies; wrong model of the firmware skip leads to a wrong `SKIP_FOLDERS` edit |
| 16 Docs and licensing | C3 | PASS WITH GAPS | 0 / 8 / 24 | Two INSTALL edits describe behaviour the code lacks (empty sections do not hide); old releases called licence-compliant when the GPL-2.0 cores lack a source pointer; `building-and-verifying.md:101-104` and the by-hand update path missed |

Whole-repository check (E 2.1): every one of the 1,631 tracked files is named by some guide;
1,277 are deleted; 354 remain. E 2.2 found 19 conflicting verdicts between guides (3 BLOCKER,
9 MAJOR, 7 MINOR). They are resolved in sections 2 and 3.

All sixteen guides together compile: sceptic D applied guides 11, 12 and 13 at once ("trial C")
and built a 2,183,647-byte sketch with every firmware host suite passing (D Item 5b). The FAIL
verdicts are about behaviour on cards in the field, test suites and ordering, not syntax.

The firmware engineer (FE) then built the firmware end state with every settled decision and
judged it **SAFE WITH THE CHANGES BELOW**: s3-usba and s3-usbc both 2,185,627 bytes, 137,664 bytes
of globals; its own corrections table (FE §3, C1-C19) agrees with sections 2 and 4 here and adds
two items (FE C9, C10, folded into S7 and S13).

## 2. Settled answers

S1 to S12 are the firmware engineer's brief decisions #1 to #12, with what the reviews add. S13
onwards are the other questions the reviews settle. Where two reviews disagree, the entry says
so and gives the decision and the reasoning from the code.

### Firmware

**S1. The firmware refuses the removed page files itself, whatever the card holds.** (brief #1)
- Use FE's built design (FE §2 item 1): `nomadRetiredPage()` in `NomadGuard.h` lists the removed
  root pages `/archive.html`, `/books.html`, `/chat.html`, `/comics.html`, `/cookbook.html`,
  `/docview.html`, `/epub.html`, `/files.html`, `/games.html`, `/maps.html`, `/maps-basic.html`,
  `/pdf.html`, `/translate.html`, `/watch.html`, `/workshop.html` (15; 14 if Watch Together is
  kept, decision D1), plus `/zim-sw.js`, plus every `/Games/**` file ending `.html`, `.htm`,
  `.xhtml` or `.html.gz` (including `/Games/Watch Together.html`). It folds the path with
  `canonicalPath`, so `/MAPS.HTML`, `//maps.html` and `/maps.html.` are caught (SdFat opens names
  case-blind).
- It is called **first** in `sendSdFile`, before the hidden-page check (`.ino:6462-6464`) and
  before the card is touched, so also before the ETag/304 path. The answer is `302 Location: /menu`
  with `Cache-Control: no-store`. Every page and file route reaches the card through `sendSdFile`;
  the other path, `handleRangeRequest` (`/media`, Range), serves `.html` as
  `application/octet-stream` with `nosniff`, which no browser renders, and the admin file browser
  keeps working through it (FE §2 item 2).
- Short names (`/books`, `/games`, ...) that `kPageRoutes` stops routing fall to `index.html` in
  FE's end state. E Job 1 asked for them to redirect too; that is optional and harmless either way.
- Same commit as the `pageIndexForFile` and `kPageRoutes` edits (guide 11 §3.3 E-P1/E-P4, guide
  12 E10). FE's 43 guardtest cases (every retired page, the odd spellings, and every kept page must
  not match) go in the same commit. The table stays as long as a 1.0.x card can exist (section 7).
- Why: today these pages answer 403 "turned off" on every default card, because the template's
  `.system-ui.json` hides games, maps, archive, translate, cookbook, workshop and chat, and
  `sendSdFile` asks `pageIndexForFile` (`.ino:6462-6464`). Once the table shrinks, the request
  falls to `onNotFound`'s dotted-URL branch (`.ino:7411`) and the old file is served as a trusted
  root page. Translate, Archive (phone-side reader), Books, Files, Cookbook (read) and Workshop
  then work fully from an old card; Games works for ROMs. Units get the firmware before the
  interface (`minfw`, `NomadUiManifest.h:315`), so every unit passes through this state, and a
  unit that never runs the interface update stays in it.
- Reviews differ on the answer: D says redirect to `/menu`; A (02 fix 1) says 404 or redirect;
  E says "answer with the home page". Decision: redirect to `/menu`; all three accept it.
- `zim-sw.js` is on FE's table. Its only registrar is `archive.html` (A, B5), so leaving it off
  would also be harmless; FE's version is the one built.
- This also closes sceptic B's 304 finding for `/Games/*.html` (B check 3, "E-304"): the refusal
  runs before the ETag test, so a browser holding a cached, unsandboxed copy is redirected. If the
  owner prefers to serve `/Games/*.html` sandboxed instead of refusing them, the ETag must change
  when a CSP is sent (`.ino:6483-6488` answers 304 without the CSP header).
- Overrides: guide 11 §3.3 E-P4, F8, U3; guide 12 E10, §7; guide 01 §6 and §12 item 3 ("optional
  hardening"); guide 02 §4.1 F4, §6, §7; guide 03 A7; guide 04 §4.1 step 13, §7; guide 06 §4.5
  item 4, §7 row 2, §12 risk 2; guide 07 §4.9 step 2, §6.1, §7; guide 08 A4.6, B4.4, A6, A7, B6,
  B7; guide 10 §7, §12 item 9; guide 14 §2.6, §7.1, §7.4.
- Evidence: D Item 7 (BLOCKER) and Part 3 fix 1; E Job 1 "In between" and Misses 1; A guide 02
  Misses 1, guide 07 Misses 1, guide 01 Unsafe edits 2; B check 3 "M-hidden"; B2 M1.

**S2. `GET /api/menu` stays and answers all six old keys `false`; unknown `/api/*` URLs get a
JSON 404.** (brief #2)
- Exactly as D 6a: delete `.ino:4264-4330` (comment, `MENU_ANY/ZIM/MAP`, `menuDirHas`,
  `menuTranslatePacks`, `g_menuJson`, `g_menuAt`, `g_menuLock`, `menuFeaturesRefresh`,
  `nomadMenuTick`); replace `handleMenuFeatures` (`.ino:4332-4345`) with a constant answer
  `{"archive":false,"games":false,"maps":false,"translate":false,"cookbook":false,"workshop":false}`
  with `Cache-Control: no-store`; delete `.ino:7803` (`g_menuLock = xSemaphoreCreateMutex();`);
  keep `.ino:7804` (the route); delete `.ino:9185` (`LOOP_AT(16); nomadMenuTick();`); slot 16 of
  `kLoopSteps` becomes a placeholder (S4). One commit. Because the declaration goes too, leaving
  `7803` or `9185` behind is a compile error, not a boot loop.
- All six keys must stay, each `false`. An old `menu.html` maps a missing key to `null`
  (`menu.html:1474`) and `fold()` then keeps the phone's cached tile (`menu.html:1507-1511`).
- Add to `onNotFound` (`.ino:7376`):
  `if (url.startsWith("/api/")) { request->send(404, "application/json", "{\"error\":\"not found\"}"); return; }`.
  Place it after the WhatsApp check (`.ino:7383-7386`) and before the `.gz` and Range routing
  (`.ino:7394-7408`), or a ranged request to a removed `/api/` URL still reaches
  `handleRangeRequest` (E Unsafe edits 2). Checked by E: none of the 38 `/api/` URLs the kept
  pages use is unregistered.
- The constant answer and the 404 shim are one change by one author: the 404 without the constant
  makes old menus run their six probes, which bring back Translate, Cookbook and Workshop tiles
  from the card (D Item 3 finding 3).
- Overrides: guide 12 row `7803-7804`, §4 "Menu tiles", §6.8, §10 proof; guide 01 §4.2 step 6;
  guide 02 §4.1 F3; guide 04 §4.1 step 4; guide 07 §4.9 step 4; guide 08 A4.6 (`:4314`), B4.4
  (`:4315`) and "`MENU_ANY` stays harmless"; guide 10 §4.10, §5, §6, §11 step 4; guide 11 E-H1's
  stated reason (the firmware never answers 404 today; it answers `index.html` with 200,
  `.ino:7452-7454`); guide 14 §4.5 (insertion point).
- Evidence: D 6a, D Item 3; E Job 1 Unsafe edits 1; A guide 01 Misses 1; B2 E3, C3; C2 6a.

**S3. Saved Usage counts: guide 13 §4.3, keyed by page name, old files read through a frozen copy
of the 13-name order.** (brief #3)
- Use guide 13 §4.3's diff of `NomadUsage.h` as printed. Add the sentence D asks for: counts of
  removed pages are dropped at the first save by the new firmware, so after a rollback 1.0.x shows
  all page counts as zero (it reads an object where it expects an array; nothing is misfiled).
- It can land alone, before `kMenuPages` shrinks, because it keys by name (E 2.4).
- Optional refinement (B check 8): do not write the new format while `g_fwProving` is true
  (`NomadUsage.h:171-177` saves 20 s into the post-update start, inside the 60 s trial). Then a
  rolled-back unit keeps its old counts. Owner decision D12 covers the alternative 13-slot form.
- Overrides: guide 11 E-U1 and its `kFromV1` proof in §10; guide 05 §6.4; guide 01 §4.1; guide 02
  §5 (`"pv":2`); guide 03 A4.7 step 5, A5, A7 ("accept misattribution"); guide 04 §4.5; guide 06
  §4.6; guide 07 §4.14; guide 08 §6.4 and A4.8; guide 12 F1 option 1 ("keep the 13 names").
- Evidence: D 6b (run against ArduinoJson 7.3.0: guide 11's form files Gallery's count under
  Books on rollback); A B7; B check 8; C 05-8.

**S4. `kLoopSteps` (`NomadSupport.h:78-79`): placeholders, no renumbering.** (brief #4)
- Slot 15 `"chat"` and slot 16 `"menu"` both become `"-"`. `LOOP_AT(17)` keeps its number.
- Overrides: guide 11 F3 (renumbering offered as equal); guide 12 F3 (`""`); guide 03 A4.9
  (`"chat (removed)"`); guide 13 §4.4 (slot 15 only).
- Evidence: D 6c; B check 8.

**S5. Folder lists and the indexer skip list.** (brief #5)
- `.ino:5835-5839`: `filePath.startsWith("/Shows/") || filePath.startsWith("/Music/") || filePath.startsWith("/Movies/") || filePath.startsWith("/Gallery/")`.
- `.ino:5851`: `{ "/Shows", "/Music", "/Movies", "/Gallery", "/", NULL }`. The `"/"` must stay:
  without `root.index.ndjson` every boot runs "First-time setup" (`.ino:6355-6356`).
- `.ino:6180`: `{ "Shows", "Music", "Movies", "Gallery", NULL }`.
- `shouldSkipIndexingPath` (`.ino:874-878`): keep the `/Archive` line; add `/Books`, `/Files`,
  `/Games`, `/Cookbook`, `/Workshop`, `/Maps`, `/Translate`. Match each as the folder or a path
  inside it, ignoring case (a card folder called `/books` is the same folder to SdFat). Sceptic D
  gives the exact-case form `path == "/Books" || path.startsWith("/Books/")`; sceptic B (guide 06,
  Unsafe edits) asks for a case-blind compare like the neighbouring `equalsIgnoreCase` lines
  (`.ino:869`, `:871`). Decision: case-blind, because the code it protects opens names case-blind.
- Why the skip lines are required, not optional: `immediateEnqueueTopLevelTask` (`.ino:6168-6215`)
  queues every top-level folder that is neither a bucket nor skipped, on the admin's full index
  and on a post-USB boot reindex. `/Books` would go from depth 0 with comic folders skipped to a
  depth-10 walk of every page, capped at 20,000 entries (above that the build aborts and repeats
  at every reindex).
- Overrides: guide 11 E-I6 and the E-I2 behaviour note ("never indexed except when an admin
  browses into it"); guide 12 §7 ("cost unchanged, not worse") and §12 question 3; guide 04 §6
  ("leave `/Games` indexed"); guide 08 A12 ("do not skip `/Cookbook`"); guide 05 §4.1 e5 (required,
  not "if module B", and for all seven); guide 06 §4.5 item 9 (case-blind).
- Evidence: D 6d, 6e; B guide 06 Unsafe edits; C guide 05 Contradictions; A2 W3.

**S6. The visitor write rules: guide 13's whole-file diff is the edit.** (brief #6)
- Apply guide 13 §4.1's `NomadGuard.h` diff and §8's `guardtest.cpp` diff as printed. Add three
  things D found: delete `nomadExtOf` (`NomadGuard.h:331-336`, dead after the diff); fix the comment
  at `NomadGuard.h:168` ("Dotfiles are the community caches below", which points at the deleted
  `isCommunityPath`); change the `/Files/../config` example at `NomadGuard.h:216` to Gallery.
- The visitor branch of `/save` (`.ino:7764-7782`) becomes an explicit 401 for anyone not signed in
  (guide 12 E13 and guide 13 §4.1.1 give the same text). Keep the handler's own check: the
  middleware lets an empty `filename` through (`NomadGuardWeb.h:214`).
- One commit: the guard diff, `.ino:6708`, `.ino:6710-6728`, `.ino:7764-7782` and `guardtest.cpp`.
  Guide 13's diff also removes the ZIM part rules that `NomadZimServe.h:246-251` calls, so it lands
  with or after the header deletions (section 5, group G3).
- From guides 04 (§8), 06 (§8.2) and 08 (A8) keep only the old-card regression cases that call no
  removed function: `guest`/`guestOff` on `/Cookbook/...`, `/Files/...`, `/.whiteboard/...`,
  `/.chat/...` answering `NW_ADMIN` for every verb, `pageIs(..., nullptr)`, and
  `admin(..., NV_DELETE) == NW_OK`. Drop every line that calls `nomadVisitorSaveMax` (04 §8
  `T(nomadVisitorSaveMax(...)==0)`, 08 A8 `:279`, `:281`, 06 §8.2 `:280`). These cases are guide
  14 §9 check 8.
- `/Files` stays as a fixture folder in `guardtest.cpp` (guide 13 keeps 52 such lines with the
  verdicts flipped). Do not rename them to `/Gallery` (guide 06 §8.2, guide 14 §8.3): guide 13's file
  is the one that was built, and a `/Files` case that answers `NW_ADMIN` is exactly the check that a
  leftover folder stays closed to visitors. Guide 06 §10 proof 3 and 5 then need these lines as
  named exceptions (section 7).
- Expected count: 319 passed for guide 13's diff alone (D, B); FE's end state has **369** (319 +
  43 retired-page cases (S1) + 7 retired-state cases (S13)). Adding the 04/06/08 regression cases
  above raises it; record the final number. Do not expect 366, 367, 368 or 385 (those are the
  guides' piecewise variants).
- `/emulatorjs` stays in `isInterfacePath()` (`NomadGuard.h:165`) and in `ui-manifest.py:78` for
  ever: without it the 2.0.0 list cannot remove `/EmulatorJS/**` and the device refuses the list
  (`path`). Guide 16's expectation that "the Games guide removes `EmulatorJS/`" from the updatable
  set is wrong (B check 2).
- Also take FE's new read rule (FE §2 item 14): `nomadRetiredState()` in `NomadGuard.h` covers
  `/.chat/**` and `/.whiteboard/**`, and a step 1b in `nomadGuardMiddleware` (`NomadGuardWeb.h`)
  answers 404 to a non-admin for those paths, named in the URL or in any path parameter. That
  covers `onNotFound`, `/media?file=` and `/listfiles?dir=`. The admin can still look and delete.
  Seven guardtest cases. It can go in this commit or with S1.
- Policy result, proved by brute force (B 1d): a visitor gets `NW_OK` only for a `CREATE` under
  `/gallery/` with the uploads switch on; 0 violations in 17,980 combinations.
- Overrides: guide 04 §4.2 items 1-11, §8; guide 06 §4.4, §8.2; guide 08 A4.5, A8, A4.6 (the
  comment-only `/save` edit) and A11 steps 2-3 (two commits); guide 03 A4.10, A4.12; guide 01
  §4.3, §4.8; guide 02 §4.2, §4.10; guide 07 §4.13, §4.16; guide 12 §12 steps 3 and 4 ("after"
  becomes "in the same commit as"); guide 14 §8.3 guardtest bullets; guide 16 §4.4 and its
  dependency notes about EmulatorJS.
- Evidence: B Check 1 (1b collisions C1-C6, 1f), Check 2; D 6f, Item 4; B2 E2, C1, U1.

**S7. The update path: one release; firmware and tool raise the remove limit to 2048.** (brief #7)
- `NomadUiManifest.h:37` `NOMAD_UI_MAX_REMOVES = 2048`; `tools/ui-manifest.py:40`
  `MAX_REMOVES = 2048` plus guide 14 §4.2's legacy guard (more than 512 removes needs
  `--min-firmware` 2.0.0 or later); `tools/ui-removed.txt` generated (section 6); new uitest
  vectors. One commit (guide 14 §8.3: `tools/release/run.sh` fails otherwise). It is the last
  content commit, after every interface deletion.
- `NomadUpdate.h` (guide 14 §4.4): a lock timeout must not be skipped silently (E Misses 4; FE
  C9 and §2 item 10, built): a lock miss in the presence check (`NomadUpdate.h:344`) counts the file
  as present, and a lock miss in the commit's remove loop (`:421`) goes into `failed`, so the build
  is not recorded and the next check retries. `r.reserve` (`:350`) counts removes. FE also yields
  (`vTaskDelay(1)` every 16) in both the check's `exists()` pass and the remove loop. E showed no
  task watchdog watches that task or core, so the yields are courtesy to other tasks, not a
  watchdog fix; FE's version is the built one.
- Order in the field: firmware first, then the interface, both from the old card's admin page.
  A 1.0.x unit is not stuck (E Job 1, run in Chromium against the 1.0.1 admin page: 15 passed).
- Overrides: guide 01 §7 option A and its firmware sweep and `--retired-dir` tool option (do not
  build them); guide 10 §7, §11 step 5, §12 item 3 ("two releases or a folder-remove primitive");
  guide 13 §2 inventory (`NomadUiManifest.h`, `NomadUpdate.h`, `NomadUpdateConfig.h` are EDIT,
  owned by guide 14); every section guide's hand-written `ui-removed.txt` lines and "N removes of
  512" sentences (01 §7, 02 §4.9, 03 A4.11, B4.8, 04 §7, 05 §7, 06 §7, 07 §4.17, 08 §7, 10 §7).
- Evidence: E Job 1, E 2.3; D Item 8 table; A guide 01 Unsafe edits 3, B4.

**S8. The device screen: guide 09 does the whole change once.** (brief #8)
- Five kinds (Movies, Shows, Music, Gallery, Other), the `static_assert(STATUS_SEGS == SK_COUNT)`,
  the eight SVGs deleted, `nomad_status_icons.c` regenerated with `tools/screen/icongen.py`
  (Inkscape 1.2.2 reproduces the committed file byte for byte: A), and the preview block
  `tools/screen/preview/preview.cpp:73-87` rewritten (guide 09 says `111-125`; the file has 123
  lines; match the quote).
- Overrides every section guide's status-screen part: guide 01 §3.3, §4.4 (module S); guide 02
  "Module S"; guide 04 §4.3; guide 05 (its `STATUS_SEGS 12` edit, §4.1b); guide 06 §4.8; guide 07
  §4.10, §4.11, §4.12, §4.15; guide 08 A4.7, B4.6; guide 13 §4.7 (module S, and its hand-deleted
  icon blocks).
- Evidence: C2 §7 and 09-C2-3; D Item 8; E 2.2 C3.

**S9. Old home pages must not grow tiles: the firmware adds the removed keys to `hiddenPages` when
it serves the UI config.** (brief #9)
- In `GET /api/ui-config` (`.ino:7805-7814`, which sends a copy of `g_uiConfigJson`), add any of
  `books`, `files`, `games`, `maps`, `archive`, `translate`, `cookbook`, `workshop`, `chat` that the
  copy's `hiddenPages` lacks, then send it. Do it on the served copy, not in `uiConfigBuild`, so
  the stored file and the admin's view are untouched and nothing depends on the admin's save path.
  FE built it as `uiConfigForPages()` (FE §2 item 5) and found one more case: on a 200 ms mutex
  timeout the handler serves `"{}"`, which would un-hide Books, Files and Chat; the function covers
  that fallback too. `"watch"` is not added (the 1.0.1 menu has no Watch tile).
- Never filter `hiddenPages` by `pageBit()`: that would un-hide Chat, Books and Files on old home
  pages.
- Why: an old `menu.html` shows Books and Files (not in `TILE_KEYS`, `menu.html:1413`) and Chat (in
  the More card) unless `hiddenPages` names them (`menu.html:1392-1398`). `/api/menu` cannot hide
  them. `applyTileStates` (`menu.html:1423`) and `applyArchiveUI` (`menu.html:368`) both honour
  `isPageHidden`, so this hides all nine. The new `menu.html` and `admin.js` look up only their four
  keys, so the extra names cost nothing. The admin's backup restore (`admin.js:2351`) and the new
  `savePerms` (`admin.js:1715-1718`) can write whatever they like to the file: the served copy gets
  the nine names back at every read. FE's `oldcardtest` (11/0, v1.0.1 `menu.html` in Chromium, 5
  configs x 2 phone states) shows exactly four tiles. Tested by E in Chromium: with the nine keys in `hiddenPages`, the old home page shows exactly
  Movies, Shows, Music, Gallery whatever `/api/menu` answers, with the tile cache cold or warm.
- Overrides: guide 10 §4.10 (table, last row), §5 (`uiConfigBuild` row), §7 last row, §11 step 4;
  guide 14 §2.6, §4.5 ("old home pages then hide all six tiles"), §7.1, §9 check 7 (rewrite: expect
  exactly Movies, Shows, Music, Gallery in each of E's four cases).
- Evidence: E Job 1 "The old home page: the stub hides six tiles, not nine"; C2 §3b, 10-C2-2,
  10-C2-3.

**S10. `build_index.py`: buckets and Books rules change; `SKIP_FOLDERS` does not.** (brief #10)
- `tools/card-tools/build_index.py:29-30` `BUCKETS = ["/Shows", "/Music", "/Movies", "/Gallery", "/"]`;
  delete the `/Books` depth rules and the comic rules (guide 15 §4.5). Leave `SKIP_FOLDERS`
  (`:33-34`) exactly as it is; do not add the seven new firmware skip names.
- Why: the firmware's skip only stops a descent; the root index (depth 0) still lists every
  top-level folder, skipped or not, because the depth test comes first and entries are written
  before recursing (`.ino:1645`, `:1844`, `:1693-1698`, `:1921-1930`). The PC tool drops a skipped
  name from the listing. Adding the seven names would make the root index differ on every old
  card. The `"Archive"` mismatch exists today and costs one small depth-0 rewrite.
- Same commit as `.ino:5851` (guide 15's new test `test_index_buckets_match_the_firmware` parses
  that line).
- Overrides: guide 15 §4.5 point 2, the "Keep `"Archive"`" paragraph and §12 item 2; guide 02's
  inventory reason for keeping `"Archive"` ("matches firmware :876").
- Evidence: A2 W3 and Errors 1; D 6e; C guide 05 (05-books.md:378-383 has it right).

**S11. Removed names that stay on purpose are marked and allow-listed.** (brief #11) Each such
place carries a comment saying why it must stay. The list is section 7.

**S12. Smaller firmware answers.** (brief #12)
- `.pdf` and `.epub` keep their MIME lines (`.ino:3304` and neighbours): the admin file browser
  opens both (`assets/nomad-files.js:58`). Overrides guide 11 §3.2 E-M1. Evidence: D Part 2 guide 11
  Errors 4; C guide 05 Contradictions.
- `sendSdFile`'s `gzSibling` parameter goes, with the `false,` arguments at `.ino:7295` and `:7438`
  (guide 04 §4.1 step 8). Overrides guide 12's "comment only, 6490" row. Evidence: D Item 2.
- `POST /api/clock` (`.ino:8798-8807`) is deleted (guide 03 A4.7 step 4, guide 12 E16).
  `NomadClock.h` stays and so does the clock's GET route. Its header comment takes FE's rewritten
  text ("sign-in sets the clock; the GET is kept"; guide 03 A4.8 agrees in substance); do not use
  guide 13 §4.6's "any page may POST /api/clock". Also reword `.ino:45` (`// the time of day, taken from the phones
  that visit`): only admin sign-in feeds the clock now. Overrides guide 13 §4.6. Evidence: D Item 3
  finding 2, Item 8; B check 9; B guide 03 Misses.
- The `/Archive` branches of the `/media` handler and of `handleRangeRequest` (guide 02 F5,
  `.ino:3619-3622`, `:3680-3692`) go, but only in the same commit as S1 or later: they protect film
  streams from the phone-side ZIM reader, which S1 makes unreachable (A guide 02 Unsafe edits 2).

### Old cards and the release

**S13. Old chat and whiteboard data: visitors can no longer read it; if it is deleted, only after
the new firmware is kept.**
- The read side is settled by FE (§2 item 14, built): `/.chat/**` and `/.whiteboard/**` answer 404 to
  anyone not signed in as the admin, through every route (URL, `/media?file=`, `/listfiles?dir=`).
  This holds whichever way the owner decides on deletion and is rollback-safe. Sceptics B and E
  had found that `/.chat/log.jsonl` (every visitor's chat lines) was readable by anyone; this
  closes it without deleting anything.
- Deleting is owner decision D2. If yes: guide 03 A4.7 step 9's walk must not run while
  `g_fwProving` is true (`NomadFirmware.h:412-415`), or a unit that rolls back to 1.0.x (which has
  Chat) has already lost its history. FE's design (a sketch, not built): run it in `setup()` only
  `if (!g_fwProving)`, and queue the same job from `fwKeep()` on the DeleteWorker (not on
  `async_tcp`), with an NVS flag so it runs once. Sceptic B's alternative (once from `loop()` after
  `fwKeep()`, under `sdMutex`) is equivalent in intent; FE's wins. Log the number of files actually
  removed, not tried.
- Overrides guide 03 A4.7 step 9; guide 04 §7 row 4 (whiteboard left readable); guides 12 and 13
  ("dead data that stays"). Evidence: FE §2 item 14, §4 "Owner decisions"; B check 4, B guide 03
  Errors; E Job 1 "leftovers".

**S14. Leftover folders stay readable; the release notes must say so.**
- Nothing in this cleanup makes `/Books`, `/Files`, `/Games`, `/Maps`, `/Archive`, `/Cookbook`,
  `/Workshop` or `/Translate` private (`/.chat` and `/.whiteboard` are closed to visitors by S13). Their files stay downloadable by
  URL (`.ino:7411`, `/media`) and listable through `/listfiles` (no sign-in, `.ino:3947-4019`) and
  `/api/index` (which serves an existing stale `<Name>.index.ndjson` before the skip test,
  `.ino:8318-8353`). Replace any wording that says they "no longer appear anywhere" with "still on
  the card and still readable by anyone on the network; delete them in the admin file browser".
- Closing `/listfiles` to visitors is owner decision D4.
- Overrides: guide 14 §2.7 step 7, §7.1; guide 05 §7; guide 06 §7 row 3; guide 08 A7, B7, A12, B12.
- Evidence: E Job 1 Misses 3; B check 6; B2 M2; C 05-6.

**S15. The 1.0.1 admin page must keep driving the new firmware.** The 1.0.1 `admin.html`,
`admin.js` and `nomad-utils.js` must sign in and install an interface update against 2.0.0.
So: `uiFormat` stays 2 (`NomadUpdate.h:623`), the list grammar does not change, and `/auth/*`,
`GET /settings`, `/api/update/*` and the serving of `/admin.html` and card files do not change.
Add a pagetest with those three 1.0.1 files vendored as fixtures and a list of more than 512
removes (E's `zz_inbetween_test.mjs` is the model). Adds to guide 14 §2.6 and §9. Evidence: E Job 1
"The question that matters" and Misses 5.

**S16. Hotspot-only units cannot take the interface update over the air.** The Check button is
disabled unless the unit is in WiFi Mode (`admin.js:1936-1937`). Such a unit takes firmware by
upload and the interface only by hand. So `docs/INSTALL.md` §10.2 "By hand" (`:800-814`) gets a
"delete these from the card" step (the removed root pages, `EmulatorJS/`, `assets/maps/`,
`assets/leaflet/`, or "every path in `tools/ui-removed.txt`"), drops `*.jpg` from `:807`, and the
release notes say it. Overrides guide 14 §2.4 option F, §7.4; guide 16 §4.2 edit 14. Evidence: E
Job 1 Misses 6; C3 §2 (INSTALL §10.2).

**S17. "1.0.x cannot be told better" is withdrawn.** A 1.0.x unit that tries the interface first
gets "The update list is malformed". It could instead be told "update the firmware first" if 2.0.0
reads a differently named list and the old name carries a small signed list with `minfw 2.0.0` and
at most 512 removes. That is owner decision D10, not a must. Overrides guide 14 §12 risk 2.
Evidence: E Job 1 "A 1.0.x unit that tries the interface first".

**S18. One remove list, generated, never typed.** See section 6. Overrides every section guide's
hand list (E 2.3).

### Web pages, tests, card tools, docs

**S19. Guide 10 owns every kept web file.** `menu.html`, `admin.js`, `admin.html`,
`nomad-utils.js`, `nomad-icons.js`, `master.css`, `.system-ui.json`, the cache-buster bumps and the
small `movies.html`/`shows.html` edits are done once, from guide 10 §4.1 to §4.10, with the
corrections in section 4 below. Every section guide's edit to these files is replaced by guide 10's
(they use the same baseline line numbers, so only one set can be applied). Two additions to guide
10: guide 07's one-time phone cleanup goes into guide 10's new pre-paint script (S27), and guide 03
Module B's Movies/Shows edit is identical to guide 10 §4.7-4.8 (apply once). Evidence: E 2.2
"Sequencing only" (`TILE_KEYS`/`runSix`, `UI_PAGES`: take 10); C guide 05 Contradictions; C2 §3a,
§4; B2 Unsafe edits 9.

**S20. `NomadList` is not shared.** It is used only by `cookbook.html` and `workshop.html`. Guide 10
§4.2 step 1 deletes `nomad-utils.js:67-131` once both pages are gone; guide 12 rewords the comment
at `.ino:8359` ("NomadList falls back to /listfiles"). Overrides guide 08 A3 and B3. Evidence: B2
E1, M4, C5.

**S21. `placeholder.jpg` and `jquery.min.js` are deleted (guide 10 §3.1).** No kept page uses
either (C §0; B check 7). `/placeholder.jpg` and `/assets/jquery.min.js` go into the generated
remove list (they are why it holds 888 lines, not 886). `LICENSING.md`, `THIRD-PARTY-NOTICES.md`
and `brand/README.md` take guide 16's "if deleted" branch and guide 10's wording
(`10-web-shell.md:616`). Guide 04 §9's "`placeholder.jpg` is still the shared fallback" and its
`brand/README.md:13` rewrite are wrong. The owner may still keep `jquery.min.js` (D9), but the
default is delete. Overrides: guide 04 §3.1, §9; guide 05 inventory (KEEP-SHARED); guide 14 §5,
§12 question 4; guide 16 §5.1 note 1, risk 4, §8.3, TPN edit 11. Evidence: B check 7; C3 C1, E10;
E 2.2 C6, C7.

**S22. `assets/unzipit.min.js` is deleted by guide 08's Module A commit** (or whichever of 06 and 08
lands second), with its `THIRD-PARTY-NOTICES.md:53` row. Both pages that use it go. Its remove-list
line comes from the generator. Overrides guide 06 §3.5 and guide 08 B2/B7 ("conditional"). Evidence:
E 2.1 MINOR; B check 7; B2 C8.

**S23. Page test suites.**
- `tools/pagetest/links_test.mjs` and `check_pages.py` are deleted (guides 10 and 14), with their
  `run.sh` lines (`:14`, `:15`). `run.sh:14` has no `[ -e ]` guard, so `links_test.mjs` and its line
  go in the same commit as the first deletion of `workshop.html` or `assets/nomad-epub-guard.js`;
  `check_pages.py` goes in the same commit as the first deletion of `epub.html`, `pdf.html` or
  `games.html`. Do not apply guide 02 (`:84`), 04 (`:15-17`, `:119-134`), 05 (`:62-99`, `:32-40`) or
  08 (`:22-30`) edits to these files, and do not add the new checks guides 03 (A8, B8), 04 (§8) and
  05 propose for `check_pages.py`. Guide 08's proofs that run these two suites (A10, B10) are
  dropped.
- `visitor_writes_test.mjs`: keep the admin block; retarget the Files block (`:79-103`) at
  `/gallery.html` as guide 06 §8.3 writes it (same `#uploadBtn`, same `canUpload(c,'gallery')`);
  delete the Cookbook and Whiteboard blocks; add guide 10's `ulOff gallery` check. Expected: 12
  passed (C2 measured 12 on the full end state; B's 11 is the same edit without guide 10's extra
  check). Do not delete the Files block (guide 10 §4.11 step 3).
- The other five removed-page suites (`epub_guard`, `zim_isolation`, `zim_app_bridge`,
  `reader_csp`, `games_cores`) are deleted with their `run.sh` lines in the same commit as the page
  they open (guide 14 §11 step 2), not left behind under their `[ -e ]` guards.
- Fixture names (E 2.2 C13): rename as guide 14 §8.3 says: `make_vectors.py:35-36` to
  `/assets/fonts test/Noto Sans Medium/0-255.pbf` and `/assets/frame.js`, `uitest.cpp:117` to
  match, `ui_update_test.mjs:24` to `/assets/fonts test/Noto Sans Medium/0-255.pbf`. Keep the sort
  order valid (between `/admin.js` and `/index.html`). Guide 10 §4.11 step 4's name is ignored.
- `tools/card-tools/tests/test_card_path.py`: delete (guides 01 and 15). Overrides guide 14 §8.3
  "DELETE or EDIT".
- Evidence: E 2.2 C9-C11, C13, C14; B check 9; C2 §5; B2 W4.

**S24. Guide 15 owns everything under `tools/card-tools/`, the zip and `requirements.*`.** Use guide
15's section 4, section 3 and Appendix C, with the corrections in section 4 below (4.5 moves to the
firmware commit; `_walk_images` keeps the comic-folder skip). Section guides' card-tools edits
(01 §4.7, 02 §4.8, 04 §4.6, 05 §4.4, 06 §4.10, 07 §4.1-4.5, 08 A4.9, B4.7) are ignored, except guide
05's `_page_folder` (S25). `tools/card-tools/README.md` is edited from guide 15 §4.14 (applied and
zip-checked by A2, and consistent with guide 15's screenshot deletions), not from guide 16 §4.9.
The zip is rebuilt after the edits are staged (`cardzip.py` reads `git ls-files -s`; B2 Unsafe
edits 10). Evidence: E 2.2 "Sequencing only"; A2; A B3.

**S25. `pictures.py` "Shrink covers" keeps today's behaviour in Movies and Shows.** Do not delete
the comic-folder skip in `_walk_images` (`pictures.py:544-545`, `:555-556`, guide 15 §4.6 row).
Take guide 05 §4.4's change instead: move the test into `pictures.py` as `_page_folder(dir_path)`
and keep the call, so a film folder with three or more pictures is still not shrunk. Without it, a
3000-px behind-the-scenes photo under `/Movies/<film>/Extras` is overwritten at 200 px with no
backup. Evidence: A2 Misses 1, Unsafe edits 2 (tried on a fake card).

**S26. Card-tools screenshots: guide 15 deletes all fifteen it lists**, with their README image
lines (guide 15 §4.14). Retaking them is a `todo.md` item (owner decision D18). Overrides guide 16
§4.9 and §13 step 6 (ten only); guide 01 (keep stale); guides 02, 04, 05 (regenerate); guides 07
§4.4, 08 (retake). Evidence: E 2.2 C8; C3 C2; B2 C6.

**S27. Phone storage left by Translate is cleared once by the new home page.** Add guide 07 §7's
one-time cleanup (`indexedDB.deleteDatabase('nomad-xlate')` and removal of the `localStorage` keys
`nomad_xlate_pair`, `nomad_xlate_autospeak`, `nomad_xlate_conversation`, `nomad_xlate_mode`, guarded
by a flag and inside `try`) to guide 10's pre-paint script in `menu.html` (guide 10 §4.1 step 3).
Ship it for at least one release. The conversation key holds what two people typed. The owner may
widen it to EmulatorJS and Maps storage (D11). Overrides guide 07 §7 and §12 Q2 ("optional").
Evidence: A guide 07 Unsafe edits 4.

**S28. Guide 16 owns the words** of `README.md`, `docs/INSTALL.md`, `docs/play-on-tv.md`,
`docs/building-and-verifying.md`, `todo.md`, `LICENSING.md`, `THIRD-PARTY-NOTICES.md`,
`brand/README.md` and the dated notes. Section guides' wording for the same lines (01-08 and 10, §9
each) is ignored. Guide 16's INSTALL references to card-tools job numbers must match guide 15's new
numbering (1 Add media ... 7 Format a card). Evidence: E 2.2 C17; C3 C4.

**S29. The four sections never hide when their folder is empty.** Only the six optional tiles were
content-gated, and that mechanism goes. Guide 16 §4.2 edit 11 becomes "Movies, Shows, Music and
Gallery all show; hide any you don't use", and edit 17 becomes "It's hidden. Admin panel → Pages."
Evidence: C3 E1 (`menu.html:1413`, `.ino:4300-4316`).

**S30. Licensing history.** The "Earlier versions" paragraph stays, renamed "Components in earlier
releases" (LICENSING.md already has "Older versions" for something else). Reword it to "their
notices are in THIRD-PARTY-NOTICES.md at the `v1.0.1` tag, with licence files or banners beside
some of them"; name `EmulatorJS/data/compression/extract7z.js` (7-Zip, LGPL-2.1); add one line naming
where the source of the GPL-2.0 cores `fceumm`, `gambatte`, `prboom` is; keep one sentence warning
that a card set up from 1.0.x may still hold `EmulatorJS/` with the non-commercial `snes9x` and
`genesis_plus_gx` cores, to delete before selling a unit. Withdraw "nothing that stays is missing
from the notices" (§5.1 note 5) and "carry their notices in their headers" (nomad-qr, nomad-icons).
The licence-text gap is owner decision D6. Evidence: C3 §3 GPL points, E2, E3, E5, E11, commercial-use
MAJOR.

**S31. Documented build command.** `docs/building-and-verifying.md:101-104` changes to
`--version 2.0.0 --min-firmware 2.0.0` (or the chosen number), with one sentence: a list with more
than 512 removes needs firmware 2.0.0 or later. Otherwise the documented command trips guide 14's
legacy guard. Evidence: C3 §2; E Job 1 "`--min-firmware` and ordering".

## 3. One owner per shared file

"Owner" is the guide (or review, or settled answer) whose text is the edit. "Others" says what the
other guides' text for the same file becomes. Where an owner's own text needs a correction, it is in
section 4 under that guide.

### Firmware

| File or lines | Owner | Others |
|---|---|---|
| `NomadGuard.h` (whole file) | guide 13 §4.1 diff, plus S6's three additions (`nomadExtOf`, comments `:168`, `:216`) | ignore 01 §4.3, 02 §4.2, 03 A4.10, 04 §4.2, 06 §4.4, 07 §4.13, 08 A4.5 and B4.5 |
| `tools/guardtest/guardtest.cpp` | guide 13 §8 diff, plus the regression cases listed in S6 | from 04 §8, 06 §8.2, 08 A8 apply only those regression lines (none that calls `nomadVisitorSaveMax`); ignore 01 §4.8, 02 §4.10, 03 A4.12, 07 §4.16, 14 §8.3 guardtest bullets |
| `NomadGuardWeb.h:149` (`/zimview/` OPTIONS) | guide 13 §4.2 | 02 §4.3 is the same edit; apply once |
| `.ino:7764-7782` (`/save` visitor branch) | guide 12 E13 (= 13 §4.1.1, same text): explicit 401 | ignore 04 §4.1 step 14 and 08 A4.6 comment rewrites |
| `.ino:6708`, `:6710-6728` | guide 12 (with the guard diff, one commit) | 04's piecewise steps ignored |
| `NomadUsage.h` | guide 13 §4.3 (S3) | ignore 01 §4.1, 02 §5, 03 A4.7 step 5, 04 §4.5, 05 §6.4, 06 §4.6, 07 §4.14, 08 §6.4/A4.8, 11 E-U1 |
| `NomadSupport.h:78-79` `kLoopSteps` | guide 13 §4.4, plus slot 16 `"-"` (S4) | ignore 03 A4.9, 11 F3, 12 F3 |
| `NomadClock.h:1-3` comment | guide 03 A4.8 text (S12) | ignore guide 13 §4.6's text and its "the route should stay"; guide 12's text agrees in substance with 03 |
| `NomadHealth.h:342` (`"Files"`) | guide 13 §4.5 (= 06 §4.7) | lands with `fix_videos.py:43` in the card-tools commit (group G6) |
| `NomadStatus.h`, `NomadStatus.cpp`, `nomad_status_icons.c` (regenerated), `tools/screen/icons/k-*.svg` (8 deleted), `tools/screen/preview/preview.cpp:73-87` | guide 09 (S8) | ignore 01 §3.3/§4.4, 02 Module S, 04 §4.3, 05 §4.1b status lines, 06 §4.8, 07 §4.10-4.12/§4.15, 08 A4.7/B4.6, 13 §4.7 |
| `NomadUiManifest.h:37`, `NomadUpdate.h:344`, `:350`, `:419-429`, `NomadUpdateConfig.h:25` | guide 14 §4.1, §4.4, §4.6, plus the lock-timeout fix (S7) | guide 13 §2 "UNCHANGED" for these three is wrong |
| `NomadChat.h`, `NomadParty.h`, `NomadZimCore.h`, `NomadZimServe.h`, `src/xz/`, `src/zstd/`, `tools/zimtest/`, `.ino:6561-6563`, `8791`, `8793-8796`, `9184` | guide 13 §3 (trial A) | 02 and 03 delete the same; apply once. If Watch Together is kept, keep `NomadParty.h`, `.ino:6561`, `8791` |
| `.ino:2470-2479` `kMenuPages`, `kMenuPageNames`; `.ino:2523-2538` `pageIndexForFile`; `watchOff` (`.ino:2462`, `:2578-2579`) | guide 11 §3.3 (E-P1 to E-P4), plus S1 in the same commit | each section guide's one-entry edit (01 §4.2, 02 F4, 03 A4.7, 04 §4.1 step 13, 05 §4.1, 06 §4.5 item 4, 07 §4.9 step 2, 08 A4.6/B4.4): ignore |
| `.ino:7334-7373` `kPageRoutes` | guide 12 E10, plus S1 | section guides' route lines: ignore |
| Removed-page refusal: `nomadRetiredPage()` in `NomadGuard.h`, called first in `sendSdFile` (new) | S1, as FE built it (FE §2 item 1), with its 43 guardtest cases | nobody else wrote it |
| Retired-state read refusal: `nomadRetiredState()` in `NomadGuard.h`, step 1b in `nomadGuardMiddleware` (`NomadGuardWeb.h`) (new) | S13, as FE built it (FE §2 item 14), with 7 guardtest cases | — |
| Indexer skip helper `isRetiredTopFolder()` (new, case-blind) | S5, as FE built it (FE §2 item 8) | — |
| `uiConfigForPages()` in `GET /api/ui-config` (new) | S9, as FE built it (FE §2 item 5) | — |
| `GET /api/ui-config` `hiddenPages` additions (`.ino:7805-7814`, new) | S9 | ignore guide 10's "filter `hiddenPages`" request |
| `/api/menu`: `.ino:4264-4345`, `:7803-7804`, `:9185` | S2 (D 6a); handler text from guide 11 §3.4 E-H1 | ignore guide 12's REMOVE (row 7803-7804, §4, §6.8, §10), the key deletions in 01, 02, 04, 07, 08, guide 10's "remove the route", and guide 14 §4.5's handler wording |
| `onNotFound` (`.ino:7376-7455`) | guide 12 E11, plus guide 14 §4.5's JSON 404 placed as S2 says, plus S1's short-name redirects | 01 §4.2 step 11 (`/Maps` prefix), 02 F5, 04's `.gz` branch (`.ino:7394-7399`), 05 (`/Books` prefixes) are inside E11: apply once |
| `sendSdFile` `gzSibling` (`.ino:6457-6509`, `:7295`, `:7438`) | guide 04 §4.1 step 8 (S12) | ignore guide 12's "comment only" row |
| `.ino:5835-5839`, `:5851`, `:6180` (bucket lists) | guide 12 E2, E4 with the exact text of S5 | ignore 04, 05, 06, 08 edits of the same lines; lands with `build_index.py` (group G6) |
| `.ino:874-878` `shouldSkipIndexingPath` | S5 (case-blind lines for seven folders, `/Archive` kept) | ignore 05 §4.1 e5, 06 §4.5 item 9, 11 E-I6 comment-only, 12 §12 Q3 |
| `.ino` Books indexer rules (`:1351-1377`, `:1613-1626`, `:1652-1656`, `:1847-1848`, `:1920-1926`) | guide 11 E-I1 to E-I4 (built in trial C) | 05 §4.1 d/e1-e4 give the same result; use 11's ranges (05's `1351-1376` is one line short) |
| `.ino:3303-3324` `nomadMediaMime` | guide 11 E-M1, but keep `.epub` (S12) | 05 §4.1 k agrees on keeping |
| `.ino:7281-7296` `/assets/pdf.worker.` branch | guide 12 E9 | guide 05 missed it (C 05-1) |
| `.ino:8798-8807` `POST /api/clock` | guide 12 E16 (= 03 A4.7 step 4): delete | ignore 13 §4.6 |
| `.ino:8359` comment ("NomadList falls back to /listfiles") | guide 12 (reword when `NomadList` goes) | (B2 M4) |
| `.github/workflows/firmware.yml:82` suite loop | guide 14 §8.1: drop `zimtest`, add `removedtest` | 02, 13 say the same |

### Web interface

| File | Owner | Others |
|---|---|---|
| `SD_Card_Template/menu.html` | guide 10 §4.1, plus S27's phone cleanup, plus the `menu.html:82` dead CSS (C2) | ignore 01 §4.5, 02 §4.5, 03 A4.1, 04 §4.4, 05 §4.2, 06 §4.1, 07 §4.8, 08 A4.1/B4.1 (guide 04's `:826-836` range would break the page) |
| `SD_Card_Template/admin.js` | guide 10 §4.5 (its three clear functions `:1754-1786` include `clearCommunityDir`, which settles B's "nobody deletes it") | ignore 02 §4.6, 03 A4.3/B4.5, 05, 06 §4.3, 07 §4.6, 08 A4.2/B4.2 |
| `SD_Card_Template/admin.html` | guide 10 §4.6 | ignore 03 A4.2/B4.4, 06 §4.2, 08 A4.3 |
| `SD_Card_Template/nomad-utils.js` (`NomadList`, `canUpload` keys, `NomadProgress._all()` purge, `?v=` bumps) | guide 10 §4.2, §4.9 | ignore 03 A4.6/B4.3, 05, 06 |
| `SD_Card_Template/nomad-icons.js` | guide 10 §4.3, but delete `books` too (C2 10-C2-9) | ignore 05 (optional), 08 A4.4; the `'swap'` question between 01 and 07 is settled: guide 10 deletes it |
| `SD_Card_Template/master.css` | guide 10 §4.4 | ignore 03 A4.5 |
| `SD_Card_Template/.system-ui.json` | guide 10 §4.10 (`hiddenPages: []`) | the section guides' one-key edits reach the same file |
| `movies.html`, `shows.html` | guide 10 §4.7, §4.8 | 03 B4.1/B4.2 is the same Watch Together edit; apply once (skip both if Watch Together is kept) |
| `assets/nomad-files.js:59` (`cook` in `TEXT`) | keep as is (B2 M6: leftover recipes stay editable by the admin) | guide 10 §4.9's optional drop: skip |
| `placeholder.jpg`, `assets/jquery.min.js` | guide 10 §3.1: delete (S21) | ignore 04 §9 "shared fallback", 05 KEEP-SHARED, 14 "kept", 16 "no guide owns it" |
| `assets/unzipit.min.js` | guide 08 Module A commit (S22) | 06 §3.5's "only after guide 08" is satisfied |
| `assets/epub.min.js`, `jszip.min.js`, `pdf.min.js`, `pdf.worker.min.js`, `nomad-epub-guard.js` | guide 05 deletes | guide 02 keeps them until 05 lands |
| `archive.html` | guide 02 | guide 01 keeps it until 02 |
| `assets/nomad-xlate.js` | guide 07 | guide 02 edits only a comment in it: skip |

### Tests and release tooling

| File | Owner | Others |
|---|---|---|
| `tools/pagetest/visitor_writes_test.mjs` | guide 06 §8.3 (retarget Files block at `gallery.html`) + guide 10 §4.11 step 3's `ulOff gallery` check + guide 14 §8.3 (delete Cookbook and Whiteboard blocks, header `:5-8`) | ignore guide 10's deletion of the Files block and its prose "Gallery check"; 04 and 08 piecewise edits are covered |
| `tools/pagetest/run.sh` | guide 14 §8.3 (delete `:14`, `:15`, `:16`, `:19`, `:20`, `:21`, `:24`; reword `:2-4`) | guide 10 §4.11 step 2 is the same; each line goes in the commit that deletes its suite (S23) |
| `tools/pagetest/links_test.mjs`, `check_pages.py` | delete (guides 10, 14) | ignore 02, 04, 05, 08 edits and the new checks 03, 04, 05 propose |
| `tools/uitest/make_vectors.py:35-36`, `uitest.cpp:117`, `tools/pagetest/ui_update_test.mjs:24` | guide 14 §8.3 names | ignore guide 10 §4.11 step 4's name; 01, 06, 13 "keep" overridden |
| `tools/uitest` new vectors | guide 14 §8.3, §9 check 4 | guide 13 §8 "unchanged, 79" is wrong |
| `tools/ui-manifest.py` | guide 14 §4.2 (`:40` and the legacy guard); `:75-82` unchanged | — |
| `tools/ui-removed.txt` | generated once by guide 14 §4.3 (section 6) | every section guide's hand list: ignore |
| `tools/updatecfg/check.sh` | delete `:136-144` (guide 15 §4.17) and the header bullet `:15-16` (guide 14 §8.3) | — |
| `tools/card-tools/run.sh` (`indexer_test` step), `tests/indexer_test.js`, `zimfixture.js` | guide 15 | guide 14 §8.3 says the same |
| New tests: removed-page refusal test, `tools/removedtest/`, `old_menu_test.mjs`, the 1.0.1 admin-page test, release `RemovedList` checks | S1, guide 14 §9 (with S9's rewrite of check 7), S15 | — |

### Card tools

| File | Owner | Others |
|---|---|---|
| everything under `tools/card-tools/`, `SD_Card_Template/Travel-Card-Tools.zip` | guide 15 (S24) | ignore 01 §4.7, 02 §4.8, 04 §4.6, 05 §4.4 (except `_page_folder`), 06 §4.10, 07 §4.1-4.5, 08 A4.9/B4.7 |
| `build_index.py` | guide 15 §4.5 with S10 (`SKIP_FOLDERS` unchanged); lands with `.ino:5851` | ignore 05 §4.4's `:80-97` range (it is `:80-99`) and 02's `"Archive"` reasoning |
| `pictures.py` | guide 15 §4.6, except `_walk_images`: guide 05 §4.4's `_page_folder` (S25) | guide 08's docstring edits (line 6, `:19-21`): use guide 15's text; 05's `:155-162` is `:156-163` |
| `dev/cardzip.py` | guide 15 §4.10 (`import json` at `:36`, `ASSETS` at `:49`) | ignore guide 02 §4.8's `:33`, `:46` (wrong lines; deleting them breaks the tool) |
| `requirements.txt`, `requirements.lock` | guide 15 §4.12 (Pillow only; lock sha256 `7276e47e...`) | 01 §4.7 and 02 §4.8 give intermediate locks: ignore |
| `tools/card-tools/README.md` | guide 15 §4.14 (anchors `#1-add-media` to `#7-format-a-card`) | ignore guide 16 §4.9 |
| `media_types.py`, `add_media.py`, `nomad_common.py`, `nomad-tools.py`, `tests/_tools.py`, `optimize_images.py`, `fix_videos.py`, `format_card.py` | guide 15 | ignore 01, 02, 04 (`:178-190` is `:178-191`), 06 (`:220-227` is `:222-229`), 07, 08 |
| `tests/test_card_path.py` | delete (guide 15) | ignore guide 14's "or EDIT" |

### Documents

| File | Owner | Others |
|---|---|---|
| `README.md`, `docs/INSTALL.md`, `docs/play-on-tv.md`, `docs/building-and-verifying.md`, `todo.md`, `LICENSING.md`, `brand/README.md` | guide 16 (S28), with the corrections in section 4 (S16, S29, S30, S31) | ignore every section guide's §9 wording for these files (01-08, 10), and guide 04's and 10's rewrites of `building-and-verifying.md:96` and `README.md` lines |
| `docs/building-and-verifying.md:95-96` (EmulatorJS) | guide 04 §9's wording: "`EmulatorJS/` is still accepted so updates can remove it from older cards" | ignore guide 16 `:324`, which waits for a change that must never happen |
| `THIRD-PARTY-NOTICES.md` | guide 16 §4.7 text; each row goes in the commit that deletes its file (group G13) | 03 B9 missed the `Games/Watch Together.png` row (`:96`): it goes in both Watch Together choices (C3 §3) |
| `docs/security-fixes/*`, `R-ui-redesign-spec.md` | guide 16 §6 dated notes, plus C3's inline markers and decision-log row, plus the 6.6 note naming the new 2048 limit | — |

## 4. Corrections, guide by guide

Read your guide's part and the settled answers it points to. "Ignore" means: do not apply that
text; the owner in section 3 does that file. MINOR items are compact; each still matters if you
apply edits by line number.

### 01 Maps (review: A)

BLOCKER: none.

MAJOR
1. §4.2 step 6 (`.ino:4312`): do not delete the `"maps"` key from `/api/menu`. The whole menu code
   is replaced by the constant answer of S2. (A Misses 1, Unsafe edits 1.)
2. §6 and §12 item 3: the "retired pages" table is not optional hardening. It is S1, required,
   in the same commit as the `pageIndexForFile` edit. (A Unsafe edits 2.)
3. §7 option A, the firmware sweep of retired folders and the `--retired-dir` tool option: do not
   build any of them. Do not add `/maps.html` and `/maps-basic.html` to `ui-removed.txt` by hand.
   The 801 files under `/assets/maps` and `/assets/leaflet` reach cards through the generated list
   and the 2048 limit (S7, section 6). Step 6 of §11 is replaced by that. (A Unsafe edits 3; E 2.3.)
4. §8: "menu and admin are loaded by page tests" is false. No suite loads `menu.html` today
   (`git grep -n 'menu\.html' -- tools .github` finds only `cards.py:27` and `guardtest.cpp:335`).
   `menu.html` is guide 10's (S19); cover it with `node --check` on each inline script and with the
   old-home-page and new-home-page browser checks of section 10. (A Errors 1.)
5. §4.1 (`NomadUsage.h`): ignore; S3. (A B7.)

MINOR
- §3.1, §5, §7: delete every statement about `assets/foliate/vendor/pdf.mjs`. There is no `foliate`
  folder; the word exists only in the comment at `.ino:7283`. The `.mjs` MIME lines `.ino:6416`,
  `:6439` (and `:6533` in `nomadCacheFor`) serve nothing once Maps goes; deleting them is optional
  (D27 in section 9).
- `menuDirHas` map branch is `.ino:4284`, not `:4278` (inventory, §4.2 step 5, §5). Moot under S2,
  which deletes the function.
- §4.2 step 11: the text `|| url.startsWith("/Maps")` spans `.ino:7413-7414`; quote both lines.
- §3.2 "72 entries today, 48 after": 47. Moot: guide 15's final zip has 26 entries.
- §9 `todo.md:169` is `:168`. §1 step 4's bare `:7281-7296` is an `.ino` range, not `nomad-maps.js`.
- §7: add `tools/release/publish.sh:153-154`, which passes `--previous` like CI; add one release-note
  line for the PC-side cache `~/.cache/nomad-tools/map-build` and `~/.config/nomad-tools/map-build.json`.
- Card-tools items (`10-add-media-pick-folder.png` stale, `_tools.py` `snapshot()` dead,
  `add_media.py:353-354`, `media_types.py:25-26`, `CardSpace`): all guide 15's (S24).
- §4.4 `preview.cpp` (Gallery twice in the scene): moot, guide 09 rewrites the block (S8).
- Proofs: add `\bMaps\b|map tiles` to proof 2 (it misses `NomadGuard.h:373`, `.ino:7269`,
  `NomadStatus.cpp:80`); proof 5's listed exceptions cannot match its pattern; list proof 6's
  expected survivors. The `TILE_KEYS`/`runSix` length check is moot (guide 10 deletes both).
- UNVERIFIED items now answered: v1.0.x lists do hold all 803 map files; the lock regenerates as
  predicted; Inkscape 1.2.2 regenerates the icons byte for byte.

### 02 Archive / ZIM (review: A)

BLOCKER
1. §4.1 F4, §6, §7: an old card's `archive.html` keeps working after the firmware update. It lists
   archives from `/Archive/.nomad-zim` and reads parts through `/media` (both kept), and without
   `/api/zimserve` it falls back to the phone-side reader (`archive.html:2127-2132`). F4 also lifts
   the hidden-page answer. Add S1 in the same commit as F4, and rewrite §6/§7 to describe the
   un-updated card. (A Misses 1.)
2. §11 steps 4 and 5: the order breaks `tools/card-tools/run.sh`. Deleting
   `SD_Card_Template/assets/nomad-zim.js` and `fzstd.min.js` before `dev/cardzip.py` changes makes
   `cardzip.py:118` raise `FileNotFoundError`. The card-tools commit (guide 15, with `cardzip.py`
   §4.10 and the rebuilt zip) lands before or with the asset deletion (section 5). (A B2, Unsafe edits 1.)

MAJOR
1. §4.1 F3 (`.ino:4310`): do not delete the `"archive"` key; S2. The old home page can still show
   "From Archive" search results while the old `menu.html` and `nomad-zim.js` are on the card
   (`menu.html:1294-1311`); the tile itself is hidden by S9 (`applyArchiveUI` checks
   `isPageHidden`, `menu.html:368`). That residue ends with the interface update; say so in the
   release notes. (A Misses 2.)
2. §4.1 F5 (`.ino:3619-3622`, `:3680-3692`): land only in the same commit as S1 or later. These two
   rules keep the phone-side ZIM reader from starving film streams. (A Unsafe edits 2.)
3. §5 (`usage.json`, `"pv":2`): ignore; S3. (A B7.)

MINOR
- §4.8 `dev/cardzip.py`: the lines are `:36` (`import json`) and `:49` (`ASSETS`), not `:33`/`:46`.
  Moot: guide 15 owns the file (S24).
- §7 and summary point 4: the service worker is registered only on the online demo and only on a
  secure origin (`archive.html:2124`, `:2134-2137`, `:2155`), not "on firmware without `"iso":1`".
  The conclusion (no unregister step needed) stands.
- §13: the zip holds 11 ZIM entries, not 10. §3.2: the `/api/maps-list` call is `menu.html:412`.
  F1: the numbers after `NomadSupport.h:175` are `.ino` lines.
- Add to §7: an interrupted "Speed up archives" job (`/Archive/.nomad-zim/remap-pending.json`,
  `.preparing-<name>` files) can no longer be resumed; one release-note line. Add the `dlOff` note:
  the per-page download block for Archive stops applying (`.ino:3510`).
- `check-zip.sh:2-3`, `cardzip.py:242`, `10-add-media-pick-folder.png`, the `add_media.py:29`
  unused `import json` and empty `_ELSEWHERE` when 01 also lands: guide 15 (S24).
- `.ino:4277` `isDir` unused: moot, S2 deletes `menuDirHas`.
- Proofs: add `':!docs/media-only-cleanup'` to the `src/(xz|zstd)` grep (it matches this guide);
  `build_index.py:33` cannot match the `/Archive` grep; `.ino:8358` does match and stays (guide 12
  E14). Add a device check: `curl -si http://<unit>/archive.html` on an old card must not return the
  page. Add "after the template step, `bash tools/card-tools/check-zip.sh` passes". The check
  "`/api/zimserve` gets the index page" becomes "gets a JSON 404" (S2).
- Status kind `SK_ARCHIVE`: guide 09 (S8). Screenshots: guide 15 (S26).

### 03 Chat and Watch Together (review: B)

MAJOR
1. A4.7 step 9 (boot delete of `/.chat`): gate it on the firmware having been kept (S13, FE's
   design), and log the number actually removed. Whether it runs at all is owner decision D2. Add
   FE's read refusal for `/.chat/**` and `/.whiteboard/**` whichever way D2 goes. (B check 4, guide 03
   Errors; FE C10.)
2. A4.7 step 4, A12 Q1 (`POST /api/clock`): delete, as written. Guide 13 is overruled (S12).
3. A4.7 step 5, A5, A7 (Usage: "Chat is last", "accept misattribution"): ignore; S3.

MINOR
- A4.9: slot 15 becomes `"-"`, not `"chat (removed)"` (S4). A10 proof 2's allowed hit for slot 15
  goes; the string no longer says `chat`.
- B9: `THIRD-PARTY-NOTICES.md:96` (the `Games/Watch Together.png` credit) goes; guide 16 removes it
  in both Watch Together choices.
- A9: add `.ino:45` (`#include "NomadClock.h" // the time of day, taken from the phones that
  visit`) to the comments to reword (S12).
- A12: the start-up delete decision covers `/.whiteboard/wb_*.json` too (same exposure; guide 04
  chose the opposite default). One decision, D2.
- A10: add "and `GET /.chat/log.jsonl` answers 404" to step 8's manual check.
- `NomadGuard.h:172-174` comment, `guardtest.cpp` comment: ignore; guide 13's diff (S6).
- `admin.js:1754-1785` and `clearCommunityDir`: guide 10 deletes all three clear functions (S19).
- A8, B8 new checks in `check_pages.py`: do not add; that file is deleted (S23).
- `admin.js:1754` comment wording: moot (deleted).

### 04 Games (review: B)

BLOCKER
1. §4.1 step 13, §7: `/games.html` on a card with new firmware and old interface is served,
   trusted, no longer hideable, and still lists ROMs. Add S1. Also add `games.html` to the by-hand
   update text (S16). (B guide 04 Misses.)
2. §4.2 items 1-11 and §8 (`NomadGuard.h`, `guardtest.cpp`): ignore; S6. Applied with guide 08's
   edit they do not compile in any of the 24 orders (unused parameter in `nomadVisitorSaveMax`,
   dangling `if (!strcmp(page, "cookbook"))`). Drop §8's new test line that calls
   `nomadVisitorSaveMax`. (B Check 1b C1-C3, guide 04 Unsafe edits.)

MAJOR
1. §4.4 `menu.html` "`:826-836` delete the Games loop": ignore (guide 10 owns `menu.html`). Had it
   been applied: the loop is `:831-836`; `:826-830` holds the comment, the opening `(function(){`
   and the two expressions Cookbook and Workshop use, and deleting them stops the home page script.
2. §4.2 item 10 and §7 "no script runs" in an old `/Games/*.html`: true only for a first load (the
   CSP goes on the 200, not the 304). Under S1 these files are refused before the 304 path, which
   closes it; see S1's last point if the owner prefers sandboxing.
3. §4.2 item 3 (caps line `NomadGuard.h:297-298`): the end state is neither 04's nor 08's "after";
   the line and its comment go. Covered by S6.
4. §3.1 and §9 (`placeholder.jpg`): delete "still the shared fallback" and the `brand/README.md:13`
   rewrite. Guide 10 deletes the file (S21).
5. §9 `docs/building-and-verifying.md:96`: guide 04's wording is the right one and is used (section
   3, Documents); guide 16's is not.
6. §4.5 (`NomadUsage.h`): ignore; S3.
7. §6 ("leave `/Games` indexed"): wrong; `/Games` joins `shouldSkipIndexingPath` (S5).

MINOR
- `media_types.py:178-190` is `:178-191` (left as written, a `),` remains and the module does not
  compile). Moot: guide 15 owns the file.
- `check_pages.py` edit: moot, the file is deleted (S23); it would otherwise have to land in the same
  commit as the `games.html` deletion.
- Guardtest count "366": the listed edits give 367. Moot under S6 (expect 319 plus the regression cases).
- §10 `emulatorjs` exceptions: guardtest lines are `:324`, `:336` at baseline. Proof 6's exception list
  lacks `.ino:58`, `:8754`, `:8760`, `:9063`, `:9082` ("ROM download mode") and
  `tools/card-tools/LICENSE:327`. Proof 2 lists `gzSibling` although §4.1 step 8 calls leaving it
  "safe": S12 removes it, so the proof stands. Add `node --check` of kept pages' inline scripts.
- Add `tools/card-tools/pictures.py:760`, `:806` (guide 15 covers them), `.ino:7434-7435` comment
  ("the games shelf"; guide 12 has it), `NomadGuard.h:168` (S6).
- "Same for any HTML left under `/EmulatorJS/`": the folder ships no HTML, SVG or XML; the signed
  update is what removes it.
- §9 "guide 03 notes it too" (`THIRD-PARTY-NOTICES.md:96`) and §4.4 "guide 03 removes both"
  (`clearCommunityDir`): neither is true; both are now settled (guide 16 removes the row, guide 10
  deletes the function).
- §2 `NomadSupport.h` "no change": slot 16 changes (S4).
- After 04 and 08, `menu.html:826-828`/`:848` would be an empty shell: moot (guide 10 rewrites).
- Module G-2 (firmware sweep of `/Games` samples and `/.whiteboard`): owner decision D2/D25.

### 05 Books (review: C)

MAJOR
1. §3.2 notes and §10: the firmware does name a Books asset: the `/assets/pdf.worker.` CSP branch
   (`.ino:7281-7296`: `:7294` test, `:7295` use, comments `:7283`, `:7289`, `:7292-7293`). It is
   removed by guide 12 E9. Correct "nothing in the firmware names these assets" and add
   `pdf\.worker|PDF\.js` to the firmware proof. (C 05-1.)
2. §1, §7, §12.5 (audiobooks): say that six of the seven audiobook types (`.mp3 .m4a .flac .aac .ogg
   .wav`) play in Music once moved from `/Books` to `/Music`, and `.m4b` plays once renamed `.m4a`;
   what is lost is the player's extras (speed, ±15 s, sleep timer, per-file resume, part advance).
   This goes into the release notes and guide 16's README status line. (C 05-2.)
3. §4.1 d, §4.4: three delete ranges stop short. `isMediaFile` is `.ino:1351-1377` (guide 11's range
   is used, section 3); `build_index.py` `is_comic_folder` is `:80-99`; `pictures.py` `_cover_from`
   is `:156-163`. The card-tools ones are guide 15's anyway. (C 05-4.)
4. §6.4 (`NomadUsage.h` "v2, v1 counts ignored"): ignore; S3. (C 05-8.)
5. §10: `python3 -I tools/card-tools/add_media.py --rules | grep -i book` prints nothing before and
   after (with `-I` the script cannot import `nomad_common`). Run it without `-I` from
   `tools/card-tools`. (C 05-9.)

MINOR
- `pictures.py` docstring is `:544-545`, not `:546-547`. `README.md:226-233` is `:226-235` (guide 16
  owns it).
- §4.1 e5: the stale `/.system-index/Books.index.ndjson` stays and is still served by `/api/index`
  (`.ino:8323`, `:8343`); harmless, but not "never built". e5's skip line is required, for all seven
  folders, case-blind (S5).
- §4.1 k (keep `.pdf`, `.epub` MIME): right (S12).
- `nomad-icons.js:19-20`: guide 10 deletes `books` (section 3); the proof then passes.
- Firmware proof: add `\.cb[zr]|\bbooks?\b|readarr` with exceptions for the `.pdf`/`.epub` MIME lines,
  `bookmarks` and `ibook.info`; it misses `.ino:246`, `:1369-1371`, `:1380`, `:7389`, `:3321-3322`,
  `NomadStatus.cpp:71`, `:77`.
- Tools proof: `tools/nomadfw.py:115` (`EllipticCurvePublicKey`) matches `epub` under `-i`; add it as
  an exception.
- Index comparison: do it on the PC twin (`build_index.py` on a fixture card) as C did; the four kept
  indexes and `root.index.ndjson` are byte-identical.
- `menu.html`, `admin.js` (`.m4b` at `:1794`: guide 10 must drop it too, C2 10-C2-7), status screen,
  card tools, `README.md:50`: owned elsewhere (sections 2 and 3). Keep `_page_folder` (S25).
- `README.md:184` is covered by guide 16's replacement of `:178-197`.

### 06 Files and uploads (review: B)

BLOCKER (set level)
1. §8.2 (`guardtest.cpp`): ignore the renaming of `/Files` fixtures and the line `:280` that calls
   `nomadVisitorSaveMax`. Guide 13's file is the edit; keep only the regression cases listed in S6.
   (B Check 1f, guide 06 Contradictions.)

MAJOR
1. §7 row 2, §12 risk 2 (`files.html` left on an old card): the refusal is required (S1), for
   `files.html` and `docview.html`. With the old page, `GET /api/index?path=/Files` still serves the
   old `Files.index.ndjson` (`.ino:8318`) even with the new skip rule.
2. §12 risk 4, §7 (a leftover `/Files` is public): the release notes must say plainly that `/Files`
   is not private (S14); the `/listfiles` sign-in is owner decision D4.
3. §12 risk 3 (Gallery takes any file type a browser does not run, `.zip`, `.exe`, `.pdf`): owner
   decision D5. With Files gone this is the whole visitor write reach.
4. §4.10 `media_types.py` "`:220-227`": the entry is `:222-229`; as written it leaves
   `SyntaxError: '(' was never closed`. Moot: guide 15 owns the file.
5. §10 proof 3 prints `admin.js:1602` (`if (sec === 'files' && window.NomadFiles ...`), the admin Files
   tab §4.3 item 7 says must stay. Add it as an allowed line; do not "fix" it.
6. §4.5 item 9 / §12 Q2 (index skip): settled, S5 (all seven folders, case-blind).
7. §4.6 (`NomadUsage.h`): ignore; S3.

MINOR
- §1.3: eleven `assets/nomad-files.js` line numbers are wrong: `/listfiles` `:140` (not `:142`),
  video-check `:88` (`:93`), reindex `:220` (`:241`), open/download `:241-242` (`:271-272`), rename
  `:267` (`:286`), delete `:274` (`:293`), mkdir `:282` (`:301`), load `:288` (`:307`), save `:304`
  (`:327`), `TEXT` `:59` and `:227` (`:58`, `:258`). Only `:342` is right.
- §4.4: `nomadVisitorSaveMax` goes with guide 13's diff (S6). `nomadExtOf` goes too (S6), not "cheap
  to keep".
- §4.5 item 9: use a case-blind compare (S5).
- §7 row 3 "not indexed, not searchable": not true for what `/api/index?path=/Files` returns from the
  old index file.
- §8.3: the retargeted page test runs here: 22 passed alone; 12 on the full end state (S23). It is
  the version used.
- Proof 5's `k_files` also matches `has_book_files` (`build_index.py:85`, `:92`, `:97`) and two
  card-tools test names; it prints `.ino:1227` unless the optional comment edit is made. Name the
  four `/Files … NW_ADMIN` guardtest cases as the proof that visitor writes are refused.
- `NomadUI.authHeaders` (`nomad-utils.js:517`) loses its last page; guide 10 notes it.
- The new Usage file is written 20 s into the post-update start, inside the rollback window (S3's
  optional refinement).
- `NomadGuard.h:370-372` comment: guide 13's diff.
- `unzipit.min.js`: S22.

### 07 Translate (review: A)

BLOCKER
1. §4.9 step 2 (`.ino:2530`, remove `/translate.html` from `pageIndexForFile`): do it only together
   with S1. `translate.html` calls no `/api/` route: it reads `/Translate/manifest.json`, fetches models
   through `/media` and imports `/Translate/runtime/transformers.min.js`, all kept. Describe the
   un-updated card in §6.1 and §7. (A Misses 1, Unsafe edits 1.)

MAJOR
1. §4.9 step 4 (`.ino:4313`, delete the `"translate"` key) and the §7 row "tile stays hidden,
   harmless": wrong; a phone with `translate:true` cached keeps the tile (`menu.html:1511`). S2.
   `menuTranslatePacks()` goes with S2's deletion.
2. §4.14 (`NomadUsage.h`, two outcomes and no code): ignore; S3.

MINOR
- §7, §12 Q2 phone cleanup: not optional; S27.
- `nomad_common.py:101-108` `Progress.plan()`/`.step()` and the "sd/archives.py" docstring sentence
  (`:83-84`) die with the translator: guide 15 §4.2 deletes them.
- The UNVERIFIED file-browser question is answered: `handleDelete` deletes a non-empty folder
  (`deleteRecursive`, `.ino:2690-2734`, `:4804`). The release note can say "delete `/Translate` in the
  admin file browser" without a caveat.
- §3.1, §13 "hits nothing else": `tools/card-tools/assets/route-app.html:285` also names
  `nomad-xlate.js` until guide 01 lands.
- §4.12: the `inkscape` call is `icongen.py:32`, not `:30`.
- Proofs: drop `test ! -e SD_Card_Template/Translate && echo ok` (the folder never existed). Add the
  device check `curl -si http://<unit>/translate.html` on an old card. Give the icon count
  (`grep -c nomad_icon_k_`) as a number. The `ui-removed.txt` check is replaced by section 6.
- Status screen (§4.10-4.12, §4.15): guide 09. Card tools (§4.1-4.5): guide 15. `02-main-menu.png`:
  deleted (S26). README numbering: guide 15's (1-7).

### 08 Cookbook and Workshop (review: B2)

BLOCKER
1. A4.6, B4.4, A6, A7, B6, B7: add `/cookbook.html` and `/workshop.html` to S1's table in the same
   commit as the `pageIndexForFile` and `kPageRoutes` edits. An old `cookbook.html` otherwise shows
   New/Edit/Delete to visitors (the firmware drops `cookbook` from `ulOff`), and `workshop.html`
   works in full. (B2 M1.)
2. A4.5 last paragraph, A11 step 2 ("the three branches are independent"): withdrawn. Guide 08's
   guard edit and guide 04's collide in all 24 orders. (B2 E2.)
3. A4.5 and A8: ignore; S6. Drop the guardtest lines `:279` and `:281` that call
   `nomadVisitorSaveMax`; keep only the regression cases listed in S6. (B2 C1.)

MAJOR
1. A4.6 `/save` (`.ino:7764-7782`): not a comment edit; the visitor branch becomes an explicit 401 in
   one commit with the guard diff, `.ino:6708`, `6710-6728` and guardtest (S6). Merge A11 steps 2 and
   3. (B2 U1.)
2. A7, B7 ("Old menu + new firmware ... Harmless"): wrong; S2. The keys stay, constant `false`.
3. A4.6 (`:4314`), B4.4 (`:4315`): do not delete the keys; S2. Drop "`MENU_ANY` stays harmless".
4. §6.4 (three Usage options): ignore; S3.
5. A12 (do not skip `/Cookbook`): wrong; S5.
6. A3, B3 (`NomadList` shared): wrong; S20.
7. A7, B7, A12, B12: say that leftover `/Cookbook` and `/Workshop` files stay readable and listable
   by anyone (S14).
8. A10 #2, B10 #2: add the settled exceptions (section 7): the frozen v1 list in `NomadUsage.h`, S1's
   table, the `/api/menu` constant keys, S9's `hiddenPages` names, guide 15's `RETIRED` tuple.
9. The A10/B10 proofs that run `links_test.mjs` and `check_pages.py`: drop them (S23).

MINOR
- A4.9, B4.7: `tools/card-tools/README.md:46` ("... games, recipes or 3D models") is guide 15's edit.
- Old `menu.html` search still lists recipes and models from the stale `Cookbook.index.ndjson` and
  `Workshop.index.ndjson` until the interface update; the result links land on the landing page. Say
  so in A7/B7.
- `nomad-files.js:59` `cook`: kept on purpose (section 3).
- A6 `sendSdFile` 404 is `.ino:6477`, not `:6481`. B4.1 step 14's comment is `menu.html:1465`, not
  `:1474`.
- A8: Playwright is installed; `visitor_writes_test.mjs` runs (21 with Module A).
- B10 #3: add `-I` (it prints binary matches for 19 kept `Music/*.mp3`). A10 #4: exclude
  `archive.html:2005` or say "after guide 02". Card-tools zip proof needs a git checkout.
- Screenshots `10`, `20`, `40`, `61`: deleted (S26). `pictures.py` docstring line 6 and `:19-21`:
  guide 15's text. `unzipit.min.js`: S22. Rebuild the zip after staging (S24).

### 09 Device screen (review: C2)

Owner of the whole status-screen change (S8). No BLOCKER or MAJOR.

MINOR
- §2, §4.5: the `preview.cpp` block is `:73-87` (the file has 123 lines), not `:111-125`. Match the
  quoted text.
- Search log: `brand/README.md:15-40` (the file has 35 lines); `lvglDrainQueue` starts at `.ino:422`.
- §5, §11: state that guides 01-08's status-screen parts are superseded by this guide (S8).
- With S5 the screen's "Indexing / Books" line on old cards goes away.

### 10 Web shell (review: C2)

MAJOR
1. §4.10, §5 (row "Firmware `/api/menu`"), §6 first bullet, §11 step 4: do not tell the firmware to
   remove `/api/menu`; S2. After §4.1 the new `menu.html` simply never asks. (10-C2-1.)
2. §4.10 (table, last row), §5 (`uiConfigBuild` row), §11 step 4: withdraw "filter `hiddenPages` with
   `pageBit()`". The firmware adds the nine removed keys when it serves the config (S9). (10-C2-3.)
3. §7 last row ("keep `/api/menu` answering all-false so old menus show nothing extra"): all-false
   hides six tiles, not nine; Books, Files and Chat need S9. (10-C2-2.)
4. §10 item 1 (the broad word grep): it prints about 169 lines after the work (`\bmaps?\b` under `-i`
   matches every `.map(` and `new Map(`) and its `\b(...)\b` group never matches "Translate",
   "Emulator", "Audiobooks", "recipes", "Wikipedia". Rewrite: drop `maps?` from the `-i` group; add a
   case-sensitive `\bMaps?\b|/maps\b|maps\.html`; exclude `\.map\(|new Map|Map\(\)` first; put the stems
   outside the trailing `\b` (`translat\w*|emulat\w*|audiobooks?|recipes?|wiki\w*`). (10-C2-4.)

MINOR
- §4.11 step 3: do not delete the `visitor_writes_test.mjs` Files block; retarget it as guide 06 §8.3
  does and keep your added `ulOff gallery` check (S23). Expected 12 passed. (10-C2-13.)
- §3.1 and §4.11: say that deleting `links_test.mjs` and `check_pages.py` replaces guides 02, 04, 05,
  08's edits to them, and when each goes (S23). (10-C2-12.)
- §4.10's contract table: add backup/restore (`admin.js:2313-2365` posts an old backup's `pages`
  verbatim, `:2351`). Harmless under S9. (10-C2-5.)
- §7 row "Old `admin.js` against new firmware": it shows a 13-row Pages table, counts Library from
  the stale removed-bucket indexes, "Clear chat" falls back on the JSON 404 (`admin.js:1776-1785`),
  and the interface updater has no client-side remove limit (`:2055-2066`), so the update installs.
  (10-C2-8.)
- §4.3: delete the `books` icon as well; `menu.html` never calls `NomadIcons` and `nomad-files.js:61`
  uses `book` only. (10-C2-9.)
- §4.5: drop `.m4b` from `STAT_EXTS.audio` (`admin.js:1794`). Item 11: `admin.js:209` "not just the 6
  known buckets" becomes 4. Delete the dead CSS `menu.html:82` (`.tile .label small`). (10-C2-6, -7,
  -10.)
- §9 row `docs/INSTALL.md:808-810`: drop `*.jpg` (the row contradicts itself; S16).
- §7, §11 step 5, §12 item 3: the release plan is S7 (one release, limit 2048); the list holds 888
  lines (S18). §12 item 9: the deleted-page answer is S1.
- §4.7, §4.8, §4.6 items 2-4: Watch Together parts apply only if D1 is "remove".
- Add S27's phone cleanup to the §4.1 step 3 pre-paint script.

### 11 `.ino` part 1, lines 1-4750 (review: D)

BLOCKER
1. §3.3 E-P4 (with E-P1): add S1 in the same commit. As written, every default 1.0.x card's hidden
   pages become reachable as trusted root pages. (D Item 7.)

MAJOR
1. §3.1 E-I6 and the E-I2 behaviour note: non-bucket folders are indexed (by
   `immediateEnqueueTopLevelTask`, `.ino:6168-6215`, on a full index or post-USB reindex). Add the
   skip lines of S5 to E-I6; at least `/Books` must go in, because E-I2 removes its depth limit. (D 6e.)
2. §3.3 E-U1 and the §10 `kFromV1` proof: withdraw; S3. (D 6b.)

MINOR
- §3.4 E-H1: the design stands (S2), the reason does not: today the firmware answers an unknown
  `/api/menu` with `index.html` and 200 (`.ino:7452-7454`), so `probeMenu` returns `null` and the six
  probes never run.
- §3.2 E-M1: keep `.epub` (S12).
- F3: recommend the placeholder only (S4).
- §5, §4.3: the `gameMutex` block is `.ino:6922-6930`, not `6922-6929` (deleting the shorter range
  leaves a stray `}` that ends `setup()` early).
- E-U1 cites `NomadUsage.h:92` for `d["v"] = 1;`: it is `:94` (moot under S3).
- `nomadLocalIP` user is `NomadDLNA.cpp:22`, not `:21`. Row `4623-4750`: `handleRename` ends at `4774`.
- `urlDecode` (`.ino:100`, `3251-3269`) has no caller anywhere (the two `NomadGuard.h` hits are
  comments): move it to F11's already-dead list.
- §3.3: the dropped `dlOff` names were not "harmless": an admin who had turned downloads off for
  Books or Files finds them allowed again (`.ino:2584`, `:3510`). One release-note line.
- §10: the `/Archive` grep prints two lines after (the skip and the `.ino:8358` comment, kept by guide
  12 E14); the quoted-name grep cannot see names inside C strings (`\"games\"`); add a proof for
  `watchOff` (E-P2) if Watch Together goes.

### 12 `.ino` part 2, lines 4650-9201 (review: D)

MAJOR
1. Row `7803-7804`, §4 "Menu tiles", §6.8, §10: `/api/menu` is EDIT, not REMOVE. Keep `7804`, delete
   `7803` and `9185` (S2).
2. §7 ("the firmware alone does not hide them"): write the refusal (S1) in `sendSdFile`, and the
   `/api/*` JSON 404 and short-name redirects in E11, as one change with S2.
3. E11: add guide 14's JSON 404 at the position S2 gives.
4. §7 "the indexing cost on a full old card is unchanged, not worse": wrong for `/Books`. §12 Q3 is
   settled (S5).
5. §12 steps 3 and 4: "E13 after ... the NomadGuard.h edits" and "E8 after guide 04" become "in the
   same commit as the `NomadGuard.h` diff and `guardtest.cpp`" (S6). A commit with the guard edit and
   without E8/E13 does not compile.

MINOR
- Row `sendSdFile` "comment only, 6490": remove the `gzSibling` parameter (S12).
- E6: `.mjs` at `.ino:6533` is also dead (optional, D27).
- `GET /api/index-nested` (`.ino:8376-8460`), `/api/netdiag`, `/api/performance`, `/api/tasks`,
  `/api/sd-refresh-totals` have no caller in the repository (already dead, KEEP is fine).
- Summary risk 1, F2: the lock assertion fires on the first `loop()` pass after 5 s, not "within 30 s".
  With S2 the trap is a compile error.
- Search log: `LOOP_AT` has 11 `.ino` uses, not 17; `/api/performance` has 0 hits in the template.
- §10: allow the `/Archive` skip at `876` and the `1227` comment; label the empty-handler grep a
  regression guard (it prints nothing today).
- §6.1 boot list: `nomadNoteCardFull(...)` at `.ino:8996` is a state change, not a log line.
- §12 "module by module" is allowed only within the same-commit groups of section 5.
- §12 Q2 (clock): settled, delete (S12). Q4 (usage): S3. Q5 (`.wasm`/`.mjs`): D27.

### 13 Modules and build (review: D)

MAJOR
1. §2 inventory: `NomadUiManifest.h` (`:37`), `NomadUpdate.h` (`:344`, `:350`, `:419-429`) and
   `NomadUpdateConfig.h` (`:25`) are EDIT, owned by guide 14 (S7). The counts EDIT 12 / UNCHANGED 81
   change accordingly.
2. §4.6: `POST /api/clock` is deleted (S12); use guide 03 A4.8's comment for `NomadClock.h:1-3`.

MINOR
- §4.1 diff: also delete `nomadExtOf` (`NomadGuard.h:331-336`) and fix the comments at `:168` and `:216`
  (S6).
- §4.4: slot 16 `"menu"` becomes `"-"` too (S4).
- §4.7 module S: not optional; guide 09 does it (S8). Regenerate `nomad_status_icons.c`, never hand-delete.
- §6.3: the byte counts reproduce only from a committed tree and a fresh build directory; a dirty tree
  or a reused object cache adds 16 bytes.
- §8: `tools/uitest` is not unchanged (new vectors, renamed fixtures: S23, S7).
- §8: state that the guardtest diff replaces guides 01, 04, 06's guardtest edits (S6).
- §9: add `docs/security-fixes/6.5-wifi-mode-hardening.md:42`, `:44`, `docs/security-fixes/README.md:224`,
  `:385`, `:431`, `:454`, `todo-plan.md:36` (zimtest in CI list) and the comment `admin.js:1774`
  ("NomadChat.h"; deleted by guide 10).
- §10: the wide `git grep` over `tools` passes only after guide 02 lands; add proofs for `NomadUsage.h`
  (no `pg.add(` in the file form), `NomadHealth.h:342` (`"Files"`) and `NomadClock.h` (`chat`).
- §2 has no rows for `ui_Screen1.c/.h`, `ui_helpers.c/.h` (no removed word in them; nothing lost).

### 14 Release, update, CI, tests (review: E)

BLOCKER
1. §2.6, §7.1, §7.4: old pages are not "broken" between the firmware and interface updates. Books,
   Files, Workshop, Cookbook (read) and Translate keep working, and the hidden-page switch stops
   covering seven sections. The fix is S1. Rewrite the §7.1 rows "Old pages" and "Bookmarks". (E Misses 1.)

MAJOR
1. §2.6, §4.5, §7.1, §9 check 7: the constant `/api/menu` hides six tiles, not nine. Add S9, and
   rewrite check 7 to expect exactly Movies, Shows, Music, Gallery in E's four cases (`/api/menu`
   all-false; gone with `index.html`; gone with JSON 404; plus the `hiddenPages` fix), with the tile
   cache warm. (E Misses 2, Errors 3.)
2. §2.7 step 7, §7.1: leftovers are not "no longer appear anywhere"; S14. Treat the `/.chat` delete as
   S13/D2. (E Misses 3.)
3. §4.4: a card-lock timeout must not be skipped silently, in the remove loop (`NomadUpdate.h:421`,
   no `else` today) or in the presence check (`:344`); yield in the check's `exists()` pass as well
   as the remove loop; drop the watchdog wording. FE built it (S7). (E Misses 4; FE C9.)
4. §2.6, §9: add the forward rule and its pagetest (S15). (E Misses 5.)
5. §2.4 option F, §7.4, §2.7 step 7: hotspot-only units cannot take the interface over the air
   (S16). (E Misses 6.)
6. §12 risk 2 "Could 1.0.x be told better? No": withdraw; list the second-list option (S17, D10).
   (E Errors 1.)
7. §2.6 "pages show an error or an empty state": wrong for Books, Files, Workshop, Cookbook and
   Translate (see BLOCKER 1). (E Errors 2.)
8. §4.5 "constant all-false ... six keys": right, but guides 01, 02, 04, 07, 08 and 12 say otherwise;
   S2 is the one edit, and the JSON 404 goes after the WhatsApp check and before the Range routing.
   (E Unsafe edits 1, 2.)
9. §8.3 and §11: settle the suite verdicts that differ: S23 (`check_pages.py`, `links_test.mjs`,
   `visitor_writes_test.mjs` Files block retargeted, fixture names, `test_card_path.py` deleted).

MINOR
- Every "34", "885", "886" (summary, §2.3, §7.2, §8.5 "golden 34 files", §10 `<~34>`, `<~886>`) is a
  model. With guide 10's two deletes the list has 887 removed paths plus the existing
  `/Nomad-Card-Tools.zip` line: 888 lines in `ui-removed.txt` (section 6). Generate, then assert.
- §2.5, §12 risk 4 "watchdog risk UNVERIFIED": closed from the code (no task watchdog on that core).
- §1.3 `check-site.sh:193-196`: the file has 127 lines.
- §12 "Not verified: whether any kept page relies on `onNotFound` answering `/api/...`": checked by E,
  none does (38 URLs, all registered).
- §4.3: the generator appends with `>>`; run twice it duplicates lines. Check 1 should also refuse
  duplicates; regenerate into a fresh block rather than appending blind (section 6).
- §4.2: also edit `docs/building-and-verifying.md:101-104` (S31). The 6.6 security note must name
  2048 (`docs/security-fixes/6.6-signed-interface-updates.md:82`, `:189`).
- The journal (`NomadUpdate.h:394-402`) has no end marker: a power cut while the journal itself is
  written leaves a half-swapped card. Pre-existing; note it in §12.
- §2.7/§2.8: say once that a full go-back means pointing a channel at v1.0.1 first.
- §10 weak proofs: replace `<~34>`/`<~886>` with check 2's assertion (every `f` path of the 1.0.1 list
  is shipped or removed); pair "no shipped file is also in ui-removed.txt" with a count (at least 887
  non-comment lines besides the old one); replace `grep -n '"/api/menu"'` with
  `grep -nE 'menuFeaturesRefresh|nomadMenuTick|g_menuLock' .ino` printing nothing plus the route line;
  add checks for `NOMAD_FW_VERSION`, the new uitest vectors, the renamed fixtures, and the 1.0.1
  admin-page test.
- §8.3 card-tools: after guide 15 the unittest run is 7 tests (A2 W1), not "3 (or 11)".
- §8.3 guardtest bullets: superseded by S6 (guide 13's file; `/Files` fixtures not renamed).
- §8.5 pagetest: 4 old suites (admin_session 15, visitor_writes 12, ui_update 14, cast_ui 33) plus the
  new ones (old home page, 1.0.1 admin page).
- §5 row `jquery.min.js` "whoever owns orphans": guide 10 deletes it (S21).

### 15 Card tools (review: A2)

BLOCKER
1. Section 4 preamble ("do the edits in 4.1 to 4.13 and the deletions in section 3 in one commit")
   and Appendix C (which applies 4.5 unconditionally): take the `# ---- 4.5` block out of Appendix C
   into its own script. §4.5 (`build_index.py`) lands in the same commit as the firmware's
   `.ino:5851` change (and `:5835-5839`, `:6180`, the Books indexer rules and the skip lines: group
   G6). Until then the new test passes because both lists have ten entries; after, both have five.
   Remove "the failure is deliberate" from §4.15, §8 and Appendix E. As written, `run.sh` gives
   `Ran 7 tests ... FAILED (failures=1)` and CI is red. (A2 Unsafe edits 1.)

MAJOR
1. §4.6 row "544-545, 555-556" (`_walk_images`): do not delete the comic-folder skip; take guide 05's
   `_page_folder` (S25). (A2 Misses 1, Unsafe edits 2.)
2. §4.5 point 2, the "Keep `"Archive"`" paragraph, §12 item 2: replace with "`SKIP_FOLDERS` stays as it
   is; do not copy the firmware's new skip names into it; the firmware's root index lists every
   top-level folder, skipped or not" (S10). Log in §12 the existing root-level mismatch (`/Archive`,
   `System Volume Information`, `$RECYCLE.BIN`) and the nested-name one (`/Movies/Archive/...` skipped
   by the PC, indexed by the device). (A2 Errors 1.)

MINOR
- §6, §4.5: add `.ino:6180` (the boot scan's bucket list) to the firmware lines a tool must agree with.
- §4.3: "the tool asks 'Copy it anyway?'" is true only without `--yes` (Appendix E uses `--yes`, which
  copies `.epub`, `.zim`, `.nes`, `.gba`, `.stl`, `.md` straight in; same as the baseline).
- §4.3 "Recommended" and §4.14 row 273 "If 4.3's gallery fix is made": the `VIDEO_GALLERY` fix is
  required (Appendix D's `test_extensions_match_the_pages` fails without it).
- Summary "they make no network calls": the launchers still download Pillow on first run
  (`start-linux.sh:22,31`, `START-Windows.bat:33,35`). Say so in the card-tools README.
- §4.2: `translate_packs.py` does not use `card_path`/`PACK_` (`:293` own `card_paths()`, `:168` own
  `PACK_ORDER`); the deletion is still right.
- The refusal message prints "a Archive section": use "There is no /Archive section on Travel any
  more", or pick "a"/"an".
- §4.8: resolved, not conditional: guide 06 does drop `Files` (`NomadHealth.h:342` changes with
  `fix_videos.py:43` in the same commit).
- §10: `git grep -w` cannot see `_` names; add
  `git grep -n -E 'is_comic|_check_(maps|archive)|IMAGE_BOOK|IMAGE_SIDECAR|rom_core|ROM_|BUILTIN|RECIPE|_plan_book|_epub|_pdf_|AUDIO_ART|card_path|CardSpace|PACK_' -- tools/card-tools`
  and include `tools/card-tools/README.md`. The "menu has 7 jobs" command prints a traceback today
  (it imports `zim_prepare`, which needs `zstandard`); write that as today's expected output.
- §4.14: use the anchors `#1-add-media` to `#7-format-a-card`. `README.md:NN` means the tool README at
  §4.8 and in the §2 inventory; say so. §4.17 leaves two blank lines in `check.sh` (cosmetic).
- Section 4.14 is the card-tools README edit; guide 16 §4.9 is not applied (S24).

### 16 Docs and licensing (review: C3)

MAJOR
1. §4.2 edits 11 and 17: rewrite (S29). (C3 E1.)
2. §5.1 note 5 ("nothing that stays is missing from the notices"): withdraw; it compares names, not
   texts. Add a `todo.md` item for the missing licence texts (MIT, BSD, Apache-2.0 §4(a), OFL) and a
   notices file attached to each release (D6). (C3 E2.)
3. §5.2 and the "Earlier versions" paragraph: reword as S30. (C3 E3.)
4. `docs/building-and-verifying.md:101-104`: add the edit (S31). (C3 §2.)
5. `docs/INSTALL.md` §10.2 (`:800-814`): add the "delete these from the card" step and the hotspot-only
   sentence, drop `*.jpg` (S16). (C3 §2.)
6. §8.3 (`todo.md` §11): add four loose ends: hotspot-only units cannot take the interface over the
   air (`admin.js:1936-1937`); "Connected Users" and the Usage page's "phones" read 0 on the router
   (`.ino:3071-3077`, `:5780-5784`, feeding `NomadUsage.h:92`, `:109`, `:168` and
   `NomadSupport.h:341`); a leftover `/Files` (and the other old folders) stays readable and no update
   can remove it, while `/.chat` and `/.whiteboard` are closed to visitors by S13 but stay on the card; the README photos and screenshots item (`todo.md:118-120`) as a real §4.5 edit.
   (C3 §2.)
7. [W-keep] variants: `NomadParty.h:2` says "Ported from Gallion's party.js (Voyager)"; if Watch
   Together is kept, a Voyager row is needed (licence UNVERIFIED). (C3 §2.)
8. LICENSING edit 1, TPN edit 9, README edit 35, todo edit 13 drop the "take snes9x and
   genesis_plus_gx off cards you sell" warning: keep one sentence for 1.0.x cards (S30). (C3 §2.)

MINOR
- §6 note for 6.6: name the new limit (2048), not "(512 removes)". (M1)
- §9.1 router text: add the 2.4 GHz band (or the same SSID on both bands), WPA2 or WPA2/WPA3, a DHCP
  reservation, `traveller.lan` for Android (Android won't open `.local`; the firmware sets DHCP host name
  `traveller`, `.ino:5585`), and the captive-portal fallbacks (login mode, MAC clone). (M2)
- §4.5: make the `todo.md:118-120` photos item a real edit. (M3)
- New text "use the main network, not the guest one" contradicts `admin.html:994` ("A guest network is
  still the better choice"); name it as an owner item for the same release (D28). (M4)
- LVGL's bundled QR encoder (Nayuki qrcodegen, MIT; `lv_conf.h:656`, `NomadMain.cpp:74`) is unnamed in
  the LVGL row. Pre-existing. (M5)
- §5.1 note 3's census misses `SD_Card_Template/assets/maps/fonts/OFL.txt` (goes with Maps). (M6)
- INSTALL edit 7 / risk 7: the 160 MB was right (157.2 MB decimal; `du -sh` shows MiB); keep "expect
  roughly 15-20 MB". (E4)
- `nomad-qr.js:1-4` and `nomad-icons.js:1-5` carry no copyright or licence line. Widen the Plyr fix to
  one notices file at the card root (an interface file) covering Plyr, rangetouch, loadjs, nomad-icons
  (Feather), nomad-qr, and a pointer to Travel's GPL source. (E5, E6; D6)
- The 6.1 dated note: 6.1 never names multiplayer. (E7)
- README edit 28: merge the two migration copies keeping `:147`'s key ids, or leave both. (E8)
- README edit 32: Gallery plays `.mp4 .m4v .webm .ogg .mov .mkv` (`gallery.html:271`). (E9)
- TPN edit 11, LICENSING edit 2, brand edit 2: take the "deleted" branch for `placeholder.jpg` (S21). (E10)
- Rename the heading "Earlier versions" to "Components in earlier releases". (E11)
- §11 forbidden-word proof: `\bparty\b` matches "THIRD-PARTY" (`LICENSING.md:12`,
  `THIRD-PARTY-NOTICES.md:1`); `\bstl\b` matches `LICENSING.md:9`; `archive` matches `README.md:170`,
  `building-and-verifying.md:17`; drop the non-matching exceptions `README.md:5`,
  `building-and-verifying.md:44`; add pdf, cbz, wad, Gutenberg, TED, Nearby, NES/SNES/Game Boy,
  `nomadflash`, "language packs", "slides and sheets"; scan `todo.md`. (W1)
- §12 step 2 loop: quote paths properly (it word-splits `Books/All Top Comics 6.cbz`), include directory
  rows, check both directions. Step 3: add `assets/fzstd.min.js` and the zip's `zim/fzstd.min.js`. (W2, W3)
- `jquery.min.js` and `placeholder.jpg`: guide 10 deletes both (S21). Screenshots: guide 15 (S26).
  README/INSTALL wording: this guide owns it (S28). `docs/building-and-verifying.md:96`: use guide 04's
  wording, not this guide's `:324` (section 3, Documents). (C1-C4; B check 2)
- [H-A] and [U-none] variants are missing for the INSTALL hardware row (`:76` insert), INSTALL edits 5,
  11, 12 and §9.1's first sentence.
- R spec: add inline "*(superseded …)*" markers at `R-ui-redesign-spec.md:262`, `:277`, `:301`, `:307`,
  `:414`, and a decision-log row in `docs/security-fixes/README.md` (the pack's rules make the log
  override an individual doc, `:97`, `:104`).
- Resolved UNVERIFIEDs: `docs/assets/Roboto-*.ttf` is the 2011 Apache-2.0 Roboto; `Watch Together.png`
  is only a Games cover, so its row goes even under [W-keep]; Plyr's licence text has never been on
  the card.

## 5. What must land together, and in what order

### 5.1 Same-commit groups

Merged from the guides' orders of work and E 2.4, and corrected by D, A, A2, B, B2, C2.

| Group | Files and lines that move together | What breaks if split | Source |
|---|---|---|---|
| G1 Page registry | `.ino:2470-2479` (`kMenuPages`, `kMenuPageNames`), `:2523-2538` (`pageIndexForFile`), `:7334-7373` (`kPageRoutes`), `watchOff` (`:2462`, `:2578-2579`) if Watch Together goes, **plus S1's refusal table and short-name redirects, plus S9's `hiddenPages` additions**, plus the refusal host test | Build: the two arrays are indexed together (`sendPageOff`, `.ino:2542`) and `USAGE_PAGES` is sized from the first (`NomadUsage.h:25`). Behaviour: without S1 in the same commit, seven hidden-by-default pages become reachable; without S9, old home pages show Books, Files, Chat | E 2.4 G1; D Item 7; E Job 1 |
| G2 Menu tiles | `.ino:4264-4345`, `:7803` (delete), `:7804` (keep), `:9185` (delete), `onNotFound` JSON 404, `NomadSupport.h:79` slot 16 | Leaving the lock creation out while the tick or handler still takes it asserts in `loop()` (with S2's deletion of the declaration this is a compile error instead). The 404 shim without the constant answer brings back Translate/Cookbook/Workshop tiles | D 6a, Item 3; E 2.4 G2 |
| G3 Deleted headers | `NomadChat.h`, `NomadParty.h`, `NomadZimCore.h`, `NomadZimServe.h`, `src/xz/`, `src/zstd/`, `tools/zimtest/`, `.ino:6561-6563`, `8791`, `8793-8796`, `9184`, `.github/workflows/firmware.yml:82` (drop `zimtest`), slot 15 `"-"` | The sketch does not compile with any part missing (trial A, reproduced to the byte by D); the CI loop fails on a missing `run.sh` | guide 13 §3; D Item 5 |
| G4 Guard | `NomadGuard.h` (guide 13 diff + S6), `tools/guardtest/guardtest.cpp`, `.ino:6708`, `:6710-6728`, `:7764-7782` | The `.ino` calls `isCommunityPath`, `nomadVisitorSaveMax`, `nomadIsWhiteboardLayer`, `NOMAD_WB_MAX_LAYERS` that the diff deletes; guardtest calls `nomadZimPart*`. Lands with or after G3 (`NomadZimServe.h:246-251` calls the ZIM part rules) | D 6f; B Check 1; guide 13 §4, §6.4 |
| G5 Games rooms | `gameMutex` (`.ino:790`, `:6922-6930`), `/api/mp/*` handlers (`:4354-4622`), `:7270-7280` | A lock created and never used, or used and never created. Note `:6930`, not `:6929` (D) | guide 11 §11; guide 12 |
| G6 Indexer and card tools (one commit with G7 and G8) | `.ino:5835-5839`, `:5851`, `:6180`; `shouldSkipIndexingPath` (`:874-878`, S5); Books rules (`:1351-1377`, `:1613-1626`, `:1652-1656`, `:1847-1848`, `:1920-1926`); `build_index.py` (`BUCKETS`, Books and comic rules; `SKIP_FOLDERS` unchanged); `NomadHealth.h:342` with `fix_videos.py:43` | Guide 15's new `test_index_buckets_match_the_firmware` parses `.ino:5851` and fails unless both lists change together; a PC index that does not match makes the device rebuild | A2 W1 (reproduced both ways); E 2.4 "G6 is inside G7" |
| G7 Card tools and the zip | everything under `tools/card-tools/` (guide 15: deletions, edits, Appendix C minus 4.5 which is in G6, Appendix D test, README §4.14), `SD_Card_Template/Travel-Card-Tools.zip` rebuilt after staging, `requirements.*`, `tools/updatecfg/check.sh:136-144` and `:15-16` | `check-zip.sh` fails CI unless the zip is a rebuild of the folder | guide 15 §11; E 2.4 G7 |
| G8 Zip's copied-in files | `dev/cardzip.py` `FROM_TEMPLATE` (`:58-59`) before or with the deletion of `SD_Card_Template/assets/nomad-zim.js` and `fzstd.min.js` | `cardzip.py:118` raises `FileNotFoundError`; `tools/card-tools/run.sh` crashes | A B2 (reproduced); guide 15 §4.10 |
| G9 Status screen | `NomadStatus.h`, `NomadStatus.cpp`, `preview.cpp:73-87`, the eight `k-*.svg`, regenerated `nomad_status_icons.c` | Arrays sized by `SK_COUNT`; a declared icon with no array does not link | guide 09 §11 |
| G10 The limit | `NomadUiManifest.h:37`, `tools/ui-manifest.py:40` and the legacy guard, the generated `ui-removed.txt` block, the new uitest vectors, the release checks of guide 14 §9 (1, 2, 3, 5) | `tools/release/run.sh` fails if the 887 lines land without the constants (guide 14 §8.3, run) | guide 14 §11 step 1 |
| G11 Page tests with their pages | `links_test.mjs` and `run.sh:14` with the first of `workshop.html`/`assets/nomad-epub-guard.js`; `check_pages.py` and `run.sh:15` with the first of `epub.html`/`pdf.html`/`games.html`; `epub_guard_test.mjs`, `reader_csp_test.mjs` with the readers; `games_cores_test.mjs` with `games.html`; `zim_isolation_test.mjs`, `zim_app_bridge_test.mjs` with `archive.html`; `visitor_writes_test.mjs` edits with `files.html`, `cookbook.html` and `Games/Whiteboard.html` | Each suite throws on its missing page (`run.sh:14` is unguarded; the others are guarded only on the test file) | B check 9; C2 §5; E 2.2 C10 |
| G12 Cache-buster | `nomad-utils.js?v=55` to `?v=56` and `nomad-icons.js?v=1` to `?v=2` in every kept page, with the first edit to those files | A page loads beside an older script | guide 10 §4.9 |
| G13 Notices | each `THIRD-PARTY-NOTICES.md`/`LICENSING.md` row in the commit that deletes its file (`src/xz`, `src/zstd` rows with G3; the fzstd row only once both the template copy and the zip copy are gone) | A notice for a file not shipped, or the reverse | guide 16 §13; C3 W3 |
| G14 Archive stream rules | guide 02 F5 (`.ino:3619-3622`, `:3680-3692`) with or after G1 | Film streams lose their protection while the phone-side ZIM reader can still run | A guide 02 Unsafe edits 2 |
| G15 Chat delete | guide 03 A4.7 step 9, gated as S13 (if D2 is yes): `setup()` only when `!g_fwProving`, plus the job queued from `fwKeep()` on the DeleteWorker with an NVS once-flag | Deleting before the firmware is kept loses history on a rollback | B check 4; FE §4 |

Groups that are really one: G6, G7 and G8 are one commit (firmware indexer, PC indexer, zip).
G1 and G2 touch neighbouring code and are both in commit 5 below. Neither G1 nor G2 should be
split "module by module" (guide 12 §12 step 2 allows that only inside these groups).

### 5.2 Proposed order of commits

Every commit builds both boards (`tools/build.sh --board all`) and passes every suite. Run at
least `tools/guardtest/run.sh`, `tools/uitest/run.sh`, `tools/webtest/run.sh`, `tools/card-tools/run.sh`,
`NOMAD_REQUIRE_BROWSER=1 bash tools/pagetest/run.sh`, `tools/release/run.sh` after each. Only the
released build reaches units; "unit" below says what the release changes because of that commit.

| # | Commit | Contents | Builds/suites evidence | What a unit sees (in the release) |
|---|---|---|---|---|
| 1 | Usage counts by name | guide 13 §4.3 (S3), optional "no save while proving" | Diff applies to the baseline (D 6b); D's usagetest; not built alone by a reviewer: build it | `/config/usage.json` written as an object; a rollback restarts page counts |
| 2 | Remove Chat, Watch Together and the ZIM server | G3 (guide 13 trial A); `THIRD-PARTY-NOTICES.md` rows for `src/xz`, `src/zstd` | Trial A: 2,224,111-byte sketch, built and reproduced (D Item 5) | Routes `/api/chat*`, `/api/party/*`, `/api/zimserve`, `/zimview/` gone; 4.5 MiB more free PSRAM; no "zim"/"unzip" tasks |
| 3 | Visitor write rules | G4, plus FE's `nomadRetiredState()` read refusal and its 7 guardtest cases (S13) | Guide 13 trial B; guardtest 319 plus the regression cases (+7) | Visitor writes anywhere but a Gallery add answer 401; visitors get 404 for `/.chat/**` and `/.whiteboard/**` |
| 4 | Card tools and the indexer | G6 + G7 + G8 | A2 W1 variant `treefw` (green with `.ino:5851` changed); check-zip 26 entries | Removed folders are no longer walked by the indexer; PC tools refuse retired folders |
| 5 | The rest of the `.ino` | G1 + G2 + G5 + G14, and the remaining guide 11 and 12 edits (OPDS, maps, games lists, `POST /api/clock`, `gzSibling`, MIME, `pdf.worker.` branch, comments), with FE's `nomadRetiredPage()` and its 43 guardtest cases, `uiConfigForPages()`, `isRetiredTopFolder()` if not already in commit 4 | Trial C (all of 11, 12, 13): 2,183,647-byte sketch (D Item 5b); FE's end state with every settled decision: 2,185,627 bytes both boards, all firmware suites passing | Removed pages redirect to `/menu`; `/api/menu` constant; unknown `/api/*` JSON 404; `/api/ui-config` lists the nine removed keys as hidden |
| 6 | Status screen | G9 | C's and C2's preview build (21 cards) | Ring and legend show five kinds; old folders count as Other |
| 7 | Update robustness | `NomadUpdate.h` lock miss counted (S7), `reserve` counting removes, yields in both loops (FE §2 items 9-10) | FE: uitest 84/0, release suite passing | A remove that could not get the card is reported, not silently skipped |
| 8 | The web interface | delete the 15 pages, `zim-sw.js`, `placeholder.jpg`, the 24 top-level assets, `assets/maps/`, `assets/leaflet/`, `EmulatorJS/`, the sample folders `Maps`, `Archive`, `Games`, `Books`, `Files`, `Cookbook`, `Workshop`; guide 10's edits (with S27, C2's minor fixes); G11 tests; G12; G13 rows; `unzipit.min.js` | C2's `t10` run: pagetest exit 0 (visitor_writes 7 with guide 10's edit, 12 with guide 06's retarget), setuptest 39/16/11; C's browser load of every kept page: no error, no 404 | Nothing until the admin runs the interface update; then the new pages |
| 9 | Guards against return | rename the three fixtures (S23); add `tools/removedtest/` (guide 14 §9 check 6, with section 7 as its allowlist), `old_menu_test.mjs` (check 7 as rewritten by S9), the 1.0.1 admin-page test (S15); add `removedtest` to `firmware.yml:82` | — | — |
| 10 | The limit and the remove list | G10, generated as section 6 says | Guide 14 §8.3 (release suite green only with all three); E's 888-remove list builds (48,719 bytes unsigned) | A 2.0.0 unit accepts lists with up to 2048 removes; the interface update deletes 887 old files |
| 11 | Documents | guide 16 with S16, S28-S31 and the section 4 corrections; `todo.md` §11; dated notes; R spec markers | C3 quote check (0 of 133 wrong) | — |
| 12 | Release | `NOMAD_FW_VERSION "2.0.0"` (`NomadUpdateConfig.h:25`, guide 14 §4.6), release notes (section 8), tag | — | The firmware update, then the interface update from the old admin page |

Order constraints that are not negotiable: 2 before 3; 4 before 8; 5 before the release (S1, S2,
S9 must ship in the same firmware that drops the pages and menu code); 8 before 10 (the list is
generated from the final template); 10 and 12 in the tag (`publish.sh` remakes the list with the
tag's own tools). Commits 1, 6 and 7 can move.

Usage counts (commit 1) may also land inside commit 5; it must not land after it (E 2.4).
Guide 01's "usage first, separate commit" and guides 06/08/11's "one commit with `kMenuPages`" are
both satisfied by this order.

If Watch Together is kept (D1): commit 2 keeps `NomadParty.h`, `.ino:6561`, `8791`; commit 5 keeps
`watchOff` and `/watch.html` stays out of S1's table; commit 8 keeps `watch.html`, the Movies/Shows
buttons and the admin row.

## 6. The single list for `tools/ui-removed.txt`

**The count.** After the work the file holds **888 non-comment lines**: the one there today
(`/Nomad-Card-Tools.zip`, `tools/ui-removed.txt:5`) plus **887** paths that the v1.0.1 signed list
had and the 2.0.0 template no longer ships. The 887 are 17 root files (the 15 removed pages,
`zim-sw.js`, `placeholder.jpg`), 24 top-level files under `/assets/`, 9 under `/assets/leaflet/`,
792 under `/assets/maps/` and 45 under `/EmulatorJS/` (E 2.3; C G-3 reaches 888 the same way). The
guides' other numbers describe other sets (FE's "886 lines" repeats guide 14's model): guide 14's 885/886 leave out `placeholder.jpg` and
`jquery.min.js`; guide 10's 887 is the file count without the existing line; the section guides'
own lists add up to 86 and miss the 801 map and leaflet files. If Watch Together is kept, subtract
one (`/watch.html`); if `jquery.min.js` is kept (D9), subtract one.

**Where the paths come from.** The `f ` lines of the v1.0.1 signed list. The real list was not
downloaded by anyone; rebuild it from the tag (`git archive v1.0.1`, or commit `da2e037`) with
`tools/ui-manifest.py build --unsigned`, exactly as `tools/release/ui-assets.sh` does. v1.0.0 and
v1.0.1 hold the same interface files (E Job 1), so one list covers both.

**How to make it.** Use guide 14 §4.3's script, once, in commit 10, after every interface deletion
(commit 8) is in the tree. It prints every v1.0.1 path that `select("SD_Card_Template")` no longer
returns, compared case-folded, spelled exactly as the v1.0.1 list spells it, sorted as the script
sorts. Changes to the script's use:
- Write the output under one comment line (for example `# 2.0.0 (media only): ...`) as a block you
  replace, not with a blind `>>`: run twice, the script appends the lines twice (E Unsafe edits 3).
- Run it after guide 10's two deletes (`placeholder.jpg`, `jquery.min.js`), or the list is two short
  (E 2.3).
- Then check, by script, not by eye: no duplicate lines; every non-comment line passes
  `path_problem()`; none matches a shipped file (guide 14 §10's check); at least 887 new lines; and
  every `f` path of the v1.0.1 list is either shipped or listed (guide 14 §9 check 2). Make the
  2.0.0 list with `--previous` against the v1.0.1 list and `--min-firmware 2.0.0`: expect exit 0,
  888 removes, about 33 files (C counted 32 kept interface files; E's simulated list had 33).
- Do not type any line. Drop every section guide's hand list (S18).

**What must never be on it.**
- Anything that is not an interface path. Only `/assets/**`, `/EmulatorJS/**` and root files with an
  extension can be removed (`ui-manifest.py:75-82`, `NomadGuard.h:162-170`,
  `NomadUiManifest.h:74-78`). The person's content and the sample folders (`/Books/...`, `/Maps/dc/...`,
  `/Games/*.html`, `/Archive/...`, `/Files/...`, `/Cookbook/...`, `/Workshop/...`, `/Translate/...`),
  `/.chat`, `/.whiteboard`, `/config` and `/.system-index` cannot be listed; the tool refuses them, and
  they stay on cards (section 8).
- Any file the 2.0.0 template ships: the 24 kept root files with an extension (`admin.html`,
  `admin.js`, `appleindex.html`, `default-themes.json`, `favicon.ico`, `filebrowser.html`,
  `gallery.html`, `index.html`, `Logo.png`, `master.css`, `menu.html`, `movies.html`, `music.html`,
  `nomad-icons.js`, `nomad-settings.js`, `nomad-utils.js`, `playlist.html`, `queue.html`, `shows.html`,
  `songs.html`, `theme-boot.js`, `theme-customization-ui.html`, `theme-manager.js`,
  `Travel-Card-Tools.zip`) and the 8 kept assets (`assets/plyr.css`, `plyr.min.js`, `plyr.svg`,
  `nomad-cast.js`, `nomad-marks.js`, `nomad-files.js`, `nomad-crypto.js`, `nomad-qr.js`). Today
  `cmd_build` silently drops such a line (`ui-manifest.py:285`), which is why guide 14 §9 check 1
  makes it an error.
- Any path containing `#` (`ui-assets.sh:75` strips from `#` on). None does today.
- And one rule about the tools rather than the list: `/emulatorjs` must stay in `interface_path()`
  and `isInterfacePath()`, or the 45 `/EmulatorJS/` lines become invalid and the device refuses the
  whole list (S6).

**Limits.** 888 is over 1.0.x's 512, so a 1.0.x unit refuses this list as `format` before it reads
`minfw` (E reproduced it with the device's own headers). That is why the firmware goes first and
why the 2.0.0 firmware raises the limit to 2048 (S7). Headroom after 2.0.0: 1,160 removes.

## 7. Removed names that stay on purpose

This is the allowlist for every acceptance grep (guide 14's removedtest, each guide's §10). Each
entry in code gets a comment saying why it must stay (S11). A grep that flags one of these must be
fixed by adding the exception, never by deleting the entry.

| Where | What | Why deleting it breaks something |
|---|---|---|
| `NomadGuard.h` `nomadRetiredPage()` (`kRetired[]`), new, called from `sendSdFile` | the 15 removed page names, `/zim-sw.js` and `/games/` (plus the short names if the optional redirect is added) | Old cards keep these files until the interface update, for ever on cards that never take it. Without the table they are served as trusted root pages and five sections work again |
| `.ino`, `handleMenuFeatures` (replaced, `:4332-4345`) | the six keys `archive`, `games`, `maps`, `translate`, `cookbook`, `workshop`, all `false` | Old `menu.html` turns a missing key into `null` and keeps the phone's cached tile (`menu.html:1474`, `:1507-1511`) |
| `.ino`, `GET /api/ui-config` (`:7805-7814`), new | the nine keys `books files games maps archive translate cookbook workshop chat` added to `hiddenPages` | Old `menu.html` shows Books, Files and Chat otherwise (`menu.html:1392-1398`) |
| `.ino:874-878` `shouldSkipIndexingPath` | `/Archive` (kept) and `/Books`, `/Files`, `/Games`, `/Cookbook`, `/Workshop`, `/Maps`, `/Translate` | The indexer would walk leftover folders at depth 10 on every full index (S5) |
| `.ino:8358` comment | "indexing skips the path (/Archive, /config, dot folders)" | True; kept by guide 12 E14 |
| `.ino:1108`, `:1227` comments | `/Files` as a path example | Kept by guide 11; harmless (reword optional) |
| `.ino` MIME lines for `.pdf`, `.epub` (`:3304` and neighbours) | the two extensions | The admin file browser opens both (`nomad-files.js:58`) |
| `NomadUsage.h` (guide 13 §4.3) | the frozen 13-name v1 order (`"movies", ..., "books", ..., "cookbook", "workshop", "chat"`) | It is how a 1.0.x `usage.json` is read by name; without it every unit loses or misfiles its counts |
| `NomadSupport.h:78-79` `kLoopSteps` | `"-"` placeholders in slots 15 and 16 | Renumbering makes a rolled-back 1.0.x print the wrong step name (D 6c). The placeholders are deliberate gaps, not leftovers |
| `NomadGuard.h:165` `isInterfacePath()` | `/emulatorjs` | Without it the 2.0.0 list cannot remove the 45 `/EmulatorJS/` files and the device refuses the list |
| `tools/ui-manifest.py:78` `interface_path()` | `/emulatorjs` | Same, on the tool side: `path_problem()` would refuse the remove lines |
| `tools/uitest/golden.py:37` | `("assets", "emulatorjs")` | Counts 0 when the folder is absent; part of the same invariant |
| `tools/uitest/make_vectors.py` (new vector) | "a removal under /EmulatorJS" | Pins the invariant (guide 14 §9 check 4) |
| `tools/guardtest/guardtest.cpp` | `/EmulatorJS/...` and `/assets/epub.min.js` cases (`:155`, `:160-163`, `:324`, `:336`); guide 13's `/Files` fixtures; the regression cases on `/Files`, `/Cookbook`, `/.whiteboard`, `/.chat` (S6) | They prove that leftover folders and old interface paths stay admin-only (guide 14 §9 check 8) |
| `NomadGuard.h` `nomadRetiredState()`, `NomadGuardWeb.h` step 1b (new) | `/.chat`, `/.whiteboard` | Old cards keep visitors' chat lines and drawings; without it anyone can read them (S13) |
| `.ino` `isRetiredTopFolder()` (`kRetired[]`, new) and `uiConfigForPages()` (`kRetiredPageKeys[]`, new) | the seven skipped folders; the nine hidden keys | S5, S9 (FE's names for the code above) |
| `tools/guardtest/guardtest.cpp`: FE's 43 retired-page and 7 retired-state cases | the removed page names, `/.chat`, `/.whiteboard` | The tests that stop S1 and S13 being tidied away |
| `tools/uitest/make_vectors.py`: FE's remove vector `/EmulatorJS/data/loader.js` | EmulatorJS | Pins the `/emulatorjs` invariant |
| `tools/ui-removed.txt` | 888 removed paths | It is the remove list (section 6) |
| `tools/removedtest/removed.txt` and `run.sh` (new) | every removed name, as forbidden terms | It is the forbidding list |
| `tools/pagetest/old_menu_test.mjs` and the 1.0.1 admin-page test (new), with vendored v1.0.1 `menu.html`, `admin.html`, `admin.js`, `nomad-utils.js` | everything those old files name | They test that old pages behave against the new firmware (S9, S15) |
| `tools/card-tools/add_media.py` | `RETIRED = ("Books", "Games", "Files", "Cookbook", "Workshop", "Maps", "Archive", "Translate")`, `_check_retired`, the refusal and "not shown by Travel any more" messages | How people with old cards learn their old folders are dead weight, and how `--to Books` is refused |
| `tools/card-tools/tests/test_media_sections.py` (new) | removed folder names in assertions | Asserts the tools refuse them |
| `tools/card-tools/build_index.py:33-34` `SKIP_FOLDERS` | `"Archive"` | Changing it changes the root index on old cards (S10) |
| `tools/card-tools/README.md` | the two retired-folder sentences | User-facing explanation |
| `SD_Card_Template/menu.html` (new pre-paint script) | `nomadMenuTiles.v1`, `nomadMenuMore.v1` removal; `nomad-xlate`, `nomad_xlate_*` cleanup (S27) | They clear old phone storage |
| `SD_Card_Template/assets/nomad-files.js:58`, `:59`, `:61` | `pdf` and `epub` in `MEDIA`, `cook` in `TEXT`, the `book` icon | The admin file browser opens leftover documents and edits leftover recipes |
| `SD_Card_Template/nomad-utils.js` `NomadProgress._all()` purge (guide 10 §4.2 step 5) | `epub`, `pdf`, `comic`, `audio` row kinds | It removes old progress rows from phones |
| `nomad:watch:v1` (resume store, `movies.html`, `shows.html`, `nomad-utils.js`) | the word `watch` | Not Watch Together: it is the resume store. Deleting it breaks resume and Continue (guide 03 B12 risk 2) |
| `THIRD-PARTY-NOTICES.md` "Components in earlier releases" paragraph | EmulatorJS cores, 7-Zip, the v1.0.1 notices | S30 |
| `LICENSING.md:106-109` "Older versions" | pre-fork releases | Different subject; unchanged |
| `README.md`, `docs/INSTALL.md` (guide 16) | the status line saying which sections went; the by-hand "delete these from the card" list (S16); audiobook advice | User instructions |
| `docs/security-fixes/*`, `docs/security-fixes/README.md`, `R-ui-redesign-spec.md` | dated notes and inline "superseded" markers; the old text under them | Historical records are annotated, not rewritten (guide 16 §6) |
| `todo-plan.md`, `todo.md` ticked items (`:165-168`) | done records | Historical |
| `docs/media-only-cleanup/**` | everything | The research itself |
| `case/*.stl`, `LICENSING.md:9` | "stl" | The enclosure models, not the Workshop |
| Words that only look like removed names | JS `.map(`, `new Map`, ffmpeg `-map`, `-ffile-prefix-map`, `git archive`, "ROM download mode" (`.ino:58`, `:8754`, `:8760`, `:9063`, `:9082`), `ESP-ROM`, LVGL "maps" (`lv_conf.h:154`), "THIRD-PARTY", the disk/Chromecast/board `model`, `EllipticCurvePublicKey` (`tools/nomadfw.py:115`), `has_book_files` | Noise; listed so the greps can exclude them (E 2.1, C2 §2, C3 W1) |

Not on this list, so they must go: `kLoopSteps` names `"chat"` and `"menu"`, `MENU_*`, `g_menuLock`,
`nomadMenuTick`, `menuFeaturesRefresh`, `nomadExtOf`, `NomadList`, `nomadVisitorSaveMax`,
`isCommunityPath`, `gzSibling`, `.m4b` in `admin.js`, the `books` icon, and every `/api/` route of a
removed section.

## 8. What stays on a card already in the field

"Update removes it" means the signed interface update deletes it (interface paths only). "Reach"
is what a visitor on the network can do after both updates, with the corrected firmware. Unless
decision D4 closes `/listfiles`, any folder below can be listed with `/listfiles?dir=...` by anyone.

| Left on the card or phone | Update removes it? | What the new firmware does with it | Visitor reach | Release notes must say |
|---|---|---|---|---|
| The 15 removed pages and `zim-sw.js` (root) | Yes, if the admin runs the interface update | Redirects the pages to `/menu` (S1); `zim-sw.js` is served but nothing registers it | No (pages); harmless (`zim-sw.js`) | "Install the firmware, then the interface update. Updating the card by hand? Delete these files" (S16) |
| `/assets/maps/` (792), `/assets/leaflet/` (9), 24 old libraries | Yes (folders stay, empty; `rmdir` is D24) | Served as card files; no kept page loads them. The old `menu.html` loads `nomad-zim.js` on search focus until the interface update | Downloadable by URL until the update | Nothing beyond the line above |
| `/EmulatorJS/` (45 shipped files) and anything a person added there | Shipped files yes; added files no | Served; script files are never sandboxed; nothing links to them after S1 | Shipped files gone after the update | A 1.0.x-era card may still hold the non-commercial `snes9x` and `genesis_plus_gx` cores: delete `EmulatorJS/` before selling such a unit (S30) |
| `/Games/` (27 samples incl. `Freedoom.wad`, `Whiteboard.html`, `Watch Together.html`) and the person's ROMs | No (not interface) | `/Games/*.html` redirect to `/menu` (S1); other files served by URL; not indexed (S5) | Files downloadable and listable | Games is gone; the folder stays; delete it in the admin file browser |
| `/Maps/dc` (188) and the person's map packs (possibly GBs) | No | Served by URL; not indexed (S5) | Yes | Same; on the owner's PC, `~/.cache/nomad-tools/map-build` can be deleted too |
| `/Archive/*.zim`, `/Archive/.nomad-zim/` (index, maybe `remap-pending.json`, `.preparing-*`) | No | Served whole by URL (no `/Archive` range rules after G14); still skipped by the indexer | Yes | Archive is gone; an interrupted "Speed up archives" job cannot be resumed |
| `/Books` (samples and the person's books, comics, audiobooks) | No | Served by URL; not indexed; `/api/index?path=/Books` serves the stale `Books.index.ndjson` | Yes | Audiobooks in `.mp3/.m4a/.flac/.aac/.ogg/.wav` play in Music once moved to `/Music`; `.m4b` once renamed `.m4a` (C 05-2) |
| `/Files` (people's documents, phone backups) | No | Served by URL; not indexed; visitor writes refused (401); stale `Files.index.ndjson` served | Yes: **not private** | Say plainly that `/Files` is readable by anyone on the network (S14) |
| `/Cookbook`, `/Workshop` | No | Same as `/Files`; old search results link to the landing page until the interface update | Yes | Same |
| `/Translate` packs (about 115 MB per direction) | No | Served by URL; not indexed | Yes | Delete `/Translate` in the admin file browser (it deletes non-empty folders) |
| `/.chat/log.jsonl`, `chat_*.json` | No (dot path) | 404 to anyone not signed in as the admin, by URL, `/media` and `/listfiles` (S13, FE); deleted once after the firmware is kept if D2 is yes | **No** (admin only) | Either "old chat history was deleted" or "old chat history is still on the card, visible only to the admin; delete `/.chat` in the file browser" |
| `/.whiteboard/wb_*.json` | No | Same: 404 to visitors; visitor writes refused; deletion per D2 | **No** (admin only) | Same |
| `/.system-index/Books.index.ndjson`, `Files.`, `Games.`, `Cookbook.`, `Workshop.` | No | Not rebuilt (folders skipped); `/api/index` still serves them | Their listings, yes | — |
| `/.system-ui.json` naming old pages (`hiddenPages`, `dlOff`, `ulOff`, `watchOff`) | No (dotfile) | Unknown `dlOff`/`ulOff` names dropped in RAM and at the next admin save; served config always adds the nine removed keys to `hiddenPages` (S9) | — | An admin who had turned downloads off for Books or Files finds the switch gone (D Item 7) |
| `/config/usage.json` (13-slot array) | No | Read by name through the frozen v1 order; rewritten as an object (S3) | No (`/config`) | Page counts carry over; a rollback to 1.0.x restarts them |
| Old index and bucket counts in Library (old `admin.js` only) | — | Old `admin.js` counts Books, Files, Games from the stale indexes until the interface update | — | — |
| Browser `localStorage` `nomadMenuTiles.v1`, `nomadMenuMore.v1` | — | Removed by the new home page's pre-paint script (guide 10 §4.1 step 3) | — | — |
| Browser `nomad:progress:v1` rows of kind `epub/pdf/comic/audio` | — | Purged on first read by the new `nomad-utils.js` (guide 10 §4.2 step 5) | — | — |
| IndexedDB `nomad-xlate` (about 115 MB per pair) and `nomad_xlate_*` keys (incl. the conversation log) | — | Cleared once by the new home page (S27), on each origin the phone visits (`192.168.4.1`, `traveller.lan`, `traveller.local`, the router address are separate origins) | — | — |
| Five `nomad-maps-*` keys (prefs, view, recent, pins, trip), EmulatorJS IndexedDB/`localStorage` | — | Left, unless D11 adds them to the cleanup | — | — |
| Cached pages | — | HTML is `no-cache`; revalidation of a removed page gets the redirect (S1 runs before the 304) | — | — |
| Archive service worker | — | None was ever registered over plain http (A B5) | — | — |

On a hotspot-only unit the interface update cannot run over the air, so its card keeps every old
interface file until someone updates it by hand (S16). On a unit that never runs the interface
update the same is true, and S1 and S9 are what keep the removed sections closed.

The release notes must also say (FE §4, "the new design"): do not touch the power for two minutes
after a firmware update (a router reboot or power cut in the first 60-120 s rolls the update back);
after a rollback to 1.0.1, Usage page counts start again from zero. FE also lists, for `todo.md` and
not for this release: DLNA in WiFi Mode needs `dlnaSta`, which is off by default, so a TV on the
router's network will not see Travel until it is turned on; holding the button during the 90 s
router wait turns WiFi Mode auto-reconnect off for good; safe mode level 2 forces the hotspot, so a
crash-looping unit disappears from the router's network.

## 9. Decisions for the owner

Gathered from section 12 (16: §14) of every guide and from the reviews, de-duplicated. Questions
the settled answers already close are at the end, so they are not asked again.

### 9.1 Blocks implementation (answer before commit 2)

**D1. Watch Together: remove or keep?**
- Remove (working assumption): delete `watch.html`, `NomadParty.h` (with `.ino:6561`, `8791`),
  the Movies/Shows button and handler, the admin row, `watchOff`. Saves about 5.4 KB PSRAM per party
  and one more section to maintain.
- Keep: those stay; `/watch.html` leaves S1's table; a Voyager notice row is needed for
  `NomadParty.h:2` ("Ported from Gallion's party.js (Voyager)", licence UNVERIFIED, C3); with Games
  gone there is no way to start a party from the home screen (guide 03 B12 Q6).
- Guides assuming remove: 03 (Module B), 10 §4.6-4.8, 11 E-P2, 12, 13, 14 counts, 16 [W-remove].
- Recommendation: remove ("nothing else is needed").

### 9.2 Decide before the release is tagged

**D2. Delete visitors' old content from cards at start-up?** `/.chat/log.jsonl` (other people's
words) and `/.whiteboard/wb_*.json` (drawings). FE's built read refusal (S13) already makes both
admin-only, so this is about whether the data should exist at all, not about exposure. Options:
keep (zero code beyond the read refusal; the admin can delete `/.chat` in the file browser; about
0.3 KB of flash, already in FE's numbers); or delete once after the firmware is kept (FE's sketch in
S13; about 0.5 KB of flash; never in the 60-120 s trial window). Guide 03 assumed delete (chat);
guide 04 assumed release notes (whiteboard); E and B, writing before the read refusal existed,
treated chat deletion as required. Recommendation: delete both, as FE sketches it, and say so in the
release notes; if the owner prefers not to add deletion code, keep them and say "visible only to
the admin".

**D3. Release number.** 2.0.0 (working number) or 1.1.0. It appears in `NOMAD_FW_VERSION`, the tool
guard (`RAISED_IN`), `docs/building-and-verifying.md:101-104`, the dated notes and README. Guides
14 and 16 assume 2.0.0. Recommendation: 2.0.0 (it removes nine sections, and the interface list
format needs the new firmware).

**D4. Should `/listfiles` need the admin sign-in?** Today it lists any folder, dot folders included,
for anyone (`.ino:3947-4019`, no `checkAdminAuth`). After the cleanup its only callers are on the
admin page (`admin.js:216`, `:1760`, `:1807`, `assets/nomad-files.js:140`). Cost: one
`checkAdminAuth` in `handleListFiles` and `adminFetch` in the three `admin.js` calls, landing after
the pages that call it unauthenticated are gone (commits 5 and 8). It does not close direct file URLs.
No guide owns it (B check 6). FE's read refusal (S13) already covers `/listfiles?dir=/.chat` and
`/.whiteboard`, but not the other old folders. Recommendation: do it in this release; it is the
cheapest remaining privacy fix in the job.

**D5. Gallery upload type rule.** Visitors may add any file a browser does not run (`.zip`, `.exe`,
`.pdf`, `.md`) to Gallery (B 1d). Options: allow only the photo and clip types Gallery shows
(`gallery.html:271` lists the clips); or keep "any non-active file". Cost: a type list in
`NomadGuard.h` and guardtest cases. Guide 06 left it as an optional module. Recommendation: add the
rule; "Gallery only" was decided, "any file into Gallery" was not.

**D6. Licence texts and notices.** (a) Ship the full licence texts the kept firmware and pages need
(MIT, BSD, Apache-2.0 §4(a), OFL) as a `LICENSES/` folder or appended to `THIRD-PARTY-NOTICES.md`,
attached to each release (no release asset carries TPN today). (b) One notices file at the card root
covering Plyr, rangetouch, loadjs, nomad-icons (Feather), nomad-qr, with a pointer to Travel's
source. (c) The "Components in earlier releases" paragraph with the GPL-2.0 core source line and the
commercial-use sentence (S30) is settled; whether the v1.0.x release notes can still be edited to add
the source line is UNVERIFIED (GitHub immutable releases). Pre-existing gaps, in guide 16's area.
Recommendation: (b) and (c) now; (a) as a `todo.md` item if not now.

**D7. The twelve router claims** (C3 §6), to be checked on the real router before the docs ship:
the Beryl model (GL-MT3000 or GL-MT3600BE); USB-A powers Travel and stays powered; "Repeater" is the
menu name; the router gets past hotel sign-in pages (fallbacks: login mode, MAC clone); AP isolation
off by default on the main network and where it is; the guest network isolates clients; 2.4 GHz
with the same SSID or a separate one, WPA2 or WPA2/WPA3; Chromecast on 5 GHz and Travel on 2.4 GHz on
one bridged LAN; router boot time under Travel's 90 s wait; `traveller.local` and `traveller.lan`
resolve; "set up once, follows you to every hotel"; and the contradiction with `admin.html:994`
(D28). Also the [H] wording: router "required" or "recommended" ([H-A]). Recommendation: check all
twelve on a unit; write "recommended" unless the hotspot-only path is dropped.

**D8. Hotspot-only units.** They cannot take the interface update over the air (S16). Options:
release notes plus the by-hand list (settled minimum); or later let the admin page accept an
interface package by upload. Recommendation: the minimum now; the upload path as a `todo.md` item.

**D9. Delete `jquery.min.js` (and `placeholder.jpg`)?** Nothing loads either. Default: delete
(guide 10, S21). Keeping `jquery.min.js` keeps one notices row and makes the list 887 lines.
Decide before commit 10 generates the list. Recommendation: delete both.

**D10. Tell 1.0.x units "update the firmware first"?** Optional second list under the old file
name with `minfw 2.0.0` and at most 512 removes (S17). Cost: `assemble_site.py` builds two lists per
channel, plus its tests, and one changed line in `nomadUiManifestUrl()`. Without it a 1.0.x unit that
tries the interface first sees "The update list is malformed". Recommendation: release notes only
for 2.0.0; revisit if support questions appear.

**D11. Clear other phone storage once?** Translate's is settled (S27). Also EmulatorJS IndexedDB and
`localStorage` (guide 04 G-1, recommended yes), and the five `nomad-maps-*` keys including waypoints
and trip destination (guide 01 §12 item 8, privacy). Cost: a few lines in the same pre-paint block.
Recommendation: yes, all three, one block.

**D12. Usage counts on a rollback.** Guide 13's form (S3) makes a rolled-back 1.0.x restart all four
page counts. Alternatives: do not save the new format while the firmware is on trial (B); or keep
writing the 13-slot array in the frozen order with zeros (D 6b), so 1.0.x keeps the counts. Both are
safe. Recommendation: guide 13's form plus "no save while on trial".

**D13. `POST /api/clock`.** Settled: delete (S12). The owner can reverse it: keep the route and move
the once-a-visit clock ping from `chat.html:96-101` into `menu.html`. Cost of deleting: between admin
sign-ins the clock runs from the last saved time plus uptime. Benefit: removes an unauthenticated
write that could end kept sign-ins early (guide 03 A12 item 3). Recommendation: delete.

**D14. Stable channel.** Leave `stable` empty until 2.0.0 has been tried on a unit, or point it at
v1.0.1 now (`todo.md:52-55`). Recommendation (guide 14): leave it empty until the on-device test passes.

### 9.3 Can wait

| # | Question | Options and cost | Who raised it | Recommendation |
|---|---|---|---|---|
| D15 | Home screen layout with four cards | Keep the grid (3 + 1 on a desktop, 2 x 2 on a tablet) or choose 2 or 4 columns, bigger cards, Continue higher | 10 §12 item 1 | Ship as deleted; redesign later |
| D16 | Search "Open <page>" shortcuts (`pageShortcuts`) | Keep or drop | 10 §12 item 2 | Keep (cheap) |
| D17 | Audiobooks | Release-note advice only (C 05-2), or new Music features (speed, sleep timer, per-file resume) | 05 §12 item 5 | Release note now |
| D18 | Screenshots and photos | Retake the card-tools screenshots (deleted by S26); retake README photos and screenshots and the original project's photos (`todo.md:118-120`, root `Nomad*.png`); five kept card-tools screenshots still say "Nomad Card Tools" | 15 §12 item 6, 16 §8.2, C3 M3 | `todo.md` items |
| D19 | Admin card "Community & sharing" name | "Sharing", "Sharing and TV" | 03 A12 Q4, 10 §12 item 7 | Rename to "Sharing and TV" |
| D20 | Gallery per-page downloads | Add `'gallery'` to `DL_PAGES` (the firmware already honours it) | 10 §12 item 6 | Add |
| D21 | Toolkit (timers, converter...) disappears with Games | Keep somewhere or drop | 04 §12 | Drop |
| D22 | `filebrowser.html` (only reachable by `/filebrowser`) | Keep or drop | 06 §12 Q4 | Keep |
| D23 | `optimize_images.py` (a shim nothing imports) | Delete or keep | 15 §12 item 8 | Keep for now |
| D24 | `rmdir` empty interface folders after removes | Guide 14 §4.4 optional code | 14 §12 Q3 | Skip |
| D25 | Firmware sweep of `/Games` sample files (G-2) | Firmware deletes the 27 sample names | 04 §12 | No (release notes) |
| D26 | Release notes point owners at deleting sample content | `/Maps/dc`, the sample `.zim`, `/Games` | 14 §12 Q5 | Yes |
| D27 | `.mjs` (and `.wasm`) MIME lines | `.mjs` serves nothing after Maps (`.ino:6416`, `:6439`, `:6533`); harmless either way | 12 §12 Q5; A; D | Delete `.mjs`; leave `.wasm` |
| D28 | `admin.html:994` "A guest network is still the better choice" | Reword to match the new docs (main network, AP isolation off); no guide edits it | C3 M4 | Reword in this release |
| D29 | WiFi-Mode behaviour on the router: "Connected Users", the usage peak and `/api/status` users count hotspot clients only (read 0); DLNA in WiFi Mode is off by default (`dlnaSta`); holding the button during the router wait disables auto-reconnect; safe mode level 2 forces the hotspot | Out of scope ("list, don't fix"); `todo.md` items | 09 §12 item 6, C3 §2, FE §4 | `todo.md`; consider `dlnaSta` on by default in a later release |
| D30 | Status screen: a distinct "Old sections" kind, legend layout | Fold into Other (settled, S8) or add a kind | 09 §12, 13 §12 item 5 | Fold |
| D31 | Security-docs note for the 6.4 record (card tools) | Dated one-line note (guide 16 §6) or leave | 15 §12 item 7 | Note |

### 9.4 Already settled (do not re-ask)

`/api/menu` (S2); the 512 limit and one release (S7); the Usage format (S3); the indexer skip for
old folders (S5; guides 06 Q1/Q2, 08 A12, 12 Q3); `build_index.py` `SKIP_FOLDERS` (S10); `/Archive`
skip kept (guide 02 D1); `CardSpace` deleted (guide 15); status kinds regenerated, not hand-edited
(guides 07 Q3, 13); OPDS dropped (guide 05 Q6, no UI and a broken comic link); bookmarks/notes kept
(Movies and Shows use `nomad-marks.js`); admin file browser kept; visitor uploads kept for Gallery
only; `placeholder.jpg` deleted (S21); `.epub`/`.pdf` MIME kept (S12); visitors cannot read old
chat or whiteboard data (S13, FE).

## 10. The end state, as checkable statements

Assumes D1 = remove Watch Together and D9 = delete `jquery.min.js`; the adjustments for the other
answers are in brackets. Run from the repository root on the final commit.

### Files

1. These do not exist (`git ls-files <path>` prints nothing):
   `SD_Card_Template/{Maps,Archive,Games,EmulatorJS,Books,Files,Cookbook,Workshop}/`,
   `SD_Card_Template/assets/{maps,leaflet}/`, the 15 removed root pages, `SD_Card_Template/zim-sw.js`,
   `SD_Card_Template/placeholder.jpg`, the 24 removed top-level assets (including
   `assets/jquery.min.js`, `assets/unzipit.min.js`, `assets/nomad-zim.js`, `assets/fzstd.min.js`),
   `firmware/JcorpNomadProject/{NomadChat.h,NomadParty.h,NomadZimCore.h,NomadZimServe.h}`,
   `firmware/JcorpNomadProject/src/{xz,zstd}/`, `tools/zimtest/`, the eight removed
   `tools/screen/icons/k-*.svg`, `tools/pagetest/{links_test.mjs,check_pages.py,epub_guard_test.mjs,reader_csp_test.mjs,zim_isolation_test.mjs,zim_app_bridge_test.mjs,games_cores_test.mjs}`,
   `tools/card-tools/tests/{test_card_path.py,test_map_packs.py,test_translate_pins.py,indexer_test.js}`.
   [Watch Together kept: `watch.html` and `NomadParty.h` exist.]
2. Tracked-file counts (E 2.1, assuming the disputed ten are deleted as settled):
   `git ls-files SD_Card_Template | wc -l` = **78** (25 root files, 8 in `assets/`, 45 sample media);
   `git ls-files firmware | wc -l` = **95**; `git ls-files tools/card-tools | wc -l` = **31**
   (A2 W1, with guide 15's new test); `git ls-files tools/screen | wc -l` = **20**;
   `git ls-files tools/pagetest | wc -l` = **10** plus the new page tests; whole repository =
   **354** plus every file this job adds (the new tests of S1, S15, guide 14 §9 checks 6 and 7, the
   release fixture `tools/release/fixtures/ui-paths-1.0.1.txt`). [+1 each for `watch.html` and
   `NomadParty.h` if Watch Together is kept; +1 for `jquery.min.js` if kept.]
3. `ls SD_Card_Template/assets` lists exactly `nomad-cast.js nomad-crypto.js nomad-files.js
   nomad-marks.js nomad-qr.js plyr.css plyr.min.js plyr.svg`.

### Lists and counts

4. `tools/ui-removed.txt` has **888** non-comment lines, no duplicates, each passing `path_problem()`,
   none matching a shipped file (section 6's checks). [887 if Watch Together or `jquery.min.js` is kept.]
5. The 2.0.0 list built with `--previous` (the v1.0.1 list) and `--removed tools/ui-removed.txt`
   exits 0 with **888 removes** and about **33 files** (32 by C's count; E's model had 33; guide 14's
   34 predates guide 10's deletions). Every `f` path of the v1.0.1 list is either shipped or removed
   (guide 14 §9 check 2). The same build with `--min-firmware 1.0.1` exits 2.
6. `grep -n 'NOMAD_UI_MAX_REMOVES = ' firmware/JcorpNomadProject/NomadUiManifest.h` shows 2048;
   `grep -n '^MAX_REMOVES = ' tools/ui-manifest.py` shows 2048;
   `grep -n NOMAD_FW_VERSION firmware/JcorpNomadProject/NomadUpdateConfig.h` shows `"2.0.0"` (D3).
7. `unzip -l SD_Card_Template/Travel-Card-Tools.zip` lists **26** entries (A2: 26 after the README
   rewrite, 280,282 bytes); `bash tools/card-tools/check-zip.sh` passes.
8. `nomad-tools.py` has exactly **7** menu jobs: Add media, Check the card, Pictures, Fix videos,
   Subtitles, Rebuild the media index, Format a card (A2 W2).
9. `requirements.lock` holds Pillow only; its sha256 is
   `7276e47ef887bfb21958b311053f5a893dba59e0f4a75bbd4f00d60795663fbb` (A B3).
10. `kMenuPages` and `kMenuPageNames` have 4 entries each (movies, shows, music, gallery);
    `STATUS_SEGS` is 5 with `static_assert(STATUS_SEGS == SK_COUNT)`; `kLoopSteps` has `"-"` in slots
    15 and 16 and `LOOP_AT(17)` is unchanged.
11. `.ino:5851` reads `{ "/Shows", "/Music", "/Movies", "/Gallery", "/", NULL }` and
    `build_index.py` `BUCKETS` is `["/Shows", "/Music", "/Movies", "/Gallery", "/"]`;
    `test_index_buckets_match_the_firmware` passes. `SKIP_FOLDERS` is byte-identical to the baseline.

### Firmware behaviour (greps and host tests)

12. `grep -nE 'menuFeaturesRefresh|nomadMenuTick|g_menuLock|menuDirHas|MENU_ANY' firmware/JcorpNomadProject/JcorpNomadProject.ino`
    prints nothing; `grep -c '"/api/menu"'` on the same file prints 1; `grep -n 'startsWith("/api/")'`
    prints the JSON 404 line in `onNotFound`.
13. `git grep -nE 'nomadExtOf|nomadVisitorSaveMax|isCommunityPath|nomadIsWhiteboardLayer|nomadIsRecipe|gzSibling|nomadZimPart|NomadList' -- firmware SD_Card_Template tools`
    prints nothing outside the vendored v1.0.1 fixtures of the old-page tests (section 7).
14. `git grep -n -E '/api/(maps-list|archive-list|zimserve|chat|party/|games-list|mp/|clock)|/zimview/|/opds/' -- firmware SD_Card_Template tools/card-tools`
    prints nothing outside the section 7 allowlist (the old-page test fixtures).
15. `git grep -n emulatorjs -- firmware/JcorpNomadProject/NomadGuard.h tools/ui-manifest.py` prints the
    two interface-path lines, and the uitest vector "a removal under /EmulatorJS" passes.
16. The removed-page cases in guardtest pass (FE: 43): each of the 15 pages, `/zim-sw.js` and
    `/Games/**` HTML, in any case and odd spelling (`/MAPS.HTML`, `//maps.html`, `/maps.html.`),
    gets `302 Location: /menu`; `/movies.html` and the other kept pages do not. The 7 retired-state
    cases pass: a visitor gets 404 for `/.chat/log.jsonl` by URL, `/media?file=` and
    `/listfiles?dir=/.chat`; the admin does not.
17. The old-home-page test (`old_menu_test.mjs`, guide 14 §9 check 7 as rewritten by S9) shows exactly
    Movies, Shows, Music, Gallery with the v1.0.1 `menu.html`, a warm tile cache and every page
    switched on. FE's `oldcardtest` (11/0, in `reviews/firmware-trial/new-tests/`) is the model; its control without
    the shims shows Books, Chat, Cookbook, Files, Workshop.
18. The 1.0.1 admin-page test (S15) signs in and installs a list with more than 512 removes.
19. The removedtest (guide 14 §9 check 6) passes, with section 7 as its exceptions.

### Suites (expected counts where a review measured them)

| Suite | Baseline | Expected after | Source |
|---|---|---|---|
| `tools/guardtest/run.sh` | 384 | FE's end state **369** (guide 13's 319 + 43 retired-page + 7 retired-state cases); more if the 04/06/08 regression cases of S6 are added | D, B 1f, FE §1 |
| `tools/uitest/run.sh` | 79 | **84** (new vectors: 513, 886, 2048 removes ok; 2049 `format`; a remove under `/EmulatorJS` ok); golden "about 33 files, 0 removals" once the template is trimmed (FE's firmware-only tree still shows 919) | FE §1; guide 14 §8.3 |
| new `usagetest` (FE) | — | **10/0** (real 1.0.1 and 2.0.0 `NomadUsage.h` lines, both directions); adopt it from `reviews/firmware-trial/new-tests/` | FE §1 |
| new `oldcardtest` (FE) | — | **11/0** | FE §1 |
| `tools/fwtest/run.sh` | 329 | 329 | D trial C |
| `tools/test_nomadfw.py` | 18 | 18 | guide 14 §8.5 |
| `tools/build/test-plan.sh` | 28 | 28 | guide 14 §8.5 |
| `tools/authtest/run.sh` | 30 | 30 | D trial C |
| `tools/setuptest/run.sh` | 39 + 16 + 11 | 39 + 16 + 11 | D trial C; C2 §5 |
| `tools/casttest/run.sh` | 81,413 (+20 msgs, +16 TLS) | same | D trial C |
| `tools/webtest/run.sh` | 55 + empty-handler grep | 55 + grep (+ the refusal test if it lives here) | D trial C |
| `tools/updatecfg/check.sh` | passes | passes, no "card tools: map packs" section | D trial C; guide 14 |
| `tools/release/run.sh` | channels + 36 + 11 | passes with G10 in place, plus guide 14 §9 checks 1, 2, 3, 5 (counts not measured) | guide 14 §8.3 |
| `tools/card-tools/run.sh` | check-zip 72; indexer 10; unittest 29 | check-zip 26; no indexer step; unittest **7** | A2 W1 |
| `tools/pagetest/run.sh` | 11 suites | admin_session **15**, visitor_writes **12**, ui_update **14**, cast_ui **33**, plus the old-home-page and 1.0.1-admin tests (counts not yet measured) | C2 §5; B check 9 |
| `tools/zimtest` | 107 + mutate | gone, and gone from `firmware.yml:82` | guide 14 |
| `tools/build.sh --board all` | 2,355,275-byte sketch, 142,864 B globals, both boards | **both boards** build; sketch well under 2,355,275 and 3,145,728 (trial C, guides 11-13 only: 2,183,647 B / 137,664 B globals; FE's end state with every settled decision: **2,185,627 B / 137,664 B on both s3-usba and s3-usbc**, 69.5 % of the slot, 169,648 B under the baseline; both images pass `nomadfw.py info` (digest ok); RTC_NOINIT variables at the same addresses as the baseline) | D Item 5b; FE §1 |

Size note: byte counts reproduce only from a committed tree and a fresh build directory; a dirty
tree or a reused object cache adds 16 bytes (D Item 5).

### Words

20. Guide 10 §10 item 1, as rewritten in section 4 (case-sensitive `Maps`, stems outside `\b`, `.map(`
    excluded), prints nothing over the kept template files except the section 7 entries.
21. Guide 16 §11's forbidden-word grep, as corrected in section 4 (THIRD-PARTY, `*.stl`, the two
    `archive` lines excluded; `todo.md` scanned), prints nothing outside section 7.

### What is missing to make this list complete

- The exact guardtest count depends on which regression cases from 04/06/08 are kept; only the
  firmware engineer's interim 362 exists. Record the final number in guide 14's table.
- The exact signed-list file count (32 or 33) was never measured on the final template. Generate it.
- Pass counts for the new page tests (old home page, 1.0.1 admin page) and the new release checks
  were not measured by any review.
- Sceptic E's sections 2.5 to 2.7 were never written; this section and section 9 stand in for 2.5
  and 2.7, and section 2 for 2.6.
- shellcheck was not run by anyone (not installed). CI's reproduce, interface, draft-release and
  publish jobs were not run.
- Hardware-only (FE §5): the 887-file remove time on a real card, FAT32 and exFAT (E estimates half a
  minute to a minute), whether the journal write's single lock hold stalls a playing film, recovery
  time after a power cut, `.nomad-old` debris on exFAT, free internal heap at the check, the PSRAM
  layout under four films and Play on TV, and how field browsers (Safari's cached pages) take the
  302 and the JSON 404. FE §6 is the on-device acceptance script (steps A1-A13); its "34 replaced or
  added, ~886 removed" in A4 are guide 14's model numbers: expect about 33 files and 887 removes on a
  v1.0.1 card (the zip line is not on such a card).
