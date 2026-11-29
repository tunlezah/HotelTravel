# 10 The web shell and everything shared in `SD_Card_Template/`: change guide

Baseline commit `ecaa43cd209c3cfedd163482529b4a0f952d3acd`, researched 2026-11-29. Every line
number below is at that commit.

**Summary.**
- **What changes:** the kept interface: home screen (`menu.html`), shared scripts (`nomad-utils.js`,
  `nomad-icons.js`), `master.css`, the admin page (`admin.html`, `admin.js`), Movies and Shows
  (the Watch Together button), the template's `.system-ui.json`, two page tests, and the
  root/asset files no kept page uses. Section pages themselves belong to guides 01-08.
- **Size:** 13 kept files to edit by hand, plus `?v=` bumps in 10 pages; 2 template files and 2 test
  files to delete in this guide; 30 more template files that only removed pages load (listed in
  section 3 for cross-checking against the section guides); no route of this guide's own.
  `/api/menu` loses its only reader.
- **The home screen goes from 9 cards plus a More card to 4 fixed cards.** All the "optional
  tile" machinery (`/api/menu`, six probes, the More card, the archive search, the tile cache)
  is deleted, not adapted.
- **Biggest risk:** the signed interface update. Taking out every removed section deletes
  **887 interface files** (`/assets/**`, `/EmulatorJS/**` and root files), against a limit of
  **512** removes per list. Close behind: `NomadUsage.h` stores the "Pages opened" counts **by
  position** in `kMenuPages`. When the firmware guide shortens that array, every card's all-time
  counts move onto the wrong pages unless the file format changes too (section 5).

---

## 1. What this feature is

The "web shell" is what every visitor and the admin see around the four kept sections:

- **Home screen** `/menu` (`menu.html`): header, welcome, a search field, a "Continue" row,
  section cards, a status line. Today it draws Movies, Shows, Music, Books, Gallery and Files
  always; Games, Maps and Workshop when `/api/menu` says the card has content for them; and a
  **More** card that opens Archive, Translate, Cookbook and Chat in place (`menu.html:234-253`).
  It hides any card whose key is in `hiddenPages` from `/api/ui-config`. Search fetches
  `/.system-index/<Bucket>.index.ndjson` for nine buckets and also searches ZIM archives
  through `assets/nomad-zim.js` (`menu.html:313-506`, `1255-1314`). The Continue row lists
  films, episodes, EPUBs, PDFs, comics and audiobooks from `NomadProgress` (`menu.html:955-1055`).
- **Captive-portal landing pages** `index.html` and `appleindex.html`: "copy this link / Go to
  menu". They name no section (checked: section 2).
- **Shared scripts:** `nomad-utils.js` (path, listing, index, subtitle, admin sign-in, UI config,
  download and upload policy, progress, Plyr, streaming retry, projector, cover loader and upload
  helpers), `nomad-icons.js` (the icon set), `theme-boot.js`, `theme-manager.js` and
  `nomad-settings.js` (look and brand), `master.css` (design system), and
  `default-themes.json`.
- **Admin page** `admin.html` + `admin.js`: tabs Overview, Activity, Library, **Pages**, Network,
  Device, Logs, Files, Theme. The Pages tab draws one row per section from `UI_PAGES`, with Show,
  Download and Upload boxes (`DL_PAGES`, `UL_PAGES`). It also has "Community & sharing":
  menu message, DLNA, Play on TV, **Watch Together** and video bookmarks switches, and **Clear chat**
  and **Clear whiteboard** buttons. Library shows counts per kind (Books, Audiobooks, Files and Games
  among them). Activity shows "Pages opened", using a names table that lists all 13 sections.
- **Config flow:** admin `POST /api/ui-config` -> firmware RAM copy + `/.system-ui.json`
  (`JcorpNomadProject.ino:2456-2590`) -> pages read `GET /api/ui-config` (falling back to the
  file) through `NomadUI.config()` (`nomad-utils.js:480-498`). The firmware enforces
  `hiddenPages` itself: a hidden page's file answers with a "turned off" page
  (`JcorpNomadProject.ino:6463-6464`, `pageIndexForFile` `2523-2538`, `sendPageOff` `2541-2559`).

---

## 2. Inventory

Path is under `SD_Card_Template/` unless it starts with `tools/`, `docs/` or similar.
"Guide NN" means that guide owns the change; it is listed here so nothing falls between guides.

| Path | Action | What | Evidence |
|---|---|---|---|
| `menu.html` | EDIT | Cards, More, probes, archive search, search buckets, Continue kinds, readers, status | `menu.html:85-124`, `234-276`, `283-506`, `583-1055`, `1144-1176`, `1246-1358`, `1379-1539` |
| `nomad-utils.js` | EDIT | `NomadList` (Cookbook/Workshop only), reader page keys, Watch Together policy, progress kinds and migration, comments | `nomad-utils.js:67-131`, `504-508`, `542-560`, `584-590`, `648-700`, `739-741` |
| `nomad-icons.js` | EDIT | 18 icons only removed pages draw | `nomad-icons.js:20,26,32,39-54,56`; script output in appendix B |
| `master.css` | EDIT | 7 rule groups and 2 comments only removed pages use | `master.css:115`, `546-562`, `639`, `762-779`, `1416-1434`, `1651-1670`, `1833-1855`, `2348-2355` |
| `admin.html` | EDIT | Upload help text, Watch Together switch, Clear chat / Clear whiteboard, `?v=` | `admin.html:1159`, `1193-1196`, `1201-1204`, `1398`, `1401` |
| `admin.js` | EDIT | `UI_PAGES`, `DL_PAGES`, `UL_PAGES`, `watchOff`, chat/whiteboard clear, library stats, Usage names | `admin.js:1631-1642`, `1672-1681`, `1739-1743`, `1754-1786`, `1792-1797`, `1840-1858`, `2690-2693`, `2718-2721` |
| `movies.html` | EDIT | Watch together button and handler, a comment, `?v=` | `movies.html:15`, `223`, `629`, `652-657` |
| `shows.html` | EDIT | Watch together button and handler, two comments, `?v=` | `shows.html:14`, `98`, `206`, `1008-1012`, `1080` |
| `gallery.html`, `music.html`, `songs.html`, `playlist.html`, `queue.html`, `filebrowser.html` | EDIT | `nomad-utils.js?v=55` -> `?v=56` only | `gallery.html:16`, `music.html:13`, `songs.html:12`, `playlist.html:12`, `queue.html:12`, `filebrowser.html:12` |
| `.system-ui.json` | EDIT | New default: nothing hidden | `.system-ui.json:1` |
| `assets/nomad-marks.js` | EDIT | Header comment names books, PDFs and comics | `assets/nomad-marks.js:1-10` |
| `assets/nomad-files.js` | EDIT (optional) | `cook` (Cookbook format) in the text-editable list | `assets/nomad-files.js:59` |
| `assets/jquery.min.js` | DELETE | Loaded by nothing, already orphaned | appendix A list (c); `git grep jquery` = `THIRD-PARTY-NOTICES.md:38` only |
| `placeholder.jpg` | DELETE | Cover fallback for games.html and the OPDS feed only | `games.html:368`, `JcorpNomadProject.ino:3167,3220` |
| `index.html`, `appleindex.html` | KEEP (no change) | Captive-portal sheet: no section named | read in full; diff in section 13 |
| `nomad-settings.js`, `theme-boot.js`, `theme-manager.js`, `theme-customization-ui.html`, `default-themes.json` | KEEP (no change) | No section named (theme names are colours only) | read; grep log section 13 |
| `assets/nomad-cast.js`, `assets/nomad-qr.js`, `assets/nomad-crypto.js` | KEEP (no change) | Play on TV, WiFi QR code, sign-in crypto | grep log section 13 |
| `assets/plyr.css`, `assets/plyr.min.js`, `assets/plyr.svg` | KEEP-SHARED | Movies, Shows, Gallery players (archive.html and watch.html also load them) | `movies.html`, `shows.html`, `gallery.html`; `nomad-utils.js:748` |
| `assets/nomad-marks.js` | KEEP-SHARED | Movies and Shows bookmarks (`movies.html:14,237`, `shows.html:13,221`), so the owner decision "keep only if kept sections use it" resolves to **keep** | appendix A |
| `assets/nomad-zim.js` | DELETE (guide 02) | Its one kept user is `menu.html:340`, deleted by this guide | appendix A |
| `Logo.png`, `favicon.ico` | KEEP | Every kept page's header and tab icon | appendix A list (b) |
| `Travel-Card-Tools.zip` | REGENERATE (card-tools guides) | Linked by no page; root interface file shipped in UI updates; contains map/zim/games/translate tools | `unzip -l`: 72 files; `tools/card-tools/build-zip.sh` |
| `tools/pagetest/links_test.mjs` | DELETE | Tests only `workshop.html` and `assets/nomad-epub-guard.js` | `links_test.mjs:22-39` |
| `tools/pagetest/check_pages.py` | DELETE | Tests only `epub.html`, `pdf.html`, `games.html` and their readers | `check_pages.py:80-134` |
| `tools/pagetest/run.sh` | EDIT | Drop the two lines above and the deleted suites | `run.sh:14-15`, `16`, `19-21`, `24` |
| `tools/pagetest/visitor_writes_test.mjs` | EDIT | Keep the admin block, drop Files, Cookbook and Whiteboard blocks | `visitor_writes_test.mjs:1-10`, `79-151` |
| `tools/pagetest/ui_update_test.mjs` | EDIT | A fixture path under `/assets/maps/fonts/` | `ui_update_test.mjs:24` |
| `tools/pagetest/epub_guard_test.mjs`, `reader_csp_test.mjs`, `games_cores_test.mjs`, `zim_app_bridge_test.mjs`, `zim_isolation_test.mjs` | DELETE (guides 05, 04, 02) | Test removed pages only | headers read, section 8 |
| `tools/pagetest/admin_session_test.mjs`, `cast_ui_test.mjs`, `browser.mjs`, `install-browser.sh`, `package*.json`, `browser.lock` | KEEP | Admin sign-in, Play on TV, harness | section 8 |
| `tools/setuptest/*` | KEEP (no change) | `/setup` and admin crypto; names no section | section 8 |
| `tools/card-tools/nomad_common.py` | EDIT (card-tools guides) | Docstring describes the old `.system-ui.json` | `nomad_common.py:379-380` |
| `README.md`, `docs/INSTALL.md`, `docs/security-fixes/R-ui-redesign-spec.md`, `LICENSING.md`, `THIRD-PARTY-NOTICES.md`, `brand/README.md` | EDIT | Home screen, Pages, template defaults, placeholder poster, jQuery | section 9 |

---

## 3. Whole files and folders to delete

### 3.1 Owned by this guide

| File | Size | Proof nothing kept needs it (Pass D) |
|---|---|---|
| `SD_Card_Template/assets/jquery.min.js` | 89,500 B (jQuery 3.6.0) | The dependency script finds no reference from any file (appendix A, list (c)). `git grep -n jquery` over the repository: `THIRD-PARTY-NOTICES.md:38` (the licence row, edit it) and `JcorpNomadProject.ino:5395` (a CSS class name string `jqueryFileTree` in the old file-tree HTML, not a load). Kept files checked: every root in appendix A plus `assets/nomad-{files,cast,qr,crypto,marks}.js`. |
| `SD_Card_Template/placeholder.jpg` | 48,092 B | Users: `games.html:368` (guide 04 deletes) and the firmware's OPDS feed, `JcorpNomadProject.ino:3167` (comics) and `:3220` (books) (guide 05 deletes). No kept page names it: `grep -n placeholder` in `movies.html`, `shows.html`, `music.html`, `gallery.html`, `menu.html` finds only `gallery.html:511`, a comment about a white canvas. The Movies/Shows poster copies (`Movies/MoviePlaceholder*.jpg`, `Shows/Placeholder Show.jpg`) are separate files and stay. **Delete only after guides 04 and 05 land.** |
| `tools/pagetest/links_test.mjs` | 42 lines | Its only targets are the `nomad-test:` blocks in `workshop.html:881` and `assets/nomad-epub-guard.js:26`. `git grep "nomad-test:" -- SD_Card_Template` finds no other block. Proved in a private copy: with the removed pages gone it dies with `ENOENT ... workshop.html`. |
| `tools/pagetest/check_pages.py` | 139 lines | Every check is about `epub.html`, `pdf.html`, `games.html`, `assets/nomad-epub-guard.js`, `nomad-pdf-reader.js`, `nomad-epub-reader.js` (`check_pages.py:59-134`). No kept page calls `getDocument(` or `ePub(` (the script's generic loop finds nothing kept). Proved in a private copy: `FileNotFoundError ... epub.html`. |

### 3.2 Template files that only removed pages load (cross-check list for guides 01-08)

The dependency script (appendix A) proves each one is reachable only through removed pages,
once `menu.html` is edited as in section 4.1. **Kept files checked for each:** the 13 kept roots,
plus `nomad-utils.js`, `nomad-icons.js`, `nomad-settings.js`, `theme-boot.js`, `theme-manager.js`,
`default-themes.json`, `master.css`, `assets/nomad-{cast,crypto,files,marks,qr}.js`, and the dynamic
loaders found by grep (`menu.html:321-340`, `nomad-utils.js:365-373`, `admin.js:2643`,
`nomad-settings.js:113`, `theme-boot.js:342`). None of the shared-library traps (`jszip`, `pako`,
`fzstd`, `uncompress.js`, `unzipit`) has a kept user.

**Asset-by-page table: every file in `assets/` (top level), and `maps/` and `leaflet/` as groups.**

| Asset | Loaded by (kept in **bold**) | Verdict | Owner |
|---|---|---|---|
| `chess.min.js` | `Games/Chess.html:12` | DELETE | 04 |
| `epub.min.js` | `archive.html`, `epub.html` | DELETE | 02, 05 |
| `fzstd.min.js` | `archive.html`, `zim-sw.js` | DELETE | 02 |
| `jquery.min.js` | nothing | DELETE | **10** |
| `jszip.min.js` | `archive.html`, `epub.html` | DELETE | 02, 05 |
| `libunrar.js`, `libunrar.js.mem` | `assets/uncompress.js` (<- `comics.html`) | DELETE | 05 |
| `mp-client.js` | `Games/Chess.html:13`, `Games/Connect Four.html:12`, `Games/Go.html:13`, `Games/Tic-Tac-Toe.html:12` | DELETE | 04 |
| `nomad-cast.js` | **`movies.html`, `shows.html`** | KEEP | - |
| `nomad-crypto.js` | **`admin.html:1400`, `nomad-utils.js:369`** (dynamic), `tools/setuptest/pagetest.mjs:16` | KEEP | - |
| `nomad-docs.js` | `docview.html` | DELETE | 06 |
| `nomad-epub-guard.js` | `archive.html`, `epub.html` | DELETE | 02, 05 |
| `nomad-epub-reader.js` | `epub.html` | DELETE | 05 |
| `nomad-files.js` | **`admin.html:1399`, `filebrowser.html:13`** | KEEP | - |
| `nomad-marks.js` | **`movies.html:14`, `shows.html:13`**, `books.html`, `comics.html`, `epub.html`, `pdf.html` | KEEP (edit comment) | 10 |
| `nomad-model.js` | `workshop.html` | DELETE | 08 |
| `nomad-pdf-reader.js` | `pdf.html` | DELETE | 05 |
| `nomad-qr.js` | **`admin.js:2643`** (dynamic) | KEEP | - |
| `nomad-readaloud.js` | `epub.html` | DELETE | 05 |
| `nomad-xlate.js` | `translate.html` | DELETE | 07 |
| `nomad-zim.js` | `archive.html:16`, `zim-sw.js`, **`menu.html:340`** (dynamic, deleted in 4.1) | DELETE | 02 |
| `pako.min.js` | `comics.html` | DELETE | 05 |
| `pdf.min.js` | `archive.html`, `pdf.html` | DELETE | 02, 05 |
| `pdf.worker.min.js` | `archive.html`, `assets/nomad-pdf-reader.js` | DELETE | 02, 05 |
| `plyr.css`, `plyr.min.js` | **`movies.html`, `shows.html`, `gallery.html`**, `archive.html`, `watch.html` | KEEP | - |
| `plyr.svg` | **`nomad-utils.js:748`** | KEEP | - |
| `tenuki.min.js` | `Games/Go.html:12` | DELETE | 04 |
| `uncompress.js` | `comics.html` | DELETE | 05 |
| `unzipit.min.js` | `assets/nomad-docs.js`, `assets/nomad-model.js` | DELETE | 06, 08 |
| `xzwasm.min.js` | `archive.html`, `zim-sw.js` | DELETE | 02 |
| `zim-frame.js` | `zim-sw.js`; firmware `NomadZimServe.h:289,333` | DELETE | 02 |
| `maps/` (792 files: 769 under `fonts/`, 9 `sprites/`, `nomad-maps.js`, `nomad-route.js`, `nomad-coords.js`, `nomad-overzoom.js`, `pmtiles.js`, `basemaps.js`, `maplibre-gl{,-shared,-worker}.mjs`, `maplibre-gl.css`, 4 licence/source texts) | `maps.html`, `maps-basic.html` only | DELETE | 01 |
| `leaflet/` (9 files) | `maps-basic.html` only | DELETE | 01 |

Totals: 32 top-level assets, of which 8 stay (`nomad-cast`, `nomad-crypto`, `nomad-files`,
`nomad-marks`, `nomad-qr`, `plyr.css`, `plyr.min.js`, `plyr.svg`) and 24 go.

**Root files of the template, who uses each:**

| Root file | Used by | Verdict |
|---|---|---|
| `.system-ui.json` | `nomad-utils.js:494` and `admin.js:1653` (fallbacks), firmware `loadUiConfigFromSD`, `tools/card-tools/nomad_common.py:383` | EDIT (section 4.10) |
| `Logo.png` | header of every kept page (`menu.html:201`, `index.html:116`, `appleindex.html:116`, `movies.html:189`, `shows.html:164`, `music.html:183`, `gallery.html:208`), `master.css:584` (comment); also `Games/*.html` | KEEP |
| `favicon.ico` | `menu.html:11`, `index.html:10`, `appleindex.html:10`, `theme-customization-ui.html:10`, plus browsers' default `/favicon.ico` request | KEEP |
| `placeholder.jpg` | `games.html:368`, firmware OPDS | DELETE (3.1) |
| `Travel-Card-Tools.zip` | no page; `tools/build.sh:424`, `tools/build/build_info.py:78`, `tools/card-tools/{build,check}-zip.sh`, `cardzip.py:48`, README, INSTALL | KEEP, REGENERATE after the card-tools guides |
| `admin.html`, `admin.js`, `appleindex.html`, `default-themes.json`, `filebrowser.html`, `gallery.html`, `index.html`, `master.css`, `menu.html`, `movies.html`, `music.html`, `nomad-icons.js`, `nomad-settings.js`, `nomad-utils.js`, `playlist.html`, `queue.html`, `shows.html`, `songs.html`, `theme-boot.js`, `theme-customization-ui.html`, `theme-manager.js` | kept roots and their shared scripts | KEEP |
| `archive.html`, `books.html`, `chat.html`, `comics.html`, `cookbook.html`, `docview.html`, `epub.html`, `files.html`, `games.html`, `maps-basic.html`, `maps.html`, `pdf.html`, `translate.html`, `watch.html`, `workshop.html`, `zim-sw.js` | removed pages | DELETE (guides 01-08) |

---

## 4. Edits, file by file

Order: do 4.1 to 4.9 together (the pages and shared scripts must agree), then 4.10 to 4.12.
Every step leaves the kept pages working even while the removed pages are still on disk.

### 4.1 `menu.html` (the home screen)

The end state: four `<a class="tile">` cards (Movies, Shows, Music, Gallery), each hidden when
its key is in `hiddenPages`. Search over those four buckets. Continue lists films and episodes
only. No `/api/menu`, no probes, no More card, no archive search.

1. **CSS, lines 85-124.** Delete `85` (`.tile-more[aria-expanded="true"] .tile-go`), `88-89`
   (`.tile.tile-in` and `@keyframes tileIn`: only optional tiles fading in used them; change `90` to
   `@media (prefers-reduced-motion: reduce) { #tiles { transition:none; } }`), `92-98` (the
   `.home-more` block and its comment "More: Archive, Translate, Cookbook and Chat"), and the icon
   classes used only by deleted tiles: `114` `.ic-book`, `116` `.ic-folder`, `117` `.ic-game`,
   `118` `.ic-map`, `119` `.ic-tool`, `120` `.ic-grid`, `121` `.ic-globe`, `122` `.ic-lang`, `123` `.ic-cook`,
   `124` `.ic-chat`. Keep `.ic-search`, `.ic-film`, `.ic-tv`, `.ic-music`, `.ic-image`, `.ic-go`.
   Reword the comment at `65-67` to: "the section cards. A first visit holds the grid until the
   admin's page settings are in (at most 1.2 s), then fades it in whole."
2. **Cards, lines 234-253.** Keep `237` (Movies), `238` (Shows), `239` (Music), `241` (Gallery).
   Delete `240` (Books), `242` (Files), `243` (Games), `244` (Maps), `245` (Workshop), `246` (More
   button), `247-252` (`#moreList` with Archive, Translate, Cookbook, Chat). Comment `234-235`
   becomes: "the sections, each unless the admin hid it (admin, Pages)".
3. **Pre-paint script, lines 254-276.** Replace the body with:
   ```js
   (function(){
     var g = document.getElementById('tiles'), hidden = null;
     try { hidden = JSON.parse(localStorage.getItem('nomadMenuHidden.v1') || 'null');
           localStorage.removeItem('nomadMenuTiles.v1'); localStorage.removeItem('nomadMenuMore.v1'); } catch(e){}
     if (!Array.isArray(hidden)) { g.classList.add('tiles-wait'); setTimeout(function(){ g.classList.remove('tiles-wait'); }, 1200); return; }
     g.querySelectorAll('.tile[data-bucket]').forEach(function(t){
       t.style.display = hidden.indexOf(t.dataset.bucket.toLowerCase()) < 0 ? '' : 'none';
     });
   })();
   ```
   Why: the old script read `nomadMenuTiles.v1` (the six optional sections' answers) and
   `nomadMenuMore.v1` (More open or not). Both keys lose their meaning. Removing them here cleans
   browsers that come back after the update (section 7).
4. **Config, lines 283-292.** `BUCKETS` (`284`) becomes `['Movies','Shows','Music','Gallery']`.
   Delete `RE_BOOK` (`292`).
5. **Search focus, lines 307-311.** Delete `warmArchives();` (`309`) and the comment `307`; keep
   `if (!buildPromise) buildPromise = buildSearchIndex();`.
6. **Delete lines 313-506 whole:** the archive index (`__archiveIndex`, `loadScriptOnce`,
   `getArchiveIndex`, `warmArchives`, `applyArchiveUI`), the probes (`probeArchive`, `probeGames`,
   `probeMaps`, `probeTranslate`, `probeDirBucket`), `archiveSearch` and `renderArchiveSection`.
   `loadScriptOnce` has no other caller (only `menu.html:340`). This removes the page's fetches of
   `/api/archive-list`, `/api/games-list`, `/api/maps-list`, `/Translate/manifest.json`,
   `/listfiles?dir=/Cookbook|/Workshop` and `/assets/nomad-zim.js`.
7. **`classifyEntry`, line 592.** Delete the `book` line.
8. **`previewPathFromItemPath`, lines 612-616.** Delete the `/books/` branch.
9. **`buildSearchIndex`, lines 629-945:**
   - `651` comment "all nine at once" -> "all of them at once".
   - `744` delete `const book = ...`; `748-749` delete the `else if(book){...}` branch; `753`
     `if(bucketName !== 'Movies' && bucketName !== 'Books')` -> `if(bucketName !== 'Movies')`.
   - Delete `784` (`combineMap(byBucket['Books'] ...)`), `813-824` (the Files block), `826-848` (Games,
     Cookbook, Workshop, with `RECIPE_RE` and `MODEL_RE`), `872` (`addMissingFilesFromBucket('Books')`).
   - `874-886` keep only the movies, shows, gallery and music lines, and drop the final
     `else if(!e.bucket) e.bucket = 'Files';`.
   - `888` `for(const b of ['Movies','Books','Games','Cookbook','Workshop'])` -> `for(const b of ['Movies'])`.
   - `903-904` -> `if(e.bucket === 'Movies' && RE_IMAGE.test(norm)) continue;`.
10. **Continue, lines 955-1055.** `958` `KIND_NAMES` -> `{ film: 'Film', episode: 'Show' }`. Delete
    `967` (the `audio` title rule). In `continueUrl` delete `975-978` (epub, pdf, comic, audio).
    Comment `982-983`: drop "/Books/<name>.jpg". Items of other kinds already drop out through
    `.filter(e => continueUrl(e))` at `996`, but see 4.2 step 5 for clearing them from storage.
11. **`renderResults`, lines 1110-1200.** `1144` -> `if(bucket === 'movies' || bucket === 'shows'){`;
    `1158` -> `} else if(bucket === 'gallery'){`; delete `1173` (`else if(bucket === 'files')`).
12. **Order and shortcuts, lines 1246-1253.** `BUCKET_ORDER` -> `{ Movies:0, Shows:1, Music:2, Gallery:3 }`.
    Comment `1247` -> "the pages themselves, so typing "music" offers the Music page". (Keep
    `pageShortcuts`; whether it still earns its place with four cards is in section 12.)
13. **`performSearch`, lines 1255-1314.** Comment `1255` -> "search the index". Delete `1294-1311`
    (the archive section). Keep `return mediaResults;`.
14. **Readers, lines 1316-1326.** Delete `READER_FOR` and `readerUrlFor`.
15. **`onResultClick`, lines 1328-1358.** Delete `1330-1337` (Files/Books), `1342-1349` (Games,
    Cookbook, Workshop) and `1351-1355` (blank line and Archive). Keep Movies, Shows, Music, Gallery
    and the fallback `1357`.
16. **Delete `1379-1381`** (an empty `warm()` IIFE).
17. **UI config, lines 1382-1408.** Comment `1382-1384` -> "admin-controlled UI config: hidden
    pages and the message of the day". In `applyUiConfig`, comment `1392` -> "each section: shown
    unless the admin hid it"; delete `1395` (`if (TILE_KEYS.includes(k)) return;`) and `1398`
    (`updateMore();`). After the loop add `document.getElementById('tiles').classList.remove('tiles-wait');`.
18. **Delete `1409-1451`:** `TILE_CACHE_KEY`, `TILE_KEYS`, `applyTileStates`, the More card
    (`moreTile`, `moreList`, `MORE_KEY`, `updateMore`, its click handler).
19. **Status, lines 1453-1476.** Keep `setStatus` (`1456-1461`) and the `offline` listener `1462`.
    Delete `probeMenu` (`1465-1476`). The `online` listener `1463` becomes
    `window.addEventListener('online', () => { fetch('/api/ui-config?_=' + Date.now(), { cache: 'no-store' }).then(r => setStatus(r.ok)).catch(() => setStatus(false)); });`
20. **Boot, lines 1478-1529.** Replace `bootMenuFeatures` and its call with:
    ```js
    async function bootMenu(){
      await applyUiConfig();
      setStatus(__uiCfg && Object.keys(__uiCfg).length ? true : (navigator.onLine ? null : false));
    }
    bootMenu();
    ```
    `__reached` is then unused: delete its declaration `1455`.
21. **Delete `1538-1539`** (comment about chat.html and "the header's chat button").

`menu.html` then makes no request to `/api/menu`. Check for leftovers with section 10.

### 4.2 `nomad-utils.js`

1. **Lines 67-131: delete `NomadList` whole.** Its only users are `cookbook.html` and
   `workshop.html` (`grep -l NomadList` over the template). No kept page uses it.
2. **Lines 502-508, `pageKey()`.** Delete the sentence "the book readers count as books" from the
   comment at `504`, and change `507` to
   `return ({ songs: 'music', playlist: 'music', queue: 'music' })[p] || p || 'menu';`.
3. **Lines 542-560, `applyFeaturePolicy()`. Watch Together module (owner decision; working
   assumption remove).** Comment `542-543` -> "The video player's bookmarks can be turned off in
   admin (marksOff). Anything marked data-marks hides with it." Delete `548`. Change `553` to
   `st.textContent = 'body.nomad-no-marks [data-marks]{display:none !important}';`.
   *If Watch Together is kept:* leave these lines as they are.
4. **Lines 584-590, `NomadProgress` comment.** -> "Progress for films and episodes, so episode
   lists and the menu's Continue row can show it without knowing each page's own format. ..."
   (drop "audiobooks, EPUBs, PDFs, comics" and "the Books shelf").
5. **Lines 648-700, `_migrate()`.** Delete the audiobook block `672-681` (`nomad_resume_store_v1`)
   and the EPUB/PDF/comic block `682-697`. Then clear kinds no page can open from stores already
   migrated: in `_all()` (`595-600`), after `this._cache = ...`, add
   ```js
   const items = this._cache.items; let gone = 0;
   for (const k of Object.keys(items)) if (items[k].k !== 'film' && items[k].k !== 'episode') { delete items[k]; gone++; }
   if (gone) NomadPrefs.set(this.KEY, this._cache);
   ```
   Why: phones that used Books keep `epub`/`pdf`/`comic`/`audio` rows in `nomad:progress:v1`.
   Menu hides them (4.1 step 10), but they would count toward `MAX` and sit there forever.
6. **Lines 739-741, comment on `create()`.** "(movies, shows, gallery, ZIM video)" ->
   "(movies, shows, gallery)".
7. **Do not touch** `nomad:watch:v1` (`567`, `654`): it is the Movies/Shows resume store
   (`movies.html:249`, `shows.html:235`), not Watch Together. Section 10's search allows it.

Optional, with no behaviour change: `NomadUI.hideDownloads`, `downloadsOff`, `uploadsOff`
(`541`, `562-563`) are already called by no page. `NomadUI.authHeaders` (`517`) loses its only page
caller (`cookbook.html`) and its test (section 8). Leave them unless the owner wants dead code gone.

### 4.3 `nomad-icons.js`

Delete the 18 icons that only removed pages draw (appendix B): `20` `headphones`, `26` `undo`,
`32` `users`, `39` `swap`, `40` `layers`, `41` `locate`, `43` `nearby`, `44` `directions`, `45` `navigate`,
`46` `car`, `47` `walk`, `49` `turn-left`, `50` `turn-right`, `51` `slight-left`, `52` `slight-right`,
`53` `uturn`, `54` `flag`, `56` `volume-off`. Keep `pin`: Movies uses it, `movies.html:237`. Keep
`book` and `books`: `assets/nomad-files.js:61` and `menu.html` draw them. (`terminal`, `sun` and
`moon` are unused by any page today. That predates this cut, so leave them.)
Dynamic names were checked: every `NomadIcons.svg(<expression>)` in kept files resolves to
`chevron-*`, `check`/`plus`, `data-icon` values, or `nomad-files.js`'s `ICON` table.

### 4.4 `master.css`

Delete rules used only by removed pages (appendix B; each one re-checked by grep):
- `115` `--audio-height: 0px; /* books.html sets the live value */` (only `books.html:135,877`).
- `546-562` `.icon-btn` and `.icon-btn:active` (only `translate.html`).
- `639` `.nx-ic-chat` (no page uses it; it was chat's header icon).
- `762-779` `.nx-chip` and `.nx-chip:hover` with the comment "(chat's Name, for one)" (only `chat.html`).
- `1416-1434` `.loading-overlay` (3 rules; only `epub.html`, `pdf.html`).
- `1651-1670` `.sidebar` and `.sidebar h3` (only `archive.html`).
- `1833-1855` `.file-list`, `.file-list li`, `body.dark .file-list li` (only `files.html`).
- `2348-2355` `body.dark .reader-container`, `body.dark .reader-header` (only `epub.html`, `pdf.html`).
The script also lists about 60 utility classes used by no page at all (`.text-small`, `.m-0`, ...).
They predate this cut, so leave them. Its Plyr hits (`.plyr--fullscreen` and others) are classes
Plyr adds at run time. **Keep those.**

### 4.5 `admin.js`

1. **Lines 1631-1637, `UI_PAGES`:**
   ```js
   const UI_PAGES = [
     ['movies', 'Movies'], ['shows', 'Shows'], ['music', 'Music'], ['gallery', 'Gallery'],
   ];
   ```
2. **Line 1639, `uiCfg` default.** Remove `watchOff: false` (Watch Together module).
3. **Lines 1640-1642.** `DL_PAGES = ['movies', 'shows', 'music']`; `UL_PAGES = ['gallery']`.
   (Gallery has a download link, `gallery.html:1328`, and applies the policy, `gallery.html:1565`,
   but has never been in `DL_PAGES`. Adding `'gallery'` is an owner choice, section 12.)
4. **Lines 1672-1681.** `[['ui-watch', 'watchOff'], ['ui-marks', 'marksOff']]` ->
   `[['ui-marks', 'marksOff']]`; comment `1672` -> "Video bookmarks: the switch shows it's on".
5. **Lines 1737-1743, `saveUiConfig`.** Drop `watchOff: !!uiCfg.watchOff,` from the payload.
   (A firmware that still knows `watchOff` reads a missing key as `false`, `JcorpNomadProject.ino:2579`.)
6. **Lines 1754-1786.** Delete `clearCommunityDir`, `clearChatHistory`, `clearWhiteboard` and their
   comments. Their only callers are `admin.html:1202-1203` (deleted in 4.6).
7. **Lines 1792-1797, `STAT_EXTS`.** Delete the `book:` row.
8. **Lines 1840-1858, library stats.** `for (const b of ['Movies', 'Shows', 'Music', 'Gallery'])`;
   `const [movies, shows, music, gallery] = results;`; delete the `Books`, `Audiobooks`, `Files`
   and `Games` rows (`1854`, `1855`, `1857`, `1858`).
9. **Lines 2690-2693, `Usage.NAMES`** -> `{ movies: 'Movies', shows: 'Shows', music: 'Music', gallery: 'Gallery' }`.
10. **Line 2718, "Pages opened".** Show only known pages, so old all-time counts for removed
    sections (and an older firmware's answer) don't draw raw keys like "maps":
    `const pages = Object.entries(d.pages || {}).filter(([k, n]) => n > 0 && this.NAMES[k]).sort(...)...`
11. `admin.js:209` comment "not just the 6 known buckets": leave it (still true).

Activity (`admin.js:2173-2240`) shows file paths only, with no section labels: nothing to change.
WiFi Mode popup (`admin.js:909-1100`, `admin.html:955-1003`): no section mentioned. Line `947`
"the pages with uploads on (Admin, Pages)" stays true. Support file (`admin.js:2416-2440`):
it includes `/api/ui-config` and `/api/usage` as they are, so a card's old keys show in it. That
is harmless and useful for diagnosis: no change.

### 4.6 `admin.html`

1. `1159` -> `<p class="adm-sub">Upload lets visitors add photos to Gallery. They can't change or remove anything else. Off unless you turn it on.</p>`
2. `1193-1196` delete the Watch Together row (Watch Together module).
3. `1201-1204` delete the Clear chat / Clear whiteboard button row.
4. `1164` heading "Community &amp; sharing": with chat, whiteboard and Watch Together gone the card
   holds the menu message, DLNA, Play on TV and bookmarks. Rename it to "Sharing" (owner may pick
   another word: section 12).
5. `1398` `nomad-utils.js?v=55` -> `?v=56`; `1401` `admin.js?v=69` -> `?v=70`.

### 4.7 `movies.html`

1. `223` delete `<button id="togetherButton" ... data-watch>Watch together</button>`.
2. `652-657` delete the `togetherButton` handler (comment and 5 lines ending `};`).
3. `629` comment "(as Shows and Books do)" -> "(as Shows does)".
4. `15` `nomad-utils.js?v=55` -> `?v=56`.
`1046` `NomadUI.applyFeaturePolicy();` stays (bookmarks).

### 4.8 `shows.html`

1. `206` delete the `togetherButton`.
2. `1008-1012` delete the handler (comment and 4 lines).
3. `98` comment "(like movies/books)" -> "(like movies)".
4. `1080` comment "on gallery and archive files" -> "on gallery files".
5. `14` `nomad-utils.js?v=55` -> `?v=56`.

### 4.9 Version bumps elsewhere and small comments

- `nomad-utils.js?v=55` -> `?v=56` in `gallery.html:16`, `music.html:13`, `songs.html:12`,
  `playlist.html:12`, `queue.html:12`, `filebrowser.html:12` (and `menu.html:15`, `admin.html:1398`,
  `movies.html:15`, `shows.html:14` above). `nomad-icons.js?v=1` -> `?v=2` everywhere it is loaded
  (`menu.html:10`, `admin.html:7`, `filebrowser.html:9`, `gallery.html:15`, `movies.html:13`,
  `music.html:11`, `playlist.html:11`, `queue.html:11`, `shows.html:12`, `songs.html:11`). The firmware
  serves root `.js` with `no-cache` (`nomadCacheFor`, `JcorpNomadProject.ino:6530-6539`), so this is belt and braces,
  as `admin.html:1397` asks.
- `assets/nomad-marks.js:1-10`: comment -> "bookmarks and notes ... One store for the video
  players: a time in a film or episode. ..." and the example `key: () => '/Movies/Big Buck Bunny.mp4'`.
- `assets/nomad-files.js:59` (optional): drop `cook` from `TEXT` (the Cookbook format). The admin can
  still download such a file.

### 4.10 `.system-ui.json` (the template default) - the config contract

**New file, one line, no trailing newline (as today):**
```json
{"v":2,"hiddenPages":[],"downloadsDisabled":false,"uploadsDisabled":true,"motd":""}
```
- **Why keep the file at all:** without it a new card still runs with uploads off (the firmware
  default, `JcorpNomadProject.ino:2461-2463`). But very old firmware without `/api/ui-config` falls
  back to the file in `NomadUI.config()` (`nomad-utils.js:493-496`), and an explicit v2 file says
  uploads off to them too.
- **The version field stays 2.** `v` only gates the visitor-upload migration
  (`NomadGuard.h:459-466`: files older than v2 read as uploads off). Nothing in this change alters
  the meaning of a key, and unknown keys are already tolerated everywhere (below). A v3 would
  also be accepted (`version < 2` is the only test), so bumping gains nothing.
- **This file reaches new cards only.** Interface updates never write dotfiles or `/.system-*`
  (`tools/ui-manifest.py:96,111-113`), and `docs/INSTALL.md:812` tells people not to copy it.

**What the kept pages do with a card whose config still names old sections**
(for example `hiddenPages: ["games","maps","archive","translate","cookbook","workshop","chat"]`,
`dlOff: ["books","files"]`, `ulOff: ["files","cookbook"]`, `watchOff: true`):

| Reader | Behaviour after this guide | Needs code? |
|---|---|---|
| `menu.html` pre-paint and `applyUiConfig` | Only looks up the four tiles' keys; extra keys never match | no |
| `nomad-utils.js` `canDownload`/`canUpload` | Look up the current page's key (`movies`, `shows`, `music`, `gallery`, `menu`); extra keys never match | no |
| `nomad-utils.js` `applyFeaturePolicy` | Reads `marksOff` only; `watchOff` ignored | no |
| `admin.js` Pages table | Draws four rows. `savePerms` rebuilds `hiddenPages`, `dlOff` and `ulOff` from the drawn rows only (`admin.js:1715-1718`), so **the first save of the Pages card drops every old key**. Until then they sit in the file harmlessly | no |
| `admin.js` `saveUiConfig` | Sends only known keys (`admin.js:1740-1743`). `watchOff` is no longer sent, so it falls out on first save | no |
| Firmware (new) `refreshUiFlags`/`uiConfigBuild` | Belongs to the firmware guide. `dlOff`/`ulOff` are already filtered by `pageBit()` (`2582-2585`), so old names drop out once `kMenuPages` is shortened. `hiddenPages` is copied as any string under 24 bytes (`2569-2573`): ask the firmware guide to filter it by `pageBit()` too | firmware |

No migration code is needed on the pages.

**Exact JSON fields the kept pages read** (for the firmware guide to keep):

`GET /api/ui-config` (and the file fallback):
| Field | Type | Reader |
|---|---|---|
| `hiddenPages` | string[] of `movies`/`shows`/`music`/`gallery` | `menu.html:1386-1396`, `admin.js:1658,1692` |
| `motd` | string, at most 120 | `menu.html:1399-1406`, `admin.js:1671` |
| `downloadsDisabled` | bool | `nomad-utils.js:509`, `admin.js:1697` |
| `dlOff` | string[] page keys | `nomad-utils.js:509`, `admin.js:1693` |
| `uploadsDisabled` | bool | `nomad-utils.js:514`, `admin.js:1698` |
| `ulOff` | string[] page keys | `nomad-utils.js:514`, `admin.js:1694` |
| `marksOff` | bool | `nomad-utils.js:549`, `admin.js:1673` |
| `ulReset` | bool, RAM only, never sent back | `admin.js:1664` |
| `watchOff` | bool | **no longer read** (Watch Together module); keep it if Watch Together stays |
| `v` | 2 | written by `admin.js:1740` |

`POST /api/ui-config` body (form field `body`, JSON): `{v:2, hiddenPages, downloadsDisabled,
uploadsDisabled, dlOff, ulOff, motd, marksOff}` (plus `watchOff` only if Watch Together stays).

`GET /api/menu`: **no kept page reads it after 4.1.** Today `menu.html:1474` reads `archive`,
`games`, `maps`, `translate`, `cookbook`, `workshop`: all six are removed sections. The firmware
guide can remove the route (`JcorpNomadProject.ino:7804`), its handler and cache (`4270-4344`), and
`nomadMenuTick()` (`9185`).

`GET /api/usage`: `pages` object keyed by page key (`admin.js:2718`). After 4.5 step 10 the page
draws only the four known keys.

### 4.11 `tools/pagetest/`

1. Delete `links_test.mjs` and `check_pages.py` (3.1).
2. `run.sh`: delete `14` (`node "$here/links_test.mjs"`, the one unguarded line) and `15` (`check_pages.py`).
   Delete `16` (epub_guard), `19` (zim_isolation), `20` (zim_app_bridge), `21` (reader_csp) and `24`
   (games_cores) together with their suites (guides 05, 02, 04), or leave them: each is guarded by `[ -e ... ]`. Rewrite the header comment `2-4` to: "The card template's page tests: the
   visitor write policy, the admin sign-in, interface updates and Play on TV in a real browser
   (Playwright)."
3. `visitor_writes_test.mjs`: keep the admin block (`53-77`). Delete the Files block (`79-103`),
   Cookbook (`105-122`) and Whiteboard (`124-151`). Header comment `5-8` loses the Files, Cookbook and
   Whiteboard bullets. Add one check to the admin block so `NomadUI.authHeaders`/`canUpload` stay
   covered, on a kept page:
   `check(await page.evaluate(() => NomadUI.canUpload({ uploadsDisabled: false, ulOff: ['gallery'] }, 'gallery') === false), 'ulOff gallery turns Gallery uploads off');`
   Also add a Gallery visitor check modelled on the deleted Files block: `/gallery.html` with
   `uiCfg = { v:2, uploadsDisabled:true, ulOff:[] }`. The upload button stays hidden for a
   visitor (`gallery.html:1581`) and shows for a browser signed in as the admin.
4. `ui_update_test.mjs:24`: change the fixture path `'/assets/maps/fonts/Noto Sans Medium/0-255.pbf'`
   to `'/assets/fonts/Some Font/0-255.bin'`. It is synthetic: the stand-in site serves it, and it
   exists to test an empty file whose path has a space. It is the only use (`grep -n` finds line
   24 alone).

### 4.12 Documentation

See section 9.

---

## 5. Shared touchpoints

Registries and lists that every section sits in, with the exact entries.

| Registry | Where | Entries to remove | Owner |
|---|---|---|---|
| Home cards | `menu.html:237-251` | Books, Files, Games, Maps, Workshop, More, Archive, Translate, Cookbook, Chat | 10 |
| Pre-paint optional map | `menu.html:264` | `games, maps, archive, translate, cookbook, workshop` | 10 |
| Search buckets | `menu.html:284` | `Books, Files, Games, Cookbook, Workshop` | 10 |
| Search bucket order | `menu.html:1246` | `Books, Games, Cookbook, Workshop, Files` | 10 |
| Optional tile keys | `menu.html:1413` | all six | 10 |
| Continue kinds | `menu.html:958`, `973-979` | `epub, pdf, comic, audio` | 10 |
| Reader table | `menu.html:1317-1322` | all four | 10 |
| Page key aliases | `nomad-utils.js:507` | `epub, pdf, comics -> books` | 10 |
| Feature policy | `nomad-utils.js:548,553` | `watchOff` / `data-watch` | 10 (Watch Together module) |
| Progress migration | `nomad-utils.js:672-697` | audiobook, epub, pdf, comic | 10 |
| Admin `UI_PAGES` | `admin.js:1631-1637` | 9 of 13 | 10 |
| Admin `DL_PAGES` | `admin.js:1641` | `books, files, archive, workshop` | 10 |
| Admin `UL_PAGES` | `admin.js:1642` | `files, cookbook` | 10 |
| Admin library stats | `admin.js:1795`, `1841`, `1854-1858` | book exts, Books, Audiobooks, Files, Games | 10 |
| Admin Usage names | `admin.js:2692-2693` | 9 of 13 | 10 |
| Firmware `kMenuPages` / `kMenuPageNames` | `JcorpNomadProject.ino:2470-2471`, `2478-2479` | `books, files, games, maps, archive, translate, cookbook, workshop, chat` | firmware guide |
| Firmware `pageIndexForFile` table | `JcorpNomadProject.ino:2528-2534` | `books.html, files.html, games.html, maps.html, maps-basic.html, archive.html, translate.html, cookbook.html, workshop.html, chat.html`, and the `/games/` rule at `2535` | firmware guide |
| Firmware `visitorPageOn` | `JcorpNomadProject.ino:2497-2503`: comment "for gallery, files and cookbook, and the Games page being shown for the live whiteboard", and `if (!strcmp(page, "games")) ...` | games branch | firmware guide (04) |
| Firmware UI default | `JcorpNomadProject.ino:2461-2463` | `watchOff` | firmware guide (Watch Together module) |
| Firmware `uiConfigBuild` | `JcorpNomadProject.ino:2579` (`watchOff`); `2569-2573` (`hiddenPages` unfiltered: filter with `pageBit()`) | | firmware guide |
| **Firmware `NomadUsage.h` page counts, stored by position** | `NomadUsage.h:25` (`USAGE_PAGES = sizeof(kMenuPages)`), saved as an array `104-105`, loaded by index `148-149` | Shortening `kMenuPages` from 13 to 4 entries moves every card's saved counts: index 3 (books) becomes gallery, and so on. Fix in the same firmware commit. Write `pages` to the file as an object keyed by page name (as `usageJson(false)` already does at `113-114`) and bump `d["v"]` (`94`) to 2. On load, read an object by name, and for a v1 array map the old 13 positions by the old order `{movies, shows, music, books, gallery, files, games, maps, archive, translate, cookbook, workshop, chat}` (or drop v1 page counts). | firmware guide |
| Firmware `/api/menu` | `JcorpNomadProject.ino:4270-4344`, `7804`, `9185` | whole route: no reader left | firmware guide |
| Firmware cache rule | `JcorpNomadProject.ino:6537` names `/mp-client.js` and `/zim-frame.js`; `6532` names `/EmulatorJS/` and `/Files/` | those names | firmware guide (02, 04, 06) |
| Firmware `/assets/pdf.worker.` policy | `JcorpNomadProject.ino:7294` | pdf worker special case | guide 05 |
| Card tools `page_hidden` docstring | `tools/card-tools/nomad_common.py:379-380` | "ships Games, Maps, Archive, Chat, Translate, Cookbook and Workshop hidden" | card-tools guides; zip rebuild |
| Card tools callers of `hidden_page_note` | `add_media.py:588` (kept), `import_zim.py:125`, `map_build.py:497`, `map_packs.py:312`, `map_tiles.py:391`, `translate_packs.py:644` | callers in deleted tools go with them | 01, 02, 07 |
| Interface manifest | `tools/ui-removed.txt` (cumulative) and `tools/ui-manifest.py --previous` | see section 7 | release guide / owner |

---

## 6. Firmware impact

This guide removes no route and no firmware code itself. It does change what the pages need:
- **No kept page reads `/api/menu`** after 4.1. Route `GET /api/menu` -> `handleMenuFeatures`
  (`JcorpNomadProject.ino:4332`, registered `7804`), cache `g_menuJson`/`g_menuAt`/`g_menuLock`
  (`4301-4303`), `menuFeaturesRefresh` (`4307-4322`), `nomadMenuTick` (`4324-4330`, called from
  `loop()` at `9185`, which takes `sdMutex` every 30 s), helpers `menuDirHas` and `menuTranslatePacks`
  (`4270-4299`). All of it is dead once guides 01, 02, 04, 07 and 08 land. List it in the firmware
  guide as one unit.
- **`watchOff`** is no longer read or written by the pages (Watch Together module).
- **`kMenuPages` and `NomadUsage.h`**: see section 5. That is the one firmware-side data-format
  hazard this guide found.
- **`hiddenPages` enforcement** stays useful for the four kept pages (the firmware answers
  `sendPageOff` for a hidden kept page). Shrinking `pageIndexForFile`'s table is the firmware
  guide's job.
- `JcorpNomadProject.ino:2414` comment "(settings, .system-ui.json)": unaffected.

Settings keys, NVS keys, tasks and buffers: none in this guide's area.

---

## 7. Units and cards already in the field

| What the updated unit meets | What happens | Action |
|---|---|---|
| Old root pages and assets on the card | Removed by the signed interface update only if listed. **887 interface files go across all guides**: 17 root files (16 removed pages + `placeholder.jpg`), 24 top-level assets, 9 `assets/leaflet/`, 792 `assets/maps/` (769 fonts), 45 `EmulatorJS/`. The limit is **512 removes** per list. This guide's own share is 2 files (`/placeholder.jpg`, `/assets/jquery.min.js`). | The release design must split removals across two or more interface releases, or add a recursive-remove primitive. Owner and release guide: section 12. `--previous` produces this guide's two removes automatically. Add both to `tools/ui-removed.txt` anyway, so a card that skips a release still loses them: `/placeholder.jpg`, `/assets/jquery.min.js`. |
| `/.system-ui.json` with old keys | Ignored by the pages; dropped on the admin's next Pages save (4.10) | none |
| Usage file with 13 positional page counts | Mis-assigned unless the firmware fixes the format (section 5) | firmware guide |
| Browser `localStorage` `nomadMenuTiles.v1`, `nomadMenuMore.v1` | Stale optional-tile answers | Removed by the new pre-paint script (4.1 step 3) |
| Browser `localStorage` `nomadMenuHidden.v1` | Still used | none |
| Browser `localStorage` `nomad:progress:v1` with `epub/pdf/comic/audio` rows | Hidden from Continue; purged on first read (4.2 step 5) | done in code |
| Browser keys `nomad_resume_store_v1`, `nomad_epub_progress_*`, `nomad_pdf_progress_*`, `comic_page_*`, and the bookmark store's book rows | No longer read by `_migrate` | Guide 05 decides whether to clear them; this guide only stops reading them |
| Bookmarks/home-screen links to `/books`, `/maps`, `/archive?a=...`, `/epub.html?path=` ... | After the update those files are gone. The firmware's fallback for a missing page is out of this guide's scope | firmware guide: consider a redirect of removed page names to `/menu` |
| **Old pages on a card that got the new firmware but not yet the interface update** | Old `menu.html` asks `/api/menu`. If the firmware removed it (404), the old page falls back to its six probes (`menu.html:1484-1499`). `probeTranslate` reads `/Translate/manifest.json` and `probeDirBucket` lists `/Cookbook` and `/Workshop` **straight from the card**, so a card holding those folders still shows Translate/Cookbook/Workshop cards pointing at pages that may still be on the card | Ship the interface update with or before the firmware, or keep `/api/menu` answering `{}`-style all-false for one release so old menus show nothing extra. Owner/release decision (section 12) |
| Old `admin.js` against new firmware | Sends `watchOff`; firmware drops or ignores unknown keys | none |

---

## 8. Tests

| Suite / file | What it checks today | Change |
|---|---|---|
| `tools/pagetest/links_test.mjs` | Extracts `safeLink` from `workshop.html:881` and `scriptUrl` from `assets/nomad-epub-guard.js:26` and runs 40 URL cases | **DELETE** (both targets removed; no kept file has a `nomad-test:` block) |
| `tools/pagetest/check_pages.py` | Walks every non-minified `.html`/`.js` in the template (skipping `EmulatorJS/`) for pdf.js `getDocument` without `isEvalSupported:false`, `ePub()` without `NomadEpubGuard.protect`, error text into `innerHTML`; then the CSP of `pdf.html`, `epub.html` and `games.html` (57 checks) | **DELETE**: with no PDF/EPUB reader and no games page, the generic walk finds nothing and the named pages are gone |
| `tools/pagetest/visitor_writes_test.mjs` | admin notice (kept); Files upload button; Cookbook sign-in; Whiteboard retries | EDIT (4.11 step 3) |
| `tools/pagetest/ui_update_test.mjs` | admin interface update | EDIT fixture path (4.11 step 4) |
| `tools/pagetest/admin_session_test.mjs` | admin sign-in cookie | keep; it loads `admin.html`, which keeps working |
| `tools/pagetest/cast_ui_test.mjs` | Play on TV from its own test page | keep |
| `epub_guard_test.mjs`, `reader_csp_test.mjs` (05), `games_cores_test.mjs` (04), `zim_app_bridge_test.mjs`, `zim_isolation_test.mjs` (02) | removed pages | DELETE in those guides, and their `run.sh` lines |
| `tools/pagetest/run.sh` | runs all of the above; first fails if any suite imports Playwright directly | EDIT (4.11 step 2) |
| `tools/setuptest/` (`setuptest.cpp`, `pagetest.mjs`, `setup_flow_test.mjs`, `run.sh`) | `NomadSetup.h` rules; `RULES` block byte-identical between `NomadSetupPage.h` and `admin.js`; crypto from `assets/nomad-crypto.js`; `/setup` flow | **no change**: names no section. `admin.js` edits must not touch the `RULES` block |
| `.github/workflows/firmware.yml:82` | runs `tools/pagetest/run.sh` and `tools/setuptest/run.sh` | no change (paths stay) |

**New check worth adding** (replaces what `links_test`/`check_pages` gave the template): a
`tools/pagetest/shell_test.py` run from `run.sh` that
1. runs the appendix A walk with the kept roots and **fails on any reference from a kept file to a
   template path that doesn't exist** (dangling `src`, `href`, `fetch`, `/x.html`), resolving
   `/name` to `name.html`. Its allow-list is the API routes and card-content prefixes (`/api/`,
   `/auth/`, `/listfiles`, `/upload`, `/media`, `/.system-index/`, `/Movies/`, `/Shows/`, `/Music/`,
   `/Gallery/`, `/setup`, `/menu`, `/admin`).
2. fails if any kept file matches the forbidden-words pattern of section 10 (outside its
   exceptions), so a removed section can't come back.
3. fails if `UI_PAGES` in `admin.js` and the `data-bucket` cards in `menu.html` disagree.
A private-copy run of the script in appendix A on the edited tree is how to prove step 1.

---

## 9. Documentation and strings

Words in the kept interface itself are covered in section 4. Documents:

| Where | Now | Change |
|---|---|---|
| `README.md:46` | "a home screen with a search, cards for the sections the admin has switched on and a More card for the rest" | "a home screen with a search and a card for each section (Movies, Shows, Music, Gallery)" |
| `README.md:49` | "visitors can add photos to Gallery and files to Files and write recipes in Cookbook, and that's all (plus the shared Whiteboard on the Games page, while Games is shown): films, archives, maps and everything else..." | "visitors can add photos to Gallery, and that's all: films, music and everything else..." |
| `README.md:70` | "Search: find media across every section" | keep (still true) |
| `README.md:190` | "Turn on the pages you want under Pages (Games, Maps, Archive, Translate, Cookbook, Workshop and Chat start hidden, and so does Play on TV)" | "Choose what visitors see under Pages (every section shows; Play on TV starts off)" |
| `docs/INSTALL.md:693-695` | ".system-ui.json ... Games, Maps, Archive, Translate, Cookbook, Workshop and Chat start hidden" | "It holds the starting page settings: every page shows and visitor uploads start off." |
| `docs/INSTALL.md:747-749` | step 6 lists the hidden pages | "Choose what visitors see. Admin panel -> Pages. Play on TV is off and visitor uploads are off until you turn them on there." |
| `docs/INSTALL.md:696-698` | placeholder content (Archive, Maps, games) | guides 01, 02, 04 |
| `docs/INSTALL.md:808-810` | "*.jpg" and the `EmulatorJS/` folder | `*.jpg` stays (Logo is png; no root jpg after `placeholder.jpg` goes: drop `*.jpg`); EmulatorJS bullet: guide 04 |
| `docs/INSTALL.md:880` | "A page is missing from the menu: It's hidden. Admin panel -> Pages." | keep |
| `docs/security-fixes/R-ui-redesign-spec.md:93-105` | the nine cards and the More card rule | Owner amends the spec (a historical, owner-supplied document): mark *(amended)* with "Movies, Shows, Music, Gallery; no More card" |
| `LICENSING.md:66-67` | "the placeholder poster (`SD_Card_Template/placeholder.jpg` and its copies, listed in `brand/README.md`)" | "the placeholder posters (the copies listed in `brand/README.md`)" |
| `THIRD-PARTY-NOTICES.md:38` | jQuery row | delete |
| `THIRD-PARTY-NOTICES.md:103` | "Travel's own posters (`placeholder.jpg` and its copies)" | "Travel's own posters (the placeholder covers in `Movies/` and `Shows/`)" |
| `brand/README.md:13` | poster -> `SD_Card_Template/placeholder.jpg` (cover for a game or a book) and its copies | name `Movies/MoviePlaceholder.jpg`, `Movies/MoviePlaceholder2.jpg`, `Shows/Placeholder Show.jpg` directly |
| `brand/README.md:27-28` | `convert ... SD_Card_Template/placeholder.jpg` then `cp` to five copies including `Books/` and `Files/` | write to `/tmp/poster.jpg`, copy to the three Movies/Shows names only (Books/Files copies go with guides 05/06) |
| `tools/card-tools/nomad_common.py:379-380` | docstring about the template's hidden pages | "The card template shows every page; the admin can hide one under Pages." (zip rebuild) |
| `admin.html:1164`, `1159`, `1193-1204` | Community & sharing, upload text, Watch Together, Clear chat/whiteboard | section 4.6 |

---

## 10. Proof of removal

Run from the repository root after all guides land. Each must print nothing, except the
listed exceptions.

```sh
K="SD_Card_Template/index.html SD_Card_Template/appleindex.html SD_Card_Template/menu.html \
SD_Card_Template/movies.html SD_Card_Template/shows.html SD_Card_Template/music.html \
SD_Card_Template/songs.html SD_Card_Template/playlist.html SD_Card_Template/queue.html \
SD_Card_Template/gallery.html SD_Card_Template/admin.html SD_Card_Template/admin.js \
SD_Card_Template/filebrowser.html SD_Card_Template/theme-customization-ui.html \
SD_Card_Template/nomad-utils.js SD_Card_Template/nomad-icons.js SD_Card_Template/nomad-settings.js \
SD_Card_Template/theme-boot.js SD_Card_Template/theme-manager.js SD_Card_Template/master.css \
SD_Card_Template/default-themes.json SD_Card_Template/.system-ui.json SD_Card_Template/assets/nomad-*.js"

# 1. no kept file names a removed section, page, route or format
grep -n -i -E '\b(maps?|archive|zim|kiwix|wiki|chat|party|together|games?|emulat|roms?|books?|comics?|epub|pdf|audiobook|readaloud|docview|translat|cookbook|recipe|workshop|whiteboard|opds|leaflet|maplibre)\b|/files\b|files\.html|data-watch|watchOff|nomad-no-watch|\.cook\b' $K
#   allowed: nomad-icons.js 'book'/'books' icon names; assets/nomad-files.js ICON row naming
#   epub|pdf|mobi|azw3|cbz|cbr|djvu (generic file-type icons in the admin file browser) and
#   MEDIA's pdf|epub (opens in the browser); movies.html "maps" (a JS lookup-map variable,
#   movies.html:293-316); gallery.html/shows.html 'Map' objects (JS Map); "_resume.maps".
#   Re-read every remaining hit; anything else is a leftover.

# 2. no request to a removed route from a kept file
grep -n -E "/api/(menu|maps-list|archive-list|games-list|mp/|chat|party|zimserve)|/Translate/|/opds/|/zimview/|/\.whiteboard|/\.chat" $K

# 3. no kept file loads a deleted asset
grep -n -E "nomad-(zim|xlate|docs|model|epub|pdf-reader|readaloud)|zim-frame|mp-client|jszip|pako|fzstd|xzwasm|uncompress|unzipit|libunrar|epub\.min|pdf(\.worker)?\.min|chess\.min|tenuki|jquery|placeholder\.jpg" $K

# 4. the tile and admin registries hold exactly the four
grep -n 'data-bucket=' SD_Card_Template/menu.html          # Movies, Shows, Music, Gallery: 4 lines
grep -n -A3 '^const UI_PAGES' SD_Card_Template/admin.js     # movies, shows, music, gallery
grep -n -E '^const (DL|UL)_PAGES' SD_Card_Template/admin.js # [movies, shows, music] and [gallery]

# 5. the files this guide deletes are gone, and no tracked file names them (README/brand excepted after their edit)
ls SD_Card_Template/placeholder.jpg SD_Card_Template/assets/jquery.min.js tools/pagetest/links_test.mjs tools/pagetest/check_pages.py 2>/dev/null
git grep -n -E "placeholder\.jpg|jquery\.min|links_test|check_pages" -- . ':!docs/media-only-cleanup'

# 6. template default
cat SD_Card_Template/.system-ui.json   # exactly {"v":2,"hiddenPages":[],"downloadsDisabled":false,"uploadsDisabled":true,"motd":""}

# 7. the dependency walk on the edited tree (private copy): list (a) is empty, and the
#    unresolved-references list holds only API routes and card content
python3 -I <scratch>/depgraph.py <copy-of-repo>

# 8. tests (private copy or CI)
bash tools/pagetest/run.sh && bash tools/setuptest/run.sh
```

Manual check in a browser against a test card: the home shows four cards in Movies, Shows, Music,
Gallery order. Search for a film, a show, a song and a photo, and each opens its page. Continue
shows only films and episodes. With `hiddenPages:["music"]` the Music card is gone after reload
and `/music` answers the "turned off" page. Admin Pages shows four rows, Library shows no Books or
Files tile, and "Pages opened" draws no unknown key.

---

## 11. Order of work, and what depends on other guides

1. **This guide's page edits (4.1-4.9) can go first,** before any section page is deleted. The
   kept interface then stops linking to, loading or probing removed sections. Removed pages can
   still be opened by URL until their guides delete them, so nothing breaks in between.
2. Guides 01-08 delete their pages, assets and firmware.
3. Then this guide's deletes: `placeholder.jpg` (needs 04 and 05 done), `jquery.min.js` (any time),
   `links_test.mjs` and `check_pages.py` (with or after 05 and 08, whose files they read), and the
   `run.sh` cleanup.
4. Firmware guide: shrink `kMenuPages` together with the `NomadUsage.h` format change; remove
   `/api/menu`; filter `hiddenPages`; drop `watchOff` if Watch Together goes.
5. Card-tools guides rebuild `Travel-Card-Tools.zip`; release guide settles the 887-removes split.
6. Docs (section 9) last, once the decisions in section 12 are made.

Watch Together module (skippable): 4.2 step 3, 4.5 steps 2/4/5, 4.6 step 2, 4.7 steps 1-2,
4.8 steps 1-2. **If kept:** skip all of them, keep `watchOff` in the contract and in the firmware,
and the admin switch's tooltip `admin.html:1194` changes from "Movies, Shows and the Games page" to
"Movies and Shows".

---

## 12. Risks, unknowns and questions for the owner

1. **Home-screen layout with four cards: redesign or keep (owner decision).** The grid is one
   column under 600 px, two up to 960 px, three above (`menu.html:68-70`). Four cards give 2x2 on
   a tablet, but **3 + 1 on a desktop**. The "nine cards" and More rules of
   `R-ui-redesign-spec.md:93-105` no longer apply. Deleting them is not a redesign. A redesign
   would be choosing 2 or 4 columns above 960 px, larger cards, or putting Continue more forward.
   This guide only deletes; the column count is the owner's call.
2. **Search with four sections.** It still makes sense: it searches titles inside the sections.
   The "Open <page>" shortcuts (`pageShortcuts`) matter less with four visible cards. Keep or drop:
   owner.
3. **Interface update limit: 887 removes against 512.** This needs a decision (two releases, or a
   folder-remove primitive in `NomadUiManifest.h`). Without it, an update either fails or leaves
   files behind.
4. **Usage counts by position** (`NomadUsage.h`): silent wrong numbers in the admin's Activity if
   the firmware guide misses it.
5. **Old interface on new firmware** (section 7 last rows): old menus probe the card directly for
   Translate, Cookbook and Workshop.
6. **Gallery downloads per page:** Gallery honours `dlOff` for `gallery` but the admin never
   offered the box. Add `'gallery'` to `DL_PAGES`?
7. **Admin card name** "Community & sharing" once chat, whiteboard and Watch Together go.
8. **`placeholder.jpg`**: deleting it means the brand recipe writes the Movies/Shows copies
   directly. Keeping it would be harmless but would leave an unused 48 KB file.
9. UNVERIFIED: how the firmware answers a request for a deleted page (`/books`) once the file is
   gone. It is outside this guide; it matters for people's bookmarks.

---

## 13. Search log

**Scripts (appendices):** `depgraph.py` (every reference in 85 parsed template files; 1,163
content files listed, not parsed); `usage.py` (icons and `master.css` selectors, kept against removed).

**Files read in full:** `menu.html` (1-1545), `nomad-utils.js` (1-1466), `nomad-icons.js`,
`check_pages.py`, `links_test.mjs`, `visitor_writes_test.mjs:1-104`, `filebrowser.html`,
`.system-ui.json`, `admin.html:930-1403` (the body; `1-929` is `<style>` and the head, grepped),
`admin.js:1-300`, `900-1020`, `1585-1870`, `2165-2265`, `2365-2455`, `2660-2733`. The rest of `admin.js`
(auth, settings, logs, theme, updates, firmware, backup, QR) was covered by the broad grep below
plus reading every hit; no section is named there. `JcorpNomadProject.ino:2450-2600`, `4270-4344`;
`NomadUsage.h:1-200`; `NomadGuard.h:450-466`; `tools/ui-manifest.py:75-132`; `tools/pagetest/run.sh`;
`tools/setuptest/run.sh`; header comments of every `tools/pagetest/*.mjs`.

**Read by targeted ranges and grep (no hits beyond those cited):** `index.html`, `appleindex.html`
(diffed against each other: they differ only in the captive-sheet steps and the PC/phone button),
`movies.html` (`218-240`, `625-660`, `1040-1050`), `shows.html` (`96-99`, `1004-1014`, `1076-1084`,
`1466-1474`), `music.html`, `songs.html`, `playlist.html`, `queue.html`, `gallery.html`,
`theme-boot.js` (`362-392`), `theme-manager.js`, `nomad-settings.js`, `theme-customization-ui.html`,
`default-themes.json` (theme names and descriptions only), `master.css` (blocks listed in 4.4),
`assets/nomad-files.js` (`55-64`, `230-250`), `assets/nomad-cast.js`, `assets/nomad-qr.js`,
`assets/nomad-crypto.js`, `assets/nomad-marks.js:1-12`.

| Pattern (case-insensitive unless noted) | Over | Hits | Outcome |
|---|---|---|---|
| broad section regex (`maps?, archive, zim, wiki, chat, watch, party, together, games?, roms?, emulat, books?, comic, epub, pdf, audiobook, read aloud, files, docview, translat, cookbook, recipe, workshop, whiteboard, card-tools, opds, kiwix, encyclop, /api/mp`) | `admin.js` | ~60 lines (most `.map(`/`files` false positives) | the 17 real ones are in 4.5 |
| same | `admin.html` | 26 | 7 real (`1025` Files tab is the admin browser, kept; `1159`, `1164`, `1194-1203`) |
| same, plus `leaflet` | `index.html appleindex.html nomad-icons.js nomad-settings.js theme-boot.js theme-manager.js theme-customization-ui.html default-themes.json master.css filebrowser.html assets/nomad-{files,cast,qr,crypto,marks}.js` | 46 | real: `master.css:115,639,762`; `nomad-files.js:58,61`; `nomad-marks.js:2,6`; icons `book/books`; rest are `transform:translate`, `swatch`, `.map(` |
| same, plus `watch.html`, `/watch`, `watch together`, `/files`, `files.html` | `movies shows music songs playlist queue gallery` | ~90 | real: `movies.html:223,629,652-656`; `shows.html:98,206,1008-1011,1080`; rest are JS `Map`/`.map(`/`translate` |
| `hiddenPages\|nomad_resume_store_v1\|nomad:watch\|watchOff\|marksOff\|data-watch\|data-marks` | kept template files | 21 | in 4.1, 4.2, 4.5, 4.7, 4.8 |
| `NomadProgress\.(note\|finish)` | template | 14 | kinds `film`, `episode` from kept pages; `epub`, `pdf`, `comic`, `audio` from removed pages only |
| each `nomad-utils.js` export (`NomadList`, `NomadNet`, `NomadRetry`, `NomadIndex`, `NomadSubs`, `NomadAdmin`, `NomadUI`, `NomadPrefs`, `NomadProgress`, `NomadBack`, `NomadPlyr`, `NomadStream`, `NomadProjector`, `NomadImages`, `NomadUpload`, `fisherYates`, `requestWakeLock`, `normalizePath`) | kept files | per export | `NomadList`: no kept user (cookbook, workshop only) -> delete; `NomadProjector`: used inside `NomadPlyr.create`, kept |
| NomadUI members (`uploadsOff`, `downloadsOff`, `hideDownloads`, `applyFeaturePolicy`, `isAdminBrowser`, `authHeaders`, `canDownload`, ...) | template | per member | three already unused; `authHeaders` cookbook-only |
| `createElement('script')\|loadScript\|import(\|'/assets/` | kept files | 9 | dynamic loads: `nomad-zim.js` (menu), `nomad-crypto.js`, `nomad-qr.js`, settings and theme code |
| `chess.min\|tenuki.min\|mp-client\|jquery.min\|placeholder.jpg\|marker-icon-2x\|marker-shadow\|sprites\|nomad-zim\|nomad-marks\|Logo.png\|favicon\|Travel-Card-Tools` | template, then whole repo | per term | resolves every "orphan" in list (c) of appendix A: chess/tenuki/mp-client loaded from `Games/*.html` with absolute paths (the script skipped `Games/`); leaflet `marker-icon-2x`/`marker-shadow` built by string in `leaflet.js`; `sprites/` by concatenation in `nomad-maps.js:224`; jQuery truly unused |
| `nomad-test:` | template | 2 | only `workshop.html:881`, `nomad-epub-guard.js:26` |
| `system-ui` | whole repo | 30 | readers: `nomad-utils.js`, `admin.js`, firmware, `nomad_common.py`; docs listed in section 9 |
| `kMenuPages` | firmware | 5 | `NomadUsage.h:25,114` found from this; positional storage confirmed at `104-105`, `148-149` |
| `/api/menu` | whole repo | firmware `7804`, `menu.html:1469` | route dead after 4.1 |
| `"/assets/` and `/assets/` | firmware | 7 | `zim-frame.js` (02), `pdf.worker.` (05), cache rule `6537` (`mp-client`, `zim-frame`) |
| `nomad-utils.js?v=`, `nomad-icons.js?v=`, `admin.js?v=` | kept pages | 22 | bumps in 4.9 |
| `pagetest\|setuptest` | `.github/workflows/*.yml` | 11 | paths unchanged |
| `home screen\|the menu\|More card\|Pages\|hiddenPages\|Watch Together\|search` | `README.md`, `docs/INSTALL.md` | 15 | section 9 (section-specific README lines 70-90 belong to each section's guide) |
| `nine\|More\|card` | `R-ui-redesign-spec.md` | 40 | `93-105` |
| `unzip -l Travel-Card-Tools.zip` | zip | 72 files | 36 entries for map, zim, games and translate tools: card-tools guides |
| `hidden_page_note\|page_hidden(` | `tools/` | 8 | section 5 |
| Interface-path count (`tools/ui-manifest.py` rules applied to `git ls-files`) | template | 919 now, 887 removed, 32 kept | section 7 |

**Dead ends:** "join a party" entry on the home screen: none (`grep -n "join\|party\|code" menu.html`
finds only CSS/encode hits). Card breakdown "legend": there is none in the pages. The breakdown
table (`admin.html:1089-1096`, `admin.js:42-61`) shows whatever folder names the firmware's
`/api/sd-breakdown` returns. Leftover folders such as `/Maps` show there correctly, because they are
the person's data. Header navigation in `nomad-utils.js`: there is none. The header is per page
(`master.css` "header component") plus `theme-boot.js:333-366` for its two buttons, and names no
section. Page gating by `hiddenPages` in `nomad-utils.js`: none. Pages don't gate themselves; the
menu hides cards and the firmware refuses hidden page files (`JcorpNomadProject.ino:6463`).
**The brief is slightly wrong here:** `nomad-utils.js` has no header, navigation or `hiddenPages`
gating, and `nomad-icons.js` is a generic icon set, not one icon per section.

Private-copy run (scratch dir, not the repository): `links_test.mjs` 40 passed and `check_pages.py`
57 passed at baseline. With the 16 removed pages and 3 reader assets deleted, both crash
(ENOENT / FileNotFoundError), which confirms they must go with those pages.

---

## Appendix A. The dependency graph

Script (`depgraph.py`, run as `python3 -I depgraph.py /home/user/travel`). It reads tracked files only (`git ls-files`), resolves `/name` to `name.html` as the firmware serves pretty URLs, and computes reachability from the 13 kept roots without walking through any removed page. Paths built by concatenation are not seen: they were resolved by grep and reading (section 13, row "chess.min..."). Its list (c) entries are all explained there: `chess.min.js`, `tenuki.min.js` and `mp-client.js` are loaded by `Games/*.html` (a skipped content folder), the leaflet images and map sprites by string building inside removed map code, the licence/source texts are not loaded by design, `Travel-Card-Tools.zip` is a download, and `jquery.min.js` is truly unused. Note that `assets/nomad-zim.js` appears under (b) only because of `menu.html:340`, which section 4.1 deletes.

```python
#!/usr/bin/env python3
"""Dependency graph of SD_Card_Template web files (research aid for guide 10).

Usage: python3 -I depgraph.py /home/user/travel  > depgraph.out

Walks every tracked .html/.js/.mjs/.css/.json under SD_Card_Template (sample content
folders are listed, not parsed), extracts references and computes reachability from the
kept roots, ignoring edges that leave a removed page.
"""
import os, re, subprocess, sys, collections

REPO = sys.argv[1]
T = 'SD_Card_Template/'
files = subprocess.check_output(['git', '-C', REPO, 'ls-files', T], text=True).split('\n')
files = [f[len(T):] for f in files if f]
fileset = set(files)

CONTENT = ('Maps/', 'Archive/', 'EmulatorJS/', 'Games/', 'Music/', 'Shows/', 'Books/',
           'Gallery/', 'Movies/', 'Workshop/', 'Files/', 'Cookbook/', 'assets/maps/fonts/')
KEPT_ROOTS = ['index.html', 'appleindex.html', 'menu.html', 'movies.html', 'shows.html',
              'music.html', 'songs.html', 'playlist.html', 'queue.html', 'gallery.html',
              'admin.html', 'filebrowser.html', 'theme-customization-ui.html']
REMOVED_ROOTS = ['maps.html', 'maps-basic.html', 'archive.html', 'zim-sw.js', 'chat.html',
                 'watch.html', 'games.html', 'books.html', 'comics.html', 'epub.html',
                 'pdf.html', 'files.html', 'docview.html', 'translate.html', 'cookbook.html',
                 'workshop.html']

PATS = [
    ('src', r'''\bsrc\s*=\s*["']([^"'#?]+)'''),
    ('href', r'''\bhref\s*=\s*["']([^"'#?]+)'''),
    ('url()', r'''url\(\s*["']?([^"')#?]+)'''),
    ('import', r'''\bimport\s*(?:[\w*{}\s,]+from\s*)?["']([^"']+)["']'''),
    ('import()', r'''\bimport\(\s*["']([^"']+)["']'''),
    ('importScripts', r'''importScripts\(\s*["']([^"']+)'''),
    ('fetch', r'''\bfetch\(\s*[`"']([^`"'?#$]+)'''),
    ('xhr.open', r'''\.open\(\s*["'](?:GET|POST|PUT|DELETE|HEAD)["']\s*,\s*[`"']([^`"'?#$]+)'''),
    ('Worker', r'''new\s+(?:Shared)?Worker\(\s*["']([^"']+)'''),
    ('sw.register', r'''serviceWorker\.register\(\s*["']([^"']+)'''),
    ('location', r'''location(?:\.href)?\s*=\s*[`"']([^`"'?#$]+)'''),
    ('location.assign', r'''location\.(?:assign|replace)\(\s*[`"']([^`"'?#$]+)'''),
    ('window.open', r'''window\.open\(\s*[`"']([^`"'?#$]+)'''),
    ('literal', r'''[`"'](/?(?:[\w.-]+/)*[\w.-]+\.(?:html|js|mjs|css|json|png|jpg|svg|ico|wasm|mem|zip|txt|md))[`"'?#]'''),
    ('literal-path', r'''[`"'](/(?:assets|api|Maps|Archive|Games|Books|Files|Cookbook|Workshop|Translate|EmulatorJS|Movies|Shows|Music|Gallery)/[^`"'\s?#$]*)'''),
]
PATS = [(k, re.compile(p)) for k, p in PATS]

def resolve(src, ref):
    ref = ref.strip()
    if re.match(r'^(https?:|data:|blob:|mailto:|javascript:|tel:|//)', ref) or not ref:
        return None
    if ref.startswith('/'):
        p = ref[1:]
    else:
        p = os.path.normpath(os.path.join(os.path.dirname(src), ref))
    # the firmware serves /name as /name.html (pretty URLs); resolve the same way
    if p not in fileset and (p + '.html') in fileset:
        p = p + '.html'
    return p

edges = collections.defaultdict(set)      # file -> set(target)
refs = []                                  # (src, line, kind, raw, resolved, exists)
parsed = [f for f in files if f.endswith(('.html', '.js', '.mjs', '.css', '.json'))
          and not f.startswith(CONTENT)]
skipped = [f for f in files if f.startswith(CONTENT)]
for f in parsed:
    if f.endswith('.min.js') or f.startswith('assets/maps/maplibre') or f.endswith('libunrar.js'):
        minified = True
    else:
        minified = False
    with open(os.path.join(REPO, T, f), encoding='utf-8', errors='replace') as fh:
        for ln, line in enumerate(fh, 1):
            if minified and len(line) > 2000:
                line = line  # still scan, minified bundles reference workers etc.
            for kind, rx in PATS:
                for m in rx.finditer(line):
                    raw = m.group(1)
                    r = resolve(f, raw)
                    if r is None:
                        continue
                    exists = r in fileset or any(x.startswith(r.rstrip('/') + '/') for x in files) if r.endswith('/') else r in fileset
                    refs.append((f, ln, kind, raw, r, exists))
                    if r in fileset and r != f:
                        edges[f].add(r)

def reach(roots, blocked=()):
    seen, st = set(), list(roots)
    while st:
        x = st.pop()
        if x in seen:
            continue
        seen.add(x)
        if x in blocked:
            continue
        for y in edges.get(x, ()):
            if y not in blocked:
                st.append(y)
    return seen

kept = reach(KEPT_ROOTS, blocked=set(REMOVED_ROOTS))
removed = reach(REMOVED_ROOTS) - kept
web = [f for f in files if not f.startswith(CONTENT)]
orphans = [f for f in web if f not in kept and f not in removed]

def who(target):
    return sorted(s for s, ts in edges.items() if target in ts)

print('# Parsed files:', len(parsed), ' content files listed not parsed:', len(skipped))
for d in CONTENT:
    print('#   content', d, sum(1 for f in skipped if f.startswith(d)))
print('\n## (b) reachable from a kept root (STAY)  [%d]' % len(kept))
for f in sorted(kept):
    print('  ', f, '<-', ', '.join(who(f)) or '(root)')
print('\n## (a) reachable only through removed pages (DELETABLE)  [%d]' % len(removed))
for f in sorted(removed):
    print('  ', f, '<-', ', '.join(who(f)) or '(root)')
print('\n## (c) reachable from nothing (ORPHANED or loaded by a path the script cannot resolve)  [%d]' % len(orphans))
for f in sorted(orphans):
    print('  ', f, '<-', ', '.join(who(f)) or '(nothing)')
print('\n## Edges from kept roots/kept files into removed roots (each is an edit)')
for s in sorted(kept):
    for t in sorted(edges.get(s, ())):
        if t in REMOVED_ROOTS:
            lines = sorted({ln for (a, ln, k, raw, r, e) in refs if a == s and r == t})
            print('  ', s, '->', t, 'lines', lines)
print('\n## Unresolved references from kept files (API routes, card content, dynamic)')
for (a, ln, k, raw, r, e) in refs:
    if a in kept and not e and r not in fileset:
        print('   %s:%d [%s] %s' % (a, ln, k, raw))
```

Output at the baseline (before any edit):

```text
# Parsed files: 85  content files listed not parsed: 1163
#   content Maps/ 188
#   content Archive/ 71
#   content EmulatorJS/ 45
#   content Games/ 27
#   content Music/ 24
#   content Shows/ 8
#   content Books/ 8
#   content Gallery/ 7
#   content Movies/ 6
#   content Workshop/ 4
#   content Files/ 4
#   content Cookbook/ 2
#   content assets/maps/fonts/ 769

## (b) reachable from a kept root (STAY)  [33]
   .system-ui.json <- admin.js, nomad-utils.js
   Logo.png <- appleindex.html, archive.html, books.html, chat.html, cookbook.html, files.html, gallery.html, games.html, index.html, master.css, menu.html, movies.html, music.html, shows.html, translate.html, watch.html, workshop.html
   admin.html <- filebrowser.html, nomad-settings.js
   admin.js <- admin.html
   appleindex.html <- (root)
   assets/nomad-cast.js <- movies.html, shows.html
   assets/nomad-crypto.js <- admin.html, nomad-utils.js
   assets/nomad-files.js <- admin.html, filebrowser.html
   assets/nomad-marks.js <- books.html, comics.html, epub.html, movies.html, pdf.html, shows.html
   assets/nomad-qr.js <- admin.js
   assets/nomad-zim.js <- archive.html, menu.html, zim-sw.js
   assets/plyr.css <- archive.html, gallery.html, movies.html, shows.html, watch.html
   assets/plyr.min.js <- archive.html, gallery.html, movies.html, shows.html, watch.html
   assets/plyr.svg <- nomad-utils.js
   default-themes.json <- nomad-settings.js, theme-manager.js
   favicon.ico <- appleindex.html, chat.html, cookbook.html, docview.html, files.html, games.html, index.html, maps-basic.html, maps.html, menu.html, theme-customization-ui.html, translate.html, watch.html, workshop.html
   filebrowser.html <- (root)
   gallery.html <- menu.html
   index.html <- archive.html, zim-sw.js
   master.css <- admin.html, appleindex.html, archive.html, books.html, chat.html, comics.html, cookbook.html, docview.html, epub.html, filebrowser.html, files.html, gallery.html, games.html, index.html, maps-basic.html, maps.html, menu.html, movies.html, music.html, pdf.html, playlist.html, queue.html, shows.html, songs.html, theme-customization-ui.html, translate.html, watch.html, workshop.html
   menu.html <- admin.html, appleindex.html, archive.html, assets/maps/nomad-maps.js, books.html, chat.html, cookbook.html, files.html, gallery.html, games.html, index.html, maps-basic.html, maps.html, master.css, movies.html, music.html, shows.html, translate.html, workshop.html
   movies.html <- menu.html
   music.html <- menu.html
   nomad-icons.js <- admin.html, archive.html, books.html, comics.html, cookbook.html, docview.html, epub.html, filebrowser.html, gallery.html, maps.html, menu.html, movies.html, music.html, pdf.html, playlist.html, queue.html, shows.html, songs.html, translate.html, watch.html
   nomad-settings.js <- theme-boot.js
   nomad-utils.js <- admin.html, archive.html, books.html, comics.html, cookbook.html, docview.html, epub.html, filebrowser.html, files.html, gallery.html, games.html, maps.html, menu.html, movies.html, music.html, pdf.html, playlist.html, queue.html, shows.html, songs.html, watch.html, workshop.html
   playlist.html <- music.html
   queue.html <- music.html
   shows.html <- menu.html
   songs.html <- music.html
   theme-boot.js <- admin.html, appleindex.html, archive.html, books.html, chat.html, comics.html, cookbook.html, docview.html, epub.html, filebrowser.html, files.html, gallery.html, games.html, index.html, maps-basic.html, maps.html, menu.html, movies.html, music.html, pdf.html, playlist.html, queue.html, shows.html, songs.html, theme-customization-ui.html, translate.html, watch.html, workshop.html
   theme-customization-ui.html <- admin.html
   theme-manager.js <- admin.html, appleindex.html, archive.html, books.html, chat.html, comics.html, cookbook.html, docview.html, epub.html, filebrowser.html, files.html, gallery.html, games.html, index.html, maps-basic.html, maps.html, menu.html, movies.html, music.html, nomad-settings.js, pdf.html, playlist.html, queue.html, shows.html, songs.html, theme-customization-ui.html, translate.html, watch.html, workshop.html

## (a) reachable only through removed pages (DELETABLE)  [53]
   EmulatorJS/data/loader.js <- games.html
   archive.html <- menu.html
   assets/epub.min.js <- archive.html, epub.html
   assets/fzstd.min.js <- archive.html, zim-sw.js
   assets/jszip.min.js <- archive.html, epub.html
   assets/leaflet/images/layers-2x.png <- assets/leaflet/leaflet.css
   assets/leaflet/images/layers.png <- assets/leaflet/leaflet.css
   assets/leaflet/images/marker-icon.png <- assets/leaflet/leaflet.css
   assets/leaflet/leaflet.css <- assets/leaflet/leaflet.js, maps-basic.html
   assets/leaflet/leaflet.js <- maps-basic.html
   assets/leaflet/protomaps-leaflet.js <- maps-basic.html
   assets/libunrar.js <- assets/uncompress.js
   assets/libunrar.js.mem <- assets/uncompress.js
   assets/maps/basemaps.js <- maps.html
   assets/maps/maplibre-gl-shared.mjs <- assets/maps/maplibre-gl-worker.mjs, assets/maps/maplibre-gl.mjs
   assets/maps/maplibre-gl-worker.mjs <- assets/maps/maplibre-gl.mjs
   assets/maps/maplibre-gl.css <- maps.html
   assets/maps/maplibre-gl.mjs <- assets/maps/nomad-maps.js
   assets/maps/nomad-coords.js <- maps.html
   assets/maps/nomad-maps.js <- maps.html
   assets/maps/nomad-overzoom.js <- maps-basic.html, maps.html
   assets/maps/nomad-route.js <- maps.html
   assets/maps/pmtiles.js <- maps-basic.html, maps.html
   assets/nomad-docs.js <- docview.html
   assets/nomad-epub-guard.js <- archive.html, epub.html
   assets/nomad-epub-reader.js <- epub.html
   assets/nomad-model.js <- workshop.html
   assets/nomad-pdf-reader.js <- pdf.html
   assets/nomad-readaloud.js <- epub.html
   assets/nomad-xlate.js <- translate.html
   assets/pako.min.js <- comics.html
   assets/pdf.min.js <- archive.html, pdf.html
   assets/pdf.worker.min.js <- archive.html, assets/nomad-pdf-reader.js
   assets/uncompress.js <- comics.html
   assets/unzipit.min.js <- assets/nomad-docs.js, assets/nomad-model.js
   assets/xzwasm.min.js <- archive.html, zim-sw.js
   assets/zim-frame.js <- zim-sw.js
   books.html <- comics.html, epub.html, menu.html, pdf.html
   chat.html <- menu.html
   comics.html <- books.html, files.html, menu.html
   cookbook.html <- menu.html
   docview.html <- files.html, menu.html
   epub.html <- books.html, files.html, menu.html
   files.html <- docview.html, menu.html
   games.html <- menu.html, watch.html
   maps-basic.html <- maps.html
   maps.html <- menu.html
   pdf.html <- books.html, files.html, menu.html
   placeholder.jpg <- games.html
   translate.html <- menu.html
   watch.html <- movies.html, shows.html
   workshop.html <- menu.html
   zim-sw.js <- archive.html

## (c) reachable from nothing (ORPHANED or loaded by a path the script cannot resolve)  [21]
   Travel-Card-Tools.zip <- (nothing)
   assets/chess.min.js <- (nothing)
   assets/jquery.min.js <- (nothing)
   assets/leaflet/images/marker-icon-2x.png <- (nothing)
   assets/leaflet/images/marker-shadow.png <- (nothing)
   assets/leaflet/protomaps-leaflet.LICENSE.txt <- (nothing)
   assets/maps/LICENSE-basemaps.md <- (nothing)
   assets/maps/LICENSE-maplibre.txt <- (nothing)
   assets/maps/LICENSE-pmtiles.txt <- (nothing)
   assets/maps/SOURCE.txt <- (nothing)
   assets/maps/sprites/LICENSE.md <- (nothing)
   assets/maps/sprites/v4/dark.json <- (nothing)
   assets/maps/sprites/v4/dark.png <- (nothing)
   assets/maps/sprites/v4/dark@2x.json <- (nothing)
   assets/maps/sprites/v4/dark@2x.png <- (nothing)
   assets/maps/sprites/v4/light.json <- (nothing)
   assets/maps/sprites/v4/light.png <- (nothing)
   assets/maps/sprites/v4/light@2x.json <- (nothing)
   assets/maps/sprites/v4/light@2x.png <- (nothing)
   assets/mp-client.js <- (nothing)
   assets/tenuki.min.js <- (nothing)

## Edges from kept roots/kept files into removed roots (each is an edit)
   menu.html -> archive.html lines [248]
   menu.html -> books.html lines [240, 1334]
   menu.html -> chat.html lines [251]
   menu.html -> comics.html lines [977, 1320]
   menu.html -> cookbook.html lines [250, 1348]
   menu.html -> docview.html lines [1321]
   menu.html -> epub.html lines [975, 1318]
   menu.html -> files.html lines [242]
   menu.html -> games.html lines [243, 1345]
   menu.html -> maps.html lines [244]
   menu.html -> pdf.html lines [976, 1319]
   menu.html -> translate.html lines [249]
   menu.html -> workshop.html lines [245, 1349]
   movies.html -> watch.html lines [656]
   shows.html -> watch.html lines [1011]

## Unresolved references from kept files (API routes, card content, dynamic)
   admin.html:946 [href] /setup
   admin.js:34 [fetch] /sdinfo
   admin.js:65 [fetch] /api/sd-breakdown
   admin.js:65 [literal-path] /api/sd-breakdown
   admin.js:81 [literal-path] /api/sd-scan
   admin.js:175 [fetch] /api/video-check
   admin.js:175 [literal-path] /api/video-check
   admin.js:188 [literal-path] /api/video-check
   admin.js:216 [fetch] /listfiles
   admin.js:239 [fetch] /scan-status
   admin.js:276 [literal-path] /api/reindex
   admin.js:378 [fetch] /auth/challenge
   admin.js:389 [fetch] /auth/login
   admin.js:642 [fetch] /auth/sessions
   admin.js:662 [fetch] /auth/logout
   admin.js:813 [fetch] /scan-status
   admin.js:928 [literal-path] /api/wifi-mode
   admin.js:988 [literal-path] /api/wifi-scan
   admin.js:1068 [literal-path] /api/wifi-mode
   admin.js:1091 [literal-path] /api/wifi-mode
   admin.js:1119 [fetch] /cpu-temp
   admin.js:1169 [fetch] /auth/sessions
   admin.js:1228 [location.assign] /setup
   admin.js:1257 [fetch] /auth/challenge
   admin.js:1258 [location.assign] /setup
   admin.js:1648 [fetch] /api/ui-config
   admin.js:1648 [literal-path] /api/ui-config
   admin.js:1745 [literal-path] /api/ui-config
   admin.js:1760 [fetch] /listfiles
   admin.js:1780 [literal-path] /api/chat/clear
   admin.js:1807 [fetch] /listfiles
   admin.js:1820 [fetch] /.system-index/
   admin.js:1909 [literal-path] /api/update/env
   admin.js:2005 [literal-path] /api/update/manifest
   admin.js:2021 [literal-path] /api/update/check
   admin.js:2113 [literal-path] /api/update/stage
   admin.js:2134 [literal-path] /api/update/commit
   admin.js:2159 [literal-path] /api/update/abort
   admin.js:2186 [literal-path] /api/activity
   admin.js:2227 [literal-path] /api/activity/
   admin.js:2250 [literal-path] /api/storage-health
   admin.js:2297 [literal-path] /api/storage-health/check
   admin.js:2321 [fetch] /api/ui-config
   admin.js:2321 [literal-path] /api/ui-config
   admin.js:2351 [literal-path] /api/ui-config
   admin.js:2376 [literal-path] /api/support
   admin.js:2420 [literal-path] /api/support
   admin.js:2421 [literal-path] /api/firmware
   admin.js:2422 [literal-path] /api/storage-health
   admin.js:2425 [literal-path] /api/ui-config
   admin.js:2426 [literal-path] /api/usage
   admin.js:2443 [literal-path] /api/support/forget-crash
   admin.js:2450 [literal-path] /api/support/normal
   admin.js:2454 [fetch] /api/firmware
   admin.js:2454 [literal-path] /api/firmware
   admin.js:2477 [literal-path] /api/firmware
   admin.js:2525 [literal-path] /api/update/channel
   admin.js:2575 [literal-path] /api/firmware/pull
   admin.js:2584 [literal-path] /api/firmware/begin
   admin.js:2593 [literal-path] /api/firmware/stage
   admin.js:2610 [literal-path] /api/firmware/apply
   admin.js:2622 [literal-path] /api/firmware/abort
   admin.js:2697 [literal-path] /api/usage
   admin.js:2729 [literal-path] /api/usage/reset
   assets/nomad-cast.js:115 [literal-path] /api/cast/status
   assets/nomad-cast.js:177 [literal-path] /api/cast/devices
   assets/nomad-cast.js:196 [literal-path] /api/cast/play
   assets/nomad-cast.js:226 [literal-path] /api/cast/control
   assets/nomad-cast.js:397 [literal-path] /api/cast/status
   assets/nomad-files.js:88 [fetch] /.system-index/video-check.ndjson
   assets/nomad-files.js:140 [fetch] /listfiles
   assets/nomad-files.js:220 [fetch] /api/reindex
   assets/nomad-files.js:220 [literal-path] /api/reindex
   assets/nomad-files.js:241 [window.open] /media
   assets/nomad-files.js:242 [href] /media
   assets/nomad-files.js:288 [fetch] /media
   assets/nomad-marks.js:6 [literal-path] /Books/Moby
   assets/nomad-zim.js:97 [literal-path] /Archive/foo.zimaa
   assets/nomad-zim.js:804 [literal] index.html
   assets/nomad-zim.js:828 [literal] A/foo.html
   assets/nomad-zim.js:839 [literal-path] /api/archive-list
   assets/nomad-zim.js:858 [literal-path] /Archive/.nomad-zim
   assets/nomad-zim.js:898 [url()] manifest.json
   assets/nomad-zim.js:898 [literal] manifest.json
   assets/nomad-zim.js:903 [url()] words.skp
   assets/nomad-zim.js:928 [url()] words.dat
   assets/nomad-zim.js:934 [url()] sh.skp
   assets/nomad-zim.js:936 [url()] sh.dat
   assets/nomad-zim.js:1151 [url()] archiveIdx + 
   assets/plyr.min.js:1 [url()] t
   assets/plyr.min.js:1 [url()] ${e}
   assets/plyr.min.js:1 [url()] e.tagUrl
   assets/plyr.min.js:1 [url()] e.tagUrl
   assets/plyr.min.js:1 [url()] e
   assets/plyr.min.js:1 [url()] e
   gallery.html:267 [literal-path] /api/index
   gallery.html:549 [literal] /.previews/index.json
   gallery.html:1328 [href] ${escapeHtml(downloadUrl(item))}
   menu.html:341 [literal-path] /Archive/.nomad-zim
   menu.html:382 [fetch] /api/archive-list
   menu.html:382 [literal-path] /api/archive-list
   menu.html:400 [fetch] /api/games-list
   menu.html:400 [literal-path] /api/games-list
   menu.html:412 [fetch] /api/maps-list
   menu.html:412 [literal-path] /api/maps-list
   menu.html:425 [fetch] /Translate/manifest.json
   menu.html:425 [literal] /Translate/manifest.json
   menu.html:425 [literal-path] /Translate/manifest.json
   menu.html:441 [fetch] /listfiles
   menu.html:1357 [location] /
   menu.html:1469 [fetch] /api/menu
   menu.html:1469 [literal-path] /api/menu
   movies.html:247 [literal-path] /api/index
   nomad-utils.js:101 [literal-path] /api/index
   nomad-utils.js:187 [literal-path] /api/index
   nomad-utils.js:378 [fetch] /auth/challenge
   nomad-utils.js:456 [fetch] /auth/confirm
   nomad-utils.js:487 [fetch] /api/ui-config
   nomad-utils.js:487 [literal-path] /api/ui-config
   nomad-utils.js:1262 [fetch] /upload-status
   nomad-utils.js:1288 [xhr.open] /upload
   nomad-utils.js:1368 [fetch] /upload-cancel
   playlist.html:70 [literal-path] /api/index
   shows.html:231 [literal-path] /api/index
   songs.html:81 [literal-path] /api/index
   theme-manager.js:14 [literal] /.system-theme.json
   theme-manager.js:136 [fetch] /delete
   theme-manager.js:138 [fetch] /save
```

## Appendix B. Icon and stylesheet usage

Script (`usage.py`, `python3 -I usage.py /home/user/travel`). Kept and removed file lists are in the script. The `master.css` part lists class/id names no kept file mentions. Line numbers there are approximate (comments are stripped first); section 4.4 gives the real ones.

```python
#!/usr/bin/env python3
"""Who uses each nomad-icons.js icon and each master.css class/id selector, split by kept vs removed files.
Usage: python3 -I usage.py /home/user/travel"""
import os, re, sys, subprocess, collections
REPO = sys.argv[1]; T = os.path.join(REPO, 'SD_Card_Template')
KEPT = ['index.html', 'appleindex.html', 'menu.html', 'movies.html', 'shows.html', 'music.html', 'songs.html',
        'playlist.html', 'queue.html', 'gallery.html', 'admin.html', 'admin.js', 'filebrowser.html',
        'theme-customization-ui.html', 'nomad-utils.js', 'nomad-settings.js', 'theme-boot.js', 'theme-manager.js',
        'nomad-icons.js', 'assets/nomad-files.js', 'assets/nomad-cast.js', 'assets/nomad-qr.js',
        'assets/nomad-crypto.js', 'assets/nomad-marks.js']
REMOVED = ['maps.html', 'maps-basic.html', 'archive.html', 'zim-sw.js', 'chat.html', 'watch.html', 'games.html',
           'books.html', 'comics.html', 'epub.html', 'pdf.html', 'files.html', 'docview.html', 'translate.html',
           'cookbook.html', 'workshop.html', 'assets/nomad-docs.js', 'assets/nomad-epub-reader.js',
           'assets/nomad-pdf-reader.js', 'assets/nomad-readaloud.js', 'assets/nomad-xlate.js', 'assets/nomad-zim.js',
           'assets/nomad-model.js', 'assets/mp-client.js', 'assets/zim-frame.js', 'assets/nomad-epub-guard.js',
           'assets/maps/nomad-maps.js', 'assets/maps/nomad-route.js', 'assets/maps/nomad-coords.js',
           'assets/maps/nomad-overzoom.js']
REMOVED += ['Games/' + f for f in os.listdir(os.path.join(T, 'Games')) if f.endswith('.html')]
src = {f: open(os.path.join(T, f), encoding='utf-8', errors='replace').read() for f in KEPT + REMOVED}

# ---- icons
icons = re.findall(r"^\s*'([a-z-]+)':", open(os.path.join(T, 'nomad-icons.js')).read(), re.M)
print('## nomad-icons.js: icon -> kept users | removed users')
for ic in icons:
    pat = re.compile(r'''data-icon=["']%s["']|NomadIcons\.svg\(\s*['"]%s['"]|icon:\s*['"]%s['"]|['"]%s['"]''' % ((re.escape(ic),) * 4))
    k = [f for f in KEPT if f != 'nomad-icons.js' and pat.search(src[f])]
    r = [f for f in REMOVED if pat.search(src[f])]
    tag = 'KEEP' if k else ('REMOVE-ONLY' if r else 'UNUSED')
    print('  %-14s %-12s kept=%s removed=%s' % (ic, tag, ','.join(k) or '-', ','.join(r) or '-'))

# ---- master.css selectors
css = open(os.path.join(T, 'master.css'), encoding='utf-8').read()
css_nc = re.sub(r'/\*.*?\*/', '', css, flags=re.S)
names = collections.OrderedDict()
for m in re.finditer(r'([^{}]+)\{', css_nc):
    sel = m.group(1)
    if sel.strip().startswith('@'):
        continue
    for n in re.findall(r'[.#]([A-Za-z_][\w-]*)', sel):
        line = css_nc[:m.start()].count('\n') + 1
        names.setdefault(n, line)
print('\n## master.css: class/id names used ONLY by removed files (or nowhere)')
for n, line in names.items():
    if re.fullmatch(r'\d.*', n):
        continue
    pat = re.compile(r'(?<![\w-])%s(?![\w-])' % re.escape(n))
    k = [f for f in KEPT if pat.search(src[f])]
    r = [f for f in REMOVED if pat.search(src[f])]
    if not k:
        print('  %-28s first-seen-line~%-5d removed=%s' % (n, line, ','.join(r) or 'NOWHERE'))
```

Output:

```text
## nomad-icons.js: icon -> kept users | removed users
  download       KEEP         kept=music.html,gallery.html,assets/nomad-files.js removed=archive.html,files.html,docview.html,workshop.html,assets/maps/nomad-maps.js
  plus           KEEP         kept=songs.html,playlist.html,assets/nomad-files.js,assets/nomad-marks.js removed=cookbook.html
  check          KEEP         kept=movies.html,shows.html,songs.html,playlist.html removed=cookbook.html,assets/maps/nomad-maps.js
  x              KEEP         kept=movies.html,queue.html,gallery.html,admin.html,admin.js,assets/nomad-marks.js removed=maps.html,archive.html,watch.html,books.html,epub.html,translate.html,cookbook.html,assets/nomad-docs.js,assets/nomad-readaloud.js,assets/nomad-model.js,assets/maps/nomad-maps.js
  chevron-up     KEEP         kept=queue.html removed=cookbook.html,Games/Snake.html
  chevron-down   KEEP         kept=shows.html,music.html,queue.html removed=cookbook.html,Games/Snake.html
  chevron-left   KEEP         kept=gallery.html removed=maps.html,archive.html,watch.html,docview.html,assets/maps/nomad-maps.js,Games/Snake.html
  chevron-right  KEEP         kept=shows.html,playlist.html,gallery.html,assets/nomad-files.js removed=archive.html,docview.html,assets/maps/nomad-maps.js,Games/Snake.html
  music          KEEP         kept=menu.html,music.html,queue.html,admin.js,nomad-utils.js,assets/nomad-files.js removed=-
  folder         KEEP         kept=shows.html,playlist.html,gallery.html,admin.html,admin.js,assets/nomad-files.js removed=books.html,files.html
  book           KEEP         kept=menu.html,assets/nomad-files.js removed=books.html
  books          KEEP         kept=menu.html,admin.js,nomad-utils.js removed=archive.html,books.html
  headphones     REMOVE-ONLY  kept=- removed=books.html
  search         KEEP         kept=menu.html,movies.html,shows.html,songs.html,playlist.html,assets/nomad-files.js removed=maps.html,archive.html,watch.html,games.html,books.html,files.html,cookbook.html,workshop.html,assets/maps/nomad-maps.js
  menu           KEEP         kept=nomad-utils.js,assets/nomad-files.js removed=archive.html
  list           KEEP         kept=menu.html,admin.html,assets/nomad-files.js,assets/nomad-cast.js removed=watch.html,books.html,epub.html,files.html,assets/nomad-docs.js,assets/maps/nomad-maps.js
  home           KEEP         kept=menu.html,assets/nomad-files.js removed=archive.html,assets/maps/nomad-maps.js
  refresh        KEEP         kept=admin.html,assets/nomad-files.js removed=archive.html,assets/nomad-epub-guard.js,assets/maps/nomad-maps.js,Games/Snake.html,Games/Watch Together.html
  undo           REMOVE-ONLY  kept=- removed=cookbook.html
  warning        KEEP         kept=admin.js removed=translate.html,assets/maps/nomad-maps.js
  error          KEEP         kept=index.html,appleindex.html,menu.html,movies.html,shows.html,music.html,songs.html,playlist.html,queue.html,gallery.html,admin.html,admin.js,filebrowser.html,theme-customization-ui.html,nomad-utils.js,assets/nomad-cast.js removed=maps.html,maps-basic.html,archive.html,chat.html,watch.html,games.html,books.html,comics.html,epub.html,pdf.html,files.html,docview.html,translate.html,cookbook.html,workshop.html,assets/maps/nomad-maps.js
  success        KEEP         kept=admin.js,theme-customization-ui.html removed=-
  info           KEEP         kept=admin.js,theme-customization-ui.html removed=cookbook.html
  terminal       UNUSED       kept=- removed=-
  users          REMOVE-ONLY  kept=- removed=watch.html
  lock           KEEP         kept=admin.js removed=-
  thermometer    KEEP         kept=admin.js removed=-
  timer          KEEP         kept=music.html removed=maps.html,cookbook.html,assets/maps/nomad-maps.js,Games/Minesweeper.html
  pencil         KEEP         kept=assets/nomad-files.js,assets/nomad-marks.js removed=cookbook.html,assets/maps/nomad-maps.js
  sun            UNUSED       kept=- removed=-
  moon           UNUSED       kept=- removed=-
  swap           REMOVE-ONLY  kept=- removed=maps.html,translate.html
  layers         REMOVE-ONLY  kept=- removed=maps.html
  locate         REMOVE-ONLY  kept=- removed=maps.html,assets/maps/nomad-maps.js
  pin            KEEP         kept=movies.html removed=maps.html,maps-basic.html,books.html,comics.html,epub.html,pdf.html,assets/maps/nomad-maps.js
  nearby         REMOVE-ONLY  kept=- removed=maps.html,assets/maps/nomad-maps.js
  directions     REMOVE-ONLY  kept=- removed=maps.html,assets/maps/nomad-maps.js
  navigate       REMOVE-ONLY  kept=- removed=assets/maps/nomad-maps.js
  car            REMOVE-ONLY  kept=- removed=assets/maps/nomad-maps.js
  walk           REMOVE-ONLY  kept=- removed=assets/maps/nomad-maps.js,assets/maps/nomad-route.js
  arrow-up       KEEP         kept=assets/nomad-files.js removed=assets/maps/nomad-maps.js
  turn-left      REMOVE-ONLY  kept=- removed=assets/maps/nomad-maps.js
  turn-right     REMOVE-ONLY  kept=- removed=assets/maps/nomad-maps.js
  slight-left    REMOVE-ONLY  kept=- removed=assets/maps/nomad-maps.js
  slight-right   REMOVE-ONLY  kept=- removed=assets/maps/nomad-maps.js,assets/maps/nomad-route.js
  uturn          REMOVE-ONLY  kept=- removed=assets/maps/nomad-maps.js,assets/maps/nomad-route.js
  flag           REMOVE-ONLY  kept=- removed=assets/maps/nomad-maps.js,Games/Minesweeper.html
  volume         KEEP         kept=music.html,gallery.html,nomad-utils.js,assets/nomad-cast.js removed=watch.html,epub.html,assets/maps/nomad-maps.js
  volume-off     REMOVE-ONLY  kept=- removed=assets/nomad-readaloud.js,assets/maps/nomad-maps.js
  play           KEEP         kept=movies.html,music.html,playlist.html,gallery.html,admin.js,nomad-utils.js,assets/nomad-files.js,assets/nomad-cast.js removed=watch.html,books.html,assets/nomad-readaloud.js,Games/Crazy Eights.html
  skip-back      KEEP         kept=music.html removed=-
  skip-forward   KEEP         kept=music.html removed=-

## master.css: class/id names used ONLY by removed files (or nowhere)
  text-small                   first-seen-line~312   removed=NOWHERE
  text-large                   first-seen-line~316   removed=NOWHERE
  text-muted                   first-seen-line~320   removed=NOWHERE
  text-center                  first-seen-line~324   removed=NOWHERE
  text-ellipsis                first-seen-line~328   removed=NOWHERE
  font-mono                    first-seen-line~334   removed=NOWHERE
  content-area                 first-seen-line~366   removed=NOWHERE
  logo                         first-seen-line~411   removed=NOWHERE
  header-space                 first-seen-line~444   removed=NOWHERE
  icon-btn                     first-seen-line~486   removed=translate.html
  admin-btn                    first-seen-line~504   removed=NOWHERE
  nx-ic-chat                   first-seen-line~561   removed=NOWHERE
  nx-chip                      first-seen-line~683   removed=chat.html
  btn-ghost                    first-seen-line~945   removed=NOWHERE
  btn-icon                     first-seen-line~951   removed=NOWHERE
  grid-wrap                    first-seen-line~1161  removed=NOWHERE
  modal-close                  first-seen-line~1274  removed=NOWHERE
  loading-overlay              first-seen-line~1317  removed=epub.html,pdf.html
  player-shell                 first-seen-line~1337  removed=NOWHERE
  time-row                     first-seen-line~1370  removed=NOWHERE
  controls-left                first-seen-line~1410  removed=NOWHERE
  controls-right               first-seen-line~1410  removed=NOWHERE
  breadcrumb-item              first-seen-line~1497  removed=NOWHERE
  pagination                   first-seen-line~1517  removed=NOWHERE
  sidebar                      first-seen-line~1546  removed=archive.html
  badge-primary                first-seen-line~1580  removed=NOWHERE
  badge-success                first-seen-line~1585  removed=NOWHERE
  badge-warning                first-seen-line~1590  removed=NOWHERE
  badge-danger                 first-seen-line~1595  removed=NOWHERE
  file-list                    first-seen-line~1722  removed=files.html
  file-info                    first-seen-line~1746  removed=NOWHERE
  results-panel                first-seen-line~1755  removed=NOWHERE
  fade-in                      first-seen-line~1935  removed=NOWHERE
  fade-in-up                   first-seen-line~1939  removed=NOWHERE
  flex-col                     first-seen-line~2088  removed=NOWHERE
  items-center                 first-seen-line~2092  removed=NOWHERE
  justify-center               first-seen-line~2096  removed=NOWHERE
  justify-between              first-seen-line~2100  removed=NOWHERE
  gap-sm                       first-seen-line~2104  removed=NOWHERE
  gap-md                       first-seen-line~2108  removed=NOWHERE
  gap-lg                       first-seen-line~2112  removed=NOWHERE
  opacity-0                    first-seen-line~2124  removed=NOWHERE
  opacity-50                   first-seen-line~2128  removed=NOWHERE
  opacity-100                  first-seen-line~2132  removed=NOWHERE
  cursor-pointer               first-seen-line~2136  removed=NOWHERE
  pointer-events-none          first-seen-line~2140  removed=NOWHERE
  user-select-none             first-seen-line~2144  removed=NOWHERE
  overflow-hidden              first-seen-line~2148  removed=NOWHERE
  overflow-auto                first-seen-line~2152  removed=NOWHERE
  position-relative            first-seen-line~2156  removed=NOWHERE
  position-absolute            first-seen-line~2160  removed=NOWHERE
  position-fixed               first-seen-line~2164  removed=NOWHERE
  w-full                       first-seen-line~2168  removed=NOWHERE
  h-full                       first-seen-line~2172  removed=NOWHERE
  m-0                          first-seen-line~2176  removed=NOWHERE
  p-0                          first-seen-line~2180  removed=NOWHERE
  mt-sm                        first-seen-line~2184  removed=NOWHERE
  mt-md                        first-seen-line~2188  removed=NOWHERE
  mt-lg                        first-seen-line~2192  removed=NOWHERE
  mb-sm                        first-seen-line~2196  removed=NOWHERE
  mb-md                        first-seen-line~2200  removed=NOWHERE
  mb-lg                        first-seen-line~2204  removed=NOWHERE
  pt-sm                        first-seen-line~2208  removed=NOWHERE
  pt-md                        first-seen-line~2211  removed=NOWHERE
  pt-lg                        first-seen-line~2214  removed=NOWHERE
  pb-md                        first-seen-line~2218  removed=NOWHERE
  pb-lg                        first-seen-line~2222  removed=NOWHERE
  reader-container             first-seen-line~2226  removed=epub.html,pdf.html
  reader-header                first-seen-line~2230  removed=epub.html,pdf.html
  plyr--fullscreen             first-seen-line~2330  removed=NOWHERE
  plyr__volume                 first-seen-line~2344  removed=NOWHERE
  plyr--hide-controls          first-seen-line~2386  removed=NOWHERE
  plyr__captions               first-seen-line~2386  removed=NOWHERE
  plyr__caption                first-seen-line~2397  removed=NOWHERE
  plyr--video                  first-seen-line~2422  removed=NOWHERE
  plyr--fullscreen-fallback    first-seen-line~2493  removed=NOWHERE
```
