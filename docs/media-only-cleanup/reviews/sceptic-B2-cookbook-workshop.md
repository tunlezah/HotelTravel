# Sceptic B2: guide 08 (Cookbook, Workshop)

Reviewer baseline: commit `ecaa43cd209c3cfedd163482529b4a0f952d3acd` (nothing under `firmware/`, `SD_Card_Template/`, `tools/` has changed since).
Method: `reviews/00-sceptic-brief.md`, all eight steps, for the one guide that sceptic B did not reach.
Input taken as settled and not redone: `reviews/sceptic-B-chat-games-files-cookbook.md` Part 1 (the four guides' guard edits applied together, checks 1 to 9) and `reviews/sceptic-D-firmware.md` Part 3 (the adjudications).
Private copies, scripts and outputs: `/tmp/claude-0/-home-user-travel/0e8f1b1d-e67c-5d5a-a860-4bf3e8a5e6de/scratchpad/sceptics/B2` (`blind/` = my search, run before I opened the guide; `tree/` = baseline; `work/apply.py` applies Module A, B or both literally; `work/tA`, `tB`, `tAB` = the three results; `work/sample25.txt` = the citation sample). Nothing in the repository was changed except this file.

**STATUS: COMPLETE.**

---

## 08-cookbook-and-workshop.md

Verdict: **FAIL**

Why FAIL and not PASS WITH GAPS. Followed as written, the firmware edits take `/cookbook.html` and `/workshop.html` out of `pageIndexForFile` and `kPageRoutes` and nothing replaces them. The interface update can only arrive after the firmware update (`minfw`), so on every v1.0.x card the old pages are served for a while, from the card's root, trusted, and **without the "turned off" answer** they give today because the template hides both. The removed sections become more reachable than they are now. The guide also says the module's guard edit can land in any order with guides 04 and 06. It cannot, and the build breaks.

The good news, measured: each module is independent of the other. Module A alone, Module B alone, and both together all pass every host suite that does not need a board (table under "Module independence"). The citations are accurate: 0 wrong in a sample of 25. The card-tools edits are exact.

### How the work was done

1. **Blind search** (`blind/all.hits`, `blind/extra.hits`, `blind/all.files`). I ran `rg -i --hidden` over the baseline copy for `cookbook|recipe|ingredient|nomadIsRecipe|workshop|\bstl\b|\.stl|3mf|\.obj\b|\bobj\b|gcode|g-code|nomad-?model|NomadList|three\.?js|STLLoader|slicer|\bcook\b|kitchen|\bmodels?\b`, with a second pass for `cooklang|\.cook\b|k-cookbook|k-workshop|SK_COOK|SK_WORK|COOKBOOK|WORKSHOP`. I also ran `git ls-files` for `cook|recipe|workshop|model|*.stl|*.3mf|*.obj|gcode` and `unzip -l` on the card-tools zip. That gave 786 + 174 hits in 76 files.
2. **Diff by script.** `work/08.cites.json` comes from sceptic B's `cites.py`: 809 citations and 86 paths. Hits in files that survive the cleanup and lie more than 6 lines from any citation were each read and judged. They are listed under Misses, or dismissed in the "noise" note.
3. **Citations.** Seed **20261130**: 25 drawn from the guide's 257 explicit `file:line` citations (`sceptic B/work/diff/sample.py`).
4. **Deletions.** For every DELETE, I searched for references from kept files. For `NomadList`, I checked every page and script in the template.
5. **Edits.** `work/apply.py` applies every edit in A4, A8, B4 and B8 literally (template, firmware, status screen, card tools, tests, deleted files). It does not apply the comment and doc rewording. On each copy I ran guardtest, uitest, the three page tests, `node --check` on every inline script of `menu.html` and on `admin.js`, `py_compile`, the card-tools unit tests, `pictures.py --help/--check`, and `build-zip.sh` + `check-zip.sh` in a git-initialised copy. I read the `.ino` and `NomadStatus.cpp` diffs line by line (no `arduino-cli` here).
6. **Proofs.** I ran all eight commands on today's tree and again on `tA` and `tAB`.
7. **Field behaviour.** I traced the request path in `.ino` (routes `7334-7373`, `onNotFound` `7376-7455`, `sendSdFile` `6460-6464`, `uiConfigBuild` `2566-2591`, `refreshUiFlags`) and in `menu.html` (`1413-1529`).

Noise dismissed after reading:
- `\bobj\b` hits in `NomadCastCore.h`, `casttest`, `fake_receiver.py`, `NomadStatus.cpp` (`lv_obj`), `menu.html:584-682` (a variable called `obj`) and `preview/build.sh` (an `obj/` folder).
- `model` meaning the disk (`cards.py`, `format_card.py`), the Chromecast (`NomadCast*.h`, `nomad-cast.js`, `cast_ui_test.mjs`, `play-on-tv.md`), the board (`INSTALL.md:82`, `flash.html:31`), the chip (`NomadSupport.h:293`) or the translation models.
- `case/*.stl` with its mentions in `todo.md:139-140`, `todo-plan.md:355-375` and `LICENSING.md:9, 104`. That is the enclosure, and the guide rightly keeps it (B3).
- The `nomad_status_icons.c` hits are covered by the guide's REGENERATE rows. The parser missed the range.

### Misses

**M1. BLOCKER: the firmware-side refusal of the removed page files is missing** (A6, A7, B6, B7; settled in sceptic D Part 3, item "removed pages become reachable").
- Today, `/cookbook.html` and `/workshop.html` on a default card answer **403 "turned off"**. The template hides both (`SD_Card_Template/.system-ui.json:1`), and `sendSdFile` checks `pageIndexForFile` (`.ino:6462-6464`).
- After A4.6 and B4.4, `pageIndexForFile` returns -1 for both (the pairs at `.ino:2530-2531` are gone), and the routes at `.ino:7356-7357` are gone too.
- So `GET /cookbook.html` reaches `onNotFound`. The URL has a dot, so it takes the file branch (`.ino:7411`), and `getMimeType` gives `text/html`. `nomadDocNeedsSandbox` returns false for a root file (`NomadGuard.h:416`), so the page is sent as a trusted page with no sandbox.
- What the old page then does on the new firmware, traced:
  - It lists recipes through the old `NomadList`: `/api/index?path=/Cookbook`, else `/listfiles?dir=/Cookbook`. `/listfiles` asks for no sign-in (`.ino:3947-4019`).
  - It reads each recipe with a plain GET (`.ino:7411`).
  - It shows the New, Edit and Delete buttons to visitors whenever the uploads master switch is on. `canUpload(cfg,'cookbook')` (`nomad-utils.js:512-515`) looks for `'cookbook'` in `ulOff`, and the firmware has just dropped that entry because `pageBit("cookbook")` is 0 (`.ino:2582-2585`).
  - A visitor's save or delete then fails with a raw "the device answered 401" (`cookbook.html:1425`, `:1468`). The guard refuses with `NW_ADMIN`, as confirmed in sceptic B check 1e. A signed-in admin can still save and delete.
  - `workshop.html` works in full, 3D preview included: `/media?file=/Workshop/x.stl` goes to `handleRangeRequest`.
- The guide's only sentence on this is A6: "`/cookbook.html` (has a dot) goes to `sendSdFile`, which answers 404 once the file is gone". That is true only after the interface update. It does not cover the window that every unit passes through, or the permanent state of a card whose owner never runs the interface update.
- Fix: in the same commit as A4.6 and B4.4, add `/cookbook.html` and `/workshop.html` to the shared removed-pages table that sceptic D specifies (`if (mime == "text/html" && nomadRemovedPage(filePath)) { request->redirect("/menu"); return; }` in `sendSdFile`), with a test.

**M2. MAJOR: people's recipes and models stay public, and the guide implies they become admin-only** (A7 bullet 2, B7 bullet 2, A12, B12).
- "They stay on the card, reachable through the admin file browser." That is true, but they are also reachable by anyone on the network:
  - `GET /Cookbook/<name>.md` and `GET /Workshop/<name>.stl` go through the file branch (`.ino:7411`) with no sign-in.
  - `GET /media?file=/Workshop/...` goes through `handleRangeRequest`.
  - `GET /listfiles?dir=/Cookbook` (and `dir=/`) lists everything (`.ino:3947-4019`, no `checkAdminAuth`).
- This is no worse than today, but once the section is "removed", an owner will read it as private. The release-notes sentence the guide asks for should say so plainly, and should point at the `/listfiles` sign-in fix that sceptic B check 6 found nobody owns.

**M3. MINOR: `tools/card-tools/README.md:46` is missed.** "Copies films, shows, books, music, photos, games, recipes or 3D models onto the card". Neither A4.9 nor B4.7 touches it. Guide 15 does (`15-card-tools.md:368`). The guide's own proof A10 #4 prints it (checked on `tA`), so the proof would catch it, but the edit list should name it.

**M4. MINOR: `firmware/JcorpNomadProject/JcorpNomadProject.ino:8359` is missed.** The comment "So 404: NomadList falls back to /listfiles" becomes false once `NomadList` goes (see E1). Whoever deletes `NomadList` (guide 10) should reword it. Neither guide lists it.

**M5. MINOR: old `menu.html` search results.**
- On a unit with the new firmware and the old interface, the old search still fetches `/api/index?path=/Cookbook` and `/Workshop` (`menu.html:284`, `651`).
- The stale `/.system-index/Cookbook.index.ndjson` is still served (sceptic D: the index route serves an existing file before the skip test).
- So recipes and models still show in search, and clicking one goes to `/cookbook#open=…`, which is now the landing page (`.ino:7453`).
- Not in A7 or B7. M1's redirect does not cover it, because `/cookbook` has no dot. It goes away with the interface update. Say so.

**M6. MINOR: the admin file browser still edits `.cook` as text** (`SD_Card_Template/assets/nomad-files.js:59`, `TEXT = /\.(…|md|markdown|…|cook|…)$/i`).
- Keeping it is defensible, because leftover recipes in `/Cookbook` remain editable by the admin. But the guide never mentions the line, and the A10 #3 proof (`\.cook\b`) cannot see it, because there is no dot before `cook` in that regex.
- Decide and say which: keep it on purpose, or remove `cook`.

### Errors

**E1. MAJOR: `NomadList` is not shared** (A3 "Helpers it calls in `nomad-utils.js` (`NomadList`, …) are all used by kept pages"; B3 "`NomadList` … all used by kept pages such as `movies.html`, `gallery.html`").
- `git grep -n NomadList` finds only its definition (`SD_Card_Template/nomad-utils.js:71`), `cookbook.html:716-739`, `workshop.html:361-398`, and the `.ino:8359` comment.
- No kept page or script uses it. Checked: `index.html`, `appleindex.html`, `menu.html`, `movies.html`, `shows.html`, `music.html`, `songs.html`, `playlist.html`, `queue.html`, `gallery.html`, `admin.html`, `admin.js`, `filebrowser.html`, `theme-customization-ui.html`, `assets/nomad-files.js`, `nomad-cast.js`, `nomad-marks.js`, `theme-manager.js`, `theme-boot.js`, `nomad-settings.js`, `nomad-icons.js`.
- It becomes an orphan the moment **both** modules are done. With only one module done it is still used.
- Guide 10 gets this right: `10-web-shell.md:67` lists it as an orphan, and `:277-278` says "Lines 67-131: delete `NomadList` whole" (checked: the comment is `67-70`, the object `71-131`, and `132` is blank).
- The coordinator's brief said guide 08 removes it. **It does not.** It names `NomadList` only to call it kept. Pass E got it wrong.
- Fix: in A3/B3 say "`NomadList` (`nomad-utils.js:67-131`) is used only by `cookbook.html` and `workshop.html`. When both modules are done, delete it (guide 10 §4.2 step 1 owns the edit) and reword `.ino:8359`."

**E2. BLOCKER: "the order between those and this module does not matter, the three branches are independent"** (A4.5, last paragraph; A11 step 2 "Independent of guides 04/06").
- Measured by sceptic B (check 1b), and the measurement still stands: 08's `NomadGuard.h` diff and guide 04's collide in all 24 orders.
  - C1, `:393-398`: each "after" keeps the other's arm, so the build fails with `'nomadIsWhiteboardLayer' was not declared` or `'nomadIsRecipe' was not declared`.
  - C2, `:360-364`: after 04 and 08, `nomadVisitorSaveMax(const String &c) { return 0; }` fails `-Werror=unused-parameter` in guardtest **and** uitest.
  - C3: the caps line.
- Taken alone, the module is fine: `tA` gives **guardtest 384 passed, 0 failed** and **uitest 79 passed, 0 failed**, as the guide says.
- The independence claim is wrong only against the other guides. The guide must withdraw it and point at the adopted edit (next item).

**E3. MAJOR: "Old menu + new firmware … asks `/api/menu` for `cookbook`, gets nothing, marks it unknown and retries up to 5 times. Harmless."** (A7, repeated in B7.)
- `fold()` (`menu.html:1507-1514`) keeps the value the phone cached in `localStorage` `nomadMenuTiles.v1` when the answer is `null`: `if (!(k in st)) st[k] = false`.
- A phone that showed the Cookbook or Workshop card before the update **keeps showing it**. The Workshop card is a main card (`menu.html:245`), not one inside More. `/cookbook` and `/workshop` no longer have a route, so the card opens the landing page (`.ino:7453`).
- The stale card is hidden only where the admin hid the page: `hiddenPages` keeps the string (`.ino:2569-2573`), and the old menu checks `isPageHidden`.
- Fix: as settled, keep `/api/menu` answering a constant `false` for all six keys. See C3.

**E4. MINOR: wrong line numbers outside the sample.**
- A6 "`:6481`" for the 404 in `sendSdFile`: the 404 is at `.ino:6477`, and `6481` is the ETag line.
- B4.1 step 14 "`:1474` ('all six')": `1474` is `return TILE_KEYS.map(…)`. The comment "the firmware's one answer for all six" is at `menu.html:1465`.
- A4.1 step 15 gives `probeDirBucket` as `:438-447` and B4.1 step 14 as `:437-447`. Both are fine, because `437` is blank.

**E5. MINOR: "Needs Playwright (not run here: SKIP)"** (A8, §13 UNVERIFIED). Playwright is installed (`/opt/node-tools/node_modules`). The edited `visitor_writes_test.mjs` gives **21 passed, 0 failed** with Module A (`tA`, `tAB`) and 22 with B alone.

### Unsafe edits

The ten riskiest, each read against the file and applied in `work/tA`, `tB` and `tAB`:

| # | Edit | Result |
|---|---|---|
| 1 | `NomadGuard.h` A4.5 diff | Alone it works: before-text found, **384/0** guardtest, **79/0** uitest. With guide 04 it breaks (E2). |
| 2 | `guardtest.cpp` A8 | Alone it works (384). **It does not compile against guide 13's header**, the one sceptic B recommends adopting (check 1f): A8 keeps `:279` `nomadVisitorSaveMax("/cookbook/soup.md") == 0` and `:281`, and guide 13 deletes `nomadVisitorSaveMax`. See C1. |
| 3 | `.ino:2470-2479` `kMenuPages` / `kMenuPageNames` | Aligned in all three copies (diff read). `sendPageOff` indexes `kMenuPageNames[idx]` with the same index. Needs the Usage fix of guide 13 §4.3 in the same commit (C2). |
| 4 | `.ino:4314-4315` `/api/menu` JSON | B-only: moving `+ "}"` onto the `translate` line gives valid C++ and valid JSON (applied). Behaviour contradicts the settled constant answer (C3). |
| 5 | `.ino:5838-5839` `triggerIndexingIfNeeded` | Applied: the condition still closes (`filePath.startsWith("/Games/")) {`). OK. |
| 6 | `.ino:2530-2531` `pageIndexForFile` | Syntactically OK (`{ "/translate.html", "translate" },` then `{ "/chat.html", "chat" } };`). **Unsafe in effect: it removes the hidden-page gate with no replacement (M1).** |
| 7 | `NomadStatus.h:32-34`, `NomadStatus.cpp:31-32, 67, 82-83, 178` | Consistent. `kKinds[SK_COUNT]` and `s_kindColor[SK_COUNT]` are sized by the enum, so a missed entry is a compile error ("too many initializers"), not a silent shift. `STATUS_SEGS` must equal `SK_COUNT` (`.ino:5235`). It also sizes the legend list's height (`NomadStatus.cpp:310`), which is a layout change only. Full build UNVERIFIED (no `arduino-cli`), as the guide says. |
| 8 | `tools/screen/preview/preview.cpp:84-85` | Right for A, B and both. Not built by CI. |
| 9 | `menu.html` A4.1 / B4.1, including `TILE_KEYS` + `runSix` | Every inline script parses (`node --check`, 0 bad) in all three copies. `TILE_KEYS` (`:1413`) and `runSix` (`:1489`, `:1490`) lose the same entries. `probeMenu` (`:1474`) and `fold` (`:1510`) index by `TILE_KEYS`, so they stay in step. Identical end state to guide 10, which deletes the whole mechanism (`10-web-shell.md:221`, `:257`). |
| 10 | Card tools: `media_types.py`, `add_media.py`, `build_index.py`, `pictures.py` | All compile. Unit tests OK. `pictures.py --help` lists `previews,covers,stills,shrink`, and `--check` on a card with `/Cookbook` shows four jobs, no recipe row. `media_types.BUCKETS` and `build_index.BUCKETS/_NESTED` lose the folder. `build-zip.sh` then `check-zip.sh` gives "byte-identical to a rebuild (72 entries)". The zip has to be rebuilt **after** the edits are staged (`cardzip` reads `git ls-files -s`). Worth one sentence in A4.9. |

Also applied: `links_test.mjs` B8 (**18/0**), `check_pages.py` (57/0 unchanged), `visitor_writes_test.mjs` A8 (21/0).

**U1. MAJOR: A4.6 leaves the `/save` visitor branch as dead security code with a reworded comment.** Settled (sceptic D 6f): the visitor branch of `/save` (`.ino:7764-7782`) becomes an explicit 401, in **one commit** with the guard diff, `.ino:6708`, `6710-6728` and guardtest. A11 puts the guard edit (step 2) and the `.ino` edit (step 3) in two commits and only rewords the comment at `7764-7765`.

### Weak proofs

All eight commands print something today, so none is vacuous: P1 4 files, P2 136 lines, P3 9, P4 166, B1 7 files, B2 97, B3 binaries plus 30, B4 10.

**W1. MAJOR: A10 #2 and B10 #2 will print lines that the settled design puts back, and their "allowed" lists do not name them.** After a correct implementation, all of these contain `cookbook` / `workshop`:
- the frozen v1 page order in `NomadUsage.h`. Guide 08 §6.4 itself recommends it. Guide 13 §4.3 writes `kUsagePagesV1[] = { …, "cookbook", "workshop", "chat" }` (`13-*.md:449-450`).
- the removed-pages refusal table (M1).
- the constant `/api/menu` answer (C3).
- guide 15's `RETIRED` tuple in the card tools (`15-card-tools.md:216`).

An implementer told "must print nothing" may "fix" these by deleting a migration table or a security shim. Add them as named exceptions.

**W2. MINOR: B10 #3 prints binary matches for kept files after a perfect removal.** On today's tree and on `tAB` it prints "Binary file … matches" for 19 kept `Music/*.mp3` files (plus Books files that guide 05 deletes). "expected: nothing" is wrong. Add `-I`.

**W3. MINOR: A10 #4 is not clean with Module A alone.** It prints `SD_Card_Template/archive.html:2005` ("recipe ZIMs"), which is guide 02's file. Exclude it, or say "after guide 02".

**W4. MINOR: A10 and B10 run `node tools/pagetest/links_test.mjs` and `python3 -I tools/pagetest/check_pages.py`.** Guides 10 (`:659`, and the table at §8) and 14 (`:749`) delete both files, so the proofs fail with "no such file" once those land (sceptic B check 9). Make them conditional on the file existing.

**W5. MINOR: nothing checks the zip's content directly.** A10 #5 relies on `check-zip.sh`. That is sufficient, because it compares the zip with the folder, but it needs a git checkout (it fails in an archive copy).

### Contradictions with other guides

**C1. BLOCKER (inherited from sceptic B check 1f; guide 08's share): which `NomadGuard.h` / `guardtest.cpp` / `/save` edit is the edit.** Guide 08's A4.5 and A8 are one of five versions.
- Guide 13 prints one whole, built diff that deletes `nomadVisitorSaveMax`.
- Guide 08's A8 keeps two guardtest lines that call it (`:279` "== 0", `:281` "stays"), so A8's file does not compile against guide 13's header.
- Fix: drop A4.5 and A8 as edits and point at guide 13's diff. Keep from A8 only the regression cases that call no removed function: `guest`/`guestOff` on `/Cookbook/Soup.md` = `NW_ADMIN` for every verb, `pageIs(…, nullptr)`, and `admin(…, NV_DELETE) == NW_OK`.

**C2. MAJOR: §6.4 offers three Usage options "(owner decides)".** Settled: guide 13 §4.3 (keyed by name, a frozen v1 order, one owner). Replace §6.4 with a pointer, and make A11 step 3 / B11 step 2 depend on it.

**C3. MAJOR: `/api/menu`.** A4.6 (`:4314`) and B4.4 (`:4315`) delete the keys. Settled (sceptic D 6a): keep the route answering a constant `false` for all six keys. Guides 11 and 14 agree. The keyless answer leaves cached tiles on old menus (E3). Guide 08 should say "the `cookbook`/`workshop` keys stay, constant `false`, as part of the shared `/api/menu` edit (guide 11)". It should also drop "`MENU_ANY` stays harmless", because that code goes with the shared edit.

**C4. MAJOR: the indexer.** A12 recommends **not** adding `/Cookbook` to `shouldSkipIndexingPath` (`.ino:874-878`). Settled: the removed folders are added, together with `/Books` and `/Files`. Guide 15 (`:237`) also ties `build_index.py`'s bucket list to the firmware list "in the same commit".

**C5. MAJOR: `NomadList`.** Guide 08 keeps it as shared (E1). Guide 10 deletes it.

**C6. MINOR: card-tools screenshots.** Guide 08 says retake or accept stale (`10`, `20`, `40`, `61`). Guide 15 DELETEs them (`15-card-tools.md:61, 63, 67, 71`). Pick guide 15's.

**C7. MINOR: `pictures.py` docstring.** Both guides rewrite line 6, with different "before" assumptions:
- 08: "first three … last one overwrites".
- 15: "first two … last one overwrites".

Both also edit `:19-21`. Every other `pictures.py` line in guide 08 matches the file and matches guide 15 §4.6 (`65-67`, `77-78`, `581-583`, `665`, `703-704`, `761-762`, `786-788`). Guide 15's text is the end state, so 08 should defer to it.

**C8. MINOR: `assets/unzipit.min.js`.** Both 06 and 08 land, so it goes (sceptic B check 7). B2/B7 should stop calling it conditional and name who deletes it.

### Module independence (task item 6)

Measured, each module applied alone to a fresh baseline copy:

| Suite | Module A only (`tA`) | Module B only (`tB`) | A + B (`tAB`) |
|---|---|---|---|
| `tools/guardtest/run.sh` | 384 / 0 | 384 / 0 | 384 / 0 |
| `tools/uitest/run.sh` | 79 / 0 (golden 918 files) | not run (B does not touch `NomadGuard.h`) | 79 / 0 (916 files) |
| `node tools/pagetest/links_test.mjs` | 40 / 0 | 18 / 0 | 18 / 0 |
| `python3 -I tools/pagetest/check_pages.py` | 57 / 0 | 57 / 0 | 57 / 0 |
| `node tools/pagetest/visitor_writes_test.mjs` | 21 / 0 | 22 / 0 | 21 / 0 |
| `menu.html` inline scripts, `admin.js` (`node --check`) | OK | OK | OK |
| card tools: `py_compile`, `unittest discover -s tests` | OK | OK | OK |
| `build-zip.sh` then `check-zip.sh` (git copy) | OK, 72 entries | OK, 72 entries | not run |

So Module A and Module B really are independent of each other. They are **not** independent of guides 04 and 13 (E2, C1), and their firmware halves must ship with the shared Usage fix, the `/api/menu` constant and the removed-pages refusal.

### Citation check

- Sample: 25 of 257 explicit `file:line` citations, seed **20261130** (`work/sample25.txt`). **Wrong: 0.**
- Out of sample, found while checking edits: 2 wrong (E4: `.ino:6481` should be `6477`, `menu.html:1474` should be `1465`).
- Every `menu.html` line in A4.1 and B4.1 (38 lines) was read: all right except `1474`.
- No need to double the sample.

### Brief compliance

- All thirteen headings are present for each module (A1-A12, B1-B12, shared §6.4, §7, §13).
- UNVERIFIED items are listed honestly.
- The search log is plausible and the term list is wide.
- The field section (A7/B7) answers settings, storage and the 512 budget. It does not answer the one question that matters (M1, E3, M2).
- Firmware impact lists routes, globals, card files and settings keys, but misses the hidden-page gate that `pageIndexForFile` provides.

### What the author must fix

1. **BLOCKER.** Require the firmware-side refusal of `/cookbook.html` and `/workshop.html` (the shared removed-pages table in `sendSdFile`), in the same commit as A4.6/B4.4 (M1). Rewrite A6/A7/B6/B7 to describe the new-firmware, old-interface window.
2. **BLOCKER.** Withdraw "the three branches are independent". Replace A4.5 and A8 with a pointer to guide 13's `NomadGuard.h`/`guardtest.cpp` diff, keeping only regression cases that call no removed function. Drop the two `nomadVisitorSaveMax` lines (E2, C1).
3. **MAJOR.** `/save`: the visitor branch `.ino:7764-7782` becomes an explicit 401, in one commit with the guard edit, `.ino:6708`, `6710-6728` and guardtest. Merge A11 steps 2 and 3 (U1).
4. **MAJOR.** `/api/menu`: do not delete the `cookbook`/`workshop` keys. They become constant `false` in the shared edit. Correct A7/B7's "Harmless" (E3, C3).
5. **MAJOR.** §6.4: point at guide 13 §4.3 instead of offering three options (C2).
6. **MAJOR.** A12: add `/Cookbook` and `/Workshop` to `shouldSkipIndexingPath`, with the `build_index.py` change in the same commit (C4).
7. **MAJOR.** A3/B3: `NomadList` is used only by these two pages. Say it is deleted when both modules are done (guide 10 §4.2 step 1), with the `.ino:8359` comment (E1, M4, C5).
8. **MAJOR.** A7/B7/A12/B12: say plainly that leftover `/Cookbook` and `/Workshop` files stay readable and listable by anyone, and link the unowned `/listfiles` sign-in fix (M2).
9. **MAJOR.** A10/B10 `git grep`: add the settled exceptions (frozen `kUsagePagesV1`, the removed-pages table, the `/api/menu` constant, guide 15's `RETIRED`) (W1).
10. **MINOR.**
    - Add `tools/card-tools/README.md:46` (M3).
    - Mention the old search results (M5).
    - Decide `cook` in `nomad-files.js:59` (M6).
    - Fix `:6481` and `:1474` (E4).
    - Record the Playwright run (E5).
    - Add `-I` to B10 #3 (W2).
    - Exclude `archive.html` from A10 #4 (W3).
    - Make the pagetest proofs conditional (W4).
    - Follow guide 15 for the screenshots and the `pictures.py` docstring (C6, C7).
    - Name the `unzipit.min.js` owner (C8).
    - Say that the zip is rebuilt after staging.

---

## Summary table

| Guide | Verdict | BLOCKER | MAJOR | MINOR |
|---|---|---|---|---|
| 08-cookbook-and-workshop.md | **FAIL** | 3 (M1, E2, C1) | 9 (M2, E1, E3, U1, W1, C2, C3, C4, C5) | 13 (M3, M4, M5, M6, E4, E5, W2, W3, W4, W5, C6, C7, C8) |

The five to fix first:
1. M1: the firmware refusal of the removed page files. Without it the update un-hides both pages on every default card.
2. E2/C1: one `NomadGuard.h`/`guardtest.cpp` edit (guide 13's), not this guide's piecewise diff. As written, 04 + 08 do not build.
3. C3/E3: `/api/menu` keys stay as constant `false`, or old phones keep a dead Workshop card.
4. U1: the `/save` visitor branch becomes an explicit 401, in one commit with the guard edit.
5. C2/C4: the Usage format (guide 13 §4.3) and `shouldSkipIndexingPath` for the leftover folders, as settled.
