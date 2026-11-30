# Sceptic C2: review of guides 10 (web shell) and 09 (device screen)

Baseline `ecaa43cd209c3cfedd163482529b4a0f952d3acd`. Reviewer's private copies and scripts:
`/tmp/claude-0/-home-user-travel/0e8f1b1d-e67c-5d5a-a860-4bf3e8a5e6de/scratchpad/sceptics/C2`.
The asset graph is sceptic C's (`reviews/sceptic-C-books-shell-screen-docs.md` section 0, scripts in
`.../sceptics/C/work/`), reused, not rebuilt. Nothing in the repository was changed except this file.

Settled decisions this review holds the guides to (sceptic D Part 3, sceptic E Job 1): `/api/menu`
stays and answers all six old keys `false`; unknown `/api/*` routes get a JSON 404; removed page
files are refused by the firmware; one release whose firmware raises the remove limit; the old
card's `admin.html`, `admin.js`, `nomad-utils.js` must keep working against the new firmware long
enough to install the interface update.

Status: **complete**. Sections 1 to 7 are the working checks; the per-guide verdicts in the
sceptic brief's format, and the summary, are at the end.

---

## 1. Guide 10's asset table against the independent graph (check 1)

**Result: they agree on every row. No deleted asset is loaded by a kept page. No BLOCKER.**

Script `C2/cmp_table.py` reads every row of guide 10's asset table (`10:126-157`), takes the
**bold** (kept) loaders, and compares them with the kept files that point at the asset in sceptic
C's `graph.json` (structured loads plus whole-token brute force). 46 asset names, one difference:

| Asset | Guide 10 kept loaders | Graph kept loaders | Who is right |
|---|---|---|---|
| `nomad-crypto.js` | `admin.html:1400`, `nomad-utils.js:369` | adds `admin.js:328` | the guide: `admin.js:328` is the comment "NomadCrypto ... is in /assets/nomad-crypto.js, loaded before this file", not a load |

On the removed side the graph adds four loaders the guide leaves out of its "Loaded by" column
(`nomad-epub-reader.js:2,300` -> `nomad-epub-guard.js`; `nomad-xlate.js:10,22` -> `nomad-zim.js`;
`archive.html:2181,2198` -> `zim-frame.js`; `comics.html:687` -> `libunrar.js`). All four are
comments in files that are deleted anyway; no effect on any verdict.

Every row's verdict matches the graph's reach set (sceptic C section 0): the 8 kept assets are
exactly the 8 the graph reaches from kept roots, plus `nomad-zim.js`, reached only through
`menu.html:340`, which guide 10 step 4.1.6 deletes (and which is inside `try/catch`,
`menu.html:339-352`, so even an implementer who deletes the asset first does not break search).

## 2. Traces in the 24 kept files that guide 10 does not cite (check 2)

Script `C2/traces.py`: the term list of the task (map, archive, zim, wiki, chat, party, together,
game, emulator, multiplayer, whiteboard, book, comic, epub, pdf, opds, audiobook, read aloud,
files, docview, translat, cookbook, recipe, workshop, model, stl, plus kiwix, leaflet, rom, watch,
`.cook`), case-insensitive, over all 24 kept files (20,579 lines). Lines that only match through
`.map(`, `new Map`, `translateX(` and the like are dropped; every other hit more than 3 lines from
a line guide 10 cites (explicit `file:line` citations plus the bare line numbers inside each 4.x
subsection) is listed: 331 lines in `C2/traces.txt`. Each was read. Result:

- **328 are false positives**: the generic words "file"/"files" (the upload runner
  `nomad-utils.js:1178-1447`, the admin interface updater `admin.js:1874-2164`, backup, firmware
  upload, `theme-manager.js`'s "theme file", `assets/nomad-files.js` which is the kept admin
  browser), JS `Map` objects and "maps" variables (`movies.html:293-316`, `shows.html:262,377`,
  `playlist.html:73-575`, `queue.html:75`), `d.model` in `nomad-cast.js:164` (a Chromecast model
  name), the admin file browser's CSS (`admin.html:198-438`) and its title (`filebrowser.html:32`).
- **3 are real and not in the guide**:
  - `admin.js:2313-2365`, **backup and restore**. `backupRestore` posts the backup's `pages`
    object to `POST /api/ui-config` verbatim (`admin.js:2351`), bypassing `saveUiConfig`'s
    known-keys payload. A backup made on a 1.0.x unit carries `hiddenPages` with the old names,
    `dlOff:["books","files",...]`, `ulOff:["files","cookbook"]` and `watchOff`. Guide 10 §4.10's
    table ("`saveUiConfig` sends only known keys", "No migration code is needed") never mentions
    this path, so its config-contract table is incomplete. Harmless in effect (the firmware's
    `uiConfigBuild`, `ino:2563-2591`, filters `dlOff`/`ulOff` by `pageBit` and the kept pages
    ignore unknown names), but it is the one place a new admin page writes old keys. MINOR.
  - `admin.js:208-209`, comment "not just the 6 known buckets". Guide 10 §4.5 item 11 says
    "leave it (still true)". After the cut there are 4 buckets, so "6" is false. MINOR.
  - `menu.html:82`, `.tile .label small {...}`: the only `<small>` inside a tile is the More
    card's `#moreWhat` (`menu.html:246`), which step 4.1.2 deletes. Dead CSS left behind. MINOR.

Hits **near** a citation were then re-checked against what the guide says about that line
(`grep` over the shared scripts, `nomad-icons.js`, `master.css`, `assets/*`, `index.html`,
`appleindex.html`, `theme-customization-ui.html`, `filebrowser.html`): every one is in 4.2 to 4.9,
with one error:

- `nomad-icons.js:19` **`books` icon**. §4.3 keeps `book` and `books` because
  "`assets/nomad-files.js:61` and `menu.html` draw them". `menu.html` never calls `NomadIcons`
  (it draws its tiles with its own CSS `.ic-*` classes, `menu.html:110-125`, and its result icons
  with `iconSVG`, `menu.html:948-953`); `nomad-files.js:61` uses `book` only. `books` is drawn only
  by `books.html` and `archive.html`. Appendix B's own output marks `books` KEEP only because its
  regex matches the page key `'books'` in `admin.js:1633` and `nomad-utils.js:507`, both of which
  this guide deletes. So `books` is a REMOVE-ONLY icon after the cut (sceptic C reached the same
  conclusion as finding 10-6; it did not write it up). MINOR.

`admin.js`, the parts the author skipped (`300-900`, `1020-1585`, `1870-2165`, `2265-2365`,
`2455-2660`): read through the hits of a wider list (page, bucket, section, menu, hidden,
ui-config, every section name). Apart from backup/restore above, nothing names a section:
sign-in, settings (`BACKUP_SETTINGS` `:2315` holds no section key), logs, indexing progress
(`:834-843`, the label is the firmware's bucket name), the interface updater (no client-side
remove limit: `this.removes` is only counted and shown, `:2055-2066`, so the old admin can
install a list with more than 512 removes once the firmware accepts it), card health, firmware,
QR. The cast note `:1440` ("Movies and Shows get a TV button") stays true.

## 3. The home screen edit (check 3)

### 3a. The "after" `menu.html` is whole

Sceptic C applied all 21 steps of §4.1 by line number with asserts on every "before" quote
(`C/work/apply10_menu.py`, result `C/tree10/SD_Card_Template/menu.html`, 1,087 lines) and loaded it
in Chromium with no page error and no 404; search fetched only the kept buckets. I re-read the
result:

- Every quote in §4.1 matched the file (the script asserts each one; none failed).
- No handler is left bound to a removed element: `moreTile`, `moreList`, `moreWhat` (markup
  `:246-252`, pre-paint `:271-274`, script `:1434-1451`) all go together in steps 2, 3 and 18. No
  leftover name: `grep` of the result for `TILE_KEYS`, `TILE_CACHE`, `applyTileStates`,
  `updateMore`, `probe`, `warmArchives`, `__archivesPresent`, `loadScriptOnce`, `READER_FOR`,
  `readerUrlFor`, `RE_BOOK`, `renderArchive`, `__reached` finds nothing.
- `tiles-wait` is still cleared: step 17 moves the `remove('tiles-wait')` into `applyUiConfig`,
  and `NomadUI.config()` always resolves (`nomad-utils.js:482-498`, `{}` on failure), with the
  1.2 s timer in the pre-paint as the fallback if `nomad-utils.js` itself fails.
- Search covers exactly the four: `BUCKETS` (step 4), `activeBuckets()` honours `hiddenPages`,
  `renderResults` (step 11), `BUCKET_ORDER` (step 12), `onResultClick` (step 15) all name
  Movies, Shows, Music, Gallery. The fallback `location.href = '/' + bucket` stays harmless.
- `menu.html` then fetches nothing but `/api/ui-config` (and its file fallback) and the index
  files of the four buckets (plus covers and previews under `/media`).
  The guide's claim "after its edit nothing reads `/api/menu`" is right.
- Leftovers: `menu.html:82` (dead CSS, section 2). The comments at baseline `:1247` and `:1255` are
  covered by steps 12 and 13 although sceptic C's script did not apply them.

("`TILE_KEYS` and the `runSix` probe list are paired by position", as this review's brief put it, is true of the code,
`menu.html:1413` and `:1484-1491` ("in TILE_KEYS order"), but guide 10 deletes both whole, so the
pairing never has to be kept.)

### 3b. The old home page on an un-updated card, against the settled firmware

Settled: the new firmware keeps `GET /api/menu` and answers all six keys `false`. Traced in the
baseline `menu.html`:

1. `probeMenu` (`:1467-1476`) gets 200 and returns six `false`s; `bootMenuFeatures` folds them
   (`:1507-1515`) and `applyTileStates` hides Archive, Games, Maps, Translate, Cookbook,
   Workshop (`:1419-1428`). The `/listfiles` and `/Translate/manifest.json` probes never run
   (`runSix` runs only on a 404, `:1493-1500`).
2. **Books (`:240`) and Files (`:242`) are not in `TILE_KEYS`** (`:1413`) and have no inline
   `display:none`. `applyUiConfig` shows every non-optional tile unless `hiddenPages` names it
   (`:1392-1397`). So both are drawn on every card where the admin had not hidden them, and they
   link to `/books` and `/files`, which the new firmware refuses.
3. **Chat (`:251`) sits in `#moreList`** and is not in `TILE_KEYS` either: `applyUiConfig` shows it
   unless hidden, then `updateMore()` (`:1398`, `:1440-1445`) shows the **More** card with
   "Chat". On a card with the template's `.system-ui.json` ("chat" in `hiddenPages`) it stays
   hidden **only while the firmware keeps passing "chat" through in `hiddenPages`**.

So the release sceptic is right: the old home page keeps Books and Files, and Chat whenever the
admin had shown it. **Guide 10 does not cover this.** Its §7 last row says only that the old page
"falls back to its six probes" if `/api/menu` 404s, and offers "keep `/api/menu` answering
all-false ... so old menus show nothing extra" as the cure. That cure is wrong for three tiles.

Worse, guide 10 asks the firmware to make it worse: §4.10 (table, last row), §5 ("Firmware
`uiConfigBuild` ... `hiddenPages` unfiltered: filter with `pageBit()`") and §11 step 4 ("filter
`hiddenPages`"). With `kMenuPages` cut to four entries, filtering drops "chat", "books", "files"
(and the rest) from every `hiddenPages` the firmware serves, so an old `menu.html` shows Chat (with
a More card), and Books and Files even where the admin had hidden them. The release sceptic's fix
is the opposite (sceptic E Job 1, "The old home page: the stub hides six tiles, not nine"): the
firmware **adds** the nine removed keys to `hiddenPages` when it serves `GET /api/ui-config`, which
`applyUiConfig` and `applyTileStates` (`:1423`, `show = !!st[key] && !isPageHidden(key)`) both
honour, and which the new `menu.html` and new `admin.js` ignore (they look up only their four
keys; the new `savePerms` rebuilds the list from its four rows, `admin.js:1715-1718`, and the
firmware adds the nine back on the next read). Guide 10 must withdraw the filter request and
point at that fix. MAJOR.

## 4. `admin.js` (check 4)

Every "before" of §4.5 matches the file at the cited line (`UI_PAGES` `:1631-1637`, `uiCfg`
`:1639`, `DL_PAGES`/`UL_PAGES` `:1641-1642`, the switch loop `:1672-1681`, the payload
`:1740-1743`, the three clear functions `:1754-1786` ending just before `loadUiConfig();` at
`:1788`, `STAT_EXTS.book` `:1795`, the stats loop `:1840-1858`, `Usage.NAMES` `:2691-2693`, "Pages
opened" `:2718`). Sceptic C's script applied all ten with asserts and the admin page loaded
without errors; the page tests below pass on the result. The "afters" are whole: `count` and
`topDirs` keep their users, the destructuring matches the four-name loop, `ui-community-msg`
(`admin.html:1205`) survives for `saveMotd` and the bookmarks switch, and the switch loop already
tolerates a missing element (`if (!t) return;`, `:1675`).

Against a `.system-ui.json` (or a firmware answer) that still lists old keys: `loadUiConfig`
merges whatever it gets (`:1656`), `renderPerms` draws four rows from `UI_PAGES` (`:1690-1695`)
and ignores every other name, `savePerms` rebuilds `hiddenPages`/`dlOff`/`ulOff` from those rows
only (`:1715-1718`), and `saveUiConfig` sends known keys only. So the new admin works and the
first Pages save drops the old names, as §4.10 says. Two gaps:

- **Backup/restore** writes old keys back verbatim (`:2351`), section 2. MINOR.
- **`.m4b` stays in `STAT_EXTS.audio`** (`:1794`). With Books gone no kept page plays `.m4b`
  (Music's list is `songs.html:82`), so Library would count a `.m4b` in `/Music` as a song that
  Music does not list. Guide 05 drops it; guide 10 does not (sceptic C noted the contradiction).
  MINOR.

**Old `admin.js` on the new firmware** (must work until the interface update is installed):
§7's row says only "sends `watchOff`; none". From the code: the Pages table still draws 13 rows;
"Clear chat" posts `/api/chat/clear`, gets the settled JSON 404, and falls back to listing `/.chat`
(`:1776-1785`), which reports "Cleared ... (0 files)" or deletes the old log; Library still counts
Books, Audiobooks, Files and Games from the stale `/.system-index/Books.index.ndjson` and friends
that stay on field cards (sceptic D, first-boot trace item 5); the interface updater has no
client-side limit and works. Nothing blocks the update. The row should say this. MINOR.

## 5. Tests (check 5)

**Is deleting `links_test.mjs` and `check_pages.py` right? Yes.**

- `links_test.mjs` (42 lines) extracts exactly two `nomad-test:` blocks, `workshop.html`
  (`safeLink`, `:22-30`) and `assets/nomad-epub-guard.js` (`scriptUrl`, `:32-40`). No kept file
  has a `nomad-test:` block (`git grep "nomad-test:" -- SD_Card_Template`: those two only). Nothing
  of a kept page is covered.
- `check_pages.py` (139 lines): the generic walk (`:59-78`) looks for `getDocument(`, `= ePub(` and
  `innerHTML ... failMessage` in every template `.html`/`.js`; no kept file has any of them, so
  on kept pages it checks nothing. The rest (`:80-134`) hard-codes `epub.html`, `pdf.html`,
  `games.html` and the reader scripts. Nothing of a kept page is covered. Its only residual value
  is as a tripwire against a reader coming back, which guide 10's proposed `shell_test.py` (§8)
  and guide 14's removedtest replace.
- `run.sh:14` runs `links_test.mjs` **unguarded**; every other line is `[ -e ... ] &&`. Guide 10
  deletes the line with the file. Right.

**Run.** Private copy `C2/t10/`: baseline tree, plus guide 10 §4.1 to §4.8 (sceptic C's two
scripts), the 16 removed root pages, `placeholder.jpg`, the 24 removed top-level assets,
`assets/maps/`, `assets/leaflet/`, the sample folders `Archive Books Cookbook EmulatorJS Files
Games Maps Workshop`, and guide 10 §4.11 as written (delete the seven test files, the seven
`run.sh` lines, the three `visitor_writes_test.mjs` blocks plus the new `ulOff gallery` check, the
`ui_update_test.mjs:24` fixture path). `NOMAD_REQUIRE_BROWSER=1 bash tools/pagetest/run.sh`
(Playwright found by `browser.mjs`, no install):

| Suite | Baseline | After guides 01-08 + 10 |
|---|---|---|
| Playwright self-load guard | ok | ok |
| `links_test.mjs` | 40 passed | deleted |
| `check_pages.py` | 57 passed | deleted |
| `epub_guard_test.mjs` | 9 passed | deleted (05) |
| `visitor_writes_test.mjs` | 22 passed | **7 passed** (6 admin + the new `ulOff gallery` check) |
| `admin_session_test.mjs` | 15 passed | 15 passed |
| `zim_isolation_test.mjs`, `zim_app_bridge_test.mjs` | 15, 8 passed | deleted (02) |
| `reader_csp_test.mjs` | 7 passed | deleted (05) |
| `ui_update_test.mjs` | 14 passed | 14 passed |
| `cast_ui_test.mjs` | 33 passed | 33 passed |
| `games_cores_test.mjs` | 42 passed | deleted (04) |
| exit | 0 | **0** |

`tools/setuptest/run.sh` on the same copy: 39, 16, 11 passed (the `RULES` block is untouched).
Nothing breaks. The `ui_update_test.mjs:24` change is cosmetic: the stand-in site serves the
path itself, so the old fixture would pass too (the guide says as much, "it is synthetic").

**What is lost, and a better edit.** Guide 10 deletes the Files block (`visitor_writes_test.mjs:79-103`)
and asks, in prose only, for "a Gallery visitor check modelled on the deleted Files block". Guide 06
§8.3 gives the concrete edit: retarget the same block at `/gallery.html` (same `#uploadBtn`, same
`canUpload(c, 'gallery')` rule) and marks it UNVERIFIED. I ran it on the same copy (`C2/t10g/`):
**12 passed, 0 failed**, i.e. the kept Gallery upload button for a visitor and for a signed-in admin,
`NomadUI.authHeaders()` and `NomadUpload._headers()` carrying the sign-in, stay covered on a kept
page. Guide 10's version drops those four checks. The two guides give conflicting edits to the same
lines; guide 10 should defer to 06's retarget. MINOR (coverage of a kept feature, not a break).

**Order.** Guides 02, 04, 05 and 08 edit `check_pages.py` and `links_test.mjs` piecemeal (02 `:84`,
04 `:119-134`, 05 `:62-99` and `:32-40`, 08 `:22-30`); guides 10 and 14 delete both. The end state
is the same, but guide 10's §3.1 claims "Proved in a private copy: with the removed pages gone it
dies with ENOENT", which is only true if those guides' edits are skipped. Guide 10 should say that
its delete replaces the piecemeal edits, and that it must land in the same commit as the first of
05 and 08 to reach `run.sh:14`, or after their edits. MINOR.

## 6. Guide 10: settled decisions, proofs, citations

### 6a. Against the decisions already settled

- **`/api/menu`.** Settled: the route stays and answers all six keys `false`. Guide 10 says the
  opposite in four places: §4.10 ("The firmware guide can remove the route (`7804`), its handler and
  cache (`4270-4344`), and `nomadMenuTick()`"), §5 row "Firmware `/api/menu` ... whole route: no
  reader left", §6 first bullet ("All of it is dead"), §11 step 4 ("remove `/api/menu`"). Only §7's
  last row mentions keeping it, as one of two options. An implementer of the firmware guides who
  reads guide 10 gets the wrong instruction. MAJOR.
- **`hiddenPages` filter** (section 3b): asks the firmware for the opposite of the release
  sceptic's fix and makes old home pages show Chat, Books and Files. MAJOR.
- **887 removes.** Settled: one release whose firmware raises the remove limit. Guide 10 §7 and §12
  item 3 offer "split removals across two or more interface releases, or add a recursive-remove
  primitive", and §11 step 5 "release guide settles the 887-removes split". It defers to the
  release guide, so this is wording, but both options it names are not the settled one. Also the
  count: the list is 888 with the line already in `tools/ui-removed.txt` (sceptic C, G-3). MINOR.
- **Removed page files refused by the firmware.** §7 row "Bookmarks/home-screen links" says "consider
  a redirect of removed page names to `/menu`" and §12 item 9 leaves it UNVERIFIED. Settled and
  consistent with the guide's suggestion; the UNVERIFIED can now point at sceptic D's fix. MINOR.
- **Old `admin.html`/`admin.js`/`nomad-utils.js` on the new firmware.** Covered in section 4: they
  work; the §7 row should say what they do (13-row Pages table, Library counts from stale indexes,
  Clear chat's 404 fallback). MINOR.

### 6b. Proof of removal (§10), run today and on the edited copy

| # | Today (baseline) | On `C2/t10` (guide 10 edits + removals) | Judgement |
|---|---|---|---|
| 1 broad word grep | hundreds of lines | **169 lines** | **Cannot print "nothing".** `\bmaps?\b` under `-i` matches every `.map(` and `new Map(` in the kept pages (about 140 of the 169). The exception list names only `movies.html` "maps" and "JS Map objects" in two files. A real leftover drowns. Worse, the group form `\b(...|translat|emulat|audiobook|recipe|...)\b` puts a word boundary after each stem, so "Translate", "Emulator", "Audiobooks", "recipes", "Wikipedia" are **never** matched (tested: of `Translate Emulator Audiobooks recipes Wikipedia Kiwix`, only `Kiwix` hits). MAJOR. |
| 2 removed routes | prints (`menu.html:382,400,412,425,1469`) | nothing | good |
| 3 deleted assets | prints (`menu.html:340` and others) | nothing | good; misses a load built by concatenation, which the appendix A walk (item 7) covers |
| 4 registries | 13 `data-bucket` lines today | 4 | good |
| 5 deleted files | prints | (not run: docs not edited in the copy) | good; the `git grep` excludes only `docs/media-only-cleanup`, so `THIRD-PARTY-NOTICES.md` etc. must be edited first, as noted |
| 6 template default | old line | (not edited in the copy) | good |
| 7 dependency walk | needs `depgraph.py` from appendix A saved to a scratch dir | | fine |
| 8 tests | pass | pass (section 5) | good |

Fix for item 1: drop `maps?` from the `-i` group and add `\bmaps\b|/maps\b|maps\.html` and
`\bMaps?\b` case-sensitive, exclude `\.map\(|new Map|Map\(\)` first, and put the stems outside the
trailing `\b` (`translat\w*|emulat\w*|audiobooks?|recipes?|wiki\w*`).

The t10 run also shows what C's application script skipped and the guide does cover: the comments
(line numbers in the edited copy) `menu.html:685`, `:948`, `:956`, `:1030`, `:1040`, `movies.html:628`,
`shows.html:98,1074`, `nomad-utils.js` `:439`, `:477-478`, `:518-519`, `:650`, `master.css:115,639,762`,
`nomad-marks.js:2,6`, `.system-ui.json`. All are in §4; none is missed. `menu.html:65` ("The tiles come in together")
is a comment step 4.1.1 rewords; its replacement text has no "together", so it drops out.

### 6c. Citation check

Seed **20261130**, 40 citations drawn from the 257 that sceptic C's extractor found in the guide's
body (lines 1-794; the appendix's script output excluded), script `C/work/sample.py`, output
`C2/sample10.txt`. **0 wrong.** All 40 point at the code the guide describes, including
`ino:3167`/`:3220` (placeholder covers), `ui-manifest.py:96,111-113`, `menu.html:1484-1499`,
`admin.js:2643`, `nomad-icons.js:26,56`, `brand/README.md:13`. One wording slip found next to a
sampled citation: §9's `docs/INSTALL.md:808-810` row says "`*.jpg` stays (... drop `*.jpg`)", which
contradicts itself (the intent, from the parenthesis, is to drop it). MINOR.

Outside the sample, while checking edits: `nomad-icons.js` `books` (section 2) and `admin.js:209`
"still true" are the only wrong statements found.

## 7. Guide 09 against `NomadStatus.h` / `NomadStatus.cpp` (check 7)

Read in full: `NomadStatus.h` (80 lines), `NomadStatus.cpp:20-100`, `:168-185`, `:300-330`,
`:455-526`, and every `SK_`/`STATUS_SEGS`/`kKinds`/`s_kindColor` line.

**The "after" tables line up, entry by entry.**

| Index | Enum (§4.1) | `kKinds` (§4.2b) | `s_kindColor` (§4.2b) | Old colour line | Folder table (§4.2c) |
|---|---|---|---|---|---|
| 0 | `SK_MOVIES` | "Movies", `k_movies` | `0xffc230` | `NomadStatus.cpp:74` | "Movies" |
| 1 | `SK_SHOWS` | "Shows", `k_shows` | `0x00ccff` | `:75` | "Shows" |
| 2 | `SK_MUSIC` | "Music", `k_music` | `0x009252` | `:76` | "Music" |
| 3 | `SK_GALLERY` | "Gallery", `k_gallery` | `0xe83e8c` | `:78` | "Gallery" |
| 4 | `SK_OTHER` | "Other", `k_other` | `C_SECONDARY` | `:86` | (fallback, `:182`) |

Five initialisers in each array, `SK_COUNT == 5`, `STATUS_SEGS 5`, and the new
`static_assert(STATUS_SEGS == SK_COUNT, ...)` compiles where it is placed (both names are in scope
in the `.cpp`). The kept declares are `:23-25,27,35`; the eight deleted are `:26,28-34`. Every
quoted "before" matches the file. `sizeof(StatusMsg)` arithmetic checks: 5 + 28 + 64 + 16 + 32 = 145,
padded to 148, + `capMb` = 152, + 13 x 8 = 256 before and + 5 x 8 = 192 after.

**Nothing outside the status screen uses `SK_*` or `STATUS_SEGS`.** Whole-repository `git grep`
for `\bSK_[A-Z]+\b|STATUS_SEGS|statusKindForFolder|StatusSeg|\.seg\[` outside `NomadStatus.*`:
`JcorpNomadProject.ino:5220-5242` (`sendRing()`, the ring's only producer: `SK_COUNT`, `SK_OTHER`,
`STATUS_SEGS`, all still defined), `tools/screen/preview/preview.cpp:77-85` (edited by §4.5), and
`gallery.html:63` (`.seg[hidden]`, CSS, false hit). Nothing stores a kind number (the queue is
in RAM; `sd_breakdown.json` and `/api/sd-breakdown` carry folder names). The guide is right.

**One error: the preview line range.** §2 and §4.5 say "Lines 111-125" of `preview.cpp`. The file
has **123 lines**; the scan block is `preview.cpp:73-87` (comment `:73` to closing `}` `:87`). The
quoted "current" text is right, so an implementer who matches the quote is fine (sceptic C's
`apply09.py` did, and its preview built with 21 cards), but one who replaces "lines 111-125" by
number cannot. Guides 01, 02, 04 to 08 all cite the right lines (`:80-85`). MINOR.

**The author's build and render.** Not rebuilt. Sceptic C's private copy (`C/tree09/`, preview in
`C/work/prev-after/`) agrees: 21 cards, `06-scan-all` draws the ring and the legend Shows 118,
Music 54, Other 0.9, Gallery 9.7 with the right colours, Movies scrolled out of the four-row window
(§12 item 2 explains the window).

**Citation sample, guide 09:** seed 20261130, 25 citations from sceptic C's extraction
(`C2/sample09.txt`). 0 substantive errors. Two loose ranges: `brand/README.md:15-40` (the file has
35 lines; a "read in part" note) and `.ino:420-430` for `lvglDrainQueue` (it starts at `:422`).
Found outside the sample: `preview.cpp:111-125` (above).

**Proofs (§10):** each prints today (the `SK_` grep, the 13 SVGs, three folder-table lines, 26
`nomad_icon_k_` names, `STATUS_SEGS 13`), so each discriminates. The `git diff --numstat ecaa43cd`
checks name the baseline by short hash, fine in this repository.

### The status-screen parts of guides 01 to 08

| Guide | Its status-screen part | Same end state as 09? | Conflict |
|---|---|---|---|
| 01 Maps | optional "module S" (`01:251-260`): drop `SK_MAPS`, `STATUS_SEGS 12` | yes, for its row | "13 -> 12" |
| 02 Archive | optional "module S" (`02:434-440`) | yes | "13 -> 12" |
| 04 Games | required (`04:314-321`) | yes; notes the final value is `SK_COUNT` | "13 -> 12" |
| 05 Books | required (`05:436-446`) | yes; suggests `#define STATUS_SEGS SK_COUNT` | "12" or `SK_COUNT` |
| 06 Files | required (`06:463-470`) | yes; suggests setting the final count once | "becomes 12 here" |
| 07 Translate | required (`07:323-341`) | yes | "13 -> 12" |
| 08 Cookbook/Workshop | required (`08:295-308`), "11" with module B | yes | "13 -> 12" / "11" |
| 03 Chat | none (rightly: `x-people.svg` is the users icon, `03:99`) | n/a | none |

They **agree with guide 09** on everything that matters: the same rows go, the removed folders fall
to Other, the arrays keep enum order, the SVGs are deleted and `nomad_status_icons.c` regenerated.
They **conflict on the text of the edit**: seven guides each write "`STATUS_SEGS 13` -> `12`" on the
same line, which matches the file only for the first one applied; each edits `preview.cpp:80-85`
line by line (`segN` counts) where guide 09 rewrites the block; and 01/02 call it optional while the
rest call it required. Done piecemeal, the second guide's "before" no longer matches and the
preview is left in an intermediate state. **Guide 09 should own the whole change** (enum, arrays,
folder table, `static_assert`, the eight SVGs, the regenerate, the preview), done once; guides 01 to
08 should replace their status-screen parts with "done by guide 09" (and 01/02 drop "optional").
Guide 09 already says "if several guides each say remove `SK_BOOKS`, do it once" (§11); the section
guides do not say the same back. MINOR (no break if an implementer follows 09, but conflicting
instructions on the same lines).

---

## docs/media-only-cleanup/sections/10-web-shell.md

Verdict: **PASS WITH GAPS**

The asset work is exact: every row of the asset table agrees with the independent graph, no deleted
asset is loaded by a kept page, the `menu.html` and `admin.js` "afters" are whole, the page tests
pass with every removal applied, and 40 sampled citations are all right. The gaps are on the
boundary with the firmware: the guide tells the firmware guides to delete `/api/menu` (settled:
keep it) and to filter `hiddenPages` (which makes old home pages worse), and it misses that the old
home page keeps its Books, Files and Chat tiles whatever `/api/menu` says. Its main proof cannot
print nothing.

### Misses
- **10-C2-2 (MAJOR).** Old `menu.html` on an un-updated card with the settled all-false `/api/menu`
  still shows **Books** (`menu.html:240`) and **Files** (`:242`), and **Chat** in a More card
  (`:251`, `:1392-1398`, `:1440-1445`) unless `hiddenPages` names it, because only the six
  `TILE_KEYS` (`:1413`) are governed by `/api/menu`. §7's last row says all-false makes "old menus
  show nothing extra". Section 3b.
- **10-C2-5 (MINOR).** Backup/restore (`admin.js:2313-2365`) posts an old backup's `pages` object
  verbatim (`:2351`), the one path where the new admin writes old keys; not in §4.10's contract
  table. Section 2.
- **10-C2-6 (MINOR).** `menu.html:82` `.tile .label small` is left dead after the More card goes.
- **10-C2-7 (MINOR).** `admin.js:1794` keeps `.m4b` in `STAT_EXTS.audio` (guide 05 drops it).
- **10-C2-8 (MINOR).** §7's row "Old `admin.js` against new firmware" lists only `watchOff`. It
  should say: 13-row Pages table, Library counted from the stale removed-bucket indexes, Clear chat
  falls back on the JSON 404 (`admin.js:1776-1785`), and the interface updater has no client-side
  remove limit (`:2055-2066`), so the update installs. Section 4.

### Errors
- **10-C2-9 (MINOR).** §4.3 keeps the `books` icon because "`menu.html` draws it". `menu.html`
  never calls `NomadIcons`; `books` is drawn only by `books.html` and `archive.html`. It is
  REMOVE-ONLY after the cut (`book` is right to keep: `nomad-files.js:61`).
- **10-C2-10 (MINOR).** §4.5 item 11: `admin.js:209` "not just the 6 known buckets" is not "still
  true"; there will be 4.
- **10-C2-11 (MINOR).** §9 row `docs/INSTALL.md:808-810`: "`*.jpg` stays (... drop `*.jpg`)"
  contradicts itself.
- **10-C2-12 (MINOR).** §3.1 says `links_test.mjs`/`check_pages.py` "die with ENOENT" once the pages
  go; true only if guides 02, 04, 05 and 08 skip their own edits to those files.

### Unsafe edits
- **10-C2-1 (MAJOR).** `/api/menu`: §4.10, §5 (row "Firmware `/api/menu`"), §6 and §11 step 4 tell
  the firmware guides to delete the route, handler and cache. Settled: keep `GET /api/menu`
  answering all six keys `false` (sceptic D 6a). Following guide 10 here gives old home pages the
  `runSix` probes, which list `/Cookbook` and `/Workshop` from the card (`menu.html:1484-1499`).
- **10-C2-3 (MAJOR).** §4.10 (table, last row), §5 (`uiConfigBuild` row) and §11 step 4 ask the
  firmware to filter `hiddenPages` by `pageBit()`. With `kMenuPages` cut to four, that strips
  "chat", "books", "files" and the rest from every `hiddenPages` served, so old home pages show
  Chat (and More), and Books and Files even where the admin hid them. The release sceptic's fix is
  the reverse: add the nine removed keys to `hiddenPages` in `GET /api/ui-config`. Section 3b.
- The ten riskiest edits otherwise work as written: `menu.html` steps 3, 6, 9, 17, 18, 19, 20;
  `nomad-utils.js` step 5 (the `_all()` purge: `NomadPrefs.set`, `this.KEY`, `this._cache.items`
  all exist, `nomad-utils.js:569-600`; only `film` and `episode` are written by kept pages,
  `movies.html:411`, `shows.html:499,507`); `admin.js` steps 1, 3, 8, 10. Applied in a private copy
  and run (section 5).

### Weak proofs
- **10-C2-4 (MAJOR).** §10 item 1 prints 169 lines on the fully edited copy, about 140 of them
  `.map(`/`new Map(` matched by `\bmaps?\b` under `-i`; and its `\b(...)\b` group means `translat`,
  `emulat`, `audiobook`, `recipe`, `wiki` never match "Translate", "Emulator", "Audiobooks",
  "recipes", "Wikipedia". It can neither print nothing nor catch those words. Section 6b has a fix.
- Items 2 to 4 print today and nothing after: good.

### Contradictions with other guides
- **Guide 06** §8.3 retargets `visitor_writes_test.mjs:79-103` at `/gallery.html`; guide 10 deletes
  the block and asks in prose for a new Gallery check. 06's version runs: **12 passed** on the edited
  copy (guide 10's file: 7), keeping the kept Gallery upload button, `NomadUI.authHeaders()` and
  `NomadUpload._headers()` covered. Adopt 06's edit. MINOR (10-C2-13).
- **Guides 02, 04, 05, 08** edit `check_pages.py`/`links_test.mjs`; guides 10 and 14 delete them.
  Say which wins and when (`run.sh:14` is unguarded). MINOR (10-C2-12).
- **Guide 05**: `.m4b` (10-C2-7), the `books` icon (10-C2-9), and `menu.html` ownership (sceptic C).
- **Release decision**: §7, §11 step 5 and §12 item 3 offer "two or more releases, or a
  recursive-remove primitive"; settled is one release whose firmware raises the remove limit; the
  count is 888 with the existing `ui-removed.txt` line. MINOR (10-C2-14).
- **Firmware decisions**: 10-C2-1, 10-C2-3 above. §12 item 9 (UNVERIFIED: how a deleted page
  answers) can now point at sceptic D's refusal table. MINOR (10-C2-15).

### Citation check
Sample 40, seed 20261130, from 257 body citations: **0 wrong** (section 6c). Outside the sample:
10-C2-9, 10-C2-10.

### What the author must fix
1. Withdraw "remove `/api/menu`" in §4.10, §5, §6 and §11; state the settled design (route kept,
   all six `false`) and that `menu.html` after 4.1 simply no longer asks (10-C2-1).
2. Withdraw the `hiddenPages` filter request; point at the release sceptic's "add the nine removed
   keys when serving `/api/ui-config`" fix, and rewrite §7's last row: all-false hides six tiles,
   not nine; Books, Files and Chat need the `hiddenPages` fix (10-C2-2, 10-C2-3).
3. Rewrite §10 item 1 so it can print nothing and matches every stem (10-C2-4).
4. Take guide 06's retargeted Gallery block for `visitor_writes_test.mjs` instead of deleting it
   (10-C2-13), and say how the `check_pages.py`/`links_test.mjs` deletes relate to 02/04/05/08's
   edits (10-C2-12).
5. Add backup/restore to §4.10's table; expand §7's old-`admin.js` row (10-C2-5, 10-C2-8).
6. Delete the `books` icon (or list it as unused), drop `.m4b`, fix the `admin.js:209` note, delete
   `menu.html:82`, fix the `*.jpg` row, align the release wording and count (10-C2-6, -7, -9, -10,
   -11, -14, -15).

---

## docs/media-only-cleanup/sections/09-device-screen.md

Verdict: **PASS**

A tight guide. The kinds enum, the name/icon table, the colour table and the folder-to-kind table
line up entry by entry (section 7); nothing outside the status screen uses `SK_*` or
`STATUS_SEGS`; the reasoning that removed folders fall to Other and the ring still adds up is right
(`NomadStatus.cpp:172-183`, `.ino:5225`); the build and render agree with sceptic C's copy.

### Misses
None found. (The screen's "Indexing / Books" detail line is correctly left to the indexer guides,
§5; with sceptic D's adjudication that the old folders join `shouldSkipIndexingPath`, it goes.)

### Errors
- **09-C2-1 (MINOR).** `preview.cpp:111-125` in §2 and §4.5: the file has 123 lines; the block is
  `:73-87`. The quote is right.
- **09-C2-2 (MINOR).** `brand/README.md:15-40` in the search log: the file has 35 lines.

### Unsafe edits
None. §4.1, §4.2a-c and §4.5 were read as a compiler would; the `static_assert` is in scope, the
arrays have five initialisers each, `% SK_COUNT` (`:468`, `:491`) and the `STATUS_SEGS` loops
(`:310-324`, `:459-504`) shrink with the macro.

### Weak proofs
None: every §10 command prints today and discriminates.

### Contradictions with other guides
- **09-C2-3 (MINOR).** Guides 01, 02, 04, 05, 06, 07, 08 each carry their own status-screen edit
  of the same lines ("`STATUS_SEGS 13` -> `12`", piecemeal `preview.cpp:80-85` edits; 01 and 02
  call it optional). Same end state as guide 09, conflicting edit text. Guide 09 should own it and
  the section guides should defer to it (section 7).

### Citation check
Sample 25, seed 20261130: 0 substantive errors, two loose ranges (section 7). Outside the sample:
09-C2-1.

### What the author must fix
1. Correct the `preview.cpp` range to `73-87` in §2 and §4.5 (09-C2-1).
2. Add to §5/§11 that guides 01 to 08's status-screen parts are superseded by this guide, so the
   implementer does the change once (09-C2-3); fix the `brand/README.md` range (09-C2-2).

---

## Summary

| Guide | Verdict | BLOCKER | MAJOR | MINOR |
|---|---|---|---|---|
| 10-web-shell.md | PASS WITH GAPS | 0 | 4 | 11 |
| 09-device-screen.md | PASS | 0 | 0 | 3 |

What held up: the asset table against the independent graph (46 names, 0 real disagreements); the
`menu.html` and `admin.js` "afters" (applied with asserts and loaded in a browser by sceptic C;
read again here); `tools/pagetest/run.sh` on a copy with every removal and guide 10's test edits
(exit 0; visitor_writes 7, admin_session 15, ui_update 14, cast_ui 33; setuptest 39/16/11);
40 + 25 sampled citations with no substantive error; guide 09's tables entry by entry.

**The five findings to fix first**

1. **10-C2-3** Guide 10 asks the firmware to filter `hiddenPages`; that makes old home pages
   show Chat, Books and Files. Replace with the release sceptic's "add the nine removed keys" fix. MAJOR.
2. **10-C2-1** Guide 10 tells the firmware guides to delete `/api/menu`; settled is keep it,
   all six `false`. MAJOR.
3. **10-C2-2** Guide 10 §7 claims an all-false `/api/menu` cleans up old home pages; Books, Files
   and Chat are outside `TILE_KEYS`. MAJOR.
4. **10-C2-4** Guide 10's word proof prints 169 lines after the work and cannot match "Translate",
   "Emulator", "Audiobooks", "recipes". MAJOR.
5. **10-C2-13** Keep a Gallery visitor-upload test (guide 06's retarget, 12 passed here) rather
   than deleting the Files block outright. MINOR.
