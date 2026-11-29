# 06 Files (the visitor section), the document viewer and the visitor upload policy: removal guide

Baseline commit `ecaa43cd209c3cfedd163482529b4a0f952d3acd`, researched 2026-11-29. Every line number
below is at that commit. Nothing in the repository was changed while writing this; the guardtest
proof in §8 was run in a private copy.

Summary:
1. **What goes:** the visitor-facing Files section (`files.html`), the document viewer (`docview.html`
   + `assets/nomad-docs.js`), the four sample files in `SD_Card_Template/Files/`, the `files` key in
   every page registry, and Files' place in the visitor write policy.
2. **What stays:** the admin file browser (`filebrowser.html`, `assets/nomad-files.js`, the admin
   panel's Files tab) and every route it uses. None of the browser's code touches `docview.html` or
   `nomad-docs.js` (proved in §1.3). Visitor uploads remain for Gallery only.
3. **Size:** 7 tracked files deleted (+1 icon SVG, +1 shared library once guide 08 is done), about
   26 files edited, 2 routes removed (`GET /files`, `GET /files.html`), 3 to 4 lines added to
   `tools/ui-removed.txt`.
4. **The boundary:** "files" means three things here. The visitor Files section (removed), the admin
   file browser (kept), and "interface files" in the update code (`NomadUpdate.h`,
   `NomadUiManifest.h`; unrelated, untouched). §2 says for every item which one it is.
5. **Biggest risk:** `kMenuPages` (`ino:2470`) is also the **on-card layout of the all-time usage
   counters** (`/config/usage.json` `"pages"` is a positional array, `NomadUsage.h:104-105,148-149`).
   Deleting `"files"` from it shifts every later page's counter by one on every unit in the field.
   All removal guides edit that array, so this needs one shared fix (§4.6, §12).

---

## 1. What this feature is

### 1.1 What a visitor sees (removed)

- A **Files** tile on the home screen (`menu.html:242`, `href="/files"`, always shown unless the admin
  hides it).
- `files.html`: a browser of everything under `/Files` on the card, list or grid view, type filter,
  sort, search across all subfolders, picture/video/audio viewer in the page, a Download link per file
  (unless downloads are off for Files), and an **Upload** button when the admin has turned visitor
  uploads on for Files (`files.html:887-891`).
- Documents, slides and sheets (`docx odt pptx xlsx ods csv md txt rtf ...`, the `READABLE` regex at
  `files.html:251`) open in `docview.html?file=<path>` (`files.html:268-273`), which fetches the file
  from `/media?file=` and renders it with `assets/nomad-docs.js` (which lazy-loads
  `/assets/unzipit.min.js` for the zip formats, `nomad-docs.js:107-116`).
- The home screen search indexes `/Files` too, and a document hit from **any** bucket (`Files` or
  `Books`) opens in `docview.html` (`menu.html:1317-1336`).

### 1.2 How it works end to end

`files.html` → `NomadIndex.fetch('/Files')` (`files.html:336`) → `GET /api/index?path=/Files`
(`nomad-utils.js:187`) → the firmware's library index for the `/Files` bucket (built by
`indexWorkerTask`, bucket list `ino:5851`; enqueued on writes by `triggerIndexingIfNeeded`,
`ino:5833-5848`). Files are fetched with `GET /media?file=` (`handleRangeRequest`, `ino:7738`), which
refuses `&download=1` when `downloadsOffFor(path)` (`ino:3510`, `ino:2504`, using the `files` bit of
`kMenuPages`). Uploads go through `NomadUpload.run(files, cwd)` (`files.html:881`, `nomad-utils.js:1184`)
→ `GET /upload-status`, `POST /upload`, `POST /upload-cancel` → `nomadUploadAllowed()`
(`NomadGuardWeb.h:233-246`) → `nomadGuardDecide()` → `nomadVisitorPage()` returns `"files"` for
`/files/**` (`NomadGuard.h:305`) → `visitorPageOn("files")` (`ino:2498-2503`) = uploads master on and
`files` not in `ulOff`.

### 1.3 The admin file browser (kept) and why it is not affected

- `filebrowser.html` (44 lines) loads `/theme-boot.js`, `/nomad-icons.js`, `master.css`,
  `theme-manager.js`, `/nomad-utils.js`, `/assets/nomad-files.js` and calls `NomadFiles.mount()`
  (`filebrowser.html:8-13,38-41`). It is reached only through the firmware's page route
  `{ "filebrowser", "/filebrowser.html" }` (`ino:7347`); no page links to it (searched
  `filebrowser` across the repo: only `nomad-files.js:1`, `ino:7347` and the 6.2 doc).
- `admin.html` embeds the same browser in its **Files** tab: tab button `admin.html:1025`
  (`data-sec="files"`), host `admin.html:1361-1363` (`#nf-host`), script `admin.html:1399`, mounted by
  `admin.js:1601-1604` (`if (sec === 'files' && window.NomadFiles ...)`).
- `assets/nomad-files.js` (352 lines, read in full) calls only: `GET /listfiles` (`:142`),
  `GET /.system-index/video-check.ndjson` (`:93`), `POST /api/reindex` (`:241`), `POST /rename`
  (`:286`), `POST /delete` (`:293`), `POST /mkdir` (`:301`), `GET /media?file=` to open, download and
  load for editing (`:271-272,307`), `POST /save` (`:327`), and `NomadUpload.run()` (`:342`) which uses
  `/upload-status`, `/upload`, `/upload-cancel`. "Open" is `window.open('/media?file=...')` (`:271`);
  "Edit" is its own `<textarea>` editor (`:304-330`) for `TEXT` types up to 512 KB (`:58,258`).
  **It never references `docview.html`, `nomad-docs.js`, `NomadDocs` or `unzipit`** (`git grep`
  `docview` and `NomadDocs` hit only `files.html`, `docview.html`, `menu.html:1321` and docs). The
  README's "inline file editing" (`README.md:96`) is that textarea, not the document viewer.
- So deleting `docview.html` and `nomad-docs.js` costs the admin nothing.

### 1.4 The visitor write policy today (security fix 6.2)

The rule lives in `NomadGuard.h:366-406` (`nomadWriteVerdict`) and is applied by
`NomadGuardWeb.h:80-94,187-246`. Who may do what, today:

| Page key | Folder (canonical) | Visitor verbs | Name rule | Size cap | Visitor switch | Code |
|---|---|---|---|---|---|---|
| `gallery` | `/gallery/**` | CREATE only (`/upload`, `/upload-status`, `/upload-cancel`) | `nomadVisitorNameOk`: no dot component, none of `" * : < > ? \|` | none | uploads master on and `gallery` not in `ulOff` | `NomadGuard.h:304,399-402`; `ino:2498-2503` |
| `files` | `/files/**` | CREATE only | same | none | uploads master on and `files` not in `ulOff` | `NomadGuard.h:305,399-402`; `ino:2498-2503` |
| `cookbook` | `/cookbook/**` | CREATE, SAVE, DELETE | same, and extension `md markdown txt json cook` (`nomadIsRecipe`) | 64 KB per `/save` | uploads master on and `cookbook` not in `ulOff` | `NomadGuard.h:306,338-342,362,396-398`; `ino:7768` |
| `games` (live whiteboard) | `/.whiteboard` (MKDIR only), `/.whiteboard/wb_<id>.json` (SAVE, DELETE) | as left | `<id>` 1 to 16 of `[a-z0-9_-]` (`nomadIsWhiteboardLayer`) | 32 KB per layer, 32 layers | Games page not hidden | `NomadGuard.h:172-178,307,344-357,361,393-395`; `ino:2501,7774-7781` |
| anything else | everywhere | none: a visitor gets `NW_ADMIN` (401) | | | | `NomadGuard.h:389-391,403` |
| any path in the admin-only class (system dotfiles, 8.3 aliases, interface files, active content, root entries) | | none, even on a visitor page | | | | `NomadGuard.h:385-387` |
| the card root and `/config` | | nobody, admin included | | | | `NomadGuard.h:383-384` |
| a signed-in admin | everything else | every verb | | | switches ignored | `NomadGuard.h:388` |

Verb mapping: `/delete` NV_DELETE, `/rename` NV_RENAME, `/mkdir` NV_MKDIR, `/save` NV_SAVE,
`/upload-cancel` NV_CREATE (`NomadGuardWeb.h:80-86`); `/upload` and `/upload-status` ask
`nomadUploadAllowed(..., NV_CREATE)` on their first chunk (`ino:6750,7464,7488`). A visitor may never
make a new root folder (`nomadMakesRootFolder`, `ino:6704-6709`, used at `ino:6751,7776`).

### 1.5 The policy after this cleanup

| Page key | Folder | Visitor verbs | Who removes the others |
|---|---|---|---|
| `gallery` | `/gallery/**` | CREATE only, while uploads are on and `gallery` is not in `ulOff` | stays |
| `files` | n/a | none (folder is admin-only, like `/Movies`) | **this guide** |
| `cookbook` | n/a | none | guide 08 (shared touchpoints `NomadGuard.h:298,306,338-342,362,396-398`, `ino:7768`) |
| `games` whiteboard | n/a | none | guide 04 (shared touchpoints `NomadGuard.h:172-178,298,307,344-357,361,386,393-395,429`, `ino:2501,6704-6709,6713-6726,7774-7781`) |

---

## 2. Inventory

| Path | Action | What | Evidence |
|---|---|---|---|
| `SD_Card_Template/files.html` | DELETE | the visitor Files page, 894 lines, 45,894 B | read in full; inbound refs §3 |
| `SD_Card_Template/docview.html` | DELETE | document viewer page, 177 lines, 11,210 B | read in full; inbound refs `files.html:272`, `menu.html:1321` only |
| `SD_Card_Template/assets/nomad-docs.js` | DELETE | DOCX/ODT/PPTX/XLSX/CSV/MD/RTF renderer, 1,192 lines, 63,723 B | loaded only by `docview.html:14` |
| `SD_Card_Template/Files/` (4 files) | DELETE | sample content: `Logo.png`, `MoviePlaceholder.mp4`, `PlaceholderEbook.jpg`, `PlaceholderEbook.pdf` (140 KB) | `git ls-files`; each is a byte copy of a kept file (§3.4) |
| `SD_Card_Template/assets/unzipit.min.js` | KEEP-SHARED | zip reader; users are `nomad-docs.js:112` (deleted here) and `nomad-model.js:267` (Workshop, guide 08) | delete when guide 08 is also done (§3.5) |
| `SD_Card_Template/filebrowser.html` | KEEP | admin browser, full screen | §1.3 |
| `SD_Card_Template/assets/nomad-files.js` | KEEP | admin browser code | §1.3 |
| `SD_Card_Template/nomad-icons.js` | KEEP-SHARED | loaded by docview, but also by 20 kept/other pages incl. `filebrowser.html`, `admin.html`, `gallery.html` | `git grep -l nomad-icons.js` |
| `SD_Card_Template/nomad-utils.js` | KEEP-SHARED (no edit) | `NomadIndex`, `NomadUpload`, `NomadUI`, `NomadPrefs`, `NomadBack` all used by kept pages (`gallery.html:1575,1581`, `nomad-files.js:342`) | read `nomad-utils.js:480-563,1177-1190` |
| `SD_Card_Template/menu.html` | EDIT | Files tile, search bucket, docview link, `.ic-folder` CSS | §4.1 |
| `SD_Card_Template/admin.html` | EDIT | uploads note `:1159`; `admin.js?v=` bump `:1401`. Files tab `:1025,1361-1363,1399` KEEP | §4.2 |
| `SD_Card_Template/admin.js` | EDIT | `UI_PAGES`, `DL_PAGES`, `UL_PAGES`, library stats, Usage names, WiFi uploads line. Files tab code `:1601-1604` KEEP | §4.3 |
| `SD_Card_Template/master.css` | EDIT (optional) | `.file-list` (only `files.html` uses it) and `.file-info` (no user) at `:1833-1864` | `git grep file-list` / `file-info` |
| `SD_Card_Template/.system-ui.json` | KEEP | does not name `files` (`hiddenPages` lists games, maps, archive, translate, cookbook, workshop, chat) | read |
| `firmware/JcorpNomadProject/JcorpNomadProject.ino` | EDIT | page registry, route, buckets, cache rule, onNotFound, comments | §4.5 |
| `firmware/JcorpNomadProject/NomadGuard.h` | EDIT | `nomadVisitorPage` and comments | §4.4 |
| `firmware/JcorpNomadProject/NomadGuardWeb.h` | KEEP | no Files-specific code; verb table and upload guard serve Gallery and the admin | read in full |
| `firmware/JcorpNomadProject/NomadUsage.h` | EDIT | positional `pages` array must become keyed by name (shared) | §4.6 |
| `firmware/JcorpNomadProject/NomadHealth.h` | EDIT | video check reads `Files.index.ndjson` (`:342`) | §4.7 |
| `firmware/JcorpNomadProject/NomadStatus.h` | EDIT | `SK_FILES` in the kind enum (`:31-32`) | §4.8 |
| `firmware/JcorpNomadProject/NomadStatus.cpp` | EDIT | `nomad_icon_k_files` (`:34`), kind table (`:69`), colour (`:85`), folder map (`:178`) | §4.8 |
| `firmware/JcorpNomadProject/nomad_status_icons.c` | REGENERATE | holds `nomad_icon_k_files` (`:1903-1928`), from `tools/screen/icons/k-files.svg` via `icongen.py` | `icongen.py:52-53` takes every `*.svg` |
| `tools/screen/icons/k-files.svg` | DELETE | status-screen legend icon for Files | §4.8 |
| `tools/screen/preview/preview.cpp` | EDIT | uses `SK_FILES` (`:85`); not in CI | §4.8 |
| `firmware/JcorpNomadProject/NomadBench.h` | EDIT | bench-only `/bench/mk` insists on `/Files/z` (`:937-944`), serial `up /Files` example (`:537`) | §4.9 |
| `firmware/JcorpNomadProject/NomadSD.cpp` | KEEP | no `/Files` reference (only "files" in the general sense) | grep, read hits |
| `firmware/JcorpNomadProject/NomadUpdate.h`, `NomadUiManifest.h` | KEEP | "files" = interface files of a signed update; no page key, no `/Files` | grep |
| `tools/guardtest/guardtest.cpp` | EDIT | ~60 cases use `/Files` as the visitor-page fixture; 19 flip | §8.2 |
| `tools/pagetest/visitor_writes_test.mjs` | EDIT | Files block `:79-103` drives `files.html` | §8.3 |
| `tools/webtest/webtest.cpp` | EDIT (optional) | `/Files` as an arbitrary upload/delete path (`:199,207,284,288-289`); outcome does not depend on it | §8.4 |
| `tools/uitest/make_vectors.py` | KEEP | `"/Files/x.html"` (`:112`) is a "not an interface path" refusal vector; still true | §8.4 |
| `tools/pagetest/links_test.mjs` | KEEP (guide 08) | `'/Files/a.stl'` (`:24`) is a Workshop `safeLink` fixture; the block goes with Workshop | §8.4 |
| `tools/pagetest/admin_session_test.mjs`, `check_pages.py` | KEEP | no Files or docview reference | grep, read `check_pages.py:1-90` |
| `tools/card-tools/media_types.py` | EDIT | `Files` bucket `:220-227`, docstring `:20` | §4.10 |
| `tools/card-tools/build_index.py` | EDIT | `BUCKETS` `:29-30`, `_NESTED` `:240` | §4.10 |
| `tools/card-tools/fix_videos.py` | EDIT | `CARD_FOLDERS` `:43` | §4.10 |
| `tools/card-tools/README.md` | EDIT | `/Files` row `:279` | §4.10 |
| `SD_Card_Template/Travel-Card-Tools.zip` | REGENERATE | carries the four card-tools files above (`unzip -l`) | `check-zip.sh` fails CI otherwise |
| `tools/ui-removed.txt` | EDIT | add `/files.html`, `/docview.html`, `/assets/nomad-docs.js` (+ `/assets/unzipit.min.js` with guide 08) | §7 |
| `README.md` | EDIT | `:49`, `:68`, `:184`, `:252-254`, `:299` | §9 |
| `docs/INSTALL.md` | EDIT | `:705` | §9 |
| `THIRD-PARTY-NOTICES.md` | EDIT | `:100-101` | §9 |
| `brand/README.md` | EDIT | `:10`, `:25`, `:28` | §9 |
| `docs/security-fixes/6.2-guest-write-policy.md`, `6.3-untrusted-documents-and-admin-session.md` | EDIT (a dated note at the top only) | historical design records that describe Files | §9 |
| `todo.md`, `todo-plan.md`, `docs/security-fixes/R-ui-redesign-spec.md` | EDIT (small) / KEEP history | mentions of `Files/` sample content and the Files section | §9 |

---

## 3. Whole files and folders to delete

### 3.1 `SD_Card_Template/files.html` (894 lines, 45,894 B)

Pass D, everything naming it: `git grep -n "files.html"` and `"/files"`:
- `ino:2529` (`pageIndexForFile` table), `ino:7346` (page route): edited in §4.5.
- `menu.html:242` (`href="/files"`), `menu.html:1335` (`/files#open=`): edited in §4.1.
- `docview.html:85` (back fallback): deleted with docview.
- `tools/pagetest/visitor_writes_test.mjs:83,91,99`: edited in §8.3.
- Docs only otherwise (`docs/security-fixes/6.2...`, `6.3...`).

Pass E, what it loads and calls (all kept or deleted here): `/master.css`, `/theme-boot.js`,
`/nomad-utils.js`, `/theme-manager.js` (`:12-15`), `/Logo.png`, `favicon.ico` (`:11,192`); globals
`NomadIndex`, `NomadPrefs`, `NomadBack`, `NomadUpload`, `NomadUI`, `normalizePath`, `NOMAD_NAME` (all
in `nomad-utils.js`, all used by kept pages); routes `/api/index`, `/media`, `/upload*`,
`/api/ui-config`; links to `/pdf.html`, `/epub.html`, `/comics.html` (guide 05), `/docview.html`
(deleted here), `/menu`. Browser storage it owns: `localStorage` `nomad:files:view:v1` (`:243`),
IndexedDB `nomad-files-thumbs` (`:675`), `sessionStorage` `nomadLoadGuard:/files.html` (`:7`). No
orphan remains on the card side.

### 3.2 `SD_Card_Template/docview.html` (177 lines, 11,210 B)

Inbound: `files.html:250,272` (deleted), `menu.html:1321` (edited §4.1), docs. No firmware route
names it: it is served by the `onNotFound` file branch (`ino:7411-7440`). Loads `/master.css`,
`/theme-boot.js`, `/nomad-icons.js`, `/nomad-utils.js`, `/theme-manager.js`,
`/assets/nomad-docs.js` (`:9-14`), fetches `/media?file=` (`:80`), reads `NomadUI.canDownload(c, page)`
where `page` is the file's first folder (`:89-91`). Storage: `sessionStorage`
`nomadLoadGuard:/docview.html`.

### 3.3 `SD_Card_Template/assets/nomad-docs.js` (1,192 lines, 63,723 B)

Inbound: `docview.html:14` and `docs/security-fixes/6.3...:223,646` only. Loads
`/assets/unzipit.min.js` on demand (`:107-116`). Nothing kept uses `NomadDocs` (`git grep NomadDocs`).

### 3.4 `SD_Card_Template/Files/` (4 tracked files, 140,034 B)

| File | Size | Byte copy of (sha1 checked) | References in the repo |
|---|---|---|---|
| `Logo.png` | 10,828 | `SD_Card_Template/Logo.png` | `brand/README.md:10,25`, `todo.md:113` (docs only). Pages load `/Logo.png` at the root (`files.html:192` and every header), never `/Files/Logo.png`. Firmware: no `Logo.png` reference at all. |
| `MoviePlaceholder.mp4` | 56,160 | `Movies/MoviePlaceholder.mp4` and `MoviePlaceholder2.mp4` | `THIRD-PARTY-NOTICES.md:100`, `todo.md:128` ("placeholder clips in ... `Files/`") |
| `PlaceholderEbook.jpg` | 48,092 | `Books/PlaceholderEbook.jpg` | `brand/README.md:28` (the copy loop) |
| `PlaceholderEbook.pdf` | 25,954 | `Books/PlaceholderEbook.pdf` | `THIRD-PARTY-NOTICES.md:101` |

No kept page, first-run page (`ino` setup pages, searched `-w Files` over `firmware/*.h`), test or
CI step reads any of them. Note that the Books copies go with guide 05 and the Movies copies stay.
None of these are interface paths (`tools/ui-manifest.py:75-82` `interface_path`), so no release ever
listed them and no update ever deletes them from a card (§7).

### 3.5 `SD_Card_Template/assets/unzipit.min.js` (15,362 B): only after guide 08

Users: `nomad-docs.js:107-116` (deleted here) and `nomad-model.js:267-270` (Workshop 3MF loader,
guide 08). Checked kept files: `gallery.html`, `movies.html`, `shows.html`, `music.html`,
`songs.html`, `playlist.html`, `queue.html`, `menu.html`, `admin.js`, `nomad-utils.js`,
`nomad-files.js`, `assets/nomad-cast.js` (`git grep unzipit` lists only the two users, the file itself,
`THIRD-PARTY-NOTICES.md:53` and `6.5-wifi-mode-hardening.md:70`). Whichever of guides 06 and 08 lands
second deletes it, removes `THIRD-PARTY-NOTICES.md:53`, and adds `/assets/unzipit.min.js` to
`tools/ui-removed.txt`.

### 3.6 `tools/screen/icons/k-files.svg`

Only consumer is `tools/screen/icongen.py` (globs `icons/*.svg`, `:52-53`), which writes
`nomad_icon_k_files` into `nomad_status_icons.c`. Delete it together with the `SK_FILES` edits (§4.8)
and regenerate. If the owner prefers not to touch the status screen, keep both and note that `/Files`
still shows as its own slate-grey slice in the card ring.

---

## 4. Edits, file by file

Order: §4.1 to §4.3 (card pages), then §4.4 and the guardtest (§8.2) together, then §4.5 to §4.9
(firmware), then §4.10 (card tools + zip), then docs. The tree builds after each step.

### 4.1 `SD_Card_Template/menu.html`

1. `:116` delete the `.ic-folder { --nx-ic: url(...) }` rule. Only the Files tile uses it
   (`git grep ic-folder`: `:116`, `:242`).
2. `:242` delete the whole line (`<a class="tile" href="/files" data-bucket="Files">...`).
3. `:284` `const BUCKETS = ['Movies','Shows','Music','Books','Gallery','Files','Games','Cookbook','Workshop'];`
   → remove `'Files',`. (Guides 04, 05, 08 remove their own entries from the same line.)
4. `:813-824` delete the whole IIFE that walks `byBucket['Files']` (it starts `(function(){` at `:813`
   and ends `})();` at `:824`; read `:805-826`).
5. `:885` delete `else if(!e.bucket) e.bucket = 'Files';`. Every entry pushed above already carries a
   bucket, so the line only ever named the Files fallback.
6. `:1173` delete `else if(bucket === 'files') thumb.innerHTML = iconSVG('file');` (the following
   `else` branches still draw the file icon).
7. `:1246` `BUCKET_ORDER = { ..., Workshop:7, Files:8 }` → remove `, Files:8`.
8. `:1321` delete the `docview.html` entry of `READER_FOR` (the regex of office/text extensions). The
   other three entries belong to guide 05.
9. `:1330-1336` `onResultClick`: the branch is shared with Books. After this guide alone:
   ```js
   if(item.bucket === 'Books'){
     const reader = readerUrlFor(p);
     if(reader){ window.location.href = reader; return; }
     // audiobooks play on the Books page
     if(RE_AUDIO.test(p)){ window.location.href = `/books#play=${encodeURIComponent(p)}`; return; }
     window.location.href = '/books';
     return;
   }
   ```
   Guide 05 then deletes the whole branch and `READER_FOR`/`readerUrlFor`.

### 4.2 `SD_Card_Template/admin.html`

1. `:1159` current: `Upload lets visitors add photos to Gallery, files to Files and write recipes in
   Cookbook. They can't change or remove anything else. Off unless you turn it on.` After this guide:
   `Upload lets visitors add photos to Gallery and write recipes in Cookbook. ...`; final text once
   guide 08 lands: `Upload lets visitors add photos and videos to Gallery. They can't change or remove
   anything. Off unless you turn it on.`
2. `:1401` `admin.js?v=69` → `v=70` (the comment at `:1397` says to bump it when `admin.js` changes;
   one bump per release is enough if several guides land together).
3. **Do not touch** `:1025` (`<button data-sec="files">Files</button>`), `:1361-1363` (`#nf-host`),
   `:1399` (`/assets/nomad-files.js`): that is the kept admin file browser.

### 4.3 `SD_Card_Template/admin.js`

1. `:1631-1637` `UI_PAGES`: remove `['files', 'Files'],` from `:1633`.
2. `:1641` `DL_PAGES`: remove `'files'`.
3. `:1642` `UL_PAGES = ['gallery', 'files', 'cookbook'];` → `['gallery', 'cookbook']` (guide 08 makes it
   `['gallery']`).
4. `:1841` remove `'Files'` from the bucket loop; `:1844` destructuring `[movies, shows, music, books,
   gallery, filesRows, games]` → drop `filesRows`; `:1857` delete `['Files', filesRows...]`.
5. `:2692` `Usage.NAMES`: remove `files: 'Files',`. (Leaving it is harmless, but `/api/usage` will no
   longer report `files` once `kMenuPages` loses it.)
6. `:947` `Visitor uploads are on: anyone on that network can add files to the pages with uploads on
   (Admin, Pages).` → `Visitor uploads are on: anyone on that network can add photos to Gallery
   (Admin, Pages).` (final wording once 08 lands; until then "...add photos to Gallery and recipes to
   Cookbook...").
7. **Do not touch** `:1601-1604` (`sec === 'files'` mounts the admin browser) or any `/listfiles` call
   (`:216,1760,1807`).

Migration in the admin page itself: `savePerms()` rebuilds `hiddenPages`, `dlOff`, `ulOff` from the
rendered rows only (`:1714-1720`), so the first save after the update drops a leftover `"files"`.

### 4.4 `firmware/JcorpNomadProject/NomadGuard.h`

Exact changes (applied and tested in a private copy, §8.2):

1. `:300-301` comment: `(//Files, /FILES, "/Files.", "/ Files")` → `(//Gallery, /GALLERY, "/Gallery.", "/ Gallery")`.
2. `:305` delete `  if (c.startsWith("/files/")) return "files";`.
3. `:311` comment `/Files/.DS_Store` → `/Gallery/.DS_Store`.
4. `:370` comment `visitor-offered  Gallery and Files (add only), Cookbook recipes ...` →
   `visitor-offered  Gallery (add only), Cookbook recipes ...`.
5. `:399` comment `// gallery, files: add only` → `// gallery: add only`.
6. `:168` comment `(Movies, Files, ...)` → `(Movies, Gallery, ...)`; `:216` comment
   `"/Files/../config" as "/files/config"` → `"/Gallery/../config" as "/gallery/config"`.

Code after this guide (Cookbook and the whiteboard still present until guides 08 and 04):

```cpp
// The page a visitor write belongs to, from canonicalPath() output, so every spelling SdFat
// would open (//Gallery, /GALLERY, "/Gallery.", "/ Gallery") lands on one page and one switch.
// nullptr: not a page visitors are offered anything on.
static inline const char *nomadVisitorPage(const String &c) {
  if (c.startsWith("/gallery/")) return "gallery";
  if (c.startsWith("/cookbook/")) return "cookbook";
  if (c == "/.whiteboard" || c.startsWith("/.whiteboard/")) return "games";
  return nullptr;
}
```

End state once guides 04 and 08 have also landed (for reference; their lines are listed in §5):

```cpp
// The page a visitor write belongs to, from canonicalPath() output, so every spelling SdFat
// would open (//Gallery, /GALLERY, "/Gallery.", "/ Gallery") lands on one page and one switch.
// nullptr: not a page visitors are offered anything on. Gallery is the only one.
static inline const char *nomadVisitorPage(const String &c) {
  if (c.startsWith("/gallery/")) return "gallery";
  return nullptr;
}

// The write rule (plan 6.2 §4.1), in four classes:
//   never            the card root and /config, for anyone, through any file route.
//   interface        system dotfiles, 8.3 look-alikes, the interface's own files, anything a
//                    browser would run, and root entries: an admin only (unchanged).
//   visitor-offered  Gallery, add only: anyone, while the admin's switch for it is on, if the
//                    name is one visitors may give.
//   everything else  every other folder and every dot folder: a signed-in admin only.
static inline NomadWriteVerdict nomadWriteVerdict(const String &raw, NomadWriteVerb verb, bool admin, bool signedIn,
                                                  bool visitorOn) {
  if (!isCleanWritePath(raw)) return NW_BAD_PATH;
  const String c = canonicalPath(raw);
  if (c == "/") return NW_NEVER;
  if (nomadReadBlocked(raw)) return NW_NEVER;
  const bool adminOnly = isSystemPath(raw) || hasShortNameAlias(raw) || isInterfacePath(raw) || isActiveContent(raw) ||
                         isRootEntry(raw);
  if (adminOnly) return admin ? NW_OK : NW_ADMIN;
  if (signedIn) return NW_OK;
  const NomadWriteVerdict refuse = admin ? NW_SET_PASSWORD : NW_ADMIN;
  if (!nomadVisitorPage(c) || verb != NV_CREATE) return refuse;   // Gallery: add only
  if (!visitorOn) return NW_GUESTS_OFF;
  return nomadVisitorNameOk(c) ? NW_OK : NW_TYPE;
}
```

Neighbours: `nomadHasDotComponent`, `nomadVisitorNameOk`, `nomadExtOf` stay (Gallery uses the first
two; `nomadExtOf` is also used by `nomadIsRecipe` until guide 08 and is cheap to keep). `nomadIsRecipe`,
`NOMAD_RECIPE_MAX` go with guide 08; `nomadIsWhiteboardLayer`, `NOMAD_WB_*`, `isCommunityPath`, the
`/.whiteboard` exceptions at `:386` and `:429` go with guide 04; `nomadVisitorSaveMax` goes when both
have landed (it then returns 0 for everything, and its one caller `ino:7768` is in a branch the guard
no longer lets a visitor reach). `nomadUiUploadsOff` (`:455-467`) stays: it is about the uploads
master switch, not Files.

### 4.5 `firmware/JcorpNomadProject/JcorpNomadProject.ino`

1. `:2470-2471` `kMenuPages`: remove `"files", `. `:2478-2479` `kMenuPageNames`: remove `"Files", ` (the
   two arrays are indexed together by `sendPageOff`, `:2541-2542`; keep them the same length). Add
   right after `:2479`:
   ```cpp
   static_assert(sizeof(kMenuPages) == sizeof(kMenuPageNames), "kMenuPages and kMenuPageNames go together");
   ```
   **Do this only together with the `NomadUsage.h` change in §4.6**, or every unit's all-time page
   counters shift by one.
2. `:2484-2485` comment `so "//Files/x" and "/FILES./x" are the Files page too` → `so "//Gallery/x" and
   "/GALLERY./x" are the Gallery page too`.
3. `:2496-2497` comment `the upload switches for gallery, files and cookbook` → `the upload switches for
   gallery and cookbook` (guide 08: `the upload switch for gallery`).
4. `:2529` `pageIndexForFile`: remove `{ "/files.html", "files" }, `.
5. `:5837` `triggerIndexingIfNeeded`: remove `filePath.startsWith("/Files/") ||`.
6. `:5851` `indexWorkerTask` buckets: remove `"/Files", `.
7. `:6087` comment: drop `, "/Files"` from the list.
8. `:6180` `immediateEnqueueTopLevelTask` buckets: remove `"Files", `.
9. `:874-878` `shouldSkipIndexingPath`: add a line so a field card's leftover `/Files` (people's own
   files, phone backups) is not walked by the top-level pass that indexes every non-bucket folder
   (`:6203-6206`):
   ```cpp
   if (path == "/Files" || path.startsWith("/Files/")) return true;   // no Files page reads it any more
   ```
   (Exact match, not `startsWith("/Files")`, so a folder like `/Files2` is still indexed. This is a
   shared decision, see §12 Q2; other guides face the same question for `/Books`, `/Maps`, ...)
10. `:6528-6532` `nomadCacheFor`: comment `what people put in Gallery and Files keep a day` → `what
    people put in Gallery keeps a day`; code: remove `|| path.startsWith("/Files/")`.
11. `:7346` `kPageRoutes`: delete `{ "files",       "/files.html" },`. This removes two routes,
    `GET /files.html` and `GET /files` (registered by the loop at `:7362-7373`). **Keep**
    `{ "filebrowser", "/filebrowser.html" }` at `:7347`.
12. `:7411` onNotFound file test: remove `url.startsWith("/Files") || `.
13. `:7429-7433` `userBucket`: comment `Gallery and Files hold whatever people put there` → `Gallery
    holds whatever people put there`; code: `const bool userBucket = filePath.startsWith("/Gallery/");`.
    Safety check (item 4 of the task): a direct `/Files/x.html` still matches `url.indexOf('.') > 0`, gets
    `text/html` from `getMimeType` and is sandboxed by `nomadDocNeedsSandbox` (not a root file, not
    `/assets/`, `/EmulatorJS/`, `/Games/`). Spellings `getMimeType` does not know (`.SVG`, `.xhtml`)
    become `application/octet-stream` with the global `nosniff` (`NomadGuardWeb.h:313`): downloaded,
    never rendered. No new exposure.
14. `:7456` comment `/Gallery and /Files are served from onNotFound` → `/Gallery is served from onNotFound`.
15. Comments only, optional: `:1227` (`"/Files/a b"` example), `:1794` (`a phone backup in /Files`),
    `:6490` (`a 4 GB file in /Files`) → use `/Gallery`.
16. Optional: `:8003` `doc["uploadsOpen"] = !g_guestWritesOff;` → `doc["uploadsOpen"] = visitorPageOn("gallery");`
    so the WiFi Mode warning (`admin.js:944-948`) only shows when a visitor really can write. Needs
    `visitorPageOn` declared before `:8003` (it is defined at `:2498`).

Not changed: `/listfiles` `:7331`, `/upload-status` `:7460`, `/upload-cancel` `:7484`, `/upload`
`:7503`, `/mkdir` `:7679`, `/media` `:7738`, `/rename` `:7739`, `/delete` `:7740`, `/save` `:7746`,
`/api/reindex` `:8462`: all used by the admin browser and Gallery (§1.3). `downloadsOffFor`,
`refreshUiFlags`, `uiConfigBuild`, `visitorPageOn` need no code change: they work from names.

### 4.6 `firmware/JcorpNomadProject/NomadUsage.h` (shared with every guide that edits `kMenuPages`)

Today the file view stores `pages` as an array in `kMenuPages` order (`:104-105`) and reads it back by
position (`:148-149`). After `"files"` (index 5) leaves `kMenuPages`, a v1 file's `files` count lands
on `games`, `games` on `maps`, and so on. Fix: write it keyed by name, read both shapes, and freeze
the old order for v1 files.

```cpp
// The page order a v1 /config/usage.json was written in (kMenuPages up to 1.0.x). Never edit.
static const char *const kUsageV1Pages[] = { "movies", "shows", "music", "books", "gallery", "files", "games",
                                             "maps", "archive", "translate", "cookbook", "workshop", "chat" };
static int usagePageIndex(const char *key) {
  for (int i = 0; i < USAGE_PAGES; i++) if (!strcmp(key, kMenuPages[i])) return i;
  return -1;
}
```
- `usageJson(true)`: `d["v"] = 2;` and replace `:104-105` with
  `JsonObject pg = d["pages"].to<JsonObject>(); for (int i = 0; i < USAGE_PAGES; i++) pg[kMenuPages[i]] = before.pages[i] + now.pages[i];`
  (the `v` at `:94` is shared by both views; set 2 for both, `/api/usage` already sends an object).
- `nomadUsageLoad()`: replace `:148-149` with
  ```cpp
  JsonVariant pg = d["pages"];
  if (pg.is<JsonArray>()) {                        // v1: by place in the old kMenuPages
    JsonArray a = pg.as<JsonArray>();
    const int n = sizeof(kUsageV1Pages) / sizeof(kUsageV1Pages[0]);
    for (int j = 0; j < n && j < (int)a.size(); j++) {
      const int i = usagePageIndex(kUsageV1Pages[j]);
      if (i >= 0) g_useBefore.pages[i] = a[j] | 0;
    }
  } else if (pg.is<JsonObject>()) {                // v2: by name
    for (int i = 0; i < USAGE_PAGES; i++) g_useBefore.pages[i] = pg[kMenuPages[i]] | 0;
  }
  ```
Not compiled (no Arduino toolchain here): **UNVERIFIED** build. A firmware rollback to 1.0.x then reads
an object where it expects an array and starts the page counts from zero (no crash: `JsonArray` of an
object is null, size 0). If the owner would rather reset the counters, the alternative is one line:
skip `pages` when `d["v"] < 2`.

### 4.7 `firmware/JcorpNomadProject/NomadHealth.h`

`:342` `const char *buckets[] = { "Movies", "Shows", "Files", "Gallery" };` → `{ "Movies", "Shows", "Gallery" }`.
With `/Files` no longer indexed, a field card's stale `Files.index.ndjson` would otherwise keep feeding
old paths to "Check videos". The per-bucket note (`:354`, `"buckets":{...}` at `:444`) is read by no
page (searched `buckets` in `SD_Card_Template` and `tools`). Consequence: the admin browser's health
dot (`nomad-files.js:79-110`) no longer appears for videos in `/Files`.

### 4.8 Status screen: `NomadStatus.h`, `NomadStatus.cpp`, icons, preview

- `NomadStatus.h:31-32` remove `SK_FILES, ` from the enum. `STATUS_SEGS` (`:34`, "one piece for every
  kind") becomes 12 here; it must equal `SK_COUNT` (comment at `ino:5235`). Other guides remove
  `SK_MAPS`, `SK_ARCHIVE`, `SK_GAMES`, `SK_BOOKS`, `SK_TRANSLATE`, `SK_COOKBOOK`, `SK_WORKSHOP`; set
  `STATUS_SEGS` to the final count once, or better `#define STATUS_SEGS SK_COUNT`-style constant
  after the enum.
- `NomadStatus.cpp:34` delete `LV_IMG_DECLARE(nomad_icon_k_files);`; `:69` delete
  `{ "Files", &nomad_icon_k_files },`; `:85` delete `C_MUTED,    // Files    slate` (keep the arrays in
  enum order); `:178` delete `{ "Files", SK_FILES },`. A card's `/Files` then counts as `SK_OTHER`.
- Delete `tools/screen/icons/k-files.svg`; regenerate
  `python3 tools/screen/icongen.py firmware/JcorpNomadProject/nomad_status_icons.c` (needs Inkscape and
  Pillow, `brand/README.md:20-22`). Never hand-edit the `.c`.
- `tools/screen/preview/preview.cpp:85` replace `{ SK_FILES, 60 }` with another kept kind or drop it
  and lower `m.segN` (`:84`). Not built in CI.
- Nothing persists a kind number (it lives only in `StatusMsg` on the LVGL queue), so renumbering is
  safe.

### 4.9 `firmware/JcorpNomadProject/NomadBench.h` (bench builds only, `NOMAD_BENCH`)

`:944` `if (!j->dir.startsWith("/Files/z")) ... "dir must be under /Files/z"` and comments `:937-939`,
`:537`. The tool makes deep test trees "copied from a phone". Change the prefix to `/Gallery/z` (still a
bucket that is indexed, so the test still measures the indexer) in code, message and comments. Nothing
in `tools/` calls `/bench/mk` (searched `bench/mk`, `zdeep`, `zbig`).

### 4.10 Card tools (then rebuild the zip)

- `tools/card-tools/media_types.py:220-227` delete the `Bucket(folder="Files", ...)` entry and
  `:20` the docstring row `Files     firmware file browser             anything`. `add_media.py` builds its
  menu from `mt.BUCKETS` (`add_media.py:183,304,397-416`), so it stops offering `/Files`; `--rules` and
  `bucket_for("files")` then return nothing for it.
- `tools/card-tools/build_index.py:29-30` remove `"/Files", ` from `BUCKETS` (its comment says it
  matches `indexWorkerTask`), `:240` delete `"/Files": ("file folders", "Files"),`.
- `tools/card-tools/fix_videos.py:43` `CARD_FOLDERS = ("Movies", "Shows", "Gallery", "Files")` → drop
  `"Files"` (no page plays video from `/Files` any more).
- `tools/card-tools/README.md:279` delete the `/Files` row.
- Rebuild: `bash tools/card-tools/build-zip.sh`, then `bash tools/card-tools/check-zip.sh` must pass.
  Other guides change these same files and the zip; rebuild once after the last one.

---

## 5. Shared touchpoints

| Registry / list | Entry for Files | Line | Other owners on the same line/array |
|---|---|---|---|
| `kMenuPages` / `kMenuPageNames` | `"files"` / `"Files"` | `ino:2470,2478` | 01 maps, 02 archive, 03 chat, 04 games, 05 books, 07 translate, 08 cookbook/workshop |
| usage counters layout | position 5 | `NomadUsage.h:25,104-105,148-149` | every guide above (fix once, §4.6) |
| `pageIndexForFile` | `{ "/files.html", "files" }` | `ino:2529` | 01, 02, 03, 04, 05, 07, 08 |
| `kPageRoutes` | `{ "files", "/files.html" }` | `ino:7346` | 01, 02, 03, 04, 05, 07, 08 (`filebrowser` stays) |
| index buckets | `"/Files"` | `ino:5837`, `ino:5851`, `ino:6180`; `build_index.py:29,240` | 04 Games, 05 Books, 08 Cookbook/Workshop |
| indexing skip list | add `/Files` | `ino:874-878` | 02 already has `/Archive`; 01, 05, 07 may add theirs |
| onNotFound file prefixes | `url.startsWith("/Files")` | `ino:7411` | 01 Maps, 02 Archive, 04 Games, 05 Books |
| range-request routing | (none for Files) | `ino:7400-7405` | 01, 02, 05 |
| `userBucket` / mime table | `/Files/` | `ino:7432` | none |
| cache rule | `/Files/` | `ino:6532` | 04 (`/EmulatorJS/`) |
| sandbox exceptions | (none for Files) | `NomadGuard.h:416-417` | 04 (`/Games/`, `/EmulatorJS/`) |
| visitor pages | `"files"` | `NomadGuard.h:305` | 04 (`games`), 08 (`cookbook`) |
| visitor write classes comment | "Gallery and Files" | `NomadGuard.h:366-374` | 02, 04, 07, 01, 08 named there too |
| `/save` visitor branch | n/a | `ino:7764-7782` | 04, 08 |
| status-screen kinds | `SK_FILES`, icon, colour, folder map | `NomadStatus.h:31-34`, `NomadStatus.cpp:34,69,85,178`, `k-files.svg` | 01, 02, 04, 05, 07, 08 |
| video check buckets | `"Files"` | `NomadHealth.h:342` | none |
| admin `UI_PAGES` / `DL_PAGES` / `UL_PAGES` | `files` | `admin.js:1633,1641,1642` | 01, 02, 03, 04, 05, 07, 08 |
| admin library stats | `'Files'` | `admin.js:1841-1857` | 04, 05 |
| admin `Usage.NAMES` | `files` | `admin.js:2692` | all |
| admin uploads note | "files to Files" | `admin.html:1159` | 08 |
| `admin.js?v=` | bump | `admin.html:1401` | all guides editing `admin.js` |
| menu tiles | Files tile | `menu.html:242` | all |
| menu `BUCKETS`, `BUCKET_ORDER` | `'Files'`, `Files:8` | `menu.html:284,1246` | 04, 05, 08 |
| menu result routing | `Files` branch, docview reader | `menu.html:1317-1336` | 05 (Books, pdf/epub/comics) |
| card tools buckets | `Files` | `media_types.py:220-227`, `fix_videos.py:43`, card-tools `README.md:279` | 04, 05, 08 |
| `Travel-Card-Tools.zip` | rebuild | | all guides touching card tools |
| `tools/ui-removed.txt` | 3 paths | | all (512 cap) |
| `unzipit.min.js` | user `nomad-docs.js` | | 08 (`nomad-model.js`) |
| guardtest fixtures | `/Files/...` | `guardtest.cpp` (§8.2) | 02 (`zimPart("/Files/x.zim")` `:466`), 04, 08 |
| `THIRD-PARTY-NOTICES.md` sample list | `Files/` | `:100-101` | 05 (Books), 04 (Games) |

---

## 6. Firmware impact

- **Routes removed:** `GET /files.html` and `GET /files` (both `serveProtectedFile`, from
  `kPageRoutes` `ino:7346`, registered at `:7372-7373`). `docview.html` has no route of its own. No API
  route is Files-only: `/listfiles`, `/upload*`, `/delete`, `/rename`, `/mkdir`, `/save`, `/media`,
  `/api/index`, `/api/reindex` are used by the admin browser, Gallery or other kept pages.
- **Tasks, timers, mutexes, queues:** none Files-specific. The index worker does one bucket less
  (`ino:5851`); `immediateEnqueueTopLevelTask` (`ino:6180`) would enqueue `/Files` as an ordinary
  top-level folder unless the skip in §4.5 item 9 is added.
- **Globals:** `kMenuPages`/`kMenuPageNames` lose one entry (13 → 12 here); the bit masks
  `g_ulOffMask`, `g_dlOffMask`, `g_hiddenMask` (`ino:2474,2477`) are recomputed from names on every
  config change (`refreshUiFlags`, `ino:2505-2518`) and never stored, so the bit shift is harmless.
  `UsageCounts.pages[USAGE_PAGES]` (`NomadUsage.h:32`, internal RAM, static) shrinks by 4 bytes per
  copy; its file layout is the risk handled in §4.6.
- **NVS keys:** none.
- **Settings keys:** `/.system-ui.json` `hiddenPages`, `dlOff`, `ulOff` may hold `"files"`. Handling:
  `uiConfigBuild` keeps `dlOff`/`ulOff` entries only if `pageBit(k)` knows them (`ino:2582-2585`), so a
  leftover `"files"` there is dropped on load and never saved again; `hiddenPages` keeps any string under
  24 bytes (`ino:2569-2573`), and `pageBit("files")` returns 0 so it has no effect
  (`ino:2516`); the admin page drops it on the next save (§4.3). Nothing breaks.
- **Files on the card:** stops reading `/.system-index/Files.index.ndjson` and
  `Files__*.nested.ndjson` (left on field cards: no firmware code prunes orphan index files, searched
  `prune|orphan|stale`); stops caching `/Files/*` for a day.
- **Boot-time work:** one bucket less in the first full index.
- **Kept firmware that calls into Files:** none after §4.5. **Code that only Files used:** the
  `"files"` arm of `nomadVisitorPage`; nothing else becomes dead.
- **Include order / compile:** `NomadGuard.h` is included by `NomadGuardWeb.h:14` and
  `tools/guardtest/guardtest.cpp:18`; the change removes one line. `NomadStatus.h` enum renumbering
  recompiles `NomadStatus.cpp`, the `.ino`, `tools/screen/preview/preview.cpp`. `NomadUsage.h` uses
  `kMenuPages` (`:25`), defined earlier in the `.ino` (`:2470`), unchanged order of definition.
- **Visitor write surface after the change:** the guard (middleware and upload hook) refuses every
  non-admin write under `/Files` with 401 "Admin login required to change that"
  (`NomadGuard.h:391,447`), whatever the switches say (proved by the new guardtest cases, §8.2).

---

## 7. Units and cards already in the field

| What an updated unit meets | What happens | Action |
|---|---|---|
| `/files.html`, `/docview.html`, `/assets/nomad-docs.js` on the card (shipped in v1.0.1, checked with `git cat-file -e 9e23391:...`) | A signed interface update removes files the previous release listed and this one doesn't (`ui-assets.sh:15-17`, `ui-manifest.py --previous`) | Also add them to `tools/ui-removed.txt` (cumulative, covers a skipped release): 3 lines, plus `/assets/unzipit.min.js` when guide 08 lands = **3 to 4 of the 512 removes** |
| A card updated by copying the template by hand | The old `files.html`/`docview.html` stay. `/files` (alias) now falls to the landing page; `/files.html` is served by `onNotFound` from the card; its upload button may show (`canUpload(c,'files')` is true once the firmware strips `files` from `ulOff`), but every upload is refused 401 by the guard | Mention in release notes: delete `files.html`, `docview.html`, `assets/nomad-docs.js`. Optional shared module: a "retired pages" list in the firmware that answers these paths with a redirect to `/menu` |
| `/Files/` with the person's own files (and the 4 sample files) | Not interface paths (`ui-manifest.py:75-82`), so no update can or should delete them. Still reachable by the admin file browser (`/listfiles`), and by direct URL (`onNotFound` `indexOf('.')` branch). Not indexed (with §4.5 item 9), not searchable, not on the status ring as its own kind | Leave them. README/INSTALL tell the owner that `/Files` is no longer shown and can be moved into Gallery/Movies with the admin browser or deleted |
| `/.system-index/Files.index.ndjson`, `Files__*.nested.ndjson` | Orphan, a few KB to MB; nothing reads them after §4.3, §4.7 | Optional: delete them in a one-time boot cleanup; harmless if left |
| `/.system-ui.json` with `"files"` in `hiddenPages`/`dlOff`/`ulOff` | Ignored, then dropped (§6) | None |
| `/config/usage.json` v1 with positional `pages` | Would be misattributed | §4.6 |
| Bookmarks `/files`, `/files.html`, `/docview.html?file=...`, home-search links `/files#open=` | `/files` → landing page (`ino:7453`, after the hotspot Apple branch `:7446-7449`); `.html` paths → 404 once deleted | Optional retired-pages redirect (shared) |
| Browser storage: `localStorage` `nomad:files:view:v1`, IndexedDB `nomad-files-thumbs` (thumbnail blobs, can be MBs per phone), `sessionStorage` `nomadLoadGuard:/files.html`, `/docview.html` | Orphaned in each visitor's browser | Optional, in `menu.html`'s boot script: `try { localStorage.removeItem('nomad:files:view:v1'); indexedDB.deleteDatabase('nomad-files-thumbs'); } catch (e) {}` (run once, guard with a `nomad:cleanup:files:v1` flag). No service worker or Cache Storage is involved |
| Browser HTTP cache of `/Files/*` (max-age 86400) | Expires within a day | None |

---

## 8. Tests

### 8.1 Suites and their fate

| Suite | Files content | Action |
|---|---|---|
| `tools/guardtest` (CI) | ~60 `/Files` fixtures; 19 change verdict | edit (§8.2) |
| `tools/pagetest/visitor_writes_test.mjs` (CI via `pagetest/run.sh:17`) | Files block `:79-103` | edit (§8.3) |
| `tools/webtest` (CI) | `/Files` as arbitrary paths | optional edit (§8.4) |
| `tools/uitest` | `"/Files/x.html"` refusal vector | keep (§8.4) |
| `tools/pagetest/links_test.mjs` | `'/Files/a.stl'` in the Workshop block | guide 08 |
| `tools/pagetest/admin_session_test.mjs`, `check_pages.py`, `epub_guard_test.mjs`, `reader_csp_test.mjs` | no Files/docview | none |
| `tools/card-tools/run.sh` | zip check | passes after the rebuild |
| `.github/workflows/firmware.yml` | no glob or step names Files/docview (searched) | none |

### 8.2 `tools/guardtest/guardtest.cpp`: every `/Files` case and what it becomes

Proved in a private copy: with only §4.4 applied, the unchanged suite gives **365 passed, 19 failed**;
with the edits below, **385 passed, 0 failed**; and the new negative cases fail 5 times against the
*old* guard, so they would catch Files coming back.

Rule: replace `/Files` → `/Gallery`, `/files` → `/gallery`, `/FILES` → `/GALLERY` on every line listed,
except where the table says otherwise. The read-rule and active-content cases pass either way (their
verdict never depended on the folder); renaming them keeps the proof-of-removal grep clean.

| Line(s) | Today | After | Flips without the edit? |
|---|---|---|---|
| 76, 86, 88, 91-92, 95-96, 99-103, 106-109, 111-112, 114-116, 118-120 | `nomadReadBlocked("/Files/...")`, `canonicalPath(...) == "/files/config/settings.json"` (`:91`) | same with `/Gallery`, `/gallery` | no |
| 89-90 | comment `"/Files/../config" would be judged as /files/config` | `/Gallery`, `/gallery` | n/a |
| 124 | `guest("/Files/%2e%2e/x.txt") == NW_NEVER` | `/Gallery` | no |
| 141-145 | `NW_BAD_PATH` cases | `/Gallery` | no |
| 146 | `guest("/Files/notes..txt") == NW_OK` | `guest("/Gallery/notes..txt") == NW_OK` | **yes** |
| 147 | `guest("/Files/.hidden") == NW_TYPE` | `/Gallery/.hidden` | **yes** |
| 156 | `guest("/Files/REPORT~1.PDF") == NW_ADMIN` | `/Gallery/REPORT~1.PDF` | no |
| 164, 165, 169, 171, 172, 177 | active content `NW_ADMIN` / admin `NW_OK` | `/Gallery` | no |
| 173, 174 | `backup.tar.gz`, `notes.txt.gz` `== NW_OK` | `/Gallery/...` | **yes** |
| 180 | `guest("/Files/notes.txt") == NW_OK` | replace with the new negatives: `T(guest("/Files/notes.txt") == NW_ADMIN);` `T(guestOff("/Files/notes.txt") == NW_ADMIN);` `T(guest("/Files/notes.txt", NV_DELETE) == NW_ADMIN);` `T(open_("/Files/notes.txt", NV_CREATE) == NW_SET_PASSWORD);` (`:181` already covers `/Gallery/IMG_0001.jpg == NW_OK`) | **yes** |
| 189-191 | `My~Notes.txt`, `~1.txt`, `LONGNAME~1.TXT` `== NW_OK` | `/Gallery/...` | **yes** |
| 198 | `guestOff("/Files/notes.txt") == NW_GUESTS_OFF` | `/Gallery/notes.txt` | **yes** |
| 225 | comment `Gallery and Files: add only` | `Gallery: add only` | n/a |
| 228 | `guest("/Files/notes.txt", v) == NW_ADMIN` in the verb loop | delete (duplicate of `:227` once renamed) | no |
| 230-232 | `a<b>.txt`, `what?.txt`, `a:b.txt` `== NW_TYPE` | `/Gallery/...` | **yes** |
| 233-234 | `50% off.pdf`, `Bob's notes.txt` `== NW_OK` | `/Gallery/...` | **yes** |
| 237-239 | `pageIs("//Files/x", "files")`, `"/FILES/x"`, `"/Files./x"` | `pageIs("//Gallery/x", "gallery")`, `pageIs("/GALLERY/x", "gallery")`, `pageIs("/Gallery./x", "gallery")` | **yes** |
| 243 | `pageIs("/Filesx/y", nullptr)` | `pageIs("/Galleryx/y", nullptr)` | no |
| 244 | `pageIs("/Files", nullptr)` | `pageIs("/Gallery", nullptr)`, then add `T(pageIs("/Files/x", nullptr));` and `T(pageIs("//FILES/x", nullptr));` | no |
| 280 | `nomadVisitorSaveMax("/files/notes.txt") == 0` | `/gallery/notes.txt` | no |
| 288 | `admin("/Files/notes.txt", NV_DELETE) == NW_OK` | `/Gallery` | no |
| 294, 295 | `open_("/Files/notes.txt", NV_CREATE) == NW_OK`, `..., false) == NW_GUESTS_OFF` | `/Gallery/notes.txt` | **yes** |
| 298 | `open_("/Files/notes.txt", NV_DELETE) == NW_SET_PASSWORD` | `/Gallery` | no |
| 315, 317, 325 | `nomadDocNeedsSandbox("/Files/a.html", ...)`, `"/files/a.html"` | `/Gallery/a.html`, `/gallery/a.html` | no |
| 332, 339, 345 | `nomadWriteNeedsConfirm("/Files/x.svg")`, `!..("/Files/a.pdf")`, `!..("/Files/../admin.js")` | `/Gallery/...` | no |
| 466 | `!zimPart("/Files/x.zim")` | `/Gallery/x.zim` (guide 02 deletes the ZIM block anyway) | no |

Lines 160, 206, 445 contain the word "files" in another sense; leave them.

### 8.3 `tools/pagetest/visitor_writes_test.mjs`

- `:5-6` header comment: `Files: the upload button hidden ...` → `Gallery: the upload button hidden ...`.
- `:79-103`: point the block at Gallery, which has the same `#uploadBtn` (`gallery.html:222`) and the
  same `NomadUI.canUpload(c, 'gallery')` rule (`gallery.html:1581`): `'/files.html'` → `'/gallery.html'`
  (`:83,91,99`), the labels `'Files: ...'` → `'Gallery: ...'` (`:86,94`), and `canUpload({...}, 'files')`
  → `'gallery'` (`:100`). The stand-in server answers `/api/index` with 404, which Gallery handles like
  an empty card. **UNVERIFIED**: not run here (needs Playwright's Chromium, `tools/pagetest/install-browser.sh`).
- The Cookbook block (`:105-121`) and Whiteboard blocks (`:123-151`) belong to guides 08 and 04.
- New check worth adding (static, no browser): `files.html` and `docview.html` do not exist and no page
  under `SD_Card_Template` contains `docview` or `/files` links (§10 commands).

### 8.4 Others

- `tools/webtest/webtest.cpp:199,207,284,288-289`: `/Files` is just a path the stub routes see; the
  checks are about body limits. Optional: `/Files` → `/Movies` (an admin uploading a film is the kept
  workflow). Passes either way.
- `tools/uitest/make_vectors.py:112`: `"/Files/x.html"` is an "interface lists a non-interface path"
  vector; it stays true for any non-interface folder. Keep (changing it means regenerating vectors for
  no gain). Listed as an allowed exception in §10.
- New guardtest cases (added above): `/Files` is no longer a visitor page in any spelling, and a
  visitor CREATE there is `NW_ADMIN`.

---

## 9. Documentation and strings

| Where | Now | Do |
|---|---|---|
| `README.md:49` | "With them on, visitors can add photos to Gallery and files to Files and write recipes in Cookbook, and that's all (plus the shared Whiteboard ...)" | → "With them on, visitors can add photos and videos to Gallery, and that's all: films, music and everything else can only be changed by the signed-in admin." (final wording, after 04 and 08) |
| `README.md:68` | "**Gallery & Files:** photo viewer ... and Files opens docs, slides and sheets. Visitors can add to them ..." | → "**Gallery:** photo viewer with folders and thumbnails. Visitors can add to it when you turn uploads on in the admin panel (off by default)." |
| `README.md:96` | "**File Browser:** upload, rename, delete, download, and inline file editing" | keep (admin browser) |
| `README.md:184` | list of folders including `/Files` | remove `/Files` (and the others' folders per their guides) |
| `README.md:252-254` | `/Files` block in the folder tree | delete the three lines and the blank line after |
| `README.md:299` | "(`.bmp` opens in Files, not Gallery)" | delete the parenthesis (no page opens `.bmp` now) or say "`.bmp` is not shown" |
| `docs/INSTALL.md:705` | "`Movies`, `Shows`, `Books`, `Music`, `Gallery`, `Files`, ..." | remove `Files` |
| `docs/INSTALL.md:695-696,749` | "visitor uploads start off" | keep (still true) |
| `THIRD-PARTY-NOTICES.md:100-101` | "placeholder clips in `Movies/`, `Shows/` and `Files/` ... `Books/PlaceholderEbook.pdf` (and its copy in `Files/`)" | drop "and `Files/`" and "(and its copy in `Files/`)" |
| `THIRD-PARTY-NOTICES.md:53` | `unzipit.min.js` row | delete with the file (§3.5) |
| `brand/README.md:10` | "`SD_Card_Template/Logo.png` ... and its copy `Files/Logo.png`" | drop "and its copy `Files/Logo.png`" |
| `brand/README.md:25` | `cp SD_Card_Template/Logo.png SD_Card_Template/Files/Logo.png` | delete the line |
| `brand/README.md:28` | copy loop includes `Files/PlaceholderEbook.jpg` | remove that item (Books item goes with guide 05) |
| `todo.md:113,128` | done/open items naming `Files/Logo.png`, "placeholder clips in ... `Files/`" | `:128` drop `Files/` from the open item; `:113-115` are ticked history, keep |
| `todo-plan.md:82,495` | history | keep |
| `docs/security-fixes/6.2-guest-write-policy.md` | the whole design names Files (e.g. `:9`, `:130-135`, `:425`, `:467-504`, `:561`, `:589`, `:592`) | add a dated note under the title: "Update 2026-xx: the Files section was removed (media-only cleanup, guide 06). Gallery add-only is the only visitor write; Cookbook and the whiteboard went with guides 08 and 04." Don't rewrite the body |
| `docs/security-fixes/6.3-untrusted-documents-and-admin-session.md` | `:68`, `:75`, `:82`, `:223` (docview row), `:229`, `:461`, `:515-516`, `:537-538`, `:558`, `:646` | same kind of note: docview and nomad-docs.js no longer exist; the `/Files` sandbox examples still hold for any user folder |
| `docs/security-fixes/R-ui-redesign-spec.md:100,266,301-...` | Files section spec | historical, keep (optionally the same one-line note) |
| `admin.html:1159`, `admin.js:947` | UI strings | §4.2, §4.3 |
| `files.html` / `docview.html` strings ("Open a document from the Files page.") | | deleted with the files |
| firmware comments | `ino:1227,1794,2484-2485,2496-2497,6087,6490,6528-6531,7429-7430,7456`; `NomadGuard.h:168,216,300-301,311,370,399`; `NomadBench.h:537,937-939` | §4.4, §4.5, §4.9 |
| `tools/card-tools/media_types.py:20`, card-tools `README.md:279` | | §4.10 |
| `tools/release/site/*.html`, `docs/play-on-tv.md`, `docs/building-and-verifying.md`, `LICENSING.md` | no mention (searched) | none |

---

## 10. Proof of removal

Run from the repository root after the work. Each must print nothing unless an exception is listed.

```bash
# the pages and the viewer are gone
git ls-files SD_Card_Template/files.html SD_Card_Template/docview.html SD_Card_Template/assets/nomad-docs.js 'SD_Card_Template/Files/*' tools/screen/icons/k-files.svg

# nothing links to them
git grep -n -E 'docview|nomad-docs|NomadDocs|files\.html|href="/files"|/files#' -- . ':!docs/media-only-cleanup' ':!docs/security-fixes' ':!tools/ui-removed.txt'

# no "files" page key anywhere a page registry lives
git grep -n -E "'files'|\"files\"" -- SD_Card_Template/admin.js SD_Card_Template/menu.html firmware/JcorpNomadProject/JcorpNomadProject.ino firmware/JcorpNomadProject/NomadGuard.h
#   allowed: ino o["files"] (sd_usage file counts, ~:5128, ~:5179, ~:7203)

# the visitor policy knows only Gallery (after 04 and 08 too; before them cookbook/games remain)
grep -n -E 'return "(files|cookbook|games)"' firmware/JcorpNomadProject/NomadGuard.h
#   after this guide alone: the cookbook and games lines remain (guides 08, 04); "files" must be gone

# no /Files bucket left in firmware, card tools or tests
git grep -n -E '"/Files|/Files/|"Files"|SK_FILES|k_files' -- firmware tools SD_Card_Template ':!SD_Card_Template/Travel-Card-Tools.zip'
#   allowed: firmware/JcorpNomadProject/JcorpNomadProject.ino shouldSkipIndexingPath line (§4.5 item 9),
#            tools/guardtest/guardtest.cpp new negatives (the 4 + 2 lines in §8.2),
#            tools/uitest/make_vectors.py:112 ("/Files/x.html" refusal vector),
#            tools/webtest/webtest.cpp if the optional rename is skipped

# docs
git grep -n -E 'Gallery & Files|files to Files|opens in Files|`/Files`|Files/Logo|Files/Placeholder' -- README.md docs/INSTALL.md THIRD-PARTY-NOTICES.md brand/README.md tools/card-tools/README.md

# the removal list carries the pages
grep -x -E '/files.html|/docview.html|/assets/nomad-docs.js' tools/ui-removed.txt | wc -l   # prints 3

# suites
bash tools/guardtest/run.sh            # 385 passed, 0 failed (before guides 02/04/08 change it further)
node tools/pagetest/visitor_writes_test.mjs
bash tools/card-tools/run.sh           # zip matches the folder
```

---

## 11. Order of work, and what depends on other guides

1. Card pages: §4.1 `menu.html`, §4.2 `admin.html`, §4.3 `admin.js`; delete `files.html`, `docview.html`,
   `assets/nomad-docs.js`, `SD_Card_Template/Files/`.
2. `NomadGuard.h` (§4.4) and `guardtest.cpp` (§8.2) in one commit; run `tools/guardtest/run.sh`.
3. `visitor_writes_test.mjs` (§8.3).
4. Firmware `.ino` (§4.5) **together with** `NomadUsage.h` (§4.6). If several guides land, the
   `kMenuPages` edits and the usage migration should be one commit, done once.
5. `NomadHealth.h`, `NomadBench.h`, status screen + icon regeneration (§4.7 to §4.9). The status
   enum and `STATUS_SEGS` are best done once for all removed kinds.
6. Card tools and zip (§4.10), after the last guide that touches card tools.
7. `tools/ui-removed.txt` (§7), docs (§9).

Dependencies: guide 05 owns the rest of `menu.html:1317-1336` and the Books copies of the sample files;
guide 08 owns `unzipit.min.js`'s other user and `cookbook` in the policy; guide 04 owns the whiteboard
in the policy and the `/Games/` sandbox exception; guide 02 owns `zimPart` tests. None blocks this
guide; this guide blocks nobody, except that **someone must own the `NomadUsage.h` migration before
the first `kMenuPages` edit ships**.

---

## 12. Risks, unknowns and questions for the owner

Risks:
1. **Usage counters shift** (biggest). See §4.6. Without it, "Pages opened" in Activity is wrong on
   every field unit after the update, silently.
2. **Hand-updated cards keep `files.html`**: it loads and may show an Upload button, but the firmware
   refuses the write (401). Harmless but confusing; a retired-pages redirect would fix it for all
   guides.
3. **Visitors could still put any non-script file into Gallery** (`nomadVisitorNameOk` has no type
   rule; `.zip`, `.exe`, `.pdf` are accepted, only active content is refused). With Files gone that is
   now the only open folder. Optional module: give Gallery a type rule matching `gallery.html:270-271`
   (`jpg jpeg png webp avif gif mp4 m4v webm ogg mov mkv`), returning `NW_TYPE` (400, the uploader
   skips the file and carries on).
4. **`/listfiles` is open to anyone** (`handleListFiles`, `ino` "void handleListFiles", no auth check,
   only `/config` is blocked by the middleware): any visitor can list any folder, including `/Files`.
   Chat and the whiteboard poll it today; once guides 03/04 land, only the admin browser, `admin.js`
   and `menu.html:441` (Cookbook/Workshop probe, guide 08) call it. Restricting it to the admin is then
   possible. Not part of this removal.
5. The status-screen and icon regeneration needs Inkscape; if the implementer can't run `icongen.py`,
   keep `SK_FILES` and `k-files.svg` (the ring then still shows a "Files" slice).

Unknowns (**UNVERIFIED**):
- Firmware build after §4.5/§4.6 (no Arduino toolchain in this environment).
- `visitor_writes_test.mjs` after §8.3 (no Playwright browser run).
- Whether `SD_MMC.mkdir("/Gallery/z...")` in the bench tool behaves like `/Files/z` (same code path,
  expected yes).

Questions for the owner:
1. **The `/Files` folder on cards:** treat it as admin-only storage that nothing indexes (this guide's
   recommendation), or keep indexing it so the admin browser's video health dots still work there?
2. **Index skip for removed folders:** add each removed section's folder to `shouldSkipIndexingPath`
   (consistent, cheaper boots), or let them be indexed as ordinary top-level folders?
3. **Gallery visitor type rule** (risk 3): add it?
4. **`filebrowser.html`** has no link from anywhere (only the `/filebrowser` route); keep it as a
   bookmarkable full-screen view, or drop it in favour of the admin panel's Files tab?
5. If **visitor uploads** were to go entirely (the other side of the open decision): delete
   `UL_PAGES`, the Uploads column and master in `admin.html`, `uiCfg.uploadsDisabled`/`ulOff`,
   `visitorPageOn`, `g_guestWritesOff`, `g_ulOffMask`, `nomadVisitorPage`, `nomadVisitorNameOk`,
   `nomadHasDotComponent`, the `NW_GUESTS_OFF`/`NW_TYPE` verdicts' visitor paths, the Gallery upload
   button (`gallery.html:222,262,289,1567-1581`) and the ulReset notice (`admin.html:1156-1157`,
   `admin.js:1662-1672`, `ino:2563-2589`, `nomadUiUploadsOff`); `NomadUpload` stays for the admin
   browser. That is a separate module, not part of this guide.

Brief corrections: the function the brief calls `nomadGuestPage` is **`nomadVisitorPage`**
(`NomadGuard.h:303`). The `/Files` bucket arrays are at `ino:5837` (trigger list) and `:5851` (worker),
plus a third at `:6180` the brief didn't name. The brief lists `/rename`, `/mkdir`, `/save`,
`/upload*`, `/delete` as "admin" routes: they are shared with visitors through the guard (Gallery
CREATE, and until 04/08 the whiteboard and Cookbook), so they stay for both reasons.

---

## 13. Search log

Files read in full: `files.html`, `docview.html`, `filebrowser.html`, `assets/nomad-files.js`,
`NomadGuard.h`, `NomadGuardWeb.h`, `NomadUsage.h` (`:1-200`), `tools/guardtest/guardtest.cpp`
(`:1-345` and the Files hits after), `tools/pagetest/visitor_writes_test.mjs`. Read in part (at every
hit): `nomad-docs.js:1-130`, `menu.html` (`:236-290,640-890,1128-1180,1240-1345,1383-1530`),
`admin.js` (`:935-955,1595-1790,1786-1870,2680-2700`), `admin.html` (`:1018-1030,1150-1185,1355-1402`),
`nomad-utils.js:480-600,1175-1200`, `JcorpNomadProject.ino` (`:860-910,1220-1232,1605-1655,1788-1798,
1840-1850,2450-2600,3490-3520,5820-5990,6080-6235,6405-6540,6695-6760,7090-7094,7320-7470,7500-7515,
7745-7790,7825-7840,7995-8006,8462-8500`, `handleListFiles`, `handleMenuFeatures`), `NomadHealth.h:325-365`,
`NomadBench.h:520-560,930-990`, `NomadStatus.cpp:25-100,160-185`, `NomadStatus.h:20-70`,
`tools/screen/preview/preview.cpp:70-100`, `tools/screen/icongen.py` (hits), `tools/ui-manifest.py:75-135`,
`tools/uitest/make_vectors.py:95-125`, `tools/webtest/webtest.cpp:1-75,180-292`,
`tools/pagetest/links_test.mjs:1-40`, `check_pages.py:1-90`, card tools `media_types.py:1-40,190-240`,
`build_index.py:20-40,225-260`, `fix_videos.py:35-50`, card-tools `README.md:262-285`,
`gallery.html` (upload hits), `master.css:1825-1880`, `README.md` (hits), `docs/INSTALL.md:688-752`,
`THIRD-PARTY-NOTICES.md:45-56,94-104`, `brand/README.md:5-30`, `todo.md:108-132`,
`6.2-guest-write-policy.md:1-12,125-140`, `6.3-...md:1-6`.

| Pattern (git grep unless noted) | Hits | Notes |
|---|---|---|
| `docview` (-i) | 7 lines | files.html 2, menu.html 1, nomad-docs.js 1, security docs 3 |
| `nomad-docs\|NomadDocs` (excl. itself) | 9 | docview.html 7, 6.3 doc 2 |
| `unzipit` | 7 + vendor file | nomad-docs.js, nomad-model.js, notices, 6.5 doc |
| `-w Files` (excl. pages, ino, admin.js) | ~150 lines | listed by file in §2/§9; guardtest ~60 |
| `"/Files\|/Files/\|"files"\|Files"` in ino (-i) | 22 lines | all handled in §4.5 |
| `kMenuPages\|kMenuPageNames\|pageBit\|pageBitForPath\|pageIndexForFile\|downloadsOffFor\|g_hiddenMask\|g_ulOffMask\|g_dlOffMask\|g_guestWritesOff` | 33 | ino + NomadUsage.h:25,114; no tools |
| `visitorPageOn\|uploadsDisabled\|downloadsDisabled\|dlOff\|ulOff\|hiddenPages\|ulReset\|userBucket` (ino) | 24 | |
| `nomadVisitorPage\|nomadGuestPage\|nomadVisitorSaveMax\|nomadVisitorNameOk\|nomadIsRecipe\|nomadWriteVerdict\|nomadDocNeedsSandbox\|nomadUiUploadsOff\|nomadHasDotComponent` (excl. NomadGuard.h) | 40 | `nomadGuestPage`: 0 (does not exist) |
| `NomadGuard` files | 2 | `NomadGuard.h`, `NomadGuardWeb.h` (no per-line copies in this repo) |
| `Files/Logo\|MoviePlaceholder\|PlaceholderEbook` | 7 | docs only |
| `Logo.png` in firmware/tools | 1 | guardtest `/Logo.png` (root) |
| `files.html\|/files\b\|'files'` in shared scripts | 7 | admin.js only (1 is the kept Files tab) |
| `href="/files\|'/files\|"/files\|data-page="files\|filebrowser` | 4 | menu.html, docview.html, nomad-files.js comment |
| `ic-folder` | 2 | menu.html:116,242 |
| `file-list`, `file-info` | files.html, master.css | orphan CSS |
| `nomad-icons.js` users | 21 pages | kept |
| `NomadUpload.run` | 3 | files.html, gallery.html, nomad-files.js |
| `canUpload\|canDownload\|isPageHidden` in nomad-utils | 5 | no Files key |
| `docx\|odt\|pptx\|xlsx\|ods\|gsheet\|gslides\|rtf` (excl. viewer) | 1 text hit + binary noise | menu.html:1321; binaries are image/zim/wasm bytes |
| `officedocument\|opendocument\|text/markdown\|text/csv` in ino | 0 | firmware has no document MIME types |
| `SK_\|k_files\|statusKindForFolder` | NomadStatus.*, ino:5220-5242, preview.cpp | |
| `bench/mk\|zdeep\|zbig\|up /Files` | NomadBench.h only | |
| `usage.json\|USAGE_PATH` | NomadUsage.h, ino:6947 (restore) | |
| `prune\|orphan\|stale index` in ino | 0 | no index pruning |
| `\.buckets\|"buckets"` in pages/tools | 0 relevant | video-check note unread |
| `-i "files page\|files section\|/files\b\|files\.html\|docview\|nomad-docs"` in docs, release site, todo, LICENSING, brand | 2 | todo-plan, card-tools README |
| `-w Files` in theme-customization-ui, index, appleindex, theme-manager, other firmware headers | 0 | |
| `unzip -l Travel-Card-Tools.zip` | add_media, build_index, fix_videos, media_types, README inside | rebuild needed |
| tracked images outside maps/emulator | none show the Files UI | Pass C |
| `git cat-file -e 9e23391:...` | v1.0.1 shipped files.html, docview.html, nomad-docs.js, unzipit.min.js | |
| sha1 of `Files/*` vs other template files | all 4 are copies | |

Dead ends: `NomadSD.cpp` (no Files bucket), `NomadUpdate.h`/`NomadUiManifest.h` ("files" = manifest
files), `/api/menu` (does not report Files), `check_pages.py` CSP list (no docview), `admin_session_test.mjs`
(no Files), `.github/workflows` (no Files/docview), `tools/release/site` (no mention), firmware MIME
tables (no office types).
