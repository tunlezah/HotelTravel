# Sceptic C: review of guides 05 (Books), 09 (device screen), 10 (web shell), 16 (docs and licensing)

Baseline `ecaa43cd209c3cfedd163482529b4a0f952d3acd`. Reviewer's private copy and scripts:
`/tmp/claude-0/-home-user-travel/0e8f1b1d-e67c-5d5a-a860-4bf3e8a5e6de/scratchpad/sceptics/C`
(`tree/` is the baseline, `tree09/` has guide 09's edits applied, `work/` holds the scripts and
their output). Nothing in the repository was changed except this file.

Status: **in progress**. Sections are appended as each guide is finished. A section that is not
here yet has not been reviewed yet; do not read its absence as a pass.

---

## 0. The asset graph, rebuilt independently (batch check 1)

**Result: no asset that guides 01 to 08 or guide 10 delete is loaded by a kept page. No BLOCKER
here.** Guide 10's table is right on all 32 top-level assets and both folders.

How it was done (scripts in the scratch dir, `work/graph.py`, `work/reach.py`,
`work/deletions.py`):

1. Walked every `.html`, `.js`, `.css`, `.json` under `SD_Card_Template` outside the twelve
   sample folders (83 files outside `assets/maps`, 71 of them parsed).
2. Two kinds of edge. Structured: `<script src>`, `<link href>`, `fetch()`, `XMLHttpRequest.open`,
   `import()`, `import ... from`, `new Worker`, `importScripts`, `serviceWorker.register`,
   CSS `url()`, `.src =`, `setAttribute('src')`, `workerSrc`, and any `load*()` helper call
   (448 loads). Brute force: every tracked template file whose basename appears as a whole token
   in the source text (298 edges). The brute-force pass is what catches paths passed to loader
   helpers and paths built in pieces.
3. Reachability from the thirteen kept roots, never walking through a removed page.
4. By hand, every `createElement('script')`, `loadScript*`, `import(`, `Worker`, `'/assets/' +`
   in kept files, to catch concatenated paths.
5. In a browser (Playwright, private copy `tree10/` with all 16 removed pages and all 24
   removed assets deleted and guide 10's edits applied): `menu`, `movies`, `shows`, `music`,
   `songs`, `playlist`, `queue`, `gallery`, `admin`, `filebrowser` load with **no page error and
   no 404 for any static file**, and a search on the home screen fetches only
   `Movies`, `Shows`, `Gallery` (Music was hidden in the test config) index files.

What the kept roots reach:

| Asset | Kept loader (my graph) | Lazy? |
|---|---|---|
| `assets/plyr.css`, `plyr.min.js` | `movies.html:10,18`, `shows.html:9,17`, `gallery.html:11,13` | no |
| `assets/plyr.svg` | `nomad-utils.js:748` (`fetch`) | yes, on first player |
| `assets/nomad-cast.js` | `movies.html:16`, `shows.html:15` | no |
| `assets/nomad-marks.js` | `movies.html:14` (used `:673`), `shows.html:13` (used `:808`) | no |
| `assets/nomad-files.js` | `admin.html:1399`, `filebrowser.html:13` | no |
| `assets/nomad-crypto.js` | `admin.html:1400`, `nomad-utils.js:369` | yes, at sign-in |
| `assets/nomad-qr.js` | `admin.js:2643` | yes, WiFi QR |
| `nomad-settings.js` | `theme-boot.js:337-342` | yes, Appearance |
| `theme-manager.js` | every page, and `nomad-settings.js:111-124` | yes |
| `assets/nomad-zim.js` | `menu.html:340` only | yes, on search focus; inside `try/catch` (`menu.html:339-352`), so a missing file is a 404 and a `null`, not a broken search |

The fourteen libraries the coordinator named:

| Library | Any kept loader? | Evidence |
|---|---|---|
| `jszip.min.js` | no | only `epub.html:17`, `archive.html:973,1090` |
| `pako.min.js` | no | only `comics.html:15` |
| `fzstd.min.js` | no kept page. **Yes outside the template**: `tools/card-tools/dev/cardzip.py:58` copies it into the tools zip | `archive.html:15`, `zim-sw.js:14` |
| `uncompress.js` | no | only `comics.html:16` |
| `unzipit.min.js` | no | only `assets/nomad-docs.js:112`, `assets/nomad-model.js:267` |
| `libunrar.js`, `.mem` | no | only `assets/uncompress.js:79-80` |
| `pdf.min.js`, `pdf.worker.min.js` | no kept page. The firmware names the worker: `JcorpNomadProject.ino:7294` | `pdf.html:15`, `archive.html:914-915`, `nomad-pdf-reader.js:247` |
| `epub.min.js` | no | `epub.html:18`, `archive.html:974,1091` |
| `jquery.min.js` | **nobody at all** | whole-repo grep: the file, `THIRD-PARTY-NOTICES.md:38`, and a CSS class string at `ino:5395` |
| `nomad-marks.js` | **yes: Movies and Shows** | above |
| `nomad-readaloud.js` | no | only `epub.html:294` |
| `nomad-crypto.js` | **yes: admin and sign-in** | above; also `tools/setuptest/pagetest.mjs:16` |
| `nomad-qr.js` | **yes: admin** | above |
| Plyr | **yes: Movies, Shows, Gallery** | above; also `tools/pagetest/cast_ui_test.mjs:19,23` |

Gallery has no "download as zip": its download is a plain link to
`/media?file=...&download=1` (`gallery.html:1210,1328,1347`). Music reads no tags with a library:
the only "metadata" is the browser's `MediaMetadata` for the lock screen (`music.html:602`).
Neither page references `JSZip`, `pako`, `fzstd`, `unzipit`, `Uncompress`, `pdfjsLib`, `ePub` or
`jQuery` (symbol grep over all kept files: zero hits).

Every action guides 01 to 08 take on a template asset, against my reach set (`work/deletions.py`):
all DELETE rows are outside the reach set; all eight reached assets are KEEP or untouched. No
kept file appears in any guide's `ui-removed.txt` list (108 path lines in fenced blocks across
all sixteen guides checked).

Loose ends the graph shows (none is a broken kept page):

- **G-1 (MINOR, guide 10).** Consumers outside the template are not in guide 10's "Loaded by"
  column: `tools/card-tools/dev/cardzip.py:58` (`nomad-zim.js`, `fzstd.min.js` are copied into
  the tools zip, so deleting them breaks `check-zip.sh` unless `cardzip.py` changes first; guides
  02, 14 and 15 do cover it), `ino:7294` (`pdf.worker.`), `tools/uitest/make_vectors.py:36`
  (`/assets/zim-frame.js` as a fixture name; guide 14 covers it).
- **G-2 (MINOR).** Who deletes what when two guides share an asset is settled everywhere except
  in wording: `epub.min.js`, `jszip.min.js`, `pdf.min.js`, `pdf.worker.min.js`,
  `nomad-epub-guard.js` are KEEP-SHARED in guide 02 and DELETE in guide 05 (05 deletes);
  `unzipit.min.js` is KEEP-SHARED in 05, 06 and 08 with "whoever lands second deletes it"
  (`06:210-217`, `08:553`); `placeholder.jpg` is KEEP-SHARED in 05 and DELETE in 10;
  `jquery.min.js` is DELETE in 10 while guide 16 (§5.1 note 1) and guide 14 (`:191`, `:592`) say
  no guide owns it. An implementer reading only 16 or 14 would think nobody does.
- **G-3 (MINOR, guide 10).** Count: guide 10 says 887 removes against the 512 limit. 887 is the
  number of interface *files* that go (919 today, 32 stay: recounted). The list also carries the
  one line already in `tools/ui-removed.txt` (`/Nomad-Card-Tools.zip`), so the list is **888**.
  Guide 14 says 886 (it keeps `placeholder.jpg` and `jquery.min.js`) "or 887". The three numbers
  describe three different sets; the design conclusion (far over 512) is the same.

---

## docs/media-only-cleanup/sections/05-books.md

Verdict: **PASS WITH GAPS**

The search is the best of the four: my blind search (1,111 hits in 87 files) found no file the
guide should name and doesn't, and only one firmware hit away from its citations. The indexer
edits are exact. The gaps are a firmware special case it says doesn't exist, three line ranges
that stop short of a function's end, a Usage fix that throws data away, and proofs with holes.

### Misses

- **05-1 (MAJOR). The firmware's PDF-worker special case, `JcorpNomadProject.ino:7281-7296`.**
  The `/assets/*` handler gives `/assets/pdf.worker.*` its own CSP:
  `const bool pdfWorker = url.startsWith("/assets/pdf.worker.");` (`:7294`), used at `:7295`,
  with comments at `:7283` (`"/assets/foliate/vendor/pdf.mjs"`), `:7289` ("the PDF.js worker")
  and `:7292-7293`. The guide never cites these lines, and §3.2's notes say "Nothing in the
  firmware names any of these assets". Guide 10 (§5, "Firmware `/assets/pdf.worker.` policy")
  hands the line to guide 05; guide 12 (E9, `12:387-389`) has the edit. Left as guide 05 has it,
  a dead Books branch runs on every asset request, and guide 05's firmware proof (§10) does not
  search for it.
- **05-2 (MAJOR). Audiobooks: the advice to people who have them is wrong by omission.**
  §1 and §12.5 say only Books plays `.m4b` and that keeping audiobooks is "new Music work". True
  for `.m4b` only. Music lists `.mp3 .m4a .flac .aac .ogg .wav .opus .alac .aiff`
  (`songs.html:82`, `playlist.html:71`; search `menu.html:290`), which is **six of the seven**
  audiobook types (`books.html:683`). The firmware treats them as timed media
  (`ino:1390-1391`) and has a MIME type for `.m4a` (`ino:3311`) but none for `.m4b`. So an
  audiobook in `.mp3`/`.m4a`/`.flac`/`.ogg`/`.wav`/`.aac` plays in Music once its folder is moved
  from `/Books` to `/Music`, and a `.m4b` plays once renamed `.m4a` (same container). What is
  lost is the audiobook player's extras (speed, ±15 s, sleep timer, per-file resume, part
  auto-advance). §7's release note ("your files in /Books stay and can be reached or deleted in
  the admin file browser") should say this. Guide 16's README status line (§4.1 edit 3) has the
  same gap.
- **05-3 (MINOR).** `README.md:184` (Quick Start step 3: "Place media in `/Movies`, `/Shows`,
  `/Books`, ...") is not in §9. Guide 16 replaces `:178-197` whole, so it is covered there.

### Errors

- **05-4 (MAJOR). Three delete ranges stop before the end of the function.** Applied by line
  number they leave a syntax error:
  - §4.1 d: "delete `isMediaFile` `:1351-1376`". The closing `}` is `ino:1377`. Guide 11 has
    `1351 to 1377` (`11:234`). (This is the guide's optional "better" variant.)
  - §4.4: "`build_index.py` `:80-97` delete `is_comic_folder`". The function is `:80-99`
    (`:98-99` are `except Exception:` / `return False`). Guide 15 has `80-99` (`15:240`). Left
    behind, the two lines make `build_index.py` unimportable, which takes `add_media.py`,
    `pictures.py`, `nomad-tools.py` and `tools/card-tools/run.sh` with it.
  - §4.4: "`:155-162` `_cover_from`". The function is `pictures.py:156-163`; `:155` is a blank
    line and `:163` is `return True`. Guide 15 has `156-163`.
  An implementer who deletes "the function" is fine; one who deletes "the lines" breaks CI. Both
  are caught at once by the compiler or `card-tools/run.sh`.
- **05-5 (MINOR). Smaller wrong ranges.** `pictures.py` docstring "`:546-547`" is `:544-545`.
  "`README.md:226-233` ... (8 lines + blank)": the `/Books` block is `:226-234` and the blank is
  `:235` (guide 16 has `226-235`); as written, `    How to Train Your Dragon.jpg` (`:234`) is
  left behind.
- **05-6 (MINOR).** §4.1 e5: "`/api/index?path=/Books` answers as a path that will never be
  built". On a field card the old `/.system-index/Books.index.ndjson` still exists, and
  `ino:8323`/`:8343` serve an existing index before the `willBuildThisFile` test, so the stale
  index is served for ever. Harmless (no kept page asks), but not what the guide says.
- **05-7 (MINOR).** `nomad-icons.js:19-20` is marked "optional", yet §10's second web grep
  (`'books'`) prints `nomad-icons.js:19` until it is done. Either the edit is required or the
  exception must be listed.

### Unsafe edits

- **05-8 (MAJOR). `NomadUsage.h`, §6.4: "v2, old v1 page counts ignored".** See batch check 10
  at the end. The edit compiles, but (a) it throws away every unit's all-time page counts for
  Movies, Shows, Music and Gallery, which the other guides preserve; (b) v2 is still an array by
  position, so the next change to `kMenuPages` has the same bug again; (c) an older firmware that
  boots after a rolled-back update reads the v2 array by its own 13 positions and puts Gallery's
  count on Books. Do not apply this version.
- The ten riskiest edits were read against the file as a compiler would:
  - e1 (`ino:1613-1626`), e2 (`:1652-1656`), e3 (`:1847-1848`), e4 (`:1920-1926`): quotes match
    the file exactly; results are whole; the three `isBooks*` variables have no other use
    (`grep`: only `:1613-1615`, `:1620-1624`); `isComicFolder` has no caller left
    (`:1653,1848,1921,3162`). **The `isRoot` rule (`:1618-1619`) is kept.**
  - OPDS (`:2844-2853`, `:3043-3047`, `:3061-3069`, `:3080-3083`, `:3085-3250`, `:7084`,
    `:7097-7098`): every use of `rfc3339Now`, `opdsWrite`, `slugify`, `absURL`, `handleOPDS*` is
    inside the deleted ranges (whole-firmware grep). `xmlEscape` is kept, correctly
    (`NomadDLNA.cpp:20,340-357`).
  - `:7403`, `:7412`, `:8520-8523`, `:5836`, `:5851`, `:6180`, `:7338-7353`, `:2470-2479`,
    `:2528`: quotes match; results are whole.
- **"Byte-identical for every non-Books folder": confirmed on the PC twin.** I applied the
  Books edits to a copy of `build_index.py` and indexed the same fixture card (the sample
  Movies, Shows, Music, Gallery, a `/Books` with a comic folder, a `/Movies/Extras` with four
  pictures, a root file) with both versions: `Movies`, `Shows`, `Music`, `Gallery` and `root`
  index files are `cmp`-identical, and the root index still lists
  `{"t":"d","n":"Books","p":"/Books"}`. The device side could not be run here; the code reading
  agrees (the only changed output is the third `%s`, empty for every path not under `/Books/`).

### Weak proofs

All seven greps in §10 print something today (11, 16, 92, 144, 47, 111 and 12 lines), so they
are real tests. Holes:

- **05-9 (MAJOR). `python3 -I tools/card-tools/add_media.py --rules | grep -i book` prints
  nothing today.** With `-I` the script cannot import its neighbours
  (`ModuleNotFoundError: No module named 'nomad_common'`, on stderr), so the pipe is empty before
  and after. Without `-I` it prints 7 lines today. As written the check always passes.
- **05-10 (MINOR). The firmware grep is too narrow.** It would not catch, if left behind:
  `ino:7283-7294` (05-1), `ino:246` ("book feed"), `:1369-1371`, `:1380`, `:7389` ("books,
  archives,"), the `.cbz/.cbr` MIME lines `:3321-3322`, or `NomadStatus.cpp:71,77` ("Books",
  "Readarr" in comments: the pattern wants `"Books"` in quotes). Add
  `pdf\.worker|PDF\.js|\.cb[zr]|\bbooks?\b|readarr` with the `.pdf`/`.epub` MIME lines,
  `bookmarks` and `ibook.info` as exceptions.
- **05-11 (MINOR). The tools grep can never print nothing.** `tools/nomadfw.py:115`
  (`EllipticCurvePublicKey`) matches `epub` under `-i` and is not in the allowed list. After
  guide 09, `tools/screen/preview/preview.cpp` also matches `/Books` (09's new comment).
- **05-12 (MINOR).** The index comparison is a manual step on a device. The PC twin makes it a
  two-minute scripted check (as above); say so.

### Contradictions with other guides

- **Usage counts** (05-8): 05 says ignore v1; 11 maps v1 positions; 01, 04, 06, 13 save by name.
- **`.epub` MIME, `ino:3304`.** 05 keeps `.epub` and `.pdf` (§4.1 k); **guide 11 deletes
  `.epub`** (E-M1, `11:351-362`: "Nothing kept plays or shows them"). `nomad-files.js:58` offers
  **Open** on `.epub` as well as `.pdf` (`MEDIA` regex; `:241` opens `/media?file=`). 05 is right
  to keep it: with the line gone, the kept file browser's Open hands a phone
  `application/octet-stream` instead of a book. If 11's deletion is wanted, `epub` must also
  leave `nomad-files.js:58`, and no guide says so.
- **`isMediaFile` range**: 05 `1351-1376`, 11 `1351-1377` (05-4).
- **`/Books` left on field cards.** 05 recommends a new line in `shouldSkipIndexingPath`
  (module B). Guide 11 adds none and says a `/Books` opened by an admin "now builds a recursive
  (depth 10) nested index ... exactly how every other non-bucket folder behaves" (`11:284-290`).
  Guide 12 says the cost "is unchanged, not worse" and leaves a skip for all old folders as an
  owner decision (`12:939-941`, `:1078`). 05's reading of the code is the right one for Books:
  `immediateEnqueueTopLevelTask` (`ino:6180-6206`, run at every boot from `:6380`) queues every
  top folder that is not a bucket, so once `"Books"` leaves `:6180` an old `/Books` is walked at
  depth 10 where today it is walked at depth 0 with comic folders skipped. That is worse, not
  unchanged. But the same holds for `/Files`, `/Games`, `/Cookbook` and `/Workshop`, and 05's
  line fixes only Books. **Decide once for all old folders**; a Books-only skip is inconsistent.
- **Card tools, against guide 15** (batch check 4): same edits to the firmware-matched core;
  different on four points. See the end.
- **`check_pages.py`.** 05 edits it (drop the reader checks, keep the games block until guide
  04). Guide 10 deletes it "with or after 05 and 08". It reads `games.html` (04) and walks
  `archive.html` (02), not anything of 08's: see 10-9.
- **Old progress rows on phones.** 05: "No cleanup code". Guide 10 (§4.2 step 5) purges
  `epub/pdf/comic/audio` rows in `NomadProgress._all()`.
- **`books` icon.** 05: delete (optional). Guide 10 (§4.3): keep, "`menu.html` draws it". It
  doesn't (10-6).
- **`.m4b` in `admin.js:1794`.** 05 drops it; guide 10's edit of the same block leaves it.
- **Status screen.** 05 sets `STATUS_SEGS 12` (or `SK_COUNT`); guide 09 sets `5` and adds a
  `static_assert`. See batch check 7.
- **`menu.html`.** Every line 05 edits is also edited by guide 10 §4.1, which goes further on the
  same lines (`:888`, `:903`, `:1144`, `:1246`, `:1316-1335`). Both use baseline line numbers, so
  only one can be applied by number. Guide 10 names itself owner (§5); 05 doesn't defer to it.
- **`README.md:50`.** 05 and 16 give different new sentences for the same line.

### Citation check

Seed 20261129, 26 citations drawn from 592 extracted (`work/cites.py`, `work/sample.py`).
**1 wrong**: `pictures.py:546-547` (the docstring is `:544-545`). The other 25 are exact,
including all the firmware ranges. Found outside the sample while checking edits: the three
short ranges in 05-4 and `README.md:226-233`.

### What the author must fix

1. Add `ino:7281-7296` (the `pdf.worker.` CSP branch and its comments), correct the "nothing in
   the firmware names these assets" note, and extend the firmware proof (05-1, 05-10).
2. Replace §6.4 with the by-name format and the frozen v1 order, as guides 01, 04, 06 and 13
   have it (05-8).
3. Fix the three function ranges and the two small ones (05-4, 05-5).
4. Rewrite the audiobook advice and the release note (05-2).
5. Fix the `add_media.py --rules` proof (drop `-I`, or run it from `tools/card-tools`) and the
   `nomadfw.py` false hit (05-9, 05-11).
6. Settle with guides 11, 12 and 15: `.epub` MIME, the old-folder skip, `_walk_images`,
   `nomad_common.py:373`; and say that guide 09 owns the status screen and guide 10 owns
   `menu.html`.

