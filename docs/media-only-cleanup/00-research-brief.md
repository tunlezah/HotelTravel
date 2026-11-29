# Media-only cleanup: the research brief every agent works from

Baseline: commit `ecaa43cd209c3cfedd163482529b4a0f952d3acd` (branch `claude/eloquent-cannon-q4twuw`,
same tree as `main` on 2026-11-29). Every line number in a guide refers to this commit.

This is **research only**. Nobody changes, moves, deletes, stages or commits anything in the
repository during this phase. The output is a set of written guides that a later implementation
agent will follow.

---

## 1. Why, and the target state

Travel is being cut back to a **media device**. The owner's words: "bring it back to a media
device: Movies, TV Shows, photo gallery and Music, nothing else is needed."

The reason is the new hardware design. Travel no longer has to be a self-contained offline
everything-box. It plugs into a standalone travel router (tested with a GL.iNet Beryl), which
powers it over USB and joins the hotel WiFi. The router provides the internet; Travel joins the
router's network (WiFi Mode) and is the media server on it. Phones in the room have real internet
through the router, so offline maps, an offline encyclopedia, offline translation, a local chat
room and the rest have no job left to do.

### Keep (visitor-facing)

| Section | Pages (verify) |
|---|---|
| Movies | `movies.html` |
| TV Shows | `shows.html` |
| Music | `music.html`, `songs.html`, `playlist.html`, `queue.html` |
| Photo gallery | `gallery.html` |

Plus what those four need to work: the home screen and its search (limited to the four), the
shared header, Appearance/themes, the video player pieces (Plyr, subtitles, seek previews, resume),
**Play on TV** (Chromecast, `NomadCast*.h`, `assets/nomad-cast.js`) and **DLNA** for TVs.

### Keep (the device itself)

First-run setup, admin sign-in, the admin panel, WiFi Mode, the hotspot (it is how a new unit is
set up and the fallback when the router isn't there), captive portal, QR code, mDNS names, the
on-device screen, status LED, USB mode, signed firmware updates, signed interface updates,
card health, Activity, Usage, logs, safe mode/support file, and the release/build/signing tooling.

### Remove (each has its own guide)

| # | Section | Starting points (not a complete list; finding the rest is the job) |
|---|---|---|
| 01 | Maps | `maps.html`, `maps-basic.html`, `SD_Card_Template/Maps/`, `assets/maps/`, `assets/leaflet/`, `/api/maps-list`, `tools/card-tools/map_*.py`, `osm_*.py`, `route_*.py`, `nomad_route.py`, `pmtiles_extract.py`, `optimize_tiles.py` |
| 02 | Archive / ZIM / "wiki" / offline encyclopedia | `archive.html`, `zim-sw.js`, `SD_Card_Template/Archive/`, `assets/nomad-zim.js`, `assets/zim-frame.js`, `NomadZimCore.h`, `NomadZimServe.h`, `src/xz`, `src/zstd`, `/api/archive-list`, `/api/zimserve`, `/zimview/`, `tools/zimtest/`, `tools/card-tools/zim*`, `import_zim.py` |
| 03 | Chat, and Watch Together | `chat.html`, `NomadChat.h`, `/api/chat*`; `watch.html`, `NomadParty.h`, `/api/party/*` |
| 04 | Games | `games.html`, `SD_Card_Template/Games/`, `SD_Card_Template/EmulatorJS/`, `/api/games-list`, `/api/mp/*`, `assets/mp-client.js`, `assets/chess.min.js`, `assets/tenuki.min.js`, the whiteboard (`/.whiteboard`), `tools/card-tools/games_prepare.py` |
| 05 | Books / digital library | `books.html`, `comics.html`, `epub.html`, `pdf.html`, `SD_Card_Template/Books/`, `/opds/*`, EPUB/PDF/comic reader assets, audiobooks, read aloud |
| 06 | Files (the visitor section) and the document viewer | `files.html`, `docview.html`, `SD_Card_Template/Files/`, `assets/nomad-docs.js` |
| 07 | Translate | `translate.html`, `assets/nomad-xlate.js`, `/Translate/manifest.json`, `tools/card-tools/translate_packs.py`, `translate_pins.json` |
| 08 | Cookbook and Workshop | `cookbook.html`, `SD_Card_Template/Cookbook/`; `workshop.html`, `SD_Card_Template/Workshop/`, `assets/nomad-model.js` |

### Owner decisions (still open: cover them as separate, clearly labelled, optional modules)

A guide that touches one of these must write its steps so the module can be done or skipped on
its own, and must say what changes if the decision goes the other way.

| Item | Working assumption for this research |
|---|---|
| **Watch Together** (`watch.html`, `NomadParty.h`) | **Remove** (strict reading of "nothing else is needed"). Guide 03 treats Chat and Watch Together as two separable modules. |
| **Admin file browser** (`filebrowser.html`, `assets/nomad-files.js`, the admin panel's Files tab, `/listfiles`, `/upload`, `/delete`, `/rename`, `/mkdir`) | **Keep.** It is admin-only and it is how media gets onto the card without pulling it. Only the visitor-facing *Files section* goes. |
| **Visitor uploads** | **Keep for Gallery only.** Files and Cookbook leave the visitor write policy. |
| **Play on TV, DLNA** | **Keep.** They are how the four sections reach a TV. |
| **Hotspot mode and captive portal** | **Keep.** First run and fallback need them. |
| **Bookmarks/notes (`assets/nomad-marks.js`)** | Decide from the evidence: keep only if Movies, Shows, Music or Gallery use it. |

---

## 2. Ground rules

1. **Write exactly one file: your guide**, at the path your task gives you. Do not edit, create,
   move or delete any other file in the repository. No `git add`, `commit`, `stash`, `checkout`,
   `reset`, `clean`, `rm`, `mv`, or anything else that changes the working tree or the index.
2. Read-only commands are fine (`grep`, `rg`, `git ls-files`, `git grep`, `git log`, `git show`,
   `wc`, `unzip -l`, `python3 -c` to parse a file, `node -e` to parse a file).
3. If you want to run a test suite or try an edit to prove a claim, do it in a **private copy**,
   never in the repository:
   `mkdir -p <your scratch dir> && git -C /home/user/travel archive HEAD | tar -x -C <your scratch dir>`.
   Your scratch dir is given in your task. Do not run `npm ci`/`npm install` inside the repository.
4. Other agents are working in parallel on the other guides. Don't read or wait for their guides
   and don't assume they will catch something that crosses into your area. If something you find
   belongs to another guide, **list it anyway** under "Shared touchpoints" and say whose it is.
   Duplicates between guides are fine; gaps are not.
5. Don't trust this brief. Everything in it is a starting point to verify. If you find it wrong,
   say so in your guide.
6. Don't push, don't open pull requests, don't touch GitHub.

---

## 3. How the repository hangs together (verify as you go)

- **`firmware/JcorpNomadProject/`**: the ESP32-S3 firmware. `JcorpNomadProject.ino` is one
  9,201-line file holding the web server routes, the library indexer, settings, WiFi and most
  glue. Feature modules are header-only files included into it, mostly around lines 6554 to 6564
  (`NomadParty.h`, `NomadZimServe.h`, `NomadChat.h`, `NomadCast.h`, ...). Header-only means a
  header can use globals and functions defined earlier in the `.ino`, and the `.ino` calls
  functions the header defines, so removing a header means finding both directions.
  Internal names stay `Nomad*` / `NOMAD_*` on purpose; don't propose renames.
- **The app slot is 3 MB** (`SLOT_BYTES=3145728` in `tools/build.sh`, partition scheme
  `app3M_fat9M_16MB`), with 16 MB flash and octal PSRAM. Two boards: `s3-usba`, `s3-usbc`.
- **`SD_Card_Template/`**: the web interface and sample content that goes on the microSD card.
  The firmware serves these files from the card. `admin.js` holds `UI_PAGES`, `DL_PAGES` and
  `UL_PAGES` (the section registry the admin's Pages table draws from); the firmware owns
  `/.system-ui.json` through `/api/ui-config`, and `/api/menu` reports which sections have
  content. The template's `.system-ui.json` already hides games, maps, archive, translate,
  cookbook, workshop and chat by default: hidden is not removed.
- **Signed interface updates.** A release ships the card's interface files with a signed list
  (`tools/ui-manifest.py`, checked on the device by `NomadUiManifest.h` / `NomadUpdate.h`).
  Files that a previous release listed and the new one doesn't are **deleted from cards in the
  field** on update, and so are paths named in the cumulative `tools/ui-removed.txt`. Limits:
  2,048 files and **512 removes** per list. Removing sections deletes well over 512 template
  files (`assets/maps/fonts` alone is about 769), so how removal reaches existing cards is a real
  design question, not a detail.
- **Released units exist.** v1.0.0 and v1.0.1 are published on the experimental channel. Cards in
  the field hold the old pages, the old sample content, people's own content in `/Books`,
  `/Maps`, `/Archive` and so on, settings that name the old sections, and browsers with cached
  pages, `localStorage` keys and (for Archive) a registered service worker.
- **`tools/card-tools/`**: PC-side Python tools that prepare a card. They ship to users as the
  committed `SD_Card_Template/Travel-Card-Tools.zip`, and `tools/card-tools/check-zip.sh` fails
  CI unless the zip matches the folder, so any change there means rebuilding the zip
  (`build-zip.sh`).
- **Generated files.** `nomad_status_icons.c` comes from `tools/screen/icongen.py` and the SVGs
  in `tools/screen/icons/` (`k-maps.svg`, `k-archive.svg`, ...); fonts from
  `tools/screen/fontgen.py`; `tools/uitest` holds vectors/goldens. Generated files are
  regenerated, never hand-edited.
- **Host test suites** compile firmware headers on a PC with `g++` and are run by CI
  (`.github/workflows/firmware.yml`): `tools/guardtest`, `fwtest`, `zimtest`, `pagetest`,
  `setuptest`, `authtest`, `uitest`, `updatecfg`, `card-tools/run.sh`, `casttest`, `webtest`,
  `release/run.sh`, plus `shellcheck` over the scripts. A removed header that a test includes
  breaks that suite; a kept suite may use a removed feature's paths as fixtures.
- **Docs**: `README.md`, `docs/INSTALL.md`, `docs/play-on-tv.md`,
  `docs/building-and-verifying.md`, `docs/security-fixes/*`, `todo.md`, `todo-plan.md`,
  `LICENSING.md`, `THIRD-PARTY-NOTICES.md`, `tools/card-tools/README.md`, `brand/README.md`,
  `tools/release/site/*.html` (the public flash/update site).

---

## 4. Research method (all passes are mandatory)

Assume a later reviewer will redo your search from scratch, expecting that you were lazy, and
will compare. A grep for the section's name is where this starts, not where it ends.

**Pass A: seed and expand to a fixed point.** Start from your starting points. Read each file
you find. Harvest every new identifier from it: function and variable names, `#define`s, route
strings, JSON keys, settings keys, NVS keys, CSS classes and ids, `localStorage` /
`sessionStorage` / IndexedDB / Cache Storage names, service worker scopes, icon names, file
extensions, MIME types, folder names, dotfile and cache names on the card, task names, log
prefixes. Search for each of those. Repeat until a round finds nothing new.

**Pass B: every spelling.** Search case-insensitively and in each case form (`maps`, `Maps`,
`MAPS`), singular and plural, and by synonym and by what the feature is called in the UI, the
docs, the code and the comments (for example the encyclopedia is "Archive", "ZIM", "wiki",
"Wikipedia", "offline library", "Kiwix"). Search for file extensions the feature owns
(`.zim`, `.pmtiles`, `.epub`, `.cbz`, `.stl`, ...).

**Pass C: things grep can't read well.** Binary and generated files, minified vendor bundles,
images and screenshots that show the feature, fonts, the contents of
`SD_Card_Template/Travel-Card-Tools.zip` (`unzip -l`), lock files, JSON fixtures, test vectors,
golden files.

**Pass D: who depends on what you'd delete (reverse).** For every file you propose to delete,
search the whole repository for its basename and its path. For every function, global, macro
or route you propose to delete, find every use. Each use is then either deleted too, edited,
or proves the thing must stay. A guide that deletes a definition and leaves a caller is wrong.

**Pass E: what the deleted thing depends on (forward).** For every file you propose to delete,
list what it loads or calls: scripts, stylesheets, fonts, images, API routes, firmware helpers,
Python modules, pip requirements. Each becomes an orphan candidate. Before proposing to delete
an orphan, prove that nothing kept uses it and **name the kept files you checked**. Shared
libraries are the trap here (`jszip`, `pako`, `fzstd`, `uncompress.js`, Plyr, `nomad-utils.js`
helpers, `NomadSD` helpers).

**Pass F: census of the folders you own.** For each folder the section owns, list every tracked
file (`git ls-files <dir>`) and account for all of them. For folders you only partly own, list
which files are yours.

**Pass G: tests and CI.** Suites that test the feature (delete or shrink), suites for kept
features that use this feature as a fixture or example (edit), and CI steps, globs and caches
that name it.

**Pass H: words.** Every user-visible or developer-visible mention: UI strings, help text,
admin labels, error messages, log lines, code comments that would become false, README,
install guide, todo files, licence notices, the release site.

**Evidence standard.** Every item in your guide cites `path:line` (or `path` plus a file count
for whole-folder deletions) and you must have **read the code at that line**, not just seen it
in a grep result. Mark anything you did not open as `UNVERIFIED`. Quote the few lines that
matter when an edit is subtle. Line numbers are from the baseline commit.

---

## 5. What a guide must contain

Use these headings, in this order, so the reviewers can compare guides and the implementer can
follow them mechanically. Write for an implementer who has never seen this codebase and will
do exactly what the guide says and nothing more.

```
# NN <Section>: removal guide
Baseline commit, date, and a five-line summary: what goes, how big it is, the single biggest risk.

## 1. What this feature is
What a visitor and an admin see; how it works end to end (page -> routes -> firmware -> card).

## 2. Inventory
One table, every file this removal touches:
| Path | Action | What | Evidence |
Action is one of: DELETE (whole file/folder), EDIT, REGENERATE (generated from another file),
KEEP-SHARED (looked deletable but something kept uses it: say what).

## 3. Whole files and folders to delete
With file counts and sizes, and for each one the proof from Pass D that nothing kept needs it.

## 4. Edits, file by file
For each file: each change with its line range, the current code (short quote), the exact
change, and why. Order them so the tree builds after each step where possible.

## 5. Shared touchpoints
Registries, lists, switch statements, arrays and tables this section has an entry in, that
other sections also sit in (admin.js UI_PAGES, bucket arrays, the menu JSON, guard rules, the
status-screen kinds, search, the card tools' menu...). Give the exact entry and line.

## 6. Firmware impact
Routes removed (method, path, handler, line). Tasks, timers, mutexes, queues. Globals and
buffers with their size and where they are allocated (heap or PSRAM). NVS keys. Settings keys.
Files and dotfiles the firmware reads or writes on the card. Boot-time work. Everything in the
kept firmware that calls into this feature, and everything this feature calls that nothing else
does (now dead). Include-order and compile-time consequences.

## 7. Units and cards already in the field
What an updated unit meets: old pages and assets on the card, the person's own content in the
section's folder, settings and config keys that still name the section, bookmarks and links to
the old URL, browser caches, localStorage, service workers. What must happen to each, what goes
in tools/ui-removed.txt, and how many removes that is against the 512 limit.

## 8. Tests
Suites and cases to delete, to edit, and new checks worth adding so the feature can't come back.

## 9. Documentation and strings
Every mention with path:line and what to do with it (delete the sentence, reword to X).

## 10. Proof of removal
Commands that must print nothing (or exactly the listed, justified exceptions) once the work
is done. This is the implementer's and the tester's checklist, so make it tight.

## 11. Order of work, and what depends on other guides

## 12. Risks, unknowns and questions for the owner

## 13. Search log
The terms and patterns you searched, with hit counts, and the files you read in full. This is
how the reviewer checks your coverage, so be complete and honest: list the dead ends too.
```

Length is not a goal, but completeness is: do not summarise a list of touchpoints as "and
similar places". If there are forty, list forty.

When you finish, reply with: the path of your guide, the counts (files to delete, files to
edit, routes removed), the three riskiest findings, and anything you could not verify.
