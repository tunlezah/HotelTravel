# Sceptic A2: Card tools (guide 15)

Reviewer: sceptic A2, finishing the guide sceptic A ran out of budget for. Guide audited:
`sections/15-card-tools.md`. Method: `reviews/00-sceptic-brief.md`. Baseline for every `path:line`:
commit `ecaa43cd209c3cfedd163482529b4a0f952d3acd`.

Inputs taken as given (not redone): sceptic A's batch checks B2 (cardzip.py needs the two ZIM template
assets), B3 (requirements lock: Pillow-only lock is byte-identical to `uv` output, sha256 matches the
guide) and the card-tools verdict reconciliation in `reviews/sceptic-A-maps-zim-translate-cardtools.md`.

Scratch dir: `/tmp/claude-0/-home-user-travel/0e8f1b1d-e67c-5d5a-a860-4bf3e8a5e6de/scratchpad/sceptics/A2`

Status: complete. Working notes W1-W5 first, then the verdict in the brief's format.

## Working notes (evidence, written as the checks ran)

### W1. End-state trial (task item 1)

Private copy `A2/tree` (`git archive HEAD`, then `git init` + one commit so `cardzip.py`'s
`git ls-files` works). Baseline in `A2/base`: `run.sh` OK, 29 tests.

Applied exactly as written, in the guide's order (section 4 preamble, Appendix C's own run line):
1. `python3 -I appendix_c.py tools/card-tools` (Appendix C extracted byte-for-byte from the guide
   by script into `A2/work/appendix_c.py`): "main edits applied / follow-ups applied", exit 0. Every
   `sub()` matched exactly once, so every "current code" quote in the script is right.
2. The five `git rm` lines of section 3: all succeeded; 31 tracked files left in
   `tools/card-tools/`, exactly the guide's count and list.
3. Appendix D copied to `tests/test_media_sections.py`, `git add`.
4. 4.17: `tools/updatecfg/check.sh:136-144` deleted; `bash -n` OK (leaves two blank lines, cosmetic).
5. `build-zip.sh` -> 284,148 bytes, 26 entries (the guide's number, before the README rewrite).
   `check-zip.sh` -> OK, 26 entries.
6. `run.sh` -> zip check OK; `Ran 7 tests`, `FAILED (failures=1)`:
   `test_index_buckets_match_the_firmware`, PC list of 5 vs firmware list of 10. **Reproduced
   exactly as Appendix E shows.** `run.sh` exits non-zero, so CI host-tests (`firmware.yml:82`)
   would be red for that commit.

Variants:
- `A2/treefw`: same tree plus `.ino:5851` set to the settled firmware end state
  `{ "/Shows", "/Music", "/Movies", "/Gallery", "/", NULL }`: `Ran 7 tests ... OK`. The test's regex
  copes with the trailing `NULL`.
- `A2/treehold`: same tree but `build_index.py` left at baseline (section 11 step 3, "hold 4.5"):
  `Ran 7 tests ... OK` with the firmware unchanged. So section 11's order gives a green commit; the
  section 4 preamble ("do the edits in 4.1 to 4.13 ... in one commit") and Appendix C (which
  applies 4.5 unconditionally, lines "---- 4.5 build_index.py (assumes guides 04/05/06/08 ...)")
  give a red one.
- pyflakes on the edited tree: exactly the four older warnings the guide lists, nothing new.

### W2. Kept tools as a user runs them (task item 2)

- Every kept module imports in the edited tree (`add_media build_index cards fix_videos
  format_card media_types mp4_rechunk nomad_common optimize_images pictures subtitles`), and
  `nomad-tools.py` loads with exactly the seven `MENU` entries, each bound to a function
  (`add_media.run`, `add_media.run_check`, `pictures.run`, `fix_videos.run`, `subtitles.run`,
  `build_index.run`, `format_card.run`).
- `add_media.py` on a fake card (`A2/work/add_media_trial.txt`):
  - `--to Books|books|/Books/|Games|Workshop|Archive|Translate` -> refused, "Travel no longer has a
    X section ...", exit 1, nothing copied. As the guide says. Grammar: "a Archive section"
    (`key.title()` after a fixed "a").
  - `--to Recipes` -> "'Recipes' isn't a card folder. Try one of these: Movies, Shows, Music, Gallery".
  - `.epub`, `.zim`, `.nes`, `.stl` `--to Movies` **without** `--yes`: "will copy but won't show
    up ... None of this would show up on Travel. Copy it anyway? [y/N]" -> default N, nothing copied.
    As the guide says.
  - The same **with** `--yes` (the guide's own Appendix E command line uses `--yes`): copied into
    `/Movies` without asking; a folder of `.epub/.zim/.nes/.gba/.stl/.md` `--to Gallery --yes`
    copies all of them into `/Gallery`. Identical on the baseline, so not a regression, but the
    guide's "the tool asks ... Copy it anyway?" is only true without `--yes`.
  - `--check`: one row per retired folder present (`/Books 1 file(s), not shown by Travel any
    more`, also for empty ones: `/Games 0 file(s)`), plus a "Worth fixing" line each.
- `format_card.py` creates no folders at all (no `mkdir`/`makedirs`/template copy anywhere in its
  262 lines; it runs `parted` and `mkfs.exfat -L Travel`, `format_card.py:189,195`). The guide's
  section 1 claim is right: the folder list comes from copying `SD_Card_Template/`, and the only
  tool that creates a section folder is `add_media.py:559` (`out.parent.mkdir`), which after 4.4 can
  only target the four kept buckets.

### W3. Firmware parity (task item 3)

Read `JcorpNomadProject.ino:861-878` (skip rules), `:1600-1730` (depth rules and prepass),
`:1836-1935` (writepass), `:5850-5960` (bucket loop), `:6166-6215` (`immediateEnqueueTopLevelTask`).

- **Buckets: agree.** Guide 15's `BUCKETS = ["/Shows", "/Music", "/Movies", "/Gallery", "/"]` is the
  settled firmware end state in the same order; proven green in `A2/treefw`.
- **Kept-bucket output: byte-identical, confirmed.** Same fake card (Shows/Show One/S1, Music/Alb,
  Movies/F, Gallery/Trip, Books/Comic with 4 pages) indexed by baseline and edited `build_index.py`:
  `diff -r` of `.system-index` shows only `Books.index.ndjson` missing after; `root.index.ndjson`
  and every kept-bucket and nested file are identical.
- **The skip rules: the guide's model is wrong.** In both passes the firmware tests
  `depth > maxDepth` *before* `shouldSkipIndexingPath` (`.ino:1645-1651`, `:1844-1846`), and an entry
  is hashed/written *before* the recursive call (`:1693-1698`, `:1921-1930`). The root index has
  `maxDepth = 0` (`:1618-1619`). So a top-level `/Archive` (or `System Volume Information`,
  `$RECYCLE.BIN`) is **listed** in the firmware's `root.index.ndjson` and counted in its `sig`;
  `shouldSkipIndexingPath` only ever stops a *descent*, and no kept bucket descends into `/Archive`.
  The PC tool drops these by name at entry level (`build_index.py:33-34`, `should_skip_folder`
  `:102-109`). Shown on a fake card: the PC root index omits `/Archive` and
  `System Volume Information`, and also omits `/Movies/Archive/x.mp4` (name match at any depth),
  which the firmware would index (`shouldSkipIndexingPath("/Movies/Archive")` is false). So the root
  `sig` already differs today on any card with `/Archive` or a Windows `System Volume Information`,
  and `.ino:875` has nothing to do with it. Guide 05 (`05-books.md:378-383`) reads this correctly
  ("the root index still lists the `/Books` folder name ... Do **not** add `Books` to
  `build_index.py`'s `SKIP_FOLDERS`").
- **What `build_index.py` must be for the settled end state** (`buckets[]` of 5; `/Books`, `/Files`,
  `/Games`, `/Cookbook`, `/Workshop`, `/Maps`, `/Translate` added to `shouldSkipIndexingPath`,
  `/Archive` kept): `BUCKETS` as guide 15 gives; the comic, `/Books` depth and `_NESTED` deletions as
  guide 15 gives; **`SKIP_FOLDERS` unchanged** — none of the seven new firmware skip names may be
  added, because the firmware root index keeps listing those folders (same mechanism as above).
  Keeping `"Archive"` is neither required nor sufficient for parity; it is an existing root-level
  divergence (with `System Volume Information` and `$RECYCLE.BIN`) that costs one cheap depth-0
  rewrite of the root index on the device (`.ino:1752` compares `sig`+`count`). Logging it in
  section 12 is enough.
- Not mentioned by guide 15: the firmware's **second** bucket list, `.ino:6180`
  (`immediateEnqueueTopLevelTask`), which queues every non-bucket top-level folder for indexing at
  boot unless `shouldSkipIndexingPath` refuses it (`:6188`, `:6108`). That is why the removed folders
  must go into the firmware skip; it does not change the PC tool, but section 6's list of "firmware
  lines that must agree with a tool" should name it next to `:5851`.

### W4. Blind check of the kept files (task item 4)

26 kept text files in the edited tree, grepped (case-insensitive) for map/tile/pmtiles/osm/route/
zim/archive/wiki/kiwix/translat/model/game/rom/emulat/book/epub/comic/pdf/cookbook/recipe/workshop/
stl/"Files"/node/zstandard/pymupdf/poppler/audiobook/.cbz and removed-section extensions
(`A2/work/blind-kept-hits.txt`, 119 hits; 96 in the README before 4.14).
- Code, 23 hits, none a miss: `add_media.py:172` `RETIRED` and `media_types.py:21` (the guide's new
  text); `build_index.py:32` `"Archive"` (W3); `fix_videos.py:304,306,334,383`, `subtitles.py:98`
  (ffmpeg `-map`); `subtitles.py:48,129` `MAX_TILES` (seek-preview sprite tiles) and `:190`
  `ex.map`; `mp4_rechunk.py:7` "chunk map"; `cards.py:12,58,98,104,169,193`,
  `format_card.py:69,99,110,166`, `nomad_common.py:150` (disk `model`). No removed-section extension
  survives in any `.py`. `START-Windows.bat`, `start-linux.sh`, `run.sh`, `build-zip.sh`,
  `check-zip.sh`, `requirements.txt`, `.gitignore`: 0 hits after the edits.
- README: I applied 4.14 by baseline line number (`A2/work/readme_414.py`); every row's line range
  matched the real file (all 27 rows checked). Afterwards the only hits are the two new
  retired-folder sentences and the licence's "Nomad" credit (`todo.md` §7). Zip rebuilt: 26 entries,
  280,282 bytes, `check-zip.sh` OK.
- Files the guide deletes are referenced outside `tools/card-tools/` only from files other guides
  delete, the committed zip, dated security records, `todo*.md` and `tools/updatecfg/check.sh:137`:
  the same list as guide 15 section 3.

### W5. Proofs, citations (task item 5)

Proof commands (`A2/work/proofs.sh`), today -> after (my edited tree, docs of section 9 not applied):
P1 35 -> 0; P2 798 -> 8 (exactly the 8 listed exceptions); P3 21 -> 0; P4 2 -> 0; P5 72 entries ->
26; P6 38 -> 0; P7 traceback today (needs `zstandard`), 7 after; P9 2 -> 0; P10 22 -> 5 (all five are
section 9 doc lines I did not apply: `README.md:300`, `docs/INSTALL.md:652,826,881`, `todo.md:146`).
Every command prints something today.

Citations: seed **20261130**, 25 sampled from 239 distinct (sceptic A's extraction
`A/work/15-card-tools-cites.tsv`, sampler `A/work/sample.py`; output `A2/work/cites-sample.txt`).
**0 wrong.** Two are ambiguous rather than wrong: `README.md:118-119` (4.8) and `README.md:219`
(inventory) mean `tools/card-tools/README.md`, while section 2's second table and section 9 use
`README.md` for the repository README. Opened as the tool README, both are right.

---

## sections/15-card-tools.md
Verdict: **FAIL** (one BLOCKER, cheap to fix; with it fixed this is PASS WITH GAPS)

The end state works. Every scripted edit applies, the 31-file tree and the 26-entry zip are exactly
as the guide says, every kept tool imports and runs, `add_media.py` refuses the retired folders, and
with the settled firmware list the whole card-tools suite is green. What fails is the route the guide
tells the implementer to take: section 4 and Appendix C put a red test into CI.

### Misses

1. **MAJOR. `pictures.py` 4.6 changes "Shrink covers" for Movies and Shows without saying so.**
   `_walk_images` (`pictures.py:543-557`) calls `build_index.is_comic_folder` for every folder
   it walks, not only under `/Books`. `COVER_FOLDERS` sends it all of `/Movies` (any depth) and
   `/Shows` (depth 1) (`pictures.py:73`). `is_comic_folder` (`build_index.py:80-99`) says "comic"
   for any folder with 3 or more `.jpg/.png/.webp` images and no ebook or audio file, and a video
   doesn't count. So today a film folder with a poster, fanart and banner, and everything under it,
   is never shrunk. 4.6 row "544-545, 555-556" deletes that skip. I tried it on a fake card:
   `/Movies/Dune/{Dune.mp4, Dune.jpg 800px, fanart.jpg 1920px, banner.jpg 1000px,
   Extras/bts1-3.jpg 3000px}` gives `pictures.py --check` "Shrink covers 0 wider than 200 px" on the
   baseline and **"6 wider than 200 px ... replaces them"** after. The three 3000 px
   behind-the-scenes photos are not covers. They would be overwritten in place at 200 px wide with
   no backup, after a YES prompt that says "covers in Movies and Shows". 4.5's sentence "Every comic
   test was gated on a `/Books/` prefix" is true of `build_index.py` and false of `pictures.py`.
   Guide 05 found this (`05-books.md:599-605, 907-909`) and keeps today's behaviour by moving the
   function into `pictures.py` as `_page_folder`. See Contradictions.
2. **MINOR.** Section 6 and section 4.5 list the firmware lines a tool must agree with, but not the
   second bucket list `JcorpNomadProject.ino:6180` (`immediateEnqueueTopLevelTask`). It decides
   whether a leftover `/Books`, `/Games` or `/Maps` is indexed at boot as a generic folder, and that
   is what section 7's "stale index files ... are the firmware guides' to sweep" depends on.

### Errors

1. **MAJOR. 4.5 point 2 and the "Keep `"Archive"`" paragraph (also section 12 item 2) get the
   firmware's skip wrong** (W3). `shouldSkipIndexingPath` only stops a descent. The depth test
   comes first (`.ino:1645`, `:1844`), and entries are hashed and written before recursing
   (`:1694-1698`, `:1921-1930`). So the firmware's root index **lists** `/Archive`, and the PC's
   doesn't. The root `sig` already differs today on any card with `/Archive` or
   `System Volume Information`, whatever `.ino:875` says. Removing that firmware line would not
   change the root index at all. Following "SKIP_FOLDERS must match `shouldSkipIndexingPath`"
   against the settled firmware end state, which adds `/Books`, `/Files`, `/Games`, `/Cookbook`,
   `/Workshop`, `/Maps` and `/Translate` to that function, an implementer would add those seven
   names to `SKIP_FOLDERS`. That would create a new root-index mismatch on every old card. The right
   instruction: **leave `SKIP_FOLDERS` exactly as it is, and do not mirror the new firmware skip
   names.** Also log the existing root-level and nested-name divergence (`/Movies/Archive/...` is
   skipped by the PC and indexed by the device) in section 12. The cost is also overstated. The
   root index has depth 0 (`.ino:1618-1619`), so a mismatch costs one small rewrite, not "the costly
   one".
2. **MINOR. "An `.epub` aimed at a kept folder ... the tool asks 'Copy it anyway?'"** (4.3) is only
   true without `--yes`. With `--yes`, which is the guide's own Appendix E command line, `.epub`,
   `.zim`, `.nes`, `.gba`, `.stl` and `.md` copy straight into `/Movies` or `/Gallery`
   (`A2/work/add_media_trial.txt`). The baseline does the same, so this is not a regression. Say
   it.
3. **MINOR. 4.3 calls the `VIDEO_GALLERY` fix "Recommended", and 4.14 row 273 says "If 4.3's
   gallery fix is made".** It is required. Appendix C always applies it, and Appendix D's
   `test_extensions_match_the_pages` fails without it (`gallery.html:271` lists `.m4v` and `.mkv`,
   `media_types.py:38` doesn't).
4. **MINOR. "After the change they make no network calls"** (summary): the launchers still download
   Pillow on first run (`start-linux.sh:22,31`, `START-Windows.bat:33,35`). Sceptic A, B3.
5. **MINOR. 4.2: "`translate_packs.py` (which uses `card_path` and `PACK_` names)"** is wrong.
   `translate_packs.py:293` has its own `card_paths()` and `:168` its own `PACK_ORDER` (sceptic A,
   guide 07 contradictions table). The deletion is still right.
6. **MINOR. New message grammar.** The 4.4/Appendix C refusal prints "Travel no longer has **a
   Archive** section" (fixed "a" before `key.title()`). Use "There is no /Archive section on Travel
   any more" or pick "a"/"an".

### Unsafe edits

1. **BLOCKER. Section 4 and Appendix C commit a failing test.** The section 4 preamble says "do the
   edits in 4.1 to 4.13 and the deletions in section 3 in one commit". Appendix C applies 4.5
   unconditionally, and says "the implementer can run it on a fresh checkout ... Both give the tree
   tested in Appendix E". Section 11 step 2 adds 4.15, the test. I did exactly that (W1):
   `tools/card-tools/run.sh` gives `Ran 7 tests ... FAILED (failures=1)`,
   `test_index_buckets_match_the_firmware`, and exits non-zero. That is the CI host-tests step
   (`.github/workflows/firmware.yml:82`), red until the firmware bucket change lands. The guide
   calls this "deliberate". Section 11 step 3 gives an order that works ("hold 4.5"). I checked it:
   with `build_index.py` at baseline the same commit gives `Ran 7 tests ... OK`. With 4.5 plus the
   settled `.ino:5851` it is also OK. But section 4 and Appendix C contradict section 11, and an
   implementer running the script gets red CI. Fix: take the `# ---- 4.5` block out of Appendix C
   into its own script. State that 4.5 lands in the same commit as the `.ino:5851` change (one
   commit, whichever firmware guide owns that line), and that until then the test passes because
   both lists are still ten long.
2. **MAJOR. 4.6 `_walk_images`** (Misses 1). Either keep the skip, as guide 05 does, or make the
   change on purpose, state it, and change the YES prompt so it doesn't say "covers".
3. **MINOR. 4.8 is applied unconditionally by Appendix C** though the prose makes it conditional on
   guide 06. Guide 06 does drop `Files` (`06-files-and-uploads.md:496`, with `NomadHealth.h:342`
   in its table at `:523`), so the outcome is right. Say "resolved: guide 06 drops it" instead of
   "conditional".
4. Checked and sound: every other `sub()`/`cut()` in Appendix C (exit 0, each matched once). The
   `git rm` lines (31 files left, matching the guide's list). 4.10 (`cardzip.py` builds without the
   template assets). 4.12 lock (sceptic A, B3). 4.13. 4.17 (`bash -n` OK). 4.14 (all 27 rows land on
   the stated lines). pyflakes shows only the four older warnings. All seven tools' `--help` exit 0.
   The menu has exactly 7 entries bound to functions.

### Weak proofs

1. **MINOR.** The section 10 `git grep -w` cannot catch leftover identifiers. `-w` treats `_` as a
   word character, so `is_comic_folder`, `_check_maps`, `_check_archive`, `IMAGE_BOOK`, `rom_core`,
   `BUILTIN` and `_plan_book_covers` would all pass. Add
   `git grep -n -E 'is_comic|_check_(maps|archive)|IMAGE_BOOK|IMAGE_SIDECAR|rom_core|ROM_|BUILTIN|RECIPE|_plan_book|_epub|_pdf_|AUDIO_ART|card_path|CardSpace|PACK_' -- tools/card-tools`.
   The same grep's pathspec also leaves out `tools/card-tools/README.md`, the manual that ships in
   the zip. Only the narrow phrase list of the last command touches it.
2. **MINOR.** The "menu has 7 jobs" command prints a traceback today (it imports `zim_prepare`,
   which needs `zstandard`), not 16. It still separates before from after, but write the expected
   value for today.
3. Every other command prints something today and the expected result after (W5). The list of
   accepted exceptions for the identifier grep is exact: 8 lines.

### Contradictions with other guides

| Subject | Guide 15 | Other |
|---|---|---|
| `pictures.py:556` comic skip in `_walk_images` | delete it (4.6) | 05 §4.4: move `is_comic_folder` into `pictures.py` as `_page_folder`, keep the call; deleting is the owner's choice |
| `SKIP_FOLDERS` vs firmware skip | "must match" `shouldSkipIndexingPath`; keep/remove `"Archive"` together with `.ino:875` | 05 `:378-383`: do **not** add skip names to `SKIP_FOLDERS`, the root index lists them (correct); 02 `:122`: KEEP `"Archive"` "matches firmware :876" (same wrong model as 15) |
| `determine_max_depth` | delete the two `/Books` rules (prose); Appendix C deletes 4 lines | 05 gives the same result as code; agree |
| Card-tools README numbering, screenshot `02-main-menu.png`, `nomad-icons` etc. | see sceptic A's table | unchanged |

### Citation check

Seed 20261130, 25 of 239 distinct citations: **0 wrong**, 2 ambiguous (bare `README.md:NN`
meaning the tool README, at 4.8 and in the section 2 inventory). README edit table: all 27 line
ranges in 4.14 checked against `tools/card-tools/README.md`, all correct.

### Ambiguities met while applying the guide (W1)

- Section 4 and Appendix C vs section 11 on when 4.5 lands (Unsafe edits 1).
- 4.3 "Recommended" vs the test needing the gallery fix (Errors 3).
- 4.8 "conditional" but applied by the script (Unsafe edits 3).
- 4.5 "same commit as the firmware change by guides 04, 05, 06 and 08": four guides, one line
  (`.ino:5851`). If they land separately, the PC list has to follow each step. Name one owner.
- 4.14 gives the new README text for most rows but not the exact anchors ("Fix the anchors to the
  new numbering"). I used `#1-add-media` ... `#7-format-a-card`.
- `README.md:NN` used for two different files (Citation check).
- 4.17 leaves two blank lines in `check.sh` (cosmetic).

### What the author must fix

1. Split 4.5 out of Appendix C and out of the section 4 "one commit" sentence. 4.5 lands in the
   same commit as the `.ino:5851` change. Remove "the failure is deliberate" from sections 4.15 and
   8, and Appendix E's framing. The test passes before (both lists have 10) and after (both have 5).
   (BLOCKER)
2. 4.6: keep the comic-folder skip in `_walk_images` (adopt guide 05's `_page_folder`), or state the
   behaviour change in Movies and Shows and reword the YES prompt. Agree one answer with guide 05.
   (MAJOR)
3. 4.5 point 2, the "Keep `"Archive"`" paragraph and section 12 item 2: replace with "`SKIP_FOLDERS`
   stays as it is; do not copy the firmware's new skip names into it. The firmware's root index
   lists every top-level folder, skipped or not." Log the existing `/Archive` and
   `System Volume Information` root mismatch and the nested `Archive` name mismatch in section 12.
   Tell guide 02 its `:122` reason is wrong. (MAJOR)
4. Section 6: add `.ino:6180` (the boot scan's bucket list) to the firmware lines that must agree.
5. Proofs: add the identifier grep, cover `tools/card-tools/README.md`, and give today's output of
   the menu command.
6. Wording: `--yes` copies unshowable files; the gallery fix is required; launchers still need the
   internet once; the `translate_packs` sentence in 4.2; "a Archive"; 4.8 resolved; one path style
   for the two READMEs.

---

## Summary table

| Guide | Verdict | BLOCKER | MAJOR | MINOR |
|---|---|---|---|---|
| 15-card-tools | FAIL (PASS WITH GAPS once fix 1 is made) | 1 | 2 | 10 |

Counts, each defect once: BLOCKER = Unsafe edits 1. MAJOR = Misses 1 (the same defect as Unsafe
edits 2), Errors 1. MINOR = Misses 2, Errors 2-6 (5), Unsafe edits 3, Weak proofs 1-2 (2), and the
ambiguous README citations (1).

Five to fix first:
1. Appendix C and section 4 make CI red; move 4.5 to the firmware commit (BLOCKER).
2. `_walk_images` comic skip: Shrink covers starts overwriting non-cover photos in Movies and Shows
   (MAJOR, contradicts guide 05).
3. `SKIP_FOLDERS` instruction based on a wrong reading of the firmware skip; must stay unchanged
   (MAJOR).
4. Identifier-proof grep blind to `_` names; README not covered (MINOR).
5. Section 6 missing `.ino:6180` (MINOR).
