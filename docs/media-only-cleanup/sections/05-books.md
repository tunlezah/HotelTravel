# 05 Books / digital library: removal guide

Baseline commit `ecaa43cd209c3cfedd163482529b4a0f952d3acd` (branch `claude/eloquent-cannon-q4twuw`), researched
2026-11-29. Every `path:line` below is at that commit.

**Summary.**
- **What goes:** the Books shelf with its audiobook player (`books.html`), the comic/webtoon reader
  (`comics.html`), the EPUB reader with read aloud (`epub.html`), the PDF reader (`pdf.html`), 12 vendor and
  reader scripts in `assets/`, the OPDS catalogue (`/opds/root.xml`, `/opds/books.xml`), every `/Books`
  special case in the firmware indexer (comic-folder detection, depth 0), the Books entries in the menu,
  admin, status screen and usage counters, the card tools' Books bucket and "Covers for books" job, two
  browser test suites, and the 8 sample files in `SD_Card_Template/Books/`.
- **How big:** 27 tracked files deleted (about 52.5 MB, 49.3 MB of it sample books), about 33 files edited,
  7 regenerated; 2 OPDS routes and 9 page URLs removed; 16 paths for `tools/ui-removed.txt`.
- **Biggest risk:** the indexer edits. `writeNDIndexForDir` is the one function every section is indexed by,
  and the PC tool `build_index.py` must stay byte-for-byte equal to it. Second risk: `/config/usage.json`
  stores page counts **by position in `kMenuPages`**, so taking `"books"` out of that array moves every
  later page's count onto the wrong name on units in the field (see 6.4 and 12).
- **Not Books-only, keep:** `assets/nomad-marks.js` (Movies and Shows attach it), the `marksOff` setting,
  `xmlEscape()` (DLNA uses it), `NomadTextReply`/`NomadWalkBudget`, the `.pdf`/`.epub` MIME lines of
  `nomadMediaMime()` (the admin file browser opens them), the `book` icon (admin file browser).

---

## 1. What this feature is

**Visitor.** A **Books** tile on the home screen (`menu.html:240`) opens `/books` (`books.html`): a cover
grid of `/Books`, a Continue row, folder pop-ups, an action sheet ("Read PDF", "Read EPUB", "Read comic",
"Listen", "Download"), and a bottom **audiobook player** (speed, ±15 s, sleep timer, lock-screen controls,
bookmarks, auto-advance through a book split into part files). Readers:
- `epub.html` + `assets/nomad-epub-reader.js`: epub.js (with JSZip) reading `/media?file=` in ranges, pages
  or scroll, font size, contents, bookmarks, and **read aloud** (`assets/nomad-readaloud.js`, the phone's
  `speechSynthesis`). Every chapter is cleaned by `assets/nomad-epub-guard.js` (security fix 6.3). The page
  carries its own strict CSP `<meta>` (`epub.html:10`).
- `pdf.html` + `assets/nomad-pdf-reader.js`: pdf.js 3.11.174 (`pdf.min.js`, worker `pdf.worker.min.js`),
  `isEvalSupported: false`, page ranges, bookmarks; own CSP `<meta>`.
- `comics.html`: `.cbz` read by ranges and inflated with `DecompressionStream` or `pako.min.js`; `.cbr` via
  `uncompress.js` → `libunrar.js` + `libunrar.js.mem`; a folder of 3+ images is one comic; webtoon (scroll)
  or paged, LTR/RTL.
- The home screen's **search** indexes `/Books` and opens results in the readers (`menu.html:1316-1335`);
  its **Continue** row lists EPUB/PDF/comic/audiobook progress from `NomadProgress` (`menu.html:958-978`).

**Admin.** A "Books" row in Pages (hide, downloads off) (`admin.js:1633`, `:1641`), "Books" and
"Audiobooks" tiles in library statistics (`admin.js:1854-1855`), "Books" in Usage (`admin.js:2692`), and a
Books slice with its own icon and colour on the device screen's card-usage ring (`NomadStatus.cpp:64`,
`:77`).

**Reading apps.** An OPDS 1.x catalogue at `http://<ip>/opds/root.xml` → `/opds/books.xml`, a recursive walk
of `/Books` listing `.epub`/`.pdf` (and comic folders pointing at a `/comicreader.html` that has never
existed) (`JcorpNomadProject.ino:3085-3250`, routes `:7097-7098`). No page links to it.

**End to end.** Page → `GET /api/index?path=/Books` (NDJSON from `/.system-index/Books.index.ndjson`,
nested `Books__<name>.nested.ndjson`) built by `writeNDIndexForDir` with Books rules (depth 0, `"comic":true`
on comic folders, comic folders not descended) → files through `/media?file=` (`handleRangeRequest`) →
card `/Books/...`. Direct `/Books/...` URLs are routed to the ranged handler (`ino:7403`).

**Audiobooks** live **under `/Books`** (not `/Music`): `books.html:683` `AUDIO_EXTS = .mp3 .m4b .m4a .ogg .wav
.aac .flac`, played by the Books page's own `<audio>`. `.m4b` is recognised only by Books pages and Books
tools (`books.html:683`, `:1101`, `admin.js:1794`, `build_index.py:91`, `media_types.py:47`,
`pictures.py:76`, `ino:1423`, and `files.html:254`, which guide 06 removes). The firmware serves `.m4b` as
`application/octet-stream` (no line in `nomadMediaMime`, `ino:3303-3324`) and does not count it as timed
media (`ino:1382-1393`).

---

## 2. Inventory

| Path | Action | What | Evidence |
|---|---|---|---|
| `SD_Card_Template/books.html` | DELETE | Books shelf + audiobook player | read in full 560-1659 |
| `SD_Card_Template/comics.html` | DELETE | comic/webtoon reader | `:9-16` loads, `:452`, `:545-775`, `:1183-1256` |
| `SD_Card_Template/epub.html` | DELETE | EPUB reader page, CSP meta | `:1-20`, `:291-331` |
| `SD_Card_Template/pdf.html` | DELETE | PDF reader page, CSP meta | `:10-15`, `:248-285` |
| `SD_Card_Template/assets/epub.min.js` | DELETE | epub.js | loaded by `epub.html:18`, `archive.html:974,1091` (guide 02) |
| `SD_Card_Template/assets/jszip.min.js` | DELETE | JSZip | `epub.html:17`, `archive.html:973,1090` (guide 02) |
| `SD_Card_Template/assets/pdf.min.js` | DELETE | pdf.js | `pdf.html:15`, `archive.html:914` (guide 02) |
| `SD_Card_Template/assets/pdf.worker.min.js` | DELETE | pdf.js worker | `nomad-pdf-reader.js:247`, `archive.html:915` |
| `SD_Card_Template/assets/libunrar.js` | DELETE | RAR for `.cbr` | `uncompress.js:80` only |
| `SD_Card_Template/assets/libunrar.js.mem` | DELETE | its memory image | `uncompress.js:79` only |
| `SD_Card_Template/assets/uncompress.js` | DELETE | archive wrapper | `comics.html:16` only |
| `SD_Card_Template/assets/pako.min.js` | DELETE | inflate for `.cbz` | `comics.html:15` only |
| `SD_Card_Template/assets/nomad-epub-guard.js` | DELETE | chapter script stripper | `epub.html:19`, `archive.html:977,1096` |
| `SD_Card_Template/assets/nomad-epub-reader.js` | DELETE | EPUB reader logic | `epub.html:331` only |
| `SD_Card_Template/assets/nomad-pdf-reader.js` | DELETE | PDF reader logic | `pdf.html:285` only |
| `SD_Card_Template/assets/nomad-readaloud.js` | DELETE | read aloud | `epub.html:294` only |
| `SD_Card_Template/Books/` (8 files) | DELETE | sample books | `git ls-files SD_Card_Template/Books` |
| `tools/pagetest/epub_guard_test.mjs` | DELETE | EPUB guard browser test | `:1-30` |
| `tools/pagetest/reader_csp_test.mjs` | DELETE | readers-under-CSP browser test | `:1-40` |
| `tools/screen/icons/k-books.svg` | DELETE | status-screen Books icon source | `icongen.py:52-53` globs `icons/` |
| `SD_Card_Template/assets/nomad-marks.js` | KEEP-SHARED | bookmarks/notes | `movies.html:14,673`, `shows.html:13,808` |
| `SD_Card_Template/assets/unzipit.min.js` | KEEP-SHARED (not Books) | zip reader | not loaded by any Books page; `nomad-docs.js:112` (guide 06), `nomad-model.js:267` (guide 08) |
| `SD_Card_Template/placeholder.jpg` | KEEP-SHARED (decide in guide 04/brand) | default cover | `ino:3167,3220` (OPDS, removed here), `games.html:368` (guide 04), `brand/README.md:13,27-28` |
| `firmware/JcorpNomadProject/JcorpNomadProject.ino` | EDIT | OPDS, indexer, routes, registries | section 4.1 |
| `firmware/JcorpNomadProject/NomadStatus.h` | EDIT | `SK_BOOKS`, `STATUS_SEGS` | `:30-34` |
| `firmware/JcorpNomadProject/NomadStatus.cpp` | EDIT | Books kind, icon, colour | `:26,62-86,172-182` |
| `firmware/JcorpNomadProject/NomadUsage.h` | EDIT (shared, see 6.4) | positional page counts | `:25,94,104-105,148-149` |
| `firmware/JcorpNomadProject/NomadBrand.h` | EDIT | comment names OPDS | `:4` |
| `firmware/JcorpNomadProject/NomadSD.cpp` | EDIT | comment names OPDS | `:317` |
| `firmware/JcorpNomadProject/nomad_status_icons.c` | REGENERATE | `nomad_icon_k_books` | `:1849-1874` |
| `SD_Card_Template/menu.html` | EDIT | tile, search, Continue | section 4.2 |
| `SD_Card_Template/admin.js` | EDIT | Pages, stats, Usage | `:1633,1641,1794-1795,1841-1855,2692` |
| `SD_Card_Template/nomad-utils.js` | EDIT | page key, progress migration | `:503-507,584-586,672-697` |
| `SD_Card_Template/master.css` | EDIT | `--audio-height` | `:115` |
| `SD_Card_Template/movies.html` | EDIT (comment) | "as Shows and Books do" | `:629` |
| `SD_Card_Template/shows.html` | EDIT (comment) | "like movies/books" | `:98` |
| `SD_Card_Template/nomad-icons.js` | EDIT (optional) | `books`, `headphones` icons | `:19-20` |
| `SD_Card_Template/Travel-Card-Tools.zip` | REGENERATE | card tools zip | `tools/card-tools/check-zip.sh` |
| `tools/guardtest/guardtest.cpp` | EDIT | fixtures naming removed files | `:161,220` |
| `tools/pagetest/check_pages.py` | EDIT (or DELETE with guide 04) | reader static checks | read in full |
| `tools/pagetest/links_test.mjs` | EDIT (or DELETE with guide 08) | epub-guard filter test | `:32-40` |
| `tools/pagetest/run.sh` | EDIT | runs the suites | `:2-4,14,16,21` |
| `tools/screen/preview/preview.cpp` | EDIT | uses `SK_BOOKS` | `:83-85` |
| `tools/card-tools/media_types.py` | EDIT | Books bucket and lists | `:14,34-35,41,44-47,142-156` |
| `tools/card-tools/build_index.py` | EDIT | Books indexing rules | `:29-30,80-97,112-120,142-143,202-207,238,253-254` |
| `tools/card-tools/add_media.py` | EDIT | unpacked-comic rule | `:149-156` |
| `tools/card-tools/pictures.py` | EDIT | "Covers for books" job | section 4.4 |
| `tools/card-tools/optimize_images.py` | EDIT | strings name Books | `:3,7,10,28,31` |
| `tools/card-tools/nomad_common.py` | EDIT | card heuristic uses `Books` | `:373` |
| `tools/card-tools/nomad-tools.py` | EDIT | menu strings | `:34,46` |
| `tools/card-tools/README.md` | EDIT | Books rules, covers job | `:46,104-111,273,286-287,302-308` |
| `tools/card-tools/docs/screens/{02-main-menu,10-add-media-pick-folder,20-check-card-fresh,40-pictures,61-rebuild-index}.png` | REGENERATE (shared) | screenshots show Books | viewed |
| `README.md` | EDIT | features, folders, formats | `:8,50,66,226-233,298` |
| `docs/INSTALL.md` | EDIT | folder list | `:705` |
| `THIRD-PARTY-NOTICES.md` | EDIT | vendor and sample rows | `:39-41,50,54-55,62,91-92,100-101` |
| `todo.md` | EDIT | unlicensed samples item | `:126-132` |
| `todo-plan.md` | EDIT | points at `nomad-epub-reader.js:276`, `Books/` copy | `:82,529` |
| `brand/README.md` | EDIT | copies placeholder into `Books/` | `:13,28` |
| `docs/security-fixes/README.md` | EDIT (note) | 6.3 row and phase notes | `:27,36,49,76` |
| `docs/security-fixes/6.3-untrusted-documents-and-admin-session.md` | EDIT (note) | reader half superseded | 54 mentions |

---

## 3. Whole files and folders to delete

27 tracked files, 52,482,000 bytes approx. (sizes from `wc -c`).

### 3.1 Pages (4 files, 154,327 B)

`books.html` (77,913), `comics.html` (53,331), `epub.html` (12,663), `pdf.html` (10,420).

Pass D, every reference to the four pages outside themselves:
- `menu.html:240` (tile), `:975-978` (Continue), `:1318-1320`, `:1334-1335` (search) → edited in 4.2.
- `files.html:269-270` (links to `/pdf.html`, `/epub.html`) → `files.html` is deleted by guide 06.
- `ino:2528` (`pageIndexForFile`), `ino:7338,7348-7349,7352-7353` (`kPageRoutes`) → edited in 4.1.
- `nomad-utils.js:507` (`pageKey` maps `epub`, `pdf`, `comics` to `books`) → edited.
- `master.css:115` comment, `movies.html:629`, `shows.html:98` comments → edited.
- `tools/pagetest/check_pages.py` (opens `epub.html`, `pdf.html`), `reader_csp_test.mjs` → edited/deleted.
- `docs/security-fixes/*` historical mentions → section 9.
Nothing kept loads, iframes or fetches these pages. `index.html`, `appleindex.html`, `admin.html`,
`filebrowser.html`, `gallery.html`, `music.html`, `songs.html`, `playlist.html`, `queue.html`, `watch.html`,
`theme-customization-ui.html` have no reference (grep in Pass D, command in 13).

### 3.2 Assets: the asset-by-page table

Every asset any Books page loads, against every kept page. "—" means no reference. Columns for pages being
removed by other guides are on the right; their use does **not** keep an asset alive. Source: grep for each
basename in `SD_Card_Template` (excluding `EmulatorJS/`, `assets/maps/`), every hit read.

| Asset (bytes) | Books pages | movies | shows | music | songs | playlist | queue | gallery | menu | index | appleindex | admin(.html/.js) | filebrowser (+nomad-files.js) | watch | theme pages | archive (g.02) | files/docview/nomad-docs (g.06) | cookbook/workshop/nomad-model (g.08) | Verdict |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| `epub.min.js` (231,094) | `epub.html:18` | — | — | — | — | — | — | — | — | — | — | — | — | — | — | `:974,1091` | — | — | DELETE |
| `jszip.min.js` (97,630) | `epub.html:17` | — | — | — | — | — | — | — | — | — | — | — | — | — | — | `:973,1090` | — | — | DELETE |
| `pdf.min.js` (320,004) | `pdf.html:15` | — | — | — | — | — | — | — | — | — | — | — | — | — | — | `:914` | — | — | DELETE |
| `pdf.worker.min.js` (1,087,212) | `nomad-pdf-reader.js:247` | — | — | — | — | — | — | — | — | — | — | — | — | — | — | `:915` | — | — | DELETE |
| `libunrar.js` (825,842) | via `uncompress.js:80` | — | — | — | — | — | — | — | — | — | — | — | — | — | — | — | — | — | DELETE |
| `libunrar.js.mem` (63,072) | via `uncompress.js:79` | — | — | — | — | — | — | — | — | — | — | — | — | — | — | — | — | — | DELETE |
| `uncompress.js` (8,190) | `comics.html:16` | — | — | — | — | — | — | — | — | — | — | — | — | — | — | — | — | — | DELETE |
| `pako.min.js` (46,859) | `comics.html:15` | — | — | — | — | — | — | — | — | — | — | — | — | — | — | — | — | — | DELETE |
| `nomad-epub-guard.js` (4,704) | `epub.html:19` | — | — | — | — | — | — | — | — | — | — | — | — | — | — | `:977,1096` | — | — | DELETE |
| `nomad-epub-reader.js` (21,569) | `epub.html:331` | — | — | — | — | — | — | — | — | — | — | — | — | — | — | — | — | — | DELETE |
| `nomad-pdf-reader.js` (16,979) | `pdf.html:285` | — | — | — | — | — | — | — | — | — | — | — | — | — | — | — | — | — | DELETE |
| `nomad-readaloud.js` (12,241) | `epub.html:294` | — | — | — | — | — | — | — | — | — | — | — | — | — | — | — | — | — | DELETE |
| `nomad-marks.js` (9,308) | `books.html:581`, `comics.html:14`, `epub.html:293`, `pdf.html:251` | `:14,673` | `:13,808` | — | — | — | — | — | — | — | — | (`marksOff` switch `admin.js:1639,1673,1743`) | — | — | — | — | — | — | **KEEP-SHARED** |
| `unzipit.min.js` | not loaded by Books | — | — | — | — | — | — | — | — | — | — | — | — | — | — | — | `nomad-docs.js:112` | `nomad-model.js:267` | not Books' (guides 06/08) |
| shared root files (`master.css`, `theme-boot.js`, `theme-manager.js`, `nomad-utils.js`, `nomad-icons.js`, `Logo.png`) | all four | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ | | | | KEEP |

Notes:
- `EmulatorJS/data/compression/libunrar.js` is EmulatorJS's own copy, not `assets/libunrar.js`
  (`EmulatorJS/data/compression/libunrar.js:116`); guide 04's business.
- `uncompress.js:82,84` would load `jszip.js` and `libuntar.js` (never shipped); only `'rar'` is requested
  (`comics.html:1256`).
- Nothing in the firmware names any of these assets (`git grep` over `firmware/`: no hits except the
  guardtest fixture `/assets/epub.min.js`, `tools/guardtest/guardtest.cpp:161`, edited in 4.3).
- `nomad-marks.js` is KEEP: its header (`nomad-marks.js:2-3`) says "a time in audio or video", and Movies
  (`movies.html:237` button `videoMarksBtn data-marks`, `:673-678`) and Shows (`shows.html:221`, `:808-813`)
  attach it. The admin switch `ui-marks` is labelled "Video bookmarks", "In the Movies and Shows player"
  (`admin.html:1198-1199`), stored as `marksOff` (`admin.js:1639,1673,1743`), honoured by
  `NomadUI.applyFeaturePolicy` (`nomad-utils.js:542-559`, hides `[data-marks]`), defaulted and filtered by the
  firmware (`ino:2462-2463`, `:2578-2580`). **Keep all of `marksOff`.** Music and Gallery do not use marks.
  Owner decision "Bookmarks/notes": evidence says **keep**. Only its comment examples name books
  (`nomad-marks.js:1-9`): optionally reword the example key to `'/Movies/Dune.mp4'`.

### 3.3 Sample content `SD_Card_Template/Books/` (8 files, 51,739,956 B)

| File | Bytes | Licence state |
|---|---|---|
| `All Top Comics 6.cbz` | 11,644,915 | **no recorded source** (`todo.md:126-132`, `THIRD-PARTY-NOTICES.md:98-101`) |
| `All Top Comics 6.jpg` | 902,886 | no recorded source |
| `MobyDick.epub` | 812,583 | Project Gutenberg #2701 (`THIRD-PARTY-NOTICES.md:91`) |
| `MobyDick.jpg` | 801,728 | cover, unrecorded (not in notices) |
| `PlaceholderEbook.jpg` | 48,092 | copy of `placeholder.jpg` (`brand/README.md:28`) |
| `PlaceholderEbook.pdf` | 25,954 | no recorded source; its copy `Files/PlaceholderEbook.pdf` is guide 06's |
| `TheIliad.jpg` | 451,939 | cover, unrecorded |
| `TheIliad.pdf` | 37,051,859 | Internet Archive, public domain (`THIRD-PARTY-NOTICES.md:92`) |

Pass D: `git grep` for each basename: only `THIRD-PARTY-NOTICES.md:91-92,100-101`, `todo.md:129`,
`todo-plan.md:82`, `brand/README.md:13,28` (all edited in 9) and `reader_csp_test.mjs` (deleted; it opens the
sample books). These files are **not** in the signed interface manifest (`tools/ui-manifest.py:75-83`
`interface_path`: root files and `/assets`, `/emulatorjs` only), so deleting them changes nothing on cards in
the field. Deleting them removes the unlicensed comic and PDF, which closes most of `todo.md` section 4's
Books part.

### 3.4 Tests and tool sources

- `tools/pagetest/epub_guard_test.mjs` (7,855 B): tests `nomad-epub-guard.js` with `jszip.min.js` +
  `epub.min.js` (`:22-24`). Run by `tools/pagetest/run.sh:16` under an `[ -e ]` guard.
- `tools/pagetest/reader_csp_test.mjs` (5,326 B): loads `pdf.html`, `epub.html` and the sample books. Run by
  `run.sh:21` under an `[ -e ]` guard.
- `tools/screen/icons/k-books.svg` (1,041 B): only consumer is `icongen.py` (directory glob, `:52-53`), output
  `nomad_icon_k_books` used only by `NomadStatus.cpp:26,64`.

---

## 4. Edits, file by file

Order: firmware 4.1 (builds after each step if the steps inside a bullet are done together), web 4.2,
tests 4.3, card tools 4.4, then regenerate (4.5).

### 4.1 `firmware/JcorpNomadProject/JcorpNomadProject.ino`

**a. OPDS routes, `:7084`, `:7097-7098`.** Delete line 7084 `    //OPDS Endpoint (LIVE NOW!)` and lines
7097-7098:
```cpp
    server.on("/opds/root.xml", HTTP_GET, handleOPDSRoot);
    server.on("/opds/books.xml", HTTP_GET, handleOPDSBooks);
```

**b. OPDS handlers and helpers.** Delete, in one step (they only call each other):
- `:2844-2853` `String rfc3339Now() {...}` and the blank line 2854. Only callers `:3133,3190,3231`
  (OPDS). `NomadSD.cpp:319` has its own `NOMAD_REFERENCE_EPOCH`; it does not call this.
- `:3043-3046` `// Stream a chunk of text to save RAM` + `void opdsWrite(...)`.
- `:3047` comment `//(OPDS thing, MUST FIX THIS ...)`. **Keep `xmlEscape()` `:3048-3059`**: `NomadDLNA.cpp:20`
  declares it `extern` and uses it at `:340-357,650`. Put a true comment above it instead:
  `// XML text escaping, for the DLNA replies (NomadDLNA.cpp)`.
- `:3061-3069` `String slugify(...)` and the blank line after it (only OPDS: `:3165,3214`; the Python
  `slugify` in `map_tiles.py:222` is unrelated).
- `:3080-3083` `String absURL(...)` and one blank line (only OPDS).
- `:3085-3250` `handleOPDSRoot` and `handleOPDSBooks`. Line 3251 `String urlDecode(` stays.
Keep `updateClientCount()` `:3071-3078`, `nomadLocalIP()` (9 users), `urlencode()` (5 users),
`NomadTextReply` (`:3981`, `:8227`), `NomadWalkBudget` (`:5399`), `NOMAD_NET_CARD_WAIT_MS` (6 other users).

**c. Comments naming OPDS/books feed.**
- `:246` `that byte left each time, on the network task: an 18 KB book feed takes 8.7 s and a full` → `that
  byte left each time, on the network task: an 18 KB reply takes 8.7 s and a full`.
- `:2898` `// every generated URL (OPDS, m3u, DLNA) uses this: the assigned STA address` → `// every generated
  URL (m3u, DLNA) uses this: the assigned STA address`.

**d. `isComicFolder` prototype and definition.** All callers (`:1653,1848,1921,3162`) go in steps b and e.
- Delete `:193-194`:
  ```cpp
  struct NomadWalkBudget;
  static bool isComicFolder(const String &dirPath, NomadWalkBudget *walk = nullptr);
  ```
  (the forward declaration only served this prototype; the struct is defined at `:195`).
- Delete `:1395-1441` (`static bool isComicFolder(...) {...}` through its closing `}` and blank line).
- Delete `:1443-1448` `static bool isBookFormat(...)`: it has **no caller at baseline** (dead).
- `:1352-1376` `isMediaFile()` also has no caller at baseline (dead). Minimal edit: delete its book lines
  `:1369-1371`:
  ```cpp
    // Books / Documents / Archives (PDF and EPUB primary,CBZ works, CBR will not)
    if (ext == ".pdf"  || ext == ".epub" || ext == ".txt"  || ext == ".html" || ext == ".htm"
     || ext == ".cbz"  || ext == ".cbr"  || ext == ".azw3" || ext == ".mobi") return true;
  ```
  and fix the comment `:1380` "isMediaFile() also covers images and books" → "isMediaFile() also covers
  images". Better (owner's call, zero risk since nothing calls it): delete `isMediaFile` `:1351-1376` and
  rewrite `:1379-1381` to "Audio or video a player pulls with Range requests over minutes. Not images: the
  grids fetch every cover through /media, and counting those would mark the box as streaming on every
  scroll." Do not touch `isTimedMediaExtension` `:1382-1393` (used `:3358,3602,7404`).

**e. The shared indexer `writeNDIndexForDir` — exact code.** These edits only change behaviour for paths
equal to `/Books` or starting with `/Books/`. Every other path takes the same branch it took before.

*e1. `:1613-1626`.* Current:
```cpp
  bool isBooks = (normPath == "/Books");
  bool isBooksSubfolder = normPath.startsWith("/Books/") && normPath.indexOf('/', 7) < 0;
  bool isBooksComicFolder = normPath.startsWith("/Books/") && normPath.indexOf('/', 7) > 0;
  int maxDepth = 10;

  if (isRoot) {
    maxDepth = 0;
  } else if (isBooks) {
    maxDepth = 0;
  } else if (isBooksSubfolder) {
    maxDepth = 0;
  } else if (isBooksComicFolder) {
    maxDepth = 0;
  }
```
Result:
```cpp
  int maxDepth = 10;

  if (isRoot) {
    maxDepth = 0;
  }
```
Leave `isShows`, `isShowSubfolder`, `isShowSeasonFolder`, `isMusicSubfolder` (`:1609-1612`) alone; they are
already unused at baseline, not this guide's job.

*e2. prepass `:1652-1656`.* Current:
```cpp

    if (path.startsWith("/Books/") && isComicFolder(path)) {
    Serial.printf("[Index] Detected comic folder, skipping contents: %s\n", path.c_str());
    return;
    }
```
Delete those five lines (the blank 1652 and 1653-1656), so `}` of the skip block (`:1651`) is followed by the
blank line and `File d = SD_MMC.open(path);`.

*e3. writepass `:1847-1848`.* Current:
```cpp
    if (shouldSkipIndexingPath(path)) return;

    if (path.startsWith("/Books/") && isComicFolder(path)) return;

    File d = SD_MMC.open(path);
```
Result:
```cpp
    if (shouldSkipIndexingPath(path)) return;

    File d = SD_MMC.open(path);
```

*e4. directory line `:1920-1926`.* Current:
```cpp
    } else {
    bool isComic = full.startsWith("/Books/") && isComicFolder(full);
    int pos = snprintf(g_lineBuf, GLOBAL_INDEX_BUF,
    "{\"t\":\"d\",\"n\":\"%s\",\"p\":\"%s\"%s}\n",
    escName, escPath, isComic ? ",\"comic\":true" : "");
    if (!emitLine(pos)) { e.close(); break; }
    }
```
Result (byte-identical output for every non-Books directory, which always had `""` in the third `%s`):
```cpp
    } else {
    int pos = snprintf(g_lineBuf, GLOBAL_INDEX_BUF,
    "{\"t\":\"d\",\"n\":\"%s\",\"p\":\"%s\"}\n",
    escName, escPath);
    if (!emitLine(pos)) { e.close(); break; }
    }
```
Nothing kept reads `"comic"` (only `books.html:913,972`, `comics.html:1193`; `NomadDLNA.cpp` has no
`comic`). The `build_index.py` twin is edited in 4.4 so PC and device still agree.

*e5. Recommended (module B, see 7): skip a leftover `/Books` folder.* Without it, a card in the field that
still has `/Books` is indexed as an ordinary top-level folder (`immediateEnqueueTopLevelTask` `:6193-6207`
queues every non-bucket top folder) at depth 10, and comic folders of hundreds of page images are now
walked in full. `shouldSkipIndexingPath` `:874-878`, current:
```cpp
static bool shouldSkipIndexingPath(const String &path) {
  if (isFilesystemNoisePath(path)) return true;
  if (path.startsWith("/Archive")) return true;             // large ZIM archives, not media
  return false;
}
```
Result (guide 02 may change the `/Archive` line in the same function; apply both):
```cpp
static bool shouldSkipIndexingPath(const String &path) {
  if (isFilesystemNoisePath(path)) return true;
  if (path.startsWith("/Archive")) return true;             // large ZIM archives, not media
  if (path == "/Books" || path.startsWith("/Books/")) return true;   // the old Books section: not indexed
  return false;
}
```
Effect: `/api/index?path=/Books` answers as a path that will never be built (`:8323-8324`
`willBuildThisFile` false), `enqueueIndexUpdateForPath` refuses it (`:6108-6111`), the boot scan logs it as
skipped (`:6188-6191`), and the root index still lists the `/Books` folder name (entries are counted and
written before the recursion's skip test, `:1693-1698`). Do **not** add `Books` to `build_index.py`'s `SKIP_FOLDERS` (that would drop the
entry from the PC-built root index and its signature would no longer match the device's).

**f. Bucket lists.**
- `:5835-5839` `triggerIndexingIfNeeded`: current `filePath.startsWith("/Movies/") || filePath.startsWith("/Books/") ||`
  → `filePath.startsWith("/Movies/") ||`.
- `:5851` indexWorker: `{ "/Shows", "/Music", "/Movies", "/Books", "/Gallery", ...` → drop `"/Books", `.
- `:6087` comment: drop `"/Books", ` from the list.
- `:6180` boot scan: `{ "Shows", "Music", "Movies", "Books", "Gallery", ...` → drop `"Books", `.
- `:8301`, `:8305` comments: `(e.g., "/", "/Books", "/Movies")` → `(e.g., "/", "/Movies")`;
  `(e.g., "/Books/SeriesName")` → `(e.g., "/Music/Album")`.

**g. Reindex dispatcher `:8520-8523`.** Delete:
```cpp
    } else if(p == "/Books"){
      buildBucketIndex("/Books", true);
    } else if(p.startsWith("/Books/")){
      buildBucketIndex("/Books", true);
```
so `} else if(p.startsWith("/Shows/")){ ... }` is followed by `} else {`. Delete the orphan comment `:8621`
`// GET /api/books -> List all CBZ/CBR files in /Books directory recursively` and the blank line after it
(no such route exists).

**h. Catch-all routing `:7403`, `:7412`.**
- `:7403` `if (url.startsWith("/Books/") || url.startsWith("/Archive/") ||` → `if (url.startsWith("/Archive/") ||`
  (guide 02 removes the Archive clause; whoever is second makes it `if (isTimedMediaExtension(routeLower) ||
  request->hasHeader("Range") || ...`).
- `:7389` comment "Direct links to big, seeked files go to the ranged handler: books, archives," → drop "books, ".
- `:7412` `url.startsWith("/Movies") || url.startsWith("/Music") || url.startsWith("/Books") ||` → drop
  `|| url.startsWith("/Books")` (keep the line's other terms).
Result: an old `/Books/x.pdf` link with an extension is still served by `sendSdFile` (`:7411` `url.indexOf('.') > 0`);
the admin file browser reaches `/Books` through `/media` regardless.

**i. Page routes `:7338`, `:7348-7349`, `:7352-7353`.** Delete the entries
`{ "books", "/books.html" },`, `{ "comic", "/comics.html" },`, `{ "comics", "/comics.html" },`,
`{ "epub", "/epub.html" },`, `{ "pdf", "/pdf.html" },`.

**j. Page registry `:2455-2541`.**
- `:2470-2471` `kMenuPages`: drop `"books", `. `:2478-2479` `kMenuPageNames`: drop `"Books", ` (the two arrays
  are parallel by index, `sendPageOff` `:2542`).
- `:2528` `pageIndexForFile` table: drop `{ "/books.html", "books" }, `.
- `:2521-2522` comment "Readers (epub, pdf, comics) and Watch together are not pages of their own on the menu
  and stay reachable." → "Watch Together is not a page of its own on the menu and stays reachable." (guide 03
  edits it again if `watch.html` goes).
- Bit positions are computed from names at run time (`pageBit` `:2480-2483`), and `.system-ui.json` stores
  names, so the shift is safe **except** in `NomadUsage.h` (6.4).

**k. MIME `:3303-3324` `nomadMediaMime`.** Keep `.epub` and `.pdf` (`:3304-3305`): the admin file browser
opens them through `/media` (`nomad-files.js:58` `MEDIA` includes `pdf|epub`, `:227`). Delete `.cbz`/`.cbr`
(`:3321-3322`): nothing kept opens comics (`nomad-files.js:58` excludes them); they then download as
`application/octet-stream`.

### 4.1b Other firmware files

- `NomadStatus.h:31-34`: current
  ```c
    SK_MOVIES = 0, SK_SHOWS, SK_MUSIC, SK_BOOKS, SK_GALLERY, SK_GAMES, SK_MAPS, SK_ARCHIVE,
    SK_COOKBOOK, SK_WORKSHOP, SK_TRANSLATE, SK_FILES, SK_OTHER, SK_COUNT
  };
  #define STATUS_SEGS 13   // one piece for every kind, so a big kind is never folded into Other
  ```
  → drop `SK_BOOKS, ` and make `#define STATUS_SEGS 12` (it must equal `SK_COUNT`, `ino:5235`). Writing
  `#define STATUS_SEGS SK_COUNT` saves the other guides (maps, archive, games, cookbook, workshop,
  translate, files) from touching it again. Kinds are not persisted anywhere (`git grep SK_` shows only
  `NomadStatus.*`, `ino:5220-5237`, `preview.cpp`).
- `NomadStatus.cpp:26` delete `LV_IMG_DECLARE(nomad_icon_k_books);`. `:64` `{ "Music", &nomad_icon_k_music },
  { "Books", &nomad_icon_k_books },` → `{ "Music", &nomad_icon_k_music },`. `:77` delete
  `0x8e2222,   // Books    Readarr red`. `:71-72` comment → "Shows, Movies and Music take the colours of the
  apps that fetch them (Sonarr, Radarr, Lidarr: their logos), the rest one hue each." `:176` drop
  `{ "Books", SK_BOOKS },`. A field card's `/Books` then counts as Other on the ring (desired: it still uses
  space).
- `NomadUsage.h`: see 6.4 (shared with every guide that edits `kMenuPages`).
- `NomadBrand.h:4` "its maker, the OPDS catalogue reading apps show, the pages the firmware builds" → "its
  maker, the pages the firmware builds".
- `NomadSD.cpp:317-318` "uses the same fixed epoch plus uptime as the OPDS timestamps." → "uses a fixed epoch
  plus uptime."
- `NomadDLNA.cpp`: no change. Confirmed it does not serve books: `BUCKETS` is `/Movies`, `/Shows`, `/Music`,
  `/Gallery` only (`:292-299`).
- `NomadActivity.h`: no change. Activity notes a reply only when `isMediaStream || download`
  (`ino:3922-3923`): an EPUB/PDF read is not activity, an `.mp3/.m4a` audiobook was (as music is).
  Nothing Books-specific in the file (`NomadActivity.h:81` "Chromebook" is a user-agent name).
- `NomadGuard.h` / `NomadGuardWeb.h`: no Books rule. Visitor pages are gallery/files/cookbook/games
  (`NomadGuard.h:302-308`). The 6.3 CSP sandbox (`nomadDocNeedsSandbox`, `NomadGuard.h:409-418`, used
  `ino:7439`) is about HTML/SVG in people's folders and stays. The readers' CSPs were `<meta>` tags in the
  deleted pages; the firmware sets no reader CSP (`sendSdFile` `csp` parameter is only ever `"sandbox"`).
- `NomadDNS.cpp:40` `"ibook.info"` is an Apple captive-portal probe domain: **keep**.

### 4.2 Web interface

**`SD_Card_Template/menu.html`** (shared with guides 06/08 for Files/Cookbook/Workshop parts):
- `:114` delete the `.ic-book { ... }` rule (only user is the Books tile).
- `:240` delete the Books tile `<a class="tile" href="/books" data-bucket="Books">...</a>`.
- `:284` `const BUCKETS = ['Movies','Shows','Music','Books','Gallery',...]` → drop `'Books',`.
- `:292` delete `const RE_BOOK  = /\.(pdf|epub|mobi|azw3|txt)$/i;` and `:592` its classify line
  `if(RE_BOOK.test(name) || RE_BOOK.test(path)) return { kind:'file', subtype:'book', ... };`.
- `:612-616` delete the `if(low.startsWith('/books/')){ ... }` block in `previewPathFromItemPath`.
- `:744` delete `const book  = v.files.find(x => x.subtype === 'book');`; `:748-749` delete
  `} else if(book){ entries.push({ ... subtype:'book' ... });`; `:753` `if(bucketName !== 'Movies' &&
  bucketName !== 'Books'){` → `if(bucketName !== 'Movies'){`.
- `:784` delete `combineMap(byBucket['Books'] || [], 'Books');`. `:872` delete
  `addMissingFilesFromBucket('Books');`. `:879` delete `else if(p.includes('/books/')) e.bucket = 'Books';`.
- `:888` `for(const b of ['Movies','Books','Games','Cookbook','Workshop'])` → drop `'Books',`.
- `:903` `(e.bucket === 'Movies' || e.bucket === 'Books' || e.bucket === 'Games' ||` → drop
  `e.bucket === 'Books' || `.
- `:958` `KIND_NAMES`: drop `epub: 'Book', pdf: 'PDF', comic: 'Comic', audio: 'Audiobook'` → `{ film: 'Film',
  episode: 'Show' }`. `:967` delete the `if(e.k === 'audio' && parts.length > 3) ...` line. `:975-978` delete
  the `epub`, `pdf`, `comic`, `audio` cases of `continueUrl`. Because `renderResume` keeps only items whose
  `continueUrl` is non-null (`:996`), old book progress on phones simply stops showing.
- `:983` comment: drop `, /Books/<name>.jpg`.
- `:1144` `if(bucket === 'movies' || bucket === 'shows' || bucket === 'books' || bucket === 'games'){` →
  drop `bucket === 'books' || `.
- `:1246` `BUCKET_ORDER`: drop `Books:3, ` (numbers need not be consecutive).
- `:1316-1320` delete the comment line and the three `epub`, `pdf`, `cbz|cbr|cb7` entries of `READER_FOR`
  (the `docview` entry is guide 06's; if guide 06 removes Files, `READER_FOR`/`readerUrlFor` go entirely).
- `:1330-1335` current:
  ```js
  if(item.bucket === 'Files' || item.bucket === 'Books'){
    const reader = readerUrlFor(p);
    if(reader){ window.location.href = reader; return; }
    // audiobooks play on the Books page. anything else in Files opens there, in its folder
    if(item.bucket === 'Books' && RE_AUDIO.test(p)){ window.location.href = `/books#play=${encodeURIComponent(p)}`; return; }
    window.location.href = item.bucket === 'Books' ? '/books' : `/files#open=${encodeURIComponent(p)}`;
    return;
  }
  ```
  → (guide 06 then deletes the whole block)
  ```js
  if(item.bucket === 'Files'){
    const reader = readerUrlFor(p);
    if(reader){ window.location.href = reader; return; }
    // anything else in Files opens there, in its folder
    window.location.href = `/files#open=${encodeURIComponent(p)}`;
    return;
  }
  ```
- Keep `RE_AUDIO` (`:290`, used for Music `:590`).

**`SD_Card_Template/admin.js`:**
- `:1633` `['books',   'Books'],   ['gallery',  'Gallery'],  ['files', 'Files'],` → `['gallery',  'Gallery'],  ['files', 'Files'],`.
- `:1641` `DL_PAGES`: drop `'books', `.
- `:1794` `audio: [...'.m4b', ...]`: drop `'.m4b', ` (only Books plays it; songs/playlist do not list it,
  `songs.html:82`, `playlist.html:71`). `:1795` delete `book:  [...]`.
- `:1841` `for (const b of ['Movies', 'Shows', 'Music', 'Books', 'Gallery', 'Files', 'Games'])` → drop `'Books', `;
  `:1844` `const [movies, shows, music, books, gallery, filesRows, games] = results;` → drop `books, `;
  `:1854-1855` delete the `['Books', ...]` and `['Audiobooks', ...]` rows.
- `:2692` `Usage.NAMES`: drop `books: 'Books', `.
- Keep `marksOff`/`ui-marks` (`:1639,1673,1743`, `admin.html:1198-1199`).

**`SD_Card_Template/nomad-utils.js`:**
- `:503-507`: comment "A page's key is its folder name in lower case, the book readers count as books." →
  "A page's key is its folder name in lower case; the Music tabs count as music."; mapping
  `({ epub: 'books', pdf: 'books', comics: 'books', songs: 'music', playlist: 'music', queue: 'music' })` →
  `({ songs: 'music', playlist: 'music', queue: 'music' })`.
- `:584-586` comment → "Progress for films and episodes, so episode lists and the menu's Continue row can show
  it without knowing each page's own format."
- `:672-697` delete the two `try { ... } catch(e){}` blocks that migrate `nomad_resume_store_v1` (audiobooks)
  and `nomad_epub_progress_*`, `nomad_pdf_progress_*`, `comic_page_*`. Line 671 `} catch(e){}` (end of the
  watch-store block) and `:698 this._save(v);` stay.
- Every page loads `nomad-utils.js?v=55`; bump the `?v=` in every kept page in the same commit if the
  project's convention requires it (pages are `no-cache` with an ETag, so it is not needed for correctness).

**Others:** `master.css:115` delete `--audio-height: 0px; /* books.html sets the live value */` (only users
`books.html:135,877`). `movies.html:629` "(as Shows and Books do)" → "(as Shows does)". `shows.html:98`
"(like movies/books)" → "(like movies)". `nomad-icons.js:19-20` optional: delete `'books'` and `'headphones'`
(no kept user; `book` at `:18` is used by `nomad-files.js:61` and stays). `nomad-marks.js:6` example comment
optional.

### 4.3 Tests

- `tools/guardtest/guardtest.cpp:161` `T(guest("/assets/epub.min.js") == NW_ADMIN);` →
  `T(guest("/assets/plyr.min.js") == NW_ADMIN);` (a path rule; keep the case, change the example).
  `:220` `T(guest("/Books/x.epub") == NW_ADMIN);` → `T(guest("/Music/x.mp3") == NW_ADMIN);`. `:156`, `:233`,
  `:339` use `.pdf` under `/Files` as generic fixtures; guide 06 decides.
- `tools/pagetest/check_pages.py`: delete the reader checks `:62-99` (the `getDocument`, `ePub(`, `epub.html`,
  `nomad-epub-guard.js`, `CSP_PAGES` loops) and the docstring bullets `:7-13`. Keep `page_policy()` and the
  `games.html` block only if guide 04 keeps games; if guide 04 removes `games.html` the whole file goes,
  plus `run.sh:15`.
- `tools/pagetest/links_test.mjs:32-40`: delete the `nomad-epub-guard.js` block. If guide 08 removes
  `workshop.html`, the file is empty: delete it **and** `run.sh:14`, which runs it without an `[ -e ]`
  guard (`node "$here/links_test.mjs"`) and would fail.
- `tools/pagetest/run.sh`: `:2-4` header → drop "the static checks on every PDF/EPUB entry point, and ... the
  EPUB guard in a real browser against the shipped epub.js"; delete `:16` and `:21`.
- `tools/screen/preview/preview.cpp:83-85` → 
  ```cpp
      m.seg[5] = { SK_GAMES, 2600 }; m.seg[6] = { SK_GALLERY, 9900 };
      m.segN = 11; m.seg[7] = { SK_TRANSLATE, 3900 }; m.seg[8] = { SK_WORKSHOP, 2500 };
      m.seg[9] = { SK_FILES, 60 }; m.seg[10] = { SK_COOKBOOK, 6 };
  ```
  (other guides drop their kinds next). Not run by CI (`firmware.yml:82` list).
- No other suite uses Books as a fixture: `git grep -i 'book|epub|pdf|comic'` over `tools/` outside card-tools
  hits only the files above, `zimtest.cpp:185,443` and `zim_*_test.mjs` (ZIM PDFs, guide 02).

### 4.4 Card tools (`tools/card-tools/`, then rebuild the zip)

- `media_types.py`: `:14` delete the `Books ...` docstring row; `:34-35` comment → "Extension lists, named per
  page instead of merged because the pages disagree: Gallery plays .ogg video and Movies plays .mkv."; delete
  `:41` `IMAGE_BOOK`, `:44-47` `BOOK`, `COMIC`, `AUDIOBOOK`; delete the `Bucket(folder="Books", ...)` at
  `:142-156`. No other module uses these names except `pictures.py` (below).
- `build_index.py`: `:29-30` drop `"/Books", `; `:80-97` delete `is_comic_folder` (after moving it, below);
  `:112-120` → 
  ```python
  def determine_max_depth(norm_path: str) -> int:
      """Determine recursion depth matching firmware logic exactly"""
      if norm_path == "/":
          return 0
      return 10
  ```
  `:142-143` delete; `:202-207` →
  ```python
                          if item.is_dir():
                              entry = f'{{"t":"d","n":"{json_escape(name)}","p":"{json_escape(full_path)}"}}\n'
                              f.write(entry)
                              write_entries(item, depth + 1)
  ```
  `:238` delete the `"/Books"` row of `_NESTED`; `:253-254` delete. Optionally bump `VERSION` `:25`.
- `add_media.py:149-156` delete the unpacked-comic block (comment and `if bucket.folder == "Books" ...`
  through `continue`).
- `pictures.py` (the cover generator for books lives here):
  - `_walk_images` `:545-558` calls `build_index.is_comic_folder` for **Movies, Shows and Games** too: a folder
    with 3+ pictures and no `.pdf/.epub/.azw3/.mobi/.mp3/.m4a/.m4b/.flac` is skipped by "Shrink covers". To
    keep that behaviour exactly, move the function here as `_page_folder(dir_path)` (body of
    `build_index.py:80-97` unchanged) and call it at `:556`; update the docstring `:546-547` ("A folder of
    pages (3+ pictures and nothing else that plays) is skipped: its pictures are not covers"). If the owner
    prefers the simpler rule, delete the test instead, knowing a Movies "extras" folder of stills would then
    be shrunk.
  - Delete the book-cover job: `:323` header through `:492` (`_plan_book_covers`, `_ZIP_IMAGES`, `_none_path`,
    `_load_none`, `_save_none`, `_zip_first_image`, `_epub_cover`, `_pdf_tool`, `_pdf_cover`,
    `_make_book_cover`) but **keep `_image_stems`** `:325-329`, changing its signature to
    `def _image_stems(d: Path, exts) -> set[str]:` (the stills job passes `mt.IMAGE_MOVIE`, `:514,517`).
  - `:155-162` `_cover_from` and `:34 import io` become unused: delete. `:37 posixpath`, `:42 tempfile`,
    `:43 zipfile`, `:44 xml.etree.ElementTree as ET`, `:47 unquote` become unused: delete. Keep `shutil`
    (`:168-169`).
  - `:76` delete `AUDIO_ART`; `:73` `COVER_FOLDERS`: drop `("Books", 1), `; `:77` `JOBS`: drop `"covers", `.
  - Optional: `_frame`'s `art` parameter and `_VF_ART` `:183-215` serve only audiobook art; remove them.
  - `_plan` `:656-662`: delete `covers = ...`, `cant = ...`, the `"covers"` and `"covers_cant"` keys.
  - `_rows` `:684-692`: delete the covers block.
  - `run` `:760` "covers in Movies, Shows, Books and Games" → "covers in Movies, Shows and Games"; `:771-779`
    delete the `if "covers" in chosen:` block; `:793` `if {"covers", "stills"} & set(chosen):` →
    `if "stills" in chosen:`; `:806` help → "only these folders out of Movies,Shows,Games".
  - Docstring `:6` "The first three only add files" → "The first two only add files"; delete `:14-16`
    ("Covers for books ..."); `:19` "Movies, Shows, Books and Games covers" → "Movies, Shows and Games covers";
    `:20` delete "Comics kept as a folder of pages are left alone." (or reword to the `_page_folder` rule);
    `:23-25` → "Needs Pillow. Clips and film stills need ffmpeg. Without it those items are skipped and the list
    says so."; `:28` example `--jobs previews,covers` → `--jobs previews,stills`.
  - Field effect: a card's `/Books/.nomad-no-cover.json` (written by `_save_none`) is left behind; harmless.
- `optimize_images.py:3,28`: "Movies, Shows and Books" → "Movies, Shows and Games" (the real
  `COVER_FOLDERS`); `:7` drop "covers for books that have none, "; `:10` `--dirs Movies,Books` →
  `--dirs Movies,Shows`; `:31` example likewise, "all three" stays correct.
- `nomad_common.py:373` `("Movies", "Shows", "Books")` → `("Movies", "Shows", "Music")`.
- `nomad-tools.py:34` "Copy films, shows, music, books, photos, games and more" → drop "books, "; `:46`
  "Gallery previews, missing book covers, film stills and smaller covers." → "Gallery previews, film stills and
  smaller covers."
- `README.md`: `:46` drop "books, "; `:104-105` delete the "Covers for books" bullet; `:108` "Movies, Shows,
  Books and Games" → "Movies, Shows and Games"; `:111` "The first three" → "The first two"; `:273` delete the
  `/Books` table row; `:286-287` delete the comic bullet; `:302-303` "for *Pictures* to make stills and
  audiobook covers" → "for *Pictures* to make stills"; `:306-308` delete the poppler/PyMuPDF bullet.
- Then `bash tools/card-tools/build-zip.sh` and commit `SD_Card_Template/Travel-Card-Tools.zip`
  (`check-zip.sh` fails CI otherwise).

### 4.5 Regenerate

- `python3 tools/screen/icongen.py firmware/JcorpNomadProject/nomad_status_icons.c` after deleting
  `k-books.svg` (needs Inkscape). Each icon is emitted independently (`icongen.py:62-67`), so the expected diff
  is exactly the removal of `nomad_icon_k_books_map` and `nomad_icon_k_books` (`:1849-1875`); any other byte
  change means a different Inkscape and should be investigated, not committed blindly.
- Card-tools screenshots `02`, `10`, `20`, `40`, `61` show Books (viewed); they also show Maps, Archive,
  Games, Cookbook, Workshop, Files, Translate, so retake them once, after all guides.

---

## 5. Shared touchpoints

| Registry | Books entry | Owner of the rest |
|---|---|---|
| `kMenuPages` / `kMenuPageNames` | `ino:2470` `"books"`, `:2478` `"Books"` | every removal guide; positional in `NomadUsage.h` |
| `pageIndexForFile` | `ino:2528` `{ "/books.html", "books" }` | all |
| `kPageRoutes` | `ino:7338,7348,7349,7352,7353` | all |
| indexWorker buckets | `ino:5851` | 06 (`/Files`), 04 (`/Games`), 08 (`/Cookbook`, `/Workshop`) |
| boot-scan buckets | `ino:6180` | same |
| `triggerIndexingIfNeeded` | `ino:5836` | same |
| `shouldSkipIndexingPath` | new `/Books` line (4.1 e5) | 02 (`/Archive` line) |
| catch-all prefixes | `ino:7403`, `:7412` | 01 (`/Maps`), 02 (`/Archive`), 04, 06 |
| reindex dispatcher | `ino:8520-8523` | — |
| `UI_CONFIG_DEFAULT`, `marksOff` | keep | 03 (`watchOff`) |
| `StatusKind`/`kKinds`/`s_kindColor`/`statusKindForFolder` | `NomadStatus.h:31`, `.cpp:26,64,77,176` | 01, 02, 04, 06, 07, 08 |
| `tools/screen/icons/k-*.svg` | `k-books.svg` | same |
| `admin.js` `UI_PAGES`, `DL_PAGES`, `STAT_EXTS`, stats, `Usage.NAMES` | `:1633,1641,1794-1795,1841-1855,2692` | all |
| `menu.html` `BUCKETS`, tiles, `BUCKET_ORDER`, `READER_FOR`, `onResultClick`, Continue | 4.2 | 06 (Files, docview), 08, 04 |
| `nomad-utils.js` `pageKey` | `:507` | — |
| `NomadProgress` kinds | `epub`, `pdf`, `comic`, `audio` | Movies/Shows keep `film`, `episode` |
| `nomad-icons.js` | `books`, `headphones` | 01 (`volume-off` only used by maps) |
| card tools `media_types.BUCKETS`, `build_index.BUCKETS`/`_NESTED`, `pictures.COVER_FOLDERS`/`JOBS` | 4.4 | 04, 06, 08 |
| `tools/pagetest/run.sh`, `check_pages.py`, `links_test.mjs` | 4.3 | 04 (games CSP), 08 (workshop `safeLink`) |
| `.system-ui.json` (template) | none: Books is shown by default (`hiddenPages` lacks `books`) | others |
| `/api/menu` | none (`ino:4310-4315` has no `books` key) | others |
| `THIRD-PARTY-NOTICES.md` assets table | `:39-41,50,54-55,62` | 01/02/04/06/08 rows |
| `placeholder.jpg` | OPDS fallback cover (gone) | 04 (`games.html:368`), brand |
| `nomadMediaMime` | `.cbz`, `.cbr` | keep `.pdf`/`.epub` for the admin file browser |

---

## 6. Firmware impact

### 6.1 Routes removed

| Method | Path | Handler | Line |
|---|---|---|---|
| GET | `/opds/root.xml` | `handleOPDSRoot` | `ino:7097`, def `:3085` |
| GET | `/opds/books.xml` | `handleOPDSBooks` | `ino:7098`, def `:3117` |
| GET | `/books.html`, `/books` | `serveProtectedFile` lambda | `ino:7338`, loop `:7361-7372` |
| GET | `/comics.html`, `/comic`, `/comics` | same | `:7348-7349` (`/comics.html` was registered twice) |
| GET | `/epub.html`, `/epub` | same | `:7352` |
| GET | `/pdf.html`, `/pdf` | same | `:7353` |
No `/api/*` route is Books-only; `/api/books` never existed (`:8621` is an orphan comment). `/api/index`,
`/api/reindex`, `/media`, `/listfiles` stay (shared).

### 6.2 Tasks, memory, NVS, settings, card files

- No task, timer, queue or mutex is Books-only. `handleOPDSBooks` held `sdMutex` for up to
  `NOMAD_WALK_BUDGET_MS` (1.5 s) on the network task (`ino:3120-3125`, `:3139`); that goes.
- No global buffer is Books-only. The OPDS reply was a heap `NomadTextReply` per request.
- No NVS key. No settings key. UI config key: `"books"` may appear in `hiddenPages`/`dlOff` of an existing
  `/.system-ui.json`: `uiConfigBuild` drops unknown names from `dlOff`/`ulOff` (`ino:2582-2585`) but keeps
  any short string in `hiddenPages` (`:2569-2573`); harmless (`pageBit("books")` returns 0).
- Card files the firmware wrote for Books: `/.system-index/Books.index.ndjson` and
  `/.system-index/Books__*.nested.ndjson` (index names, `ino:2078`, `:8302-8307`). They stay on field cards,
  unread. Nothing else.
- Boot-time work removed: Books bucket in the full index (`:5851`) and its per-entry `isComicFolder` calls
  (each opens a directory, `:1395-1441`), on the indexer task.
- Compile-time: `isComicFolder`'s default-argument prototype (`:193-194`) must go together with the
  definition, else an unused-function warning; nothing else depends on include order.
- Flash: removes about 150 lines of OPDS string building plus the comic detector; small (a few KB of the 3 MB
  slot). UNVERIFIED by a build (no ESP32 toolchain used here).

### 6.3 What kept code calls into Books, and what Books calls that goes dead

- Kept → Books: the indexer (4.1 e), bucket lists (4.1 f), the status ring (`statusKindForFolder`), usage page
  table, catch-all routing. All edited above.
- Books → helpers now dead: `rfc3339Now`, `opdsWrite`, `slugify`, `absURL`, `isComicFolder`. Already dead
  at baseline and Books-flavoured: `isBookFormat` (`:1443`), `isMediaFile` (`:1352`). Still used elsewhere:
  `xmlEscape` (DLNA), `urlencode`, `nomadLocalIP`, `NomadTextReply`, `NomadWalkBudget`.

### 6.4 `NomadUsage.h`: page counts are positional (shared, decide once)

`USAGE_PAGES = sizeof(kMenuPages)/...` (`:25`); `usageJson(true)` writes `"pages"` as an **array in
`kMenuPages` order** (`:104-105`) to `/config/usage.json`; `nomadUsageLoad` reads it back by index
(`:148-149`). After `"books"` (index 3) leaves `kMenuPages`, an updated unit adds the old Books count to
Gallery, Gallery's to Files, and so on. Every guide that edits `kMenuPages` causes the same shift. Fix once:
- `:94` `d["v"] = 1;` → `d["v"] = 2;   // 2: pages[] in the media-only kMenuPages order`
- `:148-149` current:
  ```cpp
      JsonArray pg = d["pages"];
      for (int i = 0; i < USAGE_PAGES && i < (int)pg.size(); i++) g_useBefore.pages[i] = pg[i] | 0;
  ```
  → 
  ```cpp
      JsonArray pg = d["pages"];
      // v1 counted pages in an older kMenuPages order: those counts would land on the wrong pages
      if ((d["v"] | 1) >= 2)
        for (int i = 0; i < USAGE_PAGES && i < (int)pg.size(); i++) g_useBefore.pages[i] = pg[i] | 0;
  ```
The admin page reads `pages` as an object from `/api/usage` (`admin.js:2692` `NAMES`), unaffected. The
other all-time totals (`boots`, `peak`, `plays`, `bytes`, `top`) are kept.

---

## 7. Units and cards already in the field

Modules: **A** (required) the removal itself; **B** (recommended) skip a leftover `/Books` in the indexer
(4.1 e5); **C** (optional) delete the stale Books index files from the card.

| What the updated unit meets | What happens | What to do |
|---|---|---|
| Old `books.html`, `comics.html`, `epub.html`, `pdf.html` and the 12 assets on the card | Signed interface update removes them if listed | Add the 16 paths below to `tools/ui-removed.txt` |
| The owner's own `/Books` content (ebooks, comics, audiobooks) | Never touched: `/Books/*` is not an interface path (`ui-manifest.py:75-83`) | Release note: "Books is gone; your files in /Books stay and can be reached or deleted in the admin file browser" |
| `/Books` folder after update | Without B: indexed every boot scan as a generic folder at depth 10, comic page folders walked in full (up to `MAX_INDEX_ITEMS` 20000, `ino:1638`). With B: skipped | Do module B |
| `/.system-index/Books.index.ndjson`, `Books__*.nested.ndjson` | Unread; admin stats no longer count them | Module C optional: leave (tiny), or delete with the file browser |
| `/Books/.nomad-no-cover.json` (card tools) | Unread | Leave |
| `/.system-ui.json` with `books` in `hiddenPages`/`dlOff` | Ignored (6.2) | Nothing |
| `/config/usage.json` v1 | Page counts misattributed | 6.4 |
| Bookmarks to `/books`, `/epub?path=`, `/pdf?path=`, `/comics?path=` | No route; extensionless URLs fall to `onNotFound` (`ino:7378-7445`): landing/captive behaviour. `/books.html` etc. answer 404 "File not found" (`sendSdFile` `:6476-6477`) | Nothing; optional: none of the kept code redirects |
| OPDS apps subscribed to `http://<ip>/opds/root.xml` | Fall to `onNotFound`; `.xml` has a dot so `sendSdFile` → 404 | Release note |
| Phone `localStorage` | `nomad:progress:v1` items of kind `epub/pdf/comic/audio` are no longer shown (menu filter `:996`) and age out (MAX 400, `nomad-utils.js:593`, `:600-606`). Left behind, harmless: `nomad_resume_store_v1`, `nomad_audio_speed`, `nomadBooksSize`, `nomadBooksAnimated_v1`, `nomad_epub_progress_*`, `nomad_epub_font_pct`, `nomad_epub_flow`, `nomad_pdf_progress_*`, `nomad_comic_mode`, `nomad_comic_direction`, `comic_page_*`, `nomad_readaloud`. `nomad_marks_v1` is **shared** (Movies/Shows): never clear it | No cleanup code (per-phone, tiny) |
| `sessionStorage` `nomadLoadGuard:/books.html` etc. (`books.html:10`) | Tab-scoped, gone with the tab | Nothing |
| Service workers, Cache Storage | None registered by Books pages (grep: no `serviceWorker`, `caches.` in the four pages or readers). `epub.min.js` bundles localForage (`THIRD-PARTY-NOTICES.md:62`); epub.js 0.3 only uses it when a `store` is configured, which `nomad-epub-reader.js` does not do. UNVERIFIED in a browser | Nothing |

**`tools/ui-removed.txt` additions (16 paths, "as the card had it"):**
```
/books.html
/comics.html
/epub.html
/pdf.html
/assets/epub.min.js
/assets/jszip.min.js
/assets/pdf.min.js
/assets/pdf.worker.min.js
/assets/libunrar.js
/assets/libunrar.js.mem
/assets/uncompress.js
/assets/pako.min.js
/assets/nomad-epub-guard.js
/assets/nomad-epub-reader.js
/assets/nomad-pdf-reader.js
/assets/nomad-readaloud.js
```
16 of the 512-remove budget (`--previous` would compute the same 16 from the last manifest; listing them is
for cards that skip a release). `jszip.min.js`, `epub.min.js`, `pdf*.js`, `nomad-epub-guard.js` may also be
listed by guide 02; count them once.

---

## 8. Tests

- **Delete:** `tools/pagetest/epub_guard_test.mjs`, `tools/pagetest/reader_csp_test.mjs`.
- **Edit:** `tools/pagetest/check_pages.py`, `links_test.mjs`, `run.sh` (4.3), `tools/guardtest/guardtest.cpp:161,220`,
  `tools/screen/preview/preview.cpp:83-85`.
- **CI:** `.github/workflows/firmware.yml` names no Books file. It still needs Playwright for
  `admin_session_test`, `visitor_writes_test`, `ui_update_test`, `cast_ui_test` (keep `package.json`,
  `browser.lock`). `card-tools/run.sh` catches a stale zip.
- **Suites that must still pass:** `tools/guardtest/run.sh`, `tools/webtest/run.sh` (no Books references:
  grep), `tools/pagetest/run.sh`, `tools/card-tools/run.sh`, `tools/uitest/run.sh`, the firmware build.
- **New checks worth adding** (e.g. at the end of `check_pages.py`, or a tiny `tools/pagetest/removed_test.sh`):
  - fail if any of the 16 paths above exists in `SD_Card_Template/`;
  - fail if `git grep -n -E "/opds/|handleOPDS|isComicFolder|\"comic\":true" -- firmware tools/card-tools` hits;
  - in `tools/card-tools/tests`, assert `"Books" not in [b.folder for b in media_types.BUCKETS]` and
    `"/Books" not in build_index.BUCKETS`.

---

## 9. Documentation and strings

| Where | Now | Do |
|---|---|---|
| `README.md:8` | "films, shows, music and books play" | → "films, shows, music and photos play" |
| `README.md:50` | "the PDF and e-book readers don't run a document's scripts, HTML and SVG files ... are sandboxed" | → "HTML and SVG files from the card's folders are sandboxed, and no page on Travel can read the admin's sign-in." |
| `README.md:66` | Digital Library bullet | delete |
| `README.md:226-233` | `/Books` example tree | delete (8 lines + blank) |
| `README.md:298` | `- **Books:** .pdf, .epub, .cbz, .cbr` | delete |
| `docs/INSTALL.md:705` | folder list with `Books` | drop `` `Books`, `` |
| `THIRD-PARTY-NOTICES.md:39,40,41,50,54,55` | epub.js, JSZip, PDF.js, pako, uncompress.js, libunrar rows | delete (keep `unzipit` `:53` for guides 06/08; keep `:83`, EmulatorJS's own libunrar, for guide 04) |
| `THIRD-PARTY-NOTICES.md:61-62` | "core-js (MIT) and localForage (Apache-2.0) in `epub.min.js`, rangetouch and loadjs (MIT) in `plyr.min.js`" | → "rangetouch and loadjs (MIT) in `plyr.min.js`" |
| `THIRD-PARTY-NOTICES.md:91-92` | MobyDick, TheIliad rows | delete |
| `THIRD-PARTY-NOTICES.md:100-101` | "`Books/All Top Comics 6.cbz` and its cover, `Books/PlaceholderEbook.pdf` (and its copy in `Files/`)" | drop the Books items (guide 06 handles the `Files/` copy) |
| `todo.md:126-132` | unlicensed samples item | drop the two Books items and "Golden Age comics ..." clause |
| `todo-plan.md:82` | B7 lists `Books/` copy of the poster | drop "`Books/` and" |
| `todo-plan.md:529` | "`nomad-epub-reader.js:276`" | drop it from the list (file deleted) |
| `brand/README.md:13` | "the cover for a game or a book without its own" | → "the cover for a game without its own" (guide 04 may change again) |
| `brand/README.md:28` | `Books/PlaceholderEbook.jpg` in the copy loop | drop it |
| `docs/security-fixes/README.md:76` | 6.3 row's replaced advice "sign out before reading PDFs or EPUBs" | leave the history; add under the table: "The PDF/EPUB/comic readers 6.3 hardened were removed in the media-only cleanup (2026-11); its admin-session and HTML/SVG sandbox parts still apply." |
| `docs/security-fixes/README.md:27,36,49,219,265,359-362,406,428,446-447` | phase log, open items about pdf.js/epub.js | historical record: leave; mark `:359-362` (reader upgrades), `:406`, `:428` as "obsolete: readers removed" |
| `docs/security-fixes/6.3-untrusted-documents-and-admin-session.md` | 54 mentions | add a note at the top: sections on pdf.js, epub.js, reader CSPs and `nomad-epub-guard.js` describe code removed in the media-only cleanup; don't rewrite the body |
| `docs/security-fixes/6.2-*.md:29,112,123,370,466,561,589`, `6.5-*.md:72,74,499,506`, `6.4-*.md:20,524`, `R-ui-redesign-spec.md:35,98,266,277-281` | historical plans | leave (they are dated records); optional one-line "superseded" note |
| `nomad-marks.js:1-9` | example key `/Books/Moby Dick.epub` | optional reword |
| code comments | `ino:246,1380,2521,2898,7389,8301,8305,8621`, `NomadBrand.h:4`, `NomadSD.cpp:317`, `NomadStatus.cpp:71-72`, `movies.html:629`, `shows.html:98`, `master.css:115`, `nomad-utils.js:503-504,584-586`, `menu.html:983,1316,1333` | as in section 4 |
| release site `tools/release/site/*.html` | no mention (grep) | nothing |
| `LICENSING.md:67` | "`placeholder.jpg` and its copies, listed in `brand/README.md`" | stays true |

---

## 10. Proof of removal

Run from the repository root after all steps. Each must print nothing unless an exception is listed.

```sh
# files
git ls-files SD_Card_Template/Books tools/pagetest/epub_guard_test.mjs tools/pagetest/reader_csp_test.mjs tools/screen/icons/k-books.svg
git ls-files SD_Card_Template | grep -E '/(books|comics|epub|pdf)\.html$|/assets/(epub\.min|jszip\.min|pdf\.min|pdf\.worker\.min|libunrar|uncompress|pako\.min|nomad-epub-guard|nomad-epub-reader|nomad-pdf-reader|nomad-readaloud)\.js(\.mem)?$'

# firmware
git grep -n -i -E 'opds|isComicFolder|isBookFormat|rfc3339Now|slugify|absURL|SK_BOOKS|k_books|"comic"|/Books|"books"|"Books"' -- firmware
#   allowed: the new shouldSkipIndexingPath line (module B), if done

# web
git grep -n -E 'books\.html|comics\.html|epub\.html|pdf\.html|/books\b|/epub\b|/pdf\b|/comics?\b|RE_BOOK|ic-book|nomad-readaloud|nomad-epub|nomad-pdf-reader|pako|uncompress|libunrar|jszip|epub\.min|pdf\.min|nomad_resume_store_v1|nomad_epub|nomad_pdf|comic_page_|--audio-height' -- SD_Card_Template ':!SD_Card_Template/EmulatorJS'
#   allowed only while guides 02/06 are pending: archive.html, files.html
git grep -n -i -E "'books'|\"Books\"|'Books'|Audiobook|\.m4b" -- SD_Card_Template ':!SD_Card_Template/EmulatorJS'
#   allowed only while guide 06 is pending: files.html:254

# tests and tools
git grep -n -i -E 'epub|comic|cbz|cbr|m4b|audiobook|SK_BOOKS|/Books|"Books"|IMAGE_BOOK|AUDIOBOOK|is_comic_folder' -- tools ':!tools/card-tools/zim'
#   allowed: tools/card-tools/pictures.py _page_folder docstring if it keeps the word "pages"; nomad-files-style
#   generic .pdf fixtures in tools/guardtest/guardtest.cpp:156,233,339 (guide 06 decides)

# docs
git grep -n -i -E 'digital library|read aloud|webtoon|opds|MobyDick|TheIliad|All Top Comics|PlaceholderEbook\.pdf|epub\.js|pdf\.js|libunrar|uncompress\.js|pako' -- README.md docs/INSTALL.md THIRD-PARTY-NOTICES.md todo.md todo-plan.md brand
#   allowed: THIRD-PARTY-NOTICES.md EmulatorJS libunrar line (guide 04), Files/PlaceholderEbook.pdf (guide 06)

# behaviour
bash tools/guardtest/run.sh && bash tools/pagetest/run.sh && bash tools/card-tools/run.sh && bash tools/webtest/run.sh
python3 -I tools/card-tools/add_media.py --rules | grep -i book          # prints nothing
```
On a device: `/books`, `/epub`, `/pdf`, `/comics` and `/opds/root.xml` no longer return those pages; the home
screen has no Books tile; a search for a word in a `/Books` file finds nothing; the Movies and Shows
player still shows **Bookmarks** and the admin "Video bookmarks" switch still hides it; Movies, Shows and
Music indexes are byte-identical to a baseline build's (compare `/.system-index/{Movies,Shows,Music,Gallery,root}.index.ndjson`
before and after reindexing the same card).

---

## 11. Order of work, and what depends on other guides

1. Firmware 4.1 b+d+e+a together (OPDS and `isComicFolder` callers go in one commit), then f, g, h, i, j, k,
   4.1b. Build both boards (`tools/build.sh`), run `guardtest`, `webtest`.
2. Web 4.2. Then delete the 4 pages and 12 assets.
3. Tests 4.3 (coordinate `check_pages.py`/`links_test.mjs`/`run.sh` with guides 04 and 08).
4. Card tools 4.4, `build-zip.sh`.
5. Delete `SD_Card_Template/Books/`; regenerate status icons; docs.
6. `tools/ui-removed.txt` additions, last, once the asset lists of guides 02/06/08 are known (shared
   `jszip`/`epub`/`pdf` with 02; nothing shared with 06/08).

Dependencies: `NomadUsage.h` (6.4) and `STATUS_SEGS` should be done once, by whoever lands the first
`kMenuPages`/`StatusKind` change. Guide 02 touches the same lines `ino:7403`, `shouldSkipIndexingPath`,
`archive.html` uses of the shared readers. Guide 06 shares `menu.html:1316-1335`, `files.html` links, and
`Files/PlaceholderEbook.*`. Guide 04 shares `check_pages.py`, `placeholder.jpg`, preview segments. Guide 03
shares `ino:2521-2522` comment and `UI_CONFIG_DEFAULT`.

---

## 12. Risks, unknowns and questions for the owner

1. **Indexer regression** (highest). Mitigated by quoting exact code (4.1 e) and the before/after
   index-file comparison in 10. The PC tool must change in the same release, or a PC-built Books index
   differs from the device's; harmless once Books is out of both bucket lists.
2. **Usage counts shift** on every unit in the field unless 6.4 is applied (or accepted).
3. **Field `/Books` re-indexed as a generic folder** without module B. Recommend B.
4. **`pictures.py` shrink behaviour**: dropping `is_comic_folder` from `_walk_images` would start shrinking
   pictures in Movies/Shows/Games folders that hold 3+ pictures. The guide keeps today's behaviour by moving
   the function; the owner may choose the simpler rule.
5. **Owner question:** do audiobooks matter? They lived under `/Books` and only the Books page could play
   `.m4b`. Music (`songs.html:82`) does not list `.m4b`, has no per-file resume, speed or sleep timer. If
   audiobooks should survive, that is new Music work, not part of this removal.
6. **Owner question:** OPDS had no UI and a broken comic link (`/comicreader.html`), so dropping it should be
   uncontroversial; confirm nobody uses an OPDS reading app with Travel.
7. **Bookmarks/notes decision:** keep (Movies and Shows use it). If the owner decides otherwise, that is a
   separate removal touching `movies.html`, `shows.html`, `admin.*`, `nomad-utils.js` and the firmware's
   `marksOff`, not this guide.
8. UNVERIFIED: firmware compile and flash size change; Inkscape regeneration byte-exactness; that epub.js
   never wrote IndexedDB on phones; screenshots retaken.
9. Brief corrections: `unzipit.min.js` is not loaded by any Books page (it belongs to Files/docview and
   Workshop); `cards.py` has no Books logic (`_SIG_DIRS = ("Movies", "Shows")`, `cards.py:28`); the Books
   cover generator is in `pictures.py`, not `add_media.py`; `/api/menu` has no Books key; the template's
   `.system-ui.json` does not hide Books.

---

## 13. Search log

Commands run at the baseline (hit counts are matching lines unless "files").

| Search | Scope | Hits | Notes |
|---|---|---|---|
| `git grep -i -c -E "book\|epub\|\.pdf\|pdfjs\|comic\|webtoon\|\bcbz\b\|\bcbr\b\|\bcb7\b\|manga\|m4b\|opds\|read.?aloud\|speechSynthesis"` | repo minus EmulatorJS, maps | 104 files | every non-binary file listed was opened at its hits; `Archive/.nomad-zim/*.dat` are ZIM word lists (dead end), `src/zstd`, `src/AsyncWebServer` hits are words like "bookkeeping" (dead end) |
| each asset basename (14) | `SD_Card_Template` | see 3.2 | every hit read |
| `NomadMarks\|marksOff\|nomad-marks` | kept pages, firmware | movies 3, shows 3, admin.js 3, nomad-utils 2, ino 4 | → KEEP |
| `grep -n -i "book\|epub\|\.pdf\|comic\|...\|marksOff"` | `JcorpNomadProject.ino` | 119 | all read |
| `isMediaFile\|isBookFormat\|isComicFolder\|isTimedMediaExtension` | firmware | 14 | `isMediaFile`, `isBookFormat` have no caller |
| `xmlEscape\|slugify\|rfc3339Now\|absURL\|opdsWrite\|REFERENCE_EPOCH` | firmware, tools | 30 | `xmlEscape` used by DLNA |
| `NomadTextReply\|NomadWalkBudget` | firmware | 9 | shared |
| `kMenuPages\|kMenuPageNames\|pageIndexForFile\|g_hiddenMask` | repo | 15 | found `NomadUsage.h` positional array |
| `SK_BOOKS\|SK_COUNT\|STATUS_SEGS\|statusKindForFolder\|k_books\|k-books` | repo | 33 | found `preview.cpp:83` |
| `book\|epub\|pdf\|comic\|m4b\|opds\|marks` | `NomadStatus.*`, `nomad_status_icons.c`, `NomadGuard*.h`, `NomadActivity.h`, `NomadBrand.h`, `NomadSD.*`, `NomadDNS.cpp`, `NomadDLNA.*` and 15 other headers | 23 | DLNA buckets read (`:292-299`) |
| `Content-Security\|csp\|sandbox` | firmware | 14 | no reader CSP in firmware |
| `nomadActNote\|admitTimed\|isMediaStream` | ino | 7 | activity scope |
| `/books\|/epub\|/pdf\|/comics\|books.html\|...` | 22 kept web files | menu 9, comments 2 | |
| `book\|epub\|pdf\|comic\|opds\|read.?aloud\|marks` | admin.js/html, index, appleindex, icons, css, `.system-ui.json`, theme UI | 22 | |
| `NomadProgress` | web | 30 | kinds `epub/pdf/comic/audio` only Books |
| `nomad_resume_store_v1\|nomad_audio_speed\|nomadBooks\|nomad_epub\|nomad_pdf\|comic_page_\|nomad_marks_v1\|nomad_readaloud\|nomad_comic` | repo | 30 | storage keys |
| `sessionStorage\|indexedDB\|caches\.\|localForage\|NomadPrefs.(raw\|setRaw\|get\|set)('` | Books pages and readers | 27 | no SW, no Cache Storage |
| `speechSynthesis` | web | readaloud 4, translate 2, maps 2 | read aloud is Books-only |
| `m4b` | web, firmware, card tools | 10 | audiobook format |
| icon-use script over `nomad-icons.js` keys | web | 14 icons used by Books | only `books`, `headphones` (and `volume-off` with maps) lose all kept users |
| `audio-height` | web | 3 | Books-only |
| `book\|epub\|pdf\|comic\|cbz\|cbr\|m4b\|opds` | `tools/guardtest`, `pagetest`, `webtest`, `setuptest`, `authtest`, `uitest`, `casttest`, `fwtest`, `updatecfg`, `release` | guardtest 5, pagetest 4 files, zim tests 5 | |
| `BOOK\|COMIC\|AUDIOBOOK\|IMAGE_BOOK\|is_comic_folder\|"Books"\|/Books\|books` | card tools | 40 | |
| `zipfile\|ET\.\|unquote\|posixpath\|tempfile\|_cover_from\|_image_stems\|_frame(` | `pictures.py` | 30 | which imports die |
| `unzip -l Travel-Card-Tools.zip` | zip | 9 Books-affected entries | rebuild needed |
| `.github/` grep `book\|epub\|pdf\|comic` | CI | 0 | |
| `git grep books.html` in `release/`, `tools/release/` | | 0 | |
| `placeholder.jpg\|PlaceholderEbook` | repo | 13 | |
| docs grep (README, INSTALL, notices, todo, todo-plan, brand, security-fixes) | | ~140 | listed in 9 |
| `ui-manifest.py` `interface_path`, `select` | | read | `/Books/*` never in the manifest |

**Read in full or in the relevant whole:** `00-research-brief.md`; `books.html:560-1659`; `nomad-marks.js`;
`NomadUsage.h`; `check_pages.py`; `links_test.mjs`; `pagetest/run.sh`; `card-tools/run.sh`;
`build_index.py:20-333`; `media_types.py:1-60,100-215`; `pictures.py:1-216,320-828`; `optimize_images.py`;
`ino:185-200,240-252,860-905,1100-1115,1340-1460,1560-1730,1820-1940,2073-2110,2440-2600,2835-2925,3000-3340,3350-3365,3596-3610,3905-3930,4270-4330,5815-5945,6080-6230,6440-6480,7075-7105,7320-7450,8270-8330,8460-8540,8600-8700`;
`NomadStatus.cpp:15-100,160-200`; `NomadStatus.h:20-40`; `NomadGuard.h:296-312,395-440`; `NomadBrand.h:1-20`;
`NomadSD.cpp:312-330`; `NomadActivity.h:1-60`; `NomadDLNA.cpp` bucket lines; `menu.html:108-116,236-246,280-296,580-620,640-910,940-1060,1138-1160,1240-1250,1310-1350`;
`nomad-utils.js:495-515,535-560,580-720`; `admin.js:1625-1645,1785-1870,2680-2710`; `nomad-files.js:50-75`;
`uncompress.js:1-30,60-100`; `epub.html:1-20`; `epub_guard_test.mjs:1-30`; `reader_csp_test.mjs:1-40`;
`guardtest.cpp:150-236`; `icongen.py:1-70`; `preview.cpp:70-95`; `ui-manifest.py:60-135`; `ui-removed.txt`;
README, INSTALL, THIRD-PARTY-NOTICES, todo, todo-plan, brand README at the cited lines; card-tools
screenshots 02, 10, 20, 40, 61 (viewed).

**Not opened line by line (UNVERIFIED beyond grep):** the body of `comics.html` (I read its loads, fetches
and storage lines), `nomad-epub-reader.js`, `nomad-pdf-reader.js`, `nomad-readaloud.js`, `nomad-epub-guard.js`
beyond the grep hits (all are deleted whole, so only their outward references matter, and those were
traced); the 54 mentions inside `6.3-untrusted-documents-and-admin-session.md` (left as history);
the minified vendor bundles (deleted whole).

**Dead ends:** `/api/books` (comment only, no route); `/comicreader.html` (linked by OPDS, never existed);
`cards.py` (no Books logic); `NomadDNS.cpp` `ibook.info` (Apple probe); `Archive/.nomad-zim/*.dat` (words);
`assets/maps/basemaps.js` "books" (map style token); `.system-ui.json` (Books not hidden); `/api/menu` (no
books key).
