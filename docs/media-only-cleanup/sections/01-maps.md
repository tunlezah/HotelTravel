# 01 Maps: removal guide

Baseline commit `ecaa43cd209c3cfedd163482529b4a0f952d3acd` (branch `claude/eloquent-cannon-q4twuw`), researched 2026-11-29.
Every line number below refers to that commit.

**Summary.**
- **What goes:** the Maps page (`maps.html`, MapLibre/WebGL) and its Leaflet fallback (`maps-basic.html`), the 801 vendored map assets (`assets/maps/`, `assets/leaflet/`), the Washington DC sample (`Maps/dc/`, 188 files), the firmware's `/api/maps-list` route, `/maps` page route, the `maps` menu/page key, the `.pmtiles`/`/Maps/*.bin` Range rule and the `SK_MAPS` screen kind, plus 15 card-tool modules, 4 tool assets, 5 screenshots, 2 tests and 3 pip requirements (osmium, pmtiles, numpy, which also pull in requests/urllib3/idna/certifi/charset-normalizer).
- **How big:** 991 tracked files deleted from `SD_Card_Template` (10.8 MB); 803 of them sit in the signed interface list. 26 tracked files deleted under `tools/card-tools/`. 26 files edited: 3 only if optional module S is done (status screen), 2 optional (`nomad-icons.js`, `guardtest.cpp`). 2 files regenerated (the zip, the requirements lock), plus 1 more regenerated (`nomad_status_icons.c`) with module S. One route removed (`GET /api/maps-list`) and two page aliases (`/maps`, `/maps.html`).
- **Biggest risk:** the release pipeline. CI's `interface` job runs `ui-manifest.py build --previous <last published list>`, so every one of the 803 listed map files becomes a "remove". That is over the 512-remove limit (`tools/ui-manifest.py:40`, `NomadUiManifest.h:37`). The first tag after this change **fails to build its interface list**, and field cards can't get the update until §7's decision is made and implemented.
- **Second risk (crosses every guide):** `/config/usage.json` stores page counts as a **positional array** indexed by `kMenuPages`. Taking `"maps"` out of that array moves every later page's all-time count onto the wrong page. The fix is in §4.1.
- The brief is wrong on one point: deleting `map_packs.py` does **not** make `tools/updatecfg/check.sh` fail. The check is wrapped in `if [ -f "$mp" ]` (`check.sh:138`), so it is silently skipped. The block should still be deleted (§4.6).

---

## 1. What this feature is

**Visitor.** A "Maps" tile on the home screen (`menu.html:244`). It shows only when the card has at least one `/Maps/<id>/manifest.json` and the page isn't hidden. The template's `.system-ui.json` hides it. The tile opens `/maps`, the full map page, which offers:
- Search over places, addresses and waypoints.
- Chips for Directions, Nearby, Waypoints and "How far can I get".
- Turn-by-turn navigation with voice (`speechSynthesis`, `nomad-maps.js:1411-1412`), GPS (`navigator.geolocation.watchPosition`, `nomad-maps.js:1360`) and rerouting.
- Hiking trails, map styles and coordinate formats (lat/lon, DMS, UTM, MGRS: `nomad-coords.js`).

Phones without WebGL2 or module scripts are redirected to `/maps-basic.html` (`maps.html:15-25`, `:299-300`). That page draws the same packs with Leaflet, with no search or directions.

**Admin.**
- The Pages table lists "Maps" (`admin.js:1634`).
- Activity lists Maps page opens (`admin.js:2693`).
- The device screen's card-scan ring has a teal "Maps" kind (`NomadStatus.cpp:66,80,177`).
- The card tools have five map jobs (`nomad-tools.py:60-74`), and "Check the card" reports `/Maps` (`add_media.py:201-253`).

**End to end.**
1. `maps.html` loads `/assets/maps/{pmtiles,basemaps,nomad-route,nomad-overzoom,nomad-coords}.js`, then the module `/assets/maps/nomad-maps.js`. That module imports `./maplibre-gl.mjs`, which loads `maplibre-gl-shared.mjs` and starts `maplibre-gl-worker.mjs` (`SOURCE.txt`).
2. `GET /api/maps-list` (`JcorpNomadProject.ino:7272` → `handleMapsList` `:4347` → `mapsListJson` `:4219`) lists `/Maps/<id>/manifest.json` (at most 160).
3. The page fetches each manifest, then reads `.pmtiles`, `routing/roads.idx|roads.bin`, `places/*.tsv`, trails and similar files by byte range through `/media?file=` (`handleRangeRequest`). Plain `/Maps/...*.bin` and any `*.pmtiles` URL are also sent to `handleRangeRequest` from `onNotFound` (`:7404-7405`).
4. Glyphs come from `/assets/maps/fonts/{fontstack}/{range}.pbf` and sprites from `/assets/maps/sprites/v4/*` (`nomad-maps.js:223-224`). Both are served by the generic `/assets/*` route (`:7281-7296`, MIME fallback `application/octet-stream`).
5. Older raster regions (like the `Maps/dc` sample: `tiles/{z}/{x}/{y}.jpg`) are drawn as a raster layer.
6. The home screen learns that Maps has content from `GET /api/menu` → `menuFeaturesRefresh` (`:4312`, `menuDirHas("/Maps", MENU_MAP)`). With older firmware it falls back to `probeMaps()` → `/api/maps-list` (`menu.html:410-419`).
7. Map packs reach the card through the PC card tools:
   - `map_packs.py` downloads from `NOMAD_PACKS_INDEX`, defaulting to upstream `nomadflash.jcorptech.net`.
   - `map_build.py`/`map_catalog.py` build packs from OpenStreetMap with osmium, numpy and pmtiles.
   - `map_tiles.py` pulls raster tiles (USGS).
   - `nomad_route.py` builds a self-contained Leaflet routing app at `/Maps/<id>/index.html` from `assets/route-app.html`.

**Browser state the feature leaves behind:**
- `localStorage` keys `nomad-maps-prefs`, `nomad-maps-view`, `nomad-maps-recent`, `nomad-maps-pins` and `nomad-maps-trip` (`nomad-maps.js:17-18,25,323,333,468,472,487,1082,1420`; `maps-basic.html:274,342,355`).
- `sessionStorage` keys `nomadLoadGuard:/maps.html` and `nomadLoadGuard:/maps-basic.html` (the load guard on line 6 of both pages).
- No service worker and no IndexedDB. MapLibre starts a same-origin module worker.
- No firmware Permissions-Policy or CSP header is specific to the map pages (searched: `Permissions-Policy|geolocation|Feature-Policy|worker-src` in `firmware/`, no hits).

---

## 2. Inventory

| Path | Action | What | Evidence |
|---|---|---|---|
| `SD_Card_Template/maps.html` | DELETE | full map page (302 lines) | read in full |
| `SD_Card_Template/maps-basic.html` | DELETE | Leaflet fallback (366 lines) | read in full |
| `SD_Card_Template/assets/maps/` | DELETE (792 files, 4,056,474 B) | MapLibre, PMTiles, basemaps, Nomad map JS, sprites (9), fonts (769) | `git ls-files`; `SOURCE.txt`; §3 |
| `SD_Card_Template/assets/leaflet/` | DELETE (9 files, 298,494 B) | Leaflet 1.9.4, protomaps-leaflet | `git ls-files`; §3 |
| `SD_Card_Template/Maps/` | DELETE (188 files, 6,398,629 B) | DC sample: `dc/manifest.json` + 187 `.jpg` tiles | `Maps/dc/manifest.json` read |
| `SD_Card_Template/menu.html` | EDIT | Maps tile, icon CSS, probe, tile keys | `:118,244,264,394-419,1247,1413,1429,1483-1490` |
| `SD_Card_Template/admin.js` | EDIT | `UI_PAGES` entry; Usage `NAMES` entry | `:1634`, `:2693` |
| `SD_Card_Template/.system-ui.json` | EDIT | `"maps"` in `hiddenPages` | line 1 |
| `SD_Card_Template/nomad-icons.js` | EDIT (optional) | 13 icons only Maps uses | `:40-41,43-47,49-54` |
| `SD_Card_Template/Travel-Card-Tools.zip` | REGENERATE | drops 24 map entries | `unzip -l`; `build-zip.sh` |
| `SD_Card_Template/archive.html` | KEEP-SHARED (owned by 02) | `szRegions()` calls `/api/maps-list`; `isMapAppPage` | `:1915-1940` |
| `firmware/JcorpNomadProject/JcorpNomadProject.ino` | EDIT | page key, page files, maps-list, menu JSON, page route, Range rule, file rule, `.mbtiles`, comments | `:2471,2479,2529,4052,4216-4262,4269,4278,4312,4347-4352,7269,7272,7342,7391-7392,7405,7414` |
| `firmware/JcorpNomadProject/NomadUsage.h` | EDIT | positional `pages` array → keyed (cross-guide fix) | `:25,32,104-105,148-149` |
| `firmware/JcorpNomadProject/NomadGuard.h` | EDIT (comment) | "Maps" in the write-rule comment | `:373` |
| `firmware/JcorpNomadProject/NomadStatus.h` | EDIT (module S) | `SK_MAPS`, `STATUS_SEGS 13` | `:31,34` |
| `firmware/JcorpNomadProject/NomadStatus.cpp` | EDIT (module S) | icon decl, `kKinds`, colour, folder map | `:29,66,80,177` |
| `firmware/JcorpNomadProject/nomad_status_icons.c` | REGENERATE (module S) | `nomad_icon_k_maps` | `:1984-2009` |
| `tools/screen/icons/k-maps.svg` | DELETE (module S) | source of `nomad_icon_k_maps` | `icongen.py:52-53` |
| `tools/screen/preview/preview.cpp` | EDIT (module S) | uses `SK_MAPS` | `:80,82` |
| `tools/card-tools/build_map_pack.py` | DELETE | map tool | import graph §3.4 |
| `tools/card-tools/map_buckets.py` | DELETE | map tool | §3.4 |
| `tools/card-tools/map_build.py` | DELETE | map tool | §3.4 |
| `tools/card-tools/map_catalog.py` | DELETE | map tool | §3.4 |
| `tools/card-tools/map_packs.py` | DELETE | map tool | §3.4 |
| `tools/card-tools/map_sizes.py` | DELETE | map tool | §3.4 |
| `tools/card-tools/map_tiles.py` | DELETE | map tool | §3.4 |
| `tools/card-tools/nomad_route.py` | DELETE | routing-app builder | §3.4 |
| `tools/card-tools/optimize_tiles.py` | DELETE | tile shrinker | §3.4 |
| `tools/card-tools/osm_extras.py` | DELETE | OSM reader | §3.4 |
| `tools/card-tools/osm_graph.py` | DELETE | OSM road graph | §3.4 |
| `tools/card-tools/osm_pbf.py` | DELETE | OSM PBF reader | §3.4 |
| `tools/card-tools/pmtiles_extract.py` | DELETE | pmtiles cutter | §3.4 |
| `tools/card-tools/route_pack.py` | DELETE | NRG3 builder | §3.4 |
| `tools/card-tools/route_tiles.py` | DELETE | routing tiles | §3.4 |
| `tools/card-tools/assets/map-buckets.json` | DELETE | data for `map_buckets.py` | only `map_buckets.py` + zip name it |
| `tools/card-tools/assets/map-coverage.json` | DELETE | data for `map_buckets.py` | same |
| `tools/card-tools/assets/map-sizes.bin.z` | DELETE (1,175,021 B) | data for `map_sizes.py` | same |
| `tools/card-tools/assets/route-app.html` | DELETE | template for `nomad_route.py` | `nomad_route.py:38` |
| `tools/card-tools/docs/screens/71-map-tiles-download.png` | DELETE | screenshot | README `:198` only |
| `tools/card-tools/docs/screens/73-map-sizes-sets.png` | DELETE | screenshot | README `:219` only |
| `tools/card-tools/docs/screens/76-shrink-map-tiles.png` | DELETE | screenshot | README `:224` only |
| `tools/card-tools/docs/screens/79-build-maps-what-it-gets.png` | DELETE | screenshot | README `:211` only |
| `tools/card-tools/docs/screens/80-build-maps-run.png` | DELETE | screenshot | README `:213` only |
| `tools/card-tools/tests/test_map_packs.py` | DELETE | map tests | imports `map_build`, `map_packs` |
| `tools/card-tools/tests/test_card_path.py` | DELETE | tests `nomad_common.card_path` (map-only) | read `:1-111` |
| `tools/card-tools/nomad-tools.py` | EDIT | 5 imports, 5 menu jobs | `:24-28,60-74` |
| `tools/card-tools/nomad_common.py` | EDIT | delete map path confinement and `CardSpace`; words | `:139-213,215-308,14,379` |
| `tools/card-tools/add_media.py` | EDIT | `_check_maps`, its call, `_ELSEWHERE["maps"]`, prompt text | `:201-253,353-354,389-390,405-406` |
| `tools/card-tools/media_types.py` | EDIT (words) | docstring | `:25-26` |
| `tools/card-tools/format_card.py` | EDIT (words) | docstring and comment cite map tiles | `:5-7,36` |
| `tools/card-tools/tests/_tools.py` | EDIT | `stub_pmtiles` (only `test_map_packs` called it) | `:3-5,9,16-28` |
| `tools/card-tools/requirements.txt` | EDIT | drop osmium, pmtiles, numpy | `:8-10` |
| `tools/card-tools/requirements.lock` | REGENERATE | drop osmium, pmtiles, numpy, requests, urllib3, idna, certifi, charset-normalizer | lock read |
| `tools/card-tools/README.md` | EDIT | jobs 10-14, Maps rows, map region format | §9 |
| `tools/card-tools/docs/screens/02-main-menu.png`, `20-check-card-fresh.png` | KEEP (stale) | show map jobs and `/Maps`; can't be regenerated | viewed |
| `tools/card-tools/tests/test_requirements_lock.py` | KEEP | still passes (checks lock ⊇ txt only) | read in full |
| `tools/updatecfg/check.sh` | EDIT | map-pack check block and header lines | `:15-16,136-145` |
| `tools/guardtest/guardtest.cpp` | EDIT (optional) | `/Maps/...` and `/maps-basic.html` fixture strings | `:217,322` |
| `tools/uitest/make_vectors.py`, `tools/uitest/uitest.cpp`, `tools/pagetest/ui_update_test.mjs` | KEEP (fixture) or EDIT in lockstep | synthetic path `/assets/maps/fonts/Noto Sans Medium/0-255.pbf` | `:35`, `:117`, `:24` |
| `README.md` | EDIT | `:49,52,75,184,190,274-277,302,311` | §9 |
| `docs/INSTALL.md` | EDIT | `:694,698-699,700,714-715,719,747` | §9 |
| `THIRD-PARTY-NOTICES.md` | EDIT | `:43-49,90,105-110` | §9 |
| `todo.md` | EDIT | §6 `:144-158`, §7 `:169`, `:245-248` | §9 |
| `todo-plan.md` | EDIT (status note) | `:387-410,529,605,627,635,644,654` | §9 |
| `docs/security-fixes/*` | KEEP (dated records) | 6.4, U, README D9, 6.2, 6.5, 6.6 | §9 |
| `tools/ui-removed.txt` | EDIT | §7 decision | §7 |
| `LICENSING.md` | no change | no map mention (searched) | grep: 0 hits |

---

## 3. Whole files and folders to delete

### 3.1 Web pages and assets (`SD_Card_Template`, 991 tracked files, 10,797,231 bytes)

| Folder/file | Files | Bytes | Listed in a signed interface list? |
|---|---|---|---|
| `maps.html` | 1 | 21,988 | yes |
| `maps-basic.html` | 1 | 21,646 | yes |
| `assets/maps/` | 792 (fonts 769: 3 × 256 `.pbf` + `OFL.txt`; sprites 9; 14 JS/CSS/MJS/licence/source) | 4,056,474 | yes, all 792 |
| `assets/leaflet/` | 9 (`leaflet.js`, `leaflet.css`, `protomaps-leaflet.js`, `protomaps-leaflet.LICENSE.txt`, 5 PNG images) | 298,494 | yes, all 9 |
| `Maps/` | 188 (`dc/manifest.json`, 187 `dc/tiles/{10..14}/x/y.jpg`) | 6,398,629 | **no** (not an interface path: `ui-manifest.py:72-80` lists `/assets/**`, `/emulatorjs/**` and root files with an extension) |

**Exact count, measured** by running `ui-manifest.py`'s own `select()` on a copy of the baseline template: the list holds 919 files today, 803 of them under these paths (792 + 9 + 2). After removal it holds 116 (if no other guide is applied). Of the 991 deleted tracked files, **803 would be in a signed interface list** and **188 (`Maps/`) would not**.

**Proof nothing kept loads them (Pass D).**
- A repo-wide `git grep` for `assets/maps|assets/leaflet|maplibre|pmtiles\.js|protomaps-leaflet|leaflet\.(js|css)|nomad-(maps|route|overzoom|coords)|basemaps\.js` outside the two folders returned only:
  - `maps.html` and `maps-basic.html` (deleted).
  - `tools/card-tools/assets/route-app.html:15,18,1056` (deleted).
  - `archive.html:1920`: the string `'maplibre-gl.js'` used to *detect* a ZIM's map-app page. It is not a load, and Archive is removed by guide 02.
  - `THIRD-PARTY-NOTICES.md:43-49` (edited).
  - The test fixtures `uitest`/`pagetest` (a synthetic path string, not a load).
  - Dated docs.
- Kept pages checked by name: `movies.html`, `shows.html`, `music.html`, `songs.html`, `playlist.html`, `queue.html`, `gallery.html`, `menu.html`, `index.html`, `appleindex.html`, `admin.html`, `admin.js`, `filebrowser.html`, `theme-customization-ui.html`, `master.css`, `nomad-utils.js`, `theme-boot.js`, `theme-manager.js`, `nomad-icons.js`, `assets/nomad-cast.js`, `assets/nomad-files.js`, `assets/nomad-marks.js`. None references `assets/maps`, `assets/leaflet`, `maplibre`, `leaflet` or `pmtiles` (from the grep above plus a case-insensitive word-boundary grep for `maps?|pmtiles|leaflet|maplibre|protomaps|basemap|openstreetmap|osm|routing|geolocation|waypoint`, 98 hits, all false positives such as `.map(`/`new Map`, or listed in §4/§5).
- `.mjs` MIME (`JcorpNomadProject.ino:6416,6439`) and the `no-cache` rule for `/assets/**/nomad-*.js` (`:6533-6538`) are generic. `.mjs` is still used by `assets/foliate/vendor/pdf.mjs` (`:7283` comment; owned by guide 05). KEEP.
- `Maps/` sample: only `/api/maps-list`, `menuDirHas("/Maps")`, the onNotFound `/Maps` rules and the status-screen folder map name `/Maps`, all removed below. The template README text naming `Maps/dc/` is `docs/INSTALL.md:698-699` and `THIRD-PARTY-NOTICES.md:90`.

### 3.2 Card tools (26 tracked files)

- 15 modules: `build_map_pack.py`, `map_buckets.py`, `map_build.py`, `map_catalog.py`, `map_packs.py`, `map_sizes.py`, `map_tiles.py`, `nomad_route.py`, `optimize_tiles.py`, `osm_extras.py`, `osm_graph.py`, `osm_pbf.py`, `pmtiles_extract.py`, `route_pack.py`, `route_tiles.py` (280,780 B).
- 4 assets: `assets/map-buckets.json`, `assets/map-coverage.json`, `assets/map-sizes.bin.z`, `assets/route-app.html` (1,280,868 B).
- 5 screenshots: `docs/screens/71-map-tiles-download.png`, `73-map-sizes-sets.png`, `76-shrink-map-tiles.png`, `79-build-maps-what-it-gets.png`, `80-build-maps-run.png` (287,238 B).
- 2 tests: `tests/test_map_packs.py`, `tests/test_card_path.py`.

The first 24 ship in `Travel-Card-Tools.zip` (`unzip -l`: 72 entries today, 48 after). The two tests don't ship (`dev/cardzip.py` `REPO_ONLY_DIRS`).

### 3.3 Status-screen icon (module S only)

`tools/screen/icons/k-maps.svg` (1 file). `icongen.py:52-53` makes one `nomad_icon_<name>` for every SVG in the folder, so deleting the SVG and regenerating drops `nomad_icon_k_maps` from `nomad_status_icons.c`.

### 3.4 Proof: which Python modules only map tools import

Built with an `ast` script (scratch: `/tmp/claude-0/-home-user-travel/0e8f1b1d-e67c-5d5a-a860-4bf3e8a5e6de/scratchpad/agents/01/imports.py`) over every `.py` under `tools/card-tools`. Reverse edges from the result, for each module deleted:

```
build_map_pack  <- (nobody)
map_buckets     <- nomad-tools, nomad_route
map_build       <- nomad-tools, tests.test_map_packs
map_catalog     <- map_build
map_packs       <- nomad-tools, tests.test_map_packs
map_sizes       <- map_build
map_tiles       <- nomad-tools, nomad_route
nomad_route     <- (nobody)
optimize_tiles  <- nomad-tools, nomad_route
osm_extras      <- map_build, route_pack
osm_graph       <- nomad_route, osm_pbf, route_pack, route_tiles
osm_pbf         <- nomad_route, route_pack
pmtiles_extract <- build_map_pack, map_build, map_catalog, map_sizes
route_pack      <- build_map_pack, map_build, map_catalog
route_tiles     <- nomad_route, osm_pbf
```

The only kept importer is `nomad-tools.py` (edited in §4.7). The forward edges into kept code are `map_packs → add_media` and `* → nomad_common`; both stay. Third-party imports:
- `osmium` ← `osm_extras`, `osm_pbf` only.
- `numpy` ← `osm_pbf`, `route_pack` only.
- `pmtiles` ← `map_catalog`, `map_sizes`, `pmtiles_extract`, plus `tests/_tools.py` (a stub, edited).
- `PIL` ← `optimize_tiles` **and `pictures`**, so Pillow stays.

`requests` is imported by no tool; it is in the lock only "via osmium" (`requirements.lock:966,970,974`).

**Verified in a private copy:** with the 15 modules, 4 assets and 2 tests deleted, `nomad-tools.py` and `nomad_common.py` edited as in §4.7, `python3 -I -m unittest discover -s tests` ran 13 tests, OK. Every kept module also imports (`nomad_common`, `add_media`, `pictures`, `fix_videos`, `subtitles`, `games_prepare`, `build_index`, `format_card`, `translate_packs`, `import_zim`).

---

## 4. Edits, file by file

Order: firmware first (it builds alone), then the web files, then the card tools (then rebuild the zip), then tests and docs.

### 4.1 `firmware/JcorpNomadProject/NomadUsage.h`: do this BEFORE touching `kMenuPages`

**Why.** `USAGE_PAGES = sizeof(kMenuPages)/…` (`:25`), and `/config/usage.json` saves `"pages"` as a plain array in `kMenuPages` order (`:104-105`). `nomadUsageLoad` reads it back by index (`:148-149`). Today `"maps"` is index 7. Removing it means a unit's saved "archive" count is loaded as the next page's count, and so on. Every guide that removes a `kMenuPages` entry (02 to 08) has the same problem: books at index 3 moves gallery's saved count, for example. Fix it once, here:

1. Add, right after `:25`:
   ```cpp
   // the order v1 files saved "pages" in (kMenuPages before the media-only cut); never edit
   static const char *const kUsagePagesV1[] = { "movies", "shows", "music", "books", "gallery", "files", "games",
                                                "maps", "archive", "translate", "cookbook", "workshop", "chat" };
   ```
2. `usageJson(true)` (`:94`, `:104-105`): write `d["v"] = 2;` and replace the array with an object:
   ```cpp
   JsonObject pg = d["pages"].to<JsonObject>();
   for (int i = 0; i < USAGE_PAGES; i++) pg[kMenuPages[i]] = before.pages[i] + now.pages[i];
   ```
3. `nomadUsageLoad` (`:148-149`): accept both shapes:
   ```cpp
   if (d["pages"].is<JsonObject>()) {
     for (int i = 0; i < USAGE_PAGES; i++) g_useBefore.pages[i] = d["pages"][kMenuPages[i]] | 0;
   } else {
     JsonArray pg = d["pages"];
     for (int j = 0; j < (int)pg.size() && j < (int)(sizeof(kUsagePagesV1) / sizeof(kUsagePagesV1[0])); j++)
       for (int i = 0; i < USAGE_PAGES; i++) if (!strcmp(kMenuPages[i], kUsagePagesV1[j])) g_useBefore.pages[i] = pg[j] | 0;
   }
   ```

`usageJson(false)` (`:113-114`) is already keyed by name; no change. `admin.js:2721` shows unknown keys by their raw name, so old firmware with new `admin.js` still renders.

### 4.2 `firmware/JcorpNomadProject/JcorpNomadProject.ino`

1. **`kMenuPages` / `kMenuPageNames`** (`:2470-2471`, `:2478-2479`). Delete `"maps",` from the first and `"Maps",` from the second. They are parallel and must lose the same position. Bits are recomputed from the JSON names on every config read (`refreshUiFlags` `:2504-2520`, `uiConfigBuild` `:2565-2589`), so no stored bitmask moves. The only positional store is usage.json (§4.1). `pageIndexForFile` (`:2534-2537`) and `sendPageOff` (`:2541`) look up by name.
2. **`pageIndexForFile` table** (`:2529`). Current: `{ "/files.html", "files" }, { "/games.html", "games" }, { "/maps.html", "maps" }, { "/maps-basic.html", "maps" },`. Remove the two `maps` pairs.
3. **`archiveTypeForExt`** (`:4052`): `if (lowerName.endsWith(".mbtiles")) return "maps";     // future: map tiles`. Delete the line. This function belongs to Archive (guide 02). If 02 deletes the function first, skip this step.
4. **`mapsListJson`** (`:4216-4262`, comment and function). Delete.
5. **`MENU_MAP`** (`:4269`). Delete the `#define`. In `menuDirHas` delete the last branch (`:4278`) `else found = isDir && SD_MMC.exists(String(dir) + "/" + n + "/manifest.json");`. The `MENU_ANY` and `MENU_ZIM` branches remain (`MENU_ZIM` belongs to 02).
6. **`menuFeaturesRefresh`** (`:4312`). Delete the line `",\"maps\":" + (menuDirHas("/Maps", MENU_MAP) ? "true" : "false") +`.
7. **`handleMapsList`** (`:4347-4352`). Delete.
8. **Route** (`:7272`). Delete `server.on("/api/maps-list", HTTP_GET, handleMapsList);`. Reword the comment at `:7269` "(ZIMs today; ROMs/map tiles later (hopes and prayers))" to "(ZIMs)", or let 02 delete it.
9. **`kPageRoutes`** (`:7342`). Delete `{ "maps",        "/maps.html" },`.
10. **onNotFound Range rule** (`:7390-7405`). In the comment, remove ", and the map packs (a map reads one .pmtiles or roads.bin in many small ranges)". In the condition, remove `|| routeLower.endsWith(".pmtiles") || (url.startsWith("/Maps/") && routeLower.endsWith(".bin"))`. A `.pmtiles` or `.bin` request with a `Range` header still goes to `handleRangeRequest` through `request->hasHeader("Range")`.
11. **onNotFound file rule** (`:7411-7414`). Remove `|| url.startsWith("/Maps")`. A `/Maps/...` URL with a dot still matches `url.indexOf('.') > 0` and is served as before (sandboxed if markup, `NomadGuard.h:414-418`). Only a bare `/Maps/<dir>` stops getting the `index.html` fallback.

No MIME, cache, gzip, read-ahead or index-skip rule exists for map files (searched `pmtiles|\.pbf|\.mvt|x-protobuf|geojson|Maps` in `firmware/`). `.pbf` glyphs and `.pmtiles` use the `application/octet-stream` fallbacks (`:6431`, `:6449`).

### 4.3 `firmware/JcorpNomadProject/NomadGuard.h`

- `:373` (comment): "media folders, Archive (and its .nomad-zim index), Translate, Maps," → drop "Maps,". No code change. `/Maps` stays admin-write-only as a root entry (`isRootEntry`, `:383`), which still protects people's leftover `/Maps` on old cards.

### 4.4 Module S (optional, recommended): status-screen kind `SK_MAPS`

Do all of these together or none of them.

- `NomadStatus.h:31-34`: remove `SK_MAPS,` from the enum and set `#define STATUS_SEGS 12`. Its comment says it must equal `SK_COUNT` (`.ino:5235`).
- `NomadStatus.cpp:29`: delete `LV_IMG_DECLARE(nomad_icon_k_maps);`.
- `NomadStatus.cpp:66`: delete `{ "Maps", &nomad_icon_k_maps },` (keep `{ "Archive", … }` on that line).
- `NomadStatus.cpp:80`: delete `0x20c997,   // Maps     teal`.
- `NomadStatus.cpp:177`: delete `{ "Maps", SK_MAPS },`.
- `tools/screen/preview/preview.cpp:80,82`: replace `{ SK_MAPS, 15500 }` with another kind (for example `{ SK_GALLERY, 15500 }`). This preview is built by hand (`tools/screen/preview/build.sh`), not by CI.
- Delete `tools/screen/icons/k-maps.svg` and regenerate: `python3 tools/screen/icongen.py firmware/JcorpNomadProject/nomad_status_icons.c` (needs Inkscape). Generated files are never hand-edited. If Inkscape isn't available, leaving the unreferenced `nomad_icon_k_maps` (576 B, `:1984-2009`) is harmless to the build. Say so in the commit and regenerate later.

**If skipped:** `/Maps` on a card keeps showing as a teal "Maps" slice. **If done:** it shows under "Other". Several guides touch this enum (Archive, Games, Books, Cookbook, Workshop, Translate, Files), so the arrays must stay parallel after all of them.

### 4.5 `SD_Card_Template/menu.html`

- `:118`: delete the `.ic-map { … }` rule. Its only user is `:244` (grep `ic-map`: 2 hits).
- `:244`: delete the `<a class="tile" href="/maps" data-bucket="Maps" …>` line.
- `:264`: `var optional = { games: 1, maps: 1, archive: 1, … }` → remove `maps: 1, `.
- `:394-397`: comment "games/maps checks … Maps needs at least one region with a manifest." → make it about Games only.
- `:410-419`: delete `async function probeMaps() { … }`.
- `:1247`: comment `// the pages themselves, so "maps" or "translate" opens one` → `"movies" or "music"`.
- `:1413`: `const TILE_KEYS = ['archive', 'games', 'maps', 'translate', 'cookbook', 'workshop'];` → remove `'maps', `.
- `:1429`: remove `set('Maps', 'maps'); `.
- `:1483-1490` (`runSix`): delete `withTimeout(probeMaps(), 4000),` (`:1487`). **This array is positional against `TILE_KEYS`; both must lose the same entry in the same commit.** Also fix the "six" wording at `:1465` and `:1483` (the count changes again in other guides).

Browsers keep a `maps` key in the cached `nomadMenuTiles.v1` object. It is ignored because nothing looks it up. Optional privacy tidy-up: on boot, `['prefs','view','recent','pins','trip'].forEach(k => { try { localStorage.removeItem('nomad-maps-' + k); } catch (e) {} });`. The pins and trip keys hold places a visitor saved or navigated to. Same origin, so `menu.html` can clear them.

### 4.6 Other web files

- `SD_Card_Template/admin.js:1634`: `['games',   'Games'],   ['maps',     'Maps'],     ['archive', 'Archive'],` → remove `['maps', 'Maps'],`. Saving the Pages card then drops any old `"maps"` from `hiddenPages` (`admin.js:1716`).
- `SD_Card_Template/admin.js:2693`: remove `maps: 'Maps', ` from `Usage.NAMES`.
- `SD_Card_Template/.system-ui.json`: remove `"maps",` from `hiddenPages`.
- `SD_Card_Template/nomad-icons.js` (optional): delete the icon rows only Maps uses: `'layers'` `:40`, `'locate'` `:41`, `'nearby'` `:43`, `'directions'` `:44`, `'navigate'` `:45`, `'car'` `:46`, `'walk'` `:47`, `'turn-left'` `:49`, `'turn-right'` `:50`, `'slight-left'` `:51`, `'slight-right'` `:52`, `'uturn'` `:53`, `'flag'` `:54`.
  - **Keep** `'timer'` (`music.html:257`), `'pin'` (bookmarks: `movies.html:237`, `books.html:668`), `'arrow-up'` (`assets/nomad-files.js:119`) and `'pencil'` (`nomad-files.js`, `nomad-marks.js`).
  - `'swap'` is used only by `translate.html` after this. It is guide 07's decision.
- `tools/updatecfg/check.sh`: delete header lines `:15-16` and the block `:136-145` (`echo "== card tools: map packs"` … `fi`). The map-pack list was the last thing still fetched from upstream, so once it is gone the header's claim is moot.

### 4.7 Card tools

- `nomad-tools.py`: delete `:24-28` (`import map_buckets`, `map_tiles`, `map_packs`, `map_build`, `optimize_tiles`) and the five MENU tuples `:60-74` ("Download map packs" … `optimize_tiles.run),`). The menu renumbers: Translation becomes 10 and Format 11, which `README.md` must follow (§9).
- `nomad_common.py`:
  - Delete `:215-308` (the "paths on the card that someone else named" section: `BadCardPath`, `PACK_FILE`, `PACK_ENDINGS`, `PACK_ID`, `BLOCK_DIR`, `_BLOCK`, `_PACK_DIR`, `_CATALOG_FILE`, `_WINDOWS_DEVICES`, `pack_id_ok`, `block_rel`, `check_card_rel`, `card_path`). Their only users are `map_packs.py`, `map_build.py` and the two deleted tests (grep `card_path|block_rel|BadCardPath|PACK_FILE|BLOCK_DIR`).
  - Then remove `import re` (`:14`): no other `re.` in the file.
  - Delete `CardFull`/`CardSpace` (`:139-213`): used only by `map_packs.py:253,287` and `map_build.py:201,245,255,322,372,484,492`. `shutil` (`:15`) is then unused too (its only use is `:168`). If the owner wants `CardSpace` kept as shared infrastructure, keep it and just reword its docstring example (`:152-154` "maps", "Washington map").
  - `:379-380` docstring: "ships Games, Maps, Archive, …" → drop "Maps".
  - Keep `page_hidden`/`hidden_page_note` (used by `add_media`, `import_zim`, `translate_packs`).
- `add_media.py`:
  - Delete `_check_maps` (`:201-253`, plus a blank line).
  - `:353-354`: comment "Maps and Archive need more than a copy" → "Archive needs …", and `_check_maps(root) + _check_archive(root)` → `_check_archive(root)` (guide 02 may delete the whole loop).
  - `:389-390`: delete the `"maps": …` entry of `_ELSEWHERE`.
  - `:405`: "ZIM archives and maps have their own menu items," → "ZIM archives have their own menu item,".
- `media_types.py:25-26`: "Archive (ZIM) and Maps are not here. Both need more than a copy (an index build, a tile pyramid), so they belong to import_zim and map_tiles." → "Archive (ZIM) is not here: it needs an index build, so it belongs to import_zim."
- `format_card.py:5-7`, `:36`: reword the reason for 4K clusters ("the huge number of small files a map region holds", "4K keeps map tiles from wasting space") to small files in general (covers, subtitles, previews, the interface). Keep the behaviour.
- `tests/_tools.py`: delete `stub_pmtiles` (`:16-28`) and `import types` (`:9`). Trim the docstring `:3-5` to the `sys.path` sentence.
- `requirements.txt`: delete `:8-10` (osmium, pmtiles, numpy).
- `requirements.lock`: regenerate in `tools/card-tools/` with the command at `requirements.txt:7` (`uv pip compile --universal --generate-hashes --python-version 3.8 requirements.txt -o requirements.lock`; needs network).
  - Expected to drop: `osmium`, `pmtiles`, all `numpy` lines, and `requests`, `urllib3`, `idna`, `certifi`, `charset-normalizer` (all "via requests/osmium").
  - Expected to remain: `pillow`, `zstandard`, `cffi`, `pycparser` (the last three until guide 02 removes zstandard).
  - `test_requirements_lock.py` only checks lock ⊇ txt, so a stale lock would still pass. Regenerating is how the unused packages leave the launchers' installs.
- `README.md` (card tools): see §9.
- **Then rebuild the zip:** `git rm` the deleted files first (`dev/cardzip.py` `tracked_files()` reads `git ls-files` and dies on "tracked by git but missing"), then run `tools/card-tools/build-zip.sh` and commit `SD_Card_Template/Travel-Card-Tools.zip` in the same commit. `check-zip.sh` (CI via `tools/card-tools/run.sh`) fails until you do.

### 4.8 Tests (kept suites)

- `tools/guardtest/guardtest.cpp:217`: `T(guest("/Maps/x/manifest.json", NV_SAVE) == NW_ADMIN);` still passes (root folder, admin-only). Optionally change to a kept folder (`"/Music/x.json"`) so the proof grep in §10 has no hit.
- `tools/guardtest/guardtest.cpp:322`: `T(!nomadDocNeedsSandbox("/maps-basic.html", true));` → `"/movies.html"` (still a root file, still false).
- `tools/uitest/make_vectors.py:35`, `tools/uitest/uitest.cpp:117`, `tools/pagetest/ui_update_test.mjs:24`: the synthetic file `/assets/maps/fonts/Noto Sans Medium/0-255.pbf` tests "a path with spaces" and "an empty file". The tests never read it from the template. Either leave it (listed as an exception in §10) or change all three to one neutral path such as `/assets/x y/empty.bin` in one commit (`make_vectors.py` writes the vectors `uitest.cpp` checks).

---

## 5. Shared touchpoints

| Registry | Entry | Line | Also used by |
|---|---|---|---|
| `kMenuPages` / `kMenuPageNames` (bit order, usage array length) | `"maps"` / `"Maps"` | `.ino:2471`, `:2479` | 02-08 (all removed pages) |
| `pageIndexForFile` files table | `/maps.html`, `/maps-basic.html` | `.ino:2529` | every page |
| `/config/usage.json` positional `pages` | index 7 | `NomadUsage.h:104-105,148-149` | **every guide that edits `kMenuPages`**: §4.1 fix |
| `/api/menu` JSON | `"maps"` | `.ino:4312` | archive, games, translate, cookbook, workshop |
| `menuDirHas` kinds | `MENU_MAP` | `.ino:4269,4278` | `MENU_ZIM` (02), `MENU_ANY` (08) |
| `kPageRoutes` | `{ "maps", "/maps.html" }` | `.ino:7342` | every page |
| onNotFound Range list | `.pmtiles`, `/Maps/*.bin` | `.ino:7405` | `/Books/` (05), `/Archive/` (02) |
| onNotFound file-folder list | `/Maps` | `.ino:7414` | Files, Books, Archive, Games |
| `archiveTypeForExt` | `.mbtiles → "maps"` | `.ino:4052` | 02 (owner of the function), games `rom` (04) |
| Status kinds | `SK_MAPS`, `kKinds`, `s_kindColor`, folder map, `STATUS_SEGS` | `NomadStatus.h:31,34`; `NomadStatus.cpp:29,66,80,177` | 02, 04, 05, 06, 07, 08 |
| Screen icons | `k-maps.svg` → `nomad_icon_k_maps` | `tools/screen/icons/`, `nomad_status_icons.c:1984` | other `k-*.svg` |
| Write-rule comment | "Maps" | `NomadGuard.h:373` | 02, 07, 08 |
| `admin.js UI_PAGES` | `['maps','Maps']` | `admin.js:1634` | all pages |
| `admin.js Usage.NAMES` | `maps: 'Maps'` | `admin.js:2693` | all pages |
| `.system-ui.json hiddenPages` | `"maps"` | line 1 | games, archive, translate, cookbook, workshop, chat |
| menu tiles | tile `:244`, `optional` `:264`, `TILE_KEYS` `:1413`, `applyTileStates` `:1429`, `runSix` `:1487` (positional) | `menu.html` | archive, games, translate, cookbook, workshop |
| menu icon CSS | `.ic-map` | `menu.html:118` | n/a |
| `nomad-icons.js` | 13 map-only icons | `:40-54` | `'swap'` with 07 |
| Card tools menu | 5 jobs | `nomad-tools.py:60-74` | 02 (ZIM jobs), 04 (games), 07 (translate) |
| `add_media` "elsewhere"/check | `_ELSEWHERE["maps"]`, `_check_maps` | `add_media.py:389,201,354` | 02 (`archive`) |
| `nomad_common.page_hidden` docstring | "Maps" | `:379` | 02, 04, 07, 08 |
| `requirements.txt` / `.lock` | osmium, pmtiles, numpy | `:8-10` | zstandard (02), Pillow (kept) |
| card-tools README section numbering | §10-14 removed; §15/16 renumber; anchors at `:38-39` | README | 07 (§15), 02 (§3-4) |
| `archive.html` `szRegions()` | calls `/api/maps-list`, links `/Maps/<id>/` | `archive.html:1915-1940` | **02**: if Archive were kept, this must be cut or it finds nothing |
| `THIRD-PARTY-NOTICES.md` | web table rows, sample row, OSM section | `:43-49,90,105-110` | every guide |
| `docs/INSTALL.md` / `README.md` lists of hidden pages and folders | "Maps" | §9 | every guide |
| `tools/ui-removed.txt` and the 512 cap | §7 | | 02 (`Archive` sample isn't listed, but `assets/nomad-zim.js` and others are), 04 (EmulatorJS is listed: very large), 05 (foliate, pdf) |

---

## 6. Firmware impact

**Routes removed:**
- `GET /api/maps-list` → `handleMapsList` (`.ino:7272`, handler `:4347`, body `mapsListJson` `:4219`).
- `GET /maps` and `GET /maps.html` → `serveProtectedFile` (`kPageRoutes` `:7342`; the loop `:7361-7374` registers both).
- `/maps-basic.html` never had its own route. It was served by onNotFound as a root file.

**After removal:**
- `/api/maps-list` and `/maps` fall to onNotFound with no dot → in hotspot mode with an Apple user agent `appleindex.html`, otherwise `index.html` (200).
- `/maps.html` → onNotFound → `sendSdFile`: 404 if the file is gone. If an old card still has the file, it is **served, and no longer answered with "turned off" when hidden**, because `pageIndexForFile` no longer knows it. That is one reason the two pages must be deleted from field cards (§7). Optional hardening: add a small "retired pages" table in onNotFound that redirects `/maps`, `/maps.html` and `/maps-basic.html` to `/menu` (shared design with 02-08).

**Tasks, timers, mutexes, queues:** none of its own. `mapsListJson` took `sdMutex` for 1 s. `menuDirHas("/Maps")` ran inside the existing 30 s `nomadMenuTick` (`:9185`) under `sdMutex`, so removing it shortens that card walk.

**Globals and buffers:** none persistent. `mapsListJson` reserved a transient 6 KB `String` on the heap per request (`:4233`).

**NVS keys:** none. **Settings keys:** none. **UI config:** `"maps"` may stay in a card's `hiddenPages`. `uiConfigBuild` keeps any string under 24 chars (`:2569-2572`) and `pageBit` ignores unknown names. Harmless.

**Files on the card the firmware read:** `/Maps/<id>/manifest.json` (existence) and `/Maps` (directory walk). It wrote nothing for Maps. `/config/usage.json` is affected positionally (§4.1).

**Boot-time work:** none specific. The first `/api/menu` answer did the `/Maps` walk.

**Kept code that called into the feature:** `menuFeaturesRefresh` (`:4312`), `sendSdFile` via `pageIndexForFile`, `usageNotePage` (index), onNotFound (`:7405`, `:7414`), the card-scan ring via `statusKindForFolder` (`.ino:5225` → `NomadStatus.cpp:177`).

**Feature code that becomes dead:** `mapsListJson`, `handleMapsList`, the `MENU_MAP` branch, and with module S `nomad_icon_k_maps`.

**Compile-time:**
- `handleMapsList` and `mapsListJson` are free functions. The Arduino-generated prototypes go with them. No header declares them (grep `mapsListJson|handleMapsList`: `.ino` only, plus a stale line ref in `docs/security-fixes/6.5-wifi-mode-hardening.md:60`).
- `USAGE_PAGES` shrinks with `kMenuPages`. That is fine because §4.1 makes the file keyed.
- With module S: `SK_COUNT` 13 → 12, `STATUS_SEGS` must match, and `kKinds`/`s_kindColor` are sized `[SK_COUNT]`. Leaving an extra initializer is a compile error, which is useful because it catches a miss.
- Expected flash saving: small (a few hundred bytes of code, plus 576 B of icon with module S). Not measured, because the Arduino toolchain wasn't built here (**UNVERIFIED**).

---

## 7. Units and cards already in the field

**What an updated unit meets:**
1. **Old interface files:** `maps.html`, `maps-basic.html`, `assets/maps/**` (792), `assets/leaflet/**` (9). With nothing linking to them they are dead weight (about 4.4 MB), except `maps.html`/`maps-basic.html`, which remain reachable by URL and bypass the hidden-page switch (§6).
2. **The DC sample and people's own packs in `/Maps`:** never part of a signed list (`Maps/` isn't an interface path). Nothing removes them. They are the owner's data: **do not auto-delete**. After the update they are invisible to visitors, still visible and deletable in the admin file browser, and counted on the screen ring as Maps (or Other, with module S). Packs built by `nomad_route.py` include `/Maps/<id>/index.html` pages loading `/assets/leaflet/*`. These were already sandboxed (`NomadGuard.h:416-417`) and are broken once `assets/leaflet` goes. Acceptable: say so in the release notes and tell owners they can delete `/Maps` from the file browser to get the space back. Packs can be large (GBs).
3. **Settings:** `"maps"` in `/.system-ui.json` `hiddenPages` is harmless (§6). `/config/usage.json` needs §4.1.
4. **Bookmarks/links to `/maps`:** they land on the home page (index/appleindex). `/maps.html` gives 404 once the file is gone.
5. **Browser caches:** pages are `no-cache` (`nomadCacheFor` `:6531`). Map libraries were `public, max-age=600`. Nothing persists.
6. **localStorage:** `nomad-maps-{prefs,view,recent,pins,trip}` stay in each phone's browser for the device origin. They contain saved waypoints and the last trip destination. Optional cleanup in `menu.html` (§4.5). No service worker or IndexedDB.

**Interface update and the 512-remove limit.**
- The CI `interface` job (`.github/workflows/firmware.yml:173-177`) builds with `--previous` = the last published list. `cmd_build` (`tools/ui-manifest.py:280-291`) adds every previously listed file that is no longer present, then refuses above `MAX_REMOVES` = 512.
- Maps alone contributes **803** such removes (all 792 + 9 + 2), and the font folder alone is 769. So **as soon as these files leave the template, the next tag's interface job fails**, whether or not `ui-removed.txt` is touched. Combined with other guides (EmulatorJS, foliate, pdf.js...) the total is far larger.
- This assumes v1.0.0/v1.0.1's published lists contain `assets/maps/**`. That is **UNVERIFIED**: no network access to the release assets. It is very likely, because the baseline template holds them and `select()` lists them.

Options, for the owner (cross-guide decision):
- **(A) Firmware sweep of retired interface folders, recommended.**
  1. The firmware that ships with the media-only interface gets a one-time list of retired folders (`/assets/maps`, `/assets/leaflet`, plus other guides' folders). At boot or after an interface commit it deletes them recursively, with no 512 limit, under `sdMutex`, journalled like the updater.
  2. `ui-manifest.py build` gets a `--retired-dir` option (or a `tools/ui-retired-dirs.txt`). It drops previously listed files under those folders from `removes`, so the list stays ≤ 512, and the firmware sweep does that part.
  3. Set the release's `minfw` to that firmware so an old unit updates firmware first.
  4. Root-level files (`/maps.html`, `/maps-basic.html`) still go through `removes` and `tools/ui-removed.txt`. **Add these two lines to `tools/ui-removed.txt`** (2 removes against 512), then the folder lines if the tool takes them.
- **(B) Raise `NOMAD_UI_MAX_REMOVES`** (`NomadUiManifest.h:37`) and `MAX_REMOVES` (`ui-manifest.py:40`) to, for example, 4096. Check the commit loop's journal and timing (`NomadUpdate.h:180`, `:404-439`) and RAM: removes are counted alongside files in `NOMAD_UPDATE_MAX_FILES + NOMAD_UI_MAX_REMOVES`. Gate on `minfw`. Simple, but every remove is one `SD_MMC.remove` while films stream. Empty folders are left behind either way (`NomadUpdate.h:423` removes files only).
- **(C) Split across releases:** release 1 removes the pages, JS, CSS, sprites, leaflet and ≤ 478 font files, keeping the rest in the template temporarily; release 2 removes the rest. This only works if the template keeps files around between releases. Fragile; not recommended.
- **(D) Leave the asset folders on old cards.** Remove only the 2 pages (via `ui-removed.txt`) and exclude the rest from `removes` with a tool option. The cost is about 4.4 MB of dead files per old card. Acceptable if (A) is too much work.

Whatever is chosen, **the implementer must not tag a release until the tool and limit change is in**, or the interface job fails.

---

## 8. Tests

**Delete:**
- `tools/card-tools/tests/test_map_packs.py`: map pack catalogue, plan and `NOMAD_PACKS_INDEX` (`:176-186`).
- `tools/card-tools/tests/test_card_path.py`: `card_path`/`block_rel` (map-only).

**Edit:** `tools/card-tools/tests/_tools.py` (`stub_pmtiles`). `tools/guardtest/guardtest.cpp:217,322` (optional, §4.8). `uitest`/`pagetest` fixture path (optional, lockstep).

**Unaffected but rerun:**
- `tools/card-tools/run.sh`: `check-zip.sh` needs the rebuilt zip; `indexer_test.js`; unittest, which passes per §3.4.
- `tools/updatecfg/check.sh`: still passes before and after; the block is guarded.
- `tools/guardtest/run.sh`, `tools/uitest/run.sh`, `tools/pagetest/run.sh` (menu and admin are loaded by page tests; no test asserts on the Maps tile or `/api/menu` keys, grep `api/menu|maps-list|TILE_KEYS` in `tools/`: 0 hits).
- The firmware build (`tools/build.sh --board all`).

**CI globs/caches naming Maps:** none (`.github/workflows/*.yml` grep `map|tile|osm|pmtiles`: 0 relevant hits).

**New checks worth adding** (for example in `tools/card-tools/run.sh` or a small `tools/media-only/check.sh`):
- `git ls-files SD_Card_Template | grep -iE '(^|/)(maps(-basic)?\.html|assets/(maps|leaflet)/|Maps/)'` must print nothing.
- `grep -nE 'maps-list|MENU_MAP|SK_MAPS|"/Maps' firmware/JcorpNomadProject/*.{ino,h,cpp}` must print nothing.
- `tools/card-tools`: no `import (map_|osm_|route_|pmtiles)` and no `osmium|pmtiles|numpy` in `requirements.txt`.
- A unit test for §4.1: load a v1 usage.json with 13 positional counts and check that after loading, `movies/shows/music/gallery` keep their own counts (host-compile `NomadUsage.h`, or test it in `fwtest`).

---

## 9. Documentation and strings

**`README.md`:**
- `:49`: "films, archives, maps and everything else" → drop "maps".
- `:52`: "and a map pack list can only write map data into `/Maps`" → delete the clause (keep "the tools install only hash-pinned Python libraries").
- `:75`: delete the **Offline Maps** bullet.
- `:184`: "(ZIMs, Maps and Translate packs get prepared …)" → drop "Maps".
- `:190`: "Games, Maps, Archive, …" → drop "Maps".
- `:274-277`: delete the `/Maps` block in the folder tree.
- `:302`: delete the **Maps:** format line.
- `:311`: "ZIM archives, maps and translation packs" → drop "maps".

**`docs/INSTALL.md`:**
- `:694`: drop "Maps" from the hidden list.
- `:698-699`: delete ", a map of Washington, DC in `Maps/dc/`".
- `:700`: "about 160 MB": recompute after all guides (Maps takes about 10.8 MB off).
- `:714`: "ZIM archives, maps and translation packs" → drop "maps".
- `:719`: "adds maps and translation packs" → drop "maps".
- `:747`: drop "Maps".

**`THIRD-PARTY-NOTICES.md`:**
- Delete rows `:43-49` (`leaflet/`, `leaflet/protomaps-leaflet.js`, `maps/maplibre-gl*`, `maps/pmtiles.js`, `maps/basemaps.js`, `maps/sprites/`, `maps/fonts/`).
- Delete row `:90` (`Maps/dc/`).
- Delete the section `:105-110` "Map packs you build" (OpenStreetMap/ODbL): with no map tools, the repository no longer fetches or ships OSM data.
- The per-library licence files go with their folders: `assets/maps/LICENSE-*.{md,txt}`, `sprites/LICENSE.md`, `fonts/OFL.txt`, `assets/leaflet/protomaps-leaflet.LICENSE.txt`.

**`LICENSING.md`:** no mention (grep `map|tile|leaflet|osm|noto|ofl`: 0 hits). No change.

**`todo.md`:**
- §6 `:144-158` "Map packs download from the original's server" (including "Credit OpenStreetMap in Maps"): close as moot, removed by the media-only cleanup, or delete.
- §7 `:169` "Point the map packs at section 6's answer": delete.
- `:245-248` "Defaults … Today Games, Maps, … Translate and Maps, for example, may matter more abroad": drop Maps.

**`todo-plan.md`** (planning record): `:387-410` (§6 map packs), `:529` (`maps.html:297` comment), `:605`, `:627`, `:635`, `:644`, `:654`. Add one status line that the media-only cut removed Maps, making §6/§7 moot, rather than rewriting the plan. Its `updatecfg` exclusion (`check.sh:131`) shows it is treated as a record.

**`docs/security-fixes/*`:** dated design records; **leave unchanged**. Optionally add a one-line "superseded: Maps removed" note to `README.md` D9 (`:206-209`) and decision table row 12 (`:268`). Mentions:
- `6.4-zim-archives-and-card-tools.md:3,16,22,62,75,374-383,443,485,528,558`
- `U-update-hosting-on-your-repo.md:43,63,222-226,315,326,347,367,377,384`
- `6.2-guest-write-policy.md:103,123,364,466,616`
- `6.5-wifi-mode-hardening.md:60,70,501`
- `6.6-signed-interface-updates.md:34,423`
- `README.md:61,209,268,332,396`
- `R-ui-redesign-spec.md:102,307`
- `assets/nomad-ui-mockup.png`: an image; shows Maps per grep of embedded text. Not opened, **UNVERIFIED**.

**`tools/card-tools/README.md`:**
- `:4-5`: "and gets maps and translation packs onto the card" → drop "maps and".
- `:37`: delete the **Maps** row. `:38-39`: anchors `#15-…`/`#16-…` → `#10-translation-languages`/`#11-format-a-card`.
- `:62-63`: "It checks **Maps** and **Archive** too." → "**Archive**".
- `:164-224`: delete sections 10-14 (including the `nomadflash.jcorptech.net`/`NOMAD_PACKS_INDEX` lines `:182-186` and the 5 image links).
- `:226`, `:243`: renumber to `### 10.`/`### 11.` (coordinate with 07).
- `:255`: "Maps and languages can go on any time." → "Languages can go on any time."
- `:257`: drop "Maps".
- `:292-293`: "**`/Archive`** and **`/Maps`** need more than a copy … *Download map packs* or *Download map tiles* for maps." → Archive only.
- `:322`: delete "(from the `.venv` the launcher made if you want the map tools)".
- `:336-337`: delete the `map_buckets.py` and `map_tiles.py` examples.
- `:344-373`: delete "### Map region format".
- Screenshots `02-main-menu.png` and `20-check-card-fresh.png` show the map jobs and `/Maps` (viewed). The README's own todo (`todo.md` §7) already says nothing regenerates them. Leave them, or retake them with the other guides.

**Code comments that become false:**
- `.ino:4216` (deleted with the function), `.ino:7269`, `.ino:7391-7392`.
- `NomadGuard.h:373`.
- `media_types.py:25-26`, `format_card.py:5-7,36`, `nomad_common.py:152-154,379`, `add_media.py:353`.
- `menu.html:394-397,1247,1465,1483`.

**UI strings:** the Maps tile label (`menu.html:244`), the admin Pages label (`admin.js:1634`), the Activity label (`admin.js:2693`), the card-tools menu (`nomad-tools.py:60-74`), the "Check the card" lines (`add_media.py:244-252`), and the "can't just be copied" message (`add_media.py:389-390`). All handled above.

**Release site** (`tools/release/site/*`): no Maps mention (grep: 0 hits). `brand/`, `docs/play-on-tv.md`, `docs/building-and-verifying.md`: none (the hit at `building-and-verifying.md:150` is about gdb path maps).

---

## 10. Proof of removal

Run from the repo root after the work. Each must print nothing except the listed exceptions.

```bash
# 1. no map files left in the template, card tools or screen icons
git ls-files | grep -iE '^SD_Card_Template/(maps(-basic)?\.html|assets/(maps|leaflet)/|Maps/)|^tools/card-tools/(map_|osm_|route_|nomad_route|pmtiles_extract|optimize_tiles|build_map_pack|assets/(map-|route-app)|docs/screens/(7[136]|79|80)-|tests/test_(map_packs|card_path))|^tools/screen/icons/k-maps\.svg'

# 2. firmware: no maps route, kind, folder or page key
grep -nE 'maps-list|MapsList|mapsListJson|MENU_MAP|SK_MAPS|k_maps|"/Maps|\.pmtiles|"maps"|"Maps"|/maps\.html|maps-basic|\.mbtiles' firmware/JcorpNomadProject/*.ino firmware/JcorpNomadProject/*.h firmware/JcorpNomadProject/*.cpp firmware/JcorpNomadProject/*.c
#    exception: NomadUsage.h kUsagePagesV1 ("maps" in the frozen v1 list), lv_conf.h:154 ("gradient maps")

# 3. web interface: nothing loads or links maps
git grep -nIiE 'assets/(maps|leaflet)|maplibre|pmtiles|protomaps|leaflet|/api/maps-list|href="/maps|ic-map|probeMaps|nomad-maps-' -- SD_Card_Template
#    exception until guide 02 lands: archive.html:1920,1928

git grep -nE "'maps'|\"maps\"|maps:" -- SD_Card_Template/admin.js SD_Card_Template/menu.html SD_Card_Template/.system-ui.json

# 4. card tools: no map imports, requirements or upstream pack server
git grep -nE '^\s*(import|from) (map_|osm_|route_|pmtiles|osmium|numpy)|NOMAD_PACKS_INDEX|nomadflash|card_path|block_rel|CardSpace' -- tools/card-tools
grep -nE '^(osmium|pmtiles|numpy|requests|urllib3|idna|certifi|charset-normalizer)==' tools/card-tools/requirements.lock
grep -nE '^(osmium|pmtiles|numpy)' tools/card-tools/requirements.txt
unzip -l SD_Card_Template/Travel-Card-Tools.zip | grep -iE 'map|osm|route|pmtiles|tiles'

# 5. tools and tests
git grep -nE 'map_packs|NOMAD_PACKS|SK_MAPS|maps-basic' -- tools .github
#    exception if fixtures kept: tools/uitest/make_vectors.py:35, tools/uitest/uitest.cpp:117, tools/pagetest/ui_update_test.mjs:24 (assets/maps/fonts fixture path)

# 6. user docs
git grep -nIiE '\bmaps?\b|openstreetmap|ODbL|leaflet|maplibre|pmtiles|turn-by-turn|map pack' -- README.md docs/INSTALL.md THIRD-PARTY-NOTICES.md tools/card-tools/README.md todo.md
#    exceptions: wording that is not this feature (check each hit by eye)

# 7. suites
bash tools/card-tools/run.sh && bash tools/updatecfg/check.sh && bash tools/guardtest/run.sh && bash tools/uitest/run.sh && bash tools/pagetest/run.sh
tools/build.sh --board all
python3 -I tools/ui-manifest.py build --template SD_Card_Template --channels "experimental stable" --build 2099010101 --version 9.9 --min-firmware 1.0.0 --removed tools/ui-removed.txt --unsigned --out /tmp/uim-test   # with --previous <v1.0.1 list> once §7's change is in: must stay <= 512 removes
```

---

## 11. Order of work, and what depends on other guides

1. **§4.1 usage.json keyed format first** (separate commit). Every guide that removes a `kMenuPages` entry depends on it. If another guide lands it first, skip it here.
2. Firmware edits §4.2-4.3 (one commit; builds). Module S §4.4 in its own commit (needs Inkscape for the regeneration).
3. Web edits §4.5-4.6 and the template deletions §3.1. `menu.html`'s `TILE_KEYS` and `runSix` change together.
4. Card tools: `git rm` §3.2, edits §4.7, regenerate the lock (network), `build-zip.sh`, and commit the zip in the same commit.
5. `tools/updatecfg/check.sh` block, the test edits §4.8, docs §9.
6. **Before any release tag:** the §7 decision and its tool/firmware change, plus `tools/ui-removed.txt` lines `/maps.html` and `/maps-basic.html`.

**Dependencies on other guides:**
- 02 owns `archiveTypeForExt`, `MENU_ZIM`, `archive.html`'s use of `/api/maps-list`, and zstandard in the requirements. If 02 is not done, `archive.html` `szRegions()` simply finds no regions (it catches errors, `:1938`).
- 07 shares `'swap'` and the card-tools README numbering.
- Every guide shares `kMenuPages`, the status kinds, the menu tile keys, `UI_PAGES`, `.system-ui.json`, THIRD-PARTY-NOTICES and the 512-remove problem.
- The "Keep" pages don't depend on anything removed here.

---

## 12. Risks, unknowns and questions for the owner

1. **Release interface job fails after this change** (803 removes > 512). Choose §7 option A, B or D before tagging. Recommendation: A (firmware sweep of retired folders, plus a tool option), with D as the cheap fallback.
2. **Usage counts shift onto the wrong page** unless §4.1 lands first. This affects all guides.
3. **Old cards' `maps.html` is served unprotected** once the firmware forgets it. Make sure the 2 pages are in `ui-removed.txt`, and consider a retired-pages redirect.
4. **People's own `/Maps` data (possibly GBs) stays on cards.** Decision: leave it (recommended; it's their data) or offer an admin "remove leftover sections" button (shared with 02/04/05/06/07/08).
5. **Module S** (drop `SK_MAPS` from the screen): optional. Do it with the other kinds so the arrays are edited once. Needs Inkscape to regenerate icons.
6. **`CardSpace`** in `nomad_common.py` becomes unused. Delete it (recommended) or keep it for future tools?
7. **UNVERIFIED:**
   - That the published v1.0.x interface lists contain `assets/maps/**` (no network).
   - Firmware compile and size after the edits (toolchain not built here).
   - The lock regeneration result (needs `uv` and the network).
   - The content of `docs/security-fixes/assets/nomad-ui-mockup.png` (not opened).
8. Leftover `localStorage` waypoints and trip destination on visitors' phones (privacy): add the optional `menu.html` cleanup?
9. The brief's claim that deleting `map_packs.py` makes `tools/updatecfg/check.sh` fail is **wrong**: the check is skipped under `if [ -f … ]` (`check.sh:138`). Delete the block anyway.

---

## 13. Search log

**Read in full:**
- `00-research-brief.md`, `maps.html`, `maps-basic.html`, `assets/maps/SOURCE.txt`, `Maps/dc/manifest.json`, `NomadUsage.h`
- `tools/card-tools/nomad-tools.py`, `requirements.txt`, `build-zip.sh`, `check-zip.sh`, `.gitignore`, `run.sh`, `tests/_tools.py`, `tests/test_requirements_lock.py`

**Read in part:**
- `nomad-maps.js` `:1-240` plus grep sweeps (fetch/storage/geolocation/speech/glyph/sprite/STEP_ICON).
- `nomad-route.js` `:1-30`.
- `.ino` `:1378-1395, 2455-2600, 3295-3370, 4030-4060, 4155-4352, 5218-5242, 6405-6560, 7262-7300, 7330-7470`.
- `NomadGuard.h:355-418`, `NomadStatus.cpp:20-100,160-200`, `NomadStatus.h:20-60`.
- `menu.html:115-120,236-275,390-440,1240-1260,1405-1530`, `admin.js:1620-1660,2680-2700,2721`, `archive.html:1912-1945`.
- `nomad_common.py:1-30,136-400`, `add_media.py:195-255,345-410`, `format_card.py:1-45`, `media_types.py:20-30`, `nomad_route.py:1-40`, `route-app.html:1-14`, `dev/cardzip.py:1-120`.
- `tools/ui-manifest.py:1-135,255-320`, `tools/ui-removed.txt`, `tools/updatecfg/check.sh:1-40,95-150`, `tools/screen/icongen.py` (all 80 lines).
- `guardtest.cpp:210-222,315-326`, `ui_update_test.mjs:15-40`, `make_vectors.py:25-45`, `uitest.cpp:105-125`, `.github/workflows/firmware.yml:40-200`.
- `README.md:47-80,180-192,260-315`, `docs/INSTALL.md:690-750`, `THIRD-PARTY-NOTICES.md:30-115`, `todo.md:140-175,240-252`, `todo-plan.md:385-410`, `tools/card-tools/README.md:1-70,155-400`.
- `docs/security-fixes/README.md:204-212`, `6.6-signed-interface-updates.md:415-430`.
- Screenshots `02-main-menu.png` and `20-check-card-fresh.png` (viewed).

**Searches** (hit counts approximate where noted):

| Pattern / scope | Hits | Notes |
|---|---|---|
| `git ls-files SD_Card_Template` | 1269 | template census |
| `git ls-files SD_Card_Template/assets/maps` | 792 | fonts 769, sprites 9, other 14 |
| `git ls-files SD_Card_Template/assets/leaflet` | 9 | |
| `git ls-files SD_Card_Template/Maps` | 188 | 187 jpg + manifest |
| `assets/maps\|assets/leaflet\|maplibre\|pmtiles\.js\|protomaps-leaflet\|leaflet\.(js\|css)\|nomad-(maps\|route\|overzoom\|coords)\|basemaps\.js` repo-wide outside the folders | 40 | all accounted for in §3.1 |
| firmware `\b[Mm]aps?\b\|MAPS\|pmtiles\|mbtiles\|\btiles?\b\|MENU_MAP\|leaflet\|maplibre\|roads\.(bin\|idx)\|\.pbf\|glyph\|geoloc\|SK_MAPS\|k_maps\|places\.\|osm` | about 130 | font "glyph" and LVGL "map" noise; map-real ones listed in §4.2/4.4 |
| first firmware grep with `tile` | noisy | matched `volatile`; dead end, redone with word boundaries |
| `mapsListJson\|handleMapsList\|maps-list\|MENU_MAP\|"maps"\|'maps'\|menuDirHas` | 31 | |
| `SK_MAPS\|SK_COUNT\|STATUS_SEGS\|k_maps\|k-maps\|statusKindForFolder` | 30 | `preview.cpp` found here |
| `NomadGuard.h NomadGuardWeb.h NomadUsage.h NomadSupport.h NomadStatus.* NomadUiManifest.h NomadUpdate.h NomadSD.*` for maps | 1 real (`NomadGuard.h:373`) | `NomadGuardWeb.h`, `NomadSupport.h`: 0 |
| `getMimeType\|mimeForPath\|nomadCacheFor\|isTimedMediaExtension\|\.mjs\|geojson\|\.pbf\|pmtiles\|\.mvt\|x-protobuf\|readahead` | 17 | no map-specific MIME/cache |
| `Permissions-Policy\|geolocation\|Feature-Policy\|worker-src\|Content-Security-Policy"` | 10 | none map-specific |
| index buckets `"/Movies"\|"Gallery"` | 8 | Maps not indexed |
| `kMenuPages\|USAGE_PAGES\|usage\.json\|api/menu\|TILE_KEYS` in tools/docs | 1 | no test fixtures |
| `hiddenPages` | 10 | |
| SD template word-boundary `maps?\|pmtiles\|leaflet\|maplibre\|protomaps\|basemap\|openstreetmap\|osm\|turn-by-turn\|routing\|geolocation\|waypoint` (excluding the feature's files and Archive) | 98 | real: `.system-ui.json`, `admin.js` ×2, `menu.html` ×7; the rest `.map(`/`Map` noise |
| first SD template grep (`\bmaps?\b`) | 35 KB of output | `.map(` noise; dead end, redone with `-P` lookarounds |
| `['"/]maps(\.html\|-basic\|['"#?/])` | 27 | |
| `nomad-maps-\|nomadLoadGuard\|nomadMenuTiles` | 5 | no other page clears map keys |
| icon names in kept pages (18 names) | see §4.6 | |
| `nomad-icons\|NomadIcons` in tools | 1 | `cast_ui_test` loads it; no icon-name assertions |
| `jcorptech\|nomadflash` | 40 | map ones: `map_packs.py:53`, `map_catalog.py:26`, `test_map_packs.py:182,186`, README `:182` |
| `\bP4\b\|esp32p4` | 10 | `maps.html:297` comment only |
| card tools `maps?\|tiles?\|pmtiles\|osm\|openstreetmap\|route\|routing\|directions\|NOMAD_PACKS\|packs?_index\|leaflet\|region` in kept modules | about 100 | real: `add_media`, `nomad_common`, `media_types`, `format_card`, `test_card_path`; ffmpeg `-map` and `pool.map` noise |
| `card_path\|block_rel\|BadCardPath\|PACK_FILE\|BLOCK_DIR\|hidden_page_note\|NOMAD_PACKS_INDEX` | 36 | |
| `CardSpace\|CardFull\|Progress\(` | 29 | `CardSpace` map-only |
| `stub_pmtiles` | 2 | |
| basenames of the 15 modules and 4 assets, repo-wide | per §3 | only the zip, docs and map files |
| `unzip -l Travel-Card-Tools.zip` | 72 entries | 24 map |
| ast import graph | 40 modules | §3.4 |
| `requirements.lock` package/via lines | 30 | |
| `.github/workflows/*.yml` `map\|tile\|route\|card-tools\|requirements\|pip\|osm\|NOMAD_PACKS` | 2 | no map globs |
| `ui-manifest\|ui-removed\|--previous` | 20 | CI interface job uses `--previous` |
| `NOMAD_UI_MAX_REMOVES\|NOMAD_UPDATE_MAX_FILES` | 10 | |
| `remove\|rmdir` in `NomadUpdate.h` | 25 | files only, no rmdir |
| docs `*.md`, release site, brand for map words | about 40 | §9 |
| `docs/security-fixes` map words | 81 across 11 files | §9 (records) |
| `LICENSING.md` `map\|tile\|leaflet\|osm\|noto\|ofl` | 0 | |
| `tools/` (outside card-tools) map words | 22 | build.sh `-ffile-prefix-map` noise; real: guardtest, uitest, pagetest, updatecfg |

**Measured in a private copy** (`/tmp/claude-0/-home-user-travel/0e8f1b1d-e67c-5d5a-a860-4bf3e8a5e6de/scratchpad/agents/01/tree`):
- `ui-manifest.py` `select()`: 919 listed files, 803 of them Maps.
- Card-tools unittest after the deletions and edits: 13 tests OK.
