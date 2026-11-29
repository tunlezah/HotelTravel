# 08 Cookbook and Workshop: removal guide

Baseline commit `ecaa43cd209c3cfedd163482529b4a0f952d3acd`, researched 2026-11-29. Every line number below
refers to that commit.

Summary:

- **What goes.** Two separate sections. They are written as two modules that can each be done alone:
  **Module A, Cookbook** (`cookbook.html`, `/Cookbook` sample recipes, the Cookbook rule in the visitor
  write policy, the card tools' recipe handling) and **Module B, Workshop** (`workshop.html`,
  `/Workshop` sample models, the WebGL/STL/3MF/OBJ viewer `assets/nomad-model.js`).
- **Size.** Module A deletes 4 tracked files (about 72 KB) and edits about 27 files. Module B deletes
  7 tracked files (about 77 KB) and edits about 25 files. `assets/unzipit.min.js` (15 KB) is deleted
  only if guide 06 also removes `assets/nomad-docs.js`, because that is its other user.
- **Firmware.** Neither section has an API route of its own. Each takes away two page routes
  (`/cookbook` + `/cookbook.html`, `/workshop` + `/workshop.html`), one entry in each of the page and
  bucket tables, one status-screen kind and its icon, and (Cookbook only) a branch of the visitor
  write rule in `NomadGuard.h`. The `/save` and `/delete` routes **stay**: the admin file browser and
  the theme manager use them too (and the Whiteboard and Chat, until guides 03 and 04 run).
- **Biggest risk.** `kMenuPages[]` (`JcorpNomadProject.ino:2470`) is positional. The Usage counters
  saved in `/config/usage.json` hold one number per page **by position** (`NomadUsage.h:105`, `:149`).
  Taking `cookbook` or `workshop` out of the middle of that array moves every later page's saved count
  onto the wrong page on units in the field. Every removal guide that touches `kMenuPages` has this
  problem, so it needs one shared fix (section 6.4). Second risk: the Cookbook removal changes
  security code (`NomadGuard.h`); the guide gives the exact code after the change, tested in a private
  copy with `tools/guardtest` (384 passed, 0 failed).

---

# Module A: Cookbook

## A1. What this feature is

**Visitor.** A home-screen card (inside the **More** card, `menu.html:250`) opens `/cookbook`. The page
lists recipes in `/Cookbook` and one level of category folders (`cookbook.html:723-777`), with a cover
picture named like the recipe. Opening a recipe shows ingredients and steps as tick-off checklists, a
servings scaler, timers found in step text, Cook mode (bigger text and a screen wake lock), Print, and
a timer dock. The home search lists recipe files and opens `/cookbook#open=<path>` (`menu.html:837-842`,
`:1348`).

**Writing.** With the admin's upload switch on for the Cookbook page, **visitors** can create, edit and
delete recipes. A signed-in admin can always do it. The page writes Markdown through `POST /save`
(`cookbook.html:1419-1424`) and removes through `POST /delete` (`cookbook.html:1463-1467`), both with
`NomadUI.authHeaders()`. Whether the New/Edit buttons show is `NomadUI.canUpload(cfg, 'cookbook')`
(`cookbook.html:1499`).

**Admin.** The Pages table has a Cookbook row with a show/hide switch and an Uploads switch
(`admin.js:1636`, `:1642`). The Usage card names it (`admin.js:2693`).

**End to end.**

- Page: `cookbook.html` loads `/master.css`, `/theme-boot.js`, `/nomad-icons.js`, `/theme-manager.js`,
  `/nomad-utils.js` (lines 11-15), `/Logo.png`, `favicon.ico`. All of these are shared and stay.
- Reading: `NomadList.dir('/Cookbook')` and `NomadList.dir(<category>)` (`cookbook.html:727`, `:739`;
  `nomad-utils.js:71`, which uses `/listfiles` or the index), then `fetch(<recipe path>)` for each file
  (`:798`, `:918`) served by the firmware's `onNotFound` file handler. Covers through `NomadImages`.
- File format: `RECIPE_RE = /\.(json|md|markdown|txt|cook)$/i` (`cookbook.html:406`); names matching
  `NOT_RECIPE = /^(readme|index|notes|_.*)$/i` (`:410`) are skipped. JSON, Markdown with front matter,
  or Cooklang (`parseCookRecipe`, `:546`). The editor writes Markdown (`buildMarkdown`, `:1325`) to
  `/Cookbook/<title>.md` (`:1407`).
- Firmware: the guard (`NomadGuardWeb.h:81,84` maps `/delete` to `NV_DELETE` and `/save` to `NV_SAVE`;
  `nomadGuardDecide`, `NomadGuardWeb.h:90-94`) asks `nomadWriteVerdict` (`NomadGuard.h:379-406`),
  which has a `cookbook` branch. `/save` (`JcorpNomadProject.ino:7746-7800`) caps a visitor's body at
  `nomadVisitorSaveMax()` = 64 KB for a recipe (`NomadGuard.h:360-364`), and queues the write on the
  config writer task; `configWriterTask` then reindexes the folder (`.ino:2411-2415`,
  `triggerIndexingIfNeeded`, `.ino:5834-5848`, which lists `/Cookbook/`).
- Menu: `/api/menu` reports `"cookbook": menuDirHas("/Cookbook", MENU_ANY)` (`.ino:4314`); the menu
  shows the card when that is true and the page is not hidden.
- Browser storage written by the page: `localStorage` keys `nomadCookbookSize` (`:454`, `:832`),
  `nomad_cookbook_checks` (`:1040`), `nomad:cookbook:timers:v1` (`:1118`); `sessionStorage`
  `nomadLoadGuard:/cookbook...` (the shared load guard, `:6`). No service worker, no IndexedDB, no
  Cache Storage.

## A2. Inventory

| Path | Action | What | Evidence |
|---|---|---|---|
| `SD_Card_Template/cookbook.html` | DELETE | the page, 1,542 lines, 70,376 B | read in full |
| `SD_Card_Template/Cookbook/` | DELETE | 2 sample recipes, 1,597 B | `git ls-files` |
| `tools/screen/icons/k-cookbook.svg` | DELETE | status-screen legend icon source | `icongen.py:52-53` takes every `k-*.svg` |
| `firmware/JcorpNomadProject/NomadGuard.h` | EDIT | Cookbook visitor rule | `:297-298, 306, 331-342, 362, 370, 396-398` |
| `firmware/JcorpNomadProject/JcorpNomadProject.ino` | EDIT | page tables, buckets, menu probe, route, comments | `:2411, 2470-2479, 2496-2497, 2530, 4314, 5838, 5851, 6180, 7356, 7764-7765` |
| `firmware/JcorpNomadProject/NomadStatus.h` | EDIT | `SK_COOKBOOK`, `STATUS_SEGS` | `:31-34` |
| `firmware/JcorpNomadProject/NomadStatus.cpp` | EDIT | icon declare, kind name, colour, folder map | `:31, 67, 82, 178` |
| `firmware/JcorpNomadProject/nomad_status_icons.c` | REGENERATE | drops `nomad_icon_k_cookbook` (lines 1876-1902) | `tools/screen/icongen.py` |
| `firmware/JcorpNomadProject/NomadUsage.h` | EDIT (shared, see 6.4) | positional page counts | `:25, 105, 149` |
| `tools/screen/preview/preview.cpp` | EDIT | uses `SK_COOKBOOK` | `:84-85` |
| `SD_Card_Template/menu.html` | EDIT | card, CSS icon, search, probes | see A4 |
| `SD_Card_Template/admin.js` | EDIT | `UI_PAGES`, `UL_PAGES`, Usage names | `:1636, 1642, 2693` |
| `SD_Card_Template/admin.html` | EDIT | uploads help text | `:1159` |
| `SD_Card_Template/.system-ui.json` | EDIT | `"cookbook"` in `hiddenPages` | `:1` |
| `SD_Card_Template/nomad-icons.js` | EDIT (optional) | `'undo'` icon, used only by `cookbook.html:293` | `:26` |
| `tools/card-tools/media_types.py` | EDIT | `RECIPE`, `NOT_RECIPE_STEMS`, `is_recipe`, Cookbook bucket | `:18, 50, 77-86, 192-206` |
| `tools/card-tools/add_media.py` | EDIT | Cookbook companion rule | `:124-125` |
| `tools/card-tools/build_index.py` | EDIT | `/Cookbook` bucket and nested label | `:29-30, 241` |
| `tools/card-tools/pictures.py` | EDIT | "Shrink recipe photos" job | `:21, 65-67, 77-78, 581-583, 665, 703-704, 761-762, 786-788` |
| `tools/card-tools/nomad_common.py` | EDIT | docstring names Cookbook | `:379-380` |
| `tools/card-tools/README.md` | EDIT | recipe photos job, hidden pages, formats table | `:109-112, 257-258, 277` |
| `tools/card-tools/docs/screens/10-add-media-pick-folder.png`, `20-check-card-fresh.png`, `40-pictures.png`, `61-rebuild-index.png` | EDIT (retake) | screenshots show Cookbook | viewed |
| `SD_Card_Template/Travel-Card-Tools.zip` | REGENERATE | carries the card tools above | `unzip -l`; `check-zip.sh` |
| `tools/guardtest/guardtest.cpp` | EDIT | recipe cases | `:192, 200, 241, 247-258, 279, 281` |
| `tools/pagetest/visitor_writes_test.mjs` | EDIT | Cookbook block | `:7, 105-122` |
| `tools/ui-removed.txt` | EDIT | add `/cookbook.html` | file is 5 lines |
| `README.md` | EDIT | `:49, 77, 184, 190, 263-267, 303` | read |
| `docs/INSTALL.md` | EDIT | `:694, 706, 748` | read |
| `todo.md`, `todo-plan.md` | EDIT | `todo.md:246`; `todo-plan.md:603, 606` | read |
| `docs/security-fixes/*.md` | KEEP (historical) | design records | see A9 |
| `/save` route, `/delete` route, `NomadLimit.h:29` | KEEP-SHARED | admin file browser (`assets/nomad-files.js:274, 304`), theme manager (`theme-manager.js:136-138`), admin (`admin.js:1765`) | read |
| `nomadVisitorNameOk`, `nomadHasDotComponent` (`NomadGuard.h:312-329`) | KEEP-SHARED | gallery/files branch (`:399-401`) | read |
| `assets/nomad-files.js` | KEEP | admin file browser | owner decision |

## A3. Whole files and folders to delete

| Path | Files | Size | Proof nothing kept needs it (Pass D) |
|---|---|---|---|
| `SD_Card_Template/cookbook.html` | 1 | 70,376 B | Every mention of `cookbook.html` or `/cookbook`: firmware page tables (`.ino:2530`, `:7356`, edited below), `menu.html:250, 1348` (edited), `tools/pagetest/visitor_writes_test.mjs:111` (edited), `tools/card-tools/media_types.py:18, 77, 84` (edited, comments). No other page links to it (`git grep -n -i "cookbook"`, full list in A13). |
| `SD_Card_Template/Cookbook/Example - Cooklang Pancakes.cook`, `Example - Skillet Cornbread.md` | 2 | 1,597 B | Only `cookbook.html` reads `/Cookbook`. No test, doc or tool names these two files (`git grep -n -i "pancake\|cornbread"` finds only `cookbook.html:324`, a placeholder string, and `media_types.py:199`, prose). |
| `tools/screen/icons/k-cookbook.svg` | 1 | small | Read only by `icongen.py` (all `k-*.svg`); its output symbol `nomad_icon_k_cookbook` is used only at `NomadStatus.cpp:31, 67` (edited). |

Forward dependencies of `cookbook.html` (Pass E), all **kept**: `master.css`, `theme-boot.js`,
`theme-manager.js`, `nomad-utils.js` (used by every page), `nomad-icons.js` (also loaded by other
pages; only its `'undo'` entry is Cookbook-only, see A4), `Logo.png`, `favicon.ico`. Helpers it calls
in `nomad-utils.js` (`NomadList`, `NomadImages`, `NomadBack`, `NomadPrefs`, `NomadUI.config/canUpload/
authHeaders`, `requestWakeLock`/`releaseWakeLock`) are all used by kept pages (for example
`requestWakeLock` by the video player, `nomad-utils.js:790`). No CSS in `master.css` is Cookbook-only
(`grep -n -i "cook\|recipe" SD_Card_Template/master.css`: 0 hits). `NomadTimers` is defined inside
`cookbook.html` itself (`:1117`).

## A4. Edits, file by file

Order: page and template first (A4.1-A4.4), then firmware (A4.5-A4.8), then card tools (A4.9), then
tests (A8) and docs (A9). The firmware builds after A4.5-A4.8 are all done (A4.6 and A4.7 must go in
together).

### A4.1 `SD_Card_Template/menu.html`

1. `:123` delete the `.ic-cook { --nx-ic: url(...) }` line (only `menu.html:250` uses `ic-cook`).
2. `:250` delete the Cookbook `<a class="tile" href="/cookbook" data-bucket="Cookbook" ...>` line.
3. `:264` `var optional = { games: 1, maps: 1, archive: 1, translate: 1, cookbook: 1, workshop: 1 }`:
   remove `cookbook: 1, `.
4. `:284` `const BUCKETS = [...,'Games','Cookbook','Workshop'];`: remove `'Cookbook',`.
5. `:829` delete `const RECIPE_RE = /\.(md|cook|json)$/i;` and `:837-842` the
   `for(const r of (byBucket['Cookbook']||[])){ ... }` loop. Change the comment at `:827`
   (`Cookbook: recipe files.`) to drop that sentence.
6. `:883` delete `else if(p.includes('/cookbook/')) e.bucket = 'Cookbook';`.
7. `:888` `for(const b of ['Movies','Books','Games','Cookbook','Workshop'])`: remove `'Cookbook',`.
8. `:903-904` remove `e.bucket === 'Cookbook' ||` from the condition.
9. `:1158` `} else if(bucket === 'gallery' || bucket === 'cookbook' || bucket === 'workshop'){`: remove
   `|| bucket === 'cookbook'`.
10. `:1246` `BUCKET_ORDER`: remove `Cookbook:6, ` (values only order; leave the others).
11. `:1348` delete the `if(item.bucket === 'Cookbook'){ ... /cookbook#open= ... }` line.
12. `:1413` `TILE_KEYS`: remove `'cookbook', `. **Positional with `runSix` (`:1484-1491`)**: also delete
    `:1489` `withTimeout(probeDirBucket('/Cookbook'), 4000),` in the same edit.
13. `:1430` `set('Cookbook', 'cookbook'); set('Workshop', 'workshop');`: remove `set('Cookbook', 'cookbook'); `.
14. Comments that become false: `:92` and `:1435` ("More: Archive, Translate, Cookbook and Chat") drop
    "Cookbook"; `:438` ("cookbook/workshop check") becomes "workshop check" (or delete with the function,
    see Module B); `:651` "all nine at once" becomes "all of them at once".
15. `probeDirBucket` (`:438-447`): keep while Workshop stays (it is its other caller, `:1490`). Delete it
    if Module B is also done.

Old cached state: `localStorage['nomadMenuTiles.v1']` may still hold `cookbook: true`; the pre-paint code
(`:265-270`) only walks tiles that exist, so the stale key is ignored. No edit.

### A4.2 `SD_Card_Template/admin.js`

- `:1636` `['cookbook','Cookbook'], ['workshop', 'Workshop'],`: remove `['cookbook','Cookbook'], `.
- `:1642` `const UL_PAGES = ['gallery', 'files', 'cookbook'];` becomes `['gallery', 'files']` (guide 06
  takes out `'files'`).
- `:2693` `Usage.NAMES`: remove `cookbook: 'Cookbook', `.

### A4.3 `SD_Card_Template/admin.html`

`:1159` "Upload lets visitors add photos to Gallery, files to Files and write recipes in Cookbook." becomes
"Upload lets visitors add photos to Gallery and files to Files." (guide 06 shortens it again).

### A4.4 `SD_Card_Template/.system-ui.json` and `nomad-icons.js`

- `.system-ui.json:1`: remove `"cookbook",` from `hiddenPages`.
- Optional: `nomad-icons.js:26` `'undo': ...` is used only by `cookbook.html:293` (`data-icon="undo"`;
  searched every kept `.html`/`.js` for `undo`, the other hits are prose or the Whiteboard's own
  `undo()`). Delete the line, or keep it as part of the generic icon set. Either is safe.

### A4.5 `firmware/JcorpNomadProject/NomadGuard.h` (the visitor write policy)

Current Cookbook rules (all read):

```c++
// :297-298
// The visitor caps on /save: a whiteboard layer, a recipe, and how many layers a board holds.
static const int NOMAD_WB_LAYER_MAX = 32 * 1024, NOMAD_WB_MAX_LAYERS = 32, NOMAD_RECIPE_MAX = 64 * 1024;
// :306 (in nomadVisitorPage)
  if (c.startsWith("/cookbook/")) return "cookbook";
// :331-342
static inline String nomadExtOf(const String &c) { ... }          // only caller: nomadIsRecipe
// A recipe file the Cookbook page reads and writes (cookbook.html RECIPE_RE).
static inline bool nomadIsRecipe(const String &c) {
  const String e = nomadExtOf(c);
  return e == "md" || e == "markdown" || e == "txt" || e == "json" || e == "cook";
}
// :362 (in nomadVisitorSaveMax)
  if (c.startsWith("/cookbook/") && nomadIsRecipe(c)) return NOMAD_RECIPE_MAX;
// :396-398 (in nomadWriteVerdict)
  } else if (!strcmp(page, "cookbook")) {          // recipes: write, edit and remove
    verbOk = verb == NV_CREATE || verb == NV_SAVE || verb == NV_DELETE;
    nameOk = nomadVisitorNameOk(c) && nomadIsRecipe(c);
```

Exact change (this is the diff that was applied and tested in the private copy):

```diff
-// The visitor caps on /save: a whiteboard layer, a recipe, and how many layers a board holds.
-static const int NOMAD_WB_LAYER_MAX = 32 * 1024, NOMAD_WB_MAX_LAYERS = 32, NOMAD_RECIPE_MAX = 64 * 1024;
+// The visitor caps on /save: a whiteboard layer, and how many layers a board holds.
+static const int NOMAD_WB_LAYER_MAX = 32 * 1024, NOMAD_WB_MAX_LAYERS = 32;
@@ nomadVisitorPage
   if (c.startsWith("/files/")) return "files";
-  if (c.startsWith("/cookbook/")) return "cookbook";
   if (c == "/.whiteboard" || c.startsWith("/.whiteboard/")) return "games";
@@
-// The extension of the last component, lower case already (canonical), "" if none.
-static inline String nomadExtOf(const String &c) {
-  const int slash = c.lastIndexOf('/'), dot = c.lastIndexOf('.');
-  if (dot <= slash + 1) return String("");
-  return c.substring(dot + 1);
-}
-
-// A recipe file the Cookbook page reads and writes (cookbook.html RECIPE_RE).
-static inline bool nomadIsRecipe(const String &c) {
-  const String e = nomadExtOf(c);
-  return e == "md" || e == "markdown" || e == "txt" || e == "json" || e == "cook";
-}
-
@@ nomadVisitorSaveMax
   if (nomadIsWhiteboardLayer(c)) return NOMAD_WB_LAYER_MAX;
-  if (c.startsWith("/cookbook/") && nomadIsRecipe(c)) return NOMAD_RECIPE_MAX;
   return 0;
@@ the class comment
-//   visitor-offered  Gallery and Files (add only), Cookbook recipes (add, save, delete), the
-//                    live whiteboard's layers: anyone, while the admin's switch for that page
+//   visitor-offered  Gallery and Files (add only), the live whiteboard's layers:
+//                    anyone, while the admin's switch for that page
@@ nomadWriteVerdict
     nameOk = verb == NV_MKDIR || nomadIsWhiteboardLayer(c);
-  } else if (!strcmp(page, "cookbook")) {          // recipes: write, edit and remove
-    verbOk = verb == NV_CREATE || verb == NV_SAVE || verb == NV_DELETE;
-    nameOk = nomadVisitorNameOk(c) && nomadIsRecipe(c);
   } else {                                         // gallery, files: add only
```

Resulting `nomadWriteVerdict` tail (exact code after removal):

```c++
  const char *page = nomadVisitorPage(c);
  if (!page) return refuse;
  bool verbOk, nameOk;
  if (!strcmp(page, "games")) {                    // the folder is made once, layers saved and cleared
    verbOk = (c == "/.whiteboard") ? verb == NV_MKDIR : (verb == NV_SAVE || verb == NV_DELETE);
    nameOk = verb == NV_MKDIR || nomadIsWhiteboardLayer(c);
  } else {                                         // gallery, files: add only
    verbOk = verb == NV_CREATE;
    nameOk = nomadVisitorNameOk(c);
  }
  if (!verbOk) return refuse;
  if (!visitorOn) return NW_GUESTS_OFF;
  return nameOk ? NW_OK : NW_TYPE;
```

Effect: any visitor write under `/Cookbook/` now gets `nomadVisitorPage() == nullptr`, so `refuse`
(`NW_ADMIN`, 401). A signed-in admin is unchanged (`if (signedIn) return NW_OK;` comes first, `:388`).
`nomadExtOf` and `nomadIsRecipe` have no other caller anywhere (`git grep`: only `NomadGuard.h:332-341`,
`:362`, `:398`, plus prose in `docs/security-fixes/6.2-guest-write-policy.md`). `NOMAD_RECIPE_MAX` has no
other user. Guide 04 (Games) later removes the whiteboard branch and guide 06 the Files branch; the
order between those and this module does not matter, the three branches are independent.

### A4.6 `firmware/JcorpNomadProject/JcorpNomadProject.ino`

| Line(s) | Current | Change | Why |
|---|---|---|---|
| 2411-2414 | comment: "/save writes land here, so a file saved into a content folder (the cookbook editor) needs that folder's index refreshed" | reword "(the cookbook editor)" to "(the admin file browser's editor)" | the call stays; `nomad-files.js:304` saves through `/save` |
| 2470-2471 | `kMenuPages[] = { ..., "translate", "cookbook", "workshop", "chat" }` | remove `"cookbook", ` | page key table |
| 2478-2479 | `kMenuPageNames[] = { ..., "Translate", "Cookbook", "Workshop", "Chat" }` | remove `"Cookbook", ` in the **same commit** | must stay index-aligned with `kMenuPages` (`sendPageOff`, `:2542`) |
| 2496-2497 | comment "the upload switches for gallery, files and cookbook" | "for gallery and files" | true after the change |
| 2530 | `{ "/cookbook.html", "cookbook" },` in `pageIndexForFile` | delete the pair | page file gone |
| 4314 | `",\"cookbook\":" + (menuDirHas("/Cookbook", MENU_ANY) ? "true" : "false") +` | delete the line | `/api/menu` key; the menu no longer reads it |
| 5838 | `filePath.startsWith("/Games/") \|\| filePath.startsWith("/Cookbook/") \|\|` | remove the `/Cookbook/` test | not a bucket any more |
| 5851 | `buckets[] = { ..., "/Games", "/Cookbook", "/Workshop", "/", NULL }` | remove `"/Cookbook", ` | full-scan bucket list |
| 6180 | `buckets[] = { ..., "Games", "Cookbook", "Workshop", NULL }` | remove `"Cookbook", ` | kept in step with 5851 (comment `:6178`) |
| 7356 | `{ "cookbook",    "/cookbook.html" },` | delete | removes `GET /cookbook` and `GET /cookbook.html` |
| 7764-7765 | comment "All the guard lets a visitor /save is a whiteboard layer or a recipe" | "...is a whiteboard layer" | true after A4.5 |

Do not touch `menuDirHas` / `MENU_ANY` (`:4266-4287`): Workshop still uses `MENU_ANY`, Archive/Maps use the
others. If Module B is also done, `MENU_ANY` loses its last user but stays harmless (`menuDirHas` keeps
`want == MENU_ANY` as a branch); guides 01/02 own `menuDirHas`.

### A4.7 `NomadStatus.h`, `NomadStatus.cpp`, `nomad_status_icons.c`, `preview.cpp`

- `NomadStatus.h:31-32` enum: remove `SK_COOKBOOK, `. `:34` `#define STATUS_SEGS 13` becomes `12` (it must
  equal `SK_COUNT`, `.ino:5235` says so). With Module B too: `11`. Other guides also shrink it.
- `NomadStatus.cpp:31` delete `LV_IMG_DECLARE(nomad_icon_k_cookbook);`; `:67` remove
  `{ "Cookbook", &nomad_icon_k_cookbook }, `; `:82` delete `0xc08457,   // Cookbook tan`; `:178` remove
  `{ "Cookbook", SK_COOKBOOK }, `. `kKinds` and `s_kindColor` are sized `SK_COUNT` and indexed by kind,
  so the entry in each must go in the same position as the enum entry.
- Delete `tools/screen/icons/k-cookbook.svg`, then regenerate:
  `python3 tools/screen/icongen.py firmware/JcorpNomadProject/nomad_status_icons.c` (needs Inkscape and
  Pillow). Expected diff: lines 1876-1902 (`nomad_icon_k_cookbook_map` and `nomad_icon_k_cookbook`) gone,
  nothing else. If a different Inkscape version changes other icons' bytes, the reviewer must look; do not
  hand-edit.
- `tools/screen/preview/preview.cpp:84-85` uses `SK_COOKBOOK`: change `m.segN = 12;` to `11` and drop
  `m.seg[11] = { SK_COOKBOOK, 6 };` (with Module B too: `segN = 10`, drop `m.seg[9]` and renumber
  `SK_FILES` to `m.seg[9]`). Not built by CI (`.github/workflows/firmware.yml` has no step for it), but it
  must still compile.

Effect on old cards: `statusKindForFolder("Cookbook")` returns `SK_OTHER`, so leftover recipes count as
"Other" in the scan ring. Correct behaviour.

### A4.8 `NomadUsage.h` (shared, see 6.4)

No Cookbook-specific line, but `USAGE_PAGES = sizeof(kMenuPages)/...` (`:25`) and the saved array
`pages` (`:104-105` write, `:148-149` read) are positional. Apply the shared fix in 6.4 in the same
commit as A4.6.

### A4.9 Card tools (`tools/card-tools/`), then rebuild the zip

- `media_types.py`: `:18` delete the `Cookbook  SD_Card_Template/cookbook.html ...` docstring line;
  `:50` delete `RECIPE = frozenset(...)`; `:77-86` delete the `NOT_RECIPE` comment, `NOT_RECIPE_STEMS`
  and `is_recipe()`; `:192-206` delete the `Bucket(folder="Cookbook", ...)` entry. Check:
  `RECIPE`, `is_recipe`, `NOT_RECIPE_STEMS` are used only in `add_media.py:124` (grep over the folder).
- `add_media.py:124-125`: delete the two-line `if bucket.folder == "Cookbook" ...` rule.
- `build_index.py:29-30`: remove `"/Cookbook", ` from `BUCKETS`; `:241` delete
  `"/Cookbook": ("recipe categories", "Cookbook"),` from `_NESTED`.
- `pictures.py` (the "Shrink recipe photos" job; not in the brief's list, found by searching "recipe"):
  `:21` delete the "Shrink recipe photos" docstring line; `:6` "The first three only add files. The last
  two overwrite pictures and ask first." becomes "...The last one overwrites pictures and asks first.";
  `:65-67` `RECIPE_W`, `RECIPE_Q`; `:77` `JOBS` remove `"recipes"`; `:78` `OVERWRITES = {"shrink"}`;
  `:581-583` delete `_plan_recipes`; `:665` remove `, "recipes": _plan_recipes(root)`; `:703-704` delete
  the recipes row; `:761-762` delete; `:786-788` delete. `--jobs` help (`:805`, `:813-815`) reads `JOBS`,
  so it follows automatically.
- `nomad_common.py:379-380` docstring: drop "Cookbook" from the list.
- `README.md` (card tools): `:109` delete the "Shrink recipe photos" bullet; `:111-112` "The two shrink
  jobs **replace**" becomes "The shrink job **replaces**"; `:257-258` drop "Cookbook" from the hidden-pages
  list; `:277` delete the `/Cookbook` table row.
- Screenshots: `docs/screens/10-add-media-pick-folder.png` (menu item 7 Cookbook), `20-check-card-fresh.png`
  (`/Cookbook` row), `40-pictures.png` (job 5), `61-rebuild-index.png` (`/Cookbook` bucket) show the
  feature. No generator exists in the repo (`tools/card-tools/dev/` holds only `cardzip.py` and
  `pin_translate.py`), so retake them by hand or accept them as slightly stale (owner question).
- Rebuild the zip: `bash tools/card-tools/build-zip.sh`, then `bash tools/card-tools/check-zip.sh` must
  pass. The zip carries `README.md`, `add_media.py`, `build_index.py`, `media_types.py`,
  `nomad_common.py`, `pictures.py` and screens `10` and `40` (`unzip -l`).

## A5. Shared touchpoints

| Registry | Entry | Line | Other owners |
|---|---|---|---|
| `kMenuPages` / `kMenuPageNames` | `"cookbook"` / `"Cookbook"` | `.ino:2471, 2479` | all removal guides |
| `pageIndexForFile` | `{ "/cookbook.html", "cookbook" }` | `.ino:2530` | all page guides |
| `kPageRoutes` | `{ "cookbook", "/cookbook.html" }` | `.ino:7356` | all page guides |
| `/api/menu` JSON | `"cookbook"` | `.ino:4314` | 01, 02, 04, 07, Workshop |
| bucket arrays | `/Cookbook` | `.ino:5838, 5851, 6180` | 04, 05, 06, Workshop |
| visitor write policy | `cookbook` branch | `NomadGuard.h:306, 362, 396-398` | 04 (whiteboard), 06 (files) |
| `visitorPageOn` comment | "gallery, files and cookbook" | `.ino:2496-2497` | 04, 06 |
| status kinds | `SK_COOKBOOK`, colour, icon, folder map | `NomadStatus.h:32`, `.cpp:31, 67, 82, 178` | 01, 02, 04, 05, 06, 07 |
| Usage counters | positional `pages[]` | `NomadUsage.h:25, 105, 149` | all |
| `admin.js` | `UI_PAGES`, `UL_PAGES`, `Usage.NAMES` | `:1636, 1642, 2693` | all |
| `.system-ui.json` | `hiddenPages` | `:1` | 01, 02, 03, 04, 07, Workshop |
| `menu.html` | tile, `optional`, `BUCKETS`, search loop, `BUCKET_ORDER`, `TILE_KEYS`/`runSix`, `set(...)`, More comments | see A4.1 | all |
| card tools | `media_types.BUCKETS`, `build_index.BUCKETS`/`_NESTED`, `nomad_common.page_hidden` docstring | see A4.9 | 04, 05, 06, Workshop |
| `tools/guardtest/guardtest.cpp` | Cookbook cases | see A8 | 04, 06 |
| `tools/pagetest/visitor_writes_test.mjs` | Cookbook block | `:105-122` | 04 (Whiteboard block), 06 (Files block) |

## A6. Firmware impact

- **Routes removed:** `GET /cookbook` and `GET /cookbook.html`, both `serveProtectedFile` via
  `kPageRoutes` (`.ino:7356`, registered at `:7372-7373`). After removal `/cookbook` (no dot) falls to
  `onNotFound` and gets `index.html` (`.ino:7453`); `/cookbook.html` (has a dot) goes to `sendSdFile`,
  which answers 404 once the file is gone (`.ino:7409-7438`, `:6481`).
- **Routes kept:** `POST /save` (`.ino:7746`), `POST /delete` (`:7740`, `handleDelete` `:4876`), `/listfiles`.
  Proof: `nomad-files.js:274, 304`, `theme-manager.js:136-138`, `admin.js:1765` (and, until 03/04,
  `chat.html:401`, `Games/Whiteboard.html:306, 363, 487`).
- **No** tasks, timers, mutexes, queues, NVS keys or settings keys of its own. The config writer queue
  carries recipe saves but is shared.
- **Globals:** `NOMAD_RECIPE_MAX` (a `static const int`, no storage). `g_ulOffMask` loses a bit position
  (runtime only, rebuilt from JSON by `refreshUiFlags`, `.ino:2505-2518`).
- **Card files:** reads `/Cookbook` for `/api/menu` (every 30 s, `menuFeaturesRefresh`), indexes it as a
  bucket into `/.system-index/Cookbook.index.ndjson` and nested `Cookbook__*.nested.ndjson`.
- **Boot work removed:** the `/Cookbook` bucket in the full index scan (`indexWorkerTask`, `:5851`). Note:
  an old card that still has `/Cookbook` will now have it enqueued once by `immediateEnqueueTopLevelTask`
  as an ordinary top-level folder (`:6203-6206`) when a boot reindex runs. Harmless, and the same as any
  other user folder.
- **Settings:** `/.system-ui.json` lists may hold `"cookbook"`. `dlOff`/`ulOff` entries are dropped on the
  next normalise because `pageBit("cookbook")` is 0 (`.ino:2582-2585`). `hiddenPages` keeps the string
  (any name under 24 chars is copied, `:2569-2573`), which is harmless.
- **Compile:** `NomadGuard.h` is included by `guardtest` and `uitest`; neither uses a removed symbol
  (grep for `nomadIsRecipe|nomadExtOf|NOMAD_RECIPE_MAX|cookbook` in `tools/uitest/uitest.cpp`: 0).
  The full firmware build was **UNVERIFIED** (no `arduino-cli` in this environment); run
  `tools/build.sh` for both boards.

## A7. Units and cards already in the field

- **Old page:** `/cookbook.html` is listed in the v1.0.x signed interface manifests (it is an interface
  path: a root file with an extension, `tools/ui-manifest.py:75-82`). Building the next release with
  `--previous` removes it automatically; also add it to `tools/ui-removed.txt` so a unit skipping a
  release still loses it. **1 remove.**
- **Sample content and the person's recipes** in `/Cookbook/`: not interface paths, so the updater can't
  list or delete them (`path_problem()` refuses non-interface paths, `ui-manifest.py:102-103`). They stay
  on the card, reachable through the admin file browser. That is the right outcome for people's own
  recipes. Release notes should say so.
- **Stale index files:** `/.system-index/Cookbook.index.ndjson` stays (the sweep, `.ino:1239-1290`, only
  looks at `.nested.ndjson`; nested Cookbook ones stay while `/Cookbook` exists). Harmless, a few KB.
- **Settings:** see A6. No migration needed.
- **Bookmarks:** `/cookbook` lands on the landing page; `/cookbook.html?r=...` gets 404.
- **Browser storage:** `localStorage` `nomadCookbookSize`, `nomad_cookbook_checks`,
  `nomad:cookbook:timers:v1`, `nomadMenuTiles.v1.cookbook` stay in visitors' browsers. Tiny; no cleanup
  proposed. No service worker or cache.
- **Old menu + new firmware** (UI not updated yet): the old `menu.html` asks `/api/menu` for `cookbook`,
  gets nothing, marks it unknown and retries up to 5 times over 25 s (`menu.html:1521-1526`). Harmless.
- **Count against the 512-remove limit:** 1 (Module A).

## A8. Tests

- `tools/guardtest/guardtest.cpp` (edit, keep the cases as regression checks that Cookbook is no longer a
  visitor page). Tested in a private copy: **384 passed, 0 failed** (baseline also 384).
  - `:192` `T(guest("/Cookbook/Soup.md") == NW_OK);` becomes `== NW_ADMIN`.
  - `:200` `T(guestOff("/Cookbook/Soup.md") == NW_GUESTS_OFF);` becomes `== NW_ADMIN`.
  - `:241` `T(pageIs("/Cookbook/Soups/x.md", "cookbook"));` becomes `T(pageIs("/Cookbook/Soups/x.md", nullptr));`.
  - `:247-258` replace the "Cookbook: recipes may be written" block with:
    ```c++
    // --- Cookbook was removed: an old card's /Cookbook folder is the admin's, like any folder
    for (NomadWriteVerb v : { NV_CREATE, NV_SAVE, NV_DELETE, NV_RENAME, NV_MKDIR }) {
      T(guest("/Cookbook/Soup.md", v) == NW_ADMIN);
      T(guestOff("/Cookbook/Soup.md", v) == NW_ADMIN);
    }
    T(admin("/Cookbook/Soup.md", NV_DELETE) == NW_OK);       // the admin can still clear it out
    ```
  - `:279` `T(nomadVisitorSaveMax("/cookbook/soup.md") == 65536);` becomes `== 0`. `:281` stays.
- `tools/pagetest/visitor_writes_test.mjs`: delete `:105-122` and the header bullet `:7`. The remaining
  check that `NomadUI.authHeaders()` carries the sign-in is in the Files block (`:96`), which guide 06
  removes; whoever runs last must keep one `authHeaders()` check (owner of guide 06, or keep it on the
  admin page). Needs Playwright (not run here: SKIP).
- CI: no glob or step names Cookbook (`.github/workflows/firmware.yml` grep: 0).
- New check worth adding: in `tools/pagetest/run.sh` or a small Python test, fail if
  `SD_Card_Template/cookbook.html` or a `"cookbook"` string reappears in `admin.js`/`menu.html`
  (the Proof commands in A10 can be that test).

## A9. Documentation and strings

| Where | Text | Action |
|---|---|---|
| `README.md:49` | "visitors can add photos to Gallery and files to Files and write recipes in Cookbook" | drop "and write recipes in Cookbook" |
| `README.md:77` | "**Cookbook:** recipe library with tick-off..." | delete the bullet |
| `README.md:184` | list of folders incl. `/Cookbook` | remove `` `/Cookbook`, `` |
| `README.md:190` | "Games, Maps, Archive, Translate, Cookbook, Workshop and Chat start hidden" | drop "Cookbook" |
| `README.md:263-267` | `/Cookbook` block in Folder Structure | delete 5 lines |
| `README.md:303` | "**Recipes:** `.md`, `.cook`, or `.json` files in `/Cookbook`" | delete |
| `docs/INSTALL.md:694` | starting page settings list | drop "Cookbook" |
| `docs/INSTALL.md:705-706` | folder list | remove `` `Cookbook`, `` |
| `docs/INSTALL.md:748` | hidden pages list | drop "Cookbook" |
| `todo.md:246` | "Archive, Translate, Cookbook, Workshop and Chat start hidden" | drop "Cookbook" (or close the item) |
| `todo-plan.md:603, 606` | proposed defaults naming cookbook | drop cookbook |
| `admin.html:1159` | uploads help | A4.3 |
| `tools/card-tools/README.md`, `pictures.py`, `media_types.py`, `nomad_common.py` | A4.9 | |
| `firmware` comments | `.ino:2411, 2496, 7764`; `NomadGuard.h:338, 370` | A4.5, A4.6 |
| `docs/security-fixes/6.2-guest-write-policy.md:9, 13, 50, 134, 150, 156, 161-162, 183-185, 235, 254, 369, 376, 425, 429-430, 457, 472, 502, 539, 562, 567, 591, 613`; `6.3-untrusted-documents-and-admin-session.md:225, 558`; `R-ui-redesign-spec.md:105, 307`; `security-fixes/README.md:281, 312` | design records of past work | **keep unchanged** (historical); optionally one line at the top of 6.2 saying Cookbook was later removed |
| `docs/security-fixes/assets/nomad-ui-mockup.png` | mockup shows "Cooking Pancakes" | keep (historical asset) |

## A10. Proof of removal

Run from the repository root after the work. Each must print nothing unless noted.

```sh
git ls-files SD_Card_Template/cookbook.html SD_Card_Template/Cookbook tools/screen/icons/k-cookbook.svg
git grep -n -i -E 'cookbook|nomadIsRecipe|nomadExtOf|NOMAD_RECIPE_MAX|SK_COOKBOOK|k_cookbook|ic-cook|is_recipe|NOT_RECIPE|_plan_recipes|RECIPE_W' \
  -- . ':!docs/security-fixes' ':!docs/media-only-cleanup' ':!*.zim'
#   allowed: tools/guardtest/guardtest.cpp (the regression cases in A8), tools/ui-removed.txt (/cookbook.html)
git grep -n -E '\.cook\b|cooklang' -- . ':!docs/security-fixes' ':!docs/media-only-cleanup' ':!*.zim'
git grep -n -i 'recipe' -- SD_Card_Template tools firmware README.md docs/INSTALL.md ':!*.min.js' ':!*.zim' ':!SD_Card_Template/EmulatorJS'
#   allowed: tools/guardtest/guardtest.cpp comment only
unzip -l SD_Card_Template/Travel-Card-Tools.zip >/dev/null && bash tools/card-tools/check-zip.sh
bash tools/guardtest/run.sh                # "N passed, 0 failed"
node tools/pagetest/links_test.mjs
python3 -I tools/pagetest/check_pages.py
```

## A11. Order of work, and what depends on other guides

1. A4.1-A4.4 (template), A4.9 (card tools + zip), A9 docs: independent of everything.
2. A4.5 (`NomadGuard.h`) with A8 guardtest edits, in one commit. Independent of guides 04/06 (separate
   branches).
3. A4.6 + A4.7 + A4.8 + the shared Usage fix (6.4) in one commit. If several guides edit `kMenuPages`,
   do all of them in one commit with one Usage migration.
4. Regenerate `nomad_status_icons.c` once after every guide has deleted its `k-*.svg` (01, 02, 04, 05,
   06, 07 and this one), to avoid regenerating six times.
5. `tools/ui-removed.txt` and release notes last.

## A12. Risks, unknowns and questions for the owner

- **Usage counters misattributed** (see 6.4): needs a shared decision.
- **Security change:** visitors lose write and delete on `/Cookbook`. Intended (owner decision "Visitor
  uploads: Gallery only"). Covered by the new guardtest cases.
- **People's recipes stay on cards.** Should the release notes tell owners to delete `/Cookbook` from the
  admin file browser? Should the indexer skip `/Cookbook` (add to `shouldSkipIndexingPath`, `.ino:874`)?
  Recommendation: no, it is ordinary user content now.
- **Screenshots** in `tools/card-tools/docs/screens/` (10, 20, 40, 61): retake or accept stale?
- If the owner keeps Cookbook after all: skip this module; nothing else depends on it.

---

# Module B: Workshop

## B1. What this feature is

**Visitor.** A home card (`menu.html:245`, among the spec's main cards, not inside More) opens
`/workshop`. The page lists every file under `/Workshop` at any depth (`listWorkshop`,
`workshop.html:379-409`: the recursive index through `NomadIndex.fetch('/Workshop')`, else a live walk
through `NomadList.dir`, up to 64 folders and 4 levels). Files group into models or model folders
(Printables/Thingiverse layout, `SUBFOLDER_RE`, `:372`). Opening a model shows a photo, a "Load 3D preview"
button that downloads the file through `/media?file=` and draws it with WebGL (`NomadModel.load`,
`NomadModel.Viewer`, `:697`, `:719`), a print check against a build volume, the model's notes rendered as
safe Markdown (`renderMarkdown`, `safeLink`, `:881-942`), and a Download link (`data-dl`, governed by
`NomadUI.applyDownloadPolicy()`, `:277`). Search on the home screen lists model files and opens
`/workshop#open=<path>` (`menu.html:843-847`, `:1349`). Visitors cannot write to `/Workshop`
(`NomadGuard.h:373-374`, it is in "everything else").

**Admin.** Pages row with show/hide and a Downloads switch (`admin.js:1636`, `DL_PAGES` `:1641`); Usage
name (`:2693`).

**End to end.**

- Page loads `/master.css`, `/theme-boot.js`, `/theme-manager.js`, `/nomad-utils.js`,
  `/assets/nomad-model.js?v=2` (lines 11-15), `/Logo.png`, `favicon.ico`.
- `assets/nomad-model.js` (639 lines, read top, parsers, loader and API): STL/OBJ/3MF parsers and a raw
  WebGL viewer, no three.js. For 3MF it loads `/assets/unzipit.min.js` on demand
  (`nomad-model.js:250-270`).
- Routes used: `/api/index?path=/Workshop` (via `NomadIndex`), `/listfiles`, `/media?file=` (models and
  download), direct file GETs for notes and photos. All shared and kept.
- File formats: `VIEWABLE = ['stl','obj','3mf']`, `OTHER = ['gcode','bgcode','gco','amf','ply','step',
  'stp','scad','f3d','sldprt','ipt','blend','3ds','dae','dxf','svg','zip']`, `NOTE_RE = /\.(md|markdown|txt|nfo)$/i`
  (`workshop.html:282-287`).
- Firmware MIME types: **none** for `.stl/.3mf/.obj/.gcode`. `mimeForPath` (`.ino:6410-6433`) and
  `getMimeType` (`.ino:6436-6452`) have no model entries; models go out as `application/octet-stream`.
  The brief guessed otherwise; nothing to remove.
- Browser storage: `localStorage` `nomadWorkshopSize` (`:345`, `:547`), `nomadWorkshopColor` (`:720`,
  `:1009`, `:1018`), `nomadWorkshopBuildVolume` (`BV_KEY`, `:288`); the shared load guard in
  `sessionStorage`. No service worker or caches.

## B2. Inventory

| Path | Action | What | Evidence |
|---|---|---|---|
| `SD_Card_Template/workshop.html` | DELETE | the page, 1,050 lines, 49,760 B | read script in full (`:170-1050`) |
| `SD_Card_Template/Workshop/` | DELETE | 4 files, 3,487 B: `Calibration Cube 20mm.stl`, `Calibration Cube 20mm.txt`, `Hex Coaster 80mm.stl`, `L Bracket 60mm.stl` | `git ls-files` |
| `SD_Card_Template/assets/nomad-model.js` | DELETE | WebGL model viewer, 24,750 B | only loader is `workshop.html:15` |
| `tools/screen/icons/k-workshop.svg` | DELETE | status icon source | `icongen.py:52-53` |
| `SD_Card_Template/assets/unzipit.min.js` | KEEP-SHARED (DELETE only after guide 06) | 3MF unzip; also used by `assets/nomad-docs.js:109-122` (docview, guide 06) | read |
| `THIRD-PARTY-NOTICES.md:53` | KEEP-SHARED (delete with unzipit) | unzipit row | read |
| `firmware/JcorpNomadProject/JcorpNomadProject.ino` | EDIT | page tables, buckets, menu probe, route | `:2471, 2479, 2531, 4315, 5838-5839, 5851, 6180, 7357` |
| `firmware/JcorpNomadProject/NomadGuard.h` | EDIT (comment) | "Workshop" in class comment | `:373-374` |
| `NomadStatus.h`, `NomadStatus.cpp` | EDIT | `SK_WORKSHOP` | `.h:32, 34`; `.cpp:32, 67, 83, 178` |
| `nomad_status_icons.c` | REGENERATE | drops lines 2146-2172 | `icongen.py` |
| `NomadUsage.h` | EDIT (shared, 6.4) | positional counts | `:25, 105, 149` |
| `tools/screen/preview/preview.cpp` | EDIT | `SK_WORKSHOP` | `:84` |
| `SD_Card_Template/menu.html` | EDIT | card, icon CSS, search, probes | see B4 |
| `SD_Card_Template/admin.js` | EDIT | `UI_PAGES`, `DL_PAGES`, Usage names | `:1636, 1641, 2693` |
| `SD_Card_Template/.system-ui.json` | EDIT | `"workshop"` | `:1` |
| `tools/card-tools/media_types.py` | EDIT | `MODEL_3D`, `MODEL_OTHER`, `NOTE`, Workshop bucket | `:19, 51-55, 207-221` |
| `tools/card-tools/build_index.py` | EDIT | bucket, nested label | `:30, 242` |
| `tools/card-tools/nomad_common.py` | EDIT | docstring | `:379-380` |
| `tools/card-tools/README.md` | EDIT | hidden pages, formats row | `:257-258, 278` |
| screens `10`, `20`, `61` | EDIT (retake) | show Workshop | viewed |
| `SD_Card_Template/Travel-Card-Tools.zip` | REGENERATE | | `check-zip.sh` |
| `tools/pagetest/links_test.mjs` | EDIT | `safeLink` from `workshop.html` | `:22-30` |
| `tools/guardtest/guardtest.cpp` | KEEP (optional reword) | `/Workshop` used as an admin-only fixture | `:186, 218, 320` |
| `tools/ui-removed.txt` | EDIT | add 2 (3) paths | |
| `README.md`, `docs/INSTALL.md`, `todo.md`, `todo-plan.md`, `LICENSING.md` | EDIT | see B9 | |
| `case/*.stl` (3 files) | KEEP | the device's case, not Workshop content | see B3 |

## B3. Whole files and folders to delete

| Path | Files | Size | Proof (Pass D) |
|---|---|---|---|
| `SD_Card_Template/workshop.html` | 1 | 49,760 B | Mentions: `.ino:2531, 7357` (edited), `menu.html:245, 1349` (edited), `links_test.mjs:22-23` (edited), `media_types.py:19` (edited), `docs/security-fixes/6.3*` (historical). |
| `SD_Card_Template/Workshop/` | 4 | 3,487 B | Only `workshop.html` reads `/Workshop`. The sample names appear nowhere else (`git grep -i "calibration\|coaster\|bracket"`: only prose in `workshop.html:293-295`, `nomad-model.js:12`, `media_types.py:215`, `README.md:270-271`, plus unrelated `Games/Toolkit.html` and minified vendor code). Not in `THIRD-PARTY-NOTICES.md` sample table (`:85-102`). |
| `SD_Card_Template/assets/nomad-model.js` | 1 | 24,750 B | `git grep -n "nomad-model\|NomadModel"`: only `workshop.html:15, 280, 697, 719, 856` and the file itself. No firmware, tool, test or manifest list names it (the UI manifest is built by walking the folder, `ui-manifest.py:107-128`). |
| `tools/screen/icons/k-workshop.svg` | 1 | small | Output symbol used only at `NomadStatus.cpp:32, 67`. |

**`assets/unzipit.min.js`** (15,362 B): loaded only by `nomad-model.js:267` and `nomad-docs.js:112`
(`git grep -n -i unzipit`: those two, `THIRD-PARTY-NOTICES.md:53`, and a mention in
`docs/security-fixes/6.5-wifi-mode-hardening.md:70`). `nomad-docs.js` is loaded only by `docview.html:14`
(guide 06). So: if guide 06 also removes `docview.html`/`nomad-docs.js`, delete `unzipit.min.js`, its
`THIRD-PARTY-NOTICES.md:53` row, and list `/assets/unzipit.min.js` in `ui-removed.txt`. If 06 is skipped,
keep it. Kept pages checked for other zip readers: `epub.html`/`comics.html` use `jszip.min.js` /
`uncompress.js` (guide 05), not unzipit.

**`case/*.stl`** (`NomadMk4_RevG_Bottom.stl`, `..._USB-A_Top.stl`, `..._USB-C_Top.stl`): the device's
enclosure, licensed CC BY-SA in `LICENSING.md:9`. Nothing in `workshop.html`, `nomad-model.js`,
`media_types.py` or the firmware references `case/` (grep for `case/` and the file names in those files:
0), and the card template does not include them. They stay.

Forward dependencies of `workshop.html` (Pass E), all kept: `master.css`, `theme-boot.js`,
`theme-manager.js`, `nomad-utils.js` (`NomadIndex`, `NomadList`, `NomadImages`, `NomadBack`, `NomadPrefs`,
`NomadUI.applyDownloadPolicy`, `normalizePath`: all used by kept pages such as `movies.html`,
`gallery.html`). It does **not** load `nomad-icons.js`. No Workshop-only CSS in `master.css` (grep for
`workshop|model|stage|swatch` in `master.css`: no Workshop rules; the page keeps its styles inline).

## B4. Edits, file by file

### B4.1 `SD_Card_Template/menu.html`

1. `:119` delete `.ic-tool { --nx-ic: ... }` (only `:245` uses `ic-tool`).
2. `:245` delete the Workshop tile line.
3. `:264` remove `workshop: 1` from `optional` (mind the comma).
4. `:284` `BUCKETS`: remove `'Workshop'`.
5. `:830` delete `const MODEL_RE = ...;` and `:843-847` the `byBucket['Workshop']` loop; fix the comment
   `:827` ("Workshop: printable models.").
6. `:884` delete `else if(p.includes('/workshop/')) e.bucket = 'Workshop';`.
7. `:888` remove `'Workshop'` from the list.
8. `:904` remove `|| e.bucket === 'Workshop'` (and `:903-904` together read cleanly after A and B).
9. `:1158` remove `|| bucket === 'workshop'`.
10. `:1246` `BUCKET_ORDER`: remove `Workshop:7, `.
11. `:1349` delete the Workshop deep-link line.
12. `:1413` `TILE_KEYS`: remove `'workshop'` **and** `:1490` `withTimeout(probeDirBucket('/Workshop'), 4000),`
    in the same edit (positional).
13. `:1430` remove `set('Workshop', 'workshop');`.
14. If Module A is also done: delete `probeDirBucket` (`:437-447`) and its comment; it then has no caller.
    Comments at `:1474` ("all six") and `:1483` ("the six separate checks", `runSix`) become wrong in
    number once any tile goes; reword to "each" (rename `runSix` optional).

### B4.2 `SD_Card_Template/admin.js`

- `:1636` remove `['workshop', 'Workshop']`.
- `:1641` `DL_PAGES`: remove `'workshop'`.
- `:2693` `Usage.NAMES`: remove `workshop: 'Workshop', `.

### B4.3 `SD_Card_Template/.system-ui.json`

Remove `"workshop",` from `hiddenPages`.

### B4.4 `JcorpNomadProject.ino`

| Line(s) | Change |
|---|---|
| 2471 | `kMenuPages`: remove `"workshop", ` |
| 2479 | `kMenuPageNames`: remove `"Workshop", ` (same commit, keeps alignment) |
| 2531 | `pageIndexForFile`: remove `{ "/workshop.html", "workshop" }` (fix the line's trailing comma/brace: the line is `    { "/workshop.html", "workshop" }, { "/chat.html", "chat" } };`) |
| 4315 | `/api/menu`: delete `",\"workshop\":" + (...) + "}";` and move the closing `+ "}"` onto the previous line. With Module A done too, the line before is `translate`'s; the result must still end the JSON object. |
| 5838-5839 | `triggerIndexingIfNeeded`: remove the `/Workshop/` test (fix the `\|\|` and `)` on the line before) |
| 5851 | `indexWorkerTask` buckets: remove `"/Workshop", ` |
| 6180 | `immediateEnqueueTopLevelTask` buckets: remove `"Workshop", ` |
| 7357 | `kPageRoutes`: delete `{ "workshop",    "/workshop.html" },` |

Downloads: `downloadsOffFor()` (`.ino:2503`) uses `pageBitForPath`; after removal `/Workshop/...` maps to
bit 0, so only the master downloads switch applies to leftover files. Fine.

### B4.5 `NomadGuard.h` (comment only)

`:373-374` "media folders, Archive (...), Translate, Maps, Workshop, every dot folder" stays true (the folder
is still admin-only), but it names a removed section; drop "Workshop," (guides 01, 02, 07 drop their names
from the same line).

### B4.6 Status screen

- `NomadStatus.h:32` remove `SK_WORKSHOP, `; `:34` `STATUS_SEGS` down by one (12, or 11 with Module A).
- `NomadStatus.cpp:32` delete `LV_IMG_DECLARE(nomad_icon_k_workshop);`; `:67` remove
  `{ "Workshop", &nomad_icon_k_workshop }`; `:83` delete `0xa9e34b,   // Workshop lime`; `:178` remove
  `{ "Workshop", SK_WORKSHOP }, `.
- Delete `tools/screen/icons/k-workshop.svg`, regenerate `nomad_status_icons.c` (expected: lines
  2146-2172 gone).
- `preview.cpp:84`: drop `m.seg[9] = { SK_WORKSHOP, 2500 };`, renumber the following entries and lower
  `segN` (see A4.7 for the both-modules version).

### B4.7 Card tools, then rebuild the zip

- `media_types.py`: `:19` delete the Workshop docstring line; `:51-55` delete `MODEL_3D`, `MODEL_OTHER`
  and `NOTE` (grep: used only by the Workshop bucket, `:211-213`); `:207-221` delete the
  `Bucket(folder="Workshop", ...)` entry.
- `build_index.py:30` remove `"/Workshop", `; `:242` delete the `_NESTED` entry.
- `nomad_common.py:379-380` docstring: drop "Workshop".
- `README.md` (card tools) `:257-258` drop "Workshop"; `:278` delete the `/Workshop` row.
- Screens `10` (item 8), `20` (`/Workshop` row), `61` (`/Workshop` bucket): retake or accept stale.
- `bash tools/card-tools/build-zip.sh`; `check-zip.sh` must pass.

`add_media.py`, `pictures.py`, `cards.py`, `format_card.py`: no Workshop handling (`cards.py`/`format_card.py`
"model" is the disk model, a dead end).

## B5. Shared touchpoints

Same registries as A5, with `workshop` entries: `kMenuPages`/`kMenuPageNames` (`.ino:2471, 2479`),
`pageIndexForFile` (`:2531`), `kPageRoutes` (`:7357`), `/api/menu` (`:4315`), bucket arrays (`:5839, 5851,
6180`), status kinds (`NomadStatus.h:32`, `.cpp:32, 67, 83, 178`), Usage counters, `admin.js:1636, 1641,
2693`, `.system-ui.json`, `menu.html` (B4.1), card tools (`media_types.BUCKETS`, `build_index`),
`nomad_common` docstring, and:

| Item | Entry | Other owner |
|---|---|---|
| `assets/unzipit.min.js` | shared 3MF/DOCX unzip | guide 06 (`nomad-docs.js`) |
| `THIRD-PARTY-NOTICES.md:53` | unzipit row | guide 06 |
| `tools/pagetest/links_test.mjs` | `safeLink` block `:22-30` | guide 05 owns the other block (`nomad-epub-guard.js`, `:32-40`); if both go, the suite has no cases left and `run.sh:14` should drop it |
| `NomadGuard.h:373-374` comment | "Workshop" in the admin-only list | 01, 02, 07 |
| `DL_PAGES` | `'workshop'` | 02, 05, 06 |

## B6. Firmware impact

- **Routes removed:** `GET /workshop`, `GET /workshop.html` (`kPageRoutes`, `.ino:7357`). Afterwards
  `/workshop` gets `index.html`, `/workshop.html` 404 (same mechanism as A6).
- No API routes, tasks, timers, queues, mutexes, NVS or settings keys of its own. No MIME entries.
- Reads `/Workshop` every 30 s for `/api/menu` (`menuDirHas`, stops at the first entry); bucket index
  `/.system-index/Workshop.index.ndjson` and `Workshop__*.nested.ndjson`. Old cards: `/Workshop` gets
  enqueued as an ordinary top-level folder on a boot reindex (as A6).
- `pageBitForPath` / `g_dlOffMask` lose the workshop bit (runtime only).
- Compile: no test includes anything Workshop-specific. Full firmware build **UNVERIFIED** here.

## B7. Units and cards already in the field

- **Old interface files:** `/workshop.html`, `/assets/nomad-model.js` (and `/assets/unzipit.min.js` if guide
  06 is done) were in the v1.0.x manifests; `--previous` removes them; add them to `tools/ui-removed.txt`
  too. **2 removes** (3 with unzipit).
- **Sample models and people's models** in `/Workshop/`: not interface paths, stay on the card, reachable
  in the admin file browser.
- **Settings:** `"workshop"` in `dlOff` is dropped on the next normalise; in `hiddenPages` it stays,
  harmless.
- **Browser storage:** `nomadWorkshopSize`, `nomadWorkshopColor`, `nomadWorkshopBuildVolume`,
  `nomadMenuTiles.v1.workshop` stay; tiny; no cleanup proposed.
- **Bookmarks:** `/workshop?m=...` lands on the landing page; `/workshop.html` 404.
- **Old menu + new firmware:** as A7 (up to 5 extra `/api/menu` retries).
- Count: 2 or 3 of 512.

## B8. Tests

- `tools/pagetest/links_test.mjs`: delete `:22-30` (the `workshop.html: readme links` block). Tested in a
  private copy with `workshop.html` deleted: `18 passed, 0 failed`. The header comment (`:1-6`) stays true.
- `tools/guardtest/guardtest.cpp:186, 218, 320`: `/Workshop` is used as an ordinary admin-only folder and
  a sandboxed-HTML fixture. The assertions stay true after removal. Keep, or rename the path to a neutral
  folder (for example `/Projects`) so the word disappears; either passes.
- No CI glob names Workshop.
- New check: the A10/B10 grep commands as a CI step.

## B9. Documentation and strings

| Where | Text | Action |
|---|---|---|
| `README.md:78` | "**Workshop:** 3D-print model library..." | delete |
| `README.md:184` | folder list | remove `` `/Workshop` `` |
| `README.md:190` | hidden pages list | drop "Workshop" |
| `README.md:269-272` | `/Workshop` block in Folder Structure | delete 4 lines |
| `README.md:304` | "**3D Models:** ..." | delete |
| `docs/INSTALL.md:694, 706, 748-749` | lists | drop "Workshop" |
| `todo.md:246`, `todo-plan.md:603, 606` | defaults | drop workshop |
| `LICENSING.md:9` | "Case models (`*.stl`)" | optional: "Case models (`case/*.stl`)", since the glob also matched the Workshop samples; after removal the only `.stl` files are in `case/` anyway |
| `THIRD-PARTY-NOTICES.md:53` | unzipit | delete only with the file |
| `nomad-model.js:12, 357` | usage comments naming `/Workshop` | go with the file |
| `docs/security-fixes/6.2*.md:105, 123, 370, 466, 562`; `6.3*.md:13, 81, 226, 235, 480, 537, 558, 645`; `6.5-wifi-mode-hardening.md:70`; `R-ui-redesign-spec.md:103, 307`; `security-fixes/README.md:234, 312` | historical records | keep |

## B10. Proof of removal

```sh
git ls-files SD_Card_Template/workshop.html SD_Card_Template/Workshop SD_Card_Template/assets/nomad-model.js tools/screen/icons/k-workshop.svg
git grep -n -i -E 'workshop|NomadModel|nomad-model|SK_WORKSHOP|k_workshop|ic-tool|MODEL_3D|MODEL_OTHER' \
  -- . ':!docs/security-fixes' ':!docs/media-only-cleanup' ':!*.zim'
#   allowed: tools/ui-removed.txt; tools/guardtest/guardtest.cpp if the fixtures were kept (B8)
git grep -n -i -E '\b(stl|3mf|gcode|bgcode)\b' -- SD_Card_Template tools/card-tools README.md docs/INSTALL.md ':!*.min.js' ':!*.zim' ':!SD_Card_Template/EmulatorJS' ':!SD_Card_Template/assets/maps' ':!SD_Card_Template/assets/leaflet'
#   expected: nothing (LICENSING.md and case/ are outside these paths and stay)
git grep -n unzipit -- . ':!docs/security-fixes' ':!docs/media-only-cleanup'
#   expected after guide 06 as well: nothing but tools/ui-removed.txt; without guide 06: nomad-docs.js and THIRD-PARTY-NOTICES.md
node tools/pagetest/links_test.mjs && bash tools/card-tools/check-zip.sh && bash tools/guardtest/run.sh
```

## B11. Order of work, and what depends on other guides

1. B4.1-B4.3, B4.7, B9, and delete `workshop.html`, `Workshop/`, `nomad-model.js` with the `links_test`
   edit in the same commit (or `links_test` fails: `extract('workshop.html', ...)` throws).
2. B4.4 + B4.6 + the shared Usage fix (6.4) in one firmware commit (with Module A's if both are done).
3. `unzipit.min.js` only after guide 06 has removed `nomad-docs.js`.
4. Icons regenerated once for all guides; `ui-removed.txt` last.

## B12. Risks, unknowns and questions for the owner

- Same Usage-counter risk as Module A.
- People's 3D models stay on cards; say so in release notes.
- `unzipit.min.js` depends on guide 06's outcome.
- Screenshots (10, 20, 61): retake or accept stale.
- If the owner keeps Workshop: skip this module; nothing else depends on it. Workshop has no write path,
  so keeping it has no security cost.

---

# Notes that apply to both modules

## 6.4 Shared fix: the Usage counters are positional

`NomadUsage.h` saves `"pages":[n0, n1, ...]` in `/config/usage.json` in `kMenuPages` order (`:104-105`) and
reads it back by index (`:148-149`). Baseline order: `movies, shows, music, books, gallery, files, games,
maps, archive, translate, cookbook, workshop, chat` (`.ino:2470-2471`). Removing any entry before the end
shifts the later ones, so on the first boot after the update an old unit credits, for example, Workshop's
saved count to whatever now sits at index 10. Options (owner decides, one fix for all guides):

1. **Recommended:** write `"v":2` and save `pages` as an object keyed by page name (as the API already
   does, `:113-114`). When loading a `v:1` file, map the array through a frozen copy of the baseline
   13-name order (a `static const char *const kUsagePagesV1[]` in `NomadUsage.h`) and keep only names still
   in `kMenuPages`.
2. Drop the per-page counts of a `v:1` file on load (simplest; loses history).
3. Leave it (counts are wrong until the admin presses Reset in Usage).

## 7. Interface removes, both modules

`tools/ui-removed.txt` additions (append; the file says never delete lines):

```
/cookbook.html
/workshop.html
/assets/nomad-model.js
/assets/unzipit.min.js      # only if guide 06 removes assets/nomad-docs.js
```

That is 1 (A) + 2 (B) + 1 (shared) = up to 4 of the 512 removes. No folder-sized removal here.

## 13. Search log

Read in full: `00-research-brief.md`, `cookbook.html` (1,542 lines; head CSS skimmed lines 16-240, all markup
and script read), `workshop.html` script and markup (`:170-1050`; CSS `:16-170` skimmed),
`NomadGuard.h:160-200, 270-470`, `NomadUsage.h` (all), `links_test.mjs` (all), `visitor_writes_test.mjs` (all),
`guardtest.cpp:25-50, 170-330`, `media_types.py:1-260`, `pictures.py:1-90, 570-600, 650-800`,
`build_index.py:20-40, 230-300`, `add_media.py:95-135`, `nomad_common.py:360-400`, `icongen.py` (all),
`preview.cpp:60-100`, `NomadStatus.cpp:20-100, 160-200`, `NomadStatus.h:20-40`, `.ino` ranges
`860-900, 1236-1290, 2395-2545, 2570-2600, 4250-4330, 4876-4908, 5210-5250, 5815-5870, 5920-5960,
6095-6140, 6165-6240, 6380-6480, 7320-7460, 7740-7830, 8290-8312`, `NomadGuardWeb.h:60-110`,
`nomad-utils.js:500-640`, `nomad-model.js:1-40, 250-300, 340-400, 625-639`, `menu.html:85-126, 225-300,
430-470, 640-735, 815-910, 1140-1170, 1240-1250, 1335-1355, 1405-1545`, `admin.js:1625-1660, 2680-2700`,
`admin.html:1150-1165`, `ui-manifest.py:1-135`, `THIRD-PARTY-NOTICES.md:35-110`, `LICENSING.md:1-30`,
`README.md` relevant blocks, `INSTALL.md:688-752`, `card-tools/README.md:100-115, 252-282`,
`check_pages.py:1-40`, `tools/pagetest/run.sh`, `tools/card-tools/run.sh`, `tools/guardtest/run.sh`.
Images viewed: card-tools screens 02 (no hit), 10, 20, 40, 61 (hits), `docs/security-fixes/assets/nomad-ui-mockup.png` (hit, historical).

| Pattern (git grep unless noted) | Hits | Notes |
|---|---|---|
| `-i cookbook\|workshop` (all tracked) | 31 files | per-file counts: 6.2 doc 24, menu.html 24, workshop.html 23, cookbook.html 23, guardtest 20, .ino 14, 6.3 doc 9, README 9, media_types 7, icons.c 6, NomadStatus.cpp 6, NomadGuard.h 6, visitor_writes 5, card-tools README 5, admin.js 4, pictures.py 3, build_index 3, security README 3, R-ui spec 3, INSTALL 3, preview.cpp 2, links_test 2, nomad_common 2, todo-plan 2, nomad-model.js 2, add_media 1, todo 1, NomadStatus.h 1, admin.html 1, .system-ui.json 1, the sample ZIM (binary, Wikipedia text: dead end) |
| `nomadExtOf\|nomadIsRecipe\|NOMAD_RECIPE_MAX\|nomadVisitorSaveMax\|nomadVisitorPage\|nomadVisitorNameOk\|NOMAD_WB_*` | 30 | NomadGuard.h, NomadGuardWeb.h:91, .ino:2496, 7768-7778, guardtest, 6.2 doc |
| `'/save'` / `"/save"` callers | 10 | Whiteboard x2, nomad-files.js, chat.html, cookbook.html, theme-manager.js, firmware, NomadGuardWeb, NomadLimit, visitor_writes |
| `'/delete'` callers | 5 | Whiteboard, admin.js, nomad-files.js, cookbook.html, theme-manager.js |
| `-i unzipit` | 9 | nomad-docs.js, nomad-model.js, unzipit itself, THIRD-PARTY, 6.5 doc |
| `nomad-docs\|nomad-model\|NomadModel` | 10 | docview.html, workshop.html, nomad-model.js, 6.3 doc |
| `-i '\.cook\b\|cooklang'` | 12 | README, sample, cookbook.html, docs, NomadGuard, card-tools, guardtest |
| `SK_COOKBOOK\|SK_WORKSHOP\|STATUS_SEGS\|SK_COUNT\|k_cookbook\|k_workshop` | 25 | .ino:5220-5237, NomadStatus.*, preview.cpp |
| `kMenuPages\|pageIndexForFile\|pageBit\|kMenuPageNames` | 14 | .ino, NomadUsage.h:25,114 |
| `-i 'stl\|3mf\|gcode'` in firmware | 0 relevant | only words like "still", "lastLook": no MIME entries |
| `mimeForPath`/`getMimeType` read | 0 model types | brief's MIME guess was wrong |
| `probeDirBucket\|ic-cook\|ic-tool\|nomadMenuTiles\|BUCKET_ORDER\|runSix` | menu.html only | |
| icon names `undo pencil timer chevron-* check plus x` across kept pages | `undo` only in cookbook.html | |
| `nomadCookbook\|nomad_cookbook\|cookbook:timers\|nomadWorkshop` outside the two pages | 0 | |
| `-i cookbook\|workshop\|recipe` in `nomad-utils.js`, `master.css`, `index.html`, `appleindex.html`, theme files | 0 | header nav has no section list: dead end |
| `-i recipe` in card-tools | pictures.py 13 lines, add_media 2, media_types | found the pictures "recipes" job |
| `RECIPE\|MODEL_3D\|MODEL_OTHER\|NOTE\|is_recipe` in card-tools | add_media.py:124 + media_types | |
| `-i model` in cards.py / format_card.py | disk model only | dead end |
| `hiddenPages` in tools/firmware | firmware, nomad_common, visitor_writes | no test pins the template defaults |
| `NomadGuard.h` includers | guardtest, uitest | uitest uses no removed symbol |
| `cookbook\|workshop\|recipe` in `.github/`, `tools/release/site/`, `brand/`, `docs/play-on-tv.md`, `tools/webtest`, `tools/uitest`, `tools/card-tools/tests` | 0 | dead ends |
| `git ls-files '*.stl' '*.3mf' '*.obj' '*.gcode' '*.step'` | 6 | 3 Workshop samples, 3 `case/` |
| `-i calibration\|coaster\|bracket\|cornbread\|pancake` | prose only | samples not referenced elsewhere |
| `unzip -l Travel-Card-Tools.zip` | 72 files | carries the edited tools and screens 10, 40 |
| `filelist.txt` | 0 | lists firmware C sources only |
| `cardzip.py` assets | map/route/zim files only | no Cookbook/Workshop asset |

Dead ends: release site, `docs/play-on-tv.md`, `brand/README.md`, `tools/webtest`, `check_pages.py`
(generic walk, no Cookbook/Workshop rule), `cards.py`/`format_card.py` ("model" = disk), firmware MIME
tables, `nomad-utils.js` header code. **UNVERIFIED:** full firmware compile (no `arduino-cli`);
`visitor_writes_test.mjs` after the edit (needs Playwright); `uitest` compile (needs mbedTLS, reasoned from
grep only); product photos/GIFs in the repository root (`NomadMk5Scan.gif` and others) were not opened and
may show the status screen's scan legend with Cookbook/Workshop pieces (they are hardware photos, keep);
whether `icongen.py` on the implementer's Inkscape reproduces the other icons byte for byte.
