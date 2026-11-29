# 14 Releases, the update path for units in the field, CI and the test suites: guide

Baseline commit `ecaa43cd209c3cfedd163482529b4a0f952d3acd` (the brief's), researched 2026-11-29.
Note: while this research ran, the working branch gained one commit, `c1b1498` ("docs: research
brief for the media-only cleanup"), which only adds `docs/media-only-cleanup/00-research-brief.md`.
Every line number below is from `ecaa43c`, and every suite was run on a clone checked out at `ecaa43c`.

**Summary (five lines)**

1. The cleanup drops **885 of the 919 files** in the signed interface list (36.0 MB). The 2.0.0 list
   would carry **886 removes** (885 plus the one already in `tools/ui-removed.txt`). The limit is
   **512**, in the tool and in every firmware in the field. Maps alone accounts for 803.
2. Recommended: one release, **2.0.0**, whose firmware raises `NOMAD_UI_MAX_REMOVES` to 2048 (and the
   tool's `MAX_REMOVES` with it). Its interface list removes all 885 files file by file, and they go
   into the cumulative `tools/ui-removed.txt` so later releases keep cleaning cards that skip 2.0.0.
3. Ordering is already safe. `ui-assets.sh` always signs the interface with `--min-firmware <version>`,
   so no unit can take the 2.0.0 interface before the 2.0.0 firmware. A 1.0.x unit that tries refuses
   it as "malformed", and nothing is written.
4. The device can only delete interface paths: root files with an extension, `/assets/**` and
   `/EmulatorJS/**`, and only the exact paths a signed list names. It can never touch `/Movies`,
   `/Maps`, `/Books`, `/Archive`, `/Games`, `/config` or any dotfile. The sample content in those
   folders stays on old cards.
5. **Single biggest risk:** another guide "tidies" `/emulatorjs` out of `isInterfacePath()`
   (`NomadGuard.h:165`) or `interface_path()` (`tools/ui-manifest.py:78`). After that, the 45
   `/EmulatorJS/...` remove lines fail the path check, and the 2.0.0 firmware refuses its own 2.0.0
   list (`path`), so no interface update works. The second risk is the new firmware's `onNotFound`,
   which answers removed `/api/*` routes with `index.html` and a 200. Section 7.4 covers it.

---

## 1. What this area is

### 1.1 The two update paths

A Travel unit has two separately updated halves:

| Half | What it is | Who fetches it | Signed how | Device code |
|---|---|---|---|---|
| Firmware | the app image in the spare OTA slot (`.nomadfw`, 512-byte trailer) | the **device** itself (WiFi Mode, admin presses Check), or an admin upload | trailer signature, key in `NomadReleaseKeys.h` | `NomadFirmware.h` |
| Interface | the card's web files (`SD_Card_Template` interface paths) | the **admin's phone** fetches `update/v1/<channel>/ui-manifest.txt` and each file, and posts them to the device | `sig` line over the whole list, same keys | `NomadUpdate.h`, `NomadUiManifest.h` |

Both come from the Pages site `https://tunlezah.github.io/travel/update/v1/`
(`NomadUpdateConfig.h:33-35`). The site is built by `tools/release/assemble_site.py` from the
published GitHub releases that `release/channels.json` names.

### 1.2 How a release is made (verified)

1. Tag `v<X.Y.Z>`; the version must equal `NOMAD_FW_VERSION` (`NomadUpdateConfig.h:24-26`, `"1.0.1"`).
2. `.github/workflows/firmware.yml` runs `host-tests` (lines 40-89), then `build` (91-128),
   `reproduce` (130-154), `interface` (156-183) and `draft-release` (185-212).
   - The `interface` job (`:175-177`) runs `assemble_site.py previous-ui`, which downloads the
     signed list of the **most recently published** release (`assemble_site.py:726-746`). Then
     `ui-assets.sh --previous <that list>` builds the new unsigned list.
   - `ui-assets.sh:76-78` always passes `--min-firmware "$version"` and
     `--removed <ui-removed.txt without comments>`.
3. The owner runs `tools/release/publish.sh v<X.Y.Z> --channel experimental` (`publish.sh:1-41`).
   - It remakes the list from the tag and refuses unless the bytes match (`remake_ui`, `:146-161`).
   - It signs offline (`:233-236`), publishes the release, and commits `release/channels.json`.
4. `.github/workflows/publish-channels.yml` (on a push to `main` touching `release/channels.json`)
   builds and deploys the site, then runs `check-site.sh` as a smoke test that doesn't block (`:78-90`).

### 1.3 Channels today

- `release/channels.json` sets `"stable": {"tag": null}` and `"experimental": {"tag": "v1.0.1"}`.
- A new unit follows **stable** (`NomadUpdateConfig.h:39-41`, `NOMAD_UPDATE_CHANNEL "stable"`).
  So a unit whose admin never switched to experimental is offered nothing: its `firmware.json` has
  no boards, and its `ui-manifest.txt` is a 404 (`check-site.sh:193-196`, `assemble_site.py:456-470`).
- `todo.md:14-19` and `:52-55` agree: stable points at nothing, and the plan is to point it at
  v1.0.1 after a real-unit test.
- Tags: `v1.0.0` points at commit `05577fb`, `v1.0.1` at `da2e037`. The tags are not fetched into
  this clone; their commits were found with `git ls-remote --tags origin`, a read-only network call.
  Both commits are in the local history.

---

## 2. Part 1: the update mechanism as it really works

### 2.1 Which files go into a signed interface list

The selection rule is `interface_path()` in `tools/ui-manifest.py:75-82`, which mirrors
`isInterfacePath()` in `NomadGuard.h:162-170`. A file is included when it is:

- under `/assets/`, or
- under `/emulatorjs/` (case folded), or
- a root file whose name has an extension and doesn't start with `.`.

`select()` (`:107-129`) also skips dot-components and `.nomad-new`/`.nomad-old` files. The firmware
parser accepts the same set (`nomadUpdatablePath`, `NomadUiManifest.h:74-78`).

**Measured.** I ran `ui-manifest.py build --unsigned` on a private copy of the template, at
`ecaa43c` and at the v1.0.1 and v1.0.0 commits:

| Template | Files in the list | Bytes | Removes |
|---|---|---|---|
| `ecaa43c` (baseline) | **919** | 39,689,927 | 1 (`/Nomad-Card-Tools.zip`) |
| v1.0.1 (`da2e037`) | 919 | 39,689,959 | 1 |
| v1.0.0 (`05577fb`) | 919 (byte-identical list to v1.0.1) | 39,689,959 | 1 |

- Baseline and v1.0.1 differ in one entry, `/Travel-Card-Tools.zip` (2,532,998 bytes against
  2,533,030).
- The comment at `NomadUiManifest.h:36` ("the template has about 900") is close; the limit is 2,048.

Of the 1,269 tracked template files, **350 are not in the list**. All of them are sample content
and the menu's config:

| Folder | Tracked files | In the signed list? |
|---|---|---|
| `/Maps` (`Maps/dc/...`) | 188 | **No** |
| `/Archive` (70 in `.nomad-zim/` + `wikipedia_en_100_nopic_2026-07.zim`) | 71 | **No** |
| `/Games` (sample games as `.html`/`.png`, `Freedoom.wad`, `Whiteboard.html`, `Watch Together.html`) | 27 | **No** |
| `/Music` 24, `/Shows` 8, `/Books` 8, `/Gallery` 7, `/Movies` 6, `/Files` 4, `/Workshop` 4, `/Cookbook` 2 | 63 | **No** |
| `/.system-ui.json` | 1 | **No** (dotfile, and `/.system-*` is refused) |
| **`/EmulatorJS/**`** | **45** | **Yes**: it is an interface path |

So the sample-content folders (`Maps/`, `Archive/`, `Games/`, `Books/`, ...) are **not** in the
list. A signed update can neither add nor remove them. `EmulatorJS/` is the exception: it is in the
list and can be removed.

The 919 listed files break down as:

| Group | Files |
|---|---|
| `/assets/maps/**` | 792 (769 in `fonts/`: 768 under `fonts/Noto*`, plus `OFL.txt`; 9 in `sprites/`; 14 other) |
| `/EmulatorJS/**` | 45 |
| root files | 41 |
| `/assets/leaflet/**` | 9 |
| other `/assets/*` | 32 |

### 2.2 How removes work (verified)

- `cmd_build` (`ui-manifest.py:272-291`) builds the remove set as follows:
  - `gone` = every line of `--removed` (comments stripped), plus every `f` path of `--previous`;
  - `removes` = `gone` minus whatever this template ships (`p.lower() not in have`), sorted;
  - each remove must pass `path_problem()` (an interface path, canonical, not `/config`);
  - the build refuses if there are more than 2,048 files or more than 512 removes (`:290-291`).
- **A path in `ui-removed.txt` that the template ships again is silently left out of the removes.**
  Nothing fails, which is why section 9 proposes a check.
- `--previous` is only the **latest published** release (`assemble_site.py:726-746`, or `--before`
  the draft's creation time in `publish.sh:105-106`). So:
  - a card that skips a release never receives that release's `--previous` removes;
  - only `tools/ui-removed.txt` reaches cards that skip releases, and it is cumulative and never
    shortened (`tools/ui-removed.txt:1-4`);
  - **every path in it is carried by every later list, for ever, and counts against the limit every
    time.**
- The limit is enforced on the **header count**, not on the files present on a given card:
  - the firmware rejects `removes > NOMAD_UI_MAX_REMOVES` in `nomadUiParseHeader`
    (`NomadUiManifest.h:226-227`, returns `UI_E_FORMAT`);
  - the tool rejects it in `parse()` (`ui-manifest.py:188-190`) and in `cmd_build` (`:290`).

### 2.3 Count against the real v1.0.1 list

**Method.**

1. `git archive da2e037` (the v1.0.1 commit) into the scratch dir.
2. `ui-manifest.py build --unsigned` on its template. The result is byte-identical in its `f`
   lines to the published v1.0.1 list as far as the file list goes. Its build/date lines differ.
   The real signed list was not downloaded.
3. A private copy of the baseline template with every file the other guides' tables name as removed
   deleted (listed below), built with `--previous <v1.0.1 list> --removed tools/ui-removed.txt`.

**What I deleted for the count** (the brief's tables plus their shared libraries, after checking
which kept pages load each library):

- **16 root files:** `archive.html books.html chat.html comics.html cookbook.html docview.html
  epub.html files.html games.html maps-basic.html maps.html pdf.html translate.html watch.html
  workshop.html zim-sw.js`
- **`/assets/maps/**`** (792), **`/assets/leaflet/**`** (9), **`/EmulatorJS/**`** (45)
- **23 `/assets` files:**
  - ZIM: `zim-frame.js nomad-zim.js xzwasm.min.js fzstd.min.js`
  - EPUB: `jszip.min.js` (only `archive.html` and `epub.html` load it)
  - Comics: `pako.min.js uncompress.js libunrar.js libunrar.js.mem`
  - Shared by `nomad-docs.js` and `nomad-model.js` only: `unzipit.min.js`
  - Books: `epub.min.js nomad-epub-reader.js nomad-epub-guard.js pdf.min.js pdf.worker.min.js
    nomad-pdf-reader.js nomad-readaloud.js`
  - Files, Translate, Workshop, Games: `nomad-docs.js nomad-xlate.js nomad-model.js mp-client.js
    chess.min.js tenuki.min.js`

**Kept** (34 files): `/Logo.png /Travel-Card-Tools.zip /admin.html /admin.js /appleindex.html
/default-themes.json /favicon.ico /filebrowser.html /gallery.html /index.html /master.css /menu.html
/movies.html /music.html /nomad-icons.js /nomad-settings.js /nomad-utils.js /placeholder.jpg
/playlist.html /queue.html /shows.html /songs.html /theme-boot.js /theme-customization-ui.html
/theme-manager.js` and `/assets/{jquery.min.js, nomad-cast.js, nomad-crypto.js, nomad-files.js,
nomad-marks.js, nomad-qr.js, plyr.css, plyr.min.js, plyr.svg}`.

Why some files were kept:

- `nomad-marks.js` stays because `movies.html` and `shows.html` load it.
- `nomad-files.js` stays because `admin.html` and `filebrowser.html` load it.
- `nomad-crypto.js` and `nomad-qr.js` stay because `admin.js`, `admin.html` and `nomad-utils.js`
  load them.
- `jquery.min.js` is loaded by **no** template page and no firmware code. It is an orphan
  candidate, but it is not a removed section's file, so it was kept in the count.

**Result** (tool output, exit code 2):

```
ui-manifest: 34 files and 886 removals: over Travel's limits
```

| Group removed | Files | Bytes |
|---|---|---|
| `/assets/maps/fonts/**` | 769 | 2,519,728 |
| `/assets/maps/**` other | 23 | 1,536,746 |
| `/EmulatorJS/**` | 45 | 27,922,647 |
| `/assets/leaflet/**` | 9 | 298,494 |
| other `/assets/*` | 23 | 3,023,144 |
| root pages | 16 | 643,915 |
| **Total** | **885** | **35,944,674** |
| plus `/Nomad-Card-Tools.zip` (already in `ui-removed.txt`) | 1 | |
| **Removes in the 2.0.0 list** | **886** | (limit 512: **374 over**) |

The range across possible decisions by other guides:

- If they keep every shared library (`jszip`, `pako`, `unzipit`, `fzstd`, ...), the count falls by
  at most 7, to **879**.
- If they also drop `jquery.min.js`, it is **887**.
- The minimum is set by Maps alone: 792 + 9 + 2 pages = **803**.

Under every combination the count is over 512. The full list of the 885 paths is in my scratch
output (`out/gone.txt`); the implementer regenerates it with the commands in section 10.

### 2.4 The options for getting past 512, with consequences

The finding that decides most of this: **the interface of any release already needs that release's
firmware.**

- `ui-assets.sh:77` hard-codes `--min-firmware "$version"`.
- The device checks `minfw` (`nomadUiPolicy`, `NomadUiManifest.h:315`).
- So "firmware first" is already mandatory for every release. A firmware change in the same release
  adds **no** new ordering constraint.

| Option | What it takes | Consequences | Verdict |
|---|---|---|---|
| **A. Raise the limit** to 2048 in firmware 2.0.0 and in the tool, and ship all 886 removes in the 2.0.0 list | See section 4. **Verified in scratch:** with both constants at 2048, the tool builds the list (34 files, 886 removes, 48,864 bytes, signed with a throwaway key). The patched `uitest` parser accepts it (`79 passed`). The unpatched 1.0.x parser refuses it with `format` before reaching the `minfw` check. | (1) A 1.0.x unit that tries the 2.0.0 interface sees "The update list is malformed" (`NomadUpdate.h:244-245`) instead of "needs newer firmware". Nothing is written. The release notes must say "update the firmware first". (2) `ui-removed.txt` grows to 886 lines, leaving 1,162 removes of headroom. (3) The list is ~49 KB against the 384 KB cap. (4) PSRAM for `dels` is ~7 KB. (5) The journal bound (`NomadUpdate.h:180`) scales with the constant. | **Recommended** |
| **B. Two or more releases** (e.g. 2.0.0 removes ≤512 via `--previous`, 2.0.1 removes the rest) | Nothing on the device | (1) The removes **cannot** go into `ui-removed.txt`: any line there is carried by every later list, so 886 lines would break every future build at 512. (2) So they reach a card only through `--previous`, and a card that skips 2.0.0 or 2.0.1 keeps that release's orphans for ever. (3) Two releases, each needing firmware first (minfw = version). | Rejected |
| **C. Remove whole folders** (`d /assets/maps`, `d /EmulatorJS`) | The grammar **allows** it: `path_problem("/assets/maps")` and `path_problem("/EmulatorJS")` return `None` (tested), and the firmware check is the same. | The device deletes with `SD_MMC.remove(p)` (`NomadUpdate.h:423`), a VFS `unlink`. On FatFs that refuses a non-empty directory (**UNVERIFIED on a unit**). The remove then counts as failed (`:424`), the installed build is not written to NVS (`:433-438`), and every later check reports it again. Needs a recursive delete in firmware, which means new firmware anyway, plus new deletion code walking the card. | Rejected |
| **D. Leave orphans on old cards** | Nothing | 36 MB stays on the card. Worse, stale code stays served from the device's origin: pdf.js, epub.js, EmulatorJS cores and the old pages, each still reachable by URL. That is exactly the threat 6.6 introduced removes for (`docs/security-fixes/6.6-signed-interface-updates.md:51`, "Stale vulnerable files"). | Rejected as the plan; it is what happens on cards whose admin never runs an interface update |
| **E. Firmware cleanup at boot** | A compiled-in list in firmware, deleted once at boot (per card, needs a card marker) | New code that deletes card files with no admin action and no signed list. It must be bounded, journaled and confined to `nomadUpdatablePath`. It costs flash, and the logic is more complex than raising one constant. | Rejected (fallback only if A fails on hardware) |
| **F. Tell owners to re-image the card** | Docs | It loses nothing of theirs only if they copy the interface files alone. It is error-prone, and admins who never read release notes get nothing. | Mention as the manual alternative for USB-only owners |

### 2.5 What the device does on a remove, and why it can't touch a person's content

The code path (all in `NomadUpdate.h`):

1. The signature over the exact bytes is checked before anything is parsed (`:291-302`).
2. `nomadUiParseBody` refuses any `d` path that fails `nomadUiPathOk` (`NomadUiManifest.h:266-267`).
   That means printable ASCII, 2-255 bytes, already canonical, and `nomadUpdatablePath`: an
   interface path, not `/config`, not `/.system-*`, no 8.3 alias, no updater side file
   (`NomadUiManifest.h:74-78`, `145-154`).
3. A remove that is also an `f` path is refused (`:274-281`).
4. On check, each remove is tested with `SD_MMC.exists` (`:343-345`); only present ones count.
5. Commit writes the journal first, with `-/path` lines (`:394-402`), then calls
   `SD_MMC.remove(p)` and removes `p.nomad-old` (`:419-429`). Power loss is finished on the next
   boot by `nomadUpdateRecover` (`:176-202`), with the same path check.

So a remove can only ever delete:

- an exact file named in a signed list,
- under `/assets/`, under `/EmulatorJS/`, or at the root with an extension.

It **cannot** reach `/Movies`, `/Shows`, `/Music`, `/Gallery`, `/Books`, `/Maps`, `/Archive`,
`/Games`, `/Files`, `/Cookbook`, `/Workshop`, `/Translate`, `/config` or any dotfile. A person's own
films, and their own files in `/Books`, `/Maps` and `/Archive`, are safe whatever a list says;
`uitest` covers this with the `a refused removal path` vector (`tools/uitest/make_vectors.py:114`).

Two residual cases, both acceptable:

- A user's own root file would be deleted only if it had exactly the name of one of the 16 removed
  pages (e.g. their own `/maps.html`). It never prunes unlisted files, as 6.6 decision 8 requires
  (`6.6-signed-interface-updates.md:492`).
- Files a user added under `/EmulatorJS/` (extra cores or BIOS) are not in any list, so they are
  **kept**. That is correct, but they stay served as interface. Shared touchpoint for guide 04.

Two smaller findings:

- **Empty folders** (`/assets/maps/fonts/Noto ...`, `/assets/maps`, `/assets/leaflet/images`,
  `/EmulatorJS/data/cores/reports`, ...) stay on the card after their files go, because only files
  are removed. They are harmless, and an admin can delete them in the file browser. Optional
  firmware nicety in section 4.4.
- The remove loop (`NomadUpdate.h:419-429`) has no `vTaskDelay` (the swap loop has one at `:416`).
  886 removes take the lock per file, which yields while SD I/O blocks, so a watchdog trip is
  unlikely. Still, add `if ((k & 15) == 15) vTaskDelay(1);` (UNVERIFIED on hardware).

### 2.6 Compatibility in both directions

**New firmware (2.0.0) with an old card (v1.0.x interface).** This is every unit right after its
firmware update and before the admin runs Check for updates on the interface card, and it is
permanent for admins who never do.

- The old pages, and old sample content such as `/Games/*.html`, are still on the card and served.
  Anything with a dot in its URL goes through `sendSdFile` (`JcorpNomadProject.ino:7410-7442`).
- **Any route that no longer exists and has no dot in its URL falls through `onNotFound` to
  `/index.html` with a 200** (`.ino:7444-7451`). So an old page's `fetch('/api/maps-list')`,
  `/api/chat`, `/api/party/state`, `/api/games-list` or `/api/zimserve` gets HTML, and the page's
  JSON parse throws.
  - Pages show an error or an empty state. No firmware crash or hang path was found: each request
    is one card read of the 8,113-byte `index.html`.
  - Pollers keep asking: `watch.html` polls `/api/party/state` (`watch.html:545-572`), `chat.html`
    polls `/api/chat` (`:235`, `:266`, `:414`, `:464`). Each poll then streams `index.html` from the
    card. That is load, not a crash.
  - Because `/api/chat` returns non-JSON, `chat.html`'s fallback may try `/mkdir` and `/save` on
    `/.chat`. The guard refuses visitor writes there (`NomadGuard.h:172-174`; guardtest
    `T(guest("/.chat/room.json", NV_SAVE) == NW_ADMIN)`), so it fails safely.
- **The old home page decides its tiles from `/api/menu`** (`menu.html:1467-1476`):
  - `/api/menu` exists only for the six removed sections (`.ino:4307-4321`: archive, games, maps,
    translate, cookbook, workshop). Guides 01/02/04/07/08 will be tempted to delete it.
  - If it is deleted, `onNotFound` answers it with `index.html` at **200, not 404**. `probeMenu()`
    then returns `null`, and the tile state falls back to the phone's cached `localStorage` value.
    A phone that once saw Maps keeps showing Maps, leading to a broken page.
  - If it returns 404, `menu.html` takes the "old firmware" path (`:1484-1491`).
    `probeTranslate()` then reads `/Translate/manifest.json` from the card (`:423-431`), and
    `probeDirBucket('/Cookbook'|'/Workshop')` lists those folders (`:439-448`). Both can say
    **true** on an old card that still holds sample content.
  - **Required (shared touchpoint):** the 2.0.0 firmware keeps `GET /api/menu`, as a constant
    `{"archive":false,"games":false,"maps":false,"translate":false,"cookbook":false,"workshop":false}`
    with `Cache-Control: no-store`. It needs no card scan, so `menuFeaturesRefresh`, `menuDirHas`,
    `menuTranslatePacks` and `nomadMenuTick` can go. Old home pages then hide all six tiles.
- **Recommended (shared touchpoint):** in `onNotFound`, answer any `/api/` URL that reached it with
  `404 {"error":"not found"}` (JSON, `no-store`) instead of `index.html`. Old pages then fail fast and
  cheaply, and a poller's error path runs.
- Archive's service worker is not a real risk on the device. It registers only when
  `window.isSecureContext` (`archive.html:2124`), and `http://<unit>` isn't one, with scope
  `/zimview/` (`:2143`).
- Old pages also load assets that are still on the card (until the interface update), so they draw
  normally. After the interface update the old page files are gone too: an old bookmark to
  `/maps.html` gets a 404 page (a dotted path, `sendSdFile`).

**Old firmware (1.0.x) with a new card interface.** Possible ways in:

- the unit was flashed back over USB;
- the admin used "Allow older versions" to pull 1.0.x again;
- a 2.0.0 firmware rolled back after the admin had already committed the 2.0.0 interface during
  the 60-120 s proving window (`NomadFirmware.h:103-104`, `:464-478`). Possible but unlikely;
- someone copied the 2.0.0 template to the card by hand.

What 1.0.x does with it:

- It can't install the 2.0.0 list over the air: "malformed", nothing written.
- It serves the new pages. The new pages only call routes 1.0.x still has, **provided no kept route
  changes its contract in 2.0.0** (constraint for every guide: the kept pages must keep working
  against 1.0.1's routes, or the guide must list the change here).
- 1.0.x still runs the removed features' routes and scans. Its `/api/menu` may report true for
  sections the new home page doesn't draw, which is harmless.
- `nomadui/build` in NVS holds 2.0.0's build, so a 1.0.x interface would need "Allow older builds".

**`--min-firmware`.** Keep it equal to the release version (`ui-assets.sh:77` already does). For
2.0.0 that is `minfw 2.0.0`. Also add a tool-side guard: refuse a list with more than 512 removes
unless `minfw` is at least 2.0.0 (section 4.2). That way a mistaken `--min-firmware` can never sign
a list that old firmware would call malformed.

**Firmware rollback after a failed boot** (verified, `NomadFirmware.h`):

- The new image boots `ESP_OTA_IMG_PENDING_VERIFY`, and `verifyRollbackLater()` returns true
  (`:402`).
- It must pass `fwChecksPass` (card, network, web server up, more than 40 KB internal heap) after
  60 s, or it rolls back at 115-120 s (`:464-478`). A hang triggers the 120 s timer (`:404-409`), and
  a crash triggers the bootloader rollback.
- The card is untouched by a firmware update, so a rollback leaves the v1.0.x interface working
  with v1.0.x firmware.
- The cleanup shrinks the image, which only helps the heap check.
- Partition table and slot are unchanged, so `usbOnly` stays false.

### 2.7 Release number and channel plan

**Number: `2.0.0`.**

- Removing seven visitor sections is the textbook major change.
- The release also changes a device contract: 1.0.x firmware can't read 2.0.0's interface list.
- D10 allows any numeric version (`assemble_site.py:107`, `TAG_RE`). `fwCompare` reads four numbers
  (`NomadUpdateConfig.h:18-20`), and `2.0.0 > 1.0.1`.
- The interface build number comes out as `YYYYMMDD01` of the commit's day, above 2026112801, so it
  rises automatically (`ui-assets.sh:58-65`).
- If the owner prefers `1.1.0`, nothing mechanical changes except the `minfw` guard's constant.

**Steps.**

1. Change `NOMAD_FW_VERSION` to `"2.0.0"` (`NomadUpdateConfig.h:25`).
   - `tools/updatecfg/check.sh` prints it but checks only that it is numeric.
   - `docs/building-and-verifying.md:43-46` uses `v1.0.1` as an example. Leave it, or bump it.
2. **Don't publish anything else between tagging v2.0.0 and publishing it.** `previous-ui` must
   resolve to v1.0.1 both in CI and in `publish.sh` (`--before created`, `publish.sh:105-106`).
3. Run `publish.sh v2.0.0 --channel experimental`.
4. Test on a real unit that is on experimental and runs 1.0.1:
   1. Check for updates on the Firmware card, apply, and pass the self-test.
   2. Check for updates on the interface card. It should show "886 files will be removed" minus any
      not present. Commit.
   3. Confirm `/Movies`, `/Maps` etc. are untouched, and that the old bookmarks and the home page
      behave as in section 2.6.
   4. Repeat with a unit still on the 1.0.1 firmware and try the interface first. Expect
      "malformed", with nothing written.
5. Then point **stable** straight at v2.0.0 with
   `assemble_site.py set-channel release/channels.json stable v2.0.0` (`building-and-verifying.md:139-140`).
   - **Recommend not pointing stable at v1.0.1 first.** Units already on 1.0.1 gain nothing from it,
     and new units would take a stable release whose features are about to go.
   - Owner decision: if a real unit can't be tested soon, stable=v1.0.1 now is still harmless.
6. Keep the **emergency stop** (`"tag": null`, U §4.9) and the **rollback** (revert the
   channels.json commit) as documented.
   - Units that installed 2.0.0 keep it; fix forward.
   - A full go-back exists: point a channel at v1.0.1, then "Allow older versions" on the firmware
     and "Allow older builds" on the interface. 1.0.1's list (919 files, `minfw 1.0.1`) restores
     every page.
7. The **release notes** (`gh release edit v2.0.0 --notes-file ...`) must say:
   - update the firmware first, then the interface;
   - "malformed" on the interface card means the firmware is still 1.0.x;
   - your films and your own files in `/Books`, `/Maps`, `/Archive`, `/Games`, `/Files`,
     `/Cookbook`, `/Workshop` and `/Translate` stay on the card, and no longer appear anywhere; delete
     them in the admin file browser if you want the space back;
   - the empty folders under `/assets` can be deleted the same way.

### 2.8 The public site (`tools/release/site/`)

- `site/index.html` (60 lines) and `site/flash.html` (43 lines) describe channels, keys, flashing
  and privacy. **They say nothing about features** (read in full).
- `assemble_site.py` fills `{{CHANNELS}}` etc. and names no feature either.
- No change is needed for the cleanup. The site gets smaller: `update/v1/ui/2.0.0/` holds 34 files
  (3.7 MB) instead of 919 (39.7 MB).
- Once experimental moves to v2.0.0 and stable to v2.0.0, `ui/1.0.1/` drops off the site. That's
  fine: no device fetches by version, and the phone fetches only its channel's list.

---

## 3. Inventory

| Path | Action | What | Evidence |
|---|---|---|---|
| `firmware/JcorpNomadProject/NomadUiManifest.h` | EDIT | `NOMAD_UI_MAX_REMOVES` 512 to 2048; fix the "about 900" comment | `:36-37` |
| `firmware/JcorpNomadProject/NomadUpdate.h` | EDIT | `vTaskDelay` in the remove loop; `r.reserve` counts removes; optional empty-folder `rmdir` | `:419-429`, `:350` |
| `firmware/JcorpNomadProject/NomadUpdateConfig.h` | EDIT | `NOMAD_FW_VERSION "2.0.0"` | `:25` |
| `firmware/JcorpNomadProject/JcorpNomadProject.ino` | EDIT (shared) | `/api/menu` becomes a constant all-false; unknown `/api/*` gets a JSON 404 in `onNotFound` | `:4307-4345`, `:7376-7451` |
| `firmware/JcorpNomadProject/NomadGuard.h` | KEEP-SHARED | `isInterfacePath` must keep `/emulatorjs` | `:162-170` |
| `tools/ui-manifest.py` | EDIT | `MAX_REMOVES` 2048; legacy-limit/minfw guard; `interface_path` must keep `/emulatorjs` | `:39-40`, `:75-82`, `:285-291` |
| `tools/ui-removed.txt` | EDIT | append the 885 removed interface paths, with a dated comment | 5 lines today |
| `tools/release/ui-assets.sh` | KEEP | already `--min-firmware "$version"` and `--removed` | `:76-80` |
| `tools/release/assemble_site.py`, `publish.sh`, `check-site.sh`, `run.sh`, `fake_gh.py`, `site/*.html` | KEEP | nothing names a removed feature | read in full |
| `tools/release/test_assemble.py`, `test_publish.py` | KEEP (+ new tests) | fixtures are feature-free; 2 tests depend on `ui-removed.txt` fitting the limit | `:31`, `:496-536`; `test_publish.py:38-41` |
| `release/channels.json` | EDIT (at release time, by `publish.sh`) | experimental, later stable, to `v2.0.0` | 9 lines |
| `.github/workflows/firmware.yml` | EDIT | drop `tools/zimtest/run.sh` from the suites loop; add the new suite | `:82` |
| `.github/workflows/publish-channels.yml` | KEEP | nothing names a removed feature | read in full |
| `tools/zimtest/` (2 files) | DELETE | ZIM reader harness; `NomadZimCore.h` and `src/zstd` go (guide 02) | `run.sh:19-22` |
| `tools/pagetest/links_test.mjs` | DELETE | tests `workshop.html` `safeLink` and `nomad-epub-guard.js` `scriptUrl` only | `:22-38` |
| `tools/pagetest/check_pages.py` | DELETE | PDF/EPUB readers and `games.html` CSP | `:1-17`, `:119-134` |
| `tools/pagetest/epub_guard_test.mjs` | DELETE | epub.js guard | header |
| `tools/pagetest/reader_csp_test.mjs` | DELETE | PDF/EPUB reader CSP | header |
| `tools/pagetest/zim_isolation_test.mjs` | DELETE | `/zimview/` isolation | header |
| `tools/pagetest/zim_app_bridge_test.mjs` | DELETE | `archive.html` app bridge | header |
| `tools/pagetest/games_cores_test.mjs` | DELETE | `games.html` EmulatorJS cores | header |
| `tools/pagetest/visitor_writes_test.mjs` | EDIT | drop the Files, Cookbook and Whiteboard blocks; move the uploads-off check to `gallery.html` | `:5-8`, `:79-150` |
| `tools/pagetest/run.sh` | EDIT | drop the lines for deleted suites; reword the header | `:2-4`, `:14-16`, `:19-21`, `:24` |
| `tools/pagetest/ui_update_test.mjs` | EDIT (optional) | fixture path `/assets/maps/fonts/Noto Sans Medium/0-255.pbf` | `:24` |
| `tools/uitest/make_vectors.py`, `uitest.cpp` | EDIT | rename the maps/zim fixture paths; add remove-limit vectors | `make_vectors.py:35-36`; `uitest.cpp:117` |
| `tools/uitest/golden.py` | KEEP | counts `assets`/`emulatorjs`; still right with no EmulatorJS folder | `:37` |
| `tools/guardtest/guardtest.cpp` | EDIT (driven by guides 01-08's guard edits) | cases on removed folders | section 8.2 |
| `tools/updatecfg/check.sh` | EDIT | delete the dead map-pack block and its header lines | `:15-16`, `:136-144` |
| `tools/card-tools/run.sh` | EDIT | drop the `indexer_test.js` step | `:8-9` |
| `tools/card-tools/tests/indexer_test.js`, `zimfixture.js` | DELETE | ZIM indexer (guide 02) | `run.sh:9` |
| `tools/card-tools/tests/test_map_packs.py`, `test_translate_pins.py` | DELETE | guides 01, 07 | |
| `tools/card-tools/tests/test_card_path.py` | DELETE or EDIT | all 8 tests are Maps-shaped (`/Maps/...`, `pack`, `block`, `catalog`) | `:16`, `:30-110` |
| `tools/card-tools/tests/test_requirements_lock.py`, `_tools.py` | KEEP / EDIT | `_tools.stub_pmtiles` is Maps-only | `_tools.py:16-28` |
| `tools/card-tools/dev/cardzip.py` | EDIT (guide 02) | `FROM_TEMPLATE` copies `assets/nomad-zim.js` and `fzstd.min.js` into the zip | `:14-16`, `:58-59` |
| `tools/build/test-plan.sh`, `tools/test_nomadfw.py`, `tools/fwtest/*`, `tools/authtest/*`, `tools/setuptest/*`, `tools/casttest/*`, `tools/webtest/*` | KEEP | no removed feature; "maps" in test-plan is `-ffile-prefix-map` | grep, section 8 |
| `docs/INSTALL.md` | EDIT | drop the `tools/zimtest/run.sh` line; add the new suite | `:905` |
| `todo.md` | EDIT | release section: 2.0.0 plan; stable decision | `:14-19`, `:52-55` |
| `SD_Card_Template/games.html` | (deleted by guide 04) | its comment names `check_pages.py` | `:9` |
| `tools/removedtest/` (new) | CREATE (implementation phase) | the "can't come back" checks | section 9 |

---

## 4. Edits, file by file (field-update path)

### 4.1 `firmware/JcorpNomadProject/NomadUiManifest.h`

```c
static const uint16_t NOMAD_UPDATE_MAX_FILES = 2048;      // the template has about 900
static const uint16_t NOMAD_UI_MAX_REMOVES = 512;
```

Change these to:

```c
static const uint16_t NOMAD_UPDATE_MAX_FILES = 2048;      // the template has about 40 (2.0.0)
static const uint16_t NOMAD_UI_MAX_REMOVES = 2048;        // was 512 up to 1.0.1: 2.0.0's list removes 886
```

Why this is safe:

- `uint16_t` holds 2048.
- The header line's own comment (`:23`) uses the symbol name, so it stays right.
- `nomadUiNum(..., NOMAD_UI_MAX_REMOVES, ...)` at `:227` picks the new value up.
- `nomadUpdateRecover`'s bound (`NomadUpdate.h:180`) becomes 4096 lines.

### 4.2 `tools/ui-manifest.py`

- `:40`: `MAX_REMOVES = 2048  # NOMAD_UI_MAX_REMOVES`.
- After `:290`, add the legacy guard:

  ```python
  LEGACY_MAX_REMOVES, RAISED_IN = 512, "2.0.0"   # firmware up to 1.0.1 refuses more as "format"
  ...
  if len(removes) > LEGACY_MAX_REMOVES and vercmp(a.min_firmware, RAISED_IN) < 0:
      raise ToolError("%d removals need --min-firmware %s or later (older firmware calls the list malformed)" % (len(removes), RAISED_IN))
  ```

  `vercmp` should reuse the four-number rule (`NomadUiManifest.h:293-305`).
- **Don't touch `interface_path()` (`:75-82`).** It must keep `/emulatorjs` for as long as
  `ui-removed.txt` holds `/EmulatorJS/...` lines, which is for ever.
- Optionally reword the docstring (`:16-20`): it shows `--min-firmware 5.0.1`, while the release
  scripts use the version.

### 4.3 `tools/ui-removed.txt`

Append, after a comment line like `# 2.0.0 (media only): Maps, Archive, Chat, Watch Together, Games,
Books, Files, Translate, Cookbook, Workshop`, every path the 2.0.0 template no longer ships that the
v1.0.1 list had. Paths are one per line, exactly as the v1.0.1 list spells them (spaces inside
`fonts/Noto Sans .../` names are fine; the reader strips only `#` comments and outer whitespace).

Generate the list mechanically; never type it. Run it once every guide's deletions are in the tree:

```bash
git archive v1.0.1 | tar -x -C /tmp/v101        # or the commit da2e037
python3 -I tools/ui-manifest.py build --template /tmp/v101/SD_Card_Template --channels "experimental stable" \
   --build 2026112801 --version 1.0.1 --min-firmware 1.0.1 --date 2026-11-28 --unsigned --out /tmp/v101ui
python3 -I - <<'EOF' >> tools/ui-removed.txt
import importlib.util
s = importlib.util.spec_from_file_location("u", "tools/ui-manifest.py"); u = importlib.util.module_from_spec(s); s.loader.exec_module(u)
old = [l.rstrip("\n").split(" ", 3)[3] for l in open("/tmp/v101ui/ui-manifest.txt.unsigned") if l.startswith("f ")]
have = {p.lower() for p, _ in u.select("SD_Card_Template")}
for p in sorted((p for p in old if p.lower() not in have), key=lambda p: p.lower().encode()):
    print(p)
EOF
```

- `--previous` in CI produces the same set. The `ui-removed.txt` copy makes it permanent for cards
  that skip 2.0.0.
- `ui-assets.sh:75` pipes the file through `LC_ALL=C sed 's/#.*//'`. **No removed path may contain
  `#`** (none does).

### 4.4 `firmware/JcorpNomadProject/NomadUpdate.h` (small, recommended)

- **Remove loop.** In the remove loop (`:419-429`), after `g_upd.done++;` add
  `if ((k & 15) == 15) vTaskDelay(1);`, as the swap loop does at `:416`.
- **`r.reserve`.** At `:350`, `r.reserve(r.length() + 6 * g_upd.hdr.nFiles + 64)` leaves out
  removes. Use `6 * (g_upd.hdr.nFiles + g_upd.hdr.nRemoves) + 64`: the `remove` array is up to
  ~4.4 KB of indexes for 886.
- **Optional empty folders.** After a successful remove, try `SD_MMC.rmdir()` on each parent folder
  while it is still an interface path below `/assets/` or `/EmulatorJS`, stopping at the first
  failure. `rmdir` fails on a non-empty folder, so it can't take anyone's files. Skip it if the owner
  prefers no new deletion code.

### 4.5 `firmware/JcorpNomadProject/JcorpNomadProject.ino` (shared with guides 01, 02, 04, 07, 08)

- **`/api/menu`** (`server.on("/api/menu", HTTP_GET, handleMenuFeatures)` at `:7804`;
  `handleMenuFeatures` at `:4332-4345`; `menuFeaturesRefresh` at `:4307-4321`; `menuDirHas` and
  `menuTranslatePacks` at `:4270-4300`; `nomadMenuTick` at `:4323-4330`).
  - Replace them with one handler that sends the constant all-false JSON from section 2.6.
  - Remove `nomadMenuTick`'s call from `loop()` (find it with `grep -n nomadMenuTick`).
  - Keep the route for as long as v1.0.x cards can exist, which in practice means for ever.
- **`onNotFound`** (`:7376`). Before the file branch, add:

  ```cpp
  if (url.startsWith("/api/")) { request->send(404, "application/json", "{\"error\":\"not found\"}"); return; }
  ```

  Removed routes then answer like missing routes, not like the home page.
  - Check first that no kept page relies on an `/api/...` URL being answered by `onNotFound`. None
    did in my reading of `menu.html`, but this is UNVERIFIED for every kept page.
  - Old `menu.html` treats a 404 from `/api/menu` as "old firmware", so the `/api/menu` stub above
    must exist **as well**.

### 4.6 `firmware/JcorpNomadProject/NomadUpdateConfig.h`

`:25`: `#define NOMAD_FW_VERSION "2.0.0"`. Do this last, in the release commit, so dev builds in
between don't claim 2.0.0.

---

## 5. Shared touchpoints

| Entry | Where | Owner | What this guide needs |
|---|---|---|---|
| `/emulatorjs` in `isInterfacePath()` | `NomadGuard.h:165` | 04 Games | **Must stay.** Without it, 2.0.0's own list fails `nomadUiPathOk` with `path`, and the removes of `/EmulatorJS/**` can never be expressed. guardtest `:155`, `:163`, `:324`, `:336` stay. |
| `/emulatorjs` in `interface_path()` | `tools/ui-manifest.py:78` | 04 / this guide | Must stay: `path_problem()` would refuse the `ui-removed.txt` lines. |
| `/emulatorjs` in `golden.py` count | `tools/uitest/golden.py:37` | this guide | Keep; it counts 0 when the folder is absent. |
| `/api/menu` route and machinery | `.ino:4270-4345`, `:7804` | 01, 02, 04, 07, 08, and the home/menu owner | Keep as a constant all-false (section 4.5). |
| `onNotFound` fallback to `index.html` for unknown routes | `.ino:7444-7451` | firmware owner, 03 | JSON 404 for `/api/*` (section 4.5). |
| Kept route contracts | all kept pages | every guide | Kept pages must still work against 1.0.1's routes (section 2.6), or the guide lists the change. |
| `nomadDocNeedsSandbox` trusting `/Games/*.html` as interface | guardtest `:321` | 04 Games | Old cards keep the sample `/Games/*.html` (not in any list). If `/Games` stays trusted they still run unsandboxed on the device's origin. Recommend serving them sandboxed (or not at all) once Games is gone. |
| `/.chat` refused for visitors | `NomadGuard.h:172-174`; guardtest `:194`, `:201`, `:222` | 03 Chat | Old cached `chat.html` falls back to `/save` on `/.chat`; must stay refused. |
| `cardzip.py FROM_TEMPLATE` (`zim/nomad-zim.js`, `zim/fzstd.min.js` copied from `SD_Card_Template/assets`) | `tools/card-tools/dev/cardzip.py:14-16`, `:58-59` | 02 Archive / card tools | Deleting those assets breaks `check-zip.sh` (card-tools suite) unless this is edited and the zip rebuilt. |
| `Travel-Card-Tools.zip` is an interface file (root, extension) | v1.0.1 list | card tools | When it is rebuilt, its new hash simply ships; it is not a remove. |
| `ui-removed.txt` lines | `tools/ui-removed.txt` | every removal guide's section 7 | This guide owns generating them mechanically (section 4.3); other guides' counts are subsets of the 885. |
| `.system-ui.json` keys naming old sections | card dotfile, `/api/ui-config` | admin/UI owner | Not touchable by an update (dotfile). The firmware's rebuild-from-known-keys (`.ino:7833-7834`) drops unknown keys on the next save. |
| `jquery.min.js` loaded by nothing | `SD_Card_Template/assets/jquery.min.js` | whoever owns orphans | Candidate for one more remove (count would be 887). |

---

## 6. Firmware impact (this area only)

- **Constants:** `NOMAD_UI_MAX_REMOVES` 512 to 2048 (`NomadUiManifest.h:37`); `NOMAD_FW_VERSION`
  to `"2.0.0"` (`NomadUpdateConfig.h:25`).
- **Memory for a 2.0.0 check** (PSRAM): `dels` 886 × 8 B ≈ 7 KB, plus the list itself (48,864 B,
  `heap_caps_malloc` `MALLOC_CAP_SPIRAM`, `NomadUpdate.h:686`). `files` falls from 919 to 34
  entries. Overall the check is lighter than today's.
- **Card work:**
  - the check does 886 `exists` calls (`:343-345`);
  - the commit does up to 886 `remove` calls plus 886 `remove(p.nomad-old)` calls (`:419-429`);
  - the journal grows to up to ~920 lines (`:394-402`).
- **No change** to NVS keys (`nomadui/build`, `nomadui/ver`, `nomadfw/chan`, `nomadfw/pend|why|last`),
  routes, tasks or partitions.
- **Baseline image size** (measured, below): 2,355,275 bytes per board (74% of the 3,145,728-byte
  slot). The cleanup can only shrink it.

---

## 7. Units and cards already in the field

### 7.1 What an updated unit meets, and what happens to each

| On the card / in the browser | After the firmware update only | After the interface update too | Action |
|---|---|---|---|
| Old pages (16 root files) | served; broken where they call removed routes | deleted | removes |
| `/assets/maps`, `leaflet`, the 23 libraries | served | deleted (folders stay, empty) | removes; optional rmdir |
| `/EmulatorJS/**` (45 shipped files) | served | deleted; user-added files there stay | removes |
| Sample content: `/Maps/dc` (188), `/Archive` (71), `/Games` (27), `/Books` (8), `/Files` (4), `/Workshop` (4), `/Cookbook` (2) | stays | **stays** (not interface) | release notes; admin file browser |
| The person's own content in those folders | stays | stays | never touched (section 2.5) |
| `/.system-ui.json` naming hidden sections | stays | stays | firmware ignores or drops unknown keys (shared) |
| Old home page tiles | hidden **if** `/api/menu` answers all-false | the new home has no tiles for them | section 4.5 |
| Bookmarks to `/maps.html` etc. | old page loads, then fails on its API calls | 404 page | none |
| Cached pages, `localStorage` keys | stale until reload | new pages ignore old keys | other guides list the keys |
| Archive service worker | not registered over plain http | n/a | none |

### 7.2 Count against the limit

| | Removes |
|---|---|
| v1.0.1 list paths no longer shipped (this cleanup, as modelled) | 885 |
| `ui-removed.txt` today (`/Nomad-Card-Tools.zip`) | 1 |
| **2.0.0 list** | **886** (limit today 512; after section 4.1, 2048) |
| Headroom left for future removes after 2.0.0 | 1,162 |

### 7.3 Units that skip releases

- A card still on the v1.0.0 interface is identical to v1.0.1 (same list), so it gets the same 886
  removes.
- Cards made from pre-1.0.0 templates may hold older interface files. The local history shows only
  one deleted interface file ever (`Nomad-Card-Tools.zip`, renamed to `Travel-Card-Tools.zip`), and
  it is already in `ui-removed.txt`. The local history is shallow (215 commits), so this is
  UNVERIFIED for upstream-era cards.

### 7.4 Units that never run the interface update

Their cards keep every old file for ever, and the old pages call routes the new firmware no longer
has. Hence the two firmware shims in section 4.5. Neither crash nor hang was found in the firmware
for these requests. The cost is one `index.html` read per request until the JSON 404 is added.

---

## 8. Part 2: CI and every suite

### 8.1 `.github/workflows/firmware.yml` (read in full, 212 lines)

| Line | What | Names something removed? | Action |
|---|---|---|---|
| 1-19 | header comment | no (mentions "browser suites") | keep |
| 26-29 | `paths-ignore` / `pull_request.paths` | no | keep |
| 49-55 | Tools: `libssl-dev openssl shellcheck`, venv with `requirements-release.txt` | no | keep |
| 56-60 | cache `~/.cache/nomad-pagetest`, key `hashFiles('tools/pagetest/browser.lock')` | no | keep (pagetest still has browser suites) |
| 61-67 | `npm ci` in `tools/pagetest`, `install-browser.sh`, `playwright install-deps` | no | keep |
| 68-75 | guardtest, fwtest, test_nomadfw, test-plan | no | keep |
| 76-77 | `shellcheck -x tools/*.sh tools/build/*.sh tools/*/run.sh tools/updatecfg/*.sh tools/release/*.sh tools/pagetest/*.sh` | `tools/*/run.sh` currently matches `tools/zimtest/run.sh`, but a glob, so deleting the folder needs no edit | keep; the new `tools/removedtest/run.sh` is picked up by the same glob |
| 78-79 | `tools/release/run.sh` | no | keep |
| 80-84 | the suites loop: `tools/zimtest/run.sh tools/pagetest/run.sh tools/setuptest/run.sh tools/authtest/run.sh tools/uitest/run.sh tools/updatecfg/check.sh tools/card-tools/run.sh tools/casttest/run.sh tools/webtest/run.sh` | **`tools/zimtest/run.sh`** (guarded by `[ -e ]`, so deleting it doesn't break CI) | delete the `tools/zimtest/run.sh` word; add `tools/removedtest/run.sh` |
| 85-89 | no private key in git | no | keep |
| 99-103, 141-144 | toolchain cache key `hashFiles('tools/build/toolchain.lock')` | no (the lock has no removed library; grep for zim/zstd/xz/maps found only `-ffile-prefix-map` mentions) | keep |
| 104-118 | build both boards | no | keep |
| 156-183 | interface job (`previous-ui`, `ui-assets.sh`) | no | keep; it is what carries the 886 removes |
| 185-212 | draft release | no | keep |

### 8.2 `.github/workflows/publish-channels.yml` (read in full, 90 lines)

It names nothing that is being removed. Keep it unchanged.

### 8.3 Every suite

Counts are from the baseline run, section 8.4.

| Suite | What it tests | Survives? | Exactly what changes |
|---|---|---|---|
| `tools/guardtest/run.sh` (384 checks) | `NomadGuard.h` and `NomadNetGuard.h` path, read and write rules | **Yes, edited** | Cases on removed sections change when guides 01-08 edit the guard (see below) |
| `tools/fwtest/run.sh` (329) | `NomadFwTrailer.h` against `nomadfw.py` vectors | Yes, unchanged | none (0 hits) |
| `tools/test_nomadfw.py` (18 tests) | `nomadfw.py` | Yes, unchanged | none |
| `tools/build/test-plan.sh` (28) | `build.sh --print-plan` rules | Yes, unchanged | "maps" at `:31-39` means `-ffile-prefix-map` |
| `tools/zimtest/run.sh` (107 cases + 1 mutate run of 20,000) | `NomadZimCore.h` with `src/zstd` | **No: DELETE** | whole folder (2 files); CI line 82 word; `docs/INSTALL.md:905` |
| `tools/pagetest/run.sh` (40+57+9+22+15+15+8+7+14+33+42) | page JS and CSP, in node and Chromium | **Yes, shrunk** | see below |
| `tools/setuptest/run.sh` (39 + 16 + 11) | `NomadSetup.h`; `/setup` crypto vs `admin.js`; setup flow in Chromium | Yes, unchanged | 0 hits |
| `tools/authtest/run.sh` (30) | `NomadAuthCore.h` | Yes, unchanged | 0 hits |
| `tools/uitest/run.sh` (79, incl. golden on the real template) | `NomadUiManifest.h` / `NomadSign.h` parse and policy; generator golden | **Yes, edited** | see below |
| `tools/updatecfg/check.sh` | update config, keys, no upstream names, map-pack index | **Yes, edited** | see below |
| `tools/casttest/run.sh` (81,413 + TLS session 16 + fake receiver 20 msgs) | `NomadCastCore.h` | Yes, unchanged (kept feature) | 0 hits |
| `tools/webtest/run.sh` (55 + empty-handler grep over firmware sources) | carried AsyncWebServer parsing, `NomadLimit.h` | Yes, unchanged | the grep runs over whatever firmware remains |
| `tools/release/run.sh` (channels check + 36 + 11 tests) | channels.json, `assemble_site.py`, `publish.sh` end to end | **Yes**, but needs section 4.1 | see below |
| `tools/card-tools/run.sh` (check-zip; indexer 10; unittest 29) | the committed zip; ZIM indexer; card tools' Python | **Yes, shrunk** | see below |
| shellcheck (CI step) | all scripts in the globs | yes | could not run here (not installed) |
| `tools/build.sh --reproducible` (CI `build` job) | both boards | yes | baseline measured (section 8.4) |

**guardtest, cases tied to removed sections** (lines in `tools/guardtest/guardtest.cpp`).

- *Keep*, because they test generic path rules with `/Files` as a sample folder: `:76-124` and
  `:141-147` (canonical path and dot-dot cases). They test `nomadReadBlocked` and the write verdict,
  not the Files page. If guide 06 removes `/Files` from the visitor buckets, the `guest(...) == NW_OK`
  cases change verdict:
  - `:146` `notes..txt` `NW_OK`; `:173-174`; `:180`; `:189-191`; `:233-234`; `:294`.
  - Rewrite them on `/Gallery/...`, the kept add-only bucket. Keep the `NW_BAD_PATH`/`NW_NEVER`
    ones as they are.
- `:155`, `:160-163`, `:324`, `:336`: alias, `/Logo.png`, `/assets/epub.min.js` and `/EmulatorJS/...`
  are admin-only and interface. **Keep**: the rules stay. A removed file's name as a fixture is fine
  here, but the new removedtest must allowlist guardtest, or the fixture should move to a kept asset
  name (`/assets/plyr.min.js`).
- `:164-172`: active content in `/Files` and `/Games`. Keep while the guard rule exists, and rewrite
  the folder to `/Gallery`.
- `:185-186`: `/Games` and `/Workshop` root folders are admin-only. Keep (any root folder stays
  admin-only) or switch to `/Movies`.
- `:192`, `:200`, `:241`, `:247-258`, `:279-281`: Cookbook recipes. **Delete** with guide 08's
  removal of `nomadIsRecipe` and the `"cookbook"` page in `nomadVisitorPage`.
- `:194-195`, `:201-203`, `:222`, `:242`, `:260-278`, `:341-342`: `.chat` and `.whiteboard`.
  - **Delete** the whiteboard ones with guide 04's removal of `isCommunityPath` /
    `nomadIsWhiteboardLayer`.
  - Keep `.chat` as `NW_ADMIN`, the generic dotfile rule, if it still holds.
- `:198`, `:225-239`, `:243-244`: the Files bucket. Rewrite them on Gallery if Files leaves the
  visitor policy (guide 06).
- `:206-221`, `:286`, `:297`: trusted metadata under `/Archive/.nomad-zim`, `/Translate`, `/Maps`,
  `/Workshop`, `/Books`, `/Games`. These are admin-only writes.
  - Keep them as generic root-folder cases if the guard's metadata list is trimmed, or delete them
    with it (guides 01/02/05/07).
  - Writes to those folders must stay admin-only after the cleanup: the folders still exist on old
    cards.
- `:315-325`: `nomadDocNeedsSandbox`, with `/Games/2048.html` trusted and `/maps-basic.html` a root
  file. Edit with guide 04 (shared touchpoint above). Swap `/maps-basic.html` for `/movies.html`.
- `:331-345`: `nomadWriteNeedsConfirm` on `/Games`, `/Files`, `/EmulatorJS`, `/.chat` and
  `/.whiteboard`. Edit to match.
- `:41-47` and `:445-495`: **all `nomadZim*` cases (`zimPart`, `zimParts`, `nomadZimPartName`).**
  These functions live in `NomadGuard.h:511+`, and guide 02 deletes them. Delete these cases, or the
  suite won't compile.

**pagetest** (`tools/pagetest/run.sh`, 11 suites):

| Suite | Checks | Action |
|---|---|---|
| `links_test.mjs` | 40 | **DELETE**: only `workshop.html` and `nomad-epub-guard.js`. `run.sh:14` runs it **unconditionally**, so delete that line too, or `run.sh` fails. |
| `check_pages.py` | 57 | **DELETE** (hard-codes `epub.html`, `pdf.html` and `games.html`; `run.sh:15`). Fold "no pdf.js/epub.js/EmulatorJS in the template" into removedtest. |
| `epub_guard_test.mjs` | 9 | DELETE; `run.sh:16` |
| `visitor_writes_test.mjs` | 22 | **EDIT**. Keep the admin block (`:52-77`, 6 checks). Rewrite the Files block (`:79-102`, 5 checks) on `gallery.html`, which has the same `#uploadBtn` and `NomadUI.canUpload(c,'gallery')` (`gallery.html:222`, `:1581`). Delete Cookbook (`:104-121`, 1 check) and Whiteboard (`:123-150`, 10 checks). Update the header `:5-8`. Expected afterwards: about 11. |
| `admin_session_test.mjs` | 15 | keep |
| `zim_isolation_test.mjs` | 15 | DELETE; `run.sh:19` |
| `zim_app_bridge_test.mjs` | 8 | DELETE; `run.sh:20` |
| `reader_csp_test.mjs` | 7 | DELETE; `run.sh:21` |
| `ui_update_test.mjs` | 14 | keep. Its fixture `/assets/maps/fonts/Noto Sans Medium/0-255.pbf` (`:24`) is synthetic and still passes. Rename it to `/assets/fonts test/Noto Sans Medium/0-255.pbf` so removedtest needn't allowlist it; keep the space, which is what it tests. |
| `cast_ui_test.mjs` | 33 | keep |
| `games_cores_test.mjs` | 42 | DELETE; `run.sh:24` |

- `run.sh:2-4` header ("the link and URL filters, the static checks on every PDF/EPUB entry point,
  ... the EPUB guard"): reword it to describe what's left.
- `run.sh:11`'s Playwright grep stays.
- After the edits pagetest runs 4 suites: admin_session, visitor_writes, ui_update, cast_ui.

**uitest**:

- `make_vectors.py:35-36`: `FILES` uses `/assets/maps/fonts/Noto Sans Medium/0-255.pbf` and
  `/assets/zim-frame.js`. Rename them to `/assets/fonts test/Noto Sans Medium/0-255.pbf` and
  `/assets/frame.js`, and change `uitest.cpp:117` to match.
- Keep sort order valid: the fixture must still sort between `/admin.js` and `/index.html`.
- Add vectors `removes at the limit` (`ok`) and `limit + 1` (`format`).
  - With section 4.1: 2048 and 2049, e.g. `removes=["/assets/d%05d.js" % i for i in range(2048)]`.
  - Also add `513 removes` (`ok` on new firmware). That proves the raise.
- Add `a removal under /EmulatorJS` (`ok`). That pins the `/emulatorjs` invariant.
- **golden** builds on the real template; after the cleanup it should say 34 files, 0 removals. Fine.

**updatecfg** (`tools/updatecfg/check.sh`):

- `:136-144` checks `tools/card-tools/map_packs.py` only `if [ -f "$mp" ]`. When guide 01 deletes
  `map_packs.py` the block is skipped silently: the suite **still passes** but prints no
  `== card tools: map packs` result line.
- Delete `:136-144` and the header bullet `:15-16`, so no dead check remains.
- Nothing else in it names a removed feature. The `--release` path (`:18-20`, `:35`) is unaffected.

**release** (`tools/release/run.sh`):

- Fixtures are feature-free: `UI_FILES` (`test_assemble.py:31`) and the repo files in
  `test_publish.py:89`.
- **But** `UiAssets.test_same_inputs_same_bytes` and `test_build_number_rises_above_the_previous`
  (`test_assemble.py:518-536`) and all 11 `test_publish.py` tests (which copy `tools/ui-removed.txt`,
  `:38-41`) build lists with the **real** `ui-removed.txt`.
- **Verified in scratch:** with the 885 lines appended and `MAX_REMOVES` still 512, `run.sh` fails:
  `FAIL: test_same_inputs_same_bytes ... 3 files and 886 removals: over Travel's limits` and
  `FAIL: test_build_number_rises_above_the_previous ... 887 removals`. With 2048 it passes (exit 0).
- **So sections 4.1-4.3 must land in one commit.**

**card-tools** (`tools/card-tools/run.sh`):

- `:6-7` check-zip stays, but guide 02 must edit `dev/cardzip.py` `FROM_TEMPLATE` and rebuild the
  zip (shared touchpoint).
- `:8-9` `node tests/indexer_test.js` (10 cases, ZIM indexer, `zimfixture.js`): delete the step and
  both files.
- `:10-11` unittest discover (29 tests):
  - `test_card_path.py` (8): all Maps-shaped. Delete it if `nomad_common.card_path` goes with the
    maps tools (guide 01); otherwise rewrite it on a kept kind.
  - `test_map_packs.py` (8): delete.
  - `test_translate_pins.py` (10): delete.
  - `test_requirements_lock.py` (3): keep.
  - Expected afterwards: 3 tests (or 11 if card_path survives).
- `_tools.py:16-28` `stub_pmtiles` becomes dead once no map module is imported. Delete it.

### 8.4 Baseline (run on a clone at `ecaa43c`, 2026-11-29)

Environment:

- g++ (system); node v22.23.5; python3 with `cryptography` 50.0.1; openssl; git.
- mbedTLS v3.6.3 cloned by the suites into my private cache (`NOMAD_FWTEST_CACHE` set to the
  scratch dir; nothing written to `~/.cache/nomad-fwtest`). ArduinoJson came from the existing
  `~/.cache/nomad-toolchain` staging.
- `NOMAD_REQUIRE_BROWSER=1`, as CI sets it, so a missing browser would have been a FAIL, not a SKIP.

**Browser.**

- `tools/pagetest/browser.mjs` already finds Playwright 1.63.0 with **no installation**:
  `createRequire` resolves `playwright` to `/opt/node-tools/node_modules/playwright`.
- The environment's `PLAYWRIGHT_BROWSERS_PATH=/opt/pw-browsers` holds `chromium_headless_shell-1243`,
  the build `tools/pagetest/browser.lock` pins (Chrome for Testing 153.0.8010.12).
- So every browser suite ran for real. No SKIP line appeared in any log.

| # | Suite (command) | Result | Detail |
|---|---|---|---|
| 1 | `bash tools/guardtest/run.sh` | **PASS** | 384 passed, 0 failed |
| 2 | `bash tools/fwtest/run.sh` | **PASS** | 329 vectors, 329 passed |
| 3 | `python3 -I tools/test_nomadfw.py` | **PASS** | 18 tests OK |
| 4 | `bash tools/build/test-plan.sh` | **PASS** | 28 passed |
| 5 | shellcheck (CI line 77) | **COULD NOT RUN** | `shellcheck` is not installed; not installed per the brief |
| 6 | `bash tools/release/run.sh` | **PASS** | channels: stable (nothing), experimental v1.0.1; assemble 36 tests OK; publish 11 tests OK |
| 7 | `bash tools/zimtest/run.sh` | **PASS** | 107 passed; mutate 20,000 archives (41,653 blob reads, 20,601 OK), 1 passed |
| 8 | `bash tools/pagetest/run.sh` | **PASS** | links 40, check_pages 57, epub_guard 9, visitor_writes 22, admin_session 15, zim_isolation 15, zim_app_bridge 8, reader_csp 7, ui_update 14, cast_ui 33, games_cores 42; all 0 failed |
| 9 | `bash tools/setuptest/run.sh` | **PASS** | setuptest 39, pagetest.mjs 16, setup_flow_test 11 |
| 10 | `bash tools/authtest/run.sh` | **PASS** | 30 passed |
| 11 | `bash tools/uitest/run.sh` | **PASS** | 72 vector manifests; 79 passed; golden: 919 files, 39,689,927 bytes, 0 removals |
| 12 | `bash tools/updatecfg/check.sh` | **PASS** | "updatecfg: all checks passed" (version 1.0.1, two release keys `48d81a27654d0d3d` and `1fdeadf36fe0dab5`, map-pack index ok) |
| 13 | `bash tools/card-tools/run.sh` | **PASS** | check-zip: byte-identical (72 entries); indexer_test 10 passed; unittest 29 OK |
| 14 | `bash tools/casttest/run.sh` | **PASS** | 81,413 passed; fake_receiver 20 messages TLSv1.2; casttls 16 passed |
| 15 | `bash tools/webtest/run.sh` | **PASS** | 55 passed; "no route has an empty request handler" |
| 16 | No private key in git (CI step) | **PASS** | `git grep` found none |
| 17 | `tools/build.sh --board all --reproducible --expect-channel stable` (CI `build`) | **PASS** | ran with the toolchain already in `~/.cache/nomad-toolchain`; both boards: "Sketch uses 2355275 bytes (74%) ... Maximum is 3145728"; globals 142,864 bytes (43%); 18 output files |
| 18 | CI `reproduce` (Docker), `interface`, `draft-release`, `publish-channels` | **COULD NOT RUN** | tag-only jobs needing Docker, `gh` and GitHub; out of scope |

`s3-usba` build outputs, for the tester to compare a rebuild of the baseline:

- `nomad-1.0.1-s3-usba.bin` sha256 `556f726b81b6dd95083968fe79fea9c1655e809bf5c081a3bc97c02f9dfe4ff2`
- `nomad-1.0.1-s3-usba.nomadfw.unsigned` `f59edea4355cdccee136ad253ff1d9d29fb3822e47b3826de3866323503359fc`

### 8.5 Expected after the cleanup (for the tester)

| Suite | Expected |
|---|---|
| guardtest | passes, with fewer than 384 checks; exact count depends on guides 01-08 |
| fwtest, test_nomadfw, test-plan, authtest, setuptest, casttest, webtest | unchanged counts |
| zimtest | gone, and gone from CI's loop |
| pagetest | 4 suites: admin_session 15, visitor_writes ~11, ui_update 14, cast_ui 33 |
| uitest | 79 + the new vectors; golden "34 files" (or whatever the final template holds), 0 removals |
| updatecfg | passes; no "card tools: map packs" section |
| release | passes **only with** sections 4.1-4.3 together, plus the new checks in section 9 |
| card-tools | check-zip passes on the rebuilt zip; no indexer step; 3 (or 11) unittest tests |
| build | passes; the sketch is smaller than 2,355,275 bytes |
| removedtest (new) | passes |

---

## 9. Part 3: checks that stop a removed section coming back

| # | Check | Where | Fails when |
|---|---|---|---|
| 1 | **Removed interface files never ship again.** Every non-comment line of `tools/ui-removed.txt` passes `path_problem()`, and none matches (case-folded) a file `select("SD_Card_Template")` returns. Today `cmd_build` silently drops such a line from the removes (`ui-manifest.py:285`), so a re-added `maps.html` would ship again with no error. | new test in `tools/release/test_assemble.py` (class `RemovedList`), run by `tools/release/run.sh` | a removed page, asset or EmulatorJS file is back in the template, or a line stops being a valid interface path (catches `/emulatorjs` leaving `interface_path`) |
| 2 | **The next list fits and covers everything.** Commit `tools/release/fixtures/ui-paths-1.0.1.txt` (the 919 paths of the last published list), and add one fixture per later release. Build the current template with `--previous <fixture rendered as a list> --removed tools/ui-removed.txt --unsigned`. Assert: removes ≤ `MAX_REMOVES`; every fixture path is either shipped or removed; the build succeeds with `--min-firmware` = the current `NOMAD_FW_VERSION`. | same file | a guide deletes interface files without the removes fitting, or the minfw guard would trip |
| 3 | **Tool and firmware limits agree.** Read `NOMAD_UPDATE_MAX_FILES` and `NOMAD_UI_MAX_REMOVES` from `NomadUiManifest.h` and compare them with `ui-manifest.py`'s `MAX_FILES` and `MAX_REMOVES`. | `tools/uitest/golden.py` (it already loads both worlds), or a 10-line check in `tools/release/test_assemble.py` | someone raises one and not the other |
| 4 | **Remove-limit vectors**: limit (`ok`), limit+1 (`format`), 513 (`ok`), a removal under `/EmulatorJS` (`ok`) | `tools/uitest/make_vectors.py` | the parser or path rule regresses |
| 5 | **Legacy guard**: `ui-manifest.py build` with more than 512 removes and `--min-firmware 1.0.1` exits 2 with the "need --min-firmware 2.0.0" message | `tools/release/test_assemble.py` | the guard is removed |
| 6 | **Nothing removed reappears in source.** A list `tools/removedtest/removed.txt` holds, one term per line with a kind:<br>- **paths** that must not exist: `SD_Card_Template/{Maps,Archive,Games,EmulatorJS,Books,Files,Cookbook,Workshop,Translate}`, `SD_Card_Template/assets/{maps,leaflet}`, the 16 page names, the 23 assets, `firmware/JcorpNomadProject/{NomadZimCore.h,NomadZimServe.h,NomadChat.h,NomadParty.h}`, `firmware/JcorpNomadProject/src/{xz,zstd}`, the removed `tools/card-tools/*` files, `tools/zimtest`;<br>- **strings** that must not appear in `firmware/`, `SD_Card_Template/` (text files) and `tools/card-tools/`: `/api/maps-list`, `/api/archive-list`, `/api/zimserve`, `/zimview/`, `/api/chat`, `/api/party/`, `/api/games-list`, `/api/mp/`, `/opds/`, `maps.html`, `archive.html`, `chat.html`, `watch.html`, `games.html`, `books.html`, `comics.html`, `epub.html`, `pdf.html`, `files.html`, `docview.html`, `translate.html`, `cookbook.html`, `workshop.html`, `zim-sw.js`, `getDocument(`, `ePub(`, `EmulatorJS/data/loader.js`.<br>`run.sh` does `git ls-files` for the paths and `git grep -nF` for the strings. Allowed exceptions, each named in the script: `tools/ui-removed.txt`, `tools/removedtest/`, `docs/security-fixes/`, `docs/media-only-cleanup/`, `todo-plan.md`, the `/api/menu` stub's six key names, the guardtest lines kept on purpose, and `NomadGuard.h`'s `/emulatorjs`. | new `tools/removedtest/run.sh` + `removed.txt`, added to CI's suites loop (`firmware.yml:82`) and to `docs/INSTALL.md` §12; shellcheck picks it up through `tools/*/run.sh` | a route, page, header or folder comes back, or a kept page links to a removed one |
| 7 | **Old home page compatibility.** A pagetest that loads the **v1.0.1** `menu.html` (vendored as a fixture, or `git show v1.0.1:SD_Card_Template/menu.html` at test time) against a stand-in answering `/api/menu` with the all-false JSON and `/api/*` with a JSON 404, with the cached `localStorage` tile state all `true`. It asserts no removed tile is shown. A grep in removedtest asserts the firmware still registers `/api/menu`. | `tools/pagetest/old_menu_test.mjs` | someone deletes the `/api/menu` stub |
| 8 | **The visitor write policy for removed folders** (`/Cookbook`, `/.whiteboard`, `/Files` if guide 06 drops it) answers `NW_ADMIN`, not `NW_OK` | `tools/guardtest/guardtest.cpp` (replace the deleted cases with these) | a visitor bucket for a removed section comes back |

---

## 10. Proof of removal (checklist)

Each must print nothing, or exactly the stated output.

```bash
# the 2.0.0 list builds, against the real v1.0.1 list, under the new limit, and covers every gone file
git archive v1.0.1 | tar -x -C /tmp/v101   # or da2e037
python3 -I tools/ui-manifest.py build --template /tmp/v101/SD_Card_Template --channels "experimental stable" \
  --build 2026112801 --version 1.0.1 --min-firmware 1.0.1 --date 2026-11-28 --unsigned --out /tmp/v101ui
python3 -I tools/ui-manifest.py build --template SD_Card_Template --channels "experimental stable" \
  --build 2026120101 --version 2.0.0 --min-firmware 2.0.0 --date 2026-12-01 \
  --previous /tmp/v101ui/ui-manifest.txt.unsigned --removed tools/ui-removed.txt --unsigned --out /tmp/ui200
#   expect: "wrote ...: <~34> files, ... <~886> removals"; exit 0

# the same list with an old minfw is refused by the new guard
python3 -I tools/ui-manifest.py build ... --min-firmware 1.0.1 ...      # expect exit 2

# limits agree
grep -n 'NOMAD_UI_MAX_REMOVES = ' firmware/JcorpNomadProject/NomadUiManifest.h   # = 2048
grep -n '^MAX_REMOVES = ' tools/ui-manifest.py                                  # = 2048

# the interface rule still includes EmulatorJS (both sides)
grep -n 'emulatorjs' firmware/JcorpNomadProject/NomadGuard.h tools/ui-manifest.py   # both present

# no shipped file is also in ui-removed.txt (prints nothing)
python3 -I - <<'EOF'
import importlib.util
s=importlib.util.spec_from_file_location("u","tools/ui-manifest.py");u=importlib.util.module_from_spec(s);s.loader.exec_module(u)
have={p.lower() for p,_ in u.select("SD_Card_Template")}
for l in open("tools/ui-removed.txt"):
    p=l.split("#",1)[0].strip()
    if p and (p.lower() in have or u.path_problem(p)): print(p)
EOF

# CI no longer names zimtest; suites that were deleted are gone
grep -n 'zimtest' .github/workflows/firmware.yml docs/INSTALL.md                  # nothing
ls tools/zimtest tools/pagetest/{links_test.mjs,check_pages.py,epub_guard_test.mjs,reader_csp_test.mjs,zim_isolation_test.mjs,zim_app_bridge_test.mjs,games_cores_test.mjs} 2>/dev/null   # nothing
grep -n 'links_test\|check_pages\|epub_guard\|reader_csp\|zim_\|games_cores' tools/pagetest/run.sh   # nothing
grep -n 'indexer_test' tools/card-tools/run.sh                                   # nothing
grep -n 'map_packs\|NOMAD_PACKS_INDEX' tools/updatecfg/check.sh                  # nothing

# old firmware compatibility shims
grep -n '"/api/menu"' firmware/JcorpNomadProject/JcorpNomadProject.ino            # one route, constant all-false
grep -n 'startsWith("/api/")' firmware/JcorpNomadProject/JcorpNomadProject.ino    # the JSON 404 in onNotFound

# every suite in section 8.5 passes; release/run.sh and uitest/run.sh included
```

---

## 11. Order of work, and what depends on other guides

1. **Last, after every removal guide has deleted its interface files** (the count depends on the
   final template), do sections 4.1, 4.2 and 4.3 **in one commit**: firmware constant, tool constant
   and guard, and the generated `ui-removed.txt` lines. Then run the release and uitest suites. If
   the constants change in a different commit from the 885 lines, `tools/release/run.sh` fails (proved
   in section 8.3).
2. Do the suite deletions and edits (section 8.3) in the same commit as the feature they test:
   zimtest and the zim pagetests with guide 02; links/check_pages/epub/reader with 05, 08 and 04; games_cores
   with 04; visitor_writes with 04, 06 and 08; the guardtest cases with each guard edit;
   card-tools tests with 01, 02 and 07; updatecfg with 01.
3. Add the `/api/menu` stub and the `onNotFound` JSON 404 (section 4.5) in the same change that
   deletes the six sections' menu code, so no commit has neither.
4. Add the new checks (section 9) once the tree is clean, so they pass from the first commit.
5. NomadUpdate.h nicety (section 4.4), at any point.
6. Release commit: `NOMAD_FW_VERSION "2.0.0"`, `todo.md`, release notes text. Tag `v2.0.0`. Follow
   section 2.7.

Dependencies on other guides:

- 04 must keep `/emulatorjs` interface.
- 02 must fix `cardzip.py`.
- Every guide must keep kept-route contracts or list the changes.
- The home/menu owner must keep `/api/menu`.

---

## 12. Risks, unknowns and questions for the owner

**Risks.**

1. `/emulatorjs` removed from the interface rule: no interface update can be installed (section 5).
   Covered by checks 1 and 4.
2. A **1.0.x unit trying the interface first** gets "The update list is malformed". This is safe,
   but confusing. Mitigation: the release notes, and the admin card's existing Firmware link shows
   only for `code:"firmware"`. Could 1.0.x be told better? No: its parser is fixed in the field.
3. **Folder removal on the device is UNVERIFIED** (FatFs `unlink` on a directory). It is not used
   by the recommended plan.
4. **The remove loop without `vTaskDelay`** for 886 removes: watchdog risk UNVERIFIED on hardware;
   fix in section 4.4.
5. Cards whose admin never runs the interface update keep 36 MB of old interface code served from
   the device's origin. Only the release notes and the menu shim help them.
6. `onNotFound` answering unknown `/api/*` with `index.html`: polling old pages cost card reads until
   the JSON 404 lands.
7. `--previous` resolves to "latest published". Publishing another release between tagging v2.0.0
   and publishing it changes which list CI and `publish.sh` compare against. `publish.sh` then
   refuses (the bytes differ), which is safe but blocks.
8. `publish.sh` requires the tag's own `ui-assets.sh` to remake identical bytes. If the tool
   changes, it must be in the tag.

**Questions for the owner.**

1. **Version: 2.0.0 (recommended) or 1.1.0?**
2. Stable: leave it at nothing until 2.0.0 is tested on a unit (recommended), or point it at v1.0.1
   now (`todo.md:52-55`)?
3. Should 2.0.0 also delete empty interface folders (`rmdir` nicety, section 4.4)?
4. Should `jquery.min.js` (loaded by nothing) go in the same release, making 887 removes?
5. Should the release notes point owners at deleting the sample content (`/Maps/dc`, the sample
   `.zim`, `/Games`) in the admin file browser? An update can't.

**Not verified.**

- The real signed v1.0.1 `ui-manifest-1.0.1.txt` was not downloaded. Its file list was rebuilt from
  commit `da2e037`, which is exactly what `ui-assets.sh` does, so the `f` lines match. The build and
  date lines were not compared.
- The device behaviour of `SD_MMC.remove` on a directory, and of 886 sequential removes, on real
  hardware.
- shellcheck: not installed. CI's reproduce/interface/draft/publish jobs: not runnable here.
- Whether any kept page relies on `onNotFound` answering an `/api/...` URL with `index.html`.
  `menu.html` doesn't; other pages were not checked.
- Upstream-era cards holding interface files never listed in any Travel release (the history is
  shallow).

---

## 13. Search log

**Read in full:**

- `tools/ui-manifest.py` (405)
- `tools/ui-removed.txt` (5)
- `tools/release/ui-assets.sh` (85), `assemble_site.py` (817), `publish.sh` (338),
  `check-site.sh` (127), `run.sh` (13), `site/index.html` (60), `site/flash.html` (43)
- `release/channels.json`
- `NomadUiManifest.h` (325), `NomadUpdate.h` (749), `NomadFirmware.h` (638),
  `NomadUpdateConfig.h` (83)
- `.github/workflows/firmware.yml` (212), `publish-channels.yml` (90)
- every suite's `run.sh`; `tools/updatecfg/check.sh` (lines 1-40 and 100-150), `uitest/golden.py`,
  `pagetest/links_test.mjs`, `pagetest/browser.mjs`, `pagetest/visitor_writes_test.mjs`

**Read in part:**

- `docs/security-fixes/6.6-signed-interface-updates.md`: lines 286-350 and 470-500 in full, the rest
  by grep for remove/delete/512/orphan/minfw/folder
- `docs/security-fixes/U-update-hosting-on-your-repo.md`: 265-285, plus grep
- `docs/building-and-verifying.md`: 93-122, plus grep
- `todo.md`: 10-70
- `docs/INSTALL.md`: 890-925
- `JcorpNomadProject.ino`: 4270-4345 and 7376-7460
- `menu.html`: 380-448 and 1413-1530
- `admin.js`: 1870-2130
- `chat.html`: 380-420
- `NomadGuard.h`: 162-176
- `tools/release/test_assemble.py`: 470-556, and `UI_FILES`
- `tools/release/test_publish.py`: 30-80
- `tools/uitest/uitest.cpp`: 100-160
- `tools/uitest/make_vectors.py`: 25-60
- `tools/pagetest/check_pages.py`: 1-60
- `tools/card-tools/tests/test_card_path.py`: 1-110
- `tools/card-tools/tests/_tools.py`: 1-40
- `tools/card-tools/dev/cardzip.py`: by grep
- `tools/pagetest/*_test.mjs` headers

**Searches (hit counts):**

- `NOMAD_UI_MAX_REMOVES|MAX_REMOVES|NOMAD_UPDATE_MAX_FILES|about 900` over the repo: 14 hits (above).
- Removed-feature regex `maps|leaflet|archive|zim|chat|party|watch\.html|games|emulatorjs|whiteboard|/mp/|books|comics|epub|pdf|opds|files\.html|docview|translate|xlate|cookbook|workshop|readaloud|audiobook|wiki|kiwix|pmtiles|recipe`, per test file:
  - guardtest.cpp 126;
  - uitest.cpp 1, make_vectors.py 2, golden.py 1;
  - test-plan.sh 4 (all `-ffile-prefix-map`);
  - 0 in authtest, setuptest (cpp and both mjs), fwtest (cpp and py), casttest, casttls, webtest,
    test_nomadfw, test_assemble, test_publish, updatecfg/check.sh, scan.py.
- `zimtest|links_test|check_pages|epub_guard_test|reader_csp_test|zim_isolation_test|zim_app_bridge_test|games_cores_test|visitor_writes_test|indexer_test|test_map_packs|test_translate_pins|test_card_path|zimfixture|NOMAD_PACKS_INDEX` over the repo: about 45 lines (listed in sections 8.3 and 3).
- `zim|zstd|xz|maps|chat|party|games|emulator|books|translate|cookbook|workshop` in `build.sh`,
  `tools/build/*`, `toolchain.lock`, `Dockerfile`, `flash-nomad.sh`, `nomadfw.py`: only
  `-ffile-prefix-map` (dead end).
- Library users, by file name over `*.html` and `*.js` in the template:
  - `jszip.min.js`: archive, epub
  - `pako.min.js`: comics
  - `fzstd.min.js`: archive, zim-sw
  - `jquery.min.js`: **none**
  - `nomad-marks.js`: movies, shows, pdf, books, comics, epub
  - `nomad-crypto.js`: admin.html, nomad-utils, admin.js
  - `nomad-qr.js`: admin.js
  - `uncompress.js`: comics
  - `unzipit.min.js`: nomad-model, nomad-docs
  - `libunrar`: uncompress, comics
  - `xzwasm`: archive, zim-sw
  - `plyr`: gallery, watch, movies, nomad-cast, nomad-utils, archive, shows
  - `nomad-files.js`: admin.html, filebrowser
  - `nomad-cast.js`: movies, shows
- `jquery` in firmware and tools: one hit, the CSS class `jqueryFileTree` in a firmware HTML string
  (`.ino:5395`), not the library.
- `api/menu|api/ui-config` in the template: `menu.html:1465-1469`, `admin.js` (4).
- `serviceWorker`: `archive.html:2124`, `2135`, `2142`, `2143`.
- `onNotFound|serveStatic` in `.ino`: 3.
- `fetch(` in the removed pages: per-page route lists (section 2.6).
- `git log --all --diff-filter=D -- SD_Card_Template`: 3 deletions in history, 1 rename
  (`Nomad-Card-Tools.zip` to `Travel-Card-Tools.zip`).

**Experiments, all in my scratch dir:**

1. `ui-manifest.py build --unsigned` on the templates of `ecaa43c`, `da2e037` and `05577fb`.
2. The simulated 2.0.0 template, with the tool unchanged: exit 2, 886.
3. The same with the tool and header at 2048: signed list ok; patched uitest parser `79 passed`;
   unpatched parser refuses with `format`.
4. `tools/release/run.sh` with 885 lines appended: fails at 512, passes at 2048.
5. `path_problem()` on folder and user-content paths.
6. The full baseline in section 8.4.
