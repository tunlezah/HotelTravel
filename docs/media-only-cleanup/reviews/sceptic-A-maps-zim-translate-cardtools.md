# Sceptic A: Maps, Archive/ZIM, Translate, Card tools

Reviewer: sceptic A. Guides audited: `sections/01-maps.md`, `02-archive-zim.md`, `07-translate.md`,
`15-card-tools.md`. Method: `reviews/00-sceptic-brief.md`, all eight steps.

Baseline for every `path:line`: commit `ecaa43cd209c3cfedd163482529b4a0f952d3acd`. Checked at review
time that nothing under `firmware/`, `SD_Card_Template/` or `tools/` differs from it
(`git diff --stat ecaa43c HEAD -- firmware SD_Card_Template tools` is empty).

Scratch dir: `/tmp/claude-0/-home-user-travel/0e8f1b1d-e67c-5d5a-a860-4bf3e8a5e6de/scratchpad/sceptics/A`
- `blind/`: my own searches, made before any guide was opened (`maps-hits.txt` 1,154 hits in 90 files,
  `zim-hits.txt` 1,927 in 93, `translate-hits.txt` 750 in 120, `cardtools-hits.txt` 206 in 34,
  `zip-contents.txt`).
- `work/`: the scripts (`blind.py`, `cites.py`, `diff.py`), the extracted citations of each guide
  (`*-cites.tsv`), the diff results (`*-unnamed.txt`, `*-far.txt`), and the trial trees.
- `tree/`: private copy (`git archive HEAD`), made a git repository so `cardzip.py` runs.

Baseline suites in the private copy, before any trial edit: guardtest 384 passed, uitest 79 passed
(golden list: 919 files), `tools/card-tools/run.sh` OK (zip 72 entries, `indexer_test` 10, 29 unit tests).

This file is written guide by guide. A section marked "(in progress)" is not finished yet.

---

## Batch checks the coordinator asked for (evidence first, findings are repeated under each guide)

### B4. "803 of 991 deleted template files are in the signed list" (guide 01): CONFIRMED

Ran `ui-manifest.py`'s own `select()` on the private copy's `SD_Card_Template`:

| | count |
|---|---|
| files in the signed list today | 919 |
| under `/assets/maps/` | 792 (fonts alone 769) |
| under `/assets/leaflet/` | 9 |
| `/maps.html`, `/maps-basic.html` | 2 |
| **Maps total** | **803** |
| list after Maps is removed | 116 |
| `MAX_REMOVES` (`tools/ui-manifest.py:40`) | 512 |

Then reproduced the failure itself: built an unsigned list from the baseline template, deleted the
map files from a copy of the template, and built again with `--previous <the first list>`:

```
ui-manifest: 116 files and 804 removals: over Travel's limits      (exit 2)
```

804 = 803 map files + the existing `/Nomad-Card-Tools.zip` line of `tools/ui-removed.txt:5`. Guide 01's
"biggest risk" is real and its number is exact. The same `--previous` is used by CI
(`.github/workflows/firmware.yml:175-177`) and by the owner's `tools/release/publish.sh:153-154`,
which guide 01 does not name (MINOR).

### B2. `cardzip.py` copies the two ZIM assets into the zip (guides 15 and 02): CONFIRMED, and guide 02 does NOT warn about the order

`tools/card-tools/dev/cardzip.py:58` is
`FROM_TEMPLATE = {"zim/nomad-zim.js": "nomad-zim.js", "zim/fzstd.min.js": "fzstd.min.js"}` and
`contents()` opens both at `:117-121`. In a copy of the baseline I ran
`git rm SD_Card_Template/assets/nomad-zim.js SD_Card_Template/assets/fzstd.min.js` and nothing else:

```
File ".../tools/card-tools/dev/cardzip.py", line 118, in contents
FileNotFoundError: ... SD_Card_Template/assets/nomad-zim.js
```

`check-zip.sh` and therefore `tools/card-tools/run.sh` (CI host-tests) crash. Guide 15 says so
(its "biggest risk", §4.10, §11 step 1). **Guide 02 does not.** It lists the `cardzip.py` edit
(§4.8) but its own order of work deletes the template assets in step 4 and edits the card tools in
step 5 (`02-archive-zim.md:975-978`), and the order line at the top of §4 says "then web, tools,
docs". Followed commit by commit, guide 02 breaks `tools/card-tools/run.sh` between step 4 and
step 5. See guide 02, Unsafe edits.

### B3. The requirements lock (guides 01, 02, 15): all three claims CONFIRMED by running `uv`

`requirements.txt:8-12` today: osmium, pmtiles, numpy, Pillow, zstandard. I ran
`uv pip compile --universal --generate-hashes --python-version 3.8` in the scratch dir on three
edited copies of `requirements.txt`:

| Edit | Packages left in the lock | Guide's claim |
|---|---|---|
| drop osmium, pmtiles, numpy (guide 01) | pillow ×4, zstandard ×2, cffi, pycparser | matches §4.7: "expected to remain: pillow, zstandard, cffi, pycparser" |
| drop zstandard only (guide 02) | everything except zstandard, cffi, pycparser | matches §4.8; the hand-edit fallback (delete lock lines 7-75, 959-962, 987-1186) is **byte-identical** to `uv`'s output |
| Pillow only (guide 15) | pillow ×4 | **byte-identical** to old lock lines 1-2 + 591-954; sha256 `7276e47ef887bfb21958b311053f5a893dba59e0f4a75bbd4f00d60795663fbb`, the value guide 15 prints |

"via" lines read in the lock: requests is `# via osmium` (`:966,970,974`), urllib3/idna/certifi/
charset-normalizer are `# via requests` (`:6,249,253,257,978,982,986`), cffi is `# via zstandard`
(`:75`), pycparser is `# via cffi` (`:962`).

Real imports of the kept tools (my own `ast` pass over `add_media, build_index, cards, fix_videos,
format_card, media_types, mp4_rechunk, nomad_common, optimize_images, pictures, subtitles`): the only
third-party import is `PIL` (`pictures.py:84`), plus the optional `__import__` of `pymupdf`/`fitz`
at `pictures.py:450,460`, which guide 15 deletes with the book covers. No `urllib.request`, `socket`,
`http`, `requests` or Node in any of them (`pictures.py:47` and `subtitles.py:36` import only
`urllib.parse`).

One overstatement in guide 15: "After the change they make no network calls" is true of the Python
tools, **not of the launchers**, which still download Pillow from PyPI on first run
(`start-linux.sh:22,31`: "This only happens once, and it needs internet"; `START-Windows.bat:33,35`).
Guide 15 marks both launchers UNCHANGED and never says the first run still needs internet (MINOR).

### B5. xz/zstd ZIM-only, the service worker, the PSRAM arena (guide 02)

**Service worker: the conclusion is CONFIRMED; the reason the guide gives is wrong.**
`archive.html:2155` is
`_fullP = nomadServesZim().then((iso) => { _fullIso = iso; return iso || (onDemo() && zimWorker()); });`
and it is the only caller of `zimWorker()` (`archive.html:2138`), which holds the only
`serviceWorker.register` in the template (`:2143`). So the worker is registered only when
`onDemo()` is true, and `onDemo()` (`:2134-2137`) needs both `SW_OK`
(`'serviceWorker' in navigator && window.isSecureContext`, `:2124`) and an existing controller
whose script ends in `/sw.js`. No `sw.js` exists anywhere in this repository
(`git grep -n 'sw\.js'`: only `zim-sw.js` and these lines), and a Travel unit is plain http, so
`isSecureContext` is false. A unit **without** `"iso":1` (safe mode level 2 skips
`nomadZimRegister`, `JcorpNomadProject.ino:8794`, so `/api/zimserve` answers with `index.html`)
still does not register: `false || (onDemo() && ...)` is false. Guide 02 §7 says the page reaches
`zimWorker()` "only on the online demo **or on firmware without `"iso":1`**"
(`02-archive-zim.md:781`) and the summary says "because" of `"iso":1`. The second half is wrong;
the real gates are `onDemo()` and `isSecureContext`. The practical answer is the same and stronger:
no phone that only ever visited a Travel unit has the worker. v1.0.0 (`d4261db`) and v1.0.1
(`9e23391`) carry the identical lines 2124, 2143 and 2155 (checked with `git show`). No unregister
step is needed. (MINOR error, no action beyond rewording.)

**PSRAM: CONFIRMED.** `NomadZimCore.h:320-322`: `LEGACY = 2304 * 1024`, `arenaBytes = 2 * LEGACY`
= 4,718,592 bytes (4,608 KB, 72 pages of 64 KB). `nomadZimRegister` (`NomadZimServe.h:811-835`)
calls `g_clusters->claim()` at `:825`, which is `ensureArena()` (`NomadZimCore.h:342,493-503`) →
`hooks.bigAlloc` → `heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)`
(`NomadZimServe.h:135`). Called once from `setup()` unless safe mode level 2
(`JcorpNomadProject.ino:8793-8795`).

**xz/zstd ZIM-only:** see guide 02 below (checked there with the deletion-safety step).

### B7. Do the guides propose the same Usage-count fix? NO

`NomadUsage.h:104-105` writes `"pages"` as an array in `kMenuPages` order, `:148-149` reads it back
by index, and `:94` writes `d["v"] = 1` for **both** the file and the `/api/usage` reply. v1.0.0 and
v1.0.1 have the identical `kMenuPages` (checked with `git show d4261db:` and `9e23391:`, `.ino:2470-2471`),
so one frozen 13-name list is right for every released unit.

| Guide | Shape of the new file | Version marker | Old (array) files | Code given |
|---|---|---|---|---|
| 01 §4.1 | object keyed by page name | `d["v"] = 2` at `:94` (so `/api/usage` says 2 as well) | mapped through a frozen `kUsagePagesV1[]` | yes, full |
| 02 §5 | object keyed by page name | a **new key `"pv":2`**; `"v"` untouched | mapped through the old 13-name order | no |
| 07 §4.14 | object keyed by page name | **none** | mapped through the old order, **or** dropped ("counts restart") | no |
| 15 | (does not mention `usage.json` at all, correctly: the card tools never touch it) | | | |

So the three of my guides that raise it agree on the idea and disagree on the marker (`v:2`,
`pv:2`, nothing) and on whether a v1 file is migrated or dropped. The rest of the set is worse:
guide 05 §6.4 and guide 11 E-U1 keep the **positional array** and bump `v` to 2 (05 drops v1 counts,
11 remaps with a fixed `kFromV1[] = {0,1,2,4}` that is only right if all nine pages go in one
commit); guide 13 §4.3 writes `d["v"] = forFile ? 2 : 1`; guides 04, 06, 08 match guide 01. A unit
that gets guide 01's writer and guide 05's or 11's reader (`JsonArray pg = d["pages"]` of an object
is null) silently zeroes every count. One owner, one version, one diff must be chosen before
anyone edits `kMenuPages`. Findings are filed under each guide.

### B1, B6, B8: see the end of this file (written after the four guides).

---

## sections/01-maps.md

Verdict: **PASS WITH GAPS**

The inventory is complete, the file counts are exact, and the release blocker it reports is real
and reproduced (B4). I found no kept page, test or firmware line that names Maps and is missing
from the guide. The gaps are in what an updated unit does between the firmware update and the
interface update, in one false statement about test cover, and in disagreements with guides 14, 09
and 15 about shared fixes.

What I checked and found right (so the author need not recheck it):
- **Counts.** 792 + 9 + 2 + 188 = 991 template files; 803 in the signed list (B4); 26 card-tools files.
- **Card tools.** In a private copy I deleted the 26 files and made the §4.7 edits by line number:
  `unittest discover` ran 13 tests OK, every kept module imports, pyflakes is clean, the zip
  rebuilds and `tools/card-tools/run.sh` passes.
- **`menu.html`.** I applied §4.5 by line number in a copy and parsed the three inline scripts with
  node: no syntax error, no leftover `probeMaps`/`ic-map`; `TILE_KEYS` and `runSix` stay paired. The
  same holds with guides 02 and 07 applied on top (`work/menu/menu.01_02_07.html`).
- **Icons.** The 13 icons called map-only are map-only (`'flag'` in `Games/Minesweeper.html:340` is
  a CSS class, not the icon).
- **Kept pages.** `index, appleindex, menu, movies, shows, music, songs, playlist, queue, gallery,
  admin.html, admin.js, filebrowser, theme-customization-ui, master.css, nomad-utils.js,
  nomad-settings.js, nomad-icons.js, theme-boot.js, theme-manager.js, assets/nomad-{cast,files,marks,qr,crypto}.js`:
  the only hits for map assets, routes or words are `menu.html:244,394,412` and the two `admin.js`
  rows, all in the guide.
- **Firmware.** Every `Maps`/`maps`/`.pmtiles`/`.mbtiles` line in `*.ino/*.h/*.cpp` is in §4.2-4.4.
  `mapsListJson` and `handleMapsList` have no other caller. `tools/updatecfg/check.sh` passes
  before and after `map_packs.py` is deleted (the brief was wrong, as the guide says).
- **Browser storage.** The five `nomad-maps-*` keys are the full set (`nomad-maps.js:17-18` with
  `prefs, view, recent, pins, trip`; `maps-basic.html:274,342`). MapLibre, pmtiles.js and Leaflet
  use no `localStorage`, IndexedDB or Cache Storage (grep of the vendored bundles: 0).
- **Regenerating the icons.** With Inkscape 1.2.2, `icongen.py` on the baseline gives a file
  byte-identical to the committed `nomad_status_icons.c`, and with `k-maps.svg` deleted the diff is
  a pure deletion of lines 1984-2010. The guide's fallback ("leave the unreferenced icon") is not needed.

### Misses

1. **MAJOR. New firmware with an old card: the Maps tile comes back from the phone's cache.**
   §4.2 step 6 deletes the `"maps"` key from the `/api/menu` answer
   (`JcorpNomadProject.ino:4312`). Every unit runs the new firmware with the v1.0.x `menu.html`
   until the admin installs the interface update (and for good if they never do). That page's
   `probeMenu()` maps a missing key to `null` (`menu.html:1474`,
   `typeof j[k] === 'boolean' ? j[k] : null`), and `fold()` keeps the cached value when the answer
   is `null` (`menu.html:1507-1511`: `if (v === null ...) { if (!(k in st)) st[k] = false; ... }`).
   A phone whose `localStorage['nomadMenuTiles.v1']` holds `maps:true` keeps drawing the Maps tile,
   retries five times at 5 s on every visit (`:1522-1527`), and the tile's `/maps` now lands on
   `index.html`. §7 has no row for "new firmware, old interface". Guide 14 §2.6 and guide 11 E-H1
   require the opposite edit: keep the key and answer `false`. Should be covered in §4.2, §6 and §7.
2. **MINOR. `.mjs` MIME lines become dead.** After `assets/maps/` goes, no `.mjs` file is left in
   the template (`git ls-files SD_Card_Template | grep '\.mjs$'`: the three MapLibre modules only).
   `JcorpNomadProject.ino:6416` and `:6439` then serve nothing. The guide keeps them for a file
   that does not exist (see Errors 2). Should be in §3.1 as an orphan to delete or to hand to guide 13.
3. **MINOR. PC-side leftovers of the map tools.** `map_build.py:42` works in
   `~/.cache/nomad-tools/map-build` (gigabytes of OpenStreetMap and Protomaps data; removed only at
   the end of a successful run, `:494`) and keeps `~/.config/nomad-tools/map-build.json` (`:41`).
   §7 lists what stays on cards and phones, not what stays on the owner's PC. One release-note line.
4. **MINOR. A third stale screenshot.** `tools/card-tools/docs/screens/10-add-media-pick-folder.png`
   shows "ZIM archives and maps have their own menu items, because they need more than a copy"
   (viewed), the text §4.7 rewrites at `add_media.py:405`. The inventory lists only
   `02-main-menu.png` and `20-check-card-fresh.png`.
5. **MINOR. Dead test helper.** `tools/card-tools/tests/_tools.py:31-40` `snapshot()` has one
   caller, `tests/test_map_packs.py:47`, which the guide deletes. §4.7 removes `stub_pmtiles` and
   leaves `snapshot`. Guide 15 §4.13 removes both.
6. **MINOR. The owner's publish script.** `tools/release/publish.sh:153-154` passes `--previous`
   exactly as CI does, so it fails the same way. §7 names only `firmware.yml:173-177`.
7. **MINOR. Dated records not in the §9 list:** `todo.md:166-167` ("up to 160 map regions, not
   64"), `todo-plan.md:440` ("map builds"), `docs/security-fixes/README.md:420`
   (`map_catalog.cut_maps`), `docs/security-fixes/6.3-untrusted-documents-and-admin-session.md:515`
   (`/maps-basic.html`).

Not a miss, checked: the routing app that `nomad_route.py` writes to `/Maps/<id>/index.html` keeps
routes in `localStorage` under `nomad_maps_routes_<id>` (`tools/card-tools/assets/route-app.html:933-939`),
but the firmware serves that page with CSP `sandbox` (`NomadGuard.h:414-418`), so nothing was stored.

### Errors

1. **MAJOR.** §8 says `tools/pagetest/run.sh` covers the web edits because "menu and admin are
   loaded by page tests" (`01-maps.md:429`). No suite loads `menu.html`:
   `git grep -n 'menu\.html' -- tools .github` finds only `tools/card-tools/cards.py:27` and
   `tools/guardtest/guardtest.cpp:335`. The riskiest web edit in the guide (the positional
   `TILE_KEYS`/`runSix` pair, `menu.html:1413,1484-1491`) has no automated cover, and the guide
   tells the implementer it has.
2. **MINOR.** §3.1: "`.mjs` is still used by `assets/foliate/vendor/pdf.mjs` (`:7283` comment;
   owned by guide 05). KEEP." There is no `foliate` in the template. The word appears once in the
   repository, in the comment at `JcorpNomadProject.ino:7283`. §5 ("05 (foliate, pdf)") and §7
   ("EmulatorJS, foliate, pdf.js...") repeat it. The evidence standard says a cited file was opened.
3. **MINOR.** The map branch of `menuDirHas` is cited as `:4278` three times (inventory row,
   §4.2 step 5, §5). `:4278` is `f.close();`. The branch is `:4284`. (Guide 02 has it right.)
4. **MINOR.** §3.2: "72 entries today, 48 after". Measured after the 24 files go: **47**. The
   `assets/` folder entry leaves too (`cardzip.py` writes folder entries explicitly).
5. **MINOR.** §9 `todo.md` "§7 `:169`": the map-pack item is `todo.md:168`; `:169` is the credit item.
6. **MINOR.** §1 step 4 cites "`nomad-maps.js:223-224`). Both are served by the generic
   `/assets/*` route (`:7281-7296`…": the bare `:7281-7296` is a `.ino` line and reads as a
   `nomad-maps.js` line (that file has 1,667 lines).
7. **MINOR. Three items marked UNVERIFIED that the repository answers:**
   - "published v1.0.x lists contain `assets/maps/**`": the templates at `d4261db` and `9e23391`
     hold all 792 + 9 + 2 files (`git ls-tree`), and `tools/release/ui-assets.sh` builds the list
     from the tag with the same `select()`.
   - "the lock regeneration result": ran it, result as the guide predicts (B3).
   - "needs Inkscape, may not be available": see the icon check above.

### Unsafe edits

1. **MAJOR. §4.2 step 6 (`.ino:4312`): delete the `"maps"` key.** See Misses 1. Write
   `",\"maps\":false"` instead (or take guide 14's constant answer), so the old home page hides
   the tile.
2. **MAJOR. §6/§12.3: `/maps.html` on an old card stops obeying the hidden-page switch, and the
   guide leaves the fix optional.** Removing the two pairs from `pageIndexForFile`
   (`.ino:2529`) means `sendSdFile` no longer answers "turned off" (`.ino:6463-6464`). The
   template ships Maps hidden (`SD_Card_Template/.system-ui.json`), so on every un-updated card a
   page the admin hid becomes openable by URL after the firmware update. The guide sees this and
   offers a "retired pages" table as "optional hardening". It should be a required step, with the
   code (for example: keep the file entries and add a page key that is always hidden, or answer
   `/maps.html` and `/maps-basic.html` with a redirect to `/menu` before `sendSdFile`), agreed once
   for guides 01 to 08.
3. **MAJOR. §7 option A puts only `/maps.html` and `/maps-basic.html` in `tools/ui-removed.txt`.**
   A card that skips the release that drops Maps is cleaned by `--previous` only if the release
   before it listed the files. The 801 files under `/assets/maps` and `/assets/leaflet` are then
   never removed unless the proposed firmware sweep exists. The guide gives the sweep three lines of
   prose and no code, tool option, journal format or test. Guide 14 picks the other route (raise
   `NOMAD_UI_MAX_REMOVES` to 2048 and list every path in `ui-removed.txt`). As written, guide 01's
   step 6 ("the §7 decision and its tool/firmware change") cannot be carried out by an implementer.
4. **MINOR. §4.2 step 11.** The text to remove, `|| url.startsWith("/Maps")`, is split across two
   lines in the file: `:7413` ends with `url.startsWith("/Games") ||` and `:7414` is
   `url.startsWith("/Maps")) {`. Quote both lines and the result, as §4.2 does elsewhere.
5. **MINOR. §4.4 `preview.cpp`.** Replacing `{ SK_MAPS, 15500 }` with `{ SK_GALLERY, 15500 }` puts
   Gallery in the scene twice (`tools/screen/preview/preview.cpp:83` already has `SK_GALLERY`).
   Guide 07 renumbers the scene instead and guide 09 rewrites it.
6. The §4.1 Usage code reads correctly (the old order is frozen, both shapes are accepted, and
   `admin.js` never reads `v`). It is unsafe only because five other guides specify a different
   file format. See Contradictions.

### Weak proofs

All ten commands print something today (1,018 / 25 / 559 / 7 / 86 / 17 / 3 / 24 / 41 / 73 lines), so
none is empty. What they would let through:
- **#2 (firmware)** does not match three lines the guide itself edits: `NomadGuard.h:373`
  ("Translate, Maps,"), `JcorpNomadProject.ino:7269` ("ROMs/map tiles later") and
  `NomadStatus.cpp:80` ("// Maps teal"). Add `\bMaps\b|map tiles`.
- **#5**: the listed exception lines (`make_vectors.py:35`, `uitest.cpp:117`,
  `ui_update_test.mjs:24`) cannot match the pattern `map_packs|NOMAD_PACKS|SK_MAPS|maps-basic`, so
  the fixture path `/assets/maps/fonts/...` is covered by no proof. `guardtest.cpp:217`
  (`/Maps/x/manifest.json`) is covered by none either, although §4.8 says the edit is there "so the
  proof grep in §10 has no hit".
- Nothing proves `tools/ui-removed.txt` holds the two pages (guide 07 has such a line).
- Nothing proves `TILE_KEYS` and `runSix` have the same length after the edit. A one-line node
  check would do.
- Nothing proves `/api/menu` still answers `"maps":false` (once Unsafe edits 1 is fixed).
- **#6** has 73 hits today and "check each hit by eye": list the expected survivors.

### Contradictions with other guides

| Subject | Guide 01 | Others |
|---|---|---|
| `/api/menu` `"maps"` key (`.ino:4312`) | delete the line | 14 §2.6 and 11 E-H1: keep all six keys, constant `false`; 12 (`:855` of its table): remove the route; 10: the new home never asks |
| Getting past 512 removes | recommends a firmware sweep of retired folders plus a `--retired-dir` tool option; 2 lines in `ui-removed.txt` | 14: raise the limit to 2048 in firmware 2.0.0 and the tool, all 885 paths into `ui-removed.txt` |
| `usage.json` version marker | `d["v"] = 2`, keyed object | 02: `"pv":2`; 07: none; 05, 11: keep the array; 13: `forFile ? 2 : 1` (B7) |
| Status-screen kind (`SK_MAPS`) | optional "module S" | 07: plain required edits; 09 (the owner): required, all eight kinds at once, with a `static_assert` |
| Screenshots `02-main-menu.png`, `20-check-card-fresh.png` | KEEP (stale) | 15: DELETE; 02: regenerate or accept stale; 07: re-capture; 16: retake or delete |
| `add_media.py:353-354` | `_check_archive(root)` | 02: `_check_maps(root)`; 15: a new `_check_retired(root)`. Nobody states the result when 01 and 02 both land (the loop, the empty `_ELSEWHERE`, lines 405-406 and `import json` at `:29` all have to go: pyflakes reports the unused `json` in my combined trial) |
| `media_types.py:25-26` | "Archive (ZIM) is not here…" | 02: "Maps are not here…"; 15: a third text |
| `nomad_common.py` `CardSpace` | delete, "or keep" | 15: delete |
| `nomad-icons.js` `'swap'` | "guide 07's decision" | 07: "delete only after guide 01". Neither deletes it. |

### Citation check

Seed 20261129, 33 citations sampled from 297 distinct ones (25, then 8 more because 6 of the first
25 were search-log "read" ranges or a resolver ambiguity, not claims). 27 real claims opened: **0
wrong**. Outside the sample, reading the edits found the wrong lines listed under Errors 3 to 6.

### What the author must fix

1. Keep `"maps":false` in `/api/menu` (or adopt guide 14's constant), and add the "new firmware,
   old interface" case to §6 and §7.
2. Make the retired-page rule for `/maps.html` and `/maps-basic.html` a required step with code,
   shared with guides 02 to 08.
3. Withdraw the §7 recommendation in favour of one plan agreed with guide 14, and say exactly which
   paths go into `tools/ui-removed.txt` under that plan.
4. Correct §8: no test loads `menu.html`. Add the `TILE_KEYS`/`runSix` length check.
5. Agree one `usage.json` format with guides 02, 04, 05, 06, 07, 08, 11 and 13 (B7).
6. Remove the `foliate` statements; list `.ino:6416,6439` as orphans.
7. Fix the line numbers (`:4278` → `:4284`, `todo.md:169` → `:168`, 48 → 47 entries) and the split
   quote in step 11.
8. Add the missing leftovers: `~/.cache/nomad-tools/map-build`, `10-add-media-pick-folder.png`,
   `_tools.py` `snapshot()`, `publish.sh:153-154`.
9. Tighten proofs #2, #5 and #6.

Counts (each defect once): BLOCKER 0. MAJOR 5: the `/api/menu` key (Misses 1 = Unsafe edits 1),
the false test-cover statement (Errors 1), the hidden-switch bypass left optional (Unsafe edits 2),
the 512 plan and `ui-removed.txt` (Unsafe edits 3), the `usage.json` format disagreement. MINOR 26:
Misses 6, Errors 6, Unsafe edits 2, Weak proofs 6, Contradictions 6.

---

## sections/02-archive-zim.md

Verdict: **FAIL**

Two things make it a fail. Followed exactly, the guide leaves a working Archive reader reachable
on every card that has not yet taken the interface update, including units where the admin has
Archive hidden (the shipped default), and it says the opposite. And its own order of work breaks
`tools/card-tools/run.sh` between two of its steps (B2). Both are cheap to fix. The firmware
census itself is the best of the four: I found no ZIM or Archive line in the kept firmware that
the guide does not list.

What I checked and found right:
- **`src/xz` and `src/zstd` are ZIM-only.** My own grep for
  `src/xz|src/zstd|xz_nomad|zstd_decoder|zstddeclib|xz\.h|zstd\.h|XZ_|ZSTD|xz_dec|esp_rom_crc32`
  outside the two folders: `NomadZimCore.h` (19 lines), `NomadZimServe.h` (7), `tools/zimtest/run.sh`
  (3), `THIRD-PARTY-NOTICES.md:26-27`, two dated docs, and JS/Python constants. `CMakeLists.txt`,
  `filelist.txt`, `build_opt.h`, `sketch.yaml` and `tools/build.sh` do not name them. No other
  `.ino/.h/.cpp` decompresses anything (`inflate|miniz|tinfl|uncompress|lzma|zlib`: comments in
  `src/AsyncWebServer` about serving `.gz` files as they are, nothing else).
- **Every Archive/ZIM line in kept firmware is in §4.** I listed all `zim|arena|archive` hits in
  `*.ino`, `Nomad*.h`, `Nomad*.cpp` outside the two headers and matched each to F1-F7, §4.2, §4.3,
  §4.4 or module S. None is missing.
- **Guard edits.** Deleting `NomadGuard.h:472-530` and making the §4.10 `guardtest.cpp` edits by
  line number: 340 passed, 0 failed (baseline 384), as claimed. `uitest` 79/79 on a template without
  the six files (golden list 913 files).
- **Card tools.** With the nine files deleted and §4.8 applied: the zip rebuilds with 0 `zim`
  entries, `run.sh` passes with 29 unit tests, as claimed.
- **`menu.html`.** §4.5 applied by line number: the scripts parse, and none of `warmArchives`,
  `getArchiveIndex`, `__archive*`, `archiveSearch`, `renderArchiveSection`, `loadScriptOnce`,
  `stillCurrent`, `applyArchiveUI`, `probeArchive`, `ic-globe` is left.
- **Static page checks.** `tools/pagetest/check_pages.py` 54/0 and `links_test.mjs` 40/0 with
  `archive.html` gone (57 at baseline: three checks were on `archive.html`).
- **PSRAM, tasks, queues, routes** (B5 and my reading of `NomadZimServe.h:811-873`): as stated.
- **Lock.** B3.
- **Compile.** The guide could not build. Guide 13 did (its trial A deleted `.ino:6562` and
  `:8793-8795` and built), which supports F1.

### Misses

1. **BLOCKER. On a card that still has the old interface, Archive keeps working after the
   firmware update, and the hide switch stops covering it.** `archive.html` does not need any of
   the routes the guide removes. It lists archives from the PC-built index
   (`archive.html:456-461`: `new NomadZim.NomadArchiveIndex('/Archive/.nomad-zim')`), reads that
   index and the ZIM parts through `/media?file=` (`assets/nomad-zim.js:859-861`, `:1177`), and
   when `/api/zimserve` does not answer JSON it falls back to the reader that runs on the phone
   (`archive.html:2127-2132`: "Firmware without iso gets the script-less reader"). `/media` is
   kept. So after F1-F4 a card holding `archive.html`, `assets/nomad-zim.js`, `fzstd.min.js`,
   `xzwasm.min.js` and `/Archive/*.zim` still opens articles at `http://<unit>/archive.html`.
   F4 also removes `{ "/archive.html", "archive" }` from `pageIndexForFile`
   (`JcorpNomadProject.ino:2530`), so `sendSdFile` no longer answers "turned off"
   (`.ino:6463-6464`). The template hides Archive (`SD_Card_Template/.system-ui.json`), so on a
   default unit the page goes from "turned off" before the update to a working reader after it.
   The interface update that deletes the page is a separate step the admin runs by hand (guide 14
   §1.1, §2.6: "permanent for admins who never do").
   §6 says "`/archive.html` and dotted `/zimview/` paths … get the missing-file answer" and §7 says
   "The firmware stops reading them". Both are true only once the file is off the card. Should be
   in §4.1 F4, §6 and §7, with a required fix (see What the author must fix 1).
2. **MAJOR. The old home page keeps offering Archive.** With the v1.0.x `menu.html` still on the
   card: (a) F3 drops the `"archive"` key from `/api/menu`; `probeMenu()` turns a missing key into
   `null` (`menu.html:1474`) and `fold()` keeps the phone's cached `archive:true`
   (`menu.html:1507-1511`), so the tile stays; (b) focusing the search box calls `warmArchives()`
   (`:308-309`), which loads `/assets/nomad-zim.js` and the index and then calls
   `applyArchiveUI(true)` (`:356`), which shows the tile whatever `/api/menu` said; (c)
   `performSearch` lists "From Archive" hits (`:1294-1311`) whose links, `/archive?a=…`, now land
   on `index.html`. Guide 14 §2.6 requires `/api/menu` to keep the key and answer `false`; that
   fixes (a), not (b) or (c), which need the page and `nomad-zim.js` to be unreachable. §7 has no
   "new firmware, old interface" case at all.
3. **MINOR. A per-page download block stops applying.** `admin.js:1641` lets the admin turn
   downloads off for Archive; the firmware enforces it by page key (`.ino:2504`, `:3510`). Once
   `"archive"` leaves `kMenuPages`, `pageBitForPath("/Archive/x.zim")` is 0 and
   `/media?file=/Archive/x.zim&download` is no longer refused. §5 says only that unknown `dlOff`
   names "are dropped on the next save". (The bytes were always readable by range, so this is a
   wording gap, not an exposure.)
4. **MINOR. Two more lines that name the template assets.** `tools/card-tools/check-zip.sh:2-3`
   ("and the card template's assets") and `tools/card-tools/dev/cardzip.py:242`
   ("does not match tools/card-tools/ and SD_Card_Template/assets:") stay false after §4.8.
   Guide 15 §4.10-4.11 edits both.
5. **MINOR. A third stale screenshot.** `tools/card-tools/docs/screens/10-add-media-pick-folder.png`
   shows "ZIM archives and maps have their own menu items" (viewed), the text §4.8 rewrites at
   `add_media.py:405`.
6. **MINOR. Residue when guide 01 has also landed.** `add_media.py:29` `import json` is unused
   once `_check_maps` and `_check_archive` are both gone (pyflakes, combined trial), `_ELSEWHERE`
   is an empty dict with a dead branch (`:386-396`), and `.ino:4277` `isDir` is unused in
   `menuDirHas`. Each guide says the other "may delete the whole loop"; neither writes the end state.
7. **MINOR. An interrupted "Speed up archives" job can no longer be finished.**
   `zim_prepare.py:563-570,794` resumes from `/Archive/.nomad-zim/remap-pending.json`; a
   `.preparing-<name>` file may be left in `/Archive` (`:755`, `:862`). §1 names the journal, §7
   does not say that the new tools cannot resume it. One release-note line.

### Errors

1. **MINOR (the conclusion holds).** The service worker reason: see B5. §7's "only on the online
   demo or on firmware without `"iso":1`" (`02-archive-zim.md:781`) and summary point 4 should say
   "only on the online demo, and only on a secure origin".
2. **MINOR.** §4.8 `dev/cardzip.py`: "delete now-unused `import json` (`:33`) and `ASSETS = ...`
   (`:46`)". `:33` is `import calendar` and `:46` is `TOOLS = os.path.dirname(HERE)`. The right
   lines are `:36` and `:49` (guide 15 has them). An implementer deleting by number breaks the tool.
3. **MINOR.** §13: "10 ZIM-related entries" in the zip. There are 11 (`zim/` and its **four**
   files, three `.py`, three screenshots): the rebuilt zip has 61 entries, 72 − 11.
4. **MINOR.** §3.2: "`/api/maps-list` … still used by `menu.html:428`". The call is
   `menu.html:412`; `:428` is inside `probeTranslate`.
5. **MINOR.** F1: "`g_safeDeep` stays (`:2893`, `NomadSupport.h:175`, `:5690`, `:7068`, `:8827`)":
   the three numbers after `NomadSupport.h:175` are `.ino` lines (that header has 404 lines).

### Unsafe edits

1. **BLOCKER (order of work, a test suite breaks between two steps).** §11 step 4 deletes
   `SD_Card_Template/assets/nomad-zim.js` and `fzstd.min.js`; step 5 edits `dev/cardzip.py`. In
   between, `cardzip.py:118` raises `FileNotFoundError` and `tools/card-tools/run.sh` fails (B2,
   reproduced). CI runs that script on every push (`.github/workflows/firmware.yml:82`). Move the
   `cardzip.py` edit and the zip rebuild into step 4, or before it, and say why, as guide 15 does.
2. **MAJOR. F5 (`.ino:3619-3622`, `:3680-3692`) removes the two rules that protect film streams
   from the phone-side ZIM reader while that reader can still run** (Misses 1). The single-handle
   rule exists because the reader opens many ranged reads on one big file; without it they compete
   for `MAX_CONCURRENT_STREAMS` handles (`.ino:3694`). Either make `archive.html` unreachable in
   the same firmware (then F5 is safe), or keep the two blocks for one release.
3. **MAJOR. F3 (`.ino:4310`): removing the `"archive"` key.** See Misses 2(a). Keep the key,
   constant `false`.
4. **MINOR. §4.9** adds six lines to `tools/ui-removed.txt`. That is right and consistent with
   guide 14. Guide 01 lists only 2 of its 803 paths, so the two guides apply different rules to
   the same file.
5. F2, F4 (apart from the above), F6, F7, §4.2, §4.3 and §4.4 read correctly against the code. The
   new `NomadGuardWeb.h:149` body (`return true;`) is right: `handleRequest` (`:168-175`) answers
   every preflight with 204 and `Allow`, plus the Play on TV hook.

### Weak proofs

All nine commands print something today (16 / 92 / 3 / 489 / 26 / 168 / 4,248 / 11 / 80 lines).
- **The `src/(xz|zstd)|zstd\.h|…` grep can never print nothing**: it searches `.` and excludes only
  `docs/security-fixes`, so it matches these guides (`docs/media-only-cleanup/sections/02-archive-zim.md`
  alone has 24 matching lines). Add `':!docs/media-only-cleanup'`.
- **The `/Archive|\.zim\b` grep** lists two exceptions. `tools/card-tools/build_index.py:33` cannot
  match (it is `"Archive"` with no slash), and `JcorpNomadProject.ino:8358`
  ("indexing skips the path (/Archive, /config, dot folders)") does match and is not listed
  (decision D1 keeps it).
- **Nothing proves the feature is unreachable.** Every proof is about the repository. Add a device
  check for the case in Misses 1: on a card that still has `archive.html`,
  `curl -si http://<ip>/archive.html` must not return the page.
- **Nothing proves the order.** Add: after the template step, `bash tools/card-tools/check-zip.sh`
  passes.
- The device check "`/api/zimserve` and `/api/archive-list` do not answer JSON (they get the index
  page)" records the behaviour guide 14 §2.6 wants changed (a JSON 404 for unknown `/api/*`).

### Contradictions with other guides

| Subject | Guide 02 | Others |
|---|---|---|
| `usage.json` | keyed object, **new key `"pv":2`** | 01, 04, 06, 08: `"v":2`; 07: no marker; 05, 11: positional array kept; 13: `forFile ? 2 : 1` (B7) |
| `/api/menu` `"archive"` key | delete (`.ino:4310`) | 14, 11: keep, constant `false`; 12: remove the route |
| Order: template assets vs `cardzip.py` | assets first (§11 steps 4, 5) | 15: `cardzip.py` first or same commit |
| `cardzip.py` line numbers | `import json` `:33`, `ASSETS` `:46` | 15: `:36`, `:49` (correct) |
| `nomad_common.py` `Progress.plan/.step` (`:101-108`) | reword the comment, keep the methods "(`translate_packs.py` still uses them)" | 15: delete both; 07: silent. They are dead once 07 lands. |
| Status kind `SK_ARCHIVE` | optional module S | 07: required; 09: required, all kinds at once |
| Screenshots `02`, `20` | "REGENERATE (or accept stale)" | 01: keep; 15: delete; 16: retake or delete |
| `add_media.py:353-354`, `:405`; `media_types.py:25-26` | rewrite to name Maps only | 01: rewrite to name Archive only; 15: a third text and a new `_check_retired` |
| `.ino:876` `/Archive` index skip | keep (decision D1) | 15, 11 (E-I6): keep. Consistent. |

### Citation check

Seed 20261129, 52 citations sampled from 260 distinct ones (30, then 22 more because 13 of the
first 30 were search-log "read" ranges). 33 real claims opened: **0 wrong**. Two of the 52 were
bare `:NNNN` numbers attached to the wrong file by the guide's own notation (Errors 5 is one).
The wrong numbers under Errors 2 to 4 were found by reading the edits, outside the sample.

### What the author must fix

1. Make `archive.html` unreachable from the first firmware that drops the ZIM server, whether or
   not the card has been updated: keep a table of retired page files in `sendSdFile` or
   `onNotFound` (`/archive.html`, and with guides 01 and 07 `/maps.html`, `/maps-basic.html`,
   `/translate.html`) that answers 404 or a redirect to `/menu`, one design for guides 01 to 08.
   Rewrite §6 and §7 to describe the un-updated card honestly.
2. Reorder §11 so the `cardzip.py` edit lands with or before the asset deletion.
3. Keep `"archive":false` in `/api/menu` (or guide 14's constant), and add the old-home-page case.
4. Tie F5 to fix 1, or defer it one release.
5. Agree one `usage.json` format (B7); drop `"pv"`.
6. Correct the service worker reason, the `cardzip.py` line numbers, the zip count and `menu.html:428`.
7. Add `check-zip.sh:2-3`, `cardzip.py:242`, `10-add-media-pick-folder.png`, the `dlOff` note and
   the interrupted-job note.
8. Fix the two greps and add the device and order proofs.

Counts (each defect once): BLOCKER 2 (Archive reachable and working on un-updated cards; the §11
order). MAJOR 3 (the old home page keeps offering Archive, which includes the `/api/menu` key;
F5; the `usage.json` format). MINOR 19: Misses 5, Errors 5, Unsafe edits 1, Weak proofs 5,
Contradictions 3 (those not already counted: `plan/step`, status kind, screenshots and shared text).

---

## sections/07-translate.md

Verdict: **FAIL**

One defect makes it a fail, and it is the same one as guide 02's: the translator needs nothing
from the firmware that the guide removes, so on a card that has not taken the interface update it
keeps working after the firmware update, and the admin's hide switch stops covering it. Everything
else in the guide is careful. It is the only one of the four that corrects the brief on what the
feature actually is (transformers.js and ONNX, not Bergamot), and its field table is the most
complete.

What I checked and found right:
- **Every translator mention in the repository is in the guide.** My own grep for
  `Translat|xlate|/Translate|translate_|nomad_xlate|language pack|opus|onnx|huggingface|unpkg|xenova`
  outside the eight deleted files, the dated records and vendored bundles gives README, INSTALL,
  `admin.js:1635,2693`, `menu.html:92,249,425,1429,1435`, the six `.ino` lines, `NomadGuard.h:373`,
  `NomadStatus.cpp:68,84,178`, the icon block, `todo*.md`, the card-tools README, `nomad-tools.py`,
  `nomad_common.py:379`, `guardtest.cpp:215-216`, all listed, plus one comment (Misses 4).
- **Sizes.** `translate_pins.json`: 35 models, 3 runtime files (20,135,840 bytes), models total
  4,070,997,899 bytes (3.79 GiB), average 116 MB. The "3.8 GB" and "115 MB each way" are right.
- **Browser storage.** IndexedDB `nomad-xlate` version 1 with stores `chunks` and `meta`
  (`assets/nomad-xlate.js:34-47`); `localStorage` keys `nomad_xlate_pair`, `_autospeak`,
  `_conversation` (last 80 lines, `translate.html:873`), `_mode`. No Cache Storage, no service
  worker, no `navigator.storage`. The proposed cleanup names all five.
- **No pip requirement is translator-only** (ast pass; B3).
- **Card tools.** Five files deleted and `nomad-tools.py:29,75-77` removed: 19 unit tests OK, zip
  69 entries, as claimed.
- **`menu.html`.** §4.8 applied by line number: parses, no `probeTranslate` or `ic-lang` left.
- **`guardtest`.** With `:215-216` deleted (on top of guide 02's edits): 338 passed, 0 failed. The
  suggested replacement `T(guest("/Movies/x.wasm") == NW_ADMIN)` passes.
- **Icon regeneration** (risk Q3). Inkscape 1.2.2 reproduces the committed file byte for byte, and
  with `k-translate.svg` deleted the diff is a pure deletion at lines 2118-2144. No hand edit needed.

### Misses

1. **BLOCKER. On a card that still has the old interface, Translate keeps working after the
   firmware update, and the hide switch stops covering it.** `translate.html` calls no `/api/`
   route. It reads `/Translate/manifest.json` as a plain file (`translate.html:392`), fetches the
   models through `/media?file=` (`assets/nomad-xlate.js:6-10`) and imports
   `/Translate/runtime/transformers.min.js` from the card (`translate.html:272`). `/media` and
   plain file serving are kept. §4.9 step 2 removes `{ "/translate.html", "translate" }` from
   `pageIndexForFile` (`JcorpNomadProject.ino:2530`), so `sendSdFile` stops answering "turned off"
   (`.ino:6463-6464`); no page enforces the switch itself (`isPageHidden` exists only in
   `menu.html`). The template hides Translate (`SD_Card_Template/.system-ui.json`). So a unit whose
   owner installed packs and later hid the page, or never showed it, serves a working translator at
   `http://<unit>/translate.html` from the firmware update until the admin runs the interface
   update. §6.1 notes that the file "is served as a plain file by `onNotFound`" and stops there;
   the §7 table has no row for it. Needs a required retired-page rule (the one guide 01 calls
   optional), in §4.9, §6.1 and §7.
2. **MINOR. Dead helpers left in `nomad_common.py`.** `Progress.plan()` and `.step()`
   (`nomad_common.py:101-108`) are called only by `translate_packs.py:391,606,609`. The inventory
   keeps `Progress` as shared and does not say these two methods (and the "sd/archives.py"
   sentence in the docstring, `:83-84`) die with the translator. Guide 15 §4.2 deletes them.
3. **MINOR. An UNVERIFIED item the code answers.** "Whether the admin file browser deletes a
   non-empty folder": it does. `handleDelete` queues the path and the worker calls
   `deleteRecursive` for a directory (`JcorpNomadProject.ino:4804`), which walks the tree without
   recursion, 40 levels deep at most, giving the card lock back every 8 files (`:2690-2734`). The
   release note can say "delete `/Translate` in the admin file browser" without a caveat.
4. **MINOR.** `tools/card-tools/assets/route-app.html:285` says "Same rule nomad-zim.js and
   nomad-xlate.js follow." The file goes with guide 01, but §3.1 and §13 both state that a grep for
   `nomad-xlate` "hits nothing else", and proof 2 of §10 hits it if guide 01 has not landed.

### Errors

1. **MAJOR.** §7, row "older menu.html with new firmware": "`/api/menu` lacks `translate` ->
   `null` -> treated unknown … tile stays hidden | harmless". It stays hidden only on a phone with
   no cached state. `fold()` writes `false` only `if (!(k in st))` (`menu.html:1511`); a phone whose
   `nomadMenuTiles.v1` holds `translate:true` (every phone that has seen the tile) keeps it, and
   `applyTileStates` shows it (`:1423`, `:1429`). The tile then opens `/translate`, which lands on
   `index.html`, while the page itself still works at `/translate.html` (Misses 1).
2. **MINOR.** §3.1/§13 "hits nothing else": see Misses 4.
3. **MINOR.** §4.12 cites `icongen.py:30` for "Needs Inkscape". `:30` is `def render(...)`; the
   `inkscape` call is `:32`.

### Unsafe edits

1. **BLOCKER. §4.9 step 2** (`.ino:2530`), as written, is what lifts the hide switch (Misses 1).
   Replace "remove the entry" with a rule that answers `/translate.html` with "turned off", 404 or
   a redirect from now on.
2. **MAJOR. §4.9 step 4** (`.ino:4313`): deleting the `"translate"` key (Errors 1). Keep it,
   constant `false`. That also lets `menuTranslatePacks()` go, as the guide wants.
3. **MAJOR. §4.14** gives no code and two outcomes ("map through the old 13-name list" or "drop
   array-form `pages` on load"), and no version marker. It cannot be implemented as written, and
   it differs from guides 01, 02, 05, 11 and 13 (B7).
4. **MINOR. The phone cleanup is "optional".** `nomad_xlate_conversation` holds what two people
   typed to each other, and about 115 MB per language direction sits in IndexedDB on each visitor's
   phone with no page left to clear it. Six lines in `menu.html` remove both. Recommend it as a
   default step, not a question, and say it must ship for at least one release.
5. §4.1-4.8, §4.10-4.13, §4.15-4.17 read correctly against the code. `preview.cpp:84-85` after the
   edit keeps `segN` and the indexes consistent.

### Weak proofs

Today: files 9 lines, identifiers 75, paths 71, "translation" 34, hosts 208, zip 3; the
`ui-removed.txt` check prints 0 lines and should print 2 after.
- **`test ! -e SD_Card_Template/Translate && echo ok` prints `ok` today.** The folder never
  existed. It proves nothing.
- **Nothing proves the page is unreachable.** Add a device check on a card that still has
  `translate.html` and `/Translate`: `curl -si http://<unit>/translate.html` must not return the page.
- The identifier grep has one unlisted hit while guide 01 is not applied
  (`tools/card-tools/assets/route-app.html:285`).
- "`grep -c 'nomad_icon_k_'` … one fewer pair than before": give the number.
- Nothing checks `/config/usage.json`, the guide's own "biggest risk".

### Contradictions with other guides

| Subject | Guide 07 | Others |
|---|---|---|
| `usage.json` | keyed object, no marker, "or drop the counts" | 01: `v:2`; 02: `pv:2`; 05, 11: array kept; 13: `forFile ? 2 : 1` |
| `/api/menu` `"translate"` key | delete (`.ino:4313`) | 14, 11: keep, constant `false`; 12: remove the route |
| Status kind | required edits (§4.10-4.12, §4.15), one kind | 01, 02: optional "module S"; 09: required, eight kinds, with a `static_assert` |
| `02-main-menu.png` | EDIT (re-capture) | 01: keep stale; 02: regenerate or accept; 15: delete; 16: retake or delete |
| What `translate_packs.py` uses from `nomad_common` | `Progress, banner, c, choose_card, hidden_page_note, human` (correct) | 15 §4.2 says it "uses `card_path` and `PACK_` names" (wrong: `translate_packs.py:293` defines its own `card_paths()`, `:168` its own `PACK_ORDER`) |
| `nomad-icons.js` `'swap'` | "delete only after guide 01" | 01: "guide 07's decision". Nobody deletes it. |
| `tools/ui-removed.txt` | both removed paths listed | 02, 14: same rule; 01: 2 of 803 |
| Card-tools README numbering | "Format a card" becomes 15 | 01: 11; 02: 14; 15: 7. Each says "renumber once at the end". |

### Citation check

Seed 20261129, 34 citations sampled from 179 distinct ones. 6 were search-log "read" ranges; 28
real claims opened: **0 wrong**, 1 two lines off (`icongen.py:30`, Errors 3).

### What the author must fix

1. Replace §4.9 step 2 with a retired-page rule for `/translate.html`, required, shared with
   guides 01 to 08, and describe the un-updated card in §6.1 and §7.
2. Keep `"translate":false` in `/api/menu`; correct the "tile stays hidden" row.
3. Replace §4.14 with the one agreed `usage.json` diff (B7).
4. Make the phone cleanup a default step.
5. Note `Progress.plan/.step`; resolve the file-browser UNVERIFIED item; fix "hits nothing else".
6. Drop the `test ! -e` proof; add the reachability proof and the icon count.

Counts (each defect once): BLOCKER 1 (Translate reachable and working on un-updated cards; Misses 1
= Unsafe edits 1). MAJOR 2 (the "tile stays hidden" error together with the `/api/menu` key;
§4.14 cannot be implemented as written and disagrees with the other guides). MINOR 15: Misses 3,
Errors 2, Unsafe edits 1, Weak proofs 5, Contradictions 4 (status kind, screenshot, `'swap'`,
README numbering).

---
