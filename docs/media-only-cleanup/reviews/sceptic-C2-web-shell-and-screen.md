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

Status: **in progress**. Sections are appended as each check is finished.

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
- `menu.html` then fetches nothing but `/api/ui-config` (and its file fallback) and the four
  index files. The guide's claim "after its edit nothing reads `/api/menu`" is right.
- Leftovers: `menu.html:82` (dead CSS, section 2). The comments at `:948` and `:956` are covered by
  steps 12 and 13 although sceptic C's script did not apply them.

(The task's "`TILE_KEYS` and the `runSix` probe list are paired by position" is true of the code,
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

