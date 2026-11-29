# 15 The card tools: removal guide

Baseline commit `ecaa43cd209c3cfedd163482529b4a0f952d3acd`, 2026-11-29. Every `path:line` is at that commit.

- **What goes:** of the 77 tracked files in `tools/card-tools/`, 47 are deleted (20 Python modules, 4 map assets, the ZIM indexer, the translation pins and their maintainer script, 5 tests, 15 screenshots). 17 are edited, 13 stay as they are, and 1 test is added. The menu goes from 16 jobs to 7. The shipped zip goes from 72 entries (2,532,998 bytes) to 26 entries (about 0.28 MB).
- **What stays:** Add media, Check the card, Pictures, Fix videos, Subtitles, Rebuild the media index and Format a card. After the change they make no network calls, and the only third-party package left is Pillow.
- **Proof it works:** I applied every edit in this guide to a private copy, then rebuilt the zip, ran `check-zip.sh`, ran `run.sh`, ran pyflakes, and ran the tools against a fake card. Results are in Appendix E. The edit script is Appendix C.
- **Biggest risk:** `dev/cardzip.py:58` copies `SD_Card_Template/assets/nomad-zim.js` and `fzstd.min.js` into the zip on every build and check. When guide 02 deletes those assets, `check-zip.sh`, `run.sh` and CI crash unless the `cardzip.py` edit (4.10) is already in, or lands in the same commit.
- **Second risk:** `build_index.py` must list exactly the buckets the firmware's `indexWorkerTask` lists (`JcorpNomadProject.ino:5851`). Change the two together. The new test enforces this (section 8).

---

## 1. What this feature is

Travel Card Tools is a set of Python scripts a person runs on a PC (Windows, Linux, and macOS untested) to fill and check a Travel microSD card. To start it, a person double-clicks `START-Windows.bat` or runs `./start-linux.sh`. Either launcher makes a `.venv` beside the tools on first run, installs `requirements.lock` with `pip --require-hashes`, then runs `nomad-tools.py`. That script asks for a card once (`nomad_common.choose_card`, which uses `cards.list_cards`) and then shows the menu (`nomad-tools.py:32-81`). Every tool also runs on its own from the command line.

How the tools ship:
- The source is `tools/card-tools/`.
- `build-zip.sh` (which calls `dev/cardzip.py build`) writes `SD_Card_Template/Travel-Card-Tools.zip` with fixed bytes for fixed input.
- `check-zip.sh` (`cardzip.py check`) runs in CI through `run.sh`, called from `.github/workflows/firmware.yml:82`. It fails unless the committed zip matches the folder.
- The zip sits in the card template's root, so it is copied onto every card.
- It is a root file with an extension, so `tools/ui-manifest.py:75-82` (`interface_path`) also puts it in every signed interface update. Cards in the field get the new, smaller zip with the next interface update. No `ui-removed.txt` entry is needed, because the path stays the same.

What the tools write on a card:

| Writer | Writes |
|---|---|
| `build_index.py` | `/.system-index/*.ndjson`, a byte-for-byte mirror of the firmware's indexer |
| `pictures.py` | `/Gallery/.previews/`; `Name.jpg` stills; covers shrunk in place; and, before this change, `Book.jpg` covers and `/Books/.nomad-no-cover.json` |
| `subtitles.py` | `.srt` files and `.thumbs.vtt` seek previews |
| `fix_videos.py` | Rewrites videos in place |
| `add_media.py` | Copies files into a section folder |
| Removed tools | `/Maps/...`, `/Archive/.nomad-zim/...`, `/Translate/...`, compressed `/Games/*.gz` |

`format_card.py` formats a whole disk as exFAT, labelled `Travel`. It creates **no folders**. A card gets its folders from the person copying `SD_Card_Template/`, so the folder list comes from the template, and guides 01 to 08 shrink the template. There is no hard-coded folder list to edit (`format_card.py:121-202`, read in full).

## 2. Inventory

Every tracked file in `tools/card-tools/` (`git ls-files tools/card-tools`: 77 files), plus one new file. "Zip" means the file ships in `Travel-Card-Tools.zip` (all files except `dev/`, `tests/`, `.gitignore`, `build-zip.sh`, `check-zip.sh` and `run.sh`, per `dev/cardzip.py:53-54`).

| Path (under `tools/card-tools/`) | Action | What | Evidence |
|---|---|---|---|
| `.gitignore` | UNCHANGED | `.venv/` | read in full (3 lines) |
| `LICENSE` | UNCHANGED | GPL-3.0 text, in the zip | standard text; `README.md:379` links it |
| `README.md` | EDIT | the tools' manual, in the zip | read in full; 4.14 |
| `START-Windows.bat` | UNCHANGED | Windows launcher, installs from the lock | read in full; no section names; `test_requirements_lock.py:73-80` checks it |
| `add_media.py` | EDIT | Add media, Check the card | read in full; 4.4 |
| `assets/map-buckets.json` | DELETE | map area list | read only by `map_buckets.py:32` (Appendix B) |
| `assets/map-coverage.json` | DELETE | map coverage | read only by `map_buckets.py:33` |
| `assets/map-sizes.bin.z` | DELETE | 1.18 MB map size table | read only by `map_sizes.py:26` |
| `assets/route-app.html` | DELETE | routing page template | read only by `nomad_route.py:38` |
| `build-zip.sh` | EDIT | comment names the ZIM assets | read in full; 4.11 |
| `build_index.py` | EDIT | PC index builder | read in full; 4.5 (tied to the firmware) |
| `build_map_pack.py` | DELETE | Maps | imported by nobody (Appendix B) |
| `cards.py` | UNCHANGED | card discovery; signature is `index.html`, `menu.html`, `Movies`, `Shows` (`cards.py:27-28`), all kept | read lines 1-60, grep of the rest |
| `check-zip.sh` | EDIT | comment names the template assets | read in full; 4.11 |
| `dev/cardzip.py` | EDIT | zip builder and checker: drop the copied-in ZIM reader | read in full; 4.10 |
| `dev/pin_translate.py` | DELETE | Translate pin maintainer script | imports only `translate_packs` |
| `docs/screens/01-start-pick-card.png` | UNCHANGED | card picker | `README.md:23` |
| `docs/screens/02-main-menu.png` | DELETE | shows all 16 jobs | viewed: lists ZIM, games, map and translation jobs |
| `docs/screens/10-add-media-pick-folder.png` | DELETE | shows the 9-folder list (Books, Games, Cookbook, Workshop, Files) and "ZIM archives and maps have their own menu items" | viewed |
| `docs/screens/11-add-media-shows.png` | UNCHANGED | Shows wrap prompt | viewed: Shows only |
| `docs/screens/20-check-card-fresh.png` | DELETE | Check the card with /Books, /Games, /Cookbook, /Workshop, /Files, /Maps, /Archive rows | viewed |
| `docs/screens/30-zim-add.png` | DELETE | ZIM | `README.md:80` |
| `docs/screens/31-zim-add-search-index.png` | DELETE | ZIM | `README.md:82` |
| `docs/screens/32-zim-speed-up.png` | DELETE | ZIM | `README.md:95` |
| `docs/screens/40-pictures.png` | DELETE | shows "Covers for books" and "Shrink recipe photos" | viewed |
| `docs/screens/50-fix-videos.png` | UNCHANGED | Fix videos | `README.md:134` |
| `docs/screens/52-subtitles.png` | UNCHANGED | Subtitles | `README.md:148` |
| `docs/screens/60-speed-up-games.png` | DELETE | Games | `README.md:156` |
| `docs/screens/61-rebuild-index.png` | DELETE | shows /Books, /Files, /Games, /Cookbook, /Workshop buckets | viewed |
| `docs/screens/71-map-tiles-download.png` | DELETE | Maps | `README.md:198` |
| `docs/screens/73-map-sizes-sets.png` | DELETE | Maps | `README.md:219` |
| `docs/screens/76-shrink-map-tiles.png` | DELETE | Maps | `README.md:224` |
| `docs/screens/79-build-maps-what-it-gets.png` | DELETE | Maps | `README.md:211` |
| `docs/screens/80-build-maps-run.png` | DELETE | Maps | `README.md:213` |
| `docs/screens/86-translation-download.png` | DELETE | Translate | `README.md:241` |
| `docs/screens/90-format-card.png` | UNCHANGED | Format a card | `README.md:252` |
| `fix_videos.py` | EDIT (conditional) | `CARD_FOLDERS` names `Files` | `fix_videos.py:43`; 4.8 |
| `format_card.py` | EDIT | comments say "map region", "map tiles" | read in full; 4.9 |
| `games_prepare.py` | DELETE | Speed up games | imported only by `nomad-tools.py:22` |
| `import_zim.py` | DELETE | Add ZIM archives | imported only by `nomad-tools.py:17` |
| `map_buckets.py` | DELETE | Maps | `nomad-tools.py:24`, `nomad_route.py:32` (deleted) |
| `map_build.py` | DELETE | Maps | `nomad-tools.py:27`, `tests/test_map_packs.py:22` (deleted) |
| `map_catalog.py` | DELETE | Maps | `map_build.py:34` (deleted) |
| `map_packs.py` | DELETE | Maps | `nomad-tools.py:26`, `test_map_packs.py:19`, `tools/updatecfg/check.sh:137` (4.17) |
| `map_sizes.py` | DELETE | Maps | `map_build.py:35` |
| `map_tiles.py` | DELETE | Maps | `nomad-tools.py:25`, `nomad_route.py:33` |
| `media_types.py` | EDIT | section rules: cut to the four | read in full; 4.3 |
| `mp4_rechunk.py` | UNCHANGED | MP4 re-lay for Fix videos | grep: no section names; only `fix_videos.py:37` imports it |
| `nomad-tools.py` | EDIT | the menu | read in full; 4.1 |
| `nomad_common.py` | EDIT | shared helpers: drop map-only code | read in full; 4.2 |
| `nomad_route.py` | DELETE | Maps routing | imported by nobody |
| `optimize_images.py` | EDIT | old shim for "Shrink covers" | read in full; 4.7 |
| `optimize_tiles.py` | DELETE | Shrink map tiles | `nomad-tools.py:28`, `nomad_route.py:34` |
| `osm_extras.py` | DELETE | Maps | `map_build.py:301`, `route_pack.py:559`, launched by `map_catalog.py:371` |
| `osm_graph.py` | DELETE | Maps | `nomad_route`, `osm_pbf`, `route_pack`, `route_tiles` |
| `osm_pbf.py` | DELETE | Maps | `nomad_route.py:162`, `route_pack.py:61` |
| `pictures.py` | EDIT | Pictures: drop book covers and recipe photos | read in full; 4.6 |
| `pmtiles_extract.py` | DELETE | Maps | `build_map_pack`, `map_build`, `map_catalog`, `map_sizes` |
| `requirements.lock` | EDIT (regenerate) | hash-pinned lock | 4.12 |
| `requirements.txt` | EDIT | Pillow only | read in full; 4.12 |
| `route_pack.py` | DELETE | Maps | `build_map_pack.py:35`, `map_build.py:288`, `map_catalog.py:515`, launched by `map_catalog.py:383` |
| `route_tiles.py` | DELETE | Maps | `nomad_route.py:36`, `osm_pbf.py:299` |
| `run.sh` | EDIT | CI entry: drop the node step | read in full; 4.11 |
| `start-linux.sh` | UNCHANGED | Linux launcher | read in full; no section names |
| `subtitles.py` | UNCHANGED | Subtitles: Movies and Shows only (`subtitles.py:42`) | read lines 1-60, grep of the rest; uses `pictures._duration`, `pictures.Image`, which stay |
| `tests/_tools.py` | EDIT | drop `stub_pmtiles`, `snapshot` | read in full; 4.13 |
| `tests/indexer_test.js` | DELETE | ZIM indexer test | runs `zim/zim_indexer.js` |
| `tests/test_card_path.py` | DELETE | tests `nomad_common.card_path` (map-pack path rules) | read lines 1-40 plus the test list; 4.2 removes `card_path` |
| `tests/test_map_packs.py` | DELETE | Maps | imports `map_packs`, `map_build` |
| `tests/test_requirements_lock.py` | UNCHANGED | lock rules | read in full; passes with the Pillow-only lock (Appendix E) |
| `tests/test_translate_pins.py` | DELETE | Translate | imports `translate_packs` |
| `tests/zimfixture.js` | DELETE | ZIM test writer | used only by `indexer_test.js:14`; repo-wide grep finds no other user |
| `translate_packs.py` | DELETE | Translation languages | `nomad-tools.py:29`, `pin_translate.py:41`, `test_translate_pins.py:17` |
| `translate_pins.json` | DELETE | Translate pins | read by `translate_packs.py` and `pin_translate.py` only |
| `zim/zim_indexer.js` | DELETE | ZIM search builder | run by `zim_engine.py:33,60` only |
| `zim_engine.py` | DELETE | ZIM | `import_zim.py:27`, `zim_prepare.py:43` |
| `zim_prepare.py` | DELETE | Speed up archives | `nomad-tools.py:18`, `zim_engine.py:175` |
| `tests/test_media_sections.py` | ADD | keeps the tools at four sections, matching the pages and the firmware | Appendix D |

**Counts:** 47 DELETE, 17 EDIT (one, `fix_videos.py`, conditional on guide 06), 13 UNCHANGED, 1 ADD. After the change, 31 files are tracked here.

Outside the folder, for this guide:

| Path | Action | What |
|---|---|---|
| `SD_Card_Template/Travel-Card-Tools.zip` | REGENERATE | `tools/card-tools/build-zip.sh` (section 3) |
| `tools/updatecfg/check.sh:136-144` | EDIT | dead `map_packs.py` check (4.17) |
| `README.md:184, 277, 281, 286, 295-305, 309-313` | EDIT | section 9 |
| `docs/INSTALL.md:146, 651-652, 700, 714-721, 826, 881, 911` | EDIT | section 9 |
| `todo.md:83, 144-158, 160-175` | EDIT | section 9 |
| `.github/workflows/firmware.yml:82` | KEEP | still runs `tools/card-tools/run.sh`, which still exists |
| `tools/handbrake/*` (3 files) | KEEP | video presets; grep for map, book, game, archive, zim and translat finds nothing |

## 3. Whole files and folders to delete

All 47, with the proof that nothing kept needs each one. The proof comes from the `ast` import graph (Appendix A is the script, Appendix B its output): starting from the kept entry points `add_media, pictures, fix_videos, subtitles, build_index, format_card, optimize_images`, the script reaches only `add_media, build_index, cards, fix_videos, format_card, media_types, mp4_rechunk, nomad_common, optimize_images, pictures, subtitles`. Every module below is outside that set. The graph counts imports inside functions, `__import__`/`importlib` calls (only `pictures.py:450,460`, for `pymupdf`/`fitz`), and string mentions of sibling filenames (subprocess launches: only `map_catalog.py:371,383`, which launch `osm_extras.py` and `route_pack.py`, both deleted).

```
git rm -r tools/card-tools/assets tools/card-tools/zim
git rm tools/card-tools/{build_map_pack,games_prepare,import_zim,map_buckets,map_build,map_catalog,map_packs,map_sizes,map_tiles,nomad_route,optimize_tiles,osm_extras,osm_graph,osm_pbf,pmtiles_extract,route_pack,route_tiles,translate_packs,zim_engine,zim_prepare}.py
git rm tools/card-tools/dev/pin_translate.py tools/card-tools/translate_pins.json
git rm tools/card-tools/tests/{test_card_path.py,test_map_packs.py,test_translate_pins.py,indexer_test.js,zimfixture.js}
git rm tools/card-tools/docs/screens/{02-main-menu,10-add-media-pick-folder,20-check-card-fresh,30-zim-add,31-zim-add-search-index,32-zim-speed-up,40-pictures,60-speed-up-games,61-rebuild-index,71-map-tiles-download,73-map-sizes-sets,76-shrink-map-tiles,79-build-maps-what-it-gets,80-build-maps-run,86-translation-download}.png
```

| Group | Files | Bytes (from `wc -c`) | Kept files checked |
|---|---|---|---|
| `assets/` | 4 | 1,280,868 | none of the kept modules opens them (string search in Appendix B: only `map_buckets`, `map_sizes`, `nomad_route`) |
| `zim/` | 1 | 30,611 | only `zim_engine.py` names it; `dev/cardzip.py` names `zim/` paths, but only in the code 4.10 removes |
| 20 Python modules | 20 | about 393 KB | Appendix B reverse table: each importer is itself deleted, or is `nomad-tools.py` (edited in 4.1) |
| Translate data | 2 | 42,379 | `translate_packs.py`, `pin_translate.py`, `test_translate_pins.py`, all deleted |
| tests | 5 | 38,201 | `run.sh:9` runs `indexer_test.js` (removed in 4.11); `unittest discover` finds the rest by name |
| screenshots | 15 | about 870 KB | linked only from `tools/card-tools/README.md` (4.14 removes the links); repo-wide grep finds no other use |

Repo-wide reverse search: I searched for each deleted basename everywhere outside `tools/card-tools/`. The hits are all in files other guides delete, or in historical docs:
- `SD_Card_Template/assets/maps/nomad-maps.js` and `nomad-route.js` (guide 01)
- `SD_Card_Template/assets/nomad-zim.js`, `firmware/JcorpNomadProject/NomadZimCore.h`, `tools/zimtest/zimtest.cpp` (guide 02)
- `docs/security-fixes/6.2-*.md`, `6.4-*.md`, `README.md`, `U-*.md` (dated design records, section 9)
- `todo.md` and `todo-plan.md` (section 9)
- `tools/updatecfg/check.sh:137` (4.17)

## 4. Edits, file by file

Appendix C is a Python script that makes every edit below in an exact, testable way: each `sub(old, new)` must match once, and each `cut(start, end)` deletes from one line marker to the next. The implementer can run it on a fresh checkout (`python3 -I appendix_c.py tools/card-tools`) or follow the prose. Both give the tree tested in Appendix E. Line numbers are at the baseline.

Order of work: do the edits in 4.1 to 4.13 and the deletions in section 3 in one commit, then rebuild the zip (section 3 of "Order of work", section 11). Each Python edit removes a reference before the file it pointed to is deleted, so the tree imports cleanly at every step.

### 4.1 `nomad-tools.py` (menu)
- **Lines 16-30 (imports).** Keep `add_media`, `pictures`, `fix_videos`, `subtitles`, `build_index`, `format_card`. Delete `import_zim` (17), `zim_prepare` (18), `games_prepare` (22), `map_buckets` (24), `map_tiles` (25), `map_packs` (26), `map_build` (27), `optimize_tiles` (28) and `translate_packs` (29).
- **Line 34.** Change `"Copy films, shows, music, books, photos, games and more onto the card. ..."` to `"Copy films, shows, music and photos onto the card. It tells you first if anything won't show up."`.
- **Lines 39-44.** Delete the "Add ZIM archives" and "Speed up archives" entries.
- **Line 46.** Change `"Gallery previews, missing book covers, film stills and smaller covers. ..."` to `"Gallery previews, film stills and smaller covers. Asks before replacing anything."`.
- **Lines 54-56.** Delete "Speed up games".
- **Lines 60-77.** Delete "Download map packs", "Download map tiles", "Build map packs yourself", "Map areas and sizes", "Shrink map tiles" and "Translation languages".

The result is seven jobs, numbered 1 Add media, 2 Check the card, 3 Pictures, 4 Fix videos, 5 Subtitles, 6 Rebuild the media index, 7 Format a card. The docs that quote menu numbers change with them (section 9).

### 4.2 `nomad_common.py`
- **Lines 7-8 (docstring).** `"(plus Pillow for image work and Node for\nZIM work)"` becomes `"(plus Pillow for image work)"`. No kept tool needs Node any more.
- **Lines 14-15.** Delete `import re` and `import shutil`. They were used only by the code removed below.
- **Lines 83-85.** `Progress` docstring: delete the sentence about `.plan/.step` and "Nomad Manager's sd/archives.py".
- **Lines 101-108.** Delete `plan()` and `step()`. Only `translate_packs.py` called them (grep `\.plan(`/`\.step(`).
- **Lines 139-213.** Delete `CardFull` and `CardSpace`. Only `map_build.py` and `map_packs.py` used them.
- **Lines 215-308.** Delete `BadCardPath`, the `PACK_*`/`_BLOCK`/`_PACK_DIR`/`_CATALOG_FILE`/`_WINDOWS_DEVICES` patterns, `pack_id_ok`, `block_rel`, `check_card_rel` and `card_path`. Their users were `map_build.py`, `map_packs.py`, `translate_packs.py` (which uses `card_path` and `PACK_` names) and `tests/test_card_path.py`, all deleted. This is the plan 6.4 §4.3.3 / U §4.6 path confinement. It goes because the map-pack and translation downloads it guarded go.
- **Line 373.** The `looks_like_nomad` fallback `("Movies", "Shows", "Books")` becomes `("Movies", "Shows", "Music", "Gallery")`.
- **Lines 379-380.** In the `page_hidden` docstring, replace "The card template ships Games, Maps, Archive, Chat, Translate, Cookbook and Workshop hidden, so content added for them is invisible until switched on." with "An admin can switch any of Movies, Shows, Music and Gallery off, and content added to a page that is off stays invisible until it is switched back on."
- **Keep** `page_hidden`/`hidden_page_note` (`add_media.py:588` uses them; the page ids `movies`/`shows`/`music`/`gallery` match `SD_Card_Template/admin.js:1632-1633`). Keep `choose_card`, `Progress.pct/done`, `human`, `banner` and `c`.
- **Optional (todo.md §7):** line 331, `" ★ NOMAD"` → `" ★ Travel"`. This is branding, not section removal, but it is cheap because the zip is rebuilt anyway. It is not in Appendix C.

### 4.3 `media_types.py` (the section rules)
Keep `VIDEO_MOVIE`, `VIDEO_GALLERY`, `IMAGE_MOVIE`, `IMAGE_GALLERY`, `SUBTITLE`, `MUSIC`, `FAT32_MAX`, `Bucket`, `BY_FOLDER` and `bucket_for`. The kept users are `add_media.py` and `pictures.py` (the `mt.` usage census is in section 13).
- **Docstring lines 14, 17-21.** Delete the Books, Games, Cookbook, Workshop and Files rows.
- **Lines 25-26.** Replace with "Only these four folders are media sections. Anything else on a card (an old /Books, /Games, /Maps ...) is no longer shown by Travel; add_media's check says so."
- **Lines 34-35 comment.** Reword to "Gallery accepts .gif and Movies doesn't, Gallery plays .ogg video and Movies plays .avi."
- **Delete these constants and helpers:**
  - `IMAGE_BOOK` (41), `IMAGE_SIDECAR` (42)
  - `BOOK`, `COMIC`, `AUDIOBOOK` (44-47)
  - `RECIPE`, `MODEL_3D`, `MODEL_OTHER`, `NOTE`, `ROM_CORES`, `ROM_WRAPPERS`, `NOT_RECIPE_STEMS`, `is_recipe` (50-86)
  - `rom_core` (240-252)
- **Delete these buckets:** Books (142-156), Games (178-191), Cookbook (192-206), Workshop (207-221) and Files (222-229). `BUCKETS` becomes Movies, Shows, Music, Gallery, in that order.
- **Recommended, an older drift that the new test catches:** line 38, `VIDEO_GALLERY = frozenset({".mp4", ".webm", ".ogg", ".mov"})` becomes `frozenset({".mp4", ".m4v", ".webm", ".ogg", ".mov", ".mkv"})`. Without it, `gallery.html:271` plays `.m4v` and `.mkv` but the tools report them as "won't show".

**What the tool does with an `.epub` or a ROM after this change** (tried on a fake card, Appendix E):
- `--to Books`, `--to Games`, or any retired folder name: it refuses with "Travel no longer has a Books section, so nothing copied to /Books would show up. It shows Movies, Shows, Music and Gallery." and copies nothing (exit 1).
- An `.epub` aimed at a kept folder: it is classed SKIPPED, "the Movies page doesn't show .epub files", and the tool asks "None of this would show up. Copy it anyway?" as it already does today.

### 4.4 `add_media.py`
- **Line 21.** In the example, `/media/me/NOMAD` becomes `/media/me/Travel` (cosmetic).
- **Line 29.** Delete `import json`. Only `_check_maps`/`_check_archive` used it (pyflakes).
- **Line 94.** Delete `BUILTIN = "builtin"      # the built-in browser games`.
- **Line 101.** Delete `stem = ...`. Only the Games branch used it (pyflakes).
- **Lines 110-125.** Delete the Games branch and the Cookbook branch of `classify`.
- **Lines 149-156.** Delete the Books comic-folder block in `walk_bucket`.
- **Lines 201-285.** Delete `_check_maps` and `_check_archive`. Put in their place a `RETIRED = ("Books", "Games", "Files", "Cookbook", "Workshop", "Maps", "Archive", "Translate")` tuple and a `_check_retired(root)` that, for each such folder on the card, prints `/<name>  N file(s), not shown by Travel any more` and adds a "Worth fixing" line. The full code is in Appendix C. This is how people with old cards learn that their old content is dead weight.
- **Line 308.** `counts` drops `BUILTIN`.
- **Line 327.** `shown = counts[SHOWN] - len(loose)`.
- **Lines 353-354.** `for line, issue in _check_retired(root):`, with comment "folders left from sections Travel no longer has".
- **Lines 386-396.** Replace `_ELSEWHERE` (archive/maps redirects to `import_zim.py`/`map_tiles.py`) with the RETIRED refusal described in 4.3.
- **Lines 405-406.** Delete the "ZIM archives and maps have their own menu items" lines.
- **Line 479.** `shown = [p for p in plan if p[2] == SHOWN]`.
- **Line 596.** `--to` help becomes `"card folder to copy into: Movies, Shows, Music or Gallery"`.
- **Keep** `import build_index` (used at 585) and `pictures` (used at 579).
- `/Files` decision: the visitor Files section goes, and the admin file browser stays (brief, owner decision). `/Files` is in `RETIRED` because no visitor page shows it. The message says "not shown by Travel any more"; the admin can still open it in the file browser.

### 4.5 `build_index.py`: must match the firmware
`build_index.py:12-13` says the scan "match[es] the firmware's own indexer byte for byte". What must stay matched:
1. `BUCKETS` (29-30) must equal `indexWorkerTask`'s `buckets[]` (`JcorpNomadProject.ino:5851`, read).
2. `SKIP_FOLDERS` (33-34) must match `shouldSkipIndexingPath`/`isFilesystemNoisePath` (`.ino:861-877`, read). Note that `.ino:875` skips `/Archive`.
3. `determine_max_depth` (112-120) must match the depth rules in `writeNDIndexForDir` (`.ino:1607-1625`, read: root and `/Books*` are depth 0).
4. `is_comic_folder` (80-99) must match `isComicFolder` (`.ino:1395-1437`, read).
5. Comic handling in the prepass and the writer (142-143, 202-207) must match `.ino:1653, 1848, 1921`.

If the root index's `sig` differs, the device rebuilds `root.index.ndjson` at every boot (`build_index.py:166-169`).

Edits, to make **in the same commit as** the firmware change by guides 04, 05, 06 and 08 that removes `/Books`, `/Files`, `/Games`, `/Cookbook` and `/Workshop` from `indexWorkerTask` and removes the `/Books` depth and comic rules:
- **Lines 29-30.** `BUCKETS = ["/Shows", "/Music", "/Movies", "/Gallery", "/"]`, or exactly whatever the firmware's list becomes.
- **Lines 80-99.** Delete `is_comic_folder`.
- **Lines 116-119.** Delete the two `/Books` depth rules.
- **Lines 142-143.** Delete the comic skip in the prepass.
- **Lines 202-207.** The writer emits `{"t":"d","n":...,"p":...}` with no `comic` attribute, then always recurses.
- **Lines 238, 240-242.** Delete the `/Books`, `/Files`, `/Cookbook` and `/Workshop` entries of `_NESTED`.
- **Lines 253-254.** Delete the comic skip in `_index_nested`.

Every comic test was gated on a `/Books/` prefix, so for the kept buckets the output is byte-identical before and after. Only `/Books` output disappears. If the firmware guides keep any bucket, keep it here too. `tests/test_media_sections.py::test_index_buckets_match_the_firmware` fails until the two lists agree.

**Keep `"Archive"` in `SKIP_FOLDERS`** for as long as the firmware keeps `.ino:875`. Cards in the field still have `/Archive` holding gigabytes of ZIMs. If guide 02 removes that firmware line, remove `"Archive"` here in the same commit, or the root `sig` stops matching. I recommend guide 02 **keeps** the skip.

Callers of `is_comic_folder` outside this file are `add_media.py:153` (removed in 4.4) and `pictures.py:365,556` (removed in 4.6).

Older mismatch, found while checking, outside this cleanup: the PC names nested indexes `Prefix__token.nested.ndjson` (255) with no `~hash` tag, while the firmware's `encodeIndexName` (`.ino:1191-1236`) adds `~%08x` when cleaning the name changed it (spaces, for example). The firmware's sweep (`.ino:1272-1276`) then deletes PC-built nested indexes for such names, and every nested index under `/Shows` and `/Music`. It does no harm (the device rebuilds them), but "byte for byte" is not quite true. Logged in section 12.

### 4.6 `pictures.py`
These jobs go: "Covers for books" (Books) and "Shrink recipe photos" (Cookbook). "Shrink covers" drops Books and Games.

| Lines | Change |
|---|---|
| 6 | Docstring becomes "The first two only add files. The last one overwrites pictures and asks first." |
| 14-16 | Delete the "Covers for books" paragraph. |
| 19-21 | Replace with "Shrink covers  Movies and Shows covers wider than 200 px, in place." |
| 23-25 | Becomes "Needs Pillow. Clips and film stills need ffmpeg. Without it those items are skipped and the list says so." PyMuPDF and poppler were for PDF covers only. |
| 29 | Example becomes `--jobs previews,stills --yes`. |
| 33-47 | Imports: delete `io`, `posixpath`, `tempfile`, `zipfile`, `xml.etree.ElementTree as ET`, `urllib.parse.unquote`. They were used only by book covers (pyflakes is clean afterwards). |
| 65-67 | Delete `RECIPE_W`, `RECIPE_Q`. |
| 70 | Delete the Games comment line. |
| 73 | `COVER_FOLDERS = [("Movies", -1), ("Shows", 1)]` |
| 76-78 | Delete `AUDIO_ART`; `JOBS = ["previews", "stills", "shrink"]`; `OVERWRITES = {"shrink"}` |
| 156-163 | Delete `_cover_from`. It was used only at 466, 472, 480, 483 and 489, all book covers. |
| 183-185, 189, 194-195 | `_frame` loses its `art` parameter (only the audiobook cover at 491 passed it). |
| 215 | Delete `_VF_ART`. |
| 323-492 | Delete the whole "covers for books" block (`_plan_book_covers`, `_ZIP_IMAGES`, `_none_path`/`_load_none`/`_save_none`, `_zip_first_image`, `_epub_cover`, `_pdf_tool`, `_pdf_cover`, `_make_book_cover`). **Keep `_image_stems`** (325-329), because `_plan_stills` uses it at 514 and 517. Move it under the stills header and change its default `exts=mt.IMAGE_BOOK` to `exts=mt.IMAGE_MOVIE`, since 4.3 deletes `IMAGE_BOOK`. |
| 544-545, 555-556 | `_walk_images`: drop the comic-folder skip and its docstring sentence. |
| 581-583 | Delete `_plan_recipes`. |
| 657-662, 665 | `_plan` loses `covers`, `covers_cant` and `recipes`. |
| 684-692 | `_rows` loses the covers row. |
| 703-704 | `_rows` loses the recipes row. |
| 760-762 | The confirm text becomes "covers in Movies and Shows". Delete the recipes lines. |
| 771-779 | Delete the covers run. |
| 786-788 | Delete the recipes run. |
| 793 | `if "stills" in chosen:` |
| 802 | Description becomes "Gallery previews, film stills and smaller covers on a Travel card." |
| 806 | `--dirs` help becomes "only these folders out of Movies,Shows". |

`build_index` stays imported (`pictures.py:796`). `subtitles.py` keeps using `pictures._duration`, `pictures.Image` and `_have_pillow`, all untouched.

What stays on old cards: `/Books/*.jpg` covers made before, and `/Books/.nomad-no-cover.json`. They are harmless, and `_check_retired` reports `/Books` as a whole.

### 4.7 `optimize_images.py`
- **Line 3.** "Movies, Shows and Books" becomes "Movies and Shows".
- **Line 7.** "covers for books that have none, and stills for films" becomes "and stills for films".
- **Line 10.** `--dirs Movies,Books` becomes `--dirs Movies`.
- **Lines 28, 31, 32.** Help text: "Movies and Shows", "like Movies,Shows (both if you leave it out)", "both folders (this is the default)".

Keep the file. It is the documented command-line shim (`optimize_images.py:5-6`), and Appendix B shows it imports only `pictures`.

### 4.8 `fix_videos.py`: conditional on guide 06
**Line 43.** `CARD_FOLDERS = ("Movies", "Shows", "Gallery", "Files")` becomes `("Movies", "Shows", "Gallery")`. This list mirrors the firmware's Check videos list, `NomadHealth.h:342` `{ "Movies", "Shows", "Files", "Gallery" }` (read). The README (`README.md:118-119`) promises "the same check as **Check videos**", so change the two together. If guide 06 keeps `Files` in `NomadHealth.h` (for example because the admin file browser can still hold videos), leave this line as it is.

### 4.9 `format_card.py` (comments only)
- **Lines 5-7.** "copes with the huge number of small files a map region holds" becomes "copes with lots of small files (covers, subtitles, seek previews, the media index)".
- **Line 36.** "4K keeps map tiles from wasting space" becomes "4K keeps small files from wasting space".

Keep the 4K/8K cluster logic (`cluster_for`, 32-37). The 8K rule is a correctness fix for 1 TB cards (lines 7-9) and has nothing to do with maps.

### 4.10 `dev/cardzip.py`: required before or with guide 02
- **Lines 11-16 (docstring).** Replace the three bullets with one sentence: every git-tracked file under tools/card-tools/ except the repo-only ones.
- **Line 36.** Delete `import json`.
- **Line 49.** Delete `ASSETS = ...`.
- **Lines 56-59.** Delete `FROM_TEMPLATE` and `PINS`.
- **Lines 108-110.** Delete the `FROM_TEMPLATE`/`PINS` guard in `contents()`.
- **Lines 116-122.** Delete the loop that reads `SD_Card_Template/assets/nomad-zim.js` and `fzstd.min.js` and writes `zim/pins.json`.
- **Line 242.** Message becomes `"... does not match tools/card-tools/:"`.

Why: `contents()` runs on every `build`, `stage` and `check`. When guide 02 deletes `SD_Card_Template/assets/nomad-zim.js`, `open()` at line 118 raises `FileNotFoundError`, and `check-zip.sh` (so `run.sh`, so CI host-tests) fails. Guide 02 must not land before this edit. The two can land in one commit.

### 4.11 `build-zip.sh`, `check-zip.sh`, `run.sh`
- **`build-zip.sh:8-11`.** "The zip holds every file git tracks here (minus dev/, tests/ and these scripts). Its bytes depend only on those files and one date: SOURCE_DATE_EPOCH if set, otherwise the last commit's time. Run it after any change here, and put the new zip in the same commit; ..."
- **`check-zip.sh:2-3`.** Delete "and the card template's assets".
- **`run.sh:3`.** "Needs python3 and git."
- **`run.sh:8-9`.** Delete the `zim_indexer.js` echo and the `node .../indexer_test.js` line.
- **`run.sh:10`.** `echo "== the Python tools' unit tests"`.
- `run.sh` stays the CI entry point (`firmware.yml:82`), and `shellcheck` still covers it (`firmware.yml:77`, glob `tools/*/run.sh`).

### 4.12 `requirements.txt`, `requirements.lock`
Third-party package census, from the imports of the kept modules (Appendix B, last line):

| Package | Used by | After |
|---|---|---|
| `Pillow` (`PIL`) | `pictures.py:84` (lazy), and through it `add_media`, `subtitles`, `optimize_images` | **keep** |
| `osmium` | `osm_extras.py:36`, `osm_pbf.py:27` | **drop** |
| `pmtiles` | `map_catalog.py:59`, `map_sizes.py:94`, `pmtiles_extract.py:31`, `tests/_tools.py:18` | **drop** |
| `numpy` | `osm_pbf.py:26`, `route_pack.py:58` | **drop** |
| `zstandard` | `zim_prepare.py:54` (and `compression` at 46, the 3.14 stdlib module) | **drop** |
| Transitive: `requests`, `urllib3`, `certifi`, `idna`, `charset-normalizer` (via osmium); `cffi`, `pycparser` (via zstandard) | lock "# via" lines 6, 75, 249-257, 962-986 | **drop** |
| Optional, not in requirements: `pymupdf`/`fitz` (`pictures.py:448`), poppler `pdftoppm` (`pictures.py:454`), Node.js (`zim_engine.py:60`) | | no longer used |
| System: `ffmpeg`/`ffprobe` (Fix videos, Subtitles, stills), `exfatprogs`/`parted`/`udisksctl`/`lsblk` (Format, cards.py) | | keep |

**`requirements.txt`:** lines 8-12 become one line, `Pillow>=10.0       # Gallery previews, film stills, smaller covers, seek previews`. Keep the header comment, lines 1-7.

**The procedure to make the lock again** is documented at `requirements.txt:6-7`. Run it in `tools/card-tools/`:
```
uv pip compile --universal --generate-hashes --python-version 3.8 requirements.txt -o requirements.lock
```
I ran it (uv 0.11.32, 2026-11-29). The output was exactly the old lock's lines 1-2 plus lines 591-954 (the four `pillow==` entries and their hashes). The diff was empty and the sha256 was `7276e47ef887bfb21958b311053f5a893dba59e0f4a75bbd4f00d60795663fbb`. So without network, `{ sed -n 1,2p requirements.lock; sed -n 591,954p requirements.lock; } > new && mv new requirements.lock` gives the same file. If PyPI has published a newer Pillow by the time the implementer runs `uv`, the lock may pick it up. Either result is fine.

What `tests/test_requirements_lock.py` enforces (read in full):
- every lock entry is `name==version` with at least one sha256 (57-61)
- every requirements.txt name is in the lock at or above its minimum (63-71)
- both launchers install `--require-hashes -r requirements.lock` and stamp on the lock, never `-r requirements.txt` (73-80)

It passes with the Pillow-only lock (Appendix E).

Effect on users: the launchers re-run pip once, because the lock changed (`start-linux.sh:32`, `START-Windows.bat:81`). The old packages stay in an existing `.venv`, unused and harmless. Deleting `.venv` gives a clean one.

### 4.13 `tests/_tools.py`
- **Lines 3-5 (docstring).** Keep only the first sentence.
- **Line 9.** Delete `import types`.
- **Lines 16-40.** Delete `stub_pmtiles()` (only `test_map_packs.py:21` used it) and `snapshot()` (only `test_map_packs.py:47`).
- **Keep** the `TOOLS`/`sys.path` setup (`test_requirements_lock.py:10-12` and the new test use it).

### 4.14 `tools/card-tools/README.md` (ships in the zip)
| Lines | Now | Do |
|---|---|---|
| 3-5 | "adds offline Wikipedia, ... gets maps and translation packs onto the card" | "One menu copies your films, shows, music and photos on, checks what will show up, makes previews and covers, fixes videos that won't play and pulls out subtitles." |
| 10 | `02-main-menu.png` | delete the image line (the screenshot is deleted; section 12 covers a retake) |
| 32-39 | job table with 6 rows | three rows: **Your media**: Add media (#1), Check the card (#2), Rebuild the media index (#6); **Make it play well**: Pictures (#3), Fix videos (#4), Subtitles (#5); **The card**: Format a card (#7). Fix the anchors to the new numbering. |
| 45-58 | "### 1. Add media ... films, shows, books, music, photos, games, recipes or 3D models"; images 56 (`10-...`) and 58 | "films, shows, music or photos". Delete the 56 image line. Keep 58. |
| 60-65 | "### 2. Check the card ... It checks **Maps** and **Archive** too."; image 65 | "It also lists folders left from sections Travel no longer has (Books, Games, Maps, ...), which take up room but don't show." Delete the 65 image. |
| 67-95 | "### 3. Add ZIM archives", "### 4. Speed up archives" | delete |
| 97-114 | "### 5. Pictures" | renumber to 3. Delete the "Covers for books" (104-105) and "Shrink recipe photos" (109) bullets. 108 becomes "Covers in Movies and Shows wider than 200 px." 111-112 become "The first two only add files. Shrink covers **replaces** the pictures (no backup), so it asks you to type YES first." Delete the 114 image. |
| 116-134 | "### 6. Fix videos" | renumber to 4 |
| 136-148 | "### 7. Subtitles" | renumber to 5 |
| 150-156 | "### 8. Speed up games" | delete |
| 158-162 | "### 9. Rebuild the media index"; image 162 | renumber to 6; delete the 162 image |
| 164-241 | "### 10" to "### 15" (maps, translation) | delete |
| 243-252 | "### 16. Format a card" | renumber to 7 |
| 254-255 | "add your media and archives first ... Maps and languages can go on any time." | "add your media first, fix videos and pictures next, then rebuild the index last so it has everything." |
| 257-259 | "Some pages are off on a new card: Games, Maps, Archive, Chat, Translate, Cookbook and Workshop..." | "If a page is switched off in the admin panel (**Pages**), what you add to it won't show until it's back on. The tools tell you." |
| 273, 276-279 | Books, Games, Cookbook, Workshop, Files rows | delete. If 4.3's gallery fix is made, row 275 adds `.m4v`, `.mkv`. |
| 285-288 | ROM, comic-folder and `.md`-in-Games bullets | delete |
| 292-293 | "/Archive and /Maps need more than a copy..." | "Folders from sections Travel no longer has (`/Books`, `/Games`, `/Files`, `/Cookbook`, `/Workshop`, `/Maps`, `/Archive`, `/Translate`) are left alone, but nothing on Travel shows them." |
| 302-303 | ffmpeg "... and for *Pictures* to make stills and audiobook covers" | "... and for *Pictures* to make stills" |
| 305-308 | Node.js; poppler/PyMuPDF | delete both bullets |
| 322 | "(from the `.venv` the launcher made if you want the map tools)" | delete the parenthesis |
| 328-329, 334-337 | `import_zim`, `zim_prepare`, `translate_packs` (x2), `map_buckets`, `map_tiles` examples | delete |
| 344-373 | "### Map region format" | delete |
| 379-381 | licence | keep (todo.md §7 has the open credit question) |

### 4.15 `tests/test_media_sections.py` (new)
This is Appendix D. It runs four checks with the standard library only:
1. `media_types.BUCKETS` is exactly Movies, Shows, Music, Gallery.
2. The menu is exactly the seven jobs.
3. The extension lists equal the arrays in `movies.html`, `shows.html`, `songs.html` and `gallery.html`.
4. `build_index.BUCKETS` equals the firmware's `indexWorkerTask` list.

Check 4 fails until the firmware guides change `.ino:5851`. That failure is deliberate: it keeps the PC indexer and the device in step.

### 4.16 `SD_Card_Template/Travel-Card-Tools.zip` (REGENERATE)
How the file list is chosen: `git ls-files -s tools/card-tools` (`cardzip.py:80-101`), minus `dev/`, `tests/`, `.gitignore`, `build-zip.sh`, `check-zip.sh` and `run.sh`. Before 4.10, it also included the three `zim/` files from the template. So it is git-driven, not a glob or a hard-coded list. **An untracked file is left out with a note, so run `git rm`/`git add` before building.**

What makes it reproducible (`cardzip.py:18-30, 137-165`):
- entries are sorted
- folder entries are explicit
- every entry carries one date: `SOURCE_DATE_EPOCH`, otherwise `git log -1 --format=%ct`, clamped to 1980-2107, with even seconds
- modes are 0755 or 0644 from git's mode
- deflate level 9, with no extras and no comment

`check` rebuilds twice with the date stored in the committed zip, so the commit that holds the zip does not need to match its own time.

Commands, from the repo root, after all edits and `git rm`/`git add` of the new test (staged, not yet committed, is enough, because `ls-files` reads the index):
```
bash tools/card-tools/build-zip.sh                 # writes SD_Card_Template/Travel-Card-Tools.zip
bash tools/card-tools/check-zip.sh                 # "cardzip: OK, ... byte-identical to a rebuild (26 entries)"
bash tools/card-tools/run.sh                       # check-zip + unittest discover
git add SD_Card_Template/Travel-Card-Tools.zip     # same commit as the source change
```
Rebuild **once, last**, after every other edit that touches `tools/card-tools/` in this cleanup, including other guides' edits to files here.

The zip's contents today and what leaves (`unzip -l`, 72 entries):

| Entry under `Travel-Card-Tools/` | After |
|---|---|
| `LICENSE`, `README.md`, `START-Windows.bat`, `start-linux.sh` | stay (README edited) |
| `add_media.py`, `build_index.py`, `cards.py`, `fix_videos.py`, `format_card.py`, `media_types.py`, `mp4_rechunk.py`, `nomad-tools.py`, `nomad_common.py`, `optimize_images.py`, `pictures.py`, `subtitles.py` | stay (most edited) |
| `requirements.txt`, `requirements.lock` | stay (edited) |
| `docs/`, `docs/screens/` (folders), `docs/screens/01-..., 11-..., 50-..., 52-..., 90-...png` | stay |
| `docs/screens/02, 10, 20, 30, 31, 32, 40, 60, 61, 71, 73, 76, 79, 80, 86 ...png` | **leave** |
| `assets/` (folder) and its 4 files | **leave** |
| `zim/` (folder), `zim/fzstd.min.js`, `zim/nomad-zim.js`, `zim/pins.json`, `zim/zim_indexer.js` | **leave** |
| `build_map_pack.py`, `games_prepare.py`, `import_zim.py`, `map_buckets.py`, `map_build.py`, `map_catalog.py`, `map_packs.py`, `map_sizes.py`, `map_tiles.py`, `nomad_route.py`, `optimize_tiles.py`, `osm_extras.py`, `osm_graph.py`, `osm_pbf.py`, `pmtiles_extract.py`, `route_pack.py`, `route_tiles.py`, `translate_packs.py`, `translate_pins.json`, `zim_engine.py`, `zim_prepare.py` | **leave** |

Result in the trial: 26 entries (3 folders and 23 files), about 284 KB (284,148 to 284,167 bytes across two trial builds; the date stamp differs), before the README rewrite.

Who links to or reads the zip:
- `docs/INSTALL.md:146, 700, 717, 808` (text, keep)
- `README.md:313` (keep)
- `tools/build.sh:424` → `tools/build/build_info.py:73-80`, which records its sha256, file count and names hash in build-info. That changes as expected; no edit is needed.
- `tools/ui-removed.txt:5` names the older `/Nomad-Card-Tools.zip` only.
- No page in `SD_Card_Template/` links to it (I grepped `*.html`/`*.js`/`*.json`/`*.css` for `Card-Tools`/`card tools`: no hits).

### 4.17 `tools/updatecfg/check.sh:136-144`
Delete the `== card tools: map packs` block (the `mp=` assignment and its `if [ -f "$mp" ]` test). With `map_packs.py` gone, the `-f` guard makes it pass silently, so it becomes dead code. It belongs to guide 01 too; listed here because it guards a card-tools file.

## 5. Shared touchpoints

| Registry or list | Entry | Owner |
|---|---|---|
| `nomad-tools.py:32-81` MENU | 9 removed entries (4.1) | this guide; guides 01, 02, 04, 07 also name their entries |
| `media_types.py:112-230` BUCKETS | Books, Games, Cookbook, Workshop, Files | this guide (guides 04, 05, 06, 08 may list them too) |
| `add_media.py:201-285, 386-391` | Maps and Archive checks and redirects | this guide (01, 02) |
| `build_index.py:29-30, 235-243` | buckets and nested list | must equal `JcorpNomadProject.ino:5851`: guides 04, 05, 06, 08 own the firmware side |
| `build_index.py:33` `"Archive"` in SKIP_FOLDERS | stays | must equal `.ino:875`: guide 02 |
| `fix_videos.py:43` CARD_FOLDERS `Files` | 4.8 | must equal `NomadHealth.h:342`: guide 06 |
| `pictures.py:73` COVER_FOLDERS Books, Games | 4.6 | guides 04, 05 |
| `nomad_common.py:379-380` hidden-pages text | 4.2 | `SD_Card_Template/.system-ui.json` `hiddenPages` (guides 01-08) |
| `dev/cardzip.py:58` FROM_TEMPLATE | `nomad-zim.js`, `fzstd.min.js` | guide 02 deletes those assets; 4.10 must land first or with it |
| `tools/updatecfg/check.sh:136-144` | map_packs check | guide 01 |
| `requirements.txt:8-12` | osmium, pmtiles, numpy (Maps); zstandard (ZIM) | guides 01, 02 |
| `README.md:309-313`, `docs/INSTALL.md:714-721` | what the tools do | docs owners of all guides |
| `THIRD-PARTY-NOTICES.md:107` | "Travel Card Tools builds map packs from OpenStreetMap" | guide 01 (delete the paragraph) |
| `firmware/.../NomadZimServe.h:612` | "Rebuild it with Travel-Card-Tools." | guide 02 (the file is deleted) |
| `firmware/.../NomadGuard.h:480`, `NomadZimCore.h:853,902` | comments say the card tools write `/Archive` | guide 02 |
| `firmware/.../usb_mode.cpp:113` | "the card tools set (format_card.py)" the volume label | stays true |

## 6. Firmware impact

None from this guide's own edits. The tools are PC-side. Firmware lines that must agree with a tool, owned by the firmware guides: `.ino:5851` (index buckets), `.ino:1395-1437, 1607-1625, 1653, 1848, 1921` (comic and Books depth), `.ino:875` (`/Archive` skip) and `NomadHealth.h:342` (Check videos buckets). Section 4.5 and 4.8 say how to keep each one in step.

## 7. Units and cards already in the field

- **The zip on the card:** `/Travel-Card-Tools.zip` is an interface file, so the next signed interface update replaces it with the new one. The path is unchanged, so no `ui-removed.txt` line is needed and nothing counts against the 512-remove limit. Cards updated by hand get it from the template copy (`docs/INSTALL.md:808`).
- **People who unzipped the old tools on a PC** keep the old copy until they take the new one. An old copy run on a new-firmware card can still write `/Maps`, `/Archive/.nomad-zim` and `/Translate`, which nothing reads. That is harmless.
- **Files the old tools left on cards:**
  - `/Books/*.jpg` covers and `/Books/.nomad-no-cover.json` (pictures.py)
  - `/Games/*.gz` (games_prepare)
  - `/Archive/.nomad-zim/` (zim_indexer)
  - `/Maps/blocks/...` and pack folders (map_packs, map_build)
  - `/Translate/...` (translate_packs)
  - `/.system-index/Books*.ndjson`, `Files*`, `Games*`, `Cookbook*`, `Workshop*` (build_index)

  The new tools leave these alone. "Check the card" reports each retired top-level folder (4.4). Stale index files for retired buckets are the firmware guides' to sweep, if they want to.
- **The `.venv`:** the lock change re-runs pip once. The removed packages stay installed, unused.

## 8. Tests

| Test | Today | After |
|---|---|---|
| `check-zip.sh` (via `run.sh:7`) | OK, 72 entries | OK, 26 entries |
| `tests/indexer_test.js` (10 cases) | passes | **deleted** (the ZIM indexer goes) |
| `tests/test_card_path.py` (8 tests) | passes | **deleted** (`card_path` goes, 4.2) |
| `tests/test_map_packs.py` | passes | **deleted** |
| `tests/test_translate_pins.py` | passes | **deleted** |
| `tests/zimfixture.js` | helper | **deleted** |
| `tests/test_requirements_lock.py` (3 tests) | passes | **keep**, passes unchanged |
| `tests/_tools.py` | helper | **edit** (4.13) |
| `tests/test_media_sections.py` (4 tests) | none | **add** (Appendix D); the firmware-parity case fails until the firmware guides land |

Today's result, run in my scratch copy of the baseline: `cardzip: OK ... (72 entries)`, `indexer_test: 10 passed, 0 failed`, `Ran 29 tests ... OK`.

After, in the trial copy with the firmware unchanged: `cardzip: OK ... (26 entries)`, and `Ran 7 tests`, with 1 failure. That failure is `test_index_buckets_match_the_firmware`, showing `['/Shows','/Music','/Movies','/Gallery','/']` against the firmware's 10. This is expected until `.ino:5851` changes.

pyflakes on the trial tree is clean apart from four older warnings: `cards.py:142` unused `wintypes`, `media_types.py:25` unused `field`, and the f-strings without placeholders at `nomad-tools.py:72,73` and `nomad_common.py:155`.

CI: `.github/workflows/firmware.yml:82` still runs `tools/card-tools/run.sh`, so no workflow edit is needed. The step no longer needs Node for the card tools (other suites still do, `firmware.yml:63`). `docs/INSTALL.md:911` says "(node)", so reword it (section 9).

## 9. Documentation and strings

| Path:line | Now | Do |
|---|---|---|
| `tools/card-tools/README.md` | 4.14 | 4.14 |
| `README.md:184` | "Place media in `/Movies`, `/Shows`, `/Books`, `/Music`, `/Gallery`, `/Files`, `/Games`, `/Cookbook`, `/Workshop`. (ZIMs, Maps and Translate packs get prepared with Travel Card Tools, see below.)" | "Place media in `/Movies`, `/Shows`, `/Music` and `/Gallery`." (the folder half is shared with guides 04-08) |
| `README.md:277, 281, 286` | Folder Structure: "(map data, built with ...)", "(language packs ...)", "(search index, built by Travel Card Tools)" | delete with those blocks (guides 01, 02, 07) |
| `README.md:295, 297` | Video and Subtitles lines mention Fix videos and Subtitles | keep |
| `README.md:298, 300, 301, 302, 303, 304, 305` | Books, Archives, Games, Maps, Recipes, 3D Models, Translation formats | delete (guides 01-08). 300, 302 and 305 name the card tools. |
| `README.md:311` | "Some content needs a one-time prep step ...: ZIM archives, maps and translation packs. **Travel Card Tools** ... does that, along with adding media, checking a card, fixing videos and rebuilding the index" | "**Travel Card Tools** ([`tools/card-tools`](tools/card-tools/README.md)) adds media, checks a card, makes previews and covers, fixes videos, pulls out subtitles and rebuilds the index, all from one menu on Windows or Linux." |
| `README.md:313` | zip on every card; format names the card "Travel" | keep |
| `docs/INSTALL.md:146` | "fills and checks a card" | keep |
| `docs/INSTALL.md:651-652` | "then menu item 16" | "then menu item 7" |
| `docs/INSTALL.md:697-698` | placeholder Wikipedia sample, Washington DC map, built-in games | guides 01, 02, 04 |
| `docs/INSTALL.md:700` | zip line | keep |
| `docs/INSTALL.md:705-706` | folder list with Books, Files, Games, Cookbook, Workshop | "`Movies`, `Shows`, `Music`, `Gallery`" (shared) |
| `docs/INSTALL.md:714-715` | "**ZIM archives, maps and translation packs need preparing** ..." | delete the bullet |
| `docs/INSTALL.md:717-721` | "copies media in ..., adds ZIM archives, fixes videos ..., adds maps and translation packs, and rebuilds the index ... It needs Python 3, and ffmpeg for the video jobs." | "copies media in and tells you what will and won't show up, makes Gallery previews and film stills, fixes videos that won't play, pulls out subtitles, and rebuilds the index. ..." (keep the rest) |
| `docs/INSTALL.md:826` | "Don't run Card Tools' **Speed up archives** over USB mode" | delete the sentence |
| `docs/INSTALL.md:881` | "Card Tools menu item 9 (**Rebuild the media index**)" | "menu item 6" |
| `docs/INSTALL.md:882` | Fix videos | keep |
| `docs/INSTALL.md:911` | `bash tools/card-tools/run.sh         # card tools (node)` | `# card tools: zip check and unit tests` |
| `docs/INSTALL.md:947` | link to tools README | keep |
| `todo.md:83` | "four still start with `nomad-card-tools`" | delete the parenthetical: all five such user agents were in deleted files (`dev/pin_translate.py:45`, `map_buckets.py:667`, `map_packs.py:54`, `map_tiles.py:40`, `osm_graph.py:37`; it said "four", but there were five) |
| `todo.md:144-158` | §6 "Map packs download from the original's server" | delete the section; the OSM-credit item at 156-158 goes with Maps (guide 01) |
| `todo.md:168` | "Point the map packs at section 6's answer (line 182)" | delete |
| `todo.md:169-170` | credit line "(line 381)" | keep; the line number stays 379-381 if 4.14 is followed (moves up; update the number) |
| `todo.md:173-175` | screenshots show "Nomad Card Tools" | "The five screenshots left in `tools/card-tools/docs/screens/` show "Nomad Card Tools"; the main menu, add-media, check, pictures and index screenshots were removed with the media-only cleanup and need retaking. Nothing regenerates them." |
| `todo-plan.md:272, 289, 387-428, 614, 662` | plan for §6/§7 and card-tools edits | historical plan; mark §6 as obsolete, or leave it (owner) |
| `docs/security-fixes/6.4-zim-archives-and-card-tools.md:16, 363-388, 441, 484` | describes `zim_indexer.js` pinning, map path confinement, translation pins and their tests | dated design record: leave the text, add one line at the top: "Media-only cleanup (2026-11): the ZIM indexer, map packs and translation packs, and the tests named here, were removed from the card tools; the zip build and check remain." |
| `docs/security-fixes/README.md:59, 77, 207-209, 423` | 6.4 and 6.7 card-tools items | leave (historical); 59 (check-zip date rule) is still true |
| `docs/security-fixes/U-update-hosting-on-your-repo.md:43, 347, 367` | map_packs nomadflash default | leave (historical), or a one-line note with guide 01 |
| `docs/security-fixes/6.2-guest-write-policy.md:79, 347` | card tools write `/Archive/...` | leave (historical) |

## 10. Proof of removal

Run from the repo root after the work. Each must print nothing unless an exception is listed.
```
# no removed module, asset or test is left
git ls-files tools/card-tools | grep -E 'map_|osm_|route_|nomad_route|pmtiles|optimize_tiles|zim|translate|games_prepare|import_zim|build_map_pack|assets/|test_card_path|test_map_packs|indexer_test'
# no removed section in the kept tools (the RETIRED tuple and its messages in add_media.py are the exceptions)
git grep -n -i -w -E 'books?|comics?|epub|games?|roms?|cookbook|recipes?|workshop|zim|archives?|maps?|translate|translation|osm|pmtiles' -- 'tools/card-tools/*.py' 'tools/card-tools/*.sh' 'tools/card-tools/*.bat' 'tools/card-tools/tests' 'tools/card-tools/requirements.txt' \
  | grep -v -E 'RETIRED|_check_retired|no longer has|not shown by Travel any more|/Books, /Games, /Maps|test_media_sections'
#   expected and accepted (from the trial run): build_index.py SKIP_FOLDERS "Archive" (4.5); ffmpeg "-map" in fix_videos.py:304,306,334,383 and
#   subtitles.py:98; subtitles.py:190 ex.map(...); mp4_rechunk.py:7 "chunk map". Nothing else.
# only Pillow in the lock
grep -E '^[a-z]' tools/card-tools/requirements.lock | grep -v '^pillow=='
# node no longer needed by the card tools
grep -n node tools/card-tools/run.sh
# the zip matches and holds no removed file
bash tools/card-tools/check-zip.sh
unzip -l SD_Card_Template/Travel-Card-Tools.zip | grep -E 'zim|map|route|osm|translate|games|assets/'
# the menu has 7 jobs
python3 -I -c "import importlib.util,sys;sys.path.insert(0,'tools/card-tools');s=importlib.util.spec_from_file_location('m','tools/card-tools/nomad-tools.py');m=importlib.util.module_from_spec(s);s.loader.exec_module(m);print(len(m.MENU))"   # prints 7
# suite (after the firmware guides): all pass
bash tools/card-tools/run.sh
# dead check gone
grep -n map_packs tools/updatecfg/check.sh
# docs
git grep -n -E 'menu item (9|16)|Speed up archives|Add ZIM archives|Download map|Translation languages|Speed up games' -- README.md docs/INSTALL.md tools/card-tools/README.md todo.md
```

## 11. Order of work, and what depends on other guides

1. **4.10 (`dev/cardzip.py`) first, or in the same commit as guide 02's deletion of `SD_Card_Template/assets/nomad-zim.js`.** If the assets go first, `check-zip.sh` crashes.
2. Do sections 3 and 4.1-4.4, 4.6, 4.7, 4.9, 4.11-4.15 and 4.17 in one commit. They depend on nothing outside this folder.
3. Do 4.5 (`build_index.py`) in the **same commit** as the firmware change to `indexWorkerTask` (guides 04, 05, 06, 08). If the firmware change lands later, land 4.5 with it. Until then, either hold 4.5 and leave `test_index_buckets_match_the_firmware` out, or land both together.
4. Do 4.8 (`fix_videos.py`) with guide 06's `NomadHealth.h:342` decision.
5. Docs (section 9) can go at any time after step 2.
6. **Last:** `build-zip.sh`, `check-zip.sh`, `run.sh`. Commit the zip with the source. If another guide edits any file in `tools/card-tools/` later, rebuild again.

What this guide needs from others: guides 04, 05, 06, 08 (index buckets, `NomadHealth.h`), guide 02 (asset deletion timing, the `/Archive` skip) and guide 01 (`check.sh`, THIRD-PARTY-NOTICES).

## 12. Risks, unknowns and questions for the owner

1. **The zip build depends on template assets (high).** See 4.10 and step 1 of section 11.
2. **PC and firmware indexer out of step (medium).** Changing `build_index.BUCKETS` without the firmware, or the reverse, makes the device rebuild indexes. The root `sig` mismatch is the costly one, and the `/Archive` skip is part of it. The new test catches bucket drift. It does not compare `SKIP_FOLDERS`.
3. **Fix videos and Check videos drift (medium):** `Files` in `fix_videos.py:43` against `NomadHealth.h:342` (4.8).
4. **Older nested-index name mismatch (low, outside this cleanup):** `build_index.py:255` against `encodeIndexName` `.ino:1191-1236`. PC-built nested indexes with lossy names (and all under `/Shows` and `/Music`) are swept by the firmware (`.ino:1272-1276`). Worth a separate task.
5. **Gallery extension drift (low, older):** `media_types.py:38` lacks `.m4v` and `.mkv` that `gallery.html:271` plays. The fix is in 4.3, and the new test enforces it.
6. **Screenshots:** nothing regenerates them (they show a macOS-style "Nomad Card Tools" window, and no script in the repo makes them). Five kept ones still say "Nomad Card Tools" (todo.md §7, older). **Question:** retake 02 (menu), 10 (add media), 20 (check), 40 (pictures) and 61 (index) by hand, or ship the README with fewer pictures, as this guide assumes?
7. **Security docs:** the 6.4 design record describes code that no longer exists. **Question:** add the one-line note (section 9), or leave the dated records untouched?
8. **`optimize_images.py`:** kept as a shim. **Question:** delete it too? Nothing imports it, the README "Advanced" section doesn't list it, and its role is "kept so the commands below still work".
9. Not verified: the tools on Windows and macOS (only Linux ran here). The Pillow lock on PyPI after 2026-11-29 (a newer Pillow could appear when someone runs `uv`). The real `format_card` run (needs a removable disk and sudo). `fix_videos`/`subtitles` runs on real video (not touched by this guide beyond 4.8). And the exact final firmware bucket list (owned by the firmware guides).

## 13. Search log

Files read in full:
- `00-research-brief.md`
- In `tools/card-tools/`: `nomad-tools.py`, `nomad_common.py`, `add_media.py`, `media_types.py`, `build_index.py`, `format_card.py`, `pictures.py`, `optimize_images.py`, `dev/cardzip.py`, `build-zip.sh`, `check-zip.sh`, `run.sh`, `start-linux.sh`, `START-Windows.bat`, `.gitignore`, `requirements.txt`, `tests/test_requirements_lock.py`, `tests/_tools.py`, `README.md`
- Elsewhere: `.github/workflows/firmware.yml:1-100`, `tools/updatecfg/check.sh:95-150`, `tools/build/build_info.py:60-95`, `tools/ui-manifest.py:75-120`

Read in part:
- `cards.py:1-60`, `fix_videos.py:1-72, 400-425`, `subtitles.py:1-60`
- `tests/test_card_path.py:1-40`, `tests/indexer_test.js:1-30`, `tests/zimfixture.js:1-20`, `requirements.lock` (headers and "via" lines)
- `JcorpNomadProject.ino:860-884, 1191-1300, 1360-1437, 1600-1625, 5850-5960`, `NomadHealth.h:335-350`
- `SD_Card_Template/admin.js:1631-1642`, `.system-ui.json`
- `README.md:178-190, 268-320`, `docs/INSTALL.md` (the lines listed in section 9), `todo.md:78-95, 140-185`

Screenshots viewed: 02, 10, 11, 20, 40, 61. Not viewed: 01, 30-32, 50, 52, 60, 71-90. Their verdicts rest on the job they illustrate, from `README.md` image lines 23, 80-252.

Searches (hit counts at baseline):

| Search | Result |
|---|---|
| `git ls-files tools/card-tools` | 77 |
| Appendix A import graph over 37 `.py` files | Appendix B |
| `subprocess\|sys.executable\|__import__\|import_module\|runpy\|shutil.which\|node` in `*.py` | about 70 lines; sibling-script launches only at `map_catalog.py:371, 383`; Node only at `import_zim.py:46`, `zim_engine.py:60` |
| `card_path\|check_card_rel\|block_rel\|pack_id_ok\|BadCardPath\|PACK_\|CardSpace\|CardFull\|hidden_page_note\|page_hidden\|looks_like_nomad\|Progress(\|\.plan(\|\.step(` | per-name file lists in my run; map/translate-only names confirmed |
| `mt\.[A-Za-z_]*` census | 33 uses in `add_media`, `games_prepare`, `pictures` |
| Names in `pictures.py` (`_cover_from` ... `is_comic_folder`) | 23 names, line lists in my run |
| `card-tools\|Card-Tools\|Card Tools\|card_tools\|nomad-tools\|zimfixture` outside the folder | 64 lines (`.github`, README, INSTALL, THIRD-PARTY-NOTICES, security-fixes, `NomadZimServe.h`, todo, todo-plan, `tools/build.sh`, `build_info.py`, `ui-removed.txt`, `updatecfg/check.sh`) |
| Each deleted basename outside the folder | 19 basenames with hits, listed in section 3 |
| `Card-Tools\|card tools\|card-tools` in `SD_Card_Template`, `firmware`, `tools/release/site` | 5 firmware comments, 0 pages |
| `nomad-card-tools` | 5 code hits (all deleted files) and `todo.md:83` |
| `user.agent\|urllib\|urlopen\|requests` in kept tools | none that use the network (`pictures.py:47` `unquote`, `subtitles.py:36` `quote`) |
| `VIDEO_EXTS\|IMAGE_EXTS\|SUB_EXTS\|AUDIO_EXTS` in `movies`, `shows`, `songs`, `gallery` `.html` | 9; gallery drift found |
| `isComicFolder\|shouldSkipFolder\|indexWorkerTask\|buildBucketIndex\|...` in firmware | about 40 |
| `"/Movies"\|"/Files"\|...` in `*.h` | `NomadHealth.h:342` |
| `map\|book\|game\|archive\|zim\|translat` in `tools/handbrake` | 0 |

Dead ends:
- `FUNC` (0)
- a firmware `shouldSkipFolder` function (it doesn't exist: the PC name mirrors `shouldSkipIndexingPath`)
- an admin page link to the zip (none)
- a `paths:` filter for card-tools in `firmware.yml` (none: `tools/**` covers it)

---

## Appendix A. The import-graph script (`imports.py`, run with `python3 -I imports.py <card-tools dir> <kept,entry,points>`)

```python
#!/usr/bin/env python3
"""List, for every .py under a card-tools tree, the sibling modules and third-party
packages it imports (top level and inside functions), plus importlib/__import__ calls
and subprocess launches that name a sibling script by filename.
Usage: python3 -I imports.py <card-tools dir>"""
import ast, sys, re
from pathlib import Path
root = Path(sys.argv[1])
pys = sorted(p for p in root.rglob("*.py"))
siblings = {p.stem for p in root.glob("*.py")} | {"nomad-tools"}
files = {p.name for p in root.rglob("*") if p.is_file()}
stdlib = set(sys.stdlib_module_names) | {"__future__"}
graph = {}
for p in pys:
    rel = str(p.relative_to(root))
    tree = ast.parse(p.read_text(encoding="utf-8"), filename=rel)
    sib, third, std, dyn, launches = {}, {}, set(), [], []
    def add(d, name, node, where):
        d.setdefault(name, []).append(f"{node.lineno}{'' if where=='top' else '(fn)'}")
    # find function nesting
    parents = {}
    for n in ast.walk(tree):
        for ch in ast.iter_child_nodes(n): parents[ch] = n
    def where(n):
        while n in parents:
            n = parents[n]
            if isinstance(n, (ast.FunctionDef, ast.AsyncFunctionDef)): return "fn"
        return "top"
    for n in ast.walk(tree):
        names = []
        if isinstance(n, ast.Import): names = [a.name.split(".")[0] for a in n.names]
        elif isinstance(n, ast.ImportFrom) and n.level == 0 and n.module: names = [n.module.split(".")[0]]
        elif isinstance(n, ast.ImportFrom) and n.level: names = [(n.module or "").split(".")[0] or "."]
        for m in names:
            if m in siblings: add(sib, m, n, where(n))
            elif m in stdlib: std.add(m)
            else: add(third, m, n, where(n))
        if isinstance(n, ast.Call):
            f = n.func
            fname = f.attr if isinstance(f, ast.Attribute) else (f.id if isinstance(f, ast.Name) else "")
            if fname in ("import_module", "__import__"):
                dyn.append(f"{n.lineno}:{ast.unparse(n)[:80]}")
        if isinstance(n, ast.Constant) and isinstance(n.value, str):
            for fn in files:
                if (fn.endswith((".py", ".js", ".html", ".json", ".z", ".sh")) and fn != p.name
                        and re.search(r"(^|[/\\\s'\"])" + re.escape(fn) + r"($|[\s'\"])", n.value)):
                    launches.append(f"{n.lineno}:{fn}")
    graph[rel] = dict(sib=sib, third=third, dyn=dyn, names=sorted(set(launches)))
for rel, g in graph.items():
    print(f"== {rel}")
    print("   siblings:", ", ".join(f"{k}@{'/'.join(v)}" for k, v in sorted(g['sib'].items())) or "-")
    print("   third-party:", ", ".join(f"{k}@{'/'.join(v)}" for k, v in sorted(g['third'].items())) or "-")
    if g['dyn']: print("   dynamic:", "; ".join(g['dyn']))
    if g['names']: print("   string mentions of tree files:", ", ".join(g['names']))
# reverse graph + reachability
print("\n== reverse (who imports X)")
rev = {}
for rel, g in graph.items():
    for m in g['sib']: rev.setdefault(m, set()).add(Path(rel).stem)
for m in sorted(siblings):
    print(f"   {m}: {', '.join(sorted(rev.get(m, []))) or '(nobody)'}")
def reach(starts):
    seen, todo = set(), list(starts)
    by = {Path(r).stem: g for r, g in graph.items() if '/' not in r}
    while todo:
        m = todo.pop()
        if m in seen or m not in by: continue
        seen.add(m); todo += list(by[m]['sib'])
    return seen
KEPT = sys.argv[2].split(",") if len(sys.argv) > 2 else []
if KEPT:
    r = reach(KEPT)
    print("\n== reachable from kept entry points", KEPT)
    print("  ", ", ".join(sorted(r)))
    print("== top-level modules NOT reachable from kept entry points")
    print("  ", ", ".join(sorted(s for s in siblings if s not in r and (root/f'{s}.py').exists())))
    th = set()
    for rel, g in graph.items():
        if Path(rel).stem in r and '/' not in rel: th |= set(g['third'])
    print("== third-party names imported by reachable modules:", ", ".join(sorted(th)))
```

## Appendix B. Its output on the baseline tree

Run as `python3 -I imports.py tools/card-tools add_media,pictures,fix_videos,subtitles,build_index,format_card,optimize_images` on a `git archive` of the baseline. Lines `siblings: -` and `third-party: -` are dropped for brevity. "(fn)" marks an import inside a function. "string mentions" are string constants that name a file of the tree (subprocess launches and data files).

```
== add_media.py
   siblings: build_index@37, media_types@36, nomad_common@35, pictures@38
== build_index.py
   siblings: nomad_common@23
== build_map_pack.py
   siblings: pmtiles_extract@34, route_pack@35
== cards.py
== dev/cardzip.py
   string mentions of tree files: 245:build-zip.sh, 2:build-zip.sh, 2:check-zip.sh, 2:zim_indexer.js, 54:build-zip.sh, 54:check-zip.sh, 54:run.sh
== dev/pin_translate.py
   siblings: translate_packs@41
   string mentions of tree files: 166:translate_packs.py, 2:translate_packs.py, 43:translate_pins.json
== fix_videos.py
   siblings: mp4_rechunk@37, nomad_common@38
== format_card.py
   siblings: nomad_common@28
== games_prepare.py
   siblings: media_types@34, nomad_common@35
== import_zim.py
   siblings: nomad_common@26, zim_engine@27
   string mentions of tree files: 2:zim_engine.py
== map_buckets.py
   siblings: nomad_common@30
   string mentions of tree files: 32:map-buckets.json, 33:map-coverage.json, 715:nomad_route.py
== map_build.py
   siblings: map_catalog@34, map_sizes@35, nomad_common@36, osm_extras@301(fn), pmtiles_extract@37, route_pack@288(fn)
== map_catalog.py
   siblings: pmtiles_extract@61, route_pack@515(fn)
   third-party: pmtiles@59
   string mentions of tree files: 371:osm_extras.py, 383:route_pack.py
== map_packs.py
   siblings: add_media@49, nomad_common@50
== map_sizes.py
   siblings: pmtiles_extract@93(fn)
   third-party: pmtiles@94(fn)
   string mentions of tree files: 26:map-sizes.bin.z
== map_tiles.py
   siblings: nomad_common@38
== media_types.py
== mp4_rechunk.py
== nomad-tools.py
   siblings: add_media@16, build_index@23, fix_videos@20, format_card@30, games_prepare@22, import_zim@17, map_buckets@24, map_build@27, map_packs@26, map_tiles@25, nomad_common@15, optimize_tiles@28, pictures@19, subtitles@21, translate_packs@29, zim_prepare@18
== nomad_common.py
   siblings: cards@19
== nomad_route.py
   siblings: map_buckets@32, map_tiles@33, nomad_common@31, optimize_tiles@34, osm_graph@35, osm_pbf@162(fn), route_tiles@36
   string mentions of tree files: 38:route-app.html
== optimize_images.py
   siblings: pictures@18
   string mentions of tree files: 2:pictures.py
== optimize_tiles.py
   siblings: nomad_common@28
   third-party: PIL@31
== osm_extras.py
   third-party: osmium@36
== osm_graph.py
== osm_pbf.py
   siblings: osm_graph@29, route_tiles@299(fn)
   third-party: numpy@26, osmium@27
== pictures.py
   siblings: build_index@49, media_types@50, nomad_common@51
   third-party: PIL@84(fn)
   dynamic: 460:__import__(tool); 450:__import__(mod)
== pmtiles_extract.py
   third-party: pmtiles@31/33
== route_pack.py
   siblings: osm_extras@559(fn), osm_graph@60, osm_pbf@61
   third-party: numpy@58
== route_tiles.py
   siblings: osm_graph@36
== subtitles.py
   siblings: fix_videos@39, nomad_common@38, pictures@40
== tests/_tools.py
   third-party: pmtiles@18(fn)
== tests/test_card_path.py
   siblings: nomad_common@8
   third-party: _tools@7
== tests/test_map_packs.py
   siblings: map_build@22, map_packs@19, nomad_common@18
   third-party: _tools@17
== tests/test_requirements_lock.py
   third-party: _tools@10
   string mentions of tree files: 74:start-linux.sh
== tests/test_translate_pins.py
   siblings: nomad_common@16, translate_packs@17
   third-party: _tools@15
   string mentions of tree files: 184:translate_packs.py, 184:translate_pins.json, 192:pin_translate.py
== translate_packs.py
   siblings: nomad_common@45
   string mentions of tree files: 217:translate_pins.json, 229:translate_pins.json, 2:pin_translate.py, 386:translate_pins.json, 68:translate_pins.json
== zim_engine.py
   siblings: zim_prepare@175(fn)/180(fn)
   string mentions of tree files: 1:zim_indexer.js, 33:zim_indexer.js
== zim_prepare.py
   siblings: nomad_common@42, zim_engine@43
   third-party: compression@46, zstandard@54

== reverse (who imports X)
   add_media: map_packs, nomad-tools
   build_index: add_media, nomad-tools, pictures
   build_map_pack: (nobody)
   cards: nomad_common
   fix_videos: nomad-tools, subtitles
   format_card: nomad-tools
   games_prepare: nomad-tools
   import_zim: nomad-tools
   map_buckets: nomad-tools, nomad_route
   map_build: nomad-tools, test_map_packs
   map_catalog: map_build
   map_packs: nomad-tools, test_map_packs
   map_sizes: map_build
   map_tiles: nomad-tools, nomad_route
   media_types: add_media, games_prepare, pictures
   mp4_rechunk: fix_videos
   nomad-tools: (nobody)
   nomad_common: add_media, build_index, fix_videos, format_card, games_prepare, import_zim, map_buckets, map_build, map_packs, map_tiles, nomad-tools, nomad_route, optimize_tiles, pictures, subtitles, test_card_path, test_map_packs, test_translate_pins, translate_packs, zim_prepare
   nomad_route: (nobody)
   optimize_images: (nobody)
   optimize_tiles: nomad-tools, nomad_route
   osm_extras: map_build, route_pack
   osm_graph: nomad_route, osm_pbf, route_pack, route_tiles
   osm_pbf: nomad_route, route_pack
   pictures: add_media, nomad-tools, optimize_images, subtitles
   pmtiles_extract: build_map_pack, map_build, map_catalog, map_sizes
   route_pack: build_map_pack, map_build, map_catalog
   route_tiles: nomad_route, osm_pbf
   subtitles: nomad-tools
   translate_packs: nomad-tools, pin_translate, test_translate_pins
   zim_engine: import_zim, zim_prepare
   zim_prepare: nomad-tools, zim_engine

== reachable from kept entry points ['add_media', 'pictures', 'fix_videos', 'subtitles', 'build_index', 'format_card', 'optimize_images']
   add_media, build_index, cards, fix_videos, format_card, media_types, mp4_rechunk, nomad_common, optimize_images, pictures, subtitles
== top-level modules NOT reachable from kept entry points
   build_map_pack, games_prepare, import_zim, map_buckets, map_build, map_catalog, map_packs, map_sizes, map_tiles, nomad-tools, nomad_route, optimize_tiles, osm_extras, osm_graph, osm_pbf, pmtiles_extract, route_pack, route_tiles, translate_packs, zim_engine, zim_prepare
== third-party names imported by reachable modules: PIL
```

And on the trial tree after every edit (entry points `nomad-tools,optimize_images`):

```
== reverse (who imports X)
   add_media: nomad-tools
   build_index: add_media, nomad-tools, pictures, test_media_sections
   cards: nomad_common
   fix_videos: nomad-tools, subtitles
   format_card: nomad-tools
   media_types: add_media, pictures, test_media_sections
   mp4_rechunk: fix_videos
   nomad-tools: (nobody)
   nomad_common: add_media, build_index, fix_videos, format_card, nomad-tools, pictures, subtitles
   optimize_images: (nobody)
   pictures: add_media, nomad-tools, optimize_images, subtitles
   subtitles: nomad-tools

== reachable from kept entry points ['nomad-tools', 'optimize_images']
   add_media, build_index, cards, fix_videos, format_card, media_types, mp4_rechunk, nomad-tools, nomad_common, optimize_images, pictures, subtitles
== top-level modules NOT reachable from kept entry points
   
== third-party names imported by reachable modules: PIL
```

## Appendix C. The edit script (makes every edit in section 4; tested on a fresh `git archive` of the baseline)

Run it as `python3 -I appendix_c.py tools/card-tools`, then do the `git rm` lines of section 3, add `tests/test_media_sections.py` (Appendix D), make the README edits in 4.14 by hand, and do 4.17 and section 9 by hand. It exits on the first quote that does not match exactly once.

```python
#!/usr/bin/env python3
"""Apply guide 15's edits to a scratch copy of tools/card-tools (argv[1]). Every replace must
match exactly once, so this doubles as a check that the guide's 'current code' quotes are right."""
import sys, re, os
from pathlib import Path
T = Path(sys.argv[1])

def sub(rel, old, new, count=1):
    p = T / rel
    s = p.read_text(encoding="utf-8")
    n = s.count(old)
    if n != count:
        sys.exit(f"{rel}: expected {count} match(es), found {n} for:\n{old[:200]}")
    p.write_text(s.replace(old, new), encoding="utf-8")

def cut(rel, start, end):
    """delete from the line that starts with `start` up to (not including) the line starting `end`"""
    p = T / rel
    lines = p.read_text(encoding="utf-8").split("\n")
    i = next(k for k, l in enumerate(lines) if l.startswith(start))
    j = next(k for k in range(i + 1, len(lines)) if lines[k].startswith(end))
    p.write_text("\n".join(lines[:i] + lines[j:]), encoding="utf-8")

# ---- 4.1 nomad-tools.py
sub("nomad-tools.py", "import add_media\nimport import_zim\nimport zim_prepare\nimport pictures\nimport fix_videos\nimport subtitles\nimport games_prepare\nimport build_index\nimport map_buckets\nimport map_tiles\nimport map_packs\nimport map_build\nimport optimize_tiles\nimport translate_packs\nimport format_card\n",
    "import add_media\nimport pictures\nimport fix_videos\nimport subtitles\nimport build_index\nimport format_card\n")
sub("nomad-tools.py", '"Copy films, shows, music, books, photos, games and more onto the card. It tells you first if anything won\'t show up."',
    '"Copy films, shows, music and photos onto the card. It tells you first if anything won\'t show up."')
cut("nomad-tools.py", '    ("Add ZIM archives",', '    ("Pictures",')
sub("nomad-tools.py", '"Gallery previews, missing book covers, film stills and smaller covers. Asks before replacing anything."',
    '"Gallery previews, film stills and smaller covers. Asks before replacing anything."')
cut("nomad-tools.py", '    ("Speed up games",', '    ("Rebuild the media index",')
cut("nomad-tools.py", '    ("Download map packs",', '    ("Format a card",')

# ---- 4.2 nomad_common.py
sub("nomad_common.py", "self-contained. It needs only Python (plus Pillow for image work and Node for\nZIM work), not a Nomad Manager install, so it can be copied and run anywhere.",
    "self-contained. It needs only Python (plus Pillow for image work), not a Nomad\nManager install, so it can be copied and run anywhere.")
sub("nomad_common.py", "import json\nimport os\nimport re\nimport shutil\nimport sys\n", "import json\nimport os\nimport sys\n")
sub("nomad_common.py", "    Ordinary log lines scroll above the bar. Also exposes .plan/.step/.pct so it\n    can be handed straight to Nomad Manager's sd/archives.py, which drives those.\n    Falls back",
    "    Ordinary log lines scroll above the bar; .pct moves the bar. Falls back")
cut("nomad_common.py", "    # sd/archives.py interface", "    def pct(")
cut("nomad_common.py", "# card space", "# card discovery and selection")
sub("nomad_common.py", 'for d in ("Movies", "Shows", "Books"))', 'for d in ("Movies", "Shows", "Music", "Gallery"))')
sub("nomad_common.py", "    The card template ships Games, Maps, Archive, Chat, Translate, Cookbook and\n    Workshop hidden, so content added for them is invisible until switched on.\n",
    "    An admin can switch any of Movies, Shows, Music and Gallery off, and content\n    added to a page that is off stays invisible until it is switched back on.\n")

# ---- 4.3 media_types.py (whole-file rewrite of the docstring, constants and buckets)
p = T / "media_types.py"; s = p.read_text()
s = s.replace("    Books     SD_Card_Template/books.html       BOOK_EXTS / AUDIO_EXTS / COMIC_EXTS\n", "")
s = s.replace(s[s.index('    Games     SD_Card'):s.index('Keep it in step')], "\n")
s = s.replace("Archive (ZIM) and Maps are not here. Both need more than a copy\n(an index build, a tile pyramid), so they belong to import_zim and map_tiles.\n",
              "Only these four folders are media sections. Anything else on a card (an old\n/Books, /Games, /Maps ...) is no longer shown by Travel; add_media's check says so.\n")
s = s.replace("# Books accepts .gif and .bmp covers and Movies doesn't, Gallery plays .ogg video\n# and Movies plays .mkv.", "# Gallery accepts .gif and Movies doesn't, Gallery plays .ogg video and Movies\n# plays .avi.")
s = s.replace(s[s.index('IMAGE_BOOK = '):s.index('SUBTITLE = ')], "")
s = s.replace(s[s.index('BOOK = frozenset'):s.index('MUSIC = ')], "")
s = s.replace(s[s.index('RECIPE = frozenset'):s.index('FAT32_MAX')], "\n")
# gallery.html:271 also plays .m4v and .mkv (an older drift, fixed here so the new parity test passes)
s = s.replace('VIDEO_GALLERY = frozenset({".mp4", ".webm", ".ogg", ".mov"})', 'VIDEO_GALLERY = frozenset({".mp4", ".m4v", ".webm", ".ogg", ".mov", ".mkv"})')
s = s.replace(s[s.index('    Bucket(\n        folder="Books"'):s.index('    Bucket(\n        folder="Music"')], "")
s = s.replace(s[s.index('    Bucket(\n        folder="Games"'):s.index(')\n\nBY_FOLDER')], "")
s = s[:s.index('\n\ndef rom_core')] + "\n"
p.write_text(s)

# ---- 4.4 add_media.py
sub("add_media.py", "    python add_media.py ~/rips --to Shows -o /media/me/NOMAD --yes", "    python add_media.py ~/rips --to Shows -o /media/me/Travel --yes")
sub("add_media.py", 'BUILTIN = "builtin"      # the built-in browser games\n', "")
cut("add_media.py", "    # Games is the one page that decides by emulator", "    if ext in bucket.media or not bucket.media:")
cut("add_media.py", "        # An unpacked comic (3+ loose page images", "        for name in sorted(filenames):")
cut("add_media.py", "def _check_maps(root: Path)", "def run_check(")
sub("add_media.py", "\n\n\ndef run_check(", '''# Folders older Travel versions had a section for. Their files are still on the card, but no
# page shows them any more.
RETIRED = ("Books", "Games", "Files", "Cookbook", "Workshop", "Maps", "Archive", "Translate")


def _check_retired(root: Path) -> list[tuple[str, str]]:
    """One line per folder from a section Travel no longer has."""
    out = []
    for name in RETIRED:
        base = root / name
        if not base.is_dir():
            continue
        n = sum(len(fs) for _, _, fs in os.walk(base))
        out.append((nc.c("2", f"  /{name:<9} {n:>4} file(s), not shown by Travel any more"),
                    f"/{name} is from a section Travel no longer has. Its files take up room "
                    f"but nothing shows them. Move them off the card if you want the space."))
    return out


def run_check(''')
sub("add_media.py", "        counts = {SHOWN: 0, ART: 0, COMPANION: 0, BUILTIN: 0, SKIPPED: 0}", "        counts = {SHOWN: 0, ART: 0, COMPANION: 0, SKIPPED: 0}")
sub("add_media.py", "        shown = counts[SHOWN] + counts[BUILTIN] - len(loose)", "        shown = counts[SHOWN] - len(loose)")
sub("add_media.py", "    # Maps and Archive need more than a copy, so they aren't buckets\n    for line, issue in _check_maps(root) + _check_archive(root):",
    "    # folders left from sections Travel no longer has\n    for line, issue in _check_retired(root):")
sub("add_media.py", '''    _ELSEWHERE = {
        "archive": "ZIM archives need their search built too. Use 'Add ZIM "
                   "archives' (python3 import_zim.py).",
        "maps": "Maps need more than a copy. Use 'Download map packs' or "
                "'Download map tiles' (python3 map_tiles.py).",
    }
    if preselect:
        key = preselect.strip().strip("/").lower()
        if key in _ELSEWHERE:
            print(nc.c("1;33", f"  /{key.title()} can't just be copied. {_ELSEWHERE[key]}"))
            return None
''', '''    if preselect:
        key = preselect.strip().strip("/").lower()
        if key in {r.lower() for r in RETIRED}:
            print(nc.c("1;33", f"  Travel no longer has a {key.title()} section, so nothing "
                               f"copied to /{key.title()} would show up. It shows Movies, "
                               f"Shows, Music and Gallery."))
            return None
''')
sub("add_media.py", '    print(nc.c("2", "\\n   ZIM archives and maps have their own menu items,"))\n    print(nc.c("2", "   because they need more than a copy."))\n', "")
sub("add_media.py", "    shown = [p for p in plan if p[2] in (SHOWN, BUILTIN)]", "    shown = [p for p in plan if p[2] == SHOWN]")
sub("add_media.py", 'help="card folder to copy into, like Movies, Shows or Games")', 'help="card folder to copy into: Movies, Shows, Music or Gallery")')

# ---- 4.5 build_index.py (assumes guides 04/05/06/08 take Books, Files, Games, Cookbook, Workshop out of indexWorkerTask)
sub("build_index.py", 'BUCKETS = ["/Shows", "/Music", "/Movies", "/Books", "/Gallery", "/Files", "/Games",\n           "/Cookbook", "/Workshop", "/"]',
    'BUCKETS = ["/Shows", "/Music", "/Movies", "/Gallery", "/"]')
cut("build_index.py", "def is_comic_folder(", "def should_skip_folder(")
sub("build_index.py", '    if norm_path == "/Books":\n        return 0\n    if norm_path.startswith("/Books/"):\n        return 0\n', "")
sub("build_index.py", '                if item.is_dir():\n                    if full_path.startswith("/Books/") and is_comic_folder(item):\n                        continue\n                    sig_data', '                if item.is_dir():\n                    sig_data')
sub("build_index.py", '''                        if item.is_dir():
                            is_comic = full_path.startswith("/Books/") and is_comic_folder(item)
                            comic_attr = ',\\"comic\\":true' if is_comic else ''
                            entry = f'{{"t":"d","n":"{json_escape(name)}","p":"{json_escape(full_path)}"{comic_attr}}}\\n'
                            f.write(entry)
                            if not is_comic:
                                write_entries(item, depth + 1)''', '''                        if item.is_dir():
                            entry = f'{{"t":"d","n":"{json_escape(name)}","p":"{json_escape(full_path)}"}}\\n'
                            f.write(entry)
                            write_entries(item, depth + 1)''')
sub("build_index.py", '    "/Books": ("book subfolders", "Books"),\n', "")
sub("build_index.py", '    "/Files": ("file folders", "Files"),\n    "/Cookbook": ("recipe categories", "Cookbook"),\n    "/Workshop": ("model collections", "Workshop"),\n', "")
sub("build_index.py", '        if bucket == "/Books" and is_comic_folder(sub):\n            continue  # comics browse as a folder, no nested index\n', "")

# ---- 4.6 pictures.py
sub("pictures.py", "The first three only add files. The last two overwrite pictures and ask first.", "The first two only add files. The last one overwrites pictures and asks first.")
cut("pictures.py", "    Covers for books ", "    Stills for films ")
sub("pictures.py", "    Shrink covers         Movies, Shows, Books and Games covers wider than 200 px, in place.\n                          Comics kept as a folder of pages are left alone.\n    Shrink recipe photos  Cookbook photos wider than 800 px, in place.\n",
    "    Shrink covers         Movies and Shows covers wider than 200 px, in place.\n")
sub("pictures.py", "Needs Pillow. Clips, film stills and audiobook art need ffmpeg. PDF covers need\nPyMuPDF or poppler's pdftoppm. Without them those items are skipped and the\nlist says so.",
    "Needs Pillow. Clips and film stills need ffmpeg. Without it those items are\nskipped and the list says so.")
sub("pictures.py", "    ./pictures.py /media/me/NOMAD --jobs previews,covers --yes", "    ./pictures.py /media/me/NOMAD --jobs previews,stills --yes")
sub("pictures.py", "import argparse\nimport io\nimport json\nimport os\nimport posixpath\nimport re\nimport shutil\nimport subprocess\nimport sys\nimport tempfile\nimport zipfile\nimport xml.etree.ElementTree as ET\nfrom concurrent.futures import ThreadPoolExecutor, as_completed\nfrom pathlib import Path\nfrom urllib.parse import unquote\n",
    "import argparse\nimport json\nimport os\nimport re\nimport shutil\nimport subprocess\nimport sys\nfrom concurrent.futures import ThreadPoolExecutor, as_completed\nfrom pathlib import Path\n")
sub("pictures.py", "# covers show at 109x163 on a phone; 200 wide is what Optimize cover images made\nCOVER_W = 200\nCOVER_Q = 75\n# recipe photos show across the recipe's header, the width of the phone\nRECIPE_W = 800\nRECIPE_Q = 78\n",
    "# covers show at 109x163 on a phone; 200 wide is what Optimize cover images made\nCOVER_W = 200\nCOVER_Q = 75\n")
sub("pictures.py", "# Games shows its covers at the same 109x163 as Movies.\n", "")
sub("pictures.py", 'COVER_FOLDERS = [("Movies", -1), ("Shows", 1), ("Books", 1), ("Games", -1)]', 'COVER_FOLDERS = [("Movies", -1), ("Shows", 1)]')
sub("pictures.py", 'AUDIO_ART = {".mp3", ".m4a", ".m4b", ".flac"}\nJOBS = ["previews", "covers", "stills", "shrink", "recipes"]\nOVERWRITES = {"shrink", "recipes"}',
    'JOBS = ["previews", "stills", "shrink"]\nOVERWRITES = {"shrink"}')
cut("pictures.py", "def _cover_from(src, dst: Path) -> bool:", "# video (ffmpeg)")
sub("pictures.py", "def _frame(src: Path, dst: Path, vf: str, at: float | None, art: bool = False) -> bool:\n    \"\"\"One frame of src through the filter vf, as a JPEG at dst. art: the picture an\n    audio file carries instead of a moment of video.\"\"\"",
    "def _frame(src: Path, dst: Path, vf: str, at: float | None) -> bool:\n    \"\"\"One frame of src through the filter vf, as a JPEG at dst.\"\"\"")
sub("pictures.py", "        for start in ([None] if art else [at, 0.0] if at else [0.0]):", "        for start in ([at, 0.0] if at else [0.0]):")
sub("pictures.py", '            cmd += ["-i", str(src)]\n            if art:\n                cmd += ["-an", "-map", "0:v:0"]\n', '            cmd += ["-i", str(src)]\n')
sub("pictures.py", "_VF_ART = f\"scale='min({COVER_W},iw)':-2\"\n", "")
# covers-for-books block: from its header to the stills header, keeping _image_stems
cut("pictures.py", "# covers for books", "# stills for films")
sub("pictures.py", "# stills for films\n", '''def _image_stems(d: Path, exts=mt.IMAGE_MOVIE) -> set[str]:
    try:
        return {f.stem.lower() for f in d.iterdir() if f.is_file() and f.suffix.lower() in exts}
    except OSError:
        return set()


# stills for films
''')
sub("pictures.py", '    """Pictures under folder, to max_depth. A comic kept as a folder of pages is\n    skipped: its pages are the book, not covers."""',
    '    """Pictures under folder, to max_depth."""')
sub("pictures.py", "        elif item.is_dir() and (max_depth == -1 or depth < max_depth) \\\n                and not build_index.is_comic_folder(item):",
    "        elif item.is_dir() and (max_depth == -1 or depth < max_depth):")
cut("pictures.py", "def _plan_recipes(root: Path)", "def _shrink(")
sub("pictures.py", '''    covers = _plan_book_covers(root)
    # what this computer can't make is left out, and the list says why
    cant = {"pdf": not _pdf_tool(), "audiobook": not FFMPEG}
    return {"previews": _plan_previews(root),
            "covers": [j for j in covers if not cant.get(j[0])],
            "covers_cant": {k: _count(covers, k) for k, no in cant.items() if no and _count(covers, k)},
            "stills"''', '''    # what this computer can't make is left out, and the list says why
    return {"previews": _plan_previews(root),
            "stills"''')
sub("pictures.py", '            "shrink": _plan_shrink(root, shrink_dirs), "recipes": _plan_recipes(root)}', '            "shrink": _plan_shrink(root, shrink_dirs)}')
cut("pictures.py", "    covers = plan[\"covers\"]", "    st = plan[\"stills\"]")
sub("pictures.py", '''    rows.append(("recipes", "Shrink recipe photos", len(plan["recipes"]),
                 f"{len(plan['recipes'])} wider than {RECIPE_W} px", "replaces them" if plan["recipes"] else ""))
''', "")
sub("pictures.py", "covers in Movies, Shows, Books and Games  →", "covers in Movies and Shows  →")
cut("pictures.py", '        if "recipes" in chosen:', '        if input("Type')
cut("pictures.py", '        if "covers" in chosen:', '        if "stills" in chosen:')
cut("pictures.py", '        if "recipes" in chosen:', '    except KeyboardInterrupt:')
sub("pictures.py", '    if {"covers", "stills"} & set(chosen):', '    if "stills" in chosen:')
sub("pictures.py", 'description="Gallery previews, missing covers and smaller pictures on a Travel card.', 'description="Gallery previews, film stills and smaller covers on a Travel card.')
sub("pictures.py", 'help="for shrink, only these folders out of Movies,Shows,Books,Games")', 'help="for shrink, only these folders out of Movies,Shows")')

# ---- 4.7 optimize_images.py
sub("optimize_images.py", "optimize_images: shrink the cover art in Movies, Shows and Books, in place.", "optimize_images: shrink the cover art in Movies and Shows, in place.")
sub("optimize_images.py", "Gallery previews, covers for books that have none, and stills for films.", "Gallery previews and stills for films.")
sub("optimize_images.py", "--dirs Movies,Books", "--dirs Movies")
sub("optimize_images.py", 'description="Shrink the covers in Movies, Shows and Books on a Travel card.', 'description="Shrink the covers in Movies and Shows on a Travel card.')
sub("optimize_images.py", 'help="folders split by commas, like Movies,Books (all three if you leave it out)")', 'help="folders split by commas, like Movies,Shows (both if you leave it out)")')
sub("optimize_images.py", 'help="all three folders (this is the default)")', 'help="both folders (this is the default)")')

# ---- 4.8 fix_videos.py (only together with the firmware's NomadHealth.h:342, guide 06)
sub("fix_videos.py", 'CARD_FOLDERS = ("Movies", "Shows", "Gallery", "Files")', 'CARD_FOLDERS = ("Movies", "Shows", "Gallery")')

# ---- 4.9 format_card.py (comments only)
sub("format_card.py", "exFAT has no 4GB per-file limit and copes with the huge number of small\nfiles a map region holds. Clusters are 4KB so those little files don't\nwaste space,",
    "exFAT has no 4GB per-file limit and copes with lots of small files (covers,\nsubtitles, seek previews, the media index). Clusters are 4KB so those little\nfiles don't waste space,")
sub("format_card.py", '"""4K keeps map tiles from wasting space;', '"""4K keeps small files from wasting space;')

# ---- 4.10 dev/cardzip.py
sub("dev/cardzip.py", '''What goes in the zip, under one Travel-Card-Tools/ folder:
  - every file git tracks under tools/card-tools/, with the working tree's bytes, except the
    repo-only ones (this dev/ folder, tests/, the build, check and test scripts, .gitignore)
  - zim/nomad-zim.js and zim/fzstd.min.js, copied from SD_Card_Template/assets/, so the card's
    reader and the tools' reader have one source
  - zim/pins.json, the sha256 of those two, for zim_indexer.js to check before it loads them
''', '''What goes in the zip, under one Travel-Card-Tools/ folder: every file git tracks under
tools/card-tools/, with the working tree's bytes, except the repo-only ones (this dev/ folder,
tests/, the build, check and test scripts, .gitignore).
''')
sub("dev/cardzip.py", 'ASSETS = os.path.join(REPO, "SD_Card_Template", "assets")\n', "")
sub("dev/cardzip.py", '''# Copied in from the card template at build time. They must not also sit in tools/card-tools/,
# or there would be two sources again.
FROM_TEMPLATE = {"zim/nomad-zim.js": "nomad-zim.js", "zim/fzstd.min.js": "fzstd.min.js"}
PINS = "zim/pins.json"

''', "")
sub("dev/cardzip.py", '''    for rel, exe in tracked_files().items():
        if rel in FROM_TEMPLATE or rel == PINS:
            die("tools/card-tools/%s is made from SD_Card_Template/assets at build time; "
                "remove it from tools/card-tools" % rel)
        p = os.path.join''', '''    for rel, exe in tracked_files().items():
        p = os.path.join''')
sub("dev/cardzip.py", '''            files.append((rel, f.read(), exe))
    pins = {}
    for rel, name in FROM_TEMPLATE.items():
        with open(os.path.join(ASSETS, name), "rb") as f:
            data = f.read()
        files.append((rel, data, False))
        pins[name] = hashlib.sha256(data).hexdigest()
    files.append((PINS, (json.dumps(pins, indent=2, sort_keys=True) + "\\n").encode("utf-8"), False))
    files.sort''', '''            files.append((rel, f.read(), exe))
    files.sort''')
sub("dev/cardzip.py", "import io\nimport json\nimport os\n", "import io\nimport os\n")
sub("dev/cardzip.py", '        print("cardzip: %s does not match tools/card-tools/ and SD_Card_Template/assets:" % a.zip)', '        print("cardzip: %s does not match tools/card-tools/:" % a.zip)')

# ---- 4.11 build-zip.sh / check-zip.sh / run.sh
sub("build-zip.sh", "# The zip holds every file git tracks here (minus dev/, tests/ and these scripts), plus the\n# card template's assets/nomad-zim.js and fzstd.min.js and a zim/pins.json with their sha256.\n# Its bytes depend only on those files and one date: SOURCE_DATE_EPOCH if set, otherwise the\n# last commit's time. Run it after any change here or to those two assets, and put the new zip\n",
    "# The zip holds every file git tracks here (minus dev/, tests/ and these scripts). Its bytes\n# depend only on those files and one date: SOURCE_DATE_EPOCH if set, otherwise the last\n# commit's time. Run it after any change here, and put the new zip\n")
sub("check-zip.sh", "# Fail if SD_Card_Template/Travel-Card-Tools.zip is not what build-zip.sh makes from this folder\n# and the card template's assets (plan 6.4 §4.3.1, 6.7 §4.9).", "# Fail if SD_Card_Template/Travel-Card-Tools.zip is not what build-zip.sh makes from this folder\n# (plan 6.4 §4.3.1, 6.7 §4.9).")
sub("run.sh", "# workstreams add\"). Needs python3, node and git.", "# workstreams add\"). Needs python3 and git.")
sub("run.sh", 'echo "== zim_indexer.js loads only its own pinned reader"\nnode "$here/tests/indexer_test.js"\n', "")
sub("run.sh", 'echo "== the Python tools\' unit tests (paths on the card, ...)"', 'echo "== the Python tools\' unit tests"')

# ---- 4.12 requirements
sub("requirements.txt", 'osmium>=4.0        # reading OpenStreetMap extracts: directions, search, addresses, trails\npmtiles>=3.4       # cutting map tiles out of Protomaps builds\nnumpy>=1.24        # road network building\nPillow>=10.0       # cover images\nzstandard>=0.22; python_version < "3.14"   # Speed up archives (Python 3.14 has zstd built in)\n',
    'Pillow>=10.0       # Gallery previews, film stills, smaller covers, seek previews\n')
lk = T / "requirements.lock"; L = lk.read_text().split("\n")
lk.write_text("\n".join(L[0:2] + L[590:954]) + "\n")

# ---- 4.13 tests/_tools.py
p = T / "tests/_tools.py"; s = p.read_text()
s = s.replace('With -I, Python doesn\'t put the tools\' folder on sys.path, so this does. It also stands in\nfor the pmtiles library when it isn\'t installed (CI has only the standard library): the map\nmodules import it at the top, and the tests never call into it.\n',
              "With -I, Python doesn't put the tools' folder on sys.path, so this does.\n")
s = s[:s.index("\n\ndef stub_pmtiles")] + "\n"
s = s.replace("import os\nimport sys\nimport types\n", "import os\nimport sys\n")
p.write_text(s)
print("main edits applied")
# ---- 4.4 follow-ups found by pyflakes: json was only for the Maps/Archive checks, stem only for Games
sub("add_media.py", "import argparse\nimport json\nimport os\n", "import argparse\nimport os\n")
sub("add_media.py", '    stem = name.rsplit(".", 1)[0] if ext else name\n', "")
print("follow-ups applied")
```

## Appendix D. `tools/card-tools/tests/test_media_sections.py` (new)

```python
"""The card tools know exactly the four media sections, and stay in step with the pages and
the firmware's indexer (media-only cleanup, guide 15)."""
import importlib.util
import os
import re
import unittest

import _tools

import build_index
import media_types as mt

REPO = os.path.dirname(os.path.dirname(_tools.TOOLS))
TEMPLATE = os.path.join(REPO, "SD_Card_Template")
INO = os.path.join(REPO, "firmware", "JcorpNomadProject", "JcorpNomadProject.ino")


def page_list(page, const):
    with open(os.path.join(TEMPLATE, page), encoding="utf-8") as f:
        m = re.search(r"const %s\s*=\s*\[([^\]]*)\]" % const, f.read())
    return frozenset(re.findall(r"'(\.[a-z0-9]+)'", m.group(1)))


class SectionsTest(unittest.TestCase):
    def test_four_buckets(self):
        self.assertEqual([b.folder for b in mt.BUCKETS], ["Movies", "Shows", "Music", "Gallery"])

    def test_menu_has_only_media_jobs(self):
        spec = importlib.util.spec_from_file_location("nomad_tools", os.path.join(_tools.TOOLS, "nomad-tools.py"))
        m = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(m)
        self.assertEqual([t for t, _, _ in m.MENU], ["Add media", "Check the card", "Pictures", "Fix videos",
                                                     "Subtitles", "Rebuild the media index", "Format a card"])

    def test_extensions_match_the_pages(self):
        self.assertEqual(mt.VIDEO_MOVIE, page_list("movies.html", "VIDEO_EXTS"))
        self.assertEqual(mt.IMAGE_MOVIE, page_list("movies.html", "IMAGE_EXTS"))
        self.assertEqual(mt.SUBTITLE, page_list("movies.html", "SUB_EXTS"))
        self.assertEqual(mt.VIDEO_MOVIE, page_list("shows.html", "VIDEO_EXTS"))
        self.assertEqual(mt.MUSIC, page_list("songs.html", "AUDIO_EXTS"))
        self.assertEqual(mt.IMAGE_GALLERY, page_list("gallery.html", "IMAGE_EXTS"))
        self.assertEqual(mt.VIDEO_GALLERY, page_list("gallery.html", "VIDEO_EXTS"))

    def test_index_buckets_match_the_firmware(self):
        with open(INO, encoding="utf-8") as f:
            m = re.search(r"void indexWorkerTask\(void \*param\) \{\s*const char \*buckets\[\] = \{([^}]*)\}", f.read())
        fw = re.findall(r'"([^"]*)"', m.group(1))
        self.assertEqual(build_index.BUCKETS, fw)


if __name__ == "__main__":
    unittest.main()
```

## Appendix E. Trial results (scratch copy; firmware unchanged)

```
$ python3 -I trial_edits.py tools/card-tools        -> main edits applied / follow-ups applied
$ bash tools/card-tools/build-zip.sh                -> wrote SD_Card_Template/Travel-Card-Tools.zip (284148 bytes, 26 entries; README not yet rewritten)
$ bash tools/card-tools/run.sh   (full output; the one failure is the firmware-parity check, expected until .ino:5851 changes)
== the committed Travel-Card-Tools.zip matches tools/card-tools/
cardzip: OK, SD_Card_Template/Travel-Card-Tools.zip is byte-identical to a rebuild (26 entries)
== the Python tools' unit tests
..F....
======================================================================
FAIL: test_index_buckets_match_the_firmware (test_media_sections.SectionsTest.test_index_buckets_match_the_firmware)
----------------------------------------------------------------------
Traceback (most recent call last):
  File "/tmp/claude-0/-home-user-travel/0e8f1b1d-e67c-5d5a-a860-4bf3e8a5e6de/scratchpad/agents/15/trial/tools/card-tools/tests/test_media_sections.py", line 48, in test_index_buckets_match_the_firmware
    self.assertEqual(build_index.BUCKETS, fw)
    ~~~~~~~~~~~~~~~~^^^^^^^^^^^^^^^^^^^^^^^^^
AssertionError: Lists differ: ['/Sh[24 chars]', '/Gallery', '/'] != ['/Sh[24 chars]', '/Books', '/Gallery', '/Files', '/Games', '[24 chars] '/']

First differing element 3:
'/Gallery'
'/Books'

Second list contains 5 additional elements.
First extra element 5:
'/Files'

- ['/Shows', '/Music', '/Movies', '/Gallery', '/']
+ ['/Shows',
+  '/Music',
+  '/Movies',
+  '/Books',
+  '/Gallery',
+  '/Files',
+  '/Games',
+  '/Cookbook',
+  '/Workshop',
+  '/']

----------------------------------------------------------------------
Ran 7 tests in 0.029s

FAILED (failures=1)

$ uvx pyflakes *.py dev/*.py tests/*.py   (all four are older than this change)
cards.py:142:5: 'ctypes.wintypes' imported but unused
media_types.py:25:1: 'dataclasses.field' imported but unused
nomad-tools.py:72:15 / 73:15, nomad_common.py:155:11: f-string is missing placeholders

$ add_media.py --check -o FAKECARD   (Movies with Dune.mp4+Dune.jpg+book.epub, Shows/loose.mp4, Music, Gallery, Books, Games, Maps)
  /Movies       1 shown   1 cover, 1 not shown
       skipped: book.epub  (the Movies page doesn't show .epub files)
  /Shows        1 shown
       loose: loose.mp4
  /Music        1 shown
  /Gallery      1 shown
  /Books        1 file(s), not shown by Travel any more
  /Games        1 file(s), not shown by Travel any more
  /Maps         0 file(s), not shown by Travel any more
$ add_media.py b.epub --to Books -o FAKECARD --yes
  Travel no longer has a Books section, so nothing copied to /Books would show up. It shows Movies, Shows, Music and Gallery.
  Cancelled.   (exit 1)
$ pictures.py FAKECARD --check
  1. Gallery previews       1 to make         adds about 25.0 KB
  2. Stills for films       1 show with no cover
  3. Shrink covers          1 wider than 200 px   replaces them
$ build_index.py FAKECARD  -> Gallery, Movies, Music, Shows, root .index.ndjson + Shows__Show1.nested.ndjson; "in 5 folder(s)"
$ nomad-tools.py (card typed in) -> 1 Add media, 2 Check the card, 3 Pictures, 4 Fix videos, 5 Subtitles, 6 Rebuild the media index, 7 Format a card

Baseline, same scratch method: cardzip OK (72 entries); indexer_test: 10 passed, 0 failed; Ran 29 tests ... OK
```
